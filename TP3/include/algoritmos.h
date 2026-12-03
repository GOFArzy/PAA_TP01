#ifndef ALGORITMOS_H
#define ALGORITMOS_H

#include <stddef.h>

// algoritmos.h - Contrato das funcoes de casamento exato de padroes (BM e BMH)

typedef size_t *(*AlgoritmoBuscaFn)(const char *texto, size_t n_texto,
                                    const char *padrao, size_t n_padrao,
                                    size_t *n_ocorrencias);

// Retorna vetor dinamico com os indices (base 0) das ocorrencias; chamador deve dar free().
// Retorna NULL (e *n_ocorrencias = 0) se nao houver ocorrencias ou em entrada invalida.
size_t *bmh_buscar(const char *texto, size_t n_texto, const char *padrao,
                   size_t n_padrao, size_t *n_ocorrencias);

size_t *bm_buscar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, size_t *n_ocorrencias);

#endif
