#ifndef IO_H
#define IO_H

#include <stddef.h>

#define IO_OK            0
#define IO_ERRO_PARAM   -1
#define IO_ERRO_ARQUIVO -2
#define IO_ERRO_MEMORIA -3
#define IO_ERRO_VAZIO   -4

int io_ler_arquivo(const char *caminho, char **conteudo, size_t *tamanho);
int io_gravar_arquivo(const char *caminho, const char *conteudo, size_t tamanho);
void io_exibir_texto(const char *titulo, const char *conteudo);

int io_ler_linha(const char *prompt, char *buffer, size_t tam);
int io_ler_inteiro(const char *prompt, int *valor);

// Converte acentos UTF-8 do portugues para ASCII (ex: 'á' -> 'a', 'ç' -> 'c')
int io_normalizar_acentos(const char *entrada, char *saida, size_t *substituicoes);

#endif
