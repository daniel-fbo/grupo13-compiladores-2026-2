#ifndef VALOR_H
#define VALOR_H

#include "ast.h"

/* O valor de uma expressao: sempre int ou float. Um char vira int numa conta. */
typedef struct {
    Tipo tipo;
    int i;
    float f;
} Valor;

/* o que pode dar errado numa conta entre dois valores */
typedef enum { CONTA_OK, CONTA_DIVISAO_POR_ZERO, CONTA_ESTOURO } Conta;

Valor valorInt(int i);
Valor valorFloat(float f);
float comoFloat(Valor v);
int verdadeiro(Valor v);

/* ajusta o valor ao tipo de uma variavel: float -> int trunca, int -> char fica com 1 byte */
Valor converter(Valor v, Tipo destino);

/* conta de um operador binario (menos && e ||, que dependem da ordem de avaliacao).
   Se um lado e float, a conta e em float, como em C. */
Conta calcular(Operador op, Valor a, Valor b, Valor *resultado);

/* menos unario e negacao logica */
Valor calcularUnario(Operador op, Valor v);

#endif
