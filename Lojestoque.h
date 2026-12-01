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

Estoque *criar_estoque(void);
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
void limpa_buffer(void);   // [Roger] faltava declarar (o compilador avisava)

// Tabela hash
Tab_Hash *inicializarHash(int cap);  
int inserirHash(Tab_Hash *h, Produto *p);
Produto *buscarHash(Tab_Hash *h, int id);
int removerHash(Tab_Hash *h, int id);
int redimensionarHash(Tab_Hash *h);
void destruirHash(Tab_Hash **h);  

// Função Auxiliar para Ordenação e Busca
Produto **criarVetorEstoque(Estoque *e);

// Ordenação
void insertionSort(Produto **vetor, int n);
void mergeSort(Produto **vetor, int n);
void heapSort(Produto **vetor, int n);

// Buscas

// As buscas (sequencial, binária, por salto) e a função unificada ficam em Buscas.h

#endif