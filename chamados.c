#include <stdio.h>
#include <stdlib.h>
#include "chamados.h"

static UrgenciaChamado calcular_urgencia(TipoChamado tipo_chm, TipoInstalacao tipo_inst) {
    if (tipo_chm == CHM_FIO_CAIDO) {
        return URGENCIA_RISCO_VIDA;
    }
    if (tipo_inst == INST_SERVICO_ESSENCIAL) {
        return URGENCIA_SERVICO_ESSENCIAL;
    }
    return URGENCIA_DEMAIS_CASOS;
}

static void enfileirar(FilaChamados *fila, Chamado *chm) {
    NoFila *novo = (NoFila*) malloc(sizeof(NoFila));
    if (novo == NULL) return;

    novo->dados = chm;
    novo->prox = NULL;

    if (fila->fim == NULL) {
        fila->inicio = novo;
        fila->fim = novo;
    } else {
        fila->fim->prox = novo;
        fila->fim = novo;
    }
}

static const char* nome_tipo_chamado(TipoChamado tipo) {
    switch (tipo) {
        case CHM_FIO_CAIDO: return "Fio caido";
        case CHM_POSTE_DANIFICADO: return "Poste danificado";
        case CHM_TRANSFORMADOR_DEFEITO: return "Transformador com defeito";
        case CHM_FALTA_ENERGIA: return "Falta de energia";
        default: return "Desconhecido";
    }
}

void inicializar_central_chamados(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        central->filas[i].inicio = NULL;
        central->filas[i].fim = NULL;
    }
}

int existe_chamado_pendente(CentralChamados *central, int uc) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            if (atual->dados->uc_instalacao == uc) {
                return 1;
            }
            atual = atual->prox;
        }
    }
    return 0;
}

// Códigos de erro: 0 = sucesso, 1 = UC não encontrada, 2 = chamado duplicado/já sem energia, 3 = erro de memória
Chamado* abrir_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc, TipoChamado tipo, int *codigo_erro) {
    Instalacao *inst = buscar_instalacao(raiz_instalacoes, uc);
    if (inst == NULL) {
        *codigo_erro = 1;
        return NULL;
    }
    
    if (inst->status == INST_SEM_ENERGIA || existe_chamado_pendente(central, uc)) {
        *codigo_erro = 2;
        return NULL;
    }

    Chamado *novo = (Chamado*) malloc(sizeof(Chamado));
    if (novo == NULL) {
        *codigo_erro = 3;
        return NULL;
    }

    novo->uc_instalacao = uc;
    novo->tipo = tipo;
    novo->urgencia = calcular_urgencia(tipo, inst->tipo);
    novo->nome_equipe[0] = '\0'; // Fica vazio até o chamado ser despachado
    novo->status = STATUS_CHM_ABERTO;

    // Atualiza o status da instalação conforme regra do Módulo 1
    inst->status = INST_SEM_ENERGIA;

    // Insere na fila correspondente (índice 0, 1 ou 2)
    int indice_fila = novo->urgencia - 1;
    enfileirar(&central->filas[indice_fila], novo);

    *codigo_erro = 0;
    return novo;
}

Chamado* consultar_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        if (central->filas[i].inicio != NULL) {
            return central->filas[i].inicio->dados;
        }
    }
    return NULL;
}

Chamado* remover_proximo_chamado(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        FilaChamados *fila = &central->filas[i];
        if (fila->inicio != NULL) {
            NoFila *removido = fila->inicio;
            Chamado *chm = removido->dados;

            fila->inicio = removido->prox;
            if (fila->inicio == NULL) {
                fila->fim = NULL;
            }

            free(removido); // Libera apenas o nó da fila; a struct Chamado continua viva
            return chm;
        }
    }
    return NULL;
}

Chamado* cancelar_chamado(CentralChamados *central, NoAVL *raiz_instalacoes, int uc) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        FilaChamados *fila = &central->filas[i];
        NoFila *atual = fila->inicio;
        NoFila *anterior = NULL;

        while (atual != NULL) {
            if (atual->dados->uc_instalacao == uc) {
                Chamado *chm = atual->dados;

                if (anterior == NULL) {
                    fila->inicio = atual->prox;
                } else {
                    anterior->prox = atual->prox;
                }

                if (atual == fila->fim) {
                    fila->fim = anterior;
                }

                free(atual);

                // Atualiza status do chamado e devolve energia a instalação
                chm->status = STATUS_CHM_CANCELADO;
                Instalacao *inst = buscar_instalacao(raiz_instalacoes, uc);
                if (inst != NULL) {
                    inst->status = INST_COM_ENERGIA;
                }

                return chm; // Retorna o ponteiro para ser enviado ao Historico (Modulo 4)
            }
            anterior = atual;
            atual = atual->prox;
        }
    }
    return NULL;
}

void listar_chamados_pendentes(CentralChamados *central) {
    int encontrou = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            encontrou = 1;
            printf("[Urgencia %d] UC: %d | Problema: %s\n",
                   atual->dados->urgencia,
                   atual->dados->uc_instalacao,
                   nome_tipo_chamado(atual->dados->tipo));
            atual = atual->prox;
        }
    }
    if (!encontrou) {
        printf("Nenhum chamado pendente na fila.\n");
    }
}

void liberar_central_chamados(CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        NoFila *atual = central->filas[i].inicio;
        while (atual != NULL) {
            NoFila *prox = atual->prox;
            free(atual->dados);
            free(atual);
            atual = prox;
        }
        central->filas[i].inicio = NULL;
        central->filas[i].fim = NULL;
    }
}