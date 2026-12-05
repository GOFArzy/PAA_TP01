#ifndef CIFRA_H
#define CIFRA_H

// cifra.h - Motor da cifra de Cesar, chave aleatoria e Vigenere

#define CIFRA_OK           0
#define CIFRA_ERRO_PARAM  -1  // ponteiro nulo ou parametro invalido
#define CIFRA_ERRO_CHAVE  -2  // palavra-chave sem letras ASCII

#define CIFRA_ALFABETO_TAM 26

// normaliza deslocamento para [0, 25]
int cifra_normalizar_deslocamento(int deslocamento);

// desloca letra ASCII; mantem demais caracteres
char cifra_deslocar_char(char c, int deslocamento);

// criptografa entrada em saida com chave inteira
int cifra_criptografar(const char *entrada, char *saida, int chave);

// descriptografa entrada em saida com chave inteira
int cifra_descriptografar(const char *entrada, char *saida, int chave);

// inicializa srand uma unica vez
void cifra_inicializar_aleatorio(void);

// gera chave aleatoria em [1, 25]
int cifra_gerar_chave_aleatoria(void);

// criptografa com chave aleatoria e devolve a chave em *chave_gerada
int cifra_criptografar_aleatorio(const char *entrada, char *saida, int *chave_gerada);

// exibe a chave inteira usada
void cifra_exibir_chave_utilizada(int chave);

// Extra: Cifra de Vigenere

// verifica se palavra_chave tem ao menos uma letra ASCII
int vigenere_validar_chave(const char *palavra_chave);

// criptografa com palavra-chave textual
int vigenere_criptografar(const char *entrada, char *saida, const char *palavra_chave);

// descriptografa com palavra-chave textual
int vigenere_descriptografar(const char *entrada, char *saida, const char *palavra_chave);

// exibe a palavra-chave usada
void vigenere_exibir_chave_utilizada(const char *palavra_chave);

#endif // CIFRA_H
