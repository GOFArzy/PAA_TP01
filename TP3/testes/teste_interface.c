#include "interface.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void escrever_arquivo_temp(const char *caminho, const char *dados,
                                  size_t tam) {
  FILE *fp = fopen(caminho, "wb");
  assert(fp != NULL);
  if (tam > 0) {
    assert(fwrite(dados, 1, tam, fp) == tam);
  }
  fclose(fp);
}

int main(void) {
  const char *arq_txt = "testes/_tmp_texto.bin";
  const char *arq_pat = "testes/_tmp_padrao.bin";
  const char *arq_vazio = "testes/_tmp_vazio.bin";

  const char dados_txt[] = "Linha 1\r\nLinha 2\0extra";
  const char dados_pat[] = "Linha 2";

  escrever_arquivo_temp(arq_txt, dados_txt, sizeof(dados_txt) - 1);
  escrever_arquivo_temp(arq_pat, dados_pat, sizeof(dados_pat) - 1);
  escrever_arquivo_temp(arq_vazio, "", 0);

  char *buf = NULL;
  size_t tam = 0;

  /* Arquivo inexistente */
  assert(ler_arquivo_texto("testes/_nao_existe_123.txt", &buf, &tam) ==
         INTERFACE_ERRO_ARQUIVO);
  assert(buf == NULL && tam == 0);

  /* Texto binario com CRLF e byte nulo */
  assert(ler_arquivo_texto(arq_txt, &buf, &tam) == INTERFACE_OK);
  assert(tam == sizeof(dados_txt) - 1);
  assert(memcmp(buf, dados_txt, tam) == 0);
  free(buf);

  /* Padrao valido */
  assert(ler_arquivo_padrao(arq_pat, &buf, &tam) == INTERFACE_OK);
  assert(tam == sizeof(dados_pat) - 1);
  assert(memcmp(buf, dados_pat, tam) == 0);
  free(buf);

  /* Padrao vazio deve falhar */
  assert(ler_arquivo_padrao(arq_vazio, &buf, &tam) ==
         INTERFACE_ERRO_PADRAO_VAZIO);
  assert(buf == NULL);

  /* Mensagens de erro */
  assert(interface_mensagem_erro(INTERFACE_OK) != NULL);
  assert(interface_mensagem_erro(INTERFACE_ERRO_ARQUIVO) != NULL);

  remove(arq_txt);
  remove(arq_pat);
  remove(arq_vazio);

  printf("Todos os testes da interface passaram com sucesso!\n");
  return 0;
}
