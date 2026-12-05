CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude

all: teste_cifra

# Alvo de teste do modulo cifra (Integrante 2)
teste_cifra: testes/teste_cifra.c src/cifra.c include/cifra.h
	$(CC) $(CFLAGS) -o teste_cifra testes/teste_cifra.c src/cifra.c

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q teste_cifra.exe *.o 2>nul
else
	rm -f teste_cifra *.o
endif

.PHONY: all clean
