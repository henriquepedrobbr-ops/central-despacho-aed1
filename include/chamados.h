#ifndef CHAMADOS_H
#define CHAMADOS_H

#include "estruturas.h"
#include "instalacoes.h"

#define NUM_NIVEIS_URGENCIA 3

typedef struct no_fila {
    Chamado *dados;
    struct no_fila *prox;
} NoFila;

typedef struct {
    NoFila *inicio;
    NoFila *fim;
} FilaChamados;

typedef struct {
    FilaChamados filas[NUM_NIVEIS_URGENCIA];
} CentralChamados;

void inicializar_central_chamados(CentralChamados *central);

// Diz qual especialidade de equipe atende cada tipo de chamado.
TipoEquipe tipo_equipe_necessario(TipoChamado tipo);

// codigo_erro: 0 = ok, 1 = UC nao cadastrada, 2 = ja existe chamado, 3 = sem memoria
Chamado* abrir_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc, TipoChamado tipo, int *codigo_erro);
Chamado* consultar_proximo_chamado(CentralChamados *central);
Chamado* consultar_chamado_nivel(CentralChamados *central, int nivel);
Chamado* remover_proximo_chamado(CentralChamados *central);
Chamado* remover_chamado_nivel(CentralChamados *central, int nivel);
Chamado* cancelar_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc);
int existe_chamado_pendente(CentralChamados *central, int uc);
void listar_chamados_pendentes(CentralChamados *central);

void liberar_central_chamados(CentralChamados *central);

#endif
