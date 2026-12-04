#ifndef TERMINAL_H
#define TERMINAL_H

// Cores para o terminal
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

void inicializar_terminal(void);
void limpar_tela(void);
void esperar(int ms);
int terminal_interativo(void);

#endif
