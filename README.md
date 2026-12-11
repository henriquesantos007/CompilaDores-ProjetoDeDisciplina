# Atividade 10 — Compilador da Linguagem Fun (Extensões e Açúcar Sintático)

**Disciplina:** Construção de Compiladores  
**Plataforma alvo:** x86-64 / Linux (GNU Assembler)

Compilador para a linguagem **Fun** estendida com quatro recursos de **açúcar sintático** — laço `for`, atribuições compostas (`+=`, `-=`, `*=`, `/=`), incremento/decremento (`++`, `--`) e operadores relacionais (`<=`, `>=`) — implementados por meio de transformações na Árvore Sintática Abstrata (*desugaring*) após a análise semântica e antes da geração de código, mantendo o motor `sintese/gerador.c` **100% inalterado**.

## 1. Grupo

| Nome                               | Matrícula   |
| ---------------------------------- | ----------- |
| Allan Gabriel da Cunha Vasconcelos | 20240009142 |
| Luiz Henrique Santos da Graça      | 20240008261 |
| Maria Eloiza Monteiro de Souza     | 20240008280 |
| Vinicius Victor Lopes de Almeida   | 20240008181 |

## 2. Etapa Léxica

O analisador léxico (`lexer.h`/`lexer.c`) lê o código-fonte de um arquivo e o converte em uma sequência de tokens, ignorando espaços, tabulações e quebras de linha. O lexer realiza *lookahead* de um caractere para diferenciar operadores simples de compostos (`=`/`==`, `+`/`+=`/`++`, `-`/`-=`/`--`, `*`/`*=`, `/`/`/=`, `<`/`<=`, `>`/`>=`) e verifica se um identificador corresponde a uma palavra reservada antes de emitir `IDENTIFICADOR`.

| Token           | Lexemas reconhecidos |
| --------------- | -------------------- |
| `IDENTIFICADOR` | Nomes de variáveis e funções (ex: `x`, `soma`, `fib`) |
| `NUM`           | Números inteiros (ex: `321`) |
| `OP`            | Operadores aritméticos (`+`, `-`, `*`, `/`) |
| `MENOR`         | Operador relacional menor que (`<`) |
| `MAIOR`         | Operador relacional maior que (`>`) |
| `IGUAL_IGUAL`   | Operador relacional de igualdade (`==`) |
| `MENOR_IGUAL`   | Operador relacional menor ou igual (`<=`) |
| `MAIOR_IGUAL`   | Operador relacional maior ou igual (`>=`) |
| `IGUAL`         | Atribuição simples e declaração (`=`) |
| `MAIS_IGUAL`    | Atribuição composta de soma (`+=`) |
| `MENOS_IGUAL`   | Atribuição composta de subtração (`-=`) |
| `MULT_IGUAL`    | Atribuição composta de multiplicação (`*=`) |
| `DIV_IGUAL`     | Atribuição composta de divisão (`/=`) |
| `MAIS_MAIS`     | Operador de incremento (`++`) |
| `MENOS_MENOS`   | Operador de decremento (`--`) |
| `PONTO_VIRGULA` | Delimitador de fim de instrução (`;`) |
| `VIRGULA`       | Separador de parâmetros e argumentos (`,`) |
| `ABRE_PAR`      | `(` |
| `FECHA_PAR`     | `)` |
| `ABRE_CHAVE`    | Abertura de bloco (`{`) |
| `FECHA_CHAVE`   | Fechamento de bloco (`}`) |
| `KW_IF`         | Palavra-chave condicional (`if`) |
| `KW_ELSE`       | Palavra-chave alternativa (`else`) |
| `KW_WHILE`      | Palavra-chave de repetição (`while`) |
| `KW_FOR`        | Palavra-chave de repetição (`for`) |
| `KW_RETURN`     | Palavra-chave de expressão final (`return`) |
| `KW_FUN`        | Declaração de função (`fun`) |
| `KW_VAR`        | Declaração de variável (`var`) |
| `KW_MAIN`       | Bloco principal do programa (`main`) |
| `TOKEN_EOF`     | Fim do arquivo |
| `ERRO`          | Caractere não reconhecido |

## 3. Etapa Sintática

O analisador sintático (`parser.h`/`parser.c`) constrói a Árvore Sintática Abstrata (`ast.h`/`ast.c`) por análise descendente recursiva. A gramática de Fun foi estendida com os comandos `for`, atribuições compostas (`+=`, `-=`, `*=`, `/=`), incremento/decremento (`++`, `--`) e os operadores relacionais `<=` e `>=` (no mesmo nível de precedência de `<`, `>` e `==`):

```text
<programa>     ::= <decl>* 'main' '{' <cmd>* 'return' <exp> ';' '}'
<decl>         ::= <vardecl> | <fundecl>
<vardecl>      ::= 'var' <id> '=' <exp> ';'
<fundecl>      ::= 'fun' <id> '(' <arglist>? ')' '{' <vardecl>* <cmd>* 'return' <exp> ';' '}'
<arglist>      ::= <id> (',' <id>)*
<cmd>          ::= <if> | <while> | <for> | <cmd_simples> ';'
<if>           ::= 'if' <exp> '{' <cmd>* '}' 'else' '{' <cmd>* '}'
<while>        ::= 'while' <exp> '{' <cmd>* '}'
<for>          ::= 'for' '(' <cmd_simples> ';' <exp> ';' <cmd_simples> ')' '{' <cmd>* '}'
<cmd_simples>  ::= <id> '=' <exp>
                 | <id> ('+=' | '-=' | '*=' | '/=') <exp>
                 | <id> '++'
                 | <id> '--'
<exp>          ::= <exp_a> (('<' | '>' | '==' | '<=' | '>=') <exp_a>)*
<exp_a>        ::= <exp_m> (('+' | '-') <exp_m>)*
<exp_m>        ::= <prim> (('*' | '/') <prim>)*
<prim>         ::= <num> | <id> | <id> '(' <explist>? ')' | '(' <exp> ')'
<explist>      ::= <exp> (',' <exp>)*
<id>           ::= <letra><letra_digito>*
<num>          ::= <digito><digito>*
```

Na AST (`ast.h`/`ast.c`), o `enum Operador` foi mantido inalterado para preservar a compilação de `sintese/gerador.c` sob `-Werror=switch`. As extensões são representadas pelos novos tipos `NO_MENOR_IGUAL`, `NO_MAIOR_IGUAL`, `CMD_FOR`, `CMD_ATRIB_COMP`, `CMD_INC` e `CMD_DEC`. Também foi implementada a função `clonaExp` para cópia profunda de subárvores de expressão, evitando *double free* durante a expansão de `<=` e `>=`.

## 4. Etapa Semântica (Tabela de Símbolos)

A Análise Semântica (`analise_semantica.c` / `tabela_simbolos.c`) valida a AST **antes** do *desugaring* (preservando mensagens de erro fiéis ao código original) e devolve a tabela global preenchida para a síntese:
- **Hash Table:** algoritmo *djb2* com encadeamento separado. Cada símbolo guarda seu tipo (`SIMB_VAR_GLOBAL`, `SIMB_VAR_LOCAL` ou `SIMB_FUNCAO`); funções guardam número de parâmetros, número de locais e sua própria tabela local.
- **Escopos e Funções:** tabela global + tabela local por função com suporte a *shadowing* e recursão direta. Offsets relativos a `%rbp`: variáveis locais em `i * 8` e parâmetros em `(L + 2 + j) * 8`.
- **Validação das Extensões:**
  - `NO_MENOR_IGUAL` e `NO_MAIOR_IGUAL`: validam recursivamente os operandos esquerdo e direito.
  - `CMD_FOR`: valida `init`, `condicao`, `passo` e `corpo` no escopo atual (global ou local).
  - `CMD_ATRIB_COMP`, `CMD_INC` e `CMD_DEC`: validam a expressão (quando houver) e garantem que a variável alterada já foi declarada no escopo e não é `SIMB_FUNCAO`.
- Qualquer erro emite uma mensagem descritiva em `stderr` e encerra a compilação com `exit(1)`.

## 5. Etapa de Síntese (Desugaring e Geração de Código x86-64)

A fase de síntese é dividida em duas subetapas sequenciais executadas no `main.c`:

### 5.1. Desugaring (`sintese/desugar.h` / `sintese/desugar.c`)
Executa transformações *in-place* (AST $\rightarrow$ AST) eliminando todos os nós de açúcar sintático antes da geração de código:

| Extensão | Sintaxe | Transformação na AST |
| :--- | :--- | :--- |
| **Atribuição composta** | `v op= E;` (`+=`, `-=`, `*=`, `/=`) | `v = v op (E);` |
| **Incremento / decremento** | `v++;` / `v--;` | `v = v + 1;` / `v = v - 1;` |
| **Comparações** | `A <= B` / `A >= B` | `(A < B) + (A == B)` / `(A > B) + (A == B)` (com `clonaExp`) |
| **Laço `for`** | `for (I; E; P) { C }` | `I; while E { C; P; }` |

### 5.2. Geração de Código x86-64 (`sintese/gerador.c`)
Permanece **completamente inalterado** em relação à Atividade 09, traduzindo a AST já transformada em Assembly x86-64:
- **Seção `.bss`:** aloca 8 bytes via `.lcomm` para cada variável global.
- **Seção `.text`:** expressões baseadas em pilha LIFO, operadores relacionais (`<`, `>`, `==`) com `cmpq` + `setl`/`setg`/`setz`, controle de fluxo (`if`/`else`, `while`) com rótulos únicos e convenção de chamada de funções na pilha (empilhamento reverso de argumentos, `call`, `addq`, prólogo e epílogo com `%rbp`).

## 6. Como Executar e Testar

### Pré-requisitos
Ambiente Linux (x86-64) com as seguintes ferramentas instaladas:
- `gcc` (Compilador C)
- `as` (GNU Assembler)
- `ld` (GNU Linker)

### 🤖 1. Execução Automatizada (Bateria de Testes)
O script `tests/test_sintese.sh` compila o motor em C (incluindo `sintese/desugar.c`), executa os exemplos válidos (`exemplo01.txt` a `exemplo16.txt`) conferindo a saída de cada binário gerado e verifica se os casos inválidos (`erro01.txt` a `erro13.txt`) são corretamente rejeitados pela análise semântica.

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
./compilador tests/exemplo16.txt
```

**Passo C: Traduzir o código-fonte para Assembly x86-64 (`--asm`)**
Acrescente a flag `--asm` para imprimir exclusivamente o código Assembly e redirecione para um arquivo `.s`:
```bash
./compilador --asm tests/exemplo16.txt > programa.s
```

**Passo D: Montar, Linkar e Executar o Binário Final**
*(Execute na raiz do projeto para incluir corretamente o `runtime.s`)*
```bash
as --64 programa.s -o programa.o
ld programa.o -o programa
./programa
```

## 7. Arquivos de Exemplo e Testes

A pasta `tests/` contém programas de validação para a linguagem Fun e suas extensões:
- `tests/exemplo01.txt` a `tests/exemplo12.txt`: testes base da linguagem Fun (expressões, `if`/`else`, `while`, funções recursivas, chamadas encadeadas e *shadowing*).
- `tests/exemplo13.txt`: atribuições compostas (`+=`, `-=`, `*=`, `/=`) no `main` e em função, incluindo preservação de precedência (`x *= y + 2`).
- `tests/exemplo14.txt`: operadores relacionais `<=` e `>=` em casos verdadeiros, iguais e falsos.
- `tests/exemplo15.txt`: incremento (`++`) e decremento (`--`) no `main` e em função.
- `tests/exemplo16.txt`: laços `for` combinados com `<=`, `>=`, `++`, `+=`, `-=` e `*=`.
- `tests/erro01.txt` a `tests/erro08.txt`: casos de erro semântico base da linguagem Fun.
- `tests/erro09.txt` a `tests/erro13.txt`: casos de erro semântico envolvendo as extensões (`x++`, `+=` em função, `for` com variável não declarada, `--` em nome de função e `<=` com variável não declarada).
- `tests/test_sintese.sh`: script de validação automática *end-to-end*.

## 8. Organização da Arquitetura

O projeto adota o Princípio da Responsabilidade Única (SRP) com separação modular por fases do compilador:
- `analise_lexica/`: Implementação do Lexer e mapeamento de Tokens (`lexer.h`/`lexer.c`).
- `analise_sintatica/`: Parser descendente recursivo (`parser.h`/`parser.c`) e estruturas da AST (`ast.h`/`ast.c`).
- `analise_semantica/`: Validador de escopos, funções, comandos e extensões (`analise_semantica.c`) e Tabela de Símbolos em Hash Table (`tabela_simbolos.c`).
- `sintese/`: Etapa de açúcar sintático (`desugar.h`/`desugar.c`) e gerador de código Assembly x86-64 (`gerador.h`/`gerador.c`).
- `runtime.s`: Rotinas de sistema (`imprime_num` e `sair`), incluídas no Assembly gerado.
- `main.c`: Orquestrador do pipeline de compilação e seleção de modo (`--asm` vs padrão).
- `tests/`: Exemplos de entrada válidos, casos de erro e script de testes automatizados.

## 9. Uso de LLMs

Nas atividades anteriores, o grupo utilizou o **Google Gemini** e o **Claude (Anthropic)** como apoio no planejamento da arquitetura *Contract-First*, na engenharia da Tabela de Símbolos (*djb2*), na análise semântica, na geração de código x86-64, nos testes e na documentação. Para a **Atividade 10**, o grupo utilizou o **Google Gemini** na definição dos contratos `.h` (preservando `gerador.c` intacto), na implementação da etapa de *desugaring* (`sintese/desugar.c`), nas revisões de Pull Requests e na consolidação deste `README.md`, e o **Claude (Anthropic)** como apoio na atualização da análise semântica, nos arquivos de teste das extensões e na documentação sucinta. Todo o código gerado foi revisado, compilado e validado manualmente pelo grupo.
