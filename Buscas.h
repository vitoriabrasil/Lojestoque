#ifndef BUSCAS_H
#define BUSCAS_H

#include "Lojestoque.h"

// ----------------------- MODULO DE BUSCAS ------------------------------

typedef struct {
    long comparacoes;      //comparações entre ids
    long nos_visitados;    //so usado na hash
    int  reconstruiu;      //1 se a consulta precisou reconstruir o índice ordenado
} Metricas;

//metodo de busca: um inteiro com nomes dados por #define
typedef int MetodoBusca;

#define BUSCA_SEQUENCIAL 0   //percorre a lista principal, sem índice
#define BUSCA_BINARIA    1   //exige vetor ordenado por id
#define BUSCA_SALTO      2   //exige vetor ordenado por id
#define BUSCA_HASH       3   //usa a tabela hash do estoque

#define N_METODOS 4

const char *nomeMetodo(MetodoBusca m);

 //representacao ordenada por id
typedef struct {
    Produto **vet;   //vetor de ponteiros ordenado por id crescente
    int n;           //quantidade de elementos
    long versao;     //versão do estoque usada para construir
    int valido;      //0 = precisa reconstruir antes de usar
} IndiceId;

void indiceInicializar(IndiceId *ix);
int  indiceReconstruir(IndiceId *ix, Estoque *e);              //1 ok 0 falha de memória
int  indiceEstaValido(const IndiceId *ix, const Estoque *e);   //confere a versão
void indiceLiberar(IndiceId *ix);

 //algoritmos de busca
Produto *buscaSequencialLista(const Estoque *e, int id, Metricas *m);       //direto na coleção
Produto *buscaSequencial(Produto **v, int n, int id, Metricas *m);          //sobre vetor (qualquer ordem)
Produto *buscaBinaria(Produto **v, int n, int id, Metricas *m);            //pre condicao: v ordenado por id
Produto *buscaPorSalto(Produto **v, int n, int id, Metricas *m);           //pre condicao: v ordenado por id
Produto *buscaHashEstoque(const Estoque *e, int id, Metricas *m);          //usa a hash do estoque

 //funcao unificada
int consultarProduto(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out, Metricas *m);

#endif
