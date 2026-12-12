#include <stdio.h>
#include "ast.h"
#include "tabela_simbolos.h"
#include "gerador.h"

// Contador global estático para garantir nomes únicos de rótulos (Lfalso0, Lfim0, etc.)
static int contador_rotulos = 0;

static void gerar_codigo_expressao(Exp *exp, TabelaSimbolos *tabelaGlobal, TabelaSimbolos *tabelaLocal, FILE *saida);

// Carrega o endereço base de um vetor (global, local ou parâmetro) em %rcx
static void carregar_endereco_vetor(const char *nome, TabelaSimbolos *tabelaLocal, FILE *saida) {
    NoHash *simboloLocal = buscarSimbolo(tabelaLocal, nome);
    if (simboloLocal != NULL) {
        if (simboloLocal->tipo == SIMB_ARRAY_LOCAL) {
            // Vetor local: os elementos começam diretamente em offset(%rbp)
            fprintf(saida, "    leaq %d(%%rbp), %%rcx\n", simboloLocal->offset);
        } else {
            // SIMB_ARRAY_PARAM: offset(%rbp) guarda o ponteiro recebido por referência
            fprintf(saida, "    movq %d(%%rbp), %%rcx\n", simboloLocal->offset);
        }
    } else {
        // Vetor global na seção .bss
        fprintf(saida, "    leaq %s(%%rip), %%rcx\n", nome);
    }
}

// Empilha os argumentos reais em ordem inversa (do último para o primeiro)
static void gerar_codigo_args_reverso(Arg *arg, TabelaSimbolos *tabelaGlobal, TabelaSimbolos *tabelaLocal, FILE *saida) {
    if (arg == NULL) return;

    gerar_codigo_args_reverso(arg->prox, tabelaGlobal, tabelaLocal, saida);
    // gerar_codigo_expressao já deixa o resultado do argumento no topo da pilha
    gerar_codigo_expressao(arg->expressao, tabelaGlobal, tabelaLocal, saida);
}

// Função auxiliar recursiva para expressões matemáticas, comparações, chamadas e vetores
static void gerar_codigo_expressao(Exp *exp, TabelaSimbolos *tabelaGlobal, TabelaSimbolos *tabelaLocal, FILE *saida) {
    if (exp == NULL) return;

    if (exp->tipo == NO_CONST) {
        fprintf(saida, "    pushq $%d\n", exp->dados.valor);
    }
    else if (exp->tipo == NO_IDENT) {
        NoHash *simboloLocal = buscarSimbolo(tabelaLocal, exp->dados.identificador);
        if (simboloLocal != NULL) {
            if (simboloLocal->tipo == SIMB_ARRAY_LOCAL) {
                // Passagem de vetor local como argumento: empilha o endereço base
                fprintf(saida, "    leaq %d(%%rbp), %%rax\n", simboloLocal->offset);
            } else {
                // Variável local escalar ou parâmetro (escalar ou ponteiro de vetor)
                fprintf(saida, "    movq %d(%%rbp), %%rax\n", simboloLocal->offset);
            }
        } else {
            NoHash *simboloGlobal = buscarSimbolo(tabelaGlobal, exp->dados.identificador);
            if (simboloGlobal != NULL && simboloGlobal->tipo == SIMB_ARRAY_GLOBAL) {
                // Passagem de vetor global como argumento: empilha o endereço base
                fprintf(saida, "    leaq %s(%%rip), %%rax\n", exp->dados.identificador);
            } else {
                // Variável global escalar na seção .bss
                fprintf(saida, "    movq %s, %%rax\n", exp->dados.identificador);
            }
        }
        fprintf(saida, "    pushq %%rax\n");
    }
    else if (exp->tipo == NO_ACESSO_VETOR) {
        // Avalia o índice (resultado no topo da pilha -> %rax)
        gerar_codigo_expressao(exp->dados.acessoVetor.indice, tabelaGlobal, tabelaLocal, saida);
        fprintf(saida, "    popq %%rax\n");

        // Carrega endereço base em %rcx e lê o elemento de 8 bytes: base + indice * 8
        carregar_endereco_vetor(exp->dados.acessoVetor.identificador, tabelaLocal, saida);
        fprintf(saida, "    movq (%%rcx, %%rax, 8), %%rax\n");
        fprintf(saida, "    pushq %%rax\n");
    }
    else if (exp->tipo == NO_CHAMADA) {
        // Empilha os argumentos reais na ordem inversa
        gerar_codigo_args_reverso(exp->dados.chamada.argumentos, tabelaGlobal, tabelaLocal, saida);

        // Chama a função (empilha endereço de retorno e salta para o rótulo)
        fprintf(saida, "    call %s\n", exp->dados.chamada.nome);

        // Remove os argumentos da pilha após o retorno
        if (exp->dados.chamada.numArgs > 0) {
            fprintf(saida, "    addq $%d, %%rsp\n", exp->dados.chamada.numArgs * 8);
        }

        // O valor de retorno vem em %rax; empilha para manter a convenção de expressões
        fprintf(saida, "    pushq %%rax\n");
    }
    else if (exp->tipo == NO_OPBIN) {
        gerar_codigo_expressao(exp->dados.opbin.esq, tabelaGlobal, tabelaLocal, saida);
        gerar_codigo_expressao(exp->dados.opbin.dir, tabelaGlobal, tabelaLocal, saida);

        fprintf(saida, "    popq %%rbx\n"); // Lado direito (B)
        fprintf(saida, "    popq %%rax\n"); // Lado esquerdo (A)

        switch (exp->dados.opbin.op) {
            case OP_SOMA:
                fprintf(saida, "    addq %%rbx, %%rax\n");
                break;
            case OP_SUB:
                fprintf(saida, "    subq %%rbx, %%rax\n");
                break;
            case OP_MULT:
                fprintf(saida, "    imulq %%rbx, %%rax\n");
                break;
            case OP_DIV:
                fprintf(saida, "    cqto\n");
                fprintf(saida, "    idivq %%rbx\n");
                break;
            case OP_IGUAL:
                fprintf(saida, "    xorq %%rcx, %%rcx\n");
                fprintf(saida, "    cmpq %%rbx, %%rax\n");
                fprintf(saida, "    setz %%cl\n");
                fprintf(saida, "    movq %%rcx, %%rax\n");
                break;
            case OP_MENOR:
                fprintf(saida, "    xorq %%rcx, %%rcx\n");
                fprintf(saida, "    cmpq %%rbx, %%rax\n");
                fprintf(saida, "    setl %%cl\n");
                fprintf(saida, "    movq %%rcx, %%rax\n");
                break;
            case OP_MAIOR:
                fprintf(saida, "    xorq %%rcx, %%rcx\n");
                fprintf(saida, "    cmpq %%rbx, %%rax\n");
                fprintf(saida, "    setg %%cl\n");
                fprintf(saida, "    movq %%rcx, %%rax\n");
                break;
        }

        fprintf(saida, "    pushq %%rax\n");
    }
}

// Função auxiliar recursiva para gerar código dos comandos (atribuição, vetor, if/else, while)
static void gerar_codigo_comandos(Cmd *cmd, TabelaSimbolos *tabelaGlobal, TabelaSimbolos *tabelaLocal, FILE *saida) {
    while (cmd != NULL) {
        if (cmd->tipo == CMD_ATRIB) {
            gerar_codigo_expressao(cmd->dados.cmdAtrib.expressao, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    popq %%rax\n");

            NoHash *simboloLocal = buscarSimbolo(tabelaLocal, cmd->dados.cmdAtrib.identificador);
            if (simboloLocal != NULL) {
                fprintf(saida, "    movq %%rax, %d(%%rbp)\n", simboloLocal->offset);
            } else {
                fprintf(saida, "    movq %%rax, %s\n", cmd->dados.cmdAtrib.identificador);
            }
        }
        else if (cmd->tipo == CMD_ATRIB_VETOR) {
            // Avalia o valor e o índice (empilha valor, depois índice)
            gerar_codigo_expressao(cmd->dados.cmdAtribVetor.expressao, tabelaGlobal, tabelaLocal, saida);
            gerar_codigo_expressao(cmd->dados.cmdAtribVetor.indice, tabelaGlobal, tabelaLocal, saida);

            fprintf(saida, "    popq %%rax\n"); // Índice
            fprintf(saida, "    popq %%rbx\n"); // Valor a armazenar

            carregar_endereco_vetor(cmd->dados.cmdAtribVetor.identificador, tabelaLocal, saida);
            fprintf(saida, "    movq %%rbx, (%%rcx, %%rax, 8)\n");
        }
        else if (cmd->tipo == CMD_IF) {
            int id = contador_rotulos++;

            gerar_codigo_expressao(cmd->dados.cmdIf.condicao, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    popq %%rax\n");
            fprintf(saida, "    cmpq $0, %%rax\n");
            fprintf(saida, "    jz Lfalso%d\n", id);

            gerar_codigo_comandos(cmd->dados.cmdIf.blocoIf, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    jmp Lfim%d\n", id);

            fprintf(saida, "Lfalso%d:\n", id);
            gerar_codigo_comandos(cmd->dados.cmdIf.blocoElse, tabelaGlobal, tabelaLocal, saida);

            fprintf(saida, "Lfim%d:\n", id);
        }
        else if (cmd->tipo == CMD_WHILE) {
            int id = contador_rotulos++;

            fprintf(saida, "Linicio%d:\n", id);

            gerar_codigo_expressao(cmd->dados.cmdWhile.condicao, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    popq %%rax\n");
            fprintf(saida, "    cmpq $0, %%rax\n");
            fprintf(saida, "    jz Lfim%d\n", id);

            gerar_codigo_comandos(cmd->dados.cmdWhile.corpo, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    jmp Linicio%d\n", id);

            fprintf(saida, "Lfim%d:\n", id);
        }

        cmd = cmd->prox;
    }
}

// Gera prólogo, inicialização de locais, corpo, retorno e epílogo de uma função
static void gerar_codigo_funcao(FunDecl *fun, TabelaSimbolos *tabelaGlobal, FILE *saida) {
    NoHash *simbFunc = buscarSimbolo(tabelaGlobal, fun->nome);
    TabelaSimbolos *tabelaLocal = (simbFunc != NULL) ? simbFunc->tabela_local : NULL;
    // simbFunc->num_locais já contém o total de slots de 8 bytes (escalares + vetores locais)
    int totalSlots = (simbFunc != NULL) ? simbFunc->num_locais : fun->numLocais;
    int bytesLocais = totalSlots * 8;

    // Rótulo e prólogo da função
    fprintf(saida, "\n%s:\n", fun->nome);
    fprintf(saida, "    pushq %%rbp\n");
    if (bytesLocais > 0) {
        fprintf(saida, "    subq $%d, %%rsp\n", bytesLocais);
    }
    fprintf(saida, "    movq %%rsp, %%rbp\n");

    // Inicialização das variáveis locais escalares (vetores locais apenas reservam slots)
    int slotAtual = 0;
    VarDecl *var = fun->locais;
    while (var != NULL) {
        if (var->ehVetor) {
            slotAtual += var->tamanho;
        } else {
            gerar_codigo_expressao(var->expressao, tabelaGlobal, tabelaLocal, saida);
            fprintf(saida, "    popq %%rax\n");
            fprintf(saida, "    movq %%rax, %d(%%rbp)\n", slotAtual * 8);
            slotAtual += 1;
        }
        var = var->prox;
    }

    // Comandos do corpo da função
    gerar_codigo_comandos(fun->comandos, tabelaGlobal, tabelaLocal, saida);

    // Expressão de retorno (resultado final fica em %rax)
    gerar_codigo_expressao(fun->expressaoFinal, tabelaGlobal, tabelaLocal, saida);
    fprintf(saida, "    popq %%rax\n");

    // Epílogo da função
    if (bytesLocais > 0) {
        fprintf(saida, "    addq $%d, %%rsp\n", bytesLocais);
    }
    fprintf(saida, "    popq %%rbp\n");
    fprintf(saida, "    ret\n");
}

// Motor principal de Geração de Código
int gerar_codigo_ast(Program *programa, TabelaSimbolos *tabelaGlobal, FILE *saida) {
    if (programa == NULL || tabelaGlobal == NULL || saida == NULL) return 1;

    contador_rotulos = 0;

    // Seção .bss (aloca 8 bytes por escalar e tamanho * 8 bytes por vetor global)
    fprintf(saida, ".section .bss\n");
    Decl *decl = programa->declaracoes;
    while (decl != NULL) {
        if (decl->tipo == DECL_VAR) {
            VarDecl *var = decl->dados.varDecl;
            if (var->ehVetor) {
                fprintf(saida, "    .lcomm %s, %d\n", var->identificador, var->tamanho * 8);
            } else {
                fprintf(saida, "    .lcomm %s, 8\n", var->identificador);
            }
        }
        decl = decl->prox;
    }
    fprintf(saida, "\n");

    // Seção .text e ponto de entrada _start (bloco main)
    fprintf(saida, ".section .text\n");
    fprintf(saida, ".globl _start\n");
    fprintf(saida, "_start:\n");

    // Inicialização das variáveis globais escalares (vetores na .bss já iniciam zerados)
    decl = programa->declaracoes;
    while (decl != NULL) {
        if (decl->tipo == DECL_VAR) {
            VarDecl *var = decl->dados.varDecl;
            if (!var->ehVetor) {
                gerar_codigo_expressao(var->expressao, tabelaGlobal, NULL, saida);
                fprintf(saida, "    popq %%rax\n");
                fprintf(saida, "    movq %%rax, %s\n", var->identificador);
            }
        }
        decl = decl->prox;
    }

    // Comandos do bloco main
    gerar_codigo_comandos(programa->comandos, tabelaGlobal, NULL, saida);

    // Expressão final (return) do bloco main
    gerar_codigo_expressao(programa->expressaoFinal, tabelaGlobal, NULL, saida);
    fprintf(saida, "    popq %%rax\n");

    // Finalização do programa principal
    fprintf(saida, "    call imprime_num\n");
    fprintf(saida, "    call sair\n");

    // Emissão do código das funções declaradas
    decl = programa->declaracoes;
    while (decl != NULL) {
        if (decl->tipo == DECL_FUN) {
            gerar_codigo_funcao(decl->dados.funDecl, tabelaGlobal, saida);
        }
        decl = decl->prox;
    }

    fprintf(saida, "\n.include \"runtime.s\"\n");

    return 0;
}