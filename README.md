# Operação Temporal: Central de Despacho da Rede Elétrica

Trabalho Final da disciplina de **Algoritmos e Estruturas de Dados I (AED I)** — Universidade Federal de Pelotas (UFPel).

Sistema em C para gerenciar o cadastro de unidades consumidoras (UCs), abertura e priorização de chamados de emergência, despacho de equipes em campo e histórico de atendimentos. Todas as estruturas de dados foram implementadas manualmente como Tipos Abstratos de Dados (TADs) genéricos com ponteiros `void *`, nós encapsulados nos arquivos `.c` e callbacks por ponteiro de função.

## Sumário

- [Compilação e Execução](#compilação-e-execução)
- [Organização dos Arquivos](#organização-dos-arquivos)
- [Estruturas de Dados e Decisões Técnicas](#estruturas-de-dados-e-decisões-técnicas)
- [Decisões Onde o Enunciado É Omisso](#decisões-onde-o-enunciado-é-omisso)
- [Verificação](#verificação)

## Compilação e Execução

Requer `gcc` e `make`. Todos os módulos são compilados separadamente com `-Wall -Wextra` sem warnings ou erros.

```bash
make            # compila os binários 'central' e 'gerador'
./central       # execução interativa via menus
make clean      # remove objetos (.o), dependências (.d) e binários gerados
```

### Gerador de dados fictícios e testes

Modo menu (gera na saída padrão uma sequência de entradas simulando o uso completo do sistema):

```bash
./gerador [instalacoes] [equipes] [chamados] [semente] > entrada.txt
./central < entrada.txt
```

Modo dados (grava `instalacoes.txt`, `equipes.txt`, `chamados.txt` e o roteiro `entrada_carga.txt`):

```bash
./gerador --dados [instalacoes] [equipes] [chamados] [semente]
./central < entrada_carga.txt
```

Valores padrão do gerador: `30 4 20 1`. Alvos disponíveis no [Makefile](Makefile):

```bash
make teste      # gera entrada.txt e executa o fluxo simulado
make carga      # 100000 instalações, 8 equipes e 5000 chamados
make valgrind   # cenário de carga (2000/6/1500) sob valgrind (Linux)
```

Se a entrada padrão atingir `EOF` em qualquer menu ou leitura, o programa encerra de forma limpa e libera toda a memória alocada.

### Persistência binária

Ao iniciar, o sistema carrega automaticamente `central.bin` caso exista. Ao sair normalmente ou por `EOF`, salva instalações, equipes, chamados pendentes e histórico. As filas mantêm as faixas de urgência e a ordem FIFO. O arquivo possui assinatura e versão, é gravado primeiro em arquivo temporário e substituído somente após a gravação completa. Arquivos da versão anterior (versão 1, sem histórico persistido) continuam compatíveis e são atualizados para a versão atual na próxima gravação. Se o arquivo estiver inválido ou incompleto, os dados parciais são descartados e o sistema inicia vazio. Equipes que estavam em atendimento retornam como disponíveis ao recarregar.

## Organização dos Arquivos

O projeto é dividido em três camadas: **TADs genéricos**, **Domínio** e **Interface/I/O**.

```text
central-despacho-aed1/
├── Makefile
├── README.md
├── .gitignore
├── icon.ico
├── icon.rc
├── include/
│   ├── avl.h           # TAD Árvore AVL genérica (opaco)
│   ├── fila.h          # TAD Fila FIFO genérica (opaco)
│   ├── lista.h         # TAD Lista simplesmente encadeada genérica (opaco)
│   ├── lista_dupla.h   # TAD Lista duplamente encadeada + iterador (opacos)
│   ├── estruturas.h    # Enums e structs Instalacao, Equipe, Chamado
│   ├── instalacoes.h   # Módulo 1 — Cadastro e controle de UCs
│   ├── chamados.h      # Módulo 2 — Central de chamados por urgência
│   ├── equipes.h       # Módulo 3 — Gestão e despacho de equipes
│   ├── historico.h     # Módulo 4 — Histórico e consultas
│   ├── menus.h         # Menus interativos e paginação do histórico
│   ├── entrada.h       # Leitura segura com fgets + strtol
│   ├── nomes.h         # Conversão de enums para texto
│   ├── persistencia.h  # Salvamento e carga em central.bin
│   └── terminal.h      # Cores ANSI, limpeza de tela e pausa
├── src/
│   ├── avl.c
│   ├── fila.c
│   ├── lista.c
│   ├── lista_dupla.c
│   ├── instalacoes.c
│   ├── chamados.c
│   ├── equipes.c
│   ├── historico.c
│   ├── main.c
│   ├── menus.c
│   ├── entrada.c
│   ├── nomes.c
│   ├── persistencia.c
│   └── terminal.c
└── tests/
    └── gerador.c       # Gerador de entradas fictícias para teste e carga
```

## Estruturas de Dados e Decisões Técnicas

### TADs genéricos e encapsulamento

As quatro estruturas (`AVL`, `Fila`, `Lista` e `ListaDupla`) armazenam `void *` e mantêm tanto o descritor quanto `struct no` definidos apenas nos respectivos `.c`. Operações que dependem do tipo concreto recebem callbacks (`Comparar`, `Imprimir`, `Liberar`, `Visitar`).

| Módulo de Domínio | TAD Utilizado | Complexidade Principal | Motivo da Escolha |
|---|---|---|---|
| **1. Instalações** | **Árvore AVL** (`uc`) | Busca, inserção e remoção em $O(\log n)$ | Mantém a árvore balanceada mesmo com UCs inseridas em ordem crescente e gera listagens ordenadas em-ordem. |
| **2. Chamados** | **Vetor de 3 Filas FIFO** | Abertura $O(1)$, despacho $O(1)$, cancelamento $O(n)$ | Existem 3 faixas fixas de urgência; evita o custo $O(\log n)$ de uma *heap* e garante desempate FIFO dentro de cada faixa. |
| **3. Equipes** | **Duas Listas Simples** | Cadastro $O(1)$ / despacho e conclusão $O(e)$ | Separa `lista_equipes_disponiveis` e `lista_equipes_ocupadas` sem acoplar estado de fila dentro dos nós de domínio. |
| **4. Histórico** | **Lista Duplamente Encadeada** | Registro no fim $O(1)$, paginação $O(1)$, consultas $O(h)$ | Permite avançar e voltar páginas de 5 itens com `ListaDuplaIter` sem percorrer desde o início a cada página. |

### Detalhes de implementação por módulo

- **Instalações (`instalacoes.c`):** `ArvoreInstalacoes` encapsula `AVL *avl` e o contador `sem_energia` atualizado em $O(1)$. Cada `Instalacao` possui a flag `tem_chamado` (inicializada com `0`), atualizada na abertura, cancelamento e encerramento de chamados. Consultas de status por UC, prevenção de duplicidade, bloqueio de remoção da UC e pré-checagem de cancelamento consultam diretamente essa flag na AVL em $O(\log n)$, evitando varreduras nas filas de chamados e na lista de equipes. O nome do titular usa `TAM_NOME_TITULAR = 64` para reduzir o consumo de memória em bases grandes.
- **Chamados (`chamados.c`):** `CentralChamados` usa um vetor com 3 instâncias de `Fila *`. A abertura, consulta do próximo e despacho usam operações FIFO (`fila_enfileirar`, `fila_frente` e `fila_desenfileirar`). A busca e o cancelamento usam callbacks públicos de comparação; a listagem e a persistência percorrem a fila sem removê-la nem alterar sua ordem.
- **Equipes (`equipes.c`):** `GestaoEquipes` instancia `lista_equipes_disponiveis` e `lista_equipes_ocupadas` via `lista_criar()` e usa estritamente a interface pública de `Lista`. Novas equipes e equipes que encerram atendimento vão para o fim de `lista_equipes_disponiveis`, garantindo preferência a quem aguarda há mais tempo. Ao despachar, a primeira equipe livre com a especialidade necessária é removida da lista de disponíveis e inserida em `lista_equipes_ocupadas`.
- **Histórico (`historico.c` e `menus.c`):** `HistoricoChamados` encapsula `ListaDupla *lista`, mantendo o módulo de domínio livre de leitura de entrada. A paginação bidirecional (5 itens por página) fica na camada de interface (`menus.c`), usando o iterador opaco `ListaDuplaIter`.

## Decisões Onde o Enunciado É Omisso

- **Falta de equipe especializada:** se o chamado mais urgente (`Fio caido`) não possuir equipe `Linha viva` disponível, o despacho não trava: atende o próximo chamado compatível com equipe `Rede` e mantém o urgente no início da sua fila. A consulta ao próximo chamado exibe o aviso `Chamado mais urgente aguardando equipe Linha viva: UC X`.
- **Especialidade rígida:** equipes `Linha viva` atendem apenas `Fio caido`, e os demais tipos exigem equipe `Rede`.
- **Um chamado ativo por UC:** a abertura de um segundo chamado para uma UC com `tem_chamado == 1` é recusada.
- **Cancelamento apenas antes do despacho:** após uma equipe assumir o chamado, o encerramento ocorre somente pela conclusão do atendimento.
- **Urgência fixa na abertura:** alterar o tipo da instalação depois não recalcula a urgência de um chamado já aberto.

## Dúvidas encaminhadas ao professor

Não houve dúvidas encaminhadas ao professor durante o desenvolvimento.

## Verificação

| Verificação | Comando | Resultado |
|---|---|---|
| Compilação | `make clean && make` | Confirmada sem erros ou avisos com `-Wall -Wextra`. |
| Memória (Linux) | `make valgrind` | Confirmada: 0 erros e nenhum vazamento no cenário de 2000 instalações, 6 equipes e 1500 chamados. |
| Fluxo funcional | `make teste` | Alvo disponível para executar o roteiro fictício do gerador. |
| Carga | `make carga` | Alvo disponível para processar 100000 instalações, 8 equipes e 5000 chamados. |

O alvo `make valgrind` executa em `build/` para não ler nem sobrescrever o `central.bin` do diretório do projeto. Para verificar persistência, execute `central` duas vezes no mesmo diretório e confira cadastros, chamados pendentes e histórico após a segunda inicialização. Arquivos da versão 1, que não armazenavam histórico, continuam sendo lidos e convertidos para a versão atual na próxima gravação.
