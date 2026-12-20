# Fallos conocidos — fuf

## BUG-0004 — con un horizonte menor que la frecuencia fuf revienta (ARREGLADO)

**Encontrado:** 2026-12-20, al repasar el hallazgo 5 de la prueba de uso de
atsw (art-python, `docs/ESTUDIO-prueba-de-uso.md`): `fue -f 6` sobre el `.pre`
de un paseo aleatorio mensual, y fuf sobre lo que escribe.
**Arreglado:** 2026-12-20. `repro.py` sale con 0.

### Síntoma

Con datos mensuales y un horizonte L de 1 a 10, fuf termina en «Segmentation
fault» y no escribe el `.out`. Con L = 11 sale con 0, pero leyendo memoria
ajena. El porte (fue-python, `forecast.py`, que acota el bucle a
`min(freq, L + 1)`) no tiene el defecto.

### Causa

Dos bucles de `src/usfo.c` recorren un año entero en vectores dimensionados
hasta L: en `forecast` ([7]), los pesos ψ de la serie d4 para
`l = 0 … f−1` (`psi1`, `psi3`: de 0 a L); en `point_forecast`, la previsión
de la serie d4 para `j = 1 … freq` (`f1`, `f3`: de 1 a L). Valgrind lo deja en
`usfo.c:281` y `usfo.c:348`.

### Arreglo

Los dos bucles se acotan también por L. Con L ≥ freq no cambia nada: los 15
casos de la batería salen idénticos byte a byte. Con L < freq, la tabla de
previsión es la del porte (comparada con L = 6).

### Reproducción

`bugs/BUG-0004-repro/repro.py`: `fue -f L` sobre el IPC de
`docs/ejemplos/politica_monetaria` con L = 1 … 11, y fuf sobre lo que escribe.
Salía con 1 mientras fuf no terminara bien en todos. La batería lleva el caso
`IPC_m01_L6` (L = 6).

## BUG-0001 — con λ = 1 la tabla de previsión sale ×100, salvo el nivel (ARREGLADO)

**Encontrado:** 2026-10-17, al planear el gestor de previsiones
(`docs/DISENO-gestor-previsiones.md`), que va a leer la columna ERR.
**Revisado:** 2026-11-13. La primera versión de este fallo decía dos cosas, y
una era falsa (abajo).
**Arreglado:** 2026-11-15, con el BUG-0002 y el BUG-0003 (la tabla, entera):
vs = 100/refactor en logaritmos y 1/refactor si no, la convención de drvarma y
drvec. `repro.py` sale con 0.

### Síntoma

`forecast_table_acii` (`src/usfo.c`) multiplica por 100 las variaciones, sus
desviaciones típicas, la del nivel y ERR. En logaritmos eso las pasa a
porcentaje, que es lo que se quiere. **En niveles (λ = 1) las deja cien veces
más grandes** que en las unidades de la serie. Solo el nivel sale bien.

En `CPI_USA_model_AR`, con el `.fuf.inp` que escribe fue (`fue x -f 24`):

- el índice pasa de 257.208 a 256.974 (−0.234) y la variación dice **−23.4**;
- la d.t. de la primera previsión del nivel es σ = √3148/100 = 0.56 y la
  tabla dice **56.1**;
- ERR va en la misma escala ×100, coherente con esa d.t.

### Lo que no era

La primera versión decía también que, en logaritmos, ERR no estaba en la
escala de σ (`IPC_ES_m01_ar1`: σ = 0.25 y ERR llegaba a 100.4). No es de fuf.
Los `.fuf.inp` con los que se vio (los de `tests/corpus` y
`conformidad/corpus`) llevan **factor de reescalado 1** con parámetros y
varianza estimados con **100**, el de su `.inp` de fue. Con ese fichero la
previsión del IPC cae de 104 a 38 en un mes. El fue de hoy escribe el factor
bien (100), y con él ERR no pasa de 0.74 con σ = 0.25 %. Esos ficheros del
corpus no se tocan: son la línea base byte a byte de la batería, no un
modelo que haya que creerse.

### Por qué importa

El gestor de previsiones lee los errores de los motores en vez de calcularlos
(decisión del analista). Con una serie en niveles leería las d.t. y ERR cien
veces más grandes.

### Reproducción

`bugs/BUG-0001-repro/repro.py`, con los dos `.fuf.inp` escritos por fue desde
`conformidad/corpus`. Sale con 1 mientras, en niveles, la variación no sea la
diferencia de niveles o la d.t. de la primera previsión no sea σ. En
logaritmos (`IPC_ES_m01_ar1`) comprueba que la tabla sale bien, como control.

## BUG-0002 — la tabla de previsión escribe los campos pegados (ARREGLADO)

**Encontrado:** 2026-11-12, en la fase P2 de la previsión (`docs/TODO.md`),
al llevar a drtran el formato de esta tabla. Apuntado el 2026-11-13.
**Arreglado:** 2026-11-15: el diseño de drtran, drvarma y drvec, con un espacio
garantizado entre campos (`%11.4f`, `%9.4f`, `%8.4f`, separados). La tabla de
los cuatro motores es la misma. Las 14 salidas de referencia de `tests/golden`
cambian solo en la tabla (todo lo demás, byte a byte igual), y se han
regenerado. `repro.py` sale con 0.

### Síntoma

`forecast_table_acii` (`src/usfo.c`) escribe los campos con anchos fijos y sin
separador (`" %2d/%4d"`, `"%9.4f%7.4f%8.4f%8.4f%9.4f%7.4f"`). Un número que no
cabe en su ancho se come el espacio y se junta con el de al lado:

- un nivel de 1000 o más, con la fecha: `  1/20201990.3293 0.2323 …`;
- una desviación típica de 10 o más, con el campo anterior:
  `  1/2022  66.34572092.7726-4150.4301…` (`IPC_FR_model.fuf` del corpus).

### Por qué importa

La tabla se lee mal a ojo y no se puede leer a máquina partiendo por espacios,
que es como la leen `lib/outfcst` y el gestor de previsiones. Con el nivel en
miles (un PIB, un índice en base 1000) pasa en todas las filas.

En el corpus de `tests/` ya se ve en 24 de las 49 filas de siete salidas de
referencia, pero en todas las desviaciones pasan de 10 por el ×100 de λ = 1
(BUG-0001) o por un `.fuf.inp` con el factor de reescalado mal puesto. El
repro no depende de ninguno de los dos.

### Lo que no se hace

fuf funciona y no se toca sin decidirlo («no tocar lo que funciona»).
drtran y drvarma, que escriben ya esta tabla, dejan un espacio entre campos y
no lo heredan. Arreglarlo cambia las salidas de referencia de fuf.

### Reproducción

`bugs/BUG-0002-repro/repro.py`: corre fuf sobre `forecast_D.1` del corpus
(logaritmos, d = 1), cuya tabla sale bien, y sobre la misma serie por 20, con
niveles de unos 2000. En logaritmos el modelo de las diferencias es el mismo;
solo cambia el ancho del nivel. Sale con 1 mientras alguna fila no se parta en
fecha y sus campos.

## BUG-0003 — con una serie anual no hay tabla de previsión (ARREGLADO)

**Encontrado:** 2026-11-15, al escribir `atsw-cli prever` para el asistente,
con el visón de Jenkins y Alavi (`docs/ejemplos/jenkins_alavi`, MINK/m01).
**Arreglado:** 2026-11-15, con el BUG-0001 y el BUG-0002. `repro.py` sale con 0.

### Síntoma

`forecast_table_acii` (`src/usfo.c`) solo escribía la tabla con `freq > 1`, o
la propia de una Box-Cox negativa. Una serie anual en niveles o en logaritmos
se quedaba sin FORECAST REPORT en el `.out`: los números solo salían en la
tabla LaTeX y en el PDF. El porte de Python (fue-python,
`report._fuf_section_forecast_table`) sí la escribe.

### Arreglo

La tabla de siempre se escribe con `freq > 1 || boxlam >= 0`. Con un periodo
por año, la fecha es el año («1912», y «FORECAST ORIGIN : 1911») y las
columnas anuales van con «-»: repetirían las del periodo. Con una Box-Cox
negativa sigue su tabla propia, sin cambios.

### Reproducción

`bugs/BUG-0003-repro/repro.py`: `fue -f` sobre el `.pre` de MINK/m01 y fuf
sobre lo que escribe. Salía con 1 mientras el `.out` no trajera la tabla.

