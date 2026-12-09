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
#define VERSAO_DADOS 2u
#define MAX_REGISTROS 10000000u

static const unsigned char assinatura[8] = {'C', 'D', 'E', 'S', 'P', 'A', 'C', 'H'};

static void preparar_texto_fixo(char *destino, size_t tamanho, const char *origem) {
    memset(destino, 0, tamanho);
    for (size_t i = 0; i + 1 < tamanho && origem[i] != '\0'; i++) {
        destino[i] = origem[i];
    }
}

typedef struct {
    unsigned char magic[8];
    uint32_t versao;
    uint32_t instalacoes;
    uint32_t equipes;
    uint32_t chamados;
    uint32_t historico;
} CabecalhoDados;

static uint32_t contar_chamados(CentralChamados *central) {
    uint32_t total = 0;
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        total += (uint32_t) fila_tamanho(central->filas[i]);
    }
    return total;
}

static int gravar_instalacao_cb(void *dado, void *contexto) {
    const Instalacao *inst = (const Instalacao *) dado;
    FILE *arquivo = (FILE *) contexto;

    int32_t uc = (int32_t) inst->uc;
    int32_t tipo = (int32_t) inst->tipo;
    char titular[TAM_NOME_TITULAR];
    preparar_texto_fixo(titular, sizeof titular, inst->nome_titular);
    if (fwrite(&uc, sizeof uc, 1, arquivo) != 1 ||
        fwrite(titular, sizeof titular, 1, arquivo) != 1 ||
        fwrite(&tipo, sizeof tipo, 1, arquivo) != 1) {
        return 0;
    }
    return 1;
}

static int gravar_equipe_cb(void *dado, void *contexto) {
    const Equipe *eq = (const Equipe *) dado;
    FILE *arquivo = (FILE *) contexto;

    int32_t tipo = (int32_t) eq->tipo;
    char nome[sizeof eq->nome];
    preparar_texto_fixo(nome, sizeof nome, eq->nome);
    if (fwrite(nome, sizeof nome, 1, arquivo) != 1 ||
        fwrite(&tipo, sizeof tipo, 1, arquivo) != 1) {
        return 0;
    }
    return 1;
}

static int gravar_chamado_cb(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FILE *arquivo = (FILE *) contexto;
    int32_t uc = (int32_t) chm->uc_instalacao;
    int32_t tipo = (int32_t) chm->tipo;
    int32_t urgencia = (int32_t) chm->urgencia;
    return fwrite(&uc, sizeof uc, 1, arquivo) == 1 &&
           fwrite(&tipo, sizeof tipo, 1, arquivo) == 1 &&
           fwrite(&urgencia, sizeof urgencia, 1, arquivo) == 1;
}

static int gravar_chamados(FILE *arquivo, CentralChamados *central) {
    for (int i = 0; i < NUM_NIVEIS_URGENCIA; i++) {
        if (!fila_percorrer(central->filas[i], gravar_chamado_cb, arquivo)) {
            return 0;
        }
    }
    return 1;
}

static int gravar_historico_cb(void *dado, void *contexto) {
    const Chamado *chm = (const Chamado *) dado;
    FILE *arquivo = (FILE *) contexto;
    int32_t uc = (int32_t) chm->uc_instalacao;
    int32_t tipo = (int32_t) chm->tipo;
    int32_t urgencia = (int32_t) chm->urgencia;
    int32_t status = (int32_t) chm->status;
    char nome_equipe[sizeof chm->nome_equipe];
    preparar_texto_fixo(nome_equipe, sizeof nome_equipe, chm->nome_equipe);
    return fwrite(&uc, sizeof uc, 1, arquivo) == 1 &&
           fwrite(&tipo, sizeof tipo, 1, arquivo) == 1 &&
           fwrite(&urgencia, sizeof urgencia, 1, arquivo) == 1 &&
           fwrite(&status, sizeof status, 1, arquivo) == 1 &&
           fwrite(nome_equipe, sizeof nome_equipe, 1, arquivo) == 1;
}

int salvar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                 CentralChamados *central, HistoricoChamados *historico) {
    FILE *arquivo = fopen(ARQUIVO_TEMP, "wb");
    if (arquivo == NULL) return 0;

    CabecalhoDados cabecalho;
    memcpy(cabecalho.magic, assinatura, sizeof assinatura);
    cabecalho.versao = VERSAO_DADOS;
    cabecalho.instalacoes = (uint32_t) contar_total_instalacoes(arvore);
    cabecalho.equipes = (uint32_t) (lista_tamanho(equipes->lista_equipes_disponiveis) +
                                    lista_tamanho(equipes->lista_equipes_ocupadas));
    cabecalho.chamados = contar_chamados(central);
    cabecalho.historico = (uint32_t) historico_total(historico);

    int ok = fwrite(&cabecalho, sizeof cabecalho, 1, arquivo) == 1 &&
             percorrer_instalacoes(arvore, gravar_instalacao_cb, arquivo) &&
             lista_percorrer(equipes->lista_equipes_disponiveis, gravar_equipe_cb, arquivo) &&
             lista_percorrer(equipes->lista_equipes_ocupadas, gravar_equipe_cb, arquivo) &&
             gravar_chamados(arquivo, central) &&
             percorrer_historico(historico, gravar_historico_cb, arquivo);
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
        // Atendimentos ativos nao sobrevivem à reinicialização.
        inst->status = INST_COM_ENERGIA;
        inst->tem_chamado = 0;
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
        if (inst == NULL || instalacao_tem_chamado(inst)) return 0;
        Chamado *chm = (Chamado*) malloc(sizeof *chm);
        if (chm == NULL) return 0;
        chm->uc_instalacao = (int) uc;
        chm->tipo = (TipoChamado) tipo;
        chm->urgencia = (UrgenciaChamado) urgencia;
        chm->nome_equipe[0] = '\0';
        chm->status = STATUS_CHM_ABERTO;
        if (!fila_enfileirar(central->filas[urgencia - 1], chm)) {
            free(chm);
            return 0;
        }
        marcar_instalacao_sem_energia(arvore, inst);
        marcar_instalacao_com_chamado(inst);
    }
    return 1;
}

static int ler_historico(FILE *arquivo, uint32_t total, HistoricoChamados *historico) {
    for (uint32_t i = 0; i < total; i++) {
        int32_t uc, tipo, urgencia, status;
        Chamado *chm = (Chamado *) malloc(sizeof *chm);
        if (chm == NULL) return 0;
        if (fread(&uc, sizeof uc, 1, arquivo) != 1 ||
            fread(&tipo, sizeof tipo, 1, arquivo) != 1 ||
            fread(&urgencia, sizeof urgencia, 1, arquivo) != 1 ||
            fread(&status, sizeof status, 1, arquivo) != 1 ||
            fread(chm->nome_equipe, sizeof chm->nome_equipe, 1, arquivo) != 1 ||
            uc < 1 || uc > MAX_UC || tipo < CHM_FIO_CAIDO || tipo > CHM_FALTA_ENERGIA ||
            urgencia < URGENCIA_RISCO_VIDA || urgencia > URGENCIA_DEMAIS_CASOS ||
            (status != STATUS_CHM_CONCLUIDO && status != STATUS_CHM_CANCELADO) ||
            memchr(chm->nome_equipe, '\0', sizeof chm->nome_equipe) == NULL ||
            (status == STATUS_CHM_CANCELADO && chm->nome_equipe[0] != '\0') ||
            (status == STATUS_CHM_CONCLUIDO && chm->nome_equipe[0] == '\0')) {
            free(chm);
            return 0;
        }
        chm->uc_instalacao = (int) uc;
        chm->tipo = (TipoChamado) tipo;
        chm->urgencia = (UrgenciaChamado) urgencia;
        chm->status = (StatusChamado) status;
        if (!registrar_no_historico(historico, chm)) {
            free(chm);
            return 0;
        }
    }
    return 1;
}

static void descartar_parcial(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                              CentralChamados *central, HistoricoChamados *historico) {
    liberar_central_chamados(central);
    liberar_gestao_equipes(equipes);
    liberar_arvore_instalacoes(arvore);
    liberar_historico(historico);
    inicializar_central_chamados(central);
    inicializar_gestao_equipes(equipes);
    inicializar_arvore_instalacoes(arvore);
    inicializar_historico(historico);
}

int carregar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                   CentralChamados *central, HistoricoChamados *historico) {
    FILE *arquivo = fopen(ARQUIVO_DADOS, "rb");
    if (arquivo == NULL) return 0;

    CabecalhoDados cabecalho = {0};
    int ok = fread(cabecalho.magic, sizeof cabecalho.magic, 1, arquivo) == 1 &&
             fread(&cabecalho.versao, sizeof cabecalho.versao, 1, arquivo) == 1 &&
             fread(&cabecalho.instalacoes, sizeof cabecalho.instalacoes, 1, arquivo) == 1 &&
             fread(&cabecalho.equipes, sizeof cabecalho.equipes, 1, arquivo) == 1 &&
             fread(&cabecalho.chamados, sizeof cabecalho.chamados, 1, arquivo) == 1 &&
             memcmp(cabecalho.magic, assinatura, sizeof assinatura) == 0 &&
             (cabecalho.versao == 1u || cabecalho.versao == VERSAO_DADOS);
    if (ok && cabecalho.versao == VERSAO_DADOS) {
        ok = fread(&cabecalho.historico, sizeof cabecalho.historico, 1, arquivo) == 1;
    }
    if (ok) ok = cabecalho.instalacoes <= MAX_REGISTROS &&
             cabecalho.equipes <= MAX_REGISTROS && cabecalho.chamados <= MAX_REGISTROS &&
             cabecalho.historico <= MAX_REGISTROS;
    if (ok) ok = ler_instalacoes(arquivo, cabecalho.instalacoes, arvore) &&
                 ler_equipes_lista(arquivo, cabecalho.equipes, equipes) &&
                 ler_chamados(arquivo, cabecalho.chamados, arvore, central) &&
                 ler_historico(arquivo, cabecalho.historico, historico);
    if (ok && fgetc(arquivo) != EOF) ok = 0;
    if (ferror(arquivo)) ok = 0;
    fclose(arquivo);

    if (!ok) {
        descartar_parcial(arvore, equipes, central, historico);
        return -1;
    }
    return 1;
}
