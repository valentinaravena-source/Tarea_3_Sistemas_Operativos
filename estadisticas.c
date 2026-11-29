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
