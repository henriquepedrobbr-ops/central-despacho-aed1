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

// O proprio Chamado serve de no da fila: so os ponteiros mudam.
static void enfileirar(FilaChamados *fila, Chamado *chm) {
    chm->prox = NULL;
    chm->ant = NULL;
    if (fila->fim == NULL) {
        fila->inicio = chm;
    } else {
        fila->fim->prox = chm;
    }
    fila->fim = chm;
}

// Tira o chamado da fila sem liberar a memoria dele.
static void desligar_no(FilaChamados *fila, Chamado *anterior, Chamado *atual) {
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

int existe_chamado_pendente(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc) {
    if (!verificar_chamado_ativo_instalacao(arvore_instalacoes, uc)) {
        return 0;
    }

    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *atual = central->filas[i].inicio;
        while (atual != NULL) {
            if (atual->uc_instalacao == uc) {
                return 1;
            }
            atual = atual->prox;
        }
    }
    return 0;
}

Chamado* abrir_chamado(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc, TipoChamado tipo, int *codigo_erro) {
    Instalacao *inst = buscar_instalacao(arvore_instalacoes, uc);
    if (inst == NULL) {
        *codigo_erro = 1;
        return NULL;
    }

    // Verifica diretamente na flag da instalacao na AVL se ja existe chamado ativo.
    if (instalacao_tem_chamado(inst)) {
        *codigo_erro = 2;
        return NULL;
    }

    Chamado *novo = (Chamado*) malloc(sizeof(Chamado));
    if (novo == NULL) {
        *codigo_erro = 3;
        return NULL;
    }

    novo->uc_instalacao = uc;
    novo->tipo = tipo;
    novo->urgencia = calcular_urgencia(tipo, inst->tipo);
    novo->nome_equipe[0] = '\0';
    novo->status = STATUS_CHM_ABERTO;

    marcar_instalacao_sem_energia(arvore_instalacoes, inst);
    marcar_instalacao_com_chamado(inst);

    enfileirar(&central->filas[novo->urgencia - 1], novo);

    *codigo_erro = 0;
    return novo;
}

Chamado* consultar_chamado_nivel(CentralChamados *central, int nivel) {
    if (nivel < 0 || nivel >= NUM_NIVEIS_URGENCIA) {
        return NULL;
    }
    return central->filas[nivel].inicio;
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

    Chamado *chm = fila->inicio;
    desligar_no(fila, NULL, chm);

    // O mesmo no sera religado no historico depois do encerramento.
    chm->prox = NULL;
    chm->ant = NULL;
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

Chamado* cancelar_chamado(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc) {
    Instalacao *inst = buscar_instalacao(arvore_instalacoes, uc);
    if (inst == NULL || !instalacao_tem_chamado(inst)) {
        return NULL;
    }

    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        FilaChamados *fila = &central->filas[i];
        Chamado *atual = fila->inicio;
        Chamado *anterior = NULL;

        while (atual != NULL) {
            if (atual->uc_instalacao == uc) {
                desligar_no(fila, anterior, atual);
                atual->prox = NULL;
                atual->ant = NULL;

                atual->status = STATUS_CHM_CANCELADO;
                marcar_instalacao_com_energia(arvore_instalacoes, inst);
                marcar_instalacao_sem_chamado(inst);
                return atual; // o main manda esse chamado para o historico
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
        Chamado *atual = central->filas[i].inicio;
        while (atual != NULL) {
            encontrou = 1;
            printf("[Urgencia %d] UC: %d | Problema: %s\n",
                   atual->urgencia,
                   atual->uc_instalacao,
                   nome_tipo_chamado(atual->tipo));
            atual = atual->prox;
        }
    }

    if (!encontrou) {
        printf("Nenhum chamado pendente na fila.\n");
    }
}

void liberar_central_chamados(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *atual = central->filas[i].inicio;
        while (atual != NULL) {
            Chamado *prox = atual->prox;
            free(atual);
            atual = prox;
        }
        central->filas[i].inicio = NULL;
        central->filas[i].fim = NULL;
    }
}
