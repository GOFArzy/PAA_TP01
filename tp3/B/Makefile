CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude

EXEC_PRINCIPAL = tp3_b
TEST_CIFRA     = teste_cifra
TEST_IO        = teste_io

# Detecta automaticamente se src/criptoanalise.c (Integrante 3) ja foi adicionado
CRIPTO_SRC := $(wildcard src/criptoanalise.c)
ifneq ($(CRIPTO_SRC),)
  CFLAGS += -DTEM_CRIPTOANALISE
  CRIPTO_OBJ = src/criptoanalise.o
else
  CRIPTO_OBJ =
endif

ifeq ($(OS),Windows_NT)
  EXT = .exe
else
  EXT =
endif

OBJS_PRINCIPAL = src/main.o src/io.o src/cifra.o $(CRIPTO_OBJ)
OBJS_TEST_CIFRA = testes/teste_cifra.o src/cifra.o
OBJS_TEST_IO    = testes/teste_io.o src/io.o src/cifra.o

all: $(EXEC_PRINCIPAL)$(EXT) $(TEST_CIFRA)$(EXT) $(TEST_IO)$(EXT)

$(EXEC_PRINCIPAL)$(EXT): $(OBJS_PRINCIPAL)
	$(CC) $(CFLAGS) -o $@ $^

$(TEST_CIFRA)$(EXT): $(OBJS_TEST_CIFRA)
	$(CC) $(CFLAGS) -o $@ $^

$(TEST_IO)$(EXT): $(OBJS_TEST_IO)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: all
ifeq ($(OS),Windows_NT)
	@echo [1/2] Executando testes do modulo cifra...
	@.\$(TEST_CIFRA)$(EXT)
	@echo [2/2] Executando testes do modulo io...
	@.\$(TEST_IO)$(EXT)
else
	@echo "[1/2] Executando testes do modulo cifra..."
	@./$(TEST_CIFRA)
	@echo "[2/2] Executando testes do modulo io..."
	@./$(TEST_IO)
endif

run: $(EXEC_PRINCIPAL)$(EXT)
ifeq ($(OS),Windows_NT)
	.\$(EXEC_PRINCIPAL)$(EXT)
else
	./$(EXEC_PRINCIPAL)
endif

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q $(EXEC_PRINCIPAL)$(EXT) $(TEST_CIFRA)$(EXT) $(TEST_IO)$(EXT) src\*.o testes\*.o *.o testes\tmp_*.txt 2>nul
else
	rm -f $(EXEC_PRINCIPAL) $(TEST_CIFRA) $(TEST_IO) src/*.o testes/*.o *.o testes/tmp_*.txt
endif

.PHONY: all test run clean
