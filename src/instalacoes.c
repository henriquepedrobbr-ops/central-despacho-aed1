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

static NoAVL* inserir_rec(NoAVL *raiz, Instalacao *nova_inst, int *sucesso) {
    if (raiz == NULL) {
        NoAVL *novo = criar_no(nova_inst);
        *sucesso = (novo != NULL) ? 1 : -1;
        return novo;
    }

    if (nova_inst->uc < raiz->dados->uc) {
        raiz->esq = inserir_rec(raiz->esq, nova_inst, sucesso);
    } else if (nova_inst->uc > raiz->dados->uc) {
        raiz->dir = inserir_rec(raiz->dir, nova_inst, sucesso);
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

static Instalacao* buscar_rec(NoAVL *raiz, int uc) {
    if (raiz == NULL) {
        return NULL;
    }
    if (uc == raiz->dados->uc) {
        return raiz->dados;
    }
    if (uc < raiz->dados->uc) {
        return buscar_rec(raiz->esq, uc);
    }
    return buscar_rec(raiz->dir, uc);
}

// Remove fisicamente o menor no da subarvore (usado apos a troca de ponteiros
// no caso de remocao de no com dois filhos).
static NoAVL* remover_minimo(NoAVL *raiz) {
    if (raiz->esq == NULL) {
        NoAVL *dir = raiz->dir;
        free(raiz->dados);
        free(raiz);
        return dir;
    }

    raiz->esq = remover_minimo(raiz->esq);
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

static NoAVL* remover_rec(NoAVL *raiz, int uc, int *sucesso) {
    if (raiz == NULL) {
        *sucesso = 0;
        return NULL;
    }

    if (uc < raiz->dados->uc) {
        raiz->esq = remover_rec(raiz->esq, uc, sucesso);
    } else if (uc > raiz->dados->uc) {
        raiz->dir = remover_rec(raiz->dir, uc, sucesso);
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
        // (menor no da subarvore direita) e remove fisicamente esse no.
        NoAVL *sucessor = menor_no(raiz->dir);
        Instalacao *aux = raiz->dados;
        raiz->dados = sucessor->dados;
        sucessor->dados = aux;

        raiz->dir = remover_minimo(raiz->dir);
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

void inicializar_arvore_instalacoes(ArvoreInstalacoes *arvore) {
    arvore->raiz = NULL;
    arvore->sem_energia = 0;
}

int inserir_instalacao(ArvoreInstalacoes *arvore, Instalacao *nova_inst) {
    int sucesso;
    arvore->raiz = inserir_rec(arvore->raiz, nova_inst, &sucesso);
    if (sucesso == 1 && nova_inst->status == INST_SEM_ENERGIA) {
        arvore->sem_energia++;
    }
    return sucesso;
}

Instalacao* buscar_instalacao(ArvoreInstalacoes *arvore, int uc) {
    return buscar_rec(arvore->raiz, uc);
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
    int sucesso;
    arvore->raiz = remover_rec(arvore->raiz, uc, &sucesso);
    return sucesso;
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

void listar_instalacoes_sem_energia(ArvoreInstalacoes *arvore) {
    int encontrados = 0;
    listar_sem_energia_rec(arvore->raiz, &encontrados);
    if (encontrados == 0) {
        printf("Nenhuma instalacao sem energia no momento.\n");
    }
}

int contar_instalacoes_sem_energia(ArvoreInstalacoes *arvore) {
    return arvore->sem_energia;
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

void listar_instalacoes_por_tipo(ArvoreInstalacoes *arvore, TipoInstalacao tipo) {
    int encontrados = 0;
    listar_por_tipo_rec(arvore->raiz, tipo, &encontrados);
    if (encontrados == 0) {
        printf("Nenhuma instalacao encontrada para o tipo %s.\n", nome_tipo_instalacao(tipo));
    }
}

void marcar_instalacao_sem_energia(ArvoreInstalacoes *arvore, Instalacao *inst) {
    if (inst != NULL && inst->status == INST_COM_ENERGIA) {
        inst->status = INST_SEM_ENERGIA;
        arvore->sem_energia++;
    }
}

void marcar_instalacao_com_energia(ArvoreInstalacoes *arvore, Instalacao *inst) {
    if (inst != NULL && inst->status == INST_SEM_ENERGIA) {
        inst->status = INST_COM_ENERGIA;
        arvore->sem_energia--;
    }
}

static void liberar_rec(NoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }

    liberar_rec(raiz->esq);
    liberar_rec(raiz->dir);
    free(raiz->dados);
    free(raiz);
}

void liberar_arvore_instalacoes(ArvoreInstalacoes *arvore) {
    liberar_rec(arvore->raiz);
    arvore->raiz = NULL;
    arvore->sem_energia = 0;
}
