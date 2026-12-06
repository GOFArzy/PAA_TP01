#include "io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int io_ler_arquivo(const char *caminho, char **conteudo, size_t *tamanho)
{
    FILE *f;
    long tam;
    char *buf;

    if (!caminho || !conteudo || !tamanho)
        return IO_ERRO_PARAM;

    *conteudo = NULL;
    *tamanho = 0;

    f = fopen(caminho, "rb");
    if (!f)
        return IO_ERRO_ARQUIVO;

    fseek(f, 0, SEEK_END);
    tam = ftell(f);
    if (tam <= 0) {
        fclose(f);
        return (tam == 0) ? IO_ERRO_VAZIO : IO_ERRO_ARQUIVO;
    }
    rewind(f);

    buf = (char *)malloc((size_t)tam + 1);
    if (!buf) {
        fclose(f);
        return IO_ERRO_MEMORIA;
    }

    if (fread(buf, 1, (size_t)tam, f) != (size_t)tam) {
        free(buf);
        fclose(f);
        return IO_ERRO_ARQUIVO;
    }
    fclose(f);

    buf[tam] = '\0';
    *conteudo = buf;
    *tamanho = (size_t)tam;
    return IO_OK;
}

int io_gravar_arquivo(const char *caminho, const char *conteudo, size_t tamanho)
{
    FILE *f;

    if (!caminho || !conteudo)
        return IO_ERRO_PARAM;

    f = fopen(caminho, "wb");
    if (!f)
        return IO_ERRO_ARQUIVO;

    if (tamanho > 0 && fwrite(conteudo, 1, tamanho, f) != tamanho) {
        fclose(f);
        return IO_ERRO_ARQUIVO;
    }

    fclose(f);
    return IO_OK;
}

void io_exibir_texto(const char *titulo, const char *conteudo)
{
    size_t tam;

    if (!conteudo)
        return;

    tam = strlen(conteudo);
    printf("\n--- %s (%zu bytes) ---\n%s", titulo ? titulo : "Texto", tam, conteudo);
    if (tam > 0 && conteudo[tam - 1] != '\n')
        printf("\n");
    printf("--------------------------\n");
}

int io_ler_linha(const char *prompt, char *buffer, size_t tam)
{
    size_t len;

    if (!buffer || tam == 0)
        return IO_ERRO_PARAM;

    if (prompt)
        printf("%s", prompt);

    if (!fgets(buffer, (int)tam, stdin)) {
        buffer[0] = '\0';
        return IO_ERRO_ARQUIVO;
    }

    len = strlen(buffer);
    while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r'))
        buffer[--len] = '\0';

    return IO_OK;
}

int io_ler_inteiro(const char *prompt, int *valor)
{
    char linha[64];
    char *fim;
    long v;

    if (!valor)
        return IO_ERRO_PARAM;

    if (io_ler_linha(prompt, linha, sizeof(linha)) != IO_OK || linha[0] == '\0')
        return IO_ERRO_PARAM;

    v = strtol(linha, &fim, 10);
    if (fim == linha || *fim != '\0')
        return IO_ERRO_PARAM;

    *valor = (int)v;
    return IO_OK;
}

int io_normalizar_acentos(const char *entrada, char *saida, size_t *substituicoes)
{
    size_t i = 0, j = 0, cont = 0;

    if (!entrada || !saida)
        return IO_ERRO_PARAM;

    // Ignora BOM UTF-8 se o arquivo tiver
    if ((unsigned char)entrada[0] == 0xEF &&
        (unsigned char)entrada[1] == 0xBB &&
        (unsigned char)entrada[2] == 0xBF) {
        i = 3;
    }

    while (entrada[i] != '\0') {
        if ((unsigned char)entrada[i] == 0xC3 && entrada[i + 1] != '\0') {
            char c = '\0';
            switch ((unsigned char)entrada[i + 1]) {
                case 0x80: case 0x81: case 0x82: case 0x83: c = 'A'; break;
                case 0x87: c = 'C'; break;
                case 0x89: case 0x8A: c = 'E'; break;
                case 0x8D: c = 'I'; break;
                case 0x93: case 0x94: case 0x95: c = 'O'; break;
                case 0x9A: case 0x9C: c = 'U'; break;
                case 0xA0: case 0xA1: case 0xA2: case 0xA3: c = 'a'; break;
                case 0xA7: c = 'c'; break;
                case 0xA9: case 0xAA: c = 'e'; break;
                case 0xAD: c = 'i'; break;
                case 0xB3: case 0xB4: case 0xB5: c = 'o'; break;
                case 0xBA: case 0xBC: c = 'u'; break;
            }
            if (c != '\0') {
                saida[j++] = c;
                i += 2;
                cont++;
                continue;
            }
        }
        saida[j++] = entrada[i++];
    }
    saida[j] = '\0';

    if (substituicoes)
        *substituicoes = cont;

    return IO_OK;
}
