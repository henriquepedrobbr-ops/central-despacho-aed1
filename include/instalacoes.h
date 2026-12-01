#ifndef INSTALACOES_H
#define INSTALACOES_H

#include "estruturas.h"

typedef struct no_avl {
    Instalacao *dados;       // Ponteiro para a entidade alocada uma única vez
    struct no_avl *esq;
    struct no_avl *dir;
    int altura;
} NoAVL;

// *sucesso: 1 = inserida, 0 = UC duplicada, -1 = erro de memória
NoAVL* inserir_instalacao(NoAVL *raiz, Instalacao *nova_inst, int *sucesso);
Instalacao* buscar_instalacao(NoAVL *raiz, int uc);
int atualizar_instalacao(NoAVL *raiz, int uc, const char *novo_titular, TipoInstalacao novo_tipo);
// *sucesso: 1 = removida, 0 = UC não encontrada,
//          -1 = bloqueada (instalação sem energia, ou seja, com chamado aberto/em atendimento)
NoAVL* remover_instalacao(NoAVL *raiz, int uc, int *sucesso);

void listar_instalacoes_sem_energia(NoAVL *raiz);
int contar_instalacoes_sem_energia(NoAVL *raiz);
void listar_instalacoes_por_tipo(NoAVL *raiz, TipoInstalacao tipo);

void liberar_arvore_instalacoes(NoAVL *raiz);

#endif
