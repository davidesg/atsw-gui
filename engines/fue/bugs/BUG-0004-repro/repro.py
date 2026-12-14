#!/usr/bin/env python3
"""BUG-0004 (fue): la ecuacion (el .tex y la pagina en PDF) da a un delta el
error tipico del omega de la variable siguiente, y a ese omega el del delta.

El vector de parametros lleva primero los omegas de TODAS las variables
deterministas y despues los deltas de todas (fue.c, [5.1] y [5.2]); el .out
los escribe en ese orden. `equation.c` leia `dev` en el orden en que escribe
la ecuacion, variable a variable (omegas y deltas de la primera, omegas de la
segunda...). Con un delta estimado en una variable y un omega estimado en
otra posterior, los errores tipicos de la ecuacion salen cruzados. Los valores
de los coeficientes no cambian, y el .out es correcto.

El caso: DELTA_dos.inp, sintetica mensual en logaritmos, AR(1) con una
diferencia; un impulso con denominador de orden 1 en 1/2010 y un impulso
en 1/2015. Se estima y se comparan los errores tipicos del .tex con los del
.out, al redondeo con que el .tex los escribe.

Sale con 1 mientras alguno no coincida, con 0 cuando coincidan y con 2 si el
caso no vale. No depende del estado de git.
"""
import pathlib, re, shutil, subprocess, sys, tempfile

AQUI = pathlib.Path(__file__).resolve().parent
BIN = AQUI.parents[1] / "bin" / ("fue.exe" if sys.platform == "win32" else "fue")
if not BIN.exists():
    sys.exit(f"falta {BIN}: make -C engines/fue")

with tempfile.TemporaryDirectory() as t:
    d = pathlib.Path(t)
    shutil.copy(AQUI / "DELTA_dos.inp", d / "DELTA_dos.inp")
    subprocess.run([str(BIN), "DELTA_dos"], cwd=d, capture_output=True, timeout=600)
    try:
        out = (d / "DELTA_dos.out").read_text(errors="replace")
        tex = (d / "DELTA_dos.tex").read_text(errors="replace")
    except OSError:
        print("fue no escribio el .out o el .tex")
        sys.exit(2)

# El .out: valor (error tipico) [n], en el orden del vector de parametros.
bloque = out.split("Omegas for deterministic variable 1:")[1].split("Coefficients for")[0]
del_out = bloque.split("Deltas for deterministic variable 1:")[1]
om = re.findall(r"(-?\d+\.\d+)\s+\((\d+\.\d+)\)", bloque.split("Deltas for")[0])
dl = re.findall(r"(-?\d+\.\d+)\s+\((\d+\.\d+)\)", del_out)
if len(om) != 2 or len(dl) != 1:
    print("el .out no tiene dos omegas y un delta estimados")
    sys.exit(2)
se_out = {"omega de la variable 1": float(om[0][1]),
          "delta de la variable 1": float(dl[0][1]),
          "omega de la variable 2": float(om[1][1])}

# El .tex: \est{valor}{(error)}, en el orden en que se escribe la ecuacion.
deter = tex.split("\\newcommand{\\deter}")[1].split("\\newcommand{\\arr}")[0]
se_tex = re.findall(r"\{\(\\mathsf\{\s*(\d+\.\d+)\}\)\}", deter)
if len(se_tex) != 3:
    print("la ecuacion no tiene tres errores tipicos en su parte determinista")
    sys.exit(2)

mal = 0
for (que, s_out), s_tex in zip(se_out.items(), se_tex):
    dec = len(s_tex.split(".")[1])
    igual = f"{s_out:.{dec}f}" == s_tex
    print(f"{que}: .out {s_out:.6f}   ecuacion {s_tex}   {'bien' if igual else 'MAL'}")
    mal += not igual
if mal:
    print("la ecuacion no da los errores tipicos del .out")
    sys.exit(1)
print("la ecuacion da los errores tipicos del .out")
sys.exit(0)
