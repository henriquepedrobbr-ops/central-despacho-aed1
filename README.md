# Operação Temporal: Central de Despacho da Rede Elétrica

Trabalho Final da disciplina de **Algoritmos e Estruturas de Dados I (AED I)** — Universidade Federal de Pelotas (UFPel).

Sistema em linguagem C para gerenciar o cadastro de unidades consumidoras (UCs), abertura e priorização de chamados de emergência, despacho de equipes de campo e histórico de atendimentos. Todas as estruturas de dados foram implementadas manualmente do zero (sem bibliotecas prontas), e todos os dados utilizados nos testes são fictícios.

---

## Sumário

- [Compilação e Execução](#compilação-e-execução)
- [Organização dos Arquivos](#organização-dos-arquivos)
- [Estruturas de Dados Escolhidas e Justificativas](#estruturas-de-dados-escolhidas-e-justificativas)
- [Regras Técnicas Atendidas](#regras-técnicas-atendidas)
- [Verificação](#verificação)
- [Decisões de Projeto](#decisões-de-projeto)
- [Decisões Tomadas Onde o Enunciado É Omisso](#decisões-tomadas-onde-o-enunciado-é-omisso)

---

## Compilação e Execução

Requer `gcc` e `make`. Compila com `-Wall -Wextra` sem erros nem avisos.

```bash
make            # compila os binários 'central' e 'gerador'
./central       # execução interativa via menus
make clean      # remove objetos (.o), dependências (.d) e binários gerados
```

### Gerador de dados fictícios e testes automatizados

Modo menu (simula um operador digitando):

```bash
./gerador [instalacoes] [equipes] [chamados] [semente] > entrada.txt
./central < entrada.txt
```

Modo dados (grava arquivos fictícios e um roteiro de carga):

```bash
./gerador --dados [instalacoes] [equipes] [chamados] [semente]
./central < entrada_carga.txt
```

No modo `--dados` são criados `instalacoes.txt`, `equipes.txt`, `chamados.txt` (dados para inspeção) e `entrada_carga.txt` (roteiro completo consumido pela `central`). Valores padrão: `30 4 20 1`.

O modo menu escreve na saída padrão uma sequência completa de entradas simulando um operador (cadastros, buscas, atualização, remoção válida e bloqueada, duplicidades propositais, cancelamento, despachos com e sem equipe compatível, encerramentos, navegação paginada e consultas estratégicas ao histórico).

Atalhos disponíveis no [Makefile](Makefile):

```bash
make teste      # gera entrada.txt e executa a central com o fluxo simulado
make carga      # 100000 instalações, 8 equipes e 5000 chamados (saída em /dev/null)
make valgrind   # cenário de carga (2000/6/1500) sob valgrind --leak-check=full (Linux)
```

No Windows, a validação de memória foi feita com **Dr. Memory** e **AddressSanitizer**; os comandos e resultados estão na seção [Verificação](#verificação).

Se a entrada padrão atingir `EOF` em qualquer menu ou leitura, o programa encerra em cascata e libera toda a memória alocada.

### Persistência binária

Ao iniciar, a central carrega automaticamente `central.bin`, quando o arquivo existir. Ao sair normalmente ou receber `EOF`, grava nesse arquivo os cadastros de instalações e equipes e os chamados que ainda aguardam despacho. Os chamados pendentes mantêm suas faixas de urgência e a ordem FIFO. O formato tem assinatura e versão; se o arquivo estiver inválido ou incompleto, o sistema informa o problema e começa com estruturas vazias. Equipes que estavam em atendimento voltam como disponíveis; chamados já despachados e o histórico continuam apenas durante a execução atual.

---

## Organização dos Arquivos

```text
central-despacho-aed1/
├── Makefile            # Automação de compilação (-Wall -Wextra -Iinclude), testes e Valgrind
├── README.md           # Documentação, justificativas das estruturas e decisões de projeto
├── .gitignore          # Ignora binários, objetos (build/) e arquivos temporários
├── icon.ico            # Ícone do executável (Windows)
├── icon.rc             # Recurso de ícone compilado pelo windres
├── include/            # Cabeçalhos (.h) com interfaces e entidades
│   ├── estruturas.h    # Enums e structs Instalacao, Equipe, Chamado
│   ├── instalacoes.h   # Módulo 1 — Árvore AVL
│   ├── chamados.h      # Módulo 2 — Vetor de 3 filas FIFO
│   ├── equipes.h       # Módulo 3 — Listas encadeadas simples de equipes
│   ├── historico.h     # Módulo 4 — Lista duplamente encadeada
│   ├── menus.h         # Interface dos menus e do cabeçalho visual
│   ├── entrada.h       # Leitura segura via fgets + strtol
│   ├── nomes.h         # Conversão de enums para texto
│   └── terminal.h      # Cores ANSI, limpeza de tela e espera
├── src/                # Implementações (.c)
│   ├── main.c          # Inicialização, laço principal e liberação final
│   ├── menus.c         # Menus das fases de Abertura, Atendimento e Gestão/Histórico
│   ├── instalacoes.c   # Implementação da Árvore AVL
│   ├── chamados.c      # Implementação das filas de urgência
│   ├── equipes.c       # Implementação das listas e despacho de equipes
│   ├── historico.c     # Implementação do histórico paginado e consultas
│   ├── entrada.c       # Validação de inteiros, textos, \r\n e EOF
│   ├── nomes.c         # Nomes legíveis para tipos e status
│   └── terminal.c      # Terminal para Windows e POSIX (cores, limpeza, espera)
└── tests/              # Ferramentas de teste e simulação
    └── gerador.c       # Gerador de dados fictícios (modos menu e --dados)
```

| Diretório / Arquivo | Responsabilidade |
|---|---|
| `include/estruturas.h` | Enums (`TipoInstalacao`, `StatusInstalacao`, `TipoEquipe`, `StatusEquipe`, `TipoChamado`, `UrgenciaChamado`, `StatusChamado`) e structs `Instalacao`, `Equipe`, `Chamado` |
| `src/instalacoes.c` + `include/instalacoes.h` | **Módulo 1** — Árvore AVL indexada pelo número da UC |
| `src/chamados.c` + `include/chamados.h` | **Módulo 2** — Vetor de 3 filas encadeadas FIFO (uma por faixa de urgência) |
| `src/equipes.c` + `include/equipes.h` | **Módulo 3** — Duas listas simplesmente encadeadas (`disponiveis` e `em atendimento`) |
| `src/historico.c` + `include/historico.h` | **Módulo 4** — Lista duplamente encadeada com paginação de 5 itens e consultas estratégicas |
| `src/entrada.c` + `include/entrada.h` | Leitura segura com `fgets` + `strtol` (validação de faixa, tratamento de `\r\n` e saída limpa em `EOF`) |
| `src/nomes.c` + `include/nomes.h` | Conversão dos enums de tipos e status para texto legível |
| `src/terminal.c` + `include/terminal.h` | Cores ANSI, limpeza de tela e espera, com implementação para Windows e POSIX |
| `src/menus.c` + `include/menus.h` | Menus das fases de Abertura, Atendimento e Gestão/Histórico e cabeçalho visual padrão |
| `src/main.c` | Apenas inicialização, laço do menu principal e liberação final das estruturas |
| `tests/gerador.c` | Gerador de dados fictícios nos modos menu e `--dados` (testes funcionais, de carga e de memória) |
| `Makefile` | Automação de compilação (`-Wall -Wextra -Iinclude`), geração de objetos em `build/`, teste e Valgrind |

---

## Estruturas de Dados Escolhidas e Justificativas

O sistema utiliza **quatro estruturas de dados distintas**, cada uma escolhida de acordo com o volume de dados, os padrões de acesso e as restrições operacionais de seu módulo:

### Visão Comparativa

| Módulo | Estrutura Escolhida | Complexidade Principal | Alternativa Descartada e Motivo |
|---|---|---|---|
| **1. Instalações** | **Árvore AVL** (chave: `uc`) | Busca, inserção e remoção em $O(\log n)$ garantido | **ABB simples:** degenera para $O(n)$ com UCs em ordem. **Vetor/Lista:** busca ou inserção em $O(n)$, inviável para milhões de UCs. |
| **2. Chamados** | **Vetor de 3 Filas FIFO** | Abertura $O(1)$ na fila; despacho $O(1)$; cancelamento $O(n)$ | **Heap binária:** exige $O(\log n)$ por inserção/remoção, critério extra de desempate FIFO e não permite pular prioridade bloqueada em $O(1)$. |
| **3. Equipes** | **Duas Listas Simplesmente Encadeadas** | Cadastro, despacho e encerramento em $O(e)$ (com $e$ pequeno) | **Vetor estático:** limita quantidade de equipes ou exige deslocamentos; dificulta reaproveitar o mesmo nó entre estados. |
| **4. Histórico** | **Lista Duplamente Encadeada** | Registro no fim $O(1)$; avançar/voltar página $O(1)$; consultas $O(h)$ | **Lista simplesmente encadeada:** voltar uma página exigiria percorrer desde o início ($O(h)$ por clique em vez de $O(1)$). |

---

### Por que cada estrutura foi escolhida

#### Módulo 1 — Registro de Instalações: Árvore AVL (`instalacoes.c`)
- **Problema:** a distribuidora mantém **milhões de unidades consumidoras** e o sistema precisa localizar uma UC instantaneamente no recebimento de chamados, impedir UCs duplicadas, permitir atualizações/remoções e listar instalações ordenadas pela UC (sem energia ou por tipo), rodando em computador antigo com poucos recursos.
- **Por que Árvore AVL:**
  - Garante altura estritamente balanceada ($|h_{\text{esq}} - h_{\text{dir}}| \le 1$), mantendo **busca, inserção e remoção em $O(\log n)$ no pior caso**, mesmo para milhões de registros.
  - Evita a degeneração para $O(n)$ que ocorreria em uma Árvore Binária de Busca (ABB) comum caso as UCs fossem cadastradas em sequência crescente ou decrescente.
  - O percurso **em-ordem** entrega naturalmente as listagens ordenadas pelo número da UC, algo que uma tabela hash não fornece sem ordenação adicional.
  - Um cabeçalho `ArvoreInstalacoes` mantém a raiz e o contador `sem_energia`, atualizado em $O(1)$ na abertura, no cancelamento e no encerramento do atendimento. Assim, contar instalações sem energia não exige percorrer a árvore; apenas a listagem continua $O(n)$.
  - O nome do titular usa `TAM_NOME_TITULAR = 64` (63 caracteres + terminador), em vez dos 100 bytes anteriores. A decisão reduz em 36 bytes cada `Instalacao` (economia de 3,6 MB em 100 mil UCs e de 36 MB em 1 milhão) e ainda cobre com folga nomes reais e razões sociais comuns. `ler_texto` e `atualizar_instalacao` truncam com segurança nomes maiores.
  - Na remoção de nó com dois filhos, apenas os ponteiros `dados` são trocados com o sucessor em-ordem, evitando cópia da struct `Instalacao`.

#### Módulo 2 — Central de Chamados: Vetor de 3 Filas Encadeadas FIFO (`chamados.c`)
- **Problema:** em temporais chegam milhares de chamados simultâneos, classificados em exatamente **3 faixas fixas de urgência** (`1 - Risco à vida`, `2 - Serviço essencial`, `3 - Demais casos`), com desempate estrito por ordem de chegada (FIFO) e sem travar caso falte equipe especializada para o chamado de maior urgência.
- **Por que Vetor de 3 Filas FIFO:**
  - Como existem apenas 3 prioridades discretas (`NUM_NIVEIS_URGENCIA = 3`), não há necessidade de uma *heap* (fila de prioridades genérica com custo $O(\log n)$). Cada faixa tem sua própria fila encadeada com ponteiros `inicio` e `fim`.
  - **Enfileirar (abrir chamado)** na fila correta e **desenfileirar (despachar)** da primeira fila não vazia compatível são operações **$O(1)$**.
  - A ordem de chegada dentro de cada faixa (regra de empate) é preservada automaticamente pela política FIFO da fila, sem necessidade de campos extras de *timestamp* ou contador sequencial.
  - **O próprio `Chamado` é o nó da fila:** os campos `prox` e `ant` ficam dentro da entidade e são reutilizados primeiro pela fila de urgência e depois pelo histórico. Não existem `NoFila` nem `NoHistorico` separados, portanto não há `malloc`/`free` na transição entre estruturas.
  - **Despacho sem bloqueio em $O(1)$:** como chamados `Fio caido` (exigem `Linha viva`) ficam exclusivamente na fila `0` (urgência 1) e os demais tipos (exigem `Rede`) ficam nas filas `1` e `2`, basta inspecionar o início de cada fila para despachar o mais urgente que possua equipe disponível, mantendo o chamado sem equipe no início de sua fila sem perder a prioridade.
  - O cancelamento no meio da fila é $O(n)$ (decisão consciente, pois cancelamentos são raros comparados à abertura e ao despacho em massa), enquanto a verificação de chamado duplicado é **$O(\log n)$** ao consultar diretamente o `status` (`INST_SEM_ENERGIA`) na AVL.

#### Módulo 3 — Equipes e Despacho: Duas Listas Simplesmente Encadeadas (`equipes.c`)
- **Problema:** o número de equipes em campo é reduzido, cada equipe atende apenas um chamado por vez, e o despacho deve ser **justo** (a equipe disponível há mais tempo tem preferência), escolhendo a primeira equipe livre com a especialidade exigida pelo chamado.
- **Por que Duas Listas Simplesmente Encadeadas (`disp` e `atend`):**
  - **Justiça por construção:** ao cadastrar uma equipe ou encerrar seu atendimento, o nó é inserido no **fim** da lista de disponíveis (`disp_fim`). Assim, quem está ocioso há mais tempo fica naturalmente mais próximo de `disp_inicio`.
  - **Seleção no meio da lista:** se a primeira equipe disponível não tiver a especialidade adequada (`Linha viva` vs `Rede`), percorremos a lista até a primeira compatível e a removemos do meio mantendo o ponteiro `anterior`.
  - **Reaproveitamento de nó:** como o número de equipes é pequeno e a movimentação ocorre sempre entre "disponíveis" e "em atendimento", o mesmo `NoEquipe` é desligado de uma lista e religado na outra alterando apenas ponteiros (`prox`, `inicio`, `fim`), sem `free`/`malloc` nem cópia da struct `Equipe`.

#### Módulo 4 — Encerramento e Histórico: Lista Duplamente Encadeada (`historico.c`)
- **Problema:** todo chamado concluído ou cancelado deve ser arquivado em ordem cronológica de encerramento, permitindo **navegação paginada de 5 em 5 itens para frente e para trás**, além de consultas estratégicas (por equipe, por UC, cancelados e por tipo).
- **Por que Lista Duplamente Encadeada:**
  - **Inserção no fim em $O(1)$** via ponteiro `fim`, preservando a ordem em que os chamados foram encerrados.
  - **Paginação bidirecional eficiente:** com os ponteiros `prox` e `ant`, avançar ou voltar uma página move o cursor exatamente `ITENS_POR_PAGINA` (`5`) nós em tempo constante $O(1)$, sem precisar reiniciar do começo da lista a cada retorno de página (como ocorreria em uma lista simplesmente encadeada).
  - **Mesmo nó do chamado:** ao sair da fila ou do atendimento, o `Chamado` é religado no fim do histórico apenas ajustando `ant` e `prox`; a entidade não é copiada nem realocada.
  - Suporta diretamente todas as quatro consultas estratégicas solicitadas sobre os chamados armazenados.

---

## Regras Técnicas Atendidas

- **Compilação limpa:** compila com `gcc -Wall -Wextra` sem erros nem avisos.
- **Alocação única:** cada `Instalacao`, `Chamado` e `Equipe` é alocada uma única vez na heap; as estruturas guardam apenas ponteiros para essas entidades.
- **Reaproveitamento de nós e zero cópias de entidades:**
  - `NoEquipe` é reaproveitado diretamente entre as listas de disponíveis e em atendimento.
  - O próprio `Chamado` carrega `prox` e `ant` e é usado como nó da fila de urgência e do histórico. O mesmo bloco de memória criado na abertura percorre fila, atendimento e histórico, sem cópia e sem `free`/`malloc` na troca de estrutura.
  - Na AVL, remoções com dois filhos trocam apenas os ponteiros `dados`.
- **Zero vazamentos de memória:** todas as quatro estruturas são integralmente liberadas no encerramento normal ou por `EOF` (inclusive chamados ainda pendentes na fila ou em atendimento ativo). Validado com **Dr. Memory** e **AddressSanitizer**; os comandos e resultados estão na seção [Verificação](#verificação).

---

## Verificação

Os testes abaixo foram executados no ambiente de desenvolvimento. O alvo `make valgrind` é destinado a Linux; no Windows nativo, a checagem de memória foi feita com Dr. Memory e AddressSanitizer.

| Verificação | Comando | Resultado |
|---|---|---|
| Compilação limpa | `make clean && make` | Compilou `central` e `gerador` sem erros nem avisos com `-Wall -Wextra` |
| Fluxo funcional | `make teste` | Executou o roteiro simulado completo (cadastros, buscas, atualizações, remoções, abertura, cancelamento, despachos, encerramentos e histórico) |
| Carga | `make carga` | Processou 100000 instalações, 8 equipes e 5000 chamados; concluído com saída descartada em `/dev/null` (≈3 min neste ambiente) |
| Memória — Dr. Memory | `drmemory -batch -- central.exe < e.txt` | `0` bytes vazados, `0` vazamentos possíveis e `0` handles vazados; os únicos relatos são 2 stack probes do CRT do MinGW, sem erros de heap |
| Memória — AddressSanitizer | compilação com MSVC `/fsanitize=address` | Cenários normal e de carga terminaram sem relatos de erro (detecção de vazamentos não é suportada no Windows) |
| Cenário manual | UC2 (essencial) e UC1 (residencial) com equipes `Rede`; UC3 (`Fio caído`) sem equipe `Linha viva` | UC2 e UC1 despachados; UC3 permaneceu na fila e a consulta exibiu `Chamado mais urgente aguardando equipe Linha viva: UC 3` |

O cenário manual confirma a regra de bloqueio seletivo: o chamado de maior urgência sem equipe compatível não impede o despacho dos demais, mas permanece no início de sua fila e é destacado na consulta.

Os dois relatos do Dr. Memory no modo completo são *stack probes* de 8 bytes além do topo da pilha em `_pei386_runtime_relocator` e `__pformat_int` (CRT/biblioteca do MinGW), sem relação com a heap ou com as estruturas do projeto. No modo `-leaks_only`, o relatório de vazamentos é limpo.

> **Valgrind no Windows:** o alvo `make valgrind` executa `valgrind --leak-check=full ...` e deve ser usado em Linux (ou WSL). Como o Valgrind não roda nativamente no Windows, a validação local foi feita com Dr. Memory e AddressSanitizer.

---

## Decisões de Projeto

1. **Chamado duplicado:** verificado em $O(\log n)$ pelo status da instalação (`INST_SEM_ENERGIA`) na AVL. Se já existir solicitação aberta ou em atendimento para a UC, o novo chamado é recusado e o operador é informado.
2. **Especialidade da equipe:** `Fio caido` exige equipe `Linha viva`; os demais tipos (`Poste danificado`, `Transformador com defeito`, `Falta de energia`) exigem equipe `Rede`.
3. **Falta de equipe adequada:** o despacho escolhe o chamado mais prioritário **para o qual haja equipe disponível compatível**, mantendo o chamado sem equipe no início de sua fila para não paralisar a operação.
4. **Cancelamento:** permitido apenas enquanto o chamado estiver pendente na fila (antes do despacho). A instalação volta para `INST_COM_ENERGIA` e o chamado vai para o histórico como `Cancelado` com equipe vazia.
5. **Remoção de instalação:** bloqueada enquanto a instalação estiver `INST_SEM_ENERGIA`, evitando deixar chamados órfãos.
6. **Urgência fixa na abertura:** atualizar o tipo da instalação posteriormente não recalcula a urgência de um chamado já aberto.
7. **Consulta ao próximo chamado:** mostra o próximo chamado **efetivamente despachável** (aquele cuja especialidade tem equipe livre). Se o topo absoluto da fila for um `Fio caido` sem equipe `Linha viva`, o sistema também exibe o aviso `Chamado mais urgente aguardando equipe Linha viva: UC X`.
8. **Contador de instalações sem energia:** mantido no cabeçalho da AVL e atualizado em $O(1)$ na abertura, no cancelamento e no encerramento do atendimento. A listagem continua percorrendo a árvore em-ordem.
9. **Nome do titular:** limitado a `TAM_NOME_TITULAR = 64` para reduzir a memória por instalação; entradas maiores são truncadas com segurança.
10. **Validação de entrada:** toda leitura usa `entrada.c` (`fgets` + `strtol`), rejeitando números fora da faixa, entradas vazias/só espaços e tratando quebras `\r\n` e `EOF`.
11. **Entrada redirecionada no Windows:** a codepage do console é ajustada com `SetConsoleOutputCP`/`SetConsoleCP` em vez de `system("chcp ...")`, pois um comando externo com `stdin` redirecionado pode consumir a entrada e encerrar o programa em `EOF`. Assim, `./central < arquivo` funciona também no Windows.

---

## Decisões Tomadas Onde o Enunciado É Omisso

Os pontos abaixo foram decididos e implementados de forma explícita, sem depender de comportamento implícito:

- **Falta de equipe especializada:** quando o chamado mais urgente (`Fio caido`) não possui equipe `Linha viva` livre, o despacho **não trava**: atende os próximos chamados compatíveis com equipes de `Rede` e mantém o urgente na frente da fila. A consulta ao próximo chamado informa o bloqueio com a mensagem `Chamado mais urgente aguardando equipe Linha viva: UC X`.
- **Atendimento de chamados comuns por `Linha viva`:** equipes de `Linha viva` **não** atendem chamados comuns (`Poste danificado`, `Transformador com defeito`, `Falta de energia`). Esses chamados exigem equipe `Rede`; a especialidade é tratada como requisito rígido, não como preferência.
- **Chamado de `Fio caido` em UC que já possui outro chamado aberto:** a abertura é **recusada** com aviso de solicitação já existente, sem escalonamento automático para outro tipo de equipe nem criação de chamado secundário. É uma limitação conhecida: o sistema mantém um único chamado por UC e não modela múltiplos problemas simultâneos na mesma instalação.
- **Cancelamento após despacho:** o cancelamento é permitido **somente antes do despacho**. Depois que uma equipe assume o chamado, o encerramento deve ocorrer pelo fluxo de atendimento; não há cancelamento de chamado em campo.
- **Prioridade e ordem de chegada:** dentro da mesma faixa de urgência vale FIFO. O despacho pode pular a faixa mais urgente quando não há equipe compatível, mas nunca reordena os chamados dentro de uma faixa.
