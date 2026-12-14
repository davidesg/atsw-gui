#!/usr/bin/env python3
"""BUG-0005 (fue): con el primer coeficiente del primer factor AR regular
FIJO, la ecuacion no escribe ninguna parte AR regular, y los errores tipicos
que siguen se leen de donde irian los de esos factores.

`eq_build` (src/equation.c) solo construye los factores AR regulares si
`Tm.Ia1[1][1] == 1`, como hacia fue 1.13.1 en su fichero LaTeX. Con ese
coeficiente fijo: (1) la ecuacion del .tex y de la pagina no tiene \\arr, aunque
el modelo tenga factores AR regulares, fijos o estimados; (2) los parametros
estimados de esos factores no avanzan la cuenta de `dev`, y lo que se escribe
despues (AR anual, MA, la media) lleva el error tipico de otro parametro.
Los valores de los coeficientes y el .out son correctos.

El caso: AR_fijo.inp, sintetica mensual en niveles, dos factores AR(1)
regulares, el primero fijo en 0.5 y el segundo estimado, y la media estimada.
Se estima y se mira si el .tex tiene la parte AR regular y si el error tipico
de la media es el del .out.

Sale con 1 mientras falte la parte AR o el error tipico de la media no sea el
suyo, con 0 cuando esten bien y con 2 si el caso no vale. No depende del
estado de git.
"""
import pathlib, re, shutil, subprocess, sys, tempfile

AQUI = pathlib.Path(__file__).resolve().parent
BIN = AQUI.parents[1] / "bin" / ("fue.exe" if sys.platform == "win32" else "fue")
if not BIN.exists():
    sys.exit(f"falta {BIN}: make -C engines/fue")

with tempfile.TemporaryDirectory() as t:
    d = pathlib.Path(t)
    shutil.copy(AQUI / "AR_fijo.inp", d / "AR_fijo.inp")
    subprocess.run([str(BIN), "AR_fijo"], cwd=d, capture_output=True, timeout=600)
    try:
        out = (d / "AR_fijo.out").read_text(errors="replace")
        tex = (d / "AR_fijo.tex").read_text(errors="replace")
    except OSError:
        print("fue no escribio el .out o el .tex")
        sys.exit(2)

m = re.search(r"Mean parameter \(mu\):\s+(-?\d+\.\d+)\s+\((\d+\.\d+)\)", out)
ar = re.findall(r"regular AR factor \d+:\s+(-?\d+\.\d+)(?:\s+\((\d+\.\d+)\))?", out)
if not m or len(ar) != 2 or ar[0][1] or not ar[1][1]:
    print("el .out no tiene un factor AR fijo, otro estimado y la media")
    sys.exit(2)
se_mu = float(m.group(2))
t = re.search(r"\\newcommand\{\\ifmu\}\{.*?\{\(\\mathsf\{\s*(\d+\.\d+)\}\)\}", tex, re.S)
if not t:
    print("la ecuacion no tiene la media")
    sys.exit(2)
dec = len(t.group(1).split(".")[1])
tiene_ar = "\\newcommand{\\arr}" in tex
se_bien = f"{se_mu:.{dec}f}" == t.group(1)
print(f"factores AR regulares en el .out: 2 (fijo {ar[0][0]}, estimado {ar[1][0]})")
print(f"parte AR regular en la ecuacion: {'si' if tiene_ar else 'NO'}")
print(f"error tipico de la media: .out {se_mu:.6f}   ecuacion {t.group(1)}   "
      f"{'bien' if se_bien else 'MAL (es el del AR estimado: ' + ar[1][1] + ')'}")
if not tiene_ar or not se_bien:
    sys.exit(1)
sys.exit(0)
