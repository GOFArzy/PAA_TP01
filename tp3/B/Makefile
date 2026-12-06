CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude

all: teste_cifra teste_criptoanalise

# Alvo de teste do modulo cifra (Integrante 2)
teste_cifra: testes/teste_cifra.c src/cifra.c include/cifra.h
	$(CC) $(CFLAGS) -o teste_cifra testes/teste_cifra.c src/cifra.c

# Alvo de teste do modulo criptoanalise (Integrante 3)
teste_criptoanalise: testes/teste_criptoanalise.c src/criptoanalise.c src/cifra.c include/criptoanalise.h include/cifra.h
	$(CC) $(CFLAGS) -o teste_criptoanalise testes/teste_criptoanalise.c src/criptoanalise.c src/cifra.c

test: all
ifeq ($(OS),Windows_NT)
	.\teste_cifra.exe
	.\teste_criptoanalise.exe
else
	./teste_cifra
	./teste_criptoanalise
endif

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q teste_cifra.exe teste_criptoanalise.exe *.o 2>nul
else
	rm -f teste_cifra teste_criptoanalise *.o
endif

.PHONY: all test clean
