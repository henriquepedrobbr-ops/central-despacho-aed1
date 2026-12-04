#include <stdio.h>
#include <stdlib.h>
#include "estruturas.h"
#include "instalacoes.h"
#include "chamados.h"
#include "equipes.h"
#include "historico.h"
#include "entrada.h"
#include "nomes.h"
#include "terminal.h"

#define MSG_TIPO_INST "Tipo (1-Residencial, 2-Comercial, 3-Industrial, 4-Servico Essencial): "
#define MSG_TIPO_CHM  "Problema (1-Fio caido, 2-Poste danificado, 3-Transformador com defeito, 4-Falta de energia): "

// Se ler_int ou ler_texto retornarem 0 (fim do arquivo), os menus vao
// retornando e o main libera tudo no final.
static void menu_instalacoes(NoAVL **raiz) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf(BOLD BLUE   "                |" RESET BOLD WHITE "      GERENCIAR INSTALACOES (MODULO 1)       " BOLD BLUE "|\n" RESET);
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Cadastrar instalacao\n");
        printf(BOLD GREEN "                          [2]" RESET " Buscar instalacao por UC\n");
        printf(BOLD GREEN "                          [3]" RESET " Atualizar instalacao\n");
        printf(BOLD GREEN "                          [4]" RESET " Remover instalacao\n");
        printf(BOLD GREEN "                          [5]" RESET " Listar instalacoes sem energia\n");
        printf(BOLD GREEN "                          [6]" RESET " Listar instalacoes por tipo\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 6, &opcao)) {
            return;
        }

        if (opcao == 1) {
            Instalacao *nova = (Instalacao*) malloc(sizeof(Instalacao));
            if (nova == NULL) {
                printf("Erro de alocacao de memoria!\n");
                continue;
            }

            int tipo;
            if (!ler_int("Numero da UC: ", 1, MAX_UC, &nova->uc) ||
                !ler_texto("Nome do titular: ", nova->nome_titular, sizeof(nova->nome_titular)) ||
                !ler_int(MSG_TIPO_INST, 1, 4, &tipo)) {
                free(nova);
                return;
            }

            nova->tipo = (TipoInstalacao) tipo;
            nova->status = INST_COM_ENERGIA;

            int sucesso;
            *raiz = inserir_instalacao(*raiz, nova, &sucesso);
            if (sucesso == 1) {
                printf("Instalacao UC %d cadastrada com sucesso!\n", nova->uc);
            } else if (sucesso == 0) {
                printf("Erro: Ja existe uma instalacao com a UC %d!\n", nova->uc);
                free(nova);
            } else {
                printf("Erro de memoria ao cadastrar instalacao.\n");
                free(nova);
            }

        } else if (opcao == 2) {
            int uc;
            if (!ler_int("Digite a UC para busca: ", 1, MAX_UC, &uc)) {
                return;
            }

            Instalacao *inst = buscar_instalacao(*raiz, uc);
            if (inst == NULL) {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            } else {
                printf("\n[Encontrada] UC: %d | Titular: %s | Tipo: %s | Status: %s\n",
                       inst->uc,
                       inst->nome_titular,
                       nome_tipo_instalacao(inst->tipo),
                       inst->status == INST_COM_ENERGIA ? "Com energia" : "Sem energia");
            }

        } else if (opcao == 3) {
            int uc, tipo;
            char novo_titular[100];
            if (!ler_int("Digite a UC para atualizar: ", 1, MAX_UC, &uc) ||
                !ler_texto("Novo nome do titular: ", novo_titular, sizeof(novo_titular)) ||
                !ler_int(MSG_TIPO_INST, 1, 4, &tipo)) {
                return;
            }

            if (atualizar_instalacao(*raiz, uc, novo_titular, (TipoInstalacao) tipo)) {
                printf("Instalacao atualizada com sucesso!\n");
            } else {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            }

        } else if (opcao == 4) {
            int uc, sucesso;
            if (!ler_int("Digite a UC para remover: ", 1, MAX_UC, &uc)) {
                return;
            }

            *raiz = remover_instalacao(*raiz, uc, &sucesso);
            if (sucesso == 1) {
                printf("Instalacao UC %d removida com sucesso!\n", uc);
            } else if (sucesso == 0) {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            } else {
                printf("Nao e possivel remover a UC %d: ha chamado aberto ou em atendimento.\n", uc);
            }

        } else if (opcao == 5) {
            printf("\n--- INSTALACOES SEM ENERGIA ---\n");
            listar_instalacoes_sem_energia(*raiz);
            printf("Total sem energia: %d\n", contar_instalacoes_sem_energia(*raiz));

        } else if (opcao == 6) {
            int tipo;
            if (!ler_int(MSG_TIPO_INST, 1, 4, &tipo)) {
                return;
            }
            printf("\n--- INSTALACOES DO TIPO %s ---\n", nome_tipo_instalacao((TipoInstalacao) tipo));
            listar_instalacoes_por_tipo(*raiz, (TipoInstalacao) tipo);
        }
    } while (opcao != 0);
}

static void menu_equipes(GestaoEquipes *gestao) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf(BOLD BLUE   "                |" RESET BOLD WHITE "        GERENCIAR EQUIPES (MODULO 3)         " BOLD BLUE "|\n" RESET);
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Cadastrar nova equipe\n");
        printf(BOLD GREEN "                          [2]" RESET " Listar todas as equipes\n");
        printf(BOLD GREEN "                          [3]" RESET " Consultar equipe pelo nome\n");
        printf(BOLD GREEN "                          [4]" RESET " Consultar qual equipe atende uma UC\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 4, &opcao)) {
            return;
        }

        if (opcao == 1) {
            Equipe *nova = (Equipe*) malloc(sizeof(Equipe));
            if (nova == NULL) {
                printf("Erro de alocacao de memoria!\n");
                continue;
            }

            int tipo;
            if (!ler_texto("Nome da equipe (ex: Equipe 01): ", nova->nome, sizeof(nova->nome)) ||
                !ler_int("Especialidade (1-Linha viva, 2-Rede): ", 1, 2, &tipo)) {
                free(nova);
                return;
            }
            nova->tipo = (TipoEquipe) tipo;

            int resultado = cadastrar_equipe(gestao, nova);
            if (resultado == 1) {
                printf(GREEN "Equipe '%s' cadastrada com sucesso!" RESET "\n", nova->nome);
            } else if (resultado == 0) {
                printf(RED "Erro: Ja existe uma equipe com o nome '%s'." RESET "\n", nova->nome);
                free(nova);
            } else {
                printf("Erro de memoria ao cadastrar equipe.\n");
                free(nova);
            }

        } else if (opcao == 2) {
            listar_todas_equipes(gestao);

        } else if (opcao == 3) {
            char nome[50];
            if (!ler_texto("Nome da equipe: ", nome, sizeof(nome))) {
                return;
            }

            Equipe *equipe = consultar_equipe_por_nome(gestao, nome);
            if (equipe == NULL) {
                printf("Equipe '%s' nao encontrada.\n", nome);
            } else {
                printf("Equipe: %s | Tipo: %s | Status: %s\n",
                       equipe->nome,
                       nome_tipo_equipe(equipe->tipo),
                       equipe->status == EQP_DISPONIVEL ? "Disponivel" : "Em atendimento");
            }

        } else if (opcao == 4) {
            int uc;
            if (!ler_int("Digite a UC da instalacao: ", 1, MAX_UC, &uc)) {
                return;
            }

            Equipe *equipe = consultar_equipe_por_uc(gestao, uc);
            if (equipe == NULL) {
                printf("Nenhuma equipe esta atendendo a UC %d no momento.\n", uc);
            } else {
                printf("A UC %d esta sendo atendida pela equipe '%s'.\n", uc, equipe->nome);
            }
        }
    } while (opcao != 0);
}

static void menu_historico(HistoricoChamados *historico) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf(BOLD BLUE   "                |" RESET BOLD WHITE "    HISTORICO DE ATENDIMENTOS (MODULO 4)     " BOLD BLUE "|\n" RESET);
        printf(BOLD BLUE   "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Navegar pelo historico (paginas de %d chamados)\n", ITENS_POR_PAGINA);
        printf(BOLD GREEN "                          [2]" RESET " Consultar chamados atendidos por uma equipe\n");
        printf(BOLD GREEN "                          [3]" RESET " Consultar chamados de uma instalacao (UC)\n");
        printf(BOLD GREEN "                          [4]" RESET " Consultar chamados cancelados\n");
        printf(BOLD GREEN "                          [5]" RESET " Consultar chamados por tipo de problema\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 5, &opcao)) {
            return;
        }

        if (opcao == 1) {
            navegar_historico(historico);

        } else if (opcao == 2) {
            char nome_equipe[50];
            if (!ler_texto("Digite o nome da equipe: ", nome_equipe, sizeof(nome_equipe))) {
                return;
            }
            consultar_historico_por_equipe(historico, nome_equipe);

        } else if (opcao == 3) {
            int uc;
            if (!ler_int("Digite a UC da instalacao: ", 1, MAX_UC, &uc)) {
                return;
            }
            consultar_historico_por_uc(historico, uc);

        } else if (opcao == 4) {
            consultar_historico_cancelados(historico);

        } else if (opcao == 5) {
            int tipo;
            if (!ler_int(MSG_TIPO_CHM, 1, 4, &tipo)) {
                return;
            }
            consultar_historico_por_tipo(historico, (TipoChamado) tipo);
        }
    } while (opcao != 0);
}

static void menu_abertura(CentralChamados *central, NoAVL *raiz_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD CYAN   "                +----------------------------------------------+\n" RESET);
        printf(BOLD CYAN   "                |" RESET BOLD WHITE "     FASE DE ABERTURA (Atendimento)          " BOLD CYAN "|\n" RESET);
        printf(BOLD CYAN   "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Receber ligacao (Abrir novo chamado)\n");
        printf(BOLD GREEN "                          [2]" RESET " Consultar status de solicitacao por UC\n");
        printf(BOLD GREEN "                          [3]" RESET " Cancelar chamado pendente\n");
        printf(BOLD GREEN "                          [4]" RESET " Consultar proximo chamado da fila\n");
        printf(BOLD GREEN "                          [5]" RESET " Listar todos os chamados pendentes\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar ao menu principal\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 5, &opcao)) {
            return;
        }

        if (opcao == 1) {
            int uc, tipo, erro;
            if (!ler_int("UC da instalacao: ", 1, MAX_UC, &uc) ||
                !ler_int(MSG_TIPO_CHM, 1, 4, &tipo)) {
                return;
            }

            Chamado *chm = abrir_chamado(central, raiz_instalacoes, uc, (TipoChamado) tipo, &erro);
            if (chm != NULL) {
                printf("Chamado aberto com sucesso! [Urgencia %d - %s]\n",
                       chm->urgencia, nome_tipo_chamado(chm->tipo));
            } else if (erro == 1) {
                printf("Erro: Instalacao UC %d nao esta cadastrada no sistema.\n", uc);
            } else if (erro == 2) {
                printf("Aviso: Ja existe uma solicitacao em aberto ou em atendimento para a UC %d!\n", uc);
            } else {
                printf("Erro de alocacao de memoria ao abrir chamado.\n");
            }

        } else if (opcao == 2) {
            int uc;
            if (!ler_int("Digite a UC: ", 1, MAX_UC, &uc)) {
                return;
            }

            if (existe_chamado_pendente(central, uc)) {
                printf("A solicitacao da UC %d ja foi aberta e aguarda despacho na fila.\n", uc);
            } else {
                Equipe *equipe = consultar_equipe_por_uc(gestao, uc);
                if (equipe != NULL) {
                    printf("O chamado da UC %d ja esta em atendimento pela equipe '%s'.\n", uc, equipe->nome);
                } else {
                    printf("Nao ha chamado aberto ou em atendimento para a UC %d.\n", uc);
                }
            }

        } else if (opcao == 3) {
            int uc;
            if (!ler_int("Digite a UC do chamado a cancelar: ", 1, MAX_UC, &uc)) {
                return;
            }

            Chamado *cancelado = cancelar_chamado(central, raiz_instalacoes, uc);
            if (cancelado == NULL) {
                printf("Nenhum chamado pendente encontrado para a UC %d.\n", uc);
            } else if (!registrar_no_historico(historico, cancelado)) {
                printf("Aviso: Falha de memoria ao registrar no historico.\n");
                free(cancelado);
            } else {
                printf("Chamado da UC %d cancelado e registrado no historico. Instalacao com energia novamente.\n", uc);
            }

        } else if (opcao == 4) {
            Chamado *proximo = consultar_proximo_chamado(central);
            if (proximo == NULL) {
                printf("Nao ha chamados aguardando na fila.\n");
            } else {
                printf("Proximo chamado: [Urgencia %d] UC: %d | Problema: %s\n",
                       proximo->urgencia,
                       proximo->uc_instalacao,
                       nome_tipo_chamado(proximo->tipo));
            }

        } else if (opcao == 5) {
            printf("\n--- CHAMADOS PENDENTES ---\n");
            listar_chamados_pendentes(central);
        }
    } while (opcao != 0);
}

static void menu_atendimento(CentralChamados *central, NoAVL *raiz_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD CYAN   "                +----------------------------------------------+\n" RESET);
        printf(BOLD CYAN   "                |" RESET BOLD WHITE "  FASE DE ATENDIMENTO (Despacho de Equipes) " BOLD CYAN "|\n" RESET);
        printf(BOLD CYAN   "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Despachar equipe para o chamado mais urgente\n");
        printf(BOLD GREEN "                          [2]" RESET " Acompanhar equipes em atendimento\n");
        printf(BOLD GREEN "                          [3]" RESET " Listar equipes disponiveis\n");
        printf(BOLD GREEN "                          [4]" RESET " Encerrar atendimento de uma equipe\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar ao menu principal\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 4, &opcao)) {
            return;
        }

        if (opcao == 1) {
            int resultado = despachar_proximo_chamado(gestao, central);
            if (resultado == 1) {
                printf("Equipe despachada com sucesso para o chamado mais urgente que possui equipe adequada!\n");
            } else if (resultado == 0) {
                printf("Nao ha chamados pendentes para despachar.\n");
            } else {
                printf("Aviso: Nenhuma equipe disponivel com a especialidade adequada. Os chamados seguem na fila.\n");
            }

        } else if (opcao == 2) {
            printf("\n--- EQUIPES EM ATENDIMENTO ---\n");
            listar_equipes_em_atendimento(gestao);

        } else if (opcao == 3) {
            printf("\n--- EQUIPES DISPONIVEIS ---\n");
            listar_equipes_disponiveis(gestao);

        } else if (opcao == 4) {
            char nome_equipe[50];
            if (!ler_texto("Nome da equipe que concluiu o servico: ", nome_equipe, sizeof(nome_equipe))) {
                return;
            }

            Chamado *concluido = finalizar_atendimento_equipe(gestao, raiz_instalacoes, nome_equipe);
            if (concluido == NULL) {
                printf("Equipe '%s' nao encontrada ou nao esta em atendimento.\n", nome_equipe);
            } else if (!registrar_no_historico(historico, concluido)) {
                printf("Aviso: Falha de memoria ao registrar no historico.\n");
                free(concluido);
            } else {
                printf(GREEN "Atendimento da UC %d encerrado e registrado no historico! Equipe '%s' disponivel." RESET "\n",
                       concluido->uc_instalacao, nome_equipe);
            }
        }
    } while (opcao != 0);
}

static void menu_cadastros_historico(NoAVL **arvore_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        printf("\n");
        printf(BOLD MAGENTA "                +----------------------------------------------+\n" RESET);
        printf(BOLD MAGENTA "                |" RESET BOLD WHITE "            GESTAO E HISTORICO               " BOLD MAGENTA "|\n" RESET);
        printf(BOLD MAGENTA "                +----------------------------------------------+\n" RESET);
        printf("\n");
        printf(BOLD GREEN "                          [1]" RESET " Gerenciar Instalacoes (Modulo 1)\n");
        printf(BOLD GREEN "                          [2]" RESET " Gerenciar Equipes (Modulo 3)\n");
        printf(BOLD GREEN "                          [3]" RESET " Historico e Consultas Estrategicas (Modulo 4)\n");
        printf(BOLD RED   "                          [0]" RESET " Voltar ao menu principal\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 3, &opcao)) {
            return;
        }

        switch (opcao) {
            case 1:
                limpar_tela();
                menu_instalacoes(arvore_instalacoes);
                limpar_tela();
                break;
            case 2:
                limpar_tela();
                menu_equipes(gestao);
                limpar_tela();
                break;
            case 3:
                limpar_tela();
                menu_historico(historico);
                limpar_tela();
                break;
            default:
                break;
        }
    } while (opcao != 0);
}

int main(void) {
    NoAVL *arvore_instalacoes = NULL;
    CentralChamados central_chamados;
    GestaoEquipes gestao_equipes;
    HistoricoChamados historico;
    int opcao;

    inicializar_terminal();
    inicializar_central_chamados(&central_chamados);
    inicializar_gestao_equipes(&gestao_equipes);
    inicializar_historico(&historico);
    limpar_tela();

    do {
        printf("\n");
        printf(BOLD CYAN    "                 +======================================================+\n" RESET);
        printf(BOLD CYAN    "                 |                                                      |\n" RESET);
        printf(BOLD YELLOW  "                 |" RESET BOLD WHITE   "    ____ _____ _   _ _____ ____      _    _           " BOLD YELLOW  "|\n" RESET);
        printf(BOLD YELLOW  "                 |" RESET BOLD WHITE   "   / ___| ____| \\ | |_   _|  _ \\    / \\  | |          " BOLD YELLOW  "|\n" RESET);
        printf(BOLD GREEN   "                 |" RESET BOLD WHITE   "  | |   |  _| |  \\| | | | | |_) |  / _ \\ | |          " BOLD GREEN   "|\n" RESET);
        printf(BOLD GREEN   "                 |" RESET BOLD WHITE   "  | |___| |___| |\\  | | | |  _ <  / ___ \\| |___       " BOLD GREEN   "|\n" RESET);
        printf(BOLD CYAN    "                 |" RESET BOLD WHITE   "   \\____|_____|_| \\_| |_| |_| \\_\\/_/   \\_\\_____|      " BOLD CYAN    "|\n" RESET);
        printf(BOLD CYAN    "                 |                                                      |\n" RESET);
        printf(BOLD MAGENTA "                 |" RESET BOLD YELLOW  "      SISTEMA DE DESPACHO - REDE ELETRICA (CEEE)      " BOLD MAGENTA "|\n" RESET);
        printf(BOLD MAGENTA "                 |" RESET BOLD BLUE    "            Central de Atendimento Tecnico            " BOLD MAGENTA "|\n" RESET);
        printf(BOLD CYAN    "                 |                                                      |\n" RESET);
        printf(BOLD CYAN    "                 +======================================================+\n" RESET);
        printf("\n");
        printf(BOLD WHITE   "                        -------- MENU PRINCIPAL --------\n" RESET);
        printf("\n");
        printf(BOLD GREEN   "                          [1]" RESET "  " CYAN "Fase de Abertura" RESET "\n");
        printf(WHITE        "                               " RESET MAGENTA "(Operador de Atendimento)" RESET "\n");
        printf(BOLD GREEN   "                          [2]" RESET "  " CYAN "Fase de Atendimento" RESET "\n");
        printf(WHITE        "                               " RESET MAGENTA "(Coordenador de Despacho)" RESET "\n");
        printf(BOLD GREEN   "                          [3]" RESET "  " CYAN "Gestao e Historico" RESET "\n");
        printf(WHITE        "                               " RESET MAGENTA "(Cadastros e Consultas)" RESET "\n");
        printf("\n");
        printf(BOLD RED     "                          [0]" RESET "  " RED "Sair do sistema" RESET "\n");
        printf("\n");
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 3, &opcao)) {
            opcao = 0;
        }

        switch (opcao) {
            case 1:
                limpar_tela();
                menu_abertura(&central_chamados, arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            case 2:
                limpar_tela();
                menu_atendimento(&central_chamados, arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            case 3:
                limpar_tela();
                menu_cadastros_historico(&arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            default:
                break;
        }
    } while (opcao != 0);

    limpar_tela();
    printf("\n" BOLD GREEN "  Encerrando o sistema e liberando memoria..." RESET "\n\n");
    liberar_central_chamados(&central_chamados);
    liberar_gestao_equipes(&gestao_equipes);
    liberar_historico(&historico);
    liberar_arvore_instalacoes(arvore_instalacoes);

    return 0;
}
