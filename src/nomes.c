#include "nomes.h"

const char* nome_tipo_instalacao(TipoInstalacao tipo) {
    switch (tipo) {
        case INST_RESIDENCIAL: return "Residencial";
        case INST_COMERCIAL: return "Comercial";
        case INST_INDUSTRIAL: return "Industrial";
        case INST_SERVICO_ESSENCIAL: return "Servico Essencial";
        default: return "Desconhecido";
    }
}

const char* nome_tipo_chamado(TipoChamado tipo) {
    switch (tipo) {
        case CHM_FIO_CAIDO: return "Fio caido";
        case CHM_POSTE_DANIFICADO: return "Poste danificado";
        case CHM_TRANSFORMADOR_DEFEITO: return "Transformador com defeito";
        case CHM_FALTA_ENERGIA: return "Falta de energia";
        default: return "Desconhecido";
    }
}

const char* nome_tipo_equipe(TipoEquipe tipo) {
    switch (tipo) {
        case EQP_LINHA_VIVA: return "Linha viva";
        case EQP_REDE: return "Rede";
        default: return "Desconhecido";
    }
}

const char* nome_status_chamado(StatusChamado status) {
    switch (status) {
        case STATUS_CHM_ABERTO: return "Aberto";
        case STATUS_CHM_EM_ATENDIMENTO: return "Em atendimento";
        case STATUS_CHM_CONCLUIDO: return "Concluido";
        case STATUS_CHM_CANCELADO: return "Cancelado";
        default: return "Desconhecido";
    }
}
