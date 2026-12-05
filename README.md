# Lojestoque 

Projeto final de SSC0503 (Introdução à Ciência de Computação II, ICMC-USP).
Estoque de produtos de roupa com lista duplamente encadeada, tabela hash (encadeamento),
três ordenações (Insertion, Merge, Heapsort) e quatro buscas (sequencial, binária, por salto, hash).

## Arquivos
- `Lojestoque.c` / `Lojestoque.h` — módulo completo (produtos, hash, ordenações, buscas, relatório, CSV)
- `experimentos.c` — testes de correção e experimentos (busca, hash e ordenação)
- `graficos.py`, `graficos_ordenacao.py` — gráficos e tabelas a partir dos CSV em `resultados/`
- `Makefile` — compilação e execução

## Como executar
    make testes          # compila e roda os testes de correção
    make experimentos    # roda os experimentos e gera os gráficos em resultados/graficos/

Requisitos: gcc, make, python3 com matplotlib.


## FALTA
- main.c -> em processo
- ~~exportação da base em CSV~~
- o CSV das ordenações não tem a coluna de movimentações
- ~~o indiceReconstruir recusa a lista fora de ordem, melhor simplesmente ordenar por ORD_ID e fazer normalmente~~
- ~~arrumar para não aceitar zero como preço~~

## VERSÕES ANTERIORES 
as versões anteriores do git antes da atualização está na pasta "versões anterioes", dentro estão os zips com os conteúdos das branchs antes d atualização

## Como atualizar o sistema? 

Fluxo de trabalho com comandos no terminal:

    ----Fluxo típico de trabalho (ex: criar a feature de perfil do usuario)
    1. Partir da branch base
    	git checkout dev
    	git pull
    2. Criar a branch da feature
    	git checkout -b feature/user-profile
    3. Codar normalmente
    	git add .
    	git commit -m "feat: tela de perfil do usuario pronta"
    4. Atualizr a branch com mudanças da dev(se necessário)
    	git checkout dev
    	git pull
    	git checkout feature/user-profile
    	git merge dev
    5. Finalizar a feature
    	Cria-se o PR pelo GitHub mesmo ou
    	git checkout main
    	git merge feature/user-profile		->faz o merge normalmente
    6. Apagar a branch
    	git branch -d feature/user-profile

Fluxo de trabalho simples: 

    1. Atualizar o projeto
    - Abra o GitHub Desktop.
    - Selecione a branch main (a versão do projeto em desenvolvimento).
    - Clique em Fetch origin e, se aparecer, em Pull origin.
    
    Por quê? Para baixar as alterações mais recentes feitas por outras pessoas e começar com a versão atualizada do projeto.
    
    2. Criar uma nova branch
    - Clique no nome da branch atual.
    - Selecione New Branch.
    - Dê o nome feature/user-profile.
    - Confirme a criação a partir da branch main.
    - 
    Por quê? A branch é como uma cópia separada do projeto, na qual você pode trabalhar sem alterar diretamente o código dos outros.
    
    . Desenvolver e salvar as alterações
    - Abra o projeto no editor de código.
    - Faça as alterações necessárias para criar a tela de perfil.
    - Volte ao GitHub Desktop.
    - Confira os arquivos que foram modificados.
    - Escreva um pequeno resumo do que foi feito.
    - Clique em Commit.
      
    Por quê? O Commit funciona como um ponto de salvamento. Ele registra as alterações feitas até aquele momento.
    
    4. Atualizar sua branch (se necessário)
    - Selecione a branch main e baixe as atualizações.
    - Volte para feature/user-profile.
    - Selecione a opção de mesclar (Merge) a branch dev com a sua branch atual.
      
    Por quê? Outras pessoas podem ter feito alterações no projeto enquanto você trabalhava. Assim, você incorpora essas mudanças à sua funcionalidade.
    
    5. Enviar a funcionalidade para o projeto
    - Clique em Publish branch, caso ainda não tenha publicado sua branch.
    - Clique em Create Pull Request.
    - No GitHub, crie o Pull Request com destino à branch main.
    - Aguarde a revisão e aprovação.
    - Depois da aprovação, clique em Merge pull request.
      
    Por quê? É como entregar seu trabalho para revisão antes de adicioná-lo oficialmente ao projeto. Assim, outras pessoas podem verificar se está tudo certo.
    
    6. Apagar a branch
    - Depois que o Pull Request for integrado, volte ao GitHub Desktop.
    - Selecione outra branch, como main.
    - Exclua a branch feature/user-profile.
      
    Por quê? Como a funcionalidade já foi adicionada ao projeto, não precisamos mais daquela branch. Isso mantém o repositório organizado.

Cada pessoa deve criar uma branch para cada funcionalidade ou tarefa. Assim, todos conseguem trabalhar no mesmo projeto sem modificar diretamente o trabalho uns dos outros.
