// opcoes: -a
// dobra de constantes: contas so com constantes ja chegam prontas na execucao
int x = 2 + 3 * 4;
float f = 1.5 * 2 + 1;
int neg = -(7 - 10);
int cmp = 3 < 5 && 2 != 2;
int e = 0 && x;             // && com 0 a esquerda nem olha o lado direito
int ou = 1 || x++;          // o x++ nunca roda, entao some
int meio = x * (4 / 2);     // so a parte constante e dobrada
int div = 8 / 0;            // daria erro: fica para a execucao
int c = 'a' + 1;
printf("%d\n", 10 % 3 + x);
