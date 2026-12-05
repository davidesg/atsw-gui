#!/usr/bin/env python3
"""BUG-0059 (drtran): sin DISPLAY, `-f H -L` corta la corrida a medias.

El informe LaTeX/PDF de la prevision (-L) dibuja la figura de fuf
(fuf_graphic.c, forecast_graphic) con gnuplot_i. gnuplot_init
(gnuplot_i.c:277) exige DISPLAY en Linux:

    FAIL_IF (getenv("DISPLAY") == NULL, "Cannot find DISPLAY variable");

y FAIL_IF hace exit(EXIT_FAILURE) desde dentro de la biblioteca. Pero la
figura no usa la pantalla: forecast_graphic pone enseguida
`set terminal postscript eps` y escribe un .eps. Sin DISPLAY (un servidor,
la CI, un MCP, una GUI sin X) drtran sale con 1 a mitad de escribir: el .out
queda cortado (le faltan las ultimas lineas de la descomposicion de la
varianza y el cierre) y no hay PDF.

El control es la misma corrida con DISPLAY apuntando a una pantalla que no
existe (:99 por defecto, NODISPLAY): acaba con 0, con el .out entero y el
PDF. Eso prueba que la pantalla no hace falta.

Los datos: el caso IPC <- WTI del manual (v0.2.0), b=0 r=1 s=0, los mismos
.pre que BUG-0058.

Sale con 1 mientras la corrida sin DISPLAY falle, con 0 cuando acabe como el
control, y con 2 si no se puede comprobar (sin gnuplot, que salta la figura,
o sin pdflatex, que no deja PDF en el control).
"""
import os, pathlib, shutil, subprocess, sys, tempfile

AQUI = pathlib.Path(__file__).resolve().parent
DRTRAN = AQUI.parents[1] / "bin/drtran"
NODISPLAY = os.environ.get("NODISPLAY", ":99")
ARGS = ["ipc_m01.pre", "wti_m02.pre", "-b", "0", "-r", "1", "-s", "0",
        "-f", "12", "-L", "-o", "r.out"]


def corre(con_display):
    t = tempfile.mkdtemp()
    for f in ("ipc_m01.pre", "wti_m02.pre"):
        shutil.copy(AQUI / f, t)
    env = dict(os.environ)
    env.pop("WAYLAND_DISPLAY", None)
    if con_display:
        env["DISPLAY"] = NODISPLAY
    else:
        env.pop("DISPLAY", None)
    p = subprocess.run([str(DRTRAN), *ARGS], cwd=t, env=env,
                       capture_output=True, text=True, timeout=300)
    out = pathlib.Path(t) / "r.out"
    lineas = out.read_text().splitlines() if out.exists() else []
    pdf = any(pathlib.Path(t).glob("*_forecast.pdf"))
    shutil.rmtree(t, ignore_errors=True)
    return p.returncode, len(lineas), pdf, p.stdout


def main():
    if not DRTRAN.exists():
        sys.exit(f"no encuentro {DRTRAN}: make en engines/drtran")
    if shutil.which("gnuplot") is None:
        print("sin gnuplot drtran no dibuja la figura: no se puede comprobar")
        return 2
    rc0, n0, pdf0, _ = corre(True)
    print(f"  control, DISPLAY={NODISPLAY}: rc={rc0}, .out de {n0} lineas, "
          f"PDF {'si' if pdf0 else 'no'}")
    if rc0 != 0:
        sys.exit(f"el control fallo con {rc0}: la prueba no vale")
    if not pdf0:
        print("el control no deja PDF (pdflatex?): no se puede comprobar")
        return 2
    rc, n, pdf, so = corre(False)
    print(f"  sin DISPLAY: rc={rc}, .out de {n} lineas, "
          f"PDF {'si' if pdf else 'no'}")
    if rc != 0 or n != n0 or not pdf:
        if "Cannot find DISPLAY" in so:
            print("  drtran dice: ERROR: Cannot find DISPLAY variable")
        print("ABIERTO: sin DISPLAY, drtran -L corta la corrida")
        return 1
    print("cerrado")
    return 0


if __name__ == "__main__":
    sys.exit(main())
