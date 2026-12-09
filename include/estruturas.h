#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

// Tipos e entidades usadas pelos quatro modulos.

typedef enum {
    INST_RESIDENCIAL = 1,
    INST_COMERCIAL,
    INST_INDUSTRIAL,
    INST_SERVICO_ESSENCIAL
} TipoInstalacao;

typedef enum {
    INST_COM_ENERGIA = 1,
    INST_SEM_ENERGIA
} StatusInstalacao;

typedef enum {
    EQP_LINHA_VIVA = 1,
    EQP_REDE
} TipoEquipe;

typedef enum {
    EQP_DISPONIVEL = 1,
    EQP_EM_ATENDIMENTO
} StatusEquipe;

typedef enum {
    CHM_FIO_CAIDO = 1,
    CHM_POSTE_DANIFICADO,
    CHM_TRANSFORMADOR_DEFEITO,
    CHM_FALTA_ENERGIA
} TipoChamado;

typedef enum {
    URGENCIA_RISCO_VIDA = 1,
    URGENCIA_SERVICO_ESSENCIAL = 2,
    URGENCIA_DEMAIS_CASOS = 3
} UrgenciaChamado;

typedef enum {
    STATUS_CHM_ABERTO = 1,
    STATUS_CHM_EM_ATENDIMENTO,
    STATUS_CHM_CONCLUIDO,
    STATUS_CHM_CANCELADO
} StatusChamado;

// Equipe aponta para um chamado, entao a struct precisa ser declarada antes.
typedef struct chamado Chamado;

// Nome do titular limitado a 63 caracteres + terminador.
// Reduz o tamanho de cada Instalacao na AVL; ver justificativa no README.
#define TAM_NOME_TITULAR 64

typedef struct {
    int uc;
    char nome_titular[TAM_NOME_TITULAR];
    TipoInstalacao tipo;
    StatusInstalacao status;
    int tem_chamado;
} Instalacao;

typedef struct equipe {
    char nome[50];
    TipoEquipe tipo;
    StatusEquipe status;
    Chamado *chamado_em_atendimento;
} Equipe;

struct chamado {
    int uc_instalacao;
    TipoChamado tipo;
    UrgenciaChamado urgencia;
    char nome_equipe[50];
    StatusChamado status;

    // Encadeamento reaproveitado: primeiro na fila de urgencia e,
    // depois, na lista duplamente encadeada do historico.
    struct chamado *prox;
    struct chamado *ant;
};

#endif
