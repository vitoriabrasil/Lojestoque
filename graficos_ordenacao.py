"""Gráficos do experimento de ordenação.

Gera em resultados/graficos/:
    grafico_tempo_ordenacoes.png          
    grafico_comparacoes_ordenacoes.png    
    grafico_movimentacoes_ordenacoes.png  
    tabela_ordenacao.csv                 
"""

import csv
import math
import os
import sys
import statistics as st
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")                      # grava arquivos sem precisar de janela
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import FixedLocator, FixedFormatter, FuncFormatter, NullFormatter, NullLocator

# ------------------------------------------------------------------ configuração ------------------------------------------------------------------
PASTA = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "resultados")
SAIDA = os.path.join(PASTA, "graficos")

TAMANHOS = [500, 2000, 8000]
ALGS = ["insertion", "merge", "heap"]
ROTULO = {"insertion": "Insertion Sort", "merge": "Merge Sort", "heap": "Heapsort"}
CURTO = {"insertion": "Insertion", "merge": "Merge", "heap": "Heap"}
CRITERIOS = ["preco", "id"]
NOME_CRIT = {"preco": "Critério: PREÇO", "id": "Critério: ID"}
# por id não existe "muitos iguais": os ids são únicos
ENTRADAS = {"preco": ["aleatoria", "ordenada", "inversa", "muitos_iguais"],
            "id": ["aleatoria", "ordenada", "inversa"]}
TITULO_ENT = {"aleatoria": "aleatória", "ordenada": "já ordenada",
              "inversa": "ordem inversa", "muitos_iguais": "muitos preços iguais (5 valores)"}

# uma cor e um marcador por algoritmo, iguais em TODOS os gráficos (paleta validada: CVD e contraste ok)
COR = {"insertion": "#D55E00", "merge": "#0072B2", "heap": "#009E73"}
MARC = {"insertion": "o", "merge": "s", "heap": "^"}
TEXTO = "0.2"

XLIM = (400, 8000 * 2.2)                   # sobra espaço à direita para os rótulos diretos

plt.rcParams.update({
    "font.size": 10,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.alpha": 0.25,
    "figure.facecolor": "white",
    "axes.facecolor": "white",
})


# ------------------------------------------------------------------ utilidades ------------------------------------------------------------------
def ler_csv(nome):
    caminho = os.path.join(PASTA, nome)
    if not os.path.exists(caminho):
        print("Arquivo nao encontrado:", caminho)
        print("Rode primeiro: experimentos ordenacao   (ele grava o CSV em resultados/).")
        sys.exit(1)
    with open(caminho, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def agrupa(linhas):
    """(criterio, entrada, algoritmo, n) -> linhas do CSV (uma por repetição)."""
    d = defaultdict(list)
    for r in linhas:
        d[(r["criterio"], r["entrada"], r["algoritmo"], int(r["tamanho"]))].append(r)
    return d


def num_br(v, _pos=None):
    """1 / 10 / 1.000 / 10.000 e 0,1 : ponto de milhar e vírgula decimal."""
    if v >= 1:
        return format(int(round(v)), ",").replace(",", ".")
    return ("%g" % v).replace(".", ",")


def eixo_tamanho(ax):
    ax.set_xscale("log")
    ax.xaxis.set_major_locator(FixedLocator(TAMANHOS))
    ax.xaxis.set_major_formatter(FixedFormatter(["500", "2.000", "8.000"]))
    ax.xaxis.set_minor_locator(NullLocator())
    ax.xaxis.set_minor_formatter(NullFormatter())
    ax.set_xlim(*XLIM)


def eixo_y_log(ax):
    ax.set_yscale("log")
    ax.yaxis.set_major_formatter(FuncFormatter(num_br))
    ax.yaxis.set_minor_formatter(NullFormatter())


def rotula_fim(ax, finais):
    """Rótulo direto ao lado do último ponto de cada série, afastando os que ficariam sobrepostos.
    O texto usa a cor de texto; quem carrega a identidade é a linha colorida ao lado."""
    lo, hi = ax.get_ylim()
    llo, lhi = math.log10(lo), math.log10(hi)
    altura_pt = ax.get_window_extent().height * 72.0 / ax.figure.dpi
    pos = sorted(((math.log10(y) - llo) / (lhi - llo) * altura_pt, alg, y) for alg, y in finais.items())
    anterior = -1e9
    for p, alg, y in pos:
        q = max(p, anterior + 11.0)          # 11 pt de separação mínima
        ax.annotate(CURTO[alg], (TAMANHOS[-1], y), xytext=(9, q - p), textcoords="offset points",
                    va="center", color=TEXTO, fontsize=9)
        anterior = q


def rodape(fig, texto):
    fig.text(0.01, 0.005, texto, fontsize=8, color="0.35", ha="left", va="bottom", wrap=True)


def legenda_algs(fig, extras=(), y=0.045):
    itens = [Line2D([], [], color=COR[a], marker=MARC[a], lw=1.8, ms=6, label=ROTULO[a]) for a in ALGS]
    itens += list(extras)
    fig.legend(handles=itens, loc="lower center", bbox_to_anchor=(0.5, y),
               ncol=len(itens), frameon=False, fontsize=9)


# ------------------------------------------------------------------ painéis (critério x entrada) -------------------------------------
def desenha_grade(dados, campo, escala, rotulo_y, titulo, rodape_txt, nome_arq, refs=False):
    """Linha 0 = critério preço (4 entradas); linha 1 = critério id (3 entradas, o 4º painel some)."""
    fig, eixos = plt.subplots(2, 4, figsize=(15, 7.8), sharex=True, sharey=True)
    xs = [500 * (16 ** (k / 60)) for k in range(61)]
    finais = {}
    for i, crit in enumerate(CRITERIOS):
        for j in range(4):
            ax = eixos[i][j]
            if j >= len(ENTRADAS[crit]):
                ax.set_visible(False)
                continue
            ent = ENTRADAS[crit][j]
            if refs:
                ax.plot(xs, [x * math.log2(x) for x in xs], ls="--", lw=1, color="0.45")
                ax.plot(xs, [x * (x - 1) / 2 for x in xs], ls=":", lw=1.3, color="0.45")
            finais[(i, j)] = {}
            for alg in ALGS:
                meds = []
                for n in TAMANHOS:
                    vals = [float(r[campo]) / escala for r in dados[(crit, ent, alg, n)]]
                    ax.scatter([n] * len(vals), vals, s=14, color=COR[alg], alpha=0.35, linewidths=0)
                    meds.append(st.median(vals))
                ax.plot(TAMANHOS, meds, color=COR[alg], marker=MARC[alg], lw=1.8, ms=6)
                finais[(i, j)][alg] = meds[-1]
            eixo_y_log(ax)
            eixo_tamanho(ax)
            ax.set_title("%s — %s" % (NOME_CRIT[crit].replace("Critério: ", ""), TITULO_ENT[ent]), fontsize=10)
            if j == 0:
                ax.set_ylabel(rotulo_y)
            if i == 1 or (i == 0 and j == 3):
                ax.set_xlabel("Número de produtos (n)")
    fig.suptitle(titulo, fontsize=13, fontweight="bold")
    rodape(fig, rodape_txt)
    extras = []
    if refs:
        extras = [Line2D([], [], color="0.45", ls="--", lw=1, label="referência: n·log₂n"),
                  Line2D([], [], color="0.45", ls=":", lw=1.3, label="referência: n(n−1)/2")]
    legenda_algs(fig, extras)
    fig.tight_layout(rect=(0, 0.10, 1, 0.95))
    for (i, j), fin in finais.items():
        if not refs or j == len(ENTRADAS[CRITERIOS[i]]) - 1:       # rótulos diretos no último painel da linha
            rotula_fim(eixos[i][j], fin)
    caminho = os.path.join(SAIDA, nome_arq)
    fig.savefig(caminho, dpi=200)
    plt.close(fig)
    return caminho


def grafico_tempo(dados):
    return desenha_grade(
        dados, "tempo_ns", 1000.0, "Tempo de UMA ordenação (µs)",
        "Tempo das três ordenações: critério preço (cima) e critério id (baixo)",
        "Pontos claros: cada repetição (5 por configuração). Linha: mediana. Eixos logarítmicos, mesma escala em todos os painéis. "
        "A cópia da entrada fica fora do cronômetro. Relógio: clock() (ver ambiente.txt).",
        "grafico_tempo_ordenacoes.png")


def grafico_comparacoes(dados):
    return desenha_grade(
        dados, "comparacoes", 1.0, "Comparações",
        "Comparações das três ordenações: critério preço (cima) e critério id (baixo)",
        "Linha: mediana das 5 repetições; pontos claros: cada repetição. Contadas na passada separada (Metricas) pelas "
        "próprias funções; o tempo é medido sem contagem. Comparação = 1 confronto pela ordem do critério.",
        "grafico_comparacoes_ordenacoes.png", refs=True)


def grafico_movimentacoes(dados):
    return desenha_grade(
        dados, "movimentacoes", 1.0, "Movimentações",
        "Movimentações das três ordenações: critério preço (cima) e critério id (baixo)",
        "Linha: mediana das 5 repetições; pontos claros: cada repetição. Movimentação = 1 cópia de elemento; "
        "troca com variável temporária = 3. Contadas na passada separada (Metricas); o tempo é medido sem contagem.",
        "grafico_movimentacoes_ordenacoes.png", refs=True)


# ------------------------------------------------------------------ tabela resumo ------------------------------------------------------
def tabela(dados):
    caminho = os.path.join(SAIDA, "tabela_ordenacao.csv")
    with open(caminho, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["criterio", "tamanho", "entrada", "algoritmo", "tempo_mediano_ns", "tempo_q1_ns", "tempo_q3_ns",
                    "tempo_min_ns", "tempo_max_ns", "comparacoes_mediana", "movimentacoes_mediana"])
        for crit in CRITERIOS:
            for ent in ENTRADAS[crit]:
                for alg in ALGS:
                    for n in TAMANHOS:
                        rs = dados[(crit, ent, alg, n)]
                        t = [float(r["tempo_ns"]) for r in rs]
                        q1, _, q3 = st.quantiles(t, n=4, method="inclusive")
                        w.writerow([crit, n, ent, alg, round(st.median(t)), round(q1), round(q3), round(min(t)), round(max(t)),
                                    round(st.median(int(r["comparacoes"]) for r in rs)),
                                    round(st.median(int(r["movimentacoes"]) for r in rs))])

    print("\nMediana do tempo por ordenação (µs) e crescimento de n=500 para n=8000")
    print("%-6s %-14s %-10s %10s %10s %10s %12s" % ("crit.", "entrada", "algoritmo", "n=500", "n=2000", "n=8000", "x (8000/500)"))
    for crit in CRITERIOS:
        for ent in ENTRADAS[crit]:
            for alg in ALGS:
                m = [st.median(float(r["tempo_ns"]) for r in dados[(crit, ent, alg, n)]) / 1000.0 for n in TAMANHOS]
                print("%-6s %-14s %-10s %10.1f %10.1f %10.1f %12.1f" % (crit, ent, alg, m[0], m[1], m[2], m[2] / m[0]))
    print("Referência: n -> 16x ; n·log n -> ~23x ; n² -> 256x (quando o tamanho cresce 16 vezes)")
    return caminho


# ------------------------------------------------------------------ principal ----------------------------------------------------------
def main():
    linhas = ler_csv("ordenacao_resultados.csv")
    os.makedirs(SAIDA, exist_ok=True)
    dados = agrupa(linhas)
    arquivos = [grafico_tempo(dados), grafico_comparacoes(dados), grafico_movimentacoes(dados), tabela(dados)]
    print("\nArquivos gerados:")
    for a in arquivos:
        print("  ", a)


if __name__ == "__main__":
    main()
