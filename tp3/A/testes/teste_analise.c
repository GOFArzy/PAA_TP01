#include "algoritmos.h"
#include "analise.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A analise precisa achar exatamente as mesmas ocorrencias que as buscas reais
static void conferir_contagem(const char *t, size_t n, const char *p, size_t m) {
  size_t n1 = 0, n2 = 0;
  size_t *r1 = bmh_buscar(t, n, p, m, &n1);
  size_t *r2 = bm_buscar(t, n, p, m, &n2);
  EstatisticasBusca a, b;
  bmh_analisar(t, n, p, m, &a);
  bm_analisar(t, n, p, m, &b);
  assert(a.ocorrencias == n1);
  assert(b.ocorrencias == n2);
  assert(n1 == n2);
  if (n > 0 && m > 0 && m <= n) {
    assert(a.janelas >= 1 && b.janelas >= 1);
    assert(a.comparacoes >= a.janelas && b.comparacoes >= b.janelas);
    // cada janela custa no maximo m comparacoes
    assert(a.comparacoes <= a.janelas * m && b.comparacoes <= b.janelas * m);
  }
  free(r1);
  free(r2);
}

static void testar_entradas_invalidas(void) {
  EstatisticasBusca e;
  e.comparacoes = 99;
  bmh_analisar(NULL, 3, "a", 1, &e);
  assert(e.comparacoes == 0 && e.janelas == 0 && e.ocorrencias == 0);
  bm_analisar("abc", 3, "", 0, &e);
  assert(e.comparacoes == 0 && e.janelas == 0 && e.ocorrencias == 0);
  bm_analisar("ab", 2, "abc", 3, &e);
  assert(e.comparacoes == 0 && e.ocorrencias == 0);
  bmh_analisar("abc", 3, "a", 1, NULL); // nao deve falhar
}

// Valores calculados a mao
static void testar_valores_conhecidos(void) {
  EstatisticasBusca e;
  // texto "aaaaaaaa" (n=8), padrao "baa" (m=3): BMH tem 6 janelas, shift 1,
  // cada janela compara a, a e depois falha em 'b' => 3 comparacoes
  bmh_analisar("aaaaaaaa", 8, "baa", 3, &e);
  assert(e.janelas == 6);
  assert(e.comparacoes == 18);
  assert(e.ocorrencias == 0);

  // padrao encontrado de primeira: "abc" em "abc" => 1 janela, 3 comparacoes
  bmh_analisar("abc", 3, "abc", 3, &e);
  assert(e.janelas == 1 && e.comparacoes == 3 && e.ocorrencias == 1);
  bm_analisar("abc", 3, "abc", 3, &e);
  assert(e.janelas == 1 && e.comparacoes == 3 && e.ocorrencias == 1);
}

// No pior caso do BMH (a^n x b a^(m-1)) o custo e (n-m+1)*m comparacoes,
// enquanto o BM se mantem proximo de n
static void testar_pior_caso(void) {
  size_t n = 20000, m = 64;
  char *t = malloc(n);
  char *p = malloc(m);
  memset(t, 'a', n);
  p[0] = 'b';
  memset(p + 1, 'a', m - 1);

  EstatisticasBusca a, b;
  bmh_analisar(t, n, p, m, &a);
  bm_analisar(t, n, p, m, &b);
  assert(a.comparacoes == (unsigned long long)(n - m + 1) * m);
  assert(b.comparacoes < 2ULL * n);
  assert(a.comparacoes > 20 * b.comparacoes);
  assert(a.ocorrencias == 0 && b.ocorrencias == 0);
  free(t);
  free(p);
}

static void testar_aleatorio(void) {
  srand(2024);
  for (int it = 0; it < 3000; it++) {
    size_t n = 1 + (size_t)(rand() % 80);
    size_t m = 1 + (size_t)(rand() % 10);
    int k = 1 + rand() % 4;
    char t[96], p[16];
    for (size_t i = 0; i < n; i++) t[i] = (char)('a' + rand() % k);
    for (size_t i = 0; i < m; i++) p[i] = (char)('a' + rand() % k);
    conferir_contagem(t, n, p, m);
  }
}

int main(void) {
  testar_entradas_invalidas();
  testar_valores_conhecidos();
  testar_pior_caso();
  testar_aleatorio();
  printf("Todos os testes da analise passaram com sucesso!\n");
  return 0;
}
