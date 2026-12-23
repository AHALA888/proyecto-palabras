#! /bin/bash
exec > >(tee resultados/resultado_total.txt >(grep -E "Ejecutando|T_" > resultados/resultados_tiempos.txt)) 2>&1

echo "Ejecutando en serie:"
./compilados/grupopal datos/vecpal.dat datos/campos.dat

for s in static dynamic,1 dynamic,16 guided; do
  export OMP_SCHEDULE=$s
  for h in 2 4 8 16 32; do
    echo "Ejecutando con $h hilos:  en reparto $s"
    export OMP_NUM_THREADS=$h
    ./compilados/grupopal_p datos/vecpal.dat datos/campos.dat
  done

done