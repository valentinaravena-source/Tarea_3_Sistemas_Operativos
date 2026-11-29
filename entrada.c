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


void mostrar_uso(char *programa) {
    printf("Uso: %s disco_MB bloque_KB mecanismo min_KB max_KB [semilla] [ms_por_segundo]\n", programa);
    printf("  mecanismo: contigua, enlazada o indexada\n");
    printf("  min_KB y max_KB: entre que tamanos se crean los archivos\n");
    printf("  semilla: opcional, para repetir la misma simulacion\n");
    printf("  ms_por_segundo: opcional, cuanto dura cada segundo, 1000 es tiempo real y 0 corre de una\n");
    printf("Ejemplo: %s 2 4 contigua 20 200\n", programa);
    printf("Sin argumentos el programa pregunta los datos por teclado\n");
}




// devuelve 0 si todo esta bien y -1 si algun argumento esta malo
int leer_argumentos(int argc, char *argv[]) {

    if (argc < 6 || argc > 8) {
        printf("Error: la cantidad de argumentos no es la correcta\n");
        return -1;
    }
    int errores = 0;


    if (leer_numero(argv[1], 1, MAX_DISCO_MB, &datos.disco_mb) != 0) {
        printf("Error: el tamano del disco tiene que ser un numero entre 1 y %d MB\n", MAX_DISCO_MB);
        errores++;
    }

    if (leer_numero(argv[2], 1, MAX_BLOQUE_KB, &datos.bloque_kb) != 0) {
        printf("Error: el tamano del bloque tiene que ser un numero entre 1 y %d KB\n", MAX_BLOQUE_KB);
        errores++;
    }
    datos.mecanismo = leer_mecanismo(argv[3]);



    if (datos.mecanismo == -1) {
        printf("Error: el mecanismo tiene que ser contigua, enlazada o indexada\n");
        errores++;
    }


    if (leer_numero(argv[4], 1, MAX_ARCHIVO_KB, &datos.min_kb) != 0) {
        printf("Error: el tamano minimo de los archivos tiene que ser un numero entre 1 y %d KB\n", MAX_ARCHIVO_KB);
        errores++;
    }


    if (leer_numero(argv[5], 1, MAX_ARCHIVO_KB, &datos.max_kb) != 0) {
        printf("Error: el tamano maximo de los archivos tiene que ser un numero entre 1 y %d KB\n", MAX_ARCHIVO_KB);
        errores++;
    }

    long numero = 0;


    if (argc >= 7) {




        if (leer_numero(argv[6], 0, 2147483647, &numero) != 0) {
            printf("Error: la semilla tiene que ser un numero entero, 0 o mayor\n");
            errores++;
        }
        datos.semilla = numero;
    }





    if (argc == 8) {


        if (leer_numero(argv[7], 0, 60000, &numero) != 0) {
            printf("Error: ms_por_segundo tiene que ser un numero entre 0 y 60000\n");
            errores++;
        }
        datos.ms_por_segundo = numero;
    }




    if (errores > 0) {
        return -1;
    }
    return 0;
}




// pregunta hasta que le respondan un numero que sirva. devuelve -1 si se acaba la entrada
int pedir_numero(char *pregunta, long min, long max, long *numero) {
    char linea[100];



    while (1) {
        printf("%s", pregunta);
        fflush(stdout);





        if (fgets(linea, 100, stdin) == NULL) {
            return -1;
            // fgets devuelve NULL si se acabo la entrada o si llego un ctrl c
        }

        if (leer_numero(linea, min, max, numero) == 0) {
            return 0;
        }
        printf("  eso no sirve, tiene que ser un numero entre %ld y %ld\n", min, max);
    }
}


int pedir_por_teclado(void) {
    printf("Simulador de asignacion de archivos, ingresa los datos\n");


    if (pedir_numero("Tamano del disco en MB: ", 1, MAX_DISCO_MB, &datos.disco_mb) != 0) {
        return -1;
    }

    if (pedir_numero("Tamano de cada bloque en KB: ", 1, MAX_BLOQUE_KB, &datos.bloque_kb) != 0) {
        return -1;
    }

    char linea[100];
    datos.mecanismo = -1;

    while (datos.mecanismo == -1) {
        printf("Mecanismo, contigua enlazada o indexada: ");
        fflush(stdout);

        if (fgets(linea, 100, stdin) == NULL) {
            return -1;
        }
        linea[strcspn(linea, "\n")] = '\0';
        // le saco el salto de linea para poder compararlo
        datos.mecanismo = leer_mecanismo(linea);





        if (datos.mecanismo == -1) {
            printf("  eso no sirve, escribe contigua, enlazada o indexada\n");
        }
    }





    if (pedir_numero("Tamano minimo de los archivos en KB: ", 1, MAX_ARCHIVO_KB, &datos.min_kb) != 0) {
        return -1;
    }




    if (pedir_numero("Tamano maximo de los archivos en KB: ", 1, MAX_ARCHIVO_KB, &datos.max_kb) != 0) {
        return -1;
    }
    return 0;
}




// lo que depende de mas de un dato. devuelve -1 si algo no calza
int revisar_datos(void) {


    if (datos.min_kb > datos.max_kb) {
        printf("Error: el tamano minimo de los archivos no puede ser mayor que el maximo\n");
        return -1;
    }

    if (datos.bloque_kb > datos.disco_mb * 1024) {
        printf("Error: un bloque no puede ser mas grande que el disco\n");
        return -1;
    }


    if (datos.disco_mb * 1024 / datos.bloque_kb > MAX_BLOQUES) {
        printf("Error: el disco tendria mas de %d bloques, usa un disco mas chico o bloques mas grandes\n", MAX_BLOQUES);
        return -1;
    }
    return 0;
}
