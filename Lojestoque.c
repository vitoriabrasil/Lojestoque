#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lojestoque.h"
#include <math.h>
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