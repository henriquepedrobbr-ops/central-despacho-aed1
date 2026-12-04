#ifndef EQUIPES_H
#define EQUIPES_H

#include "estruturas.h"
#include "instalacoes.h"
#include "chamados.h"

typedef struct no_equipe {
    Equipe *dados;
    struct no_equipe *prox;
} NoEquipe;

typedef struct {
    NoEquipe *disp_inicio;
    NoEquipe *disp_fim;
    NoEquipe *atend_inicio;
    NoEquipe *atend_fim;
} GestaoEquipes;

void inicializar_gestao_equipes(GestaoEquipes *gestao);

// Retorno: 1 = cadastrou, 0 = nome repetido, -1 = erro de alocacao
int cadastrar_equipe(GestaoEquipes *gestao, Equipe *nova_equipe);
Equipe* consultar_equipe_por_nome(GestaoEquipes *gestao, const char *nome);
Equipe* consultar_equipe_por_uc(GestaoEquipes *gestao, int uc);

// Retorna o chamado mais urgente que possui equipe compativel disponivel.
// Pode ser diferente do topo absoluto da fila quando o topo esta bloqueado.
Chamado* consultar_proximo_despachavel(CentralChamados *central, GestaoEquipes *gestao);

// Retorno: 1 = despachou, 0 = fila vazia, -1 = nenhuma equipe compativel
int despachar_proximo_chamado(GestaoEquipes *gestao, CentralChamados *central);

Chamado* finalizar_atendimento_equipe(GestaoEquipes *gestao, ArvoreInstalacoes *arvore_instalacoes, const char *nome_equipe);

void listar_todas_equipes(GestaoEquipes *gestao);
void listar_equipes_disponiveis(GestaoEquipes *gestao);
void listar_equipes_em_atendimento(GestaoEquipes *gestao);

void liberar_gestao_equipes(GestaoEquipes *gestao);

#endif
