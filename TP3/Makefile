CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2 -Iinclude
LDFLAGS =

EXEC_PRINCIPAL = tp3
TEST_BMH       = teste_bmh
TEST_INTERFACE = teste_interface

# Detecta automaticamente se src/algoritmos/bm.c ja foi adicionado pela dupla
BM_SRC := $(wildcard src/algoritmos/bm.c)
ifneq ($(BM_SRC),)
  CFLAGS += -DTEM_BM
  BM_OBJ  = src/algoritmos/bm.o
else
  BM_OBJ  =
endif

OBJS_PRINCIPAL = src/main.o src/interface.o src/algoritmos/bmh.o $(BM_OBJ)
OBJS_TEST_BMH  = testes/teste_bmh.o src/algoritmos/bmh.o
OBJS_TEST_IF   = testes/teste_interface.o src/interface.o

ifeq ($(OS),Windows_NT)
  EXT = .exe
else
  EXT =
endif

all: $(EXEC_PRINCIPAL)$(EXT) $(TEST_BMH)$(EXT) $(TEST_INTERFACE)$(EXT)

$(EXEC_PRINCIPAL)$(EXT): $(OBJS_PRINCIPAL)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_BMH)$(EXT): $(OBJS_TEST_BMH)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_INTERFACE)$(EXT): $(OBJS_TEST_IF)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: all
ifeq ($(OS),Windows_NT)
	@echo [1/2] Executando testes unitarios do BMH...
	@.\$(TEST_BMH)$(EXT)
	@echo [2/2] Executando testes unitarios da interface...
	@.\$(TEST_INTERFACE)$(EXT)
else
	@echo "[1/2] Executando testes unitarios do BMH..."
	@./$(TEST_BMH)
	@echo "[2/2] Executando testes unitarios da interface..."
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

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q $(EXEC_PRINCIPAL)$(EXT) $(TEST_BMH)$(EXT) $(TEST_INTERFACE)$(EXT) src\*.o src\algoritmos\*.o testes\*.o 2>nul
else
	rm -f $(EXEC_PRINCIPAL) $(TEST_BMH) $(TEST_INTERFACE) src/*.o src/algoritmos/*.o testes/*.o
endif

.PHONY: all test run bench clean
