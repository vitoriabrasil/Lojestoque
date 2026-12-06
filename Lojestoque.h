# ifndef LOJESTOQUE_H
# define LOJESTOQUE_H


typedef struct tabela_hash Tab_Hash;
typedef struct no_Hash NoHash;
typedef struct estoque Estoque;
typedef struct produto Produto;

/* Estatísticas de uma tabela hash (usadas nos experimentos de fator de carga) */
typedef struct {
    int capacidade;       // M: nº de baldes
    int quantidade;       // N: nº de registros ativos
    double fator_carga;   // alpha = N / M
    int baldes_ocupados;
    int colisoes;         // estrutural, medida agora: N - baldes_ocupados
    int colisoes_contador;// contador acumulado da hash (conta a cada inserção; NÃO é refeito no redimensionamento nem na remoção)
    int maior_cadeia;
} EstatHash;

Estoque *criar_estoque(void); // para experimentação

Estoque *criar_estoque_cap(int cap);   // [Roger] escolhe a capacidade da hash
void destruir_estoque(Estoque **e);

// [Roger] Pontes de leitura (as structs são opacas)
int   estoque_n_itens(const Estoque *e);
long  estoque_versao(const Estoque *e);
Tab_Hash *estoque_hash(const Estoque *e);
Produto *estoque_primeiro(const Estoque *e);
int   produto_id(const Produto *p);
Produto *produto_proximo(const Produto *p);
const char *produto_nome(const Produto *p);
const char *produto_tamanho(const Produto *p);
const char *produto_categoria(const Produto *p);
float produto_preco(const Produto *p);
int   produto_qtd(const Produto *p);

// [Roger] Cadastro não interativo (testes, experimentos, carga de CSV)
int inserirProdutoComId(Estoque *e, int id, const char *nome, const char *tam,
                        const char *cat, float preco, int qtd);

// [Roger] Hash instrumentada
Produto *buscarHashMedido(Tab_Hash *h, int id, long *nos_visitados);
int estatisticasHash(const Tab_Hash *h, EstatHash *s);

// Gerenciamento de produtos
int cadastrarProduto(Estoque *e);
int removerProduto(Estoque *e, int id);
int alterarProduto(Estoque *e, int id);

// Auxiliares do cadastro
int validar(char *t, int op);
void limpa_buffer(void); 

// Tabela hash
Tab_Hash *inicializarHash(int cap);  
int inserirHash(Tab_Hash *h, Produto *p);
Produto *buscarHash(Tab_Hash *h, int id);
int removerHash(Tab_Hash *h, int id);
int redimensionarHash(Tab_Hash *h);
void destruirHash(Tab_Hash **h);  

// Função Auxiliar para Ordenação e Busca
Produto **criarVetorEstoque(Estoque *e);

// ---------------------- MODULO DE ORDENAÇÕES --------------------------

typedef struct {
    long comparacoes;      //comparações entre ids
    long movimentacoes;    //contabiliza movimentações -> distinguir cópias de elementos de trocas realizadas usando uma variável temporária
    long nos_visitados;    //so usado na hash
    int  reconstruiu;      //1 se a consulta precisou reconstruir o índice ordenado
} Metricas;

// Critério da ordenação. A ordem é sempre TOTAL: com ORD_PRECO o id desempata preços iguais.
#define ORD_PRECO 0   // preço crescente (empate: id crescente)
#define ORD_ID    1   // id crescente

// Escolhem o critério. As três usam o mesmo comparador. Critério inválido: mensagem em stderr e vetor intacto.
void insertionSortPor(Produto **vetor, int n, int criterio, Metricas *met);
void mergeSortPor(Produto **vetor, int n, int criterio, Metricas *met);
void heapSortPor(Produto **vetor, int n, int criterio, Metricas *met);

// Versões de 2 argumentos: equivalem a ORD_PRECO.
void insertionSort(Produto **vetor, int n);
void mergeSort(Produto **vetor, int n);
void heapSort(Produto **vetor, int n);

// Métodos de ordenação do relatório (gerarRelatorio)
#define ORD_INSERTION 1
#define ORD_MERGE     2
#define ORD_HEAP      3

// Relatório ordenado por preço (desempate: id). arquivoCSV pode ser NULL. 1 = ok (inclusive base vazia), 0 = erro
int gerarRelatorio(Estoque *e, int metodo, const char *arquivoCSV);

// ----------------------- MODULO DE BUSCAS -----------------------------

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

// Algoritmos de busca do Lojestoque.c
Produto *buscaSequencialLista(const Estoque *e, int id);       //direto na coleção
Produto *buscaSequencial(Produto **v, int n, int id);          //sobre vetor (qualquer ordem)
Produto *buscaBinaria(Produto **v, int n, int id);            //pre condicao: v ordenado por id
Produto *buscaPorSalto(Produto **v, int n, int id);           //pre condicao: v ordenado por id 

int consultarProduto(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out);


 //algoritmos p/ experimentação

Produto *buscaSequencialLista_exp(const Estoque *e, int id, Metricas *m);       //direto na coleção
Produto *buscaSequencial_exp(Produto **v, int n, int id, Metricas *m);          //sobre vetor (qualquer ordem)
Produto *buscaBinaria_exp(Produto **v, int n, int id, Metricas *m);            //pre condicao: v ordenado por id
Produto *buscaPorSalto_exp(Produto **v, int n, int id, Metricas *m);           //pre condicao: v ordenado por id
Produto *buscaHashEstoque_exp(const Estoque *e, int id, Metricas *m);          //usa a hash do estoque
int consultarProduto_exp(Estoque *e, IndiceId *ix, MetodoBusca met, int id,
                     Produto **out, Metricas *m);



//------------------- LEITURA DE ARQUIVO CSV -------------------------
int carregarCSV(Estoque *e, const char *arquivo);
// Grava a base no mesmo formato que carregarCSV lê. Devolve nº de produtos gravados (0 = base vazia) ou -1.
int exportarCSV(const Estoque *e, const char *arquivo);

//------------------ EXPERIMENTOS E TESTES ---------------------------
// Rodam DENTRO do sistema (a main so chama). Os experimentos usam um estoque proprio, gravam CSVs em
// "resultados/" (pasta que precisa existir ao lado do executavel) e demoram cerca de 30 s.
int executarExperimentos(void);   // busca + hash + ordenacao. 1 = rodou, 0 = nao conseguiu criar os CSV
int executarTestes(void);         // testes de correcao. 0 = tudo passou, 1 = algo falhou

#endif
