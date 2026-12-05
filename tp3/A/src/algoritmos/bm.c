#include "algoritmos.h"
#include <stdlib.h>

#define ALFABETO 256
#define CAPACIDADE_INICIAL 16

// Boyer-Moore completo: heuristica do mau caractere + heuristica do bom sufixo
// (regra forte). Comparacao da direita para a esquerda; o deslocamento de cada
// tentativa e o maior entre os valores propostos pelas duas heuristicas.

static size_t max_size(size_t a, size_t b) { return (a > b) ? a : b; }

// Mau caractere: ultima[c] = posicao mais a direita de c em padrao (ou -1)
void bm_tabela_mau_caractere(const char *padrao, size_t m,
                                    long ultima[ALFABETO]) {
  for (size_t c = 0; c < ALFABETO; c++) {
    ultima[c] = -1;
  }
  for (size_t j = 0; j < m; j++) {
    ultima[(unsigned char)padrao[j]] = (long)j;
  }
}

// suff[i] = tamanho do maior sufixo de padrao[0..i] que tambem e sufixo de
// todo o padrao (o proprio i = m-1 vale m)
static void bm_suffixes(const char *padrao, size_t m, size_t *suff) {
  suff[m - 1] = m;
  long g = (long)m - 1;
  long f = 0;
  for (long i = (long)m - 2; i >= 0; i--) {
    if (i > g && (long)suff[(size_t)i + m - 1 - (size_t)f] < i - g) {
      suff[i] = suff[(size_t)i + m - 1 - (size_t)f];
    } else {
      if (i < g) {
        g = i;
      }
      f = i;
      while (g >= 0 && padrao[g] == padrao[(size_t)g + m - 1 - (size_t)f]) {
        g--;
      }
      suff[i] = (size_t)(f - g);
    }
  }
}

// bom_sufixo[j] = deslocamento seguro quando ha falha na posicao j (com o
// sufixo padrao[j+1..m-1] ja casado). Preenche em tres passos (caso 2 -> caso 1
// sobrescreve na ordem correta, como na formulacao de Lecroq/Charras).
int bm_tabela_bom_sufixo(const char *padrao, size_t m,
                                size_t *bom_sufixo) {
  size_t *suff = malloc(m * sizeof(size_t));
  if (!suff) {
    return 0;
  }
  bm_suffixes(padrao, m, suff);

  for (size_t i = 0; i < m; i++) {
    bom_sufixo[i] = m;
  }

  // Caso 2: prefixo do padrao que e tambem sufixo do sufixo casado
  size_t j = 0;
  for (long i = (long)m - 1; i >= 0; i--) {
    if (suff[i] == (size_t)i + 1) {
      for (; j < (size_t)((long)m - 1 - i); j++) {
        if (bom_sufixo[j] == m) {
          bom_sufixo[j] = (size_t)((long)m - 1 - i);
        }
      }
    }
  }

  // Caso 1: o sufixo casado reaparece no padrao, precedido de outro caractere
  for (size_t i = 0; i + 1 <= m - 1; i++) {
    bom_sufixo[m - 1 - suff[i]] = m - 1 - i;
  }

  free(suff);
  return 1;
}

static int registrar_ocorrencia(size_t **ocorrencias, size_t *qtd,
                                size_t *capacidade, size_t pos) {
  if (*qtd == *capacidade) {
    size_t nova_cap =
        (*capacidade == 0) ? CAPACIDADE_INICIAL : (*capacidade * 2);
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

size_t *bm_buscar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, size_t *n_ocorrencias) {
  if (!n_ocorrencias) {
    return NULL;
  }
  *n_ocorrencias = 0;

  if (!texto || !padrao || n_padrao == 0 || n_padrao > n_texto) {
    return NULL;
  }

  long ultima[ALFABETO];
  bm_tabela_mau_caractere(padrao, n_padrao, ultima);

  size_t *bom_sufixo = malloc(n_padrao * sizeof(size_t));
  if (!bom_sufixo) {
    return NULL;
  }
  if (!bm_tabela_bom_sufixo(padrao, n_padrao, bom_sufixo)) {
    free(bom_sufixo);
    return NULL;
  }

  size_t *ocorrencias = NULL;
  size_t qtd = 0;
  size_t capacidade = 0;

  size_t limite = n_texto - n_padrao;
  size_t i = 0;

  while (i <= limite) {
    // j: indice (1-based menos 1) da primeira falha, da direita para a esquerda
    long j = (long)n_padrao - 1;
    while (j >= 0 && padrao[j] == texto[i + (size_t)j]) {
      j--;
    }

    size_t salto;
    if (j < 0) {
      if (!registrar_ocorrencia(&ocorrencias, &qtd, &capacidade, i)) {
        free(ocorrencias);
        free(bom_sufixo);
        *n_ocorrencias = 0;
        return NULL;
      }
      salto = bom_sufixo[0]; // permite ocorrencias sobrepostas
    } else {
      long mau = j - ultima[(unsigned char)texto[i + (size_t)j]];
      salto = max_size(bom_sufixo[j], (mau > 0) ? (size_t)mau : 1);
    }

    if (salto > limite - i) {
      break;
    }
    i += salto;
  }

  free(bom_sufixo);
  *n_ocorrencias = qtd;
  return ocorrencias;
}
