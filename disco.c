#include "simulador.h"

// aqui esta el disco. es un arreglo con un numero por cada bloque, si el numero es "libre" el bloque esta desocupado, y si no es el id del archivo que lo esta usando


#define ANCHO 64
// cuantos bloques dibujo por fila
#define MAX_DIBUJO 1024
// con mas bloques que esto el dibujo queda demasiado largo y no lo muestro


int *mapa = NULL;
int *siguiente = NULL;
// siguente solo se usa en enlazada, es el numero del bloque que viene despues
int total_bloques = 0;
long tam_bloque = 0;
// en bytes
int bloques_libres = 0;

int crear_disco(void) {
    total_bloques = (datos.disco_mb * 1024) / datos.bloque_kb;
    // si la division no es exacta, lo que sobra al final del disco no se usa
    tam_bloque = datos.bloque_kb * 1024;
    bloques_libres = total_bloques;

    mapa = malloc(total_bloques * sizeof(int));
    siguiente = malloc(total_bloques * sizeof(int));

    if (mapa == NULL || siguiente == NULL) {
        return -1;
    }


    for (int i = 0; i < total_bloques; i++) {
        mapa[i] = LIBRE;
        siguiente[i] = FIN;
    }
    return 0;
}




void borrar_disco(void) {
    free(mapa);
    free(siguiente);
}


void ocupar_bloque(int b, int id) {
    mapa[b] = id;
    bloques_libres--;
}


void liberar_bloque(int b) {
    mapa[b] = LIBRE;
    siguiente[b] = FIN;
    bloques_libres++;
}


// el primer blque libre desde el bloque desde en adelante, o -1 si no queda ninguno
int buscar_libre(int desde) {



    for (int i = desde; i < total_bloques; i++) {

        if (mapa[i] == LIBRE) {
            return i;
        }
    }
    return -1;
}




// para contigua. busca el primer lugar donde haya esa cantidad de bloques libres seguidos
// y devuelve donde empieza, o -1 si no hay ninguno
int buscar_hueco(int cuantos) {
    int seguidos = 0;



    for (int i = 0; i < total_bloques; i++) {

        if (mapa[i] == LIBRE) {
            seguidos++;
        }


        else {
            seguidos = 0;
        }


        if (seguidos == cuantos) {
            return i - cuantos + 1;
            // i es el ultimo bloque del hueco, le resto para llegar al primero
        }
    }
    return -1;
}



//   cuenta cuantos hay y el largo del mas grande
void contar_huecos(int *huecos, int *mayor) {
    int cuantos = 0;
    int mas_grande = 0;
    int largo = 0;





    for (int i = 0; i < total_bloques; i++) {

        if (mapa[i] == LIBRE) {

            if (largo == 0) {
                cuantos++;
                // aqui empieza un hueco nuevo
            }
            largo++;





            if (largo > mas_grande) {
                mas_grande = largo;
            }
        }


        else {
            largo = 0;
        }
    }
    *huecos = cuantos;
    *mayor = mas_grande;
}


// la fragmentacion externa es que parte del espacio libre queda fuera del hueco mas grande.
// si todo lo libre esta junto da 0, y mientras mas repartido este mas sube
double fragmentacion_externa(void) {
    int huecos;
    int mayor;


    if (bloques_libres == 0) {
        return 0.0;
    }
    contar_huecos(&huecos, &mayor);
    return 100.0 * (bloques_libres - mayor) / bloques_libres;
}



// cada archivo se dibuja con una letra, el 1 es la A, el 2 la B y despues de la Z vuelve a la A
void dibujar_disco(void) {





    if (total_bloques > MAX_DIBUJO) {
        printf("  el disco tiene %d bloques, son demasiados para dibujarlo\n", total_bloques);
        return;
    }
    printf("  mapa del disco, el punto es un bloque libre y cada letra es un archivo\n");

    for (int i = 0; i < total_bloques; i++) {

        if (i % ANCHO == 0) {
            printf("  %5d  ", i);
        }



        if (mapa[i] == LIBRE) {
            printf(".");
        }


        else {
            printf("%c", 'A' + (mapa[i] - 1) % 26);
        }





        if (i % ANCHO == ANCHO - 1 || i == total_bloques - 1) {
            printf("\n");
        }
    }
}
