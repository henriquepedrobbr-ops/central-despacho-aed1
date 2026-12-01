CC     = gcc
CFLAGS = -Wall -Wextra -g -MMD -MP
OBJ    = main.o instalacoes.o chamados.o equipes.o historico.o entrada.o nomes.o

all: central gerador

central: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

gerador: gerador.o
	$(CC) $(CFLAGS) -o $@ gerador.o

%.o: %.c
	$(CC) $(CFLAGS) -c $<

# Gera um arquivo de comandos fictício e executa a central com ele
# (ajuste os parametros: instalacoes equipes chamados semente)
teste: all
	./gerador 30 4 20 1 > entrada.txt
	./central < entrada.txt

# Verificação de vazamentos (requer valgrind instalado)
valgrind: all
	./gerador 30 4 20 1 > entrada.txt
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./central < entrada.txt > /dev/null

clean:
	rm -f *.o *.d central central.exe gerador gerador.exe entrada.txt

-include $(OBJ:.o=.d) gerador.d

.PHONY: all teste valgrind clean

