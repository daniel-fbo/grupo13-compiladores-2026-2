// lacos aninhados com break e continue
for (int i = 0; i < 4; i++) {
    if (i == 1) continue;
    for (int j = 0; j < 4; j++) {
        if (j > i) break;
        printf("(%d,%d) ", i, j);
    }
}
printf("\n");

int n = 0;
while (1) {
    n++;
    if (n % 2) continue;
    if (n > 6) break;
    printf("%d ", n);
}
printf("\n");

int k;
for (k = 0; k < 3; k++) { }
printf("k=%d\n", k);
