# Estrutura do projeto

Guia do código do interpretador: o que cada arquivo faz, como as fases se ligam, e por
que tomamos cada decisão. Como compilar, rodar e demonstrar está no [README.md](README.md).

## Sumário

1. [Visão geral](#visão-geral)
2. [Analisador léxico](#srcanalisadorlexicol--analisador-léxico-flex)
3. [Analisador sintático e gramática](#srcanalisadorsintaticoy--analisador-sintático-bison)
4. [Árvore sintática](#srcasth-e-srcastc--árvore-sintática)
5. [Análise semântica](#srcsemanticoc--análise-semântica)
6. [Otimizador](#srcotimizadorc--otimizador)
7. [Valores e contas](#srcvalorc--valores-e-contas)
8. [Interpretador](#srcinterpretadorc--execução)
9. [main](#srcmainc--linha-de-comando)
10. [Erros por fase](#erros-por-fase)
11. [Testes](#testes)
12. [Makefile](#makefile)
13. [Decisões técnicas](#decisões-técnicas)
14. [Problemas encontrados e soluções](#problemas-encontrados-e-soluções)
15. [Planejamento das sprints](#planejamento-das-sprints)
16. [O que não existe](#o-que-não-existe)

---

## Visão geral

O projeto é um **interpretador**: lê o programa, monta uma árvore na memória e executa
percorrendo essa árvore, sem gerar código de máquina.

```
programa.c
   │
   ▼  analisadorLexico.l     texto → tokens
   ▼  analisadorSintatico.y  tokens → AST
   ▼  semantico.c            confere a AST e anota o tipo de cada expressão
   ▼  otimizador.c           simplifica a AST (desligável com -s)
   ▼  interpretador.c        executa a AST
```

`main.c` chama as fases em ordem e para na primeira que tiver erro.

```
.
├── Makefile               build, demonstração e testes
├── README.md              visão geral e uso
├── ESTRUTURA.md           este guia
├── src/
│   ├── analisadorLexico.l     Flex: tokens
│   ├── analisadorSintatico.y  Bison: gramática e montagem da AST
│   ├── ast.h / ast.c          nós da árvore, construção, impressão (-a), liberação
│   ├── semantico.h / .c       tabela de símbolos, escopos, tipos, printf
│   ├── otimizador.h / .c      dobra de constantes e código morto
│   ├── valor.h / .c           o tipo Valor e as contas (usado por otimizador e execução)
│   ├── interpretador.h / .c   execução
│   └── main.c                 opções de linha de comando e encadeamento das fases
├── exemplos/              um programa por recurso, mais erros/ com um por fase
└── testes/
    ├── rodar.sh           make testes
    ├── conferir_gcc.sh    make conferir
    └── lexico/ sintatico/ semantico/ execucao/ arvore/ otimizacao/
                           cada caso.c com o seu caso.esperado
```

---

## `src/analisadorLexico.l` — analisador léxico (Flex)

Quebra o texto em **tokens**, as menores unidades com significado (`if`, `123`, `+`, `;`).
Três seções separadas por `%%`: definições (includes, funções auxiliares e apelidos de
regex como `DIGIT`, `ID`, `FLOATNUM`), regras (*padrão → ação*, quase sempre
`return TOKEN;`) e código auxiliar (vazia).

**A ordem das regras importa.** Em empate de tamanho, o Flex escolhe a regra que aparece
primeiro. Por isso as palavras-chave vêm antes de `{ID}` (senão `if` viraria um
identificador) e os operadores de dois caracteres antes dos de um (senão `==` viraria
dois `=`).

**Valores.** Quando o token carrega um valor, ele vai em `yylval` antes do `return`.
Os escapes já são resolvidos aqui: `'\n'` chega ao parser valendo 10, e uma string chega
sem aspas e com `\n`, `\t`, `\"`, `\\` trocados pelo caractere de verdade. Inteiros são
lidos com `strtoll(texto, &fim, 0)`, que entende `0x1F` (hexadecimal) e `017` (octal)
como em C; se sobrar algo (`09`), o número é inválido.

**Linhas.** `linha` conta as quebras de linha e a macro `YY_USER_ACTION` a copia para
`yylloc` a cada token: é o `@1.first_line` que o parser usa. O bloco `%{ %}` no começo das
regras guarda em `linha_anterior` a linha do token anterior, para o parser apontar um `;`
esquecido na linha em que ele faltou. O comentário de bloco usa o estado exclusivo
`COMENTARIO`, que continua contando linhas e guarda onde o comentário abriu.

`printf` **não** é palavra-chave: chega ao parser como `ID`, e a semântica o reconhece
pelo nome.

### Lexemas

| Categoria | Lexemas |
|:---|:---|
| Palavras-chave | `int` `float` `char` `void` `if` `else` `while` `do` `for` `return` `break` `continue` |
| Aritméticos | `+` `-` `*` `/` `%` `++` `--` |
| Relacionais | `==` `!=` `<` `>` `<=` `>=` |
| Lógicos | `&&` `\|\|` `!` |
| Atribuição | `=` `+=` `-=` `*=` `/=` `%=` |
| Pontuação | `(` `)` `{` `}` `[` `]` `,` `;` |
| Comentários (descartados) | `// ...` e `/* ... */` |

| Padrão | Exemplos | Token |
|:---|:---|:---|
| `[a-zA-Z_][a-zA-Z0-9_]*` | `x`, `_total`, `printf` | `ID` |
| decimal, `0x` + hexadecimal, `0` + octal | `42`, `0x2A`, `052` | `INTNUM_LIT` |
| dígitos com `.` e/ou expoente | `2.5`, `.5`, `5.`, `1e3`, `2.5e-2` | `FLOATNUM_LIT` |
| um caractere entre `'`, aceita escape | `'a'`, `'\n'`, `'\''` | `CHARNUM_LIT` |
| texto entre `"` na mesma linha, aceita escapes | `"oi\n"` | `STRING_LIT` |

`void`, `[` e `]` são reconhecidos mas nenhuma regra da gramática os aceita: geram um
erro sintático claro em vez de "caractere inválido".

---

## `src/analisadorSintatico.y` — analisador sintático (Bison)

Recebe os tokens, verifica se formam um programa válido e **monta a AST**. As ações não
executam nada, só criam nós:

```c
operacao PLUS operacao   { $$ = novoBinario(@2.first_line, OP_SOMA, $1, $3); }
```

`$1`, `$2`... são os valores dos símbolos da direita, `$$` é o valor da regra e
`@2.first_line` a linha do segundo símbolo. O `%union` lista o que um símbolo pode
carregar (inclusive `No *`), os `%token` precisam bater com os `return` do `.l`, e o texto
entre aspas ao lado de cada token é o nome usado nas mensagens de erro.

### Gramática

```
programa        → comando*
comando         → declaracao ';' | expr ';' | ';' | bloco | condicional | laco
                | 'break' ';' | 'continue' ';' | 'return' expr? ';'
                | error ';'                                   (recuperação)
bloco           → '{' comando* '}'
declaracao      → tipo declarado (',' declarado)*
tipo            → 'int' | 'float' | 'char'
declarado       → ID | ID '=' expr
condicional     → 'if' condicao comando | 'if' condicao comando 'else' comando
condicao        → '(' expr ')' | '(' error ')'                (recuperação)
laco            → 'while' condicao comando
                | 'do' comando 'while' condicao ';'
                | 'for' '(' (declaracao | expr)? ';' expr? ';' expr? ')' comando
expr            → ID ('=' | '+=' | '-=' | '*=' | '/=' | '%=') expr | operacao
operacao        → operacao OP_BINARIO operacao | ('!' | '-' | '+') operacao | primario
primario        → INTNUM | FLOATNUM | CHAR | STRING | ID
                | ID '++' | ID '--' | '++' ID | '--' ID
                | ID '(' (expr (',' expr)*)? ')' | '(' expr ')'
```

**Precedência** (da menor para a maior): `||`, `&&`, `==` `!=`, `<` `>` `<=` `>=`, `+` `-`,
`*` `/` `%`, e por fim `!` e o menos unário. É o que faz `2 + 3 * 4` valer 14. A
atribuição fica num nível próprio (`expr`), acima dos operadores, é associativa à direita
(`a = b = 1`) e só aceita um identificador à esquerda. `SEM_ELSE` e `ELSE` resolvem o
"else pendurado": o `else` fica com o `if` mais próximo. A gramática não tem conflitos.

**Erros sintáticos.**

- `yyreport_syntax_error` monta a mensagem. Quando o parser sabe o que faltou, ela é
  `esperado ';' antes de 'int'`, na linha do token anterior; quando há opções demais, é
  `';' inesperado`, na linha do próprio token.
- `comando: error SEMI` e `condicao: LPAREN error RPAREN` fazem o parser descartar
  tokens até um `;` (ou o `)` da condição) e continuar, mostrando todos os erros de uma
  vez. Os `%destructor` liberam o que foi descartado.

O programa inteiro vira a lista de comandos `raiz`, lida pelo `main.c`.

---

## `src/ast.h` e `src/ast.c` — árvore sintática

Todos os nós têm o mesmo formato (`struct No`): o tipo do nó, a linha, até quatro filhos
(`filho[0]` a `filho[3]`) e o ponteiro `prox`, que encadeia **listas**: os comandos de um
bloco, os argumentos de uma chamada e as variáveis de uma declaração (`int a = 1, b;`
vira dois `NO_DECL` seguidos).

| Nó | Representa | Campos |
|:---|:---|:---|
| `NO_INT` | inteiro ou caractere | `valor_int` |
| `NO_FLOAT` | decimal | `valor_float` |
| `NO_STRING` | texto do `printf` | `nome` (já sem aspas e com escapes trocados) |
| `NO_VAR` | uso de variável | `nome` |
| `NO_BINARIO` | `a + b`, `a < b`, `a && b` | `op`, `filho[0]`, `filho[1]` |
| `NO_UNARIO` | `-a`, `!a` | `op`, `filho[0]` |
| `NO_ATRIB` | `x = valor` | `nome`, `filho[0]` |
| `NO_INCDEC` | `x++`, `--x` | `nome`, `op` (`OP_SOMA`/`OP_SUB`), `prefixo` |
| `NO_CHAMADA` | `printf(...)` | `nome`, `filho[0]` (lista de argumentos) |
| `NO_DECL` | `int x = valor` | `tipo_var`, `nome`, `filho[0]` (`NULL` sem valor) |
| `NO_EXPR_CMD` | `expressao;` | `filho[0]` |
| `NO_BLOCO` | `{ ... }` | `filho[0]` (lista de comandos) |
| `NO_IF` | `if (c) a else b` | `filho[0]` cond., `filho[1]` então, `filho[2]` senão |
| `NO_WHILE`, `NO_DO_WHILE` | `while (c) corpo`, `do corpo while (c);` | `filho[0]` cond., `filho[1]` corpo |
| `NO_FOR` | `for (i; c; p) corpo` | `filho[0]` início, `[1]` cond., `[2]` passo, `[3]` corpo |
| `NO_BREAK`, `NO_CONTINUE` | `break;`, `continue;` | — |
| `NO_RETURN` | `return valor;` | `filho[0]` |

Em expressões, `tipo_var` guarda o tipo do resultado, preenchido pela semântica.

`ast.c` tem as funções de construção (`novoInt`, `novoBinario`...), `anexar` (põe um nó
no fim de uma lista), `imprimirArvore` (opção `-a`) e `liberarArvore`. As funções que
recebem `nome` ficam donas da string (o `strdup` do lexer).

`x += valor` entra na árvore como `x = x + valor` (`novoAtribComposta`): as fases
seguintes só precisam conhecer a atribuição simples.

Saída de `-a` para `int x = 2; x += 1;`: linha, recuo pela profundidade, e o tipo.

```
   1  decl int x
   1    int 2
   1  expr
   1    atrib x : int
   1      binario + : int
   1        var x : int
   1        int 1
```

---

## `src/semantico.c` — análise semântica

Percorre a árvore **antes de executar**, abrindo e fechando escopos exatamente como a
execução faz, com a sua própria tabela de símbolos (nome, tipo, se já recebeu valor).

| Erro semântico | Exemplo |
|:---|:---|
| variável não declarada (ou usada fora do seu escopo) | `x = 1;` sem `int x` |
| variável declarada duas vezes no mesmo escopo | `int a; int a;` |
| `%` (ou `%=`) com `float` | `2.5 % 2` |
| função que não existe (só há `printf`) | `sqrt(4)` |
| `printf` sem string, com formato inválido ou faltando argumento | `printf("%s", 1)`, `printf("%d")` |
| string fora do `printf` | `a = "oi";` |
| `break` ou `continue` fora de um laço | `break;` no topo |

Avisos não impedem a execução: variável lida antes de receber valor (vale 0, avisado uma
vez por variável), `float` num `%d`/`%c` ou `int` num `%f` (o valor é convertido) e
argumentos a mais no `printf`.

**Tipos.** Cada expressão recebe um tipo: `float` se algum operando aritmético é `float`,
`int` nos demais casos (comparações e lógicos valem `int`; `char` vira `int` numa conta).
Como em C, esse tipo não depende dos valores, então o `%` com `float` é pego antes de
rodar. O tipo fica anotado no nó (`tipo_var`) e aparece no `-a`.

**Escopos.** Como em C, em `int x = x + 1;` o `x` da direita já é o novo. A checagem de
"usada antes de receber valor" segue a ordem do texto: é uma aproximação simples, que não
analisa os caminhos possíveis do programa.

---

## `src/otimizador.c` — otimizador

Roda entre a semântica e a execução e só simplifica o que tem resultado garantido:

| Antes | Depois |
|:---|:---|
| `2 + 3 * 4` | `14` |
| `-(7 - 10)`, `1.5 * 2 + 1` | `3`, `4.0` |
| `0 && x`, `1 \|\| x++` | `0`, `1` (o lado direito nunca rodaria) |
| `if (1) A else B` | `{ A }` |
| `if (0) A`, `while (0) A` | nada |
| comandos depois de `break`, `continue` ou `return` no mesmo bloco | nada |

Uma conta que daria erro (`8 / 0`) **não** é dobrada: fica na árvore para o erro aparecer
na execução, com a linha certa. O ramo de um `if` vira um bloco para manter o escopo
próprio. As contas usam a mesma `calcular()` da execução, então o resultado é idêntico
(inclusive no estouro de inteiro). `-s` desliga o otimizador; `-a` e `-a -s` comparam as
árvores.

---

## `src/valor.c` — valores e contas

Um `Valor` é sempre `int` ou `float`. `converter` ajusta um valor ao tipo de uma variável
(`float` para `int` trunca, `int` para `char` fica com um byte). `calcular` faz a conta de
um operador binário e devolve se houve divisão por zero ou estouro (`INT_MIN / -1`), sem
imprimir nada: quem chama decide o que fazer. `+`, `-`, `*` e o menos unário são feitos em
`unsigned`, então um estouro dá a volta como no gcc, em vez de ser comportamento
indefinido dentro do próprio interpretador.

---

## `src/interpretador.c` — execução

Percorre a árvore recursivamente:

- `avaliar(no)` calcula uma **expressão** e devolve um `Valor`. `&&` e `||` só avaliam o
  lado direito quando o esquerdo não decide.
- `executar(lista)` roda uma lista de **comandos**, chamando `executarComando` para cada um.

**Tabela de símbolos.** Guarda o valor atual de cada variável numa pilha: a busca começa
pela última declarada, então a de um bloco interno esconde a de fora. `abrirEscopo` marca
o topo e `fecharEscopo` desempilha até a marca. Bloco, corpo de `if`/laço e o `int i` do
`for` têm escopo próprio. Variável sem valor inicial começa em zero.

**`break`, `continue` e `return`** funcionam por um sinal: quem os executa só levanta o
sinal, os comandos em volta param ao vê-lo e o laço o abaixa (`lacoTerminou`). No
`do`-`while`, o `continue` pula para o teste da condição. `return` encerra o programa.

**`printf`** imprime o texto e entrega cada especificação (`%5d`, `%.2f`) ao `printf` de C,
com o argumento já convertido para `int` ou `float`. Devolve quantos caracteres imprimiu.

**Comando que é só uma conta** (`2 + 3 * 4;`) imprime `Resultado: 14`. Atribuição,
`++`/`--` e chamadas não imprimem nada além do próprio efeito.

**Erros de execução** dependem dos valores: divisão (ou resto) inteira por zero e
`INT_MIN / -1`. A expressão passa a valer 0 e o programa **continua**. O resto já foi
garantido pela semântica, então o interpretador não confere de novo.

---

## `src/main.c` — linha de comando

Lê as opções (`-a`, `-s`, `-h`), abre o arquivo (ou usa a entrada padrão) e chama em ordem
`yyparse`, `analisar`, `otimizar` e `interpretar` (ou `imprimirArvore` com `-a`). Se uma
fase tiver erro, mostra o total (`arquivo.c: 3 erro(s) semantico(s)`) e sai com código 1.

---

## Erros por fase

| Fase | Mensagem | Exemplos | Executa? |
|:---|:---|:---|:---|
| Léxica | `Erro lexico na linha N: ...` | `@`, `09`, `99999999999`, string ou comentário sem fechar | não |
| Sintática | `Erro sintatico na linha N: ...` | `;` esquecido, `a = ;`, `else` sem `if`, `void x;` | não |
| Semântica | `Erro semantico na linha N: ...` | não declarada, repetida, `%` com float, `break` fora de laço | não |
| Aviso | `Aviso na linha N: ...` | variável sem valor, tipo errado no `printf` | sim |
| Execução | `Erro de execucao na linha N: ...` | divisão por zero, `INT_MIN / -1` | continua |

Erros vão para a saída de erro (stderr); antes de cada erro de execução a saída normal é
esvaziada (`fflush`), para as mensagens aparecerem na ordem certa.

---

## Testes

**`make testes`** (`testes/rodar.sh`) roda cada `testes/<fase>/<caso>.c` e compara
stdout, stderr e código de saída com o `<caso>.esperado`. A primeira linha do caso pode
passar opções (`// opcoes: -a`). Todo caso que executa roda também com `-s`, e as saídas
precisam ser iguais: é o que garante que o otimizador não muda o programa.
`--atualizar` regrava os esperados depois de uma mudança intencional.

| Pasta | O que cobre |
|:---|:---|
| `lexico/` | caracteres inválidos, formatos de número, escapes, string e comentário sem fechar |
| `sintatico/` | precedência, else pendurado, `;` esquecido, recuperação, construções que não existem |
| `semantico/` | declaração, escopo, tipos, `printf`, `break` fora de laço, avisos |
| `execucao/` | aritmética mista, laços, curto-circuito, `do`-`while`, `return`, erros de execução |
| `arvore/` | todos os tipos de nó no `-a` |
| `otimizacao/` | dobra de constantes, código morto, mesma saída com e sem otimização |

**`make conferir`** (`testes/conferir_gcc.sh`) pega todo programa de `exemplos/` e
`testes/` que roda sem erro e sem aviso, compila com o gcc dentro de um `main` e compara as
saídas. É a prova de que o subconjunto se comporta como C.

---

## Makefile

| Comando | O que faz |
|:---|:---|
| `make` | Bison gera o parser, Flex gera o lexer, gcc compila tudo em `./interpretador`. |
| `make <exemplo>` | Roda um exemplo mostrando o programa numerado e a saída. |
| `make exemplos` / `erros` / `demo` | Os válidos, os quatro de erro, ou tudo (só a saída). |
| `make rodar ARQ=x.c` / `arvore ARQ=x.c` | Roda um arquivo / mostra a árvore dele. |
| `make testes` / `conferir` | Testes automáticos / comparação com o gcc. |
| `make ajuda` / `clean` | Lista os comandos / apaga o que foi gerado. |

O `make` só refaz um passo se a dependência for mais nova que o resultado. `lex.yy.c`
depende do `.tab.c` porque o Flex usa o cabeçalho de tokens que o Bison gera. Após cada
exemplo aparece `[codigo de saida: N]`. Arquivos gerados (não editar, não commitar, já
no `.gitignore`): `src/analisadorSintatico.tab.c`, `src/analisadorSintatico.tab.h`,
`src/lex.yy.c` e `interpretador`.

---

## Decisões técnicas

| Decisão | Motivo |
|:---|:---|
| Interpretador, não compilador | Executar a AST direto deixa o foco nas fases de análise, que são o centro da disciplina, e permite mostrar o resultado na hora. |
| Subconjunto de C, sem funções e sem `main` | Linguagem que todos conhecem, com resultado verificável contra o gcc; sem funções, o programa é uma sequência de comandos e a execução fica simples de explicar. |
| AST antes de executar, em vez de executar nas ações do Bison | Laços precisam reexecutar o corpo, o que é impossível executando durante a leitura; a árvore também permite semântica e otimização separadas. |
| Um único `struct No` com 4 filhos e `prox` | Um formato só para todos os nós: construção, impressão e liberação ficam genéricas. |
| `x += v` vira `x = x + v` na árvore | Semântica, otimizador e execução tratam um caso a menos. |
| Semântica como passo separado | Pega o erro mesmo em código que nunca rodaria (como faria o gcc) e mostra todos de uma vez; o interpretador fica mais simples, porque confia no que foi conferido. |
| `break`/`continue` fora de laço conferidos na semântica | No parser, dependia de um contador em ações no meio das regras, que ficava errado após um erro sintático (ver problemas). |
| Avisos separados de erros | Uso de variável sem valor e tipo trocado no `printf` são válidos em C, mas suspeitos: avisar sem impedir a execução é o comportamento do gcc. |
| Erro de execução não interrompe | A expressão vale 0 e o programa segue: a demonstração mostra todos os erros e o código de saída 1 ainda indica a falha. |
| Otimizador usa a mesma `calcular()` da execução | Garante, por construção, que dobrar uma conta dá o mesmo resultado que fazê-la rodando. |
| Escopo como pilha com marca | Abrir e fechar um escopo custa uma atribuição; sombreamento sai de graça, porque a busca começa pelo topo. |
| `printf` delega cada `%...` ao `printf` de C | Largura, precisão e alinhamento ficam idênticos aos de C, sem reimplementar a formatação. |
| Testes por comparação de saída | Cobrem a mensagem exata, a linha do erro e o código de saída de cada fase, com um script curto. |
| Mensagens sem acento | Saem iguais em qualquer terminal e codificação. |

---

## Problemas encontrados e soluções

| Problema | Solução |
|:---|:---|
| `if` e `==` eram lidos como identificador e dois `=`. | Palavras-chave antes de `{ID}`, operadores de dois caracteres antes dos de um, no `.l`. |
| `if (a) if (b) x; else y;` gerava conflito: de quem é o `else`? | Precedências `SEM_ELSE` < `ELSE`: o `else` fica com o `if` mais próximo, como em C. |
| O `;` esquecido era apontado na linha seguinte (onde está o token que revelou o erro). | O lexer guarda a linha do token anterior (`linha_anterior`), e `yyreport_syntax_error` a usa quando sabe o que faltou. |
| O parser parava no primeiro erro sintático. | Regras com o token `error` (`error ';'` e `'(' error ')'`) e `%destructor` para liberar o descartado. |
| Erros como variável não declarada só apareciam quando a linha rodava, e nunca em código não executado. | Passo de análise semântica antes da execução. |
| Depois de um erro sintático dentro de um laço, um `break` correto passava a ser acusado como "fora de laço". | A checagem saiu do parser (contador em ações no meio das regras) para a semântica, que conta laços percorrendo a árvore. |
| O otimizador poderia calcular diferente da execução. | Contas extraídas para `valor.c`, usadas pelos dois; `rodar.sh` confere toda saída com e sem `-s`. |
| `INT_MAX + 1` era comportamento indefinido no próprio interpretador. | `+`, `-`, `*` e menos unário em `unsigned`: dá a volta como no gcc. |
| Em `int w = w + 1;`, o interpretador usava o `w` de fora; em C, é o novo. Achado pela conferência com o gcc. | Semântica e execução declaram a variável antes de olhar o valor inicial. |
| `017` valia 17; em C vale 15. | O lexer lê inteiros com `strtoll(..., 0)`, que segue as regras de C, e rejeita `09`. |
| Mensagens de erro e saída do programa apareciam fora de ordem. | `fflush(stdout)` antes de cada erro de execução e do resumo final. |
| O erro de comentário sem fechar apontava a última linha do arquivo. | O lexer guarda a linha em que o `/*` abriu e aponta para ela. |

---

## Planejamento das sprints

O trabalho foi dividido em 12 sprints semanais, de 12/08 a 04/11. Quando uma parte levou
mais de uma semana, a sprint em que ela foi concluída aparece no resultado.

| Sprint | Período | Objetivo | Resultado |
|:---|:---|:---|:---|
| 1 | 12/08 a 18/08 | Definir o projeto | Repositório criado; projeto definido como interpretador, em C com Flex e Bison |
| 2 | 19/08 a 25/08 | Levantar os tokens | Estrutura inicial, lista de lexemas com significados, regras do Flex para palavras reservadas e erro léxico |
| 3 | 26/08 a 01/09 | Completar o léxico | Regras de operadores e literais, novos tokens, scanner do professor como referência |
| 4 | 02/09 a 08/09 | Revisar o léxico | Correções no `.l` em andamento, concluídas na sprint 5 |
| 5 | 09/09 a 15/09 | Começar o sintático | Correções no `.l`, primeira versão do `.y` |
| 6 | 16/09 a 22/09 | Gramática no Bison | Gramática em andamento, concluída na sprint 7 |
| 7 | 23/09 a 29/09 | Fechar léxico e sintático | Troca de JavaScript por C, estrutura de arquivos, analisadores prontos, `Makefile` |
| 8 | 30/09 a 06/10 | Árvore sintática | Nós da AST em andamento, concluídos na sprint 9 |
| 9 | 07/10 a 13/10 | AST e execução | Parser montando a AST, `interpretador.c`, exemplos por recurso e demonstração no `Makefile` |
| 10 | 14/10 a 20/10 | Semântica e testes | Análise semântica e testes por fase em andamento, concluídos na sprint 12 |
| 11 | 21/10 a 27/10 | Otimização | `valor.c`, otimizador e opções `-a`/`-s` em andamento, concluídos na sprint 12 |
| 12 | 28/10 a 04/11 | Fechamento | Semântica, otimizador, testes por fase, números como em C, `do`-`while`, conferência com o gcc, documentação final |

Ajustes no caminho: a ideia inicial de interpretar um JavaScript simplificado foi trocada
por um subconjunto de C na sprint 7, para poder conferir o resultado contra o gcc, e a
checagem de `break`/`continue` saiu do parser para a semântica na sprint 12 (ver
[problemas](#problemas-encontrados-e-soluções)).

---

## O que não existe

- **Funções, `#include` e `main`:** o programa é uma sequência de comandos soltos.
- **Operador vírgula e `?:`:** `for (...; ...; a++, b--)` é erro sintático.
- **`%s`, arrays, ponteiros, structs, `switch`:** fora do subconjunto escolhido.
- **Análise de fluxo:** o aviso de variável sem valor segue a ordem do texto, não os
  caminhos possíveis do programa.
