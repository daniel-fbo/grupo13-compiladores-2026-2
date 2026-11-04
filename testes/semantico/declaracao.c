// com erro semantico o programa nao e executado: este printf nao aparece
printf("nao deveria aparecer\n");

x = 1;
printf("%d\n", y + 1);
z++;

int a = 1;
int a = 2;
float a;
{
    int a = 3;      // outro escopo: pode
}
for (int i = 0; i < 2; i++) { }
i = 5;              // o i do for ja sumiu
{ int interno = 1; }
interno = 2;
