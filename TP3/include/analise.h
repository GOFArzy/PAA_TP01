#ifndef ANALISE_H
#define ANALISE_H

#include <stddef.h>

// analise.h - Extra: contagem de comparacoes de caracteres e de janelas
// (alinhamentos) testadas por BMH e BM.
//
// As funcoes de analise sao COPIAS INSTRUMENTADAS dos algoritmos de busca
// (bmh.c e bm.c): fazem exatamente o mesmo percurso, mas contam operacoes.
// Ficam separadas para que os algoritmos cronometrados nao tenham nenhum
// contador no laco principal e os tempos medidos nao sejam afetados.

typedef struct {
  unsigned long long comparacoes; // comparacoes texto[k] == padrao[j]
  unsigned long long janelas;     // alinhamentos do padrao testados
  size_t ocorrencias;             // ocorrencias encontradas (confere com a busca)
} EstatisticasBusca;

void bmh_analisar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, EstatisticasBusca *est);

void bm_analisar(const char *texto, size_t n_texto, const char *padrao,
                 size_t n_padrao, EstatisticasBusca *est);

// Tabelas de pre-processamento do BM, definidas em bm.c e reaproveitadas aqui
void bm_tabela_mau_caractere(const char *padrao, size_t m, long ultima[256]);
int bm_tabela_bom_sufixo(const char *padrao, size_t m, size_t *bom_sufixo);

#endif
