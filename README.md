# Grupo13_COMPILADORES_2026_2

## Interpretador de C

Projeto da disciplina Compiladores 1 (FGA0003) da Universidade de Brasília (UnB).

É um interpretador para um subconjunto da linguagem C, escrito em C com Flex e Bison.
Ele lê o programa, monta uma árvore sintática (AST), confere a semântica, simplifica a
árvore e então a percorre executando os comandos. Não gera código de máquina.

```
programa.c
   │
   ▼  analisadorLexico.l    (Flex)   texto → tokens                     erros léxicos
   ▼  analisadorSintatico.y (Bison)  tokens → árvore sintática (AST)    erros sintáticos
   ▼  semantico.c                    confere declarações, escopo, tipos erros semânticos
   ▼  otimizador.c                   dobra constantes, tira código morto
   ▼  interpretador.c                percorre a árvore e executa        erros de execução
   │
   ▼  saída no terminal
```

Cada fase só começa se a anterior terminou sem erro. Dentro de uma fase, o
interpretador mostra todos os erros de uma vez, em vez de parar no primeiro.

## O que a linguagem aceita

- variáveis `int`, `float` e `char`, com ou sem valor inicial (`int a = 1, b;`)
- números como em C: `42`, `0x2A`, `052`, `2.5`, `.5`, `5.`, `1e3`, `'A'`, `'\n'`
- atribuição (`=`, `+=`, `-=`, `*=`, `/=`, `%=`), `++` e `--` pré e pós-fixados
- aritmética (`+ - * / %`, menos unário), comparações (`== != < > <= >=`) e lógicos (`&& || !`)
- `if`/`else`, `while`, `do`-`while`, `for`, `break`, `continue` e `return`
- blocos `{ }`, cada um com o seu escopo
- `printf` com `%d`, `%i`, `%f`, `%c` e `%%`, com largura e precisão (`%5d`, `%.2f`)
- comentários `//` e `/* */`

Não há funções, arrays, ponteiros, structs nem strings como valor. O programa é uma
sequência de comandos soltos, sem `#include` e sem `main`. Fora o `expressoes.c`, os
exemplos válidos são C de verdade: a saída é a mesma do gcc (`make conferir` verifica isso).

```c
int soma = 0;

for (int n = 1; n <= 10; n++) {
    if (n % 2 == 0) continue;
    soma += n;
}

printf("soma dos impares: %d\n", soma);
```

## Como compilar e rodar

É preciso ter `gcc`, `make`, `flex` e `bison` 3.6 ou mais novo
(Debian/Ubuntu: `sudo apt install build-essential flex bison`).

```
make                              # gera o executável ./interpretador
./interpretador programa.c        # roda um arquivo
./interpretador                   # lê o programa da entrada padrão (termine com Ctrl+D)
./interpretador -a programa.c     # mostra a árvore (já otimizada) em vez de executar
./interpretador -a -s programa.c  # mostra a árvore sem otimizar
./interpretador -h                # ajuda
```

O código de saída é 0 quando deu tudo certo e 1 quando houve qualquer erro.

## Demonstração

Um exemplo por vez, com o programa numerado e a saída:

| Comando | O que mostra |
|:---|:---|
| `make variaveis` | Tipos, bases numéricas, conversões, atribuição composta, `++` e `--` |
| `make expressoes` | Precedência, associatividade, divisão inteira, `float`, comparações e lógicos |
| `make condicionais` | `if`, `else`, `else if`, `&&`, `\|\|`, `!`, `if` aninhado |
| `make loops` | `while`, `do`-`while`, `for`, `break`, `continue`, laços aninhados |
| `make printf` | Escapes, `%d`, `%f`, `%c`, `%%`, largura e precisão |
| `make escopo` | Variável de bloco, sombreamento, escopo do `if` e do `for` |
| `make completo` | Tudo junto: fibonacci, primos, MDC, fizzbuzz, média, triângulo |
| `make erro-lexico` | Caractere inválido, número que não cabe, octal inválido, string e comentário sem fechar |
| `make erro-sintatico` | `;` esquecido, expressão incompleta, recuperação de erro |
| `make erro-semantico` | Variável não declarada ou repetida, `%` com float, `printf` mal usado, `break` fora de laço |
| `make erro-execucao` | Divisão por zero e estouro, com o programa seguindo até o fim |

Em grupo, só a saída: `make exemplos` (os válidos), `make erros` (os quatro de erro) e
`make demo` (tudo). `CODIGO=1` mostra também os programas (`make demo CODIGO=1`) e
`CODIGO=0` os esconde num exemplo (`make loops CODIGO=0`).

Outros: `make rodar ARQ=x.c`, `make arvore ARQ=x.c`, `make ajuda` e `make clean`.

## Testes

```
make testes      # 28 casos: compara stdout, stderr e código de saída com o esperado
make conferir    # compila os programas válidos com o gcc e compara as saídas
```

Os casos ficam em `testes/<fase>/` (léxico, sintático, semântico, execução, árvore e
otimização), cada um com o seu `.esperado`. Todo caso que executa roda também com `-s`,
para garantir que a otimização não muda o resultado. Depois de uma mudança intencional
na saída, `sh testes/rodar.sh --atualizar` regrava os esperados (confira o `git diff`).

## Planejamento das sprints

Datas tiradas do histórico de commits.

| Sprint | Período | Entregas |
|:---|:---|:---|
| 1 | 12/08 – 22/08 | Repositório, ambiente com Flex e Bison, escolha do subconjunto de C, lista de lexemas |
| 2 | 24/08 – 11/09 | Analisador léxico (palavras-chave, operadores, literais, erros) e início da gramática |
| 3 | 25/09 – 29/09 | Organização dos arquivos, analisadores léxico e sintático completos, Makefile |
| 4 | 10/10 | AST montada pelo parser, interpretador, exemplos por recurso e comandos de demonstração |
| 5 | 11/2026 | Análise semântica, opção `-a`, otimizador, números e `%=`, `do`-`while`, testes automáticos, conferência com o gcc, documentação |
| 6 | entrevista | Revisão do código por todos, ensaio da demonstração, correções finais |

## Documentação

[ESTRUTURA.md](ESTRUTURA.md) explica cada arquivo e cada fase, a gramática, os lexemas,
os nós da AST, as decisões técnicas e os problemas que encontramos, com as soluções.

## Integrantes

- [Anna Julia Aparecida Silva Primo](https://github.com/annaaju)
- [Daniel Filipe Borges de Oliveira](https://github.com/daniel-fbo)
- [Maria Eduarda de Oliveira Gomes](https://github.com/eduarda-ogomes)
- [Matheus Moretti Soares](https://github.com/Boynic3)
