# Lo que viene

Los pendientes vivían repartidos por las tablas «Orden» de cada diseño, que
está bien para leer un diseño y mal para saber qué toca. Esto los junta.

---

## LA PRIMERA VERSIÓN

**Qué entra** (decisión del analista, 2026-10-04): **fue y drtran con sus
GUIs**, y fug y fuf con ellos, y la madre. drvec sigue en las pruebas pero
**no** va en la primera versión; drvarma tampoco.

**Dónde estamos.** Compila y pasa sus pruebas —motores y GUIs conducidos—
en Linux, macOS y Windows (`docs/PRUEBAS.md`). Falta:

| | qué | notas |
|---|---|---|
| | **la ronda en máquinas reales** | un Windows y un Mac de usuario, sin entorno de desarrollo: `PRUEBAS.md` §5 |
| hecho | **el paquete de Windows** | instalador (Inno Setup, por usuario) y zip: `packaging/windows/`. Sin firmar: SmartScreen avisa |
| hecho | **el paquete de macOS** | `ATSW.app` en `.dmg`, arm64 e Intel, macOS 14+: `packaging/macos/`. Firma ad hoc: Gatekeeper avisa |
| | firmar los paquetes | Apple Developer ID + notarización; certificado de firma de código en Windows |
| hecho | **el manual del alumno** | `docs/manual/`: el caso IPC ← WTI, con capturas y vídeo generados desde el programa |
| hecho | la consola en Windows | asomaba una con cada motor que lanzaba un GUI (y el vistazo congelaba la madre): `lib/sitio` lanza con `CreateProcessW` y `CREATE_NO_WINDOW`, y la CI de Windows lo comprueba. `gui/atsw/BUGS.md` BUG-0001 |
| hecho | el gestor de proyectos multivariantes | los **casos**: ver abajo |

### Los casos: la madre multivariante — HECHO (2026-10-04/05)

Diseño en **`DISENO-casos.md`**, en cuatro pasos, todos en `main` y con la
CI en verde en las tres plataformas (PR #3 a #6):

1. `lib/proyecto`: el **caso** —series en orden, cada una con el modelo con
   que entra y el sha256 de su `.pre`— y sus **corridas**, con linaje, razón
   y una elegida. `pr_borra` no borra un modelo que es entrada de un caso.
2. `drtran_gui --caso C [--corrida c]`, el **alta automática** al estimar
   con series del proyecto, y un caso desfasado deriva uno nuevo en vez de
   tocarse.
3. La madre: la sección **CASOS**, con las entradas y el estado de su
   `.pre`, el árbol de corridas, «Nuevo caso…» con la ventana común, «Abrir
   en drtran», elegir, razón, derivar, borrar y los dos desfases.
4. La conversión de las corridas que drtran_gui registraba como modelos de
   la serie de salida.

Y después (PR siguiente): **la puerta diagonal por corrida** —la conjunta
contra la suma de los `logelf` de los `.out` de fue de las entradas: una
corrida diagonal tiene que cuadrar; con transferencia, se enseña lo que
gana—.

**Lo que queda, fuera de la primera versión:**

- **«Pasar a drvarma»** desde un caso con ciclo: el campo `motor` y la
  acción están diseñados (`DISENO-casos.md` §4), no hechos.
- **Si los `.pre` eran óptimos o especificaciones**, por entrada, como el
  certificado de mtram: hoy la puerta lo delata en la corrida diagonal,
  pero no dice cuál.
- **El recorrido** de drtran —qué enlaces se probaron y por qué se podaron—
  sigue sin guion (`DISENO-escalera.md` §5.4).

### ART entra en el GUI

**Decisión del analista, 2026-10-04:** la última versión de ART está lista
para entrar en el GUI. Falta concretar cuál es esa versión (ART_18.2 está
sin etiquetar; ART_19 se congeló el 2026-10-01) y **cómo** entra —ver las
lecturas de abajo—. Lo que sigue es el contexto para hacerlo bien.

**ART_18 no es una versión de fue.** Es otro programa en C
(`~/Dropbox/SRC/ART/ART_18`, repo `davidesg/art-identifier-c`): un
**identificador automático** de órdenes ARMA/SARIMA —lista corta por AICc
con pesos de Akaike, Hannan-Rissanen, ADF/KPSS, detección estacional y
armónica, ACF/PACF teórica contra empírica— con su propio GUI GTK3
(`art_gui`) y una CLI (`art_cli`). La versión trabajada es la **18.2,
«corrección estadística del identificador»**, sin publicar: su Fase 4
(banco final, `make test`, etiqueta) está abierta.

**La tensión, dicha.** `AUDITORIA-art.md` §5 descartó para el GUI los
auto-ARIMA (`build_model`, `batch_build`): *«Un GUI de control total no
debería tener un botón que decide por ti»*; y `ESTUDIO-atsw-PLAN.md` lo
repite para el uso educativo. En cambio, los contrastes formales (ADF/KPSS,
MEG) **sí** se decidieron traer (2026-09-26, la sección siguiente), y ART_18
los tiene corregidos en C.

**Las formas de entrar**, a elegir:

1. **Traer `art_gui`/`art_cli` como un programa más** del taller, que la
   madre lanza como lanza fug —un asesor que propone, no que decide—.
2. **Traer sólo sus piezas** al GUI de siempre: ADF/KPSS (ya en C y
   cotejados con statsmodels), la detección estacional, la factorización AR.
   Es la línea de la sección siguiente.
3. **Citarlo** en las notas de la versión como el identificador de
   referencia, sin código. (Descartado: la decisión es que entra.)

---

## CASO DE ESTUDIO: el gestor de previsiones

Decisión del analista (17-oct-2026): **se estudia a fondo como caso propio, y
no se empieza hasta cerrar drtran_gui con el sistema como está.** El plan está
en `DISENO-gestor-previsiones.md`; lo que se aprendió de los programas viejos,
en `ESTUDIO-taste-prevision.md`.

**El problema.** No hay nada para gestionar modelos de cara a ejercicios de
previsión consecutivos:
- llega un dato más;
- se prevé desde el nuevo origen con el modelo vigente;
- la previsión se guarda tal como se hizo;
- cuando llega lo previsto, se mide el error;
- de vez en cuando se reestima y se sigue con el modelo nuevo.

En fue se hace a mano (el `.pre`, la añada, las banderas a 0 y fuf), pero con
varios modelos y meses se pierde el rastro de qué modelo, qué dato y qué
previsión.

**Decidido:**
- **Las añadas de datos las decide el analista.** En modo **SPS** se guarda
  el registro de previsiones y se puede ir adelante y atrás por los orígenes.
  En modo **evaluación** de modelos no se guarda el histórico.
- **Los errores los calculan los motores**: fuf en su columna ERR, drtran con
  `-C`, drvarma en el `.recursive`. El gestor los lee y no hace otra cuenta.
- **El modelo se congela**: no se reestima con cada dato, tampoco
  «reestimando la misma ventana». Los parámetros se leen del modelo vigente.
- **Univariante**: fuf ya prevé con todo fijo y la σ² de la estimación.
  Comprobado: las mismas previsiones con las banderas a 0.

**Abierto:**
- **Multivariante**: hace falta un **fuf multivariante** que prevea con los
  parámetros congelados de una corrida. drtran y drvarma con `-estwin`
  vuelven a estimar la ventana.
  - Comprobar primero si un `.cns` con todo fijo ya basta en drtran.
  - Si no, decidir entre una opción de los motores y un programa aparte.
- **La reestimación**: ¿el gestor la propone (cada k orígenes, o cuando los
  errores a un paso se salen de la banda) o es siempre a mano? ¿Alargar la
  ventana o volver a la identificación?
- **El primer alcance** (¿univariantes primero?) y **el sitio** (¿pestaña de
  la madre o programa aparte?).
- ~~Las unidades de la columna ERR de fuf~~ — **aclarado** (13-nov-2026):
  con logaritmos están bien; con λ = 1 salían ×100 todas las columnas menos
  el nivel (fuf BUG-0001, arreglado el 15-nov-2026). Los miles de `CPI_USA_model_AR` venían además de
  un `.fuf.inp` con el factor de reescalado mal puesto. Está en
  `DISENO-gestor-previsiones.md` §2.

## La interfaz en inglés y en otros idiomas

**Decisión del analista, 2026-10-15.** De momento todo en español: la barra y
los menús de fue_gui pasaron al español con sus iconos propios (la barra:
Nuevo, Abrir, Guardar, Estimar, Ver modelo, y Diagnosis ▾, Contrastes ▾ y
Prever ▾ con su menú). **Más adelante**, una interfaz en inglés y en otros
idiomas para todo ATSW. Quedan en inglés, hasta entonces, las pestañas y los
campos de fue_gui («Data Input», «Stochastic Component»…), que vienen del
motor. Cuando se haga, gettext (GLib ya lo trae) y un catálogo por idioma;
los textos de hoy están escritos en el código, sin marcar.

## PENDIENTE: las órdenes de C y de Python, en inglés y las mismas

**Pedido del analista, 15-nov-2026. Necesita un plan antes de tocar nada.**
El objetivo: que las dos suites, la de C (atsw-cli, los GUIs, los motores) y
la de Python (art, drtran, sima, fue-python y los MCP), sean **espejos**,
cada una *golden* de la otra, y que se puedan **usar indistintamente con las
mismas órdenes**. Hasta ahora ha funcionado así; con el tamaño que tienen ya
empiezan a divergir. El porte está en inglés, así que la de C pasa al inglés
(o a mnemónicos), no al revés.

No se hace ahora: es un cambio grande que toca la madre, los cinco GUIs, la
forma en que la madre los lanza, atsw-cli, sus pruebas, el MCP de atsw-us y
atsw-mt, el manual y los guiones de los vídeos. Lo que el plan tiene que
decidir:

1. **Las órdenes y opciones de atsw-cli.** Propuesta de partida:

   | ahora | propuesta |
   |---|---|
   | `proyecto ver / nuevo / itera / razon / elige / caso-nuevo` | `project show / new / iterate / reason / choose / new-case` |
   | `especifica`, `estima`, `prever` | `specify`, `estimate`, `forecast` |
   | `identifica`, `dictamen`, `ficha` | `identify`, `verdict`, `card` |
   | `raices factores / factorizado` | `roots factors / factorize` |
   | `formales`, `anomalos`, `prewhiten` | `formal`, `outliers`, `prewhiten` |
   | `caso-estima` | `case-estimate` |
   | `coste apunta / resumen` | `cost log / summary` |
   | `--muestra --razon --titulo --motor --por` | `--sample --reason --title --engine --by` |
   | `--comprobar --familia integracion\|estacionalidad --sub` | `--check --family integration\|seasonality --sub` |
   | `--episodios --retardos --residuos` | `--episodes --lags --residuals` |
   | `--transformacion --anade-arma --intervencion --media libre` | `--transform --add-arma --intervention --mean free` |
   | `--enlace --desde --diagonal --prever --evaluar` | `--link --from --diagonal --forecast --evaluate` |
   | `--objeto --paso --via --quien --cpu --pared --energia --metodo --fecha --por-que` | `--object --step --via --who --cpu --wall --energy --method --date --group-by` |

2. **Las opciones de los GUIs**, también las anteriores a atsw-cli:
   `--proyecto --caso --modelo --madre --prever --sin-presentacion` en
   atsw_gui, fue_gui, drtran_gui, sim_gui y gtk_fmg, y el modo
   `atsw_gui --ver serie|media-dt|histograma|residuos|diagnosis` (→ `--view
   series|mean-sd|histogram|residuals|diagnosis`). La madre y los GUIs se
   cambian a la vez, o se acepta la forma vieja como alias un tiempo.
3. **El emparejamiento con Python:** cada orden de C con su herramienta del
   porte (p. ej. `estimate` ↔ `estimate`, `forecast` ↔ `forecast`,
   `case-estimate` ↔ el `estimate` de drtran/sima), de modo que el golden de
   una sea la salida de la otra con la misma orden.
4. **Abierta, sin preferencia del analista todavía:** si las claves del JSON
   que devuelve atsw-cli (`serie`, `modelo`, `prevision`,
   `frente_al_diagonal`…) pasan al inglés.
5. **Decidido y hecho ya (15-nov-2026):** las herramientas MCP de atsw-us y
   atsw-mt se llaman como sus parejas de art y drtran (ver «PENDIENTE: el
   asistente»). No espera al plan, porque el asistente es lo que se está
   construyendo.

Lo que **no** cambia: los valores que van al manifiesto y a `costes.csv`
(`por: asistente`/`analista`, el paso) son datos del proyecto, no palabras de
orden; y los mensajes al usuario siguen en español (la interfaz en otros
idiomas es la sección de arriba).

## EL SIGUIENTE PASO: los contrastes formales y el MEG

**Decisión del analista, 2026-09-26.** Traer al GUI `formal_tests` y el MEG:

- **`formal_tests`** — MEG, DCD_f y Shin-Fuller. 1 871 líneas en art.
- **`meg_frequency`** — la frecuencia que el MEG señala.
- **`meg_reformulate`** — reformular el modelo según lo que el MEG dice.

### Por qué esto cierra una pregunta abierta, y no es un encargo más

`AUDITORIA-art.md` §4 los dejó en el grupo C —«lo que se puede pero hay que
decidir antes»— y la razón no era el coste:

> La identificación de esta escuela es **visual** —la ACF, la PACF, la media
> contra la desviación típica, que es lo que fug enseña—. Traerlos al GUI no
> es sólo trabajo: **cambia lo que el GUI enseña**, y el GUI es, por la
> decisión P4, el que se usa para educación y para el analista que quiere
> control total del proceso.

La recomendación de entonces fue: `ar_factorization` sí, **el resto sólo si
decides que el GUI también los enseña**. El analista lo ha decidido: sí.
Queda dicho aquí para que dentro de seis meses no parezca que se coló.

### Dónde estamos (2026-10-14)

**Antes, dos herramientas de identificación que NO son `formal_tests`** —en
art tampoco lo son, y por buenas razones: no contrastan el modelo, ayudan a
elegirlo—. Hechas en `lib/raices`, sin correr el motor, cotejadas con
art-python número a número (`test_raices`, en la batería de `gui/drtran`):

| | qué (en art) | dónde |
|---|---|---|
| hecho | **ADF y KPSS para d = 0, 1, 2** (`unit_root_analysis`): la d de partida, «ADF manda». Los contrastes son los de `engines/art/src/unit_root_tests.c`, compilados tal cual | Identificación, plegado bajo la cabecera |
| hecho | **La factorización del AR** (`ar_factorization`): raíces, amortiguamiento, frecuencia y periodo, ± por el método delta en un AR(2) entero, el aviso de los módulos parecidos (BUG-0103) | Diagnosis → «Factorización del AR…» |

**Los contrastes formales**, lo decidido el 2026-09-26, de más barato a más
caro. Todos reestiman con fue, en DOS ventanas (2026-10-15, lo pidió el
analista): «Orden de integración…» (Shin-Fuller, DCD regular, sobre y
subdiferenciación) y «Estacionalidad (MEG)…» (simplificación estacional, DCD
estacional, MEG, DCD_f; sólo con s > 1). Se abren desde la diagnosis, desde el
menú de la lista y desde la barra de fue_gui (`lib/formales`, `an_formales`). Se corren de uno en
uno sin bloquear, y cada uno se coteja con art-python número a número
(`test_formales`, en la batería de `gui/drtran`, con fue de verdad):

| | qué | coste |
|---|---|---|
| hecho | la simplificación estacional (RV de los armónicos) | una corrida |
| hecho | Shin-Fuller (la raíz real positiva dominante; un AR(p) se parte, BUG-0065) y el DCD regular y estacional | una corrida por contraste |
| hecho | la sobrediferenciación d+1 con testigo y el **par confirmatorio en f = 0** con Shin-Fuller (las reservas del BUG-0011: ley desnuda con deterministas, banda de cuasi-cancelación); la subdiferenciación d−1, **que se pide y no se ofrece** (BUG-0167), con el AR acotado en ρ (BUG-0224) y el reintento del libre (BUG-0236) | dos o tres corridas |
| hecho | **el MEG** (Abraham y Box, 1978): por frecuencia, el modelo S —sin el armónico, con ifadf[f] = 1 y un testigo de sobrediferenciación libre (MA(2) de frecuencia fija, o MA(1) en Nyquist)— y H₀: el testigo en −1. Críticos del par complejo por n (s = 2) y de raíz real en Nyquist (s = 1), de la simulación de SF_MEG. **La reformulación**: «Reformular como estocástica…» deriva S como hijo del modelo (`meg_reformulate`), una frecuencia cada vez. **El DCD_f** del testigo en el reformulado, y el del testigo de Nyquist en θ = −1 (art lo contrasta en +1, como un MA más) | dos corridas por frecuencia |

Las estimaciones de los contrastes se **reinician** como en fue-python
(BUG-0005 de fue): si fue para sin anular el gradiente, otra vez desde donde
paró, hasta tres veces mientras la verosimilitud mejore; y lo que no converge
aun así se marca «dudoso». Los `.inp` que salen de un `.pre` llevan los
coeficientes del `.out` (seis decimales): con los cuatro del `.pre`, un AR(2)
en 1.375800/−0.375801 suma 1 y fue no arranca (RIPC.2 en el MEG).

Quedan fuera, de lo hecho: el DCD de un MA(q) con q > 1 (art tampoco lo
hace); el MEG con la verosimilitud exacta en la frontera, perfilada en una
rejilla, que art recomienda y no usa (el optimizador libre de fue se sesga en
la frontera de orden 2, acumulación 0.82 frente a 0.62), y los críticos del
MEG con media y armónicos en muestra finita (n = 120: 1.63/2.87/5.81), que la
ventana avisa y no aplica; el reintento del BUG-0236 en el DCD regular y el estacional (sí está en
la sobre y la subdiferenciación, como en art); el Shin-Fuller por sobreajuste
cuando el AR no tiene raíz real positiva, y el par de la frontera d−1/d que
cruza dos modelos (BUG-0235). Y de art sigue abierto el fondo del BUG-0011: el
crítico corregido en f = 0 con deterministas.

**No se porta el veredicto encadenado** de art (`describe_formal_tests`, ~950
líneas): es donde viven BUG-0215 y BUG-0232. Cada contraste dirá su número, su
crítico y lo que dice, y un LR no finito saldrá como «no calculable».

### Lo que hará falta

| | qué | notas |
|---|---|---|
| | leer los `.out` que ya traigan MEG | el motor puede estar imprimiendo parte: mirar antes de portar |
| | GSL para las distribuciones | ya es dependencia de `drtran_gui`; de ahí salen los autovalores de `nlatools` |
| | `ar_factorization` primero | es leer el operador AR y sacarle las raíces — dice si hay un AR estacional escondido, y eso **sí** es de la escuela. Es el peldaño barato y el que menos compromete |
| | **las citas del MEG, en el manual del investigador** | la interfaz dice «modelos MEG» (en inglés, «HSM») y no atribuye. Los modelos son de Abraham y Box (1978); los contrastes reúnen a varios autores (HEGY, Gallego y Treadway, entre otros). Hace falta un estudio con citas y atribuciones en el manual del investigador o del usuario, para quien quiera saber más (analista, 18-oct-2026) |
| | decidir **dónde** se enseña | la diagnosis juzga lo que hay; un contraste de raíz unitaria es identificación, no diagnosis. La distinción que el analista hizo con la ganancia vale aquí igual |

**No modificar los motores** salvo defecto, y con el visto bueno — como el de
la división entera del Jarque-Bera.

---

## Pedidos del analista, probando el caso IPC_ES → WTI

- **HECHO — La lista de modelos de la madre, como la quiere el analista**
  (2026-10-07):
  - **Doble clic lanza fue_gui** con el modelo (ya lo hace: `atsw_on_activado`
    → `on_fue`, con el `.pre` si está estimado). Lo que falta: **si el modelo
    ya está estimado, fue_gui tiene que abrir directamente en la consola con
    los resultados** (el `.out`), no en la pestaña de especificación.
  - **Botón derecho sobre el modelo marcado: «Ver el gráfico…»** — los
    residuos con su ACF/PACF y el modelo escrito debajo, el `A<id>.eps` que
    fue deja junto al `.out` (el mismo del `.pdf`), en la ventana de
    gráficos (`lib/preview`), sin pasar por fue_gui. Apagado, con globo que
    diga por qué, si el modelo no está estimado.
- **HECHO — En los casos, «corrida» pasa a «modelo»** y el doble clic sobre un
  modelo del caso lo abre en drtran_gui (2026-10-08, PR #18).
- **HECHO — La página de fue, sin cursiva** (2026-10-08, PR #19).
- **HECHO — La página del modelo en drtran_gui** (2026-10-09): Diagnosis →
  «Gráficos…» → «Serie y ACF / PACF, con el modelo». El gráfico de los
  residuos y debajo TRES ecuaciones: la transferencia en nivel
  (`ln Y = ω(B)/δ(B) B^b ln X + D_t + N_t`), el ruido con sus diferencias y
  la media, y `D_t`, con los armónicos en un sumatorio. Cada d.t. bajo su
  coeficiente; en una fracción la raya llega al más ancho. Va junto al `.out`
  del modelo (`gui/drtran/src/pagina.c`).
  - **HECHO** (2026-10-15): drtran_gui escribe la página de cada ecuación al
    estimar, junto al `.out` (`diagnosis_escribe_paginas`), y la madre la
    enseña con el botón derecho sobre el modelo del caso: «Ver modelo…» (la
    salida) y «Ver la ecuación de X…» (las demás). Borrar el modelo se lleva
    sus páginas.
  - **HECHO** (2026-10-15): abrir un modelo ya estimado del caso carga su
    `.out` en Estimación, Diagnosis y Previsión sin volver a estimar
    (`estima_desde`), y escribe su página si falta.
  - **HECHO** (2026-10-17, era un fallo y no una decisión): el gráfico de
    residuos ponía `σ_w` en las unidades del motor (×refactor: 25 % en el
    IPC, cuando la ecuación dice 0,25 %). La división por el refactor se
    perdió al pasar el gráfico de gnuplot a fugdraw (fue 1.14). Ahora
    `lib/fugplot` recibe las unidades (`FPUnits`) en fue, fug, drtran_gui y
    Anómalos, y dice % sólo en logaritmos. Lo mismo la σ de la ecuación de
    fue con λ ≠ 0 y la tabla de Ajuste de drtran.

## Pedidos del analista: la previsión y la respuesta al impulso en drtran y drvarma (2026-11-11)

- **El gráfico de la previsión de drtran_gui, en el formato del de fue.** Hoy
  los dos dibujan la previsión de forma distinta. Tienen que dar el mismo
  gráfico: la serie, la previsión y sus bandas, con la misma apariencia.
- **La tabla de la previsión de drtran, igual que la de fue, y con la
  salida.** Las mismas columnas y el mismo formato. Tiene que estar también en
  la salida (el `.out`), no solo en la ventana.
- **drtran: comparar previsiones con `-estwin`, como se comparan en SF_MEG.**
  Es decir, estimar en una ventana y prever desde su final, contra lo que se
  observó después. drvarma ya lo hace con `-estwin` (sim_gui, Previsión →
  Evaluación). A drtran le falta la opción.
- **Los gráficos en alta definición de la IRF y de la respuesta escalón (SRF),
  con sus bandas de confianza.** Hoy solo están en tabla. Van como los demás
  gráficos de alta definición (`lib/fugdraw`, al PDF).
- **Auditar «Al cuaderno» en drtran_gui, frente a fue_gui.** El analista no
  tiene claro que la opción sea igual de consistente que en fue. Lo que hay
  hoy: el botón «Al cuaderno» de la ventana de gráficos (`lib/preview`) solo
  sale si el anfitrión define `PREVIEW_CUADERNO` en su `previewhost.h`. Lo
  definen fue_gui (`gui/fue/src/analisis.c`: la entrada va al modelo cargado)
  y la madre (`gui/atsw/src/vistazo.c`). drtran_gui y sim_gui no lo definen.
  El comentario de `lib/preview/preview.h` lo justifica con que «no hay
  proyecto», pero eso ya no es cierto: los dos abren con `--proyecto` y
  `--caso`. La auditoría tiene que decir:
  - qué gráficos de drtran pueden ir al cuaderno: la CCF, los residuos, la
    previsión, la IRF, la página del modelo;
  - a qué objeto se apunta la entrada: el caso y su modelo, como en fue la
    serie y su modelo;
  - si la entrada sale igual que las de fue (título, PNG, enlace al `.out`).
  Después, lo mismo para sim_gui.
- **Lo mismo en drvarma (sim_gui):** el gráfico de la previsión en el formato
  de fue, la tabla igual y en la salida, y la IRF y la SRF dibujadas con sus
  bandas, no solo en tabla.

### Lo que hay (12-nov-2026), y las decisiones

Medido con fuf y drtran sobre IPC_ES ← WTI (`engines/drtran/examples/passthrough`):

- **El gráfico.** fuf tiene su propio `fp_forecast`
  (`engines/fuf/src/fufplot.c`). Arriba, la LRC anual (o el NIVEL si λ≠0):
  las L últimas observaciones y las L previsiones, con bandas a trazos.
  Debajo, **ERR**: los residuos en impulsos bajo su fecha, con ±2σ.
  drtran_gui y sim_gui usan otro `fp_forecast` del mismo nombre, el de
  `lib/fugplot`, con otro diseño (nivel y variación anual, sin ERR).
  **Decidido:** el de fuf, **con sus bandas**: ±1 d.t. en logs y ±2 d.t. con
  λ≠0. fuf no se toca.
- **La tabla.** El `.out` de drtran ya trae la tabla «a la fuf», con las
  mismas columnas, pero con 2 decimales y otra cabecera. La de drvarma es
  otra («FORECASTS…»). La ventana de drtran_gui solo enseña el nivel y la
  variación anual. **Decidido:** el formato exacto de `forecast_table_acii` de
  fuf en drtran y drvarma; los lectores aceptan el viejo y el nuevo.
- **`-estwin` en drtran.** El motor ya lo tiene, y drtran_gui ya lo pasa.
  Lo que falta es lo de SF_MEG. **Decidido:** con la misma ventana se
  evalúan la transferencia y su univariante (el diagonal, `-0`), y salen el
  ratio del RMSE y Diebold-Mariano por horizonte, como `forecast_compare.py`
  y como sim_gui con el diagonal.

### Las fases, cada una en su PR

| fase | qué |
|---|---|
| **P1** ✓ | El gráfico de fuf, a `lib/fufplot`. fuf lo llama de ahí, y su EPS no cambia ni un byte. drtran_gui dibuja con él. La ventana enseña la tabla del `.out` tal cual (`of_tabla`), así que con P2 sale ya en el formato de fuf |
| **P2** ✓ | La tabla del `.out` de drtran en el formato de fuf: sus cabeceras, rótulos, columnas y cuatro decimales, con un espacio garantizado entre campos (ver abajo). `lib/outfcst`, la batería de drtran y `.github/revision/numeros.py` leen la nueva |
| **P3** ✓ | drtran_gui: al evaluar, el diagonal (`-0`) se evalúa solo con la misma ventana, en una corrida aparte, y la tabla da su RMSE, el cociente y Diebold-Mariano (`lib/fcomp`) |
| **P4** ✓ | drtran_gui: la IRF y la SRF dibujadas con sus bandas (`fp_response` en `lib/fufplot`): «Ver el gráfico» en Diagnosis → Transferencias, y en Prever ▾ |
| **P5** ✓ | La auditoría de «Al cuaderno» en drtran_gui y en sim_gui (abajo), y el botón en las dos |
| **P6** ✓ (VARMA) | drvarma añade a su `.out` la tabla de fuf, sin quitar el bloque de antes (lo leen `outvarma` y sim_gui). sim_gui dibuja la previsión con el gráfico de fuf (`of_grafico`, `lib/outfcst`), enseña la tabla tal cual y dibuja la IRF con su acumulada, **sin bandas** |
| **P6** ✓ (VEC) | drvec añade a su `.out` la tabla de fuf (`write_fuf_report`); las d.t. de la variación del periodo y de la anual salen de las mismas `G_m` que la banda del nivel. sim_gui dibuja el VEC con el gráfico de fuf (antes no tenía ninguno) y enseña la tabla, con la banda del 95 % del `.forecast` debajo |

**Lo que queda de P6: llevarla a los portes de Python** (apuntado el
14-nov-2026, leídos drvarma-python `master` 237549e, drvec-python `main`
a7f357f y sima-python `main` 483fe59). En C está hecho y es el oráculo; en
los portes falta, y hoy **la suite dice cosas distintas según por dónde se
entre**: sim_gui (C) da una banda y sima (el MCP, sobre los portes) otra, para
el mismo modelo.

*Lo que hace el C (el oráculo)*

| qué | dónde | PR |
|---|---|---|
| La tabla de fuf (FORECAST REPORT) en el `.out` de drvarma, después del bloque de antes, que se queda | `engines/drvarma/src/escalera.c`; referencia `engines/drvarma/tests/escalera/ref/fc.out` | #130 |
| La tabla de fuf en el `.out` de drvec | `write_fuf_report` y `fuf_var_k`, `engines/drvec/src/drvec.c`; prueba 8af de `engines/drvec/tests/run_tests.sh` | #132 |
| BUG-0004: la IRF de la escalera con Σ y no con Q | `escalera.c`; `engines/drvarma/BUGS.md` | #133 |
| Los errores típicos de la IRF y de su acumulada por el método delta | `irf_delta`, `irf_tabla_se` (`escalera.c`); prueba 10c de `engines/drvarma/tests/escalera/pruebas.sh` | #134 |
| Las bandas por bootstrap paramétrico, `-irfboot N` | `irf_bootstrap`, `boot_simula`, `boot_normal` (`escalera.c`); prueba 10d | #135 |

- **La tabla de fuf, en los dos.** El formato es el de `forecast_table_acii`
  (`engines/fuf/src/usfo.c`), con un espacio garantizado entre campos (BUG-0002
  de fuf):
  - las cabeceras `FORECAST REPORT:`, `VARIABLE NAME:`, `FORECAST ORIGIN :` y
    `LEAD TIME FOR FORECASTING:`;
  - las columnas DATE, LEVEL VALUE/STD, VARIATION QUARTER·MONTH/STD,
    ANUAL/STD y ERR, con cuatro decimales;
  - las H+1 últimas observaciones, con «-» en las d.t., y las H previsiones.

  Las variaciones van sobre el nivel transformado y* = refactor·BoxCox(z) =
  w + det. Bajo log se multiplican por 100/refactor y, si no, por 1/refactor.
  LEVEL va en las unidades de la serie.
- **Las d.t. del VEC, sin segunda ruta (la lección del BUG-10).** El error del
  nivel en h es e(h) = Σ_{m<h} G_m ε_{n+h−m}, con las G_m de
  `level_error_map`. Una variación de k periodos tiene pesos G_m − G_{m−k}
  (con G_{<0} = 0). Así, la d.t. de la variación del periodo (k = 1) y la de
  la anual (k = freq) salen de **las mismas G_m** que la banda del nivel.
- **El ERR del VEC.** Es el error de nivel a un paso de cada observación:
  - en el bloque Y2, el residuo mismo;
  - en Y1, el de W menos B2′ por el de ∇Y2.

  Con `-differenced` no hay tabla, porque los niveles de Y2 no se conocen.
- **El método delta.** O_h = Ψ_h L, con L el Cholesky de Σ. Var = g′Vg en dos
  bloques independientes:
  - **la dinámica**: los parámetros de x salvo los de Q, con la covarianza de
    la tabla de parámetros. El gradiente, por diferencias centrales **a través
    del mismo mapa x → (Φ, Θ) que estima** (`shootx_esc`), con paso
    1e-5·max(1, |x_j|);
  - **Σ**: Cov(S_ab, S_cd) = (S_ac S_bd + S_ad S_bc)/n, gradiente por
    diferencias centrales del Cholesky, con paso 1e-5·√(S_aa S_bb). Con
    `-diagcov` solo varía la diagonal.

  La acumulada suma los gradientes. Sin errores típicos de los parámetros no
  hay tabla, y se dice.
- **El bootstrap.**
  - N réplicas del VARMA estacionario de las w (con su media y la Σ
    ajustada), con un tramo inicial de 50 + 10P que se tira.
  - El generador es **el de drvec**: LCG de 64 bits (6364136223846793005,
    1442695040888963407, semilla 987654321) con Box-Muller.
  - Cada réplica se **reestima** como los datos (la misma escalera, enlaces y
    ceros, desde el óptimo, con elf y sin Hessiana).
  - Las bandas son los percentiles de Efron 2.5, 5, 50, 95 y 97.5, con
    índice ceil(p·nok). Con menos de 20 réplicas buenas no hay bandas.
  - Al `.out` van las bandas del 90 y del 95 %. Entero, a `<base>.irfboot`
    (`what,shock,response,k,point,p2.5,p5,p50,p95,p97.5`), que lee
    `ov_irfboot_file`.
  - Con `-redet` es un error.

*Lo que hay en los portes, y la diferencia*

1. **drvarma-python, la tabla de fuf: no está.** Ni en el `.out` de la
   escalera (`ladder.py`, `report.py`) ni en el de la vía `.inp`.
   `report_forecast.py` es el informe HTML (SPS), no esta tabla.
2. **drvarma-python, las bandas de la IRF: otro método.**
   `irf.irf_fevd_bands` y `Ladder.irf_fevd_bands` sacan los parámetros de
   N(θ̂, cov) y recalculan, **sin reestimar** (Lütkepohl §3.7). No es ni el
   delta ni el bootstrap del C, y es lo que usa sima para el VARMA
   (`impulse_response`, `mcp_server.py`). Su IRF ya es con Σ (el BUG-0004 era
   solo del C).
3. **drvec-python, la tabla de fuf: no está.** `forecast.py` tiene las G_m
   (`forecast_arrays`, `report.level_error_map`) pero `forecast_vec` no
   escribe la tabla.
4. **drvec-python, el C vendorizado es viejo.** `csrc/` es de atsw-gui
   800a540, anterior a #132 y también a **drvec 0.14** (5f61873: el rango con
   `-trend`, caso 4, calibrado por bootstrap). `c_engine.C_VERSION` es «0.13»
   y rechaza un C de otra versión: revendorizar obliga a llevar también 0.14.
5. **sima** usa el bootstrap de drvec para el VEC (`irf_bands`, `mcp_vec.py`)
   y las extracciones de parámetros para el VARMA. Tiene que acabar diciendo
   lo mismo que sim_gui.

*El plan, por repositorio y en este orden*

- **fue-python, la tabla de fuf (0.1.21), lo primero** (apuntado el
  15-nov-2026, leído `master` 14c5402). El C arregló su tabla de previsión
  (fuf BUG-0001, BUG-0002 y BUG-0003, `engines/fuf/BUGS.md`) y el porte tiene
  que decir lo mismo, byte a byte, en `report._fuf_section_forecast_table`
  (src/fue/report.py, ~1485). Hoy se aparta del C así:
  - **la escala (BUG-0001):** multiplica por 100 las variaciones en niveles
    (`100.0 * (...) / refactor`); tiene que ser vs = 100/refactor con λ = 0 y
    1/refactor si no, en las variaciones, sus d.t., la d.t. del nivel y ERR;
  - **ERR:** lo escribe sin escalar (`residuals[res_idx]`); en el C es
    vs · a_t;
  - **los anchos (BUG-0002):** `{level_val:9.4f}{lstd:7.4f}{diff1:8.4f}...`,
    sin separador. El C escribe ahora:
    - la cabecera de 76 columnas de drtran, drvarma y drvec
      (`" +-----…-----+"`, `" |       |       LEVEL        |              VARIATION              |         |"`,
      y las demás de `forecast_table_acii` en `engines/fuf/src/usfo.c`), y un
      borde de cierre al final;
    - la fecha: `"  %2d/%4d"` con freq > 1 y `"     %4d"` con una serie anual;
      `FORECAST ORIGIN : %2d/%4d` o `: %4d`;
    - una observada: `" %11.4f %8s"` (nivel y «-»), `" %9.4f %8s"` (la del
      periodo; «-» en la primera), `" %9.4f %8s"` (la anual; «-» si no hay
      freq observaciones antes o si freq = 1), `" %9.4f"` (ERR, o «-» antes
      de los residuos);
    - una prevista: `" %11.4f %8.4f"`, `" %9.4f %8.4f"`, `" %9.4f %8.4f"` (o
      «-» y «-» con freq = 1), `" %9s"` con «-»;
  - **la anual de las primeras observadas:** con k ≤ freq escribe
    `100·BoxCox(z_k)/refactor`; en el C es «-» (no hay dato un año antes);
  - **las series anuales (BUG-0003):** ya escribe la tabla, pero con las
    columnas anuales llenas; en el C van con «-».
  - **Prueba:** la tabla de cada caso de `engines/fuf/tests/golden/*.out`
    (14), byte a byte en Linux y con tolerancia fuera, desde el mismo
    `.fuf.inp` del corpus; y la de MINK/m01 (anual, `engines/fuf/bugs/
    BUG-0003-repro`). Luego, art-tseries y sima-tseries con la versión mínima
    nueva de fue.

- **drvarma-python** (una versión menor, 0.4.0, porque añade capacidad):
  - *la tabla de fuf* en el `.out` de la escalera, al final del bloque de
    previsión y como en `escalera.c`: un `report._fuf_table` con las mismas
    cabeceras, columnas y decimales. Las d.t. del nivel salen de
    `forecast_level_variances` y las de las variaciones de las mismas ψ, sin
    segunda ruta. Prueba: el bloque, byte a byte, contra `ref/fc.out` del C
    (filtrado como en `pruebas.sh`), o con la tolerancia de fuera de Linux.
  - *`Ladder.irf_delta(H)`*, por omisión en el `.out`: las dos tablas «STD.
    ERRORS OF THE …». El gradiente de la dinámica, por diferencias centrales
    a través del mismo desempaquetado que estima (el equivalente de
    `shootx_esc`), y Σ con su fórmula. Pruebas:
    - la forma cerrada del AR(1) diagonal de la 10c (h = 0..2 y la acumulada
      en h = 1, a 1.5e-4);
    - los números del C en el caso `fc`.
  - *`Ladder.irf_bootstrap(H, N, seed=987654321)`*: el generador de drvec
    portado tal cual (`drvec-python/src/drvec/rng.py`, la clase `Rng`, ya lo
    tiene; se reutiliza o se copia, sin un tercero), la reestimación de cada réplica y
    `<base>.irfboot` con el formato del C. Pruebas:
    - dos corridas dan el mismo fichero;
    - la banda del 90 % casa con la del delta a menos de un 30 % en h = 0..2
      (la 10d);
    - el `.irfboot` del C para el mismo modelo, réplica a réplica donde la
      trayectoria lo permita.
  - *`irf_fevd_bands`*: se queda solo para lo que el C no tiene, las bandas
    de la FEVD (decidido, abajo). Para la IRF ya no se usa.
- **drvec-python** (0.2.0):
  - revendorizar `csrc/` desde el `main` de atsw-gui con
    `tools/vendor_drvec_c.py`, `C_VERSION` a «0.14» y las pruebas de oráculo
    (`tests/test_bundled.py`) en verde;
  - portar lo de 0.14: el rango con `-trend` en el caso 3 / `-case pre`, r
    pendientes de W por rango y `simulate_h0` con d·(t − t_c);
  - portar `write_fuf_report` y `fuf_var_k` a `forecast.py`/`report.py`, con
    las G_m que ya están. Prueba: la 8af del C (una tabla por serie; en
    h = 1 la d.t. del periodo es la del nivel; con h ≤ freq la anual también;
    las variaciones son diferencias de niveles) y el `.out` del C byte a byte
    en el caso danés (`-f 6`).
- **sima-python**:
  - el VARMA: `impulse_response(bands=True)` con el delta por omisión y
    `irf_bands` con el bootstrap, como el VEC. La misma herramienta para los
    dos tipos de ajuste, que hoy ya existe para el VEC;
  - `forecast` enseña la tabla de fuf de los dos tipos;
  - las versiones mínimas de drvarma y drvec en `pyproject.toml`.
- **atsw** (la suite en PyPI): una versión que recoja las tres.

*Decidido (14-nov-2026)*

- **La IRF, como en C**: el método delta por omisión y el bootstrap como
  opción, en drvarma-python y en sima, para el VARMA y para el VEC. Las
  extracciones de parámetros de drvarma-python (Lütkepohl §3.7,
  `irf_fevd_bands`) quedan **solo para las bandas de la FEVD**, que el C no
  tiene. Para la IRF dejan de usarse, y se dice en su documentación.

**La auditoría de «Al cuaderno» (P5, 12-nov-2026).**

- **Lo que había.** El botón «Al cuaderno» de la ventana de gráficos
  (`lib/preview`) sale solo si el anfitrión define `PREVIEW_CUADERNO`. Lo
  definían fue_gui (la entrada va al modelo cargado) y la madre (al vistazo,
  al modelo por su `.out` o al caso por su ruta). drtran_gui y sim_gui no lo
  definían, y `preview.h` lo justificaba con «no hay proyecto», que ya no era
  cierto: los dos abren con `--proyecto` y `--caso`.
- **Qué gráficos pueden ir al cuaderno.** Todos los que abren su ventana:
  - drtran_gui: la CCF preblanqueada, los residuos (serie y ACF/PACF,
    histograma, CCF), la previsión, la respuesta al impulso y la página del
    modelo;
  - sim_gui: la CCF de la identificación, la previsión y la página del
    modelo.
- **A qué apunta la entrada.** Al caso y a su corrida, donde fue apunta a
  la serie y a su modelo. La CCF de la identificación es de antes de
  estimar, así que lleva el caso y no lleva corrida.
- **¿Sale igual que en fue?** Sí. El título va con el caso donde fue pone la
  serie («Previsión de IPC — caso C1 / c02»). La procedencia lleva Proyecto,
  Caso, Corrida, Informe (el `.out` de donde sale el dibujo: el de la
  previsión si es la previsión) y Gráfico, y luego el PNG de la página que
  se ve, con su pie. La arma `cu_grafico_caso` (`lib/cuaderno`), la misma en
  los dos.
- **La madre, también (13-nov-2026).** Su rama de casos (`vistazo.c`)
  titulaba «Gráfico — caso C1 / c02» y no ponía Informe; ahora la arma
  `cu_grafico_caso` y las tres dicen lo mismo. Y no se ejecutaba nunca: lo
  único que la madre abre de un caso es la página de una ecuación
  (`C1_c01_IPC.pdf`), y `pr_caso_de_ruta` solo conocía `.out`, `.dag`… Ahora
  es de la corrida todo fichero suyo que empiece por `<caso>_<corrida>` y siga
  con `.` o `_`.

**Un defecto de fuf, sin tocar** (lo vio P2): `forecast_table_acii`
(`engines/fuf/src/usfo.c`) escribe los campos pegados (`%9.4f%7.4f…`). Con
un nivel de 1000 o más, el valor se junta con la fecha (` 12/20241234.5678`),
y con una desviación de 10 o más, con el número de al lado. La tabla se lee
mal a ojo y no se puede leer a máquina. Era su BUG-0002 (`engines/fuf/BUGS.md`),
arreglado el 15-nov-2026 con el diseño de drtran: un espacio entre campos.
Tampoco copia otras dos cosas de fuf: con λ ≠ 0 la variación va en las unidades
de la serie (fuf la multiplica por 100), y con λ < 0 no escribe la segunda
tabla de fuf (bandas y nivel transformado), porque la de drtran ya da el nivel
deshecho.

## Lo demás, por documento

### `DISENO-anomalos.md`

- **§7.4** — el mismo interruptor de calibrar en el **vistazo**, sobre la
  serie *sin* modelo. Es donde la calibración de verdad decide, porque es
  donde se eligen los órdenes.

### `DISENO-intervencion.md`

- **§5.5** — la comprobación de **Treadway sobre el `.out` del hijo**: leer si
  la forma elegida resolvió el suceso o lo dejó a medias. Cierra el círculo
  —hoy la superposición lo estima *antes*, sin motor— y las piezas están:
  `lib/outfile` más `lib/anomalos`.
- **§5.4** — el peldaño 2 estimado de verdad, para poder comparar con el 1 por
  algo que no sea el AIC.

### `DISENO-muestras.md`

- **paso 6** — renombrar la clave de una serie. El menos urgente.

### `DISENO-prevision.md` — CERRADO (14-nov-2026)

El fichero se borró con la reversión del 23-sep y no se rehace: su sitio es
`DISENO-gestor-previsiones.md`. El acta está en su §3.3; la evaluación
ex-post, en su §3.5 y, contra el univariante con la misma ventana, en
drtran_gui y sim_gui (P3, P6); lo que valía del documento viejo, en su §2bis.

- ~~sim_gui: Diebold-Mariano en la evaluación~~ — **hecho** (14-nov-2026):
  las columnas «DM» y «p», con el VARMA y con el VEC, con `fc_dm_errores` de
  `lib/fcomp` (el mismo contraste que drtran_gui). Con un VARMA, el dato sale
  del `.pre` de cada serie, porque los `.recursive` de drvarma no lo traen,
  y si los pares no dan el RMSE del `.out` no se muestra el DM.

---

## HECHO (22-oct-2026): el arranque, la presentación y el icono

Pedido del analista (18-oct-2026), hecho después del diseño de la madre.

- **La ventana de presentación** (`gui/atsw/src/presentacion.c`). Lleva el
  icono, la versión y los créditos con la redacción del analista. Mientras
  se ve, corre la comprobación de la instalación.
  - Si no falta nada, se cierra sola a los 2,5 s y abre la madre.
  - Si falta algo obligatorio, se queda abierta con el informe: qué falta
    y cómo se arregla en esta plataforma, con «Copiar el informe» y
    «Continuar».
  - `--sin-presentacion` la salta.
- **La comprobación**: los motores (fue, fuf, fug, drtran, art), los GUIs,
  los esquemas de GSettings y los cargadores PNG y SVG de gdk-pixbuf.
  - Se buscan donde los busca la madre al lanzarlos (`atsw_programa`).
  - Lo opcional se dice en gris y no es un error: el SVG, drvarma y drvec
    (aún no van en el paquete) y el asistente (uv).
  - El mismo informe, a mano, en Ayuda ▸ «Comprobar la instalación…».
- **El icono**: el de la web.
  - Dentro de los programas lo dibuja `at_logo` (lib/barra) con cairo, sin
    cargador de SVG. Es el de todas las ventanas de los cuatro GUIs y el de
    «Acerca de».
  - En los paquetes: `lib/windows/atsw.ico` va en cada .exe (utf8.rc) y en
    el instalador; `packaging/macos/atsw.icns`, en ATSW.app. Los genera
    `packaging/icono/hacer.py`.

## PENDIENTE: revisar atsw-gui contra atsw 2.2.0 (Python)

Publicado el 19-dic-2026 (`pip install atsw`), con cambios importantes. La
próxima versión de atsw-gui espera a esta revisión (decisión del analista,
19-dic-2026). El detalle de cada paquete está en su CHANGELOG. El resumen, en
el de art-python, sección «atsw 2.2.0».

| | qué | notas |
|---|---|---|
| | **janus entra en la suite** | `janus-tseries` 0.2.0: previsión y seguimiento. Lee los ficheros de los motores y no prevé. `atsw-mcp` lo registra con art, mtram y sima. El asistente de atsw-gui debería ofrecerlo |
| | las versiones de los motores | fue 0.1.23, pyfug 2.1.1, art-tseries 0.2.7, drtran 0.2.8, drvarma 0.4.0, drvec 0.1.3, sima-tseries 0.2.5. Hay que comprobar que lo que atsw-gui lanza o compara (MCP, ejemplos, goldens) sigue casando con ellas |
| | ruedas abi3 de fue y drvarma | una rueda por plataforma para todo CPython ≥ 3.10. Si el empaquetado de atsw-gui copia o elige ruedas, revisarlo |
| | sima: `estimate` devuelve una lista | el informe y sus figuras, no un texto. El preflight de atsw tuvo que adaptarse (art-python `e841dee`). Lo mismo para quien lea su salida desde atsw-gui |

## PENDIENTE: la presentación pública — el canal de YouTube

Pedido del analista (25-oct-2026): ATSW tiene su propio canal, y los vídeos
de cada análisis van allí, uno por análisis (univariante, transferencia…).
La web y el MP4 de la release se quedan como alternativa.

| | qué | notas |
|---|---|---|
| | **crear el canal** (lo hace el analista) | cuenta de marca «ATSW» desde un Gmail personal (las cuentas de la UCM pueden tener YouTube restringido); handle `@atsw` o, si está cogido, `@atsw-series`; verificar con el teléfono (youtube.com/verify), sin lo cual no hay miniaturas propias |
| | imagen y banner del canal | imagen 800×800 con el icono de ATSW; banner 2560×1440 legible en el móvil; descripción con la web, GitHub y los créditos con la redacción de siempre |
| | la ficha de cada vídeo | título y descripción sacados de las fichas de la web, capítulos con las marcas de tiempo de las escenas, subtítulos en español (.srt) desde el guion de la narración, miniatura 1280×720 |
| | subirlos (el analista, en YouTube Studio) | a mano: la API exige un proyecto de Google Cloud auditado, o lo subido queda privado; primero «oculto» para revisar, luego público; una lista de reproducción en el orden univariante → transferencia |
| | la web y las notas | cada ficha de `web/index.html#videos` incrusta su vídeo de YouTube, con la descarga del MP4 debajo; el enlace al canal en el pie y en las notas de la v0.2.0 |

## PENDIENTE: el descriptivo de la suite — llegar a un consenso

Planteado por el analista (30-oct-2026). «La suite Box-Jenkins-Treadway» era
cierto mientras ATSW era univariante, intervención y transferencia. Con sima
ya no lo es: quien lea «VARMA-VEC» no lo encuentra en Box y Jenkins. La
escalera desde los modelos univariantes sí viene de Jenkins y Alavi y de la
tradición oral de Treadway, pero ellos nunca vieron un VARMA-VEC. Y sima no
siempre sube la escalera: también entra por el vector (Tiao y Box), y usa a
Lütkepohl y a Poskitt. **Hay que aclararlo en las próximas versiones de
ATSW, sin quitarle nada a la autoría de Treadway.**

Criterios de la conversación:

- La etiqueta Box-Jenkins-Treadway se queda donde es literal: **art y
  drtran**, cuyo descriptivo actual es cierto, y la GUI y la web mientras solo
  tengan univariante y transferencia.
- Los nombres de autores no van en el descriptivo de la suite. Cada nombre
  que se pone invita a preguntar por el que falta. Las citas van en la
  documentación de cada método.

Propuesta de partida (sin decidir):

> **ATSW — A Time Series Workshop: from univariate analysis to multivariate
> systems.** Univariate, intervention and transfer-function models in the
> Box-Jenkins-Treadway methodology; VARMA and cointegrated VARMA-VEC systems by
> exact maximum likelihood. Three MCP assistants, one for each rung: art, mtram
> and sima.

| | qué | notas |
|---|---|---|
| | **revisar todos los descriptivos de la suite** | inventario del 30-oct-2026, en las filas siguientes; un texto acordado, en inglés y en español |
| | `atsw` en PyPI | `art-python/atsw-suite/pyproject.toml`: «the Box-Jenkins-Treadway suite (… multivariate VARMA and cointegrated VEC)». Es el caso más claro. Se cambia con una versión nueva de atsw |
| | la cabecera de la suite | `art-python/atsw-suite/README.md` («ATSW — Box-Jenkins-Treadway time series suite» y la sección «Background — a modern Box-Jenkins-Treadway») y `art-python/llms.txt` |
| | este repositorio | `README.md` («la suite Box-Jenkins-Treadway») |
| | la web y la GUI, cuando lleguen los sistemas | `web/index.html` (meta y h1), `gui/atsw/src/main.c`, `gui/atsw/src/presentacion.c`, `packaging/linux/deb.sh`. Hoy son ciertos: ARIMA, intervención y transferencia |
| | sima | sus descriptivos (README, PyPI, instrucciones del MCP), para que digan las dos rutas sin nombrar escuela |

## HECHO (12-nov-2026): los wheels de macOS, para macOS 11 en los dos procesadores

Propuesta del 31-oct-2026, hecha para las próximas versiones de fue, drvarma
y drvec: los wheels de PyPI siguen el criterio de los `.dmg` de atsw-gui
(#101), que llegan a macOS 11 en Apple Silicon e Intel. Hasta fue 0.1.19,
drvarma 0.3.1 y drvec 0.1.0 se publicaba sólo `macosx_14_0_arm64`, compilado
en `macos-14`, que GitHub retiró el 2-nov-2026; un Mac Intel recibía el wheel
puro, con los motores en Python y drvec sin su binario.

| | qué | cómo quedó |
|---|---|---|
| HECHO | Apple Silicon: `macosx_11_0_arm64` | en `macos-15` con `MACOSX_DEPLOYMENT_TARGET=11.0`; fue y drvarma compilan la GSL 2.8 (la del bottle de Homebrew que usaban) desde el código fuente, estática, para 11.0 (`tools/build_gsl.sh`, sha256 comprobado); drvec ya compilaba la 2.7.1 |
| HECHO | Intel: `macosx_11_0_x86_64` | en `macos-15-intel`, igual |
| HECHO | la comprobación | `tools/check_macos_minos.py` en los tres: el workflow se para si algún Mach-O pide más de 11.0 (`otool -l`, `LC_BUILD_VERSION minos`) o no es de la arquitectura del wheel |
| HECHO | fue `wheels.yml` | fue-python #4 (550be7b) |
| HECHO | drvarma `publish.yml` | drvarma-python #16 (415d081) |
| HECHO | drvec `publish.yml` | drvec-python #9 (684fd22); sus pruebas de humo también en `macos-15-intel` |
| HECHO | sólo tests | drvec `tests.yml` → `macos-15` (#9); art `preflight-atsw.yml` → `macos-15` (art-python #9) y, con `suites`, las siete suites contra lo instalado de PyPI en macOS arm64, Intel y Windows (art-python #10, e7af1a1) |

Validado con los workflows manuales, sin publicar: fue 43101875691, drvarma
43101880550, drvec 43101885358. Los diez wheels de macOS de fue y de drvarma
y los dos de drvec declaran `minos 11.0` con su arquitectura, y el binario de
drvec corre en Intel con el motor en C de drvarma.

**Al publicar:** fue y drvarma antes que drvec. Las pruebas de humo de drvec
en Intel exigen el motor en C de drvarma, así que su wheel x86_64 tiene que
estar ya en PyPI.

Ficheros por release, contando el sdist y el wheel puro:

| | hasta ahora | desde la próxima |
|---|---|---|
| fue | 32 (30 binarios) | 37 (35 binarios) |
| drvarma | 32 (30 binarios) | 37 (35 binarios) |
| drvec | 6 (4 binarios) | 7 (5 binarios); 9 (7) si se añade musllinux, aplazado |

Queda abierto, aparte: drvec-python #10, el bug `py-tests-exact-gsl-v3`.
`ubuntu-latest` pasó a Ubuntu 26.04, cuya GSL amd64v3 mueve la 12.ª cifra, y
las pruebas de humo de Linux del sdist y del wheel (con drvarma desde git)
fallan las comparaciones byte a byte. Los wheels publicados no están
afectados.

## PENDIENTE: el asistente

- **El asistente: una terminal con un MCP a medida (MTM) de los motores**,
  pedido del 19-oct-2026. Estudio y decisiones abiertas en
  `ESTUDIO-terminal-mcp.md`. En la comprobación de arranque entra como
  opcional.
- **Por dónde va (15-nov-2026), según la §8 del estudio.**
  - Fase 0 (#71): hecha, al día tras el release conjunto. Queda la prueba a
    mano con los clientes (Claude Code, Codex, Gemini CLI, CodeWhale), que es
    del analista (`docs/ENSAYO-clientes.md`).
  - Fase 1a, atsw-cli: completa. `proyecto` (ver, nuevo, itera, razón,
    elige, caso-nuevo), `dictamen`, `raices`, `ficha`, `coste`, `formales`
    (#150), `anomalos` (#151) y `prewhiten` (#152), cada una con las mismas
    funciones que su ventana y cotejada con art o con el motor.
  - Lo siguiente es la fase 1b: `atsw_gui --ver` y los MCP `atsw-us` y
    `atsw-mt` sobre atsw-cli y los motores.
  - **Los nombres de las herramientas, como en Python (decisión del
    analista, 15-nov-2026).** Las herramientas de `atsw-us` y `atsw-mt`, y sus
    argumentos, se llaman como sus parejas de art y de drtran: `guion_map`,
    `identification_analysis`, `new_version`, `write_inp`,
    `estimate_and_diagnose`, `diagnose`, `formal_tests`,
    `residual_outlier_scan`, `ar_factorization`, `full_report`,
    `generate_forecast`, `guion_annotate`, `guion_adopt`, `plot`; en MT,
    `identify_link`, `load_pre`, `estimate` (con `horizon` y `window`, como
    `forecast` y `evaluate` de drtran) y `open_case`. Argumentos `series`,
    `model`, `sample`, `reason`, `why`… Se corrige ya porque el asistente es
    lo que se está construyendo: cada herramienta nueva nace con el nombre de
    su pareja. Por qué: un asistente que ya conoce el protocolo de art lo
    usa aquí sin vocabulario nuevo (menos instrucciones, menos cómputo), y
    lo que se hace en un proyecto se lleva a otro. Las palabras de atsw-cli que hay debajo no cambian todavía (ver
    «Las órdenes de C y de Python, en inglés y las mismas»).
  - **Las instrucciones de atsw-us, completas (15-nov-2026):** el protocolo
    de nodos de art recortado a sus herramientas (11 KB), y
    `factorized_model` (`raices factorizado`). Al escribirlas salieron dos
    huecos, que las instrucciones declaran:
    - **los armónicos — HECHO (15-nov-2026):** `atsw-cli especifica
      --armonicos N|todos` (N pares cos/sin, o el paquete entero con alter,
      solo con D = 0) y `--pascua` (mensuales), con `id_anade` de lib/inpdet;
      en atsw-us, `write_inp` con `n_harmonics`, `seasonal` y `easter`, los
      nombres de art.
    - **la ecuación estimada en texto — HECHO (15-nov-2026):** `atsw-cli
      ecuacion` da el bloque de estimaciones del `.out` tal cual, con la t de
      cada parámetro, el nombre de cada determinista (casado con el `.inp`),
      σ, la log-verosimilitud y el hessiano; y `model_equation_display`, su
      pareja de art. No se transcribe a otra forma, para no tocar fue: la
      ecuación en dos líneas, como la de art, pediría un modo de texto en el
      motor, y eso espera a una decisión.
  - **El extra Python, en un proceso aparte (15-nov-2026):**
    `boxcox_analysis` e `intervention_ladder`, las herramientas de art
    (art-tseries 0.2.3) llamadas desde `python -m atsw_mcp.extra`, con la ruta
    de `atsw-cli proyecto ruta` y su línea en `costes.csv` con `via: python`.
    La sobreparametrización de art son los pares con |r| ≥ 0,7, y eso ya lo
    da `diagnose` en C. Quedan en art-python, sin portar: verificar un
    óptimo, comparar versiones y `guided_intervention`.
  - **El `.cns` de atsw-mt (15-nov-2026):** `atsw-cli caso-estima
    --restriccion "NOMBRE = VALOR"` (se repite), detrás de las heredadas de
    `--desde`; el juez es drtran, y si rechaza un nombre su mensaje sale en
    el fallo. `caso-estima` devuelve la tabla de parámetros del `.out` tal
    cual, de donde salen los nombres. En atsw-mt, `estimate(constraints=…)`.
  - **atsw-sis, primer paso: el VARMA (15-nov-2026).** `atsw-cli
    caso-puerta` (la puerta del diagonal, artefacto del caso, con las CCF de
    sus residuos par a par) y `caso-estima` de un caso de SIM (`--p --q
    --diagcov --enlace A<-B --cero`), con lib/sistema y lib/outvarma, como
    sim_gui; la corrida solo se guarda si drvarma deja resultados. El buscador
    de motores de atsw-cli mira ya `engines/drvarma` y `engines/drvec`: sin
    ellos, el PATH daba el drvarma de Python. En atsw-sis, `guion_map`,
    `load_pre`, `run_gate`, `estimate` y `open_case`, con los nombres de sima,
    y las instrucciones de sima recortadas a la parte VARMA.
  - **atsw-sis, segundo paso: el rango y el VEC (15-nov-2026).** `atsw-cli
    caso-rango` (drvec -lrtest, artefacto del caso, el mismo fichero que
    sim_gui), `caso-estima --r` (el VEC, con `--normaliza` y `--caso-det`) y
    `caso-exogeneidad` (alfa_i = 0 por LR, serie a serie). EL BOOTSTRAP SE
    OFRECE SIEMPRE, y es lo recomendado para decidir el rango (decisión del
    analista): tarda minutos, así que va APARTE —`--bootstrap B --aparte`
    lanza drvec suelto (lib/sitio, `sitio_lanza_suelto`) y `--estado` lo sigue
    por su `.boot`—; nada parcial es un resultado, y uno ya terminado no se
    pisa. En atsw-sis, `rank_test`, `job_status`, `job_result`,
    `estimate_vec` (se niega sin bootstrap salvo `theory`) y
    `test_restriction`. `modelo_del_vec` de sim_gui pasa a lib/sistema
    (`sis_vec_desde`). El bootstrap EN PARALELO, que quitaría la espera, es
    una propuesta para drvec sin decidir: engines/drvec/TODO.md, MEJORA-4.
  - **El avance de los trabajos aparte, en la barra de estado de la madre
    (pedido del analista, 15-nov-2026: «así el analista sabe lo que está
    pasando»).** Primero el contrato, lib/trabajo: un `.trabajo` junto a lo
    que el trabajo escribe (qué, de qué, el proceso, cuándo empezó, quién, el
    total de pasos, el fichero que los cuenta y el del resultado). Lo
    escriben atsw-cli (`caso-rango --aparte`) y sim_gui (su bootstrap, con
    sim_gui como proceso); sim_gui no pisa uno en marcha del asistente. Lo
    siguiente: la madre los mira en el proyecto abierto y los enseña en su
    barra de estado —«C1/rango · bootstrap del rango · 24/57 · quedan ~27 s
    · asistente»—, con clic al caso en sim_gui, el aviso al terminar y el de
    uno que se cayó. Servirá igual para las bandas de la respuesta al
    impulso y los barridos.
  - **atsw-sis, tercer paso (15-nov-2026):** `atsw-cli caso-simplifica` (Tiao y Box: los cruzados con |t| < 1 a cero, una corrida hija, la LR contra la madre) y `caso-estructura` (cada par a cero y cada orden triangular, por LR; `--pasar-mt` da de alta el caso de MT con la salida primero, solo si se pide). En atsw-sis, `simplify` y `structure`.
  - **Lo que falta de atsw-sis:** (4) la
    previsión, la evaluación y las bandas (`forecast`, `evaluate`,
    `impulse_response`, `variance_decomposition`, `irf_bands`). La lógica que
    hoy vive en los ficheros GTK de sim_gui (la clasificación del ajuste, las
    LR de la estructura, el emparejamiento de los errores de la evaluación)
    se mueve a lib/ antes de usarla desde atsw-cli.
  - **Fase 2, primer paso: ver lo que hace el asistente (16-nov-2026).** La
    madre vigila el proyecto con `GFileMonitor` (gui/atsw/src/vigila.c): la
    carpeta del manifiesto y las de los modelos, con los avisos agrupados en
    medio segundo, y relee con la misma función que el foco. Lo nuevo del
    asistente sale en la barra de estado («m04 de IPC, del asistente», «…
    elegido por el asistente»). En la rejilla, la razón de un modelo con
    `por: asistente` empieza con «[asistente]», y su globo lo explica. El
    linaje tiene la columna «Por» y cuenta los pasos del asistente. Prueba:
    la fase `asistente_vigila` de test_gui.
  - **Fase 2, segundo paso: el menú Asistente (17-nov-2026).**
    `gui/atsw/src/asistente.c`, entre SIM y Ayuda (Alt+A):
    - «Abrir la terminal del sistema», en la carpeta del proyecto (§5):
      Windows Terminal o `cmd`, Terminal.app, `$TERMINAL` o
      `x-terminal-emulator`. La barra dice qué escribir.
    - «Preparar el proyecto para el asistente…» pregunta los clientes y
      escribe `AGENTS.md`, `CLAUDE.md`, `.mcp.json`, `.claude/settings.json`,
      `.gemini/settings.json` e `instrucciones_servidor.md`. Lo que ya existe
      no se toca y se enseña el bloque. Codex y CodeWhale, globales: se enseña
      el bloque, no se escribe fuera del proyecto. Sin claves.
    - «Qué ha hecho el asistente…», los pasos con `por: asistente`.
    - «Instalar el asistente…» (uv sync del `uv.lock` de `mcp/atsw_mcp` en la
      carpeta de usuario, §6.2) o «Comprobar el asistente…» (servidores y
      versión, uv, clientes y si el proyecto está preparado).
    - La comprobación de arranque mira los servidores, además de uv.
    Prueba: la fase `asistente_menu` de test_gui.
  - **Falta para que «Instalar» funcione con el paquete**: que el paquete
    lleve `uv` y la fuente de `mcp/atsw_mcp` (`share/atsw/mcp/atsw_mcp`, que
    la madre ya busca). Hoy solo funciona desde el árbol, o con `uv` en el
    PATH.
  - **Fase 2, tercer paso: la ventana Asistente, acoplable (17-nov-2026).**
    `gui/atsw/src/asistente_ventana.c` (§7.6): un solo contenido que se
    mueve entre su ventana suelta y el lado derecho de la madre (un
    `GtkPaned` por fuera de todo), con «Acoplar/Desacoplar», sin destruir
    nada. Cerrar la suelta la esconde. Su estado (visible, acoplada, tamaño,
    posición y separador) es por proyecto y del usuario, en
    `ventanas.ini` (`g_get_user_config_dir()/atsw/`); un proyecto en el que
    nunca se abrió no se apunta. La página «estado»: el botón de la terminal
    del sistema, si el proyecto está preparado, lo último que ha hecho el
    asistente (al día con vigila.c) y lo instalado. En el menú, «Ventana
    del asistente» (Ctrl+Mayús+A) y «Acoplar a la madre». Prueba: la fase
    `asistente_ventana` de test_gui (diez veces suelta y pegada sin perder
    el contenido; al reabrir, como estaba).
  - **Fase 2, cuarto paso: el coste y la ficha en la madre (17-nov-2026).**
    `gui/atsw/src/ficha_gui.c`, con lib/ficha y lib/coste (las de
    atsw-cli): la línea de coste al pie de «Ver modelo…»; Diagnosticar ▸
    «Ficha de confianza…», la misma que `atsw-cli ficha`, con «Comprobar»
    (fi_comprueba con el fue de la madre, apuntado en `costes.csv`) y «Al
    cuaderno»; en el linaje, las columnas «CPU» (el paso) y «Camino» (desde
    los datos), y el botón «Ficha de confianza…» (y doble clic); y en «Qué
    ha hecho el asistente…», la parte del asistente en el proyecto. Prueba:
    la fase `ficha` de test_gui. **Con esto la fase 2 está completa.**
  - **El asistente en el paquete (17-nov-2026).** `packaging/asistente.sh`
    pone en los tres paquetes el `uv` del ensayo (0.12.24, comprobado con
    su sha256) en `bin/` y la fuente de `atsw-gui-mcp` en
    `bin/../asistente/atsw_mcp`. «Instalar el asistente…» copia esa fuente
    a la carpeta del usuario y corre `uv sync --frozen --managed-python
    --python 3.12`, con el entorno, el Python y la caché dentro de esa
    carpeta: unos 140 MB, 8 s con red. El .deb se comprueba en
    `linux-prueba`. Desde las fuentes no se descarga uv: se usa el del PATH.
  - **La terminal, externa en los tres sistemas (decisión del analista,
    17-nov-2026):** las tres distribuciones equivalentes. T1 (VTE) y T2
    (libvterm) quedan para más adelante; ver la nota en §5.1 del estudio.
  - Lo siguiente: el vídeo del asistente, ya con él instalado desde la
    madre.

---

## Fallos conocidos y sin arreglar

Los encontraron las pruebas conducidas y la CI de 2026-10-04; se dejaron
sin tocar porque no bloqueaban las pruebas o porque son del motor. Por
programa:

**fue / fue_gui**

- Al abrir la ventana, Diagnosis, Anómalos y Ganancia salen **encendidos**
  y sin tooltip: `fue_analisis_refresca()` sólo corre cuando cambia el
  nombre de entrada, nunca en `create_main_window` (`gui/fue/src/main_window.c`).
- **macOS (Mac M2, 13-nov-2026, lo vio el analista):** al cerrar la ventana de
  fue_gui, macOS avisa de que la aplicación ha fallado o se ha colgado. Tras
  cerrar el aviso el programa sigue funcionando. Por lo demás, en el M2 todo
  funciona bien. Sin el informe de macOS (14-nov-2026):
  - **Arreglado lo que se ve:** fue_gui era el único GUI que llamaba a
    `gtk_main_quit()` al cerrar sin tener `gtk_main()` en marcha (corre con
    `GtkApplication`); salía «gtk_main_quit: assertion 'main_loops != NULL'
    failed». Ahora termina solo con su última ventana, como los demás. En
    Linux, con AddressSanitizer, cerrar tras estimar, ver el modelo, la
    diagnosis y prever no da ningún error de memoria.
  - **La CI cierra los GUIs de verdad** (`.github/cierre.c`, en
    `gui-humo.sh`): antes los mataba con kill. Ahora tienen que salir solos
    y con 0 en Linux, macOS y Windows; si se caen o se cuelgan al cerrar,
    falla. Los ejecutores de macOS son Macs de verdad.
  - **Lo que vio la CI de macOS** (`gui-cierre`, Apple M1 virtual, macOS
    26.7): fue_gui se cierra bien. La que se colgaba era **la madre**: si se
    cerraba su presentación sin pasar por «Continuar» o Esc (Cmd+W, Alt+F4),
    la madre se quedaba escondida y el proceso vivo sin ventanas. Y sus
    temporizadores usaban memoria ya liberada si se pulsaba Esc antes de los
    2,5 s. Arreglado los dos en `presentacion.c`.
  - **Si vuelve a salir**, el informe está en la app Consola → «Informes de
    fallos» (o en `~/Library/Logs/DiagnosticReports/fue_gui-*.ips`), y el
    botón «Informar…» del aviso enseña el mismo texto.
- En Windows los motores escriben su salida con `\r\n`; la primera línea que
  el GUI enseña en un mensaje de error puede llevar el `\r` (`lib/engine`,
  `first_line`).

**fue y fuf, los motores** (2026-10-17; cada uno en su `BUGS.md` con su repro)

- **fue BUG-0001**: el `.pre` va redondeado (AR, MA y δ a 4 decimales; ω a
  6), así que no es el óptimo exacto. Estimar sobre él vuelve a iterar, y
  drtran hereda el redondeo al mantener fijos los parámetros del `.pre`.
  `engines/fue/BUGS.md`.
- ~~**fuf BUG-0001, BUG-0002 y BUG-0003**~~ — **arreglados** (15-nov-2026):
  la tabla de previsión de fuf, entera. Con λ = 1 ya no sale ×100, los campos
  van separados (el diseño de drtran, drvarma y drvec) y las series anuales
  tienen tabla. Las salidas de referencia de fuf, regeneradas (solo cambia la
  tabla). El porte de Python lo sigue: arriba, en el plan de los portes.
  `engines/fuf/BUGS.md`.

**lib/prewhiten (el reparto de la escalera de drvarma, de drtran y del `-xpre` de drvec)**

- ~~**BUG-0001**~~ — **arreglado** (19-nov-2026, #196): una serie con datos
  ≤ 0 no entraba aunque λ = 1 («dato no positivo para Box-Cox»), ni la serie
  J de Box y Jenkins (el gas) en drtran. Ahora solo se rechaza con λ ≠ 1, como
  en fue, drvec y los portes. `lib/prewhiten/BUGS.md`.

**drvarma / drvarma_gui**

- El motor **sale con 0** cuando la estimación falla («ESTIMATION FAILED: AR
  nonstationary»), y el GUI lo anuncia como éxito. Pasa con el VARMA(1,1)
  por defecto sobre niveles. Es **BUG-0003**, con repro
  (`engines/drvarma/bugs/BUG-0003-repro`); el arreglo, con OK.
- ~~Con `-start ols`, si el arranque de MCO no es admisible, la escalera dice
  que vuelve a cero y no vuelve: arranca del punto de MCO y falla con «AR
  nonstationary». Pasa con el horno de gas por la ruta V, VAR(6). Es
  **BUG-0006**, con repro (`engines/drvarma/bugs/BUG-0006-repro`); el porte
  no lo tiene (su BUG-0028 recoge la homologación).~~ **Arreglado.**
- El motor aborta en el manejador de errores de GSL con datos diminutos (3×2).
- «Use differenced data» en Select VAR Order no hace nada: sólo cambia una
  etiqueta.
- La conclusión de Johansen se escribe con `strcat` en un búfer fijo de
  2048 bytes: desborda con muchas series.
- ~~Las recargas pierden `base_name`~~: **cerrado** desde las pruebas
  conducidas (1915e6e, 2026-10-04): `load_data_file` solo sustituye los
  datos si el fichero nuevo es bueno, y `prueba_carga` lo comprueba (un
  fichero malo tras uno bueno y luego Run). `transform_data` sigue sin
  llamarse: código muerto, que se va con el GUI viejo (DISENO-sim.md S9).

**gtk_fmg**

- Con `--proyecto` y un fichero fuera de la raíz, el manejador del selector
  mueve el espacio de trabajo a la carpeta del fichero y se pierde la raíz
  del proyecto (`gui/fug/src/callbacks.c` ~836).
- Al cargar un CSV, su frecuencia, fecha, nombre de cabecera y el aviso de
  columnas sobrantes no aparecen hasta el primer Save o gráfico, y la serie
  toma el nombre del fichero, no el de la cabecera (`callbacks.c` ~850).

**art / ventana de identificación** (los del motor, en `engines/art/BUGS.md`)

- La ventana enseña el AICc (CSS) y el peso de Akaike de **todos** los
  candidatos (`lib/analisis/an_identifica.c`, columnas `C_PESO` y `C_AICC`,
  ~322-338 y ~825). Desde el 2026-10-09, art-python no ordena por el AICc
  y sólo lo enseña como «[empate: ΔAICc=…]» en los candidatos empatados en
  similitud por el primer puesto, que es el único sitio donde decide
  (art-python BUG-0239). Fuera de ahí la columna invita a leer un ranking
  que la lista no sigue.
- Cuando el F no detecta estacionalidad, la ventana vuelve a identificar
  con `--harmonics off` (#17), pero deja `P` y `Q` en 1. El motor sigue
  proponiendo candidatos estacionales: (1,0)(1,0), (0,0)(1,0) y
  (1,1)(1,1) sobre un AR(1), un ARMA(1,1) y un AR(4) mensuales simulados
  (F p = 0,98, 0,64 y 0,42). En art-python, decidido «sin estacionalidad»,
  el paso 4 no propone candidatos estacionales (BUG-0209). Arreglo: pasar
  `-P 0 -Q 0` en esa segunda identificación.

**drvec** (no va en la primera versión)

- **Su MCP es sima**, no un cuarto asistente (decidido el 2026-10-13). sima
  0.1.0 se cierra sin el VEC, con las tres formas de identificación y sus
  ejemplos (publicada el 2026-10-15, en atsw 2.0.0). El VEC entra en sima 0.2.0, con el porte. Falta la regla de paso
  «≥ 2 series I(1) con realimentación → contrastar el rango», en sima y en
  mtram.
- **El porte a Python.** Decidido el 2026-10-11: la primera versión del porte
  **incluye** `-fixb2row`, `-xpre`/`-xlink`, `-xsys`, `-case pre`/`-trend` e
  `-irfboot` (`engines/drvec/docs/VERSIONS.md` §3, 0.11). Antes de fijar el
  oráculo: BUG-41/42 y `lib/diagmv`; el volcado de la LR* de cada réplica del
  bootstrap (`BASE.boot`); goldens propios de cada opción de esa superficie;
  y las lagunas (`-xsys` con q > 0, rango con exógenas o con `-trend`,
  `-xlink` con `-f`), portadas como rechazo. Después, la etiqueta
  `drvec-v0.12` es el oráculo.
- **Las lagunas, prioridad de la versión siguiente** de drvec y de su porte:
  primero en el C, luego portadas. La lista ordenada, en
  `engines/drvec/TODO.md` («PRIORIDAD»): el rango con exógenas, `-xsys` con
  MA, el rango con `-case pre` (el de `-trend`, hecho en drvec 0.14), la previsión y las bandas con
  exógenas y tendencia, `-beta file`.

- `copias.sh` señala una copia de `lib/fuepre/fue_pre_reader.c` en
  `engines/drvec/src/`.
- Modelos con varios óptimos locales: la referencia de Linux no es el mejor
  (`PRUEBAS.md` §3).

---

## Higiene, sin prisa

- **`/usr/local/bin` tiene instalaciones viejas** (`fug` 1.14, `fue_gui` de
  mayo). No estorban —los GUIs se buscan primero en el árbol de
  construcción, y por eso `atsw_programa` mira ahí antes que en el PATH—
  pero están, y necesitan sudo para irse.
- **`IPC_ES_m04.inp`** quedó huérfano en el proyecto de pruebas: fichero en
  disco que el manifiesto no conoce, de cuando «Derivar» escribía a medias
  desde fue_gui. La próxima derivación lo sobrescribe.
