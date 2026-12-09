#ifndef FILA_H
#define FILA_H

#include <stddef.h>

typedef struct fila Fila;

typedef int (*FilaComparar)(const void *a, const void *b);
typedef void (*FilaImprimir)(const void *dado);
typedef void (*FilaLiberar)(void *dado);
typedef int (*FilaVisitar)(void *dado, void *contexto);

Fila *fila_criar(void);
void fila_limpar(Fila *f, FilaLiberar liberar);
void fila_destruir(Fila *f, FilaLiberar liberar);

int fila_enfileirar(Fila *f, void *dado);
void *fila_desenfileirar(Fila *f);
void *fila_frente(const Fila *f);

void *fila_buscar(const Fila *f, const void *chave, FilaComparar cmp);
void *fila_remover(Fila *f, const void *chave, FilaComparar cmp);

int fila_vazia(const Fila *f);
size_t fila_tamanho(const Fila *f);

void fila_imprimir(const Fila *f, FilaImprimir imprimir);
int fila_percorrer(const Fila *f, FilaVisitar visitar, void *contexto);

#endif
