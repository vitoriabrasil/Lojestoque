#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lojestoque.h"

#define CADASTRO 1
#define ALTERAR 2
#define REMOVER 3
#define BUSCAR 4
#define IMPORTAR 5
#define EXPORTAR 6
#define EMITIR 7
#define REALIZAR 8
#define SAIR 9

int main (){
    Estoque *e = criar_estoque();

    IndiceId indice;
    indiceInicializar(&indice);

    printf("=============MENU==============\n");
    printf("(1) Cadastro de lote de produto\n");
    printf("(2) Alterar informações de produto\n");
    printf("(3) Remover lote do estoque\n");
    printf("(4) Buscar informações de lote\n");
    printf("(5) Importar base CSV\n");
    printf("(6) Exportar base CSV\n");
    printf("(7) Emitir Relatório\n");
    printf("(8) Realizar experimentos\n");
    printf("(9) Sair\n");
    printf("==============================\n");
    printf("Digite a opção desejada: ");
    
    int out = 0, id;
    do{
        int op;
        scanf("%d",&op);
        limpa_buffer();

        switch(op){
            case CADASTRO:
                if(cadastrarProduto(e) != 1) printf("ERRO.\n");
                break;

            case ALTERAR:
                printf("Por favor, inserir o ID do lote a ser alterado: ");
                scanf("%d",&id);

                if(alterarProduto(e,id) != 1) printf("ERRO.\n");
                break;

            case REMOVER:
                printf("Por favor, inserir o ID do lote a ser removido: ");
                scanf("%d",&id);

                if(removerProduto(e,id) != 1) printf("ERRO.\n");
                break;

            case BUSCAR:  //precisa de ID, metodo, ponteiro para o resultado da busca e para o índice
                printf("Por favor, inserir o ID do lote procurado: ");
                scanf("%d",&id);

                //BUSCA_SEQUENCIAL 0   //percorre a lista principal, sem índice
                //BUSCA_BINARIA    1   //exige vetor ordenado por id
                //BUSCA_SALTO      2   //exige vetor ordenado por id
                //BUSCA_HASH       3   //usa a tabela hash do estoque

                printf("-------Metodos de Busca-------\n");
                printf("(0) Busca Sequencial\n");
                printf("(1) Busca Binaria\n");
                printf("(2) Busca por Salto\n");
                printf("(3) Busca Hash\n");
                printf("\nAgora, digite o metodo de busca: ");

                int met_B;
                scanf("%d",&met_B);

                // Verifica se o método escolhido é válido
                if (met_B < BUSCA_SEQUENCIAL || met_B >= N_METODOS) {
                    printf("\nMetodo de busca invalido!\n");
                    break;
                }
                    
                Produto *p = NULL;

                int resultado = consultarProduto(e, &indice, met_B, id, &p);

                if(resultado == 1){
                    printf("\nProduto encontrado!\n");
                    printf("ID: %d\n", produto_id(p));
                    printf("Nome: %s\n", produto_nome(p));
                    printf("Tamanho: %s\n", produto_tamanho(p));
                    printf("Categoria: %s\n", produto_categoria(p));
                    printf("Preço: R$ %.2f\n", produto_preco(p));
                    printf("Quantidade: %d\n", produto_qtd(p));
                }
                else if(resultado == 0){
                    printf("\nProduto não encontrado!\n");
                }
                else{
                    printf("\nErro ao realizar a consulta!\n");
                }
                
                break;

            case IMPORTAR:
                char arquivo[100];

                printf("Digite o nome do arquivo .csv: ");

                scanf("%99s", arquivo);
                limpa_buffer();

                int carregados = carregarCSV(e, arquivo);

                if (carregados == -1) {
                    printf("Nao foi possivel importar o arquivo.\n");
                } else {
                    printf("\nImportacao concluida!\n");
                    printf("Produtos importados: %d\n", carregados);
                }
                
                break;

            case EXPORTAR:
                break;

            case EMITIR:
                break;

            case REALIZAR:
                break;
            
            case SAIR:
                break;
            
            default:
        }

    } while(out == 0);
    

    indiceLiberar(&indice);
    destruir_estoque(&e);

    return 0;
}