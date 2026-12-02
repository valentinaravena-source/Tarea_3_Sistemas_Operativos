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

echo "== Las cuentas"
malo=0
for m in contigua enlazada indexada; do
    ./simulador 3 2 $m 5 150 11 0 > $salida
    creados=$(numero_de "creados:")
    eliminados=$(numero_de "eliminados:")
    quedaron=$(numero_de "quedaron en el disco:")
    [ $((creados - eliminados)) -eq "$quedaron" ] || malo=1
    [ $(($(wc -l < registro_fragmentacion.txt) - 1)) -eq $((creados + eliminados)) ] || malo=1
done
[ $malo -eq 0 ]
revisar "creados menos eliminados son los que quedan, y el registro tiene una linea por cambio" $?
# rehace la cuenta de la fragmentacion en cada linea: (libres - hueco mayor) / libres
./simulador 1 4 contigua 8 60 1 0 > $salida
awk -F'[:,%]' '/fragmentacion externa:/ && /libres:/ {
    vistos++
    libres = $2 + 0; mayor = $6 + 0; frag = $8 + 0
    esperada = 0
    if (libres > 0) { esperada = 100 * (libres - mayor) / libres }
    dif = esperada - frag
    if (dif < 0) { dif = -dif }
    if (dif > 0.06) { malo = 1 }
} END { if (vistos == 0) { malo = 1 } exit malo }' $salida
revisar "la fragmentacion externa es (libres - hueco mayor) / libres en todas las mediciones" $?

./simulador 2 4 contigua 8 60 42 0 > $salida
./simulador 2 4 contigua 8 60 42 0 > pruebas/salida_temporal2.txt
cmp -s $salida pruebas/salida_temporal2.txt
revisar "con la misma semilla sale exactamente lo mismo" $?
rm -f pruebas/salida_temporal2.txt

echo "== Casos borde"
./simulador 1 4 contigua 2000 3000 1 0 > $salida
[ $? -eq 0 ] && grep -q "creados: 0" $salida
revisar "archivos mas grandes que el disco: termina al tiro sin caerse" $?
./simulador 1 4 contigua 1024 1024 1 0 > $salida
grep -q "bloques ocupados: 256 de 256 (100.0 %)" $salida
revisar "un archivo del tamano exacto del disco: queda 100 % ocupado" $?
./simulador 1 1024 indexada 1 1 1 0 > $salida
[ $? -eq 0 ] && grep -q " 1 bloques en total" $salida && grep -q "creados: 0" $salida
revisar "disco de un solo bloque con indexada: no cabe ni el indice" $?
./simulador 1 3 enlazada 5 20 1 0 > $salida
grep -q " 341 bloques en total" $salida && grep -q "el mapa calza" $salida
revisar "1 MB en bloques de 3 KB: 341 bloques y lo que sobra no se usa" $?
./simulador 1 1 contigua 1 1 1 0 > $salida
grep -q "el mapa calza" $salida
revisar "archivos de un solo bloque" $?

echo "== Errores en los argumentos"
probar_error() {
    ./simulador "$@" > /dev/null
    [ $? -eq 1 ]
}
probar_error 1 4;                             revisar "faltan argumentos" $?
probar_error 1 4 contigua 8 60 1 0 9;         revisar "sobran argumentos" $?
probar_error abc 4 contigua 8 60;             revisar "el disco no es un numero" $?
probar_error 0 4 contigua 8 60;               revisar "disco de 0 MB" $?
probar_error 1 -4 contigua 8 60;              revisar "bloque negativo" $?
probar_error 1 4k contigua 8 60;              revisar "numero con letras pegadas" $?
probar_error 1 4 fat32 8 60;                  revisar "mecanismo que no existe" $?
probar_error 1 4 contigua 60 8;               revisar "minimo mayor que el maximo" $?
probar_error 1 2048 contigua 8 60;            revisar "bloque mas grande que el disco" $?
probar_error 100000 1 contigua 8 60;          revisar "disco con demasiados bloques" $?
probar_error 1 4 contigua 8 60 1 -3;          revisar "ms_por_segundo negativo" $?
probar_error 99999999999999999999 4 contigua 8 60; revisar "numero gigante" $?

echo "== Teclado y Ctrl+C (estas van en tiempo real, demoran unos segundos)"
./simulador < pruebas/teclado_incompleto.txt > $salida
[ $? -eq 1 ] && grep -q "No se ingresaron todos los datos" $salida
revisar "teclado: si faltan respuestas termina con codigo 1" $?

./simulador < pruebas/teclado_bueno.txt > $salida &
pid=$!
sleep 3
kill -INT $pid
wait $pid
codigo=$?
grep -q "Disco de 1 MB con bloques de 4 KB, 256 bloques en total" $salida && grep -q "CREAR archivo 1" $salida
revisar "teclado: lee los datos y parte la simulacion" $?
[ $codigo -eq 130 ] && grep -q "se detuvo con Ctrl+C" $salida && grep -q "ESTADISTICAS FINALES" $salida
revisar "Ctrl+C: muestra las estadisticas y sale con codigo 130" $?

./simulador < pruebas/teclado_con_errores.txt > $salida &
pid=$!
sleep 3
kill -INT $pid
wait $pid
[ "$(grep -c "eso no sirve" $salida)" -eq 5 ] && grep -q "Mecanismo: enlazada" $salida
revisar "teclado: las respuestas malas se vuelven a preguntar" $?

./simulador 1 4 indexada 8 60 > $salida &
pid=$!
sleep 5
kill -INT $pid
wait $pid
[ "$(grep -c "\] CREAR" $salida)" -eq 2 ]
revisar "tiempo real: en 5 segundos se crean 2 archivos" $?

sleep 10 | ./simulador > $salida &
pid=$!
sleep 1
kill -INT $pid
wait $pid
codigo=$?
[ $codigo -eq 130 ] && grep -q "No se ingresaron todos los datos" $salida
revisar "Ctrl+C mientras pregunta los datos: no se queda pegado" $?

echo "== Estres"
malo=0
for m in contigua enlazada indexada; do
    ./simulador 4096 4 $m 100 20000 1 0 > $salida
    [ $? -eq 0 ] && grep -q "el mapa calza" $salida || malo=1
done
[ $malo -eq 0 ]
revisar "disco de 4 GB con mas de un millon de bloques, los 3 mecanismos" $?
./simulador 64 1 enlazada 1 8 1 0 > $salida
grep -q "el mapa calza" $salida && [ "$(numero_de "creados:")" -gt 10000 ]
revisar "mas de 10.000 archivos chicos" $?
malo=0
for s in $(seq 1 30); do
    for m in contigua enlazada indexada; do
        ./simulador 2 1 $m 1 120 $s 0 > $salida
        [ $? -eq 0 ] && grep -q "el mapa calza" $salida || malo=1
    done
done
[ $malo -eq 0 ]
revisar "90 corridas con semillas distintas, el mapa siempre calza" $?

if command -v valgrind > /dev/null; then
    echo "== Fugas de memoria con valgrind"
    for m in contigua enlazada indexada; do
        valgrind --leak-check=full ./simulador 2 1 $m 1 120 5 0 > /dev/null 2> $salida
        grep -q "All heap blocks were freed" $salida && grep -q "ERROR SUMMARY: 0 errors" $salida
        revisar "valgrind $m: 0 fugas y 0 errores" $?
    done
    valgrind --leak-check=full ./simulador 1 4 enlazada 8 60 > /dev/null 2> $salida &
    pid=$!
    sleep 6
    kill -INT $pid
    wait $pid
    grep -q "All heap blocks were freed" $salida && grep -q "ERROR SUMMARY: 0 errors" $salida
    revisar "valgrind con Ctrl+C: 0 fugas" $?
else
    echo "(valgrind no esta instalado, se instala con sudo apt install valgrind)"
fi

if make -s simulador_asan 2> /dev/null; then
    echo "== Errores de memoria con AddressSanitizer"
    malo=0
    for m in contigua enlazada indexada; do
        ./simulador_asan 2 1 $m 1 120 5 0 > /dev/null 2> $salida
        [ $? -eq 0 ] && [ ! -s $salida ] || malo=1
    done
    [ $malo -eq 0 ]
    revisar "AddressSanitizer: 0 errores en los 3 mecanismos" $?
fi

rm -f $salida
echo
echo "Pasaron: $pasaron   Fallaron: $fallaron"
