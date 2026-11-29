#include "simulador.h"
#include <string.h>
#include <errno.h>

// aqui se leen los datos del principio. se pueden pasar como argumentos, y si no se pasa
// ninguno el programa los pregunta por teclado


Datos datos;

// pasa un texto a numero y revisa que este entre min y max. devuelve -1 si esta malo.
// use strtol y no atoi porque atoi con letras devuelve 0 y no avisa
int leer_numero(char *texto, long min, long max, long *numero) {
    char *resto;
    errno = 0;
    long valor = strtol(texto, &resto, 10);


    if (errno != 0 || resto == texto) {
        return -1;
    }

    if (*resto != '\0' && *resto != '\n') {
        return -1;
        // habia letras despues del numero. el salto de linea se deja pasar por lo del teclado
    }


    if (valor < min || valor > max) {
        return -1;
    }
    *numero = valor;
    return 0;
}


// devuelve el mecanismo o -1 si no es ninguno de los tres
int leer_mecanismo(char *texto) {




    if (strcmp(texto, "contigua") == 0) {
        return CONTIGUA;
    }


    if (strcmp(texto, "enlazada") == 0) {
        return ENLAZADA;
    }



    if (strcmp(texto, "indexada") == 0) {
        return INDEXADA;
    }
    return -1;
}





char *nombre_mecanismo(int mecanismo) {


    if (mecanismo == CONTIGUA) {
        return "contigua";
    }


    if (mecanismo == ENLAZADA) {
        return "enlazada";
    }
    return "indexada";
}
