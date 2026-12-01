// ---------- TESTES DE CORRECAO DE MODULO DE BUSCAS ---------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Buscas.h"

static int total = 0, falhas = 0;

//registra o resultado de um das verificacoes
static void verifica(int condicao, const char *mensagem){
    total++;
    if(!condicao){
        falhas++;
        printf("  [FALHOU] %s\n", mensagem);
    }
}

//Consulta o mesmo id pelos 4 métodos
static void confere_todos(Estoque *e, IndiceId *ix, int id, int esperado_presente, const char *rotulo){
    Produto *res[N_METODOS];
    int ret[N_METODOS];

    for(int k = 0; k < N_METODOS; k++){
        ret[k] = consultarProduto(e, ix, (MetodoBusca)k, id, &res[k], NULL);
        verifica(ret[k] == (esperado_presente ? 1 : 0), rotulo);
    }
    for(int k = 1; k < N_METODOS; k++)
        verifica(res[k] == res[0], "metodos devolveram registros diferentes");

    if(esperado_presente && res[0])
        verifica(produto_id(res[0]) == id, "registro devolvido tem id errado");
}

static void teste_base_vazia(void){
    printf("Teste: base vazia\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    confere_todos(e, &ix, 1, 0, "base vazia deve dar ausente");
    confere_todos(e, &ix, 0, 0, "id 0 em base vazia");
    indiceLiberar(&ix); destruir_estoque(&e);
}

static void teste_um_registro(void){
    printf("Teste: um registro\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    verifica(inserirProdutoComId(e, 7, "Camiseta Basica", "M", "Camiseta", 29.9f, 10), "inserir id 7");
    confere_todos(e, &ix, 7, 1, "id 7 presente");
    confere_todos(e, &ix, 6, 0, "id 6 ausente (menor)");
    confere_todos(e, &ix, 8, 0, "id 8 ausente (maior)");
    indiceLiberar(&ix); destruir_estoque(&e);
}

static void teste_duplicado_e_invalidos(void){
    printf("Teste: id duplicado e dados invalidos\n");
    Estoque *e = criar_estoque();
    verifica(inserirProdutoComId(e, 5, "A", "P", "Saia", 10, 1) == 1, "primeira insercao ok");
    verifica(inserirProdutoComId(e, 5, "B", "M", "Blusa", 20, 2) == 0, "id duplicado deve ser rejeitado");
    verifica(estoque_n_itens(e) == 1, "duplicado nao pode aumentar n_itens");
    verifica(inserirProdutoComId(e, 6, "C", "ZZ", "Saia", 10, 1) == 0, "tamanho invalido");
    verifica(inserirProdutoComId(e, 6, "C", "P", "Meia", 10, 1) == 0, "categoria invalida");
    verifica(inserirProdutoComId(e, 6, "C", "P", "Saia", -1, 1) == 0, "preco negativo");
    verifica(inserirProdutoComId(e, 0, "C", "P", "Saia", 1, 1) == 0, "id 0 rejeitado pela hash");
    destruir_estoque(&e);
}

//contrato do indice: ele nao ordena. No sistema real a lista tem ids crescentes; se alguem
//inserir fora de ordem , binaria e salto devem acusar erro (-1) em vez de responder errado, 
//enquanto sequencial e hash continuam funcionando
static void teste_lista_fora_de_ordem(void){
    printf("Teste: lista fora de ordem e detectada (indice nao ordena)\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    verifica(inserirProdutoComId(e, 50, "Peca", "G", "Short", 50, 5), "inserir 50");
    verifica(inserirProdutoComId(e, 3,  "Peca", "G", "Short", 50, 5), "inserir 3 (menor que o anterior)");

    Produto *r = NULL;
    verifica(indiceReconstruir(&ix, e) == 0, "indice deve recusar lista fora de ordem");
    verifica(consultarProduto(e, &ix, BUSCA_BINARIA, 3, &r, NULL) == -1, "binaria deve acusar erro");
    verifica(consultarProduto(e, &ix, BUSCA_SALTO,   3, &r, NULL) == -1, "salto deve acusar erro");
    verifica(consultarProduto(e, &ix, BUSCA_SEQUENCIAL, 3, &r, NULL) == 1, "sequencial continua certa");
    verifica(consultarProduto(e, &ix, BUSCA_HASH,       3, &r, NULL) == 1, "hash continua certa");
    indiceLiberar(&ix); destruir_estoque(&e);
}

//ids crescentes com lacunas acontece depois de uma remocao
static void teste_ids_com_lacunas(void){
    printf("Teste: ids crescentes com lacunas\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    int ids[] = {1, 3, 12, 30, 41, 50, 64, 77, 99, 1000};
    int n = sizeof(ids)/sizeof(ids[0]);
    for(int i = 0; i < n; i++)
        verifica(inserirProdutoComId(e, ids[i], "Peca", "G", "Short", 50, 5), "inserir");

    for(int i = 0; i < n; i++) confere_todos(e, &ix, ids[i], 1, "id presente");
    int ausentes[] = {2, 4, 13, 100, 999, 1001};
    for(int i = 0; i < 6; i++) confere_todos(e, &ix, ausentes[i], 0, "id ausente");

    for(int i = 1; i < ix.n; i++)
        verifica(produto_id(ix.vet[i-1]) < produto_id(ix.vet[i]), "indice deve estar ordenado");
    indiceLiberar(&ix); destruir_estoque(&e);
}

//colisão deliberada: capacidade 20, ids multiplos de 20 caem todos no balde 0
static void teste_colisao_hash(void){
    printf("Teste: colisao deliberada na hash\n");
    Estoque *e = criar_estoque_cap(20); IndiceId ix; indiceInicializar(&ix);
    for(int id = 20; id <= 300; id += 20)
        verifica(inserirProdutoComId(e, id, "Colide", "M", "Blusa", 1, 1), "inserir colidindo");

    EstatHash s; estatisticasHash(estoque_hash(e), &s);
    verifica(s.capacidade == 20, "nao pode ter redimensionado");
    verifica(s.maior_cadeia == 15, "todos devem estar na mesma cadeia");
    verifica(s.baldes_ocupados == 1, "so 1 balde ocupado");
    verifica(s.colisoes == 14, "14 colisoes (N - baldes ocupados)");
    verifica(s.colisoes_contador == 14, "contador da Vitoria tambem 14");

    for(int id = 20; id <= 300; id += 20) confere_todos(e, &ix, id, 1, "colidente presente");
    confere_todos(e, &ix, 320, 0, "ausente no mesmo balde");

    Metricas m = {0};
    Produto *achado = NULL;
    consultarProduto(e, &ix, BUSCA_HASH, 20, &achado, &m);
    verifica(m.nos_visitados == 15, "id 20 foi inserido primeiro -> esta no fim da cadeia (15 nos)");

    indiceLiberar(&ix); destruir_estoque(&e);
}

static void teste_atualizacao(void){
    printf("Teste: consultas depois de cadastro/remocao\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    for(int id = 1; id <= 20; id++) inserirProdutoComId(e, id * 2, "Peca", "M", "Calça", 10, 1);

    confere_todos(e, &ix, 10, 1, "presente antes");
    confere_todos(e, &ix, 11, 0, "ausente antes");
    verifica(indiceEstaValido(&ix, e), "indice valido apos consulta");

    verifica(inserirProdutoComId(e, 41, "Novo", "P", "Saia", 5, 1), "cadastrar 41");
    verifica(!indiceEstaValido(&ix, e), "cadastro deve invalidar o indice");
    confere_todos(e, &ix, 41, 1, "41 agora presente em todos");

    verifica(removerProduto(e, 10) == 1, "remover id 10");
    verifica(!indiceEstaValido(&ix, e), "remocao deve invalidar o indice");
    confere_todos(e, &ix, 10, 0, "10 agora ausente em todos");
    verifica(removerProduto(e, 10) == 0, "remover de novo deve falhar");

    for(int id = 1; id <= 41; id++) removerProduto(e, id);
    verifica(estoque_n_itens(e) == 0, "base vazia");
    confere_todos(e, &ix, 2, 0, "base esvaziada -> ausente");

    indiceLiberar(&ix); destruir_estoque(&e);
}

static void teste_bordas_busca(void){
    printf("Teste: primeiro, ultimo e tamanhos variados (salto)\n");
    for(int n = 1; n <= 60; n++){
        Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
        for(int i = 1; i <= n; i++) inserirProdutoComId(e, i * 3, "P", "M", "Blusa", 1, 1);
        for(int id = 0; id <= n * 3 + 2; id++){
            int presente = (id >= 3 && id % 3 == 0 && id <= n * 3);
            Produto *rs, *rb, *rj;
            int a = consultarProduto(e, &ix, BUSCA_SEQUENCIAL, id, &rs, NULL);
            int b = consultarProduto(e, &ix, BUSCA_BINARIA,    id, &rb, NULL);
            int c = consultarProduto(e, &ix, BUSCA_SALTO,      id, &rj, NULL);
            verifica(a == presente && b == presente && c == presente, "presenca diverge");
            verifica(rs == rb && rb == rj, "registros divergem");
        }
        indiceLiberar(&ix); destruir_estoque(&e);
    }
}

//hash agora vai dobrar a capacidade quando alpha passar de 0.75
static void teste_redimensionamento(void){
    printf("Teste: redimensionamento automatico da hash\n");
    Estoque *e = criar_estoque();
    IndiceId ix; indiceInicializar(&ix);
    EstatHash s;

    estatisticasHash(estoque_hash(e), &s);
    verifica(s.capacidade == 100, "capacidade inicial = 100");

    for(int id = 1; id <= 1000; id++)
        verifica(inserirProdutoComId(e, id, "Peca", "M", "Saia", 10, 1), "inserir 1..1000");

    estatisticasHash(estoque_hash(e), &s);
    verifica(s.capacidade > 100, "capacidade deve ter crescido");
    verifica(s.quantidade == 1000, "hash nao pode perder registros no redimensionamento");
    verifica(s.fator_carga <= 0.75, "alpha nunca passa de 0.75");

    for(int id = 1; id <= 1000; id += 7) confere_todos(e, &ix, id, 1, "presente apos resize");
    confere_todos(e, &ix, 1001, 0, "ausente apos resize");

    indiceLiberar(&ix); destruir_estoque(&e);

    e = criar_estoque_cap(100);
    for(int id = 10; id <= 500; id += 10) inserirProdutoComId(e, id, "Colide", "P", "Short", 1, 1);
    estatisticasHash(estoque_hash(e), &s);
    verifica(s.capacidade == 100, "50 itens em 100 baldes: sem resize");
    verifica(s.colisoes == s.colisoes_contador, "contador da Vitoria == colisoes estruturais (sem resize/remocao)");
    destruir_estoque(&e);
}

static void teste_hash_ruim_com_resize(void){
    printf("Teste: ids multiplos de 10 com capacidade 100*2^k\n");
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    for(int i = 1; i <= 300; i++) inserirProdutoComId(e, i * 10, "Peca", "G", "Blusa", 5, 1);

    EstatHash s; estatisticasHash(estoque_hash(e), &s);
    verifica(s.baldes_ocupados <= s.capacidade / 10, "so 1/10 dos baldes pode estar ocupado");
    verifica(s.maior_cadeia >= 5, "cadeias longas apesar de alpha baixo");
    for(int i = 1; i <= 300; i += 13) confere_todos(e, &ix, i * 10, 1, "ainda acha todos");
    indiceLiberar(&ix); destruir_estoque(&e);
}

int main(void){
    teste_base_vazia();
    teste_um_registro();
    teste_duplicado_e_invalidos();
    teste_ids_com_lacunas();
    teste_lista_fora_de_ordem();
    teste_colisao_hash();
    teste_atualizacao();
    teste_bordas_busca();
    teste_redimensionamento();
    teste_hash_ruim_com_resize();

    printf("\n%d verificacoes, %d falha(s)\n", total, falhas);
    return falhas ? 1 : 0;
}
