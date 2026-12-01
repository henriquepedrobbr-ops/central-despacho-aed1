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
    if (tipo == CHM_FIO_CAIDO) {
        return EQP_LINHA_VIVA;
    }
    return EQP_REDE;
}

static void enfileirar(FilaChamados *fila, NoFila *novo) {
    novo->prox = NULL;
    if (fila->fim == NULL) {
        fila->inicio = novo;
    } else {
        fila->fim->prox = novo;
    }
    fila->fim = novo;
}

// Tira o no da fila, mas nao libera a memoria dele.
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

    // Sem energia quer dizer que essa UC ja tem chamado aberto ou em atendimento.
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
    novo->nome_equipe[0] = '\0';
    novo->status = STATUS_CHM_ABERTO;

    inst->status = INST_SEM_ENERGIA;

    no->dados = novo;
    enfileirar(&central->filas[novo->urgencia - 1], no);

    *codigo_erro = 0;
    return novo;
}

Chamado* consultar_chamado_nivel(CentralChamados *central, int nivel) {
    if (nivel < 0 || nivel >= NUM_NIVEIS_URGENCIA) {
        return NULL;
    }
    if (central->filas[nivel].inicio == NULL) {
        return NULL;
    }
    return central->filas[nivel].inicio->dados;
}

Chamado* consultar_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = consultar_chamado_nivel(central, i);
        if (chm != NULL) {
            return chm;
        }
    }
    return NULL;
}

Chamado* remover_chamado_nivel(CentralChamados *central, int nivel) {
    if (nivel < 0 || nivel >= NUM_NIVEIS_URGENCIA) {
        return NULL;
    }

    FilaChamados *fila = &central->filas[nivel];
    if (fila->inicio == NULL) {
        return NULL;
    }

    NoFila *removido = fila->inicio;
    Chamado *chm = removido->dados;
    desligar_no(fila, NULL, removido);
    free(removido); // o Chamado continua na memoria, so o no da fila sai
    return chm;
}

Chamado* remover_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = remover_chamado_nivel(central, i);
        if (chm != NULL) {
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
                return chm; // o main manda esse chamado para o historico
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
