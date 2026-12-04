// Gerador de dados fictícios para a Central de Despacho.
//
// Modo menu (padrão):
//   ./gerador [instalacoes] [equipes] [chamados] [semente] > entrada.txt
//   ./central < entrada.txt
//
// Modo dados (gera arquivos fictícios e um roteiro de carga):
//   ./gerador --dados [instalacoes] [equipes] [chamados] [semente]
//   ./central < entrada_carga.txt
//
// No modo dados são criados:
//   instalacoes.txt, equipes.txt, chamados.txt  (dados para inspeção)
//   entrada_carga.txt                           (roteiro consumido pela central)
// Todos os nomes e números são fictícios.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *PRIMEIROS[] = {"Maria", "Joao", "Ana", "Pedro", "Lucia", "Carlos", "Julia", "Paulo",
                                  "Fernanda", "Rafael", "Camila", "Bruno", "Larissa", "Diego", "Patricia", "Tiago"};
static const char *SOBRENOMES[] = {"Silva", "Souza", "Oliveira", "Santos", "Pereira", "Costa", "Rodrigues",
                                   "Almeida", "Nunes", "Lima", "Gomes", "Martins", "Araujo", "Ribeiro", "Barbosa", "Rocha"};
static const char *ESSENCIAIS[] = {"Hospital Ficticio", "Bomba Dagua Ficticia", "Semaforo Ficticio", "Posto de Saude Ficticio"};

#define N_PRIM (int)(sizeof(PRIMEIROS) / sizeof(PRIMEIROS[0]))
#define N_SOBRE (int)(sizeof(SOBRENOMES) / sizeof(SOBRENOMES[0]))
#define N_ESS (int)(sizeof(ESSENCIAIS) / sizeof(ESSENCIAIS[0]))

// O gerador não inclui os cabeçalhos do sistema; o limite precisa ser repetido aqui.
#define TAM_NOME_TITULAR 64

typedef struct {
    int uc;
    char titular[TAM_NOME_TITULAR];
    int tipo;
} InstalacaoDados;

typedef struct {
    char nome[50];
    int tipo;
} EquipeDados;

typedef struct {
    int uc;
    int tipo;
} ChamadoDados;

static void ajustar_parametros(int *ni, int *ne, int *nc) {
    if (*ni < 1) *ni = 1;
    if (*ne < 2) *ne = 2;     // ao menos uma equipe de cada especialidade
    if (*ne > 99) *ne = 99;
    if (*nc < 3) *nc = 3;
}

static int *gerar_ucs(int ni) {
    // UCs únicas (faixas disjuntas) e embaralhadas para exercitar as rotações da AVL.
    int *ucs = (int*) malloc((size_t) ni * sizeof(int));
    if (ucs == NULL) {
        return NULL;
    }

    for (int i = 0; i < ni; i++) {
        ucs[i] = 1000000 + i * 10 + rand() % 10;
    }
    for (int i = ni - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = ucs[i];
        ucs[i] = ucs[j];
        ucs[j] = t;
    }
    return ucs;
}

// Modo tradicional: imprime o roteiro completo de um operador nos menus.
static void emitir_menu(int ni, int ne, int nc, unsigned seed) {
    srand(seed);

    int *ucs = gerar_ucs(ni);
    if (ucs == NULL) return;

    // --- Cadastros (menu 3) ---
    printf("3\n1\n");                                   // Gestao -> Instalacoes
    for (int i = 0; i < ni; i++) {
        int tipo = 1 + rand() % 4;
        printf("1\n%d\n", ucs[i]);
        if (tipo == 4) printf("%s %d\n", ESSENCIAIS[rand() % N_ESS], i);
        else printf("%s %s\n", PRIMEIROS[rand() % N_PRIM], SOBRENOMES[rand() % N_SOBRE]);
        printf("%d\n", tipo);
    }
    printf("1\n%d\nDuplicada Propositalmente\n1\n", ucs[0]);   // UC duplicada (deve ser recusada)
    printf("2\n%d\n2\n999999999\n", ucs[0]);                   // busca existente e inexistente
    printf("3\n%d\nTitular Atualizado\n2\n", ucs[0]);          // atualiza instalacao
    printf("1\n999999998\nTemp Remocao\n1\n4\n999999998\n");  // cadastra e remove UC temporaria
    printf("0\n");                                      // volta

    printf("2\n");                                      // Equipes
    for (int e = 1; e <= ne; e++) {
        int tipo = (e == 1) ? 1 : (e == 2) ? 2 : 1 + rand() % 2;
        printf("1\nEquipe %02d\n%d\n", e, tipo);
    }
    printf("1\nEquipe 01\n1\n");                        // nome duplicado (deve ser recusado)
    printf("2\n3\nEquipe 01\n0\n");                     // lista, consulta por nome e volta
    printf("0\n");                                      // volta ao menu principal

    // --- Fase de abertura (menu 1) ---
    printf("1\n");
    int primeira = -1;
    for (int i = 0; i < nc; i++) {
        int uc = ucs[rand() % ni];
        if (i == 0) primeira = uc;
        printf("1\n%d\n%d\n", uc, 1 + rand() % 4);
        if (i % 5 == 4) printf("1\n%d\n1\n", uc);      // cliente liga de novo (duplicado)
    }
    printf("1\n999999999\n1\n");                        // UC inexistente
    printf("5\n4\n2\n%d\n", primeira);                  // lista, proximo, consulta status
    printf("0\n");                                      // volta ao menu principal

    // Testa bloqueio de remocao e listagens do Modulo 1 com chamados abertos
    printf("3\n1\n4\n%d\n5\n6\n2\n0\n0\n", primeira);

    // Cancela o primeiro chamado (garante historico nao vazio)
    printf("1\n3\n%d\n5\n0\n", primeira);

    // --- Fase de atendimento (menu 2) ---
    printf("2\n");
    for (int r = 0; r < nc; r++) {
        printf("1\n");
        if (r % 2 == 1) printf("4\nEquipe %02d\n", 1 + rand() % ne);
    }
    printf("2\n3\n");
    for (int e = 1; e <= ne; e++) printf("4\nEquipe %02d\n", e);
    for (int r = 0; r < nc; r++) printf("1\n");
    for (int e = 1; e <= ne; e++) printf("4\nEquipe %02d\n", e);
    printf("2\n0\n");

    // --- Consulta equipe por UC (menu 3 -> 2 -> 4) ---
    printf("3\n2\n4\n%d\n0\n", primeira);

    // --- Historico e consultas (menu 3 -> 3) ---
    printf("3\n");
    printf("1\n2\n2\n1\n0\n");                          // navega: proxima, proxima, anterior, sai
    printf("2\nEquipe 01\n");
    printf("3\n%d\n", primeira);
    printf("4\n");
    printf("5\n1\n");
    printf("0\n0\n");

    printf("0\n");                                      // encerra
    free(ucs);
}

static int abrir_arquivo(const char *nome, FILE **saida) {
    *saida = fopen(nome, "w");
    if (*saida == NULL) {
        fprintf(stderr, "Nao foi possivel criar '%s'.\n", nome);
        return 0;
    }
    return 1;
}

// Modo --dados: grava arquivos fictícios e o roteiro de carga completo.
static int emitir_dados(int ni, int ne, int nc, unsigned seed) {
    srand(seed);

    int *ucs = gerar_ucs(ni);
    if (ucs == NULL) {
        return 1;
    }

    InstalacaoDados *instalacoes = (InstalacaoDados*) malloc((size_t) ni * sizeof(InstalacaoDados));
    EquipeDados *equipes = (EquipeDados*) malloc((size_t) ne * sizeof(EquipeDados));
    ChamadoDados *chamados = (ChamadoDados*) malloc((size_t) nc * sizeof(ChamadoDados));
    if (instalacoes == NULL || equipes == NULL || chamados == NULL) {
        free(ucs);
        free(instalacoes);
        free(equipes);
        free(chamados);
        return 1;
    }

    for (int i = 0; i < ni; i++) {
        instalacoes[i].uc = ucs[i];
        instalacoes[i].tipo = 1 + rand() % 4;
        if (instalacoes[i].tipo == 4) {
            snprintf(instalacoes[i].titular, sizeof(instalacoes[i].titular),
                     "%s %d", ESSENCIAIS[rand() % N_ESS], i);
        } else {
            snprintf(instalacoes[i].titular, sizeof(instalacoes[i].titular),
                     "%s %s", PRIMEIROS[rand() % N_PRIM], SOBRENOMES[rand() % N_SOBRE]);
        }
    }

    for (int e = 0; e < ne; e++) {
        equipes[e].tipo = (e == 0) ? 1 : (e == 1) ? 2 : 1 + rand() % 2;
        snprintf(equipes[e].nome, sizeof(equipes[e].nome), "Equipe %02d", e + 1);
    }

    for (int c = 0; c < nc; c++) {
        chamados[c].uc = ucs[rand() % ni];
        chamados[c].tipo = 1 + rand() % 4;
    }

    FILE *saida = NULL;

    if (!abrir_arquivo("instalacoes.txt", &saida)) {
        free(ucs); free(instalacoes); free(equipes); free(chamados);
        return 1;
    }
    fprintf(saida, "# uc;titular;tipo\n");
    for (int i = 0; i < ni; i++) {
        fprintf(saida, "%d;%s;%d\n", instalacoes[i].uc, instalacoes[i].titular, instalacoes[i].tipo);
    }
    fclose(saida);

    if (!abrir_arquivo("equipes.txt", &saida)) {
        free(ucs); free(instalacoes); free(equipes); free(chamados);
        return 1;
    }
    fprintf(saida, "# nome;especialidade (1=Linha viva, 2=Rede)\n");
    for (int e = 0; e < ne; e++) {
        fprintf(saida, "%s;%d\n", equipes[e].nome, equipes[e].tipo);
    }
    fclose(saida);

    if (!abrir_arquivo("chamados.txt", &saida)) {
        free(ucs); free(instalacoes); free(equipes); free(chamados);
        return 1;
    }
    fprintf(saida, "# uc;tipo (1=Fio caido, 2=Poste danificado, 3=Transformador com defeito, 4=Falta de energia)\n");
    for (int c = 0; c < nc; c++) {
        fprintf(saida, "%d;%d\n", chamados[c].uc, chamados[c].tipo);
    }
    fclose(saida);

    if (!abrir_arquivo("entrada_carga.txt", &saida)) {
        free(ucs); free(instalacoes); free(equipes); free(chamados);
        return 1;
    }

    // Cadastro de todas as instalações.
    fprintf(saida, "3\n1\n");
    for (int i = 0; i < ni; i++) {
        fprintf(saida, "1\n%d\n%s\n%d\n", instalacoes[i].uc, instalacoes[i].titular, instalacoes[i].tipo);
    }
    fprintf(saida, "0\n");

    // Cadastro das equipes.
    fprintf(saida, "2\n");
    for (int e = 0; e < ne; e++) {
        fprintf(saida, "1\n%s\n%d\n", equipes[e].nome, equipes[e].tipo);
    }
    fprintf(saida, "0\n0\n");

    // Abertura de todos os chamados.
    fprintf(saida, "1\n");
    for (int c = 0; c < nc; c++) {
        fprintf(saida, "1\n%d\n%d\n", chamados[c].uc, chamados[c].tipo);
    }
    fprintf(saida, "0\n");

    // Despacho e encerramento em rodadas: uma equipe por vez, depois todas concluem.
    fprintf(saida, "2\n");
    for (int r = 0; r < nc; r++) {
        fprintf(saida, "1\n");
        for (int e = 0; e < ne; e++) {
            fprintf(saida, "4\n%s\n", equipes[e].nome);
        }
    }
    fprintf(saida, "0\n0\n");

    fclose(saida);

    printf("Dados gerados: instalacoes.txt (%d), equipes.txt (%d), chamados.txt (%d), entrada_carga.txt\n",
           ni, ne, nc);
    printf("Execute: ./central < entrada_carga.txt\n");

    free(ucs);
    free(instalacoes);
    free(equipes);
    free(chamados);
    return 0;
}

int main(int argc, char **argv) {
    int modo_dados = (argc > 1 && strcmp(argv[1], "--dados") == 0);
    int base = modo_dados ? 2 : 1;

    int ni = (argc > base) ? atoi(argv[base]) : 30;
    int ne = (argc > base + 1) ? atoi(argv[base + 1]) : 4;
    int nc = (argc > base + 2) ? atoi(argv[base + 2]) : 20;
    unsigned seed = (argc > base + 3) ? (unsigned) atoi(argv[base + 3]) : 1u;

    ajustar_parametros(&ni, &ne, &nc);

    if (modo_dados) {
        return emitir_dados(ni, ne, nc, seed);
    }

    emitir_menu(ni, ne, nc, seed);
    return 0;
}
