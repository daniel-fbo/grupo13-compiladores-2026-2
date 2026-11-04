CC     = gcc
CFLAGS = -Wall -Wextra
SRC    = src
BIN    = interpretador

PARSER = $(SRC)/analisadorSintatico.tab.c
LEXER  = $(SRC)/lex.yy.c
FONTES = $(PARSER) $(LEXER) $(SRC)/ast.c $(SRC)/semantico.c $(SRC)/valor.c $(SRC)/otimizador.c $(SRC)/interpretador.c $(SRC)/main.c
HEADERS = $(SRC)/ast.h $(SRC)/semantico.h $(SRC)/valor.h $(SRC)/otimizador.h $(SRC)/interpretador.h

EXEMPLOS = variaveis expressoes condicionais loops printf escopo completo
ERROS    = erro-lexico erro-sintatico erro-semantico erro-execucao

# CODIGO=1 mostra o programa antes da saida, CODIGO=0 mostra so a saida
CODIGO = 1

# ---------- build ----------

all: $(BIN)

$(PARSER): $(SRC)/analisadorSintatico.y
	bison -d -o $@ $<

$(LEXER): $(SRC)/analisadorLexico.l $(PARSER)
	flex -o $@ $<

$(BIN): $(FONTES) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(FONTES)

# ---------- um exemplo por vez ----------

define mostrar
@printf '\n===== %s =====\n' $(1)
@if [ "$(CODIGO)" = 1 ]; then cat -n $(1); printf -- '----- saida -----\n'; fi
@./$(BIN) $(1); printf '[codigo de saida: %d]\n' $$?
endef

$(EXEMPLOS): %: exemplos/%.c $(BIN)
	$(call mostrar,$<)

$(ERROS): erro-%: exemplos/erros/%.c $(BIN)
	$(call mostrar,$<)

rodar: $(BIN)
	@test -n "$(ARQ)" || { echo "uso: make rodar ARQ=arquivo.c"; exit 1; }
	@./$(BIN) $(ARQ)

arvore: $(BIN)
	@test -n "$(ARQ)" || { echo "uso: make arvore ARQ=arquivo.c"; exit 1; }
	@./$(BIN) -a $(ARQ)

# ---------- grupos e demonstracao completa ----------

exemplos erros demo: CODIGO = 0

exemplos: $(EXEMPLOS)
erros: $(ERROS)
demo: exemplos erros

# ---------- testes automaticos ----------

testes: $(BIN)
	@sh testes/rodar.sh

conferir: $(BIN)
	@sh testes/conferir_gcc.sh

# ---------- utilidades ----------

ajuda:
	@echo "make                  compila o interpretador"
	@echo "make rodar ARQ=x.c    roda um arquivo qualquer"
	@echo "make arvore ARQ=x.c   mostra a arvore sintatica do arquivo"
	@echo "make testes           compara a saida de cada teste com a esperada"
	@echo "make conferir         compara a saida dos programas validos com a do gcc"
	@echo "make clean            apaga o que foi gerado"
	@echo
	@echo "um exemplo por vez (mostra o programa e a saida):"
	@echo "  $(EXEMPLOS)"
	@echo "  $(ERROS)"
	@echo
	@echo "grupos (so a saida; use CODIGO=1 para ver os programas):"
	@echo "  make exemplos       todos os programas validos"
	@echo "  make erros          os quatro tipos de erro"
	@echo "  make demo           tudo"

clean:
	rm -f $(BIN) $(LEXER) $(PARSER) $(PARSER:.c=.h)

.PHONY: all rodar arvore exemplos erros demo testes conferir ajuda clean $(EXEMPLOS) $(ERROS)
