# La política monetaria: el ejemplo de la forma echelon

Es un proyecto de ejemplo de **Ayuda → Ejemplos** en ATSW. La madre abre una
copia en la carpeta «Ejemplos de ATSW», dentro de tus documentos. Esa copia
es tuya: si la vuelves a pedir, se abre la misma, con lo que hayas hecho.
Para empezar de cero, borra la carpeta.

## Los datos

Cuatro series mensuales de EE. UU., de enero de 1990 a diciembre de 2007
(216 meses), de FRED, la base de datos de la Reserva Federal de San Luis:

- **IPI**, el índice de producción industrial;
- **IPC**, el índice de precios de consumo;
- **WTI**, el precio del petróleo West Texas Intermediate;
- **FF**, el tipo de los fondos federales.

Son las series de los VAR monetarios de la batería de drvarma.

## Lo que ya está hecho

- **IPI/m01**: en logaritmos, con una diferencia; AR(3) por un AR(1) anual,
  la estacionalidad determinista y un impulso en septiembre de 2005.
- **IPC/m01**: en logaritmos, con una diferencia; AR(2), la estacionalidad
  determinista, el impulso de septiembre de 2005 y el escalón de agosto de
  1990.
- **WTI/m01**: en logaritmos, con una diferencia; AR(1) y la intervención de
  agosto de 1990.
- **FF/m01**: en niveles, con una diferencia; AR(3).

Se hicieron en art por la vía guiada. Están estimados con fue y elegidos.

## Lo que queda por hacer

El caso **C1** es el sistema de las cuatro series, en ese orden, que es parte
de la forma echelon. Está por estimar. Ábrelo en sim_gui:

1. la puerta, que pasa;
2. en «3 · Identificación», la ruta V y la búsqueda de los índices de
   Kronecker (Lütkepohl y Poskitt): SC elige 0,1,0,1 y HQ elige 0,1,1,1;
3. la forma echelon 0,1,0,1 por máxima verosimilitud exacta: 26 parámetros,
   frente a los 45 de una VARMA(1,1) completa;
4. la de HQ, 0,1,1,1, y la LR entre las dos.

## Cómo se hizo

- Los `datos.csv` y los `m00` (los datos), con los valores de los `.pre` de
  la batería.
- Los `m01`: esos `.pre`, reestimados con fue.
- El caso, con el sha256 de cada `.pre`.

La batería de atsw-cli comprueba cuatro cosas:

- que el proyecto se lee;
- que el caso lleva el sha256 de cada `.pre`;
- que fue reproduce los `.pre`;
- que los `m00` tienen los datos de su `datos.csv`.

> H. Lütkepohl y D. S. Poskitt (1996), «Specification of echelon-form VARMA
> models», *Journal of Business & Economic Statistics* 14, 69–79.
