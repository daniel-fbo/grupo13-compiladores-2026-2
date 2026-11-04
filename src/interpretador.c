#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "interpretador.h"
#include "semantico.h"
#include "valor.h"

/* A analise semantica ja garantiu que toda variavel usada foi declarada, que
   nao ha '%' com float e que cada printf tem formato e argumentos validos.
   Aqui sobram so os erros que dependem dos valores: divisao por zero e estouro. */

/* ---------- estado ---------- */

typedef struct Simbolo {
    const char *nome;
    Tipo tipo;
    Valor valor;
    struct Simbolo *prox;
} Simbolo;

typedef enum { SEM_SINAL, SINAL_BREAK, SINAL_CONTINUE } Sinal;

static Simbolo *tabela = NULL;
static Simbolo *inicio_escopo = NULL;
static Sinal sinal = SEM_SINAL;
static int interrompido = 0;
static int num_erros_execucao = 0;

static void erroExecucao(int linha, const char *formato, ...) {
    va_list args;

    fflush(stdout);
    fprintf(stderr, "Erro de execucao na linha %d: ", linha);
    va_start(args, formato);
    vfprintf(stderr, formato, args);
    va_end(args);
    fprintf(stderr, "\n");
    num_erros_execucao++;
}

/* ---------- tabela de simbolos ---------- */

static Simbolo *buscar(const char *nome, Simbolo *ate) {
    for (Simbolo *s = tabela; s != ate; s = s->prox)
        if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

static void desempilharAte(Simbolo *marca) {
    while (tabela != marca) {
        Simbolo *s = tabela;

        tabela = s->prox;
        free(s);
    }
}

static Simbolo *abrirEscopo(void) {
    Simbolo *escopo_de_fora = inicio_escopo;

    inicio_escopo = tabela;
    return escopo_de_fora;
}

static void fecharEscopo(Simbolo *escopo_de_fora) {
    desempilharAte(inicio_escopo);
    inicio_escopo = escopo_de_fora;
}

/* ---------- expressoes ---------- */

static Valor avaliar(No *no);

static Valor avaliarBinario(No *no) {
    Valor a, b, resultado;

    if (no->op == OP_E)
        return valorInt(verdadeiro(avaliar(no->filho[0])) && verdadeiro(avaliar(no->filho[1])));
    if (no->op == OP_OU)
        return valorInt(verdadeiro(avaliar(no->filho[0])) || verdadeiro(avaliar(no->filho[1])));

    a = avaliar(no->filho[0]);
    b = avaliar(no->filho[1]);

    switch (calcular(no->op, a, b, &resultado)) {
    case CONTA_DIVISAO_POR_ZERO: erroExecucao(no->linha, "divisao por zero"); break;
    case CONTA_ESTOURO:          erroExecucao(no->linha, "estouro de inteiro na divisao"); break;
    case CONTA_OK:               break;
    }
    return resultado;
}

/* x++ e x-- sao x + 1 e x - 1 (no->op e OP_SOMA ou OP_SUB) */
static Valor avaliarIncDec(No *no) {
    Simbolo *s = buscar(no->nome, NULL);
    Valor antes = s->valor, depois;

    calcular(no->op, antes, valorInt(1), &depois);
    s->valor = converter(depois, s->tipo);

    return no->prefixo ? s->valor : antes;
}

/* ---------- printf ---------- */

/* cada "%..." vira uma chamada ao printf de C so com aquela especificacao */
static Valor executarPrintf(No *chamada) {
    No *arg = chamada->filho[0];
    const char *p = arg->nome;
    int impressos = 0;

    for (arg = arg->prox; *p != '\0'; ) {
        char formato[MAX_FORMATO + 1];
        int n;
        Valor v;

        if (*p != '%')    { putchar(*p);  impressos++; p += 1; continue; }
        if (p[1] == '%')  { putchar('%'); impressos++; p += 2; continue; }

        n = tamanhoFormato(p);
        snprintf(formato, sizeof formato, "%.*s", n, p);
        p += n;

        v = avaliar(arg);
        arg = arg->prox;

        if (formato[n - 1] == 'f') impressos += printf(formato, comoFloat(v));
        else                       impressos += printf(formato, converter(v, TIPO_INT).i);
    }

    for (; arg != NULL; arg = arg->prox) avaliar(arg);
    return valorInt(impressos);
}

/* ---------- avaliacao ---------- */

static Valor avaliar(No *no) {
    Simbolo *s;
    Valor v;

    switch (no->tipo) {
    case NO_INT:
        return valorInt(no->valor_int);

    case NO_FLOAT:
        return valorFloat(no->valor_float);

    case NO_VAR:
        return buscar(no->nome, NULL)->valor;

    case NO_BINARIO:
        return avaliarBinario(no);

    case NO_UNARIO:
        return calcularUnario(no->op, avaliar(no->filho[0]));

    case NO_ATRIB:
        v = avaliar(no->filho[0]);
        s = buscar(no->nome, NULL);
        s->valor = converter(v, s->tipo);
        return s->valor;

    case NO_INCDEC:
        return avaliarIncDec(no);

    case NO_CHAMADA:            /* a unica funcao que passa pela semantica */
        return executarPrintf(no);

    default:
        erroExecucao(no->linha, "no de tipo %d nao e uma expressao", no->tipo);
        interrompido = 1;
        return valorInt(0);
    }
}

/* ---------- comandos ---------- */

static void executar(No *lista);

/* a variavel entra na tabela antes do valor inicial ser calculado, como em C */
static void declarar(No *no) {
    Simbolo *s = malloc(sizeof(Simbolo));

    if (s == NULL) {
        perror("sem memoria para a tabela de simbolos");
        exit(1);
    }
    s->nome = no->nome;
    s->tipo = no->tipo_var;
    s->valor = converter(valorInt(0), no->tipo_var);
    s->prox = tabela;
    tabela = s;

    if (no->filho[0] != NULL) s->valor = converter(avaliar(no->filho[0]), no->tipo_var);
}

/* um comando que e so uma conta ("2 + 3 * 4;") mostra o resultado */
static void executarExpressao(No *expr) {
    Valor v = avaliar(expr);

    if (expr->tipo == NO_ATRIB || expr->tipo == NO_INCDEC || expr->tipo == NO_CHAMADA) return;
    if (v.tipo == TIPO_FLOAT) printf("Resultado: %f\n", v.f);
    else                      printf("Resultado: %d\n", v.i);
}

static void executarEmEscopo(No *lista) {
    Simbolo *escopo_de_fora = abrirEscopo();

    executar(lista);
    fecharEscopo(escopo_de_fora);
}

/* ---------- lacos ---------- */

static int lacoTerminou(void) {
    int parou = (sinal == SINAL_BREAK) || interrompido;

    sinal = SEM_SINAL;
    return parou;
}

static void executarWhile(No *no) {
    while (verdadeiro(avaliar(no->filho[0]))) {
        executarEmEscopo(no->filho[1]);
        if (lacoTerminou()) break;
    }
}

/* o corpo roda antes do primeiro teste; continue pula para a condicao */
static void executarDoWhile(No *no) {
    do {
        executarEmEscopo(no->filho[1]);
        if (lacoTerminou()) break;
    } while (verdadeiro(avaliar(no->filho[0])));
}

static void executarFor(No *no) {
    No *inicio = no->filho[0], *condicao = no->filho[1], *passo = no->filho[2];
    Simbolo *escopo_de_fora = abrirEscopo();

    if (inicio != NULL && inicio->tipo == NO_DECL) executar(inicio);
    else if (inicio != NULL)                       avaliar(inicio);

    while (condicao == NULL || verdadeiro(avaliar(condicao))) {
        executarEmEscopo(no->filho[3]);
        if (lacoTerminou()) break;
        if (passo != NULL) avaliar(passo);
    }

    fecharEscopo(escopo_de_fora);
}

/* ---------- execucao ---------- */

static void executarComando(No *no) {
    switch (no->tipo) {
    case NO_DECL:
        declarar(no);
        break;

    case NO_EXPR_CMD:
        executarExpressao(no->filho[0]);
        break;

    case NO_BLOCO:
        executarEmEscopo(no->filho[0]);
        break;

    case NO_IF:
        if (verdadeiro(avaliar(no->filho[0]))) executarEmEscopo(no->filho[1]);
        else                                   executarEmEscopo(no->filho[2]);
        break;

    case NO_WHILE:
        executarWhile(no);
        break;

    case NO_DO_WHILE:
        executarDoWhile(no);
        break;

    case NO_FOR:
        executarFor(no);
        break;

    case NO_BREAK:
        sinal = SINAL_BREAK;
        break;

    case NO_CONTINUE:
        sinal = SINAL_CONTINUE;
        break;

    case NO_RETURN:
        if (no->filho[0] != NULL) avaliar(no->filho[0]);
        interrompido = 1;
        break;

    default:
        erroExecucao(no->linha, "no de tipo %d nao e um comando", no->tipo);
        interrompido = 1;
        break;
    }
}

static void executar(No *lista) {
    for (No *no = lista; no != NULL && !interrompido && sinal == SEM_SINAL; no = no->prox)
        executarComando(no);
}

int interpretar(No *programa) {
    num_erros_execucao = 0;
    interrompido = 0;
    sinal = SEM_SINAL;

    executar(programa);

    desempilharAte(NULL);
    inicio_escopo = NULL;
    return num_erros_execucao;
}