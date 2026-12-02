**Tarea 3: Simulador de Asignación de Archivos**  
Integrantes: Valentín Aravena y Gustavo Femenias  
   
 Sistemas Operativos, UDP  
**Cómo compilar y ejecutar**  
```  
make  
./simulador disco_MB bloque_KB mecanismo min_KB max_KB [semilla] [ms_por_segundo]  
```  
Sin make, el comando es:  
```  
gcc -Wall -Wextra -std=c17 -o simulador simulador.c disco.c mecanismos.c entrada.c estadisticas.c  
```  
- disco_MB: tamaño del disco en MB.  
- bloque_KB: tamaño de cada bloque en KB.  
- mecanismo: contigua, enlazada o indexada.  
- min_KB y max_KB: entre qué tamaños se crean los archivos, en KB.  
- semilla: es opcional. Con la misma semilla sale exactamente la misma simulación. Si no se pone, se usa la hora y se muestra al inicio.  
- ms_por_segundo: es opcional. Cuánto dura de verdad cada segundo de la simulación. Por defecto es 1000 (tiempo real) y con 0 corre de una, que es lo que usan las pruebas.  
Si se ejecuta sin argumentos, el programa pregunta los datos por teclado y vuelve a preguntar si una respuesta está mala.  
Algunos ejemplos:  
```  
./simulador 2 4 contigua 20 200          # tiempo real, se detiene con Ctrl+C o cuando no cabe un archivo  
./simulador 1 4 contigua 8 60 1 0        # contigua que termina por fragmentacion externa  
./simulador 1 4 enlazada 8 60 7 0        # enlazada  
./simulador 10 1 indexada 300 900 1 0    # indexada con archivos que necesitan varios bloques indice  
./simulador                              # pregunta los datos por teclado  
bash pruebas/correr_pruebas.sh           # corre todas las pruebas de una vez  
```  
Con Ctrl+C la simulación se detiene, se muestran las estadísticas y el programa termina con código 130. La fragmentación externa de cada momento queda anotada en registro_fragmentacion.txt.  
**Archivos**  
- simulador.h: las constantes, las structs (Datos, Archivo y Estadisticas), las variables globales y las funciones que se usan entre archivos.  
- disco.c: el disco, los bloques libres y ocupados, los huecos, la fragmentación externa y el dibujo del disco.  
- mecanismos.c: los tres mecanismos. Cómo se le dan bloques a un archivo, cómo se liberan y cómo se encuentra un bloque al leer.  
- simulador.c: el main, el reloj de la simulación y el Ctrl+C.  
- entrada.c: lee los datos por argumentos o por teclado y revisa que estén bien.  
- estadisticas.c: el registro de la fragmentación y las estadísticas del final.  
- Makefile: atajo para compilar.  
- pruebas/: el script correr_pruebas.sh y las respuestas de teclado que usa.  
El video con la demostración se entrega por Canvas.  
**Cómo funciona**  
Todo corre en un solo proceso y un solo hilo. No se crean archivos de verdad: el disco es un arreglo (mapa) con un número por cada bloque, LIBRE si está desocupado o el id del archivo que lo usa. Cada archivo guarda la lista de sus bloques en orden, así en todo momento se sabe dónde está cada parte.  
1. Se leen los datos y se arma el disco. La cantidad de bloques es (disco_MB * 1024) / bloque_KB. Si la división no es exacta, lo que sobra al final no se usa.  
2. El reloj avanza de a un segundo. Cada 2 segundos se crea un archivo con un tamaño al azar entre min_KB y max_KB.  
3. Desde el segundo 30, cada 5 segundos se elimina un archivo al azar (sus bloques quedan libres) y se lee una posición al azar de otro archivo al azar. Se muestra qué bloque del archivo es, dónde está en el disco y cuántos bloques hubo que leer para llegar.  
4. Cada vez que el disco cambia se mide la fragmentación externa y se anota en registro_fragmentacion.txt. Cada 10 segundos se dibuja el mapa del disco y la lista de archivos.  
5. Si un archivo nuevo no cabe, la simulación termina y se muestran las estadísticas.  
En el mapa el punto es un bloque libre y cada letra es un archivo (A el archivo 1, B el 2, etc.). Con más de 1024 bloques el mapa no se dibuja porque queda muy largo.  
**Los tres mecanismos**  
- Contigua: el archivo va en bloques seguidos. Se busca el primer hueco donde quepa entero. Para leer cualquier bloque basta con sumar (bloque físico = primer bloque + bloque lógico), así que siempre es 1 acceso. Si hay espacio libre pero ningún hueco alcanza, termina por fragmentación externa.  
- Enlazada: el archivo toma los primeros bloques libres que haya, estén donde estén. Cada bloque guarda 4 bytes con el número del siguiente (el arreglo siguiente), así que en un bloque de 4 KB caben 4092 bytes de datos. Para llegar al bloque n hay que pasar por los anteriores, así que son n + 1 accesos.  
- Indexada: el archivo tiene un bloque índice con la lista de sus bloques de datos. Se lee el índice y después el bloque de datos, así que son 2 accesos. Si un archivo tiene más bloques de los que caben en un índice, usa varios índices y hay que pasar por los anteriores.  
**Funciones**  
**disco.c**  
- crear_disco: calcula la cantidad de bloques y pide los arreglos mapa y siguiente, con todos los bloques libres.  
- borrar_disco: libera los arreglos del disco.  
- ocupar_bloque y liberar_bloque: marcan un bloque como de un archivo o como libre, y llevan la cuenta de los libres.  
- buscar_libre: el primer bloque libre desde un bloque en adelante.  
- buscar_hueco: el primer lugar con esa cantidad de bloques libres seguidos (para contigua).  
- contar_huecos: cuántos huecos hay y el largo del más grande.  
- fragmentacion_externa: el porcentaje del espacio libre que queda fuera del hueco más grande.  
- dibujar_disco: dibuja el mapa del disco.  
**mecanismos.c**  
- bytes_por_bloque: cuántos bytes del archivo caben en un bloque (en enlazada se descuenta el puntero).  
- punteros_por_indice: cuántos bloques de datos se pueden anotar en un bloque índice.  
- bloques_de_datos y bloques_de_indice: cuántos bloques necesita un archivo de ese tamaño.  
- mostrar_lista y mostrar_bloques: muestran dónde está un archivo en el disco.  
- crear_archivo: revisa si el archivo cabe, le da sus bloques según el mecanismo y lo agrega a la tabla. Si no cabe dice por qué.  
- borrar_archivo: libera los bloques del archivo y lo saca de la tabla.  
- acceder_archivo: encuentra el bloque físico de una posición según el mecanismo, lo muestra y devuelve los accesos.  
- mostrar_archivos: la lista de archivos que hay en el disco.  
- revisar_disco: revisa que los bloques ocupados del mapa sean justo los de los archivos.  
- borrar_archivos: al final libera las listas de bloques de los archivos.  
**simulador.c**  
- main: lee los datos, arma el disco, corre la simulación, muestra las estadísticas y libera todo.  
- simular: el reloj. En cada segundo ve si toca eliminar, acceder, crear o dibujar el mapa.  
- crear_uno, eliminar_uno y acceder_uno: eligen al azar el tamaño, el archivo o la posición y llaman a mecanismos.c.  
- mostrar_estado: dibuja el mapa y la lista de archivos.  
- dormir_ms: espera lo que dura un segundo de la simulación.  
- manejar_ctrl_c: anota que llegó Ctrl+C.  
**entrada.c**  
- leer_argumentos: lee los datos de los argumentos y avisa cada uno que esté malo.  
- pedir_por_teclado y pedir_numero: piden los datos por teclado hasta que estén bien.  
- revisar_datos: revisa lo que depende de más de un dato (mínimo menor que máximo, bloque más chico que el disco, no demasiados bloques).  
- leer_numero y leer_mecanismo: pasan un texto a número o a mecanismo.  
- nombre_mecanismo y mostrar_uso: textos para la pantalla.  
**estadisticas.c**  
- abrir_registro y cerrar_registro: abren y cierran registro_fragmentacion.txt.  
- anotar_fragmentacion: mide la fragmentación, la muestra, la anota y la suma para el promedio.  
- mostrar_estadisticas: las estadísticas del final.  
**Decisiones de diseño**  
- Un solo hilo: el enunciado no pide concurrencia, solo cosas que pasan cada cierto tiempo. Con un reloj que avanza de a un segundo, los eventos pasan justo en los segundos que pide el enunciado y no hay nada que proteger con mutex.  
- Puntero de 4 bytes: es el tamaño de un int. En enlazada cada bloque pierde esos 4 bytes, y un bloque índice de 4 KB tiene espacio para 1024 punteros.  
- Varios bloques índice: el enunciado no dice qué hacer si un archivo no cabe en un índice. Usamos índices encadenados: el último puntero de cada índice apunta al siguiente índice, por eso en un bloque de 4 KB caben 1023 bloques de datos.  
- Cómo contamos los accesos: son los bloques del disco que hay que leer para llegar al dato, contando el bloque de datos. No contamos leer la tabla de archivos, porque es igual en los tres mecanismos.  
- Cómo medimos la fragmentación externa: (bloques libres - hueco mayor) / bloques libres, en porcentaje. Si todo lo libre está junto es 0 %, y mientras más repartido más alta. Se mide en los tres mecanismos, aunque solo en contigua impide guardar un archivo.  
- Dónde va cada archivo: en contigua el primer hueco donde quepa. En enlazada e indexada los primeros bloques libres del disco.  
- Desde el segundo 30: lo tomamos con el segundo 30 incluido, así que se elimina y se accede en los segundos 30, 35, 40, etc.  
- Orden dentro de un segundo: primero se elimina, después se accede y al final se crea. Así si en el mismo segundo se libera espacio, el archivo nuevo lo puede usar.  
- Si no hay archivos para eliminar o leer: se avisa en pantalla y la simulación sigue.  
- La tabla de archivos es un arreglo fijo de 100.000 archivos. Creando uno cada 2 segundos, en tiempo real tardaría más de 2 días en llenarse, pero si pasa la simulación termina y lo avisa.  
- Límites de los datos: disco hasta 100.000 MB, bloques hasta 1024 KB, archivos hasta 2.000.000 KB y como mucho 2.000.000 de bloques. Con estos límites un archivo tiene menos bytes que el máximo de rand, así se puede elegir la posición al azar con rand.  
- Agregamos Ctrl+C para poder detener la simulación cuando el disco es muy grande, y que igual muestre las estadísticas.  
- Agregamos semilla y ms_por_segundo para poder repetir una simulación y para que las pruebas no tengan que esperar el tiempo real.  
**Detalles técnicos**  
- simulador.h va primero en cada .c: adentro está el #define \_POSIX_C_SOURCE, que tiene que ir antes de cualquier #include del sistema. Si no, nanosleep y sigaction no compilan con -std=c17.  
- Ctrl+C se maneja con sigaction sin SA_RESTART. Así la señal corta el nanosleep y también el fgets cuando el programa está preguntando los datos, y no se queda pegado esperando.  
- La variable llego_ctrl_c es volatile sig_atomic_t porque la cambia la función de la señal. Esa función solo cambia la variable, todo lo demás se hace en el ciclo principal.  
- Los números se leen con strtol y no con atoi, porque atoi no avisa si el texto no es un número.  
- Al eliminar un archivo, su lugar en la tabla lo ocupa el último, así la tabla no queda con espacios vacíos.  
- Al final se revisa que el mapa calce con los bloques de los archivos (revisar_disco). Si algo no calza se avisa.  
**Pruebas que hicimos**  
El script pruebas/correr_pruebas.sh corre 53 pruebas y todas pasan (demora menos de un minuto):  
- Los tres mecanismos terminan solos, muestran las estadísticas y el mapa calza con los archivos.  
- Los tiempos: se crea en los segundos 2, 4 y 6, y se elimina y se accede en los segundos 30 y 35.  
- Los punteros e índices: 8 KB en bloques de 4 KB son 2 bloques en contigua, 3 en enlazada (por el puntero) y 2 más 1 índice en indexada. Un archivo de 300 bloques de 1 KB necesita 2 índices.  
- Los accesos: siempre 1 en contigua, siempre 2 en indexada con un índice, 3 con varios índices, y en enlazada siempre el número del bloque más uno.  
- La fragmentación: se rehace la cuenta en cada medición.  
- Cómo termina: contigua con archivos de distinto tamaño termina por fragmentación externa, y con archivos del mismo tamaño por falta de espacio. Enlazada e indexada nunca terminan por fragmentación.  
- Las cuentas: creados menos eliminados son los que quedan, y el registro tiene una línea por cada cambio. Con la misma semilla sale lo mismo.  
- Casos borde: archivos más grandes que el disco, un archivo del tamaño exacto del disco, un disco de un solo bloque, una división que no es exacta y archivos de un bloque.  
- 12 errores en los argumentos: mensaje de error y código 1.  
- Datos por teclado, con respuestas malas y con la entrada incompleta.  
- Ctrl+C en la simulación y mientras pregunta los datos: termina con código 130.  
- En tiempo real, en 5 segundos se crean 2 archivos.  
- Estrés: un disco de 4 GB con más de un millón de bloques, más de 10.000 archivos chicos y 90 corridas con semillas distintas.  
- valgrind (los tres mecanismos y con Ctrl+C): 0 fugas y 0 errores.  
- AddressSanitizer (make simulador_asan): 0 errores.  
Con ayuda de la IA también se hizo esta prueba:  
- Para ver que las pruebas de verdad detectan errores, se metieron errores a propósito en copias del código (no liberar los índices, no descontar el puntero, eliminar desde el segundo 25, contar mal los accesos, calcular mal la fragmentación, entre otros) y en todos los casos alguna prueba falló.  
**Declaración de uso de Inteligencia Artificial**  
Herramientas utilizadas: Gemini.  
Para qué se usó:  
1. Para entender el enunciado, qué es cada mecanismo de asignación, cómo se cuentan los punteros y bloques índice, cómo se cuentan los accesos y qué es la fragmentación externa (lo vimos en clases, asi que fue más como repaso).  
2. El código entregado de algunos archivos, incluido este README, los hicimos con asistencia de Gemini, siguiendo la forma en que trabajamos la Tarea 2. Después de revisar la primera versión le pedimos que fuera simplificando para que fuera más fácil de entender y de explicar.    
3. Las decisiones que el enunciado no dice (las de diseño) las propuso 50% la IA y 50% nosotros. Revisamos cada caso.  
4. Añadir subtitulos al video de demostración + una herramienta de edición de video aparte (Davinci Resolve).  
Nos repartimos el trabajo así: Valentín se encargó de simulador.h, disco.c y mecanismos.c (el disco, los tres mecanismos y los accesos) y Gustavo de simulador.c, entrada.c, estadisticas.c y las pruebas (el reloj de la simulación, el Ctrl+C, la entrada de datos y las estadísticas). Cada uno subió su parte con sus propios commits.  
Nos apoyamos en la IA para aprender y para resolver partes que solos nos habrían tomado mucho más tiempo. Esto no quiere decir que le pedimos el trabajo, sino que nos diera una solución para analizarla, entenderla y decidir si incluirla o no.  
Qué hicimos nosotros:  
- Decidimos cómo repartirnos el trabajo y subimos cada parte por etapas.  
- Revisamos la primera versión del código y pedimos que se simplificara. Después grabamos el video, lo revisamos y hicimos cambios hasta que nos gustó.  
- Revisamos el código, corrimos las pruebas en nuestros computadores, probamos el Ctrl+C y los tres mecanismos, y leímos y entendimos la gran mayoría de las funciones (no nos las sabemos de memoria).  
- Cada uno preparó la explicación de su parte y después nos la explicamos entre los dos.  
Revisamos el código entregado y nos hacemos responsables de su contenido. Podemos explicar su funcionamiento en una defensa oral.
