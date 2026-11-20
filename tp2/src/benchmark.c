#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#if defined(_WIN32)
#include <windows.h>
#endif

#include "mapa.h"
#include "dp.h"
#include "caminho.h"

#define ARQUIVO_CSV_PADRAO "benchmark_resultados.csv"
#define NUM_REPETICOES 5

// Retorna o tempo atual em milissegundos com alta precisao
static double obter_tempo_ms(void)
{
#if defined(_WIN32)
    static LARGE_INTEGER freq;
    static int inicializado = 0;
    LARGE_INTEGER contador;

    if (!inicializado) {
        QueryPerformanceFrequency(&freq);
        inicializado = 1;
    }
    QueryPerformanceCounter(&contador);
    return ((double)contador.QuadPart * 1000.0) / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
}

// Cria um mapa sintetico em memoria para benchmark
static int criar_mapa_benchmark(int linhas, int colunas, int hp_inicial, Mapa *mapa, unsigned int semente)
{
    int i, j;
    srand(semente);

    mapa->linhas = linhas;
    mapa->colunas = colunas;
    mapa->hp_inicial = hp_inicial;
    mapa->inicio_linha = linhas - 1;
    mapa->inicio_coluna = colunas - 1;
    mapa->fim_linha = 0;
    mapa->fim_coluna = 0;

    mapa->valor = (int **)calloc((size_t)linhas, sizeof(int *));
    if (mapa->valor == NULL)
        return 0;

    for (i = 0; i < linhas; i++) {
        mapa->valor[i] = (int *)calloc((size_t)colunas, sizeof(int));
        if (mapa->valor[i] == NULL) {
            for (int k = 0; k < i; k++)
                free(mapa->valor[k]);
            free(mapa->valor);
            mapa->valor = NULL;
            return 0;
        }
    }

    // Preenche celulas aleatoriamente (dano moderado e pocoes)
    for (i = 0; i < linhas; i++) {
        for (j = 0; j < colunas; j++) {
            if ((rand() % 100) < 30)
                mapa->valor[i][j] = (rand() % 20) + 1;  // pocao +1 a +20
            else
                mapa->valor[i][j] = -((rand() % 15) + 1); // dano -1 a -15
        }
    }

    // Garante uma rota viavel I -> F para execucao completa da DP e reconstrucao
    int ci = mapa->inicio_linha;
    int cj = mapa->inicio_coluna;
    mapa->valor[ci][cj] = 0;
    mapa->valor[mapa->fim_linha][mapa->fim_coluna] = 0;

    while (ci > 0 || cj > 0) {
        if (ci > 0 && cj > 0) {
            if (rand() % 2 == 0)
                ci--;
            else
                cj--;
        } else if (ci > 0) {
            ci--;
        } else {
            cj--;
        }
        mapa->valor[ci][cj] = 5; // celula segura
    }

    return 1;
}

int main(int argc, char *argv[])
{
    const char *arquivo_csv = (argc > 1) ? argv[1] : ARQUIVO_CSV_PADRAO;
    int dimensoes[][2] = {
        {20, 20},
        {50, 50},
        {100, 100},
        {150, 150},
        {200, 200},
        {300, 300},
        {400, 400},
        {500, 500}
    };
    int num_casos = sizeof(dimensoes) / sizeof(dimensoes[0]);

    printf("========================================================================\n");
    printf("  BENCHMARK EM C PURO: COMPLEXIDADE TEMPORAL DA DP (TP02 - PAA)\n");
    printf("========================================================================\n");
    printf("Execucoes por dimensao: %d repeticoes\n\n", NUM_REPETICOES);
    printf("%-12s | %-12s | %-18s | %-18s\n",
           "Dimensoes", "Celulas (N)", "Tempo Medio (ms)", "Desvio Padrao (ms)");
    printf("------------------------------------------------------------------------\n");

    FILE *fcsv = fopen(arquivo_csv, "w");
    if (fcsv == NULL) {
        fprintf(stderr, "Erro ao criar arquivo CSV '%s'\n", arquivo_csv);
        return EXIT_FAILURE;
    }
    fprintf(fcsv, "Linhas,Colunas,Celulas,Tempo_Medio_ms,Desvio_Padrao_ms\n");

    for (int idx = 0; idx < num_casos; idx++) {
        int l = dimensoes[idx][0];
        int c = dimensoes[idx][1];
        int n_celulas = l * c;
        double tempos[NUM_REPETICOES];
        double soma = 0.0;

        for (int rep = 0; rep < NUM_REPETICOES; rep++) {
            Mapa mapa;
            if (!criar_mapa_benchmark(l, c, 100, &mapa, (unsigned int)(l * 1000 + c + rep))) {
                fprintf(stderr, "Falha ao alocar mapa %dx%d\n", l, c);
                fclose(fcsv);
                return EXIT_FAILURE;
            }

            Solucao solucao;
            Coordenada *caminho = NULL;
            int passos = 0;

            // Medicao de tempo do algoritmo de DP + Reconstrucao em C
            double t_inicio = obter_tempo_ms();
            int status_dp = dp_resolver(&mapa, &solucao);
            if (status_dp && solucao.existe_caminho) {
                caminho_reconstruir(&mapa, &solucao, &caminho, &passos);
            }
            double t_fim = obter_tempo_ms();

            tempos[rep] = t_fim - t_inicio;
            soma += tempos[rep];

            // Limpeza de memoria a cada repeticao
            caminho_liberar(caminho);
            dp_liberar(&mapa, &solucao);
            mapa_liberar(&mapa);
        }

        double media = soma / NUM_REPETICOES;
        double soma_var = 0.0;
        for (int rep = 0; rep < NUM_REPETICOES; rep++) {
            soma_var += (tempos[rep] - media) * (tempos[rep] - media);
        }
        double desvio = sqrt(soma_var / (NUM_REPETICOES > 1 ? NUM_REPETICOES - 1 : 1));

        char str_dim[32];
        snprintf(str_dim, sizeof(str_dim), "%dx%d", l, c);
        printf("%-12s | %-12d | %-18.4f | %-18.4f\n", str_dim, n_celulas, media, desvio);
        fprintf(fcsv, "%d,%d,%d,%.4f,%.4f\n", l, c, n_celulas, media, desvio);
    }

    fclose(fcsv);
    printf("------------------------------------------------------------------------\n");
    printf("Medicoes salvas com sucesso em: %s\n", arquivo_csv);
    return EXIT_SUCCESS;
}
