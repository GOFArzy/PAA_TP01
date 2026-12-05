#include "analise.h"

#include <stdlib.h>
#include <string.h>

#define ALFABETO 256

void bmh_analisar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, EstatisticasBusca *est) {
  if (!est) {
    return;
  }
  memset(est, 0, sizeof(*est));
  if (!texto || !padrao || n_padrao == 0 || n_padrao > n_texto) {
    return;
  }

  size_t shift[ALFABETO];
  for (size_t i = 0; i < ALFABETO; i++) {
    shift[i] = n_padrao;
  }
  for (size_t i = 0; i < n_padrao - 1; i++) {
    shift[(unsigned char)padrao[i]] = n_padrao - 1 - i;
  }

  size_t limite = n_texto - n_padrao;
  size_t i = 0;
  while (i <= limite) {
    est->janelas++;
    size_t j = n_padrao;
    while (j > 0) {
      est->comparacoes++; // uma comparacao de caracteres
      if (texto[i + j - 1] != padrao[j - 1]) {
        break;
      }
      j--;
    }
    if (j == 0) {
      est->ocorrencias++;
    }
    size_t salto = shift[(unsigned char)texto[i + n_padrao - 1]];
    if (salto > limite - i) {
      break;
    }
    i += salto;
  }
}

void bm_analisar(const char *texto, size_t n_texto, const char *padrao,
                 size_t n_padrao, EstatisticasBusca *est) {
  if (!est) {
    return;
  }
  memset(est, 0, sizeof(*est));
  if (!texto || !padrao || n_padrao == 0 || n_padrao > n_texto) {
    return;
  }

  long ultima[ALFABETO];
  bm_tabela_mau_caractere(padrao, n_padrao, ultima);
  size_t *bom_sufixo = malloc(n_padrao * sizeof(size_t));
  if (!bom_sufixo) {
    return;
  }
  if (!bm_tabela_bom_sufixo(padrao, n_padrao, bom_sufixo)) {
    free(bom_sufixo);
    return;
  }

  size_t limite = n_texto - n_padrao;
  size_t i = 0;
  while (i <= limite) {
    est->janelas++;
    long j = (long)n_padrao - 1;
    while (j >= 0) {
      est->comparacoes++; // uma comparacao de caracteres
      if (padrao[j] != texto[i + (size_t)j]) {
        break;
      }
      j--;
    }

    size_t salto;
    if (j < 0) {
      est->ocorrencias++;
      salto = bom_sufixo[0];
    } else {
      long mau = j - ultima[(unsigned char)texto[i + (size_t)j]];
      size_t s_mau = (mau > 0) ? (size_t)mau : 1;
      salto = (bom_sufixo[j] > s_mau) ? bom_sufixo[j] : s_mau;
    }
    if (salto > limite - i) {
      break;
    }
    i += salto;
  }
  free(bom_sufixo);
}
