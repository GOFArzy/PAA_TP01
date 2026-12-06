#include <stdio.h>
#include <string.h>
#include "criptoanalise.h"
#include "cifra.h"

// Frequencias percentuais padrao da lingua portuguesa (tabela do enunciado)
static const double FREQ_PORTUGUES[CRIPTO_ALFABETO_TAM] = {
    14.63, // a
     1.04, // b
     3.88, // c
     4.99, // d
    12.57, // e
     1.02, // f
     1.30, // g
     1.28, // h
     6.18, // i
     0.40, // j
     0.02, // k
     2.78, // l
     4.74, // m
     5.05, // n
    10.73, // o
     2.52, // p
     1.20, // q
     6.53, // r
     7.81, // s
     4.34, // t
     4.63, // u
     1.67, // v
     0.01, // w
     0.21, // x
     0.01, // y
     0.47  // z
};

static int indice_letra_ascii(char c)
{
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a';
    }
    return -1;
}

const double *criptoanalise_tabela_portugues(void)
{
    return FREQ_PORTUGUES;
}

int criptoanalise_contar_frequencias(const char *texto_cifrado, TabelaFrequencia *tabela)
{
    size_t i;
    int idx;

    if (texto_cifrado == NULL || tabela == NULL) {
        return CRIPTO_ERRO_PARAM;
    }

    for (idx = 0; idx < CRIPTO_ALFABETO_TAM; idx++) {
        tabela->contagem[idx] = 0;
        tabela->percentual[idx] = 0.0;
    }
    tabela->total_letras = 0;

    // Contabiliza apenas letras ASCII (espacos, digitos e pontuacao sao ignorados)
    for (i = 0; texto_cifrado[i] != '\0'; i++) {
        idx = indice_letra_ascii(texto_cifrado[i]);
        if (idx >= 0) {
            tabela->contagem[idx]++;
            tabela->total_letras++;
        }
    }

    if (tabela->total_letras == 0) {
        return CRIPTO_ERRO_SEM_LETRAS;
    }

    for (idx = 0; idx < CRIPTO_ALFABETO_TAM; idx++) {
        tabela->percentual[idx] =
            ((double)tabela->contagem[idx] * 100.0) / (double)tabela->total_letras;
    }

    return CRIPTO_OK;
}

void criptoanalise_exibir_tabela(const TabelaFrequencia *tabela)
{
    int i;
    int metade = CRIPTO_ALFABETO_TAM / 2;

    if (tabela == NULL) {
        return;
    }

    printf("\n=== Tabela de Frequencias no Texto Cifrado (Total de letras: %d) ===\n",
           tabela->total_letras);
    printf("Letra | Ocor. |  Texto(%%) | PT-BR(%%)  ||  Letra | Ocor. |  Texto(%%) | PT-BR(%%)\n");
    printf("------+-------+-----------+-----------++--------+-------+-----------+----------\n");

    for (i = 0; i < metade; i++) {
        int j = i + metade;
        printf("  %c   | %5d |   %6.2f%% |  %6.2f%%  ||    %c   | %5d |   %6.2f%% |  %6.2f%%\n",
               'a' + i, tabela->contagem[i], tabela->percentual[i], FREQ_PORTUGUES[i],
               'a' + j, tabela->contagem[j], tabela->percentual[j], FREQ_PORTUGUES[j]);
    }
    printf("-------------------------------------------------------------------------------\n");
}

double criptoanalise_calcular_chi2(const TabelaFrequencia *tabela, int chave_candidata)
{
    int i;
    int k;
    double chi2 = 0.0;

    if (tabela == NULL || tabela->total_letras <= 0) {
        return -1.0;
    }

    k = cifra_normalizar_deslocamento(chave_candidata);

    for (i = 0; i < CRIPTO_ALFABETO_TAM; i++) {
        int idx_cifrado = (i + k) % CRIPTO_ALFABETO_TAM;
        double observado = tabela->percentual[idx_cifrado];
        double esperado = FREQ_PORTUGUES[i];
        double diferenca = observado - esperado;

        chi2 += (diferenca * diferenca) / esperado;
    }

    return chi2;
}

int criptoanalise_analisar(const TabelaFrequencia *tabela, ResultadoCriptoanalise *resultado)
{
    CandidatoChave candidatos[CRIPTO_ALFABETO_TAM];
    int k;
    int i;
    int j;

    if (tabela == NULL || resultado == NULL) {
        return CRIPTO_ERRO_PARAM;
    }
    if (tabela->total_letras <= 0) {
        return CRIPTO_ERRO_SEM_LETRAS;
    }

    // Avalia todas as 26 chaves possiveis do alfabeto [0..25]
    for (k = 0; k < CRIPTO_ALFABETO_TAM; k++) {
        candidatos[k].chave = k;
        candidatos[k].erro_chi2 = criptoanalise_calcular_chi2(tabela, k);
    }

    // Ordenacao por insercao crescente pelo menor erro Qui-quadrado
    for (i = 1; i < CRIPTO_ALFABETO_TAM; i++) {
        CandidatoChave atual = candidatos[i];
        j = i - 1;
        while (j >= 0 && candidatos[j].erro_chi2 > atual.erro_chi2) {
            candidatos[j + 1] = candidatos[j];
            j--;
        }
        candidatos[j + 1] = atual;
    }

    resultado->chave_chute = candidatos[0].chave;
    resultado->menor_erro = candidatos[0].erro_chi2;
    resultado->qtd_candidatos = CRIPTO_TOP_N;

    for (i = 0; i < CRIPTO_TOP_N; i++) {
        resultado->top3[i] = candidatos[i];
    }

    return CRIPTO_OK;
}

static void gerar_previa_descriptografada(const char *texto_cifrado, int chave,
                                         char *saida, size_t tam_saida)
{
    char trecho[CRIPTO_PREVIA_MAX + 1];
    size_t i = 0;
    size_t ultimo_espaco = 0;
    int truncado = 0;

    if (texto_cifrado == NULL || saida == NULL || tam_saida == 0) {
        return;
    }

    while (texto_cifrado[i] != '\0' && i < CRIPTO_PREVIA_MAX) {
        char c = texto_cifrado[i];
        if (c == '\n' || c == '\r' || c == '\t') {
            c = ' ';
        }
        if (c == ' ') {
            ultimo_espaco = i;
        }
        trecho[i] = c;
        i++;
    }

    if (texto_cifrado[i] != '\0') {
        truncado = 1;
        if (ultimo_espaco > CRIPTO_PREVIA_MAX / 2) {
            i = ultimo_espaco;
        }
    }
    while (i > 0 && trecho[i - 1] == ' ') {
        i--;
    }
    trecho[i] = '\0';

    // Reutiliza o motor da cifra (Integrante 2) para gerar a previa decifrada
    cifra_descriptografar(trecho, saida, chave);

    if (truncado && strlen(saida) + 3 < tam_saida) {
        strcat(saida, "...");
    }
}

void criptoanalise_exibir_resultado(const char *texto_cifrado,
                                    const ResultadoCriptoanalise *resultado)
{
    int i;
    char previa[CRIPTO_PREVIA_MAX + 8];

    if (resultado == NULL) {
        return;
    }

    printf("\n=== Resultado da Criptoanalise (Metodo Qui-Quadrado) ===\n");
    printf("Chute da chave utilizada: %d (erro chi2 = %.2f)\n",
           resultado->chave_chute, resultado->menor_erro);

    printf("\n--- Ranking Top %d Chaves Candidatas + Previa de Texto ---\n",
           resultado->qtd_candidatos);
    for (i = 0; i < resultado->qtd_candidatos; i++) {
        int chave = resultado->top3[i].chave;
        double erro = resultado->top3[i].erro_chi2;

        if (texto_cifrado != NULL) {
            gerar_previa_descriptografada(texto_cifrado, chave, previa, sizeof(previa));
            printf("  #%d | Chave: %2d | Erro chi2: %8.2f | Previa: \"%s\"\n",
                   i + 1, chave, erro, previa);
        } else {
            printf("  #%d | Chave: %2d | Erro chi2: %8.2f\n",
                   i + 1, chave, erro);
        }
    }
    printf("------------------------------------------------------------\n");
}

int criptoanalise_executar(const char *texto_cifrado, int *chave_estimada)
{
    TabelaFrequencia tabela;
    ResultadoCriptoanalise resultado;
    int status;

    if (texto_cifrado == NULL) {
        return CRIPTO_ERRO_PARAM;
    }

    status = criptoanalise_contar_frequencias(texto_cifrado, &tabela);
    if (status != CRIPTO_OK) {
        if (status == CRIPTO_ERRO_SEM_LETRAS) {
            printf("Aviso: Nenhuma letra ASCII encontrada para analise de frequencia.\n");
        }
        return status;
    }

    criptoanalise_exibir_tabela(&tabela);

    status = criptoanalise_analisar(&tabela, &resultado);
    if (status != CRIPTO_OK) {
        return status;
    }

    criptoanalise_exibir_resultado(texto_cifrado, &resultado);

    if (chave_estimada != NULL) {
        *chave_estimada = resultado.chave_chute;
    }

    return CRIPTO_OK;
}
