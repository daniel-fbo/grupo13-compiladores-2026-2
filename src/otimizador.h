#ifndef OTIMIZADOR_H
#define OTIMIZADOR_H

#include "ast.h"

/* Simplifica a arvore ja conferida pela semantica, sem mudar o que o programa faz:
   - dobra de constantes: "2 + 3 * 4" vira 14, "-(1.5)" vira -1.5, "0 && x" vira 0;
   - codigo morto: "if (1) A else B" vira so A, "while (0) ..." some, e o que vem
     depois de break, continue ou return no mesmo bloco e descartado.
   Uma conta que daria erro ("8 / 0") nao e dobrada: o erro aparece na execucao.
   Devolve a nova lista de comandos. */
No *otimizar(No *programa);

#endif
