/* matrices.h -- -matrices: la identificacion por matrices (Jenkins y Alavi
   1981; Tiao y Box 1981) sobre las series estacionarias de la puerta. */
#ifndef DRVARMA_MATRICES_H
#define DRVARMA_MATRICES_H

#include <stdio.h>

#define ESC_NAMELEN_M 32

/* w[t][j], t = 0..n-1, j = 0..m-1 (sin centrar). K retardos; S_k(q) para
   q = 1..qmax. Escribe el bloque en stdout y en out. 0 bien; 1 si la
   muestra no da.                                                        */
int tb_matrices(FILE *out, double **w, int n, int m, char names[][ESC_NAMELEN_M], int K, int qmax);

#endif
