CC       = gcc
CFLAGS   = -Wall -Wextra -g -Iinclude -MMD -MP
SRC_DIR  = src
INC_DIR  = include
TEST_DIR = tests
OBJ_DIR  = build

# Camadas da arquitetura: TADs genericos, Dominio e Interface/IO.
TAD_SRCS = $(SRC_DIR)/avl.c $(SRC_DIR)/fila.c $(SRC_DIR)/lista.c $(SRC_DIR)/lista_dupla.c
DOM_SRCS = $(SRC_DIR)/instalacoes.c $(SRC_DIR)/equipes.c $(SRC_DIR)/chamados.c $(SRC_DIR)/historico.c
IO_SRCS  = $(SRC_DIR)/main.c $(SRC_DIR)/menus.c $(SRC_DIR)/entrada.c \
           $(SRC_DIR)/nomes.c $(SRC_DIR)/terminal.c $(SRC_DIR)/persistencia.c
SRCS     = $(TAD_SRCS) $(DOM_SRCS) $(IO_SRCS)
OBJS    = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
GEN_OBJ = $(OBJ_DIR)/gerador.o
WINDRES ?= windres
ICON_RC  = icon.rc
ICON_OBJ =

ifeq ($(OS),Windows_NT)
ICON_OBJ = $(OBJ_DIR)/icon_res.o
endif

all: central gerador

central: $(OBJS) $(ICON_OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(ICON_OBJ)

gerador: $(GEN_OBJ)
	$(CC) $(CFLAGS) -o $@ $(GEN_OBJ)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/gerador.o: $(TEST_DIR)/gerador.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(ICON_OBJ): $(ICON_RC) icon.ico | $(OBJ_DIR)
	$(WINDRES) $(ICON_RC) -O coff -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

teste: all
	./gerador 30 4 20 1 > entrada.txt
	./central < entrada.txt

# Carga: 100000 instalacoes, 8 equipes e 5000 chamados.
# O gerador grava entrada_carga.txt e os arquivos de dados ficticios.
carga: all
	./gerador --dados 100000 8 5000 7
	./central < entrada_carga.txt > /dev/null

valgrind: all
	./gerador 2000 6 1500 7 > e.txt
	valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=1 ./central < e.txt > /dev/null

clean:
	rm -rf $(OBJ_DIR) central central.exe gerador gerador.exe entrada.txt \
	       entrada_carga.txt e.txt instalacoes.txt equipes.txt chamados.txt

-include $(OBJS:.o=.d) $(GEN_OBJ:.o=.d)

.PHONY: all teste carga valgrind clean
