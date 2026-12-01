#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instalacoes.h"
#include "nomes.h"

static int max_int(int a, int b) {
    return (a > b) ? a : b;
}

static int altura_no(NoAVL *no) {
    return (no == NULL) ? 0 : no->altura;
}

static int fator_balanceamento(NoAVL *no) {
    return (no == NULL) ? 0 : altura_no(no->esq) - altura_no(no->dir);
}

static NoAVL* criar_no_avl(Instalacao *inst) {
    NoAVL *novo = (NoAVL*) malloc(sizeof(NoAVL));
    if (novo != NULL) {
        novo->dados = inst;
        novo->esq = NULL;
        novo->dir = NULL;
        novo->altura = 1;
    }
    return novo;
}

static NoAVL* rotacao_direita(NoAVL *y) {
    NoAVL *x = y->esq;
    NoAVL *T2 = x->dir;

    x->dir = y;
    y->esq = T2;

    y->altura = max_int(altura_no(y->esq), altura_no(y->dir)) + 1;
    x->altura = max_int(altura_no(x->esq), altura_no(x->dir)) + 1;

    return x;
}

static NoAVL* rotacao_esquerda(NoAVL *x) {
    NoAVL *y = x->dir;
    NoAVL *T2 = y->esq;

    y->esq = x;
    x->dir = T2;

    x->altura = max_int(altura_no(x->esq), altura_no(x->dir)) + 1;
    y->altura = max_int(altura_no(y->esq), altura_no(y->dir)) + 1;

    return y;
}

static NoAVL* menor_valor_no(NoAVL *no) {
    NoAVL *atual = no;
    while (atual->esq != NULL) {
        atual = atual->esq;
    }
    return atual;
}

NoAVL* inserir_instalacao(NoAVL *raiz, Instalacao *nova_inst, int *sucesso) {
    if (raiz == NULL) {
        NoAVL *novo = criar_no_avl(nova_inst);
        *sucesso = (novo != NULL) ? 1 : -1;
        return novo;
    }

    if (nova_inst->uc < raiz->dados->uc) {
        raiz->esq = inserir_instalacao(raiz->esq, nova_inst, sucesso);
    } else if (nova_inst->uc > raiz->dados->uc) {
        raiz->dir = inserir_instalacao(raiz->dir, nova_inst, sucesso);
    } else {
        *sucesso = 0; // Bloqueia UC duplicada
        return raiz;
    }

    raiz->altura = 1 + max_int(altura_no(raiz->esq), altura_no(raiz->dir));
    int fb = fator_balanceamento(raiz);

    if (fb > 1 && nova_inst->uc < raiz->esq->dados->uc)
        return rotacao_direita(raiz);

    if (fb < -1 && nova_inst->uc > raiz->dir->dados->uc)
        return rotacao_esquerda(raiz);

    if (fb > 1 && nova_inst->uc > raiz->esq->dados->uc) {
        raiz->esq = rotacao_esquerda(raiz->esq);
        return rotacao_direita(raiz);
    }

    if (fb < -1 && nova_inst->uc < raiz->dir->dados->uc) {
        raiz->dir = rotacao_direita(raiz->dir);
        return rotacao_esquerda(raiz);
    }

    return raiz;
}

Instalacao* buscar_instalacao(NoAVL *raiz, int uc) {
    if (raiz == NULL) return NULL;

    if (uc == raiz->dados->uc) {
        return raiz->dados;
    } else if (uc < raiz->dados->uc) {
        return buscar_instalacao(raiz->esq, uc);
    } else {
        return buscar_instalacao(raiz->dir, uc);
    }
}

int atualizar_instalacao(NoAVL *raiz, int uc, const char *novo_titular, TipoInstalacao novo_tipo) {
    if (novo_titular == NULL) return 0;
    Instalacao *inst = buscar_instalacao(raiz, uc);
    if (inst == NULL) return 0;

    strncpy(inst->nome_titular, novo_titular, sizeof(inst->nome_titular) - 1);
    inst->nome_titular[sizeof(inst->nome_titular) - 1] = '\0';
    inst->tipo = novo_tipo;
    return 1;
}

NoAVL* remover_instalacao(NoAVL *raiz, int uc, int *sucesso) {
    if (raiz == NULL) {
        *sucesso = 0;
        return raiz;
    }

    if (uc < raiz->dados->uc) {
        raiz->esq = remover_instalacao(raiz->esq, uc, sucesso);
    } else if (uc > raiz->dados->uc) {
        raiz->dir = remover_instalacao(raiz->dir, uc, sucesso);
    } else {
        // Instalação sem energia tem chamado aberto ou em atendimento: não pode ser removida
        if (raiz->dados->status == INST_SEM_ENERGIA) {
            *sucesso = -1;
            return raiz;
        }
        *sucesso = 1;

        if ((raiz->esq == NULL) || (raiz->dir == NULL)) {
            NoAVL *temp = raiz->esq ? raiz->esq : raiz->dir;
            free(raiz->dados);
            free(raiz);
            return temp;
        } else {
            NoAVL *temp = menor_valor_no(raiz->dir);

            // Troca apenas os ponteiros (nunca copia a struct inteira)
            Instalacao *aux = raiz->dados;
            raiz->dados = temp->dados;
            temp->dados = aux;

            raiz->dir = remover_instalacao(raiz->dir, temp->dados->uc, sucesso);
        }
    }

    if (raiz == NULL) return raiz;

    raiz->altura = 1 + max_int(altura_no(raiz->esq), altura_no(raiz->dir));
    int fb = fator_balanceamento(raiz);

    if (fb > 1 && fator_balanceamento(raiz->esq) >= 0)
        return rotacao_direita(raiz);

    if (fb > 1 && fator_balanceamento(raiz->esq) < 0) {
        raiz->esq = rotacao_esquerda(raiz->esq);
        return rotacao_direita(raiz);
    }

    if (fb < -1 && fator_balanceamento(raiz->dir) <= 0)
        return rotacao_esquerda(raiz);

    if (fb < -1 && fator_balanceamento(raiz->dir) > 0) {
        raiz->dir = rotacao_direita(raiz->dir);
        return rotacao_esquerda(raiz);
    }

    return raiz;
}

static void listar_sem_energia_rec(NoAVL *raiz, int *encontrados) {
    if (raiz == NULL) return;

    listar_sem_energia_rec(raiz->esq, encontrados);
    if (raiz->dados->status == INST_SEM_ENERGIA) {
        (*encontrados)++;
        printf("UC: %d | Titular: %s | Tipo: %s\n",
               raiz->dados->uc, raiz->dados->nome_titular,
               nome_tipo_instalacao(raiz->dados->tipo));
    }
    listar_sem_energia_rec(raiz->dir, encontrados);
}

void listar_instalacoes_sem_energia(NoAVL *raiz) {
    int encontrados = 0;
    listar_sem_energia_rec(raiz, &encontrados);
    if (encontrados == 0) {
        printf("Nenhuma instalacao sem energia no momento.\n");
    }
}

int contar_instalacoes_sem_energia(NoAVL *raiz) {
    if (raiz == NULL) return 0;

    int atual = (raiz->dados->status == INST_SEM_ENERGIA) ? 1 : 0;
    return atual + contar_instalacoes_sem_energia(raiz->esq) + contar_instalacoes_sem_energia(raiz->dir);
}

static void listar_por_tipo_rec(NoAVL *raiz, TipoInstalacao tipo, int *encontrados) {
    if (raiz == NULL) return;

    listar_por_tipo_rec(raiz->esq, tipo, encontrados);
    if (raiz->dados->tipo == tipo) {
        (*encontrados)++;
        printf("UC: %d | Titular: %s | Status: %s\n",
               raiz->dados->uc,
               raiz->dados->nome_titular,
               raiz->dados->status == INST_COM_ENERGIA ? "Com energia" : "Sem energia");
    }
    listar_por_tipo_rec(raiz->dir, tipo, encontrados);
}

void listar_instalacoes_por_tipo(NoAVL *raiz, TipoInstalacao tipo) {
    int encontrados = 0;
    listar_por_tipo_rec(raiz, tipo, &encontrados);
    if (encontrados == 0) {
        printf("Nenhuma instalacao encontrada para o tipo %s.\n", nome_tipo_instalacao(tipo));
    }
}

void liberar_arvore_instalacoes(NoAVL *raiz) {
    if (raiz == NULL) return;

    liberar_arvore_instalacoes(raiz->esq);
    liberar_arvore_instalacoes(raiz->dir);

    free(raiz->dados);
    free(raiz);
}
