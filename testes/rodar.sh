#!/bin/sh
# Roda cada testes/<fase>/<caso>.c no interpretador e compara a saida
# (stdout + stderr + codigo de saida) com o <caso>.esperado ao lado.
#
#   testes/rodar.sh              roda todos os testes
#   testes/rodar.sh --atualizar  regrava os .esperado com a saida atual
#
# A primeira linha de um caso pode trazer opcoes para o interpretador:
#   // opcoes: -a

BIN=./interpretador
atualizar=0
[ "$1" = "--atualizar" ] && atualizar=1

if [ ! -x "$BIN" ]; then
    echo "rode 'make' antes: $BIN nao existe"
    exit 1
fi

passou=0
falhou=0
obtido=$(mktemp)
trap 'rm -f "$obtido"' EXIT

for caso in testes/*/*.c; do
    esperado="${caso%.c}.esperado"
    opcoes=$(sed -n '1s|^// opcoes: *||p' "$caso")

    # shellcheck disable=SC2086
    $BIN $opcoes "$caso" > "$obtido" 2>&1
    echo "[codigo de saida: $?]" >> "$obtido"

    if [ "$atualizar" = 1 ]; then
        cp "$obtido" "$esperado"
        echo "atualizado  $caso"
    elif [ ! -f "$esperado" ]; then
        echo "SEM ESPERADO $caso"
        falhou=$((falhou + 1))
    elif diff -u "$esperado" "$obtido" > /dev/null; then
        echo "ok          $caso"
        passou=$((passou + 1))
    else
        echo "FALHOU      $caso"
        diff -u "$esperado" "$obtido" | sed 's/^/    /'
        falhou=$((falhou + 1))
    fi
done

[ "$atualizar" = 1 ] && exit 0
echo
echo "$passou passaram, $falhou falharam"
[ "$falhou" = 0 ]
