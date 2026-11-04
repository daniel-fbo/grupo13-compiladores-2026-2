// precedencia, associatividade e o else pendurado
printf("%d\n", 2 + 3 * 4);
printf("%d\n", 10 - 4 - 3);
printf("%d\n", 100 / 10 / 5);
printf("%d\n", -2 * -3);
printf("%d\n", 1 + 2 < 4 == 1);
printf("%d\n", 1 || 0 && 0);
printf("%d\n", !0 + 1);

int x = 5;
if (x > 0)
    if (x > 10) printf("grande\n");
    else printf("o else e do if de dentro\n");

int a, b, c;
a = b = c = 4;
printf("%d %d %d\n", a, b, c);
