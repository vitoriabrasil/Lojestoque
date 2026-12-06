#include <stdio.h>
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
    
    int out = 0, id;
    do{
        printf("=============MENU==============\n");
        printf("(1) Cadastro de lote de produto\n");
        printf("(2) Alterar informacoes de produto\n");
        printf("(3) Remover lote do estoque\n");
        printf("(4) Buscar informacoes de lote\n");
        printf("(5) Importar base CSV\n");
        printf("(6) Exportar base CSV\n");
        printf("(7) Emitir Relatorio\n");
        printf("(8) Realizar experimentos\n");
        printf("(9) Sair\n");
        printf("==============================\n");
        printf("Digite a opcao desejada: ");

        int op;
        scanf("%d",&op);
        limpa_buffer();

        switch(op){
            case CADASTRO:
                if(cadastrarProduto(e) != 1) printf("ERRO.\n\n");
                else printf("Cadastro realizado com sucesso!\n\n");

                break;

            case ALTERAR:
                printf("Por favor, inserir o ID do lote a ser alterado: ");
                scanf("%d",&id);

                if(alterarProduto(e,id) != 1) printf("ERRO.\n\n");
                else printf("Alteracao realizada com sucesso!\n\n");

                break;

            case REMOVER:
                printf("Por favor, inserir o ID do lote a ser removido: ");
                scanf("%d",&id);

                if(removerProduto(e,id) != 1) printf("ERRO.\n\n");
                else printf("Remocao realizada com sucesso!\n\n");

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
                    printf("\nMetodo de busca invalido!\n\n");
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
                    printf("Preco: R$ %.2f\n", produto_preco(p));
                    printf("Quantidade: %d\n\n", produto_qtd(p));
                }
                else if(resultado == 0){
                    printf("\nProduto nao encontrado!\n\n");
                }
                else{
                    printf("\nErro ao realizar a consulta!\n\n");
                }
                
                break;

            case IMPORTAR: {
                char arquivo[100];

                printf("Digite o nome do arquivo .csv (colocar .csv no final): ");

                scanf("%99s", arquivo);
                limpa_buffer();

                int carregados = carregarCSV(e, arquivo);

                if (carregados == -1) {
                    printf("Nao foi possivel importar o arquivo.\n\n");
                } else {
                    printf("\nImportacao concluida!\n");
                    printf("Produtos importados: %d\n\n", carregados);
                }
                
                break;
            }

            case EXPORTAR: {
                char arquivo[100];

                printf("Digite o nome do arquivo .csv a ser criado (colocar .csv no final): ");

                if (scanf("%99s", arquivo) != 1) {
                    limpa_buffer();
                    printf("Nome de arquivo invalido.\n");
                    break;
                }

                limpa_buffer();

                int gravados = exportarCSV(e, arquivo);

                if (gravados == -1) {
                    printf("Nao foi possivel exportar o estoque.\n");
                } else {
                    printf("\nExportacao concluida!\n");
                    printf("Produtos exportados: %d\n\n", gravados);
                }

                break;
            }

            case EMITIR: {
                int metodo;

                printf("\n------- Metodos de Ordenacao -------\n");
                printf("(1) Insertion Sort\n");
                printf("(2) Merge Sort\n");
                printf("(3) Heap Sort\n");
                printf("Escolha o metodo: ");

                if (scanf("%d", &metodo) != 1) {
                    limpa_buffer();
                    printf("Entrada invalida.\n\n");
                    break;
                }

                limpa_buffer();

                if (metodo < ORD_INSERTION || metodo > ORD_HEAP) {
                    printf("Metodo de ordenacao invalido!\n\n");
                    break;
                }
                
                char salvar;
                const char *nomeArquivo = NULL;
                char arquivo[100];

                printf("Deseja salvar o relatorio em um arquivo .csv? (s/n): ");
                scanf(" %c", &salvar);
                limpa_buffer();

                if (salvar == 's' || salvar == 'S') {
                    printf("Digite o nome do arquivo .csv: ");
                    scanf("%99s", arquivo);
                    limpa_buffer();

                    nomeArquivo = arquivo;
                }
                else if (salvar != 'n' && salvar != 'N') {
                    printf("Opcao invalida!\n\n");
                    break;
                }

                if (gerarRelatorio(e, metodo, nomeArquivo)) {
                    printf("\nRelatorio gerado com sucesso!\n\n");
                }
                else {
                    printf("\nErro ao gerar relatorio!\n\n");
                }

                break;
            }

            case REALIZAR: {
                int sub;

                printf("\n------- Realizar experimentos -------\n");
                printf("(1) Experimentos de busca, hash e ordenacao (cerca de 30 s)\n");
                printf("(2) Testes de correcao\n");
                printf("Escolha: ");

                if (scanf("%d", &sub) != 1) {
                    limpa_buffer();
                    printf("Entrada invalida.\n\n");
                    break;
                }

                limpa_buffer();

                if (sub == 1) {
                    if (executarExperimentos()) printf("\nExperimentos concluidos. Veja a pasta resultados/\n\n");
                    else printf("\nExperimentos nao realizados: crie a pasta 'resultados' ao lado do executavel.\n\n");
                }
                else if (sub == 2) {
                    if (executarTestes() == 0) printf("\nTodos os testes passaram.\n\n");
                    else printf("\nHa testes falhando! Veja as linhas [FALHOU] acima.\n\n");
                }
                else {
                    printf("Opcao invalida!\n\n");
                }

                break;
            }
            
            case SAIR:
                printf("Encerrando o sistema...\n");
                out = 1;
                break;
            
            default:
                break;
        }

    } while(out == 0);

    indiceLiberar(&indice);
    destruir_estoque(&e);

    return 0;
}
