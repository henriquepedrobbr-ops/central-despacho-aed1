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

// Especialidade de equipe exigida por cada tipo de chamado
TipoEquipe tipo_equipe_necessario(TipoChamado tipo);

// Códigos de erro em *codigo_erro: 0 = sucesso, 1 = UC não cadastrada,
// 2 = já existe chamado aberto/em atendimento para a UC, 3 = erro de memória
Chamado* abrir_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc, TipoChamado tipo, int *codigo_erro);
Chamado* consultar_proximo_chamado(CentralChamados *central);
Chamado* remover_proximo_chamado(CentralChamados *central);
// Remove e devolve o chamado mais prioritário que possa ser atendido pelas
// especialidades indicadas (1 = existe equipe disponível desse tipo). NULL se nenhum.
Chamado* remover_proximo_para_tipos(CentralChamados *central, int tem_linha_viva, int tem_rede);
Chamado* cancelar_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc);
int existe_chamado_pendente(CentralChamados *central, int uc);
void listar_chamados_pendentes(CentralChamados *central);

void liberar_central_chamados(CentralChamados *central);

#endif
