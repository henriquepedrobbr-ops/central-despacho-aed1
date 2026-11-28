#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"

static const char* nome_tipo_chamado_hist(TipoChamado tipo) {
    switch (tipo) {
        case CHM_FIO_CAIDO: return "Fio caido";
        case CHM_POSTE_DANIFICADO: return "Poste danificado";
        case CHM_TRANSFORMADOR_DEFEITO: return "Transformador com defeito";
        case CHM_FALTA_ENERGIA: return "Falta de energia";
        default: return "Desconhecido";
    }
}

static const char* nome_status_chamado_hist(StatusChamado status) {
    switch (status) {
        case STATUS_CHM_CONCLUIDO: return "Concluido";
        case STATUS_CHM_CANCELADO: return "Cancelado";
        default: return "Outro";
    }
}

static void imprimir_chamado_historico(const Chamado *chm) {
    const char *equipe = (chm->nome_equipe[0] != '\0') ? chm->nome_equipe : "Nenhuma (Cancelado antes do despacho)";
    printf("UC: %d | Problema: %s | Urgencia: %d | Status: %s | Equipe: %s\n",
           chm->uc_instalacao,
           nome_tipo_chamado_hist(chm->tipo),
           chm->urgencia,
           nome_status_chamado_hist(chm->status),
           equipe);
}

void inicializar_historico(HistoricoChamados *hist) {
    hist->inicio = NULL;
    hist->fim = NULL;
    hist->total = 0;
}

int registrar_no_historico(HistoricoChamados *hist, Chamado *chm) {
    if (chm == NULL) return 0;

    NoHistorico *novo = (NoHistorico*) malloc(sizeof(NoHistorico));
    if (novo == NULL) return 0;

    novo->dados = chm;
    novo->prox = NULL;
    novo->ant = hist->fim;

    if (hist->fim == NULL) {
        hist->inicio = novo;
        hist->fim = novo;
    } else {
        hist->fim->prox = novo;
        hist->fim = novo;
    }

    hist->total++;
    return 1;
}

void navegar_historico(HistoricoChamados *hist) {
    if (hist->inicio == NULL) {
        printf("\nO historico de atendimentos esta vazio.\n");
        return;
    }

    NoHistorico *inicio_pagina = hist->inicio;
    int pagina_atual = 1;
    int total_paginas = (hist->total + ITENS_POR_PAGINA - 1) / ITENS_POR_PAGINA;
    int opcao = -1;

    do {
        printf("\n==================================================\n");
        printf("   HISTORICO DE CHAMADOS - Pagina %d de %d (Total: %d)\n",
               pagina_atual, total_paginas, hist->total);
        printf("==================================================\n");

        NoHistorico *atual = inicio_pagina;
        for (int i = 0; i < ITENS_POR_PAGINA && atual != NULL; i++) {
            printf("%d. ", (pagina_atual - 1) * ITENS_POR_PAGINA + i + 1);
            imprimir_chamado_historico(atual->dados);
            atual = atual->prox;
        }

        printf("\nNavegacao: [1] Pagina Anterior | [2] Proxima Pagina | [0] Sair\n");
        printf("Escolha: ");
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n');
            opcao = -1;
            continue;
        }

        if (opcao == 1) {
            if (pagina_atual > 1) {
                for (int i = 0; i < ITENS_POR_PAGINA && inicio_pagina->ant != NULL; i++) {
                    inicio_pagina = inicio_pagina->ant;
                }
                pagina_atual--;
            } else {
                printf("Voce ja esta na primeira pagina.\n");
            }
        } else if (opcao == 2) {
            if (pagina_atual < total_paginas) {
                for (int i = 0; i < ITENS_POR_PAGINA && inicio_pagina != NULL; i++) {
                    inicio_pagina = inicio_pagina->prox;
                }
                pagina_atual++;
            } else {
                printf("Voce ja esta na ultima pagina.\n");
            }
        } else if (opcao != 0) {
            printf("Opcao invalida!\n");
        }
    } while (opcao != 0);
}

// Consulta 1: Chamados atendidos por uma equipe
void consultar_historico_por_equipe(HistoricoChamados *hist, const char *nome_equipe) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Equipe '%s' ---\n", nome_equipe);
    while (atual != NULL) {
        if (strcmp(atual->dados->nome_equipe, nome_equipe) == 0) {
            imprimir_chamado_historico(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encontrado para esta equipe.\n");
    }
}

// Consulta 2: Chamados de uma instalação
void consultar_historico_por_uc(HistoricoChamados *hist, int uc) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Instalacao UC %d ---\n", uc);
    while (atual != NULL) {
        if (atual->dados->uc_instalacao == uc) {
            imprimir_chamado_historico(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encerrado encontrado para a UC %d.\n", uc);
    }
}

// Consulta 3: Chamados cancelados
void consultar_historico_cancelados(HistoricoChamados *hist) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico de Chamados Cancelados ---\n");
    while (atual != NULL) {
        if (atual->dados->status == STATUS_CHM_CANCELADO) {
            imprimir_chamado_historico(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado cancelado no historico.\n");
    }
}

// Consulta 4: Chamados por tipo
void consultar_historico_por_tipo(HistoricoChamados *hist, TipoChamado tipo) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico por Tipo (%s) ---\n", nome_tipo_chamado_hist(tipo));
    while (atual != NULL) {
        if (atual->dados->tipo == tipo) {
            imprimir_chamado_historico(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado deste tipo no historico.\n");
    }
}

void liberar_historico(HistoricoChamados *hist) {
    NoHistorico *atual = hist->inicio;
    while (atual != NULL) {
        NoHistorico *prox = atual->prox;
        free(atual->dados); // Libera a struct Chamado alocada na abertura
        free(atual);        // Libera o nó da lista dupla
        atual = prox;
    }
    hist->inicio = NULL;
    hist->fim = NULL;
    hist->total = 0;
}



