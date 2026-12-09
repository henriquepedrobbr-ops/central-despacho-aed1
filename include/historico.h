#ifndef HISTORICO_H
#define HISTORICO_H

#include <stddef.h>
#include "estruturas.h"
#include "lista_dupla.h"

#define ITENS_POR_PAGINA 5

typedef struct {
    ListaDupla *lista;
} HistoricoChamados;

void inicializar_historico(HistoricoChamados *hist);
void registrar_no_historico(HistoricoChamados *hist, Chamado *chm);

size_t historico_total(const HistoricoChamados *hist);
ListaDuplaIter *historico_iterador_inicio(const HistoricoChamados *hist);
void historico_imprimir_chamado(const Chamado *chm);

void consultar_historico_por_equipe(const HistoricoChamados *hist, const char *nome_equipe);
void consultar_historico_por_uc(const HistoricoChamados *hist, int uc);
void consultar_historico_cancelados(const HistoricoChamados *hist);
void consultar_historico_por_tipo(const HistoricoChamados *hist, TipoChamado tipo);

void liberar_historico(HistoricoChamados *hist);

#endif
