#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cifra.h"
#include "io.h"

#ifdef TEM_CRIPTOANALISE
#include "criptoanalise.h"
#endif

#define TAM_CAMINHO 512

static int rodar_operacao(int modo, const char *arq_in, const char *arq_out,
                          int chave_int, const char *chave_str, int normalizar)
{
    char *entrada = NULL, *saida = NULL;
    size_t tam = 0;
    int chave_real = 0, st;

    st = io_ler_arquivo(arq_in, &entrada, &tam);
    if (st != IO_OK) {
        if (st == IO_ERRO_VAZIO)
            printf("Erro: o arquivo '%s' esta vazio.\n", arq_in);
        else
            printf("Erro ao ler '%s'.\n", arq_in);
        return 1;
    }

    // Normaliza acentos antes de criptografar
    if (normalizar && (modo == 1 || modo == 3 || modo == 4)) {
        size_t subs = 0;
        io_normalizar_acentos(entrada, entrada, &subs);
        tam = strlen(entrada);
        if (subs > 0)
            printf("Acentos convertidos para ASCII: %zu\n", subs);
    }

    saida = (char *)malloc(tam + 1);
    if (!saida) {
        printf("Erro de memoria.\n");
        free(entrada);
        return 1;
    }

    if (modo == 1)
        st = cifra_criptografar(entrada, saida, chave_int);
    else if (modo == 2)
        st = cifra_descriptografar(entrada, saida, chave_int);
    else if (modo == 3)
        st = cifra_criptografar_aleatorio(entrada, saida, &chave_real);
    else if (modo == 4)
        st = vigenere_criptografar(entrada, saida, chave_str);
    else
        st = vigenere_descriptografar(entrada, saida, chave_str);

    if (st != CIFRA_OK) {
        printf("Erro na cifra (chave invalida ou parametro nulo).\n");
        free(entrada);
        free(saida);
        return 1;
    }

    if (io_gravar_arquivo(arq_out, saida, tam) != IO_OK) {
        printf("Erro ao gravar '%s'.\n", arq_out);
        free(entrada);
        free(saida);
        return 1;
    }

    printf("\nArquivo salvo em '%s'.\n", arq_out);
    io_exibir_texto("Resultado", saida);

    if (modo == 1 || modo == 2) {
        cifra_exibir_chave_utilizada(chave_int);
    } else if (modo == 3) {
#ifdef TEM_CRIPTOANALISE
        int chave_estimada = -1;
        criptoanalise_executar(saida, &chave_estimada);
#else
        printf("Modulo de criptoanalise (tabela de frequencias e chute) ainda nao integrado.\n");
#endif
        printf("\nChave real utilizada na criptografia:\n");
        cifra_exibir_chave_utilizada(chave_real);
    } else {
        vigenere_exibir_chave_utilizada(chave_str);
    }

    free(entrada);
    free(saida);
    return 0;
}

int main(int argc, char *argv[])
{
    int normalizar = 1;
    int op = -1;

    // Execucao direta via linha de comando
    if (argc > 1) {
        const char *flag = argv[1];
        int norm_cli = 1;

        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--sem-normalizar") == 0)
                norm_cli = 0;
        }

        if (strcmp(flag, "-c") == 0 && argc >= 5)
            return rodar_operacao(1, argv[2], argv[3], atoi(argv[4]), NULL, norm_cli);
        if (strcmp(flag, "-d") == 0 && argc >= 5)
            return rodar_operacao(2, argv[2], argv[3], atoi(argv[4]), NULL, 0);
        if (strcmp(flag, "-a") == 0 && argc >= 4)
            return rodar_operacao(3, argv[2], argv[3], 0, NULL, norm_cli);
        if (strcmp(flag, "-vc") == 0 && argc >= 5)
            return rodar_operacao(4, argv[2], argv[3], 0, argv[4], norm_cli);
        if (strcmp(flag, "-vd") == 0 && argc >= 5)
            return rodar_operacao(5, argv[2], argv[3], 0, argv[4], 0);

        printf("Uso:\n");
        printf("  %s                                  (menu interativo)\n", argv[0]);
        printf("  %s -c  <in> <out> <chave> [--sem-normalizar]\n", argv[0]);
        printf("  %s -d  <in> <out> <chave>\n", argv[0]);
        printf("  %s -a  <in> <out> [--sem-normalizar]\n", argv[0]);
        printf("  %s -vc <in> <out> <palavra> [--sem-normalizar]\n", argv[0]);
        printf("  %s -vd <in> <out> <palavra>\n", argv[0]);
        return (strcmp(flag, "-h") == 0 || strcmp(flag, "--help") == 0) ? 0 : 1;
    }

    while (1) {
        char arq_in[TAM_CAMINHO], arq_out[TAM_CAMINHO], palavra[256];
        int chave = 0;

        printf("\n=== TP3 - Tarefa B: Cifra de Deslocamento ===\n");
        printf("Normalizacao de acentos: %s\n", normalizar ? "ATIVADA" : "DESATIVADA");
        printf("1. Criptografar arquivo (Cesar)\n");
        printf("2. Descriptografar arquivo (Cesar)\n");
        printf("3. Criptografar com chave aleatoria + analise\n");
        printf("4. Criptografar arquivo (Vigenere)\n");
        printf("5. Descriptografar arquivo (Vigenere)\n");
        printf("6. Ligar/Desligar normalizacao de acentos\n");
        printf("0. Sair\n");

        if (io_ler_inteiro("Opcao: ", &op) != IO_OK) {
            printf("Digite um numero valido.\n");
            continue;
        }
        if (op == 0)
            break;
        if (op == 6) {
            normalizar = !normalizar;
            continue;
        }
        if (op < 1 || op > 5) {
            printf("Opcao invalida.\n");
            continue;
        }

        if (io_ler_linha("Arquivo de entrada: ", arq_in, sizeof(arq_in)) != IO_OK || arq_in[0] == '\0')
            continue;
        if (io_ler_linha("Arquivo de saida: ", arq_out, sizeof(arq_out)) != IO_OK || arq_out[0] == '\0')
            continue;

        if (op == 1 || op == 2) {
            if (io_ler_inteiro("Chave inteira x: ", &chave) != IO_OK) {
                printf("Chave invalida.\n");
                continue;
            }
            rodar_operacao(op, arq_in, arq_out, chave, NULL, normalizar);
        } else if (op == 3) {
            rodar_operacao(3, arq_in, arq_out, 0, NULL, normalizar);
        } else {
            if (io_ler_linha("Palavra-chave: ", palavra, sizeof(palavra)) == IO_OK && palavra[0] != '\0')
                rodar_operacao(op, arq_in, arq_out, 0, palavra, normalizar);
        }
    }

    return 0;
}
