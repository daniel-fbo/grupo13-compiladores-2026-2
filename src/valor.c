#include <limits.h>
#include "valor.h"

/* Usado pelo interpretador e pelo otimizador: uma conta feita antes da execucao
   (dobra de constantes) da exatamente o mesmo resultado que feita durante. */

Valor valorInt(int i) {
    Valor v = { TIPO_INT, i, 0 };
    return v;
}

Valor valorFloat(float f) {
    Valor v = { TIPO_FLOAT, 0, f };
    return v;
}

float comoFloat(Valor v) {
    return v.tipo == TIPO_FLOAT ? v.f : (float)v.i;
}

int verdadeiro(Valor v) {
    return v.tipo == TIPO_FLOAT ? v.f != 0 : v.i != 0;
}

Valor converter(Valor v, Tipo destino) {
    if (destino == TIPO_FLOAT) return valorFloat(comoFloat(v));
    if (v.tipo == TIPO_FLOAT)  v = valorInt((int)v.f);
    if (destino == TIPO_CHAR)  v.i = (char)v.i;
    return v;
}

static Valor contaFloat(Operador op, float x, float y) {
    switch (op) {
    case OP_SOMA:     return valorFloat(x + y);
    case OP_SUB:      return valorFloat(x - y);
    case OP_MUL:      return valorFloat(x * y);
    case OP_DIV:      return valorFloat(x / y);
    case OP_IGUAL:    return valorInt(x == y);
    case OP_DIF:      return valorInt(x != y);
    case OP_MENOR:    return valorInt(x < y);
    case OP_MAIOR:    return valorInt(x > y);
    case OP_MENOR_IG: return valorInt(x <= y);
    case OP_MAIOR_IG: return valorInt(x >= y);
    default:          return valorInt(0);
    }
}

/* + - * em unsigned: se estourar, da a volta (como o gcc faz) em vez de
   ser comportamento indefinido dentro do proprio interpretador */
static Valor contaInt(Operador op, int x, int y) {
    unsigned ux = (unsigned)x, uy = (unsigned)y;

    switch (op) {
    case OP_SOMA:     return valorInt((int)(ux + uy));
    case OP_SUB:      return valorInt((int)(ux - uy));
    case OP_MUL:      return valorInt((int)(ux * uy));
    case OP_DIV:      return valorInt(x / y);
    case OP_MOD:      return valorInt(x % y);
    case OP_IGUAL:    return valorInt(x == y);
    case OP_DIF:      return valorInt(x != y);
    case OP_MENOR:    return valorInt(x < y);
    case OP_MAIOR:    return valorInt(x > y);
    case OP_MENOR_IG: return valorInt(x <= y);
    case OP_MAIOR_IG: return valorInt(x >= y);
    default:          return valorInt(0);
    }
}

Conta calcular(Operador op, Valor a, Valor b, Valor *resultado) {
    *resultado = valorInt(0);

    if (a.tipo == TIPO_FLOAT || b.tipo == TIPO_FLOAT) {
        *resultado = contaFloat(op, comoFloat(a), comoFloat(b));
        return CONTA_OK;
    }
    if (op == OP_DIV || op == OP_MOD) {
        if (b.i == 0)                     return CONTA_DIVISAO_POR_ZERO;
        if (a.i == INT_MIN && b.i == -1)  return CONTA_ESTOURO;
    }
    *resultado = contaInt(op, a.i, b.i);
    return CONTA_OK;
}

Valor calcularUnario(Operador op, Valor v) {
    if (op == OP_NAO)         return valorInt(!verdadeiro(v));
    if (v.tipo == TIPO_FLOAT) return valorFloat(-v.f);
    return valorInt((int)(0u - (unsigned)v.i));
}
