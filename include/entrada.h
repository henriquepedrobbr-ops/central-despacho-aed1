#ifndef ENTRADA_H
#define ENTRADA_H

#include <stddef.h>

#define MAX_UC 999999999

// Le um numero inteiro dentro de [min, max]. Retorna 1 se leu e 0 no fim do arquivo.
int ler_int(const char *msg, int min, int max, int *valor);

// Le uma linha de texto (no maximo tam - 1 caracteres). Retorna 1 se leu e 0 no fim do arquivo.
int ler_texto(const char *msg, char *dest, size_t tam);

#endif
