#include <stdlib.h>
#include "lista_dupla.h"

typedef struct no_duplo {
    void *dado;
    struct no_duplo *ant;
    struct no_duplo *prox;
} NoDuplo;

struct lista_dupla {
    NoDuplo *inicio;
    NoDuplo *fim;
    size_t tamanho;
};

struct lista_dupla_iter {
    const NoDuplo *atual;
};

static NoDuplo *criar_no(void *dado) {
    NoDuplo *novo = (NoDuplo *) malloc(sizeof(NoDuplo));
    if (novo == NULL) {
        return NULL;
    }
    novo->dado = dado;
    novo->ant = NULL;
    novo->prox = NULL;
    return novo;
}

static void *desligar_no(ListaDupla *l, NoDuplo *no) {
    void *dado = no->dado;

    if (no->ant != NULL) {
        no->ant->prox = no->prox;
    } else {
        l->inicio = no->prox;
    }

    if (no->prox != NULL) {
        no->prox->ant = no->ant;
    } else {
        l->fim = no->ant;
    }

    l->tamanho--;
    free(no);
    return dado;
}

ListaDupla *lista_dupla_criar(void) {
    ListaDupla *l = (ListaDupla *) malloc(sizeof(ListaDupla));
    if (l == NULL) {
        return NULL;
    }
    l->inicio = NULL;
    l->fim = NULL;
    l->tamanho = 0;
    return l;
}

void lista_dupla_limpar(ListaDupla *l, ListaDuplaLiberar liberar) {
    if (l == NULL) {
        return;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL) {
        NoDuplo *prox = atual->prox;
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

void lista_dupla_destruir(ListaDupla *l, ListaDuplaLiberar liberar) {
    if (l == NULL) {
        return;
    }
    lista_dupla_limpar(l, liberar);
    free(l);
}

int lista_dupla_inserir_inicio(ListaDupla *l, void *dado) {
    if (l == NULL || dado == NULL) {
        return 0;
    }

    NoDuplo *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    novo->prox = l->inicio;
    if (l->inicio != NULL) {
        l->inicio->ant = novo;
    } else {
        l->fim = novo;
    }
    l->inicio = novo;
    l->tamanho++;
    return 1;
}

int lista_dupla_inserir_fim(ListaDupla *l, void *dado) {
    if (l == NULL || dado == NULL) {
        return 0;
    }

    NoDuplo *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    novo->ant = l->fim;
    if (l->fim != NULL) {
        l->fim->prox = novo;
    } else {
        l->inicio = novo;
    }
    l->fim = novo;
    l->tamanho++;
    return 1;
}

int lista_dupla_inserir_ordenado(ListaDupla *l, void *dado, ListaDuplaComparar cmp) {
    if (l == NULL || dado == NULL || cmp == NULL) {
        return 0;
    }

    NoDuplo *novo = criar_no(dado);
    if (novo == NULL) {
        return 0;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL && cmp(atual->dado, dado) <= 0) {
        atual = atual->prox;
    }

    if (atual == NULL) {
        novo->ant = l->fim;
        if (l->fim != NULL) {
            l->fim->prox = novo;
        } else {
            l->inicio = novo;
        }
        l->fim = novo;
    } else {
        novo->prox = atual;
        novo->ant = atual->ant;
        if (atual->ant != NULL) {
            atual->ant->prox = novo;
        } else {
            l->inicio = novo;
        }
        atual->ant = novo;
    }

    l->tamanho++;
    return 1;
}

void *lista_dupla_remover_inicio(ListaDupla *l) {
    if (l == NULL || l->inicio == NULL) {
        return NULL;
    }
    return desligar_no(l, l->inicio);
}

void *lista_dupla_remover_fim(ListaDupla *l) {
    if (l == NULL || l->fim == NULL) {
        return NULL;
    }
    return desligar_no(l, l->fim);
}

void *lista_dupla_remover(ListaDupla *l, const void *chave, ListaDuplaComparar cmp) {
    if (l == NULL || cmp == NULL) {
        return NULL;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            return desligar_no(l, atual);
        }
        atual = atual->prox;
    }
    return NULL;
}

void *lista_dupla_buscar(const ListaDupla *l, const void *chave, ListaDuplaComparar cmp) {
    if (l == NULL || cmp == NULL) {
        return NULL;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL) {
        if (cmp(chave, atual->dado) == 0) {
            return atual->dado;
        }
        atual = atual->prox;
    }
    return NULL;
}

void *lista_dupla_obter_inicio(const ListaDupla *l) {
    if (l == NULL || l->inicio == NULL) {
        return NULL;
    }
    return l->inicio->dado;
}

void *lista_dupla_obter_fim(const ListaDupla *l) {
    if (l == NULL || l->fim == NULL) {
        return NULL;
    }
    return l->fim->dado;
}

void *lista_dupla_obter_posicao(const ListaDupla *l, size_t pos) {
    if (l == NULL || pos >= l->tamanho) {
        return NULL;
    }

    NoDuplo *atual;
    if (pos < l->tamanho / 2) {
        atual = l->inicio;
        for (size_t i = 0; i < pos; i++) {
            atual = atual->prox;
        }
    } else {
        atual = l->fim;
        for (size_t i = l->tamanho - 1; i > pos; i--) {
            atual = atual->ant;
        }
    }
    return atual->dado;
}

int lista_dupla_vazia(const ListaDupla *l) {
    return (l == NULL || l->inicio == NULL);
}

size_t lista_dupla_tamanho(const ListaDupla *l) {
    return (l != NULL) ? l->tamanho : 0;
}

void lista_dupla_imprimir(const ListaDupla *l, ListaDuplaImprimir imprimir) {
    if (l == NULL || imprimir == NULL) {
        return;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL) {
        imprimir(atual->dado);
        atual = atual->prox;
    }
}

void lista_dupla_imprimir_reverso(const ListaDupla *l, ListaDuplaImprimir imprimir) {
    if (l == NULL || imprimir == NULL) {
        return;
    }

    NoDuplo *atual = l->fim;
    while (atual != NULL) {
        imprimir(atual->dado);
        atual = atual->ant;
    }
}

int lista_dupla_percorrer(const ListaDupla *l, ListaDuplaVisitar visitar, void *contexto) {
    if (l == NULL || visitar == NULL) {
        return 0;
    }

    NoDuplo *atual = l->inicio;
    while (atual != NULL) {
        if (!visitar(atual->dado, contexto)) {
            return 0;
        }
        atual = atual->prox;
    }
    return 1;
}

int lista_dupla_percorrer_reverso(const ListaDupla *l, ListaDuplaVisitar visitar, void *contexto) {
    if (l == NULL || visitar == NULL) {
        return 0;
    }

    NoDuplo *atual = l->fim;
    while (atual != NULL) {
        if (!visitar(atual->dado, contexto)) {
            return 0;
        }
        atual = atual->ant;
    }
    return 1;
}

ListaDuplaIter *lista_dupla_iter_criar_inicio(const ListaDupla *l) {
    if (l == NULL) {
        return NULL;
    }
    ListaDuplaIter *it = (ListaDuplaIter *) malloc(sizeof(ListaDuplaIter));
    if (it == NULL) {
        return NULL;
    }
    it->atual = l->inicio;
    return it;
}

ListaDuplaIter *lista_dupla_iter_criar_fim(const ListaDupla *l) {
    if (l == NULL) {
        return NULL;
    }
    ListaDuplaIter *it = (ListaDuplaIter *) malloc(sizeof(ListaDuplaIter));
    if (it == NULL) {
        return NULL;
    }
    it->atual = l->fim;
    return it;
}

ListaDuplaIter *lista_dupla_iter_clonar(const ListaDuplaIter *it) {
    if (it == NULL) {
        return NULL;
    }
    ListaDuplaIter *copia = (ListaDuplaIter *) malloc(sizeof(ListaDuplaIter));
    if (copia == NULL) {
        return NULL;
    }
    copia->atual = it->atual;
    return copia;
}

void lista_dupla_iter_destruir(ListaDuplaIter *it) {
    free(it);
}

int lista_dupla_iter_valido(const ListaDuplaIter *it) {
    return (it != NULL && it->atual != NULL);
}

void *lista_dupla_iter_dado(const ListaDuplaIter *it) {
    if (it == NULL || it->atual == NULL) {
        return NULL;
    }
    return it->atual->dado;
}

int lista_dupla_iter_avancar(ListaDuplaIter *it) {
    if (it == NULL || it->atual == NULL) {
        return 0;
    }
    it->atual = it->atual->prox;
    return (it->atual != NULL);
}

int lista_dupla_iter_recuar(ListaDuplaIter *it) {
    if (it == NULL || it->atual == NULL) {
        return 0;
    }
    it->atual = it->atual->ant;
    return (it->atual != NULL);
}
