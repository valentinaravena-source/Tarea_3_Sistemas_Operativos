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
