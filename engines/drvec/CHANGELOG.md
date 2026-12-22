# Changelog — drvec

Los informes completos están en [`docs/DEVELOPMENT_RECORD.md`](docs/DEVELOPMENT_RECORD.md)
(qué se probó y qué se refutó) y en [`docs/HOMOLOGATION.md`](docs/HOMOLOGATION.md)
(las mediciones). Los defectos, en [`docs/BUGS.md`](docs/BUGS.md). Etiquetas de
publicación: `v*`.

## 0.14 — sin publicar

### Corregido — el defecto `-m 1` vuelve a ser la verosimilitud exacta

- drvec heredó de drvarma 0.4.1 la línea `xitol = (met == 2) ? -1e-3 : 1e-3`,
  invertida desde la primera versión: el diseño (y fue, `eml`/`aml`) hace de
  1 la exacta y de 2 la aproximada, pero `-m 1` truncaba la secuencia ξ en
  1e-3. El BUG-47 corrigió las etiquetas en lugar del código; se deshace.
  Ahora `-m 1`, el defecto, es la exacta, y `-m 2` la aproximada. Son 18
  puntos de evaluación, más la σ² del `.pre` univariante (`drvec.c:3730`),
  que se evaluaba siempre truncada y ahora sigue a `-m` como fue.
- Cabecera del `.out`: «Exact Unconditional Maximum Likelihood, Algorithm AS
  311 (Mauricio 1997)» por defecto; «Approximate …, xi sequence truncated at
  1e-3 (-m 2)» con `-m 2`. Ningún lector la interpreta.
- Lo que se mueve (old → new, logelf), sobre el conjunto golden:

  | caso | antes | ahora | raíz MA mínima |
  |---|---|---|---|
  | `matri` (interior, converge limpio) | 2.55535 | 2.55452 | 1.76 |
  | `-marow` (`-case 1/2/3`) | | −7e-4 a −4e-3 | interior |
  | `fixb2`, `weakex`, `diag` | | 6e-6, 6e-5, 2e-5 | |
  | `base2`, `mafree`, `fdhess`, `forecast`, `multistart` | 6.47862 | 5.91893 | 0.99995, el muro |
  | `base3` | 6.99946 | 6.46188 | el muro |
  | `case1` | 3.68564 | 3.01277 | el muro |
  | `warma` | −13.73665 | −19.16415 | el muro |
  | `m3` | −471.81718 | −472.39741 | el muro |
  | `estwin` | 14.34755 | 15.08626 | el muro |
  | `q0`, `rank0`, `rank2`, `mawarma`, `r0` | sin cambio | | |

  Con una raíz MA en el muro nunca se trunca (las raíces en 0.99995 hacen
  decaer ξ más despacio que n): la logL antigua de esos casos también era
  exacta, y lo que cambia es el CAMINO del optimizador, que sí truncaba en los
  puntos intermedios. En cuatro de esos cinco el camino aproximado acababa más
  alto. Es el comportamiento conocido del optimizador en el muro del MA; la
  escalera no invierte ni restringe el MA en el multivariante (BUG-0030, A2).
- Milan `-specs` (BUG-49): con la exacta `matri` converge por el gradiente con
  módulo 1.00030, por encima del umbral 1.0001, y el χ² sale; la prueba de la
  guarda pasa a correr con `-m 2`, donde `matri` sigue parando en el muro.
- `tests/golden/hashes.txt` regenerado; la batería, con los valores nuevos.

### El banco de previsión, vuelto a medir tras BUG-68 (HOMOLOGATION §4y)

- Con `q = 0` no se mueve ningún número. Con `q = 1` y la clase MA libre, el
  VEC gana a su peldaño diagonal en 4/9, 4/9, 3/9 y 3/9 de los casos
  (h = 1 a 4); con la evaluación anterior salía 6/9, 6/9, 6/9 y 5/9. Con
  `-marow`, 1/9. El texto de §4t no se ha revisado.
- `tools/forecast_vs_univariate.py` había dejado de medir: no encontraba el
  tamaño de la muestra en el `.out`, saltaba los nueve casos e imprimía
  «VEC wins 0/0». Arreglado, y la batería comprueba que encuentra sus casos.

### `-O g`: el origen del informe de previsión

- El informe de `-f H` salía siempre del final de la muestra de estimación.
  `-O g` pone su origen en la observación `g` del `.inp`, y `-O -1` en el
  final actual de los datos, con los parámetros y la σ² de la estimación y
  los residuos calculados con los datos cortados en el origen. Es la misma
  opción, con la misma semántica, que en drtran y drvarma.
- Con `-estwin E -O -1` es el seguimiento: observaciones nuevas, el mismo
  modelo, sus errores a un paso en la columna ERR y la previsión desde el
  último dato. Sin `-O` no cambia nada.
### BUG-68: la evaluación fuera de muestra veía los datos posteriores a cada origen

- `-estwin E -f H` obtenía los residuos en UNA pasada de `elf` sobre toda la
  muestra, con los parámetros de la ventana. El residuo exacto en el origen
  depende de los datos posteriores, también de los que se iban a puntuar, así
  que los errores publicados eran demasiado pequeños: en visón-rata
  almizclera, un RMSE entre un 5 % y un 17 % menor en la serie no
  estacionaria. La vara de medir (el sistema diagonal, que puntúa drvarma)
  corta los datos en cada origen: el VEC se medía con ventaja.
- Ahora `Ybar` y los residuos se rehacen en cada origen con los datos
  cortados ahí y los parámetros fijos, como en drtran y drvarma. **Cambian
  `<base>.recursive` y el resumen de la evaluación**; el ajuste, `-f` y lo
  demás no cambian.
- Solo muerde con parte MA (q > 0): con q = 0 la recursión no lee residuos
  y las dos evaluaciones dan lo mismo.

### La tabla de previsión de fuf en el `.out`

- `-f H` escribe, después de su tabla, el FORECAST REPORT de fuf por serie,
  como drvarma y drtran (fase P6 de atsw-gui): las `H+1` últimas
  observaciones con su variación y su error a un paso (ERR), y las `H`
  previsiones con la d.t. del nivel, de la variación del periodo y de la
  anual. Las dos d.t. nuevas salen de las mismas `G_m` que la banda del nivel
  (`G_m − G_{m−k}`); ERR es `G_0 a_t`. `docs/FORECAST.md` §5.
- Ni la tabla de antes ni el `.forecast` cambian: el `.out` de `forecast` y de
  `estwin` solo gana líneas (48 y 40), y se recapturan sus dos hashes.
- `run_tests.sh` §8af: una tabla por serie y las identidades con la banda.
  Las comprobaciones que leían el `.out` desde «Forecast» hasta el final
  paran en «FORECAST REPORT».
- El porte a Python no la tiene todavía.

### El contraste de rango con `-trend` (caso 4), calibrado por bootstrap

- `-trend -lrtest` ya no se rechaza en el caso 3 / `-case pre`. Cada rango
  r ≥ 1 se ajusta con sus r pendientes de W, y el rango 0 sin ninguna. No hay
  tablas: el `.out` imprime «(no values)», como en el caso 3, y una nota dice
  que lo calibra `-bootstrap N`.
- El generador del bootstrap lleva la tendencia: `simulate_h0` suma a cada W
  su `d·(t − t_c)`, con la misma t y la misma t_c que el cast. Medido: en las
  muestras simuladas de `trend4.inp` la pendiente de W es 0.0712 de media (sd
  0.010, 20 muestras), frente a la ajustada de 0.0721.
- Tamaño medido con `tools/mc_trend4.py` (M = 3, rango verdadero 1, d = 0.05,
  T = 150, B = 99, 100 réplicas): el contraste del rango verdadero rechaza el
  4 %, el 3 % y el 2 % a niveles del 10, el 5 y el 1 %, algo conservador como
  en el caso 2. Con los mismos datos ajustados sin la tendencia (`-case 3`)
  rechaza el 18 %, el 5 % y el 0 %. La potencia frente a r = 0 es del 100 %
  en los dos. HOMOLOGATION §4x.
- Datos nuevos `datasets/synthetic/trend4.inp` (`tools/sim/sim_trend4.py`),
  el caso `trendboot` de los goldens (`.out` y `.boot`) y una comprobación en
  `run_tests.sh` §6e. Los 36 hashes anteriores no se mueven.
- `-irfboot`, `-f` y los modos siguen rechazando `-trend`.

### BUG-64: el rango por encima del verdadero ya no se queda sin arranque

- `make_admissible` sólo podía escalar Λ, y un Λ con el ajuste del signo
  equivocado deja W explosivo a cualquier escala. Es lo que dan las semillas en
  un rango por encima del verdadero: el ajuste se daba por fallido y el
  contraste del rango perdía esa comparación. Ahora, si las tres escalas
  fallan, prueba un Λ admisible por construcción (`c·I` en las filas de Y1,
  c = 0.05). Actúa sobre todo arranque que antes se descartaba por no
  admisible, también cuando otros sobrevivían: en UKconsumption `2 0 2 -case 2`
  el arranque `johansen` vuelve a la búsqueda y llega a 573.9602 por gradiente,
  el óptimo que antes sólo daba `-multistart 30`, frente al 570.2297 de antes;
  el LR(1) de su `-lrtest` pasa de 25.51 a 32.98 (r = 2 se rechaza al 1 % en
  los dos casos). Los 36 hashes de `golden.sh` no se mueven; en
  `run_tests.sh` cambian esas dos referencias. Repro: `sh tests/repro/repro.sh
  64`; comprobación `[8ae]`.

### El bootstrap del rango comprueba que el modelo bajo H₀ es I(1, r)

- Antes de simular, `-bootstrap` comprueba lo que Cavaliere, Rahbek y Taylor
  (2012, Algoritmo 1, paso ii) comprueban: que `Ȳ` es estacionario y que la
  covarianza de largo plazo de `∇Y₂` tiene rango `M − r` (la condición (d) del
  estudio de Mauricio). Si falla, la comparación no da valores críticos y el
  `.out` dice qué condición falló. Cuando se cumple la salida no cambia: los 36
  goldens no se mueven.
- Con q = 0 se cumple por construcción; con MA y un rango nulo por debajo del
  verdadero el ajuste se acerca a perder una tendencia sin perderla, y eso no
  lo ve una comprobación binaria. Está medido en
  `docs/ESTUDIO_CRT_2026-10-24.md`, que reproduce además el Monte Carlo de CRT
  (`tools/mc_crt.py`).
- El bloque del bootstrap en el `.out` ya no dice que el contraste asintótico
  rechaza «seis veces» el nivel nominal y el bootstrap «cuatro»: esa medición
  (HOMOLOGATION §2.3, 2026-08-19) es anterior a BUG-24, 26, 27 y 50. Ahora da
  la del diseño de CRT: 11 % con las tablas y 4 % con el bootstrap a T = 50, y
  las tablas cerca del nominal a T = 100. Cambia `rankboot.out` (golden
  recapturado); lo mismo en USAGE, INFERENCE §8, GETTING_STARTED y una nota al
  principio de HOMOLOGATION §2.3, que se conserva como registro.

### `-gzero i j`: entradas de Γ(k) fijadas a cero (sin realimentación a corto plazo)

- `Γ_k[i][j] = 0` para todo k: la serie `j` no entra en el corto plazo de la
  ecuación `i`. Λ y F son los parámetros del propio VEC, así que un cero en F
  es un cero en Γ, en cualquier ecuación, también en las del bloque Y1. La
  máscara pasa por `f_free()`, el mismo predicado que ya usaba `-xsys`.
- Con `-alpha`/`-weakex` es la restricción del modelo condicional
  (exogeneidad débil y no realimentación). Se estima también el VEC libre y
  se informa del LR, con df = (p−1)·entradas + (M−sa)·r.
- En un sistema bivariante, `-gzero 1 2 -weakex 1` es exactamente `-xsys 1`
  (lo comprueba la batería, §6d2). Dos casos nuevos en los goldens (`gzero`,
  `gzeroa`); los 34 anteriores no se mueven.
- Origen: el rodaje de sima 0.2.0 con Martín Manjón y Treadway (1997),
  1985–2008: el modelo condicional R0T | (R30, R3) da LR 7.83, 8 df, p 0.45.

### BUG-63, cerrado: el `.boot` del bootstrap del rango se escribe réplica a réplica

- `bootstrap_rank` escribía cada réplica en `<base>.boot` sin vaciar el
  búfer: el fichero no recibía nada hasta llenar 4 KB (unas 160 réplicas) o
  hasta cerrarse. El `.boot` es también el progreso que leen drvec-python y
  sima mientras el C corre, y un contraste trivariante de una hora no se
  movía en `job_status` durante minutos. Ahora se vacía tras la cabecera y
  tras cada réplica. El contenido final es el mismo byte a byte (el golden
  `rankboot.boot` no se mueve). Repro: `sh tests/repro/repro.sh 63`.

## 0.13 — 2026-10-16

### BUG-40, cerrado: la componente determinista de un `.pre` es la de fue

- drvec restaba la componente determinista de un `.pre` con la recursión
  exacta de ω(B)/δ(B); fue la estima con ν(B) truncada en 40 retardos. Con un
  δ próximo a uno y más de 40 periodos tras el suceso, el `.pre` dejaba de ser
  el óptimo que fue había escrito. Ahora la copia del lector llama a
  `lib/fuedet`, el código de fue.c que comparten fue, fuf, drtran, drvarma y
  el paquete de Python de fue. La regla es la de fue en toda la suite, y fue
  no cambia.
- Ninguno de los 34 goldens se mueve: ninguno lleva un δ con más de 40
  periodos detrás. En los ficheros de drvec-python sí: `mmb40.mink.pre` mueve
  el logL de b40 en +0,47 y el LR de b40rank de 13,30 a 13,79 («reject H0 at
  10 %»). Es lo que hace falta para el oráculo nuevo del porte.
- La ruta `.pre`, `-interv` y `-xpre` cambian; las funciones de transferencia
  de `-xlink` siguen con la recursión exacta, sin truncar.
- `bin/pre_probe fichero.pre -det H` imprime la componente; la batería la
  compara con la regla de fue en `stepd2.pre` ([8ad]), y
  `tests/repro/repro.sh 40` la enseña.

### BUG-61, cerrado en 0.13 antes de su etiqueta: los generadores, de 64 bits en todas partes

- Los dos generadores de drvec, el del bootstrap (`boot_rng`, `boot_normal`)
  y el de las sacudidas de `-multistart`, guardaban su estado en un
  `unsigned long`. En Windows (LLP64) son 32 bits: la constante se truncaba,
  `>> 33` pasaba del ancho del tipo y gcc lo dejaba en 0, y el bucle de
  rechazo de `boot_normal` no terminaba nunca. Todo bootstrap (`-lrtest
  -bootstrap`, `-irfboot`, `-matest`, `-artest`) se colgaba. Lo encontró la
  rueda de Windows de drvec-python.
- Ahora es `uint64_t` (`<stdint.h>`) con constantes `ULL`. En Linux y macOS
  es el mismo tipo: la sección de código del binario es la misma byte a byte,
  los 34 goldens y la batería no se mueven.
- `tests/repro/repro.sh 61` compila los generadores como los ve Windows en
  cualquier máquina (`probes/probe_rng_width.c`). La CI de Windows corre un
  bootstrap corto que bloquea.

## 0.12 — 2026-10-11

### BUG-41 y BUG-42, cerrados, y la diagnosis multivariante compartida

- La búsqueda de línea devuelve el objetivo del punto que conserva, no el del
  intento rechazado (BUG-41, punto 2). Mueve la línea «Objective function» en la
  9.ª–10.ª cifra. `est` ya no pierde la estructura con un arranque inválido
  (punto 3).
- `chisq` sin tope en x > 1000 (BUG-42, punto 2). Hosking con gl = m²s − k
  (k = Λ + F + Θ libres, más los pesos de `-xlink`) y s = freq + 2; el
  Ljung-Box de cada residuo resta sus coeficientes propios; el Jarque-Bera de
  Lütkepohl con la raíz simétrica de Σ̂ (puntos 3 y 4). Todo en `lib/diagmv`,
  la misma para drvarma y drtran.

### `<base>.boot`: cada réplica del bootstrap de rango

Con `-lrtest -bootstrap N`, el `.out` da los percentiles y el p-valor, y
`<base>.boot` da cada réplica en el orden en que el generador la produjo: el
rango bajo H₀, el número, el estado (`ok`, `simfail` o `fitfail`) y la LR* con
17 cifras. Es lo que necesita una homologación réplica a réplica del porte. No
consume números del generador: el bootstrap da las mismas cifras que antes.

### Goldens de la superficie que lleva el porte

`tools/golden.sh` añade un caso por opción: `-fixb2row`, `-xpre`/`-xlink`,
`-xsys`, `-nodrift`, `-case pre`, `-trend`, `-irfboot` (y su `.irfboot`) y el
bootstrap de rango (y su `.boot`). Usan los ficheros de la batería, fijados en
`tests/fixtures` (`xrev.pre`, `minkmu.pre`, `xnet1.txt`).

## 0.11 — 2026-10-10

### `-irfboot N`: bandas de la IRF y la FEVD en niveles por bootstrap paramétrico

Se simulan N muestras del modelo ajustado (el generador del bootstrap del
rango) y cada una se **reestima como los datos**: mismo rango, mismas
restricciones y mismo arranque por ladder. Las respuestas y la descomposición
de cada réplica se calculan con la misma función que el informe
(`level_irf_R`, extraída de `level_irf_fevd` sin mover un byte del informe).
Bandas percentiles al 90 % y 95 %, resumen en el `.out` y la tabla completa en
`<base>.irfboot`. Generador determinista. 9 comprobaciones nuevas (366, todas
pasan; los 24 informes de referencia, idénticos).

### `-case pre`, `-nodrift i`, `-trend`: deterministas serie a serie y caso 4 (MEJORA-3)

`-nodrift i` fija a 0 la deriva de una serie dentro del caso 3; `-case pre` la
lee de los `.pre` (libre si y sólo si el univariante estima su media), de modo
que el escalón inferior del ladder reproduce exactamente los univariantes
también con derivas mixtas. `-trend` añade el caso 4: tendencia lineal en W
(restringida al espacio de cointegración), restada en el cast. Todos los
recorridos de la media pasan por `y2mu_free()`. Comprobado: fijar todas las
derivas reproduce el caso 2 (r = 0 y r = 1); el contrato del gate se cumple con
derivas mixtas; `-trend` anida el ajuste sin tendencia. En el trivariante de
Ecuador la PPA pasa de rechazarse (LR 6.21, p 0.013) a no rechazarse con caso 4
(LR 0.15, p 0.70). `-trend` aún no admite `-lrtest` ni `-f`. 11 comprobaciones
nuevas (357, todas pasan; los 24 informes de referencia, idénticos).

### `-xsys i`: entrada exógena empotrada en el sistema (MEJORA-2, fase 2)

El cast empotrado de drtran en el VEC, para entradas con el mismo operador que
las salidas (I(1)): la serie `i` es una más del sistema con su propio modelo,
fuertemente exógena — `α_i = 0` y ninguna otra serie en su fila de `Γ(k)` —, y
las filas de las salidas conservan la transferencia (su entrada en `β`, los
retardos en `Γ`, ω₀ en `Q`). Sin retro-pronóstico: la verosimilitud exacta
integra la pre-muestra. Se ajusta también el VEC libre y se informa el LR de
exogeneidad fuerte. La máscara de `Γ` pasa por un único predicado (`f_free`) que
usan todos los recorridos del vector. Con `-diagar` equivale exactamente a
`-weakex i`. Por ahora `q = 0`; se rechaza con `-alpha`/`-weakex`, `-xlink`,
`-warma` y los modos. 11 comprobaciones nuevas (346, todas pasan; los 24 informes
de referencia, idénticos byte a byte).

### `-xpre`/`-xlink`: entradas exógenas de transferencia en el VEC (MEJORA-2, fase 1)

Híbrido drtran–drvec: funciones de transferencia `ω(B)/δ(B)·Bᵇ` desde series
exógenas al **nivel** de las series del sistema, con el VEC como ruido (sintaxis
de red de drtran `OUT <- IN b r s`, `r ≤ 2`). Sigue el despacho de drtran: con
X congelada fuera del sistema y operadores distintos (BXE I(0) → GAP I(1)) el
cast es **por resta**, X se construye como en drtran (Box-Cox menos sus
deterministas) y la pre-muestra son las observaciones reales y después el
retro-pronóstico con el ARMA de X (`build_pre_sample`). Admite entradas I(1)
(su ganancia entra en la relación de cointegración); su cast empotrado (X como
serie débilmente exógena del VEC) queda en la MEJORA-2. Se ajusta primero el VEC
sin entradas; `ω = 0` lo reproduce al bit y el LR frente a él es el contraste.
Se rechaza con la ruta `.inp`, `-differenced`, `-warma`, caso 1, los modos,
`-f`, `-estwin`, `-writeinp`/`-writeres`. 14 comprobaciones nuevas (335 en
total, todas pasan; los informes de referencia no se mueven).

### `-fixb2row i v`: contrastes LR sobre una fila de β (MEJORA-1)

`-fixb2` fijaba todo `B₂` o nada. `-fixb2row i v` fija la fila `i` en `v` y
estima las demás; ajusta también el modelo libre (con la misma búsqueda) y da el
LR, χ² con (filas fijadas)·`r` g.l.; con `-alpha`/`-weakex`, el contraste
conjunto. El LR es invariante a la normalización y el Wald no: en el caso que lo
motivó (PPA en un trivariante de precios de Ecuador) el Wald da p = 0,041 o
0,155 según sobre qué serie se normalice, y el LR 6,2131573620 / 6,2131573621 en
las dos. Con `s = 1` coincide al dígito con `-fixb2 v`. Se rechaza con `-fixb2`,
`-warma` y los modos. 18 comprobaciones nuevas (321 en total, todas pasan; los
informes de referencia no se mueven).

### La escala de las series (BUG-43) y las clases MA restringidas en `-lrtest` (BUG-27)

`-lrtest` reescala internamente las series mal escaladas (el LR no cambia; las
logL se dan en unidades originales): rao7 en bruto da ya lo mismo que
reescalado. Un ajuste único avisa (`SCALE`) con el factor. Con una clase MA
restringida, `-lrtest` ya no compara con una tabla que no aplica.

### El ajuste con r = 0 parte de la escalera (BUG-50), y lo que eso cambia

El ajuste directo con r = 0 se quedaba en un óptimo local: en mink-muskrat,
logL −6,3311 desde todos los arranques, frente a −1,0494 subiendo desde la
puerta. `-lrtest` usaba ese L(0): LR(0→1) caso 2 25,62 → 15,06. La afirmación
de homologación «r = 1» para estos datos queda retirada; el bootstrap da
p = 0,475. Las réplicas del bootstrap se ajustan ahora igual que los datos.

### Opciones que se ignoraban y detalles del informe (BUG-45)

Combinaciones sin sentido se rechazan con código 2; `-name` en la ruta `.inp`;
prefijos separados; `-specs` con q = 0; etiquetas de raíces; bloque VEC de
`-warma` en el orden del `.inp`; `-rungs` desde el peldaño inferior; deriva en
la ecuación del caso 3.

### Previsiones en las unidades de cada serie (BUG-36)

En la ruta `.pre` (y con `-interv`) la previsión y la evaluación móvil se
quedaban en las unidades del sistema, `refactor·BoxCox(z) − det`, aunque el
fichero decía «unidades del .inp». Ahora vuelven a z como en drtran: senda
determinista sumada, refactor dividido y Box-Cox invertido, bandas transformadas
por sus extremos y s.e. por el método delta. `-f`/`-estwin` con `-differenced`
se rechazan.

### La evaluación univariante de una semilla `.pre` (BUG-38)

Una media fija se evaluaba como 0, los factores AR/MA anuales y de frecuencia
fija se perdían o se truncaban, y los factores `ifadf` se ignoraban. Afectaba a
la identidad de cruce, a la semilla de `Σ` y al certificado de optimalidad.
Comprobado contra la verosimilitud exacta de statsmodels.

### Las fechas de la muestra y de los residuos (BUG-37)

La cabecera y el diagnóstico de residuos fechaban la muestra desde la primera
observación cruda, un periodo antes de la primera estimada: todas las fechas del
diagnóstico (máximos, mínimos, atípicos) salían un periodo adelantadas.

### El lector `.pre` rechaza los ficheros mal formados (BUG-39)

`MAXSTR` valía 80 dentro del lector (el de `main.h`), así que una línea larga
desplazaba el fichero: un `.pre` con λ = 1 se leía con λ = 0. Ahora tiene su
propia longitud de línea, y un `ifadf` vacío, una línea de muestra incompleta o
una serie truncada o con `NA` dan error con mensaje en vez de un cuelgue o una
estimación con ceros.

### Combinaciones de opciones que caían o mentían (BUG-30, BUG-31)

`-warma` con `-alpha`/`-weakex` y `-differenced` con `-matest`/`-artest` se
rechazan con un mensaje que dice por qué. `-lrtest -fixb2 -bootstrap` con M ≥ 3
ya no cae: el bootstrap rehace el `B₂` fijo del rango bajo H0.

### `-m 2` es la ML exacta sin truncar, y la puerta certifica sin truncamiento (BUG-47)

`-m 2` se etiquetaba «Conditional (Approximate)» y sólo apaga el truncamiento de
la sucesión `ξ`: las dos son ML exacta, y la cabecera ya lo dice. La puerta
comparaba contra `xitol` como tolerancia y suspendía un par independiente
correcto con θ = 0,9/0,95 (hueco 1,8e-3); ahora evalúa los dos lados sin
truncar y exige 1e-6. Las estimaciones no cambian.

### La condición de rango es la del Teorema 3 (BUG-46)

`G` era `σ_min(Λ⊥′Θ(1)B⊥)`, más fuerte que el teorema: negaba rangos correctos
(el contraejemplo, 0,0017 → 0,262). Ahora es `σ_s(Λ⊥′Θ(1))`. Remedida en el
banco, ya no hay hueco que justifique el umbral 0,2: queda como convención, y el
informe distingue G = 0 («DENIES THE RANK») de G bajo el umbral («NEAR»). `-specs`
retiene además el χ² cuando un peldaño tiene una raíz MA en el círculo unidad
(BUG-49). Las estimaciones no cambian.

### El contraste de rango: la tabla del caso 1, y los LR negativos

- **BUG-24.** El caso 1 (sin término determinista) se leía contra la tabla de
  `urca` con `ecdet = "none"`, que aún ajusta una constante libre: 14,90 al 5 %
  con `M−r = 2` donde corresponde 11,22 (MacKinnon–Haug–Michelis, 1999). El
  tamaño al 5 % pasa del 1,0 % al 3,5 %.
- **BUG-26.** Un LR negativo ya no se anuncia como «un ajuste no convergió»: la
  verosimilitud exacta de `W` lleva su estado inicial estacionario y no está
  anidada en `Λ = 0`; bajo H0 queda ≈ log T por debajo de la de Johansen. Se lee
  como «H0 no rechazada» con su nota, y el `-bootstrap` conserva esas réplicas
  (antes tiraba ~40 % de la masa nula): tamaño 7 % al 5 %. La tabla lleva la
  advertencia de que es la del LR condicional.

### La escalera, como punto de partida por defecto

Con `r ≥ 1` el ajuste parte ahora de donde dice el convenio de la suite: la
**puerta** (`r = 0`, todo diagonal, certificada contra la suma de los
univariantes), los peldaños por debajo del rango cada uno desde el anterior, y el
cruce del rango por la ruta (B) — `Λ` y `B₂` perfilados con el resto sujeto al
óptimo de abajo —, que antes era la opción `-seedgate` y estaba descartada por una
medida hecha con BUG-32 dentro (sujetaba el óptimo de abajo en las coordenadas
equivocadas). `-noladder` vuelve al arranque frío; una semilla explícita también.
Los demás arranques de la búsqueda se siguen probando y la tabla dice cuál gana.

Medido: en Dinamarca M = 5, r = 2 el ajuste sube de 832.36 a 858.34; en el banco
de trigo la escalera es mejor arranque que el frío en la mayoría de los casos, no
en todos. Y destapó BUG-49: la media móvil acaba en la frontera de
invertibilidad en casi todo el banco, con `-mafree` y también con los mejores
óptimos de `-marow`. De paso, un `Σ` singular ya no se acepta como óptimo (dos
series colineales daban logL 830 en una iteración).

### Las etiquetas nombran la serie correcta (BUG-18, 19, 20, 23, 28, 29)

drvec lleva dos órdenes de filas —el interno `[Y₁ ; Y₂]` de los parámetros VEC,
que es el del artículo, y el del `.inp`, `[Y₂ ; Y₁]`— y el informe los mezclaba:
`Γ`, `Θ`, `Q`, `Σ`, `P`/`D`, las pruebas de Wald «quién mueve a quién», los
residuos, los ficheros de residuos, la matriz `A` de `-alpha` y `-weakex` en
`-lrtest`. Todo sale ahora en el orden del `.inp`. Sobre un DGP conocido: el
informe decía que x mueve a y cuando es y quien mueve a x; ahora lo dice bien, y
la batería lo comprueba (8q). Una prueba de la batería **permutaba** la `Σ`
impresa para compararla con la banda de previsión: el defecto, compensado
dentro de la batería. El mensaje final nombra el `.out` y no el primer fichero de
entrada.

### La frontera de invertibilidad, diagnosticada (BUG-49)

Cuando la media móvil acaba con una raíz en la frontera —en el banco, casi
siempre—, el `.out` ya no se limita a marcarla con un asterisco: dice que es un
punto restringido y no un máximo interior, que los errores típicos del MA y
cualquier LR que use ese ajuste no tienen su distribución, y **en qué dirección**
está la raíz (el vector nulo por la izquierda de `Θ*(1)`, con sus pesos sobre
`[∇Y₂ ; W]` por nombre) y qué sugiere: sobrediferenciación de las tendencias
comunes si cae en `∇Y₂`, cuasicancelación AR/MA si cae en `W` con una raíz AR
cerca de uno. `-lrtest` marca cada LR construida sobre un ajuste así.

### La media móvil por defecto vuelve a ser libre

Con `q ≥ 1` y sin clase pedida, `drvec` estima otra vez la `Θ` **libre**: el
modelo de Mauricio (2006). Entre el 20-ago y el 23-sep el defecto fue `-marow`,
justificado por el Corolario 6.3, que resultó falso, y atribuido al artículo
BVECM, que no estima esa clase (su programa estima justo la entrada que `-marow`
anula). Lo que hacía atractivo restringir —la `Θ` libre cuesta de estimar desde un
solo arranque— lo resuelve la búsqueda de abajo. `-marow` sigue disponible. Una
cifra medida entre esas dos fechas sin bandera de clase es de `-marow`. Decisión
en `docs/SPECIFICATION_PLAN.md` §11; estudios en `docs/ESTUDIO_MAROW_2026-09-23.md`.
Cierra BUG-48; `-lrtest` vuelve a comparar modelos anidados (BUG-27, en parte).

### La búsqueda (P12)

Hasta ahora cada ajuste era **una** llamada al optimizador desde **un** punto de
partida: el ajuste principal, cada rango de `-lrtest`, cada réplica de los
bootstraps. Ahora es el mejor de varios arranques —la semilla pedida, la fría,
la canónica de Johansen, y la **cadena anidada** (`q = 0` → `-marow` → `-matri`
→ libre, cada uno desde el óptimo del anterior)— más las perturbaciones de
`-multistart`, que `-lrtest` por fin respeta. La cadena hace que una clase más
rica no pueda acabar por debajo de la que contiene. Un arranque que el motor
rechaza se encoge hasta que lo acepta. El `.out` lleva una tabla con cada
arranque, su logL y cómo paró; `-lrtest` marca las filas cuyo ajuste no paró por
el gradiente. El motor no se toca: el motivo de parada se lee donde `report()` lo
escribe.

Lo que movió, y hacia dónde: seis valores dorados de la batería **subieron**
—ninguno bajó; los otros doce no se movieron ni un dígito— y en UKconsumption la
secuencia de rango vuelve a ser 70.13 / 25.51 (las dos LR estaban permutadas
desde el 17-ago). Cierra BUG-25, BUG-33 y BUG-35; mejora BUG-43.

También: el manejador de errores de GSL ya no aborta el programa (devuelve el
error, y cada llamada lo comprueba); `-fixb2 v` y `-seedb2 v` siembran el resto
del vector desde el `W` que se va a ajustar.

## 0.10 — 2026-08-24

### La entrada por `.pre`, que es la del conjunto (P9)

```sh
drvec s1.pre s2.pre ... sM.pre p q r [opciones]
```

Un modelo univariante por serie, como `drtran`. De cada `.pre` se toma la serie
con su `w = refactor·BoxCox(z)`, sus términos deterministas —**restados**, con
las fechas de esta muestra— y su calendario; los ficheros se alinean **por
fecha** y se usa la intersección. Antes había que dar tres pasos a mano:
exportar a un `.inp`, `-interv` y `-seed`.

Certificada por dos identidades, no por parecido: reproduce la ruta `.inp`
**byte a byte** desde `ESTIMATION SUCCESSFUL`, y con una determinista en juego
coincide **exactamente** con `-interv` sobre los mismos modelos. `-name NAME`
nombra los productos (`-m` está tomado: es el método de estimación).

### El idioma (P7)

`src/drvec.c` entero en inglés: 363 comentarios y ~40 mensajes. Hecho contra un
invariante —quitar los comentarios de las dos versiones tiene que dar ficheros
idénticos byte a byte— porque traducir 1 200 líneas dentro de 7 600 es como se
mueve una línea de código sin querer. `tools/check_language.py` lo mantiene,
sólo sobre `drvec.c`: los ficheros vendorizados son de su dueño.

### Sistema de versiones y de defectos (P6, ampliada)

- `docs/VERSIONS.md`: el razonamiento de la versión sale del código y pasa a
  donde un lector lo necesita, con la política, las condiciones para llegar a
  1.0, y la regla de que un defecto **encontrado** no retrasa una versión y uno
  **tapado** sí.
- `tools/check_version.sh` y `tools/check_bugs.py`, los dos en la batería: el
  número tiene que decir lo mismo en seis sitios, y cada defecto tiene que tener
  número, estado y **coste medido**.

### El `.out`, con la estructura del conjunto (P10)

El `.out` de `drvec` no era un fichero de resultados: era un ensayo. De 283
líneas del caso canónico, más de la mitad eran prosa explicativa — por qué una
χ² no es un contraste, qué costó BUG-10 en el programa hermano, qué dice Mélard
sobre los autovalores de Π. Todo eso está además en la documentación, que es
donde va.

Ahora sigue a `drvarma`, que es el programa multivariante del conjunto y con
quien `drvec` comparte motor: cabecera `clave : valor`, bloques separados por
la línea de `=` de 61, y **una tabla de parámetros** con `Estimate`,
`Std.Error`, **`t-stat`**, **`p-val`** y códigos de significación — antes los
errores estándar iban pegados a la matriz, sin `t`, sin `p` y sin poder leerse
en columna. Seis secciones: parámetros, modelo VEC, diagnosis de cointegración,
Wald, diagnosis de residuos y previsión.

De la prosa quedan **cuatro avisos de una línea**, marcados con `!`, que son los
que cambian cómo se lee un número. 283 → 237 líneas.

Verificado sacando todos los literales numéricos de 22 informes antes y después
y exigiendo que el nuevo contenga al viejo. Destapó dos defectos: la ruta
`-warma` perdía la diagnosis, las raíces y las cifras del ajuste.

### Ganancia de largo plazo, retardo medio, y BUG-17 (P11)

`drvarma` acumula la respuesta del sistema estacionario y llama a la suma
ganancia de largo plazo. En niveles esa suma **diverge**: `G_k` no se apaga,
converge al efecto **permanente**. Los dos programas calculan lo mismo de todas
formas, y conviene ver por qué: la respuesta en niveles de `drvec` es la
acumulación de la de `drvarma`, así que sus **incrementos** son lo que `drvarma`
llama respuesta, y la ganancia y el retardo medio son sus mismas fórmulas
aplicadas a ellos.

Con su certificado: `β'Y_t` es estacionario, luego **ningún choque puede moverlo
permanentemente**, o sea `β'·gain = 0` exactamente. Da `1.2e-10`.

**Y ese certificado destapó `BUG-17`**, que no es de presentación: `drvec` lleva
**dos órdenes de fila** —el del `.inp` para los datos, `Γ`, `Θ` y las
respuestas; el interno `[Y₁ ; Y₂]` para `Λ` y `B`— y el informe los mezclaba.
Etiquetaba las filas de `Λ` con los nombres del `.inp`, así que en **todo ajuste
con `r < M` nombraba la serie equivocada**, incluidos los contrastes de
exogeneidad débil desde P6.8; y `-weakex i` restringía una serie distinta de la
que se le pedía. Las cifras eran correctas —las filas se contrastaban bien—,
sólo sus nombres estaban cambiados. Corregido, y **§4u del registro queda
marcado** hasta que se vuelva a medir su atribución por serie.

### Respuestas al impulso y descomposición de la varianza, en niveles (P11)

`diagnose.c` trae `impulse_response()` y `variance_decomposition()` ya
enlazadas, y **no se usan**: darían las respuestas de `Ȳ = (∇Y₂', W')'`, que no
es lo que se le pregunta a un modelo cointegrado. Lo que se pregunta es qué hace
un choque a los **niveles**, donde la respuesta se parte en permanente y
transitoria.

Tampoco se deriva nada nuevo: `level_error_map()` ya lleva una innovación al
error de nivel, y la respuesta de `Y_{t+k}` a un choque en `t` **es `G_k`**. El
mismo mapa certificado de las bandas, leído hacia delante, ortogonalizado con
`Σ = P D P'` — que ahora se factoriza en un solo sitio.

Con el certificado que lo ata a la previsión: `s.e.(h)` **es** la raíz de la
suma de respuestas al cuadrado hasta `k = h−1`, comprobado contra la tabla de la
misma corrida y coincidente a `1e-9`.

### La diagnosis que faltaba, y un defecto en el fichero compartido (P10)

Ejecutar el caso de los tres IPC por `drvarma` y por `drvec` y poner las dos
salidas al lado dejó el hueco a la vista: **1665 líneas contra 280**. `drvec`
sólo había vendorizado la rebanada multivariante de `diagnose.c` — Hosking y
Jarque-Bera — y le faltaba **toda la diagnosis por serie**: momentos con sus
fechas, gráfico estandarizado, histograma, ACF y PACF con sus bandas y
Ljung-Box.

Ahora se vendoriza `diagnose.c` **entero**, y la copia de `drvarma` y no la de
`drtran` por una razón que no es preferencia: la de `drvarma` fecha los residuos
y etiqueta las series con `data_freq`, `data_start_year`, `data_start_sub` y
`series_names`, globales que `drvec` ya tiene con esos nombres. Encaja sin un
cambio, que es lo que dice que era la copia correcta. 280 → 1530 líneas.

**Y al enlazarlo apareció `BUG-16`**: `File_HistSer` reservaba sus filas con un
byte de menos y `strcat` escribía el terminador fuera del bloque, en todos los
histogramas que esa rutina ha dibujado. Arreglado en los dos dueños —`drvarma` y
`drtran`— y traído de vuelta. Lo encontró el bloque `VALGRIND=1` de `drvec`, que
es la primera batería del conjunto que pasa valgrind por encima del informe
entero.

### El informe, en la notación de Johansen (P10)

El nombre del modelo pasa a **`VARMA-VECM`**: `VECM` es el acrónimo de los
manuales y el que trae quien llega desde un VAR-VECM. Y el informe entero pasa a
su notación — `alpha`, `beta`, `Gamma(k)`, `Pi = alpha beta'` — porque el
criterio es el **coste de entrada**: el cast a VARMA es lo que hace calculable la
verosimilitud exacta, pero es interior y no tiene por qué salir en el fichero.

El mapa: `alpha = -Lambda`, `beta = B`, `Gamma_k = F_k`. Sólo se movieron el
signo de `alpha` y de `Pi` —con sus `t`; el error estándar y el `p` no cambian—
y el nombre de `sigma_min(alpha_perp' Theta(1) beta_perp)`, de igual valor. El
autovalor de `Pi` pasa de `+0.557` a `-0.557`, que es como se lee: una velocidad
de ajuste.

También sale `(Mauricio 2006)` de la cabecera —lo que un fichero de resultados
declara es el modelo y el algoritmo, no una cita— y con ella se revisa entera.

### El refactor de `main()` (P8)

`main()` llevaba **2 320 líneas**: la línea de órdenes, cinco modos completos, el
multiarranque y el informe entero —793 líneas— a la misma indentación. Ahora
**468**, y nueve funciones: `report_fit`, `parse_cli`, `run_lrtest`,
`run_specs`, `run_ma_ar_test`, `run_multistart`, `run_rungs`, `read_inp_input`
y `run_eval`. Arriba del fichero va un mapa de dónde está cada cosa.

Un refactor afirma que **no mueve nada**, así que primero la red que lo
demuestra: `tools/golden.sh` guarda el hash de cada byte de cada informe sobre
24 configuraciones y se verifica después de cada corte. Los 24 siguen idénticos,
y va en la batería (bloque `[8n]`).

Con la red puesta, **BUG-14 queda cerrado de raíz**: `vec_shootx` fija ahora
`xitol`, de modo que olvidarlo ya no es posible. No movió ningún informe.

Batería: 235 → 253, y 263 con `VALGRIND=1`.

## 0.9 — 2026-08-22

Primera versión numerada. **Por qué 0.9 y no 1.0**: el programa no mejora la
previsión de un ARIMA por serie sobre su banco (HOMOLOGATION.md §4t) y su
especificación por defecto cambió el 2026-08-20. Ninguna de las dos es un
defecto que arreglar —son el estado del conocimiento, medidas y escritas—, pero
tampoco son algo sobre lo que poner un 1.0. El razonamiento va escrito junto al
`#define`, en `src/drvec.c`.

### La interfaz (P1)

- Tabla de opciones única: la lista que el parser **acepta** y la que `usage()`
  **enumera** salen de la misma estructura, y la batería compara las dos. Antes
  `usage()` cubría 22 de 33 opciones.
- Validación antes de tocar nada: una opción desconocida o un argumento que no
  es un número se rechazan con el uso y código de salida 2, en vez de estimarse
  en silencio con `p = q = r = 0`.
- `--version`, y la versión en la primera línea del `.out`.

### La especificación por defecto (P4)

- El defecto pasa a ser `Θ = [T₁₁ T₁₂ ; 0 0]` (`-marow`), con `-mafree` para la
  clase libre de antes. En esta clase el Corolario 6.3 hace que la frontera de
  invertibilidad **no se pueda alcanzar**: `det Θ̃(1) = det(I_r − ΣT_k)` y la
  puerta que el motor ya aplicaba **es** la condición de admisibilidad.

### La previsión (P5)

- `-f H`: previsión en niveles con bandas, por un solo mapa de error que lleva
  el error acumulado de `∇Y₂` al bloque `Y₁` a través de `Y₁ = W − B₂′Y₂`.
- `-estwin E`: evaluación de origen móvil fuera de muestra, con los parámetros
  estimados **una vez** sobre `1..E` y congelados.
- El certificado de un paso: la recursión se comprueba contra los residuos que
  devuelve el motor, no contra sí misma.

### La salida (P6)

- **`<base>.forecast`** y **`<base>.recursive`**, el sistema de ficheros del
  conjunto (`drvarma` v.04.1): un fichero por producto, con su cabecera
  reproducible, sin que haya que nombrar la ruta. La previsión lleva ahora
  FECHA en cada fila. `-C FICHERO` pasa a ser una redirección.
- **Bloque de hipótesis por defecto**: Wald sobre la covarianza que la
  estimación ya calcula —exogeneidad débil fila a fila, exclusión de la relación
  de largo plazo fila a fila, y la dinámica corta— sin reestimar nada. `Λ = 0`
  se imprime **declarando que no es un contraste** (bajo esa nula `B` no está
  identificada; el instrumento es `-lrtest -bootstrap`).
- `LICENSE`, `CITATION.cff`, este fichero, `docs/BUGS.md`, `make install`
  con `PREFIX` e integración continua.

### Arreglos

- **`xitol` sin inicializar en la evaluación de origen móvil** (BUG-14): `elf`
  recibía como tolerancia de truncamiento lo que hubiera en la pila. Las tres
  columnas de §4t se volvieron a medir con el arreglo y **reproducen la tabla
  publicada dígito a dígito**, así que la medida se sostiene.
- **`refactor` del `.pre` en `-interv`** (BUG-15): las deterministas se restaban
  sin deshacer el reescalado ×100 de la suite, y con eso el rango medido de los
  tres IPC salía `r = 1` donde es `r = 0`.
- **BUG-13**, la χ² del motor con `df ≥ 30`: la cola salía invertida. Arreglado
  en las cuatro copias de `nlatools.c` y verificado contra GSL.
- `nlatools.c` vuelve a ser idéntico a la copia canónica de `drvarma`: cero
  líneas de divergencia, y con ello cinco fugas menos.
