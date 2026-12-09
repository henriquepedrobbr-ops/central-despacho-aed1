#ifndef LISTA_H
#define LISTA_H

#include <stddef.h>

/**
 * TAD Lista Simplesmente Encadeada generica com nos encapsulados.
 * Os dados armazenados sao ponteiros genericos (void *).
 */
typedef struct lista Lista;

/
typedef int (*ListaComparar)(const void *a, const void *b);

typedef void (*ListaImprimir)(const void *dado);

typedef void (*ListaLiberar)(void *dado);

typedef int (*ListaVisitar)(void *dado, void *contexto);

Lista *lista_criar(void);


void lista_limpar(Lista *l, ListaLiberar liberar);

void lista_destruir(Lista *l, ListaLiberar liberar);

int lista_inserir_inicio(Lista *l, void *dado);

int lista_inserir_fim(Lista *l, void *dado);

int lista_inserir_ordenado(Lista *l, void *dado, ListaComparar cmp);

void *lista_remover_inicio(Lista *l);

void *lista_remover_fim(Lista *l);

void *lista_remover(Lista *l, const void *chave, ListaComparar cmp);


void *lista_buscar(const Lista *l, const void *chave, ListaComparar cmp);

void *lista_obter_inicio(const Lista *l);

void *lista_obter_fim(const Lista *l);

int lista_vazia(const Lista *l);*/
size_t lista_tamanho(const Lista *l);

void lista_imprimir(const Lista *l, ListaImprimir imprimir);

int lista_percorrer(const Lista *l, ListaVisitar visitar, void *contexto);

#endif
