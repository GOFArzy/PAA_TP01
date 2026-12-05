#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SEMENTE_PADRAO 42ULL

static const char ALFABETO_ASCII[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789     .,;:-";
static const char ALFABETO_DNA[] = "ACGT";
 
// PRNG splitmix64: simples, portavel e identico em qualquer plataforma
static uint64_t estado_rng;
 
static uint64_t rng_proximo(void) {
  uint64_t z = (estado_rng += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}
 
//  utilitarios
 
static void *alocar(size_t n) {
  void *p = malloc(n + 1);
  if (!p) {
    fprintf(stderr, "Falha de alocacao (%zu bytes).\n", n);
    exit(EXIT_FAILURE);
  }
  return p;
}
 
static char *gerar_aleatorio(const char *alfabeto, size_t tam_alfabeto,
                             size_t n) {
  char *s = alocar(n);
  for (size_t i = 0; i < n; i++) {
    s[i] = alfabeto[rng_proximo() % tam_alfabeto];
  }
  s[n] = '\0';
  return s;
}
 
// Sobrescreve o texto com o padrao nas posicoes indicadas
static void injetar(char *texto, size_t n, const char *padrao, size_t m,
                    const size_t *posicoes, size_t k) {
  for (size_t i = 0; i < k; i++) {
    if (posicoes[i] + m <= n) {
      memcpy(texto + posicoes[i], padrao, m);
    }
  }
}
 
static void escrever_arquivo(const char *caminho, const char *dados,
                             size_t n) {
  FILE *fp = fopen(caminho, "wb");
  if (!fp) {
    fprintf(stderr,
            "Nao foi possivel criar '%s'. Execute da raiz do projeto e "
            "verifique se as pastas testes/textos e testes/padroes existem.\n",
            caminho);
    exit(EXIT_FAILURE);
  }
  if (n > 0 && fwrite(dados, 1, n, fp) != n) {
    fprintf(stderr, "Erro ao escrever '%s'.\n", caminho);
    fclose(fp);
    exit(EXIT_FAILURE);
  }
  fclose(fp);
}
 
static FILE *manifesto;
static int total_casos = 0;
 
static void registrar(const char *serie, const char *caso, const char *nome_txt,
                      const char *txt, size_t n_txt, const char *nome_pat,
                      const char *pat, size_t n_pat, const char *observacao) {
  char caminho_txt[256], caminho_pat[256];
  snprintf(caminho_txt, sizeof(caminho_txt), "testes/textos/%s", nome_txt);
  snprintf(caminho_pat, sizeof(caminho_pat), "testes/padroes/%s", nome_pat);
  escrever_arquivo(caminho_txt, txt, n_txt);
  escrever_arquivo(caminho_pat, pat, n_pat);
  fprintf(manifesto, "%s,%s,%s,%zu,%s,%zu,%s\n", serie, caso, caminho_txt, n_txt,
          caminho_pat, n_pat, observacao);
  total_casos++;
}
 
#define REG_STR(serie, caso, nt, txt, np, pat, obs)                            \
  registrar(serie, caso, nt, txt, strlen(txt), np, pat, strlen(pat), obs)
 
int main(int argc, char **argv) {
  estado_rng = (argc > 1) ? strtoull(argv[1], NULL, 10) : SEMENTE_PADRAO;
 
  manifesto = fopen("testes/manifesto.csv", "wb");
  if (!manifesto) {
    fprintf(stderr, "Nao foi possivel criar testes/manifesto.csv "
                    "(execute da raiz do projeto).\n");
    return EXIT_FAILURE;
  }
  fprintf(manifesto,
          "serie,caso,arquivo_texto,n_texto,arquivo_padrao,n_padrao,observacao\n");
 
  // 1. Casos funcionais (validacao e corretude)
  const char *texto_pt =
      "No casamento exato de padroes, o algoritmo Boyer-Moore-Horspool (BMH) "
      "simplifica o algoritmo Boyer-Moore (BM) utilizando apenas a heuristica "
      "de mau caractere baseada no ultimo caractere da janela atual. "
      "Esse algoritmo apresenta excelente desempenho pratico em textos "
      "naturais e permite comparar algoritmos de busca exata com rigor.\n";
  REG_STR("funcional", "pt_comum", "func_portugues.txt", texto_pt,
          "func_pat_algoritmo.txt", "algoritmo",
          "Ocorrencias multiplas em texto em portugues");
  REG_STR("funcional", "pt_ausente", "func_portugues.txt", texto_pt,
          "func_pat_ausente.txt", "quicksort", "Padrao inexistente no texto");
  REG_STR("funcional", "sobreposto", "func_sobreposto.txt", "ababababacabaababa",
          "func_pat_sobreposto.txt", "aba",
          "Ocorrencias sobrepostas (indices 0 2 4 6 10 13 15)");
 
  // 2. Serie 1: tempo x tamanho do texto n, padrao fixo m = 32 (ASCII)
  const char *padrao_s1 = "ALGORITMO_BOYER_MOORE_HORSPOOL32";
  size_t m_s1 = strlen(padrao_s1); // 32
  // n = 1 MB, 2 MB, ..., 8 MB (passo regular de 1 MB)
  for (size_t mb = 1; mb <= 8; mb++) {
    size_t n = mb * 1000000;
    char *txt = gerar_aleatorio(ALFABETO_ASCII, sizeof(ALFABETO_ASCII) - 1, n);
    size_t pos[5] = {n / 10, n / 3, n / 2, (3 * n) / 4, n - 64};
    injetar(txt, n, padrao_s1, m_s1, pos, 5);
    char caso[64], nome[64], obs[96];
    snprintf(caso, sizeof(caso), "ascii_n_%zum", mb);
    snprintf(nome, sizeof(nome), "s1_ascii_%zum.txt", mb);
    snprintf(obs, sizeof(obs), "Texto ASCII (%zu bytes) com m=32 fixo", n);
    registrar("serie1_escala_n", caso, nome, txt, n, "s1_pat_32.txt", padrao_s1,
              m_s1, obs);
    free(txt);
  }
  // 3. Serie 2: tempo x tamanho do padrao m, texto fixo n = 2 MB (DNA).
  size_t n_dna = 2000000;
  char *txt_dna = gerar_aleatorio(ALFABETO_DNA, 4, n_dna);
  static const size_t tam_m[] = {4, 8, 16, 32, 64, 128, 256};
  enum { REPLICAS = 5 };
  for (size_t i = 0; i < sizeof(tam_m) / sizeof(tam_m[0]); i++) {
    size_t m = tam_m[i];
    for (int r = 1; r <= REPLICAS; r++) {
      size_t pos = (size_t)(rng_proximo() % (n_dna - m));
      char pat[257];
      memcpy(pat, txt_dna + pos, m);
      pat[m] = '\0';
      char caso[64], nome[64], obs[128];
      snprintf(caso, sizeof(caso), "dna_m_%zu_p%d", m, r);
      snprintf(nome, sizeof(nome), "s2_dna_pat_%zu_p%d.txt", m, r);
      snprintf(obs, sizeof(obs),
               "DNA (|Sigma|=4) n=2MB, m=%zu, padrao %d/%d sorteado do texto",
               m, r, REPLICAS);
      registrar("serie2_escala_m", caso, "s2_dna_2m.txt", txt_dna, n_dna, nome,
                pat, m, obs);
    }
  }
  free(txt_dna);
 
  // 4. Serie 3: casos patologicos
  size_t n_rep = 200000;
  char *txt_aaa = alocar(n_rep);
  memset(txt_aaa, 'a', n_rep);
  txt_aaa[n_rep] = '\0';
  char pat_pior[65];
  pat_pior[0] = 'b';
  memset(pat_pior + 1, 'a', 63);
  pat_pior[64] = '\0';
  registrar("serie3_pior_caso", "pior_caso_aaa_baaa", "s3_repetitivo_200k.txt",
            txt_aaa, n_rep, "s3_pat_pior_64.txt", pat_pior, 64,
            "Pior caso O(n*m): texto aaa... e padrao baaa... (m=64)");
  free(txt_aaa);
 
  char *txt_ab = alocar(n_rep);
  for (size_t i = 0; i < n_rep; i += 2) {
    txt_ab[i] = 'a';
    txt_ab[i + 1] = 'b';
  }
  txt_ab[n_rep] = '\0';
  char pat_per[65];
  pat_per[0] = 'c';
  for (size_t i = 0; i < 62; i += 2) {
    pat_per[1 + i] = 'a';
    pat_per[2 + i] = 'b';
  }
  pat_per[63] = 'a';
  pat_per[64] = '\0';
  registrar("serie3_pior_caso", "periodico_ab", "s3_periodico_ab_200k.txt",
            txt_ab, n_rep, "s3_pat_periodico_64.txt", pat_per, 64,
            "Texto periodico abab... e padrao cabab...a (m=64)");
  free(txt_ab);
 
  // 5. Serie 4: pior caso do BMH x tamanho do texto (m = 64 fixo)
  static const struct {
    const char *rotulo;
    size_t n;
  } tam_s4[] = {{"50k", 50000}, {"100k", 100000}, {"200k", 200000},
                {"400k", 400000}, {"800k", 800000}};
  for (size_t i = 0; i < sizeof(tam_s4) / sizeof(tam_s4[0]); i++) {
    size_t n = tam_s4[i].n;
    char *t = alocar(n);
    memset(t, 'a', n);
    t[n] = '\0';
    char caso[64], nome[64], obs[96];
    snprintf(caso, sizeof(caso), "pior_n_%s", tam_s4[i].rotulo);
    snprintf(nome, sizeof(nome), "s4_aaa_%s.txt", tam_s4[i].rotulo);
    snprintf(obs, sizeof(obs), "Pior caso: texto a^%zu e padrao b a^63 (m=64)", n);
    registrar("serie4_pior_escala_n", caso, nome, t, n, "s4_pat_pior_64.txt",
              pat_pior, 64, obs);
    free(t);
  }
 
  // 6. Serie 5: pior caso do BMH x tamanho do padrao (n = 200 kB fixo)
  static const size_t tam_s5[] = {8, 16, 32, 64, 128, 256};
  char *txt_pior = alocar(n_rep);
  memset(txt_pior, 'a', n_rep);
  txt_pior[n_rep] = '\0';
  for (size_t i = 0; i < sizeof(tam_s5) / sizeof(tam_s5[0]); i++) {
    size_t m = tam_s5[i];
    char pat[257];
    pat[0] = 'b';
    memset(pat + 1, 'a', m - 1);
    pat[m] = '\0';
    char caso[64], nome[64], obs[96];
    snprintf(caso, sizeof(caso), "pior_m_%zu", m);
    snprintf(nome, sizeof(nome), "s5_pat_pior_%zu.txt", m);
    snprintf(obs, sizeof(obs), "Pior caso: texto a^200000 e padrao b a^%zu", m - 1);
    registrar("serie5_pior_escala_m", caso, "s5_aaa_200k.txt", txt_pior, n_rep,
              nome, pat, m, obs);
  }
  free(txt_pior);
 
  fclose(manifesto);
  printf("Gerados %d pares de teste. Manifesto em testes/manifesto.csv.\n",
         total_casos);
  return EXIT_SUCCESS;
}