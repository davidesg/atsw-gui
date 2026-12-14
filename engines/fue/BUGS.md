# Fallos conocidos — fue

## BUG-0001 — el .pre no es el óptimo exacto: va redondeado

**Encontrado:** 2026-10-17, revisando drtran_gui (el `.pre` del caso IPC ← WTI
tardaba 10 iteraciones al volver a estimarlo).
**Dónde:** `src/fue.c`, la escritura del `.pre`: los AR, MA y δ con `%.4f`,
los ω (deterministas) con `%.6f`.

### Síntoma

Estimar sobre el propio `.pre` vuelve a iterar: `IPC_ES_m01_ar1` converge en
22 iteraciones desde el `.inp` y en **10** desde su `.pre`. La verosimilitud y
los números impresos coinciden (`logelf −7.4026486474` en los dos), pero el
`.pre` no es el punto óptimo: es su redondeo. Un coeficiente determinista
pequeño (0.000535) queda con tres cifras significativas.

### Por qué importa

- Rompe la regla del convenio: «corre fue sobre un `.pre` y los números no se
  mueven» (`docs/LADDER_AS_OPTIMISATION.md` de drtran).
- drtran **hereda** el redondeo cuando mantiene fijos los parámetros del
  `.pre` (`-N`, `-X`, `-D`, `-E`, `-M`), y la puerta diagonal no cierra
  exacta.

### Qué se hace

Nada en `fue.c`, `inpcheck.c` ni `fuf.c`. El arreglo va en el escritor:
drvarma BUG-0001. Todo escritor nuevo de `.inp` o `.pre` debe mantener las
cinco líneas libres en 88 caracteres o menos.

### Reproducción

`bugs/BUG-0001-repro/repro.py`: sale con 1 mientras estimar sobre el `.pre`
cueste más de una iteración.

## BUG-0002 — una línea de la cabecera de 89 caracteres o más cuenta como dos (no se arregla: es el formato)

**Encontrado:** 2026-10-25, en la batería de la escalera de drvarma
(`tests/escalera/pruebas.sh`, 10c): «la escalera y la via .inp no llegan al
mismo VAR(1)» con un binario construido desde un árbol con cambios sin
confirmar. Lo dispara drvarma (su BUG-0001).
**Decisión (2026-10-25, el analista): no se toca fue.** Lleva muchos años
leyendo así sin que ningún fichero real lo pise; cambiar un lector que
funciona por un fallo latente arriesga más que el fallo. El límite pasa a
ser parte del formato: **cada línea libre de la cabecera tiene como mucho
88 caracteres**, y lo cumplen los escritores. Los del paquete escriben la
cabecera fija de siempre (`gui/fue/src/file_io.c`, «Input file for program
FUE»); el único que metía texto libre es `drvarma -split`, que no va en el
paquete.
**Dónde:**
- `src/fue.c:319-323` ([3.0], «the first six lines (may contain anything)»):
  cinco `fgets( dumstrg, MAXSTR, inputv )`, con `MAXSTR` 90
  (`include/fue.h:38`, `dumstrg = NEW_STR( MAXSTR )` en `fue.c:142`).
- `src/inpcheck.c:21` (`LABEL_MAX 90`), `:62-66` (`label()`) y `:204-205`
  (el bucle de las cinco líneas): el validador copia la lectura de fue a
  propósito («accepts exactly what fue reads well»), y con ella el límite.
  Es el validador que usan fue, su GUI y la escalera de drvarma
  (`inp_check_fue`, `escalera.c:929` y `:997`) para decidir si un fichero es
  un modelo univariante de fue.
- El mismo patrón en `../fuf/src/fuf.c:263-267` (`MAXSTR` 90).

### Síntoma

Un `.inp` (o `.pre`) cuya cabecera trae una línea de 89 caracteres o más,
sin contar el salto, se rechaza:

    Error in the input file h120.inp, line 6: the frequency must be 1, 4, 12 or 'number' (it is '**')

El mensaje no dice la causa: la frecuencia está bien escrita en su sitio.
Con la línea de 88 caracteres el mismo fichero se lee y se estima.

### Por qué

`fgets( s, 90, f )` lee como mucho 89 caracteres. Si la línea es más larga
no llega al salto: la «línea» 4 se lee en dos llamadas, la quinta lectura
se come el resto de la 4, y la etiqueta de la frecuencia ([3.1]) recibe la
línea en blanco que sigue al banner. El `fscanf( "%s" )` de la frecuencia
lee entonces «**», el comienzo de la etiqueta. El formato dice que esas
cinco líneas son libres y no pone límite de longitud; los lectores que
buscan el separador «requency» en lugar de contar líneas
(`lib/fuepre/fue_pre_reader.c:424-433`, con `FUEPRE_LINE` 512) leen el
mismo fichero sin problema.

### Cuándo pasa

Con cualquier escritor que ponga texto de longitud libre en la cabecera. El
caso medido es `drvarma -split` (`../drvarma/src/split.c:87`): «* Split
from <ruta> by drvarma <versión>». Con la versión de hoy, `git describe`
da la forma con etiqueta (`v0.2.0-4-g3f56422f48`, 20 caracteres, no los 10
del hash que suponía `docs/DESIGN-v5-ladder.md` §6), y la línea de la
batería mide 84; con `-dirty` mide 90 y el fichero ya no se lee. Una ruta
larga (absoluta, por ejemplo) lo dispara sin `-dirty`.

Las notas abiertas «drvarma split header longer than 80 chars» y la del
«-dirty» son este mismo fallo; el umbral medido es 89, no 80. La de
«drvarma.c:176 overflow» es otro (drvarma BUG-0002).

### Qué se hace

Nada en `fue.c`, `inpcheck.c` ni `fuf.c`. El arreglo va en el escritor:
drvarma BUG-0001. Todo escritor nuevo de `.inp` o `.pre` debe mantener las
cinco líneas libres en 88 caracteres o menos.

### Reproducción

`bugs/BUG-0002-repro/repro.py`: deja medido el límite. Escribe el mismo
`.inp` con la línea 3 de 88 caracteres y de 120; sale con 0 mientras fue se
porte como dice el formato (88 se lee, 120 no), con 1 si cambia, y con 2 si
falla el de 88. No depende del estado de git.

## BUG-0003 — el .pre escribe el factor de reescalado con dos decimales: por debajo de 0.005 sale «0.00» y se relee como 1 (ARREGLADO)

**Encontrado:** 2026-11-15, en el estudio de la escala de la suite
(`docs/ESTUDIO-escala.md`). drvec tuvo el mismo defecto en su escritor
(su BUG-44, arreglado con `%.10g`).

### Síntoma

`fue.c` escribe la línea de bandas y factor con `" %.2f"` los dos campos. Un
factor 0.001 se escribe `0.00`, y los cinco lectores hacen
`if (refactor == 0) refactor = 1`. El `.pre` deja de ser el modelo que se
estimó: μ y los ω siguen en las unidades del factor 0.001 y el fichero dice 1.

```
factor del .inp: 0.001   factor del .pre: 0.00
```

Con el mismo formato escriben `inp_write_bare` (`engines/fug/src/inpfile.c`,
que usan la madre y gui/fug) y `gui/fue` (`file_io.c`, que además pasa el
factor por un control de rango 1 a 1000).

### Por qué importa

Es el suelo del formato: hoy ningún fichero de la suite puede llevar un factor
menor que 0.01, que es lo que pediría una serie en niveles de unidades muy
grandes. Como `%.4f`/`%.6f` de BUG-0001, no rompe nada de lo que hay (todo va
a 1 o a 100); limita lo que se puede escribir.

### Arreglo (2026-11-15)

Dos decimales cuando eso es exacto —100 sigue saliendo `100.00`, así que
ningún `.pre` de los que hay cambia un byte— y `%.10g` si no. En `fue.c` y en
`inp_write_bare` (`engines/fug/src/inpfile.c`). Es la misma regla que
`fue.scale.format_refactor` del porte (fue-python 0.1.22). Queda `gui/fue`
(`file_io.c`), que además recorta el factor a su control de 1 a 1000.

### Reproducción

`bugs/BUG-0003-repro/repro.py` (con `NIV_factor.inp`, sintética). Sale con 1
mientras el `.pre` no devuelva el factor del `.inp`.

## BUG-0004 — la ecuación da a un δ el error típico del ω de la variable siguiente (ARREGLADO)

La ecuación del modelo (el `.tex` y la página en PDF, y con ella «Ver modelo»)
escribe bajo cada coeficiente su error típico. En la parte determinista los
leía de `dev` en el orden en que escribe la ecuación, variable a variable: los
ω y los δ de la primera, los ω de la segunda... Pero el vector de parámetros
lleva primero los ω de **todas** las variables y después los δ de todas
(`fue.c`, [5.1] y [5.2]), que es el orden del `.out`. Con un δ estimado en una
variable y un ω estimado en otra posterior, los errores típicos salen cruzados.

```
                          .out       ecuación (antes)
ω de la variable 1     0.008405        0.008
δ de la variable 1     0.117169        0.00     <- el del ω de la variable 2
ω de la variable 2     0.004785        0.117    <- el del δ de la variable 1
```

Los valores de los coeficientes no cambian, el `.out` y el `.pre` son
correctos, y los parámetros del ARMA y de la media no se ven afectados (la
cuenta total es la misma al acabar la parte determinista). Viene de fue 1.13.1,
cuyo `.tex` se reproduce byte a byte: ninguna de las 65 ejecuciones de la
línea base tiene un δ seguido de otra variable con ω estimado, y por eso no
se vio.

### Por qué importa

La página es la hoja del modelo en un caso escrito: un error típico cruzado
cambia el valor t que el lector calcula de un denominador o de la intervención
que le sigue.

### Arreglo (2026-12-14)

`build_deterministic` (`src/equation.c`) cuenta los ω y los δ por separado: el
error típico del ω k-ésimo es `dev[k]` y el del δ k-ésimo, `dev[nω + k]`. El
`.tex` de las ejecuciones que había no cambia un byte; la batería gana
`DELTA_dos`. La página de drtran_gui (`gui/drtran/src/pagina.c`) no lee `dev`
por posición sino cada coeficiente por su nombre, y no lo tenía.

### Reproducción

`bugs/BUG-0004-repro/repro.py` (con `DELTA_dos.inp`, sintética). Sale con 1
mientras algún error típico de la ecuación no sea el del `.out`.

## BUG-0005 — con el primer φ del primer factor AR regular fijo, la ecuación no escribía la parte AR regular (ARREGLADO)

`eq_build` (`src/equation.c`) sólo construye los factores AR regulares si
`Tm.Ia1[1][1] == 1`: es lo que hacía fue 1.13.1 en su fichero LaTeX, y se
conservó para que el `.tex` de la línea base no cambiara. Con ese coeficiente
fijo pasan dos cosas en el `.tex` y en la página:

1. la ecuación no tiene parte AR regular, aunque el modelo tenga factores AR
   regulares, fijos o estimados;
2. los parámetros estimados de esos factores no avanzan la cuenta de `dev`, y
   lo que se escribe después (AR anual, MA, la media) lleva el error típico de
   otro parámetro.

```
factores AR regulares en el .out: 2 (fijo 0.500000, estimado 0.277814)
parte AR regular en la ecuacion: NO
error tipico de la media: .out 0.186946   ecuacion 0.07   (es el del AR estimado: 0.067844)
```

Los valores de los coeficientes y el `.out` son correctos. En la batería lo
tiene `RIPC.3.1` (un AR(1) fijo en 0.944 y un AR(2) estimado): su `.tex` de
referencia, el de fue 1.13.1, da la media como 0.89 (0.00).

### Por qué importa

Un factor AR fijo es lo que deja el contraste de una raíz unitaria o una
raíz impuesta; la página de ese modelo enseña otro modelo.

### Arreglo (2026-12-14)

`eq_build` escribe todos los factores AR regulares, fijos o estimados, salvo
el que tiene todos sus coeficientes fijos en cero: ese factor es el número 1
(es como el `.inp` escribe un modelo sin parte AR) y no se escribe, como
antes. Cambia el `.tex` de tres ejecuciones de la línea base de fue 1.13.1,
y es lo que se quería: `R.2_2` y `R.1_4` ganan su factor fijo
`(1 - 0.94 B)`, y `RIPC.3.1` gana sus dos factores y la media pasa de
0.89 (0.00) a 0.89 (0.02), que es la del `.out`. El porte (`fue.equation`)
hace lo mismo.

### Reproducción

`bugs/BUG-0005-repro/repro.py` (con `AR_fijo.inp`, sintética). Sale con 1
mientras falte la parte AR o el error típico de la media no sea el suyo.
