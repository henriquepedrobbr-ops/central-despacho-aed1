#include <stdio.h>
#include <stdlib.h>
#include "menus.h"
#include "entrada.h"
#include "nomes.h"
#include "terminal.h"

#define MSG_TIPO_INST "Tipo (1-Residencial, 2-Comercial, 3-Industrial, 4-Servico Essencial): "
#define MSG_TIPO_CHM  "Problema (1-Fio caido, 2-Poste danificado, 3-Transformador com defeito, 4-Falta de energia): "

void imprimir_cabecalho(const char *cor, const char *titulo) {
    printf("\n");
    printf(BOLD "%s" "                +----------------------------------------------+\n" RESET, cor);
    printf(BOLD "%s" "                |" RESET BOLD WHITE " %-44s " BOLD "%s" "|\n" RESET, cor, titulo, cor);
    printf(BOLD "%s" "                +----------------------------------------------+\n" RESET, cor);
    printf("\n");
}

void menu_instalacoes(ArvoreInstalacoes *arvore) {
    int opcao;

    do {
        imprimir_cabecalho(BLUE, "GERENCIAR INSTALACOES (MODULO 1)");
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
            nova->tem_chamado = 0;

            int sucesso = inserir_instalacao(arvore, nova);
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

            Instalacao *inst = buscar_instalacao(arvore, uc);
            if (inst == NULL) {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            } else {
                printf("\n[Encontrada] UC: %d | Titular: %s | Tipo: %s | Status: %s | Chamado ativo: %s\n",
                       inst->uc,
                       inst->nome_titular,
                       nome_tipo_instalacao(inst->tipo),
                       inst->status == INST_COM_ENERGIA ? "Com energia" : "Sem energia",
                       instalacao_tem_chamado(inst) ? "Sim" : "Nao");
            }

        } else if (opcao == 3) {
            int uc, tipo;
            char novo_titular[TAM_NOME_TITULAR];
            if (!ler_int("Digite a UC para atualizar: ", 1, MAX_UC, &uc) ||
                !ler_texto("Novo nome do titular: ", novo_titular, sizeof(novo_titular)) ||
                !ler_int(MSG_TIPO_INST, 1, 4, &tipo)) {
                return;
            }

            if (atualizar_instalacao(arvore, uc, novo_titular, (TipoInstalacao) tipo)) {
                printf("Instalacao atualizada com sucesso!\n");
            } else {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            }

        } else if (opcao == 4) {
            int uc;
            if (!ler_int("Digite a UC para remover: ", 1, MAX_UC, &uc)) {
                return;
            }

            int sucesso = remover_instalacao(arvore, uc);
            if (sucesso == 1) {
                printf("Instalacao UC %d removida com sucesso!\n", uc);
            } else if (sucesso == 0) {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            } else {
                printf("Nao e possivel remover a UC %d: ha chamado aberto ou em atendimento.\n", uc);
            }

        } else if (opcao == 5) {
            printf("\n--- INSTALACOES SEM ENERGIA ---\n");
            listar_instalacoes_sem_energia(arvore);
            printf("Total sem energia: %d\n", contar_instalacoes_sem_energia(arvore));

        } else if (opcao == 6) {
            int tipo;
            if (!ler_int(MSG_TIPO_INST, 1, 4, &tipo)) {
                return;
            }
            printf("\n--- INSTALACOES DO TIPO %s ---\n", nome_tipo_instalacao((TipoInstalacao) tipo));
            listar_instalacoes_por_tipo(arvore, (TipoInstalacao) tipo);
        }
    } while (opcao != 0);
}

void menu_equipes(GestaoEquipes *gestao) {
    int opcao;

    do {
        imprimir_cabecalho(BLUE, "GERENCIAR EQUIPES (MODULO 3)");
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

static void navegar_historico_menu(const HistoricoChamados *hist) {
    size_t total = historico_total(hist);
    if (total == 0) {
        printf("\nO historico de atendimentos esta vazio.\n");
        return;
    }

    ListaDuplaIter *inicio_pagina = historico_iterador_inicio(hist);
    if (inicio_pagina == NULL) {
        printf("\nErro de alocacao ao abrir historico.\n");
        return;
    }

    int pagina = 1;
    int total_paginas = (int) ((total + ITENS_POR_PAGINA - 1) / ITENS_POR_PAGINA);
    int opcao;

    do {
        printf("\n==================================================\n");
        printf("   HISTORICO DE CHAMADOS - Pagina %d de %d (Total: %zu)\n",
               pagina, total_paginas, total);
        printf("==================================================\n");

        ListaDuplaIter *cursor = lista_dupla_iter_clonar(inicio_pagina);
        if (cursor == NULL) {
            break;
        }
        for (int i = 0; i < ITENS_POR_PAGINA && lista_dupla_iter_valido(cursor); i++) {
            printf("%d. ", (pagina - 1) * ITENS_POR_PAGINA + i + 1);
            historico_imprimir_chamado((const Chamado *) lista_dupla_iter_dado(cursor));
            lista_dupla_iter_avancar(cursor);
        }
        lista_dupla_iter_destruir(cursor);

        printf("\nNavegacao: [1] Pagina Anterior | [2] Proxima Pagina | [0] Sair\n");
        if (!ler_int("Escolha: ", 0, 2, &opcao)) {
            break;
        }

        if (opcao == 1) {
            if (pagina > 1) {
                for (int i = 0; i < ITENS_POR_PAGINA; i++) {
                    lista_dupla_iter_recuar(inicio_pagina);
                }
                pagina--;
            } else {
                printf("Voce ja esta na primeira pagina.\n");
            }
        } else if (opcao == 2) {
            if (pagina < total_paginas) {
                for (int i = 0; i < ITENS_POR_PAGINA; i++) {
                    lista_dupla_iter_avancar(inicio_pagina);
                }
                pagina++;
            } else {
                printf("Voce ja esta na ultima pagina.\n");
            }
        }
    } while (opcao != 0);

    lista_dupla_iter_destruir(inicio_pagina);
}

void menu_historico(HistoricoChamados *historico) {
    int opcao;

    do {
        imprimir_cabecalho(BLUE, "HISTORICO DE ATENDIMENTOS (MODULO 4)");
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
            navegar_historico_menu(historico);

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

void menu_abertura(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        imprimir_cabecalho(CYAN, "FASE DE ABERTURA (Atendimento)");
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

            Chamado *chm = abrir_chamado(central, arvore_instalacoes, uc, (TipoChamado) tipo, &erro);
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

            if (!verificar_chamado_ativo_instalacao(arvore_instalacoes, uc)) {
                printf("Nao ha chamado aberto ou em atendimento para a UC %d.\n", uc);
            } else {
                Equipe *equipe = consultar_equipe_por_uc(gestao, uc);
                if (equipe != NULL) {
                    printf("O chamado da UC %d ja esta em atendimento pela equipe '%s'.\n", uc, equipe->nome);
                } else {
                    printf("A solicitacao da UC %d ja foi aberta e aguarda despacho na fila.\n", uc);
                }
            }

        } else if (opcao == 3) {
            int uc;
            if (!ler_int("Digite a UC do chamado a cancelar: ", 1, MAX_UC, &uc)) {
                return;
            }

            Chamado *cancelado = cancelar_chamado(central, arvore_instalacoes, uc);
            if (cancelado == NULL) {
                printf("Nenhum chamado pendente encontrado para a UC %d.\n", uc);
            } else {
                if (registrar_no_historico(historico, cancelado)) {
                    printf("Chamado da UC %d cancelado e registrado no historico. Instalacao com energia novamente.\n", uc);
                } else {
                    free(cancelado);
                    printf("Chamado cancelado, mas nao foi possivel adiciona-lo ao historico por falta de memoria.\n");
                }
            }

        } else if (opcao == 4) {
            Chamado *mais_urgente = consultar_proximo_chamado(central);
            Chamado *proximo = consultar_proximo_despachavel(central, gestao);

            if (mais_urgente == NULL) {
                printf("Nao ha chamados aguardando na fila.\n");
            } else {
                if (proximo != NULL) {
                    printf("Proximo chamado despachavel: [Urgencia %d] UC: %d | Problema: %s\n",
                           proximo->urgencia,
                           proximo->uc_instalacao,
                           nome_tipo_chamado(proximo->tipo));
                } else {
                    printf("Nenhum chamado pode ser despachado no momento (falta equipe compativel).\n");
                }

                if (proximo != mais_urgente &&
                    tipo_equipe_necessario(mais_urgente->tipo) == EQP_LINHA_VIVA) {
                    printf("Chamado mais urgente aguardando equipe Linha viva: UC %d\n",
                           mais_urgente->uc_instalacao);
                }
            }

        } else if (opcao == 5) {
            printf("\n--- CHAMADOS PENDENTES ---\n");
            listar_chamados_pendentes(central);
        }
    } while (opcao != 0);
}

void menu_atendimento(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        imprimir_cabecalho(CYAN, "FASE DE ATENDIMENTO (Despacho de Equipes)");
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

            Chamado *concluido = finalizar_atendimento_equipe(gestao, arvore_instalacoes, nome_equipe);
            if (concluido == NULL) {
                printf("Equipe '%s' nao encontrada ou nao esta em atendimento.\n", nome_equipe);
            } else {
                if (registrar_no_historico(historico, concluido)) {
                    printf(GREEN "Atendimento da UC %d encerrado e registrado no historico! Equipe '%s' disponivel." RESET "\n",
                           concluido->uc_instalacao, nome_equipe);
                } else {
                    free(concluido);
                    printf("Atendimento encerrado, mas nao foi possivel adiciona-lo ao historico por falta de memoria.\n");
                }
            }
        }
    } while (opcao != 0);
}

void menu_cadastros_historico(ArvoreInstalacoes *arvore_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;

    do {
        imprimir_cabecalho(MAGENTA, "GESTAO E HISTORICO");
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

void imprimir_menu_principal(void) {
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
}
