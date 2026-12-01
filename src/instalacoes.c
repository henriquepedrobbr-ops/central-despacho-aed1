#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instalacoes.h"
#include "nomes.h"

static int maior(int a, int b) {
    return (a > b) ? a : b;
}

static int altura(NoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return no->altura;
}

static int fator_balanceamento(NoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return altura(no->esq) - altura(no->dir);
}

static NoAVL* criar_no(Instalacao *inst) {
    NoAVL *novo = (NoAVL*) malloc(sizeof(NoAVL));
    if (novo == NULL) {
        return NULL;
    }
    novo->dados = inst;
    novo->esq = NULL;
    novo->dir = NULL;
    novo->altura = 1;
    return novo;
}

static NoAVL* rotacao_direita(NoAVL *y) {
    NoAVL *x = y->esq;
    NoAVL *aux = x->dir;

    x->dir = y;
    y->esq = aux;

    y->altura = 1 + maior(altura(y->esq), altura(y->dir));
    x->altura = 1 + maior(altura(x->esq), altura(x->dir));

    return x;
}

static NoAVL* rotacao_esquerda(NoAVL *x) {
    NoAVL *y = x->dir;
    NoAVL *aux = y->esq;

    y->esq = x;
    x->dir = aux;

    x->altura = 1 + maior(altura(x->esq), altura(x->dir));
    y->altura = 1 + maior(altura(y->esq), altura(y->dir));

    return y;
}

// Menor UC da subarvore (usada na remocao de no com dois filhos).
static NoAVL* menor_no(NoAVL *no) {
    while (no->esq != NULL) {
        no = no->esq;
    }
    return no;
}

NoAVL* inserir_instalacao(NoAVL *raiz, Instalacao *nova_inst, int *sucesso) {
    if (raiz == NULL) {
        NoAVL *novo = criar_no(nova_inst);
        *sucesso = (novo != NULL) ? 1 : -1;
        return novo;
    }

    if (nova_inst->uc < raiz->dados->uc) {
        raiz->esq = inserir_instalacao(raiz->esq, nova_inst, sucesso);
    } else if (nova_inst->uc > raiz->dados->uc) {
        raiz->dir = inserir_instalacao(raiz->dir, nova_inst, sucesso);
    } else {
        *sucesso = 0;
        return raiz;
    }

    raiz->altura = 1 + maior(altura(raiz->esq), altura(raiz->dir));
    int fb = fator_balanceamento(raiz);

    if (fb > 1 && nova_inst->uc < raiz->esq->dados->uc) {
        return rotacao_direita(raiz);
    }
    if (fb < -1 && nova_inst->uc > raiz->dir->dados->uc) {
        return rotacao_esquerda(raiz);
    }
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
    if (raiz == NULL) {
        return NULL;
    }
    if (uc == raiz->dados->uc) {
        return raiz->dados;
    }
    if (uc < raiz->dados->uc) {
        return buscar_instalacao(raiz->esq, uc);
    }
    return buscar_instalacao(raiz->dir, uc);
}

int atualizar_instalacao(NoAVL *raiz, int uc, const char *novo_titular, TipoInstalacao novo_tipo) {
    if (novo_titular == NULL) {
        return 0;
    }

    Instalacao *inst = buscar_instalacao(raiz, uc);
    if (inst == NULL) {
        return 0;
    }

    strncpy(inst->nome_titular, novo_titular, sizeof(inst->nome_titular) - 1);
    inst->nome_titular[sizeof(inst->nome_titular) - 1] = '\0';
    inst->tipo = novo_tipo;
    return 1;
}

NoAVL* remover_instalacao(NoAVL *raiz, int uc, int *sucesso) {
    if (raiz == NULL) {
        *sucesso = 0;
        return NULL;
    }

    if (uc < raiz->dados->uc) {
        raiz->esq = remover_instalacao(raiz->esq, uc, sucesso);
    } else if (uc > raiz->dados->uc) {
        raiz->dir = remover_instalacao(raiz->dir, uc, sucesso);
    } else {
        // Nao deixa remover uma UC que ainda tem chamado aberto ou em atendimento.
        if (raiz->dados->status == INST_SEM_ENERGIA) {
            *sucesso = -1;
            return raiz;
        }
        *sucesso = 1;

        if (raiz->esq == NULL || raiz->dir == NULL) {
            NoAVL *filho = (raiz->esq != NULL) ? raiz->esq : raiz->dir;
            free(raiz->dados);
            free(raiz);
            return filho;
        }

        // Com dois filhos, troca os ponteiros dos dados com o sucessor
        // e remove o sucessor, sem copiar a struct Instalacao.
        NoAVL *sucessor = menor_no(raiz->dir);
        Instalacao *aux = raiz->dados;
        raiz->dados = sucessor->dados;
        sucessor->dados = aux;

        raiz->dir = remover_instalacao(raiz->dir, sucessor->dados->uc, sucesso);
    }

    raiz->altura = 1 + maior(altura(raiz->esq), altura(raiz->dir));
    int fb = fator_balanceamento(raiz);

    if (fb > 1 && fator_balanceamento(raiz->esq) >= 0) {
        return rotacao_direita(raiz);
    }
    if (fb > 1) {
        raiz->esq = rotacao_esquerda(raiz->esq);
        return rotacao_direita(raiz);
    }
    if (fb < -1 && fator_balanceamento(raiz->dir) <= 0) {
        return rotacao_esquerda(raiz);
    }
    if (fb < -1) {
        raiz->dir = rotacao_direita(raiz->dir);
        return rotacao_esquerda(raiz);
    }

    return raiz;
}

static void listar_sem_energia_rec(NoAVL *raiz, int *encontrados) {
    if (raiz == NULL) {
        return;
    }

    listar_sem_energia_rec(raiz->esq, encontrados);
    if (raiz->dados->status == INST_SEM_ENERGIA) {
        (*encontrados)++;
        printf("UC: %d | Titular: %s | Tipo: %s\n",
               raiz->dados->uc,
               raiz->dados->nome_titular,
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
    if (raiz == NULL) {
        return 0;
    }

    int total = (raiz->dados->status == INST_SEM_ENERGIA) ? 1 : 0;
    return total + contar_instalacoes_sem_energia(raiz->esq) +
           contar_instalacoes_sem_energia(raiz->dir);
}

static void listar_por_tipo_rec(NoAVL *raiz, TipoInstalacao tipo, int *encontrados) {
    if (raiz == NULL) {
        return;
    }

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
    if (raiz == NULL) {
        return;
    }

    liberar_arvore_instalacoes(raiz->esq);
    liberar_arvore_instalacoes(raiz->dir);
    free(raiz->dados);
    free(raiz);
}
