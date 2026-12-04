#ifndef MENUS_H
#define MENUS_H

#include "instalacoes.h"
#include "chamados.h"
#include "equipes.h"
#include "historico.h"

// Cabecalho padrao dos menus, evitando repeticao das linhas de moldura.
void imprimir_cabecalho(const char *cor, const char *titulo);

// Banner e opcoes do menu principal (a leitura da opcao fica no main).
void imprimir_menu_principal(void);

void menu_instalacoes(ArvoreInstalacoes *arvore);
void menu_equipes(GestaoEquipes *gestao);
void menu_historico(HistoricoChamados *historico);
void menu_abertura(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes,
                   GestaoEquipes *gestao, HistoricoChamados *historico);
void menu_atendimento(CentralChamados *central, ArvoreInstalacoes *arvore_instalacoes,
                      GestaoEquipes *gestao, HistoricoChamados *historico);
void menu_cadastros_historico(ArvoreInstalacoes *arvore_instalacoes,
                              GestaoEquipes *gestao, HistoricoChamados *historico);

#endif
