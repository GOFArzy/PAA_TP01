#include "algoritmos.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Oraculo de forca bruta O(n*m) para validar o BMH
static size_t *busca_ingenua(const char *texto, size_t n_texto,
                             const char *padrao, size_t n_padrao,
                             size_t *n_ocorrencias) {
  *n_ocorrencias = 0;
  if (!texto || !padrao || n_padrao == 0 || n_padrao > n_texto) {
    return NULL;
  }

  size_t *res = malloc((n_texto - n_padrao + 1) * sizeof(size_t));
  assert(res != NULL);

  size_t qtd = 0;
  for (size_t i = 0; i <= n_texto - n_padrao; i++) {
    if (memcmp(texto + i, padrao, n_padrao) == 0) {
      res[qtd++] = i;
    }
  }

  if (qtd == 0) {
    free(res);
    return NULL;
  }
  *n_ocorrencias = qtd;
  return res;
}

static void verificar_igual_oraculo(const char *texto, size_t n_texto,
                                    const char *padrao, size_t n_padrao) {
  size_t n_bmh = 0, n_ref = 0;
  size_t *r_bmh = bmh_buscar(texto, n_texto, padrao, n_padrao, &n_bmh);
  size_t *r_ref = busca_ingenua(texto, n_texto, padrao, n_padrao, &n_ref);

  assert(n_bmh == n_ref);
  if (n_bmh > 0) {
    assert(r_bmh != NULL && r_ref != NULL);
    assert(memcmp(r_bmh, r_ref, n_bmh * sizeof(size_t)) == 0);
  } else {
    assert(r_bmh == NULL);
  }

  free(r_bmh);
  free(r_ref);
}

static void testar_casos_borda(void) {
  size_t n = 99;
  assert(bmh_buscar("abc", 3, "a", 1, NULL) == NULL);

  assert(bmh_buscar(NULL, 3, "a", 1, &n) == NULL && n == 0);
  assert(bmh_buscar("abc", 3, NULL, 1, &n) == NULL && n == 0);
  assert(bmh_buscar("abc", 3, "", 0, &n) == NULL && n == 0);
  assert(bmh_buscar("ab", 2, "abc", 3, &n) == NULL && n == 0);
  assert(bmh_buscar("", 0, "a", 1, &n) == NULL && n == 0);
}

static void testar_casos_classicos(void) {
  size_t n = 0;
  size_t *res = NULL;

  /* Ocorrencias sobrepostas */
  res = bmh_buscar("abababa", 7, "aba", 3, &n);
  assert(n == 3 && res[0] == 0 && res[1] == 2 && res[2] == 4);
  free(res);

  res = bmh_buscar("aaaa", 4, "aa", 2, &n);
  assert(n == 3 && res[0] == 0 && res[1] == 1 && res[2] == 2);
  free(res);

  /* Padrao de 1 caractere */
  res = bmh_buscar("banana", 6, "a", 1, &n);
  assert(n == 3 && res[0] == 1 && res[1] == 3 && res[2] == 5);
  free(res);

  /* Padrao igual ao texto */
  res = bmh_buscar("algoritmo", 9, "algoritmo", 9, &n);
  assert(n == 1 && res[0] == 0);
  free(res);

  /* Sem ocorrencias */
  res = bmh_buscar("estrutura de dados", 18, "grafo", 5, &n);
  assert(n == 0 && res == NULL);

  /* Bytes nulos e bytes altos (>127, UTF-8 / binario) */
  const char bin_txt[] = {'a', '\0', 'b', (char)0xFF, 'a', '\0', 'b'};
  const char bin_pat[] = {'a', '\0', 'b'};
  res = bmh_buscar(bin_txt, sizeof(bin_txt), bin_pat, sizeof(bin_pat), &n);
  assert(n == 2 && res[0] == 0 && res[1] == 4);
  free(res);

  /* UTF-8 */
  const char *utf8_txt = "busca exata com acentuação e ação";
  const char *utf8_pat = "ação";
  verificar_igual_oraculo(utf8_txt, strlen(utf8_txt), utf8_pat,
                          strlen(utf8_pat));
}

static void testar_aleatorios_contra_oraculo(void) {
  unsigned int seed = 12345u;
  char texto[512];
  char padrao[32];

  const char *alfabetos[] = {"ab", "ACGT", "0123456789abcdef"};
  for (size_t a = 0; a < 3; a++) {
    const char *alf = alfabetos[a];
    size_t tam_alf = strlen(alf);

    for (int rodada = 0; rodada < 50; rodada++) {
      size_t n_txt = 50 + (size_t)(rodada * 9);
      size_t n_pat = 1 + (size_t)(rodada % 12);

      for (size_t i = 0; i < n_txt; i++) {
        seed = seed * 1103515245u + 12345u;
        texto[i] = alf[(seed >> 16) % tam_alf];
      }
      for (size_t i = 0; i < n_pat; i++) {
        seed = seed * 1103515245u + 12345u;
        padrao[i] = alf[(seed >> 16) % tam_alf];
      }

      verificar_igual_oraculo(texto, n_txt, padrao, n_pat);
    }
  }
}

int main(void) {
  testar_casos_borda();
  testar_casos_classicos();
  testar_aleatorios_contra_oraculo();
  printf("Todos os testes do BMH passaram com sucesso!\n");
  return 0;
}
