#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"
#include "entrada.h"
#include "nomes.h"

static void imprimir_chamado(const Chamado *chm) {
    const char *equipe;
    if (chm->nome_equipe[0] != '\0') {
        equipe = chm->nome_equipe;
    } else {
        equipe = "Nenhuma (cancelado antes do despacho)";
    }

    printf("UC: %d | Problema: %s | Urgencia: %d | Status: %s | Equipe: %s\n",
           chm->uc_instalacao,
           nome_tipo_chamado(chm->tipo),
           chm->urgencia,
           nome_status_chamado(chm->status),
           equipe);
}

void inicializar_historico(HistoricoChamados *hist) {
    hist->inicio = NULL;
    hist->fim = NULL;
    hist->total = 0;
}

int registrar_no_historico(HistoricoChamados *hist, Chamado *chm) {
    if (chm == NULL) {
        return 0;
    }

    NoHistorico *novo = (NoHistorico*) malloc(sizeof(NoHistorico));
    if (novo == NULL) {
        return 0;
    }

    novo->dados = chm;
    novo->ant = hist->fim;
    novo->prox = NULL;

    if (hist->fim == NULL) {
        hist->inicio = novo;
    } else {
        hist->fim->prox = novo;
    }
    hist->fim = novo;
    hist->total++;
    return 1;
}

void navegar_historico(HistoricoChamados *hist) {
    if (hist->inicio == NULL) {
        printf("\nO historico de atendimentos esta vazio.\n");
        return;
    }

    NoHistorico *inicio_pagina = hist->inicio;
    int pagina = 1;
    int total_paginas = (hist->total + ITENS_POR_PAGINA - 1) / ITENS_POR_PAGINA;
    int opcao;

    do {
        printf("\n==================================================\n");
        printf("   HISTORICO DE CHAMADOS - Pagina %d de %d (Total: %d)\n",
               pagina, total_paginas, hist->total);
        printf("==================================================\n");

        NoHistorico *atual = inicio_pagina;
        for (int i = 0; i < ITENS_POR_PAGINA && atual != NULL; i++) {
            printf("%d. ", (pagina - 1) * ITENS_POR_PAGINA + i + 1);
            imprimir_chamado(atual->dados);
            atual = atual->prox;
        }

        printf("\nNavegacao: [1] Pagina Anterior | [2] Proxima Pagina | [0] Sair\n");
        if (!ler_int("Escolha: ", 0, 2, &opcao)) {
            break; // fim da entrada
        }

        if (opcao == 1) {
            if (pagina > 1) {
                for (int i = 0; i < ITENS_POR_PAGINA && inicio_pagina->ant != NULL; i++) {
                    inicio_pagina = inicio_pagina->ant;
                }
                pagina--;
            } else {
                printf("Voce ja esta na primeira pagina.\n");
            }
        } else if (opcao == 2) {
            if (pagina < total_paginas) {
                for (int i = 0; i < ITENS_POR_PAGINA && inicio_pagina->prox != NULL; i++) {
                    inicio_pagina = inicio_pagina->prox;
                }
                pagina++;
            } else {
                printf("Voce ja esta na ultima pagina.\n");
            }
        }
    } while (opcao != 0);
}

void consultar_historico_por_equipe(HistoricoChamados *hist, const char *nome_equipe) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Equipe '%s' ---\n", nome_equipe);
    while (atual != NULL) {
        if (strcmp(atual->dados->nome_equipe, nome_equipe) == 0) {
            imprimir_chamado(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encontrado para esta equipe.\n");
    }
}

void consultar_historico_por_uc(HistoricoChamados *hist, int uc) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Instalacao UC %d ---\n", uc);
    while (atual != NULL) {
        if (atual->dados->uc_instalacao == uc) {
            imprimir_chamado(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encerrado encontrado para a UC %d.\n", uc);
    }
}

void consultar_historico_cancelados(HistoricoChamados *hist) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico de Chamados Cancelados ---\n");
    while (atual != NULL) {
        if (atual->dados->status == STATUS_CHM_CANCELADO) {
            imprimir_chamado(atual->dados);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado cancelado no historico.\n");
    }
}

void consultar_historico_por_tipo(HistoricoChamados *hist, TipoChamado tipo) {
    NoHistorico *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico por Tipo (%s) ---\n", nome_tipo_chamado(tipo));
    while (atual != NULL) {
        if (atual->dados->tipo == tipo) {
            imprimir_chamado(atual->dados);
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
        free(atual->dados);
        free(atual);
        atual = prox;
    }

    hist->inicio = NULL;
    hist->fim = NULL;
    hist->total = 0;
}
