#ifndef HISTORICO_H
#define HISTORICO_H

#include "estruturas.h"

#define ITENS_POR_PAGINA 5

// O proprio Chamado e o no da lista duplamente encadeada do historico.
typedef struct {
    Chamado *inicio;
    Chamado *fim;
    int total;
} HistoricoChamados;

void inicializar_historico(HistoricoChamados *hist);

// Reaproveita o mesmo no do chamado; nao aloca memoria.
void registrar_no_historico(HistoricoChamados *hist, Chamado *chm);
void navegar_historico(HistoricoChamados *hist);

void consultar_historico_por_equipe(HistoricoChamados *hist, const char *nome_equipe);
void consultar_historico_por_uc(HistoricoChamados *hist, int uc);
void consultar_historico_cancelados(HistoricoChamados *hist);
void consultar_historico_por_tipo(HistoricoChamados *hist, TipoChamado tipo);

void liberar_historico(HistoricoChamados *hist);

#endif
