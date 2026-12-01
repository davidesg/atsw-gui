"""BUG-68: the rolling evaluation (-estwin E -f H) took its residuals from ONE
pass of elf over the WHOLE sample, so the forecast from each origin had seen
the observations after it.

Two signs, on mink-muskrat (2 1 1 -case 2 -f 4 -estwin 45):
  1. changing only the LAST datum moves the forecast from origin 45, although
     the parameters come from 1..45 and the origin is 17 periods earlier;
  2. the forecast from origin 45 in <base>.recursive is not the forecast the
     program itself prints from the end of the window (<base>.forecast).

    python3 tests/repro/eval_future.py bin/drvec     # exit 1 while open
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

B = os.path.abspath(sys.argv[1])
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(TOP, "datasets", "mauricio", "mink_muskrat.inp")
W = tempfile.mkdtemp()
L = open(SRC).read().split("\n")
datos = [i for i, l in enumerate(L)
         if l.strip() and not l.startswith("*") and len(l.split()) == 2]
a, b = L[datos[-1]].split()
L2 = list(L)
L2[datos[-1]] = "%.8f %.8f" % (float(a) + 1.0, float(b) + 1.0)
open(os.path.join(W, "orig.inp"), "w").write("\n".join(L))
open(os.path.join(W, "last.inp"), "w").write("\n".join(L2))
for n in ("orig", "last"):
    subprocess.run([B, n, "2", "1", "1", "-case", "2", "-f", "4", "-estwin", "45"],
                   cwd=W, capture_output=True, timeout=900)


def origen45(n):
    for l in open(os.path.join(W, n + ".recursive")):
        t = l.strip().split(",")
        if t[:3] == ["45", "1", "muskrat"]:
            return float(t[4])


def desde_la_ventana():
    txt = open(os.path.join(W, "orig.forecast")).read()
    bloque = txt.split("Series 1")[1]
    return float(re.findall(r"^\s*\d{4}\s+([\d.]+)", bloque, re.M)[0])


o, l, v = origen45("orig"), origen45("last"), desde_la_ventana()
shutil.rmtree(W, ignore_errors=True)
print("  forecast of muskrat from origin 45, h = 1")
print("    in <base>.recursive                      : %.10f" % o)
print("    the same, with only the LAST datum changed: %.10f" % l)
print("    the program's own forecast from the window: %.6f" % v)
abierto = []
if abs(o - l) > 1e-9:
    abierto.append("the last datum moves the forecast from origin 45")
if abs(o - v) > 1e-5:
    abierto.append("the evaluation and the forecast disagree at the same origin")
if abierto:
    print("  OPEN: " + "; ".join(abierto))
    sys.exit(1)
print("  CLOSED")
