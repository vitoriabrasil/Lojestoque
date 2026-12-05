import csv
import math
import os
import sys
import statistics as st
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")                 #grava arquivos sem precisar de janela
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import FixedLocator, FixedFormatter, NullFormatter, NullLocator, MaxNLocator

# ------------------------------------------------------------------ configuração ------------------------------------------------------------------
PASTA = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "resultados")
SAIDA = os.path.join(PASTA, "graficos")

TAMANHOS = [500, 2000, 8000]
METODOS = ["sequencial", "binaria", "salto", "hash"]
ROTULO = {"sequencial": "Sequencial", "binaria": "Binária", "salto": "Por salto", "hash": "Hash"}

#uma cor e um marcador por método, iguais em TODOS os gráficos
COR = {"sequencial": "#D55E00", "binaria": "#0072B2", "salto": "#009E73", "hash": "#CC79A7"}
MARC = {"sequencial": "o", "binaria": "s", "salto": "^", "hash": "D"}

#gráfico de fator de carga: cor = distribuição dos ids, tipo de linha = tamanho
COR_DIST = {"regular": "#2F2F2F", "lacunas": "#E69F00"}
ROTULO_DIST = {"regular": "IDs regulares", "lacunas": "IDs com lacunas"}
ESTILO_N = {500: ":", 2000: "--", 8000: "-"}

plt.rcParams.update({
    "font.size": 10,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.alpha": 0.25,
    "figure.facecolor": "white",
    "axes.facecolor": "white",
})


# ------------------------------------------------------------------ utilidades ------------------------------------------------------------------------
def ler_csv(nome):
    caminho = os.path.join(PASTA, nome)
    if not os.path.exists(caminho):
        print("Arquivo nao encontrado:", caminho)
        print("Rode primeiro o programa 'experimentos' (ele grava os CSV em resultados/).")
        sys.exit(1)
    with open(caminho, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def eixo_tamanho(ax):
    """Eixo x logarítmico com marcas só nos tamanhos testados."""
    ax.set_xscale("log")
    ax.xaxis.set_major_locator(FixedLocator(TAMANHOS))
    ax.xaxis.set_major_formatter(FixedFormatter(["500", "2.000", "8.000"]))
    ax.xaxis.set_minor_locator(NullLocator())
    ax.xaxis.set_minor_formatter(NullFormatter())
    ax.set_xlim(400, 8000 * 3.0)


def mediana(valores):
    return st.median(valores)


def rodape(fig, texto):
    fig.text(0.01, 0.005, texto, fontsize=8, color="0.35", ha="left", va="bottom", wrap=True)


# ------------------------------------------------------------------ gráfico 1 --------------------------------------------------------------
def grafico_custo(busca):
    dados = defaultdict(list)           # (distribuição, método, n) -> linhas do CSV
    for r in busca:
        dados[(r["distribuicao"], r["metodo"], int(r["tamanho"]))].append(r)

    fig, eixos = plt.subplots(2, 2, figsize=(11, 8.4), sharex=True, sharey="row")
    linhas = [("ns_por_consulta", "Tempo por consulta (ns)"),
              ("comparacoes_por_consulta", "Comparações por consulta")]
    colunas = [("regular", "IDs regulares"), ("lacunas", "IDs com lacunas e concentração")]

    #curvas de referência teórica 
    xs_t = [500 * (16 ** (k / 60)) for k in range(61)]
    teoria = [lambda n: 0.75 * n, lambda n: math.log2(n), lambda n: math.sqrt(n)]

    for i, (campo, rotulo_y) in enumerate(linhas):
        for j, (dist, titulo) in enumerate(colunas):
            ax = eixos[i][j]
            for m in METODOS:
                meds = []
                for n in TAMANHOS:
                    vals = [float(r[campo]) for r in dados[(dist, m, n)]]
                    ax.scatter([n] * len(vals), vals, s=14, color=COR[m], alpha=0.35, linewidths=0)
                    meds.append(mediana(vals))
                ax.plot(TAMANHOS, meds, color=COR[m], marker=MARC[m], lw=1.8, ms=6)
                ax.annotate(ROTULO[m], (TAMANHOS[-1], meds[-1]), xytext=(9, 0),
                            textcoords="offset points", va="center",
                            color=COR[m], fontsize=9, fontweight="bold")
            if i == 1:
                for k, f in enumerate(teoria):
                    ax.plot(xs_t, [f(x) for x in xs_t], ls="--", lw=1, color="0.45",
                            label=r"teoria: 0,75·n, $\log_2 n$, $\sqrt{n}$" if k == 0 else None)
                if j == 0:
                    ax.legend(loc="upper left", frameon=False, fontsize=8)
            ax.set_yscale("log")
            eixo_tamanho(ax)
            if i == 0:
                ax.set_title(titulo, fontsize=11)
            if j == 0:
                ax.set_ylabel(rotulo_y)
            if i == 1:
                ax.set_xlabel("Número de produtos (n)")

    fig.suptitle("Custo das quatro buscas por tamanho da base", fontsize=13, fontweight="bold")
    rodape(fig, "Pontos claros: cada repetição (5 por configuração). Linha: mediana. "
                "1000 consultas por lote (metade presentes, metade ausentes). Eixos em escala logarítmica. "
                "Tempo medido com clock().")
    fig.tight_layout(rect=(0, 0.03, 1, 0.97))
    caminho = os.path.join(SAIDA, "grafico_custo_buscas.png")
    fig.savefig(caminho, dpi=200)
    plt.close(fig)
    return caminho


# ------------------------------------------------------------------ gráfico 2 -------------------------------------------------------------------
def grafico_carga(carga):
    d = defaultdict(list)
    for r in carga:
        d[(r["distribuicao"], int(r["tamanho"]), float(r["alpha_alvo"]))].append(r)
    alfas = sorted({k[2] for k in d})

    paineis = [
        ("Nós visitados por consulta: chave presente",
         lambda r: float(r["nos_medio_presentes"]), lambda a: 1 + a / 2, "nós"),
        ("Nós visitados por consulta: chave ausente",
         lambda r: float(r["nos_medio_ausentes"]), lambda a: a, "nós"),
        ("Colisões (% das inserções)",
         lambda r: 100.0 * float(r["colisoes"]) / int(r["tamanho"]),
         lambda a: 100.0 * (1 - (1 - math.exp(-a)) / a), "%"),
        ("Maior cadeia (nós em um balde)",
         lambda r: float(r["maior_cadeia"]), None, "nós"),
    ]

    fig, eixos = plt.subplots(2, 2, figsize=(11, 8.4), sharex=True)
    for p, (titulo, valor, teorica, unidade) in enumerate(paineis):
        ax = eixos[p // 2][p % 2]
        for dist in ("regular", "lacunas"):
            for n in TAMANHOS:
                ys = [mediana([valor(r) for r in d[(dist, n, a)]]) for a in alfas]
                ax.plot(alfas, ys, color=COR_DIST[dist], ls=ESTILO_N[n], lw=1.8,
                        marker="o", ms=4.5)
        if teorica is not None:
            xs = [alfas[0] + (alfas[-1] - alfas[0]) * k / 40 for k in range(41)]
            ax.plot(xs, [teorica(x) for x in xs], color="0.5", lw=1.2, ls="-.")
        ax.set_title(titulo, fontsize=11)
        ax.set_ylabel(unidade)
        ax.set_xticks(alfas)
        ax.set_xticklabels(["%.2f" % a for a in alfas])
        ax.set_xlim(alfas[0] - 0.03, alfas[-1] + 0.03)
        if p // 2 == 1:
            ax.set_xlabel("Fator de carga α = N / M")
        if p == 3:
            ax.yaxis.set_major_locator(MaxNLocator(integer=True))
            ax.set_ylim(0, None)
        if p == 0:
            ax.set_ylim(0.9, None) 
        if p == 1:
            ax.set_ylim(0, None)

    #legenda única: cor = distribuição, tipo de linha = tamanho, cinza = teoria
    itens = [Line2D([], [], color=COR_DIST[k], lw=2, label=ROTULO_DIST[k]) for k in ("regular", "lacunas")]
    itens += [Line2D([], [], color="0.3", ls=ESTILO_N[n], lw=1.8, label="n = %s" % format(n, ",").replace(",", "."))
              for n in TAMANHOS]
    itens += [Line2D([], [], color="0.5", ls="-.", lw=1.2, label="teoria (hash uniforme)")]
    fig.legend(handles=itens, loc="lower center", bbox_to_anchor=(0.5, 0.04),
               ncol=6, frameon=False, fontsize=9)

    fig.suptitle("Efeito do fator de carga na tabela hash (encadeamento)", fontsize=13, fontweight="bold")
    rodape(fig, r"Mediana de 5 repetições por ponto. Teoria: chave presente $1+\alpha/2$ nós; ausente $\alpha$ nós; "
                r"colisões $1-(1-e^{-\alpha})/\alpha$. Capacidade M prima, $\alpha = N/M$.")
    fig.tight_layout(rect=(0, 0.10, 1, 0.97))
    caminho = os.path.join(SAIDA, "grafico_fator_de_carga.png")
    fig.savefig(caminho, dpi=200)
    plt.close(fig)
    return caminho


# ------------------------------------------------------------------ gráfico 3 e tabela -------------------------------------------------------
def medianas_busca(busca):
    """(n, método) -> (preparação em ns, ns por consulta), medianas das 10 medições (2 distribuições x 5 repetições)."""
    g = defaultdict(list)
    for r in busca:
        g[(int(r["tamanho"]), r["metodo"])].append(r)
    return {k: (mediana([float(x["tempo_prep_ns"]) for x in rs]),
                mediana([float(x["ns_por_consulta"]) for x in rs])) for k, rs in g.items()}


def equilibrio(prep_a, t_a, prep_b, t_b):
    """Q em que Tprep_b + Q*t_b = Tprep_a + Q*t_a (b tem preparação maior e consulta mais barata). None se nunca iguala."""
    if t_a <= t_b:
        return None
    q = (prep_b - prep_a) / (t_a - t_b)
    return q if q > 0 else None


def formata_q(q):
    """2,8 / 28 / 1.054: vírgula decimal e ponto de milhar, como no resto do texto."""
    if q < 10:
        return ("%.1f" % q).replace(".", ",")
    return format(int(round(q)), ",").replace(",", ".")


def grafico_equilibrio(med):
    fig, eixos = plt.subplots(1, 3, figsize=(13, 4.8), sharey=False)
    qs = [10 ** (k / 20) for k in range(0, 101)]

    for ax, n in zip(eixos, TAMANHOS):
        for m in METODOS:
            prep, t = med[(n, m)]
            ys = [(prep + q * t) / 1e6 for q in qs]
            ax.plot(qs, ys, color=COR[m], lw=1.8)
            ax.annotate(ROTULO[m], (qs[-1], ys[-1]), xytext=(5, 0), textcoords="offset points",
                        va="center", color=COR[m], fontsize=8.5, fontweight="bold")

        #pontos de equilíbrio entre pares de métodos
        pares = [("sequencial", "binaria"), ("sequencial", "hash"), ("binaria", "hash")]
        for a, b in pares:
            pa, ta = med[(n, a)]
            pb, tb = med[(n, b)]
            q = equilibrio(pa, ta, pb, tb)
            if q is not None and 1 <= q <= qs[-1]:
                ax.plot([q], [(pa + q * ta) / 1e6], "o", color="black", ms=4.5, zorder=5)
                ax.annotate("Q≈" + formata_q(q),
                            (q, (pa + q * ta) / 1e6), xytext=(4, -13), textcoords="offset points",
                            fontsize=8, color="black")
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_xlim(1, 100000 * 4)
        ax.set_title("n = %s" % format(n, ",").replace(",", "."), fontsize=11)
        ax.set_xlabel("Número de consultas (Q)")
    eixos[0].set_ylabel("Tempo total (ms)")

    fig.suptitle("Quando a preparação compensa: Ttotal(Q) = Tprep + Q · Tconsulta",
                 fontsize=13, fontweight="bold")
    rodape(fig, "Medianas das 10 medições por método. Pontos pretos: equilíbrio entre dois métodos. "
                "Tprep da hash = construção do zero (no sistema real ela é mantida a cada cadastro); "
                "Tprep do índice ordenado é pago de novo depois de cada cadastro ou remoção.")
    fig.tight_layout(rect=(0, 0.06, 1, 0.94))
    caminho = os.path.join(SAIDA, "grafico_equilibrio.png")
    fig.savefig(caminho, dpi=200)
    plt.close(fig)
    return caminho


def tabela_equilibrio(med):
    caminho = os.path.join(SAIDA, "tabela_equilibrio.csv")
    with open(caminho, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["tamanho", "metodo", "prep_ns", "ns_por_consulta", "Q_equilibrio_vs_sequencial"])
        print("\nTabela de equilibrio (medianas)")
        print("%-6s %-11s %12s %16s %10s" % ("n", "metodo", "prep (ns)", "consulta (ns)", "Q* vs seq"))
        for n in TAMANHOS:
            ps, ts = med[(n, "sequencial")]
            for m in METODOS:
                prep, t = med[(n, m)]
                q = None if m == "sequencial" else equilibrio(ps, ts, prep, t)
                w.writerow([n, m, round(prep), round(t, 2), "" if q is None else round(q, 1)])
                print("%-6d %-11s %12.0f %16.1f %10s" % (n, m, prep, t, "-" if q is None else "%.1f" % q))
            qbh = equilibrio(*med[(n, "binaria")], *med[(n, "hash")])
            print("       hash vs binaria: Q* = %s" % ("-" if qbh is None else "%.0f" % qbh))
    return caminho


# ------------------------------------------------------------------ principal ------------------------------------------------------------------------------
def main():
    busca = ler_csv("busca_resultados.csv")
    carga = ler_csv("carga_hash.csv")
    os.makedirs(SAIDA, exist_ok=True)

    med = medianas_busca(busca)
    arquivos = [grafico_custo(busca), grafico_carga(carga), grafico_equilibrio(med), tabela_equilibrio(med)]
    print("\nArquivos gerados:")
    for a in arquivos:
        print("  ", a)


if __name__ == "__main__":
    main()
