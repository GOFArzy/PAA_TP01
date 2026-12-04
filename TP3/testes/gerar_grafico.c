#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fonte_bitmap.h"

#define MAX_CASOS 160
#define MAX_RUNS 32
// Dados do benchmark
typedef struct {
  char serie[48], caso[64];
  size_t n, m, ocorr;
  double t[2][MAX_RUNS]; // [0]=BMH [1]=BM, em ms
  int nt[2];
  double med[2];
  double cpb[2]; // comparacoes por byte do texto (extra)
  int faixa;                  // 1 = caso agregado (media de varios padroes)
  double fmin[2][2], fmax[2][2]; // [modo][algoritmo]: minimo e maximo
} Caso;

static Caso casos[MAX_CASOS];
static int ncasos = 0;

// modo dos graficos: 0 = tempo medio (ms); 1 = comparacoes por byte (extra)
static int modo_comp = 0;
#define VAL(c, g) (modo_comp ? (c)->cpb[g] : (c)->med[g])

static int cmp_double(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

static double mediana(double *v, int n) {
  if (n == 0) return 0.0;
  qsort(v, (size_t)n, sizeof(double), cmp_double);
  return (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

static Caso *achar_ou_criar(const char *serie, const char *caso) {
  for (int i = 0; i < ncasos; i++)
    if (!strcmp(casos[i].serie, serie) && !strcmp(casos[i].caso, caso))
      return &casos[i];
  if (ncasos >= MAX_CASOS) return NULL;
  Caso *c = &casos[ncasos++];
  memset(c, 0, sizeof(*c));
  snprintf(c->serie, sizeof(c->serie), "%s", serie);
  snprintf(c->caso, sizeof(c->caso), "%s", caso);
  return c;
}

// Formato: serie,caso,algoritmo,n_texto,n_padrao,ocorrencias,reps,tempo_s,tempo_ms
static void carregar(const char *caminho) {
  FILE *fp = fopen(caminho, "r");
  if (!fp) {
    fprintf(stderr, "Nao abriu %s\n", caminho);
    exit(1);
  }
  char linha[1024];
  while (fgets(linha, sizeof(linha), fp)) {
    char *campo[9];
    int k = 0;
    char *p = linha;
    campo[k++] = p;
    while (*p && k < 9) {
      if (*p == ',' || *p == '\n' || *p == '\r') {
        char fim = *p;
        *p = '\0';
        if (fim != ',') break;
        campo[k++] = p + 1;
      }
      p++;
    }
    if (k < 9 || !strcmp(campo[0], "serie")) continue;
    int alg = !strcmp(campo[2], "BM") ? 1 : (!strcmp(campo[2], "BMH") ? 0 : -1);
    if (alg < 0) continue;
    Caso *c = achar_ou_criar(campo[0], campo[1]);
    if (!c || c->nt[alg] >= MAX_RUNS) continue;
    c->n = (size_t)strtoull(campo[3], NULL, 10);
    c->m = (size_t)strtoull(campo[4], NULL, 10);
    c->ocorr = (size_t)strtoull(campo[5], NULL, 10);
    c->t[alg][c->nt[alg]++] = strtod(campo[8], NULL);
  }
  fclose(fp);
}

// Extra: saida de ./tp3 --bench-comp
// serie,caso,algoritmo,n_texto,n_padrao,ocorrencias,comparacoes,janelas,comp_por_byte,salto_medio
static void carregar_comp(const char *caminho) {
  FILE *fp = fopen(caminho, "r");
  if (!fp) {
    fprintf(stderr, "Nao abriu %s\n", caminho);
    exit(1);
  }
  char linha[1024];
  while (fgets(linha, sizeof(linha), fp)) {
    char *campo[10];
    int k = 0;
    char *p = linha;
    campo[k++] = p;
    while (*p && k < 10) {
      if (*p == ',' || *p == '\n' || *p == '\r') {
        char fim = *p;
        *p = '\0';
        if (fim != ',') break;
        campo[k++] = p + 1;
      }
      p++;
    }
    if (k < 10 || !strcmp(campo[0], "serie")) continue;
    int alg = !strcmp(campo[2], "BM") ? 1 : (!strcmp(campo[2], "BMH") ? 0 : -1);
    if (alg < 0) continue;
    Caso *c = achar_ou_criar(campo[0], campo[1]);
    if (!c) continue;
    c->n = (size_t)strtoull(campo[3], NULL, 10);
    c->m = (size_t)strtoull(campo[4], NULL, 10);
    c->ocorr = (size_t)strtoull(campo[5], NULL, 10);
    c->cpb[alg] = strtod(campo[8], NULL);
  }
  fclose(fp);
}

// Agrega a serie 2: uma linha por m, com a media dos padroes sorteados.
// As linhas originais ficam na serie "serie2_escala_m" (detalhe) e as medias na
// serie "serie2_media". Retorna quantas linhas agregadas foram criadas.
static int agregar_serie2(void) {
  int original = ncasos, criadas = 0;
  for (int i = 0; i < original; i++) {
    if (strcmp(casos[i].serie, "serie2_escala_m")) continue;
    size_t m = casos[i].m;
    int ja = 0;
    for (int j = original; j < ncasos; j++)
      if (casos[j].m == m) ja = 1;
    if (ja) continue;
    char nome[64];
    snprintf(nome, sizeof(nome), "dna_m_%zu_media", m);
    Caso *a = achar_ou_criar("serie2_media", nome);
    if (!a) return criadas;
    a->n = casos[i].n;
    a->m = m;
    a->faixa = 1;
    int cont = 0;
    double soma_oc = 0;
    for (int g = 0; g < 2; g++)
      for (int md = 0; md < 2; md++) {
        a->fmin[md][g] = 1e300;
        a->fmax[md][g] = -1e300;
      }
    for (int j = 0; j < original; j++) {
      if (strcmp(casos[j].serie, "serie2_escala_m") || casos[j].m != m) continue;
      cont++;
      soma_oc += (double)casos[j].ocorr;
      for (int g = 0; g < 2; g++) {
        double v[2] = {casos[j].med[g], casos[j].cpb[g]};
        a->med[g] += v[0];
        a->cpb[g] += v[1];
        for (int md = 0; md < 2; md++) {
          if (v[md] < a->fmin[md][g]) a->fmin[md][g] = v[md];
          if (v[md] > a->fmax[md][g]) a->fmax[md][g] = v[md];
        }
      }
    }
    for (int g = 0; g < 2; g++) {
      a->med[g] /= cont;
      a->cpb[g] /= cont;
    }
    a->ocorr = (size_t)(soma_oc / cont + 0.5);
    criadas++;
  }
  return criadas;
}
// Imagem RGB e primitivas de desenho
#define IW 960
#define IH 600

typedef struct {
  uint8_t r, g, b;
} Cor;

static uint8_t *img; // IW * IH * 3

static const Cor BRANCO = {255, 255, 255};
static const Cor PRETO = {30, 30, 30};
static const Cor CINZA = {221, 221, 221};
static const Cor COR_ALG[2] = {{217, 95, 2}, {27, 158, 119}};
static const char *NOME_ALG[2] = {"BMH", "BM"};

static void limpar(Cor c) {
  for (int i = 0; i < IW * IH; i++) {
    img[3 * i] = c.r;
    img[3 * i + 1] = c.g;
    img[3 * i + 2] = c.b;
  }
}

// Mistura a cor c sobre o pixel (x,y) com opacidade a em [0,1]
static void misturar(int x, int y, Cor c, double a) {
  if (x < 0 || y < 0 || x >= IW || y >= IH || a <= 0) return;
  if (a > 1) a = 1;
  uint8_t *p = &img[3 * (y * IW + x)];
  p[0] = (uint8_t)(p[0] + (c.r - p[0]) * a + 0.5);
  p[1] = (uint8_t)(p[1] + (c.g - p[1]) * a + 0.5);
  p[2] = (uint8_t)(p[2] + (c.b - p[2]) * a + 0.5);
}

static void retangulo(double x0, double y0, double x1, double y1, Cor c) {
  for (int y = (int)floor(y0); y < (int)ceil(y1); y++) {
    for (int x = (int)floor(x0); x < (int)ceil(x1); x++) {
      double cx = fmin(x + 1, x1) - fmax(x, x0);
      double cy = fmin(y + 1, y1) - fmax(y, y0);
      if (cx > 0 && cy > 0) misturar(x, y, c, cx * cy);
    }
  }
}

// Segmento com espessura e bordas suavizadas (cobertura por distancia)
static void linha(double x0, double y0, double x1, double y1, double larg,
                  Cor c) {
  double dx = x1 - x0, dy = y1 - y0;
  double len2 = dx * dx + dy * dy;
  int xa = (int)floor(fmin(x0, x1) - larg - 1), xb = (int)ceil(fmax(x0, x1) + larg + 1);
  int ya = (int)floor(fmin(y0, y1) - larg - 1), yb = (int)ceil(fmax(y0, y1) + larg + 1);
  for (int y = ya; y <= yb; y++) {
    for (int x = xa; x <= xb; x++) {
      double px = x + 0.5, py = y + 0.5;
      double t = (len2 > 0) ? ((px - x0) * dx + (py - y0) * dy) / len2 : 0;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      double ex = x0 + t * dx - px, ey = y0 + t * dy - py;
      double d = sqrt(ex * ex + ey * ey);
      misturar(x, y, c, larg / 2 + 0.5 - d);
    }
  }
}

static void circulo(double cx, double cy, double r, Cor c) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++) {
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      double d = sqrt((x + 0.5 - cx) * (x + 0.5 - cx) + (y + 0.5 - cy) * (y + 0.5 - cy));
      misturar(x, y, c, r + 0.5 - d);
    }
  }
}
// Texto (fonte bitmap embutida, strings em UTF-8)
static const Glifo *achar_glifo(const Fonte *f, unsigned cp) {
  for (int i = 0; i < f->n; i++)
    if (f->g[i].cp == cp) return &f->g[i];
  for (int i = 0; i < f->n; i++)
    if (f->g[i].cp == '?') return &f->g[i];
  return &f->g[0];
}

static unsigned proximo_cp(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned cp;
  if (p[0] < 0x80) {
    cp = p[0];
    *s += 1;
  } else if ((p[0] & 0xE0) == 0xC0 && p[1]) {
    cp = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
    *s += 2;
  } else {
    cp = '?';
    *s += 1;
  }
  return cp;
}

static int largura_texto(const Fonte *f, const char *s) {
  int w = 0;
  while (*s) w += achar_glifo(f, proximo_cp(&s))->adv;
  return w;
}

// alinh: 0 = esquerda, 1 = centro, 2 = direita; (x, ybase) = ponto de ancoragem.
// vertical = 1 desenha o texto girado 90 graus (lido de baixo para cima).
static void texto(const Fonte *f, double x, double ybase, const char *s,
                  Cor cor, int alinh, int vertical) {
  int w = largura_texto(f, s);
  double pen = (alinh == 1) ? -w / 2.0 : (alinh == 2 ? -(double)w : 0);
  while (*s) {
    const Glifo *g = achar_glifo(f, proximo_cp(&s));
    for (int r = 0; r < f->altura; r++) {
      for (int c = 0; c < g->w; c++) {
        unsigned i = g->off + (unsigned)(r * g->w + c);
        int v = (f->bits[i >> 2] >> ((i & 3) * 2)) & 3;
        if (!v) continue;
        double dx = pen + c - 1, dy = r - f->base;
        int sx, sy;
        if (vertical) {
          sx = (int)lround(x + dy);
          sy = (int)lround(ybase - dx);
        } else {
          sx = (int)lround(x + dx);
          sy = (int)lround(ybase + dy);
        }
        misturar(sx, sy, cor, v / 3.0);
      }
    }
    pen += g->adv;
  }
}
// Codificador PNG (RGB 8 bits) com deflate de Huffman fixo e LZ77 simples
typedef struct {
  uint8_t *d;
  size_t n, cap;
  uint32_t acc;
  int nbits;
} Saida;

static void sai_byte(Saida *o, uint8_t b) {
  if (o->n == o->cap) {
    o->cap = o->cap ? o->cap * 2 : 65536;
    o->d = realloc(o->d, o->cap);
    if (!o->d) {
      fprintf(stderr, "Sem memoria.\n");
      exit(1);
    }
  }
  o->d[o->n++] = b;
}

// escreve 'n' bits (LSB primeiro)
static void sai_bits(Saida *o, uint32_t v, int n) {
  o->acc |= v << o->nbits;
  o->nbits += n;
  while (o->nbits >= 8) {
    sai_byte(o, (uint8_t)(o->acc & 0xFF));
    o->acc >>= 8;
    o->nbits -= 8;
  }
}

// codigo de Huffman (MSB primeiro) -> inverte para o fluxo LSB-first
static void sai_huff(Saida *o, uint32_t cod, int n) {
  uint32_t r = 0;
  for (int i = 0; i < n; i++) r |= ((cod >> i) & 1u) << (n - 1 - i);
  sai_bits(o, r, n);
}

static void sai_literal_ou_len(Saida *o, int s) {
  if (s < 144) sai_huff(o, 0x30 + (uint32_t)s, 8);
  else if (s < 256) sai_huff(o, 0x190 + (uint32_t)(s - 144), 9);
  else if (s < 280) sai_huff(o, (uint32_t)(s - 256), 7);
  else sai_huff(o, 0xC0 + (uint32_t)(s - 280), 8);
}

static const int LEN_BASE[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27,
                                 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const int LEN_EXTRA[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                  2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const int DIST_BASE[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129,
                                  193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097,
                                  6145, 8193, 12289, 16385, 24577};
static const int DIST_EXTRA[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6,
                                   6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

static void sai_par_len_dist(Saida *o, int len, int dist) {
  int li = 28;
  while (LEN_BASE[li] > len) li--;
  sai_literal_ou_len(o, 257 + li);
  if (LEN_EXTRA[li]) sai_bits(o, (uint32_t)(len - LEN_BASE[li]), LEN_EXTRA[li]);
  int di = 29;
  while (DIST_BASE[di] > dist) di--;
  sai_huff(o, (uint32_t)di, 5);
  if (DIST_EXTRA[di]) sai_bits(o, (uint32_t)(dist - DIST_BASE[di]), DIST_EXTRA[di]);
}

static uint32_t adler32(const uint8_t *d, size_t n) {
  uint32_t a = 1, b = 0;
  for (size_t i = 0; i < n; i++) {
    a = (a + d[i]) % 65521u;
    b = (b + a) % 65521u;
  }
  return (b << 16) | a;
}

// zlib: cabecalho + um unico bloco deflate de Huffman fixo + Adler-32
static Saida zlib_comprimir(const uint8_t *d, size_t n) {
  Saida o = {0};
  sai_byte(&o, 0x78);
  sai_byte(&o, 0x01);
  sai_bits(&o, 1, 1); // BFINAL
  sai_bits(&o, 1, 2); // BTYPE = 01 (Huffman fixo)

  enum { HB = 15, HS = 1 << HB };
  long *cab = malloc(HS * sizeof(long));
  for (int i = 0; i < HS; i++) cab[i] = -1;

  #define HASH(i) ((((uint32_t)d[i] << 10) ^ ((uint32_t)d[(i) + 1] << 5) ^ d[(i) + 2]) & (HS - 1))
  size_t i = 0;
  while (i < n) {
    int mlen = 0;
    long mdist = 0;
    if (i + 2 < n) {
      uint32_t h = HASH(i);
      long cand = cab[h];
      if (cand >= 0 && (long)i - cand <= 32768) {
        int l = 0;
        while (l < 258 && i + (size_t)l < n && d[cand + l] == d[i + (size_t)l]) l++;
        if (l >= 3) {
          mlen = l;
          mdist = (long)i - cand;
        }
      }
    }
    size_t avanco = mlen >= 3 ? (size_t)mlen : 1;
    if (mlen >= 3) sai_par_len_dist(&o, mlen, (int)mdist);
    else sai_literal_ou_len(&o, d[i]);
    for (size_t k = 0; k < avanco; k++)
      if (i + k + 2 < n) cab[HASH(i + k)] = (long)(i + k);
    i += avanco;
  }
  #undef HASH
  free(cab);
  sai_literal_ou_len(&o, 256); // fim do bloco
  if (o.nbits > 0) sai_bits(&o, 0, 8 - o.nbits);
  uint32_t ad = adler32(d, n);
  for (int s = 24; s >= 0; s -= 8) sai_byte(&o, (uint8_t)(ad >> s));
  return o;
}

static uint32_t tab_crc[256];

static void init_crc(void) {
  for (uint32_t n = 0; n < 256; n++) {
    uint32_t c = n;
    for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    tab_crc[n] = c;
  }
}

static void escreve_u32(FILE *f, uint32_t v) {
  fputc((int)(v >> 24), f);
  fputc((int)((v >> 16) & 0xFF), f);
  fputc((int)((v >> 8) & 0xFF), f);
  fputc((int)(v & 0xFF), f);
}

static void escreve_chunk(FILE *f, const char *tipo, const uint8_t *dados, size_t n) {
  escreve_u32(f, (uint32_t)n);
  fwrite(tipo, 1, 4, f);
  if (n) fwrite(dados, 1, n, f);
  uint32_t c = 0xFFFFFFFFu;
  for (int i = 0; i < 4; i++) c = tab_crc[(c ^ (uint8_t)tipo[i]) & 0xFF] ^ (c >> 8);
  for (size_t i = 0; i < n; i++) c = tab_crc[(c ^ dados[i]) & 0xFF] ^ (c >> 8);
  escreve_u32(f, c ^ 0xFFFFFFFFu);
}

static void salvar_png(const char *caminho) {
  FILE *f = fopen(caminho, "wb");
  if (!f) {
    fprintf(stderr, "Nao gravou %s (a pasta existe?)\n", caminho);
    exit(1);
  }
  init_crc();
  // dados brutos: byte de filtro 0 + linha RGB
  size_t linha_b = (size_t)IW * 3;
  uint8_t *bruto = malloc((linha_b + 1) * IH);
  for (int y = 0; y < IH; y++) {
    bruto[(size_t)y * (linha_b + 1)] = 0;
    memcpy(&bruto[(size_t)y * (linha_b + 1) + 1], &img[(size_t)y * linha_b], linha_b);
  }
  Saida z = zlib_comprimir(bruto, (linha_b + 1) * IH);
  free(bruto);

  static const uint8_t assinatura[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  fwrite(assinatura, 1, 8, f);
  uint8_t ihdr[13] = {0};
  ihdr[0] = (IW >> 24) & 0xFF; ihdr[1] = (IW >> 16) & 0xFF;
  ihdr[2] = (IW >> 8) & 0xFF;  ihdr[3] = IW & 0xFF;
  ihdr[4] = (IH >> 24) & 0xFF; ihdr[5] = (IH >> 16) & 0xFF;
  ihdr[6] = (IH >> 8) & 0xFF;  ihdr[7] = IH & 0xFF;
  ihdr[8] = 8;  // profundidade
  ihdr[9] = 2;  // RGB
  escreve_chunk(f, "IHDR", ihdr, 13);
  escreve_chunk(f, "IDAT", z.d, z.n);
  escreve_chunk(f, "IEND", NULL, 0);
  free(z.d);
  fclose(f);
}
// Graficos
#define ML 85  // margens
#define MR 30
#define MT 60
#define MB 95

static double passo_bonito(double max) {
  double bruto = max / 5.0;
  double mag = pow(10.0, floor(log10(bruto)));
  double f = bruto / mag;
  double nice = (f <= 1) ? 1 : (f <= 2) ? 2 : (f <= 2.5) ? 2.5 : (f <= 5) ? 5 : 10;
  return nice * mag;
}

static void moldura(const char *titulo, const char *xlabel, double ymax,
                    double passo) {
  limpar(BRANCO);
  texto(&FONTE_G, IW / 2.0, 34, titulo, PRETO, 1, 0);
  texto(&FONTE_P, ML + (IW - ML - MR) / 2.0, IH - 18, xlabel, PRETO, 1, 0);
  texto(&FONTE_P, 22, MT + (IH - MT - MB) / 2.0,
        modo_comp ? "Comparações por byte do texto" : "Tempo médio (ms)", PRETO, 1, 1);
  for (double v = 0; v <= ymax + 1e-9; v += passo) {
    double y = IH - MB - v / ymax * (IH - MT - MB);
    linha(ML, y, IW - MR, y, 1.0, CINZA);
    char b[32];
    snprintf(b, sizeof(b), "%g", v);
    texto(&FONTE_P, ML - 8, y + 5, b, PRETO, 2, 0);
  }
  linha(ML, MT, IW - MR, MT, 1.5, PRETO);
  linha(ML, IH - MB, IW - MR, IH - MB, 1.5, PRETO);
  linha(ML, MT, ML, IH - MB, 1.5, PRETO);
  linha(IW - MR, MT, IW - MR, IH - MB, 1.5, PRETO);
}

static void legenda(void) {
  for (int a = 0; a < 2; a++) {
    double x = IW - MR - 95, y = MT + 22 + a * 26;
    retangulo(x, y - 12, x + 16, y + 4, COR_ALG[a]);
    texto(&FONTE_P, x + 26, y + 3, NOME_ALG[a], PRETO, 0, 0);
  }
}

static void rotulo_x(char *buf, size_t tam, size_t x, int logx) {
  if (logx || x < 1000) snprintf(buf, tam, "%zu", x);
  else if (x < 1000000) snprintf(buf, tam, "%gk", (double)x / 1e3);
  else snprintf(buf, tam, "%gM", (double)x / 1e6);
}

// Duas curvas (BMH e BM) para uma serie. por_m = 0: x = n (linear);
// por_m = 1: x = m (escala log2).
static void grafico_linhas(const char *caminho, const char *serie, int por_m,
                           const char *titulo, const char *xlabel) {
  int idx[MAX_CASOS], k = 0;
  for (int i = 0; i < ncasos; i++)
    if (!strcmp(casos[i].serie, serie)) idx[k++] = i;
  if (k == 0) return;
  for (int a = 1; a < k; a++) { // ordena por x
    int v = idx[a], b = a - 1;
    size_t xv = por_m ? casos[v].m : casos[v].n;
    while (b >= 0 && (por_m ? casos[idx[b]].m : casos[idx[b]].n) > xv) {
      idx[b + 1] = idx[b];
      b--;
    }
    idx[b + 1] = v;
  }

  double ymax = 0;
  for (int a = 0; a < k; a++)
    for (int g = 0; g < 2; g++) {
      Caso *cc = &casos[idx[a]];
      double v = cc->faixa ? cc->fmax[modo_comp][g] : VAL(cc, g);
      if (v > ymax) ymax = v;
    }
  ymax *= 1.12; // folga para a legenda nao cobrir os dados
  double passo = passo_bonito(ymax);
  ymax = ceil(ymax / passo) * passo;

  moldura(titulo, xlabel, ymax, passo);

  double x0 = por_m ? log2((double)casos[idx[0]].m) : 0.0;
  double x1 = por_m ? log2((double)casos[idx[k - 1]].m) : (double)casos[idx[k - 1]].n;
  double largura = IW - ML - MR - 60;
  double px[MAX_CASOS], py[2][MAX_CASOS];
  for (int a = 0; a < k; a++) {
    Caso *c = &casos[idx[a]];
    double xv = por_m ? log2((double)c->m) : (double)c->n;
    px[a] = ML + 30 + (xv - x0) / (x1 - x0) * largura;
    for (int g = 0; g < 2; g++)
      py[g][a] = IH - MB - VAL(c, g) / ymax * (IH - MT - MB);
  }

  double ultimo = -1e9; // evita rotulos sobrepostos no eixo x
  for (int a = 0; a < k; a++) {
    if (px[a] - ultimo < 55) continue;
    ultimo = px[a];
    char rot[32];
    rotulo_x(rot, sizeof(rot), por_m ? casos[idx[a]].m : casos[idx[a]].n, por_m);
    linha(px[a], IH - MB, px[a], IH - MB + 6, 1.5, PRETO);
    texto(&FONTE_P, px[a], IH - MB + 24, rot, PRETO, 1, 0);
  }
  for (int g = 0; g < 2; g++) {
    for (int a = 0; a < k; a++) { // barra do minimo ao maximo entre os padroes
      Caso *cc = &casos[idx[a]];
      if (!cc->faixa) continue;
      double xo = px[a] + (g ? 6 : -6);
      double ylo = IH - MB - cc->fmin[modo_comp][g] / ymax * (IH - MT - MB);
      double yhi = IH - MB - cc->fmax[modo_comp][g] / ymax * (IH - MT - MB);
      linha(xo, ylo, xo, yhi, 1.5, COR_ALG[g]);
      linha(xo - 4, ylo, xo + 4, ylo, 1.5, COR_ALG[g]);
      linha(xo - 4, yhi, xo + 4, yhi, 1.5, COR_ALG[g]);
    }
    for (int a = 0; a + 1 < k; a++)
      linha(px[a], py[g][a], px[a + 1], py[g][a + 1], 3.0, COR_ALG[g]);
    for (int a = 0; a < k; a++) {
      if (g == 0) circulo(px[a], py[g][a], 5.5, COR_ALG[g]);
      else retangulo(px[a] - 5, py[g][a] - 5, px[a] + 5, py[g][a] + 5, COR_ALG[g]);
    }
  }
  legenda();
  if (casos[idx[0]].faixa)
    texto(&FONTE_P, IW - MR - 8, MT + 88, "barras: minimo e maximo dos padroes",
          PRETO, 2, 0);
  salvar_png(caminho);
}

static void grafico_barras(const char *caminho, const char *serie,
                           const char *titulo) {
  int idx[MAX_CASOS], k = 0;
  for (int i = 0; i < ncasos; i++)
    if (!strcmp(casos[i].serie, serie)) idx[k++] = i;
  if (k == 0) return;
  double ymax = 0;
  for (int a = 0; a < k; a++)
    for (int g = 0; g < 2; g++)
      if (VAL(&casos[idx[a]], g) > ymax) ymax = VAL(&casos[idx[a]], g);
  ymax *= 1.12; // folga para a legenda nao cobrir os dados
  double passo = passo_bonito(ymax);
  ymax = ceil(ymax / passo) * passo;

  moldura(titulo, "Caso de teste", ymax, passo);
  double faixa = (double)(IW - ML - MR) / k;
  for (int a = 0; a < k; a++) {
    Caso *c = &casos[idx[a]];
    double cx = ML + faixa * (a + 0.5), bw = faixa * 0.3;
    for (int g = 0; g < 2; g++) {
      double h = VAL(c, g) / ymax * (IH - MT - MB);
      double x = cx + (g ? 0 : -bw);
      retangulo(x, IH - MB - h, x + bw, IH - MB, COR_ALG[g]);
      char b[32];
      snprintf(b, sizeof(b), modo_comp ? "%.2f" : "%.3f", VAL(c, g));
      texto(&FONTE_P, x + bw / 2, IH - MB - h - 6, b, PRETO, 1, 0);
    }
    texto(&FONTE_P, cx, IH - MB + 24, c->caso, PRETO, 1, 0);
  }
  legenda();
  salvar_png(caminho);
}

static void escrever_tabela(FILE *t, int com_comp, int detalhe) {
  fprintf(t, "serie,caso,n_texto,n_padrao,ocorrencias,bmh_ms,bm_ms");
  if (com_comp) fprintf(t, ",bmh_comp_por_byte,bm_comp_por_byte");
  fprintf(t, "\n");
  for (int i = 0; i < ncasos; i++) {
    Caso *c = &casos[i];
    int e_detalhe = !strcmp(c->serie, "serie2_escala_m");
    if (e_detalhe != detalhe) continue;
    fprintf(t, "%s,%s,%zu,%zu,%zu,%.4f,%.4f", c->serie, c->caso, c->n, c->m,
            c->ocorr, c->med[0], c->med[1]);
    if (com_comp) fprintf(t, ",%.4f,%.4f", c->cpb[0], c->cpb[1]);
    fprintf(t, "\n");
  }
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr,
            "Uso: %s <dir_saida> <tabela_saida.csv> [--comp comparacoes.csv] "
            "<bench1.csv> [bench2.csv ...]\n",
            argv[0]);
    return 1;
  }
  const char *dir = argv[1];
  const char *arq_comp = NULL;
  for (int i = 3; i < argc; i++) {
    if (!strcmp(argv[i], "--comp") && i + 1 < argc) {
      arq_comp = argv[++i];
    } else {
      carregar(argv[i]);
    }
  }
  for (int i = 0; i < ncasos; i++)
    for (int g = 0; g < 2; g++)
      casos[i].med[g] = mediana(casos[i].t[g], casos[i].nt[g]);
  if (arq_comp) carregar_comp(arq_comp);
  agregar_serie2();

  FILE *t = fopen(argv[2], "w");
  if (!t) {
    fprintf(stderr, "Nao gravou %s\n", argv[2]);
    return 1;
  }
  // a tabela principal traz as medias da serie 2; o detalhe fica em outro arquivo
  escrever_tabela(t, arq_comp != NULL, 0);
  fclose(t);

  char arq_detalhe[600];
  snprintf(arq_detalhe, sizeof(arq_detalhe), "%s", argv[2]);
  char *ponto = strrchr(arq_detalhe, '.');
  if (ponto) *ponto = '\0';
  strncat(arq_detalhe, "_detalhe.csv", sizeof(arq_detalhe) - strlen(arq_detalhe) - 1);
  FILE *td = fopen(arq_detalhe, "w");
  if (td) {
    escrever_tabela(td, arq_comp != NULL, 1);
    fclose(td);
  }

  img = malloc((size_t)IW * IH * 3);
  if (!img) return 1;

  char caminho[512];
  snprintf(caminho, sizeof(caminho), "%s/grafico_a_serie1_escala_n.png", dir);
  grafico_linhas(caminho, "serie1_escala_n", 0, "Série 1: texto ASCII, m = 32 fixo",
                 "Tamanho do texto n (bytes)");
  snprintf(caminho, sizeof(caminho), "%s/grafico_a_serie2_escala_m.png", dir);
  grafico_linhas(caminho, "serie2_media", 1,
                 "Série 2: DNA, n = 2 MB fixo (média de 5 padrões)",
                 "Tamanho do padrão m (bytes)");
  snprintf(caminho, sizeof(caminho), "%s/grafico_a_serie3_patologicos.png", dir);
  grafico_barras(caminho, "serie3_pior_caso", "Casos patológicos (n = 200 kB, m = 64)");
  snprintf(caminho, sizeof(caminho), "%s/grafico_a_serie4_pior_caso_escala_n.png", dir);
  grafico_linhas(caminho, "serie4_pior_escala_n", 0,
                 "Série 4: pior caso do BMH, m = 64 fixo",
                 "Tamanho do texto n (bytes)");
  snprintf(caminho, sizeof(caminho), "%s/grafico_a_serie5_pior_caso_escala_m.png", dir);
  grafico_linhas(caminho, "serie5_pior_escala_m", 1,
                 "Série 5: pior caso do BMH, n = 200 kB fixo",
                 "Tamanho do padrão m (bytes)");

  if (arq_comp) { // extra: graficos de comparacoes de caracteres
    modo_comp = 1;
    snprintf(caminho, sizeof(caminho), "%s/grafico_extra_comparacoes_serie1.png", dir);
    grafico_linhas(caminho, "serie1_escala_n", 0,
                   "Comparações, Série 1: ASCII, m = 32 fixo",
                   "Tamanho do texto n (bytes)");
    snprintf(caminho, sizeof(caminho), "%s/grafico_extra_comparacoes_serie2.png", dir);
    grafico_linhas(caminho, "serie2_media", 1,
                   "Comparações, Série 2: DNA, n = 2 MB (média de 5 padrões)",
                   "Tamanho do padrão m (bytes)");
    snprintf(caminho, sizeof(caminho), "%s/grafico_extra_comparacoes_serie3.png", dir);
    grafico_barras(caminho, "serie3_pior_caso",
                   "Comparações, casos patológicos (m = 64)");
    snprintf(caminho, sizeof(caminho), "%s/grafico_extra_comparacoes_serie5.png", dir);
    grafico_linhas(caminho, "serie5_pior_escala_m", 1,
                   "Comparações, Série 5: pior caso, n = 200 kB fixo",
                   "Tamanho do padrão m (bytes)");
  }
  free(img);
  printf("Graficos PNG gerados em %s/ e tabela em %s\n", dir, argv[2]);
  return 0;
}