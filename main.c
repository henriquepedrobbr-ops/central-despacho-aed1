#include <stdio.h>
#include <stdlib.h>
#include "estruturas.h"
#include "instalacoes.h"
#include "chamados.h"
#include "equipes.h"
#include "historico.h"

const char* nome_tipo_instalacao(TipoInstalacao tipo) {
    switch (tipo) {
        case INST_RESIDENCIAL: return "Residencial";
        case INST_COMERCIAL: return "Comercial";
        case INST_INDUSTRIAL: return "Industrial";
        case INST_SERVICO_ESSENCIAL: return "Servico Essencial";
        default: return "Desconhecido";
    }
}

const char* nome_tipo_chamado(TipoChamado tipo) {
    switch (tipo) {
        case CHM_FIO_CAIDO: return "Fio caido";
        case CHM_POSTE_DANIFICADO: return "Poste danificado";
        case CHM_TRANSFORMADOR_DEFEITO: return "Transformador com defeito";
        case CHM_FALTA_ENERGIA: return "Falta de energia";
        default: return "Desconhecido";
    }
}

void menu_instalacoes(NoAVL **raiz) {
    int opcao;
    do {
        printf("\n--- GERENCIAR INSTALACOES (MODULO 1) ---\n");
        printf("1. Cadastrar instalacao\n");
        printf("2. Buscar instalacao por UC\n");
        printf("3. Atualizar instalacao\n");
        printf("4. Remover instalacao\n");
        printf("5. Listar instalacoes sem energia (Total: %d)\n", contar_instalacoes_sem_energia(*raiz));
        printf("6. Listar instalacoes por tipo\n");
        printf("0. Voltar\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        if (opcao == 1) {
            Instalacao *nova = (Instalacao*) malloc(sizeof(Instalacao));
            if (nova == NULL) {
                printf("Erro de alocacao de memoria!\n");
                continue;
            }

            int tipo_int;
            printf("Numero da UC: ");
            scanf("%d", &nova->uc);
            printf("Nome do titular: ");
            scanf(" %99[^\n]", nova->nome_titular);
            printf("Tipo (1-Residencial, 2-Comercial, 3-Industrial, 4-Servico Essencial): ");
            scanf("%d", &tipo_int);

            nova->tipo = (TipoInstalacao) tipo_int;
            nova->status = INST_COM_ENERGIA;

            int sucesso = 0;
            *raiz = inserir_instalacao(*raiz, nova, &sucesso);
            if (sucesso) {
                printf("Instalacao UC %d cadastrada com sucesso!\n", nova->uc);
            } else {
                printf("Erro: Ja existe uma instalacao com a UC %d!\n", nova->uc);
                free(nova);
            }

        } else if (opcao == 2) {
            int uc;
            printf("Digite a UC para busca: ");
            scanf("%d", &uc);
            Instalacao *inst = buscar_instalacao(*raiz, uc);
            if (inst != NULL) {
                printf("\n[Encontrada] UC: %d | Titular: %s | Tipo: %s | Status: %s\n",
                       inst->uc, inst->nome_titular, nome_tipo_instalacao(inst->tipo),
                       inst->status == INST_COM_ENERGIA ? "Com energia" : "Sem energia");
            } else {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            }

        } else if (opcao == 3) {
            int uc, tipo_int;
            char novo_titular[100];
            printf("Digite a UC para atualizar: ");
            scanf("%d", &uc);
            printf("Novo nome do titular: ");
            scanf(" %99[^\n]", novo_titular);
            printf("Novo tipo (1-Residencial, 2-Comercial, 3-Industrial, 4-Servico Essencial): ");
            scanf("%d", &tipo_int);

            if (atualizar_instalacao(*raiz, uc, novo_titular, (TipoInstalacao) tipo_int)) {
                printf("Instalacao atualizada com sucesso!\n");
            } else {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            }

        } else if (opcao == 4) {
            int uc, sucesso = 0;
            printf("Digite a UC para remover: ");
            scanf("%d", &uc);
            *raiz = remover_instalacao(*raiz, uc, &sucesso);
            if (sucesso) {
                printf("Instalacao UC %d removida com sucesso!\n", uc);
            } else {
                printf("Instalacao UC %d nao encontrada.\n", uc);
            }

        } else if (opcao == 5) {
            printf("\n--- INSTALACOES SEM ENERGIA ---\n");
            listar_instalacoes_sem_energia(*raiz);

        } else if (opcao == 6) {
            int tipo_int;
            printf("Tipo (1-Residencial, 2-Comercial, 3-Industrial, 4-Servico Essencial): ");
            scanf("%d", &tipo_int);
            printf("\n--- INSTALACOES DO TIPO %s ---\n", nome_tipo_instalacao((TipoInstalacao) tipo_int));
            listar_instalacoes_por_tipo(*raiz, (TipoInstalacao) tipo_int);
        }
    } while (opcao != 0);
}

void menu_equipes(GestaoEquipes *gestao) {
    int opcao;
    do {
        printf("\n--- GERENCIAR EQUIPES (MODULO 3) ---\n");
        printf("1. Cadastrar nova equipe\n");
        printf("2. Listar todas as equipes\n");
        printf("3. Consultar equipe pelo nome\n");
        printf("4. Consultar qual equipe atende uma UC\n");
        printf("0. Voltar\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        if (opcao == 1) {
            Equipe *nova = (Equipe*) malloc(sizeof(Equipe));
            if (nova == NULL) {
                printf("Erro de alocacao de memoria!\n");
                continue;
            }

            int tipo_int;
            printf("Nome da equipe (ex: Equipe 01): ");
            scanf(" %49[^\n]", nova->nome);
            printf("Especialidade (1-Linha viva, 2-Rede): ");
            scanf("%d", &tipo_int);
            nova->tipo = (TipoEquipe) tipo_int;

            int res = cadastrar_equipe(gestao, nova);
            if (res == 1) {
                printf("Equipe '%s' cadastrada com sucesso!\n", nova->nome);
            } else if (res == 0) {
                printf("Erro: Ja existe uma equipe com o nome '%s'.\n", nova->nome);
                free(nova);
            } else {
                printf("Erro de memoria ao cadastrar equipe.\n");
                free(nova);
            }

        } else if (opcao == 2) {
            listar_todas_equipes(gestao);

        } else if (opcao == 3) {
            char nome[50];
            printf("Nome da equipe: ");
            scanf(" %49[^\n]", nome);
            Equipe *eqp = consultar_equipe_por_nome(gestao, nome);
            if (eqp != NULL) {
                printf("Equipe: %s | Tipo: %s | Status: %s\n",
                       eqp->nome,
                       eqp->tipo == EQP_LINHA_VIVA ? "Linha viva" : "Rede",
                       eqp->status == EQP_DISPONIVEL ? "Disponivel" : "Em atendimento");
            } else {
                printf("Equipe '%s' nao encontrada.\n", nome);
            }

        } else if (opcao == 4) {
            int uc;
            printf("Digite a UC da instalacao: ");
            scanf("%d", &uc);
            Equipe *eqp = consultar_equipe_por_uc(gestao, uc);
            if (eqp != NULL) {
                printf("A UC %d esta sendo atendida pela equipe '%s'.\n", uc, eqp->nome);
            } else {
                printf("Nenhuma equipe esta atendendo a UC %d no momento.\n", uc);
            }
        }
    } while (opcao != 0);
}

void menu_historico(HistoricoChamados *historico) {
    int opcao;
    do {
        printf("\n--- HISTORICO DE ATENDIMENTOS (MODULO 4) ---\n");
        printf("1. Navegar pelo historico (paginas de 5 chamados)\n");
        printf("2. Consultar chamados atendidos por uma equipe\n");
        printf("3. Consultar chamados de uma instalacao (UC)\n");
        printf("4. Consultar chamados cancelados\n");
        printf("5. Consultar chamados por tipo de problema\n");
        printf("0. Voltar\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        if (opcao == 1) {
            navegar_historico(historico);

        } else if (opcao == 2) {
            char nome_equipe[50];
            printf("Digite o nome da equipe: ");
            scanf(" %49[^\n]", nome_equipe);
            consultar_historico_por_equipe(historico, nome_equipe);

        } else if (opcao == 3) {
            int uc;
            printf("Digite a UC da instalacao: ");
            scanf("%d", &uc);
            consultar_historico_por_uc(historico, uc);

        } else if (opcao == 4) {
            consultar_historico_cancelados(historico);

        } else if (opcao == 5) {
            int tipo_int;
            printf("Tipo (1-Fio caido, 2-Poste danificado, 3-Transformador com defeito, 4-Falta de energia): ");
            scanf("%d", &tipo_int);
            consultar_historico_por_tipo(historico, (TipoChamado) tipo_int);
        }
    } while (opcao != 0);
}

void menu_abertura(CentralChamados *central, NoAVL *raiz_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;
    do {
        printf("\n=== FASE DE ABERTURA (Atendimento ao Cliente) ===\n");
        printf("1. Receber ligacao (Abrir novo chamado)\n");
        printf("2. Consultar status de solicitacao por UC\n");
        printf("3. Cancelar chamado pendente\n");
        printf("4. Consultar proximo chamado da fila\n");
        printf("5. Listar todos os chamados pendentes\n");
        printf("0. Voltar ao menu principal\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        if (opcao == 1) {
            int uc, tipo_int, erro = 0;
            printf("UC da instalacao: ");
            scanf("%d", &uc);
            printf("Problema (1-Fio caido, 2-Poste danificado, 3-Transformador com defeito, 4-Falta de energia): ");
            scanf("%d", &tipo_int);

            Chamado *chm = abrir_chamado(central, raiz_instalacoes, uc, (TipoChamado) tipo_int, &erro);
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
            printf("Digite a UC: ");
            scanf("%d", &uc);
            if (existe_chamado_pendente(central, uc)) {
                printf("A solicitacao da UC %d ja foi aberta e aguarda despacho na fila.\n", uc);
            } else {
                Equipe *eqp = consultar_equipe_por_uc(gestao, uc);
                if (eqp != NULL) {
                    printf("O chamado da UC %d ja esta em atendimento pela equipe '%s'.\n", uc, eqp->nome);
                } else {
                    printf("Nao ha chamado aberto ou em atendimento para a UC %d.\n", uc);
                }
            }

        } else if (opcao == 3) {
            int uc;
            printf("Digite a UC do chamado a cancelar: ");
            scanf("%d", &uc);
            Chamado *cancelado = cancelar_chamado(central, raiz_instalacoes, uc);
            if (cancelado != NULL) {
                if (!registrar_no_historico(historico, cancelado)) {
                    printf("Aviso: Falha de memoria ao registrar no historico.\n");
                    free(cancelado);
                } else {
                    printf("Chamado da UC %d cancelado e registrado no historico. Instalacao com energia novamente.\n", uc);
                }
            } else {
                printf("Nenhum chamado pendente encontrado para a UC %d.\n", uc);
            }

        } else if (opcao == 4) {
            Chamado *prox = consultar_proximo_chamado(central);
            if (prox != NULL) {
                printf("Proximo chamado: [Urgencia %d] UC: %d | Problema: %s\n",
                       prox->urgencia, prox->uc_instalacao, nome_tipo_chamado(prox->tipo));
            } else {
                printf("Nao ha chamados aguardando na fila.\n");
            }

        } else if (opcao == 5) {
            printf("\n--- CHAMADOS PENDENTES ---\n");
            listar_chamados_pendentes(central);
        }
    } while (opcao != 0);
}

void menu_atendimento(CentralChamados *central, NoAVL *raiz_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;
    do {
        printf("\n=== FASE DE ATENDIMENTO (Despacho de Equipes) ===\n");
        printf("1. Despachar equipe para o chamado mais urgente\n");
        printf("2. Acompanhar equipes em atendimento\n");
        printf("3. Listar equipes disponiveis\n");
        printf("4. Encerrar atendimento de uma equipe\n");
        printf("0. Voltar ao menu principal\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        if (opcao == 1) {
            int res = despachar_proximo_chamado(gestao, central);
            if (res == 1) {
                printf("Equipe despachada com sucesso para o chamado mais urgente!\n");
            } else if (res == 0) {
                printf("Nao ha chamados pendentes para despachar.\n");
            } else {
                printf("Aviso: Nenhuma equipe disponivel com a especialidade adequada. O chamado segue na fila.\n");
            }

        } else if (opcao == 2) {
            printf("\n--- EQUIPES EM ATENDIMENTO ---\n");
            listar_equipes_em_atendimento(gestao);

        } else if (opcao == 3) {
            printf("\n--- EQUIPES DISPONIVEIS ---\n");
            listar_equipes_disponiveis(gestao);

        } else if (opcao == 4) {
            char nome_equipe[50];
            printf("Nome da equipe que concluiu o servico: ");
            scanf(" %49[^\n]", nome_equipe);

            Chamado *concluido = finalizar_atendimento_equipe(gestao, raiz_instalacoes, nome_equipe);
            if (concluido != NULL) {
                if (!registrar_no_historico(historico, concluido)) {
                    printf("Aviso: Falha de memoria ao registrar no historico.\n");
                    free(concluido);
                } else {
                    printf("Atendimento da UC %d encerrado e registrado no historico! Equipe '%s' disponivel.\n",
                           concluido->uc_instalacao, nome_equipe);
                }
            } else {
                printf("Equipe '%s' nao encontrada ou nao esta em atendimento.\n", nome_equipe);
            }
        }
    } while (opcao != 0);
}

void menu_cadastros_historico(NoAVL **arvore_instalacoes, GestaoEquipes *gestao, HistoricoChamados *historico) {
    int opcao;
    do {
        printf("\n=== GESTAO E HISTORICO ===\n");
        printf("1. Gerenciar Instalacoes (Modulo 1)\n");
        printf("2. Gerenciar Equipes (Modulo 3)\n");
        printf("3. Historico e Consultas Estrategicas (Modulo 4)\n");
        printf("0. Voltar ao menu principal\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        switch (opcao) {
            case 1:
                menu_instalacoes(arvore_instalacoes);
                break;
            case 2:
                menu_equipes(gestao);
                break;
            case 3:
                menu_historico(historico);
                break;
            case 0:
                break;
            default:
                printf("Opcao invalida!\n");
        }
    } while (opcao != 0);
}

int main() {
    int opcao;
    NoAVL *arvore_instalacoes = NULL;
    CentralChamados central_chamados;
    GestaoEquipes gestao_equipes;
    HistoricoChamados historico;

    inicializar_central_chamados(&central_chamados);
    inicializar_gestao_equipes(&gestao_equipes);
    inicializar_historico(&historico);

    do {
        printf("\n==================================================\n");
        printf("   SISTEMA DE DESPACHO - REDE ELETRICA (CEEE)\n");
        printf("==================================================\n");
        printf("1. Fase de Abertura (Operador de Atendimento)\n");
        printf("2. Fase de Atendimento (Coordenador de Despacho)\n");
        printf("3. Gestao de Cadastros e Historico\n");
        printf("0. Encerrar Sistema\n");
        printf("Escolha uma opcao: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            continue;
        }

        switch (opcao) {
            case 1:
                menu_abertura(&central_chamados, arvore_instalacoes, &gestao_equipes, &historico);
                break;
            case 2:
                menu_atendimento(&central_chamados, arvore_instalacoes, &gestao_equipes, &historico);
                break;
            case 3:
                menu_cadastros_historico(&arvore_instalacoes, &gestao_equipes, &historico);
                break;
            case 0:
                printf("\nEncerrando o sistema e liberando memoria...\n");
                liberar_central_chamados(&central_chamados);
                liberar_gestao_equipes(&gestao_equipes);
                liberar_historico(&historico);
                liberar_arvore_instalacoes(arvore_instalacoes);
                break;
            default:
                printf("Opcao invalida! Tente novamente.\n");
        }
    } while (opcao != 0);

    return 0;
}