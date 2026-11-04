// && e || so avaliam o lado direito quando precisam
int x = 0;

if (0 && x++) { }
if (1 || x++) { }
printf("x=%d\n", x);

if (1 && x++ >= 0) { }
if (0 || x++ >= 0) { }
printf("x=%d\n", x);

int d = 0;
if (d != 0 && 10 / d > 1) printf("nao imprime\n");
printf("sem divisao por zero\n");
