// No Windows/MinGW isto faz o printf entender %lld (long long). Tem de vir ANTES de qualquer #include.
#ifndef __USE_MINGW_ANSI_STDIO
#define __USE_MINGW_ANSI_STDIO 1
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lojestoque.h"
#include <math.h>
#include <time.h>
#include <limits.h>

#define TAMANHO 10            
#define CATEGORIA 11

#define CAPACIDADE 100  // para a tabela hash

//===============================================================================================================

struct no_Hash {
    Produto *produto;  // guarda o endereço de um produto da lista estoque principal -> não duplica, referencia
    struct no_Hash *prox; // aponta para o próximo nó da lista de colisões
};

struct tabela_hash
{
    NoHash **baldes; // vetor de ponteiros para as listas de colisões
    int capacidade;  // número de baldes
    int quantidade;  // igual ao n_itens
    int colisoes;
};

struct produto
{
    int id;
    char nome_prod[20];
    char tamanho[3];
    char categoria[30];
    float preco;
    int qtd;
    struct produto *prox;
    struct produto *ant;
};

struct estoque
{
    Produto *head;
	Produto *tail;
	int n_itens;
    int prox_id;
    Tab_Hash *hash;
    long versao;   // sobe a cada cadastro/remoção; serve para invalidar o índice ordenado
};

//=============================================================================================================

Estoque *criar_estoque_cap(int cap){
    Estoque *e = malloc(sizeof(Estoque));
    if(!e) return NULL;

    e->head = NULL;
    e->tail = NULL;
    e->n_itens = 0;
    e->prox_id = 1;
    e->versao = 0;

    e->hash = inicializarHash(cap);

    if (!e->hash) { // se  não for possível criar a tabela hash, também libera o estoque
        free(e);
        return NULL;
    }

    return e;
}

Estoque *criar_estoque(void) {
    return criar_estoque_cap(CAPACIDADE);
}


void destruir_estoque(Estoque **e){
    if(!e ||!(*e)) return; 

    destruirHash(&(*e)->hash);

    Produto *rem = NULL;
    Produto *temp = (*e)->head;
    while(temp!= NULL){
        rem = temp;
        temp = temp->prox;
        free(rem);
    }

    (*e)->head = NULL;
    (*e)->tail = NULL;
    (*e)->n_itens = 0;

    free(*e);
    *e = NULL;
}

// Gerenciamento de produtos
int cadastrarProduto(Estoque *e){
    if(!e || !e->hash) return 0;

    // Criando novo nó
    Produto *novo = malloc(sizeof(Produto));
    if(!novo) return 0;
    
    novo->prox = NULL;
    novo->ant = NULL;

    // ----Início do cadastro-----

    // Determinando ID
    novo->id = e->prox_id;

    limpa_buffer();

    int leitura,valido;

    // --------------Definindo nome do produto
    printf("Nome do produto para cadastro: ");

    if(fgets(novo->nome_prod, sizeof(novo->nome_prod), stdin) == NULL){  // se o fgets não der certo
        free(novo);
        return 0;
    }

    // Verifica se o nome coube no vetor, se não coube, limpa oq sobrou no buffer
    if(strchr(novo->nome_prod, '\n') == NULL){
        limpa_buffer();
    }

    novo->nome_prod[strcspn(novo->nome_prod, "\n")] = '\0'; // removendo a quebra de linha


    // -------------------Definindo tamanho do produto
    do {
    printf("Tamanho (PP, P, M, G, GG, XG): ");

    leitura = scanf("%2s", novo->tamanho);

    if (leitura == EOF) {
        free(novo);
        return 0;
    }

    valido = (leitura == 1 && validar(novo->tamanho, TAMANHO));

    if (!valido) {
        printf("Tamanho invalido! Tente novamente.\n");
        limpa_buffer();
        continue;
    }

    limpa_buffer();

    } while (!valido);



    // -------------Definindo categoria de roupa
    do {
    printf("Categoria (Calca, Camiseta, Saia, Short, Blusa, Intimo): ");

    leitura = scanf("%8s", novo->categoria);

    if (leitura == EOF) {
        free(novo);
        return 0;
    }

    valido = (leitura == 1 && validar(novo->categoria, CATEGORIA));
    if (!valido) {
        printf("Categoria invalida! Tente novamente.\n");
        limpa_buffer();
        continue;
    }

    limpa_buffer();

    } while (!valido);

    // ------------Registrando preço
    do{
        printf("Preco: R$");
        leitura = scanf("%f", &novo->preco);

        if(leitura == EOF){  // caso a entrada termine inesperadamente
            free(novo);
            return 0;
        }

        if(leitura != 1){
            printf("Entrada invalida! Digite um numero.\n");
            limpa_buffer();
            continue;
        }

        if(novo->preco <= 0){
            printf("Preço invalido! Tente novamente.\n");
        }

    }while(leitura != 1 || novo->preco < 0);
    // --------------Definindo tamanho do lote
    do{
        printf("Quantidade em estoque: ");

        leitura = scanf("%d", &novo->qtd);

        if(leitura == EOF){  // caso a entrada termine inesperadamente
            free(novo);
            return 0;
        }

        if(leitura != 1){
            printf("Entrada invalida! Digite um numero inteiro.\n");
            limpa_buffer();
            continue;
        }

        if(novo->qtd < 0){
            printf("Quantidade invalida! Tente novamente.\n");
        }

    }while(leitura != 1 || novo->qtd < 0);

    // Passando o novo produto para a hash
    if (!inserirHash(e->hash, novo)) {
        free(novo);
        return 0;
    }

    // Inserindo na lista
     if(e->head == NULL){ // Caso seja a primeira inserção
        e->head = novo;
        e->tail = novo;
    } else{
        novo->ant = e->tail;
        e->tail->prox = novo;
        e->tail = novo;
    }

    e->n_itens++;  // Lote adicionado com sucesso
    e->prox_id++;
    e->versao++;   // índice ordenado deixa de valer

    return 1;
}

int removerProduto(Estoque *e, int id){
    if(!e || id < 1) return 0;

    Produto *removivel = buscarHash(e->hash, id);
    if (removivel == NULL) return 0;

    if(!removerHash(e->hash, id)) return 0; //caso não dê certo de remover o nó na hash

    //como ele já foi localizado pela hash, não precisa percorrer!

    if (removivel->ant != NULL) { // se ele não for o primeiro da lista
        removivel->ant->prox = removivel->prox;  // pulando o elemento removivel
    } else {
        e->head = removivel->prox;  // caso seja o primeiro
    }

    if (removivel->prox != NULL) {  //se ele não for o único da lista
        removivel->prox->ant = removivel->ant;  // pulando o elemento removivel
    } else {
        e->tail = removivel->ant; //caso seja o ultimo
    }

    free(removivel);

    e->n_itens--;
    e->versao++;   // índice ordenado deixa de valer
    return 1;
}

int alterarProduto(Estoque *e, int id){
    if(!e || id < 1) return 0;

    Produto *alt = buscarHash(e->hash, id);
    if (alt == NULL) return 0;

    printf("\nDeseja alterar qual informacao?\n(0) Nome do cadastro do produto\n(1) Tamanho\n(2) Categoria\n(3) Preco\n(4) Quantidade\nDigite o numero correspondente: ");
    int op = -1, leitura, valido;   // [Roger] op começa em -1: se a leitura falhar, não fica lixo de memória

    do{
        leitura = scanf("%d",&op);
        if (leitura == EOF) return 0; //caso de algum erro na leitura da operação
        if (leitura != 1){   // era "== -1" (igual ao EOF, já tratado acima): letras no menu caíam no switch com op lixo
            op = -1;
            printf("Opcao invalida! Tente novamente.\n");
            limpa_buffer();
            continue;
        }

        switch(op){
            case 0: // Nome do cadastro do produto
                limpa_buffer();
                printf("Nome do produto para cadastro: ");

                if(fgets(alt->nome_prod, sizeof(alt->nome_prod), stdin) == NULL){  // se o fgets não der certo
                    return 0;
                }

                // Verifica se o nome coube no vetor, se não coube, limpa oq sobrou no buffer
                if(strchr(alt->nome_prod, '\n') == NULL){
                    limpa_buffer();
                }

                alt->nome_prod[strcspn(alt->nome_prod, "\n")] = '\0'; // removendo a quebra de linha

                break;

            case 1: // Tamanho
                do {
                    printf("Tamanho (PP, P, M, G, GG, XG): ");

                    leitura = scanf("%2s", alt->tamanho);

                    if (leitura == EOF) return 0;

                    valido = (leitura == 1 && validar(alt->tamanho, TAMANHO));

                    if (!valido) {
                        printf("Tamanho invalido! Tente novamente.\n");
                        limpa_buffer();
                        continue;
                    }

                    limpa_buffer();

                } while (!valido);

                break;

            case 2: // Categoria
                do{
                    printf("Categoria (Calca, Camiseta, Saia, Short, Blusa, Intimo): ");
                    leitura = scanf("%8s", alt->categoria);

                    if (leitura == EOF) return 0;

                    valido = (leitura == 1 && validar(alt->categoria, CATEGORIA));

                    if (!valido) {
                        printf("Categoria invalida! Tente novamente.\n");
                        limpa_buffer();
                        continue;
                    }

                    limpa_buffer();

                } while (!valido);

                break;

            case 3: // Preço
                do {
                    printf("Preco: R$");
                    leitura = scanf("%f", &alt->preco);

                    if (leitura != 1) {
                        printf("Entrada invalida!\n");
                        limpa_buffer();
                        continue;
                    }

                    if (alt->preco <= 0) {
                        printf("Preco invalido!\n");
                    }

                } while (leitura != 1 || alt->preco < 0);

                break;

            case 4: // Quantidade
                do {
                    printf("Quantidade: ");
                    leitura = scanf("%d", &alt->qtd);

                    if (leitura != 1) {
                        printf("Entrada invalida!\n");
                        limpa_buffer();
                        continue;
                    }

                    if (alt->qtd < 0) {
                        printf("Quantidade invalida!\n");
                    }

                } while (leitura != 1 || alt->qtd < 0);

                break;

            default:
                printf("Opcao Invalida, tente novamente!\nDigite o numero correspondente: ");
        }
    }while((op < 0) || (op > 4));

    return 1;
}

// Auxiliar do cadastro

int validar(char *t, int op){
    switch(op){
        case TAMANHO:{ //tamanho
            char tamanhos[6][3] = {"PP", "P", "M", "G", "GG", "XG"};
            for (int i = 0; i < 6; i++) {
                if (strcmp(t, tamanhos[i]) == 0) {
                    return 1;
                }
            }
            break;
        }

        case CATEGORIA:{
            char categorias[6][9] = {"Calca", "Camiseta", "Saia", "Short", "Blusa", "Intimo"};
            for (int i = 0; i < 6; i++) {
                if (strcmp(t, categorias[i]) == 0) {
                    return 1;
                }
            }
            break;
        }
    }
    
    return 0;
}

void limpa_buffer(){
    int c;
    while ((c = getchar()) != '\n' && c != EOF); 
}


//========================================Implementações Hash======================================

Tab_Hash *inicializarHash(int cap){
    if(cap < 1) return NULL;  // capacidade inválida
    
    Tab_Hash *h = malloc(sizeof(Tab_Hash));
    if(!h) return NULL;

    h->baldes = calloc(cap, sizeof(NoHash *));

    if(!h->baldes){  // caso a alocação dos baldes dê errado, destruir tudo
        free(h);
        return NULL;
    }

    h->capacidade = cap;
    h->quantidade = 0;
    h->colisoes = 0;

    return h;
}

int inserirHash(Tab_Hash *h, Produto *p){
    if(!h || !p || p->id < 1 || h->capacidade < 1) return 0; // também verifica se o ID é válido

    double fator_carga = (double)(h->quantidade + 1) / h->capacidade; // cálculo do fator de carga

    if(fator_carga > 0.75){ 
        if (!redimensionarHash(h)) return 0; //se o redimensionar falhar, retorna 0
    }

    // Calculando a posição
    int pos = p->id % h->capacidade;  //h[id] = id mod capacidade

    NoHash *atual = h->baldes[pos]; // é como se usasse o head

    while(atual != NULL) {
        if(atual->produto->id == p->id) return 0; // verificando se já existe um elemento cadastrado no hash com esse ID

        atual = atual->prox;
    }

    // depois dessa verificação, podemos adicionar o nó a tabela

    NoHash *novo = malloc(sizeof(NoHash));
    if(!novo) return 0;

    if (h->baldes[pos] != NULL) {
        h->colisoes++;  //contabilizando colisões
    }

    novo->produto = p; // nó aponta para o produto p

    // inserindo no início da lista do balde
    novo->prox = h->baldes[pos];
    h->baldes[pos] = novo;

    h->quantidade++;

    return 1;
}

Produto *buscarHash(Tab_Hash *h, int id){
    if(!h || id < 1 || h->capacidade < 1) return NULL; // também verifica se o ID é válido

    // Calculando a posição
    int pos = id % h->capacidade;  //h[id] = id mod capacidade

    NoHash *tmp = h->baldes[pos]; // nó temporário para percorrer a lista

    while(tmp != NULL){
        if(tmp->produto->id == id) return tmp->produto;

        tmp = tmp->prox;
    }

    return NULL;
}

int removerHash(Tab_Hash *h, int id){
    if(!h || id < 1 || h->capacidade < 1) return 0; // também verifica se o ID é válido

    // Calculando a posição
    int pos = id % h->capacidade;  //h[id] = id mod capacidade

    NoHash *tmp = h->baldes[pos]; // percorre a lista até encontrar o produto a ser removido
    NoHash *anterior = NULL; // guarda a posiçao do produto anterior

    while(tmp != NULL && tmp->produto->id != id){ // para quando tmp == NULL e/ou o ID é encontrado
        anterior = tmp;
        tmp = tmp->prox;
    }

    if(tmp == NULL) return 0;

    if(anterior == NULL){ //caso o elemento a ser removido seja o primeiro
         h->baldes[pos] = tmp->prox;
    } else{
        anterior->prox = tmp->prox; // pula o elemento atual
    }

    free(tmp);
    h->quantidade--;

    return 1;
}

int redimensionarHash(Tab_Hash *h){
    if(!h) return 0;

    int novacap = h->capacidade * 2;

    NoHash **novosBaldes = calloc(novacap, sizeof(NoHash *));
    if(!novosBaldes) return 0;

    // agora é preciso recalcular as posiçoes de cada produto para os novos baldes

    for(int i = 0; i < h->capacidade; i++){
        NoHash *tmp = h->baldes[i];  // vai percorrer a estrutura antiga

        while(tmp != NULL){
            NoHash *prox = tmp->prox;
            int pos = tmp->produto->id % novacap;

            // conectando os nós
            tmp->prox = novosBaldes[pos]; // o nó antigo ta apontando pro primeiro nó do novo balde em pos
            novosBaldes[pos] = tmp; // agora a primeira posiçao do novo balde é o próprio nó antigo

            tmp = prox; // passa pro proximo nó
        }
    }

    free(h->baldes); // libera o antigo vetor de baldes, agora que o novo foi atualizado

    h->baldes = novosBaldes;
    h->capacidade = novacap;

    return 1;
}


void destruirHash(Tab_Hash **h){
    if (!h || !*h) return;

    for (int i = 0; i < (*h)->capacidade; i++) {
        NoHash *tmp = (*h)->baldes[i];

        while (tmp != NULL) {
            NoHash *proximo = tmp->prox;

            free(tmp);

            tmp = proximo;
        }
    }

    free((*h)->baldes);
    free(*h);

    *h = NULL;
}



//===================================== Ordenação por preço e ID =========================================

Produto **criarVetorEstoque(Estoque *e)
{
    if(!e || e->n_itens == 0) return NULL;

    Produto **v = malloc(e->n_itens * sizeof(Produto *));

    if (v == NULL)
        return NULL;

    Produto *atual = e->head;

    for (int i = 0; i < e->n_itens; i++)
    {
        v[i] = atual;
        atual = atual->prox;
    }

    return v;
}



// Critério da ordenação (ORD_PRECO ou ORD_ID, definidos em Lojestoque.h).
static int vemAntes(const Produto *a, const Produto *b, int criterio, Metricas *m){
    if(m != NULL) m->comparacoes++;

    if (criterio == ORD_PRECO && a->preco != b->preco) return a->preco < b->preco;
    return a->id < b->id;
}



static int criterioValido(int criterio){
    if (criterio == ORD_PRECO || criterio == ORD_ID) return 1;
    fprintf(stderr, "Erro: criterio de ordenacao invalido (use ORD_PRECO ou ORD_ID).\n");
    return 0;
}


void insertionSortPor(Produto **vetor, int n, int criterio, Metricas *met){
    if (vetor == NULL || n < 2 || !criterioValido(criterio)) return;

    for (int i = 1; i < n; i++)
    {
        Produto *chave = vetor[i];
        if (met != NULL) met->movimentacoes++;

        int j = i - 1;
        // desloca para a direita quem vem DEPOIS da chave
        while(j >= 0 && vemAntes(chave, vetor[j], criterio, met)){
            vetor[j+1] = vetor[j];
            if (met != NULL) met->movimentacoes++;
            j--;
        }
        vetor[j+1] = chave;
        if (met != NULL) met->movimentacoes++;
    }
}


static void merge(Produto **v, Produto **aux, int l, int m, int r, int criterio, Metricas *met){
    int i = l, j = m + 1, k = l;

    while (i <= m && j <= r){
        if (vemAntes(v[j], v[i], criterio, met)) aux[k++] = v[j++];
        else aux[k++] = v[i++];

        if (met != NULL) met->movimentacoes++;
    }

    while (i <= m){
        aux[k++] = v[i++];
        if (met != NULL) met->movimentacoes++;
    } 

    while (j <= r) {
        aux[k++] = v[j++];
        if (met != NULL) met->movimentacoes++;
    } 

    for (k = l; k <= r; k++){
        v[k] = aux[k];
        if (met != NULL) met->movimentacoes++;
    } 
}

static void merge_sort(Produto **v, Produto **aux, int l, int r, int criterio, Metricas *met){
    if (l >= r) return;
    int m = l + (r - l) / 2;
    merge_sort(v, aux, l, m, criterio, met);
    merge_sort(v, aux, m + 1, r, criterio, met);
    merge(v, aux, l, m, r, criterio, met);
}

void mergeSortPor(Produto **vetor, int n, int criterio, Metricas *met){
    if (vetor == NULL || n < 2 || !criterioValido(criterio)) return;

    Produto **aux = malloc(n * sizeof(Produto *));
    if (aux == NULL){
        fprintf(stderr, "Erro: falha de alocacao no mergeSort.\n");
        return;
    }

    merge_sort(vetor, aux, 0, n - 1, criterio, met);
    free(aux);
}



static void siftDown(Produto **v, int i, int tam, int criterio, Metricas *met){
    while (1){
        int maior = i;
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;

        if (esq < tam && vemAntes(v[maior], v[esq], criterio, met)) maior = esq;
        if (dir < tam && vemAntes(v[maior], v[dir], criterio, met)) maior = dir;

        if (maior == i) return;

        Produto *tmp = v[i];
        v[i] = v[maior];
        v[maior] = tmp;
        if (met != NULL) met->movimentacoes += 3;

        i = maior;
    }
}

void heapSortPor(Produto **vetor, int n, int criterio, Metricas *met){
    if (vetor == NULL || n < 2 || !criterioValido(criterio)) return;

    for (int i = n / 2 - 1; i >= 0; i--)
        siftDown(vetor, i, n, criterio, met);

    for (int fim = n - 1; fim > 0; fim--){
        Produto *tmp = vetor[0];
        vetor[0] = vetor[fim];
        vetor[fim] = tmp;
        if (met != NULL) met->movimentacoes += 3;

        siftDown(vetor, 0, fim, criterio, met);
    }
}



// Versões de 2 argumentos (como eram antes): ordenam por PREÇO, com desempate pelo id.
void insertionSort(Produto **vetor, int n){ insertionSortPor(vetor, n, ORD_PRECO, NULL); }
void mergeSort(Produto **vetor, int n){ mergeSortPor(vetor, n, ORD_PRECO, NULL); }
void heapSort(Produto **vetor, int n){ heapSortPor(vetor, n, ORD_PRECO, NULL); }

// ========= FUNCAO PARA GERAR RELATORIOS ===============================================


int gerarRelatorio(Estoque *e, int metodo, const char *arquivoCSV){
    if (e == NULL) return 0;
    if (metodo < ORD_INSERTION || metodo > ORD_HEAP) return 0;   

    if (e->n_itens == 0){
        printf("Estoque vazio: nada para relatar.\n");
        return 1;                                    
    }

    Produto **v = criarVetorEstoque(e);
    if (v == NULL){
        fprintf(stderr, "Erro: falha de alocacao no relatorio.\n");
        return 0;
    }

    switch (metodo){
        case ORD_INSERTION: insertionSort(v, e->n_itens); break;
        case ORD_MERGE:     mergeSort(v, e->n_itens);     break;
        case ORD_HEAP:      heapSort(v, e->n_itens);      break;
    }

    // ---- Saída na tela ----
    printf("\n%-5s %-20s %-10s %-8s %10s %6s\n",
           "ID", "Nome", "Categoria", "Tamanho", "Preco", "Qtd");
    for (int i = 0; i < e->n_itens; i++){
        printf("%-5d %-20s %-10s %-8s %10.2f %6d\n",
               v[i]->id, v[i]->nome_prod, v[i]->categoria,
               v[i]->tamanho, v[i]->preco, v[i]->qtd);
    }

    // ---- Exportação opcional ----
    if (arquivoCSV != NULL){
        FILE *f = fopen(arquivoCSV, "w");
        if (f == NULL){
            printf("Erro ao abrir o arquivo %s.\n", arquivoCSV);
            free(v);
            return 0;
        }

        fprintf(f, "id,nome,categoria,tamanho,preco,qtd\n");
        for (int i = 0; i < e->n_itens; i++){
            fprintf(f, "%d,\"%s\",%s,%s,%.2f,%d\n",
                    v[i]->id, v[i]->nome_prod, v[i]->categoria,
                    v[i]->tamanho, v[i]->preco, v[i]->qtd);
        }
        fclose(f);
    }

    free(v);          
    return 1;
}


//===================================== Pontes para o módulo de buscas ==========================
// Como "struct produto" e "struct estoque" são opacas (só existem neste .c), os outros módulos
// precisam de funções-ponte para ler os campos. Tudo abaixo é SÓ LEITURA ou inserção controlada.

int   estoque_n_itens(const Estoque *e){ return e ? e->n_itens : 0; }
long  estoque_versao(const Estoque *e){ return e ? e->versao : -1; }
Tab_Hash *estoque_hash(const Estoque *e){ return e ? e->hash : NULL; }
Produto *estoque_primeiro(const Estoque *e){ return e ? e->head : NULL; }

int   produto_id(const Produto *p){ return p ? p->id : -1; }
Produto *produto_proximo(const Produto *p){ return p ? p->prox : NULL; }
const char *produto_nome(const Produto *p){ return p ? p->nome_prod : ""; }
const char *produto_tamanho(const Produto *p){ return p ? p->tamanho : ""; }
const char *produto_categoria(const Produto *p){ return p ? p->categoria : ""; }
float produto_preco(const Produto *p){ return p ? p->preco : 0.0f; }
int   produto_qtd(const Produto *p){ return p ? p->qtd : 0; }



// Cadastro SEM scanf, com ID escolhido por quem chama (usado por testes, experimentos e carga de CSV).
// Retorna 1 em sucesso; 0 se dados inválidos, ID repetido ou falta de memória.
int inserirProdutoComId(Estoque *e, int id, const char *nome, const char *tam,
                        const char *cat, float preco, int qtd){
    if(!e || !e->hash || id < 1 || !nome || !tam || !cat || preco < 0 || qtd < 0) return 0;

    char tam_tmp[3], cat_tmp[30];
    strncpy(tam_tmp, tam, sizeof(tam_tmp) - 1); tam_tmp[sizeof(tam_tmp) - 1] = '\0';
    strncpy(cat_tmp, cat, sizeof(cat_tmp) - 1); cat_tmp[sizeof(cat_tmp) - 1] = '\0';
    if(!validar(tam_tmp, TAMANHO) || !validar(cat_tmp, CATEGORIA)) return 0;

    Produto *novo = malloc(sizeof(Produto));
    if(!novo) return 0;

    novo->id = id;
    strncpy(novo->nome_prod, nome, sizeof(novo->nome_prod) - 1);
    novo->nome_prod[sizeof(novo->nome_prod) - 1] = '\0';
    strcpy(novo->tamanho, tam_tmp);
    strcpy(novo->categoria, cat_tmp);
    novo->preco = preco;
    novo->qtd = qtd;
    novo->prox = NULL;
    novo->ant = NULL;

    // A hash também rejeita ID duplicado (devolve 0)
    if(!inserirHash(e->hash, novo)){
        free(novo);
        return 0;
    }

    if(e->head == NULL){
        e->head = novo;
        e->tail = novo;
    } else {
        novo->ant = e->tail;
        e->tail->prox = novo;
        e->tail = novo;
    }

    e->n_itens++;
    if(id >= e->prox_id) e->prox_id = id + 1;
    e->versao++;
    return 1;
}



//================================= BUSCAS =====================================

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
Produto *buscaSequencialLista(const Estoque *e, int id){
    for(Produto *p = estoque_primeiro(e); p != NULL; p = produto_proximo(p)){
        if(produto_id(p) == id) return p;
    }
    return NULL;
}

Produto *buscaSequencial(Produto **v, int n, int id){
    if(!v) return NULL;
    for(int i = 0; i < n; i++){
        if(produto_id(v[i]) == id) return v[i];
    }
    return NULL;
}



 //busca binária
Produto *buscaBinaria(Produto **v, int n, int id){
    if(!v || n <= 0) return NULL;

    int lo = 0, hi = n - 1;
    while(lo <= hi){
        int meio = lo + (hi - lo) / 2;  //evita overflow de lo+hi
        int idm = produto_id(v[meio]); 
        if(idm == id) return v[meio];
        if(idm < id)  lo = meio + 1;
        else          hi = meio - 1;
    }
    return NULL;
}



 //busca por salto 
Produto *buscaPorSalto(Produto **v, int n, int id){
    if(!v || n <= 0) return NULL;

    int salto = (int)sqrt((double)n);
    if(salto < 1) salto = 1;

    int ini = 0;              //início do bloco candidato
    int fim = salto;          //fim do bloco
    if(fim > n) fim = n;

    //na primeira fase vai olhar o último do bloco
    while(1){
        if(produto_id(v[fim - 1]) >= id) break;   //se existir chave esta nesse bloco
        if(fim == n) return NULL;                 //passou do ultimo se torna ausente
        ini = fim;
        fim += salto;
        if(fim > n) fim = n;
    }

    //na fase 2 e feita uma busca linear dentro do bloco
    for(int i = ini; i < fim; i++){
        int idi = produto_id(v[i]);
        if(idi == id) return v[i];
        if(idi > id)  return NULL;
    }
    return NULL;
}

// Em casos de consulta por busca binária ou por salto, é preciso ordenar o vetor em ordem crescente primeiro, então, criamos uma função auxiliar para isso
static int indicePrepararBusca(IndiceId *ix, Estoque *e) {
    if (!ix || !e) return 0;

    // Reconstrói o índice se estiver desatualizado
    if (!indiceEstaValido(ix, e)) {
        if (!indiceReconstruir(ix, e)) {
            return 0;
        }
    }

    // Verifica se os IDs estão ordenados
    int ordenado = 1;

    for (int i = 1; i < ix->n; i++) {
        if (produto_id(ix->vet[i - 1]) >= produto_id(ix->vet[i])) {
            ordenado = 0;
            break;
        }
    }

    // Ordena somente se necessário
    if (!ordenado) {
        mergeSortPor(ix->vet, ix->n, ORD_ID, NULL);

        // Confere se a ordenação foi concluída
        for (int i = 1; i < ix->n; i++) {
            if (produto_id(ix->vet[i - 1]) >= produto_id(ix->vet[i])) {
                return 0;
            }
        }
    }

    return 1;
}

 //funcao unificada
int consultarProduto(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out){
    if(out) *out = NULL;
    if(!e || !out) return -1;

    Produto *r = NULL;

    switch(met){
        case BUSCA_SEQUENCIAL:
            r = buscaSequencialLista(e, id);
            break;

        case BUSCA_HASH:
            r = buscarHash(e->hash,id);
            break;

        case BUSCA_BINARIA: //utiliza o mesmo código que o BUSCA_SALTO
        case BUSCA_SALTO:
            if(!ix) return -1;
            // Prepara o índice somente para esses métodos
            if (!indicePrepararBusca(ix, e)) {
                return -1;
            }

            if (met == BUSCA_BINARIA) {
                r = buscaBinaria(ix->vet, ix->n, id);
            }
            else {
                r = buscaPorSalto(ix->vet, ix->n, id);
            }
            break;
            
        default:
            return -1;
    }

    *out = r;
    return r ? 1 : 0;
}

//================== BUSCAS E ORDENAÇÕES VERSÃO EXPERIMENTO ==================

// Igual a buscarHash, mas conta quantos nós da lista do balde foram visitados (para as métricas)
Produto *buscarHashMedido(Tab_Hash *h, int id, long *nos_visitados){
    if(nos_visitados) *nos_visitados = 0;
    if(!h || id < 1 || h->capacidade < 1) return NULL;

    NoHash *tmp = h->baldes[id % h->capacidade];
    while(tmp != NULL){
        if(nos_visitados) (*nos_visitados)++;
        if(tmp->produto->id == id) return tmp->produto;
        tmp = tmp->prox;
    }
    return NULL;
}

// Estatísticas da hash: fator de carga real, colisões, maior cadeia
// Definição de colisão adotada: uma inserção que cai num balde JÁ ocupado.
// Logo, colisões = N - (nº de baldes ocupados).
int estatisticasHash(const Tab_Hash *h, EstatHash *s){
    if(!h || !s) return 0;

    s->capacidade = h->capacidade;
    s->quantidade = h->quantidade;
    s->baldes_ocupados = 0;
    s->maior_cadeia = 0;

    for(int i = 0; i < h->capacidade; i++){
        int len = 0;
        for(NoHash *t = h->baldes[i]; t != NULL; t = t->prox) len++;
        if(len > 0) s->baldes_ocupados++;
        if(len > s->maior_cadeia) s->maior_cadeia = len;
    }

    s->fator_carga = (double)h->quantidade / (double)h->capacidade;
    s->colisoes = h->quantidade - s->baldes_ocupados;   // "estrutural": calculada olhando a tabela AGORA
    s->colisoes_contador = h->colisoes;                  // contador da Vitória: histórico acumulado de inserções
    return 1;
}

//buscas

//pequeno helper que soma n comparações nas métricas se for necessario
static void conta(Metricas *m, long n){
    if(m) m->comparacoes += n;
}

Produto *buscaSequencialLista_exp(const Estoque *e, int id, Metricas *m){
    for(Produto *p = estoque_primeiro(e); p != NULL; p = produto_proximo(p)){
        conta(m, 1);
        if(produto_id(p) == id) return p;
    }
    return NULL;
}

Produto *buscaSequencial_exp(Produto **v, int n, int id, Metricas *m){
    if(!v) return NULL;
    for(int i = 0; i < n; i++){
        conta(m, 1);
        if(produto_id(v[i]) == id) return v[i];
    }
    return NULL;
}



 //busca binária
Produto *buscaBinaria_exp(Produto **v, int n, int id, Metricas *m){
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
Produto *buscaPorSalto_exp(Produto **v, int n, int id, Metricas *m){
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
Produto *buscaHashEstoque_exp(const Estoque *e, int id, Metricas *m){
    long nos = 0;
    Produto *p = buscarHashMedido(estoque_hash(e), id, &nos);
    if(m){
        m->nos_visitados += nos;
        m->comparacoes   += nos;   //cada nóo visitado e igual a um confronto de id
    }
    return p;
}

 //funcao unificada
int consultarProduto_exp(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out, Metricas *m){
    if(out) *out = NULL;
    if(!e || !out) return -1;

    Produto *r = NULL;

    switch(met){
        case BUSCA_SEQUENCIAL:
            r = buscaSequencialLista_exp(e, id, m);
            break;

        case BUSCA_HASH:
            r = buscaHashEstoque_exp(e, id, m);
            break;

        case BUSCA_BINARIA:
        case BUSCA_SALTO:
            if(!ix) return -1;
            if(!indiceEstaValido(ix, e)){
                if(!indiceReconstruir(ix, e)) return -1;
                if(m) m->reconstruiu = 1;
            }
            r = (met == BUSCA_BINARIA) ? buscaBinaria_exp(ix->vet, ix->n, id, m)
                                       : buscaPorSalto_exp(ix->vet, ix->n, id, m);
            break;

        default:
            return -1;
    }

    *out = r;
    return r ? 1 : 0;
}

//=============================== LEITURA CSV ===============================

int carregarCSV(Estoque *e, const char *arquivo){
    if (!e ||!arquivo) return -1;

    FILE *arq = fopen(arquivo, "r");
    if(!arq){
        printf("Erro ao abrir o arquivo CSV.\n");
        return -1;
    }

    char linha[512];
    int carregados = 0;

    //pulando o cabeçalho + verificando se é possível realizar leitura
    if(fgets(linha, sizeof(linha), arq) == NULL){
        fclose(arq);
        return 0;
    }

    while(fgets(linha, sizeof(linha), arq) != NULL){

        // separando os campos da linha
        char *id_txt = strtok(linha, ",\r\n");
        char *nome = strtok(NULL, ",\r\n");
        char *tam = strtok(NULL, ",\r\n");
        char *cat = strtok(NULL, ",\r\n");
        char *preco_txt = strtok(NULL, ",\r\n");
        char *qtd_txt = strtok(NULL, ",\r\n");

        if (!id_txt || !nome || !tam || !cat || !preco_txt || !qtd_txt) {
            printf("Linha invalida no CSV. Ignorando.\n");
            continue;
        }

        // convertendo os campos numéricos
        char *fim_id, *fim_preco, *fim_qtd; //apontam para o fim da sequêcia numérica

        long id_temp = strtol(id_txt, &fim_id, 10);
        long qtd_temp = strtol(qtd_txt, &fim_qtd, 10);
        float preco = strtof(preco_txt, &fim_preco);

        if (*fim_id != '\0' || *fim_qtd != '\0' ||
            *fim_preco != '\0' ||
            id_temp < 1 || id_temp > INT_MAX ||
            qtd_temp < 0 || qtd_temp > INT_MAX ||
            preco < 0) {
            printf("Dados invalidos no CSV.\n");
            continue;
        }

        // saindo de long int para int
        int id = (int)id_temp;
        int qtd = (int)qtd_temp;

        // Insere o produto nas estruturas do estoque
        if (inserirProdutoComId(e, id, nome, tam, cat, preco, qtd)) {
            carregados++;
        } else {
            printf("Nao foi possivel inserir o produto ID %d.\n", id);
        }
    }

    fclose(arq);

    return carregados; //numero de itens carregados com sucesso
}

// ========================= exportação da base em CSV =======================

static int nome_cabe_no_csv(const char *nome){
    return nome[0] != '\0' && strchr(nome, ',') == NULL;
}

int exportarCSV(const Estoque *e, const char *arquivo){
    if(!e || !arquivo) return -1;

    // confere tudo ANTES de abrir o arquivo, para não deixar um arquivo pela metade
    for(const Produto *p = e->head; p != NULL; p = p->prox){
        if(!nome_cabe_no_csv(p->nome_prod)){
            printf("Exportacao cancelada: o nome do produto de ID %d esta vazio ou contem virgula.\n", p->id);
            return -1;
        }
    }

    FILE *f = fopen(arquivo, "w");
    if(!f){
        printf("Erro ao criar o arquivo CSV.\n");
        return -1;
    }

    fprintf(f, "id,nome,tamanho,categoria,preco,qtd\n");

    int gravados = 0;
    for(const Produto *p = e->head; p != NULL; p = p->prox){
        fprintf(f, "%d,%s,%s,%s,%.2f,%d\n",
                p->id, p->nome_prod, p->tamanho, p->categoria, p->preco, p->qtd);
        gravados++;
    }

    int erro_escrita = ferror(f);        // ex.: disco cheio
    if(fclose(f) != 0 || erro_escrita){
        printf("Erro ao gravar o arquivo CSV.\n");
        return -1;
    }
    return gravados;
}

//=====================================================================================================
//                              EXPERIMENTOS E TESTES (executados pelo sistema)
//=====================================================================================================
// Tudo daqui para baixo e 'static' (invisivel fora deste arquivo), EXCETO as 2 funcoes publicas
// declaradas em Lojestoque.h:
//      int executarExperimentos(void);   busca + hash + ordenacao -> grava resultados/*.csv
//                                        devolve 1 se rodou, 0 se nao conseguiu criar os CSV
//      int executarTestes(void);         testes de correcao; devolve 0 se tudo passou, 1 se algo falhou
// Pre-requisito dos experimentos: a pasta "resultados" ja existe ao lado do executavel.
// Os experimentos criam o PROPRIO estoque: nao mexem no estoque que o usuario esta usando no menu.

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

// Gerador pseudoaleatorio PROPRIO (xorshift32). Nao usa srand()/rand(): assim os experimentos nao
// alteram a sequencia de rand() do resto do sistema e dao os mesmos numeros em qualquer computador.
// gerador pseudoaleatorio proprio (xorshift32): mesma sequencia em qualquer sistema
static unsigned int ord_estado = 1;
static unsigned int ord_u32(void){
    unsigned int x = ord_estado;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    ord_estado = x;
    return x;
}
static void ord_semente(unsigned int s){
    ord_estado = s * 2654435761u + 12345u;
    if(ord_estado == 0) ord_estado = 1;
    for(int i = 0; i < 8; i++) ord_u32();
}
static int ord_int(int n){ return (int)(ord_u32() % (unsigned int)n); }
static void rng_semente(unsigned int s){ ord_semente(s); }
static int rng_int(int n){ return ord_int(n); }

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
            case BUSCA_SEQUENCIAL: p = buscaSequencialLista(e, q[i]); break;
            case BUSCA_BINARIA:    p = buscaBinaria(ix->vet, ix->n, q[i]); break;
            case BUSCA_SALTO:      p = buscaPorSalto(ix->vet, ix->n, q[i]); break;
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

                Metricas tot = {0};
                int achados = 0;
                for(int i = 0; i < N_CONSULTAS; i++){
                    Produto *r; Metricas mq = {0};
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

// ===================== EXPERIMENTO DE ORDENACAO =====================
// Mede insertion, merge e heap nos DOIS criterios (preco e id).
// - Tempo: as funcoes REAIS, com Metricas = NULL (sem contagem), em k copias dentro do cronometro.
// - Comparacoes e movimentacoes: uma passada separada (fora do cronometro) com Metricas.
// - Toda saida e comparada com a do qsort (usado so como referencia de validacao).

#define N_ALG 3
#define ALG_INSERTION 0
#define ALG_MERGE     1
#define ALG_HEAP      2
static const char *NOME_ALG[N_ALG] = {"insertion", "merge", "heap"};
static const char *NOME_CRIT[2]    = {"preco", "id"};

#define ENT_ALEATORIA 0
#define ENT_ORDENADA  1
#define ENT_INVERSA   2
#define ENT_IGUAIS    3
static const char *NOME_ENT[4] = {"aleatoria", "ordenada", "inversa", "muitos_iguais"};

// por id nao existe "muitos iguais": os ids sao unicos
static int n_entradas(int criterio){ return criterio == ORD_PRECO ? 4 : 3; }

#define LIMITE_MEM (64u * 1024u * 1024u)   // teto de memoria das copias de uma medicao


static void ordena_real(int alg, Produto **v, int n, int criterio, Metricas *m){
    switch(alg){
        case ALG_INSERTION: insertionSortPor(v, n, criterio, m); break;
        case ALG_MERGE:     mergeSortPor(v, n, criterio, m);     break;
        default:            heapSortPor(v, n, criterio, m);      break;
    }
}

// referencias para o qsort
static int cmp_ref_preco(const void *pa, const void *pb){
    const Produto *a = *(Produto * const *)pa, *b = *(Produto * const *)pb;
    if(produto_preco(a) < produto_preco(b)) return -1;
    if(produto_preco(a) > produto_preco(b)) return 1;
    return (produto_id(a) > produto_id(b)) - (produto_id(a) < produto_id(b));
}
static int cmp_ref_id(const void *pa, const void *pb){
    const Produto *a = *(Produto * const *)pa, *b = *(Produto * const *)pb;
    return (produto_id(a) > produto_id(b)) - (produto_id(a) < produto_id(b));
}

// preco do i-esimo produto. Os ids crescem com i (10, 20, 30...), entao o vetor vindo da
// lista ja nasce com o formato desejado quando o criterio e o PRECO.
static float preco_da_entrada(int criterio, int ent, int i, int n){
    if(criterio == ORD_ID) return (100 + ord_int(49900)) / 100.0f;
    switch(ent){
        case ENT_ORDENADA: return (10000 + i) / 100.0f;
        case ENT_INVERSA:  return (10000 + (n - 1 - i)) / 100.0f;
        case ENT_IGUAIS:   return 10.0f * (1 + ord_int(5));
        default:           return (100 + ord_int(49900)) / 100.0f;
    }
}

// Por id: o vetor da lista ja esta em ordem de id (melhor caso), entao e preciso dar o formato.
static void prepara_id(Produto **v, int n, int ent){
    if(ent == ENT_INVERSA){
        for(int i = 0, j = n - 1; i < j; i++, j--){ Produto *t = v[i]; v[i] = v[j]; v[j] = t; }
    } else if(ent == ENT_ALEATORIA){
        for(int i = n - 1; i > 0; i--){ int j = ord_int(i + 1); Produto *t = v[i]; v[i] = v[j]; v[j] = t; }
    }
}

// confere se a entrada tem mesmo o formato que o CSV vai declarar
static void checa_forma(Produto **v, Produto **ref, int n, int criterio, int ent){
    int igual = memcmp(v, ref, (size_t)n * sizeof(Produto *)) == 0;
    int inversa = 1;
    for(int i = 0; i < n; i++) if(v[i] != ref[n - 1 - i]) { inversa = 0; break; }

    if(ent == ENT_ORDENADA && !igual)  falha("entrada 'ordenada' nao esta ordenada");
    if(ent == ENT_INVERSA  && !inversa) falha("entrada 'inversa' nao esta invertida");
    if(ent == ENT_ALEATORIA && igual)  falha("entrada 'aleatoria' saiu ordenada");
    if(ent == ENT_IGUAIS){
        for(int i = 0; i < n; i++){
            float p = produto_preco(v[i]);
            if(p != 10.0f && p != 20.0f && p != 30.0f && p != 40.0f && p != 50.0f)
                falha("entrada 'muitos_iguais' com preco fora dos 5 valores");
        }
    }
    (void)criterio;
}

// k copias dentro do cronometro; dobra k ate a janela passar de 20 ms (ou bater no teto de memoria)
static long long mede_tempo_ord(int alg, Produto **v0, Produto **ref, int n, int criterio,
                                int *k_out, long long *janela_out){
    size_t bytes = (size_t)n * sizeof(Produto *);
    int k = 1;
    for(;;){
        Produto **buf = malloc((size_t)k * bytes);
        if(!buf) falha("memoria (copias para ordenar)");
        for(int c = 0; c < k; c++) memcpy(buf + (size_t)c * n, v0, bytes);

        clock_t t0 = clock();
        for(int c = 0; c < k; c++) ordena_real(alg, buf + (size_t)c * n, n, criterio, NULL);
        clock_t dt = clock() - t0;

        int ok = 1;
        for(int c = 0; c < k; c++) if(memcmp(buf + (size_t)c * n, ref, bytes) != 0) ok = 0;
        free(buf);
        if(!ok) falha("ordenacao cronometrada diferente do qsort");

        if(dt >= MIN_TICKS || (size_t)k * 2 * bytes > LIMITE_MEM){
            long long janela = ticks_para_ns(dt);
            *k_out = k; *janela_out = janela;
            return janela / k;
        }
        k *= 2;
    }
}

// passada de contagem (fora do cronometro): devolve comparacoes e movimentacoes e confere o resultado
static void mede_operacoes(int alg, Produto **v0, Produto **ref, int n, int criterio,
                           long long *comps, long long *movs){
    size_t bytes = (size_t)n * sizeof(Produto *);
    Produto **w = malloc(bytes);
    if(!w) falha("memoria");
    memcpy(w, v0, bytes);
    Metricas m = {0};
    ordena_real(alg, w, n, criterio, &m);
    if(memcmp(w, ref, bytes) != 0) falha("ordenacao com Metricas diferente do qsort");
    free(w);
    *comps = m.comparacoes;
    *movs  = m.movimentacoes;
}

static void experimento_ordenacao(FILE *csv){
    for(int crit = 0; crit < 2; crit++){
      for(int ti = 0; ti < N_TAMANHOS; ti++){
        for(int ent = 0; ent < n_entradas(crit); ent++){
          for(int rep = 0; rep < N_REPS; rep++){
            int n = TAMANHOS[ti];
            unsigned int semente = 9000u + 7919u * (unsigned int)rep + 31u * (unsigned int)n
                                 + 101u * (unsigned int)ent + 997u * (unsigned int)crit;
            ord_semente(semente);

            Estoque *e = criar_estoque_cap(2 * n + 1);
            if(!e) falha("criar_estoque");
            for(int i = 0; i < n; i++)
                if(!inserirProdutoComId(e, 10 * (i + 1), "Peca", "M", "Camiseta",
                                        preco_da_entrada(crit, ent, i, n), 1 + i % 50))
                    falha("inserirProdutoComId");

            Produto **v0 = criarVetorEstoque(e);
            if(!v0) falha("criarVetorEstoque");
            if(crit == ORD_ID) prepara_id(v0, n, ent);

            Produto **ref = malloc((size_t)n * sizeof(Produto *));
            if(!ref) falha("memoria");
            memcpy(ref, v0, (size_t)n * sizeof(Produto *));
            qsort(ref, (size_t)n, sizeof(Produto *), crit == ORD_ID ? cmp_ref_id : cmp_ref_preco);
            checa_forma(v0, ref, n, crit, ent);

            for(int a = 0; a < N_ALG; a++){
                int k; long long janela;
                long long tempo = mede_tempo_ord(a, v0, ref, n, crit, &k, &janela);
                long long comps, movs;
                mede_operacoes(a, v0, ref, n, crit, &comps, &movs);
                fprintf(csv, "%s,%d,%s,%d,%u,%s,%d,%lld,%lld,%lld,%lld,1\n",
                        NOME_CRIT[crit], n, NOME_ENT[ent], rep + 1, semente, NOME_ALG[a],
                        k, janela, tempo, comps, movs);
            }
            free(ref); free(v0); destruir_estoque(&e);
          }
        }
        printf("  [ordenacao] criterio %s, tamanho %d concluido\n", NOME_CRIT[crit], TAMANHOS[ti]);
      }
    }
}

static void grava_ambiente(const char *caminho){
    FILE *f = fopen(caminho, "w");
    if(!f) return;
    fprintf(f, "Versao do compilador (__VERSION__): %s\n", COMPILADOR_STR);
    fprintf(f, "Opcoes de compilacao: %s\n", CFLAGS_STR);
#if defined(_WIN32)
    fprintf(f, "Relogio: clock() de <time.h> = tempo decorrido (wall-clock) no Windows; resolucao ~1 ms\n");
#else
    fprintf(f, "Relogio: clock() de <time.h> = tempo de CPU do processo\n");
#endif
    fprintf(f, "CLOCKS_PER_SEC = %ld (resolucao nominal do relogio)\n", (long)CLOCKS_PER_SEC);
    fprintf(f, "Unidade de tempo nos CSV: nanossegundos\n");
    fprintf(f, "Cada medicao repete a operacao ate somar >= 20 ms e reporta a media por repeticao\n");
    fprintf(f, "tempo_prep_ns: reconstrucao do indice ordenado (binaria/salto) ou construcao+liberacao da hash\n");
    fprintf(f, "Consultas por lote: %d (metade presentes, metade ausentes)\n", N_CONSULTAS);
    fprintf(f, "Repeticoes por configuracao: %d\n", N_REPS);
    fprintf(f, "Tamanhos: 500, 2000, 8000\n");
    fprintf(f, "Ordenacao: criterios preco (4 entradas) e id (3 entradas); insertion, merge e heap\n");
    fprintf(f, "Ordenacao: tempo = janela/k, k copias ordenadas dentro do cronometro (janela >= 20 ms ou teto de 64 MB)\n");
    fprintf(f, "Ordenacao: comparacoes e movimentacoes medidas em passada separada, com Metricas; o tempo usa Metricas = NULL\n");
    fprintf(f, "Ordenacao: movimentacao = 1 copia de elemento (troca com variavel temporaria = 3)\n");
    fprintf(f, "Ordenacao: toda saida validada contra o qsort (so referencia de validacao)\n");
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
        ret[k] = consultarProduto(e, ix, (MetodoBusca)k, id, &res[k]);
        verifica(ret[k] == (esperado_presente ? 1 : 0), rotulo);
        Produto *rx = NULL;
        int rr = consultarProduto_exp(e, ix, (MetodoBusca)k, id, &rx, NULL);
        verifica(rr == ret[k] && rx == res[k], "versao _exp difere da versao normal");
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
    verifica(consultarProduto(e, &ix, BUSCA_BINARIA, 3, &r) == -1, "binaria deve acusar erro");
    verifica(consultarProduto(e, &ix, BUSCA_SALTO,   3, &r) == -1, "salto deve acusar erro");
    verifica(consultarProduto(e, &ix, BUSCA_SEQUENCIAL, 3, &r) == 1, "sequencial continua certa");
    verifica(consultarProduto(e, &ix, BUSCA_HASH,       3, &r) == 1, "hash continua certa");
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
    for(int id = 1; id <= 20; id++) inserirProdutoComId(e, id * 2, "Peca", "M", "Calca", 10, 1);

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
            int a = consultarProduto(e, &ix, BUSCA_SEQUENCIAL, id, &rs);
            int b = consultarProduto(e, &ix, BUSCA_BINARIA,    id, &rb);
            int c = consultarProduto(e, &ix, BUSCA_SALTO,      id, &rj);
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
// ---------- TESTES DE CORRECAO DO MODULO DE ORDENACOES ---------------------

static int igual_vet(Produto **a, Produto **b, int n){ return n == 0 || memcmp(a, b, (size_t)n * sizeof(Produto *)) == 0; }

// Monta um estoque de n produtos (ids 10, 20, 30...) e devolve o vetor EMBARALHADO.
// modo: 0 preco aleatorio, 1 todos iguais, 2 so tres valores, 3 crescente com o id, 4 decrescente
static Produto **monta_vetor(Estoque **e_out, int n, int modo, unsigned int semente){
    ord_semente(semente);
    Estoque *e = criar_estoque_cap(2 * n + 1);
    if(!e) falha("criar_estoque (teste)");
    for(int i = 0; i < n; i++){
        float p;
        switch(modo){
            case 0:  p = (100 + ord_int(40000)) / 100.0f; break;
            case 1:  p = 25.0f; break;
            case 2:  p = 10.0f * (1 + ord_int(3)); break;
            case 3:  p = (10000 + i) / 100.0f; break;
            default: p = (10000 + (n - 1 - i)) / 100.0f; break;
        }
        if(!inserirProdutoComId(e, 10 * (i + 1), "P", "M", "Blusa", p, 1 + i % 7)) falha("inserir (teste)");
    }
    Produto **v = criarVetorEstoque(e);   // NULL se n == 0
    for(int i = n - 1; i > 0; i--){ int j = ord_int(i + 1); Produto *t = v[i]; v[i] = v[j]; v[j] = t; }
    *e_out = e;
    return v;
}

// Grupo 1: 3 algoritmos x 2 criterios contra o qsort, com e sem Metricas
static void teste_ord_contra_qsort(void){
    printf("Teste: 3 ordenacoes x 2 criterios contra o qsort\n");
    int t0 = total;
    static const int tam[] = {0, 1, 2, 3, 4, 5, 8, 17, 64, 100, 513, 2000};
    for(unsigned t = 0; t < sizeof(tam) / sizeof(tam[0]); t++){
      for(int modo = 0; modo < 5; modo++){
        for(unsigned s = 1; s <= 2; s++){
            int n = tam[t];
            Estoque *e; Produto **v0 = monta_vetor(&e, n, modo, 100u * s + (unsigned)modo);
            size_t bytes = (size_t)n * sizeof(Produto *);
            for(int crit = 0; crit < 2; crit++){
                Produto **ref = n ? malloc(bytes) : NULL;
                if(n){ memcpy(ref, v0, bytes); qsort(ref, (size_t)n, sizeof(Produto *), crit == ORD_ID ? cmp_ref_id : cmp_ref_preco); }
                for(int a = 0; a < N_ALG; a++){
                    char msg[120];
                    Produto **w = n ? malloc(bytes) : NULL;
                    if(n) memcpy(w, v0, bytes);
                    ordena_real(a, w, n, crit, NULL);
                    snprintf(msg, sizeof msg, "%s por %s, n=%d, modo=%d: resultado != qsort", NOME_ALG[a], NOME_CRIT[crit], n, modo);
                    verifica(igual_vet(w, ref, n), msg);

                    if(n) memcpy(w, v0, bytes);
                    Metricas m = {0};
                    ordena_real(a, w, n, crit, &m);
                    snprintf(msg, sizeof msg, "%s por %s, n=%d: com Metricas o resultado muda", NOME_ALG[a], NOME_CRIT[crit], n);
                    verifica(igual_vet(w, ref, n), msg);
                    snprintf(msg, sizeof msg, "%s por %s, n=%d: contagem de comparacoes/movimentacoes inconsistente", NOME_ALG[a], NOME_CRIT[crit], n);
                    verifica(n < 2 ? (m.comparacoes == 0 && m.movimentacoes == 0) : (m.comparacoes > 0 && m.movimentacoes > 0), msg);
                    free(w);
                }
                free(ref);
            }
            free(v0); destruir_estoque(&e);
        }
      }
    }
    printf("  %d verificacoes\n", total - t0);
}

// Grupo 2: exemplo pequeno, conferivel a mao
static void teste_ord_exemplo_manual(void){
    printf("Teste: exemplo pequeno (conferivel a mao)\n");
    int t0 = total;
    // ids 10,20,30,40,50 com precos 30,10,20,10,30. Comecamos de [50,30,10,40,20].
    // PRECO: 10 (ids 20 e 40, desempate pelo id), 20 (id 30), 30 (ids 10 e 50) -> 20,40,30,10,50
    // ID: 10,20,30,40,50
    static const float precos[5] = {30, 10, 20, 10, 30};
    static const int inicio[5]   = {50, 30, 10, 40, 20};
    static const int esp_preco[5] = {20, 40, 30, 10, 50};
    static const int esp_id[5]    = {10, 20, 30, 40, 50};

    Estoque *e = criar_estoque();
    for(int i = 0; i < 5; i++) verifica(inserirProdutoComId(e, 10 * (i + 1), "P", "M", "Saia", precos[i], 1), "inserir exemplo");

    for(int crit = 0; crit < 2; crit++){
        for(int a = 0; a < N_ALG; a++){
            Produto *w[5];
            for(int i = 0; i < 5; i++) w[i] = buscarHash(estoque_hash(e), inicio[i]);
            Metricas m = {0};
            ordena_real(a, w, 5, crit, &m);
            const int *esp = crit == ORD_PRECO ? esp_preco : esp_id;
            int ok = 1;
            for(int i = 0; i < 5; i++) if(produto_id(w[i]) != esp[i]) ok = 0;
            char msg[100];
            snprintf(msg, sizeof msg, "exemplo manual: %s por %s", NOME_ALG[a], NOME_CRIT[crit]);
            verifica(ok, msg);
        }
    }
    destruir_estoque(&e);
    printf("  %d verificacoes\n", total - t0);
}

// Grupo 3: entradas invalidas nao quebram nada
static void teste_ord_invalidos(void){
    printf("Teste: criterio invalido, vetor NULL, n = 0 e n = 1\n");
    printf("  (as linhas 'Erro: criterio de ordenacao invalido' no terminal sao ESPERADAS aqui)\n");
    int t0 = total;
    Estoque *e; Produto **v0 = monta_vetor(&e, 5, 0, 7);
    Produto *w[5];
    for(int a = 0; a < N_ALG; a++){
        int ruins[3] = {7, -1, 2};
        for(int r = 0; r < 3; r++){
            memcpy(w, v0, sizeof w);
            Metricas m = {0};
            ordena_real(a, w, 5, ruins[r], &m);
            verifica(igual_vet(w, v0, 5), "criterio invalido deve deixar o vetor intacto");
            verifica(m.comparacoes == 0 && m.movimentacoes == 0, "criterio invalido nao pode contar nada");
        }
        Metricas m = {0};
        ordena_real(a, NULL, 5, ORD_ID, &m);
        verifica(m.comparacoes == 0 && m.movimentacoes == 0, "vetor NULL: nada a fazer");

        for(int crit = 0; crit < 2; crit++){
            memcpy(w, v0, sizeof w);
            Metricas m0 = {0}, m1 = {0};
            ordena_real(a, w, 0, crit, &m0);
            ordena_real(a, w, 1, crit, &m1);
            verifica(igual_vet(w, v0, 5), "n = 0 ou 1 nao mexe no vetor");
            verifica(m0.comparacoes == 0 && m1.comparacoes == 0 && m0.movimentacoes == 0 && m1.movimentacoes == 0, "n = 0 ou 1: zero comparacoes e zero movimentacoes");
        }
    }
    free(v0); destruir_estoque(&e);
    printf("  %d verificacoes\n", total - t0);
}

// Grupo 4: as versoes de 2 argumentos continuam sendo ORD_PRECO
static void teste_ord_dois_argumentos(void){
    printf("Teste: versoes de 2 argumentos = ORD_PRECO\n");
    int t0 = total;
    Estoque *e; Produto **v0 = monta_vetor(&e, 60, 2, 11);
    void (*dois[N_ALG])(Produto **, int) = {insertionSort, mergeSort, heapSort};
    for(int a = 0; a < N_ALG; a++){
        Produto *x[60], *y[60];
        memcpy(x, v0, sizeof x); memcpy(y, v0, sizeof y);
        dois[a](x, 60);
        ordena_real(a, y, 60, ORD_PRECO, NULL);
        verifica(igual_vet(x, y, 60), "2 argumentos deve dar o mesmo que ORD_PRECO");
    }
    free(v0); destruir_estoque(&e);
    printf("  %d verificacoes\n", total - t0);
}

// numero de comparacoes de uma execucao
static long long conta_cmp(int alg, Produto **v, int n, int crit){
    Produto **w = malloc((size_t)n * sizeof(Produto *));
    memcpy(w, v, (size_t)n * sizeof(Produto *));
    Metricas m = {0};
    ordena_real(alg, w, n, crit, &m);
    free(w);
    return m.comparacoes;
}

// numero de movimentacoes de uma execucao
static long long conta_mov(int alg, Produto **v, int n, int crit){
    Produto **w = malloc((size_t)n * sizeof(Produto *));
    memcpy(w, v, (size_t)n * sizeof(Produto *));
    Metricas m = {0};
    ordena_real(alg, w, n, crit, &m);
    free(w);
    return m.movimentacoes;
}

// Movimentacoes do merge sort, calculadas por recorrencia (nao depende dos dados):
// M(n) = M(metade esquerda) + M(metade direita) + 2n   (n escritas no auxiliar + n copias de volta)
static long long moves_merge(int n){
    if(n < 2) return 0;
    int esq = (n - 1) / 2 + 1;               // mesmo corte do merge_sort: m = l + (r-l)/2
    return moves_merge(esq) + moves_merge(n - esq) + 2LL * n;
}

// Grupo 5: contagens exatas que podem ser calculadas na mao
static void teste_ord_contagens(void){
    printf("Teste: contagens exatas de comparacoes\n");
    int t0 = total;
    static const int tam[] = {1, 2, 4, 10, 64, 500};
    for(unsigned t = 0; t < sizeof(tam) / sizeof(tam[0]); t++){
        int n = tam[t];
        // 'cres' tem preco crescente com o id (por id: ja ordenado; por preco: ja ordenado)
        // 'decr' tem preco decrescente com o id (por preco: invertido)
        Estoque *ec, *ed; Produto **vc, **vd;
        ord_semente(1);
        ec = criar_estoque_cap(2 * n + 1); ed = criar_estoque_cap(2 * n + 1);
        for(int i = 0; i < n; i++){
            inserirProdutoComId(ec, 10 * (i + 1), "P", "M", "Blusa", (10000 + i) / 100.0f, 1);
            inserirProdutoComId(ed, 10 * (i + 1), "P", "M", "Blusa", (10000 + (n - 1 - i)) / 100.0f, 1);
        }
        vc = criarVetorEstoque(ec); vd = criarVetorEstoque(ed);
        Produto **rev = malloc((size_t)n * sizeof(Produto *));
        for(int i = 0; i < n; i++) rev[i] = vc[n - 1 - i];     // por id: invertido

        long long ordenado = n - 1, invertido = (long long)n * (n - 1) / 2;
        // Insertion: n-1 no melhor caso, n(n-1)/2 no pior
        verifica(conta_cmp(ALG_INSERTION, vc,  n, ORD_PRECO) == ordenado,  "insertion/preco/ordenada: n-1");
        verifica(conta_cmp(ALG_INSERTION, vd,  n, ORD_PRECO) == invertido, "insertion/preco/inversa: n(n-1)/2");
        verifica(conta_cmp(ALG_INSERTION, vc,  n, ORD_ID)    == ordenado,  "insertion/id/ordenada: n-1");
        verifica(conta_cmp(ALG_INSERTION, rev, n, ORD_ID)    == invertido, "insertion/id/inversa: n(n-1)/2");

        // Merge com n potencia de 2: (n/2) * log2(n), tanto ordenado quanto invertido
        if(n == 2 || n == 4 || n == 64){
            int lg = 0; for(int x = n; x > 1; x /= 2) lg++;
            long long esp = (long long)(n / 2) * lg;
            verifica(conta_cmp(ALG_MERGE, vc,  n, ORD_PRECO) == esp, "merge/preco/ordenada: (n/2)log2 n");
            verifica(conta_cmp(ALG_MERGE, vd,  n, ORD_PRECO) == esp, "merge/preco/inversa: (n/2)log2 n");
            verifica(conta_cmp(ALG_MERGE, vc,  n, ORD_ID)    == esp, "merge/id/ordenada: (n/2)log2 n");
            verifica(conta_cmp(ALG_MERGE, rev, n, ORD_ID)    == esp, "merge/id/inversa: (n/2)log2 n");
        }
        // Heap: nunca passa de 2n(floor(log2 n)+1) comparacoes
        if(n >= 2){
            int lg = 0; for(int x = n; x > 1; x /= 2) lg++;
            long long teto = 2LL * n * (lg + 1);
            long long h1 = conta_cmp(ALG_HEAP, vd, n, ORD_PRECO), h2 = conta_cmp(ALG_HEAP, rev, n, ORD_ID);
            verifica(h1 > 0 && h1 <= teto, "heap/preco: comparacoes dentro do teto 2n(log2 n+1)");
            verifica(h2 > 0 && h2 <= teto, "heap/id: comparacoes dentro do teto 2n(log2 n+1)");
        }

        // ---- MOVIMENTACOES (copia = 1; troca com temporaria = 3) ----
        // Insertion: n-1 copias da chave + n-1 escritas finais (+ 1 por deslocamento, que e igual ao n.o de
        // comparacoes bem sucedidas): ordenado 2(n-1); invertido n(n-1)/2 + 2(n-1)
        long long mov_ord = 2LL * (n - 1), mov_inv = invertido + 2LL * (n - 1);
        verifica(conta_mov(ALG_INSERTION, vc,  n, ORD_PRECO) == mov_ord, "insertion/preco/ordenada: 2(n-1) movimentacoes");
        verifica(conta_mov(ALG_INSERTION, vd,  n, ORD_PRECO) == mov_inv, "insertion/preco/inversa: n(n-1)/2 + 2(n-1) movimentacoes");
        verifica(conta_mov(ALG_INSERTION, vc,  n, ORD_ID)    == mov_ord, "insertion/id/ordenada: 2(n-1) movimentacoes");
        verifica(conta_mov(ALG_INSERTION, rev, n, ORD_ID)    == mov_inv, "insertion/id/inversa: n(n-1)/2 + 2(n-1) movimentacoes");
        // Merge: nao depende da entrada. Vale para QUALQUER n, nao so potencias de 2
        long long mm = moves_merge(n);
        verifica(conta_mov(ALG_MERGE, vc,  n, ORD_PRECO) == mm, "merge/preco/ordenada: movimentacoes = recorrencia");
        verifica(conta_mov(ALG_MERGE, vd,  n, ORD_PRECO) == mm, "merge/preco/inversa: movimentacoes = recorrencia");
        verifica(conta_mov(ALG_MERGE, vc,  n, ORD_ID)    == mm, "merge/id/ordenada: movimentacoes = recorrencia");
        verifica(conta_mov(ALG_MERGE, rev, n, ORD_ID)    == mm, "merge/id/inversa: movimentacoes = recorrencia");
        if(n == 64) verifica(mm == 768, "merge n=64: 2 * 64 * log2(64) = 768");
        // Heap: so ha trocas (3 movimentacoes cada), logo o total e multiplo de 3
        if(n >= 2){
            long long g1 = conta_mov(ALG_HEAP, vd, n, ORD_PRECO), g2 = conta_mov(ALG_HEAP, rev, n, ORD_ID);
            verifica(g1 > 0 && g1 % 3 == 0, "heap/preco: movimentacoes multiplo de 3");
            verifica(g2 > 0 && g2 % 3 == 0, "heap/id: movimentacoes multiplo de 3");
        }
        free(rev); free(vc); free(vd); destruir_estoque(&ec); destruir_estoque(&ed);
    }
    // Metricas ACUMULA (nao zera): ordenar duas vezes um vetor ja ordenado soma n-1 de novo
    {
        Estoque *e; Produto **v = monta_vetor(&e, 100, 0, 5);
        Metricas m = {0};
        insertionSortPor(v, 100, ORD_ID, &m);
        long long antes = m.comparacoes, antes_mov = m.movimentacoes;
        insertionSortPor(v, 100, ORD_ID, &m);
        verifica(m.comparacoes == antes + 99, "Metricas acumula: segunda passada em vetor ordenado soma n-1");
        verifica(m.movimentacoes == antes_mov + 198, "Metricas acumula movimentacoes: segunda passada soma 2(n-1)");
        free(v); destruir_estoque(&e);
    }
    printf("  %d verificacoes\n", total - t0);
}

// Grupo 6: ordenar uma COPIA nao mexe na lista, na versao nem no indice
static void teste_ord_nao_altera_estoque(void){
    printf("Teste: ordenar uma copia nao altera lista, versao nem indice\n");
    int t0 = total;
    int n = 200;
    Estoque *e = criar_estoque(); IndiceId ix; indiceInicializar(&ix);
    ord_semente(3);
    for(int i = 0; i < n; i++) inserirProdutoComId(e, 3 * (i + 1), "P", "M", "Short", (100 + ord_int(40000)) / 100.0f, 1);
    Produto *r; consultarProduto(e, &ix, BUSCA_BINARIA, 3, &r);
    verifica(indiceEstaValido(&ix, e), "indice valido antes");
    long ver = estoque_versao(e);

    for(int crit = 0; crit < 2; crit++){
        for(int a = 0; a < N_ALG; a++){
            Produto **v = criarVetorEstoque(e);
            ordena_real(a, v, n, crit, NULL);
            free(v);
        }
    }
    verifica(estoque_versao(e) == ver, "versao do estoque nao pode mudar");
    verifica(indiceEstaValido(&ix, e), "indice continua valido");
    int ok = 1, i = 0;
    for(Produto *p = estoque_primeiro(e); p; p = produto_proximo(p), i++) if(produto_id(p) != 3 * (i + 1)) ok = 0;
    verifica(ok && i == n, "a lista principal continua em ordem de id");
    for(int id = 3; id <= 3 * n; id += 30) confere_todos(e, &ix, id, 1, "busca ainda acha apos ordenar copias");
    confere_todos(e, &ix, 4, 0, "busca ainda nega ausente");
    indiceLiberar(&ix); destruir_estoque(&e);
    printf("  %d verificacoes\n", total - t0);
}

// Grupo 7: um vetor ordenado por ORD_ID serve para busca binaria e por salto
static void teste_ord_id_serve_para_busca(void){
    printf("Teste: vetor ordenado por ORD_ID funciona na busca binaria e por salto\n");
    int t0 = total;
    int n = 300;
    for(int a = 0; a < N_ALG; a++){
        Estoque *e; Produto **v = monta_vetor(&e, n, 0, 21);    // embaralhado
        ordena_real(a, v, n, ORD_ID, NULL);
        int bin = 1, sal = 1, aus = 1;
        for(int i = 1; i <= n; i++){
            if(buscaBinaria(v, n, 10 * i) == NULL || produto_id(buscaBinaria(v, n, 10 * i)) != 10 * i) bin = 0;
            if(buscaPorSalto(v, n, 10 * i) == NULL || produto_id(buscaPorSalto(v, n, 10 * i)) != 10 * i) sal = 0;
            if(buscaBinaria(v, n, 10 * i + 5) != NULL || buscaPorSalto(v, n, 10 * i + 5) != NULL) aus = 0;
        }
        char msg[100];
        snprintf(msg, sizeof msg, "%s: busca binaria acha todos", NOME_ALG[a]);   verifica(bin, msg);
        snprintf(msg, sizeof msg, "%s: busca por salto acha todos", NOME_ALG[a]);  verifica(sal, msg);
        snprintf(msg, sizeof msg, "%s: ausentes continuam ausentes", NOME_ALG[a]); verifica(aus, msg);
        free(v); destruir_estoque(&e);
    }
    printf("  %d verificacoes\n", total - t0);
}

int executarTestes(void){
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
    int total_busca = total, falhas_busca = falhas;

    printf("\n--- ORDENACOES ---\n");
    teste_ord_contra_qsort();
    teste_ord_exemplo_manual();
    teste_ord_invalidos();
    teste_ord_dois_argumentos();
    teste_ord_contagens();
    teste_ord_nao_altera_estoque();
    teste_ord_id_serve_para_busca();

    printf("\nbusca/hash: %d verificacoes, %d falha(s)\n", total_busca, falhas_busca);
    printf("ordenacao:  %d verificacoes, %d falha(s)\n", total - total_busca, falhas - falhas_busca);
    printf("\n%d verificacoes, %d falha(s)\n", total, falhas);
    return falhas == 0 ? 0 : 1;
}

// Abre um CSV de resultados. Se a pasta "resultados" nao existe, AVISA e devolve NULL
// (nao chama exit: quem esta no menu do sistema nao pode perder o estoque que carregou).
static FILE *abre_csv(const char *caminho, const char *cabecalho){
    FILE *f = fopen(caminho, "w");
    if(!f){
        fprintf(stderr, "Nao foi possivel criar %s. Crie a pasta 'resultados' ao lado do executavel e tente de novo.\n", caminho);
        return NULL;
    }
    fputs(cabecalho, f);
    return f;
}

static int roda_ordenacao(void){
    FILE *csv = abre_csv("resultados/ordenacao_resultados.csv",
                         "criterio,tamanho,entrada,repeticao,semente,algoritmo,k_copias,janela_ns,"
                         "tempo_ns,comparacoes,movimentacoes,validado\n");
    if(!csv) return 0;
    experimento_ordenacao(csv);
    fclose(csv);
    return 1;
}

// declarada em Lojestoque.h: roda TODOS os experimentos (busca, hash e ordenacao) e grava resultados/
// Devolve 1 se rodou e 0 se nao conseguiu criar os arquivos (pasta "resultados" ausente).
int executarExperimentos(void){
    FILE *csv1 = abre_csv("resultados/busca_resultados.csv",
                          "tamanho,distribuicao,repeticao,semente,metodo,consultas,alpha_hash,"
                          "tempo_prep_ns,tempo_lote_ns,ns_por_consulta,comparacoes_total,"
                          "comparacoes_por_consulta,nos_visitados_total,encontrados,validado\n");
    if(!csv1) return 0;
    FILE *csv2 = abre_csv("resultados/carga_hash.csv",
                          "tamanho,distribuicao,repeticao,semente,alpha_alvo,capacidade,alpha_real,"
                          "colisoes,baldes_ocupados,maior_cadeia,tempo_prep_ns,tempo_lote_ns,"
                          "ns_por_consulta,nos_visitados_total,nos_medio_presentes,nos_medio_ausentes,consultas\n");
    if(!csv2){ fclose(csv1); return 0; }

    printf("Experimentos de busca, hash e ordenacao (cerca de 30 s)\n");
    experimento_buscas(csv1);
    experimento_carga(csv2);
    fclose(csv1);
    fclose(csv2);

    if(!roda_ordenacao()) return 0;

    grava_ambiente("resultados/ambiente.txt");
    printf("Pronto. Veja a pasta resultados/\n");
    return 1;
}
