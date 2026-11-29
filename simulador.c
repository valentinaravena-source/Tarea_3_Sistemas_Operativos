#include "simulador.h"
#include <string.h>
#include <signal.h>
#include <time.h>

// aqui esta el main y el reloj de la simulacion. el reloj avanza de a un segundo y en cada
// segundo ve que le toca: crear un archivo cada 2 segundos, y desde el segundo 30 eliminar
// uno y leer otro cada 5 segundos


volatile sig_atomic_t llego_ctrl_c = 0;
// es volatile sig_atomic_t porque la cambia la funcion de la senal



void manejar_ctrl_c(int senal) {
    (void) senal;
    llego_ctrl_c = 1;
}



void dormir_ms(int ms) {
    struct timespec t;
    t.tv_sec = ms / 1000;
    t.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&t, NULL);
    // si llega un ctrl c despierta antes y no hay que esperar el segundo entero
}



int crear_uno(int segundo) {
    long tam_kb = datos.min_kb + rand() % (datos.max_kb - datos.min_kb + 1);
    int resultado = crear_archivo(tam_kb * 1024, segundo);

    if (resultado == 0) {
        est.creados++;
        anotar_fragmentacion(segundo, "crear");
    }
    return resultado;
}

void eliminar_uno(int segundo) {


    if (cuantos_archivos == 0) {
        printf("[%4d s] ELIMINAR, no hay archivos en el disco\n", segundo);
        return;
    }
    int pos = rand() % cuantos_archivos;
    borrar_archivo(pos, segundo);
    est.eliminados++;
    anotar_fragmentacion(segundo, "eliminar");
}
