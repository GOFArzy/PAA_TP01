# PAA - Trabalho Prático 3 (Tarefa B: Cifra de Deslocamento e Criptoanálise)

Implementação em **C (C99)** da **Tarefa B** do TP3 de Projeto e Análise de Algoritmos (UFV — Campus Florestal).

## Divisão de Módulos (Tarefa B)
1. **Pedro (Integrante 1 — I/O e Infraestrutura):** `include/io.h`, `src/io.c`, `src/main.c`, `Makefile`, `testes/teste_io.c`
   * Menu interativo no terminal, leitura de arquivos para memória, gravação no disco e exibição na tela.
   * **Extras:** Normalização de acentos UTF-8 (`á, ã, é, ç` $\to$ `a, a, e, c`) e execução direta via linha de comando (`argc`/`argv`).
2. **Otávio (Integrante 2 — Motor da Cifra e Chave Aleatória):** `include/cifra.h`, `src/cifra.c`, `testes/teste_cifra.c`
   * Cifra de César com normalização modular de deslocamentos positivos/negativos, geração de chave aleatória `[1, 25]` e exibição da chave utilizada.
   * **Extra:** Cifra polialfabética de Vigenère com palavra-chave textual.
3. **Gabriel (Integrante 3 — Criptoanálise):** `include/criptoanalise.h`, `src/criptoanalise.c`, `testes/teste_criptoanalise.c`
   * Contagem de frequências, tabela percentual, comparação estatística por Qui-quadrado ($\chi^2$) com o português, chute da chave e Extra Top 3 chaves + prévia.

## Como Compilar e Testar

Dentro de `tp3/B/`:

```powershell
# Compilar executavel principal e testes (Windows / MinGW)
mingw32-make all

# Rodar testes unitarios
mingw32-make test

# Abrir menu interativo
mingw32-make run
```

*(No Linux/macOS, substitua `mingw32-make` por `make`.)*

## Execução via Linha de Comando (CLI)

```bash
./tp3_b -c  <entrada> <saida> <chave_int> [--sem-normalizar]
./tp3_b -d  <entrada> <saida> <chave_int>
./tp3_b -a  <entrada> <saida> [--sem-normalizar]
./tp3_b -vc <entrada> <saida> <palavra_chave> [--sem-normalizar]
./tp3_b -vd <entrada> <saida> <palavra_chave>
```
