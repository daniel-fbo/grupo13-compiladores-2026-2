#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "ast.h"

/* Percorre a arvore antes da execucao: confere declaracoes, escopos, tipos e
   chamadas de printf, e anota em cada expressao o tipo do seu resultado.
   Devolve o numero de erros semanticos (os avisos nao contam). */
int analisar(No *programa);

/* Tamanho da especificacao de formato que comeca no '%' de p ("%5d" -> 3),
   ou 0 se ela nao for valida ou passar de MAX_FORMATO caracteres.
   O "%%" e tratado a parte por quem chama. */
#define MAX_FORMATO 16
int tamanhoFormato(const char *p);

#endif
