#include "simulador.h"

// aqui estan los tres mecanismos. cada archivo guarda la lista de sus bloques en orden, asi en todo momento se sabe donde esta cada parte del archivo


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
    // le resto uno porque el ultimo puntero lo dejo para apuntar al siguiente bloque indice,
    // por si el archivo es tan grande que no le alcanza con uno solo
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



// devuelve 0 si el archivo quedo guardado, y si no el motivo por el que no se pudo
int crear_archivo(long tam, int segundo) {
    int de_datos = bloques_de_datos(tam);
    int de_indice = bloques_de_indice(de_datos);
    int total = de_datos + de_indice;

    printf("[%4d s] CREAR archivo %d de %ld KB, necesita %d bloques", segundo, proximo_id, tam / 1024, total);

    if (datos.mecanismo == INDEXADA) {
        printf(" (%d de datos y %d de indice)", de_datos, de_indice);
    }
    printf("\n");


    if (cuantos_archivos == MAX_ARCHIVOS) {
        printf("         NO SE PUEDE: la tabla de archivos esta llena\n");
        return TABLA_LLENA;
    }


    if (total > bloques_libres) {
        printf("         NO CABE: quedan solo %d bloques libres\n", bloques_libres);
        return NO_CABE;
    }

    int inicio = 0;





    if (datos.mecanismo == CONTIGUA) {
        inicio = buscar_hueco(total);

        if (inicio == -1) {
            // espacio hay, lo que no hay es un hueco donde quepa todo seguido
            int huecos;
            int mayor;
            contar_huecos(&huecos, &mayor);
            printf("         NO CABE: hay %d bloques libres pero el hueco mas grande es de %d\n", bloques_libres, mayor);
            return FRAGMENTADO;
        }
    }

    Archivo *a = &archivos[cuantos_archivos];
    a->id = proximo_id;
    a->tam = tam;
    a->cuantos_bloques = de_datos;
    a->cuantos_indices = de_indice;
    a->bloques = malloc(de_datos * sizeof(int));
    a->indices = NULL;


    if (de_indice > 0) {
        a->indices = malloc(de_indice * sizeof(int));
    }



    if (a->bloques == NULL || (de_indice > 0 && a->indices == NULL)) {
        printf("Error: no hay memoria\n");
        exit(1);
    }



    if (datos.mecanismo == CONTIGUA) {



        for (int i = 0; i < de_datos; i++) {
            a->bloques[i] = inicio + i;
            ocupar_bloque(inicio + i, a->id);
        }
    }




    else {
        // enlazada e indexada toman los primeros bloques libres que encuentren, esten donde esten, y b es el ultimo que tome, asi sigo buscando desde ahi y no desde el principio
        int b = -1;

        for (int i = 0; i < de_indice; i++) {
            b = buscar_libre(b + 1);
            a->indices[i] = b;
            ocupar_bloque(b, a->id);
        }




        for (int i = 0; i < de_datos; i++) {
            b = buscar_libre(b + 1);
            a->bloques[i] = b;
            ocupar_bloque(b, a->id);
        }





        if (datos.mecanismo == ENLAZADA) {

            // cada bloque guarda donde esta el que viene despues, el ultimo se queda con final
            for (int i = 0; i < de_datos - 1; i++) {
                siguiente[a->bloques[i]] = a->bloques[i + 1];
            }
        }
    }
    cuantos_archivos++;
    proximo_id++;

    printf("         quedo en: ");
    mostrar_bloques(a);
    printf("\n");
    return 0;
}


// pos es el lugar del archivo en la tabla, no su id
void borrar_archivo(int pos, int segundo) {
    Archivo *a = &archivos[pos];
    printf("[%4d s] ELIMINAR archivo %d de %ld KB, se liberan %d bloques\n", segundo, a->id, a->tam / 1024, a->cuantos_bloques + a->cuantos_indices);
    printf("         estaba en: ");
    mostrar_bloques(a);
    printf("\n");


    for (int i = 0; i < a->cuantos_bloques; i++) {
        liberar_bloque(a->bloques[i]);
    }


    for (int i = 0; i < a->cuantos_indices; i++) {
        liberar_bloque(a->indices[i]);
    }
    free(a->bloques);
    free(a->indices);

    // el ultimo archivo de la tabla pasa a este lugar, asi no quedan espacios vacios en la tabla
    archivos[pos] = archivos[cuantos_archivos - 1];
    cuantos_archivos--;
}



// busca en que bloque del disco esta el byte numero posicion del archivo.
// devuelve cuantos bloques hubo que leer para llegar
int acceder_archivo(int pos, long posicion, int segundo) {
    Archivo *a = &archivos[pos];
    int logico = posicion / bytes_por_bloque();
    // logico es que bloque del archivo es, el 0 es el primero
    int fisico = 0;
    int accesos = 0;

    printf("[%4d s] ACCESO al archivo %d, posicion logica %ld de %ld bytes, es el bloque %d del archivo\n", segundo, a->id, posicion, a->tam, logico);

    if (datos.mecanismo == CONTIGUA) {
        // como estan todos seguidos basta con sumarle al primer bloque, no hay que leer nada antes
        fisico = a->bloques[0] + logico;
        accesos = 1;
        printf("         el archivo empieza en el bloque %d, %d + %d = %d\n", a->bloques[0], a->bloques[0], logico, fisico);
    }



    else if (datos.mecanismo == ENLAZADA) {
        // hay que partir del primer bloque e ir pasando al siguiente, uno por uno
        fisico = a->bloques[0];
        accesos = 1;




        for (int i = 0; i < logico; i++) {
            fisico = siguiente[fisico];
            accesos++;
        }
        printf("         se sigue la cadena desde el bloque %d\n", a->bloques[0]);
    }





    else {
        // primero se lee el bloque indice que tiene el puntero y despues el bloque de datos
  // si el archivo ttiene varios indices hay que pasar por los anteriores para llegar al que sirve
        int cual_indice = logico / punteros_por_indice();
        fisico = a->bloques[logico];
        accesos = cual_indice + 2;
        printf("         su puntero esta en el bloque indice %d\n", a->indices[cual_indice]);
    }

    printf("         bloque fisico %d, accesos necesarios: %d\n", fisico, accesos);
    return accesos;
}





void mostrar_archivos(void) {
    printf("  archivos en el disco: %d\n", cuantos_archivos);

    for (int i = 0; i < cuantos_archivos && i < MAX_MOSTRAR; i++) {
        Archivo *a = &archivos[i];
        printf("    %c  archivo %d, %ld KB, ", 'A' + (a->id - 1) % 26, a->id, a->tam / 1024);
        mostrar_bloques(a);
        printf("\n");
    }



    if (cuantos_archivos > MAX_MOSTRAR) {
        printf("    y %d archivos mas\n", cuantos_archivos - MAX_MOSTRAR);
    }
}




// revisa que los bloques ocupados del mapa sean justo los de los archivos, para asi estar seguro de que nunca se pierde ni se repite un bloque

int revisar_disco(void) {
    int malos = 0;
    // devuelve cuantas cosas no calzan
    int de_archivos = 0;



    for (int i = 0; i < cuantos_archivos; i++) {
        Archivo *a = &archivos[i];



        for (int k = 0; k < a->cuantos_bloques; k++) {


            if (mapa[a->bloques[k]] != a->id) {
                malos++;
            }
        }




        for (int k = 0; k < a->cuantos_indices; k++) {

            if (mapa[a->indices[k]] != a->id) {
                malos++;
            }
        }
        de_archivos = de_archivos + a->cuantos_bloques + a->cuantos_indices;
    }

    int ocupados = 0;



    for (int b = 0; b < total_bloques; b++) {

        if (mapa[b] != LIBRE) {
            ocupados++;
        }
    }


    if (ocupados != de_archivos || ocupados != total_bloques - bloques_libres) {
        malos++;
    }
    return malos;
}

// al final libera las listas de bloques de los archivos que quedaron
void borrar_archivos(void) {


    for (int i = 0; i < cuantos_archivos; i++) {
        free(archivos[i].bloques);
        free(archivos[i].indices);
    }
    cuantos_archivos = 0;
}
