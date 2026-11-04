// com erro semantico o programa nao e executado: este printf nao aparece
// a analise semantica percorre a arvore inteira e mostra todos de uma vez
printf("nao deveria aparecer\n");

// variavel usada sem ter sido declarada
x = 5;
printf("%d\n", y);

// variavel declarada duas vezes no mesmo escopo
int a = 1;
int a = 2;

// a variavel de um bloco some no '}'
{
    int temporaria = 1;
}
temporaria = 2;

// o '%' so aceita inteiros
float f = 5.5;
f % 2;

// a unica funcao que existe e o printf
raiz(16);

// printf com argumento faltando, formato desconhecido e sem o texto
printf("%d\n");
printf("%s\n", 2);
printf(3);

// string fora do printf
a = "texto";

// break e continue so valem dentro de um laco
break;
if (a > 0) continue;

// avisos nao sao erros: so apontam algo suspeito
int sem_valor;
printf("%d\n", sem_valor);
printf("%d\n", f);
