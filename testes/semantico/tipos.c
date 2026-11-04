// o tipo de cada expressao e conhecido antes de executar
float f = 1.5;
int i = 3;
char c = 'x';

i % 2;
c % 2;
f % 2;
i % f;
(i + f) % 2;
(i < f) % 2;        // comparacao vale int: pode
-f % 2;
f++ % 2;
i = "texto";
sqrt(4.0);
f %= 2;
i %= f;
