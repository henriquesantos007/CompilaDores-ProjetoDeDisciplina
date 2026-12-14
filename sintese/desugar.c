#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "desugar.h"

static void verificaAlocacao(void *ptr) {
    if (ptr == NULL) {
        fprintf(stderr, "Erro de memoria durante o desugaring.\n");
        exit(1);
    }
}

// Transforma expressões de açúcar sintático (<= e >=) nos operadores base de Fun
static Exp *desugarExp(Exp *exp) {
    if (exp == NULL) return NULL;

    switch (exp->tipo) {
        case NO_CONST:
        case NO_IDENT:
            return exp;

        case NO_OPBIN:
            exp->dados.opbin.esq = desugarExp(exp->dados.opbin.esq);
            exp->dados.opbin.dir = desugarExp(exp->dados.opbin.dir);
            return exp;

        case NO_CHAMADA: {
            Arg *arg = exp->dados.chamada.argumentos;
            while (arg != NULL) {
                arg->expressao = desugarExp(arg->expressao);
                arg = arg->prox;
            }
            return exp;
        }

        case NO_ACESSO_VETOR:
            // v[E]: o nó é mantido, mas o índice pode conter açúcar (ex: v[i <= j])
            exp->dados.acessoVetor.indice = desugarExp(exp->dados.acessoVetor.indice);
            return exp;

        case NO_MENOR_IGUAL:
        case NO_MAIOR_IGUAL: {
            // A <= B vira (A < B) + (A == B)
            // A >= B vira (A > B) + (A == B)
            Operador opBase = (exp->tipo == NO_MENOR_IGUAL) ? OP_MENOR : OP_MAIOR;

            Exp *a = desugarExp(exp->dados.comp.esq);
            Exp *b = desugarExp(exp->dados.comp.dir);

            // Cópia profunda para a segunda comparação (evita double free em liberaExp)
            Exp *aCopia = clonaExp(a);
            Exp *bCopia = clonaExp(b);
            verificaAlocacao(aCopia);
            verificaAlocacao(bCopia);

            Exp *compRel = criaOpBin(opBase, a, b);
            Exp *compIgual = criaOpBin(OP_IGUAL, aCopia, bCopia);
            Exp *soma = criaOpBin(OP_SOMA, compRel, compIgual);
            verificaAlocacao(compRel);
            verificaAlocacao(compIgual);
            verificaAlocacao(soma);

            // Libera apenas o nó antigo (a e b agora pertencem a compRel)
            free(exp);
            return soma;
        }
    }

    return exp;
}

// Anexa a lista 'fim' ao final da lista 'inicio'
static Cmd *anexarComandos(Cmd *inicio, Cmd *fim) {
    if (inicio == NULL) return fim;

    Cmd *atual = inicio;
    while (atual->prox != NULL) {
        atual = atual->prox;
    }
    atual->prox = fim;
    return inicio;
}

// Transforma comandos de açúcar sintático (for, op=, ++, --) em comandos base de Fun
static Cmd *desugarComandos(Cmd *cmd) {
    if (cmd == NULL) return NULL;

    switch (cmd->tipo) {
        case CMD_ATRIB:
            cmd->dados.cmdAtrib.expressao = desugarExp(cmd->dados.cmdAtrib.expressao);
            cmd->prox = desugarComandos(cmd->prox);
            return cmd;

        case CMD_ATRIB_VETOR:
            // v[I] = E: o comando é mantido; índice e valor podem conter açúcar
            cmd->dados.cmdAtribVetor.indice = desugarExp(cmd->dados.cmdAtribVetor.indice);
            cmd->dados.cmdAtribVetor.expressao = desugarExp(cmd->dados.cmdAtribVetor.expressao);
            cmd->prox = desugarComandos(cmd->prox);
            return cmd;

        case CMD_IF:
            cmd->dados.cmdIf.condicao = desugarExp(cmd->dados.cmdIf.condicao);
            cmd->dados.cmdIf.blocoIf = desugarComandos(cmd->dados.cmdIf.blocoIf);
            cmd->dados.cmdIf.blocoElse = desugarComandos(cmd->dados.cmdIf.blocoElse);
            cmd->prox = desugarComandos(cmd->prox);
            return cmd;

        case CMD_WHILE:
            cmd->dados.cmdWhile.condicao = desugarExp(cmd->dados.cmdWhile.condicao);
            cmd->dados.cmdWhile.corpo = desugarComandos(cmd->dados.cmdWhile.corpo);
            cmd->prox = desugarComandos(cmd->prox);
            return cmd;

        case CMD_ATRIB_COMP: {
            // v op= E  -->  v = v op E
            const char *nome = cmd->dados.cmdAtribComp.identificador;
            Operador op = cmd->dados.cmdAtribComp.op;
            Exp *dir = desugarExp(cmd->dados.cmdAtribComp.expressao);

            Exp *esq = criaIdentificador(nome);
            Exp *novaExp = criaOpBin(op, esq, dir);
            Cmd *novaAtrib = criaCmdAtrib(nome, novaExp);
            verificaAlocacao(esq);
            verificaAlocacao(novaExp);
            verificaAlocacao(novaAtrib);

            novaAtrib->prox = desugarComandos(cmd->prox);

            free(cmd->dados.cmdAtribComp.identificador);
            free(cmd);
            return novaAtrib;
        }

        case CMD_INC:
        case CMD_DEC: {
            // v++  -->  v = v + 1   |   v--  -->  v = v - 1
            const char *nome = cmd->dados.cmdIncDec.identificador;
            Operador op = (cmd->tipo == CMD_INC) ? OP_SOMA : OP_SUB;

            Exp *esq = criaIdentificador(nome);
            Exp *um = criaConst(1);
            Exp *novaExp = criaOpBin(op, esq, um);
            Cmd *novaAtrib = criaCmdAtrib(nome, novaExp);
            verificaAlocacao(esq);
            verificaAlocacao(um);
            verificaAlocacao(novaExp);
            verificaAlocacao(novaAtrib);

            novaAtrib->prox = desugarComandos(cmd->prox);

            free(cmd->dados.cmdIncDec.identificador);
            free(cmd);
            return novaAtrib;
        }

        case CMD_FOR: {
            // for (I; E; P) { C }  -->  I; while E { C; P; }
            Cmd *resto = desugarComandos(cmd->prox);
            Cmd *init = desugarComandos(cmd->dados.cmdFor.init);
            Exp *cond = desugarExp(cmd->dados.cmdFor.condicao);
            Cmd *passo = desugarComandos(cmd->dados.cmdFor.passo);
            Cmd *corpo = desugarComandos(cmd->dados.cmdFor.corpo);

            Cmd *corpoComPasso = anexarComandos(corpo, passo);
            Cmd *cmdWhile = criaCmdWhile(cond, corpoComPasso);
            verificaAlocacao(cmdWhile);
            cmdWhile->prox = resto;

            free(cmd);
            return anexarComandos(init, cmdWhile);
        }
    }

    return cmd;
}

// Vetores (var v[N];) não têm expressão de inicialização: só escalares passam pelo desugarExp
static void desugarVarDecl(VarDecl *var) {
    if (var->expressao != NULL) {
        var->expressao = desugarExp(var->expressao);
    }
}

static void desugarVarDecls(VarDecl *var) {
    while (var != NULL) {
        desugarVarDecl(var);
        var = var->prox;
    }
}

void desugarProgram(Program *programa) {
    if (programa == NULL) return;

    Decl *decl = programa->declaracoes;
    while (decl != NULL) {
        if (decl->tipo == DECL_VAR) {
            desugarVarDecl(decl->dados.varDecl);
        } else if (decl->tipo == DECL_FUN) {
            FunDecl *fun = decl->dados.funDecl;
            desugarVarDecls(fun->locais);
            fun->comandos = desugarComandos(fun->comandos);
            fun->expressaoFinal = desugarExp(fun->expressaoFinal);
        }
        decl = decl->prox;
    }

    programa->comandos = desugarComandos(programa->comandos);
    programa->expressaoFinal = desugarExp(programa->expressaoFinal);
}