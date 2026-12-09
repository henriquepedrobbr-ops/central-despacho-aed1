#ifndef AVL_H
#define AVL_H

#include <stddef.h>

typedef struct avl AVL;

// Retorna < 0 se a < b, 0 se a == b, > 0 se a > b.
typedef int (*AVLComparar)(const void *a, const void *b);
typedef void (*AVLImprimir)(const void *dado);
typedef void (*AVLLiberar)(void *dado);
typedef int (*AVLVisitar)(void *dado, void *contexto);

AVL *avl_criar(AVLComparar cmp);
void avl_limpar(AVL *arvore, AVLLiberar liberar);
void avl_destruir(AVL *arvore, AVLLiberar liberar);

// Retorno: 1 = inseriu, 0 = chave repetida, -1 = erro
int avl_inserir(AVL *arvore, void *dado);
void *avl_buscar(const AVL *arvore, const void *chave);
void *avl_remover(AVL *arvore, const void *chave);

int avl_vazia(const AVL *arvore);
size_t avl_tamanho(const AVL *arvore);
int avl_altura(const AVL *arvore);

void avl_imprimir_em_ordem(const AVL *arvore, AVLImprimir imprimir);
int avl_percorrer_em_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto);
int avl_percorrer_pre_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto);
int avl_percorrer_pos_ordem(const AVL *arvore, AVLVisitar visitar, void *contexto);

#endif
