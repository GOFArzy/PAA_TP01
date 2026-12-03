#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

#include "algoritmos.h"
#include "interface.h"

#define CAMINHO_MAX 512
#define MAX_EXIBIR_PADRAO 20

typedef struct {
  char *texto;
  size_t n_texto;
  char caminho_texto[CAMINHO_MAX];

  char *padrao;
  size_t n_padrao;
  char origem_padrao[CAMINHO_MAX];
} EstadoPrograma;

// Timestamp monotonico em segundos para medir apenas o casamento exato
static double obter_tempo_segundos(void) {
#ifdef _WIN32
  static LARGE_INTEGER freq;
  static int inicializado = 0;
  if (!inicializado) {
    QueryPerformanceFrequency(&freq);
    inicializado = 1;
  }
  LARGE_INTEGER contador;
  QueryPerformanceCounter(&contador);
  return (double)contador.QuadPart / (double)freq.QuadPart;
#else
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

static double medir_busca(AlgoritmoBuscaFn fn, const char *texto,
                          size_t n_texto, const char *padrao, size_t n_padrao,
                          size_t reps, size_t **ocorrencias_out,
                          size_t *n_ocorrencias_out) {
  if (reps == 0) {
    reps = 1;
  }

  size_t *ocorrencias = NULL;
  size_t n_ocorr = 0;
  double total = 0.0;

  for (size_t r = 0; r < reps; r++) {
    double inicio = obter_tempo_segundos();
    size_t *res = fn(texto, n_texto, padrao, n_padrao, &n_ocorr);
    double fim = obter_tempo_segundos();
    total += (fim - inicio);

    if (r + 1 < reps) {
      free(res);
    } else {
      ocorrencias = res;
    }
  }

  *ocorrencias_out = ocorrencias;
  *n_ocorrencias_out = n_ocorr;
  return total / (double)reps;
}

static void liberar_estado(EstadoPrograma *st) {
  free(st->texto);
  free(st->padrao);
  st->texto = NULL;
  st->n_texto = 0;
  st->caminho_texto[0] = '\0';
  st->padrao = NULL;
  st->n_padrao = 0;
  st->origem_padrao[0] = '\0';
}

static void imprimir_previa_padrao(const char *padrao, size_t n_padrao) {
  size_t limite = (n_padrao > 32) ? 32 : n_padrao;
  putchar('"');
  for (size_t i = 0; i < limite; i++) {
    unsigned char c = (unsigned char)padrao[i];
    if (c == '\n' || c == '\r' || c == '\t') {
      putchar(' ');
    } else if (c < 32 || c == 127) {
      putchar('.');
    } else {
      putchar((char)c);
    }
  }
  if (n_padrao > limite) {
    printf("...");
  }
  putchar('"');
}

static int verificar_texto_e_padrao(const EstadoPrograma *st) {
  if (!st->texto) {
    printf("Aviso: nenhum arquivo de texto carregado (use a opcao 1).\n");
    return 0;
  }
  if (!st->padrao || st->n_padrao == 0) {
    printf("Aviso: nenhum padrao informado (use a opcao 2 ou 3).\n");
    return 0;
  }
  return 1;
}

static void acao_carregar_texto(EstadoPrograma *st) {
  char caminho[CAMINHO_MAX];
  if (ler_linha_stdin("Caminho do arquivo de texto: ", caminho,
                      sizeof(caminho)) != INTERFACE_OK) {
    printf("Erro ao ler caminho.\n");
    return;
  }

  char *novo_texto = NULL;
  size_t novo_tam = 0;
  int status = ler_arquivo_texto(caminho, &novo_texto, &novo_tam);
  if (status != INTERFACE_OK) {
    printf("Erro: %s (%s)\n", interface_mensagem_erro(status), caminho);
    return;
  }

  free(st->texto);
  st->texto = novo_texto;
  st->n_texto = novo_tam;
  snprintf(st->caminho_texto, sizeof(st->caminho_texto), "%s", caminho);
  printf("Texto carregado com sucesso: %zu byte(s).\n", st->n_texto);
}

static void acao_digitar_padrao(EstadoPrograma *st) {
  char *novo_padrao = NULL;
  size_t novo_tam = 0;
  int status =
      ler_padrao_stdin("Digite o padrao de busca: ", &novo_padrao, &novo_tam);
  if (status != INTERFACE_OK) {
    printf("Erro: %s\n", interface_mensagem_erro(status));
    return;
  }

  free(st->padrao);
  st->padrao = novo_padrao;
  st->n_padrao = novo_tam;
  snprintf(st->origem_padrao, sizeof(st->origem_padrao), "(digitado)");
  printf("Padrao atualizado (%zu byte(s)).\n", st->n_padrao);
}

static void acao_carregar_padrao_arquivo(EstadoPrograma *st) {
  char caminho[CAMINHO_MAX];
  if (ler_linha_stdin("Caminho do arquivo de padrao: ", caminho,
                      sizeof(caminho)) != INTERFACE_OK) {
    printf("Erro ao ler caminho.\n");
    return;
  }

  char *novo_padrao = NULL;
  size_t novo_tam = 0;
  int status = ler_arquivo_padrao(caminho, &novo_padrao, &novo_tam);
  if (status != INTERFACE_OK) {
    printf("Erro: %s (%s)\n", interface_mensagem_erro(status), caminho);
    return;
  }

  free(st->padrao);
  st->padrao = novo_padrao;
  st->n_padrao = novo_tam;
  snprintf(st->origem_padrao, sizeof(st->origem_padrao), "%s", caminho);
  printf("Padrao carregado com sucesso (%zu byte(s)).\n", st->n_padrao);
}

static void acao_executar_bmh(const EstadoPrograma *st) {
  if (!verificar_texto_e_padrao(st)) {
    return;
  }

  size_t *ocorr = NULL;
  size_t n_ocorr = 0;
  double tempo = medir_busca(bmh_buscar, st->texto, st->n_texto, st->padrao,
                             st->n_padrao, 1, &ocorr, &n_ocorr);
  exibir_ocorrencias("Boyer-Moore-Horspool (BMH)", st->texto, st->n_texto,
                     ocorr, n_ocorr, tempo, MAX_EXIBIR_PADRAO);
  free(ocorr);
}

static void acao_executar_bm(const EstadoPrograma *st) {
  if (!verificar_texto_e_padrao(st)) {
    return;
  }

#ifdef TEM_BM
  size_t *ocorr = NULL;
  size_t n_ocorr = 0;
  double tempo = medir_busca(bm_buscar, st->texto, st->n_texto, st->padrao,
                             st->n_padrao, 1, &ocorr, &n_ocorr);
  exibir_ocorrencias("Boyer-Moore (BM)", st->texto, st->n_texto, ocorr,
                     n_ocorr, tempo, MAX_EXIBIR_PADRAO);
  free(ocorr);
#else
  printf("\n[BM] O modulo src/algoritmos/bm.c ainda nao foi integrado ao "
         "build.\n");
  printf("Assim que o arquivo da dupla for adicionado, recompile com 'make' "
         "para habilitar o BM.\n");
#endif
}

static void acao_comparar_ambos(const EstadoPrograma *st) {
  if (!verificar_texto_e_padrao(st)) {
    return;
  }

#ifdef TEM_BM
  size_t *ocorr_bmh = NULL, *ocorr_bm = NULL;
  size_t n_bmh = 0, n_bm = 0;

  double t_bmh = medir_busca(bmh_buscar, st->texto, st->n_texto, st->padrao,
                             st->n_padrao, 1, &ocorr_bmh, &n_bmh);
  double t_bm = medir_busca(bm_buscar, st->texto, st->n_texto, st->padrao,
                            st->n_padrao, 1, &ocorr_bm, &n_bm);

  int consistentes = (n_bmh == n_bm);
  if (consistentes && n_bmh > 0) {
    consistentes = (memcmp(ocorr_bmh, ocorr_bm, n_bmh * sizeof(size_t)) == 0);
  }

  printf("\n=== Comparacao BMH vs BM ===\n");
  printf("Texto: %zu byte(s) | Padrao: %zu byte(s)\n", st->n_texto,
         st->n_padrao);
  printf("BMH: %zu ocorrencia(s) em %.6f s (%.3f ms)\n", n_bmh, t_bmh,
         t_bmh * 1000.0);
  printf("BM:  %zu ocorrencia(s) em %.6f s (%.3f ms)\n", n_bm, t_bm,
         t_bm * 1000.0);
  printf("Consistencia dos resultados: %s\n",
         consistentes ? "OK (indices identicos)" : "DIVERGENTE!");

  free(ocorr_bmh);
  free(ocorr_bm);
#else
  printf("\n[Comparacao] O modulo src/algoritmos/bm.c ainda nao esta "
         "presente.\n");
  acao_executar_bmh(st);
#endif
}

static void exibir_menu(const EstadoPrograma *st) {
  printf("\n============================================================\n");
  printf("  TP3 - PAA: Casamento Exato de Padroes (BM e BMH)\n");
  printf("============================================================\n");
  printf("Texto atual:  ");
  if (st->texto) {
    printf("%s (%zu bytes)\n", st->caminho_texto, st->n_texto);
  } else {
    printf("(nenhum carregado)\n");
  }
  printf("Padrao atual: ");
  if (st->padrao) {
    imprimir_previa_padrao(st->padrao, st->n_padrao);
    printf(" (%zu bytes, origem: %s)\n", st->n_padrao, st->origem_padrao);
  } else {
    printf("(nenhum informado)\n");
  }
  printf("------------------------------------------------------------\n");
  printf("  1. Carregar arquivo de texto\n");
  printf("  2. Informar padrao de busca (digitar)\n");
  printf("  3. Carregar padrao a partir de arquivo\n");
  printf("  4. Buscar com Boyer-Moore-Horspool (BMH)\n");
  printf("  5. Buscar com Boyer-Moore (BM)\n");
  printf("  6. Comparar BMH e BM (tempo e consistencia)\n");
  printf("  7. Entrada rapida (arquivo + padrao + busca BMH)\n");
  printf("  0. Sair\n");
  printf("============================================================\n");
}

static int executar_menu_interativo(void) {
  EstadoPrograma st;
  memset(&st, 0, sizeof(st));

  char linha_opcao[32];
  for (;;) {
    exibir_menu(&st);
    if (ler_linha_stdin("Escolha uma opcao: ", linha_opcao,
                        sizeof(linha_opcao)) != INTERFACE_OK) {
      putchar('\n');
      break;
    }

    if (linha_opcao[0] == '\0') {
      continue;
    }

    char *fim = NULL;
    long opcao = strtol(linha_opcao, &fim, 10);
    if (fim == linha_opcao || *fim != '\0') {
      printf("Opcao invalida: '%s'\n", linha_opcao);
      continue;
    }

    switch (opcao) {
    case 1:
      acao_carregar_texto(&st);
      break;
    case 2:
      acao_digitar_padrao(&st);
      break;
    case 3:
      acao_carregar_padrao_arquivo(&st);
      break;
    case 4:
      acao_executar_bmh(&st);
      break;
    case 5:
      acao_executar_bm(&st);
      break;
    case 6:
      acao_comparar_ambos(&st);
      break;
    case 7:
      acao_carregar_texto(&st);
      if (st.texto) {
        acao_digitar_padrao(&st);
        if (st.padrao) {
          acao_executar_bmh(&st);
        }
      }
      break;
    case 0:
      liberar_estado(&st);
      printf("Encerrando.\n");
      return EXIT_SUCCESS;
    default:
      printf("Opcao desconhecida: %ld\n", opcao);
      break;
    }
  }

  liberar_estado(&st);
  return EXIT_SUCCESS;
}

static void exibir_ajuda_cli(const char *prog) {
  printf("Uso:\n");
  printf("  %s                          Inicia o menu interativo\n", prog);
  printf("  %s -t <texto> -p <padrao> [opcoes]\n", prog);
  printf("  %s --bench <manifesto.csv> [opcoes]\n\n", prog);
  printf("Opcoes:\n");
  printf("  -a, --alg <bmh|bm|ambos>    Algoritmo a executar (padrao: bmh)\n");
  printf("  -t, --texto <arquivo>       Arquivo de texto de entrada\n");
  printf("  -p, --padrao <texto>        Padrao literal de busca\n");
  printf("  -P, --padrao-arq <arquivo>  Arquivo contendo o padrao de busca\n");
  printf("      --bench <manifesto.csv> Executa bateria de benchmark em lote\n");
  printf("  -r, --reps <N>              Repeticoes para media de tempo "
         "(padrao: 1)\n");
  printf("  -m, --max-exibir <N>        Max de ocorrencias exibidas (padrao: "
         "%d, 0=todas)\n",
         MAX_EXIBIR_PADRAO);
  printf("      --csv                   Imprime linha CSV de benchmark\n");
  printf("  -h, --help                  Exibe esta ajuda\n");
}

static int executar_algoritmo_cli(const char *nome, AlgoritmoBuscaFn fn,
                                  const char *texto, size_t n_texto,
                                  const char *padrao, size_t n_padrao,
                                  size_t reps, size_t max_exibir, int modo_csv) {
  size_t *ocorr = NULL;
  size_t n_ocorr = 0;
  double tempo = medir_busca(fn, texto, n_texto, padrao, n_padrao, reps, &ocorr,
                             &n_ocorr);

  if (modo_csv) {
    printf("%s,%zu,%zu,%zu,%zu,%.9f,%.6f\n", nome, n_texto, n_padrao, n_ocorr,
           reps, tempo, tempo * 1000.0);
  } else {
    exibir_ocorrencias(nome, texto, n_texto, ocorr, n_ocorr, tempo, max_exibir);
  }

  free(ocorr);
  return 0;
}

static int executar_bench_manifesto(const char *caminho_manifesto,
                                    const char *alg, size_t reps) {
  FILE *fp = fopen(caminho_manifesto, "r");
  if (!fp) {
    fprintf(stderr, "Erro ao abrir manifesto '%s'.\n", caminho_manifesto);
    return EXIT_FAILURE;
  }

  printf("serie,caso,algoritmo,n_texto,n_padrao,ocorrencias,reps,"
         "tempo_medio_s,tempo_medio_ms\n");

  char linha[2048];
  int primeira_linha = 1;
  while (fgets(linha, sizeof(linha), fp)) {
    if (primeira_linha) {
      primeira_linha = 0;
      continue;
    }

    size_t len = strlen(linha);
    while (len > 0 && (linha[len - 1] == '\n' || linha[len - 1] == '\r')) {
      linha[--len] = '\0';
    }
    if (len == 0) {
      continue;
    }

    // Colunas: serie,caso,arquivo_texto,n_texto,arquivo_padrao,n_padrao,...
    char *campos[7];
    int col = 0;
    char *p = linha;
    campos[col++] = p;
    while (*p && col < 7) {
      if (*p == ',') {
        *p = '\0';
        campos[col++] = p + 1;
      }
      p++;
    }
    if (col < 6) {
      continue;
    }

    const char *serie = campos[0];
    const char *caso = campos[1];
    const char *arq_txt = campos[2];
    const char *arq_pat = campos[4];

    char *texto = NULL;
    char *padrao = NULL;
    size_t n_texto = 0, n_padrao = 0;

    if (ler_arquivo_texto(arq_txt, &texto, &n_texto) != INTERFACE_OK ||
        ler_arquivo_padrao(arq_pat, &padrao, &n_padrao) != INTERFACE_OK) {
      fprintf(stderr, "Aviso: falha ao carregar caso '%s/%s'.\n", serie, caso);
      free(texto);
      free(padrao);
      continue;
    }

    if (strcmp(alg, "bmh") == 0 || strcmp(alg, "ambos") == 0) {
      size_t *ocorr = NULL;
      size_t n_ocorr = 0;
      double t = medir_busca(bmh_buscar, texto, n_texto, padrao, n_padrao, reps,
                             &ocorr, &n_ocorr);
      printf("%s,%s,BMH,%zu,%zu,%zu,%zu,%.9f,%.6f\n", serie, caso, n_texto,
             n_padrao, n_ocorr, reps, t, t * 1000.0);
      free(ocorr);
    }

    if (strcmp(alg, "bm") == 0 || strcmp(alg, "ambos") == 0) {
#ifdef TEM_BM
      size_t *ocorr = NULL;
      size_t n_ocorr = 0;
      double t = medir_busca(bm_buscar, texto, n_texto, padrao, n_padrao, reps,
                             &ocorr, &n_ocorr);
      printf("%s,%s,BM,%zu,%zu,%zu,%zu,%.9f,%.6f\n", serie, caso, n_texto,
             n_padrao, n_ocorr, reps, t, t * 1000.0);
      free(ocorr);
#else
      if (strcmp(alg, "bm") == 0) {
        fprintf(stderr,
                "Erro: src/algoritmos/bm.c ainda nao foi integrado.\n");
        free(padrao);
        free(texto);
        fclose(fp);
        return EXIT_FAILURE;
      }
#endif
    }

    free(padrao);
    free(texto);
  }

  fclose(fp);
  return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
  if (argc == 1) {
    return executar_menu_interativo();
  }

  const char *alg = "bmh";
  const char *arq_texto = NULL;
  const char *padrao_literal = NULL;
  const char *arq_padrao = NULL;
  const char *arq_bench = NULL;
  size_t reps = 1;
  size_t max_exibir = MAX_EXIBIR_PADRAO;
  int modo_csv = 0;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      exibir_ajuda_cli(argv[0]);
      return EXIT_SUCCESS;
    } else if ((strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--alg") == 0) &&
               i + 1 < argc) {
      alg = argv[++i];
    } else if ((strcmp(argv[i], "-t") == 0 ||
                strcmp(argv[i], "--texto") == 0) &&
               i + 1 < argc) {
      arq_texto = argv[++i];
    } else if ((strcmp(argv[i], "-p") == 0 ||
                strcmp(argv[i], "--padrao") == 0) &&
               i + 1 < argc) {
      padrao_literal = argv[++i];
    } else if ((strcmp(argv[i], "-P") == 0 ||
                strcmp(argv[i], "--padrao-arq") == 0) &&
               i + 1 < argc) {
      arq_padrao = argv[++i];
    } else if (strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
      arq_bench = argv[++i];
    } else if ((strcmp(argv[i], "-r") == 0 ||
                strcmp(argv[i], "--reps") == 0) &&
               i + 1 < argc) {
      long v = strtol(argv[++i], NULL, 10);
      reps = (v > 0) ? (size_t)v : 1;
    } else if ((strcmp(argv[i], "-m") == 0 ||
                strcmp(argv[i], "--max-exibir") == 0) &&
               i + 1 < argc) {
      long v = strtol(argv[++i], NULL, 10);
      max_exibir = (v >= 0) ? (size_t)v : MAX_EXIBIR_PADRAO;
    } else if (strcmp(argv[i], "--csv") == 0) {
      modo_csv = 1;
    } else {
      fprintf(stderr, "Argumento invalido ou incompleto: %s\n", argv[i]);
      exibir_ajuda_cli(argv[0]);
      return EXIT_FAILURE;
    }
  }

  if (arq_bench) {
    return executar_bench_manifesto(arq_bench, alg, reps);
  }

  if (!arq_texto || (!padrao_literal && !arq_padrao)) {
    fprintf(stderr, "Erro: informe --texto e (--padrao ou --padrao-arq).\n");
    return EXIT_FAILURE;
  }

  char *texto = NULL;
  size_t n_texto = 0;
  int st_txt = ler_arquivo_texto(arq_texto, &texto, &n_texto);
  if (st_txt != INTERFACE_OK) {
    fprintf(stderr, "Erro ao ler texto '%s': %s\n", arq_texto,
            interface_mensagem_erro(st_txt));
    return EXIT_FAILURE;
  }

  char *padrao_buf = NULL;
  const char *padrao = NULL;
  size_t n_padrao = 0;

  if (arq_padrao) {
    int st_pat = ler_arquivo_padrao(arq_padrao, &padrao_buf, &n_padrao);
    if (st_pat != INTERFACE_OK) {
      fprintf(stderr, "Erro ao ler padrao '%s': %s\n", arq_padrao,
              interface_mensagem_erro(st_pat));
      free(texto);
      return EXIT_FAILURE;
    }
    padrao = padrao_buf;
  } else {
    padrao = padrao_literal;
    n_padrao = strlen(padrao_literal);
    if (n_padrao == 0) {
      fprintf(stderr, "Erro: padrao vazio.\n");
      free(texto);
      return EXIT_FAILURE;
    }
  }

  int codigo_saida = EXIT_SUCCESS;
  if (strcmp(alg, "bmh") == 0) {
    executar_algoritmo_cli("BMH", bmh_buscar, texto, n_texto, padrao, n_padrao,
                           reps, max_exibir, modo_csv);
  } else if (strcmp(alg, "bm") == 0) {
#ifdef TEM_BM
    executar_algoritmo_cli("BM", bm_buscar, texto, n_texto, padrao, n_padrao,
                           reps, max_exibir, modo_csv);
#else
    fprintf(stderr, "Erro: src/algoritmos/bm.c ainda nao foi integrado.\n");
    codigo_saida = EXIT_FAILURE;
#endif
  } else if (strcmp(alg, "ambos") == 0) {
    executar_algoritmo_cli("BMH", bmh_buscar, texto, n_texto, padrao, n_padrao,
                           reps, max_exibir, modo_csv);
#ifdef TEM_BM
    executar_algoritmo_cli("BM", bm_buscar, texto, n_texto, padrao, n_padrao,
                           reps, max_exibir, modo_csv);
#else
    fprintf(stderr, "Aviso: src/algoritmos/bm.c ainda nao foi integrado; "
                    "executado apenas BMH.\n");
#endif
  } else {
    fprintf(stderr, "Algoritmo desconhecido: '%s' (use bmh, bm ou ambos).\n",
            alg);
    codigo_saida = EXIT_FAILURE;
  }

  free(padrao_buf);
  free(texto);
  return codigo_saida;
}
