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

static int comparar_chamado_uc(const void *chave, const void *dado) {
    const int *uc = (const int *) chave;
    const Chamado *chm = (const Chamado *) dado;
    return (*uc == chm->uc_instalacao) ? 0 : 1;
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

    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        if (fila_buscar(central->filas[i], &uc, comparar_chamado_uc) != NULL) {
            return 1;
        }
    }
    return 0;
}

Chamado* abrir_chamado(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes, int uc, TipoChamado tipo, int *codigo_erro) {
    if (codigo_erro == NULL) {
        return NULL;
    }
    if (central == NULL || arvore_instalacoes == NULL) {
        *codigo_erro = 3;
        return NULL;
    }

    Instalacao *inst = buscar_instalacao(arvore_instalacoes, uc);
    if (inst == NULL) {
        *codigo_erro = 1;
        return NULL;
    }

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

    Chamado *cancelado = NULL;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        cancelado = (Chamado *) fila_remover(central->filas[i], &uc, comparar_chamado_uc);
        if (cancelado != NULL) {
            break;
        }
    }

    if (cancelado != NULL) {
        cancelado->status = STATUS_CHM_CANCELADO;
        marcar_instalacao_com_energia(arvore_instalacoes, inst);
        marcar_instalacao_sem_chamado(inst);
    }

    return cancelado;
}

typedef struct {
    int encontrou;
} ListagemChamadosCtx;

static int imprimir_chamado_pendente(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    ListagemChamadosCtx *ctx = (ListagemChamadosCtx *) contexto;
    ctx->encontrou = 1;
    printf("[Urgencia %d] UC: %d | Problema: %s\n",
           chm->urgencia, chm->uc_instalacao, nome_tipo_chamado(chm->tipo));
    return 1;
}

void listar_chamados_pendentes(CentralChamados *central) {
    if (central == NULL) {
        printf("Nenhum chamado pendente na fila.\n");
        return;
    }

    ListagemChamadosCtx ctx = { 0 };
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        fila_percorrer(central->filas[i], imprimir_chamado_pendente, &ctx);
    }
    if (!ctx.encontrou) {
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
