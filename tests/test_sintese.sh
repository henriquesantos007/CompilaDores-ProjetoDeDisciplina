#!/bin/sh
set -eu

raiz=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
temporario=$(mktemp -d)
trap 'rm -rf "$temporario"' EXIT HUP INT TERM

cd "$raiz"

gcc -std=c11 -Wall -Wextra -Werror \
    -Ianalise_lexica -Ianalise_sintatica -Ianalise_semantica -Isintese \
    main.c \
    analise_lexica/lexer.c \
    analise_sintatica/parser.c analise_sintatica/ast.c \
    analise_semantica/analise_semantica.c analise_semantica/tabela_simbolos.c \
    sintese/desugar.c sintese/gerador.c \
    -o "$temporario/compilador"

testar_arquivo() {
    arquivo=$1
    esperado=$2

    "$temporario/compilador" --asm "$arquivo" > "$temporario/programa.s"

    as --64 "$temporario/programa.s" -o "$temporario/programa.o"
    ld "$temporario/programa.o" -o "$temporario/programa"

    resultado=$("$temporario/programa")
    if [ "$resultado" != "$esperado" ]; then
        printf 'Falha: %s gerou %s; esperado %s\n' "$arquivo" "$resultado" "$esperado" >&2
        exit 1
    fi
    printf 'OK: %s = %s\n' "$arquivo" "$resultado"
}

testar_erro() {
    arquivo=$1

    if "$temporario/compilador" --asm "$arquivo" > "$temporario/erro.s" 2> "$temporario/erro.txt"; then
        printf 'Falha: %s deveria ter sido rejeitado\n' "$arquivo" >&2
        exit 1
    fi
    printf 'OK: %s rejeitado (%s)\n' "$arquivo" "$(cat "$temporario/erro.txt")"
}

echo "Iniciando testes do Projeto Final (vetores de inteiros)..."

testar_arquivo tests/exemplo01.txt 42
testar_arquivo tests/exemplo02.txt 10
testar_arquivo tests/exemplo03.txt 100
testar_arquivo tests/exemplo04.txt 16
testar_arquivo tests/exemplo05.txt 55
testar_arquivo tests/exemplo06.txt 2
testar_arquivo tests/exemplo07.txt 6
testar_arquivo tests/exemplo08.txt 120
testar_arquivo tests/exemplo09.txt 55
testar_arquivo tests/exemplo10.txt 29
testar_arquivo tests/exemplo11.txt 130
testar_arquivo tests/exemplo12.txt 10
testar_arquivo tests/exemplo13.txt 22
testar_arquivo tests/exemplo14.txt 111
testar_arquivo tests/exemplo15.txt 8
testar_arquivo tests/exemplo16.txt 179
testar_arquivo tests/exemplo17.txt 150
testar_arquivo tests/exemplo18.txt 42
testar_arquivo tests/exemplo19.txt 60
testar_arquivo tests/exemplo20.txt 1350

echo "Testando entradas invalidas..."

testar_erro tests/erro01.txt
testar_erro tests/erro02.txt
testar_erro tests/erro03.txt
testar_erro tests/erro04.txt
testar_erro tests/erro05.txt
testar_erro tests/erro06.txt
testar_erro tests/erro07.txt
testar_erro tests/erro08.txt
testar_erro tests/erro09.txt
testar_erro tests/erro10.txt
testar_erro tests/erro11.txt
testar_erro tests/erro12.txt
testar_erro tests/erro13.txt
testar_erro tests/erro14.txt
testar_erro tests/erro15.txt
testar_erro tests/erro16.txt
testar_erro tests/erro17.txt
testar_erro tests/erro18.txt

echo "Todos os testes passaram com sucesso!"
