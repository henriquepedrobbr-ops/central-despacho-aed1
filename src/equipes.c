#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equipes.h"
#include "nomes.h"

static void inserir_no_fim(NoEquipe **inicio, NoEquipe **fim, NoEquipe *no) {
    no->prox = NULL;
    if (*fim == NULL) {
        *inicio = no;
    } else {
        (*fim)->prox = no;
    }
    *fim = no;
}

// Tira o no da lista sem liberar a memoria.
static void desligar_no(NoEquipe **inicio, NoEquipe **fim, NoEquipe *anterior, NoEquipe *atual) {
    if (anterior == NULL) {
        *inicio = atual->prox;
    } else {
        anterior->prox = atual->prox;
    }
    if (atual == *fim) {
        *fim = anterior;
    }
}

// Como a lista esta em ordem de chegada, o primeiro encontrado
// e a equipe que esta disponivel ha mais tempo.
static NoEquipe* equipe_disponivel(NoEquipe *inicio, TipoEquipe tipo) {
    NoEquipe *atual = inicio;
    while (atual != NULL) {
        if (atual->dados->tipo == tipo) {
            return atual;
        }
        atual = atual->prox;
    }
    return NULL;
}

void inicializar_gestao_equipes(GestaoEquipes *gestao) {
    gestao->disp_inicio = NULL;
    gestao->disp_fim = NULL;
    gestao->atend_inicio = NULL;
    gestao->atend_fim = NULL;
}

Equipe* consultar_equipe_por_nome(GestaoEquipes *gestao, const char *nome) {
    NoEquipe *atual = gestao->disp_inicio;
    while (atual != NULL) {
        if (strcmp(atual->dados->nome, nome) == 0) {
            return atual->dados;
        }
        atual = atual->prox;
    }

    atual = gestao->atend_inicio;
    while (atual != NULL) {
        if (strcmp(atual->dados->nome, nome) == 0) {
            return atual->dados;
        }
        atual = atual->prox;
    }

    return NULL;
}

Equipe* consultar_equipe_por_uc(GestaoEquipes *gestao, int uc) {
    NoEquipe *atual = gestao->atend_inicio;
    while (atual != NULL) {
        Chamado *chm = atual->dados->chamado_em_atendimento;
        if (chm != NULL && chm->uc_instalacao == uc) {
            return atual->dados;
        }
        atual = atual->prox;
    }
    return NULL;
}

int cadastrar_equipe(GestaoEquipes *gestao, Equipe *nova_equipe) {
    if (gestao == NULL || nova_equipe == NULL) {
        return -1;
    }
    if (consultar_equipe_por_nome(gestao, nova_equipe->nome) != NULL) {
        return 0;
    }

    NoEquipe *novo_no = (NoEquipe*) malloc(sizeof(NoEquipe));
    if (novo_no == NULL) {
        return -1;
    }

    nova_equipe->status = EQP_DISPONIVEL;
    nova_equipe->chamado_em_atendimento = NULL;
    novo_no->dados = nova_equipe;

    inserir_no_fim(&gestao->disp_inicio, &gestao->disp_fim, novo_no);
    return 1;
}

Chamado* consultar_proximo_despachavel(CentralChamados *central, GestaoEquipes *gestao) {
    // Mesma regra do despacho: percorre as urgencias e devolve o primeiro
    // chamado cuja especialidade tenha equipe disponivel.
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = consultar_chamado_nivel(central, i);
        if (chm == NULL) {
            continue;
        }

        TipoEquipe tipo = tipo_equipe_necessario(chm->tipo);
        if (equipe_disponivel(gestao->disp_inicio, tipo) != NULL) {
            return chm;
        }
    }
    return NULL;
}

int despachar_proximo_chamado(GestaoEquipes *gestao, CentralChamados *central) {
    int tem_chamado = 0;

    // Procura o chamado mais urgente que tenha uma equipe compativel livre.
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = consultar_chamado_nivel(central, i);
        if (chm == NULL) {
            continue;
        }
        tem_chamado = 1;

        TipoEquipe tipo = tipo_equipe_necessario(chm->tipo);
        NoEquipe *equipe = equipe_disponivel(gestao->disp_inicio, tipo);
        if (equipe == NULL) {
            continue;
        }

        chm = remover_chamado_nivel(central, i);

        // Localiza o no anterior para retirar a equipe da lista de disponiveis.
        NoEquipe *anterior = NULL;
        NoEquipe *atual = gestao->disp_inicio;
        while (atual != equipe) {
            anterior = atual;
            atual = atual->prox;
        }
        desligar_no(&gestao->disp_inicio, &gestao->disp_fim, anterior, equipe);

        equipe->dados->status = EQP_EM_ATENDIMENTO;
        equipe->dados->chamado_em_atendimento = chm;

        chm->status = STATUS_CHM_EM_ATENDIMENTO;
        snprintf(chm->nome_equipe, sizeof(chm->nome_equipe), "%s", equipe->dados->nome);

        // O mesmo no da equipe passa para a lista de atendimento.
        inserir_no_fim(&gestao->atend_inicio, &gestao->atend_fim, equipe);
        return 1;
    }

    if (tem_chamado) {
        return -1; // existem chamados, mas falta equipe da especialidade certa
    }
    return 0;
}

Chamado* finalizar_atendimento_equipe(GestaoEquipes *gestao, ArvoreInstalacoes *arvore_instalacoes, const char *nome_equipe) {
    NoEquipe *atual = gestao->atend_inicio;
    NoEquipe *anterior = NULL;

    while (atual != NULL && strcmp(atual->dados->nome, nome_equipe) != 0) {
        anterior = atual;
        atual = atual->prox;
    }

    if (atual == NULL) {
        return NULL;
    }

    desligar_no(&gestao->atend_inicio, &gestao->atend_fim, anterior, atual);

    Equipe *equipe = atual->dados;
    Chamado *chm = equipe->chamado_em_atendimento;

    if (chm != NULL) {
        chm->status = STATUS_CHM_CONCLUIDO;
        Instalacao *inst = buscar_instalacao(arvore_instalacoes, chm->uc_instalacao);
        marcar_instalacao_com_energia(arvore_instalacoes, inst);
        marcar_instalacao_sem_chamado(inst);
    }

    equipe->status = EQP_DISPONIVEL;
    equipe->chamado_em_atendimento = NULL;

    // Quem terminou vai para o fim da fila de disponiveis.
    inserir_no_fim(&gestao->disp_inicio, &gestao->disp_fim, atual);
    return chm;
}

void listar_equipes_disponiveis(GestaoEquipes *gestao) {
    NoEquipe *atual = gestao->disp_inicio;
    if (atual == NULL) {
        printf("Nenhuma equipe disponivel no momento.\n");
        return;
    }

    while (atual != NULL) {
        printf("Equipe: %s | Especialidade: %s | Status: Disponivel\n",
               atual->dados->nome,
               nome_tipo_equipe(atual->dados->tipo));
        atual = atual->prox;
    }
}

void listar_equipes_em_atendimento(GestaoEquipes *gestao) {
    NoEquipe *atual = gestao->atend_inicio;
    if (atual == NULL) {
        printf("Nenhuma equipe em atendimento no momento.\n");
        return;
    }

    while (atual != NULL) {
        Chamado *chm = atual->dados->chamado_em_atendimento;
        int uc = (chm != NULL) ? chm->uc_instalacao : -1;
        printf("Equipe: %s | Especialidade: %s | Atendendo UC: %d\n",
               atual->dados->nome,
               nome_tipo_equipe(atual->dados->tipo),
               uc);
        atual = atual->prox;
    }
}

void listar_todas_equipes(GestaoEquipes *gestao) {
    printf("\n--- Equipes Disponiveis (por ordem de prioridade) ---\n");
    listar_equipes_disponiveis(gestao);
    printf("\n--- Equipes em Atendimento ---\n");
    listar_equipes_em_atendimento(gestao);
}

static void liberar_lista_equipes(NoEquipe *inicio) {
    NoEquipe *atual = inicio;
    while (atual != NULL) {
        NoEquipe *prox = atual->prox;

        // Se o programa terminar com chamado em atendimento, ele tambem precisa ser liberado.
        if (atual->dados->chamado_em_atendimento != NULL) {
            free(atual->dados->chamado_em_atendimento);
        }
        free(atual->dados);
        free(atual);
        atual = prox;
    }
}

void liberar_gestao_equipes(GestaoEquipes *gestao) {
    liberar_lista_equipes(gestao->disp_inicio);
    liberar_lista_equipes(gestao->atend_inicio);
    gestao->disp_inicio = NULL;
    gestao->disp_fim = NULL;
    gestao->atend_inicio = NULL;
    gestao->atend_fim = NULL;
}
