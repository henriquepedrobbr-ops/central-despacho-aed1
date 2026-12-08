#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "chamados.h"
#include "equipes.h"
#include "instalacoes.h"

// Carrega os cadastros e chamados pendentes de central.bin.
// Retorna 1 se carregou, 0 se o arquivo nao existe e -1 em caso de erro.
int carregar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                   CentralChamados *central);

// Salva cadastros e chamados pendentes em central.bin.
int salvar_dados(ArvoreInstalacoes *arvore, GestaoEquipes *equipes,
                 CentralChamados *central);

#endif
