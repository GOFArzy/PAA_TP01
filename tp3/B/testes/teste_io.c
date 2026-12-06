#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cifra.h"
#include "io.h"

int main(void)
{
    char buf[256];
    size_t subs = 0;

    // Teste de normalizacao de acentos
    assert(io_normalizar_acentos("Ação, café, ônibus, PÁSSARO, çÇ!", buf, &subs) == IO_OK);
    assert(strcmp(buf, "Acao, cafe, onibus, PASSARO, cC!") == 0);
    assert(subs == 7);

    // Teste de gravacao e leitura
    const char *tmp = "testes/tmp_io.txt";
    const char *msg = "Teste simples de arquivo.\n";
    char *lido = NULL;
    size_t tam = 0;

    assert(io_ler_arquivo("nao_existe.txt", &lido, &tam) == IO_ERRO_ARQUIVO);
    assert(io_gravar_arquivo(tmp, msg, strlen(msg)) == IO_OK);
    assert(io_ler_arquivo(tmp, &lido, &tam) == IO_OK);
    assert(strcmp(lido, msg) == 0);
    free(lido);
    remove(tmp);

    // Teste integrado com arquivo em portugues
    char *ent = NULL;
    assert(io_ler_arquivo("testes/texto_teste_pt.txt", &ent, &tam) == IO_OK);
    io_normalizar_acentos(ent, ent, &subs);
    tam = strlen(ent);

    char *cif = (char *)malloc(tam + 1);
    char *dec = (char *)malloc(tam + 1);
    assert(cif && dec);
    assert(cifra_criptografar(ent, cif, 5) == CIFRA_OK);
    assert(cifra_descriptografar(cif, dec, 5) == CIFRA_OK);
    assert(strcmp(dec, ent) == 0);

    free(ent);
    free(cif);
    free(dec);

    printf("Testes de io passaram.\n");
    return 0;
}
