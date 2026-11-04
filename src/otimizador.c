#include <stdlib.h>
#include "otimizador.h"
#include "valor.h"

/* ---------- constantes ---------- */

static int constante(No *no) {
    return no != NULL && (no->tipo == NO_INT || no->tipo == NO_FLOAT);
}

static Valor valorDe(No *no) {
    return no->tipo == NO_FLOAT ? valorFloat(no->valor_float) : valorInt(no->valor_int);
}

/* troca o no 'velho' (e tudo abaixo dele) por uma constante, na mesma posicao da lista */
static No *trocarPorConstante(No *velho, Valor v) {
    No *novo = v.tipo == TIPO_FLOAT ? novoFloat(velho->linha, v.f) : novoInt(velho->linha, v.i);

    novo->tipo_var = v.tipo;
    novo->prox = velho->prox;
    velho->prox = NULL;
    liberarArvore(velho);
    return novo;
}

/* libera um comando inteiro, menos o filho i, que e devolvido para ser aproveitado */
static No *aproveitarFilho(No *no, int i) {
    No *filho = no->filho[i];

    no->filho[i] = NULL;
    liberarArvore(no);
    return filho;
}

/* ---------- expressoes ---------- */

static No *otimizarExpr(No *no);

static No *otimizarArgumentos(No *lista) {
    No *cabeca = NULL, **fim = &cabeca;

    while (lista != NULL) {
        No *prox = lista->prox;

        lista->prox = NULL;
        *fim = otimizarExpr(lista);
        fim = &(*fim)->prox;
        lista = prox;
    }
    return cabeca;
}

/* && e || so avaliam o lado direito quando o esquerdo nao decide */
static No *otimizarLogico(No *no) {
    No *esquerda = no->filho[0], *direita = no->filho[1];
    int e = no->op == OP_E;

    if (!constante(esquerda)) return no;
    if (verdadeiro(valorDe(esquerda)) != e)            /* 0 && x, 1 || x */
        return trocarPorConstante(no, valorInt(!e));
    if (!constante(direita)) return no;
    return trocarPorConstante(no, valorInt(verdadeiro(valorDe(direita))));
}

static No *otimizarExpr(No *no) {
    Valor resultado;

    switch (no->tipo) {
    case NO_BINARIO:
        no->filho[0] = otimizarExpr(no->filho[0]);
        no->filho[1] = otimizarExpr(no->filho[1]);
        if (no->op == OP_E || no->op == OP_OU) return otimizarLogico(no);
        if (!constante(no->filho[0]) || !constante(no->filho[1])) return no;
        if (calcular(no->op, valorDe(no->filho[0]), valorDe(no->filho[1]), &resultado) != CONTA_OK)
            return no;
        return trocarPorConstante(no, resultado);

    case NO_UNARIO:
        no->filho[0] = otimizarExpr(no->filho[0]);
        if (!constante(no->filho[0])) return no;
        return trocarPorConstante(no, calcularUnario(no->op, valorDe(no->filho[0])));

    case NO_ATRIB:
        no->filho[0] = otimizarExpr(no->filho[0]);
        return no;

    case NO_CHAMADA:
        no->filho[0] = otimizarArgumentos(no->filho[0]);
        return no;

    default:                    /* constantes, variaveis, strings, ++ e -- */
        return no;
    }
}

static No *otimizarOpcional(No *expr) {
    return expr != NULL ? otimizarExpr(expr) : NULL;
}

/* ---------- comandos ---------- */

static No *otimizarLista(No *lista);

/* "if (1) A else B" vira A num bloco: o ramo continua com escopo proprio */
static No *otimizarIf(No *no) {
    No *ramo;

    no->filho[0] = otimizarExpr(no->filho[0]);
    no->filho[1] = otimizarLista(no->filho[1]);
    no->filho[2] = otimizarLista(no->filho[2]);
    if (!constante(no->filho[0])) return no;

    ramo = aproveitarFilho(no, verdadeiro(valorDe(no->filho[0])) ? 1 : 2);
    if (ramo == NULL) return NULL;
    if (ramo->tipo == NO_BLOCO && ramo->prox == NULL) return ramo;
    return novoNo(NO_BLOCO, ramo->linha, ramo, NULL, NULL, NULL);
}

/* devolve o comando otimizado, ou NULL se ele nao faz nada */
static No *otimizarComando(No *no) {
    No *condicao;

    switch (no->tipo) {
    case NO_DECL:
        no->filho[0] = otimizarOpcional(no->filho[0]);
        return no;

    case NO_EXPR_CMD:
    case NO_RETURN:
        no->filho[0] = otimizarOpcional(no->filho[0]);
        return no;

    case NO_BLOCO:
        no->filho[0] = otimizarLista(no->filho[0]);
        return no;

    case NO_IF:
        return otimizarIf(no);

    case NO_WHILE:
        condicao = no->filho[0] = otimizarExpr(no->filho[0]);
        if (constante(condicao) && !verdadeiro(valorDe(condicao))) {
            liberarArvore(no);
            return NULL;
        }
        no->filho[1] = otimizarLista(no->filho[1]);
        return no;

    case NO_DO_WHILE:           /* o corpo roda ao menos uma vez: nada some */
        no->filho[0] = otimizarExpr(no->filho[0]);
        no->filho[1] = otimizarLista(no->filho[1]);
        return no;

    case NO_FOR:
        if (no->filho[0] != NULL && no->filho[0]->tipo == NO_DECL) no->filho[0] = otimizarLista(no->filho[0]);
        else                                                        no->filho[0] = otimizarOpcional(no->filho[0]);
        no->filho[1] = otimizarOpcional(no->filho[1]);
        no->filho[2] = otimizarOpcional(no->filho[2]);
        no->filho[3] = otimizarLista(no->filho[3]);
        return no;

    default:                    /* break, continue */
        return no;
    }
}

static int desviaFluxo(No *no) {
    return no->tipo == NO_BREAK || no->tipo == NO_CONTINUE || no->tipo == NO_RETURN;
}

static No *otimizarLista(No *lista) {
    No *cabeca = NULL, **fim = &cabeca;

    while (lista != NULL) {
        No *prox = lista->prox;
        No *no;

        lista->prox = NULL;
        no = otimizarComando(lista);
        if (no != NULL) {
            *fim = no;
            fim = &no->prox;
            if (desviaFluxo(no)) {          /* o resto do bloco nunca roda */
                liberarArvore(prox);
                break;
            }
        }
        lista = prox;
    }
    return cabeca;
}

No *otimizar(No *programa) {
    return otimizarLista(programa);
}
