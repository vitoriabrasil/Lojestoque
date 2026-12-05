# Lojestoque — Sistema BrusinhasDasMina

Projeto final de SSC0503 (Introdução à Ciência de Computação II, ICMC-USP).
Estoque de produtos de roupa com lista duplamente encadeada, tabela hash (encadeamento),
três ordenações (Insertion, Merge, Heapsort) e quatro buscas (sequencial, binária, por salto, hash).

## Arquivos
- `Lojestoque.c` / `Lojestoque.h` — módulo completo (produtos, hash, ordenações, buscas, relatório, CSV)
- `experimentos.c` — testes de correção e experimentos (busca, hash e ordenação)
- `graficos.py`, `graficos_ordenacao.py` — gráficos e tabelas a partir dos CSV em `resultados/`
- `Makefile` — compilação e execução

## Como executar
    make testes          # compila e roda os testes de correção
    make experimentos    # roda os experimentos e gera os gráficos em resultados/graficos/

Requisitos: gcc, make, python3 com matplotlib.

## A preencher pelo grupo
- Formato do CSV, funções e decisões de projeto (hash, capacidade, fator de carga)
- Análise de complexidade e corretude, resultados e limitações
- Contribuição de cada integrante e fontes/ferramentas usadas
