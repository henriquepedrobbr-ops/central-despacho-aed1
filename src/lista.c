#include <stdlib.h>
#include "lista.h"

typedef struct no_lista {
    void *dado;
    struct no_lista *prox;
} NoLista;

struct lista {
    NoLista *inicio;
    NoLista *fim;
    size_t tamanho;
};

static NoLista *criar_no(void *dado) {
    NoLista *novo = (NoLista *) malloc(sizeof(NoLista));
    if (novo == NULL) {
        return NULL;
    }
    novo->dado = dado;
    novo->prox = NULL;
    return novo;
}

Lista *lista_criar(void) {
    Lista *l = (Lista *) malloc(sizeof(Lista));
    if (l == NULL) {
        return NULL;
    }
    l->inicio = NULL;
    l->fim = NULL;
    l->tamanho = 0;
    return l;
}

void lista_limpar(Lista *l, ListaLiberar liberar) {
    if (l == NULL) {
        return;
    }

    NoLista *atual = l->inicio;
    while (atual != NULL) {
        NoLista *prox = atual->prox;
        if (liberar != NULL) {
            liberar(atual->dado);
        }
        free(atual);
        atual = prox;
    }

    l->inicio = NULL;
    l->fim = NULL;
    l->tamanho = 0;
}

void lista_destruir(Lista *l, ListaLiberar liberar) {
    if (l == NULL) {
        return;
    }
    lista_limpar(l, liberar);
    free(l);
}

int lista_inserir_inicio(Lista *l, void *dado) {
    if (l == NULL || dado == NULL) {
        return 0;
    }

    NoLista *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    novo->prox = l->inicio;
    l->inicio = novo;
    if (l->fim == NULL) {
        l->fim = novo;
    }
    l->tamanho++;
    return 1;
}

int lista_inserir_fim(Lista *l, void *dado) {
    if (l == NULL || dado == NULL) {
        return 0;
    }

    NoLista *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    if (l->fim == NULL) {
        l->inicio = novo;
    } else {
        l->fim->prox = novo;
    }
    l->fim = novo;
    l->tamanho++;
    return 1;
}

int lista_inserir_ordenado(Lista *l, void *dado, ListaComparar cmp) {
    if (l == NULL || dado == NULL || cmp == NULL) {
        return 0;
    }

    NoLista *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    NoLista *anterior = NULL;
    NoLista *atual = l->inicio;

    while (atual != NULL && cmp(atual->dado, dado) <= 0) {
        anterior = atual;
        atual = atual->prox;
    }

    novo->prox = atual;
    if (anterior == NULL) {
        l->inicio = novo;
    } else {
        anterior->prox = novo;
    }
    if (atual == NULL) {
        l->fim = novo;
    }

    l->tamanho++;
    return 1;
}

void *lista_remover_inicio(Lista *l) {
    if (l == NULL || l->inicio == NULL) {
        return NULL;
    }

    NoLista *removido = l->inicio;
    void *dado = removido->dado;

    l->inicio = removido->prox;
    if (l->inicio == NULL) {
        l->fim = NULL;
    }
    l->tamanho--;

    free(removido);
    return dado;
}

void *lista_remover_fim(Lista *l) {
    if (l == NULL || l->inicio == NULL) {
        return NULL;
    }

    if (l->inicio == l->fim) {
        return lista_remover_inicio(l);
    }

    NoLista *anterior = l->inicio;
    while (anterior->prox != l->fim) {
        anterior = anterior->prox;
    }

    NoLista *removido = l->fim;
    void *dado = removido->dado;

    anterior->prox = NULL;
    l->fim = anterior;
    l->tamanho--;

    free(removido);
    return dado;
}

void *lista_remover(Lista *l, const void *chave, ListaComparar cmp) {
    if (l == NULL || cmp == NULL) {
        return NULL;
    }

    NoLista *anterior = NULL;
    NoLista *atual = l->inicio;

    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            void *dado = atual->dado;

            if (anterior == NULL) {
                l->inicio = atual->prox;
            } else {
                anterior->prox = atual->prox;
            }
            if (atual == l->fim) {
                l->fim = anterior;
            }

            l->tamanho--;
            free(atual);
            return dado;
        }
        anterior = atual;
        atual = atual->prox;
    }

    return NULL;
}

void *lista_buscar(const Lista *l, const void *chave, ListaComparar cmp) {
    if (l == NULL || cmp == NULL) {
        return NULL;
    }

    NoLista *atual = l->inicio;
    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            return atual->dado;
        }
        atual = atual->prox;
    }
    return NULL;
}

void *lista_obter_inicio(const Lista *l) {
    if (l == NULL || l->inicio == NULL) {
        return NULL;
    }
    return l->inicio->dado;
}

void *lista_obter_fim(const Lista *l) {
    if (l == NULL || l->fim == NULL) {
        return NULL;
    }
    return l->fim->dado;
}

int lista_vazia(const Lista *l) {
    return (l == NULL || l->inicio == NULL);
}

size_t lista_tamanho(const Lista *l) {
    return (l != NULL) ? l->tamanho : 0;
}

void lista_imprimir(const Lista *l, ListaImprimir imprimir) {
    if (l == NULL || imprimir == NULL) {
        return;
    }

    NoLista *atual = l->inicio;
    while (atual != NULL) {
        imprimir(atual->dado);
        atual = atual->prox;
    }
}

int lista_percorrer(const Lista *l, ListaVisitar visitar, void *contexto) {
    if (l == NULL || visitar == NULL) {
        return 0;
    }

    NoLista *atual = l->inicio;
    while (atual != NULL) {
        if (!visitar(atual->dado, contexto)) {
            return 0;
        }
        atual = atual->prox;
    }
    return 1;
}
