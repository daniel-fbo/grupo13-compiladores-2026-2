#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantico.h"

/* ---------- estado ---------- */

typedef struct Simbolo {
    const char *nome;
    Tipo tipo;
    int tem_valor;      /* ja recebeu valor (na declaracao ou numa atribuicao) */
    int avisado;        /* ja houve aviso de uso sem valor */
    struct Simbolo *prox;
} Simbolo;

static Simbolo *tabela = NULL;          /* pilha: o topo e o ultimo declarado */
static Simbolo *inicio_escopo = NULL;   /* onde comeca o escopo atual */
static int profundidade_laco = 0;       /* em quantos lacos o comando atual esta */
static int num_erros_semanticos = 0;

static void mensagem(const char *tipo, int linha, const char *formato, va_list args) {
    fprintf(stderr, "%s na linha %d: ", tipo, linha);
    vfprintf(stderr, formato, args);
    fprintf(stderr, "\n");
}

static void erroSemantico(int linha, const char *formato, ...) {
    va_list args;

    va_start(args, formato);
    mensagem("Erro semantico", linha, formato, args);
    va_end(args);
    num_erros_semanticos++;
}

static void aviso(int linha, const char *formato, ...) {
    va_list args;

    va_start(args, formato);
    mensagem("Aviso", linha, formato, args);
    va_end(args);
}

/* ---------- tabela de simbolos ---------- */

static Simbolo *buscar(const char *nome, Simbolo *ate) {
    for (Simbolo *s = tabela; s != ate; s = s->prox)
        if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

static Simbolo *variavelDe(No *no) {
    Simbolo *s = buscar(no->nome, NULL);

    if (s == NULL) erroSemantico(no->linha, "variavel '%s' nao foi declarada", no->nome);
    return s;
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

/* numa conta, um char vira int */
static Tipo tipoDoValor(Tipo t) {
    return t == TIPO_FLOAT ? TIPO_FLOAT : TIPO_INT;
}

static Tipo analisarExpr(No *no);

int tamanhoFormato(const char *p) {
    size_t n = 1 + strspn(p + 1, "-+ 0123456789.");

    if (n >= MAX_FORMATO || p[n] == '\0' || strchr("difc", p[n]) == NULL) return 0;
    return (int)n + 1;
}

static void analisarPrintf(No *chamada) {
    No *arg = chamada->filho[0];
    const char *p;

    if (arg == NULL || arg->tipo != NO_STRING) {
        erroSemantico(chamada->linha, "o primeiro argumento do printf tem que ser uma string");
        for (; arg != NULL; arg = arg->prox) analisarExpr(arg);
        return;
    }
    p = arg->nome;
    arg = arg->prox;

    while ((p = strchr(p, '%')) != NULL) {
        int n;
        char conversao;
        Tipo t;

        if (p[1] == '%') { p += 2; continue; }

        n = tamanhoFormato(p);
        if (n == 0) {
            erroSemantico(chamada->linha, "formato invalido no printf (use %%d, %%i, %%f, %%c ou %%%%)");
            break;
        }
        conversao = p[n - 1];
        if (arg == NULL) {
            erroSemantico(chamada->linha, "falta um argumento para o '%.*s' do printf", n, p);
            break;
        }
        t = analisarExpr(arg);
        if (conversao == 'f' && t != TIPO_FLOAT)
            aviso(arg->linha, "o '%.*s' do printf recebe um int (vai ser convertido para float)", n, p);
        else if (conversao != 'f' && t == TIPO_FLOAT)
            aviso(arg->linha, "o '%.*s' do printf recebe um float (vai ser convertido para int)", n, p);
        arg = arg->prox;
        p += n;
    }

    if (p == NULL && arg != NULL)
        aviso(arg->linha, "o printf recebeu argumentos a mais (sao calculados e ignorados)");
    for (; arg != NULL; arg = arg->prox) analisarExpr(arg);
}

static Tipo analisarBinario(No *no) {
    Tipo a = analisarExpr(no->filho[0]);
    Tipo b = analisarExpr(no->filho[1]);

    switch (no->op) {
    case OP_SOMA: case OP_SUB: case OP_MUL: case OP_DIV:
        return a == TIPO_FLOAT || b == TIPO_FLOAT ? TIPO_FLOAT : TIPO_INT;
    case OP_MOD:
        if (a == TIPO_FLOAT || b == TIPO_FLOAT)
            erroSemantico(no->linha, "o operador '%%' so aceita numeros inteiros");
        return TIPO_INT;
    default:                    /* comparacoes e operadores logicos */
        return TIPO_INT;
    }
}

/* le a variavel: avisa uma vez se ela ainda nao recebeu valor */
static Tipo lerVariavel(No *no) {
    Simbolo *s = variavelDe(no);

    if (s == NULL) return TIPO_INT;
    if (!s->tem_valor && !s->avisado) {
        aviso(no->linha, "variavel '%s' usada antes de receber valor (vale 0)", no->nome);
        s->avisado = 1;
    }
    return tipoDoValor(s->tipo);
}

static Tipo escreverVariavel(No *no) {
    Simbolo *s = variavelDe(no);

    if (s == NULL) return TIPO_INT;
    s->tem_valor = 1;
    return tipoDoValor(s->tipo);
}

/* ++ e -- leem e escrevem a mesma variavel */
static Tipo lerEEscrever(No *no) {
    Tipo t = lerVariavel(no);

    if (buscar(no->nome, NULL) != NULL) escreverVariavel(no);
    return t;
}

/* devolve o tipo do resultado e o anota no proprio no */
static Tipo analisarExpr(No *no) {
    Tipo t = TIPO_INT;

    switch (no->tipo) {
    case NO_INT:
        break;

    case NO_FLOAT:
        t = TIPO_FLOAT;
        break;

    case NO_STRING:
        erroSemantico(no->linha, "uma string so pode aparecer como texto do printf");
        break;

    case NO_VAR:
        t = lerVariavel(no);
        break;

    case NO_BINARIO:
        t = analisarBinario(no);
        break;

    case NO_UNARIO:
        t = analisarExpr(no->filho[0]);
        if (no->op == OP_NAO) t = TIPO_INT;
        break;

    case NO_ATRIB:
        analisarExpr(no->filho[0]);
        t = escreverVariavel(no);
        break;

    case NO_INCDEC:
        t = lerEEscrever(no);
        break;

    case NO_CHAMADA:
        if (strcmp(no->nome, "printf") == 0) {
            analisarPrintf(no);
        } else {
            erroSemantico(no->linha, "a funcao '%s' nao existe (a linguagem so tem printf)", no->nome);
            for (No *arg = no->filho[0]; arg != NULL; arg = arg->prox) analisarExpr(arg);
        }
        break;

    default:
        erroSemantico(no->linha, "no de tipo %d nao e uma expressao", no->tipo);
        break;
    }

    no->tipo_var = t;
    return t;
}

/* ---------- comandos ---------- */

static void analisarLista(No *lista);

/* como em C, a variavel ja existe dentro do proprio valor inicial:
   em "int x = x + 1;" o x da direita e o novo, ainda sem valor */
static void declarar(No *no) {
    Simbolo *s;

    if (buscar(no->nome, inicio_escopo) != NULL) {
        erroSemantico(no->linha, "variavel '%s' ja foi declarada neste escopo", no->nome);
        if (no->filho[0] != NULL) analisarExpr(no->filho[0]);
        return;
    }

    s = calloc(1, sizeof(Simbolo));
    if (s == NULL) {
        perror("sem memoria para a tabela de simbolos");
        exit(1);
    }
    s->nome = no->nome;
    s->tipo = no->tipo_var;
    s->prox = tabela;
    tabela = s;

    if (no->filho[0] != NULL) {
        analisarExpr(no->filho[0]);
        s->tem_valor = 1;
    }
}

static void analisarEmEscopo(No *lista) {
    Simbolo *escopo_de_fora = abrirEscopo();

    analisarLista(lista);
    fecharEscopo(escopo_de_fora);
}

static void analisarOpcional(No *expr) {
    if (expr != NULL) analisarExpr(expr);
}

static void analisarCorpoDeLaco(No *corpo) {
    profundidade_laco++;
    analisarEmEscopo(corpo);
    profundidade_laco--;
}

static void analisarComando(No *no) {
    Simbolo *escopo_de_fora;

    switch (no->tipo) {
    case NO_DECL:
        declarar(no);
        break;

    case NO_EXPR_CMD:
        analisarExpr(no->filho[0]);
        break;

    case NO_BLOCO:
        analisarEmEscopo(no->filho[0]);
        break;

    case NO_IF:
        analisarExpr(no->filho[0]);
        analisarEmEscopo(no->filho[1]);
        analisarEmEscopo(no->filho[2]);
        break;

    case NO_WHILE:
        analisarExpr(no->filho[0]);
        analisarCorpoDeLaco(no->filho[1]);
        break;

    case NO_DO_WHILE:           /* o corpo vem antes da condicao */
        analisarCorpoDeLaco(no->filho[1]);
        analisarExpr(no->filho[0]);
        break;

    case NO_FOR:                /* o 'int i' do for vive no escopo do proprio for */
        escopo_de_fora = abrirEscopo();
        if (no->filho[0] != NULL && no->filho[0]->tipo == NO_DECL) analisarLista(no->filho[0]);
        else                                                        analisarOpcional(no->filho[0]);
        analisarOpcional(no->filho[1]);
        analisarCorpoDeLaco(no->filho[3]);
        analisarOpcional(no->filho[2]);
        fecharEscopo(escopo_de_fora);
        break;

    case NO_RETURN:
        analisarOpcional(no->filho[0]);
        break;

    case NO_BREAK:
    case NO_CONTINUE:
        if (profundidade_laco == 0)
            erroSemantico(no->linha, "'%s' fora de um laco", no->tipo == NO_BREAK ? "break" : "continue");
        break;

    default:
        erroSemantico(no->linha, "no de tipo %d nao e um comando", no->tipo);
        break;
    }
}

static void analisarLista(No *lista) {
    for (No *no = lista; no != NULL; no = no->prox) analisarComando(no);
}

int analisar(No *programa) {
    num_erros_semanticos = 0;
    profundidade_laco = 0;

    analisarLista(programa);

    desempilharAte(NULL);
    inicio_escopo = NULL;
    return num_erros_semanticos;
}
