#ifndef INTERPRETADOR_H
#define INTERPRETADOR_H

#include "ast.h"

/* Executa a lista de comandos. Devolve o numero de erros de execucao. */
int interpretar(No *programa);

#endif
