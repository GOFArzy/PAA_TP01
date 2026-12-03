#include "interface.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCO_LEITURA 4096
#define CONTEXTO_RAIO 20

const char *interface_mensagem_erro(int status) {
  switch (status) {
  case INTERFACE_OK:
    return "Operacao concluida com sucesso.";
  case INTERFACE_ERRO_PARAMETRO:
    return "Parametro invalido passado para a funcao de interface.";
  case INTERFACE_ERRO_ARQUIVO:
    return "Nao foi possivel abrir ou ler o arquivo especificado.";
  case INTERFACE_ERRO_MEMORIA:
    return "Falha de alocacao de memoria durante a leitura.";
  case INTERFACE_ERRO_PADRAO_VAZIO:
    return "O padrao de busca nao pode ser vazio.";
  case INTERFACE_ERRO_ENTRADA:
    return "Falha ou fim de arquivo ao ler entrada do usuario.";
  default:
    return "Erro desconhecido na interface.";
  }
}

static int ler_arquivo_bytes(const char *caminho, char **conteudo_out,
                             size_t *tamanho_out) {
  if (!caminho || !conteudo_out || !tamanho_out || caminho[0] == '\0') {
    return INTERFACE_ERRO_PARAMETRO;
  }

  *conteudo_out = NULL;
  *tamanho_out = 0;

  FILE *fp = fopen(caminho, "rb");
  if (!fp) {
    return INTERFACE_ERRO_ARQUIVO;
  }

  // Tenta obter o tamanho exato via fseek/ftell para alocacao unica
  if (fseek(fp, 0, SEEK_END) == 0) {
    long tam_long = ftell(fp);
    if (tam_long >= 0 && fseek(fp, 0, SEEK_SET) == 0) {
      size_t tam = (size_t)tam_long;
      char *buf = malloc(tam + 1);
      if (!buf) {
        fclose(fp);
        return INTERFACE_ERRO_MEMORIA;
      }

      size_t total_lido = 0;
      while (total_lido < tam) {
        size_t lido = fread(buf + total_lido, 1, tam - total_lido, fp);
        if (lido == 0) {
          if (ferror(fp)) {
            free(buf);
            fclose(fp);
            return INTERFACE_ERRO_ARQUIVO;
          }
          break;
        }
        total_lido += lido;
      }

      buf[total_lido] = '\0';
      fclose(fp);
      *conteudo_out = buf;
      *tamanho_out = total_lido;
      return INTERFACE_OK;
    }
    rewind(fp);
  }

  // Fallback em blocos caso o stream nao suporte fseek
  size_t capacidade = BLOCO_LEITURA;
  size_t total = 0;
  char *buf = malloc(capacidade);
  if (!buf) {
    fclose(fp);
    return INTERFACE_ERRO_MEMORIA;
  }

  for (;;) {
    if (total + BLOCO_LEITURA + 1 > capacidade) {
      size_t nova_cap = capacidade * 2;
      char *tmp = realloc(buf, nova_cap);
      if (!tmp) {
        free(buf);
        fclose(fp);
        return INTERFACE_ERRO_MEMORIA;
      }
      buf = tmp;
      capacidade = nova_cap;
    }

    size_t lido = fread(buf + total, 1, BLOCO_LEITURA, fp);
    total += lido;
    if (lido < BLOCO_LEITURA) {
      if (ferror(fp)) {
        free(buf);
        fclose(fp);
        return INTERFACE_ERRO_ARQUIVO;
      }
      break;
    }
  }

  buf[total] = '\0';
  fclose(fp);
  *conteudo_out = buf;
  *tamanho_out = total;
  return INTERFACE_OK;
}

int ler_arquivo_texto(const char *caminho, char **conteudo_out,
                      size_t *tamanho_out) {
  return ler_arquivo_bytes(caminho, conteudo_out, tamanho_out);
}

int ler_arquivo_padrao(const char *caminho, char **padrao_out,
                       size_t *tamanho_out) {
  int status = ler_arquivo_bytes(caminho, padrao_out, tamanho_out);
  if (status != INTERFACE_OK) {
    return status;
  }
  if (*tamanho_out == 0) {
    free(*padrao_out);
    *padrao_out = NULL;
    return INTERFACE_ERRO_PADRAO_VAZIO;
  }
  return INTERFACE_OK;
}

int ler_linha_stdin(const char *prompt, char *buffer, size_t tam_buffer) {
  if (!buffer || tam_buffer < 2) {
    return INTERFACE_ERRO_PARAMETRO;
  }

  if (prompt) {
    printf("%s", prompt);
    fflush(stdout);
  }

  if (!fgets(buffer, (int)tam_buffer, stdin)) {
    buffer[0] = '\0';
    return INTERFACE_ERRO_ENTRADA;
  }

  size_t len = strlen(buffer);
  int teve_newline = (len > 0 && buffer[len - 1] == '\n');

  while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
    buffer[--len] = '\0';
  }

  if (!teve_newline) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
  }

  return INTERFACE_OK;
}

int ler_padrao_stdin(const char *prompt, char **padrao_out,
                     size_t *tamanho_out) {
  if (!padrao_out || !tamanho_out) {
    return INTERFACE_ERRO_PARAMETRO;
  }

  *padrao_out = NULL;
  *tamanho_out = 0;

  if (prompt) {
    printf("%s", prompt);
    fflush(stdout);
  }

  size_t capacidade = 128;
  size_t len = 0;
  char *buf = malloc(capacidade);
  if (!buf) {
    return INTERFACE_ERRO_MEMORIA;
  }

  int ch = EOF;
  int leu_algo = 0;
  while ((ch = getchar()) != '\n' && ch != EOF) {
    leu_algo = 1;
    if (len + 2 > capacidade) {
      size_t nova_cap = capacidade * 2;
      char *tmp = realloc(buf, nova_cap);
      if (!tmp) {
        free(buf);
        return INTERFACE_ERRO_MEMORIA;
      }
      buf = tmp;
      capacidade = nova_cap;
    }
    buf[len++] = (char)ch;
  }

  if (ch == EOF && !leu_algo) {
    free(buf);
    return INTERFACE_ERRO_ENTRADA;
  }

  if (len > 0 && buf[len - 1] == '\r') {
    len--;
  }

  if (len == 0) {
    free(buf);
    return INTERFACE_ERRO_PADRAO_VAZIO;
  }

  buf[len] = '\0';
  *padrao_out = buf;
  *tamanho_out = len;
  return INTERFACE_OK;
}

static void imprimir_trecho_sanitizado(const char *texto, size_t inicio,
                                       size_t fim) {
  for (size_t i = inicio; i < fim; i++) {
    unsigned char c = (unsigned char)texto[i];
    if (c == '\n' || c == '\r' || c == '\t') {
      putchar(' ');
    } else if (c < 32 || c == 127) {
      putchar('.');
    } else {
      putchar((char)c);
    }
  }
}

void exibir_ocorrencias(const char *nome_algoritmo, const char *texto,
                        size_t n_texto, const size_t *ocorrencias,
                        size_t n_ocorrencias, double tempo_segundos,
                        size_t max_exibir) {
  printf("\n--- Resultado [%s] ---\n", nome_algoritmo ? nome_algoritmo : "Busca");
  printf("Tempo de casamento exato: %.6f s (%.3f ms)\n", tempo_segundos,
         tempo_segundos * 1000.0);
  printf("Total de ocorrencias:     %zu\n", n_ocorrencias);

  if (n_ocorrencias == 0 || !ocorrencias) {
    return;
  }

  size_t limite = (max_exibir > 0 && max_exibir < n_ocorrencias)
                      ? max_exibir
                      : n_ocorrencias;

  printf("Posicoes (base 0):\n");
  for (size_t i = 0; i < limite; i++) {
    size_t pos = ocorrencias[i];
    printf("  [%zu] indice %zu", i + 1, pos);
    if (texto && pos < n_texto) {
      size_t ini = (pos > CONTEXTO_RAIO) ? (pos - CONTEXTO_RAIO) : 0;
      size_t fim =
          (pos + CONTEXTO_RAIO < n_texto) ? (pos + CONTEXTO_RAIO) : n_texto;
      printf(" | \"");
      if (ini > 0) {
        printf("...");
      }
      imprimir_trecho_sanitizado(texto, ini, fim);
      if (fim < n_texto) {
        printf("...");
      }
      putchar('"');
    }
    putchar('\n');
  }

  if (limite < n_ocorrencias) {
    printf("  ... e mais %zu ocorrencia(s) nao exibida(s).\n",
           n_ocorrencias - limite);
  }
}
