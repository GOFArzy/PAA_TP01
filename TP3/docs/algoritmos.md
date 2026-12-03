# Documentação — Tarefa A: Casamento Exato de Padrões (BM e BMH)

## 1. Algoritmos Escolhidos e Contrato Comum

Para a **Tarefa A** do Trabalho Prático 3 de PAA, o grupo escolheu implementar e comparar dois algoritmos clássicos da família Boyer-Moore para casamento exato de padrões:

1. **Boyer-Moore-Horspool (BMH)** — implementado em `src/algoritmos/bmh.c` (documentado abaixo).
2. **Boyer-Moore (BM)** — implementado em `src/algoritmos/bm.c` *(seção a ser preenchida pela dupla)*.

### Contrato da Interface (`include/algoritmos.h`)

Ambos os algoritmos seguem exatamente a mesma assinatura para garantir comparação justa e medição isolada apenas da fase de casamento exato:

```c
size_t *bmh_buscar(const char *texto, size_t n_texto, const char *padrao,
                   size_t n_padrao, size_t *n_ocorrencias);

size_t *bm_buscar(const char *texto, size_t n_texto, const char *padrao,
                  size_t n_padrao, size_t *n_ocorrencias);
```

- **Entradas:** ponteiros e comprimentos em bytes (`texto`, `n_texto`, `padrao`, `n_padrao`), permitindo textos binários, caracteres acentuados em UTF-8 e eventuais bytes `\0` intermediários sem depender de `strlen`.
- **Saída:** vetor dinâmico (`malloc`) de `size_t` com todos os índices iniciais (base `0`, em ordem crescente, **incluindo ocorrências sobrepostas**) e a contagem gravada em `*n_ocorrencias`. Retorna `NULL` (com `*n_ocorrencias = 0`) quando não há ocorrências ou quando os parâmetros são inválidos (`n_padrao == 0`, `n_padrao > n_texto`, ponteiros nulos).

---

## 2. Boyer-Moore-Horspool (BMH)

### 2.1. Variante Escolhida

Foi implementada a variante clássica proposta por **Nigel Horspool (1980)** sobre o alfabeto completo de bytes (`ALFABETO = 256`, valores `0..255` via `unsigned char`).

Diferentemente do Boyer-Moore original — que combina duas tabelas de deslocamento (*Mau Caractere* e *Bom Sufixo*) e consulta o caractere exatamente onde ocorreu a falha —, o **BMH** utiliza **exclusivamente uma tabela de deslocamento de mau caractere**, sempre indexada pelo **último caractere da janela atual do texto** (`texto[i + n_padrao - 1]`), independentemente de em qual posição da janela a comparação tenha falhado.

Essa escolha traz duas consequências diretas:
- **Pré-processamento mais simples e leve:** apenas uma tabela de tamanho fixo `256`, sem necessidade de calcular bordas/sufixos do padrão.
- **Menor custo constante por iteração:** o deslocamento exige uma única indexação `shift[(unsigned char)texto[i + n_padrao - 1]]`, evitando o cálculo de `max(bc, gs)` a cada passo.

### 2.2. Estruturas de Dados Envolvidas

1. **Tabela de deslocamento (`size_t shift[256]`):**
   - Arranjo estático alocado na pilha de `bmh_buscar` (256 entradas do tipo `size_t`), indexado diretamente pelo valor numérico do byte (`unsigned char`).
   - Garante acesso em tempo constante $\mathcal{O}(1)$ sem alocações dinâmicas adicionais nem risco de acesso fora dos limites para bytes com bit mais significativo ligado (UTF-8 / ASCII estendido).
2. **Vetor dinâmico de ocorrências (`size_t *ocorrencias`):**
   - Alocado sob demanda na primeira ocorrência encontrada (`CAPACIDADE_INICIAL = 16`) e expandido exponencialmente (fator `2` via `realloc`) pela função auxiliar `registrar_ocorrencia`.
   - Caso não existam ocorrências no texto, nenhuma alocação dinâmica é realizada.

### 2.3. Principais Construções da Implementação (`src/algoritmos/bmh.c`)

- **Validação defensiva (`bmh_buscar`):**
  Verifica `n_ocorrencias != NULL`, inicializa `*n_ocorrencias = 0` e retorna `NULL` imediatamente se `texto == NULL`, `padrao == NULL`, `n_padrao == 0` ou `n_padrao > n_texto`.
- **Pré-processamento (`bmh_preprocessar`):**
  1. Inicializa todas as `256` entradas de `shift` com `n_padrao` (caso o caractere não ocorra nos primeiros `n_padrao - 1` bytes do padrão, toda a janela pode saltar `n_padrao` posições).
  2. Percorre apenas os índices `i = 0 .. n_padrao - 2`, atribuindo:
     ```c
     shift[(unsigned char)padrao[i]] = n_padrao - 1 - i;
     ```
     O último caractere `padrao[n_padrao - 1]` é propositalmente omitido desse laço para assegurar que todo salto seja $\ge 1$ (evitando laço infinito) e alinhando o texto com a ocorrência anterior mais à direita desse caractere dentro de `padrao[0 .. n_padrao - 2]`.
- **Laço de busca direita-para-esquerda:**
  Para cada alinhamento `i <= n_texto - n_padrao`:
  1. Compara `texto[i + j - 1] == padrao[j - 1]` decrementando `j` de `n_padrao` até `0`.
  2. Se `j == 0`, houve casamento completo na posição `i`, que é registrada em `ocorrencias`.
  3. Calcula `salto = shift[(unsigned char)texto[i + n_padrao - 1]]`.
  4. Para evitar *overflow* aritmético em `i + salto`, verifica `if (salto > limite - i) break;` antes de atualizar `i += salto`. Note que, mesmo quando há casamento (`j == 0`), a janela avança pelo valor de `shift`, preservando corretamente a detecção de ocorrências sobrepostas (como `"aba"` em `"abababa"`).

### 2.4. Complexidade Assintótica (BMH)

Sejam $n = \text{n\_texto}$, $m = \text{n\_padrao}$, $|\Sigma| = 256$ o tamanho do alfabeto de bytes e $k$ o número de ocorrências encontradas:

| Fase / Cenário | Complexidade | Justificativa |
| :--- | :---: | :--- |
| **Pré-processamento** | $\Theta(\|\Sigma\| + m)$ | Inicialização das $256$ posições de `shift` e varredura de $m - 1$ caracteres do padrão. |
| **Melhor caso (busca)** | $\Omega(n / m)$ | Quando `texto[i + m - 1]` não aparece em `padrao[0..m-2]`, ocorre apenas $1$ comparação por janela e o salto é $m$. |
| **Caso médio (busca)** | $\mathcal{O}(n)$ (sublinear em inspeções) | Em textos aleatórios/naturais com alfabeto amplo, o salto médio aproxima-se de $\min(m, \|\Sigma\|)$, inspecionando menos de $n$ caracteres. |
| **Pior caso (busca)** | $\Theta(n \cdot m)$ | Em entradas repetitivas como $T = \text{a}^n$ e $P = \text{ba}^{m-1}$, `shift['a'] = 1` e todas as $m$ comparações ocorrem em cada deslocamento de $1$ byte. |
| **Espaço auxiliar** | $\Theta(\|\Sigma\| + k)$ | Vetor fixo `shift[256]` na pilha mais o vetor de saída com os $k$ índices encontrados. |

---

## 3. Boyer-Moore (BM)

*(Seção reservada para a dupla detalhar a variante de Boyer-Moore adotada em `src/algoritmos/bm.c`, estruturas de dados das tabelas de Mau Caractere e Bom Sufixo, principais construções e complexidades.)*

---

## 4. Casos de Teste e Medição Experimental

Os arquivos de teste são gerados de forma determinística pelo script `testes/gerar_casos.py` (semente `42`) e indexados em `testes/manifesto.csv`. Apenas o tempo da chamada exata de busca (`bmh_buscar` / `bm_buscar`) é cronometrado (via `QueryPerformanceCounter` no Windows e `clock_gettime(CLOCK_MONOTONIC)` no Linux), excluindo leitura de disco e impressão.

### 4.1. Tamanhos de Textos e Padrões Utilizados

1. **Casos Funcionais (validação de corretude):**
   - `func_portugues.txt` ($n = 332$ B) com `func_pat_algoritmo.txt` ($m = 9$ B, $4$ ocorrências) e `func_pat_ausente.txt` ($m = 9$ B, $0$ ocorrências).
   - `func_sobreposto.txt` ($n = 18$ B) com `func_pat_sobreposto.txt` ($m = 3$ B, $7$ ocorrências sobrepostas).
2. **Série 1 — Variação do tamanho do texto $n$ (alfabeto ASCII, $|\Sigma| = 68$, $m = 32$ B fixo):**
   - $n \in \{100\,000;\; 250\,000;\; 500\,000;\; 1\,000\,000;\; 2\,000\,000;\; 4\,000\,000\}$ bytes (`s1_ascii_*.txt` + `s1_pat_32.txt`).
3. **Série 2 — Variação do tamanho do padrão $m$ (alfabeto DNA, $|\Sigma| = 4$, $n = 2\,000\,000$ B fixo):**
   - $m \in \{4, 8, 16, 32, 64, 128, 256\}$ bytes (`s2_dna_2m.txt` + `s2_dna_pat_*.txt`).
4. **Série 3 — Cenários patológicos ($n = 200\,000$ B, $m = 64$ B):**
   - `s3_repetitivo_200k.txt` (`'a'` repetido) com `s3_pat_pior_64.txt` (`"baaa..."`): força o pior caso $\Theta(n \cdot m)$ da heurística de mau caractere.
   - `s3_periodico_ab_200k.txt` (`"abab..."`) com `s3_pat_periodico_64.txt` (`"cabab...a"`): evidencia a diferença entre utilizar apenas mau caractere (BMH) e combinar mau caractere com bom sufixo (BM).

### 4.2. Resultados Medidos (Média de 20 execuções, `gcc -O2`)

Comando para reproduzir a tabela completa após integrar `src/algoritmos/bm.c`:
```bash
mingw32-make bench   # ou: make bench (Linux)
```

| Série | Caso | $n$ (bytes) | $m$ (bytes) | Ocorrências | BMH (ms) | BM (ms) |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: |
| Série 1 (ASCII) | `ascii_n_100k` | 100.000 | 32 | 5 | 0,0185 | *pendente BM* |
| Série 1 (ASCII) | `ascii_n_250k` | 250.000 | 32 | 5 | 0,0399 | *pendente BM* |
| Série 1 (ASCII) | `ascii_n_500k` | 500.000 | 32 | 5 | 0,0846 | *pendente BM* |
| Série 1 (ASCII) | `ascii_n_1m` | 1.000.000 | 32 | 5 | 0,1494 | *pendente BM* |
| Série 1 (ASCII) | `ascii_n_2m` | 2.000.000 | 32 | 5 | 0,3727 | *pendente BM* |
| Série 1 (ASCII) | `ascii_n_4m` | 4.000.000 | 32 | 5 | 0,7703 | *pendente BM* |
| Série 2 (DNA) | `dna_m_4` | 2.000.000 | 4 | 7.912 | 5,3099 | *pendente BM* |
| Série 2 (DNA) | `dna_m_8` | 2.000.000 | 8 | 38 | 3,8613 | *pendente BM* |
| Série 2 (DNA) | `dna_m_16` | 2.000.000 | 16 | 4 | 4,5196 | *pendente BM* |
| Série 2 (DNA) | `dna_m_32` | 2.000.000 | 32 | 4 | 6,7159 | *pendente BM* |
| Série 2 (DNA) | `dna_m_64` | 2.000.000 | 64 | 4 | 5,8619 | *pendente BM* |
| Série 2 (DNA) | `dna_m_128` | 2.000.000 | 128 | 4 | 3,5351 | *pendente BM* |
| Série 2 (DNA) | `dna_m_256` | 2.000.000 | 256 | 4 | 7,0754 | *pendente BM* |
| Série 3 (Pior caso) | `pior_caso_aaa_baaa` | 200.000 | 64 | 0 | 8,2846 | *pendente BM* |
| Série 3 (Periódico) | `periodico_ab` | 200.000 | 64 | 0 | 4,3115 | *pendente BM* |

### 4.3. Gráfico Comparativo e Discussão

*(Inserir aqui o gráfico com as duas curvas — BMH vs. BM — gerado a partir do CSV de `make bench` após a integração de `src/algoritmos/bm.c`.)*

**Observações preliminares sobre o BMH:**
- **Escala linear em $n$ com constante mínima em alfabeto amplo (Série 1):** ao dobrar $n$ de $1\text{ MB}$ para $2\text{ MB}$ e $4\text{ MB}$, o tempo do BMH cresce proporcionalmente ($0{,}15\text{ ms} \to 0{,}37\text{ ms} \to 0{,}77\text{ ms}$), mantendo uma taxa efetiva de mais de $5\text{ GB/s}$ graças aos saltos longos próximos de $m = 32$.
- **Impacto do tamanho do alfabeto (Série 2 vs. Série 1):** para o mesmo $n = 2\text{ MB}$ e $m = 32$, o tempo em DNA ($|\Sigma| = 4$) sobe para $6{,}72\text{ ms}$ ($\approx 18\times$ mais lento que no texto ASCII), pois com apenas 4 símbolos distintos quase todo caractere do texto ocorre próximo ao fim do padrão, limitando o deslocamento médio do BMH a poucos bytes independentemente do aumento de $m$.
- **Degradação quadrática no pior caso (Série 3):** em `pior_caso_aaa_baaa` ($n = 200\text{ kB}$, $m = 64$), o BMH leva $8{,}28\text{ ms}$ — mais de $200\times$ o tempo de um texto ASCII de $250\text{ kB}$ — confirmando empiricamente o comportamento $\Theta(n \cdot m)$ quando o salto do mau caractere fica preso em `1`.

### 4.4. Decisões de Implementação e Limitações (BMH)

- **Leitura binária e independência de `\0`:** optou-se por receber `n_texto` e `n_padrao` explicitamente no contrato e abrir arquivos em modo `"rb"` (`src/interface.c`), evitando divergências de contagem com `\r\n` no Windows e permitindo padrões/textos em UTF-8 ou com bytes nulos.
- **Medição isolada do casamento exato:** a cronometragem envolve estritamente a chamada de `bmh_buscar` (e `bm_buscar`), excluindo alocação de leitura de arquivo e exibição no terminal, utilizando contadores monotônicos de alta resolução (`QueryPerformanceCounter` / `clock_gettime`).
- **Limitação conhecida do BMH:** por não utilizar a regra do bom sufixo, o BMH não garante complexidade linear no pior caso em cadeias altamente periódicas, cenário em que o Boyer-Moore completo tende a obter saltos superiores.

---

## 5. Referências

- HORSPOOL, R. N. *Practical fast searching in strings*. Software: Practice and Experience, v. 10, n. 6, p. 501–506, 1980.
- BOYER, R. S.; MOORE, J. S. *A fast string searching algorithm*. Communications of the ACM, v. 20, n. 10, p. 762–772, 1977.
- CORMEN, T. H. et al. *Algoritmos: Teoria e Prática*. 3. ed. Rio de Janeiro: Elsevier, 2012. (Capítulo 32: Correspondência de Cadeias).
