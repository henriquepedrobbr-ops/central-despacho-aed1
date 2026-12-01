#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equipes.h"
#include "nomes.h"

static void inserir_fim_lista(NoEquipe **inicio, NoEquipe **fim, NoEquipe *no) {
    no->prox = NULL;
    if (*fim == NULL) {
        *inicio = no;
        *fim = no;
    } else {
        (*fim)->prox = no;
        *fim = no;
    }
}

static void desligar_no_equipe(NoEquipe **inicio, NoEquipe **fim, NoEquipe *anterior, NoEquipe *atual) {
    if (anterior == NULL) {
        *inicio = atual->prox;
    } else {
        anterior->prox = atual->prox;
    }
    if (atual == *fim) {
        *fim = anterior;
    }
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
        if (atual->dados->chamado_em_atendimento != NULL &&
            atual->dados->chamado_em_atendimento->uc_instalacao == uc) {
            return atual->dados;
        }
        atual = atual->prox;
    }
    return NULL;
}

// Retorna: 1 = sucesso, 0 = nome duplicado, -1 = erro de memória ou ponteiro inválido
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

    inserir_fim_lista(&gestao->disp_inicio, &gestao->disp_fim, novo_no);
    return 1;
}

// Retornos:
//  1 = chamado despachado com sucesso
//  0 = nenhum chamado pendente na fila
// -1 = há chamados, mas nenhuma equipe disponível com a especialidade adequada para eles
// Regra: despacha o chamado mais prioritário PARA O QUAL existe equipe disponível.
// Se o mais urgente não tem equipe adequada, ele continua na fila (mantendo seu lugar)
// e o sistema segue atendendo os demais, sem travar.
int despachar_proximo_chamado(GestaoEquipes *gestao, CentralChamados *central) {
    if (consultar_proximo_chamado(central) == NULL) {
        return 0;
    }

    int tem_linha_viva = 0, tem_rede = 0;
    for (NoEquipe *n = gestao->disp_inicio; n != NULL; n = n->prox) {
        if (n->dados->tipo == EQP_LINHA_VIVA) tem_linha_viva = 1;
        else if (n->dados->tipo == EQP_REDE) tem_rede = 1;
    }

    Chamado *chm_despachado = remover_proximo_para_tipos(central, tem_linha_viva, tem_rede);
    if (chm_despachado == NULL) {
        return -1;
    }

    // Procura a primeira equipe compatível (a que está disponível há mais tempo).
    // Existe, por construção: o chamado só foi removido porque há equipe desse tipo.
    TipoEquipe tipo_necessario = tipo_equipe_necessario(chm_despachado->tipo);
    NoEquipe *atual = gestao->disp_inicio;
    NoEquipe *anterior = NULL;
    while (atual->dados->tipo != tipo_necessario) {
        anterior = atual;
        atual = atual->prox;
    }

    // Remove o nó da lista de disponíveis sem desalocá-lo
    desligar_no_equipe(&gestao->disp_inicio, &gestao->disp_fim, anterior, atual);

    Equipe *eqp = atual->dados;
    eqp->status = EQP_EM_ATENDIMENTO;
    eqp->chamado_em_atendimento = chm_despachado;

    chm_despachado->status = STATUS_CHM_EM_ATENDIMENTO;
    strncpy(chm_despachado->nome_equipe, eqp->nome, sizeof(chm_despachado->nome_equipe) - 1);
    chm_despachado->nome_equipe[sizeof(chm_despachado->nome_equipe) - 1] = '\0';

    // Reaproveita o mesmo nó na lista de equipes em atendimento
    inserir_fim_lista(&gestao->atend_inicio, &gestao->atend_fim, atual);
    return 1;
}

// Encerra o atendimento de uma equipe, devolve energia à instalação e retorna o Chamado para o Histórico
Chamado* finalizar_atendimento_equipe(GestaoEquipes *gestao, NoAVL *raiz_instalacoes, const char *nome_equipe) {
    NoEquipe *atual = gestao->atend_inicio;
    NoEquipe *anterior = NULL;

    while (atual != NULL && strcmp(atual->dados->nome, nome_equipe) != 0) {
        anterior = atual;
        atual = atual->prox;
    }

    if (atual == NULL) {
        return NULL; // Equipe não encontrada ou não está em atendimento
    }

    // Desvincula o nó da lista de atendimento sem desalocá-lo
    desligar_no_equipe(&gestao->atend_inicio, &gestao->atend_fim, anterior, atual);

    Equipe *eqp = atual->dados;
    Chamado *chm_concluido = eqp->chamado_em_atendimento;

    // Atualiza chamado e instalação
    if (chm_concluido != NULL) {
        chm_concluido->status = STATUS_CHM_CONCLUIDO;
        Instalacao *inst = buscar_instalacao(raiz_instalacoes, chm_concluido->uc_instalacao);
        if (inst != NULL) {
            inst->status = INST_COM_ENERGIA;
        }
    }

    // Libera a equipe e a coloca no final da fila de disponíveis
    eqp->status = EQP_DISPONIVEL;
    eqp->chamado_em_atendimento = NULL;
    inserir_fim_lista(&gestao->disp_inicio, &gestao->disp_fim, atual);

    return chm_concluido;
}

void listar_equipes_disponiveis(GestaoEquipes *gestao) {
    NoEquipe *atual = gestao->disp_inicio;
    if (atual == NULL) {
        printf("Nenhuma equipe disponivel no momento.\n");
        return;
    }
    while (atual != NULL) {
        printf("Equipe: %s | Especialidade: %s | Status: Disponivel\n",
               atual->dados->nome, nome_tipo_equipe(atual->dados->tipo));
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
        int uc = (atual->dados->chamado_em_atendimento != NULL)
                     ? atual->dados->chamado_em_atendimento->uc_instalacao
                     : -1;
        printf("Equipe: %s | Especialidade: %s | Atendendo UC: %d\n",
               atual->dados->nome, nome_tipo_equipe(atual->dados->tipo), uc);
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
        // Se o programa encerrar com chamado ainda em atendimento, libera o chamado também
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
