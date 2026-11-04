// erro de execucao depende dos valores, entao so aparece rodando o programa:
// a expressao com erro vale 0 e o programa continua
printf("comecou\n");

int zero = 0;

// divisao e resto por zero
8 / zero;
8 % zero;

// o erro tambem aparece dentro de um laco, a cada volta
for (int i = 2; i >= 0; i--) {
    int r = 100 / i;
    printf("100 / %d = %d\n", i, r);
}

// divisao que nao cabe em um int
int menor = -2147483647 - 1;
menor / -1;

// em float, dividir por zero da infinito, como em C
printf("1.0 / 0 = %f\n", 1.0 / zero);

printf("chegou ao fim\n");
