#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* ---------- alocacao ---------- */

static void *exigir(void *ponteiro) {
    if (ponteiro == NULL) {
        perror("sem memoria para a arvore sintatica");
        exit(1);
    }
    return ponteiro;
}

No *novoNo(TipoNo tipo, int linha, No *f0, No *f1, No *f2, No *f3) {
    No *no = exigir(calloc(1, sizeof(No)));

    no->tipo = tipo;
    no->linha = linha;
    no->filho[0] = f0;
    no->filho[1] = f1;
    no->filho[2] = f2;
    no->filho[3] = f3;
    return no;
}

static No *novoNoComNome(TipoNo tipo, int linha, char *nome, No *filho) {
    No *no = novoNo(tipo, linha, filho, NULL, NULL, NULL);

    no->nome = nome;
    return no;
}

/* ---------- expressoes ---------- */

No *novoInt(int linha, int valor) {
    No *no = novoNo(NO_INT, linha, NULL, NULL, NULL, NULL);

    no->valor_int = valor;
    return no;
}

No *novoFloat(int linha, float valor) {
    No *no = novoNo(NO_FLOAT, linha, NULL, NULL, NULL, NULL);

    no->valor_float = valor;
    return no;
}

No *novoString(int linha, char *texto) {
    return novoNoComNome(NO_STRING, linha, texto, NULL);
}

No *novoVar(int linha, char *nome) {
    return novoNoComNome(NO_VAR, linha, nome, NULL);
}

No *novoBinario(int linha, Operador op, No *esquerda, No *direita) {
    No *no = novoNo(NO_BINARIO, linha, esquerda, direita, NULL, NULL);

    no->op = op;
    return no;
}

No *novoUnario(int linha, Operador op, No *operando) {
    No *no = novoNo(NO_UNARIO, linha, operando, NULL, NULL, NULL);

    no->op = op;
    return no;
}

No *novoAtrib(int linha, char *nome, No *valor) {
    return novoNoComNome(NO_ATRIB, linha, nome, valor);
}

/* "x += valor" entra na arvore como "x = x + valor" */
No *novoAtribComposta(int linha, char *nome, Operador op, No *valor) {
    No *variavel = novoVar(linha, exigir(strdup(nome)));

    return novoAtrib(linha, nome, novoBinario(linha, op, variavel, valor));
}

No *novoIncDec(int linha, char *nome, Operador op, int prefixo) {
    No *no = novoNoComNome(NO_INCDEC, linha, nome, NULL);

    no->op = op;
    no->prefixo = prefixo;
    return no;
}

No *novoChamada(int linha, char *nome, No *argumentos) {
    return novoNoComNome(NO_CHAMADA, linha, nome, argumentos);
}

/* ---------- comandos ---------- */

No *novoDecl(int linha, char *nome, No *valor_inicial) {
    return novoNoComNome(NO_DECL, linha, nome, valor_inicial);
}

/* ---------- listas ---------- */

No *anexar(No *lista, No *no) {
    No *ultimo = lista;

    if (lista == NULL) return no;
    while (ultimo->prox != NULL) ultimo = ultimo->prox;
    ultimo->prox = no;
    return lista;
}

/* ---------- impressao (opcao -a) ---------- */

static const char *NOME_TIPO[] = { "int", "float", "char" };

static const char *SIMBOLO_OP[] = {
    "+", "-", "*", "/", "%",
    "==", "!=", "<", ">", "<=", ">=",
    "&&", "||",
    "-", "!"
};

static void imprimirTexto(FILE *saida, const char *texto) {
    fputc('"', saida);
    for (const char *c = texto; *c != '\0'; c++) {
        switch (*c) {
        case '\n': fputs("\\n", saida);  break;
        case '\t': fputs("\\t", saida);  break;
        case '"':  fputs("\\\"", saida); break;
        case '\\': fputs("\\\\", saida); break;
        default:   fputc(*c, saida);     break;
        }
    }
    fputc('"', saida);
}

static void imprimirNo(FILE *saida, No *no, int nivel, const char *papel);

static void imprimirLista(FILE *saida, No *lista, int nivel, const char *papel) {
    for (No *no = lista; no != NULL; no = no->prox) imprimirNo(saida, no, nivel, papel);
}

/* um filho com papel ("cond:", "corpo:") ou, se for NULL, a marca de vazio */
static void imprimirFilho(FILE *saida, No *filho, int nivel, const char *papel) {
    if (filho != NULL) imprimirLista(saida, filho, nivel, papel);
    else               fprintf(saida, "%4s  %*s%s (vazio)\n", "", 2 * nivel, "", papel);
}

/* uma linha por no: "linha  <recuo>[papel] descricao", e os filhos mais para dentro */
static void imprimirNo(FILE *saida, No *no, int nivel, const char *papel) {
    const char *tipo = NOME_TIPO[no->tipo_var];

    fprintf(saida, "%4d  %*s", no->linha, 2 * nivel, "");
    if (papel != NULL) fprintf(saida, "%s ", papel);

    switch (no->tipo) {
    case NO_INT:      fprintf(saida, "int %d\n", no->valor_int); break;
    case NO_FLOAT:    fprintf(saida, "float %g\n", no->valor_float); break;
    case NO_STRING:   fputs("string ", saida); imprimirTexto(saida, no->nome); fputc('\n', saida); break;
    case NO_VAR:      fprintf(saida, "var %s : %s\n", no->nome, tipo); break;
    case NO_BINARIO:  fprintf(saida, "binario %s : %s\n", SIMBOLO_OP[no->op], tipo); break;
    case NO_UNARIO:   fprintf(saida, "unario %s : %s\n", SIMBOLO_OP[no->op], tipo); break;
    case NO_ATRIB:    fprintf(saida, "atrib %s : %s\n", no->nome, tipo); break;
    case NO_CHAMADA:  fprintf(saida, "chamada %s : %s\n", no->nome, tipo); break;
    case NO_DECL:     fprintf(saida, "decl %s %s\n", tipo, no->nome); break;
    case NO_EXPR_CMD: fputs("expr\n", saida); break;
    case NO_BLOCO:    fputs("bloco\n", saida); break;
    case NO_IF:       fputs("if\n", saida); break;
    case NO_WHILE:    fputs("while\n", saida); break;
    case NO_DO_WHILE: fputs("do-while\n", saida); break;
    case NO_FOR:      fputs("for\n", saida); break;
    case NO_BREAK:    fputs("break\n", saida); break;
    case NO_CONTINUE: fputs("continue\n", saida); break;
    case NO_RETURN:   fputs("return\n", saida); break;
    case NO_INCDEC: {
        const char *op = no->op == OP_SOMA ? "++" : "--";

        fprintf(saida, "incdec %s%s%s : %s\n", no->prefixo ? op : "", no->nome,
                no->prefixo ? "" : op, tipo);
        break;
    }
    }

    nivel++;
    switch (no->tipo) {
    case NO_IF:
        imprimirFilho(saida, no->filho[0], nivel, "cond:");
        imprimirFilho(saida, no->filho[1], nivel, "entao:");
        if (no->filho[2] != NULL) imprimirFilho(saida, no->filho[2], nivel, "senao:");
        break;
    case NO_WHILE:
        imprimirFilho(saida, no->filho[0], nivel, "cond:");
        imprimirFilho(saida, no->filho[1], nivel, "corpo:");
        break;
    case NO_DO_WHILE:
        imprimirFilho(saida, no->filho[1], nivel, "corpo:");
        imprimirFilho(saida, no->filho[0], nivel, "cond:");
        break;
    case NO_FOR:
        imprimirFilho(saida, no->filho[0], nivel, "inicio:");
        imprimirFilho(saida, no->filho[1], nivel, "cond:");
        imprimirFilho(saida, no->filho[2], nivel, "passo:");
        imprimirFilho(saida, no->filho[3], nivel, "corpo:");
        break;
    default:            /* demais nos: filhos em ordem, listas inteiras */
        for (int i = 0; i < MAX_FILHOS; i++) imprimirLista(saida, no->filho[i], nivel, NULL);
        break;
    }
}

void imprimirArvore(FILE *saida, No *lista) {
    imprimirLista(saida, lista, 0, NULL);
}

/* ---------- liberacao ---------- */

void liberarArvore(No *no) {
    while (no != NULL) {
        No *prox = no->prox;

        for (int i = 0; i < MAX_FILHOS; i++) liberarArvore(no->filho[i]);
        free(no->nome);
        free(no);
        no = prox;
    }
}
