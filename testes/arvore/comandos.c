// opcoes: -a -s
// cada tipo de no da arvore, com o tipo calculado pela semantica
int i = 1, j;
float f = 2.5;
char c = 'A';

j = i + 2 * 3;
f += i;
i++;
--j;
-f;
!(i < j) || c == 65;

if (i > 0) printf("%d\n", i); else { printf("nao\n"); }
while (i < 10) { i *= 2; if (i == 8) continue; }
for (int k = 0; k < 3; k++) { if (k) break; }
for (;;) break;
do i--; while (i > 0);
;
return 0;
