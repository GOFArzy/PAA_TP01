#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "cifra.h"

static void testar_deslocamento_limites(void)
{
    assert(cifra_normalizar_deslocamento(0) == 0);
    assert(cifra_normalizar_deslocamento(26) == 0);
    assert(cifra_normalizar_deslocamento(29) == 3);
    assert(cifra_normalizar_deslocamento(-3) == 23);
    assert(cifra_normalizar_deslocamento(-29) == 23);

    // rotacao positiva e negativa em 'A'..'Z' e 'a'..'z'
    assert(cifra_deslocar_char('A', 3) == 'D');
    assert(cifra_deslocar_char('Z', 3) == 'C');
    assert(cifra_deslocar_char('a', -1) == 'z');
    assert(cifra_deslocar_char('C', -5) == 'X');

    // mantem nao alfabeticos
    assert(cifra_deslocar_char(' ', 10) == ' ');
    assert(cifra_deslocar_char('7', 10) == '7');
    assert(cifra_deslocar_char('!', -4) == '!');
}

static void testar_criptografar_descriptografar(void)
{
    const char *original = "Ataque ao amanhecer! 123 (Xyz)";
    char cifrado[128];
    char decifrado[128];

    assert(cifra_criptografar(original, cifrado, 3) == CIFRA_OK);
    assert(strcmp(cifrado, "Dwdtxh dr dpdqkhfhu! 123 (Abc)") == 0);

    assert(cifra_descriptografar(cifrado, decifrado, 3) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);

    // chave negativa e maior que 26
    assert(cifra_criptografar(original, cifrado, -29) == CIFRA_OK);
    assert(cifra_descriptografar(cifrado, decifrado, -29) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);

    // INT_MIN sem overflow
    assert(cifra_criptografar(original, cifrado, INT_MIN) == CIFRA_OK);
    assert(cifra_descriptografar(cifrado, decifrado, INT_MIN) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);

    // operacao in-place
    strcpy(cifrado, original);
    assert(cifra_criptografar(cifrado, cifrado, 13) == CIFRA_OK);
    assert(cifra_descriptografar(cifrado, cifrado, 13) == CIFRA_OK);
    assert(strcmp(cifrado, original) == 0);
}

static void testar_chave_aleatoria(void)
{
    const char *original = "Segredo com chave aleatoria.";
    char cifrado[128];
    char decifrado[128];
    int chave = 0;
    int i;

    for (i = 0; i < 20; i++) {
        int c = cifra_gerar_chave_aleatoria();
        assert(c >= 1 && c <= 25);
    }

    assert(cifra_criptografar_aleatorio(original, cifrado, &chave) == CIFRA_OK);
    assert(chave >= 1 && chave <= 25);
    cifra_exibir_chave_utilizada(chave);

    assert(cifra_descriptografar(cifrado, decifrado, chave) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);
}

static void testar_vigenere(void)
{
    const char *original = "Algoritmos e Estruturas de Dados 2026!";
    const char *chave = "PAA";
    char cifrado[128];
    char decifrado[128];

    assert(vigenere_validar_chave("") == CIFRA_ERRO_CHAVE);
    assert(vigenere_validar_chave("1234!") == CIFRA_ERRO_CHAVE);
    assert(vigenere_validar_chave(NULL) == CIFRA_ERRO_PARAM);
    assert(vigenere_validar_chave(chave) == CIFRA_OK);

    assert(vigenere_criptografar(original, cifrado, chave) == CIFRA_OK);
    vigenere_exibir_chave_utilizada(chave);

    assert(vigenere_descriptografar(cifrado, decifrado, chave) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);
}

static void testar_erros_parametros(void)
{
    char buf[16];
    int chave;

    assert(cifra_criptografar(NULL, buf, 1) == CIFRA_ERRO_PARAM);
    assert(cifra_criptografar("abc", NULL, 1) == CIFRA_ERRO_PARAM);
    assert(cifra_descriptografar(NULL, buf, 1) == CIFRA_ERRO_PARAM);
    assert(cifra_criptografar_aleatorio("abc", buf, NULL) == CIFRA_ERRO_PARAM);
    assert(cifra_criptografar_aleatorio(NULL, buf, &chave) == CIFRA_ERRO_PARAM);
    assert(vigenere_criptografar("abc", buf, "123") == CIFRA_ERRO_CHAVE);
}

int main(void)
{
    testar_deslocamento_limites();
    testar_criptografar_descriptografar();
    testar_chave_aleatoria();
    testar_vigenere();
    testar_erros_parametros();

    printf("Todos os testes do modulo cifra passaram com sucesso.\n");
    return 0;
}
