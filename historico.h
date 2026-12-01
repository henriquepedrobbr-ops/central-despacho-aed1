#ifndef HISTORICO_H
#define HISTORICO_H

#include "estruturas.h"

#define ITENS_POR_PAGINA 5

typedef struct no_historico {
    Chamado *dados;              // Ponteiro para o chamado alocado uma única vez
    struct no_historico *ant;
    struct no_historico *prox;
} NoHistorico;

typedef struct {
    NoHistorico *inicio;
    NoHistorico *fim;
    int total;
} HistoricoChamados;

void inicializar_historico(HistoricoChamados *hist);

int registrar_no_historico(HistoricoChamados *hist, Chamado *chm);
void navegar_historico(HistoricoChamados *hist);

void consultar_historico_por_equipe(HistoricoChamados *hist, const char *nome_equipe);
void consultar_historico_por_uc(HistoricoChamados *hist, int uc);
void consultar_historico_cancelados(HistoricoChamados *hist);
void consultar_historico_por_tipo(HistoricoChamados *hist, TipoChamado tipo);

void liberar_historico(HistoricoChamados *hist);

#endif 
