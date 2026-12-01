#include <stdlib.h>
#include <math.h>
#include "Buscas.h"

//pequeno helper que soma n comparações nas métricas se for necessario
static void conta(Metricas *m, long n){
    if(m) m->comparacoes += n;
}

const char *nomeMetodo(MetodoBusca m){
    switch(m){
        case BUSCA_SEQUENCIAL: return "sequencial";
        case BUSCA_BINARIA:    return "binaria";
        case BUSCA_SALTO:      return "salto";
        case BUSCA_HASH:       return "hash";
    }
    return "?";
}
 //indice por id

void indiceInicializar(IndiceId *ix){
    if(!ix) return;
    ix->vet = NULL;
    ix->n = 0;
    ix->versao = -1;
    ix->valido = 0;
}

void indiceLiberar(IndiceId *ix){
    if(!ix) return;
    free(ix->vet);
    indiceInicializar(ix);
}

int indiceEstaValido(const IndiceId *ix, const Estoque *e){
    return ix && e && ix->valido && ix->versao == estoque_versao(e);
}

int indiceReconstruir(IndiceId *ix, Estoque *e){
    if(!ix || !e) return 0;

    indiceLiberar(ix);                 //descarta ponteiros antigos
    int n = estoque_n_itens(e);

    if(n > 0){
        ix->vet = criarVetorEstoque(e);   //referências na ordem da lista
        if(!ix->vet) return 0;            //falta de memória: índice continua inválido

        //confere em o(n) se os ids estão crescentes
        for(int i = 1; i < n; i++){
            if(produto_id(ix->vet[i-1]) >= produto_id(ix->vet[i])){
                indiceLiberar(ix);
                return 0;
            }
        }
    }

    ix->n = n;
    ix->versao = estoque_versao(e);
    ix->valido = 1;
    return 1;
}

//busca sequencial
Produto *buscaSequencialLista(const Estoque *e, int id, Metricas *m){
    for(Produto *p = estoque_primeiro(e); p != NULL; p = produto_proximo(p)){
        conta(m, 1);
        if(produto_id(p) == id) return p;
    }
    return NULL;
}

Produto *buscaSequencial(Produto **v, int n, int id, Metricas *m){
    if(!v) return NULL;
    for(int i = 0; i < n; i++){
        conta(m, 1);
        if(produto_id(v[i]) == id) return v[i];
    }
    return NULL;
}

 //busca binária
Produto *buscaBinaria(Produto **v, int n, int id, Metricas *m){
    if(!v || n <= 0) return NULL;

    int lo = 0, hi = n - 1;
    while(lo <= hi){
        int meio = lo + (hi - lo) / 2;  //evita overflow de lo+hi
        int idm = produto_id(v[meio]);
        conta(m, 1);  
        if(idm == id) return v[meio];
        if(idm < id)  lo = meio + 1;
        else          hi = meio - 1;
    }
    return NULL;
}

 //busca por salto 
Produto *buscaPorSalto(Produto **v, int n, int id, Metricas *m){
    if(!v || n <= 0) return NULL;

    int salto = (int)sqrt((double)n);
    if(salto < 1) salto = 1;

    int ini = 0;              //início do bloco candidato
    int fim = salto;          //fim do bloco
    if(fim > n) fim = n;

    //na primeira fase vai olhar o último do bloco
    while(1){
        conta(m, 1);
        if(produto_id(v[fim - 1]) >= id) break;   //se existir chave esta nesse bloco
        if(fim == n) return NULL;                 //passou do ultimo se torna ausente
        ini = fim;
        fim += salto;
        if(fim > n) fim = n;
    }

    //na fase 2 e feita uma busca linear dentro do bloco
    for(int i = ini; i < fim; i++){
        int idi = produto_id(v[i]);
        conta(m, 1);
        if(idi == id) return v[i];
        if(idi > id)  return NULL;
    }
    return NULL;
}

 //busca hash 
Produto *buscaHashEstoque(const Estoque *e, int id, Metricas *m){
    long nos = 0;
    Produto *p = buscarHashMedido(estoque_hash(e), id, &nos);
    if(m){
        m->nos_visitados += nos;
        m->comparacoes   += nos;   //cada nóo visitado e igual a um confronto de id
    }
    return p;
}

 //funcao unificada
int consultarProduto(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out, Metricas *m){
    if(out) *out = NULL;
    if(!e || !out) return -1;

    Produto *r = NULL;

    switch(met){
        case BUSCA_SEQUENCIAL:
            r = buscaSequencialLista(e, id, m);
            break;

        case BUSCA_HASH:
            r = buscaHashEstoque(e, id, m);
            break;

        case BUSCA_BINARIA:
        case BUSCA_SALTO:
            if(!ix) return -1;
            if(!indiceEstaValido(ix, e)){
                if(!indiceReconstruir(ix, e)) return -1;
                if(m) m->reconstruiu = 1;
            }
            r = (met == BUSCA_BINARIA) ? buscaBinaria(ix->vet, ix->n, id, m)
                                       : buscaPorSalto(ix->vet, ix->n, id, m);
            break;

        default:
            return -1;
    }

    *out = r;
    return r ? 1 : 0;
}
