#ifndef ALGORITMOS_H
#define ALGORITMOS_H

#include <stddef.h>

// algoritmos.h - Contrato das funcoes de casamento exato de padroes (BM e BMH)
typedef size_t *(*AlgoritmoBuscaFn)(const char *texto, size_t n_texto,
                                    const char *padrao, size_t n_padrao,
                                    size_t *n_ocorrencias);

size_t *bmh_buscar(const char *texto, size_t n_texto, const char *padrao,
                   size_t n_padrao, size_t *n_ocorrencias);

size_t *bm_buscar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, size_t *n_ocorrencias);

#endif
