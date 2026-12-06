CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2
LDLIBS  = -lm

all: loja

# programa completo: menu (main.c) + modulo (Lojestoque.c, que tambem traz testes e experimentos)
loja: main.c Lojestoque.c Lojestoque.h
	$(CC) $(CFLAGS) -DCFLAGS_STR='"$(CFLAGS)"' main.c Lojestoque.c -o loja $(LDLIBS)

# abre o menu interativo
run: loja
	./loja

testes: loja
	printf '8\n2\n9\n' | ./loja | tee testes.log | tail -n 12
	@grep -q "Todos os testes passaram" testes.log && echo "OK: todos os testes passaram" || (echo "FALHOU: veja testes.log"; exit 1)

experimentos: loja
	mkdir -p resultados
	printf '8\n1\n9\n' | ./loja | tail -n 5
	python3 graficos.py resultados
	python3 graficos_ordenacao.py resultados

clean:
	rm -f loja loja.exe testes.log
