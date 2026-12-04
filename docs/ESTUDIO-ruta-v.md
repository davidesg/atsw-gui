# Estudio: la ruta V y la forma echelon en sim_gui, atsw-cli y la madre

**Estado: decidido por el analista (1-dic-2026): las seis decisiones de §6, tal cual.**
Sustituye al estudio del 19-nov-2026 (la versión anterior de este fichero),
que diseñaba la ruta V antigua: especificaciones sin univariante, con lo
propio a cero y el motor sin tocar. Esa ruta ya no es la ruta V (decisión del
20-nov-2026; `docs/RELEVO-drvarma.md` §1).

Nombres: la **ruta V** es Tiao y Box (1981), «el vector primero». La **forma
echelon** es la de Lütkepohl y Poskitt, con índices de Kronecker. **Box y
Tiao (1977)** es el análisis canónico, fuera de este estudio.

---

## 0. Resumen

1. **El motor ya lo hace.** Desde #203–#224, drvarma C estima la ruta V y la
   forma echelon **con los mismos `.pre` univariantes que la ruta U**. Los
   univariantes pasan siempre primero por la puerta, en las dos rutas. Pasada
   la puerta, la ruta V sustituye el ARMA regular de cada serie por un
   AR(p)/MA(q) libre (`-route v`), y la forma echelon por un AR(n_i)/MA(n_i)
   con índices (`-echelon`). El porte y sima hacen lo mismo.
2. **Casi todo el plan viejo sobra.** No hacen falta especificaciones base,
   entradas V en el caso, especificaciones por corrida en `work/` ni una vara
   fijada al crear el caso. El caso de la madre es el mismo para las dos
   rutas: las series y sus modelos US.
3. **La ruta es una opción del modelo, como p y q** (§4.1). Se elige en la
   página «4 · Modelo» de sim_gui, y la corrida la recuerda porque el motor
   la escribe en la cabecera del `.out`. No cambia el esquema del proyecto. Un
   mismo caso puede tener corridas U, V y echelon y compararlas, que es lo que
   pide el contraste del factor de fila.
4. **Lo que hay que hacer está en cuatro capas:**
   - `lib/outvarma`, que hoy **lee mal** el `.out` de la ruta V;
   - `lib/sistema`, que construye las órdenes y descarta los ceros propios;
   - las páginas de sim_gui;
   - atsw-cli y el MCP.

   La madre no cambia.
5. **Cinco fases** (§7). La primera arregla la lectura, que ya es un defecto
   aunque nadie pida todavía la ruta V. El vídeo «SIM 2» puede grabarse al
   acabar la fase 3.

---

## 1. El motor hoy

Detalle en `docs/RELEVO-drvarma.md` §2–§4 y `engines/drvarma/docs/USER_GUIDE.md`.

| para | opción |
|---|---|
| la ruta V por la puerta | `-route v` |
| la forma echelon con índices dados | `-echelon n1,n2,…` (implica la V; órdenes `0 0`) |
| elegir los índices | `-echelon search [-nmax N] [-criterion SC\|HQ]`: da la tabla y para, sin modelo |
| el factor de fila | `-factortest` (V y echelon, cuando alguna fila tiene factores estacionales) |
| ceros propios | `-zero "phi_X[B^k]"`, `"theta_X[B^k]"` (V y echelon) |
| deterministas en el conjunto | `-det LISTA`, `-detbase file\|gate` |
| arranque | `-start zero\|ols\|echelon` (por defecto `ols` con q = 0, `zero` con MA) |

Medido en la batería de rutas: **un VAR por la ruta V funciona sin más**. **Un
VARMA lleno con MA no está identificado** y acaba en el muro desde cualquier
arranque; su camino es la forma echelon. Lo que la hace operativa es la
búsqueda de índices, no el arranque.

Con visón y rata almizclera por la ruta V (VAR(2), comprobado con el motor
de main):
- **la cabecera:** `Model : VARMA(2,0), route V: the whole matrix free, …` y
  `Univariate ARMA : replaced by the vector's (route V)`;
- **el bloque nuevo:** `ROUTE V: THE VECTOR FIRST`, con el ARMA univariante de
  cada serie y las notas «… has a regular AR(6): this model, with p = 2, does
  not contain it»;
- **la tabla:** empieza por `phi_MUSKRAT[B^1]`… y sigue con `AR1[MUSKRAT<-MINK]`….

## 2. Cómo lo hace sima

sima (main, e1dafdf) recorre los mismos nodos en las dos rutas:

- **N0:** la ruta se elige al cargar: `load_pre(route="V")`. Por defecto es la U.
- **N1, la puerta:** es la misma en las dos rutas. Termina en un punto de
  control, con el modelo de cada serie, su procedencia en art y la puerta.
- **N2, en la ruta V:** `identify_matrices` sobre el vector:
  - R_k(w), S_k (Yule-Walker) y la tabla por pasos de Tiao y Box, con los
    símbolos de las autorregresiones parciales, M(l), su p y diag Σ;
  - no hay método 2, que es la CCF de los residuos de la puerta, el de la
    ruta U;
  - si alguna opción lleva MA, ofrece `identify_echelon` (búsqueda de índices
    por SC, con lo que elegiría HQ).
- **N3:** `lag_order`: VAR(0..pmax) por MV exacta, con LR, AIC y BIC, y M(l)
  al lado.
- **N3+N4:** `estimate(p, q)` o `estimate(indices=…)`:
  - cabecera de ruta V, con las notas del motor;
  - la LR es **contra el mismo modelo sin términos cruzados**;
  - el factor de fila se contrasta solo;
  - con MA, dos arranques, y se queda el mejor.
- **N4:** `simplify` pone a cero los coeficientes **cruzados y propios** con
  |t| < 1. `structure` es igual que en la U.
- **N5:** la vara son los univariantes en diagonal, reestimados en la misma
  ventana: `p = q = 0`, `-diagcov`, ruta U.
- **Deterministas:** sima no pasa `-det`, así que valen los del motor (fijos;
  los de una serie recortada, de la puerta).

Una cosa a no copiar: en la ruta V, el VAR(0) de `lag_order` es la diagonal
univariante. El LR de VAR(0) a VAR(1) compara dos clases de parte propia.

## 3. Dónde choca hoy el código de C

| capa | sitio | qué pasa |
|---|---|---|
| `lib/outvarma` | `outvarma.c:473-476` | p y q salen de `p=`. La cabecera de la V y la de echelon no lo llevan: **p = q = 0 sin aviso**. Lo heredan `modelo_del_out` (`gui/sim/src/estima.c:56-64`), `varma_de_corrida` (atsw-cli `main.c` ~3098), simplificar, estructura y toda reejecución |
| `lib/outvarma` | `lee_params` (179-206) | nombres con `%63s`: uno con espacio (`w0_IPC[step 8 1990]`, con `-det`) se corta. Por comprobar con un `.out` real |
| `lib/outvarma` | — | no lee `Zero coefficients:`, la ruta, los índices, `Start of the cross terms`, el bloque de la ruta V, el del factor de fila ni la tabla de la búsqueda de índices |
| `lib/sistema` | `SisModelo` (`sistema.h:123-144`) | no tiene campos para ruta, índices, arranque, `-det` ni `-factortest` |
| `lib/sistema` | `sis_orden_modelo` (`sistema.c:373-411`) | presupuesto fijo de `n + 18` argumentos; los llamantes reservan `SIS_MAX_SER+32` |
| `lib/sistema` | `sis_ceros_validos` (451-474) | solo deja `AR\|MA k[A<-B]` con k ≥ 1 y el par enlazado: **tira en silencio** `phi_X[B^k]`, `theta_X[B^k]` y `AR0[..]` |
| `lib/sistema` | `sis_parametros_cruzados` (`sistema.h:195`) | cuenta (p+q)×enlaces; en la V lo propio también es libre |
| sim_gui | `identifica.c:56-178` | solo la CCF de los residuos de la puerta (el método de la U); no hay M(l), S_k ni búsqueda de índices |
| sim_gui | `pagina.c:93-135` (`lado`) | dibuja lo propio con el `.pre`: en la V la ecuación sale mal. `AR0` no se dibuja |
| sim_gui | `estructura.c:34-40` y atsw-cli `es_cruzado` (~3086) | simplificar solo toca lo cruzado |
| sim_gui y atsw-cli | `diagnosis.c:64-69`, atsw-cli 3048-3050 | presentan la LR como «mejora a los univariantes»; en la V es contra el mismo modelo sin cruzados |
| sim_gui | `prevision.c:167` | la vara pone p = q = 0 y diagcov; tiene que quitar además la ruta y los índices |
| atsw-cli | `caso_estima_sis` (2900), banderas 3958-3975 | ni `--ruta` ni `--echelon`; la búsqueda de índices no existe |
| MCP atsw-sis | `sis.py` 171-318 | sin parámetro de ruta |
| la madre | `gui/atsw` | no lanza drvarma (solo crea casos y abre sim_gui): **no cambia** |

## 4. El diseño

### 4.1 La ruta vive en el modelo, no en el caso

El estudio del 19-nov puso la ruta en el caso (un carril por caso) porque las
entradas eran distintas: `.pre` en la U, especificaciones en la V. Ya no lo
son. La puerta, el caso y la vara son los mismos, y lo único que cambia es
qué se estima. Por eso:

- **`SisModelo`** gana `ruta` (`U`, `V` o `E`), `indices[]`, `arranque`,
  `det`/`detbase` y `factortest`.
- **`sis_orden_modelo`** escribe `-route v`, `-echelon …`, `-start …`, `-det …`
  y `-factortest`.
  - El factor de fila se pide solo cuando alguna serie tiene factores
    estacionales y la ruta es V o E, como en sima.
- **La corrida se recuerda por su `.out`**, como hoy p y q: `lib/outvarma` lee
  la ruta y los índices de la cabecera. No cambia el YAML del proyecto.
- **El carril del 19-nov sigue valiendo dentro de la ventana.** La ruta
  elegida en «4 · Modelo» decide qué enseña «3 · Identificación» y los
  textos de la LR. Así se puede pasar de la V a la U en el mismo caso para
  comparar, que es lo que recomienda el contraste del factor de fila.

### 4.2 `lib/outvarma` (fase 1)

- **La cabecera:**
  - `VARMA(p,q), route V` da p, q y ruta V;
  - `echelon form, Kronecker indices 1,0` da los índices, ruta E y p = q = max;
  - la de siempre, ruta U.
- **`Zero coefficients:`** a una lista. Hoy `varma_de_corrida` la lee cruda y
  `modelo_del_out` ni la restituye.
- **Nombres con espacios** en la tabla de parámetros: leer hasta la columna
  numérica, no con `%63s`.
- **Lo nuevo que se enseña:**
  - `Start of the cross terms`;
  - las notas del bloque de la ruta V;
  - la línea `row factor: LR = … df = … p-value = …`;
  - la tabla de `-echelon search` y su `Chosen by SC: … (by HQ: …)`.
- **Un `.out` de búsqueda** se reconoce como tal, no como «corrida sin
  resultado».
- **Pruebas:** en `lib/outvarma/run_test.sh`, con ejecuciones reales del motor:
  - ruta V;
  - echelon;
  - búsqueda de índices;
  - factor de fila, con una serie estacional.

### 4.3 `lib/sistema` (fase 1)

- **Los campos nuevos** y su orden, con un presupuesto de argumentos que
  dependa de lo que se pase.
- **`sis_ceros_validos`** acepta `phi_X[B^k]` y `theta_X[B^k]` en la V y en E
  (k ≤ p o q, o ≤ n_i), y `AR0[A<-B]` en E.
- **`sis_parametros_cruzados`** cuenta lo libre según la ruta, o se renombra a
  `sis_parametros_libres`.
- **Una función `sis_modelo_vara`** que da el modelo de la vara (diagonal, ruta
  U, sin índices) para `prevision.c`.

### 4.4 La identificación de la ruta V (fase 3)

La página «3 · Identificación» con la ruta V elegida enseña, como sima:

1. **La tabla de órdenes del VAR por MV exacta:** VAR(1..pmax) con LR, AIC y
   BIC. Son ejecuciones del motor, una por p, que se lanzan como trabajos de
   `lib/trabajo`. No hace falta código nuevo de cálculo.
   - Recomendación: el VAR(0) de la tabla en la V **no** es la diagonal
     univariante (§2). La tabla empieza en VAR(1) y la diagonal se cita
     aparte.
2. **M(l), R_k(w) y S_k de Tiao y Box:** mínimos cuadrados sobre las series
   estacionarias de la puerta.
   - Es cálculo nuevo en C, `lib/idvector` (la decisión 5 del 19-nov sigue
     en pie), con sima/drvarma-python como oráculo.
   - No es un motor: no cae bajo la regla de los motores, pero sí lleva
     batería contra el oráculo.
   - Puede ir después de 1 si el vídeo no lo necesita.
   - **Hecho así (fase 3b, 2-dic-2026, decisión del analista):** no en
     `lib/idvector`, sino en el MOTOR: `drvarma -matrices` escribe las
     tablas en su `.out` (el porte ya tenía el cálculo, `identification_mv`,
     y así el C y el porte siguen iguales), `lib/outvarma` las lee y sim_gui
     las enseña. La GUI no calcula nada.
   - **Hecho así (fase 3a):** las corridas van una tras otra, como las de
     «¿Es una red?», y no como trabajos de `lib/trabajo`: cada VAR(p) con
     q = 0 tarda de milisegundos a pocos segundos, y la madre no tiene nada
     que enseñar. Son artefactos del sistema (`<caso>_ordenv<p>`) y se
     releen al abrirlo.
3. **Si hay MA, la búsqueda de índices:** el botón «Buscar índices» ejecuta
   `-echelon search`. La tabla y la elección por SC/HQ salen de `lib/outvarma`
   (4.2), y «Usar estos índices» los lleva a «4 · Modelo».

La página de la ruta U no cambia.

### 4.5 Estimación, diagnosis, simplificar y «Ver modelo» (fase 2)

- **La LR, según la ruta:**
  - U: «frente a los univariantes»;
  - V y E: «frente al mismo modelo sin términos cruzados».
- **Lo que se enseña de la ruta V:** las notas del bloque (un orden por debajo
  del univariante) y el factor de fila con su lectura (p ≥ 0,05: el factor
  vale; si no, comparar con la U).
- **Simplificar** en la V y en E toca también lo propio (|t| < 1, como sima),
  en sim_gui y en atsw-cli.
- **«Ver modelo»:** en la V y en E lo propio sale de la tabla del `.out` (los
  `phi_X[B^k]` y `theta_X[B^k]`), no del `.pre`.
  - Los factores estacionales del `.pre` multiplican la fila.
  - En E se dibuja también `AR0`.
- **La reejecución** (`modelo_del_out`) restituye también los ceros, la ruta y
  los índices. Hoy pierde los ceros: un defecto aparte, que se arregla aquí.

### 4.6 Previsión, evaluación e IRF

No cambian. La vara es la diagonal de la ruta U, reestimada en la ventana
(§4.3, `sis_modelo_vara`). La IRF y la FEVD salen del `.out` como hoy.

### 4.7 atsw-cli y el MCP (fase 4)

- **atsw-cli:**
  - `caso-estima --ruta U|V --echelon 1,0 --arranque ols|zero|echelon`;
  - `caso-indices` (la búsqueda);
  - `caso-simplifica` con ceros propios en la V y en E.
- **atsw-sis:** `estimate(route=, indices=, start=)` e `identify_echelon`, con
  los nombres de sima (memoria «MCP con nombres de Python»).
- **Pruebas:** la sección SIM de `gui/atsw-cli/tests/run_tests.sh` y
  `mcp/atsw_mcp/tests/sis.py`.
- **Hecho así (fase 4):** además, `caso-ordenes` (la tabla de órdenes de la
  fase 3a, `lag_order` en atsw-sis). Las corridas de `caso-ordenes` y
  `caso-indices` son los mismos artefactos del caso que lee sim_gui. En
  atsw-sis la ruta va por corrida (`route=`), no por sesión como en sima:
  es la decisión 1. El factor de fila se contrasta solo cuando alguna serie
  lo lleva.
  Tras la fase 3b, `caso-matrices` (`identify_matrices` en atsw-sis): las
  matrices de Tiao y Box del motor (`-matrices`), en el mismo artefacto
  `<C>_matrices` que lee sim_gui; en JSON, los símbolos por filas.

### 4.8 Lo que se deja fuera

- **`-det`/`-detbase`:** los deterministas quedan como en sima (los valores
  por defecto del motor). Se añaden al modelo en 4.1, pero sin control en la
  GUI hasta que haga falta.
- **`cross="residual"`:** solo en el porte.
- **El análisis canónico:** aparte.
- **La ruta V antigua:** especificaciones sin univariante; el motor las acepta
  con aviso y la GUI no las ofrece.

## 5. Lo que no cambia

La madre, el alta de casos, la puerta, la página del rango y el VEC, la
previsión, la evaluación, la IRF, el proyecto en disco y los modelos US.

## 6. Decisiones

1. **La ruta como opción del modelo**, elegida en «4 · Modelo» y recordada en
   el `.out`, sin campo en el caso (§4.1). Sustituye la decisión 1 del 19-nov,
   el carril por caso.
2. **La forma echelon como tercera ruta** en el mismo selector, con la
   búsqueda de índices en «3 · Identificación».
3. **El VAR(0) de la tabla de órdenes en la V:** fuera de la tabla, que
   empieza en VAR(1) (§4.4).
4. **M(l), R_k y S_k en C** (`lib/idvector`), con sima como oráculo, en la
   fase 3. Alternativa: la tabla de órdenes por MV exacta basta para el
   vídeo, y M(l) espera.
5. **Simplificar en la V y en E incluye lo propio**, como sima.
6. **Sin control de deterministas en la GUI** por ahora (§4.8).

## 7. Fases, cada una en su PR

1. **`lib/outvarma` y `lib/sistema`** (§4.2, §4.3): leer bien la cabecera de
   la V y de E, los ceros, el factor de fila y la búsqueda; las órdenes nuevas
   y los ceros propios. Arregla además los ceros perdidos al reejecutar. Con
   pruebas reales del motor.
2. **sim_gui, estimar por la V y por E**: el selector en «4 · Modelo», los
   textos de la LR, las notas, el factor de fila, simplificar con lo propio y
   «Ver modelo».
3. **sim_gui, identificar por la V**: la tabla de órdenes por MV, M(l)/R_k/S_k
   (`lib/idvector`) y la búsqueda de índices. **Después, el vídeo «SIM 2: Tiao
   y Box»** con el horno de gas (los datos van a `ATSW/Ejemplos`).
4. **atsw-cli y atsw-sis.**
5. **El vídeo «SIM 3»:** la forma echelon (visón y rata almizclera, o la
   harina de la batería). Al hacerlo (4-dic-2026), las dos acababan en la
   pared MA: el visón con MUSKRAT diferenciado da una raíz MA unitaria con
   cualquier índice con MA, y la harina para en un punto distinto en cada
   plataforma. El vídeo usa las cuatro series monetarias de la batería
   (IPI, IPC, WTI, FF), que convergen limpias: el ejemplo
   `politica_monetaria`.

Cada fase con `make check` entero y CI verde en las tres plataformas.
