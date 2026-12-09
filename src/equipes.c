#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equipes.h"
#include "nomes.h"

static int comparar_equipe_nome(const void *chave, const void *dado) {
    const char *nome = (const char *) chave;
    const Equipe *eq = (const Equipe *) dado;
    return strcmp(nome, eq->nome);
}

static int comparar_equipe_tipo(const void *chave, const void *dado) {
    const TipoEquipe *tipo = (const TipoEquipe *) chave;
    const Equipe *eq = (const Equipe *) dado;
    return (*tipo == eq->tipo) ? 0 : 1;
}

static int comparar_equipe_uc(const void *chave, const void *dado) {
    const int *uc = (const int *) chave;
    const Equipe *eq = (const Equipe *) dado;
    const Chamado *chm = eq->chamado_em_atendimento;
    return (chm != NULL && chm->uc_instalacao == *uc) ? 0 : 1;
}

static void imprimir_equipe_disponivel_cb(const void *dado) {
    const Equipe *eq = (const Equipe *) dado;
    printf("Equipe: %s | Especialidade: %s | Status: Disponivel\n",
           eq->nome,
           nome_tipo_equipe(eq->tipo));
}

static void imprimir_equipe_ocupada_cb(const void *dado) {
    const Equipe *eq = (const Equipe *) dado;
    const Chamado *chm = eq->chamado_em_atendimento;
    int uc = (chm != NULL) ? chm->uc_instalacao : -1;
    printf("Equipe: %s | Especialidade: %s | Atendendo UC: %d\n",
           eq->nome,
           nome_tipo_equipe(eq->tipo),
           uc);
}

static void liberar_equipe_cb(void *dado) {
    Equipe *eq = (Equipe *) dado;
    if (eq == NULL) {
        return;
    }
    // Libera o chamado se o programa encerrar durante o atendimento.
    if (eq->chamado_em_atendimento != NULL) {
        free(eq->chamado_em_atendimento);
    }
    free(eq);
}

void inicializar_gestao_equipes(GestaoEquipes *gestao) {
    if (gestao == NULL) {
        return;
    }
    gestao->lista_equipes_disponiveis = lista_criar();
    gestao->lista_equipes_ocupadas = lista_criar();
}

Equipe* consultar_equipe_por_nome(GestaoEquipes *gestao, const char *nome) {
    if (gestao == NULL || nome == NULL) {
        return NULL;
    }

    Equipe *eq = (Equipe *) lista_buscar(gestao->lista_equipes_disponiveis, nome, comparar_equipe_nome);
    if (eq != NULL) {
        return eq;
    }
    return (Equipe *) lista_buscar(gestao->lista_equipes_ocupadas, nome, comparar_equipe_nome);
}

Equipe* consultar_equipe_por_uc(GestaoEquipes *gestao, int uc) {
    if (gestao == NULL) {
        return NULL;
    }
    return (Equipe *) lista_buscar(gestao->lista_equipes_ocupadas, &uc, comparar_equipe_uc);
}

int cadastrar_equipe(GestaoEquipes *gestao, Equipe *nova_equipe) {
    if (gestao == NULL || nova_equipe == NULL ||
        gestao->lista_equipes_disponiveis == NULL ||
        gestao->lista_equipes_ocupadas == NULL) {
        return -1;
    }
    if (consultar_equipe_por_nome(gestao, nova_equipe->nome) != NULL) {
        return 0;
    }

    nova_equipe->status = EQP_DISPONIVEL;
    nova_equipe->chamado_em_atendimento = NULL;

    if (!lista_inserir_fim(gestao->lista_equipes_disponiveis, nova_equipe)) {
        return -1;
    }
    return 1;
}

Chamado* consultar_proximo_despachavel(CentralChamados *central, GestaoEquipes *gestao) {
    if (central == NULL || gestao == NULL) {
        return NULL;
    }

    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = consultar_chamado_nivel(central, i);
        if (chm == NULL) {
            continue;
        }

        TipoEquipe tipo = tipo_equipe_necessario(chm->tipo);
        if (lista_buscar(gestao->lista_equipes_disponiveis, &tipo, comparar_equipe_tipo) != NULL) {
            return chm;
        }
    }
    return NULL;
}

int despachar_proximo_chamado(GestaoEquipes *gestao, CentralChamados *central) {
    if (gestao == NULL || central == NULL) {
        return 0;
    }

    int tem_chamado = 0;

    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = consultar_chamado_nivel(central, i);
        if (chm == NULL) {
            continue;
        }
        tem_chamado = 1;

        TipoEquipe tipo = tipo_equipe_necessario(chm->tipo);
        Equipe *equipe = (Equipe *) lista_buscar(gestao->lista_equipes_disponiveis, &tipo, comparar_equipe_tipo);
        if (equipe == NULL) {
            continue;
        }

        if (!lista_inserir_fim(gestao->lista_equipes_ocupadas, equipe)) {
            return -1;
        }
        // Só remove da origem depois de alocar o nó de destino.
        Equipe *removida = (Equipe *) lista_remover(gestao->lista_equipes_disponiveis,
                                                     &tipo, comparar_equipe_tipo);
        if (removida != equipe) {
            lista_remover(gestao->lista_equipes_ocupadas, equipe->nome, comparar_equipe_nome);
            return -1;
        }

        chm = remover_chamado_nivel(central, i);

        equipe->status = EQP_EM_ATENDIMENTO;
        equipe->chamado_em_atendimento = chm;

        chm->status = STATUS_CHM_EM_ATENDIMENTO;
        snprintf(chm->nome_equipe, sizeof(chm->nome_equipe), "%s", equipe->nome);
        return 1;
    }

    if (tem_chamado) {
        return -1; // existem chamados, mas falta equipe da especialidade certa
    }
    return 0;
}

Chamado* finalizar_atendimento_equipe(GestaoEquipes *gestao, ArvoreInstalacoes *arvore_instalacoes, const char *nome_equipe) {
    if (gestao == NULL || nome_equipe == NULL) {
        return NULL;
    }

    Equipe *equipe = (Equipe *) lista_buscar(gestao->lista_equipes_ocupadas, nome_equipe, comparar_equipe_nome);
    if (equipe == NULL) {
        return NULL;
    }

    if (!lista_inserir_fim(gestao->lista_equipes_disponiveis, equipe)) {
        return NULL;
    }
    Equipe *removida = (Equipe *) lista_remover(gestao->lista_equipes_ocupadas,
                                                 nome_equipe, comparar_equipe_nome);
    if (removida != equipe) {
        lista_remover(gestao->lista_equipes_disponiveis, nome_equipe, comparar_equipe_nome);
        return NULL;
    }

    Chamado *chm = equipe->chamado_em_atendimento;
    if (chm != NULL) {
        chm->status = STATUS_CHM_CONCLUIDO;
        Instalacao *inst = buscar_instalacao(arvore_instalacoes, chm->uc_instalacao);
        marcar_instalacao_com_energia(arvore_instalacoes, inst);
        marcar_instalacao_sem_chamado(inst);
    }

    equipe->status = EQP_DISPONIVEL;
    equipe->chamado_em_atendimento = NULL;

    return chm;
}

void listar_equipes_disponiveis(GestaoEquipes *gestao) {
    if (gestao == NULL || lista_vazia(gestao->lista_equipes_disponiveis)) {
        printf("Nenhuma equipe disponivel no momento.\n");
        return;
    }

    lista_imprimir(gestao->lista_equipes_disponiveis, imprimir_equipe_disponivel_cb);
}

void listar_equipes_em_atendimento(GestaoEquipes *gestao) {
    if (gestao == NULL || lista_vazia(gestao->lista_equipes_ocupadas)) {
        printf("Nenhuma equipe em atendimento no momento.\n");
        return;
    }

    lista_imprimir(gestao->lista_equipes_ocupadas, imprimir_equipe_ocupada_cb);
}

void listar_todas_equipes(GestaoEquipes *gestao) {
    printf("\n--- Equipes Disponiveis (por ordem de prioridade) ---\n");
    listar_equipes_disponiveis(gestao);
    printf("\n--- Equipes em Atendimento ---\n");
    listar_equipes_em_atendimento(gestao);
}

void liberar_gestao_equipes(GestaoEquipes *gestao) {
    if (gestao == NULL) {
        return;
    }
    lista_destruir(gestao->lista_equipes_disponiveis, liberar_equipe_cb);
    lista_destruir(gestao->lista_equipes_ocupadas, liberar_equipe_cb);
    gestao->lista_equipes_disponiveis = NULL;
    gestao->lista_equipes_ocupadas = NULL;
}
