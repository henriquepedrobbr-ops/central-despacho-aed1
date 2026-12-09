#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instalacoes.h"
#include "nomes.h"

typedef struct {
    TipoInstalacao tipo;
    int encontrados;
} FiltroTipoCtx;

static int comparar_instalacoes_uc(const void *a, const void *b) {
    const Instalacao *inst_a = (const Instalacao *) a;
    const Instalacao *inst_b = (const Instalacao *) b;

    if (inst_a->uc < inst_b->uc) {
        return -1;
    }
    if (inst_a->uc > inst_b->uc) {
        return 1;
    }
    return 0;
}

static int visitar_sem_energia(void *dado, void *contexto) {
    const Instalacao *inst = (const Instalacao *) dado;
    int *encontrados = (int *) contexto;

    if (inst->status == INST_SEM_ENERGIA) {
        (*encontrados)++;
        printf("UC: %d | Titular: %s | Tipo: %s\n",
               inst->uc,
               inst->nome_titular,
               nome_tipo_instalacao(inst->tipo));
    }
    return 1;
}

static int visitar_por_tipo(void *dado, void *contexto) {
    const Instalacao *inst = (const Instalacao *) dado;
    FiltroTipoCtx *ctx = (FiltroTipoCtx *) contexto;

    if (inst->tipo == ctx->tipo) {
        ctx->encontrados++;
        printf("UC: %d | Titular: %s | Status: %s\n",
               inst->uc,
               inst->nome_titular,
               inst->status == INST_COM_ENERGIA ? "Com energia" : "Sem energia");
    }
    return 1;
}

void inicializar_arvore_instalacoes(ArvoreInstalacoes *arvore) {
    if (arvore == NULL) {
        return;
    }
    arvore->avl = avl_criar(comparar_instalacoes_uc);
    arvore->sem_energia = 0;
}

int inserir_instalacao(ArvoreInstalacoes *arvore, Instalacao *nova_inst) {
    if (arvore == NULL || arvore->avl == NULL || nova_inst == NULL) {
        return -1;
    }

    int sucesso = avl_inserir(arvore->avl, nova_inst);
    if (sucesso == 1 && nova_inst->status == INST_SEM_ENERGIA) {
        arvore->sem_energia++;
    }
    return sucesso;
}

Instalacao* buscar_instalacao(const ArvoreInstalacoes *arvore, int uc) {
    if (arvore == NULL || arvore->avl == NULL) {
        return NULL;
    }

    Instalacao chave;
    chave.uc = uc;
    return (Instalacao *) avl_buscar(arvore->avl, &chave);
}

int atualizar_instalacao(ArvoreInstalacoes *arvore, int uc, const char *novo_titular, TipoInstalacao novo_tipo) {
    if (novo_titular == NULL) {
        return 0;
    }

    Instalacao *inst = buscar_instalacao(arvore, uc);
    if (inst == NULL) {
        return 0;
    }

    strncpy(inst->nome_titular, novo_titular, sizeof(inst->nome_titular) - 1);
    inst->nome_titular[sizeof(inst->nome_titular) - 1] = '\0';
    inst->tipo = novo_tipo;
    return 1;
}

int remover_instalacao(ArvoreInstalacoes *arvore, int uc) {
    if (arvore == NULL || arvore->avl == NULL) {
        return 0;
    }

    Instalacao *inst = buscar_instalacao(arvore, uc);
    if (inst == NULL) {
        return 0;
    }

    // Nao deixa remover uma UC que ainda tem chamado aberto ou em atendimento.
    if (instalacao_tem_chamado(inst) || inst->status == INST_SEM_ENERGIA) {
        return -1;
    }

    Instalacao chave;
    chave.uc = uc;
    Instalacao *removida = (Instalacao *) avl_remover(arvore->avl, &chave);
    if (removida == NULL) {
        return 0;
    }

    free(removida);
    return 1;
}

void listar_instalacoes_sem_energia(const ArvoreInstalacoes *arvore) {
    if (arvore == NULL || arvore->avl == NULL) {
        printf("Nenhuma instalacao sem energia no momento.\n");
        return;
    }

    int encontrados = 0;
    avl_percorrer_em_ordem(arvore->avl, visitar_sem_energia, &encontrados);
    if (encontrados == 0) {
        printf("Nenhuma instalacao sem energia no momento.\n");
    }
}

int contar_instalacoes_sem_energia(const ArvoreInstalacoes *arvore) {
    return (arvore != NULL) ? arvore->sem_energia : 0;
}

void listar_instalacoes_por_tipo(const ArvoreInstalacoes *arvore, TipoInstalacao tipo) {
    if (arvore == NULL || arvore->avl == NULL) {
        printf("Nenhuma instalacao encontrada para o tipo %s.\n", nome_tipo_instalacao(tipo));
        return;
    }

    FiltroTipoCtx ctx = { tipo, 0 };
    avl_percorrer_em_ordem(arvore->avl, visitar_por_tipo, &ctx);
    if (ctx.encontrados == 0) {
        printf("Nenhuma instalacao encontrada para o tipo %s.\n", nome_tipo_instalacao(tipo));
    }
}

size_t contar_total_instalacoes(const ArvoreInstalacoes *arvore) {
    if (arvore == NULL || arvore->avl == NULL) {
        return 0;
    }
    return avl_tamanho(arvore->avl);
}

int percorrer_instalacoes(const ArvoreInstalacoes *arvore, AVLVisitar visitar, void *contexto) {
    if (arvore == NULL || arvore->avl == NULL) {
        return 0;
    }
    return avl_percorrer_em_ordem(arvore->avl, visitar, contexto);
}

void marcar_instalacao_sem_energia(ArvoreInstalacoes *arvore, Instalacao *inst) {
    if (arvore != NULL && inst != NULL && inst->status == INST_COM_ENERGIA) {
        inst->status = INST_SEM_ENERGIA;
        arvore->sem_energia++;
    }
}

void marcar_instalacao_com_energia(ArvoreInstalacoes *arvore, Instalacao *inst) {
    if (arvore != NULL && inst != NULL && inst->status == INST_SEM_ENERGIA) {
        inst->status = INST_COM_ENERGIA;
        arvore->sem_energia--;
    }
}

int instalacao_tem_chamado(const Instalacao *inst) {
    return (inst != NULL && inst->tem_chamado != 0);
}

int verificar_chamado_ativo_instalacao(const ArvoreInstalacoes *arvore, int uc) {
    const Instalacao *inst = buscar_instalacao(arvore, uc);
    return instalacao_tem_chamado(inst);
}

void marcar_instalacao_com_chamado(Instalacao *inst) {
    if (inst != NULL) {
        inst->tem_chamado = 1;
    }
}

void marcar_instalacao_sem_chamado(Instalacao *inst) {
    if (inst != NULL) {
        inst->tem_chamado = 0;
    }
}

void liberar_arvore_instalacoes(ArvoreInstalacoes *arvore) {
    if (arvore == NULL) {
        return;
    }
    avl_destruir(arvore->avl, free);
    arvore->avl = NULL;
    arvore->sem_energia = 0;
}
