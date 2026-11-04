// a semantica abre e fecha escopos como a execucao
int x = 1;
{
    int x = 2;
    { int x = 3; printf("%d ", x); }
    printf("%d ", x);
}
printf("%d\n", x);

if (x) { int y = 1; printf("%d ", y); } else { int y = 2; printf("%d ", y); }
while (x < 3) { int y = x; x++; printf("%d ", y); }
for (int y = 0; y < 2; y++) { int x = y * 10; printf("%d ", x); }
int y = 9;
printf("%d\n", y);

int w = 5;
{ int w = 2 * w; printf("%d\n", w); }   // como em C, o w da direita ja e o novo
