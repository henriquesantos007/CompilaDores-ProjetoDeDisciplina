# Projeto Final — Compilador da Linguagem Fun (Vetores de Inteiros)

**Disciplina:** Construção de Compiladores  
**Plataforma alvo:** x86-64 / Linux (GNU Assembler)

Compilador completo para a linguagem **Fun**, contemplando todas as construções das etapas anteriores (variáveis globais e locais, funções recursivas, escopo com *shadowing*, `if`/`else`, `while`, açúcar sintático `for`, `+=`/`-=`/`*=`/`/=`, `++`/`--`, `<=`/`>=`) e estendido no **Projeto Final** com suporte a **vetores de inteiros**: declaração com tamanho constante global e local (`var v[N];`), leitura indexada (`v[i]`), escrita indexada (`v[i] = exp;`) e passagem de vetores por referência para funções (`fun f(a[], n)`).

## 1. Grupo

| Nome                               | Matrícula   |
| ---------------------------------- | ----------- |
| Allan Gabriel da Cunha Vasconcelos | 20240009142 |
| Luiz Henrique Santos da Graça      | 20240008261 |
| Maria Eloiza Monteiro de Souza     | 20240008280 |
| Vinicius Victor Lopes de Almeida   | 20240008181 |

## 2. Etapa Léxica

O analisador léxico (`lexer.h`/`lexer.c`) lê o código-fonte de um arquivo e o converte em uma sequência de tokens, ignorando espaços, tabulações e quebras de linha. O lexer realiza *lookahead* de um caractere para diferenciar operadores simples de compostos (`=`/`==`, `+`/`+=`/`++`, `-`/`-=`/`--`, `*`/`*=`, `/`/`/=`, `<`/`<=`, `>`/`>=`), reconhece os delimitadores de colchetes (`[` e `]`) para vetores e verifica se um identificador corresponde a uma palavra reservada antes de emitir `IDENTIFICADOR`.

| Token            | Lexemas reconhecidos |
| ---------------- | -------------------- |
| `IDENTIFICADOR`  | Nomes de variáveis, vetores e funções (ex: `x`, `v`, `bubbleSort`) |
| `NUM`            | Números inteiros (ex: `321`) |
| `OP`             | Operadores aritméticos (`+`, `-`, `*`, `/`) |
| `MENOR`          | Operador relacional menor que (`<`) |
| `MAIOR`          | Operador relacional maior que (`>`) |
| `IGUAL_IGUAL`    | Operador relacional de igualdade (`==`) |
| `MENOR_IGUAL`    | Operador relacional menor ou igual (`<=`) |
| `MAIOR_IGUAL`    | Operador relacional maior ou igual (`>=`) |
| `IGUAL`          | Atribuição simples e declaração (`=`) |
| `MAIS_IGUAL`     | Atribuição composta de soma (`+=`) |
| `MENOS_IGUAL`    | Atribuição composta de subtração (`-=`) |
| `MULT_IGUAL`     | Atribuição composta de multiplicação (`*=`) |
| `DIV_IGUAL`      | Atribuição composta de divisão (`/=`) |
| `MAIS_MAIS`      | Operador de incremento (`++`) |
| `MENOS_MENOS`    | Operador de decremento (`--`) |
| `PONTO_VIRGULA`  | Delimitador de fim de instrução (`;`) |
| `VIRGULA`        | Separador de parâmetros e argumentos (`,`) |
| `ABRE_PAR`       | `(` |
| `FECHA_PAR`      | `)` |
| `ABRE_CHAVE`     | Abertura de bloco (`{`) |
| `FECHA_CHAVE`    | Fechamento de bloco (`}`) |
| `ABRE_COLCHETE`  | Abertura de índice/dimensão de vetor (`[`) |
| `FECHA_COLCHETE` | Fechamento de índice/dimensão de vetor (`]`) |
| `KW_IF`          | Palavra-chave condicional (`if`) |
| `KW_ELSE`        | Palavra-chave alternativa (`else`) |
| `KW_WHILE`       | Palavra-chave de repetição (`while`) |
| `KW_FOR`         | Palavra-chave de repetição (`for`) |
| `KW_RETURN`      | Palavra-chave de expressão final (`return`) |
| `KW_FUN`         | Declaração de função (`fun`) |
| `KW_VAR`         | Declaração de variável ou vetor (`var`) |
| `KW_MAIN`        | Bloco principal do programa (`main`) |
| `TOKEN_EOF`      | Fim do arquivo |
| `ERRO`           | Caractere não reconhecido |

## 3. Etapa Sintática

O analisador sintático (`parser.h`/`parser.c`) constrói a Árvore Sintática Abstrata (`ast.h`/`ast.c`) por análise descendente recursiva. A gramática de Fun foi estendida para suportar declaração de vetores globais e locais com tamanho constante, parâmetros vetores (`<id>[]`), leitura indexada em expressões (`<id>[<exp>]`) e escrita indexada em comandos (`<id>[<exp>] = <exp>;`):

```text
<programa>     ::= <decl>* 'main' '{' <cmd>* 'return' <exp> ';' '}'
<decl>         ::= <vardecl> | <fundecl>
<vardecl>      ::= 'var' <id> '=' <exp> ';'
                 | 'var' <id> '[' <num> ']' ';'
<fundecl>      ::= 'fun' <id> '(' <arglist>? ')' '{' <vardecl>* <cmd>* 'return' <exp> ';' '}'
<arglist>      ::= <param> (',' <param>)*
<param>        ::= <id> ('[' ']')?
<cmd>          ::= <if> | <while> | <for> | <cmd_simples> ';'
<if>           ::= 'if' <exp> '{' <cmd>* '}' 'else' '{' <cmd>* '}'
<while>        ::= 'while' <exp> '{' <cmd>* '}'
<for>          ::= 'for' '(' <cmd_simples> ';' <exp> ';' <cmd_simples> ')' '{' <cmd>* '}'
<cmd_simples>  ::= <id> '=' <exp>
                 | <id> '[' <exp> ']' '=' <exp>
                 | <id> ('+=' | '-=' | '*=' | '/=') <exp>
                 | <id> '++'
                 | <id> '--'
<exp>          ::= <exp_a> (('<' | '>' | '==' | '<=' | '>=') <exp_a>)*
<exp_a>        ::= <exp_m> (('+' | '-') <exp_m>)*
<exp_m>        ::= <prim> (('*' | '/') <prim>)*
<prim>         ::= <num>
                 | <id>
                 | <id> '[' <exp> ']'
                 | <id> '(' <explist>? ')'
                 | '(' <exp> ')'
<explist>      ::= <exp> (',' <exp>)*
<id>           ::= <letra><letra_digito>*
<num>          ::= <digito><digito>*
```

Na AST (`ast.h`/`ast.c`), foram adicionados os nós `NO_ACESSO_VETOR` (expressão `v[indice]`) e `CMD_ATRIB_VETOR` (comando `v[indice] = expressao;`), além dos campos `ehVetor` e `tamanho` em `VarDecl` e `ehVetor` em `Param`, com construtores dedicados (`criaAcessoVetor`, `criaParamVetor`, `criaVarDeclVetor`, `criaCmdAtribVetor`). A função `clonaExp` também foi estendida para realizar cópia profunda de `NO_ACESSO_VETOR` durante o *desugaring* de `<=` e `>=`.

## 4. Etapa Semântica (Tabela de Símbolos)

A Análise Semântica (`analise_semantica.c` / `tabela_simbolos.c`) valida a AST **antes** do *desugaring* e devolve a tabela global preenchida para a síntese:
- **Hash Table:** algoritmo *djb2* com encadeamento separado e detecção de redeclaração no mesmo escopo. Cada símbolo guarda seu tipo (`SIMB_VAR_GLOBAL`, `SIMB_VAR_LOCAL`, `SIMB_FUNCAO`, `SIMB_ARRAY_GLOBAL`, `SIMB_ARRAY_LOCAL` ou `SIMB_ARRAY_PARAM`), *offset* na pilha e `tamanho` (para vetores).
- **Escopos e Cálculo de Slots na Pilha:** tabela global + tabela local por função com suporte a *shadowing* e recursão direta. Cada variável escalar local ocupa 1 slot (8 bytes) e cada vetor local `v[N]` ocupa `N` slots (`N * 8` bytes). O campo `num_locais` da função armazena o total `L` de slots locais, definindo os *offsets* relativos a `%rbp`:
  - Variáveis e vetores locais: `slotAtual * 8`
  - Parâmetros formais (escalares ou vetores por referência): `(L + 2 + j) * 8`
- **Validações de Vetores:**
  - Declarações de vetores globais e locais exigem `tamanho > 0`.
  - `NO_ACESSO_VETOR` e `CMD_ATRIB_VETOR` validam índice/expressão e exigem que o identificador seja um símbolo de vetor (`SIMB_ARRAY_*`), bloqueando indexação em escalares ou funções.
  - Uso de nome de vetor sem índice em expressões (`v + 1`) ou alterações diretas (`v = 5;`, `v++;`, `v += 2;`) é rejeitado; o nome de vetor sem índice é aceito apenas quando passado diretamente como argumento de função (`soma(v, 5)`).
- Qualquer erro emite uma mensagem descritiva em `stderr` e encerra a compilação com `exit(1)`.

## 5. Etapa de Síntese (Desugaring e Geração de Código x86-64)

A fase de síntese é dividida em duas subetapas sequenciais executadas no `main.c`:

### 5.1. Desugaring (`sintese/desugar.h` / `sintese/desugar.c`)
Executa transformações *in-place* (AST $\rightarrow$ AST) eliminando todos os nós de açúcar sintático antes da geração de código e percorrendo também índices e atribuições de vetores (`NO_ACESSO_VETOR` e `CMD_ATRIB_VETOR`):

| Extensão | Sintaxe | Transformação na AST |
| :--- | :--- | :--- |
| **Atribuição composta** | `v op= E;` (`+=`, `-=`, `*=`, `/=`) | `v = v op (E);` |
| **Incremento / decremento** | `v++;` / `v--;` | `v = v + 1;` / `v = v - 1;` |
| **Comparações** | `A <= B` / `A >= B` | `(A < B) + (A == B)` / `(A > B) + (A == B)` (com `clonaExp`) |
| **Laço `for`** | `for (I; E; P) { C }` | `I; while E { C; P; }` |

### 5.2. Geração de Código x86-64 (`sintese/gerador.c`)
Traduz a AST já transformada em Assembly x86-64 completo:
- **Seção `.bss`:** aloca 8 bytes via `.lcomm nome, 8` para escalares globais e `tamanho * 8` bytes via `.lcomm nome, tamanho * 8` para vetores globais.
- **Stack Frame de Funções:** prólogo e epílogo reservam e liberam `simbFunc->num_locais * 8` bytes (contemplando escalares e vetores locais).
- **Acesso e Escrita em Vetores:** carrega o endereço base do vetor em `%rcx` (`leaq nome(%rip), %rcx` para global, `leaq offset(%rbp), %rcx` para local e `movq offset(%rbp), %rcx` para parâmetro) e utiliza endereçamento indexado escalado de 64 bits:
  - Leitura (`NO_ACESSO_VETOR`): `movq (%rcx, %rax, 8), %rax`
  - Escrita (`CMD_ATRIB_VETOR`): `movq %rbx, (%rcx, %rax, 8)`
- **Passagem por Referência:** ao passar um vetor global ou local como argumento em `NO_CHAMADA`, empilha seu endereço base (`leaq`); ao repassar um parâmetro vetor, empilha o ponteiro já armazenado (`movq`).
- **Expressões e Controle de Fluxo:** avaliação em pilha LIFO, operadores relacionais (`cmpq` + `setl`/`setg`/`setz`), saltos condicionais/incondicionais com rótulos únicos e convenção de chamada com empilhamento reverso de argumentos.

## 6. Como Executar e Testar

### Pré-requisitos
Ambiente Linux (x86-64) com as seguintes ferramentas instaladas:
- `gcc` (Compilador C)
- `as` (GNU Assembler)
- `ld` (GNU Linker)

### 🤖 1. Execução Automatizada (Bateria de Testes)
O script `tests/test_sintese.sh` compila o motor em C, executa os 20 exemplos válidos (`exemplo01.txt` a `exemplo20.txt`) conferindo a saída de cada binário gerado e verifica se os 18 casos inválidos (`erro01.txt` a `erro18.txt`) são corretamente rejeitados pela análise semântica.

Na raiz do projeto, dê permissão de execução e rode o script:
```bash
chmod +x tests/test_sintese.sh
./tests/test_sintese.sh
```

### 🛠️ 2. Execução Manual Passo a Passo
Para compilar e executar manualmente qualquer código-fonte da linguagem Fun estendida:

**Passo A: Compilar o Motor do Compilador (C)**
```bash
gcc -std=c11 -Wall -Wextra -Werror \
    -Ianalise_lexica -Ianalise_sintatica -Ianalise_semantica -Isintese \
    main.c \
    analise_lexica/lexer.c \
    analise_sintatica/parser.c analise_sintatica/ast.c \
    analise_semantica/analise_semantica.c analise_semantica/tabela_simbolos.c \
    sintese/desugar.c sintese/gerador.c \
    -o compilador
```

**Passo B: Visualizar Tokens e Árvore Sintática após Desugaring (Modo Padrão)**
Execute sem a flag `--asm` e sem redirecionar a saída:
```bash
./compilador tests/exemplo20.txt
```

**Passo C: Traduzir o código-fonte para Assembly x86-64 (`--asm`)**
Acrescente a flag `--asm` para imprimir exclusivamente o código Assembly e redirecione para um arquivo `.s`:
```bash
./compilador --asm tests/exemplo20.txt > programa.s
```

**Passo D: Montar, Linkar e Executar o Binário Final**
*(Execute na raiz do projeto para incluir corretamente o `runtime.s`)*
```bash
as --64 programa.s -o programa.o
ld programa.o -o programa
./programa
```

## 7. Arquivos de Exemplo e Testes

A pasta `tests/` contém programas de validação para todas as etapas do compilador:
- `tests/exemplo01.txt` a `tests/exemplo12.txt`: testes base da linguagem Fun (expressões, `if`/`else`, `while`, funções recursivas, chamadas encadeadas e *shadowing*).
- `tests/exemplo13.txt` a `tests/exemplo16.txt`: açúcar sintático da Atividade 10 (`+=`/`-=`/`*=`/`/=`, `<=`/`>=`, `++`/`--` e laços `for`).
- `tests/exemplo17.txt`: vetor global preenchido e somado com laços `for` (resultado esperado: `150`).
- `tests/exemplo18.txt`: vetor local em função e busca do maior elemento (resultado esperado: `42`).
- `tests/exemplo19.txt`: passagem de vetor por referência para funções (`dobra` e `somaVetor`, resultado esperado: `60`).
- `tests/exemplo20.txt`: ordenação *Bubble Sort* sobre vetor passado por referência com `for` aninhado e indexação por expressão `a[j + 1]` (resultado esperado: `1350`).
- `tests/erro01.txt` a `tests/erro13.txt`: casos de erro semântico das etapas anteriores (variáveis, funções e açúcar sintático).
- `tests/erro14.txt` a `tests/erro18.txt`: casos de erro semântico para vetores (tamanho `<= 0`, indexação em escalar, uso de vetor sem índice em expressão, atribuição direta em nome de vetor e escrita em vetor não declarado).
- `tests/test_sintese.sh`: script de validação automática *end-to-end*.

## 8. Organização da Arquitetura

O projeto adota o Princípio da Responsabilidade Única (SRP) com separação modular por fases do compilador:
- `analise_lexica/`: Implementação do Lexer e mapeamento de Tokens (`lexer.h`/`lexer.c`).
- `analise_sintatica/`: Parser descendente recursivo (`parser.h`/`parser.c`) e estruturas da AST (`ast.h`/`ast.c`).
- `analise_semantica/`: Validador de escopos, funções, vetores e comandos (`analise_semantica.c`) e Tabela de Símbolos em Hash Table (`tabela_simbolos.c`).
- `sintese/`: Etapa de açúcar sintático (`desugar.h`/`desugar.c`) e gerador de código Assembly x86-64 (`gerador.h`/`gerador.c`).
- `runtime.s`: Rotinas de sistema (`imprime_num` e `sair`), incluídas no Assembly gerado.
- `main.c`: Orquestrador do pipeline de compilação e seleção de modo (`--asm` vs padrão).
- `tests/`: Exemplos de entrada válidos, casos de erro e script de testes automatizados.

## 9. Uso de LLMs

Nas atividades anteriores, o grupo utilizou o **Google Gemini** e o **Claude (Anthropic)** como apoio no planejamento da arquitetura *Contract-First*, na engenharia da Tabela de Símbolos (*djb2*), na análise semântica, no *desugaring*, na geração de código x86-64, nos testes e na documentação. Para o **Projeto Final (Vetores de Inteiros)**, o grupo utilizou o **Google Gemini** na definição dos contratos `.h`, na implementação da geração de código x86-64 para vetores (`sintese/gerador.c`), na criação dos casos de teste (`exemplo17` a `exemplo20` e `erro14` a `erro18`), nas revisões de Pull Requests e na consolidação deste `README.md`, e o **Claude (Anthropic)** como apoio na implementação do parser/desugaring e da análise semântica/tabela de símbolos para vetores. Todo o código gerado foi revisado, compilado e validado manualmente pelo grupo.