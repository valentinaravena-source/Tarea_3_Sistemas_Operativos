#ifndef SIMULADOR_H
#define SIMULADOR_H

#define _POSIX_C_SOURCE 200809L
// para que compilen nanosleep y sigaction con -std=c17

#include <stdio.h>
#include <stdlib.h>


// los tres mecanismos
#define CONTIGUA 1
#define ENLAZADA 2
#define INDEXADA 3



#define LIBRE -1
// lo que tiene el mapa en un bloque que no es de ningun archivo
#define FIN -1
// en enlazada el ultimo bloque de un archivo no apunta a ningun otro
#define TAM_PUNTERO 4
// cada puntero a un bloque ocupa 4 bytes, lo mismo que un int


// los limites de lo que se puede ingresar
#define MAX_DISCO_MB 100000
#define MAX_BLOQUE_KB 1024
#define MAX_ARCHIVO_KB 2000000
// con esto un archivo tiene menos bytes que el maximo de rand, asi puedo usar rand para la posicion
#define MAX_BLOQUES 2000000
#define MAX_ARCHIVOS 100000




// por que termina la simulacion
#define NO_CABE 1
#define FRAGMENTADO 2
#define TABLA_LLENA 3
#define CTRL_C 4


typedef struct {
    long disco_mb;
    long bloque_kb;
    int mecanismo;
    long min_kb;
    long max_kb;
    unsigned int semilla;
    int ms_por_segundo;
    // 1000 es tiempo real, con 0 la simulacion corre de una
} Datos;



typedef struct {
    int id;
    long tam;
    // en bytes
    int cuantos_bloques;
    int *bloques;
    // donde esta cada bloque del archivo, en orden
    int cuantos_indices;
    int *indices;
    // los bloques indice, solo se usan en indexada
} Archivo;


typedef struct {
    int creados;
    int eliminados;
    int busquedas;
    long accesos_totales;
    int mediciones;
    double suma_fragmentacion;
    double max_fragmentacion;
} Estadisticas;





// las variables globales, cada una esta creada en un solo .c
extern Datos datos;
extern Estadisticas est;
extern int *mapa;
extern int *siguiente;
extern int total_bloques;
extern long tam_bloque;
extern int bloques_libres;
extern Archivo archivos[MAX_ARCHIVOS];
extern int cuantos_archivos;


// disco.c
int crear_disco(void);
void borrar_disco(void);
void ocupar_bloque(int b, int id);
void liberar_bloque(int b);
int buscar_libre(int desde);
int buscar_hueco(int cuantos);
void contar_huecos(int *huecos, int *mayor);
double fragmentacion_externa(void);
void dibujar_disco(void);



// mecanismos.c
long bytes_por_bloque(void);
int punteros_por_indice(void);
int crear_archivo(long tam, int segundo);
void borrar_archivo(int pos, int segundo);
int acceder_archivo(int pos, long posicion, int segundo);
void mostrar_archivos(void);
int revisar_disco(void);
void borrar_archivos(void);


// entrada.c
int leer_argumentos(int argc, char *argv[]);
int pedir_por_teclado(void);
int revisar_datos(void);
void mostrar_uso(char *programa);
char *nombre_mecanismo(int mecanismo);




// estadisticas.c
void abrir_registro(void);
void anotar_fragmentacion(int segundo, char *evento);
void cerrar_registro(void);
void mostrar_estadisticas(int motivo, int segundo);

#endif
