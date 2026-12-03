#!/usr/bin/env python3
"""BUG-0011 (drvarma): on route V, a zero on an own lag (-zero "phi_A[B^k]")
can leave the own AR non-stationary, and the ladder stops at the diagonal
system ("ERROR: diagonal system failed: AR nonstationary"), on the screen
only: the .out ends after the route V block and says nothing.

The own part starts at the univariate's regular polynomials (v_sustituye),
and the zeros are applied to that start. The CO2 of the gas furnace (Box and
Jenkins' Series J) has an AR(5) in levels; without its B^5 term,
1 - 2.117 + 1.325 + 0.125 - 0.400 = -0.066 < 0 at B = 1, a unit root
outside. The VAR(6) by route V with that zero is a legitimate model (Tiao and
Box simplify own lags), and a start is only a start: the own part should
start at zero, as it does when the univariate does not fit in p.

The case: GAS.pre and CO2.pre (the AR(3) and the AR(5) of the tiao_box
example, built in art), `GAS CO2 6 0 -route v -zero "phi_CO2[B^5]"`.

Exits 1 while the run does not estimate (no "Exact log-likelihood:" in the
.out), 0 when it does, 2 if the case does not run.
"""
import pathlib, re, shutil, subprocess, sys, tempfile

AQUI = pathlib.Path(__file__).resolve().parent
BIN = AQUI.parents[1] / "bin" / ("drvarma.exe" if sys.platform == "win32" else "drvarma")
if not BIN.exists():
    sys.exit(f"missing {BIN}: make -C engines/drvarma")

with tempfile.TemporaryDirectory() as t:
    d = pathlib.Path(t)
    for f in ("GAS.pre", "CO2.pre"):
        shutil.copy(AQUI / f, d)
    r = subprocess.run([str(BIN), "GAS.pre", "CO2.pre", "6", "0", "-route", "v",
                        "-zero", "phi_CO2[B^5]", "-o", "o"], cwd=d,
                       capture_output=True, text=True, timeout=600)
    out = d / "o.out"
    if not out.exists():
        print("the case did not run:", r.stdout[-400:], r.stderr[-400:])
        sys.exit(2)
    txt = out.read_text(errors="replace")
m = re.search(r"^Exact log-likelihood:\s*(-?[\d.]+)", txt, re.M)
if not m:
    print("OPEN: the VAR(6) by route V with phi_CO2[B^5] = 0 does not estimate.")
    print("  screen:", " ".join(l for l in r.stdout.splitlines() if "ERROR" in l) or "(no ERROR line)")
    sys.exit(1)
print(f"fixed: it estimates, logL {m.group(1)}")
sys.exit(0)
