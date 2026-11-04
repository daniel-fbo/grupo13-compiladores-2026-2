#include <stdio.h>
#include <string.h>
#include "ast.h"
#include "semantico.h"
#include "otimizador.h"
#include "interpretador.h"

/* definidos no analisadorSintatico.y e no analisadorLexico.l */
int yyparse(void);
extern FILE *yyin;
extern No *raiz;
extern int num_erros;

static void uso(FILE *saida) {
    fprintf(saida,
            "uso: interpretador [opcoes] [arquivo.c]\n"
            "sem arquivo, le o programa da entrada padrao\n"
            "\n"
            "  -a, --arvore        mostra a arvore sintatica (com os tipos) em vez de executar\n"
            "  -s, --sem-otimizar  nao simplifica a arvore antes de executar\n"
            "  -h, --ajuda         mostra esta ajuda\n");
}

/* se a fase teve erro, mostra o total e encerra o programa com codigo 1 */
static int falhou(const char *nome, int erros, const char *fase) {
    if (erros == 0) return 0;
    fprintf(stderr, "%s: %d erro(s) %s\n", nome, erros, fase);
    return 1;
}

static int rodar(const char *nome, int mostrar_arvore, int otimizado) {
    yyparse();
    if (falhou(nome, num_erros, "encontrado(s)"))        return 1;
    if (falhou(nome, analisar(raiz), "semantico(s)"))    return 1;
    if (otimizado) raiz = otimizar(raiz);

    if (mostrar_arvore) {
        imprimirArvore(stdout, raiz);
        return 0;
    }

    num_erros = interpretar(raiz);
    fflush(stdout);
    return falhou(nome, num_erros, "de execucao");
}

int main(int argc, char *argv[]) {
    const char *nome = "entrada padrao";
    int mostrar_arvore = 0, otimizado = 1;
    int i, codigo;

    for (i = 1; i < argc && argv[i][0] == '-'; i++) {
        if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--arvore") == 0) {
            mostrar_arvore = 1;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--sem-otimizar") == 0) {
            otimizado = 0;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--ajuda") == 0) {
            uso(stdout);
            return 0;
        } else {
            fprintf(stderr, "opcao desconhecida: %s\n", argv[i]);
            uso(stderr);
            return 1;
        }
    }
    if (argc - i > 1) {
        uso(stderr);
        return 1;
    }

    if (i < argc) {
        nome = argv[i];
        yyin = fopen(nome, "r");
        if (yyin == NULL) {
            perror(nome);
            return 1;
        }
    }

    codigo = rodar(nome, mostrar_arvore, otimizado);

    if (yyin != NULL && yyin != stdin) fclose(yyin);
    liberarArvore(raiz);
    return codigo;
}
