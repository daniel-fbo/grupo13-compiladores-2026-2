// do-while: o corpo roda antes do primeiro teste
int i = 10;
do {
    printf("rodou com i=%d\n", i);
} while (i < 5);

int n = 0;
do {
    n++;
    if (n == 2) continue;   // pula para a condicao
    if (n == 5) break;
    printf("%d ", n);
} while (n < 10);
printf("\n");

do printf("sem chaves\n"); while (0);

int soma = 0, k = 1;
do soma += k++; while (k <= 4);
printf("soma=%d\n", soma);
