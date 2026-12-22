# drvarma

Maximum-likelihood estimation, diagnostics and forecasting of **vector ARMA
(VARMA)** models for multiple time series, with optional harmonic seasonal
adjustment, impulse-response / variance-decomposition analysis, and
fixed-parameter recursive (multi-origin) forecasting.

A command-line program (`drvarma`). Its window is SIM (`gui/sim` in this
repository), which runs this engine; the engine's own GTK front-end was
retired in November 2026.

## License

drvarma is **free software** released under the **GNU General Public License,
version 2 or (at your option) any later version**. See the [`COPYING`](COPYING)
file for the full text.

Copyright (C) 1995–2026 A.B. Treadway, J.A. Mauricio & D.E. Guerrero.

The code is **free of Numerical Recipes**: all linear algebra that previously
relied on NR routines (eigenvalues, SVD) now uses the GNU Scientific Library
(GSL), and the dynamic-memory helpers are clean reimplementations.

## Documentation

- [`docs/USER_GUIDE.md`](docs/USER_GUIDE.md) — input format, options, reading the
  output, recursive forecasting, examples.
- [`docs/DEVELOPER_GUIDE.md`](docs/DEVELOPER_GUIDE.md) — architecture, source
  layout, estimation pipeline, conventions.
- [`CONTRIBUTING.md`](CONTRIBUTING.md) — how to build, contribute and keep the
  code license-clean.

## Dependencies

| Component | Needs |
|-----------|-------|
| `drvarma` (CLI) | **GSL** (`libgsl`, `libgslcblas`), **GLib 2.0**, libm, a C compiler |

`pkg-config` is used to locate GSL. On Debian/Ubuntu:

```sh
sudo apt install build-essential pkg-config libgsl-dev libglib2.0-dev
```

## Build

```sh
make            # build bin/drvarma
make clean      # remove objects and binaries
make help       # list all targets
```

Binaries are written to `bin/`. Cross-compilation to static Windows binaries
via MXE is supported (`make CROSS=x86_64-w64-mingw32.static-`; see `make help`).

## Command-line usage

```
drvarma file p q [options]
```

`file` is the input data file **without** the `.inp` extension; `p` and `q` are
the regular AR and MA orders. Results are written to `file.out` (and
`file.forecast` / `file.recursive` when forecasting).

| Option | Meaning |
|--------|---------|
| `-mean` | estimate a mean / drift term |
| `-diagar` / `-diagma` / `-diagcov` | restrict AR / MA / innovation covariance to diagonal |
| `-m 1\|2` | 1 (default): exact maximum likelihood; 2: approximate, ξ truncated at 1e-3 (Mauricio 1997) (until 2026-12-22 the two numbers were swapped: `-m 1` truncated) |
| `-lik elf\|shea\|both` | the likelihood: Mauricio's AS 311 (default), Shea's AS 242, or elf checked against Shea |
| `-hessian fd\|bfgs` | standard errors from fdhess at the optimum (default) or from the BFGS Hessian |
| `-twostep` | two-step (Hannan–Rissanen) initialization (only with q>0) |
| `-deseason [auto\|force]` | harmonic seasonal adjustment on the Box-Cox scale: Box-Cox, then d=1, then the harmonics (auto = only significant series; default mode auto) |
| `-scale factor` | rescale the series after Box-Cox (**default 100**); improves the conditioning of the convergence criteria; forecasts are inverted back to original units. On this path the Box-Cox is (y^λ − 1)/λ also with λ = 1 (y − 1); the ladder uses fue's, refactor·y |
| `-forecast N` | forecast N periods ahead → `file.forecast` |
| `-estwin N` | estimate parameters on the first N raw observations, then write `file.recursive` with **fixed-parameter** forecasts from every origin to the end of the data (use with `-forecast`); enables out-of-sample comparison across origins without re-estimating |
| `-O g` | origin of the forecast report: observation `g` of the first series, or `-1` for the end of the data; the parameters and σ² stay the estimation's (with `-estwin N -O -1`: tracking) |
| `-volexp [α window]`, `-volmov [window]` | exponential / moving-window volatility |

### The ladder: fue's files as input (5.0)

```
drvarma A.pre B.pre [C.pre ...] p q [-diagcov] [-redet] [-fixarma] [-m 1|2] [-o NAME]
                                    [-forecast H [-estwin N] [-O g]] [-irfboot N]
                                    [-lik elf|shea|both] [-hessian fd|bfgs]
                                    [-links "A<-B,..."] [-zero "AR1[A<-B],..."]
                                    [-start zero|ols]
drvarma -split FILE[.inp] [-mean] [-harmonics] [-ar P] [-ma Q] [-scale F] [-dir DIR]
```

The files are univariate models of fue, `.pre` or `.inp`, recognised by their
content. **The multivariate `.inp` of the command line above is deprecated
since 5.0**: `-split` converts it into one fue `.inp` per series.

Each series brings its univariate model from fue (Box-Cox, deterministic
terms, differencing, mean and ARMA factors). The VARMA keeps each model on
its **diagonal**; `p` and `q` are the orders of the **cross** dynamics. Before
anything cross is estimated, the diagonal gate checks that the joint cast
reproduces the univariate models exactly, and stops the program if it does
not. Deterministic terms stay fixed unless `-redet` (all of them) or
`-det LIST` (a class, a series' class or single terms by name); `-detbase`
says where the fixed ones stay (the file's values, or the gate's).
`-route v` is the vector first (Tiao and Box), through the same gate: past
it, each series' regular ARMA is replaced by a free AR(p)/MA(q), so the
whole VARMA(p,q) matrix is free, and its seasonal factors multiply its row. The series
must share their frequency and their last date (BUG-2). `-forecast H` forecasts
every series in its level, and `-estwin N` adds fixed-parameter forecasts from
every origin, with an out-of-sample evaluation: the univariate models (the
diagonal system) are the yardstick a VARMA has to beat. `-start ols` seeds
the relation (the cross AR terms and Q's covariances) with the original
drvarma's least squares. It is the default with q = 0; with an MA (q > 0)
the default start is zero. See
`docs/DESIGN-v5-ladder.md` and, for the architecture of the ladder in the C
and in the Python port and what is homologated between them,
drvarma-python's `docs/ARCHITECTURE.md`.

### Input file format (`.inp`)

```
* optional comment line(s)
** Frequency (1=A, 4=Q, 12=M):
 12
** Series, observations, start (subperiod year):
 <nser> <nobs> <start_subperiod> <start_year>
** Series names:
 name1 name2 ...
** Box-Cox lambda, regular differences, annual differences:
 <lambda> <d> <D>
** Data:
 <row 1: nser values>
 ...
```

Data are given as **raw levels**; the engine applies the Box-Cox transform
(`lambda`, e.g. 0 = log), regular/seasonal differencing (`d`, `D`) and the
optional seasonal adjustment, and inverts everything for the forecasts.

### Example

```sh
# trivariate VAR(3) with mean and automatic seasonal adjustment, 24-step forecast
drvarma data/models_group1/IPC3 3 0 -mean -deseason auto -forecast 24
```

## Graphical interface

The window for these models is SIM (`gui/sim`, `sim_gui`), built from the
repository root. It runs this engine on the ladder's files.

## Repository layout

- `src/`, `include/` — engine sources and headers.
- `gui/` — `seasonal_detection.c` only (the harmonic seasonal detection the
  `.inp` path's `-deseason auto` uses). The GTK front-end is gone.
- `tests/` — the batteries: `banco` (the `.inp` path), `escalera` (the
  ladder), `rutas` (the routes; long, not in `make check`). `bugs/` — one
  repro per bug of `BUGS.md`.
- `data/` — example datasets and case studies.
- `cases/` — reference-model evaluation scripts and outputs.
- `MODELS_PLAN.md`, `MODELS_RESULTS.md` — reference-model battery (plan + results).
- `NR_REMOVAL_PLAN.md` — notes on the Numerical Recipes removal.
