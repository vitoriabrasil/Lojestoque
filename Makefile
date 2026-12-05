CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2
LDLIBS  = -lm

all: exp

# executavel de testes + experimentos (usa Lojestoque.c e experimentos.c)
exp: Lojestoque.c Lojestoque.h experimentos.c
	$(CC) $(CFLAGS) -DCFLAGS_STR='"$(CFLAGS)"' Lojestoque.c experimentos.c -o exp $(LDLIBS)

testes: exp
	./exp testes

# roda os experimentos e gera graficos/tabelas em resultados/graficos (precisa de python3 + matplotlib)
experimentos: exp
	mkdir -p resultados
	./exp experimentos
	python3 graficos.py resultados
	python3 graficos_ordenacao.py resultados

clean:
	rm -f exp
