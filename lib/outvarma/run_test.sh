#!/bin/sh
# run_test.sh -- lib/outvarma contra salidas DE VERDAD de drvarma.
#
#   sh lib/outvarma/run_test.sh [DRVARMA]
#
# Pide a drvarma, con los .pre de Jenkins y Alavi (datos/, los del ejemplo
# jenkins_alavi de sima), las cinco salidas que lee test_outvarma.c y le
# pasa la carpeta. Lo corre la bateria de drvarma (engines/drvarma/tests/
# run_tests.sh): si el formato del .out cambia, se sabe el mismo dia.
set -u
AQUI=$(cd "$(dirname "$0")" && pwd)
LIB=$(cd "$AQUI/.." && pwd)
BIN=${1:-$LIB/../engines/drvarma/bin/drvarma}
CC=${CC:-cc}
[ -x "$BIN" ] || [ -x "$BIN.exe" ] || { echo "no encuentro $BIN (make -C engines/drvarma)"; exit 2; }
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT

$CC -O2 -Wall -Wextra -I"$AQUI" -I"$LIB/outdiag" \
    "$AQUI/test_outvarma.c" "$AQUI/outvarma.c" "$LIB/outdiag/outdiag.c" \
    -o "$W/test_outvarma" -lm || exit 1

cp "$AQUI/datos/MUSKRAT_m03.pre" "$AQUI/datos/MINK_m02.pre" "$W/"
# Un .pre retocado (el primer AR de MUSKRAT) ya no es un optimo: un .inp.
sed 's/^0\.6522 1$/0.3000 1/' "$W/MUSKRAT_m03.pre" > "$W/MUSKX.inp"
cmp -s "$W/MUSKRAT_m03.pre" "$W/MUSKX.inp" && { echo "FALLA: no se pudo retocar el .pre"; exit 1; }

cd "$W" || exit 1
M=MUSKRAT_m03.pre; K=MINK_m02.pre
corre() {   # corre NOMBRE ARGS...
    n=$1; shift
    "$BIN" "$@" -o "$n" > "$n.log" 2>&1
    rc=$?
    [ $rc -eq 0 ] || { echo "FALLA: drvarma $* -o $n salio con $rc"; tail -5 "$n.log"; exit 1; }
}
corre puerta $M $K 0 0 -diagcov
corre ar2    $M $K 2 0 -forecast 10
corre rec    $M $K 2 0 -forecast 4 -estwin 48
corre pared  $M $K 1 1 -diagcov -links "MUSKRAT<-MINK"
corre noopt  MUSKX.inp $K 0 0 -diagcov
corre boot   $M $K 2 0 -irfboot 30
# La ruta V y la forma echelon (drvarma #210-#217).
corre rutav  $M $K 2 0 -route v -zero "phi_MINK[B^2],AR2[MINK<-MUSKRAT]"
corre ech    $M $K 0 0 -echelon 1,0
corre busca  $M $K 0 0 -echelon search
corre matrices $M $K 0 0 -matrices
MON=$LIB/../engines/drvarma/tests/escalera/data/monetario
cp "$MON/IPI_m07.pre" "$MON/IPC_m07.pre" "$MON/WTI_m03.pre" "$W/"
corre factor    IPI_m07.pre IPC_m07.pre 1 0 -route v -factortest
corre sinfactor IPC_m07.pre WTI_m03.pre 1 0 -route v -factortest
corre det       IPC_m07.pre WTI_m03.pre 1 0 -det interv
# drvarma BUG-0009: la puerta no puede evaluar el diagonal; sale con 5.
cp "$LIB/../engines/drvarma/bugs/BUG-0009-repro/"y[123].inp "$W/"
"$BIN" y1.inp y2.inp y3.inp 0 0 -o noeval > noeval.log 2>&1
rc=$?
[ $rc -eq 5 ] || { echo "FALLA: drvarma (BUG-0009) -o noeval salio con $rc, no con 5"; tail -5 noeval.log; exit 1; }

"$W/test_outvarma" "$W"
