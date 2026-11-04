// avisos nao impedem a execucao
int sem_valor;
printf("%d\n", sem_valor);      // usada antes de receber valor
printf("%d\n", sem_valor);      // o aviso aparece uma vez so

float f = 2.5;
int i = 7;
printf("%d\n", f);              // float num %d
printf("%f\n", i);              // int num %f
printf("%d\n", 1, 2);           // argumento a mais

int depois;
depois = 4;
printf("%d\n", depois);         // recebeu valor antes: sem aviso
