#include <stdio.h>
#include <stdlib.h>
#include "chamados.h"
#include "nomes.h"

static UrgenciaChamado calcular_urgencia(TipoChamado tipo_chm, TipoInstalacao tipo_inst) {
    if (tipo_chm == CHM_FIO_CAIDO) {
        return URGENCIA_RISCO_VIDA;
    }
    if (tipo_inst == INST_SERVICO_ESSENCIAL) {
        return URGENCIA_SERVICO_ESSENCIAL;
    }
    return URGENCIA_DEMAIS_CASOS;
}

TipoEquipe tipo_equipe_necessario(TipoChamado tipo) {
    return (tipo == CHM_FIO_CAIDO) ? EQP_LINHA_VIVA : EQP_REDE;
}

static void enfileirar(FilaChamados *fila, NoFila *novo) {
    novo->prox = NULL;
    if (fila->fim == NULL) {
        fila->inicio = novo;
        fila->fim = novo;
    } else {
        fila->fim->prox = novo;
        fila->fim = novo;
    }
}

// Desliga o nó 'atual' da fila (anterior é o nó que o precede, ou NULL). Não libera o nó.
static void desligar_no(FilaChamados *fila, NoFila *anterior, NoFila *atual) {
    if (anterior == NULL) {
        fila->inicio = atual->prox;
    } else {
        anterior->prox = atual->prox;
    }
    if (atual == fila->fim) {
        fila->fim = anterior;
    }
}

void inicializar_central_chamados(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        central->filas[i].inicio = NULL;
        central->filas[i].fim = NULL;
    }
}

int existe_chamado_pendente(CentralChamados *central, int uc) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            if (atual->dados->uc_instalacao == uc) {
                return 1;
            }
            atual = atual->prox;
        }
    }
    return 0;
}

Chamado* abrir_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc, TipoChamado tipo, int *codigo_erro) {
    Instalacao *inst = buscar_instalacao(raiz_instalacoes, uc);
    if (inst == NULL) {
        *codigo_erro = 1;
        return NULL;
    }

    // Invariante: instalação sem energia <=> existe chamado aberto ou em atendimento.
    // Isso evita varrer as filas (O(n)) a cada chamado: a checagem é O(log n) da busca na AVL.
    if (inst->status == INST_SEM_ENERGIA) {
        *codigo_erro = 2;
        return NULL;
    }

    Chamado *novo = (Chamado*) malloc(sizeof(Chamado));
    NoFila *no = (NoFila*) malloc(sizeof(NoFila));
    if (novo == NULL || no == NULL) {
        free(novo);
        free(no);
        *codigo_erro = 3;
        return NULL;
    }

    novo->uc_instalacao = uc;
    novo->tipo = tipo;
    novo->urgencia = calcular_urgencia(tipo, inst->tipo);
    novo->nome_equipe[0] = '\0'; // Fica vazio até o chamado ser despachado
    novo->status = STATUS_CHM_ABERTO;

    inst->status = INST_SEM_ENERGIA;

    no->dados = novo;
    enfileirar(&central->filas[novo->urgencia - 1], no);

    *codigo_erro = 0;
    return novo;
}

Chamado* consultar_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        if (central->filas[i].inicio != NULL) {
            return central->filas[i].inicio->dados;
        }
    }
    return NULL;
}

Chamado* remover_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        FilaChamados *fila = &central->filas[i];
        if (fila->inicio != NULL) {
            NoFila *removido = fila->inicio;
            Chamado *chm = removido->dados;
            desligar_no(fila, NULL, removido);
            free(removido); // Libera apenas o nó da fila; a struct Chamado continua viva
            return chm;
        }
    }
    return NULL;
}

Chamado* remover_proximo_para_tipos(CentralChamados *central, int tem_linha_viva, int tem_rede) {
    // Invariante: urgência 1 (fila 0) é sempre fio caído, que exige linha viva; as filas de
    // urgência 2 e 3 só têm chamados que exigem equipe de rede. Assim, cada fila é inteira
    // compatível ou inteira incompatível, e basta olhar a cabeça de cada uma: O(1).
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        int fila_atendivel = (i == URGENCIA_RISCO_VIDA - 1) ? tem_linha_viva : tem_rede;
        if (fila_atendivel && central->filas[i].inicio != NULL) {
            NoFila *removido = central->filas[i].inicio;
            Chamado *chm = removido->dados;
            desligar_no(&central->filas[i], NULL, removido);
            free(removido);
            return chm;
        }
    }
    return NULL;
}

Chamado* cancelar_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        FilaChamados *fila = &central->filas[i];
        NoFila *atual = fila->inicio;
        NoFila *anterior = NULL;

        while (atual != NULL) {
            if (atual->dados->uc_instalacao == uc) {
                Chamado *chm = atual->dados;

                desligar_no(fila, anterior, atual);
                free(atual);

                chm->status = STATUS_CHM_CANCELADO;
                Instalacao *inst = buscar_instalacao(raiz_instalacoes, uc);
                if (inst != NULL) {
                    inst->status = INST_COM_ENERGIA;
                }

                return chm; // Retorna o ponteiro para ser enviado ao Histórico (Módulo 4)
            }
            anterior = atual;
            atual = atual->prox;
        }
    }
    return NULL;
}

void listar_chamados_pendentes(CentralChamados *central) {
    int encontrou = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            encontrou = 1;
            printf("[Urgencia %d] UC: %d | Problema: %s\n",
                   atual->dados->urgencia,
                   atual->dados->uc_instalacao,
                   nome_tipo_chamado(atual->dados->tipo));
            atual = atual->prox;
        }
    }
    if (!encontrou) {
        printf("Nenhum chamado pendente na fila.\n");
    }
}

void liberar_central_chamados(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            NoFila *prox = atual->prox;
            free(atual->dados);
            free(atual);
            atual = prox;
        }
        central->filas[i].inicio = NULL;
        central->filas[i].fim = NULL;
    }
}
