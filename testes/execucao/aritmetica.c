// int, float e char misturados como em C
int i = 7;
float f = 2.0;
char c = 'a';

printf("%d %d %d\n", i / 2, i % 3, -i / 2);
printf("%.2f %.2f\n", i / f, i + 0.5);
printf("%d %c\n", c + 1, c + 1);

int t = 9.99;
char estreito = 300;
float de_int = 7 / 2;
printf("%d %d %.1f\n", t, estreito, de_int);
