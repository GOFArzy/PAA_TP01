#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "cifra.h"

static int aleatorio_inicializado = 0;

static int eh_maiuscula_ascii(char c)
{
    return (c >= 'A' && c <= 'Z');
}

static int eh_minuscula_ascii(char c)
{
    return (c >= 'a' && c <= 'z');
}

static int eh_letra_ascii(char c)
{
    return eh_maiuscula_ascii(c) || eh_minuscula_ascii(c);
}

static int indice_letra_ascii(char c)
{
    if (eh_maiuscula_ascii(c)) {
        return c - 'A';
    }
    if (eh_minuscula_ascii(c)) {
        return c - 'a';
    }
    return -1;
}

int cifra_normalizar_deslocamento(int deslocamento)
{
    int s = deslocamento % CIFRA_ALFABETO_TAM;
    if (s < 0) {
        s += CIFRA_ALFABETO_TAM;
    }
    return s;
}

char cifra_deslocar_char(char c, int deslocamento)
{
    int s = cifra_normalizar_deslocamento(deslocamento);

    if (eh_maiuscula_ascii(c)) {
        return (char)('A' + ((c - 'A' + s) % CIFRA_ALFABETO_TAM));
    }
    if (eh_minuscula_ascii(c)) {
        return (char)('a' + ((c - 'a' + s) % CIFRA_ALFABETO_TAM));
    }
    return c;
}

static int cifra_transformar(const char *entrada, char *saida, int deslocamento)
{
    size_t i;
    int s;

    if (entrada == NULL || saida == NULL) {
        return CIFRA_ERRO_PARAM;
    }

    s = cifra_normalizar_deslocamento(deslocamento);
    for (i = 0; entrada[i] != '\0'; i++) {
        saida[i] = cifra_deslocar_char(entrada[i], s);
    }
    saida[i] = '\0';

    return CIFRA_OK;
}

int cifra_criptografar(const char *entrada, char *saida, int chave)
{
    return cifra_transformar(entrada, saida, chave);
}

int cifra_descriptografar(const char *entrada, char *saida, int chave)
{
    // evita overflow em INT_MIN normalizando antes de inverter
    int s = cifra_normalizar_deslocamento(chave);
    int inverso = (CIFRA_ALFABETO_TAM - s) % CIFRA_ALFABETO_TAM;
    return cifra_transformar(entrada, saida, inverso);
}

void cifra_inicializar_aleatorio(void)
{
    if (!aleatorio_inicializado) {
        srand((unsigned int)time(NULL));
        aleatorio_inicializado = 1;
    }
}

int cifra_gerar_chave_aleatoria(void)
{
    cifra_inicializar_aleatorio();
    // [1, 25] evita deslocamento nulo
    return (rand() % (CIFRA_ALFABETO_TAM - 1)) + 1;
}

int cifra_criptografar_aleatorio(const char *entrada, char *saida, int *chave_gerada)
{
    int chave;
    int status;

    if (entrada == NULL || saida == NULL || chave_gerada == NULL) {
        return CIFRA_ERRO_PARAM;
    }

    chave = cifra_gerar_chave_aleatoria();
    status = cifra_criptografar(entrada, saida, chave);
    if (status == CIFRA_OK) {
        *chave_gerada = chave;
    }
    return status;
}

void cifra_exibir_chave_utilizada(int chave)
{
    int normalizada = cifra_normalizar_deslocamento(chave);
    printf("Chave utilizada: %d (deslocamento efetivo: %d)\n", chave, normalizada);
}

int vigenere_validar_chave(const char *palavra_chave)
{
    size_t i;

    if (palavra_chave == NULL) {
        return CIFRA_ERRO_PARAM;
    }

    for (i = 0; palavra_chave[i] != '\0'; i++) {
        if (eh_letra_ascii(palavra_chave[i])) {
            return CIFRA_OK;
        }
    }

    return CIFRA_ERRO_CHAVE;
}

static size_t vigenere_proximo_indice_chave(const char *palavra_chave, size_t pos)
{
    do {
        pos++;
        if (palavra_chave[pos] == '\0') {
            pos = 0;
        }
    } while (!eh_letra_ascii(palavra_chave[pos]));

    return pos;
}

static int vigenere_transformar(const char *entrada, char *saida,
                                const char *palavra_chave, int inverter)
{
    size_t i;
    size_t pos_chave = 0;

    if (entrada == NULL || saida == NULL || palavra_chave == NULL) {
        return CIFRA_ERRO_PARAM;
    }
    if (vigenere_validar_chave(palavra_chave) != CIFRA_OK) {
        return CIFRA_ERRO_CHAVE;
    }

    while (!eh_letra_ascii(palavra_chave[pos_chave])) {
        pos_chave++;
    }

    for (i = 0; entrada[i] != '\0'; i++) {
        if (eh_letra_ascii(entrada[i])) {
            int desloc = indice_letra_ascii(palavra_chave[pos_chave]);
            if (inverter) {
                desloc = -desloc;
            }
            saida[i] = cifra_deslocar_char(entrada[i], desloc);
            pos_chave = vigenere_proximo_indice_chave(palavra_chave, pos_chave);
        } else {
            saida[i] = entrada[i];
        }
    }
    saida[i] = '\0';

    return CIFRA_OK;
}

int vigenere_criptografar(const char *entrada, char *saida, const char *palavra_chave)
{
    return vigenere_transformar(entrada, saida, palavra_chave, 0);
}

int vigenere_descriptografar(const char *entrada, char *saida, const char *palavra_chave)
{
    return vigenere_transformar(entrada, saida, palavra_chave, 1);
}

void vigenere_exibir_chave_utilizada(const char *palavra_chave)
{
    if (palavra_chave != NULL) {
        printf("Palavra-chave utilizada (Vigenere): %s\n", palavra_chave);
    }
}
