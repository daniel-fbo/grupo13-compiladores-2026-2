// erros de execucao dependem dos valores: a expressao vale 0 e o programa continua
int a = 10;
int zero = 0;

printf("%d\n", a / zero);
printf("%d\n", a % zero);
a /= zero;
float f = 1.0 / zero;
printf("divisao float por zero nao e erro: %f\n", f);
int menor = -2147483647 - 1;
printf("%d\n", menor / -1);
printf("fim, a=%d\n", a);
