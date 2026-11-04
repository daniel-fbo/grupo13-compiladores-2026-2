// a versao otimizada faz exatamente o mesmo que a original
int x = 3;
printf("%d %d %.2f\n", 2 + 3 * 4, -(5 - 8) * x, 7 / 2.0);
printf("%d %d %d\n", 1 && 0, 0 || 3, !(2 == 2));
if (1) printf("ramo do if\n"); else printf("nao\n");
if (0) printf("nao\n"); else printf("ramo do else\n");
while (0) printf("nao\n");
for (int i = 0; i < 2; i++) { if (1) { int x = i * 10; printf("%d ", x); } }
printf("x=%d\n", x);
2147483647 + 1;             // estouro dobrado da a volta igual a execucao
8 / 0;                      // nao e dobrado: o erro aparece na execucao
printf("fim\n");
