# Estudio: autoría y licencias de la suite

*22-dic-2026. Paso previo a los `CITATION.cff` y a la presentación en JOSS. Se
revisaron las líneas de copyright, los banners de los programas, las secciones
de autores de los README y el campo `authors` de pyproject. La lectura se hizo
sobre atsw-gui main (`451cc526`) y sobre la rama principal de cada repositorio
de Python.*

## La regla

**El README de atsw-gui reparte los papeles de toda la suite** (§Créditos):

- **Diseño y construcción:** Arthur B. Treadway y David E. Guerrero.
- **Librerías y motores:** José Alberto Mauricio, con Arthur B. Treadway y
  David E. Guerrero.

Los `CITATION.cff`, las páginas de PyPI y el artículo de JOSS se derivan de ese
reparto. Cada fichero lleva en su cabecera de quién es, y en ninguna se quita a
nadie.

**Los asistentes MCP** (art, mtram, sima y janus) los ha desarrollado David E.
Guerrero. **Hay que consultar si tienen otros autores** antes de cerrar sus
`CITATION.cff`.

## Licencias

Toda la suite es **GPL-2.0-or-later**. JOSS exige el fichero con el texto de la
licencia en cada repositorio.

| Repositorio | Fichero | Estado |
|---|---|---|
| fue-python | `COPYING` | Texto actual de la FSF (el de gnu.org) |
| drvarma-python, drvec-python, sima-python, janus-python | `COPYING` | Texto anterior, con la dirección postal de la FSF; es válido |
| art-python | — | Se añade `COPYING` en el PR #52 |
| drtran-python | — | Se añade `COPYING` en el PR #23 |
| pyfug | — | Se añade `COPYING` en el PR #9, que corrige también el clasificador de PyPI (GPLv2 → GPLv2+) |
| atsw-gui | Por motor: `COPYING` en fue, fuf y fug; `COPYING` y `LICENSE` en drtran y drvarma; sólo `LICENSE` en drvec | |

drtran incorpora literalmente el motor de verosimilitud exacta de drvarma
(`elfvarma.c`, `drvmlest.c`, `qnewtopt.c`, `nlatools.c`, `diagnose.c`,
`forecast.c`). Es obra derivada y por eso va con la misma licencia (README de
drtran, §Licencia).

## Lo que dice cada fuente

### Motores en C (atsw-gui `engines/`)

| Motor | Banner del programa | Cabeceras | README |
|---|---|---|---|
| fue | `FUE 1.14: Copyright (C) 2026 A.B. Treadway & D.E. Guerrero` (`fue.c:127`) | 26 ficheros «José Alberto Mauricio, 1995/1996»; 3 «2026 A.B. Treadway & D.E. Guerrero» | «Copyright (C) 1995-1996 J.A. Mauricio; 2009-2026 A.B. Treadway & D.E. Guerrero» |
| fuf | `FUF 1.10: Copyright (C) 2026 Arthur B. Treadway and David E. Guerrero` (`fuf.c:128`) | Como fue | Como fue |
| drtran | `Copyright (C) 1995-2026 A.B. Treadway, J.A. Mauricio & D.E. Guerrero` (`drtran.c:3969`) | La misma línea en 8 ficheros; 2 son de Mauricio (1995) | Explica la licencia (obra derivada), no la autoría |
| drvarma | — | «1995-2026 A.B. Treadway, J.A. Mauricio & D.E. Guerrero» en 13 ficheros; 4 son de Mauricio (1995) | Repite la línea de copyright |
| drvec | — | «1995-2026 A.B. Treadway, J.A. Mauricio & D.E. Guerrero» en 7 ficheros; **`drvec.c:22` pone a Mauricio primero** | «Based on code by J.A. Mauricio (1995–2006), A.B. Treadway, and D.E. Guerrero»; pide citar Mauricio (2006) |
| GUI de atsw | «Copyright © 1995-2026 A.B. Treadway, J.A. Mauricio y D.E. Guerrero» (`presentacion.c:37`) | Un fichero «David Guerrero 2010» | §Créditos (la regla de arriba) |

Ningún banner explica por qué figuran sus autores: sólo imprimen la línea de
copyright. El criterio que se desprende es este:

- Mauricio aparece donde hay código o método suyo. En fue y fuf es el
  algoritmo de 1995-96. En drvarma, drtran y drvec es el motor de
  verosimilitud exacta, y en drvec además el método de 2006.
- Treadway y Guerrero aparecen por el diseño y el desarrollo desde 2009.

### Paquetes de Python

| Paquete | Copyright en las fuentes | README | pyproject `authors` |
|---|---|---|---|
| fue-python | Mauricio (1995) y «2009-2026 A.B. Treadway, D.E. Guerrero (fue integration)» | «developed by Arthur B. Treadway and David E. Guerrero, based on the algorithms designed and coded by José Alberto Mauricio» | Guerrero |
| drvarma-python | Las de su C | «developed by David E. Guerrero and Arthur B. Treadway, based on the exact-likelihood algorithms designed and coded by José Alberto Mauricio» | Guerrero |
| drvec-python | Las de su C | Sin sección de autores | Guerrero |
| drtran-python | Ninguna propia; menciona «drvarma v.01 (Copyright J.A. Mauricio, 1995)» | Sin sección de autores | Guerrero |
| pyfug | Ninguna propia | «Arthur B. Treadway — diseño original Jenkins-Treadway, FUG 1.x (C)»; «David E. Guerrero — FUG 1.x (C), migración a Python 2.0» | Guerrero & Treadway |
| art-python (art y atsw) | Ninguna | Sin sección de autores | Guerrero |
| sima-python | Ninguna | Sin sección de autores | Guerrero |
| janus-python | Ninguna | Sin sección de autores | Guerrero |

### CITATION.cff

Sólo existe uno, `engines/drvec/CITATION.cff`. Sus autores son Mauricio,
Treadway y Guerrero, en el orden de `drvec.c:22`, y cita como referencia
Mauricio (2006) con su DOI. Está **desactualizado**: dice versión 0.14 y apunta
al repositorio `davidesg/drvec`, que está archivado. Ninguno de los paquetes
publicados tiene el suyo.

## Pendiente

1. **Consultar los autores de los MCP** (art, mtram, sima y janus) y del
   metapaquete atsw.
2. **Mauricio en fue y fuf**: ¿autor, o referencia del algoritmo («based on»,
   como dicen sus README)?
3. **El orden en drvec**: ¿Mauricio primero, como en `drvec.c:22`, por ser su
   método?
4. Con eso, un `CITATION.cff` por repositorio:
   - los autores salen de esta regla;
   - las referencias son los métodos publicados (la tabla 3.1 de la revisión de
     presentación);
   - sin ORCID mientras no se den.
5. Poner al día `engines/drvec/CITATION.cff`: la versión y el repositorio.
6. Una sección «Authors and licence» en los README que no la tienen,
   remitiendo a esta regla.
