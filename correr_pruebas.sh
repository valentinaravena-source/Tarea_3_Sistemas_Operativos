#!/bin/bash
# corre las pruebas de la tarea 3 y dice cuantas pasaron
# uso, desde la carpeta principal:  bash pruebas/correr_pruebas.sh
# casi todas usan 0 como ultimo argumento para que la simulacion corra de una sin esperar

cd "$(dirname "$0")/.." || exit 1
make -s simulador || exit 1

pasaron=0
fallaron=0
salida=pruebas/salida_temporal.txt

revisar() {
    if [ "$2" -eq 0 ]; then
        echo "  OK    $1"
        pasaron=$((pasaron + 1))
    else
        echo "  FALLO $1"
        fallaron=$((fallaron + 1))
    fi
}

# el numero que aparece despues de un texto, por ejemplo despues de creados:
numero_de() {
    grep -m1 "$1" "$salida" | sed -E "s/.*$1 *([0-9]+).*/\1/"
}

echo "== Los tres mecanismos"
for m in contigua enlazada indexada; do
    ./simulador 1 4 $m 8 60 7 0 > $salida
    [ $? -eq 0 ] && grep -q "ESTADISTICAS FINALES" $salida && grep -q "el mapa calza" $salida
    revisar "$m termina solo, muestra las estadisticas y el mapa calza con los archivos" $?
done

echo "== Tiempos"
./simulador 2 4 enlazada 8 60 7 0 > $salida
grep "\] CREAR" $salida | head -3 | grep -q "\[   6 s\]"
revisar "se crea un archivo en los segundos 2, 4 y 6" $?
[ "$(grep "\] ELIMINAR" $salida | head -1 | cut -c1-8)" = "[  30 s]" ] && [ "$(grep "\] ELIMINAR" $salida | sed -n 2p | cut -c1-8)" = "[  35 s]" ]
revisar "se elimina un archivo en el segundo 30 y despues en el 35" $?
[ "$(grep "\] ACCESO" $salida | head -1 | cut -c1-8)" = "[  30 s]" ] && [ "$(grep "\] ACCESO" $salida | sed -n 2p | cut -c1-8)" = "[  35 s]" ]
revisar "se accede a un archivo en el segundo 30 y despues en el 35" $?
grep -q "bloque fisico [0-9]*, accesos necesarios: [0-9]*" $salida
revisar "el acceso muestra el bloque fisico y los accesos" $?

echo "== Punteros y bloques indice"
./simulador 1 4 contigua 8 8 1 0 > $salida
grep -q "archivo 1 de 8 KB, necesita 2 bloques" $salida
revisar "contigua: 8 KB en bloques de 4 KB son 2 bloques" $?
./simulador 1 4 enlazada 8 8 1 0 > $salida
grep -q "archivo 1 de 8 KB, necesita 3 bloques" $salida
revisar "enlazada: 8 KB son 3 bloques porque cada bloque pierde 4 bytes en el puntero" $?
./simulador 1 4 indexada 8 8 1 0 > $salida
grep -q "archivo 1 de 8 KB, necesita 3 bloques (2 de datos y 1 de indice)" $salida
revisar "indexada: 8 KB son 2 bloques de datos y 1 bloque indice" $?
./simulador 2 1 indexada 300 300 1 0 > $salida
grep -q "necesita 302 bloques (300 de datos y 2 de indice)" $salida
revisar "indexada: un archivo que no cabe en un bloque indice usa 2" $?

echo "== Cantidad de accesos"
./simulador 4 4 contigua 8 200 3 0 > $salida
grep -q "promedio de accesos para encontrar un bloque: 1.00" $salida
revisar "contigua: siempre 1 acceso" $?
./simulador 4 4 indexada 8 200 3 0 > $salida
grep -q "promedio de accesos para encontrar un bloque: 2.00" $salida
revisar "indexada con un indice: siempre 2 accesos" $?
./simulador 20 1 indexada 300 900 3 0 > $salida
grep -q "accesos necesarios: 3" $salida
revisar "indexada con varios indices: hay accesos de 3" $?
./simulador 4 4 enlazada 8 200 3 0 > $salida
grep -q "accesos necesarios: [2-9]" $salida
revisar "enlazada: hay que leer varios bloques para llegar" $?
./simulador 1 4 enlazada 60 60 2 0 > $salida
# saca el numero del bloque de cada acceso y revisa que los accesos sean ese numero mas uno
awk '/es el bloque/ { sub(/.*es el bloque /, ""); n = $1 + 0 } /accesos necesarios/ { vistos++; if ($NF + 0 != n + 1) { malo = 1 } } END { if (vistos == 0) { malo = 1 } exit malo }' $salida
revisar "enlazada: los accesos son siempre el numero del bloque mas uno" $?

echo "== Como termina"
./simulador 1 4 contigua 8 60 1 0 > $salida
grep -q "el hueco mas grande es de" $salida && grep -q "la fragmentacion externa no deja" $salida
revisar "contigua con archivos de distinto tamano: termina por fragmentacion" $?
./simulador 1 4 contigua 30 30 3 0 > $salida
grep -q "quedan solo" $salida && grep -q "no hay espacio suficiente" $salida
revisar "contigua con archivos del mismo tamano: termina por falta de espacio" $?
malo=0
for s in 1 2 3 4 5 6 7 8 9 10; do
    for m in enlazada indexada; do
        ./simulador 1 4 $m 8 60 $s 0 > $salida
        grep -q "la fragmentacion externa no deja" $salida && malo=1
    done
done
[ $malo -eq 0 ]
revisar "enlazada e indexada nunca terminan por fragmentacion, 20 corridas" $?

