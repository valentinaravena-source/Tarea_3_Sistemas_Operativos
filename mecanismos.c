#include "simulador.h"

// aqui estan los tres mecanismos


#define MAX_MOSTRAR 10
// cuantos bloques o archivos muestro como mucho, para que la pantalla no se llene


Archivo archivos[MAX_ARCHIVOS];
int cuantos_archivos = 0;
int proximo_id = 1;


// cuantos bytes del archivo caben en un bloque
long bytes_por_bloque(void) {


    if (datos.mecanismo == ENLAZADA) {
        return tam_bloque - TAM_PUNTERO;
        // en enlazada cada bloque gasta 4 bytes en guardar donde esta el siguiente
    }
    return tam_bloque;
}



// cuantos bloques de datos se pueden anotar en un bloque indice
int punteros_por_indice(void) {
    return tam_bloque / TAM_PUNTERO - 1;
    // le resto uno porque el utimo puntero lo dejo para apuntar al siguiente bloque indice, por si el archivo es tan grande que no le alcanza con uno solo
}


int bloques_de_datos(long tam) {
    long cabe = bytes_por_bloque();
    int cuantos = tam / cabe;


    if (tam % cabe != 0) {
        cuantos++;
        // el ultimo bloque queda a medio llenar pero igual se ocupa entero
    }
    return cuantos;
}



int bloques_de_indice(int de_datos) {

    if (datos.mecanismo != INDEXADA) {
        return 0;
    }
    int cuantos = de_datos / punteros_por_indice();


    if (de_datos % punteros_por_indice() != 0) {
        cuantos++;
    }
    return cuantos;
}

void mostrar_lista(int *lista, int cuantos) {

    for (int i = 0; i < cuantos && i < MAX_MOSTRAR; i++) {

        if (i > 0) {
            printf(" ");
        }
        printf("%d", lista[i]);
    }





    if (cuantos > MAX_MOSTRAR) {
        printf(" ... %d", lista[cuantos - 1]);
    }
}



// donde esta el archivo en el disco
void mostrar_bloques(Archivo *a) {


    if (datos.mecanismo == CONTIGUA) {
        printf("bloques %d al %d", a->bloques[0], a->bloques[a->cuantos_bloques - 1]);
    }





    else if (datos.mecanismo == ENLAZADA) {
        printf("cadena ");
        mostrar_lista(a->bloques, a->cuantos_bloques);
    }




    else {
        printf("indice en ");
        mostrar_lista(a->indices, a->cuantos_indices);
        printf(", datos en ");
        mostrar_lista(a->bloques, a->cuantos_bloques);
    }
}
