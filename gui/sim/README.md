# sim_gui — los sistemas simultáneos (SIM)

El GUI de VARMA (drvarma) y de VEC (drvec). El diseño está en
`docs/DISENO-sim.md`: un solo GUI para los dos motores, como sima, porque
VARMA o VEC se decide dentro del análisis y no al entrar.

    sim_gui [--proyecto FICHERO [--caso C [--modelo c]]] [FICHERO.pre ...]

Parte de ficheros de fue ya hechos (el modelo de cada serie se hace en US) y
no transforma datos. Siete páginas, como drtran_gui, y R · Rango, que solo
aparece con series I(1):

| página | estado |
|---|---|
| 1 · Series | hecha (S2): los ficheros en orden (el de Cholesky), la ventana común |
| 2 · Puerta | hecha (S2): drvarma con p = q = 0 y Σ diagonal; pasa, falla, o el fichero no es un óptimo; la pregunta del rango |
| R · Rango | hecha (S10b): con dos o más series I(1) (d = 1, D = 0), la prueba del rango de cointegración con drvec (`-lrtest`, con bootstrap si hay réplicas, con su avance y «Detener»); las tablas por rango y por comparación, y el rango que propone la regla de sima. El caso mixto (alguna I(0)) lo dice y lo deja a sima |
| 3 · Identificación | hecha (S3): dos vistas, que siguen a la ruta del modelo. **Ruta U:** la rejilla m × m de la CCF de los residuos (las del `.out` de la puerta), la CCF entera al pulsar, los enlaces propuestos, «Al modelo». **Ruta V** (`src/vector.c`, ESTUDIO-ruta-v §4.4): la tabla de órdenes VAR(1..pmax) por MV exacta (LR de cada paso, AIC, BIC, la LR contra el mismo sin cruzados; la diagonal aparte; un VAR por debajo del que anida se repite desde cero), la búsqueda de índices de la forma echelon (`-echelon search`, SC o HQ) y «Al modelo» con el VAR(p) o los índices. y, en la fase 3b, las matrices de Tiao y Box: por cada k los símbolos de R_k, S_k y Φ_k y M(k) con su p, leídos del bloque de `drvarma -matrices` |
| 4 · Modelo | hecha (S3): p, q, Σ, un enlace por par ordenado, opciones avanzadas; la orden de drvarma, antes de lanzar. La ruta (`docs/ESTUDIO-ruta-v.md`, fase 2): U (los univariantes primero), V (Tiao y Box: el AR(p)/MA(q) del vector sustituye al ARMA regular de cada serie) o la forma echelon, con un índice por serie y sin enlaces; el arranque de los cruzados (`-start`) y el contraste del factor de fila (`-factortest`, solo si alguna serie lleva factor anual). Con series I(1), la clase VEC (S10c): r, el caso y la normalización (las r series de Y1), con la orden de drvec |
| 5 · Estimación | hecha (S4): lanza drvarma con el modelo de la 4; cómo acabó (convergió, pared MA, sin converger, falló); con un sistema, cada estimación es un modelo del caso con su padre |
| 6 · Diagnosis | hecha (S4; Estructura en S7: Simplificar con `-zero`, que en la V y en E toca también lo propio; «¿Es una red?», no en la forma echelon; y «Pasar a MT»): la LR contra los univariantes (en la V y en E, contra el mismo modelo sin cruzados), las notas de la ruta V y el factor de fila, el optimizador, las raíces, Hosking, Jarque-Bera, los residuos de cada serie, los parámetros, Σ y el .out. Con un VEC (S10c): la relación de equilibrio (β), el ajuste de cada serie (α, con su t), la búsqueda y la puerta de drvec, los residuos de W (∇Y₂ y ec), los parámetros, Σ y el .out |
| Ver modelo ▾ | hecho (S4b): la página de cada serie, la de fue (`lib/equation`), con los términos cruzados en la línea del ruido. En la V y en E lo propio sale de la tabla del `.out`, no del `.pre`, y en E el contemporáneo AR0 va sin B |
| 7 · Previsión | hecha (S5): la previsión de cada serie en su nivel y su gráfico; la evaluación fuera de muestra contra los univariantes (la misma ventana); la respuesta al impulso y la descomposición, del .out de la estimación. Con un VEC (S10c): la previsión de drvec, la evaluación contra los univariantes sobre los mismos orígenes (la regla de sima) y la IRF y la FEVD en niveles |

Las páginas que faltan dicen qué harán y qué piden.

`make check` (o `sh tests/run_tests.sh`) prueba `lib/sistema` y la ventana
conducida desde el código, con el drvarma y el drvec del árbol y un drvarma
falso cuya puerta falla. Sin servidor gráfico la ventana se salta con una
nota.

Va en los paquetes desde S9.
