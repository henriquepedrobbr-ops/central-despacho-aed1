#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entrada.h"

static void descartar_resto_da_linha(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        // so joga fora o resto da linha
    }
}

int ler_int(const char *msg, int min, int max, int *valor) {
    char buf[64];

    for (;;) {
        printf("%s", msg);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return 0;
        }

        size_t n = strlen(buf);
        if (n == sizeof(buf) - 1 && buf[n - 1] != '\n') {
            descartar_resto_da_linha();
            printf("Entrada invalida.\n");
            continue;
        }

        char *fim;
        long v = strtol(buf, &fim, 10);
        while (*fim == ' ' || *fim == '\t' || *fim == '\r') {
            fim++;
        }

        if (fim != buf && (*fim == '\n' || *fim == '\0') && v >= min && v <= max) {
            *valor = (int) v;
            return 1;
        }
        printf("Entrada invalida (esperado um numero entre %d e %d).\n", min, max);
    }
}

int ler_texto(const char *msg, char *dest, size_t tam) {
    if (dest == NULL || tam < 2) {
        return 0;
    }

    for (;;) {
        printf("%s", msg);
        if (fgets(dest, (int) tam, stdin) == NULL) {
            return 0;
        }

        size_t n = strlen(dest);
        if (n > 0 && dest[n - 1] == '\n') {
            dest[--n] = '\0';
        } else if (n == tam - 1) {
            descartar_resto_da_linha();
        }

        while (n > 0 && dest[n - 1] == '\r') {
            dest[--n] = '\0';
        }

        int tem_conteudo = 0;
        for (size_t i = 0; i < n; i++) {
            if (dest[i] != ' ' && dest[i] != '\t') {
                tem_conteudo = 1;
                break;
            }
        }

        if (tem_conteudo) {
            return 1;
        }
        printf("O texto nao pode ser vazio.\n");
    }
}
