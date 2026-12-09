#include <stdlib.h>
#include "fila.h"

typedef struct no_fila {
    void *dado;
    struct no_fila *prox;
} NoFila;

struct fila {
    NoFila *inicio;
    NoFila *fim;
    size_t tamanho;
};

Fila *fila_criar(void) {
    Fila *f = (Fila *) malloc(sizeof(Fila));
    if (f == NULL) {
        return NULL;
    }
    f->inicio = NULL;
    f->fim = NULL;
    f->tamanho = 0;
    return f;
}

void fila_limpar(Fila *f, FilaLiberar liberar) {
    if (f == NULL) {
        return;
    }

    NoFila *atual = f->inicio;
    while (atual != NULL) {
        NoFila *prox = atual->prox;
        if (liberar != NULL) {
            liberar(atual->dado);
        }
        free(atual);
        atual = prox;
    }

    f->inicio = NULL;
    f->fim = NULL;
    f->tamanho = 0;
}

void fila_destruir(Fila *f, FilaLiberar liberar) {
    if (f == NULL) {
        return;
    }
    fila_limpar(f, liberar);
    free(f);
}

int fila_enfileirar(Fila *f, void *dado) {
    if (f == NULL || dado == NULL) {
        return 0;
    }

    NoFila *novo = (NoFila *) malloc(sizeof(NoFila));
    if (novo == NULL) {
        return 0;
    }

    novo->dado = dado;
    novo->prox = NULL;

    if (f->fim == NULL) {
        f->inicio = novo;
    } else {
        f->fim->prox = novo;
    }
    f->fim = novo;
    f->tamanho++;
    return 1;
}

void *fila_desenfileirar(Fila *f) {
    if (f == NULL || f->inicio == NULL) {
        return NULL;
    }

    NoFila *removido = f->inicio;
    void *dado = removido->dado;

    f->inicio = removido->prox;
    if (f->inicio == NULL) {
        f->fim = NULL;
    }
    f->tamanho--;

    free(removido);
    return dado;
}

void *fila_frente(const Fila *f) {
    if (f == NULL || f->inicio == NULL) {
        return NULL;
    }
    return f->inicio->dado;
}

void *fila_buscar(const Fila *f, const void *chave, FilaComparar cmp) {
    if (f == NULL || cmp == NULL) {
        return NULL;
    }

    NoFila *atual = f->inicio;
    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            return atual->dado;
        }
        atual = atual->prox;
    }
    return NULL;
}

void *fila_remover(Fila *f, const void *chave, FilaComparar cmp) {
    if (f == NULL || cmp == NULL) {
        return NULL;
    }

    NoFila *anterior = NULL;
    NoFila *atual = f->inicio;

    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            void *dado = atual->dado;

            if (anterior == NULL) {
                f->inicio = atual->prox;
            } else {
                anterior->prox = atual->prox;
            }
            if (atual == f->fim) {
                f->fim = anterior;
            }

            f->tamanho--;
            free(atual);
            return dado;
        }
        anterior = atual;
        atual = atual->prox;
    }

    return NULL;
}

int fila_vazia(const Fila *f) {
    return (f == NULL || f->inicio == NULL);
}

size_t fila_tamanho(const Fila *f) {
    return (f != NULL) ? f->tamanho : 0;
}

void fila_imprimir(const Fila *f, FilaImprimir imprimir) {
    if (f == NULL || imprimir == NULL) {
        return;
    }

    NoFila *atual = f->inicio;
    while (atual != NULL) {
        imprimir(atual->dado);
        atual = atual->prox;
    }
}

int fila_percorrer(const Fila *f, FilaVisitar visitar, void *contexto) {
    if (f == NULL || visitar == NULL) {
        return 0;
    }

    NoFila *atual = f->inicio;
    while (atual != NULL) {
        if (!visitar(atual->dado, contexto)) {
            return 0;
        }
        atual = atual->prox;
    }
    return 1;
}
