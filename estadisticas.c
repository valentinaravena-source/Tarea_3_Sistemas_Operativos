#include "simulador.h"

// aqui se lleva el registro de la fragmentacion y se muestran las estadisticas del final


#define NOMBRE_REGISTRO "registro_fragmentacion.txt"


Estadisticas est;
FILE *registro = NULL;



void abrir_registro(void) {
    registro = fopen(NOMBRE_REGISTRO, "w");


    if (registro == NULL) {
        printf("Aviso: no se pudo crear %s, la simulacion sigue igual pero sin registro\n", NOMBRE_REGISTRO);
        return;
    }
    fprintf(registro, "segundo evento libres huecos hueco_mayor fragmentacion\n");
}


// se llama cada vez que el disco cambia, o sea despues de crear o eliminar un archivo
void anotar_fragmentacion(int segundo, char *evento) {
    int huecos;
    int mayor;
    contar_huecos(&huecos, &mayor);
    double frag = fragmentacion_externa();

    est.mediciones++;
    est.suma_fragmentacion = est.suma_fragmentacion + frag;




    if (frag > est.max_fragmentacion) {
        est.max_fragmentacion = frag;
    }

    printf("         libres: %d, huecos: %d, hueco mayor: %d, fragmentacion externa: %.1f %%\n", bloques_libres, huecos, mayor, frag);

    if (registro != NULL) {
        fprintf(registro, "%d %s %d %d %d %.1f\n", segundo, evento, bloques_libres, huecos, mayor, frag);
    }
}



void cerrar_registro(void) {




    if (registro != NULL) {
        fclose(registro);
    }
}

void mostrar_estadisticas(int motivo, int segundo) {
    int ocupados = total_bloques - bloques_libres;
    printf("\n========== ESTADISTICAS FINALES ==========\n");


    if (motivo == NO_CABE) {
        printf("Termino porque no hay espacio suficiente para el archivo nuevo\n");
    }



    else if (motivo == FRAGMENTADO) {
        printf("Termino porque la fragmentacion externa no deja guardar el archivo nuevo\n");
    }

    else if (motivo == TABLA_LLENA) {
        printf("Termino porque se lleno la tabla de archivos\n");
    }


    else {
        printf("Termino porque se detuvo con Ctrl+C\n");
    }
    printf("Segundos simulados: %d\n", segundo);
    printf("Mecanismo: %s\n", nombre_mecanismo(datos.mecanismo));

    printf("\nUso del disco\n");
    printf("  bloques ocupados: %d de %d (%.1f %%)\n", ocupados, total_bloques, 100.0 * ocupados / total_bloques);
    printf("  bloques libres: %d\n", bloques_libres);

    // lo que se gasta en punteros, sumando los archivos que quedaron en el disco
    long en_punteros = 0;
    int indices = 0;



    for (int i = 0; i < cuantos_archivos; i++) {
        en_punteros = en_punteros + archivos[i].cuantos_bloques * TAM_PUNTERO;
        indices = indices + archivos[i].cuantos_indices;
    }


    if (datos.mecanismo == CONTIGUA) {
        printf("  espacio usado en punteros: 0, en contigua no se necesitan\n");
    }



    else if (datos.mecanismo == ENLAZADA) {
        printf("  espacio usado en punteros: %ld bytes, %d en cada bloque\n", en_punteros, TAM_PUNTERO);
    }

    else {
        printf("  espacio usado en bloques indice: %d bloques, %ld KB\n", indices, indices * tam_bloque / 1024);
    }

    printf("\nArchivos\n");
    printf("  creados: %d\n", est.creados);
    printf("  eliminados: %d\n", est.eliminados);
    printf("  quedaron en el disco: %d\n", cuantos_archivos);

    int huecos;
    int mayor;
    contar_huecos(&huecos, &mayor);
    printf("\nFragmentacion externa\n");
    printf("  al final: %.1f %% (libres: %d, huecos: %d, hueco mayor: %d)\n", fragmentacion_externa(), bloques_libres, huecos, mayor);

    if (est.mediciones > 0) {
        printf("  promedio: %.1f %%\n", est.suma_fragmentacion / est.mediciones);
        printf("  maxima: %.1f %%\n", est.max_fragmentacion);
        printf("  cada medicion quedo anotada en %s\n", NOMBRE_REGISTRO);
    }

    printf("\nAccesos\n");
    printf("  busquedas: %d\n", est.busquedas);

    if (est.busquedas > 0) {
        printf("  promedio de accesos para encontrar un bloque: %.2f\n", (double) est.accesos_totales / est.busquedas);
    }


    else {
        printf("  no hubo ninguna, empiezan en el segundo 30\n");
    }

    int malos = revisar_disco();





    if (malos == 0) {
        printf("\nRevision del disco: el mapa calza con los bloques de los archivos\n");
    }


    else {
        printf("\nRevision del disco: hay %d cosas que no calzan\n", malos);
    }
}
