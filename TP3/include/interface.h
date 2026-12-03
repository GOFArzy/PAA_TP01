#ifndef INTERFACE_H
#define INTERFACE_H

#include <stddef.h>

// interface.h - Leitura de arquivos de texto, padroes e exibicao de resultados

typedef enum {
  INTERFACE_OK = 0,
  INTERFACE_ERRO_PARAMETRO,    // ponteiro nulo ou parametro invalido
  INTERFACE_ERRO_ARQUIVO,      // falha ao abrir ou ler arquivo
  INTERFACE_ERRO_MEMORIA,      // falha de alocacao
  INTERFACE_ERRO_PADRAO_VAZIO, // padrao com tamanho zero
  INTERFACE_ERRO_ENTRADA       // erro ou EOF na leitura de stdin
} InterfaceStatus;

const char *interface_mensagem_erro(int status);

int ler_arquivo_texto(const char *caminho, char **conteudo_out,
                      size_t *tamanho_out);

int ler_arquivo_padrao(const char *caminho, char **padrao_out,
                       size_t *tamanho_out);

int ler_linha_stdin(const char *prompt, char *buffer, size_t tam_buffer);

int ler_padrao_stdin(const char *prompt, char **padrao_out,
                     size_t *tamanho_out);

void exibir_ocorrencias(const char *nome_algoritmo, const char *texto,
                        size_t n_texto, const size_t *ocorrencias,
                        size_t n_ocorrencias, double tempo_segundos,
                        size_t max_exibir);

#endif
