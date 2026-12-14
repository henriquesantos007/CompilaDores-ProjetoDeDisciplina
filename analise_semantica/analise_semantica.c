#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "tabela_simbolos.h"
#include "analise_semantica.h"

// tabelaLocal é NULL quando estamos no escopo global (declarações globais e main)
static void verificaExpressao(TabelaSimbolos *global, TabelaSimbolos *local, Exp *exp);
static void verificaComandos(TabelaSimbolos *global, TabelaSimbolos *local, Cmd *cmd);
static void verificaFuncao(TabelaSimbolos *global, FunDecl *funDecl);

// Procura primeiro no escopo local e depois no global (shadowing)
static NoHash *buscaVariavel(TabelaSimbolos *global, TabelaSimbolos *local, const char *nome) {
    NoHash *simbolo = buscarSimbolo(local, nome);
    if (simbolo == NULL) {
        simbolo = buscarSimbolo(global, nome);
    }
    return simbolo;
}

static int ehSimboloVetor(const NoHash *simbolo) {
    return simbolo->tipo == SIMB_ARRAY_GLOBAL ||
           simbolo->tipo == SIMB_ARRAY_LOCAL ||
           simbolo->tipo == SIMB_ARRAY_PARAM;
}

static void exigeTamanhoVetorValido(const VarDecl *var) {
    if (var->tamanho <= 0) {
        fprintf(stderr, "Erro Semantico: O vetor '%s' deve ter tamanho maior que zero (recebeu %d).\n",
                var->identificador, var->tamanho);
        exit(1);
    }
}

// Valida que 'nome' existe e é um vetor (usado em v[i] e v[i] = exp)
static void verificaSimboloVetor(TabelaSimbolos *global, TabelaSimbolos *local, const char *nome) {
    NoHash *simbolo = buscaVariavel(global, local, nome);
    if (simbolo == NULL) {
        fprintf(stderr, "Erro Semantico: O vetor '%s' nao foi declarado antes do uso.\n", nome);
        exit(1);
    }
    if (!ehSimboloVetor(simbolo)) {
        fprintf(stderr, "Erro Semantico: '%s' nao e um vetor e nao pode ser indexado.\n", nome);
        exit(1);
    }
}

// Função principal da análise semântica
TabelaSimbolos *analisarSemantica(Program *programa) {
    TabelaSimbolos *global = criaTabelaSimbolos();

    // Percorre as declarações na ordem em que aparecem no programa
    Decl *decl = programa->declaracoes;
    while (decl != NULL) {
        if (decl->tipo == DECL_VAR) {
            VarDecl *var = decl->dados.varDecl;
            if (var->ehVetor) {
                exigeTamanhoVetorValido(var);
                inserirArrayGlobal(global, var->identificador, var->tamanho);
            } else {
                verificaExpressao(global, NULL, var->expressao);
                inserirVarGlobal(global, var->identificador);
            }
        }
        else if (decl->tipo == DECL_FUN) {
            verificaFuncao(global, decl->dados.funDecl);
        }
        decl = decl->prox;
    }

    // Bloco main só enxerga o escopo global
    verificaComandos(global, NULL, programa->comandos);
    verificaExpressao(global, NULL, programa->expressaoFinal);

    // A tabela não é liberada aqui porque a síntese ainda vai usar
    return global;
}

static void verificaFuncao(TabelaSimbolos *global, FunDecl *funDecl) {
    TabelaSimbolos *local = criaTabelaSimbolos();

    // Total de slots de 8 bytes locais: 1 por escalar, 'tamanho' por vetor
    int totalSlotsLocais = 0;
    for (VarDecl *var = funDecl->locais; var != NULL; var = var->prox) {
        if (var->ehVetor) {
            exigeTamanhoVetorValido(var);
            totalSlotsLocais += var->tamanho;
        } else {
            totalSlotsLocais += 1;
        }
    }

    // Registra a função antes do corpo para permitir recursão
    inserirFuncao(global, funDecl->nome, funDecl->numParams, totalSlotsLocais, local);

    // Parâmetros: offset = (totalSlotsLocais + 2 + j) * 8
    int j = 0;
    Param *param = funDecl->parametros;
    while (param != NULL) {
        int offset = (totalSlotsLocais + 2 + j) * 8;
        if (param->ehVetor) {
            inserirArrayParam(local, param->nome, offset);
        } else {
            inserirVarLocal(local, param->nome, offset);
        }
        j++;
        param = param->prox;
    }

    // Variáveis locais: offset = slotAtual * 8
    int slotAtual = 0;
    VarDecl *var = funDecl->locais;
    while (var != NULL) {
        if (var->ehVetor) {
            inserirArrayLocal(local, var->identificador, slotAtual * 8, var->tamanho);
            slotAtual += var->tamanho;
        } else {
            verificaExpressao(global, local, var->expressao);
            inserirVarLocal(local, var->identificador, slotAtual * 8);
            slotAtual += 1;
        }
        var = var->prox;
    }

    verificaComandos(global, local, funDecl->comandos);
    verificaExpressao(global, local, funDecl->expressaoFinal);
}

static void verificaVariavelAlterada(TabelaSimbolos *global, TabelaSimbolos *local, const char *nome) {
    NoHash *simbolo = buscaVariavel(global, local, nome);
    if (simbolo == NULL) {
        fprintf(stderr, "Erro Semantico: A variavel '%s' nao foi declarada e nao pode ser alterada.\n", nome);
        exit(1);
    }
    if (simbolo->tipo == SIMB_FUNCAO) {
        fprintf(stderr, "Erro Semantico: '%s' e uma funcao e nao pode ser alterada.\n", nome);
        exit(1);
    }
    if (ehSimboloVetor(simbolo)) {
        fprintf(stderr, "Erro Semantico: '%s' e um vetor e nao pode ser alterado sem indice.\n", nome);
        exit(1);
    }
}

static void verificaComandos(TabelaSimbolos *global, TabelaSimbolos *local, Cmd *cmd) {
    while (cmd != NULL) {
        if (cmd->tipo == CMD_ATRIB) {
            verificaExpressao(global, local, cmd->dados.cmdAtrib.expressao);

            NoHash *simbolo = buscaVariavel(global, local, cmd->dados.cmdAtrib.identificador);
            if (simbolo == NULL) {
                fprintf(stderr, "Erro Semantico: A variavel '%s' nao foi declarada e nao pode receber atribuicao.\n",
                        cmd->dados.cmdAtrib.identificador);
                exit(1);
            }
            if (simbolo->tipo == SIMB_FUNCAO) {
                fprintf(stderr, "Erro Semantico: '%s' e uma funcao e nao pode receber atribuicao.\n",
                        cmd->dados.cmdAtrib.identificador);
                exit(1);
            }
            if (ehSimboloVetor(simbolo)) {
                fprintf(stderr, "Erro Semantico: '%s' e um vetor e nao pode receber atribuicao sem indice.\n",
                        cmd->dados.cmdAtrib.identificador);
                exit(1);
            }
        }
        else if (cmd->tipo == CMD_ATRIB_VETOR) {
            verificaExpressao(global, local, cmd->dados.cmdAtribVetor.indice);
            verificaExpressao(global, local, cmd->dados.cmdAtribVetor.expressao);
            verificaSimboloVetor(global, local, cmd->dados.cmdAtribVetor.identificador);
        }
        else if (cmd->tipo == CMD_IF) {
            verificaExpressao(global, local, cmd->dados.cmdIf.condicao);
            verificaComandos(global, local, cmd->dados.cmdIf.blocoIf);
            verificaComandos(global, local, cmd->dados.cmdIf.blocoElse);
        }
        else if (cmd->tipo == CMD_WHILE) {
            verificaExpressao(global, local, cmd->dados.cmdWhile.condicao);
            verificaComandos(global, local, cmd->dados.cmdWhile.corpo);
        }
        else if (cmd->tipo == CMD_FOR) {
            verificaComandos(global, local, cmd->dados.cmdFor.init);
            verificaExpressao(global, local, cmd->dados.cmdFor.condicao);
            verificaComandos(global, local, cmd->dados.cmdFor.passo);
            verificaComandos(global, local, cmd->dados.cmdFor.corpo);
        }
        else if (cmd->tipo == CMD_ATRIB_COMP) {
            verificaExpressao(global, local, cmd->dados.cmdAtribComp.expressao);
            verificaVariavelAlterada(global, local, cmd->dados.cmdAtribComp.identificador);
        }
        else if (cmd->tipo == CMD_INC || cmd->tipo == CMD_DEC) {
            verificaVariavelAlterada(global, local, cmd->dados.cmdIncDec.identificador);
        }

        cmd = cmd->prox;
    }
}

// Validar a expressão dependendo do tipo de Nó na expressão
static void verificaExpressao(TabelaSimbolos *global, TabelaSimbolos *local, Exp *exp) {
    if (exp == NULL) return;

    if (exp->tipo == NO_CONST) {
        // Constantes são sempre válidas
        return;
    }
    else if (exp->tipo == NO_OPBIN) {
        verificaExpressao(global, local, exp->dados.opbin.esq);
        verificaExpressao(global, local, exp->dados.opbin.dir);
    }
    else if (exp->tipo == NO_MENOR_IGUAL || exp->tipo == NO_MAIOR_IGUAL) {
        verificaExpressao(global, local, exp->dados.comp.esq);
        verificaExpressao(global, local, exp->dados.comp.dir);
    }
    else if (exp->tipo == NO_IDENT) {
        NoHash *simbolo = buscaVariavel(global, local, exp->dados.identificador);

        if (simbolo == NULL) {
            fprintf(stderr, "Erro Semantico: A variavel '%s' nao foi declarada antes do uso.\n",
                    exp->dados.identificador);
            exit(1);
        }
        if (simbolo->tipo == SIMB_FUNCAO) {
            fprintf(stderr, "Erro Semantico: '%s' e uma funcao e nao pode ser usada como variavel.\n",
                    exp->dados.identificador);
            exit(1);
        }
        if (ehSimboloVetor(simbolo)) {
            fprintf(stderr, "Erro Semantico: '%s' e um vetor e so pode ser usado com indice ou como argumento de funcao.\n",
                    exp->dados.identificador);
            exit(1);
        }
    }
    else if (exp->tipo == NO_ACESSO_VETOR) {
        verificaExpressao(global, local, exp->dados.acessoVetor.indice);
        verificaSimboloVetor(global, local, exp->dados.acessoVetor.identificador);
    }
    else if (exp->tipo == NO_CHAMADA) {
        // Funções ficam sempre na tabela global
        NoHash *simbolo = buscarSimbolo(global, exp->dados.chamada.nome);

        if (simbolo == NULL) {
            fprintf(stderr, "Erro Semantico: A funcao '%s' nao foi declarada.\n",
                    exp->dados.chamada.nome);
            exit(1);
        }
        if (simbolo->tipo != SIMB_FUNCAO) {
            fprintf(stderr, "Erro Semantico: '%s' nao e uma funcao.\n",
                    exp->dados.chamada.nome);
            exit(1);
        }
        if (exp->dados.chamada.numArgs != simbolo->num_params) {
            fprintf(stderr, "Erro Semantico: A funcao '%s' espera %d argumento(s), mas recebeu %d.\n",
                    exp->dados.chamada.nome, simbolo->num_params, exp->dados.chamada.numArgs);
            exit(1);
        }

        Arg *arg = exp->dados.chamada.argumentos;
        while (arg != NULL) {
            // Um vetor só é aceito quando passado diretamente como argumento
            // (por referência); o nome dele continua sendo checado quanto à declaração
            if (arg->expressao != NULL && arg->expressao->tipo == NO_IDENT) {
                NoHash *simboloArg = buscaVariavel(global, local, arg->expressao->dados.identificador);
                if (simboloArg != NULL && ehSimboloVetor(simboloArg)) {
                    arg = arg->prox;
                    continue;
                }
            }
            verificaExpressao(global, local, arg->expressao);
            arg = arg->prox;
        }
    }
}
