#!/bin/sh
# Roda cada testes/<fase>/<caso>.c no interpretador e compara a saida
# (stdout + stderr + codigo de saida) com o <caso>.esperado ao lado.
#
#   testes/rodar.sh              roda todos os testes
#   testes/rodar.sh --atualizar  regrava os .esperado com a saida atual
#
# A primeira linha de um caso pode trazer opcoes para o interpretador:
#   // opcoes: -a
#
# Todo caso que executa (sem -a) roda tambem com -s (sem otimizar): as duas
# saidas tem que ser iguais, o que confere que o otimizador nao muda o programa.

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
sem_otimizar=$(mktemp)
trap 'rm -f "$obtido" "$sem_otimizar"' EXIT

for caso in testes/*/*.c; do
    esperado="${caso%.c}.esperado"
    opcoes=$(sed -n '1s|^// opcoes: *||p' "$caso")

    # shellcheck disable=SC2086
    $BIN $opcoes "$caso" > "$obtido" 2>&1
    echo "[codigo de saida: $?]" >> "$obtido"

    if [ "$atualizar" = 1 ]; then
        cp "$obtido" "$esperado"
        echo "atualizado  $caso"
        continue
    fi

    case " $opcoes " in
    *" -a "*) ;;
    *)
        # shellcheck disable=SC2086
        $BIN -s $opcoes "$caso" > "$sem_otimizar" 2>&1
        echo "[codigo de saida: $?]" >> "$sem_otimizar"
        if ! diff -u "$obtido" "$sem_otimizar" > /dev/null; then
            echo "OTIMIZADO DIFERE $caso"
            diff -u "$obtido" "$sem_otimizar" | sed 's/^/    /'
            falhou=$((falhou + 1))
            continue
        fi
        ;;
    esac

    if [ ! -f "$esperado" ]; then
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
