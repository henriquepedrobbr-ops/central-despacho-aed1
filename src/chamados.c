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

static void restaurar_fila(Fila *destino, Fila *aux) {
    while (!fila_vazia(aux)) {
        fila_enfileirar(destino, fila_desenfileirar(aux));
    }
}

void inicializar_central_chamados(CentralChamados *central) {
    if (central == NULL) {
        return;
    }
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        central->filas[i] = fila_criar();
    }
}

int existe_chamado_pendente(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc) {
    if (central == NULL || !verificar_chamado_ativo_instalacao(arvore_instalacoes, uc)) {
        return 0;
    }

    Fila *aux = fila_criar();
    if (aux == NULL) {
        return 0;
    }

    int encontrou = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Fila *fila = central->filas[i];
        while (!fila_vazia(fila)) {
            Chamado *chm = (Chamado *) fila_desenfileirar(fila);
            if (chm->uc_instalacao == uc) {
                encontrou = 1;
            }
            fila_enfileirar(aux, chm);
        }
        restaurar_fila(fila, aux);
        if (encontrou) {
            break;
        }
    }

    fila_destruir(aux, NULL);
    return encontrou;
}

Chamado* abrir_chamado(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc, TipoChamado tipo, int *codigo_erro) {
    if (central == NULL || arvore_instalacoes == NULL) {
        *codigo_erro = 3;
        return NULL;
    }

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

    if (!fila_enfileirar(central->filas[novo->urgencia - 1], novo)) {
        free(novo);
        *codigo_erro = 3;
        return NULL;
    }

    marcar_instalacao_sem_energia(arvore_instalacoes, inst);
    marcar_instalacao_com_chamado(inst);

    *codigo_erro = 0;
    return novo;
}

Chamado* consultar_chamado_nivel(CentralChamados *central, int nivel) {
    if (central == NULL || nivel < 0 || nivel >= NUM_NIVEIS_URGENCIA) {
        return NULL;
    }
    return (Chamado *) fila_frente(central->filas[nivel]);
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
    if (central == NULL || nivel < 0 || nivel >= NUM_NIVEIS_URGENCIA) {
        return NULL;
    }
    return (Chamado *) fila_desenfileirar(central->filas[nivel]);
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
    if (central == NULL) {
        return NULL;
    }

    Instalacao *inst = buscar_instalacao(arvore_instalacoes, uc);
    if (inst == NULL || !instalacao_tem_chamado(inst)) {
        return NULL;
    }

    Fila *aux = fila_criar();
    if (aux == NULL) {
        return NULL;
    }

    Chamado *cancelado = NULL;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Fila *fila = central->filas[i];
        while (!fila_vazia(fila)) {
            Chamado *chm = (Chamado *) fila_desenfileirar(fila);
            if (cancelado == NULL && chm->uc_instalacao == uc) {
                cancelado = chm;
            } else {
                fila_enfileirar(aux, chm);
            }
        }
        restaurar_fila(fila, aux);
        if (cancelado != NULL) {
            break;
        }
    }

    fila_destruir(aux, NULL);

    if (cancelado != NULL) {
        cancelado->status = STATUS_CHM_CANCELADO;
        marcar_instalacao_com_energia(arvore_instalacoes, inst);
        marcar_instalacao_sem_chamado(inst);
    }

    return cancelado;
}

void listar_chamados_pendentes(CentralChamados *central) {
    if (central == NULL) {
        printf("Nenhum chamado pendente na fila.\n");
        return;
    }

    Fila *aux = fila_criar();
    if (aux == NULL) {
        printf("Erro de alocacao ao listar chamados.\n");
        return;
    }

    int encontrou = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Fila *fila = central->filas[i];
        while (!fila_vazia(fila)) {
            Chamado *chm = (Chamado *) fila_desenfileirar(fila);
            encontrou = 1;
            printf("[Urgencia %d] UC: %d | Problema: %s\n",
                   chm->urgencia,
                   chm->uc_instalacao,
                   nome_tipo_chamado(chm->tipo));
            fila_enfileirar(aux, chm);
        }
        restaurar_fila(fila, aux);
    }

    fila_destruir(aux, NULL);

    if (!encontrou) {
        printf("Nenhum chamado pendente na fila.\n");
    }
}

void liberar_central_chamados(CentralChamados *central) {
    if (central == NULL) {
        return;
    }
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        if (central->filas[i] != NULL) {
            while (!fila_vazia(central->filas[i])) {
                free(fila_desenfileirar(central->filas[i]));
            }
            fila_destruir(central->filas[i], NULL);
            central->filas[i] = NULL;
        }
    }
}
