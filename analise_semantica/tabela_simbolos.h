#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <stdbool.h>

#define TAMANHO_TABELA 211

typedef enum {
    SIMB_VAR_GLOBAL,
    SIMB_VAR_LOCAL,     // Inclui variáveis locais escalares e parâmetros formais escalares
    SIMB_FUNCAO,
    SIMB_ARRAY_GLOBAL,  // Vetor global alocado na seção .bss
    SIMB_ARRAY_LOCAL,   // Vetor local alocado na pilha
    SIMB_ARRAY_PARAM    // Parâmetro vetor (endereço base na pilha)
} TipoSimbolo;

typedef struct TabelaSimbolos TabelaSimbolos;

/*
 * Convenção de offsets em relação a %rbp (sendo L o total de slots de 8 bytes locais,
 * onde cada variável escalar ocupa 1 slot e cada vetor local v[N] ocupa N slots):
 * - Variáveis/vetores locais (slot inicial s = 0, ..., L-1): offset = s * 8
 *     Ex: escalar em 0(%rbp), vetor v[3] em 8(%rbp)..24(%rbp), próximo em 32(%rbp)
 * - Parâmetros formais (índice j = 0, ..., P-1, empilhados em ordem inversa):
 *     offset = (L + 2 + j) * 8  (pula L slots locais + %rbp salvo + endereço de retorno)
 */
typedef struct NoHash {
    char *nome;
    TipoSimbolo tipo;
    int offset;                    // Usado por locais, parâmetros e arrays locais/param
    int tamanho;                   // Quantidade de elementos (usado por arrays)
    int num_params;                // Usado quando tipo == SIMB_FUNCAO
    int num_locais;                // Total de slots de 8 bytes locais (escalares + arrays)
    TabelaSimbolos *tabela_local;  // Usado quando tipo == SIMB_FUNCAO
    struct NoHash *prox;
} NoHash;

struct TabelaSimbolos {
    NoHash *entradas[TAMANHO_TABELA];
};

// Criação e liberação (libera recursivamente tabelas locais se houver)
TabelaSimbolos *criaTabelaSimbolos(void);
void liberaTabelaSimbolos(TabelaSimbolos *tabela);

// Inserções por categoria
void inserirVarGlobal(TabelaSimbolos *tabela, const char *nome);
void inserirVarLocal(TabelaSimbolos *tabela, const char *nome, int offset);
void inserirFuncao(TabelaSimbolos *tabela, const char *nome,
                   int num_params, int num_locais,
                   TabelaSimbolos *tabela_local);

// Inserções para vetores (Projeto Final)
void inserirArrayGlobal(TabelaSimbolos *tabela, const char *nome, int tamanho);
void inserirArrayLocal(TabelaSimbolos *tabela, const char *nome, int offset, int tamanho);
void inserirArrayParam(TabelaSimbolos *tabela, const char *nome, int offset);

// Busca retornando o nó completo (ou NULL se não existir)
NoHash *buscarSimbolo(TabelaSimbolos *tabela, const char *nome);

#endif