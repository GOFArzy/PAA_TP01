#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cifra.h"
#include "criptoanalise.h"

static void carregar_arquivo_local(const char *caminho, char *buffer, size_t max_tam)
{
    FILE *f = fopen(caminho, "rb");
    size_t lidos;

    assert(f != NULL);
    lidos = fread(buffer, 1, max_tam - 1, f);
    buffer[lidos] = '\0';
    fclose(f);
}

static void testar_tabela_portugues(void)
{
    const double *pt = criptoanalise_tabela_portugues();
    double soma = 0.0;
    int i;

    assert(pt != NULL);
    for (i = 0; i < CRIPTO_ALFABETO_TAM; i++) {
        assert(pt[i] > 0.0);
        soma += pt[i];
    }
    // A tabela do enunciado soma 100.01% devido ao arredondamento em 2 casas decimais
    assert(fabs(soma - 100.01) < 1e-6);
}

static void testar_contagem_e_erros(void)
{
    TabelaFrequencia tab;
    ResultadoCriptoanalise res;

    // Ignora espacos, numeros, pontuacao e trata maiusculas/minusculas igualmente
    assert(criptoanalise_contar_frequencias("Aaa b! 123\n\t?.,", &tab) == CRIPTO_OK);
    assert(tab.total_letras == 4);
    assert(tab.contagem[0] == 3); // 'a'
    assert(tab.contagem[1] == 1); // 'b'
    assert(fabs(tab.percentual[0] - 75.0) < 1e-6);
    assert(fabs(tab.percentual[1] - 25.0) < 1e-6);

    // Sem letras validas
    assert(criptoanalise_contar_frequencias("12345 !@# \n", &tab) == CRIPTO_ERRO_SEM_LETRAS);
    assert(criptoanalise_analisar(&tab, &res) == CRIPTO_ERRO_SEM_LETRAS);

    // Parametros nulos
    assert(criptoanalise_contar_frequencias(NULL, &tab) == CRIPTO_ERRO_PARAM);
    assert(criptoanalise_contar_frequencias("abc", NULL) == CRIPTO_ERRO_PARAM);
    assert(criptoanalise_analisar(NULL, &res) == CRIPTO_ERRO_PARAM);
    assert(criptoanalise_analisar(&tab, NULL) == CRIPTO_ERRO_PARAM);
    assert(criptoanalise_calcular_chi2(NULL, 3) < 0.0);
    assert(criptoanalise_executar(NULL, NULL) == CRIPTO_ERRO_PARAM);
    assert(criptoanalise_executar("9999!", NULL) == CRIPTO_ERRO_SEM_LETRAS);
}

static void testar_quebra_todas_chaves_texto_longo(void)
{
    char original[4096];
    char cifrado[4096];
    char decifrado[4096];
    int chave;

    carregar_arquivo_local("testes/texto_longo_pt.txt", original, sizeof(original));

    for (chave = 1; chave < CRIPTO_ALFABETO_TAM; chave++) {
        TabelaFrequencia tab;
        ResultadoCriptoanalise res;

        assert(cifra_criptografar(original, cifrado, chave) == CIFRA_OK);
        assert(criptoanalise_contar_frequencias(cifrado, &tab) == CRIPTO_OK);
        assert(criptoanalise_analisar(&tab, &res) == CRIPTO_OK);

        // Em texto longo, o chute principal deve acertar todas as 25 chaves
        assert(res.chave_chute == chave);
        assert(res.top3[0].chave == chave);
        assert(res.top3[0].erro_chi2 <= res.top3[1].erro_chi2);
        assert(res.top3[1].erro_chi2 <= res.top3[2].erro_chi2);

        assert(cifra_descriptografar(cifrado, decifrado, res.chave_chute) == CIFRA_OK);
        assert(strcmp(decifrado, original) == 0);
    }
}

static void demonstrar_saida_integrada_aleatoria(void)
{
    char original[4096];
    char cifrado[4096];
    char decifrado[4096];
    int chave_real = 0;
    int chave_estimada = -1;

    carregar_arquivo_local("testes/texto_longo_pt.txt", original, sizeof(original));

    assert(cifra_criptografar_aleatorio(original, cifrado, &chave_real) == CIFRA_OK);
    assert(chave_real >= 1 && chave_real <= 25);

    printf("\n[Teste Integrado - Texto Longo com Chave Aleatoria]\n");
    assert(criptoanalise_executar(cifrado, &chave_estimada) == CRIPTO_OK);
    cifra_exibir_chave_utilizada(chave_real);

    assert(chave_estimada == chave_real);
    assert(cifra_descriptografar(cifrado, decifrado, chave_estimada) == CIFRA_OK);
    assert(strcmp(decifrado, original) == 0);
}

static void avaliar_acuracia_curto_vs_longo(const char *nome, const char *caminho)
{
    char original[4096];
    char cifrado[4096];
    int acertos_top1 = 0;
    int acertos_top3 = 0;
    int chave;
    TabelaFrequencia tab_exemplo;
    int letras = 0;

    carregar_arquivo_local(caminho, original, sizeof(original));
    criptoanalise_contar_frequencias(original, &tab_exemplo);
    letras = tab_exemplo.total_letras;

    for (chave = 1; chave < CRIPTO_ALFABETO_TAM; chave++) {
        TabelaFrequencia tab;
        ResultadoCriptoanalise res;
        int i;

        assert(cifra_criptografar(original, cifrado, chave) == CIFRA_OK);
        assert(criptoanalise_contar_frequencias(cifrado, &tab) == CRIPTO_OK);
        assert(criptoanalise_analisar(&tab, &res) == CRIPTO_OK);

        if (res.chave_chute == chave) {
            acertos_top1++;
        }
        for (i = 0; i < res.qtd_candidatos; i++) {
            if (res.top3[i].chave == chave) {
                acertos_top3++;
                break;
            }
        }
    }

    printf("[Comparativo %s (%d letras)] Acerto Top-1: %d/25 (%.1f%%) | Acerto no Top-3: %d/25 (%.1f%%)\n",
           nome, letras,
           acertos_top1, (acertos_top1 * 100.0) / 25.0,
           acertos_top3, (acertos_top3 * 100.0) / 25.0);
}

static void demonstrar_texto_curto_e_medio(void)
{
    char original[4096];
    char cifrado[4096];
    int chave_estimada = -1;

    printf("\n[Demonstracao Texto Curto (chave real = 7)]\n");
    carregar_arquivo_local("testes/texto_curto_pt.txt", original, sizeof(original));
    assert(cifra_criptografar(original, cifrado, 7) == CIFRA_OK);
    assert(criptoanalise_executar(cifrado, &chave_estimada) == CRIPTO_OK);
    cifra_exibir_chave_utilizada(7);

    printf("\n[Comparativo de Acuracia por Tamanho de Texto (chaves 1..25)]\n");
    avaliar_acuracia_curto_vs_longo("Muito curto", "testes/texto_extremo_curto.txt");
    avaliar_acuracia_curto_vs_longo("Curto", "testes/texto_curto_pt.txt");
    avaliar_acuracia_curto_vs_longo("Medio", "testes/texto_medio_pt.txt");
    avaliar_acuracia_curto_vs_longo("Longo", "testes/texto_longo_pt.txt");
}

int main(void)
{
    testar_tabela_portugues();
    testar_contagem_e_erros();
    testar_quebra_todas_chaves_texto_longo();
    demonstrar_saida_integrada_aleatoria();
    demonstrar_texto_curto_e_medio();

    printf("\nTodos os testes do modulo criptoanalise passaram com sucesso.\n");
    return 0;
}
