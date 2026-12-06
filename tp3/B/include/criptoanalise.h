#ifndef CRIPTOANALISE_H
#define CRIPTOANALISE_H

// criptoanalise.h - Analise de frequencia e quebra da cifra de deslocamento

#define CRIPTO_OK               0
#define CRIPTO_ERRO_PARAM      -1  // ponteiro nulo ou parametro invalido
#define CRIPTO_ERRO_SEM_LETRAS -2  // texto sem letras ASCII para analise

#define CRIPTO_ALFABETO_TAM    26
#define CRIPTO_TOP_N            3
#define CRIPTO_PREVIA_MAX      72

typedef struct {
    int contagem[CRIPTO_ALFABETO_TAM];
    double percentual[CRIPTO_ALFABETO_TAM];
    int total_letras;
} TabelaFrequencia;

typedef struct {
    int chave;
    double erro_chi2;
} CandidatoChave;

typedef struct {
    int chave_chute;
    double menor_erro;
    CandidatoChave top3[CRIPTO_TOP_N];
    int qtd_candidatos;
} ResultadoCriptoanalise;

// retorna vetor constante de 26 posicoes com frequencias (%) da lingua portuguesa
const double *criptoanalise_tabela_portugues(void);

// conta ocorrencias de letras ASCII ('A'..'Z', 'a'..'z') ignorando demais chars
int criptoanalise_contar_frequencias(const char *texto_cifrado, TabelaFrequencia *tabela);

// imprime tabela formatada com frequencias encontradas e padrao do portugues
void criptoanalise_exibir_tabela(const TabelaFrequencia *tabela);

// calcula estatistica Qui-quadrado (chi2) para uma chave candidata
double criptoanalise_calcular_chi2(const TabelaFrequencia *tabela, int chave_candidata);

// analisa a tabela de frequencias e encontra o chute principal e o ranking Top 3
int criptoanalise_analisar(const TabelaFrequencia *tabela, ResultadoCriptoanalise *resultado);

// exibe o chute da chave e o Top 3 com previa das primeiras palavras descriptografadas
void criptoanalise_exibir_resultado(const char *texto_cifrado,
                                    const ResultadoCriptoanalise *resultado);

// fluxo completo: conta frequencias, exibe tabela, estima chaves e exibe resultado
int criptoanalise_executar(const char *texto_cifrado, int *chave_estimada);

#endif // CRIPTOANALISE_H
