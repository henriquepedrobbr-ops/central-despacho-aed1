#include <stdio.h>
#include <stdlib.h>
#include "estruturas.h"
#include "instalacoes.h"
#include "chamados.h"
#include "equipes.h"
#include "historico.h"
#include "entrada.h"
#include "nomes.h"
#include "terminal.h"
#include "menus.h"
#include "persistencia.h"

int main(void) {
    ArvoreInstalacoes arvore_instalacoes;
    CentralChamados central_chamados;
    GestaoEquipes gestao_equipes;
    HistoricoChamados historico;
    int opcao;

    inicializar_terminal();
    inicializar_arvore_instalacoes(&arvore_instalacoes);
    inicializar_central_chamados(&central_chamados);
    inicializar_gestao_equipes(&gestao_equipes);
    inicializar_historico(&historico);
    limpar_tela();
    int dados = carregar_dados(&arvore_instalacoes, &gestao_equipes, &central_chamados, &historico);
    if (dados == 1) {
        printf("Dados anteriores carregados de central.bin.\n");
    } else if (dados == -1) {
        printf("Arquivo central.bin invalido ou incompleto; iniciando com dados vazios.\n");
    }
    do {
        imprimir_menu_principal();
        if (!ler_int(BOLD YELLOW "                        >> Escolha uma opcao: " RESET, 0, 3, &opcao)) {
            opcao = 0;
        }

        switch (opcao) {
            case 1:
                limpar_tela();
                menu_abertura(&central_chamados, &arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            case 2:
                limpar_tela();
                menu_atendimento(&central_chamados, &arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            case 3:
                limpar_tela();
                menu_cadastros_historico(&arvore_instalacoes, &gestao_equipes, &historico);
                limpar_tela();
                break;
            default:
                break;
        }
    } while (opcao != 0);

    limpar_tela();
    printf("\n" BOLD GREEN "  Encerrando o sistema e liberando memoria..." RESET "\n\n");
    if (salvar_dados(&arvore_instalacoes, &gestao_equipes, &central_chamados, &historico)) {
        printf("Cadastros, chamados pendentes e historico salvos em central.bin.\n");
    } else {
        printf("Aviso: nao foi possivel salvar os dados em central.bin.\n");
    }
    liberar_central_chamados(&central_chamados);
    liberar_gestao_equipes(&gestao_equipes);
    liberar_historico(&historico);
    liberar_arvore_instalacoes(&arvore_instalacoes);

    return 0;
}
