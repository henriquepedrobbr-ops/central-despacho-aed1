// Gerador de dados fictícios para a Central de Despacho.
// Uso: ./gerador [instalacoes] [equipes] [chamados] [semente] > entrada.txt
//      ./central < entrada.txt
// Escreve em stdout a sequência de entradas (opções de menu e dados) que um
// operador digitaria. Todos os nomes e números são fictícios.
#include <stdio.h>
#include <stdlib.h>

static const char *PRIMEIROS[] = {"Maria", "Joao", "Ana", "Pedro", "Lucia", "Carlos", "Julia", "Paulo",
                                  "Fernanda", "Rafael", "Camila", "Bruno", "Larissa", "Diego", "Patricia", "Tiago"};
static const char *SOBRENOMES[] = {"Silva", "Souza", "Oliveira", "Santos", "Pereira", "Costa", "Rodrigues",
                                   "Almeida", "Nunes", "Lima", "Gomes", "Martins", "Araujo", "Ribeiro", "Barbosa", "Rocha"};
static const char *ESSENCIAIS[] = {"Hospital Ficticio", "Bomba Dagua Ficticia", "Semaforo Ficticio", "Posto de Saude Ficticio"};

#define N_PRIM (int)(sizeof(PRIMEIROS) / sizeof(PRIMEIROS[0]))
#define N_SOBRE (int)(sizeof(SOBRENOMES) / sizeof(SOBRENOMES[0]))
#define N_ESS (int)(sizeof(ESSENCIAIS) / sizeof(ESSENCIAIS[0]))

int main(int argc, char **argv) {
    int ni = (argc > 1) ? atoi(argv[1]) : 30;
    int ne = (argc > 2) ? atoi(argv[2]) : 4;
    int nc = (argc > 3) ? atoi(argv[3]) : 20;
    unsigned seed = (argc > 4) ? (unsigned) atoi(argv[4]) : 1u;

    if (ni < 1) ni = 1;
    if (ne < 2) ne = 2;     // ao menos uma equipe de cada especialidade
    if (ne > 99) ne = 99;
    if (nc < 3) nc = 3;

    srand(seed);

    // UCs únicas (faixas disjuntas) e embaralhadas para exercitar as rotações da AVL
    int *ucs = (int*) malloc((size_t) ni * sizeof(int));
    if (ucs == NULL) return 1;
    for (int i = 0; i < ni; i++) ucs[i] = 1000000 + i * 10 + rand() % 10;
    for (int i = ni - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = ucs[i]; ucs[i] = ucs[j]; ucs[j] = t;
    }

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
    return 0;
}
