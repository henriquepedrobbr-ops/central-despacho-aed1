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

void registrar_no_historico(HistoricoChamados *hist, Chamado *chm) {
    if (chm == NULL) {
        return;
    }

    // O mesmo no da fila/atendimento passa a integrar o historico.
    chm->ant = hist->fim;
    chm->prox = NULL;

    if (hist->fim == NULL) {
        hist->inicio = chm;
    } else {
        hist->fim->prox = chm;
    }
    hist->fim = chm;
    hist->total++;
}

void navegar_historico(HistoricoChamados *hist) {
    if (hist->inicio == NULL) {
        printf("\nO historico de atendimentos esta vazio.\n");
        return;
    }

    Chamado *inicio_pagina = hist->inicio;
    int pagina = 1;
    int total_paginas = (hist->total + ITENS_POR_PAGINA - 1) / ITENS_POR_PAGINA;
    int opcao;

    do {
        printf("\n==================================================\n");
        printf("   HISTORICO DE CHAMADOS - Pagina %d de %d (Total: %d)\n",
               pagina, total_paginas, hist->total);
        printf("==================================================\n");

        Chamado *atual = inicio_pagina;
        for (int i = 0; i < ITENS_POR_PAGINA && atual != NULL; i++) {
            printf("%d. ", (pagina - 1) * ITENS_POR_PAGINA + i + 1);
            imprimir_chamado(atual);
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
    Chamado *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Equipe '%s' ---\n", nome_equipe);
    while (atual != NULL) {
        if (strcmp(atual->nome_equipe, nome_equipe) == 0) {
            imprimir_chamado(atual);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encontrado para esta equipe.\n");
    }
}

void consultar_historico_por_uc(HistoricoChamados *hist, int uc) {
    Chamado *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico da Instalacao UC %d ---\n", uc);
    while (atual != NULL) {
        if (atual->uc_instalacao == uc) {
            imprimir_chamado(atual);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado encerrado encontrado para a UC %d.\n", uc);
    }
}

void consultar_historico_cancelados(HistoricoChamados *hist) {
    Chamado *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico de Chamados Cancelados ---\n");
    while (atual != NULL) {
        if (atual->status == STATUS_CHM_CANCELADO) {
            imprimir_chamado(atual);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado cancelado no historico.\n");
    }
}

void consultar_historico_por_tipo(HistoricoChamados *hist, TipoChamado tipo) {
    Chamado *atual = hist->inicio;
    int encontrados = 0;

    printf("\n--- Historico por Tipo (%s) ---\n", nome_tipo_chamado(tipo));
    while (atual != NULL) {
        if (atual->tipo == tipo) {
            imprimir_chamado(atual);
            encontrados++;
        }
        atual = atual->prox;
    }

    if (encontrados == 0) {
        printf("Nenhum chamado deste tipo no historico.\n");
    }
}

void liberar_historico(HistoricoChamados *hist) {
    Chamado *atual = hist->inicio;
    while (atual != NULL) {
        Chamado *prox = atual->prox;
        free(atual);
        atual = prox;
    }

    hist->inicio = NULL;
    hist->fim = NULL;
    hist->total = 0;
}
