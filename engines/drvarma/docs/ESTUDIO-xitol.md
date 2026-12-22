# XITOL en AS 311: qué controla y cuánto cuesta (22-dic-2026)

*Estudio. La corrección del valor por defecto va en su propio PR, C primero. Lo motivó `atsw-validate` (art-python):
en el mismo punto, la logL de drvarma con parte MA difería 7.3e-6 de la de
statsmodels VARMAX. Con el visto bueno de David (22-dic-2026) se corrige el valor por defecto; va primero en el C de drvarma y drvec, con todas las baterías
(`make check`).*

## 1. Qué controla (código)

- `cxi` calcula Ξ₀ = I, Ξ_k = Σ_{j≤q} Θ_j Ξ_{k−j} (los coeficientes de Θ(B)⁻¹), hasta que Σ_ij |Ξ_k(ij)| < XITOL y lo sigue cumpliendo en los q términos siguientes. Entonces fija r* = nlim y toma Ξ_k = 0 para k > r*. La comparación se hace antes de premultiplicar por Q₁⁻¹. Código: `engines/drvarma/src/elfvarma.c:737-824` (prueba en :773 y :796); idéntico en fue, drtran y drvec. En Python: `drvarma/_as311.py:284-338`; `fue/elfvarma.py:303-319`.
- Ξ entra en h̃ (`elfvarma.c:330`), H'H (:368, :389) y `cres` (:850): truncar quita sumandos de la corrección por valores iniciales, en la forma cuadrática y en el determinante.
- Con XITOL negativo nada se trunca y nlim = n−1.
- Escala:
  - r* ≈ log(XITOL)/log|θ|. Si r* ≥ n−1 no se trunca nada (θ = 0,99 con n = 300; las raíces MA de WTI–IPC están en 1,00004).
  - El error pesa más con |θ| moderado y no es monótono en XITOL; drvec BUG-47 (`drvec/docs/BUGS.md:1265-1280`) lo cifra en ~XITOL/(1−|θ|). Con m series el umbral recae sobre m² elementos.
- Valores por defecto en la suite:
  - fue: `eml` (por defecto) usa XITOL = −1e-3, sin truncar; `aml`, «aproximada», usa +1e-3 (`fue/src/fue.c:164-172`, `:1182`).
  - drtran: siempre −1e-3 (`drtran.c:3238`).
  - drvarma y drvec: por defecto +1e-3 con `-m 1`; `-m 2` no trunca (`drvarma.c:26,79,442`; `drvec.c:194-196`). **Es un error de código desde el origen**, no un diseño: el drvarma más antiguo que se conserva (`drvarma_source/drvarma_v.01/old/drvarma.old.c`, 5-mar-2026) dice «1 = exact, 2 = approximate (default: 1)» y `int met = 1`, pero su l. 362 traduce `xitol = (met == 2) ? -1e-3 : 1e-3`: la condición del revés. fue, de donde viene el código, numera 1 = `eml` y 0 = `aml` y escribe `(met == 1) ? -1e-3 : 1e-3`; al pasar a la numeración 1/2 la condición quedó invertida (inferido). En el BUG-47 de drvec (24-sep-2026) y en drvarma 5.0 (28-sep-2026) se tomó el código por bueno y se corrigieron los textos; lo correcto era corregir el código. Con el visto bueno de David (22-dic-2026) se corrige: `-m 1`, el valor por defecto, vuelve a ser la exacta, como en el diseño original y en fue.
- Porte: `ladder.py:974` (`method=2` → −1e-3); la puerta evalúa sin truncar (`ladder.py:1558-1568`; C `drvec.c:3273-3292`). `estimate_py.py:285` solo admite ±1e-3: reestimar con 1e-10 exige tocar código; `Model(method=2)` (sin truncar) sí.

## 2. Qué dicen los artículos

- **AS 311**: Mauricio, *Appl. Statist.* 46 (1997) 157-171. Está en `BVECM/literature/Mauricio_Exact_likelihood_vector_ARMA_model.pdf`, que pese al nombre es AS 311 escaneado; lo he leído con OCR.
  - p. 162, argumento XITOL: debe ser negativo «if an exact evaluation of the log-likelihood is desired», y positivo y pequeño si se quiere una evaluación aproximada.
  - pp. 168-169, apartado «Accuracy»: el criterio es Σ_ij |Ξ_k| < δ, más los q términos de comprobación. La truncación «may save much computing time» y es análoga a las «quick recursions» de Shea (1989). Al resultado lo llama la verosimilitud «approximate».
  - p. 170: la estimación «can be speeded up» con esa aproximación.
  - No aparece ningún valor por defecto: el 1e-3 no está en el texto.
- **ICAE WP 9316**, «Vector ARMA models», el documento de trabajo del JASA 1995 (lo confirma David). Está en `BVECM/literature/Mauricio_ICAE_WP9316_Vector_ARMA_models.pdf` y en `drvarma_source/literature/9316.pdf`.
  - §2.2, pp. 8-9, secuencia (2.18): δ > 0 «can be used to control the desired degree of approximation to the exact» verosimilitud. Con δ «sufficiently small» el error es despreciable, y la truncación «may save much computing time».
  - **§4, ejemplo numérico.** La versión aproximada se corre con **δ = .01** (lectura por OCR, «l.i = .01»), no con 1e-3. Las Tablas 4 y 5 comparan la exacta, la aproximada y Hillmer y Tiao (1979). Exacta y aproximada son «almost identical»: difieren como mucho en una unidad del segundo decimal (−.23 / −.24; .75 / .76). La exacta va en la primera columna.
- **JTSA 2002** (`JAM102`): no trata la truncación.
- Ningún artículo fija XITOL = 1e-3. Es una elección de implementación de drvarma y drvec, no una condición publicada.

## 3. Mediciones (venv val; máquina cargada por otras sesiones)

### 3a. logL en el óptimo fijo (C = `elf_c`; el porte Python coincide con el C a ≤ 5e-13)

**varma11_m2** (|eig Θ̂| = 0,093; untr − VARMAX = 1,2e-7)

| xitol | nlim | logL − untr | logL − VARMAX |
|---|---|---|---|
| 1e-3 | 3 | 7,19e-6 | 7,31e-6 |
| 1e-4 | 4 | 5,8e-7 | 7,1e-7 |
| 1e-6 | 6 | −1,6e-8 | 1,1e-7 |
| 1e-8 | 8 | −5e-11 | 1,23e-7 |
| 1e-10 | 10 | 1e-12 | 1,23e-7 |
| −1e-3 | 299 | 0 | 1,23e-7 |

**WTI–IPC VARMA(1,1)**: |eig Θ̂| = 1,00004 y |eig Φ̂| = 0,99986, ma_boundary = 2. Da nlim = 214 = n−1 con todas las tolerancias, logL idéntica y diferencia con VARMAX de 8,8e-8. **Aquí XITOL no actúa.**

**fue `elf_scalar`, MA(1), n = 300** (una realización por θ; untr − SARIMAX ≤ 1,8e-7)

| θ | 1e-3 | 1e-4 | 1e-6 | 1e-8 | 1e-10 |
|---|---|---|---|---|---|
| 0,5 | 2,9e-4 | −8,8e-6 | −3e-8 | 2e-9 | 0 |
| 0,8 | −2,4e-3 | −5,1e-5 | −1,3e-6 | −4e-9 | 1e-10 |
| 0,95 | −1,9e-4 | −3,7e-4 | 1,0e-6 | 0 | 0 |
| 0,99 | 0 | 0 | 0 | 0 | 0 |

### 3b. Reestimación con `method=2` (sin truncar)

- **varma11_m2**: logL pasa de −754,9889876 a −754,9889948. El cambio máximo de parámetro es 3,2e-4 (en Σ), con máx |Δ|/ee = 0,0024. Es despreciable.
- **WTI–IPC**: logL −852,3170 (m1) frente a −852,4759 (m2), ambos con termcode 3. Los parámetros AR y MA cambian hasta 0,385, es decir, 9,4 ee. En el óptimo de m1 las dos verosimilitudes son iguales. El cambio viene, pues, del camino del optimizador: en los puntos intermedios sí se trunca. La superficie es una cresta Φ≈Θ en la raíz unitaria. VARMAX por defecto acaba en −856,11.

### 3c. Tiempos (BLAS a un hilo; mínimo de 7 repeticiones)

| | sim | WTI |
|---|---|---|
| C `elf`, 1e-3 | 60 µs | 103 µs |
| C `elf`, 1e-10 | 68 µs | 109 µs |
| C `elf`, sin truncar | 128 µs | 72 µs (ruido; mismo nlim) |
| Python `_as311.elf`, 1e-3 / sin truncar | 3,2 / 15,7 ms | 11,3 / 23,4 ms |
| VARMAX `loglike` | 1,02 ms | 1,35 ms |
| ajuste drvarma m1 / m2 | 37 / 149 ms | 116 / 137 ms |
| ajuste VARMAX por defecto | 1,57 s | 7,58 s |

- VARMAX/C por evaluación: **17× y 13×**.
- VARMAX/drvarma por ajuste completo: **43× y 66×**.
- Python puro/C: 50-230×.
- Con BLAS multihilo y la máquina cargada, `loglike` de VARMAX subía a 0,69 s (sobresuscripción; descartado).

## 4. Conclusiones

**Medido**
- El 7,3e-6 frente a VARMAX es truncación de Ξ: sin truncar baja a 1,2e-7, y ese resto es del lado de VARMAX.
- Con 1e-3 el sesgo en logL va de 0 a 2,4e-3 según θ y n. Es grande para puertas o identidades a 1e-6 y despreciable para LR o AIC.
- En un modelo bien identificado no mueve las estimaciones (≤ 0,003 ee). En una cresta (WTI–IPC) cambia el óptimo al que se llega.
- El ahorro hoy es de microsegundos: ×2 en C en el caso simulado y nada si las raíces MA están cerca de 1.
- La afirmación «VARMAX ~50× más lento» es cierta para el ajuste completo (43-66×). Por evaluación es ~15×.

**Inferido**
- XITOL es una opción de eficiencia y no una condición de precisión. Mauricio la presenta como evaluación aproximada que ahorra cálculo, y su fue, el motor original, usa por defecto la exacta.
- Que drvarma y drvec trunquen por defecto es el error de código de la §1 (la condición `met == 2` invertida desde la primera versión), no una decisión: el diseño, como en fue, hace de la exacta el valor por defecto. La exacta es la que da sentido a la suite.
- Pasar a −1e-3 cambiaría las cifras publicadas en ≤ 1e-5 en logL y en ≲ 1e-3 ee en los casos bien identificados. En los de cresta, el optimizador puede acabar en otro punto. Ese cambio debería decidirse con la batería completa y no aquí.

## 5. Inventario: qué evalúa cada motor por defecto (22-dic-2026)

La suite estima por máxima verosimilitud EXACTA; es lo que le da sentido
(David). Revisado en el C y en los portes:

| Motor | C | Porte Python | Estado |
|---|---|---|---|
| fue | `eml` por defecto, `xitol = (met == 1) ? -1e-3 : 1e-3` (`fue.c:1182`); `aml` es la aproximada | `Model(eml=True)` por defecto; `_xitol(eml)` (`cast_us.py:61`) | exacta; bien |
| art | usa `fue.Model` sin tocar `eml` | — | exacta; bien |
| drtran | compila el motor de drvarma (su `src/elfvarma.c` es el de drvarma salvo la cabecera; `drvmlest.c`, `qnewtopt.c`, y `lib/lik` compartido) y le pasa siempre `xitol = -1e-3` (`drtran.c:1336, 1755, 3345`); no tiene `-m` | todas las funciones con `xitol=-1e-3` por defecto (`cast.py`, `embed.py`, `forecast.py`, `netid.py`, `irf.py`) | exacta; bien |
| drtran-python, sobre drvarma | — | usa de drvarma solo primitivas (`_engine.elf_c`, `marma_c`, `estimate_py._elf_f1f2`, `_qnewt`, `_as311._chol_lower`) y les pasa siempre `xitol=-1e-3` (`estimate.py`, `netid.py`, `forecast.py`, `cast.py`, `embed.py`, `irf.py`, `evaluate.py`); nunca el `method` de drvarma | exacta; no le afecta |
| fuf | no estima  | — | no aplica |
| drvarma | `-m 1` truncaba: `(met == 2) ? -1e-3 : 1e-3` (`drvarma.c`, `escalera.c`) | `method == 2` → −1e-3 (`ladder.py:974`, `estimate_py.py:285`, `stderr.py:132`) | **invertida** |
| drvec | 18 líneas `(met == 2) ? …`, más `uv.xitol = 1e-3` fijo al evaluar un `.pre` univariante (`drvec.c:3730`) | `XITOL = 1e-3` fijo (`loglik.py:22`); `-m 2` «not ported» (`cli.py:442`) | **invertida**; el porte solo sabe la aproximada |
| sima | llama a `Ladder` sin `method` (`parallel.py`) | — | hereda el defecto de drvarma |
| GUI SIM | casilla «Exacta sin truncar (-m 2)», ayuda «Por omisión, exacta con xi truncado» (`gui/sim/src/modelo.c:591`) | — | texto invertido |

Las puertas diagonales (drvarma `ladder.py:1558`, `escalera.c:3581`; drvec
`gate_contract`) ya evalúan sin truncar desde septiembre: no cambian.

## 6. Qué mueve el cambio (medido en el C de drvarma)

- Con el binario corregido, `-m 2` reproduce byte a byte las referencias
  antiguas salvo la línea del número de método: el cambio solo intercambia
  los dos métodos.
- Batería de drvarma: la escalera y `outvarma` pasan enteras. En el banco
  `.inp` se mueven tres casos, los tres con el optimizador parado en la
  frontera de invertibilidad del MA. En el punto final las dos
  verosimilitudes coinciden con la de Shea a menos de 1e-10 (con las raíces
  en 1.00005 nunca se trunca); lo que cambia es el CAMINO, que sí truncaba:

  | Caso | logL, camino aproximado (antes) | logL, camino exacto (ahora) |
  |---|---|---|
  | c2 VARMA(2,1) | 66.896 | 66.207 |
  | c3 VARMA(1,1) | −871.324 | −871.017 |
  | c7 VARMA(1,1), dos pasos | 134.230 | 134.204 |

  Ninguno de los dos caminos es fiable en la frontera: es el problema del
  optimizador en el muro del MA, no de la verosimilitud, y queda para su
  propio estudio (§8).

## 7. Plan (regla de oro: estudio → C + batería → hermanos C → porte → GUI)

1. **C de drvarma** (`drvarma.c`, `escalera.c`, `lib/lik/lik.c`): la línea
   como en fue, ayuda y comentarios al diseño original; las pruebas de elf
   contra Shea sin `-m`, para que fijen que el defecto es exacto; las tres
   referencias del banco regeneradas a propósito, con CHANGELOG. *Hecho en la
   rama `xitol-exacta`.*
2. **C de drvec**: las 18 líneas, la cabecera del `.out` («Exact …» /
   «Approximate …, xi truncated at 1e-3 (-m 2)»), `drvec.c:3730` evaluando
   como `eml`, y sus goldens (`tests/data/golden`) regenerados solo donde se
   muevan, con la tabla de qué se mueve. Lectores `lib/outvec`: aceptar las
   dos cabeceras (los `.out` antiguos siguen existiendo).
3. **`make check` entero** (GUIs, atsw-cli, mcp) y PR del C; fusión con CI
   verde en las tres plataformas.
4. **Porte drvarma-python**: `ladder.py`, `estimate_py.py`, `stderr.py`,
   `cli.py` (ayuda); rehomologar contra el C nuevo (`HOMOLOGATION.md`,
   `homologation.json`, `test_homologation_c*`). Versión nueva.
   La corrección no toca las primitivas que usa drtran-python (`elfvarma.c`, `_elf_f1f2`); aun así,
   **su batería entera (homologación incluida) corre contra el drvarma nuevo** antes de publicar.
5. **Porte drvec-python**: el defecto pasa a exacto (`XITOL` negativo) y
   `-m 2` se porta como la aproximada (hoy se rechaza); rehomologar contra los
   goldens nuevos.
6. **sima**: nada en el código (hereda); regenerar las cachés de los ejemplos
   (llevan la versión del motor en su clave) y revisar los textos que digan
   «truncated». Su batería entera.
7. **GUI SIM**: la casilla pasa a «Aproximada (-m 2): xi truncado en 1e-3»,
   ayuda «Por omisión, la exacta»; manual si lo menciona.
8. **atsw-validate**: las filas de `varma_real`/`varma_simulated` con dos
   valores (XITOL 1e-10 y el reportado) vuelven a ser una sola, `equal` a
   1e-6; `recorded.json` regrabado.
9. **Aparte, su propio estudio**: el optimizador en la frontera de
   invertibilidad del MA (c2, c7, WTI–IPC), donde el óptimo depende del camino.
10. Release según `PUBLISHING.md`, con nota en el CHANGELOG de cada paquete:
    «el valor por defecto vuelve a ser la verosimilitud exacta; las cifras
    publicadas con versiones anteriores eran la aproximada con ξ truncado en
    1e-3».
