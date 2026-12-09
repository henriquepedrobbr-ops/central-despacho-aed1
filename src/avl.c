#include <stdlib.h>
#include "avl.h"

typedef struct no_avl {
    void *dado;
    struct no_avl *esq;
    struct no_avl *dir;
    int altura;
} NoAVL;

struct avl {
    NoAVL *raiz;
    size_t tamanho;
    AVLComparar comparar;
};

static int maior_int(int a, int b) {
    return (a > b) ? a : b;
}

static int altura_no(const NoAVL *no) {
    return (no != NULL) ? no->altura : 0;
}

static void atualizar_altura(NoAVL *no) {
    no->altura = 1 + maior_int(altura_no(no->esq), altura_no(no->dir));
}

static int fator_balanceamento(const NoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return altura_no(no->esq) - altura_no(no->dir);
}

static NoAVL *criar_no(void *dado) {
    NoAVL *novo = (NoAVL *) malloc(sizeof(NoAVL));
    if (novo == NULL) {
        return NULL;
    }
    novo->dado = dado;
    novo->esq = NULL;
    novo->dir = NULL;
    novo->altura = 1;
    return novo;
}

static NoAVL *rotacao_direita(NoAVL *y) {
    NoAVL *x = y->esq;
    NoAVL *aux = x->dir;

    x->dir = y;
    y->esq = aux;

    atualizar_altura(y);
    atualizar_altura(x);
    return x;
}

static NoAVL *rotacao_esquerda(NoAVL *x) {
    NoAVL *y = x->dir;
    NoAVL *aux = y->esq;

    y->esq = x;
    x->dir = aux;

    atualizar_altura(x);
    atualizar_altura(y);
    return y;
}

static NoAVL *balancear_no(NoAVL *no) {
    if (no == NULL) {
        return NULL;
    }

    atualizar_altura(no);
    int fb = fator_balanceamento(no);

    if (fb > 1) {
        if (fator_balanceamento(no->esq) < 0) {
            no->esq = rotacao_esquerda(no->esq);
        }
        return rotacao_direita(no);
    }

    if (fb < -1) {
        if (fator_balanceamento(no->dir) > 0) {
            no->dir = rotacao_direita(no->dir);
        }
        return rotacao_esquerda(no);
    }

    return no;
}

static NoAVL *menor_no(NoAVL *no) {
    while (no->esq != NULL) {
        no = no->esq;
    }
    return no;
}

static NoAVL *inserir_rec(NoAVL *raiz, void *dado, AVLComparar cmp, int *resultado) {
    if (raiz == NULL) {
        NoAVL *novo = criar_no(dado);
        *resultado = (novo != NULL) ? 1 : -1;
        return novo;
    }

    int diff = cmp(dado, raiz->dado);
    if (diff < 0) {
        raiz->esq = inserir_rec(raiz->esq, dado, cmp, resultado);
    } else if (diff > 0) {
        raiz->dir = inserir_rec(raiz->dir, dado, cmp, resultado);
    } else {
        *resultado = 0;
        return raiz;
    }

    return (*resultado == 1) ? balancear_no(raiz) : raiz;
}

static void *buscar_rec(const NoAVL *raiz, const void *chave, AVLComparar cmp) {
    if (raiz == NULL) {
        return NULL;
    }

    int diff = cmp(chave, raiz->dado);
    if (diff == 0) {
        return raiz->dado;
    }
    if (diff < 0) {
        return buscar_rec(raiz->esq, chave, cmp);
    }
    return buscar_rec(raiz->dir, chave, cmp);
}

static NoAVL *remover_minimo(NoAVL *raiz, void **removido) {
    if (raiz->esq == NULL) {
        NoAVL *dir = raiz->dir;
        *removido = raiz->dado;
        free(raiz);
        return dir;
    }

    raiz->esq = remover_minimo(raiz->esq, removido);
    return balancear_no(raiz);
}

static NoAVL *remover_rec(NoAVL *raiz, const void *chave, AVLComparar cmp, void **removido) {
    if (raiz == NULL) {
        return NULL;
    }

    int diff = cmp(chave, raiz->dado);
    if (diff < 0) {
        raiz->esq = remover_rec(raiz->esq, chave, cmp, removido);
    } else if (diff > 0) {
        raiz->dir = remover_rec(raiz->dir, chave, cmp, removido);
    } else {
        if (raiz->esq == NULL || raiz->dir == NULL) {
            NoAVL *filho = (raiz->esq != NULL) ? raiz->esq : raiz->dir;
            *removido = raiz->dado;
            free(raiz);
            return filho;
        }

        NoAVL *sucessor = menor_no(raiz->dir);
        void *aux = raiz->dado;
        raiz->dado = sucessor->dado;
        sucessor->dado = aux;

        raiz->dir = remover_minimo(raiz->dir, removido);
    }

    return balancear_no(raiz);
}

static void liberar_rec(NoAVL *raiz, AVLLiberar liberar) {
    if (raiz == NULL) {
        return;
    }
    liberar_rec(raiz->esq, liberar);
    liberar_rec(raiz->dir, liberar);
    if (liberar != NULL) {
        liberar(raiz->dado);
    }
    free(raiz);
}

static void imprimir_em_ordem_rec(const NoAVL *raiz, AVLImprimir imprimir) {
    if (raiz == NULL) {
        return;
    }
    imprimir_em_ordem_rec(raiz->esq, imprimir);
    imprimir(raiz->dado);
    imprimir_em_ordem_rec(raiz->dir, imprimir);
}

static int percorrer_em_ordem_rec(const NoAVL *raiz, AVLVisitar visitar, void *contexto) {
    if (raiz == NULL) {
        return 1;
    }
    if (!percorrer_em_ordem_rec(raiz->esq, visitar, contexto)) {
        return 0;
    }
    if (!visitar(raiz->dado, contexto)) {
        return 0;
    }
    return percorrer_em_ordem_rec(raiz->dir, visitar, contexto);
}

static int percorrer_pre_ordem_rec(const NoAVL *raiz, AVLVisitar visitar, void *contexto) {
    if (raiz == NULL) {
        return 1;
    }
    if (!visitar(raiz->dado, contexto)) {
        return 0;
    }
    if (!percorrer_pre_ordem_rec(raiz->esq, visitar, contexto)) {
        return 0;
    }
    return percorrer_pre_ordem_rec(raiz->dir, visitar, contexto);
}

static int percorrer_pos_ordem_rec(const NoAVL *raiz, AVLVisitar visitar, void *contexto) {
    if (raiz == NULL) {
        return 1;
    }
    if (!percorrer_pos_ordem_rec(raiz->esq, visitar, contexto)) {
        return 0;
    }
    if (!percorrer_pos_ordem_rec(raiz->dir, visitar, contexto)) {
        return 0;
    }
    return visitar(raiz->dado, contexto);
}

AVL *avl_criar(AVLComparar cmp) {
    if (cmp == NULL) {
        return NULL;
    }

    AVL *arvore = (AVL *) malloc(sizeof(AVL));
    if (arvore == NULL) {
        return NULL;
    }

    arvore->raiz = NULL;
    arvore->tamanho = 0;
    arvore->comparar = cmp;
    return arvore;
}

void avl_limpar(AVL *arvore, AVLLiberar liberar) {
    if (arvore == NULL) {
        return;
    }
    liberar_rec(arvore->raiz, liberar);
    arvore->raiz = NULL;
    arvore->tamanho = 0;
}

void avl_destruir(AVL *arvore, AVLLiberar liberar) {
    if (arvore == NULL) {
        return;
    }
    avl_limpar(arvore, liberar);
    free(arvore);
}

int avl_inserir(AVL *arvore, void *dado) {
    if (arvore == NULL || dado == NULL || arvore->comparar == NULL) {
        return -1;
    }

    int resultado = -1;
    arvore->raiz = inserir_rec(arvore->raiz, dado, arvore->comparar, &resultado);
    if (resultado == 1) {
        arvore->tamanho++;
    }
    return resultado;
}

void *avl_buscar(const AVL *arvore, const void *chave) {
    if (arvore == NULL || chave == NULL || arvore->comparar == NULL) {
        return NULL;
    }
    return buscar_rec(arvore->raiz, chave, arvore->comparar);
}

void *avl_remover(AVL *arvore, const void *chave) {
    if (arvore == NULL || chave == NULL || arvore->comparar == NULL) {
        return NULL;
    }

    void *removido = NULL;
    arvore->raiz = remover_rec(arvore->raiz, chave, arvore->comparar, &removido);
    if (removido != NULL) {
        arvore->tamanho--;
    }
    return removido;
}

int avl_vazia(const AVL *arvore) {
    return (arvore == NULL || arvore->raiz == NULL);
}

size_t avl_tamanho(const AVL *arvore) {
    return (arvore != NULL) ? arvore->tamanho : 0;
}

int avl_altura(const AVL *arvore) {
    return (arvore != NULL) ? altura_no(arvore->raiz) : 0;
}

void avl_imprimir_em_ordem(const AVL *arvore, AVLImprimir imprimir) {
    if (arvore == NULL || imprimir == NULL) {
        return;
    }
    imprimir_em_ordem_rec(arvore->raiz, imprimir);
}

int avl_percorrer_em_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto) {
    if (arvore == NULL || visitar == NULL) {
        return 0;
    }
    return percorrer_em_ordem_rec(arvore->raiz, visitar, contexto);
}

int avl_percorrer_pre_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto) {
    if (arvore == NULL || visitar == NULL) {
        return 0;
    }
    return percorrer_pre_ordem_rec(arvore->raiz, visitar, contexto);
}

int avl_percorrer_pos_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto) {
    if (arvore == NULL || visitar == NULL) {
        return 0;
    }
    return percorrer_pos_ordem_rec(arvore->raiz, visitar, contexto);
}
