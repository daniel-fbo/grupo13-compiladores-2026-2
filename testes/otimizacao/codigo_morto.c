// opcoes: -a
// codigo que nunca roda e removido da arvore
int x = 1;
if (1) x = 2; else x = 3;
if (0) x = 4;
if (2 > 3) { x = 5; } else { int y = 6; x = y; }
while (0) x = 7;
while (1 - 1) { x = 8; }
for (int i = 0; i < 3; i++) {
    if (i == 1) {
        continue;
        x = 9;              // depois do continue
    }
    break;
    x = 10;                 // depois do break
}
return 0;
printf("depois do return\n");
