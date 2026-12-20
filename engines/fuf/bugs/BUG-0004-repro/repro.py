#!/usr/bin/env python3
"""BUG-0004 (fuf): con un horizonte menor que la frecuencia, fuf se sale de
sus vectores y revienta.

forecast (src/usfo.c, [7]) copia los pesos psi de la serie d4 para
l = 0 ... f-1, un año entero, en vectores dimensionados de 0 a L. Con datos
mensuales y L < 12 escribe fuera: con el IPC de politica_monetaria, L = 1, 3,
6 y 9 terminan en «Segmentation fault»; con L = 11 sale con 0, pero el
comportamiento no está definido. El porte (fue-python, forecast.py) acota el
bucle a min(f, L + 1).

Se encontró el 20-dic-2026 con el .pre de un paseo aleatorio mensual y
`fue -f 6` (la prueba de uso de atsw, art-python).

Sale con 1 mientras fuf no termine con 0 en todos los horizontes de 1 a 11.
"""
import pathlib, shutil, subprocess, sys, tempfile

AQUI = pathlib.Path(__file__).resolve().parent
RAIZ = AQUI.parents[3]
FUE = RAIZ / "engines/fue/bin/fue"
FUF = AQUI.parents[1] / "bin" / "fuf"
PRE = RAIZ / "docs/ejemplos/politica_monetaria/IPC/work/IPC_m01.pre"


def main():
    malos = []
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        shutil.copy(PRE, d / "IPC_m01.inp")
        for h in range(1, 12):
            for f in d.glob("forecast_IPC_m01.*"):
                f.unlink()
            subprocess.run([str(FUE), "IPC_m01", "-f", str(h)], cwd=d,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                           stdin=subprocess.DEVNULL, check=False)
            r = subprocess.run([str(FUF), "forecast_IPC_m01"], cwd=d,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                               stdin=subprocess.DEVNULL, check=False)
            out = d / "forecast_IPC_m01.out"
            if r.returncode != 0 or not out.exists() or "FORECAST REPORT" not in out.read_text(errors="replace"):
                malos.append(f"L={h} (rc {r.returncode})")
    if malos:
        print("fuf falla con un horizonte menor que la frecuencia: " + ", ".join(malos))
        return 1
    print("fuf termina con 0 y escribe la tabla con L = 1 ... 11")
    return 0


if __name__ == "__main__":
    sys.exit(main())
