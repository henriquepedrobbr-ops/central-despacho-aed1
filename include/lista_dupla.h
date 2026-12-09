#ifndef LISTA_DUPLA_H
#define LISTA_DUPLA_H

#include <stddef.h>

typedef struct lista_dupla ListaDupla;
typedef struct lista_dupla_iter ListaDuplaIter;

typedef int (*ListaDuplaComparar)(const void *a, const void *b);
typedef void (*ListaDuplaImprimir)(const void *dado);
typedef void (*ListaDuplaLiberar)(void *dado);
typedef int (*ListaDuplaVisitar)(void *dado, void *contexto);

ListaDupla *lista_dupla_criar(void);
void lista_dupla_limpar(ListaDupla *l, ListaDuplaLiberar liberar);
void lista_dupla_destruir(ListaDupla *l, ListaDuplaLiberar liberar);

int lista_dupla_inserir_inicio(ListaDupla *l, void *dado);
int lista_dupla_inserir_fim(ListaDupla *l, void *dado);
int lista_dupla_inserir_ordenado(ListaDupla *l, void *dado, ListaDuplaComparar cmp);

void *lista_dupla_remover_inicio(ListaDupla *l);
void *lista_dupla_remover_fim(ListaDupla *l);
void *lista_dupla_remover(ListaDupla *l, const void *chave, ListaDuplaComparar cmp);
void *lista_dupla_buscar(const ListaDupla *l, const void *chave, ListaDuplaComparar cmp);

void *lista_dupla_obter_inicio(const ListaDupla *l);
void *lista_dupla_obter_fim(const ListaDupla *l);
void *lista_dupla_obter_posicao(const ListaDupla *l, size_t pos);
int lista_dupla_vazia(const ListaDupla *l);
size_t lista_dupla_tamanho(const ListaDupla *l);

void lista_dupla_imprimir(const ListaDupla *l, ListaDuplaImprimir imprimir);
void lista_dupla_imprimir_reverso(const ListaDupla *l, ListaDuplaImprimir imprimir);
int lista_dupla_percorrer(const ListaDupla *l, ListaDuplaVisitar visitar, void *contexto);
int lista_dupla_percorrer_reverso(const ListaDupla *l, ListaDuplaVisitar visitar, void *contexto);

// Iterador bidirecional encapsulado para navegacao sem expor os nos.
ListaDuplaIter *lista_dupla_iter_criar_inicio(const ListaDupla *l);
ListaDuplaIter *lista_dupla_iter_criar_fim(const ListaDupla *l);
ListaDuplaIter *lista_dupla_iter_clonar(const ListaDuplaIter *it);
void lista_dupla_iter_destruir(ListaDuplaIter *it);
int lista_dupla_iter_valido(const ListaDuplaIter *it);
void *lista_dupla_iter_dado(const ListaDuplaIter *it);
int lista_dupla_iter_avancar(ListaDuplaIter *it);
int lista_dupla_iter_recuar(ListaDuplaIter *it);

#endif
