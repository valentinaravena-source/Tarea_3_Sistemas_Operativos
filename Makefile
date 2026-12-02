CC = gcc
CFLAGS = -Wall -Wextra -std=c17
ARCHIVOS = simulador.c disco.c mecanismos.c entrada.c estadisticas.c


simulador: $(ARCHIVOS) simulador.h
	$(CC) $(CFLAGS) -o simulador $(ARCHIVOS)

# busca errores de memoria y  fugas
simulador_asan: $(ARCHIVOS) simulador.h
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined -o simulador_asan $(ARCHIVOS)

clean:
	rm -f simulador simulador_asan registro_fragmentacion.txt
