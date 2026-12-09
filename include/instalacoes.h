#ifndef INSTALACOES_H
#define INSTALACOES_H

#include <stddef.h>
#include "estruturas.h"
#include "avl.h"

// Cabecalho da AVL de instalacoes: mantem a AVL generica e o contador de UCs sem energia em O(1).
typedef struct {
    AVL *avl;
    int sem_energia;
} ArvoreInstalacoes;

void inicializar_arvore_instalacoes(ArvoreInstalacoes *arvore);

// Retorno: 1 = inseriu, 0 = UC repetida, -1 = erro de alocacao
int inserir_instalacao(ArvoreInstalacoes *arvore, Instalacao *nova_inst);
Instalacao* buscar_instalacao(const ArvoreInstalacoes *arvore, int uc);
int atualizar_instalacao(ArvoreInstalacoes *arvore, int uc, const char *novo_titular, TipoInstalacao novo_tipo);

// Retorno: 1 = removeu, 0 = nao encontrou, -1 = tem chamado aberto/em atendimento
int remover_instalacao(ArvoreInstalacoes *arvore, int uc);

void listar_instalacoes_sem_energia(const ArvoreInstalacoes *arvore);
int contar_instalacoes_sem_energia(const ArvoreInstalacoes *arvore);
void listar_instalacoes_por_tipo(const ArvoreInstalacoes *arvore, TipoInstalacao tipo);
size_t contar_total_instalacoes(const ArvoreInstalacoes *arvore);
int percorrer_instalacoes(const ArvoreInstalacoes *arvore, AVLVisitar visitar, void *contexto);

// Mantem o contador sincronizado quando o status da instalacao muda.
void marcar_instalacao_sem_energia(ArvoreInstalacoes *arvore, Instalacao *inst);
void marcar_instalacao_com_energia(ArvoreInstalacoes *arvore, Instalacao *inst);

// Acesso e modificacao da flag de chamado ativo na instalacao.
int instalacao_tem_chamado(const Instalacao *inst);
int verificar_chamado_ativo_instalacao(const ArvoreInstalacoes *arvore, int uc);
void marcar_instalacao_com_chamado(Instalacao *inst);
void marcar_instalacao_sem_chamado(Instalacao *inst);

void liberar_arvore_instalacoes(ArvoreInstalacoes *arvore);

#endif
