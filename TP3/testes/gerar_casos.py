#!/usr/bin/env python3
"""
Gerador deterministico de casos de teste (textos e padroes) para a Tarefa A
do Trabalho Pratico 3 de PAA (casamento exato com BM e BMH).

Cria:
  - testes/textos/   : arquivos de texto funcionais e de benchmark
  - testes/padroes/  : arquivos de padrao correspondentes
  - testes/manifesto.csv : metadados de cada par (serie, texto, padrao, n, m)

Uso:
  python3 testes/gerar_casos.py
"""

from __future__ import annotations

import argparse
import csv
import random
from pathlib import Path

SEED_PADRAO = 42

ALFABETO_ASCII = (
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789     .,;:-"
)
ALFABETO_DNA = "ACGT"


def gerar_string_aleatoria(rng: random.Random, alfabeto: str, tamanho: int) -> str:
    return "".join(rng.choice(alfabeto) for _ in range(tamanho))


def injetar_ocorrencias(
    texto: str, padrao: str, posicoes: list[int]
) -> str:
    chars = list(texto)
    m = len(padrao)
    n = len(chars)
    for pos in posicoes:
        if 0 <= pos <= n - m:
            chars[pos : pos + m] = list(padrao)
    return "".join(chars)


def escrever_arquivo(caminho: Path, conteudo: str) -> None:
    caminho.parent.mkdir(parents=True, exist_ok=True)
    caminho.write_bytes(conteudo.encode("utf-8"))


def gerar_todos_os_casos(base_dir: Path, seed: int = SEED_PADRAO) -> list[dict]:
    rng = random.Random(seed)
    dir_textos = base_dir / "textos"
    dir_padroes = base_dir / "padroes"
    dir_textos.mkdir(parents=True, exist_ok=True)
    dir_padroes.mkdir(parents=True, exist_ok=True)

    manifesto: list[dict] = []

    def registrar(
        serie: str,
        caso: str,
        nome_txt: str,
        conteudo_txt: str,
        nome_pat: str,
        conteudo_pat: str,
        observacao: str,
    ) -> None:
        arq_txt = dir_textos / nome_txt
        arq_pat = dir_padroes / nome_pat
        if not arq_txt.exists() or arq_txt.stat().st_size != len(conteudo_txt.encode("utf-8")):
            escrever_arquivo(arq_txt, conteudo_txt)
        else:
            escrever_arquivo(arq_txt, conteudo_txt)
        escrever_arquivo(arq_pat, conteudo_pat)
        manifesto.append(
            {
                "serie": serie,
                "caso": caso,
                "arquivo_texto": f"testes/textos/{nome_txt}",
                "n_texto": len(conteudo_txt.encode("utf-8")),
                "arquivo_padrao": f"testes/padroes/{nome_pat}",
                "n_padrao": len(conteudo_pat.encode("utf-8")),
                "observacao": observacao,
            }
        )

    # 1. Casos funcionais (validacao e corretude)
    texto_pt = (
        "No casamento exato de padroes, o algoritmo Boyer-Moore-Horspool (BMH) "
        "simplifica o algoritmo Boyer-Moore (BM) utilizando apenas a heuristica "
        "de mau caractere baseada no ultimo caractere da janela atual. "
        "Esse algoritmo apresenta excelente desempenho pratico em textos "
        "naturais e permite comparar algoritmos de busca exata com rigor.\n"
    )
    registrar(
        "funcional",
        "pt_comum",
        "func_portugues.txt",
        texto_pt,
        "func_pat_algoritmo.txt",
        "algoritmo",
        "Ocorrencias multiplas em texto em portugues",
    )
    registrar(
        "funcional",
        "pt_ausente",
        "func_portugues.txt",
        texto_pt,
        "func_pat_ausente.txt",
        "quicksort",
        "Padrao inexistente no texto",
    )

    texto_sobreposto = "ababababacabaababa"
    registrar(
        "funcional",
        "sobreposto",
        "func_sobreposto.txt",
        texto_sobreposto,
        "func_pat_sobreposto.txt",
        "aba",
        "Ocorrencias sobrepostas (indices 0,2,4,6,10,13,15)",
    )

    # 2. Serie 1: Tempo vs Tamanho do Texto (n), padrao fixo m = 32 (ASCII)
    padrao_s1 = "ALGORITMO_BOYER_MOORE_HORSPOOL32"
    assert len(padrao_s1) == 32
    tamanhos_s1 = [
        ("100k", 100_000),
        ("250k", 250_000),
        ("500k", 500_000),
        ("1m", 1_000_000),
        ("2m", 2_000_000),
        ("4m", 4_000_000),
    ]
    for rotulo, n in tamanhos_s1:
        txt = gerar_string_aleatoria(rng, ALFABETO_ASCII, n)
        posicoes = [n // 10, n // 3, n // 2, (3 * n) // 4, n - 64]
        txt = injetar_ocorrencias(txt, padrao_s1, posicoes)
        registrar(
            "serie1_escala_n",
            f"ascii_n_{rotulo}",
            f"s1_ascii_{rotulo}.txt",
            txt,
            "s1_pat_32.txt",
            padrao_s1,
            f"Texto ASCII ({n} bytes) com m=32 fixo",
        )

    # 3. Serie 2: Tempo vs Tamanho do Padrao (m), texto fixo n = 2 MB (DNA)
    n_dna = 2_000_000
    txt_dna = gerar_string_aleatoria(rng, ALFABETO_DNA, n_dna)
    
    # Injeta blocos fixos no DNA para garantir ocorrencias em todos os m
    bloco_dna = gerar_string_aleatoria(rng, ALFABETO_DNA, 256)
    txt_dna = injetar_ocorrencias(
        txt_dna, bloco_dna, [150_000, 750_000, 1_350_000, 1_900_000]
    )
    tamanhos_m = [4, 8, 16, 32, 64, 128, 256]
    for m in tamanhos_m:
        pat_m = bloco_dna[:m]
        registrar(
            "serie2_escala_m",
            f"dna_m_{m}",
            "s2_dna_2m.txt",
            txt_dna,
            f"s2_dna_pat_{m}.txt",
            pat_m,
            f"Alfabeto DNA (|Sigma|=4), n=2MB fixo, m={m}",
        )

    # 4. Serie 3: Casos patologicos / pior caso (repeticao)
    n_rep = 200_000
    txt_aaa = "a" * n_rep
    pat_pior = "b" + ("a" * 63)
    registrar(
        "serie3_pior_caso",
        "pior_caso_aaa_baaa",
        "s3_repetitivo_200k.txt",
        txt_aaa,
        "s3_pat_pior_64.txt",
        pat_pior,
        "Pior caso O(n*m): texto 'aaa...' e padrao 'baaa...' (m=64)",
    )

    txt_ab = "ab" * (n_rep // 2)
    pat_per = "c" + ("ab" * 31) + "a"
    registrar(
        "serie3_pior_caso",
        "periodico_ab",
        "s3_periodico_ab_200k.txt",
        txt_ab,
        "s3_pat_periodico_64.txt",
        pat_per,
        "Texto periodico 'abab...' e padrao 'cabab...a' (m=64)",
    )

    manifesto_path = base_dir / "manifesto.csv"
    with manifesto_path.open("w", newline="", encoding="utf-8") as fp:
        writer = csv.DictWriter(
            fp,
            fieldnames=[
                "serie",
                "caso",
                "arquivo_texto",
                "n_texto",
                "arquivo_padrao",
                "n_padrao",
                "observacao",
            ],
        )
        writer.writeheader()
        writer.writerows(manifesto)

    return manifesto


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Gera casos de teste (textos e padroes) para TP3 - Tarefa A."
    )
    parser.add_argument(
        "--dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="Diretorio base de testes (padrao: pasta deste script).",
    )
    parser.add_argument(
        "--seed",
        type=int,
        default=SEED_PADRAO,
        help="Semente do gerador pseudoaleatorio (padrao: 42).",
    )
    args = parser.parse_args()

    casos = gerar_todos_os_casos(args.dir, args.seed)
    print(f"Gerados {len(casos)} pares de teste em '{args.dir}'.")
    print(f"Manifesto salvo em '{args.dir / 'manifesto.csv'}'.")


if __name__ == "__main__":
    main()
