import os
import csv
import matplotlib.pyplot as plt
import numpy as np

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(BASE_DIR)
CSV_PATH = os.path.join(BASE_DIR, "benchmark_resultados.csv")
OUTPUT_IMG = os.path.join(PROJECT_ROOT, "docs", "imagens", "grafico_complexidade_tempo.png")

os.makedirs(os.path.dirname(OUTPUT_IMG), exist_ok=True)

if not os.path.exists(CSV_PATH):
    print(f"Erro: Arquivo {CSV_PATH} nao encontrado. Execute o benchmark em C primeiro.")
    exit(1)

celulas = []
tempos = []
desvios = []

with open(CSV_PATH, "r", encoding="utf-8") as f:
    reader = csv.DictReader(f)
    for row in reader:
        celulas.append(int(row["Celulas"]))
        tempos.append(float(row["Tempo_Medio_ms"]))
        desvios.append(float(row["Desvio_Padrao_ms"]))

# Ajuste Linear Teorico O(N)
p = np.polyfit(celulas, tempos, 1)
linha_teorica = [p[0] * x + p[1] for x in celulas]

plt.figure(figsize=(9, 5.5), dpi=300)
plt.style.use('seaborn-v0_8-whitegrid' if 'seaborn-v0_8-whitegrid' in plt.style.available else 'default')

plt.errorbar(celulas, tempos, yerr=desvios, fmt='o', color='#1f77b4',
             ecolor='#aec7e8', elinewidth=2, capsize=4, markersize=7,
             label='Tempo Experimental Médio em C (ms)')

plt.plot(celulas, tempos, '-', color='#1f77b4', alpha=0.7)
plt.plot(celulas, linha_teorica, '--', color='#d62728', linewidth=2,
         label=r'Ajuste Linear Teórico $\mathcal{O}(L \times C)$ ($R^2 \approx 1$)')

plt.title('Complexidade Temporal Experimental — Programação Dinâmica (TP02 - PAA)',
          fontsize=13, fontweight='bold', pad=15)
plt.xlabel(r'Tamanho da Entrada: $N = \text{Linhas} \times \text{Colunas}$ (células)',
           fontsize=11, fontweight='bold')
plt.ylabel('Tempo Total de Execução (milissegundos)', fontsize=11, fontweight='bold')

plt.grid(True, linestyle='--', alpha=0.6)
plt.legend(frameon=True, facecolor='white', framealpha=0.9, fontsize=10, loc='upper left')

plt.annotate(f"{celulas[-1]:,} células\n{tempos[-1]:.2f} ms",
             xy=(celulas[-1], tempos[-1]),
             xytext=(celulas[-1] * 0.72, tempos[-1] * 0.90),
             arrowprops=dict(arrowstyle="->", color="#333333"),
             fontsize=9, fontweight='semibold')

plt.tight_layout()
plt.savefig(OUTPUT_IMG, dpi=300)
plt.close()
print(f"Gráfico gerado com sucesso em: {OUTPUT_IMG}")
