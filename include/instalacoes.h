#ifndef INSTALACOES_H
#define INSTALACOES_H

#include "estruturas.h"

typedef struct no_avl {
    Instalacao *dados;
    struct no_avl *esq;
    struct no_avl *dir;
    int altura;
} NoAVL;

// Cabecalho da AVL: mantem a raiz e o contador de UCs sem energia em O(1).
typedef struct {
    NoAVL *raiz;
    int sem_energia;
} ArvoreInstalacoes;

void inicializar_arvore_instalacoes(ArvoreInstalacoes *arvore);

// Retorno: 1 = inseriu, 0 = UC repetida, -1 = erro de alocacao
int inserir_instalacao(ArvoreInstalacoes *arvore, Instalacao *nova_inst);
Instalacao* buscar_instalacao(ArvoreInstalacoes *arvore, int uc);
int atualizar_instalacao(ArvoreInstalacoes *arvore, int uc, const char *novo_titular, TipoInstalacao novo_tipo);

// Retorno: 1 = removeu, 0 = nao encontrou, -1 = tem chamado aberto/em atendimento
int remover_instalacao(ArvoreInstalacoes *arvore, int uc);

void listar_instalacoes_sem_energia(ArvoreInstalacoes *arvore);
int contar_instalacoes_sem_energia(ArvoreInstalacoes *arvore);
void listar_instalacoes_por_tipo(ArvoreInstalacoes *arvore, TipoInstalacao tipo);

// Mantem o contador sincronizado quando o status da instalacao muda.
void marcar_instalacao_sem_energia(ArvoreInstalacoes *arvore, Instalacao *inst);
void marcar_instalacao_com_energia(ArvoreInstalacoes *arvore, Instalacao *inst);

void liberar_arvore_instalacoes(ArvoreInstalacoes *arvore);

#endif
