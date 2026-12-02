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





int main(int argc, char *argv[]) {
    // uso sigaction sin SA_RESTART para que el ctrl c tambien corte el nanosleep y el fgets
    struct sigaction config_senal;
    memset(&config_senal, 0, sizeof(config_senal));
    config_senal.sa_handler = manejar_ctrl_c;
    sigemptyset(&config_senal.sa_mask);
    config_senal.sa_flags = 0;
    sigaction(SIGINT, &config_senal, NULL);

    // primero los valores por defecto, despues los argumentos los pueden cambiar
    datos.semilla = time(NULL);
    datos.ms_por_segundo = 1000;

    if (argc == 1) {




        if (pedir_por_teclado() != 0) {
            printf("\nNo se ingresaron todos los datos\n");

            if (llego_ctrl_c == 1) {
                return 130;
            }
            return 1;
        }
    }



    else {

        if (leer_argumentos(argc, argv) != 0) {
            printf("\n");
            mostrar_uso(argv[0]);
            return 1;
        }
    }


    if (revisar_datos() != 0) {
        return 1;
    }
    srand(datos.semilla);




    if (crear_disco() != 0) {
        printf("Error: no hay memoria para un disco de ese tamano\n");
        borrar_disco();
        return 1;
    }
    abrir_registro();

    printf("\n=== Simulador de asignacion de archivos ===\n");
    printf("Disco de %ld MB con bloques de %ld KB, %d bloques en total\n", datos.disco_mb, datos.bloque_kb, total_bloques);
    printf("Mecanismo: %s\n", nombre_mecanismo(datos.mecanismo));

    if (datos.mecanismo == ENLAZADA) {
        printf("En cada bloque caben %ld bytes de datos y %d del puntero al siguiente\n", bytes_por_bloque(), TAM_PUNTERO);
    }

    if (datos.mecanismo == INDEXADA) {
        printf("En cada bloque indice caben %d punteros a bloques de datos\n", punteros_por_indice());
    }
    printf("Archivos de %ld a %ld KB, semilla %u\n", datos.min_kb, datos.max_kb, datos.semilla);
    printf("Se crea un archivo cada 2 segundos, y desde el segundo 30 cada 5 segundos se elimina uno y se lee otro\n");
    printf("Con Ctrl+C se detiene\n\n");
    fflush(stdout);

    int segundo;
    int motivo = simular(&segundo);

    mostrar_estado(segundo);
    mostrar_estadisticas(motivo, segundo);

    cerrar_registro();
    borrar_archivos();
    borrar_disco();




    if (motivo == CTRL_C) {
        return 130;
        // el codigo de salida de siempre cuando algo se corta con ctrl c
    }
    return 0;
}
