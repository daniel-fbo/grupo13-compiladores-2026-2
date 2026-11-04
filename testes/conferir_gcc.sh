#!/bin/sh
# Confere o interpretador contra o gcc: cada programa de exemplos/ e testes/ que
# roda sem erro e sem aviso e compilado de verdade dentro de um main, e as duas
# saidas tem que ser iguais. Ficam de fora os que mostram "Resultado:" (um
# comando que e so uma conta, que em C nao imprime nada).
#
#   testes/conferir_gcc.sh

BIN=./interpretador
if [ ! -x "$BIN" ]; then
    echo "rode 'make' antes: $BIN nao existe"
    exit 1
fi
command -v gcc > /dev/null || { echo "gcc nao encontrado"; exit 1; }

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

iguais=0
diferentes=0
pulados=0

for programa in exemplos/*.c testes/*/*.c; do
    if ! $BIN "$programa" > "$tmp/interpretador.out" 2> "$tmp/erros" || [ -s "$tmp/erros" ] \
       || grep -q '^Resultado:' "$tmp/interpretador.out"; then
        pulados=$((pulados + 1))
        continue
    fi

    { echo '#include <stdio.h>'; echo 'int main(void) {'; cat "$programa"; echo; echo 'return 0; }'; } > "$tmp/programa.c"
    if ! gcc -w -o "$tmp/programa" "$tmp/programa.c" 2> "$tmp/gcc.err"; then
        echo "GCC NAO COMPILOU $programa"
        sed 's/^/    /' "$tmp/gcc.err" | head -5
        diferentes=$((diferentes + 1))
        continue
    fi
    "$tmp/programa" > "$tmp/gcc.out"

    if cmp -s "$tmp/interpretador.out" "$tmp/gcc.out"; then
        echo "igual ao gcc  $programa"
        iguais=$((iguais + 1))
    else
        echo "DIFERENTE     $programa"
        diff -u "$tmp/gcc.out" "$tmp/interpretador.out" | sed 's/^/    /'
        diferentes=$((diferentes + 1))
    fi
done

echo
echo "$iguais iguais ao gcc, $diferentes diferentes ($pulados com erro, aviso ou Resultado: ficaram de fora)"
[ "$diferentes" = 0 ]
