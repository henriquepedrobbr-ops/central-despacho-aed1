#ifndef ENTRADA_H
#define ENTRADA_H

#include <stddef.h>

#define MAX_UC 999999999

// Lê um inteiro em [min, max] (uma linha inteira, via fgets). Repete a pergunta
// enquanto a entrada for inválida. Retorna 1 em sucesso e 0 em EOF.
int ler_int(const char *msg, int min, int max, int *valor);

// Lê uma linha de texto não vazia para dest (no máximo tam-1 caracteres; o excesso
// é descartado). Retorna 1 em sucesso e 0 em EOF.
int ler_texto(const char *msg, char *dest, size_t tam);

#endif
