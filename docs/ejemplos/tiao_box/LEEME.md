# El horno de gas: el ejemplo de la ruta V

Es un proyecto de ejemplo de **Ayuda → Ejemplos** en ATSW. La madre abre una
copia en la carpeta «Ejemplos de ATSW», dentro de tus documentos. Esa copia
es tuya: si la vuelves a pedir, se abre la misma, con lo que hayas hecho.
Para empezar de cero, borra la carpeta.

## Los datos

Son la serie J de Box y Jenkins: el caudal de gas que entra en un horno
(GAS) y el porcentaje de CO2 del gas que sale (CO2), 296 pares tomados cada
9 segundos. Los datos no tienen fecha: el proyecto cuenta las observaciones
como años desde el 1000, y no es más que un índice. Vienen de
<https://openmv.net/info/gas-furnace>, los mismos del ejemplo `tiao_box` de
sima.

## Lo que ya está hecho

- **GAS/m01**: AR(3) en niveles, con media. Es el AR(3) de Box y Jenkins.
- **CO2/m01**: AR(5) en niveles, con media.

Los dos se hicieron en art por la vía autónoma, con los sesgos de la ruta V:
el objetivo multivariante y un AR puro antes que un ARMA. Las razones de cada
decisión están en el manifiesto. Están estimados con fue y elegidos.

## Lo que queda por hacer

El caso **C1** es el sistema de las dos series, en ese orden. Está por
estimar. Ábrelo en sim_gui y sigue a Tiao y Box (1981), que tratan el vector
entero sin decirle al método cuál es la entrada:

1. la puerta, que pasa: el sistema diagonal reproduce las dos univariantes;
2. en «3 · Identificación», la ruta V: las matrices de Tiao y Box y su M(l),
   que pide un AR(6) (su tabla 12), y la tabla de órdenes por máxima
   verosimilitud;
3. el VAR(6) por la ruta V y «¿Es una red?»: el CO2 no entra en la ecuación
   del gas (no hay retroalimentación) y el gas entra en la del CO2;
4. simplificar: el retardo de tres periodos del gas sobre el CO2.

## Cómo se hizo

- Los `datos.csv` y los `m00` (los datos), como los escribe Datos → Importar.
- Los `m01`: el modelo de art estimado con fue.
- El caso, con el sha256 de cada `.pre`.

La batería de atsw-cli comprueba cuatro cosas:

- que el proyecto se lee;
- que el caso lleva el sha256 de cada `.pre`;
- que fue reproduce los `.pre`;
- que los `m00` tienen los datos de su `datos.csv`.

> G. C. Tiao y G. E. P. Box (1981), «Modeling multiple time series with
> applications», *Journal of the American Statistical Association* 76,
> 802–816.
