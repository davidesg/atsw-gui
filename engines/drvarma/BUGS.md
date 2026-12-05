# Known bugs — drvarma (C)

## BUG-0008 (CRITICAL) — seasonal adjustment uses the wrong phase when the series does not start at subperiod 1 (ARREGLADO)

**Found:** 2026-07-28, while building the multiart MCP over the Python port and
running the WTI → CPI pass-through exercise.
**Files:** `src/deseason.c` (`deseasonalize_raw`, lines ~62-90),
`include/seasonal_detection.h` (`harmonic_regression_differenced_basis`).
**Caller affected:** `src/drvarma.c:356` — i.e. the main executable, not only the GUI.
**Same defect in the Python port:** `drvarma/src/drvarma/deseason.py`
(fixed there; see `drvarma/TODO.md` and `drvarma/tests/test_regression_bugs.py`).
**Fixed:** 2026-11-28, with the rotation below, as in the port (drvarma-python
BUG-0001, which recorded that the C still had it). Numbered BUG-0008 then.

### Symptom

With `-deseason` enabled, the seasonal pattern is subtracted **shifted by
`start_sub - 1` months**. The adjustment then *adds* seasonal variance instead of
removing it. It is completely silent — no warning, no diagnostic.

On real monthly CPI data (2002-2019), lag-12 autocorrelation of `dlog(CPI)`:

| series | no adjustment | adjusted, start_sub=2 | adjusted, start_sub=1 | monthly-dummy OLS |
|---|---|---|---|---|
| CPI_USA | +0.328 | +0.245 | **-0.140** | -0.137 |
| IPC_ES  | +0.798 | **+0.866** | **+0.098** | +0.056 |
| IPC_FR  | +0.728 | **+0.862** | **+0.250** | +0.201 |
| IPC_DE  | +0.608 | **+0.808** | **+0.177** | +0.163 |

### Root cause

The amplitudes are ESTIMATED by `harmonic_regression_differenced_basis()`, whose
signature takes no `start_sub`: its design matrix is built from `t = i + d + 1`, so
the harmonics are in a phase **relative to the first observation of the series**.
The resulting level dummies are therefore indexed by *offset from the start*.

But they are APPLIED in absolute-subperiod phase (`src/deseason.c:87-88`):

```c
double *level = transform_harmonics_to_dummies_general(coeffs, NULL, s);
for (int p = 0; p < s; p++) dummies[j][p] = level[p];
for (int i = 0; i < nobs; i++) {
    int period = (i + start_sub - 1) % s;   /* <-- absolute phase */
    raw[i + 1][j] -= level[period];         /* <-- relative-phase vector */
}
```

Estimation phase and application phase agree only when `start_sub == 1`. For any
other starting subperiod the two are off by `start_sub - 1` positions.

### Minimal reproduction

Take a series starting in January, and the same series with the first observation
dropped (so it starts in February), declaring `start_sub` correctly in each case.
The estimated dummy vector should be essentially identical. It comes out
**circularly shifted by one position** instead. Real IPC_ES levels, 2002-2019:

```
from JANUARY  : [-0.663, -0.750, -0.415,  0.365, 0.461, 0.466, -0.232, ...,  0.441,  0.349]
from FEBRUARY : [-0.751, -0.416,  0.365,  0.461, 0.466, -0.232, -0.195, ...,  0.350, -0.662]
```

Discrepancy as a share of the pattern amplitude: ES 83 %, DE 66 %, FR 57 %, US 36 %.
After the fix the same comparison changes the pattern by less than 1 % (only the
effect of one extra observation).

### Fix

Rotate the estimated dummies from start-relative into absolute-subperiod indexing
before storing and applying them. With `start_sub == 1` this is the identity, so
existing results and any C-vs-port parity goldens are unaffected.

```c
if (ok && do_des) {
    double *level_rel = transform_harmonics_to_dummies_general(coeffs, NULL, s);
    double *level = (double *) malloc((size_t) s * sizeof(double));
    /* level_rel is indexed by offset-from-start; dummies must be by subperiod. */
    for (int p = 0; p < s; p++)
        level[(p + start_sub - 1) % s] = level_rel[p];
    for (int p = 0; p < s; p++) dummies[j][p] = level[p];
    for (int i = 0; i < nobs; i++) {
        int period = (i + start_sub - 1) % s;
        raw[i + 1][j] -= level[period];
    }
    free(level);
    free(level_rel);
}
```

### Impact on past work

Any run that enabled deseasonalisation on a series **not starting at subperiod 1**
is affected. Runs starting in January (the common case, and the default
`start_sub = 1`) are correct — which is why this survived undetected. The published
WTI → CPI pass-through note is NOT affected: its data start in January 2002, and
its parameter and FEVD tables reproduce to within rounding once the correct phase
is used.

### Suggested regression test

Deseasonalise a synthetic series with a known seasonal pattern, starting at each of
the 12 subperiods in turn, and assert that the recovered dummies match the true
pattern every time. The existing tests only ever exercise `start_sub = 1`, which is
exactly the case that works. See
`drvarma/tests/test_regression_bugs.py::test_deseason_recovers_known_pattern_at_any_start_sub`.

### Validation (2026-11-28)

`bugs/BUG-0008-repro/repro.py`: IPC_ES (log, d = 1, AR(1) with mean,
2002-2019) with `-deseason force -forecast 12`, once from January (216
observations) and once without the first one, from February (215). The
monthly rate of the re-seasonalized forecast levels, 1/2020 to 12/2020:
before the fix the February profile is the January one shifted by a month
(largest gap 61 % of its range); after it they agree to 0.001 points. Exits 1
while open, 0 when fixed.

The battery's `-deseason` cases all start in January, where the rotation is
the identity: their references do not move.

---

## BUG (HIGH, FIXED in 5.0 as a report) — a fit pinned to the MA invertibility wall was reported as an optimum (bench case c2)

**Found:** 2026-09-28, by the second exact likelihood (`-lik shea`).

`tests/banco` case `c2_ipc_arma21` is `IPC.inp 2 1 -mean -diagcov`. With
`-m 2`:

- elf stops at ℓ = 66.2068;
- Shea's optimisation reaches ℓ = 69.2748.

Evaluated at Shea's optimum, **elf itself** gives 69.2747625346. So this is
not a disagreement between the likelihoods: the two agree to 1e-9 at every
point either optimiser visits. It is the optimiser's path. From the
Hannan-Rissanen start, drvarma's default route ends at a point 3.07 below
one it would itself score higher.

It is also the case where fdhess falls back to BFGS: the MA roots are at
modulus 1.00005, on the boundary. PSW ARMA(1,1) shows the same, smaller:
elf −871.0167 against Shea −870.9434.

### The study (2026-09-28): there is no interior maximum

**1. Every fit ends on the invertibility wall.** In all four runs (elf and
Shea, `-m 1` and `-m 2`), two MA inverse roots sit at modulus 1.000050.
That is exactly `chekma`'s threshold, beyond which a point is inadmissible
and the objective returns the sentinel. Only the stopping point differs:

| run | ℓ | iterations | stop |
|---|---|---|---|
| elf `-m 1` | 66.896 | 64 | "CONVERGED", steptol |
| elf `-m 2` | 66.207 | 58 | termcode 3, line search failed |
| Shea | 69.275 | 63 | termcode 3, line search failed |

**2. Why the wall.** The AR and MA polynomials nearly share two factors:

- a complex pair at ≈ 0.37 rad (period ≈ 16.6 months), with AR modulus
  0.977–0.987 and MA modulus 1.00005;
- a real root near −1 (Nyquist), with AR at −0.92/−0.96 and MA at
  −0.98/−0.99.

A nearly redundant ARMA(2,1) has a likelihood ridge along the cancellation,
and here the ridge rises towards the MA unit circle. This is the
over-parameterisation of §2 of the published-suite review, not a numerical
accident.

**3. The ridge keeps rising along the wall.** The fit was reproduced in the
Python port (same elf, ℓ = 66.206790, 58 iterations, termcode 3) and
restarted from the stopping point with Θ₁ scaled by 0.97, which pulls the MA
roots inside the circle. ℓ climbed in each round: 66.21 → 67.07 → 68.34 →
69.68 → **71.22**, then fell. Shea's 69.27 is not the top either. Each round
ends on the wall again.

### Conclusion

**This is not an optimiser defect that a better search would fix.** The
likelihood has no maximum inside the invertible region: its supremum lies on
the boundary, along a ridge. An unconstrained quasi-Newton method with a
sentinel wall stops at its first contact with the wall, so the reported
point, its ℓ and its estimates depend on the path. Every one of the numbers
above is arbitrary. The defects are in **what is reported**:

- `-m 1` says **"OPTIMIZER CONVERGED"** for a point pinned to the wall;
- the only trace is the SE line ("the optimum is on the boundary"). Nothing
  says that the estimates themselves are not a maximum, nor why: the
  near-common factors.

**Resolved as a reporting defect (2026-09-28), deliberately minimal.**
The engine now says what is true and adds nothing else:

- the stop line reads `OPTIMIZER STOPPED at the MA invertibility boundary`;
- `MA boundary: k of n inverse roots at modulus >= 1` is written as data.

It gives no verdict, refuses nothing and changes no model. The estimation
problem is ill-defined here, and studying it belongs to the assistant (sima)
with the LLM: a second path (`-lik shea`), restarts along the wall, and the
table of near-common AR/MA roots. The user decided against elaborate
safeguards in the engine.

---

## BUG (LOW) — Shea's likelihood underflowed for a Q of small scale

**Status: FIXED in 5.0** (2026-09-28), before `marma` was ever called.

`marma` returned the determinant factor as
`r2 = exp(log(exp(detp) · tsig^(n−j7)) / n)`. With a Q of small scale,
`detp` is about −1500 for n = 216, and `exp(−1500)` is 0 as a double. The
objective collapsed to 0, and every estimate was garbage: SEs of 0 and
infinite t. It showed on the first run of the `pt_*` bench cases with
`-lik shea` (WTI, variance 0.0017). It is now computed in logarithms,
`r2 = exp((detp + (n−j7) log tsig) / n)`.

---

## BUG (MEDIUM) — a Hessian that is not positive definite gave standard errors, and its status was lost

**Status: FIXED in 5.0** (2026-09-27). Found while making fdhess the default
(drvarma-python `docs/STUDY-standard-errors.md`). The same code in drtran is
its BUG-56 (drtran-python `docs/BUGS.md`), where it produced |t| > 100 at a
ridge.

`est` factored the fdhess Hessian with `choldcp`. That is the optimiser's
modified Cholesky: it patches small or slightly negative pivots, so a Hessian
that is not positive definite still yielded a covariance. When `choldcp` did
fail, its status went to `*ifault`, and block [4] (`cast`/`elf` at the final
point) then overwrote it. It affected only the ladder, the one path that
called fdhess.

**Fix.** `fdhess_cov` (drvmlest.c):

- checks the Hessian with a plain Cholesky;
- counts the neighbours `objcfunc` refuses. Any refusal means the optimum is
  on the boundary, where no unrestricted Hessian exists;
- keeps the BFGS factor in either case, and `est_se_how` records why. The
  reports print it (`Standard errors: …`).

`tests/escalera/pruebas.sh` §10b checks the method and its statement.

---

## BUG (HIGH) — the line search never returns when the objective is NaN

**Status: FIXED in 5.0** (2026-09-26). `lnsrch` treats a non-finite trial
value as an inadmissible point (λ ← 0.1λ without interpolating, and gives up
below `minlam`; `haveprev` replaces `lambda == 1.0` as the first-backtrack
test), and `objcfunc` returns 1.0 for a non-finite objective, as drtran does.
The same fix as drvarma-python's `csrc` (its BUG-0006). Regression:
`tests/escalera/pruebas.sh`, item 10 (the probe above, NaN and ±∞; before
the fix both hang, `timeout` → 124).

**Found:** 2026-09-23, in the review of drvec (whose engine files are
byte-identical to these; there it is BUG-41, item 1). Confirmed on this tree
2026-09-24.
**Files:** `src/qnewtopt.c` (`lnsrch`, the backtracking loop ~489-541),
`src/drvmlest.c` (`objcfunc`, which returns the objective unguarded).
**Same code in:** drvec (`src/qnewtopt.c`, `src/drvmlest.c`, identical).
**Already fixed in:** drtran (`src/drvmlest.c` ~180-197, `if (!isfinite(f)) return 1.0;`).

### Symptom

The program hangs: no error, no output, the process spins.  drtran met it on
real data — a long-memory rational transfer (δ ≈ 0.95) on 69 observations — and
ran for an hour and a half.

### Root cause

When the trial point gives `*fkp1 = NaN`, every comparison in the loop is false:
the step is neither accepted (`*fkp1 <= fk + …`) nor abandoned
(`lambda < minlam`), the interpolated `tlambda` is NaN, `lambda` becomes NaN,
and `*retcode` stays 2 for ever.  Whether drvarma's `elf` can itself return a
NaN is not established — `choldcp` and `chekma` let a NaN parameter through — but
nothing upstream prevents it.

### Minimal reproduction

The real `raxopt` with an objective that is NaN beyond a threshold
(drvec: `tests/repro/probes/probe_nan.c`):

```c
#include "main.h"
real macheps; FILE *outputv; int quiet_mode = 1; long nf = 0;
void raxopt(real (*)(real []), real *, int, real *, real **, int, int, real, real);
real f(real *x) { nf++; if (x[1] > 2.0) return NAN;
                  return 0.1*(x[1]-3)*(x[1]-3)/0.9; }
int main() { macheps = cmacheps(); outputv = stdout;
  real *x = vector(1,1); x[1] = 0.0; real **b = matrix(1,1,1,1), fk;
  raxopt(f, &fk, 1, x, b, 100, 1, 1e-6, 1e-8);
  printf("x=%g fk=%g nf=%ld\n", x[1], fk, nf); }
```

```sh
gcc -O0 -Iinclude -o pn probe_nan.c src/qnewtopt.c src/nlatools.c -lgsl -lgslcblas -lm
timeout 10 ./pn; echo $?        # 124: still looping after 10 s
```

### Fix

drtran's: in `objcfunc`, treat a non-finite objective as an inadmissible point,
exactly as an `elf` ifault is treated (return 1.0).  Optionally, and
independently, make `lnsrch` give up (`*retcode = 1`) when `*fkp1` or `tlambda`
is not finite.  Then propagate to drvec.

### Impact

A hang instead of an error, on data that push a trial step to a non-finite
likelihood.  Not observed in drvarma's own runs.

### A sibling, fixed 2026-10-11 in `lib/optim/lnsrch.c` (drvec BUG-41, item 2)

When the search gives up on x-convergence it put the point back to `xk` but
left `*fkp1` at the rejected trial's value, and `raxopt` returned that as the
objective at the optimum.  Now `*fkp1 = fk` too.  Moved in the bench, with
the reference re-written: `c3_psw_arma11` and `c7_ipc_twostep` ("Objective
function" in the 9th-10th significant digit, and the Wald statistics, whose
covariance carries that scale).  **The Python port reproduces the old value**
(`_qnewt.py`): its byte-identical `.out` test against this binary will show
these lines until the port does the same.

---

## BUG (HIGH) — heap overflow in the residual histogram (`File_HistSer`)

**Status: FIXED in 5.0** (2026-09-26). A count wider than its cell is printed
as `**` (or `****`), so every cell keeps exactly `nphor` characters. Checked
with the probe above under AddressSanitizer: `700 6`, `2000 7` and `20000 7`
are clean (before the fix, `2000 7` overflows). Still to propagate to drtran
and drvec.

**Found:** 2026-09-23, in the review of drvec (BUG-42, item 1; sibling of the
one-byte overflow fixed in bb81180, "BUG-16").  Confirmed on this tree
2026-09-24 with AddressSanitizer.
**File:** `src/diagnose.c`, `File_HistSer`, the count labels ~797-817.
**Same code in:** drvec (identical file); drtran (`src/diagnose.c` ~766, same
label code).

### Symptom

Memory corruption, silent in a normal build.  ASan:

```
ERROR: AddressSanitizer: heap-buffer-overflow ...
    #1 in File_HistSer src/diagnose.c:817
```

### Root cause

Each row `aux[j]` holds `NumCat` cells of `nphor` characters.  With a residual
beyond ~4σ the histogram widens its range and `nphor` drops to 2, but a count of
100 or more prints 3 characters (`sprintf(s1, "%d", freqs[i])`; the `nphor == 2`
branch only pads a 1-digit count).  Each such cell writes one byte more than the
row has; several in a row run past the block.  It needs n of the order of 700
or more with one outlier.

### Minimal reproduction

drvec: `tests/repro/probes/probe_hist.c` — n standard-normal values, one set to
6σ, then `File_StatSer` and `File_HistSer`:

```sh
gcc -g -fsanitize=address -Iinclude -o ph probe_hist.c src/diagnose.c src/nlatools.c -lgsl -lgslcblas -lm
./ph 700 6        # heap-buffer-overflow at diagnose.c:817
```

### Fix

Make every label exactly `nphor` characters wide: when the count does not fit,
print a marker (e.g. `**`) or cap it, and size the rows from the widest label
actually printed.  Then propagate to drvec and drtran.

### Impact

Any run whose residuals have one large outlier on a sample of ~700 or more:
undefined behaviour in the diagnosis, which may corrupt the report or crash.

---

## BUG (MEDIUM) — the residual tests did not subtract the estimated coefficients

**Status: FIXED** (2026-10-11), through the shared `lib/diagmv` (drvec BUG-42,
items 2-4; the same code now serves drvarma, drtran and drvec).
**Files:** `src/diagnose.c` (its own `hosking_test`, `jarque_bera_multivariate`
and `multivariate_diagnostics` are gone), `src/drvarma.c` (`calc_ndyn`),
`src/escalera.c` (`esc_ndyn`, `esc_npar_ser`), `src/nlatools.c` (`chisq`).

### What changed

- **Hosking's Q** is chi2(m^2 s - k), with s = freq + 2 (10 when freq <= 1)
  and k the DYNAMIC coefficients estimated: AR and MA as the flags leave them
  (.inp path), or each series' own ARMA plus the free cross AR/MA of the
  links (ladder).  Never the means, the deterministic terms or Sigma.  It was
  chi2(m^2 s) with s = sqrt(n).  The .out now says `df = m^2 s - k`.
- **Per-series Ljung-Box** subtracts the coefficients of each equation on its
  own lags (the diagonal of every Phi_k and Theta_j: p + q on the .inp path,
  the .pre's free ARMA in the ladder).  It subtracted 0.
- **Multivariate Jarque-Bera** is Lutkepohl's (2005, 4.5): residuals
  standardised by the symmetric square root of Sigma, skewness and kurtosis
  parts printed.  It was a sum of univariate JBs, which ignores the
  correlation between the residuals.
- **`chisq()`** lost its `if (x > 1000.0) return 1.0;` cap: Wilson-Hilferty
  needs none, and the cap put every p-value at 0 once df neared 1000.

All 18 bench cases and the four ladder outputs (`g1`, `pt`, `corto`, `fc`)
moved in exactly those lines; references re-written.

### The Python port

Its Hosking already uses k (`model.py`, `n_arma()`; the ladder counts the
.pre's ARMA even under `-fixarma`, as this code now does) and s = freq + 2.
It must follow for the per-series Ljung-Box npar and for the Lutkepohl JB,
or its byte-identical `.out` test against this binary will show these lines.

## BUG-0001 — los .inp de `-split` no se leen si su cabecera es larga, y `split.o` guarda la versión vieja (ARREGLADO)

**Encontrado:** 2026-10-25, en la batería de la escalera
(`tests/escalera/pruebas.sh`, 10c): «la escalera y la via .inp no llegan al
mismo VAR(1)» con un binario construido desde un árbol con cambios sin
confirmar. Tras confirmarlos, un `make` incremental seguía fallando y
`make clean && make` lo arregló.
**Dónde:**
- `src/split.c:87`: `"* Split from %s by drvarma %s\n\n"`, con la ruta del
  `.inp` multivariante tal como se dio y `DRVARMA_VERSION_FULL`: una línea
  de cabecera de longitud libre.
- La causa de fondo está en el lector de fue: fue BUG-0002
  (`../fue/src/fue.c:319-323`, `../fue/src/inpcheck.c:21`, `:204-205`), que
  cuenta las cinco líneas libres con `fgets` de 90 bytes; una línea de 89
  caracteres o más cuenta como dos.
- `Makefile:141`: `$(BUILD_DIR)/drvarma.o $(BUILD_DIR)/escalera.o
  $(GUI_OBJ): $(GIT_HASH_H)` no incluye `$(BUILD_DIR)/split.o`, que también
  imprime `DRVARMA_VERSION_FULL` (por `include/version.h`).

### Síntoma

La escalera rechaza los ficheros que acaba de escribir `-split`:

    ERROR: .../IPC_ES.inp is not a univariate model file of fue: line 6: the frequency must be 1, 4, 12 or 'number' (it is '**')

y la batería no encuentra el bloque del VAR(1) en `lad.out`. fue rechaza
esos `.inp` con el mismo mensaje.

### Por qué

`git describe --always --dirty --abbrev=10` (`Makefile:135`) da hoy la forma
con etiqueta, `v0.2.0-4-g3f56422f48`, y no el hash de 10 caracteres que
suponía `docs/DESIGN-v5-ladder.md` §6. La línea 4 de la batería
(`* Split from data/models_group1/IPC3.inp by drvarma 5.0.0 (git
v0.2.0-4-g3f56422f48)`) mide 84 caracteres; con `-dirty`, 90: pasa el
umbral de 89 de fue BUG-0002. `-dirty` sólo la alarga; una ruta de origen
larga hace lo mismo sin él.

Lo del `make` incremental es el `Makefile:141`: al confirmar cambia el hash
y se reescribe `build/git_hash.h`, se recompilan `drvarma.o` y `escalera.o`
(`-version` y el `.out` ya dicen la versión nueva), pero `split.o` no, y
`-split` sigue escribiendo la cadena vieja con `-dirty`.

Las notas abiertas «drvarma split header longer than 80 chars» y la del
«-dirty» son este fallo (el umbral es 89, no 80). La de «drvarma.c:176
overflow» es otro: BUG-0002.

### Cuándo pasa

Siempre que `-split` reciba una ruta de origen larga, o que la versión sea
lo bastante larga (árbol sucio, o más commits desde la etiqueta), de modo
que la línea llegue a 89 caracteres.

### Arreglo (2026-11-21)

1. En fue no se toca nada (decisión del analista, 2026-10-25): el límite de
   88 caracteres por línea libre es parte del formato (fue BUG-0002).
2. `split.c`: la línea lleva el nombre del origen sin su ruta, y va recortada
   a 88 caracteres. Se arregla el escritor, no el formato.
3. `Makefile`: `build/split.o` depende de `build/git_hash.h`, como
   `drvarma.o` y `escalera.o`.

El repro sale con 0: cabecera de 73 caracteres con la ruta corta y con la
larga, y la escalera lee los ficheros.

### Reproducción

`bugs/BUG-0001-repro/repro.py`: hace `-split` desde una ruta corta (control)
y desde una de 90 caracteres, y pasa la escalera VAR(1) sobre lo que sale;
además pregunta a `make -pqn` si `build/split.o` depende de
`build/git_hash.h`. Sale con 1 mientras alguna de las dos siga abierta, con
0 cuando estén cerradas y con 2 si falla el control. No depende del estado
de git: la cabecera larga la pone la ruta, no la versión.

## BUG-0002 — la vía `.inp` desborda el montón con un nombre de 76 caracteres o más

**Encontrado:** 2026-10-25, al revisar la nota abierta «drvarma.c:176
overflow» junto con BUG-0001. No tienen la misma causa.
**Dónde:** `src/drvarma.c:173-177` reserva 80 bytes para `inputf`,
`outputf` y `base_name` (`NEW_STR(80)`) y copia en ellos `argv[1]` con
`strcpy`; `src/drvarma.c:259-261` les añade `.out` y `.inp` con `strcat`.

### Síntoma

Con un nombre de ~100 caracteres el proceso aborta antes de escribir el
`.out`: `malloc(): corrupted top size`, señal 6. Con uno de 76 a ~87 escribe
fuera del bloque sin que se note (el relleno de malloc lo tapa).

### Por qué

80 bytes para una ruta que viene de la línea de órdenes, sin comprobar la
longitud, y luego cuatro más con `strcat`. No tiene que ver con la cabecera
de BUG-0001: aquí el fichero no llega a leerse mal, se corrompe el montón.

### Cuándo pasa

En la vía `.inp` (la multivariante, obsoleta desde la 5.0 pero viva) con
una ruta de 76 caracteres o más: basta con una ruta absoluta algo profunda.

### Arreglo propuesto (no hecho)

Reservar según `strlen(argv[1]) + 5` (o usar búferes del tamaño de
`PATH_MAX` con `snprintf` y comprobar el truncado).

### Reproducción

`bugs/BUG-0002-repro/repro.py`: la vía `.inp` (VAR(1) con `-mean`) sobre
`IPC3` desde una carpeta de nombre corto (control) y desde una de 100
caracteres. Sale con 1 mientras la segunda no escriba su `.out`, con 0
cuando lo escriba y con 2 si falla el control.

## BUG-0003 — la vía `.inp` sale con 0 cuando la estimación falla

**Encontrado:** antes de 2026-10 (apuntado en `docs/TODO.md`); repro del
2026-11-05, fase S0 de `docs/DISENO-sim.md`.
**Dónde:** `src/drvarma.c:457-473` guarda el fallo de `est()` en
`est_fault`, lo escribe en pantalla y en el `.out` y se salta los
resultados (`:478`, `:705`); `main` acaba en `return 0` (`:725`) sin
mirarlo.

### Síntoma

El `.out` dice `**** ESTIMATION FAILED: AR nonstationary (code 3)` y no trae
resultados, pero el proceso sale con 0. El GUI viejo confía en el código y
anuncia «DRVARMA finished successfully.»; un guion que llame al motor hace
lo mismo.

### Cuándo pasa

En la vía `.inp` (la multivariante, obsoleta desde la 5.0 pero viva) cada
vez que `est()` devuelve un fallo. Basta con el VARMA(1,1) por defecto
sobre niveles: es lo que hace el GUI viejo si no se toca nada. La escalera
no tiene el defecto: sale con 3 (`src/escalera.c:1335`, `:1397`).

### Arreglo propuesto (no hecho)

Que `main` devuelva un código distinto de 0 cuando `est_fault != 0`; el 3
de la escalera, para que las dos vías digan lo mismo. Toca el motor: con OK.

### Reproducción

`bugs/BUG-0003-repro/repro.py`: IPC3 con log y sin diferenciar, VARMA(1,1)
(la estimación falla); control, el mismo `.inp` con d = 1 y un VAR(1) con
`-mean`, que estima bien. Sale con 1 mientras el caso fallido salga con 0,
con 0 cuando salga con otro código y con 2 si el caso o el control no
valen.

## BUG-0004 — la IRF de la escalera se mide con Q, no con Σ (ARREGLADO)

**Encontrado:** 2026-11-13, al empezar las bandas de la IRF por el método
delta (`docs/TODO.md`, fase P6 de la previsión).
**Dónde:** `src/escalera.c`, en el informe del modelo pedido:
`impulse_response(&F.vm, h, outputv)`. `F.vm` es el modelo que deja
`shootx_esc`, que pone `armax->sigma2 = 1.0`: la escalera concentra σ², que
vive en `F.sigma2`. `impulse_response` (`src/diagnose.c`) toma
Σ = σ²·Q con ese σ² = 1, así que factoriza **Q**.

### Síntoma

El «choque de una desviación típica» mide √Q_jj y no √Σ_jj, y toda la IRF
ortogonalizada (la acumulada y la ganancia también) sale **dividida por σ**.
En Jenkins y Alavi, Σ₁₁ = 694.4: el choque de MUSKRAT tiene que medir 26.35
y la tabla «Structural shock standard deviations» dice 1.0000. La FEVD no
cambia, porque es un cociente. La vía `.inp` (`drvarma.c`) y el porte a
Python usan la Σ completa.

### Por qué importa

sim_gui dibuja esa IRF como «choque de una d.t.» (fase P6), en unidades
equivocadas; y las bandas por el método delta se calcularían sobre ella.

### Arreglo (2026-11-13, PR propio)

`impulse_response` se llama con σ² = `F.sigma2`, puesto en `F.vm` solo para
esa llamada. Solo cambian, en las cuatro referencias de `tests/escalera`, la
IRF, su acumulada y la ganancia; la FEVD y el resto, byte a byte iguales. La
fila h = 0 es ahora el Cholesky de Σ (en `pt`: 8.2611, 0.1233 y 0.2056). La
prueba de `lib/outvarma`, que daba por bueno el 1, pide √Σ₁₁ y Σ₁₂/√Σ₁₁. Las
fotos del manual que enseñan la IRF, rehechas.

### Reproducción

`bugs/BUG-0004-repro/repro.py`: MUSKRAT y MINK, VARMA(1,1) con Σ llena. Sale
con 1 mientras el choque de la primera serie no sea √Σ₁₁, con 0 cuando lo
sea y con 2 si el caso no vale (sin `.out` o con Σ diagonal). Con el arreglo
sale con 0: 26.3518 = √694.416.

## BUG-0005 — la tabla de previsión de la escalera multiplica las variaciones por 100/refactor sea cual sea λ (ARREGLADO)

**Encontrado:** 2026-11-15, en el estudio de la escala de la suite
(`docs/ESTUDIO-escala.md`). Es el defecto que fuf tenía hasta ese mismo día
(su BUG-0001).

**Prioridad: alta.** Los motores van homologados siempre: el porte
(`drvarma-python` BUG-0025) copia esta tabla y no se aparta del C, así que su
arreglo —y con él el de lo que enseña sima— espera a este. Los dos se mueven
juntos.

### Síntoma

`escalera.c` escribe en el `.forecast`, y en el bloque de previsión del
`.out`, mon%/ann% y sus desviaciones típicas con `sc = 100.0 / refactor`. En
logaritmos es un tanto por ciento. **En niveles (λ = 1) es el cambio del nivel
por cien**, bajo una columna que se llama «mon%»; la cabecera lo sabe y lo
escribe igual («100*delta/refactor; % for lambda=0»).

Dos series en torno a 100, en niveles, con factor 100:

```
NIVY: última observación 103.8379, primera previsión 102.3802: cambio −1.4577
  5/2013   102.3802   100.5127   104.2476 -145.7721 95.2779 ...
```

La tabla de exactitud de la misma escalera (`escalera.c`, `vs`), fuf, drtran y
drvec usan `(λ = 0 ? 100 : 1) / refactor`. `drvarma.c` (`-forecast`, la ruta
del `.inp`) tiene la misma regla con su `-scale`.

### Por qué importa

En niveles las variaciones y sus d.t. salen cien veces mayores y no coinciden
con las de fuf y drtran para la misma serie. La hereda el porte
(`drvarma-python` BUG-0025), que copia la tabla, y con él sima.

### Arreglo (2026-11-15)

`sc = (fabs(boxlam) < 1e-8 ? 100.0 : 1.0) / refactor` en la tabla de la
escalera (`escalera.c`) y en `-forecast` (`drvarma.c`). Con todas las series
en logaritmos la salida no cambia ni un byte, cabecera incluida (el banco
contra 0.4.1 sigue pasando); si alguna no lo está, la cabecera dice las dos
reglas. El porte (`drvarma-python` BUG-0025) se mueve a la vez.

### Reproducción

`bugs/BUG-0005-repro/repro.py` (con `NIVY.pre` y `NIVX.pre`, sintéticas). Sale
con 1 mientras el mon% de la primera previsión sea cien veces el cambio del
nivel. Con el arreglo sale con 0: −1.4577 donde decía −145.7721.

## BUG-0006 — con `-start ols`, si el arranque de MCO no es admisible, la escalera dice que vuelve a cero y no vuelve (ARREGLADO)

**Encontrado:** 2026-11-20, al revisar `-start ols` (#199, #200) con el horno
de gas por la ruta V.
**Dónde:** `src/escalera.c`, `start_ols()`. Evalúa el punto de MCO con
`fit_run(&chk, 0)`; si elf no lo acepta, pone a cero los AR cruzados y las
covarianzas de Q y **después** llama a `fit_free(&chk)`. `fit_free` cierra el
ajuste con `shootx_esc(chk.x, …, lastx = 1)`, que empieza por
`esc_unpack(chk.x)`: vuelve a escribir en el estado global el punto de MCO
que se acababa de borrar.

### Síntoma

El `.out` dice `Start of the cross terms: zero (the ols start was not
admissible)`, pero la estimación arranca del punto de MCO y falla:
`Estimation error: AR nonstationary (code 3)`, rc 3. Con `-start zero` el
mismo modelo llega a su óptimo.

### Por qué importa

En la ruta V el MCO del VAR(p) junto con los AR propios del ajuste diagonal
puede no ser estacionario, así que es justo ahí donde la vuelta a cero hace
falta. El porte (`drvarma-python`, `Ladder._take_start`) sí vuelve, con el mismo
óptimo: el porte no tiene el defecto y no se toca. La homologación rota la
recoge su BUG-0028 (`drvarma-python` #28), con el mismo caso como repro. Nadie en
atsw-gui pasa todavía `-start` (sim_gui, atsw-cli), pero la ruta V lo usará.

### Arreglo (2026-11-20)

Liberar `chk` antes de reponer a cero: `fit_free(&chk)` justo después de
`fit_run(&chk, 0)`. Cuando el punto se acepta no cambia nada (el
desempaquetado escribe el mismo punto).

### Reproducción

`bugs/BUG-0006-repro/repro.py` (con `GAS_v.inp` y `CO2_v.inp`, las
especificaciones de la ruta V del horno de gas, VAR(6)). Control: `-start
zero`, logL −2638.762693. Sale con 1 mientras `-start ols` no llegue al
mismo óptimo, con 0 cuando llegue y con 2 si el control no vale. Con el
arreglo sale con 0: −2638.762693 desde los dos arranques, como el porte.

## BUG-0007 — `-split -mean` siembra la media a cero, y con las series lejos de cero la escalera no llega al óptimo (ARREGLADO)

**Encontrado:** 2026-11-20, en el estudio de las rutas U y V, al estimar el
mismo VAR por el `.inp` original y por la escalera sobre los ficheros de
`-split`.
**Dónde:** `src/split.c`, `write_one()`: con `-mean` escribe
`0.000000 1`, una media libre que arranca en cero.

### Síntoma

Un VAR(1) bivariante simulado con las series en torno a 100, en niveles
(λ = 1, d = 0; con el factor 100, la serie estacionaria está en torno a
10000):

```
el .inp original, NIVEL100 1 0 -mean          logL -3620.221
la escalera sobre -split -mean -ar 1, 1 0     logL -3669.432
```

La puerta ajusta cada serie sola desde los valores del fichero. Con la media
en 0 y el nivel en 10000, el optimizador no lleva la media hasta allí:
absorbe el nivel con el AR propio (0,67 y 0,86, cerca de la raíz unitaria) y
deja medias de −385 y +400. La puerta pasa —solo comprueba que el conjunto
reproduce a los univariantes— y el VAR se estima sobre esa base.

`init_varma`, el arranque del `.inp` original, siembra la media muestral. El
mismo defecto y el mismo arreglo están en sima desde su entrada desde datos
crudos (`raw._mean0`: «starting at 0 on a series in levels let the optimiser
push the AR to a unit root to carry the level instead»).

### Por qué importa

`-split` es la migración del `.inp` multivariante a la escalera y la única
forma de escribir en C las especificaciones de la ruta V. Sus ficheros dicen
ser «el VARMA lleno del `.inp`», y con series en niveles no lo son. El porte
(`drvarma.ladder.split`) escribe lo mismo.

### Arreglo (2026-11-20)

`-split -mean` escribe como semilla la media muestral de la serie
estacionaria (`mean_seed` en `split.c`): la Box-Cox de fue por el factor, y
las diferencias, como `init_varma` y como sima. Solo toca el escritor; el
óptimo de los casos que ya llegaban no cambia (IPC3 VAR(1): el mismo bloque
del modelo, byte a byte, que la vía `.inp`). El porte (`ladder.split`) se
mueve en la rehomologación.

### Reproducción

`bugs/BUG-0007-repro/repro.py` (con `NIVEL100.inp`). Sale con 1 mientras la
escalera quede por debajo del `.inp`, con 0 cuando coincidan y con 2 si el
caso no vale. Con el arreglo sale con 0: −3620.221054 por los dos caminos.

---

## BUG-0009 — si el sistema diagonal no se puede evaluar, la puerta da «joint diagonal 0.000000» y culpa al cast; no dice que hay un MA propio en la pared (ARREGLADO)

**Encontrado:** 2026-10-11 en el porte (drvarma-python BUG-0020, el estudio
de los ajustes de la forma echelon); en el C, 2026-11-28, con el mismo caso.
**Dónde:** `src/escalera.c`, la puerta ([3]).

### Síntoma

El sistema (2,2,1) del estudio echelon, réplica 45, con las
especificaciones de la ruta V. El óptimo univariante de y2 acaba con un MA(2)
de raíz inversa 0,99995: dentro de la tolerancia de `chekma`, así que pasa, y
`elf` lo acepta solo. El sistema diagonal de las tres series, evaluado en
esos óptimos, falla en `elf` (ifault 3, la Cholesky de `mtmp0`). La puerta
decía:

```
  joint diagonal         0.000000
  difference             1.26e+03
  GATE: FAILED
ERROR: the diagonal gate failed (difference 1.26e+03). The joint cast does
       not reproduce the univariate models; ...
```

Un 0 que no es una verosimilitud y una diferencia del tamaño de la suma; y la
causa a la vista, el MA de y2 en la pared, sin nombrar. El porte decía lo
mismo con `nan`.

### Arreglo (2026-11-28)

Solo el informe, en los dos motores. Con `D.ifault` la puerta escribe
«joint diagonal  not evaluated (motivo, código)» en vez del 0 y de la
diferencia. Si además algún factor MA propio de los óptimos univariantes está
en la pared (`own_ma_outside`, módulo ≥ 1 − `MA_WALL_TOL`), una nota y el
ERROR lo nombran: «an own MA factor is on the invertibility wall: y2
(1.0000). Reconsider that univariate model», y el bloque de la puerta
lleva la línea «MA on the wall  y2 (1.0000)». `lib/outvarma` la lee
(`no_evaluada`, `pared`; conjunta y diferencia quedan en NAN, no en 0), SIM
la dice en su veredicto en vez de «LA PUERTA FALLA (diferencia 0)», y
`atsw-cli` la lleva en su JSON. La causa numérica (por qué la
Cholesky conjunta falla donde la de una serie no) no se toca: es `elf`, un
motor probado, y un MA en la pared ya es un modelo que revisar.

### Reproducción

`bugs/BUG-0009-repro/repro.py` (con `y1.inp`, `y2.inp`, `y3.inp`). Sale con 1
mientras la puerta no diga que el diagonal no se evaluó ni nombre el MA de y2,
con 0 cuando lo dice. `lib/outvarma/run_test.sh` corre el mismo caso
(`noeval.out`) y comprueba lo que lee.

## BUG-0010 — `-deseason` estima y resta el patrón estacional en NIVELES, antes del log de Box-Cox (ARREGLADO)

**Encontrado:** 2026-07-28 en el porte (drvarma-python BUG-0003, el ejercicio
del pass-through del petróleo); arreglado allí el 2026-10-04 con la decisión
del analista (el log primero, como art). En el C, 2026-11-28.
**Dónde:** `src/drvarma.c` ([2], la lectura; la previsión y la previsión
recursiva), `src/deseason.c`.

### Síntoma

El orden era d=1 → desestacionalización → log: los armónicos se estimaban
sobre la diferencia de los niveles en bruto, las dummies se restaban de los
niveles y se sumaban como cantidades fijas a la previsión en niveles. Un
patrón multiplicativo solo es aditivo en logaritmos: en niveles su amplitud
crece con la serie y una dummy por mes no puede seguirla. Además, con las
dummies en niveles, la tasa anual de la previsión reestacionalizada no queda
libre de ellas; en logs se cancelan exactamente.

`bugs/BUG-0010-repro/repro.py`: una serie sintética con un patrón
multiplicativo conocido (±3 %) sobre una tendencia del 1 % mensual (de 97 a
852). Las tasas mensuales de la previsión reestacionalizada deben ser los
cambios del patrón. Con el orden viejo el mayor error era el 37 % de su
amplitud; con el nuevo, el 3 %.

### Arreglo (2026-11-28)

Box-Cox → d=1 → desestacionalización, como art y el porte. `drvarma.c`
pasa la serie a la escala de Box-Cox (sin el factor de escala; rechaza un
valor no positivo con λ ≠ 1 con el mismo error que la transformación), llama
a `deseasonalize_raw` (que trabaja en la escala que se le dé), resta las
dummies de la cola de `-estwin` en esa escala y devuelve la serie a niveles,
así que el resto no cambia. La previsión, sus bandas y la previsión
recursiva suman la dummy en la escala de Box-Cox y deshacen la
transformación. Con λ = 1 la escala es x − 1 y no cambia nada.

**Validación.** El repro sale con 0. En el banco cambian sus 11 casos con
`-deseason` y ninguno más; la referencia se regenera a propósito. El porte
con el motor compilado da, en los casos de muestra completa, la misma
log-verosimilitud, las mismas estimaciones y las mismas iteraciones, y la
misma previsión línea a línea. Los errores estándar fdhess difieren hasta un
2,5 % en algún caso: es el redondeo de la regresión armónica (GSL frente a
numpy, ~1e-15), que en ese caso mueve el fdhess lo mismo que una
perturbación de los datos de 1e-13 (medido en el porte).

**Queda aparte:** la decisión `auto` (qué serie se ajusta). El C usa la F de
MCO; el porte, la F HAC de art (art BUG-0206). En los casos del banco
deciden igual. Llevar la HAC al C es otro cambio.

## BUG-0011 — por la ruta V, un cero propio puede dejar no estacionario el arranque de lo propio, y la escalera se para en el sistema diagonal (ARREGLADO)

**Encontrado:** 2026-12-03, al preparar el ejemplo `tiao_box` (el horno de
gas) para el vídeo «SIM 2»: simplificar el VAR(6) por la ruta V en
atsw-cli. El porte hace lo mismo (`the diagonal system failed (ifault 3)`).
**Dónde:** `src/escalera.c`, `v_sustituye` ([3b]) y el error de [4].

### Síntoma

Por la ruta V, lo propio arranca en los polinomios regulares del
univariante si caben en p (en q), y los ceros propios (`-zero
"phi_A[B^k]"`) se aplican a ese arranque. Lo que queda puede no ser
estacionario. El CO2 del horno tiene un AR(5) en niveles; sin su término
B^5, 1 − 2.117 + 1.325 + 0.125 − 0.400 = −0.066 < 0 en B = 1. El sistema
diagonal de [4] no se puede evaluar en ese punto y la escalera sale con
«ERROR: diagonal system failed: AR nonstationary», y solo en pantalla: el
`.out` acaba tras el bloque de la ruta V y no dice nada. atsw-cli dio de
alta la corrida como si hubiera estimado.

`bugs/BUG-0011-repro/repro.py`: `GAS.pre CO2.pre 6 0 -route v -zero
"phi_CO2[B^5]"`, con los `.pre` del ejemplo (hechos en art).

### Arreglo (2026-12-03)

Si, con sus ceros (y solo si se ha puesto alguno), el AR propio que arranca del univariante no es
estacionario (o el MA no es invertible), lo propio arranca en cero, como
cuando el univariante no cabe en p. El bloque de la ruta V lo dice en una
nota por serie. Además, el error de [4] va también al `.out`.

**Validación.** El repro sale con 0 (logL −2638.928626). La batería de la
escalera (10i'') comprueba ese caso, la simplificación de los nueve ceros
del VAR(6) del horno (logL −2641.868329: LR 6.21 con 9 gl contra el VAR(6),
la de sima) y que sin ceros propios nada cambia. El porte, igual, con su
BUG y la homologación al día.
