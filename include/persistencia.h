#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "chamados.h"
#include "equipes.h"
#include "instalacoes.h"
#include "historico.h"

// Carrega cadastros, chamados pendentes e historico de central.bin.
// Retorna 1 se carregou, 0 se o arquivo nao existe e -1 em caso de erro.
int carregar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                   CentralChamados *central, HistoricoChamados *historico);

// Salva cadastros, chamados pendentes e historico em central.bin.
int salvar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                 CentralChamados *central, HistoricoChamados *historico);

#endif
