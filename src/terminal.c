#include <stdio.h>
#include <stdlib.h>
#include "terminal.h"

#ifdef _WIN32

#include <windows.h>
#include <io.h>

int terminal_interativo(void) {
    return _isatty(_fileno(stdout));
}

void inicializar_terminal(void) {
    // Ajusta a codepage do console pelas APIs do Windows.
    // Evita system("chcp ..."), que com stdin redirecionado pode consumir
    // a entrada antes do primeiro fgets e encerrar o programa em EOF.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

void limpar_tela(void) {
    if (terminal_interativo()) {
        system("cls");
    }
}

void esperar(int ms) {
    Sleep(ms);
}

#else

#include <unistd.h>

int terminal_interativo(void) {
    return isatty(fileno(stdout));
}

void inicializar_terminal(void) {
    // No Linux normalmente nao precisa de ajuste.
}

void limpar_tela(void) {
    if (terminal_interativo()) {
        system("clear");
    }
}

void esperar(int ms) {
    usleep(ms * 1000);
}

#endif
