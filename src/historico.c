#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"
#include "nomes.h"

typedef struct {
    const char *nome_equipe;
    int uc;
    TipoChamado tipo;
    int encontrados;
} FiltroHistoricoCtx;

void historico_imprimir_chamado(const Chamado *chm) {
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

static int visitar_por_equipe(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FiltroHistoricoCtx *ctx = (FiltroHistoricoCtx *) contexto;

    if (strcmp(chm->nome_equipe, ctx->nome_equipe) == 0) {
        historico_imprimir_chamado(chm);
        ctx->encontrados++;
    }
    return 1;
}

static int visitar_por_uc(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FiltroHistoricoCtx *ctx = (FiltroHistoricoCtx *) contexto;

    if (chm->uc_instalacao == ctx->uc) {
        historico_imprimir_chamado(chm);
        ctx->encontrados++;
    }
    return 1;
}

static int visitar_cancelados(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FiltroHistoricoCtx *ctx = (FiltroHistoricoCtx *) contexto;

    if (chm->status == STATUS_CHM_CANCELADO) {
        historico_imprimir_chamado(chm);
        ctx->encontrados++;
    }
    return 1;
}

static int visitar_por_tipo(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FiltroHistoricoCtx *ctx = (FiltroHistoricoCtx *) contexto;

    if (chm->tipo == ctx->tipo) {
        historico_imprimir_chamado(chm);
        ctx->encontrados++;
    }
    return 1;
}

void inicializar_historico(HistoricoChamados *hist) {
    if (hist == NULL) {
        return;
    }
    hist->lista = lista_dupla_criar();
}

int registrar_no_historico(HistoricoChamados *hist, Chamado *chm) {
    return hist != NULL && hist->lista != NULL && chm != NULL &&
           lista_dupla_inserir_fim(hist->lista, chm);
}

int percorrer_historico(const HistoricoChamados *hist, ListaDuplaVisitar visitar, void *contexto) {
    if (hist == NULL || hist->lista == NULL) {
        return 0;
    }
    return lista_dupla_percorrer(hist->lista, visitar, contexto);
}

size_t historico_total(const HistoricoChamados *hist) {
    if (hist == NULL || hist->lista == NULL) {
        return 0;
    }
    return lista_dupla_tamanho(hist->lista);
}

ListaDuplaIter *historico_iterador_inicio(const HistoricoChamados *hist) {
    if (hist == NULL || hist->lista == NULL) {
        return NULL;
    }
    return lista_dupla_iter_criar_inicio(hist->lista);
}

void consultar_historico_por_equipe(const HistoricoChamados *hist, const char *nome_equipe) {
    printf("\n--- Historico da Equipe '%s' ---\n", nome_equipe);
    if (hist == NULL || hist->lista == NULL || nome_equipe == NULL) {
        printf("Nenhum chamado encontrado para esta equipe.\n");
        return;
    }

    FiltroHistoricoCtx ctx = { nome_equipe, 0, CHM_FIO_CAIDO, 0 };
    lista_dupla_percorrer(hist->lista, visitar_por_equipe, &ctx);
    if (ctx.encontrados == 0) {
        printf("Nenhum chamado encontrado para esta equipe.\n");
    }
}

void consultar_historico_por_uc(const HistoricoChamados *hist, int uc) {
    printf("\n--- Historico da Instalacao UC %d ---\n", uc);
    if (hist == NULL || hist->lista == NULL) {
        printf("Nenhum chamado encerrado encontrado para a UC %d.\n", uc);
        return;
    }

    FiltroHistoricoCtx ctx = { NULL, uc, CHM_FIO_CAIDO, 0 };
    lista_dupla_percorrer(hist->lista, visitar_por_uc, &ctx);
    if (ctx.encontrados == 0) {
        printf("Nenhum chamado encerrado encontrado para a UC %d.\n", uc);
    }
}

void consultar_historico_cancelados(const HistoricoChamados *hist) {
    printf("\n--- Historico de Chamados Cancelados ---\n");
    if (hist == NULL || hist->lista == NULL) {
        printf("Nenhum chamado cancelado no historico.\n");
        return;
    }

    FiltroHistoricoCtx ctx = { NULL, 0, CHM_FIO_CAIDO, 0 };
    lista_dupla_percorrer(hist->lista, visitar_cancelados, &ctx);
    if (ctx.encontrados == 0) {
        printf("Nenhum chamado cancelado no historico.\n");
    }
}

void consultar_historico_por_tipo(const HistoricoChamados *hist, TipoChamado tipo) {
    printf("\n--- Historico por Tipo (%s) ---\n", nome_tipo_chamado(tipo));
    if (hist == NULL || hist->lista == NULL) {
        printf("Nenhum chamado deste tipo no historico.\n");
        return;
    }

    FiltroHistoricoCtx ctx = { NULL, 0, tipo, 0 };
    lista_dupla_percorrer(hist->lista, visitar_por_tipo, &ctx);
    if (ctx.encontrados == 0) {
        printf("Nenhum chamado deste tipo no historico.\n");
    }
}

void liberar_historico(HistoricoChamados *hist) {
    if (hist == NULL) {
        return;
    }
    lista_dupla_destruir(hist->lista, free);
    hist->lista = NULL;
}
