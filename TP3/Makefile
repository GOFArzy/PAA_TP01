CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2 -Iinclude
LDFLAGS =

EXEC_PRINCIPAL = tp3
TEST_BMH       = teste_bmh
TEST_BM        = teste_bm
TEST_ANALISE   = teste_analise
TEST_INTERFACE = teste_interface

# Detecta automaticamente se src/algoritmos/bm.c ja foi adicionado pela dupla
BM_SRC := $(wildcard src/algoritmos/bm.c)
ifneq ($(BM_SRC),)
  CFLAGS += -DTEM_BM
  BM_OBJ  = src/algoritmos/bm.o
else
  BM_OBJ  =
endif

OBJS_PRINCIPAL = src/main.o src/interface.o src/algoritmos/bmh.o src/algoritmos/analise.o $(BM_OBJ)
OBJS_TEST_BMH  = testes/teste_bmh.o src/algoritmos/bmh.o
OBJS_TEST_BM   = testes/teste_bm.o src/algoritmos/bm.o
OBJS_TEST_IF   = testes/teste_interface.o src/interface.o
OBJS_TEST_AN   = testes/teste_analise.o src/algoritmos/analise.o src/algoritmos/bmh.o src/algoritmos/bm.o

ifeq ($(OS),Windows_NT)
  EXT = .exe
else
  EXT =
endif

all: $(EXEC_PRINCIPAL)$(EXT) $(TEST_BMH)$(EXT) $(TEST_BM)$(EXT) $(TEST_ANALISE)$(EXT) $(TEST_INTERFACE)$(EXT)

$(EXEC_PRINCIPAL)$(EXT): $(OBJS_PRINCIPAL)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_BMH)$(EXT): $(OBJS_TEST_BMH)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_BM)$(EXT): $(OBJS_TEST_BM)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_ANALISE)$(EXT): $(OBJS_TEST_AN)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_INTERFACE)$(EXT): $(OBJS_TEST_IF)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: all
ifeq ($(OS),Windows_NT)
	@echo [1/4] Executando testes unitarios do BMH...
	@.\$(TEST_BMH)$(EXT)
	@echo [2/4] Executando testes unitarios do BM...
	@.\$(TEST_BM)$(EXT)
	@echo [3/4] Executando testes unitarios da analise de comparacoes...
	@.\$(TEST_ANALISE)$(EXT)
	@echo [4/4] Executando testes unitarios da interface...
	@.\$(TEST_INTERFACE)$(EXT)
else
	@echo "[1/4] Executando testes unitarios do BMH..."
	@./$(TEST_BMH)
	@echo "[2/4] Executando testes unitarios do BM..."
	@./$(TEST_BM)
	@echo "[3/4] Executando testes unitarios da analise de comparacoes..."
	@./$(TEST_ANALISE)
	@echo "[4/4] Executando testes unitarios da interface..."
	@./$(TEST_INTERFACE)
endif

run: $(EXEC_PRINCIPAL)$(EXT)
ifeq ($(OS),Windows_NT)
	.\$(EXEC_PRINCIPAL)$(EXT)
else
	./$(EXEC_PRINCIPAL)
endif

bench: $(EXEC_PRINCIPAL)$(EXT)
ifeq ($(OS),Windows_NT)
	.\$(EXEC_PRINCIPAL)$(EXT) --bench testes/manifesto.csv --alg ambos --reps 20
else
	./$(EXEC_PRINCIPAL) --bench testes/manifesto.csv --alg ambos --reps 20
endif

# Extra: contagem de comparacoes de caracteres de BMH e BM (CSV na tela)
analise: $(EXEC_PRINCIPAL)$(EXT)
	./$(EXEC_PRINCIPAL) --bench-comp testes/manifesto.csv

# Regenera textos, padroes e manifesto dos casos de teste (executar na raiz).
casos:
	mkdir -p testes/textos testes/padroes
	rm -f testes/textos/* testes/padroes/*
	$(CC) $(CFLAGS) -o gerar_casos$(EXT) testes/gerar_casos.c
	./gerar_casos$(EXT)

# Gera os graficos (PNG, direto em C) a partir de 5 execucoes do benchmark (mediana).
# Leva alguns minutos. Requer shell POSIX (Linux/WSL/MSYS).
# Saida: docs/prints/grafico_a_*.png e testes/resultados_bench.csv
grafico: $(EXEC_PRINCIPAL)$(EXT)
	mkdir -p docs/prints
	$(CC) $(CFLAGS) -o gerar_grafico$(EXT) testes/gerar_grafico.c -lm
	for i in 1 2 3 4 5; do echo "Benchmark $$i/5..."; ./$(EXEC_PRINCIPAL) --bench testes/manifesto.csv --alg ambos --reps 50 > testes/run$$i.csv; done
	./$(EXEC_PRINCIPAL) --bench-comp testes/manifesto.csv > testes/comparacoes.csv
	./gerar_grafico$(EXT) docs/prints testes/resultados_bench.csv --comp testes/comparacoes.csv testes/run1.csv testes/run2.csv testes/run3.csv testes/run4.csv testes/run5.csv
	rm -f testes/run?.csv

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q gerar_casos$(EXT) gerar_grafico$(EXT) $(EXEC_PRINCIPAL)$(EXT) $(TEST_BMH)$(EXT) $(TEST_BM)$(EXT) $(TEST_ANALISE)$(EXT) $(TEST_INTERFACE)$(EXT) src\*.o src\algoritmos\*.o testes\*.o 2>nul
else
	rm -f gerar_grafico gerar_casos $(EXEC_PRINCIPAL) $(TEST_BMH) $(TEST_BM) $(TEST_ANALISE) $(TEST_INTERFACE) src/*.o src/algoritmos/*.o testes/*.o
endif

.PHONY: all test run bench analise casos grafico clean