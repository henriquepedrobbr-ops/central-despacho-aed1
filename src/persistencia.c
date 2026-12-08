#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "persistencia.h"
#include "entrada.h"

#define ARQUIVO_DADOS "central.bin"
#define ARQUIVO_TEMP "central.bin.tmp"
#define VERSAO_DADOS 1u
#define MAX_REGISTROS 10000000u

static const unsigned char assinatura[8] = {'C', 'D', 'E', 'S', 'P', 'A', 'C', 'H'};

typedef struct {
    unsigned char magic[8];
    uint32_t versao;
    uint32_t instalacoes;
    uint32_t equipes;
    uint32_t chamados;
} CabecalhoDados;

static uint32_t contar_instalacoes(NoAVL *no) {
    if (no == NULL) return 0;
    return 1u + contar_instalacoes(no->esq) + contar_instalacoes(no->dir);
}

static uint32_t contar_equipes_lista(NoEquipe *no) {
    uint32_t total = 0;
    while (no != NULL) {
        total++;
        no = no->prox;
    }
    return total;
}

static uint32_t contar_chamados(CentralChamados *central) {
    uint32_t total = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = central->filas[i].inicio;
        while (chm != NULL) {
            total++;
            chm = chm->prox;
        }
    }
    return total;
}

static int gravar_instalacoes(FILE *arquivo, NoAVL *no) {
    if (no == NULL) return 1;
    if (!gravar_instalacoes(arquivo, no->esq)) return 0;
    int32_t uc = (int32_t) no->dados->uc;
    int32_t tipo = (int32_t) no->dados->tipo;
    if (fwrite(&uc, sizeof uc, 1, arquivo) != 1 ||
        fwrite(no->dados->nome_titular, sizeof no->dados->nome_titular, 1, arquivo) != 1 ||
        fwrite(&tipo, sizeof tipo, 1, arquivo) != 1) return 0;
    return gravar_instalacoes(arquivo, no->dir);
}

static int gravar_lista_equipes(FILE *arquivo, NoEquipe *no) {
    while (no != NULL) {
        int32_t tipo = (int32_t) no->dados->tipo;
        if (fwrite(no->dados->nome, sizeof no->dados->nome, 1, arquivo) != 1 ||
            fwrite(&tipo, sizeof tipo, 1, arquivo) != 1) return 0;
        no = no->prox;
    }
    return 1;
}

static int gravar_chamados(FILE *arquivo, CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        Chamado *chm = central->filas[i].inicio;
        while (chm != NULL) {
            int32_t uc = (int32_t) chm->uc_instalacao;
            int32_t tipo = (int32_t) chm->tipo;
            int32_t urgencia = (int32_t) chm->urgencia;
            if (fwrite(&uc, sizeof uc, 1, arquivo) != 1 ||
                fwrite(&tipo, sizeof tipo, 1, arquivo) != 1 ||
                fwrite(&urgencia, sizeof urgencia, 1, arquivo) != 1) return 0;
            chm = chm->prox;
        }
    }
    return 1;
}

int salvar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                 CentralChamados *central) {
    FILE *arquivo = fopen(ARQUIVO_TEMP, "wb");
    if (arquivo == NULL) return 0;

    CabecalhoDados cabecalho;
    memcpy(cabecalho.magic, assinatura, sizeof assinatura);
    cabecalho.versao = VERSAO_DADOS;
    cabecalho.instalacoes = contar_instalacoes(arvore->raiz);
    cabecalho.equipes = contar_equipes_lista(equipes->disp_inicio) +
                         contar_equipes_lista(equipes->atend_inicio);
    cabecalho.chamados = contar_chamados(central);

    int ok = fwrite(&cabecalho, sizeof cabecalho, 1, arquivo) == 1 &&
             gravar_instalacoes(arquivo, arvore->raiz) &&
             gravar_lista_equipes(arquivo, equipes->disp_inicio) &&
             gravar_lista_equipes(arquivo, equipes->atend_inicio) &&
             gravar_chamados(arquivo, central);
    if (fclose(arquivo) != 0) ok = 0;
    if (!ok) {
        remove(ARQUIVO_TEMP);
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(ARQUIVO_TEMP, ARQUIVO_DADOS,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        remove(ARQUIVO_TEMP);
        return 0;
    }
#else
    if (rename(ARQUIVO_TEMP, ARQUIVO_DADOS) != 0) {
        remove(ARQUIVO_TEMP);
        return 0;
    }
#endif
    return 1;
}

static int ler_instalacoes(FILE *arquivo, uint32_t total, ArvoreInstalacoes *arvore) {
    for (uint32_t i = 0; i < total; i++) {
        int32_t uc, tipo;
        Instalacao *inst = (Instalacao*) malloc(sizeof *inst);
        if (inst == NULL) return 0;
        if (fread(&uc, sizeof uc, 1, arquivo) != 1 ||
            fread(inst->nome_titular, sizeof inst->nome_titular, 1, arquivo) != 1 ||
            fread(&tipo, sizeof tipo, 1, arquivo) != 1) {
            free(inst);
            return 0;
        }
        if (uc < 1 || uc > MAX_UC || tipo < INST_RESIDENCIAL || tipo > INST_SERVICO_ESSENCIAL ||
            memchr(inst->nome_titular, '\0', sizeof inst->nome_titular) == NULL) {
            free(inst);
            return 0;
        }
        inst->uc = (int) uc;
        inst->tipo = (TipoInstalacao) tipo;
        // Chamados em atendimento nao sao persistidos; somente a fila sera
        // restaurada e marcara suas instalacoes como sem energia.
        inst->status = INST_COM_ENERGIA;
        int resultado = inserir_instalacao(arvore, inst);
        if (resultado != 1) {
            free(inst);
            return 0;
        }
    }
    return 1;
}

static int ler_equipes_lista(FILE *arquivo, uint32_t total, GestaoEquipes *equipes) {
    for (uint32_t i = 0; i < total; i++) {
        Equipe *equipe = (Equipe*) malloc(sizeof *equipe);
        if (equipe == NULL) return 0;
        int32_t tipo;
        if (fread(equipe->nome, sizeof equipe->nome, 1, arquivo) != 1 ||
            fread(&tipo, sizeof tipo, 1, arquivo) != 1) {
            free(equipe);
            return 0;
        }
        if (memchr(equipe->nome, '\0', sizeof equipe->nome) == NULL || equipe->nome[0] == '\0' ||
            tipo < EQP_LINHA_VIVA || tipo > EQP_REDE) {
            free(equipe);
            return 0;
        }
        equipe->tipo = (TipoEquipe) tipo;
        if (cadastrar_equipe(equipes, equipe) != 1) {
            free(equipe);
            return 0;
        }
    }
    return 1;
}

static int ler_chamados(FILE *arquivo, uint32_t total, ArvoreInstalacoes *arvore,
                        CentralChamados *central) {
    for (uint32_t i = 0; i < total; i++) {
        int32_t uc, tipo, urgencia;
        if (fread(&uc, sizeof uc, 1, arquivo) != 1 ||
            fread(&tipo, sizeof tipo, 1, arquivo) != 1 ||
            fread(&urgencia, sizeof urgencia, 1, arquivo) != 1 ||
            uc < 1 || uc > MAX_UC || tipo < CHM_FIO_CAIDO || tipo > CHM_FALTA_ENERGIA ||
            urgencia < URGENCIA_RISCO_VIDA || urgencia > URGENCIA_DEMAIS_CASOS) return 0;

        Instalacao *inst = buscar_instalacao(arvore, (int) uc);
        if (inst == NULL || inst->status != INST_COM_ENERGIA) return 0;
        Chamado *chm = (Chamado*) malloc(sizeof *chm);
        if (chm == NULL) return 0;
        chm->uc_instalacao = (int) uc;
        chm->tipo = (TipoChamado) tipo;
        chm->urgencia = (UrgenciaChamado) urgencia;
        chm->nome_equipe[0] = '\0';
        chm->status = STATUS_CHM_ABERTO;
        chm->prox = NULL;
        chm->ant = NULL;
        marcar_instalacao_sem_energia(arvore, inst);
        FilaChamados *fila = &central->filas[urgencia - 1];
        if (fila->fim == NULL) fila->inicio = chm;
        else fila->fim->prox = chm;
        fila->fim = chm;
    }
    return 1;
}

static void descartar_parcial(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                              CentralChamados *central) {
    liberar_central_chamados(central);
    liberar_gestao_equipes(equipes);
    liberar_arvore_instalacoes(arvore);
    inicializar_central_chamados(central);
    inicializar_gestao_equipes(equipes);
    inicializar_arvore_instalacoes(arvore);
}

int carregar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                   CentralChamados *central) {
    FILE *arquivo = fopen(ARQUIVO_DADOS, "rb");
    if (arquivo == NULL) return 0;

    CabecalhoDados cabecalho;
    int ok = fread(&cabecalho, sizeof cabecalho, 1, arquivo) == 1 &&
             memcmp(cabecalho.magic, assinatura, sizeof assinatura) == 0 &&
             cabecalho.versao == VERSAO_DADOS && cabecalho.instalacoes <= MAX_REGISTROS &&
             cabecalho.equipes <= MAX_REGISTROS && cabecalho.chamados <= MAX_REGISTROS;
    if (ok) ok = ler_instalacoes(arquivo, cabecalho.instalacoes, arvore) &&
                 ler_equipes_lista(arquivo, cabecalho.equipes, equipes) &&
                 ler_chamados(arquivo, cabecalho.chamados, arvore, central);
    if (ok && fgetc(arquivo) != EOF) ok = 0;
    if (ferror(arquivo)) ok = 0;
    fclose(arquivo);

    if (!ok) {
        descartar_parcial(arvore, equipes, central);
        return -1;
    }
    return 1;
}
