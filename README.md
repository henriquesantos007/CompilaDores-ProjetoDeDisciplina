# Atividade 10 — Compilador Fun com Açúcar Sintático

Compilador da linguagem Fun (variáveis globais, funções, `if`/`else`, `while` e `main`) para Assembly x86-64 no Linux. Nesta atividade foram adicionadas quatro extensões, que são transformadas em comandos já existentes (*desugaring*) antes da geração de código:

| Extensão | Exemplo | Vira |
| -------- | ------- | ---- |
| Atribuição composta | `x += y;` (`+=`, `-=`, `*=`, `/=`) | `x = x + (y);` |
| Incremento / decremento | `x++;` / `x--;` | `x = x + 1;` / `x = x - 1;` |
| Comparações | `a <= b` / `a >= b` | combinação de `<`, `>` e `==` |
| Laço `for` | `for (i = 0; i < n; i++) { ... }` | `while` com o passo no fim do corpo |

## 1. Como compilar

Na raiz do projeto, num Linux x86-64 com `gcc`, `as` e `ld`:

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

## 2. Como executar

Para ver os tokens e a AST:

```bash
./compilador tests/exemplo16.txt
```

Para gerar o Assembly, montar, linkar e executar (rodar na raiz, por causa do `runtime.s`):

```bash
./compilador --asm tests/exemplo16.txt > programa.s
as --64 programa.s -o programa.o
ld programa.o -o programa
./programa
```

## 3. Como rodar os testes

```bash
chmod +x tests/test_sintese.sh
./tests/test_sintese.sh
```

O script compila o compilador, executa `tests/exemplo01.txt` a `tests/exemplo16.txt` conferindo a saída de cada um e verifica se `tests/erro01.txt` a `tests/erro13.txt` são rejeitados. Os testes das extensões são:

- `exemplo13.txt`: atribuições compostas no `main` e em função (inclui `x *= y + 2`).
- `exemplo14.txt`: `<=` e `>=` com casos verdadeiros, iguais e falsos.
- `exemplo15.txt`: `++` e `--` no `main` e em função.
- `exemplo16.txt`: `for` com `<=`, `>=`, `++`, `+=`, `-=` e `*=`.
- `erro09.txt` a `erro13.txt`: `++`, `+=`, `for` e `<=` com variável não declarada e `--` aplicado a uma função.

## 4. Grupo

| Nome                               | Matrícula   |
| ---------------------------------- | ----------- |
| Allan Gabriel da Cunha Vasconcelos | 20240009142 |
| Luiz Henrique Santos da Graça      | 20240008261 |
| Maria Eloiza Monteiro de Souza     | 20240008280 |
| Vinicius Victor Lopes de Almeida   | 20240008181 |

## 5. Uso de LLMs

Nas atividades anteriores o grupo usou o Google Gemini (tabela de símbolos, geração de código, revisões e documentação) e o Claude (Anthropic) (análise semântica, testes e README das Atividades 08 e 09). Na Atividade 10, o Claude foi usado como apoio na análise semântica das extensões, nos arquivos de teste e neste README. Todo o código foi revisado, compilado e testado pelo grupo.
