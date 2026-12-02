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


void acceder_uno(int segundo) {




    if (cuantos_archivos == 0) {
        printf("[%4d s] ACCESO, no hay archivos en el disco\n", segundo);
        return;
    }
    int pos = rand() % cuantos_archivos;
    long posicion = rand() % archivos[pos].tam;
    int accesos = acceder_archivo(pos, posicion, segundo);
    est.busquedas++;
    est.accesos_totales = est.accesos_totales + accesos;
}



void mostrar_estado(int segundo) {
    printf("\n------ estado del disco en el segundo %d ------\n", segundo);
    dibujar_disco();
    mostrar_archivos();
    printf("\n");
}



// devuelve por que termino y deja en segundo hasta donde llego
int simular(int *segundo) {
    int motivo = 0;
    *segundo = 0;


    while (motivo == 0) {
        dormir_ms(datos.ms_por_segundo);



        if (llego_ctrl_c == 1) {
            motivo = CTRL_C;
            break;
        }
        *segundo = *segundo + 1;

        // primero se elimina y al final se crea, asi el archivo nuevo puede usar lo que se libero
        if (*segundo >= 30 && *segundo % 5 == 0) {
            eliminar_uno(*segundo);
            acceder_uno(*segundo);
        }


        if (*segundo % 2 == 0) {
            motivo = crear_uno(*segundo);
        }

        if (motivo == 0 && *segundo % 10 == 0) {
            mostrar_estado(*segundo);
        }
        fflush(stdout);
    }
    return motivo;
}
