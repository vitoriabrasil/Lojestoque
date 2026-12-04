 // ------------------------ EXPERIMENTO DE BUSCA E HASH -----------------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "Lojestoque.h"


#ifndef CFLAGS_STR
#define CFLAGS_STR "(nao informado - anote as opcoes usadas na compilacao)"
#endif

#ifdef __VERSION__
#define COMPILADOR_STR __VERSION__
#else
#define COMPILADOR_STR "(nao identificado - anote a versao do compilador)"
#endif

#define N_TAMANHOS 3
#define N_CONSULTAS 1000 //por lote
#define N_REPS 5
#define MIN_TICKS (CLOCKS_PER_SEC / 50)

static const int TAMANHOS[N_TAMANHOS] = {500, 2000, 8000};
static const double ALFAS[3] = {0.25, 0.50, 0.75};

//distribuição dos ids
#define DIST_REGULAR 0
#define DIST_LACUNAS 1
static const char *nomeDist(int d){ return d == DIST_REGULAR ? "regular" : "lacunas"; }

//conversão do relógio
static long long ticks_para_ns(clock_t t){
    return (long long)((double)t * 1000000000.0 / (double)CLOCKS_PER_SEC);
}

static void rng_semente(unsigned int s){ srand(s); }
static int rng_int(int n){
    long long x = (long long)rand() * ((long long)RAND_MAX + 1) + rand();
    return (int)(x % n);
}

static void embaralha(int *v, int n){
    for(int i = n - 1; i > 0; i--){ int j = rng_int(i + 1); int t = v[i]; v[i] = v[j]; v[j] = t; }
}

//primo >= x
static int eh_primo(int x){
    if(x < 2) return 0;
    for(int d = 2; (long long)d * d <= x; d++) if(x % d == 0) return 0;
    return 1;
}
static int proximo_primo(int x){ while(!eh_primo(x)) x++; return x; }

//gerador de ids
static void gera_ids(int *ids, int n, int dist, unsigned char *usado, int range, int *maxid){
    memset(usado, 0, range + 16);
    int mx = 0;

    if(dist == DIST_REGULAR){
        for(int i = 0; i < n; i++){ ids[i] = 10 * (i + 1); usado[ids[i]] = 1; }
        mx = ids[n - 1];
    } else {
        int k = 0, quarto = range / 4, W = n / 4; 
        int inicio[4]; 
        for(int c = 0; c < 4; c++) inicio[c] = 1 + c * quarto + rng_int(quarto - W);
        while(k < n / 2){
            int c = k % 4;
            int v = inicio[c] + rng_int(W);
            if(!usado[v]){ usado[v] = 1; ids[k++] = v; }
        }
        while(k < n){
            int v = 1 + rng_int(range);
            if(!usado[v]){ usado[v] = 1; ids[k++] = v; }
        }
        for(int i = 0; i < n; i++) if(ids[i] > mx) mx = ids[i];
    }
    *maxid = mx;
    int k2 = 0;
    for(int v = 1; v <= mx; v++) if(usado[v]) ids[k2++] = v;}

//sequência de consultas: metade presentes, metade ausentes, embaralhadas
static void gera_consultas(int *q, int nq, const int *ids, int n, const unsigned char *usado, int maxid){
    for(int i = 0; i < nq / 2; i++) q[i] = ids[rng_int(n)];    //presentes
    for(int i = nq / 2; i < nq; i++){                          // ausentes
        int v;
        do { v = 1 + rng_int(maxid + 10); } while(usado[v]);
        q[i] = v;
    }
    embaralha(q, nq);
}

static void falha(const char *msg){ fprintf(stderr, "ERRO nos experimentos: %s\n", msg); exit(1); }

//um lote de consultas com um metodo
static long long roda_lote(MetodoBusca met, Estoque *e, Tab_Hash *h, IndiceId *ix, const int *q, int nq){
    long long resumo = 0;
    for(int i = 0; i < nq; i++){
        Produto *p = NULL;
        switch(met){
            case BUSCA_SEQUENCIAL: p = buscaSequencialLista_exp(e, q[i], NULL); break;
            case BUSCA_BINARIA:    p = buscaBinaria_exp(ix->vet, ix->n, q[i], NULL); break;
            case BUSCA_SALTO:      p = buscaPorSalto_exp(ix->vet, ix->n, q[i], NULL); break;
            case BUSCA_HASH:       p = buscarHash(h, q[i]); break;
        }
        if(p) resumo += produto_id(p) + 1;      /* +1 conta o "achei" */
    }
    return resumo;
}

//repete o lote até passar de 20 ms; devolve o tempo MÉDIO de um lote em ns e confere os resultados
static long long mede_lote(MetodoBusca met, Estoque *e, Tab_Hash *h, IndiceId *ix,
                           const int *q, int nq, long long esperado){
    long long acum = 0;
    int passes = 0;
    clock_t t0 = clock();
    do {
        acum += roda_lote(met, e, h, ix, q, nq);
        passes++;
    } while(clock() - t0 < MIN_TICKS);
    clock_t dt = clock() - t0;

    if(acum != (long long)passes * esperado) falha("resultado das buscas diferente do esperado");
    return ticks_para_ns(dt) / passes;
}

//constroi uma hash nova com capacidade cap sobre os produtos do vetor
static Tab_Hash *constroi_hash(Produto **v, int n, int cap){
    Tab_Hash *h = inicializarHash(cap);
    if(!h) return NULL;
    for(int i = 0; i < n; i++){
        if(!inserirHash(h, v[i])){ destruirHash(&h); return NULL; }
    }
    return h;
}

//preparação da hash: constrio e libera a tabela, repetindo até 20 ms
static long long mede_prep_hash(Produto **v, int n, int cap){
    int reps = 0;
    clock_t t0 = clock();
    do {
        Tab_Hash *h = constroi_hash(v, n, cap);
        if(!h) falha("constroi_hash");
        destruirHash(&h);
        reps++;
    } while(clock() - t0 < MIN_TICKS);
    return ticks_para_ns(clock() - t0) / reps;
}

//preparação do índice ordenado: reconstrucao completa, repetida até 20 ms 
static long long mede_prep_indice(IndiceId *ix, Estoque *e){
    int reps = 0;
    clock_t t0 = clock();
    do {
        if(!indiceReconstruir(ix, e)) falha("indiceReconstruir");
        reps++;
    } while(clock() - t0 < MIN_TICKS);
    return ticks_para_ns(clock() - t0) / reps;
}

//valor esperado de um lote
static long long valor_esperado(const int *q, int nq, const unsigned char *usado){
    long long s = 0;
    for(int i = 0; i < nq; i++) if(usado[q[i]]) s += q[i] + 1;
    return s;
}

 //primeiro experimento: comparação dos 4 métodos
static void experimento_buscas(FILE *csv){
    for(int ti = 0; ti < N_TAMANHOS; ti++){
      for(int d = 0; d < 2; d++){
        for(int rep = 0; rep < N_REPS; rep++){
            int n = TAMANHOS[ti];
            unsigned int semente = 1000u + 7919u * (unsigned int)rep + 31u * (unsigned int)n + 101u * (unsigned int)d;
            rng_semente(semente);

            int range = 50 * n;
            int *ids = malloc(n * sizeof(int));
            int *q = malloc(N_CONSULTAS * sizeof(int));
            unsigned char *usado = malloc(range + 16);
            if(!ids || !q || !usado) falha("memoria");
            int maxid;
            gera_ids(ids, n, d, usado, range, &maxid);
            gera_consultas(q, N_CONSULTAS, ids, n, usado, maxid);

            long long esperado = valor_esperado(q, N_CONSULTAS, usado);

            int cap = proximo_primo((int)ceil(n / 0.5));
            Estoque *e = criar_estoque_cap(cap);
            if(!e) falha("criar_estoque");
            for(int i = 0; i < n; i++)
                if(!inserirProdutoComId(e, ids[i], "Peca", "M", "Camiseta", 10.0f + (ids[i] % 90), 1 + ids[i] % 50))
                    falha("inserirProdutoComId");

            IndiceId ix; indiceInicializar(&ix);
            long long prep_indice = mede_prep_indice(&ix, e);

            Produto **v_lista = criarVetorEstoque(e);
            if(!v_lista) falha("criarVetorEstoque");
            long long prep_hash = mede_prep_hash(v_lista, n, cap);
            free(v_lista);

            Tab_Hash *h = estoque_hash(e); 
            EstatHash eh; estatisticasHash(h, &eh);
            if(eh.capacidade != cap) falha("a hash foi redimensionada durante a carga (capacidade mudou)");

            for(int m = 0; m < N_METODOS; m++){
                MetodoBusca met = m;

                roda_lote(met, e, h, &ix, q, N_CONSULTAS);
                long long tempo_lote = mede_lote(met, e, h, &ix, q, N_CONSULTAS, esperado);

                Metricas tot = {0, 0, 0};
                int achados = 0;
                for(int i = 0; i < N_CONSULTAS; i++){
                    Produto *r; Metricas mq = {0, 0, 0};
                    if(consultarProduto_exp(e, &ix, met, q[i], &r, &mq) == 1) achados++;
                    tot.comparacoes += mq.comparacoes;
                    tot.nos_visitados += mq.nos_visitados;
                }

                long long prep = 0;
                if(met == BUSCA_BINARIA || met == BUSCA_SALTO) prep = prep_indice;
                if(met == BUSCA_HASH) prep = prep_hash;

                fprintf(csv, "%d,%s,%d,%u,%s,%d,%.4f,%lld,%lld,%.2f,%ld,%.2f,%ld,%d,1\n",
                        n, nomeDist(d), rep + 1, semente, nomeMetodo(met), N_CONSULTAS,
                        met == BUSCA_HASH ? eh.fator_carga : 0.0,
                        prep, tempo_lote, (double)tempo_lote / N_CONSULTAS,
                        tot.comparacoes, (double)tot.comparacoes / N_CONSULTAS,
                        tot.nos_visitados, achados);
                if(achados != N_CONSULTAS / 2) falha("numero de encontrados diferente do esperado");
            }

            indiceLiberar(&ix);
            destruir_estoque(&e);
            free(ids); free(q); free(usado);
        }
      }
      printf("  [buscas] tamanho %d concluido\n", TAMANHOS[ti]);
    }
}

 //segundo experimento: efeito do fator de carga da has
static void experimento_carga(FILE *csv){
    for(int ti = 0; ti < N_TAMANHOS; ti++){
      for(int d = 0; d < 2; d++){
        for(int rep = 0; rep < N_REPS; rep++){
            int n = TAMANHOS[ti];
            unsigned int semente = 5000u + 7919u * (unsigned int)rep + 31u * (unsigned int)n + 101u * (unsigned int)d;
            rng_semente(semente);

            int range = 50 * n;
            int *ids = malloc(n * sizeof(int));
            int *q = malloc(N_CONSULTAS * sizeof(int));
            unsigned char *usado = malloc(range + 16);
            if(!ids || !q || !usado) falha("memoria");
            int maxid;
            gera_ids(ids, n, d, usado, range, &maxid);
            gera_consultas(q, N_CONSULTAS, ids, n, usado, maxid);
            long long esperado = valor_esperado(q, N_CONSULTAS, usado);

            Estoque *e = criar_estoque_cap(proximo_primo(2 * n));
            if(!e) falha("criar_estoque");
            for(int i = 0; i < n; i++)
                if(!inserirProdutoComId(e, ids[i], "Peca", "M", "Blusa", 20.0f, 1)) falha("inserir");
            Produto **v = criarVetorEstoque(e);
            if(!v) falha("vetor");

            for(int a = 0; a < 3; a++){
                int cap = proximo_primo((int)ceil(n / ALFAS[a]));
                Tab_Hash *h = constroi_hash(v, n, cap);
                if(!h) falha("constroi_hash");
                long long prep = mede_prep_hash(v, n, cap);

                EstatHash eh; estatisticasHash(h, &eh);
                if(eh.capacidade != cap) falha("a hash foi redimensionada durante a carga (capacidade mudou)");

                roda_lote(BUSCA_HASH, NULL, h, NULL, q, N_CONSULTAS);
                long long tempo_lote = mede_lote(BUSCA_HASH, NULL, h, NULL, q, N_CONSULTAS, esperado);

                // contagem de nós visitados, separando presentes e ausentes 
                long long nos_pres = 0, nos_aus = 0; int n_pres = 0, n_aus = 0;
                for(int i = 0; i < N_CONSULTAS; i++){
                    long nos;
                    Produto *r = buscarHashMedido(h, q[i], &nos);
                    if(r){ nos_pres += nos; n_pres++; } else { nos_aus += nos; n_aus++; }
                }
                if(n_pres != N_CONSULTAS / 2 || n_aus != N_CONSULTAS / 2) falha("hash: presentes/ausentes inesperados");

                fprintf(csv, "%d,%s,%d,%u,%.2f,%d,%.4f,%d,%d,%d,%lld,%lld,%.2f,%lld,%.3f,%.3f,%d\n",
                        n, nomeDist(d), rep + 1, semente, ALFAS[a], cap, eh.fator_carga,
                        eh.colisoes, eh.baldes_ocupados, eh.maior_cadeia,
                        prep, tempo_lote, (double)tempo_lote / N_CONSULTAS,
                        nos_pres + nos_aus, (double)nos_pres / n_pres, (double)nos_aus / n_aus,
                        N_CONSULTAS);
                destruirHash(&h);
            }
            free(v); destruir_estoque(&e);
            free(ids); free(q); free(usado);
        }
      }
      printf("  [carga]  tamanho %d concluido\n", TAMANHOS[ti]);
    }
}

static void grava_ambiente(const char *caminho){
    FILE *f = fopen(caminho, "w");
    if(!f) return;
    fprintf(f, "Versao do compilador (__VERSION__): %s\n", COMPILADOR_STR);
    fprintf(f, "Opcoes de compilacao: %s\n", CFLAGS_STR);
    fprintf(f, "Relogio: clock() de <time.h> = tempo de CPU do processo (nao tempo decorrido)\n");
    fprintf(f, "CLOCKS_PER_SEC = %ld (resolucao nominal do relogio)\n", (long)CLOCKS_PER_SEC);
    fprintf(f, "Unidade de tempo nos CSV: nanossegundos\n");
    fprintf(f, "Cada medicao repete a operacao ate somar >= 20 ms e reporta a media por repeticao\n");
    fprintf(f, "tempo_prep_ns: reconstrucao do indice ordenado (binaria/salto) ou construcao+liberacao da hash\n");
    fprintf(f, "Consultas por lote: %d (metade presentes, metade ausentes)\n", N_CONSULTAS);
    fprintf(f, "Repeticoes por configuracao: %d\n", N_REPS);
    fprintf(f, "Tamanhos: 500, 2000, 8000\n");
    fclose(f);
}

// ---------- TESTES DE CORRECAO DE MODULO DE BUSCAS ---------------------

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
        ret[k] = consultarProduto_exp(e, ix, (MetodoBusca)k, id, &res[k], NULL);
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
    verifica(consultarProduto_exp(e, &ix, BUSCA_BINARIA, 3, &r, NULL) == -1, "binaria deve acusar erro");
    verifica(consultarProduto_exp(e, &ix, BUSCA_SALTO,   3, &r, NULL) == -1, "salto deve acusar erro");
    verifica(consultarProduto_exp(e, &ix, BUSCA_SEQUENCIAL, 3, &r, NULL) == 1, "sequencial continua certa");
    verifica(consultarProduto_exp(e, &ix, BUSCA_HASH,       3, &r, NULL) == 1, "hash continua certa");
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
    consultarProduto_exp(e, &ix, BUSCA_HASH, 20, &achado, &m);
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
            int a = consultarProduto_exp(e, &ix, BUSCA_SEQUENCIAL, id, &rs, NULL);
            int b = consultarProduto_exp(e, &ix, BUSCA_BINARIA,    id, &rb, NULL);
            int c = consultarProduto_exp(e, &ix, BUSCA_SALTO,      id, &rj, NULL);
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
static int roda_testes(void){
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
    return falhas == 0 ? 0 : 1;
}

int main(int argc, char **argv){
    if(argc > 1 && strcmp(argv[1], "testes") == 0)
        return roda_testes();
    if(argc > 1 && strcmp(argv[1], "experimentos") != 0){
        printf("Uso: %s [testes | experimentos]\n", argv[0]);
        return 1;
    }

    printf("Experimentos de busca e hash\n");

    FILE *csv1 = fopen("resultados/busca_resultados.csv", "w");
    FILE *csv2 = fopen("resultados/carga_hash.csv", "w");
    if(!csv1 || !csv2){ fprintf(stderr, "Crie a pasta 'resultados' antes de executar.\n"); return 1; }

    fprintf(csv1, "tamanho,distribuicao,repeticao,semente,metodo,consultas,alpha_hash,"
                  "tempo_prep_ns,tempo_lote_ns,ns_por_consulta,comparacoes_total,"
                  "comparacoes_por_consulta,nos_visitados_total,encontrados,validado\n");
    fprintf(csv2, "tamanho,distribuicao,repeticao,semente,alpha_alvo,capacidade,alpha_real,"
                  "colisoes,baldes_ocupados,maior_cadeia,tempo_prep_ns,tempo_lote_ns,"
                  "ns_por_consulta,nos_visitados_total,nos_medio_presentes,nos_medio_ausentes,consultas\n");

    experimento_buscas(csv1);
    experimento_carga(csv2);

    fclose(csv1); fclose(csv2);
    grava_ambiente("resultados/ambiente.txt");
    printf("Pronto. Veja a pasta resultados/\n");
    return 0;
}

