#ifndef CHAMADOS_H
#define CHAMADOS_H

#include "estruturas.h"
#include "instalacoes.h"

#define NUM_NIVEIS_URGENCIA 3

typedef struct no_fila {
    Chamado *dados;          // Ponteiro para o chamado alocado uma única vez
    struct no_fila *prox;
} NoFila;

typedef struct {
    NoFila *inicio;
    NoFila *fim;
} FilaChamados;

typedef struct {
    FilaChamados filas[NUM_NIVEIS_URGENCIA];
} CentralChamados;

// Inicialização
void inicializar_central_chamados(CentralChamados *central);

Chamado* abrir_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc, TipoChamado tipo, int *codigo_erro);
Chamado* consultar_proximo_chamado(CentralChamados *central);
Chamado* remover_proximo_chamado(CentralChamados *central);
Chamado* cancelar_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc);
int existe_chamado_pendente(CentralChamados *central, int uc);
void listar_chamados_pendentes(CentralChamados *central);

void liberar_central_chamados(CentralChamados *central);

#endif 
