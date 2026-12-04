#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lojestoque.h"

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
};

//=============================================================================================================

Estoque *criar_estoque(void){
    Estoque *e = malloc(sizeof(Estoque));
    if(!e) return NULL;

    e->head = NULL;
    e->tail = NULL;
    e->n_itens = 0;
    e->prox_id = 1;

    e->hash = inicializarHash(CAPACIDADE);

    if (!e->hash) { // se  não for possível criar a tabela hash, também libera o estoque
        free(e);
        return NULL;
    }

    return e;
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
        printf("Tamanho inválido! Tente novamente.\n");
        limpa_buffer();
        continue;
    }

    limpa_buffer();

    } while (!valido);



    // -------------Definindo categoria de roupa
    do {
    printf("Categoria (Calça, Camiseta, Saia, Short, Blusa, Íntimo): ");

    leitura = scanf("%8s", novo->categoria);

    if (leitura == EOF) {
        free(novo);
        return 0;
    }

    valido = (leitura == 1 && validar(novo->categoria, CATEGORIA));
    if (!valido) {
        printf("Categoria inválida! Tente novamente.\n");
        limpa_buffer();
        continue;
    }

    limpa_buffer();

    } while (!valido);

    // ------------Registrando preço
    do{
        printf("Preço: R$");
        leitura = scanf("%f", &novo->preco);

        if(leitura == EOF){  // caso a entrada termine inesperadamente
            free(novo);
            return 0;
        }

        if(leitura != 1){
            printf("Entrada inválida! Digite um número.\n");
            limpa_buffer();
            continue;
        }

        if(novo->preco < 0){
            printf("Preço inválido! Tente novamente.\n");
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
            printf("Entrada inválida! Digite um número inteiro.\n");
            limpa_buffer();
            continue;
        }

        if(novo->qtd < 0){
            printf("Quantidade inválida! Tente novamente.\n");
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
    return 1;
}

int alterarProduto(Estoque *e, int id){
    if(!e || id < 1) return 0;

    Produto *alt = buscarHash(e->hash, id);
    if (alt == NULL) return 0;

    printf("Deseja alterar qual informação?\n(0) Nome do cadastro do produto\n(1) Tamanho\n(2) Categoria\n(3) Preço\n(4) Quantidade\nDigite o número correspondente: ");
    int op, leitura,valido;
    
    do{
        leitura = scanf("%d",&op);
        if (leitura == EOF) return 0; //caso de algum erro na leitura da operação
        if (leitura == -1){
            printf("Opção inválida! Tente novamente.\n");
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
                        printf("Tamanho inválido! Tente novamente.\n");
                        limpa_buffer();
                        continue;
                    }

                    limpa_buffer();

                } while (!valido);

                break;

            case 2: // Categoria
                do{
                    printf("Categoria (Calça, Camiseta, Saia, Short, Blusa, Íntimo): ");
                    leitura = scanf("%2s", alt->categoria);

                    if (leitura == EOF) return 0;

                    valido = (leitura == 1 && validar(alt->categoria, CATEGORIA));

                    if (!valido) {
                        printf("Categoria inválida! Tente novamente.\n");
                        limpa_buffer();
                        continue;
                    }

                    limpa_buffer();

                } while (!valido);

                break;

            case 3: // Preço
                do {
                    printf("Preço: R$");
                    leitura = scanf("%f", &alt->preco);

                    if (leitura != 1) {
                        printf("Entrada inválida!\n");
                        limpa_buffer();
                        continue;
                    }

                    if (alt->preco < 0) {
                        printf("Preço inválido!\n");
                    }

                } while (leitura != 1 || alt->preco < 0);

                break;

            case 4: // Quantidade
                do {
                    printf("Quantidade: ");
                    leitura = scanf("%d", &alt->qtd);

                    if (leitura != 1) {
                        printf("Entrada inválida!\n");
                        limpa_buffer();
                        continue;
                    }

                    if (alt->qtd < 0) {
                        printf("Quantidade inválida!\n");
                    }

                } while (leitura != 1 || alt->qtd < 0);

                break;

            default:
                printf("Opção Inválida, tente novamente!\nDigite o número correspondente: ");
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
            char categorias[6][9] = {"Calça", "Camiseta", "Saia", "Short", "Blusa", "Íntimo"};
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



//=====================================Ordenação e Busca=========================================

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

// Ordenação -> a emissão do relatório tbm precisa permitir escolher a ordenação
// ordenando produtos por preço utilizando insertion sort
void insertionSort(Produto **vetor, int n){

    for (int i = 1; i < n; i++)
    {   
        Produto *chave = vetor[i];
        int j = i - 1;
        // ordenanado do menor para o meior preco
        while(j >= 0 && vetor[j]->preco >= chave->preco){
            if(vetor[j]->preco == chave->preco){
                if(vetor[j]->id < chave->id){break;}
            }
            vetor[j+1] = vetor[j];
            j--;
        }
        vetor[j+1] = chave;
    }
}

static int vemAntes(const Produto *a, const Produto *b){
    if (a->preco != b->preco) return a->preco < b->preco;
    return a->id < b->id;
}

static void merge(Produto **v, Produto **aux, int l, int m, int r){
    int i = l, j = m + 1, k = l;

    while (i <= m && j <= r){
        if (vemAntes(v[j], v[i])) aux[k++] = v[j++];
        else                      aux[k++] = v[i++];
    }
    while (i <= m) aux[k++] = v[i++];   
    while (j <= r) aux[k++] = v[j++];   

    for (k = l; k <= r; k++) v[k] = aux[k];   
}

static void merge_sort(Produto **v, Produto **aux, int l, int r){
    if (l >= r) return;                 
    int m = l + (r - l) / 2;
    merge_sort(v, aux, l, m);
    merge_sort(v, aux, m + 1, r);
    merge(v, aux, l, m, r);
}

void mergeSort(Produto **vetor, int n){
    if (vetor == NULL || n < 2) return;

    Produto **aux = malloc(n * sizeof(Produto *));
    if (aux == NULL){
        fprintf(stderr, "Erro: falha de alocacao no mergeSort.\n");
        return;                         
    }

    merge_sort(vetor, aux, 0, n - 1);
    free(aux);
}

static void siftDown(Produto **v, int i, int tam){
    while (1){
        int maior = i;
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;

        if (esq < tam && vemAntes(v[maior], v[esq])) maior = esq;
        if (dir < tam && vemAntes(v[maior], v[dir])) maior = dir;

        if (maior == i) return;          

        Produto *tmp = v[i];
        v[i] = v[maior];
        v[maior] = tmp;

        i = maior;                       
    }
}

void heapSort(Produto **vetor, int n){
    if (vetor == NULL || n < 2) return;

    for (int i = n / 2 - 1; i >= 0; i--)
        siftDown(vetor, i, n);

    for (int fim = n - 1; fim > 0; fim--){
        Produto *tmp = vetor[0];
        vetor[0] = vetor[fim];
        vetor[fim] = tmp;

        siftDown(vetor, 0, fim);         
    }
}

// ========= FUNCAO PARA GERAR RELATORIOS =======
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

    free(v);          // libera só o vetor, nunca os produtos
    return 1;
}

// Buscas -> no main.c, deve existir uma interface que permita que o usuário escolha entre as buscas
Produto *buscaSequencial(Produto **v, int n, int id);
Produto *buscaBinaria(Produto **v, int n, int id);
Produto *buscaPorSalto(Produto **v, int n, int id);

