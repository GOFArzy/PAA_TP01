#include "algoritmos.h"
#include <stdlib.h>

#define ALFABETO 256
#define CAPACIDADE_INICIAL 16

static void bmh_preprocessar(const char *padrao, size_t n_padrao,
                             size_t shift[ALFABETO]) {
  for (size_t i = 0; i < ALFABETO; i++) {
    shift[i] = n_padrao;
  }
  // Omite o ultimo caractere do padrao para garantir deslocamento >= 1
  for (size_t i = 0; i < n_padrao - 1; i++) {
    shift[(unsigned char)padrao[i]] = n_padrao - 1 - i;
  }
}

static int registrar_ocorrencia(size_t **ocorrencias, size_t *qtd,
                                size_t *capacidade, size_t pos) {
  if (*qtd == *capacidade) {
    size_t nova_cap = (*capacidade == 0) ? CAPACIDADE_INICIAL : (*capacidade * 2);
    size_t *tmp = realloc(*ocorrencias, nova_cap * sizeof(size_t));
    if (!tmp) {
      return 0;
    }
    *ocorrencias = tmp;
    *capacidade = nova_cap;
  }
  (*ocorrencias)[(*qtd)++] = pos;
  return 1;
}

size_t *bmh_buscar(const char *texto, size_t n_texto, const char *padrao,
                   size_t n_padrao, size_t *n_ocorrencias) {
  if (!n_ocorrencias) {
    return NULL;
  }
  *n_ocorrencias = 0;

  if (!texto || !padrao || n_padrao == 0 || n_padrao > n_texto) {
    return NULL;
  }

  size_t shift[ALFABETO];
  bmh_preprocessar(padrao, n_padrao, shift);

  size_t *ocorrencias = NULL;
  size_t qtd = 0;
  size_t capacidade = 0;

  size_t limite = n_texto - n_padrao;
  size_t i = 0;

  while (i <= limite) {
    size_t j = n_padrao;
    while (j > 0 && texto[i + j - 1] == padrao[j - 1]) {
      j--;
    }

    if (j == 0) {
      if (!registrar_ocorrencia(&ocorrencias, &qtd, &capacidade, i)) {
        free(ocorrencias);
        *n_ocorrencias = 0;
        return NULL;
      }
    }

    // Desloca pelo ultimo caractere alinhado da janela no texto
    size_t salto = shift[(unsigned char)texto[i + n_padrao - 1]];
    if (salto > limite - i) {
      break;
    }
    i += salto;
  }

  *n_ocorrencias = qtd;
  return ocorrencias;
}
