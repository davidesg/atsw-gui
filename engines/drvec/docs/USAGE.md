# Usage

```
drvec file p q r [options]
```

`file` without the `.inp` extension; results are written to `file.out`.
`p` and `q` are the AR and MA orders of the stationary VARMA **on `Ȳₜ`** — note
that with `r = 0` the effective AR order on `∇Y` is `p − 1`
([MODEL.md](MODEL.md) §5.2). `r` is the cointegration rank, `0 ≤ r < M`.

---

## 0. Two ways in

`drvec` estimates the same model from either of two interfaces, and which one to
use depends on where the series come from.

```sh
drvec file p q r [options]                       # one .inp with every series
drvec s1.pre s2.pre ... sM.pre p q r [options]   # one univariate model per series
```

**The `.pre` route is the suite's**, and it is the one to prefer when the series
have already been through `fue`. `drvec` sits on `drtran`'s side of the suite —
the univariate work is done in `fue` and arrives here already done — and
`drtran`'s interface has always said so: `drtran output.pre input1.pre ...`.
`drvarma`'s does not, and should not: it does not share the ladder, it *is* the
engine the ladder is built on.

From each `.pre` this route takes:

| | |
|---|---|
| the series | and its Box-Cox and rescaling: the system is built in `w = refactor·BoxCox(z)`, which is the format's contract and what `drtran` does |
| the deterministic terms | **subtracted**, with the dates of *this* sample — a deterministic term is a function of time, so aligning by index instead of by date puts an intervention in the wrong year. Applied with fue's filter, the code of `lib/fuedet`: `ν(B) = ω(B)/δ(B)` truncated at 40 lags when there is a δ, exactly as fue estimated the `.pre`'s ω and δ. Until 0.12 drvec used the exact rational filter, which differs from fue's after the 40th lag (a fraction `δ⁴¹` of the long-run effect: 0.12 at `δ = 0.95`); fixed in 0.13 (BUGS.md BUG-40) |
| the calendar | the files are lined up **by date** and the common sample is used; mixed frequencies are refused |

The column order is the `.inp`'s: the first `M − r` files are the `∇Y₂` block and
the last `r` the `Y₁` block, the one `B = [I_r ; B₂]` normalises on. Which file
went into which block is printed. Products are named `<stem1>_<stem2>…`, and
`-name NAME` overrides that (`-m` is taken: it is the estimation method).

**What the route does not do**, and deliberately: it does not seed the moving
average from those models, even though they are right there. That is measured to
make the fit *worse* with `r ≥ 1` ([PLAN_BETA.md](PLAN_BETA.md) F2.7 and F2.8),
and a route that silently does something measured to be harmful is worse than one
that makes you ask. `-seed` still asks.

`-interv` and `-differenced` are refused here: the first would subtract the
deterministic terms twice, and a `.pre` carries its series in levels and says how
it is differenced.

**It gives the same fit as the `.inp` route.** On mink–muskrat the two reports
are byte-identical from `ESTIMATION SUCCESSFUL` onwards, and with a deterministic
term in play the `.pre` route agrees exactly with `-interv` over the same models.
Both identities are in the suite, block `[8m]`.

---

## 1. The input file

```
* comments, freely
1                               <- frequency: 1 annual, 4 quarterly, 12 monthly
2 62 1 1850                     <- M, nobs, start subperiod, start year
lmuskrat lmink                  <- M series names, in column order
1.0 0 0                         <- lambda, d, D  (normally 1.0 0 0)
<nobs rows of M columns>
```

**Column order is the modelling decision that this format hides.** Columns
`1…s` are the `Y₂` block and `s+1…M` the `Y₁` block, where `Y₁` is the
`r`-dimensional block the cointegrating matrix is normalised on:
`B = [I_r ; B₂]`. Putting a different series in `Y₁` is a different
normalisation. Prefer as `Y₁` a series that genuinely appears in every
cointegrating relation — and check the normalisation report the fit prints (§4),
which measures exactly that.

Supply **levels** for every column; that is the default. `-differenced` selects
the legacy layout where columns `1…s` already hold `∇Y₂`, and then the levels of
`Y₂` have to be reconstructed by cumulating from an arbitrary origin, which
shifts `Wₜ`. Harmless in cases 2 and 3, where the free `E[W]` absorbs it; wrong
in case 1, where nothing does. `drvec` warns.

---

## 2. Options

### Model specification

| | |
|---|---|
| `-case 1\|2\|3` | the deterministic specification (Mauricio's Remark 6). Case 1: `E[∇Y₂] = E[W] = 0`. Case 2: `E[W] ≠ 0`. Case 3: both free. Default is 1 |
| `-case pre` | case 3 with **each series' drift as its `.pre` says**: `E[∇Y₂ᵢ]` free iff the univariate model frees its mean (`Imu = 1`), held at 0 otherwise; `E[W]` free. The ladder's bottom rung is then exactly the univariate models (§`-case pre` below). `.pre` route only |
| `-nodrift i` | hold `E[∇Y₂ᵢ] = 0` inside case 3 (series `i` by its position in the input); repeatable. Holding every drift of the `∇Y₂` block is case 2 |
| `-trend` | **case 4**: a linear trend in `W`, restricted to the cointegrating space, on top of case 3 or `-case pre` (`r` slopes, `t` centred at mid-sample). A single fit, or the rank test calibrated by `-bootstrap` (no table for case 4); refused with the modes, `-f`, `-estwin`, `-writeinp`, `-writeres`, `-warma` |
| `-irfboot N` | **bands for the level responses and the FEVD** by parametric bootstrap: `N` samples simulated from the fitted model (the rank bootstrap's generator) and **refitted as the data were** — same rank, same restrictions (`-weakex`/`-alpha`, `-fixb2row`, `-xsys`, the drift mask), same ladder start. Percentile bands (Efron), 90 % and 95 %, conditional on `r`; a summary in the `.out` and every response at every `k` in `<base>.irfboot` (CSV). Deterministic generator: reproducible. Levels layout; refused with `-xlink`, `-trend`, `-warma`, `-estwin` and the modes |
| `-mean` | include a mean; implies case 2 unless a case was given |
| `-diagar` `-diagma` `-diagcov` | restrict `Fᵢ`, `Θⱼ` or `Σ` to be diagonal |
| `-m 1\|2` | 1 (default): **exact** maximum likelihood; 2: approximate, the `ξ` sequence truncated at 1e-3 (until 2026-12-22 the two numbers were swapped: `-m 1` truncated). Not a conditional ML (BUG-47) |
| `-differenced` | legacy layout: columns `1…s` already differenced |

### Restrictions

| | |
|---|---|
| `-fixb2 [v]` | hold `B₂` fixed instead of estimating it. Without a value it is held at the static-OLS estimate; with one, every entry is set to `v`. A value chosen a priori is what makes an LR test against the free model valid |
| `-fixb2row i v` | hold **row** `i` of `B₂` (variable `i` of the `∇Y₂` block, in the `.inp`'s order) at `v` in every relation, and estimate the other rows; repeatable. The free model is fitted with the same search and the LR against it is reported, χ² with (rows held)·`r` df; with `-alpha`/`-weakex` the restricted model carries both restrictions and the df add up. The LR is **invariant to the normalisation** — the Wald on a normalised coefficient is not (§`-fixb2row` below). Refused with `-fixb2`, `-warma` and the modes |
| `-xpre FILE` `-xlink FILE` | exogenous **transfer inputs** on the VEC (MEJORA-2). `-xpre` (repeatable) gives an input series as a fue `.pre`; `-xlink` the links, `OUT <- IN b r s` per line (drtran's syntax, `r ≤ 2`). The VEC process is `Y_out − ω(B)/δ(B)·Bᵇ X_in`, on the **levels** (drtran's cast by subtraction; X frozen, minus its deterministics; presample backcast with its ARMA; I(0) or I(1)). The VEC without inputs is fitted first; `ω = 0` must reproduce it and the LR against it is reported (§`-xlink` below). `.pre` route, levels layout, case 2 or 3, a single fit |
| `-xsys i` | series `i` (position in the input; it must be in the `∇Y₂` block) is an exogenous input **embedded in the system** — drtran's embedded cast, for an input that shares the outputs' operator (an I(1) input): `α_i = 0` and no other series in its row of `Γ(k)`; repeatable. The free VEC is fitted too and the LR of **strong exogeneity** is reported (df = `r`·inputs + (p−1)·entries held). Refused with `-alpha`/`-weakex`, `-xlink`, `-warma`, `q > 0` (not yet) and the modes (§`-xsys` below) |
| `-gzero i j` | **`Γ_k[i][j] = 0` for every k**: series `j` (position in the input) is not in the short run of equation `i`; repeatable, `i ≠ j`, `p ≥ 2`. With `-weakex`/`-alpha` on top it is the **conditional model's** restriction (weak exogeneity and no feedback). The free VEC is fitted too and the LR reported (df = (p−1)·entries held, + (M−sa)·r with α = Aψ). Unlike `-xsys`, any equation, the `Y1` block's too. Refused with `-xsys`, `-fixb2row`, `-fixb2`, `-xlink`, `-diagar`, `-warma`, `q > 0` (not yet) and the modes (§`-gzero` below) |
| `-alpha file` | impose `α = Aψ` with `A` read from `file`, and report the LR against the free model |
| `-weakex i` | shorthand for the `A` that declares equation `i` weakly exogenous |

The `A` file is deliberately plain — it is a hypothesis, not a ladder file:

```
* A declaring equation 2 not to adjust
2 1        <- M and sa (the number of columns of A)
1
0
```

Lines starting with `*` or `#` are comments. `A` must have full column rank; if
`A′A` is singular, `ψ` is not identified and `drvec` refuses before estimating
rather than returning numbers for a model that does not have them.

The degrees of freedom of the reported LR are `(M − sa)·r`, from Johansen and
Swensen (2024).

### Testing the inherited moving average

| | |
|---|---|
| `-matest N` | `H₀`: the inherited `Θ` structure; `H₁`: free `Θ`. `N` parametric bootstrap replications under `H₀` |
| `-artest N` | `H₀`: `Γ_i = M_iα′`, every lag entering through `W`; `H₁`: `F_i` free. Same machinery, the other half of the class |

The `χ²` reference is printed and is **not** a test: the unrestricted optimum
sits where the rank condition degenerates, so the statistic does not have its
asymptotic distribution. Measured ([HOMOLOGATION.md](HOMOLOGATION.md) §4i), the
bootstrap 5 % critical value is 1.5 to 2.3 times the `χ²` one — and with the
right distribution the restriction is still rejected at 5 % in eight of eleven
cases. Rejecting it does not endorse the free fit, whose own optimum is
inadmissible as a rank-`r` I(1) model.

### The specification ladder

| | |
|---|---|
| `-specs` | fit `-warma`, `-mawarma`, `-marow`, `-matri` and the free model in one run, and report them side by side |

Five **nested** specifications of `Θ` and the short-run dynamics, from the class
the theorems cover to the free one, with `npar`, logL, termination, the rank
condition `G`, the smallest moving-average root, `B̂₂` and an **admissible**
column. Milan, `p = 2, q = 1, r = 1, case 2`:

```
  spec      npar          logL   term        G     MAmin       B2  adm
  warma       9       65.9177  grad   9.969e-01    3.982  -0.6224  yes
  mawarma    11       81.3133  grad   9.951e-01    2.410  -0.5663  yes
  marow      12       82.6558  grad   5.215e-01   10.857  -0.6085  yes
  matri      13       91.7596  lower  8.677e-02    1.000  -0.4552  NO
  free       14       93.2880  step   8.554e-02    1.000  -0.4475  NO
```

**Read the last column first.** By Theorem 3 of [THEORY.md](THEORY.md) the
process has cointegrating rank `r` if and only if `rank(Λ⊥′Θ(1)) = M − r`, and
by Theorem 4 the set where that fails lies *inside* the one the optimiser
searches. A rung with a small `G` is not a worse fit of this model — it is a fit
of a different one, whose rank is not the rank it was estimated at. Corollary
5.1 then removes the usual distributions, so **no `χ²` p-value is printed for a
comparison involving such a rung**; `-matest` bootstraps those. A negative LR is
flagged as what it is: a wider model that did not converge.

The floor for the admissible column is `-rankadm`'s, whose default (0.2) is the
empty gap between the 0.016–0.133 the degenerate fits give across the whole bank
and the 0.52–1.00 the admissible ones do.

### Two more, and they are older than the rest

| | |
|---|---|
| `-levels` | every series read in levels and `∇Y₂` formed internally. **The default**; the flag exists so a script can say so |
| `-interv pfx` | subtract the deterministic interventions declared in `pfx.<i>.pre` before estimating |

`-interv` matters when the univariate models carry interventions — impulses at
1799, 1779, 1810 and so on in the price series — because estimating the VEC
while ignoring them is estimating a different model. The subtraction happens
where `fue`'s own reader does it, before the levels are rebuilt, and it is
recorded in the `.out`.

### The rank condition

| | |
|---|---|
| `-rankadm [tol]` | refuse parameter points where `σ_s(Λ⊥′Θ(1)) < tol` (Theorem 3; default `0.2`, a convention) |

That statistic is **reported at every fit**, next to the operator roots, and it
needs no flag. It is what makes the long-run impact `C(1)` carry `M−r`
stochastic trends: where it degenerates, the fitted model denies the rank it was
estimated at. On the eight wheat pairs the free fits sit at 0.016–0.133 against
≈ 1 for a correctly specified model, and `Θ̂(1)` is singular to working precision
in seven of the eight ([HOMOLOGATION.md](HOMOLOGATION.md) §4h). Enforcing a
floor moves `B̂₂` to the value the canonical estimator gives and moves the
moving-average root off the unit circle, at a cost in log-likelihood.

### The triangular parameterisation

| | |
|---|---|
| `-warma` | parameterise the transformed system directly: `Φ*_k = [0 Ψ_k ; 0 Φ_k]`, `Θ*_k` in the `W` block only, `B₂` entering **only** through the data |

This is the class Phillips' triangular representation and the BVECM theorems
cover, estimated in the coordinates they are stated in. Nothing is transformed:
the parameters are the transformed system's, and `B₂` reaches the likelihood
only by forming `W = Y₁ + B₂′Y₂` — by subtraction, like the input of a transfer
function. Measured ([HOMOLOGATION.md](HOMOLOGATION.md) §4l): eight of eight
gradient convergences on the wheat pairs, moving-average roots 1.0–25.1, `B̂₂` in
the canonical region — and, at `p = 1` where it coincides with `-mawarma`, the
two casts agree to nine decimals.

The output carries **the same fit in both coordinate systems**: what was
estimated, and then `Λ`, `F_i`, `Θ_j` and `Π = ΛB′` recovered by inverting the
transformation **once**, with the residual of that inversion printed beside them
(it is `10⁻¹⁷` on every case of the bank). The residual is not decoration: a
value away from zero would mean the fitted point is outside the image of the map
and the VEC parameters shown are a projection rather than the fit. The rank
condition is reported on the recovered parameters, where by Corollary 6.2 of
[THEORY.md](THEORY.md) it cannot degenerate.

### The default, and the class it sits in

Since **2026-09-23**, with `q ≥ 1` and no moving-average flag given, `drvec`
estimates the **free** `Θ` — Mauricio (2006)'s model. From 2026-08-20 to that
date the default was `Θ = [T₁₁  T₁₂ ; 0  0]` (`-marow`), justified by Corollary
6.3 of the proofs ("the engine's invertibility gate is the admissibility
condition in that class"), which is false in both directions; and the source it
was attributed to — the BVECM article — does not estimate that class, while its
accompanying program estimates exactly the entry `-marow` zeroes
([ESTUDIO_MAROW_2026-09-23.md](ESTUDIO_MAROW_2026-09-23.md), BUGS.md BUG-48).

What remains true is what [HOMOLOGATION.md](HOMOLOGATION.md) §4q measured: in
short samples the free `Θ` is hard to estimate **from one start**. The search
(P12) answers that — the free fit starts, among other places, from the optima of
`-marow` and `-matri` embedded, so it can never end below them — and the `.out`
prints a table of every start. The free class also keeps `-lrtest` nested
(BUG-27). The restricted classes stay, as hypotheses to test against it.

The `.out` names the class in force on a `MA :` line in its header, so no output
is ambiguous about which parameterisation it belongs to — and a figure measured
between 2026-08-20 and 2026-09-23 without a class flag belongs to `-marow`.

| | |
|---|---|
| `-mafree` | the free `Θ`, asked for explicitly: the same fit as the default |
| `-marow` | `Θ = [T₁₁  T₁₂ ; 0  0]`, the default from 2026-08-20 to 2026-09-23. It was said not to reach the invertibility boundary; that was an artefact of the single start: with the ladder its best optimum on Vienna and Penn sits on the boundary too (`run_tests.sh` 8c reports it) |

At `r = 0` the structured classes are undefined — there is no `W` block, and
zeroing the lower `s = M` rows would zero `Θ` entirely — so the moving average
is free there whoever asks, which is also what `-lrtest` needs in order to
compare ranks in one class.

### The moving average: free or inherited

| | |
|---|---|
| `-mawarma` | `Θ = [T₁₁  T₁₁B₂′ ; 0  0]`, the structure a WARMA process implies for its VEC representation. `q·r²` parameters instead of `q·M²` |
| `-marow` | `Θ = [T₁₁  T₁₂ ; 0  0]` — the differenced block carries no moving average of its own, the cross block is free. Recommended in [HOMOLOGATION.md](HOMOLOGATION.md) §4j; no longer the default since 2026-09-23 ([ESTUDIO_MAROW_2026-09-23.md](ESTUDIO_MAROW_2026-09-23.md)) |
| `-matri` | `Θ = [T₁₁  T₁₂ ; 0  T₂₂]`, block-triangular. Measured **not** to remove the pathology: the parameter that carries it is `T₂₂` |

By default `Θ` is a free `M×M` matrix, which is Mauricio's model class. If the
process admits a WARMA representation — the moving average living in the
cointegrating block, the differenced block being white noise — then its VEC
error is `ε_t = [β′η_t + Θ(B)a_t ; η_t]`, and regrouping on the innovations
gives a `Θ` whose **last `s` rows are zero** and whose top-right block is
**determined** by the top-left one and `B₂`. With `M = 2, r = 1` that is one
free moving-average parameter instead of four.

It matters on real data ([HOMOLOGATION.md](HOMOLOGATION.md) §4g): on the eight
wheat pairs the free version puts the smallest moving-average root at 1.0000 —
the invertibility boundary — in every case and never converges on the gradient,
while the inherited version moves it to 1.38–12.55, converges on the gradient in
all eight, and brings `B̂₂` to within 0.001–0.052 of Johansen's canonical `β`
where the free version is 0.1 to 0.4 away. The likelihood still prefers the free
version, but that comparison is not a test: its optimum is on the boundary.

### Where the fit starts: the ladder (since 2026-09-23)

With `r ≥ 1` the fit starts, by default, where the suite's convention says it
should: from the **gate** up.

1. **The gate**: `r = 0` with `F`, `Θ` and `Σ` diagonal. The likelihood
   factorises, so the joint fit must equal the sum of the univariate ones; the
   `.out` prints that certificate (`crossing identity … VERIFIED`).
2. **The rungs below the rank**, each from the optimum of the one below with the
   new entries at zero: `Σ` free, then the structure asked for (`F`, `Θ` free
   unless a `-diag*` flag says otherwise). These are ordinary nested steps.
3. **Across the rank, route (B)**: the VEC cannot be carried up by adding zeros —
   `Λ = 0` is on the boundary of the rung above, where the transformed system has
   an AR root of modulus one and `B₂` is not identified — so `F`, `Θ` and `Σ` are
   held at the `r = 0` optimum and `Λ` and `B₂` are estimated on them. Then
   everything is released.

The analogue in drtran is its subtracting cast (`-S`): here `W = Y₁ + B₂′Y₂` is
formed by subtraction too, and exactly (the gain is static, so no pre-sample is
needed). What has no analogue is the rank: drtran's `ω = 0` is an interior point
of the rung above, and drvec's `Λ = 0` is not.

The ladder's point is the main start, and the other starts of the search (cold,
Johansen's, the nested MA chain) are still tried: the search table says which one
won, so whether the ladder alone is enough is measured on every fit. On the bank
it is the better start in most cases, not in all. `-noladder` turns it off (the
cold conditional-regression start of before); an explicit seed — `-seedb2`,
`-seedjoh`, `-seed`, `-seedybar` — also turns it off, because a seed you give is
not replaced in silence; `-seedgate` forces it.

### Seeding the VEC block

| | |
|---|---|
| `-seedjoh` | seed `B₂` with the canonical reduced-rank solution (Johansen's eigenvalue problem, closed form) instead of the static OLS regression |
| `-seedb2 v` | start `B₂` at `v` and estimate it **free** (`-fixb2` pins it there instead) |
| `-seedgate` | the ladder above, forced even when another seed is given (it is the default otherwise) |
| `-noladder` | start from the cold conditional regression instead of the ladder |

`-seedjoh` is measured in [HOMOLOGATION.md](HOMOLOGATION.md) §4e. **Without a
moving average it is essentially the answer**: on the eight pairs it starts an
average of 0.025 log-likelihood units from the optimum where the cold start is
1.93 away, and both converge to the same point. **With one it splits**: four
wins and four losses on the pairs, a rout on `mink_muskrat` — where Johansen and
`drvec` genuinely disagree, the canonical `B₂` being positive and the optimum
negative — and one case, Strasbourg, where it finds from a single start the
optimum the cold route needs twenty restarts to reach, on the gradient and with
an invertible moving average. Not the default.

`-seedb2` is a measuring instrument: it is how you ask whether an answer depends
on where `B₂` starts, without recompiling for each value. Measured with it
([HOMOLOGATION.md](HOMOLOGATION.md) §4d): on the wheat pairs the answer barely
depends on the seed at all, on `mink_muskrat` it depends on it enormously, and
in no case does a bad `B₂` seed drive the moving-average root to the
invertibility boundary — the boundary is where the maximum is, and a seed bad
enough to matter kills the run instead, by making the starting point
non-stationary.

**Not the default, and measured to be worse on most of the bank** — it is here
because the measurement is worth keeping, not because it should be used. See
[HOMOLOGATION.md](HOMOLOGATION.md) §4c for the numbers and
[VEC_EMBEDDING_PLAN.md](VEC_EMBEDDING_PLAN.md) for what it was trying to do.

The idea is the ladder's own: estimate the rung below, then start the rung above
from it. It does not carry over unchanged, because at `Λ = 0` the transformed
system has an AR root of modulus exactly one — the null sits *on* the boundary
of the alternative — so the option instead enters along the direction the
conditional regression's `Λ` points, at the largest admissible step it can find,
and lets the likelihood profile `Λ` and `B₂` from there.

What the measurement says: the entry costs far more than the rung below is
worth. On Angers the released fit never leaves the entry point and ends 37.6
log-likelihood units below the cold start; on Milan 8.9 below. It wins on three
of fifteen cases. The `r = 0` dynamics, in short, do not transfer to `r = 1`.

### The ladder

| | |
|---|---|
| `-rungs` | estimate rungs 0-2 and report their LRs, then stop |

The construction goes from optima to optima: the diagonal gate is certified
first, and each wider model starts from the one below it. `-rungs` emits that
sequence from a single run, so it is something the program produces rather than
something the user assembles by hand out of three separate runs — which is where
the degrees of freedom get miscounted, and where nothing is left on record.

| rung | model | added |
|---|---|---|
| **0** | `r = 0`, `F`, `Θ` and `Σ` diagonal | the certified base; the likelihood factorises |
| **1** | `r = 0`, `Σ` free | contemporaneous correlation |
| **2** | `r = 0`, `F` and `Θ` free | cross dynamics |

All three sit at `r = 0`: what is being added is correlation structure, not
cointegration. Each is nested in the next as an **interior** point, so the
log-likelihood cannot fall and the statistic is `χ²` on the printed degrees of
freedom — `M(M−1)/2` for the covariance and `(p−1)M(M−1) + qM(M−1)` for the
dynamics. Rung 0 reports its own factorisation contract, since it is the base
everything above is built on, and a negative LR is flagged: it proves that the
wider fit did not converge.

The next rung — `r = 1`, the VEC matrix itself — is **not** an ordinary
comparison in either respect: the null sits on the boundary of the alternative,
where the transformed system has an AR root of modulus exactly 1, and `B₂` is
unidentified under it. That is why it lives in `-lrtest`, with a parametric
bootstrap for its distribution, and not here. See
[VEC_EMBEDDING_PLAN.md](VEC_EMBEDDING_PLAN.md).

```
bin/drvec datasets/mauricio/mink_muskrat 2 1 0 -case 1 -rungs
```

### Rank

| | |
|---|---|
| `-lrtest` | estimate `r = 0 … M−1` and report the sequential test |
| `-bootstrap N` | with `-lrtest`: bootstrap critical values under H₀ (see below) |

Reports, per rank, the parameter count, the log-likelihood, AIC and BIC, and for
each consecutive pair the statistic `2·[L(r+1) − L(r)]` against the non-standard
asymptotic critical values (λ-max form; cases 1 and 2 only — case 3 is not
tabulated here). A **negative** statistic is flagged: rank `r` is nested in
`r+1`, so a negative value proves one of the two fits did not converge.

Incompatible with `-differenced`, because the column split depends on `r`.

**Select the rank with `q = 0`.** Measured
([HOMOLOGATION.md](HOMOLOGATION.md) §4n): on the eight wheat pairs the test at
`q = 0` rejects `r = 0` unanimously at the bootstrap resolution floor, while at
`q = 1` a free `Θ` leaves only two of eight below 5 %. That is not a weaker test
of the same thing — by Theorem 3 of [THEORY.md](THEORY.md) the free moving
average degenerates in the direction that carries the common trend, so the
alternative it fits is not a rank-one model. Enforcing admissibility
(`-rankadm`) makes the alternative legitimate but can only lower the statistic,
since `r = 0` has no rank condition to constrain. **Fit the moving average at
the rank selected without it.**

### Bootstrap critical values

| | |
|---|---|
| `-bootstrap N` | with `-lrtest`: N parametric-bootstrap replications under H₀ for each rank comparison; every replication (H₀ rank, number, `ok`/`simfail`/`fitfail`, LR* to 17 digits) in `<base>.boot` (CSV) |

The asymptotic tables can be off in short samples. On Cavaliere, Rahbek and
Taylor's (2012) design (q = 0, case 2), the test of the true rank rejects 11 % at
T = 50 against a nominal 5 %, and the bootstrap brings it to 4 %; at T = 100 the
tables are already close to nominal ([ESTUDIO_CRT_2026-10-24.md](ESTUDIO_CRT_2026-10-24.md)).
Mélard, Roy and Saidi report finite-sample distortion for models with MA terms,
which that design does not cover. `-bootstrap` replaces the tables with
percentiles simulated **from the fitted model at rank r**, so they carry the
sample size, the deterministic case and the MA component, which a table cannot.

It also fills the gap in **case 3**, which has no tabulated values here and
otherwise reports the statistic with `-` in every critical-value column.

Read with two caveats the output states for you: the Monte Carlo error of a
bootstrap p-value (`sqrt(p(1−p)/B)`), and its **floor of 1/(B+1)** — with
`B = 100` the p-value cannot go below 0.0099 however extreme the statistic is,
which is why the verdict is read from the critical values and why `B ≥ 999` is
needed for a p-value that resolves 1 %.

Cost is `N × 2` full estimations per comparison: about 4 s for a bivariate case
at `B = 100`, and 40 s for `M = 3` at `B = 200`. Replications where either fit
fails to converge are discarded and counted in the `reps` column.

Before the first replication the model under H₀ is checked to be **I(1) with
rank r**, as Cavaliere, Rahbek and Taylor (2012) check theirs: `Ȳ` stationary,
and `∇Y₂`'s long-run covariance of rank `M − r`. A comparison that fails it gets
no critical values, and the line says which condition failed. With `q = 0` it
holds by construction; see [ESTUDIO_CRT_2026-10-24.md](ESTUDIO_CRT_2026-10-24.md).

**Combined with `-alpha` / `-weakex`**, the sequence is still computed — testing
the rank *within* the restricted model is a legitimate question — but the
**critical values are suppressed**, because under `α = Aψ` the statistic has a
different distribution and the tables are for `α` free. Printing them would be
wrong numbers wearing the right clothes.

**When there is no unit root at all, this program cannot say so.** The sequence
stops at `r = M−1` because `r = M` is a stationary process in levels, which the
parameterisation cannot express — that case belongs to `drvarma`. So a system
whose series are all stationary gets a rejection of `r = 0` (correctly: there are
fewer than M unit roots) and no way to reach the truth, which is that there are
none. Measured on real data: two wheat-price pairs where ADF rejects the unit
root in every series, `drvec` rejected `r = 0` at 1 % and returned a
cointegrating coefficient with the **wrong sign**, while Johansen picked `r = M`
— its way of saying the same thing. **Check the order of integration of the
series before reading a rank from here.**

*A caveat:* the eigenvalues of `Π̂` are sometimes quoted as a rank
criterion. Mélard, Roy and Saidi (2004) show that the assumption on `Φ(1)` does
**not** imply what that criterion assumes. Treat them as an indication; the LR
test is the instrument.

### The bridge to the suite

| | |
|---|---|
| `-writeres pfx` | write one `pfx.<i>.inp` per equation holding the conditional-regression residuals, then stop |
| `-writeinp pfx` | the same, one file per component of `Ȳ`, then stop |
| `-seed pfx` | read `pfx.<i>.pre` (falling back to `.inp`) and seed the MA block |
| `-seedybar pfx` | seed the whole univariate block from `-writeinp` output |
| `-eval` | evaluate the likelihood at the starting point and stop, without optimising |

### Multi-start

| | |
|---|---|
| `-multistart n` | estimate from `n` starting points and keep the best |

The standard errors reported come from **the best start**, not from a re-run at
its optimum: `cov` is built from the factor the optimiser accumulates *while*
iterating, so a run that begins already at the optimum leaves it at its
initialisation and returns the same standard error for every parameter. That was
the behaviour when multi-start was first written, and it is now a check in the
test suite.

Start 1 is the ordinary seed and the rest are deterministic perturbations of it,
so a result is reproducible and the procedure is **monotone in `n`**: the first
`n` starts of a long run are the starts of a short one. On this class of surface
it is the single most effective thing available — see
[CONVERGENCE.md](CONVERGENCE.md) §3 for the measurement — and the **spread** it
reports across starts is a diagnostic by itself.

The intended cycle:

```sh
bin/drvec mydata 2 1 0 -case 1 -diagar -diagma -diagcov -writeinp comp
python -m fue comp.1 eml
python -m fue comp.2 eml
bin/drvec mydata 2 1 0 -case 1 -diagar -diagma -diagcov -seedybar comp -eval
```

The last line reports the joint likelihood at the stored values *and* the sum of
the univariate ones, which is the suite's crossing identity — they must agree.
Dropping `-eval` fits, and the difference between fitting and evaluating is the
optimality certificate: it cannot be negative, and it is zero exactly when the
`.pre` files handed to it are univariate optima.

**Above `r = 0` this does not transport an optimum** and `drvec` warns. See
[SUITE_INTEGRATION.md](SUITE_INTEGRATION.md) §4 for the measurement and the three
structural reasons.

`-eval` is also the tool for telling apart a bad starting point from a bad path:
if a change makes the *start* worse it is the seed, and if it makes the start
better and the end worse it is the surface.

---

## 3. Worked example: is there cointegration, and who adjusts?

```sh
bin/drvec datasets/mauricio/mink_muskrat 2 1 0 -case 2 -lrtest
```

recovers `r = 1`, agreeing with the published analysis of these data. Then

```sh
bin/drvec datasets/mauricio/mink_muskrat 2 1 1 -case 2
```

gives `Wₜ = log(mink) − 0.2405·log(muskrat)` with `E[W] = 7.66`, and adjustment
coefficients of 0.83 and 0.65. Finally

```sh
bin/drvec datasets/mauricio/mink_muskrat 2 1 1 -case 2 -weakex 2
```

`LR = 3.59` on 1 df, `p = 0.058`: the mink equation can be treated as weakly
exogenous, so the muskrat population is what adjusts toward the equilibrium. For
a predator and its prey that is the expected direction, and it is the kind of
statement the program exists to support.

---

## 4. What the fit reports about the long run

Two blocks are printed after the parameters, and both exist to stop a specific
mistake.

**`Pi = Lambda B'`**, the long-run matrix, with its eigenvalues. `Π` is
**invariant to the normalisation** — reparameterising `Λ → ΛG`, `B → BG⁻ᵀ`
leaves it unchanged — while `Λ` and `B` are not. So `Π` is what to compare two
fits on.

The eigenvalues come with a caution that is stronger than the usual one: **here
`Π = ΛB′` has rank `r` by construction**, so its `M − r` zero eigenvalues are
guaranteed and prove nothing about whether `r` is right. Reading them as evidence
for the rank is circular. (Even in an unrestricted fit they are only an
indication — Mélard, Roy and Saidi (2004) show the assumption on `Φ(1)` does not
imply what that reading assumes.) The instrument for the rank is `-lrtest`.

**`Sigma = P D P'`**, the triangularisation. `P` is unit lower triangular and
`D` diagonal, so with `Aₜ = P A*ₜ` the innovations `A*ₜ` are uncorrelated and the
system premultiplied by `P⁻¹` can be read one equation at a time. The report also
gives `D_i / Σ_ii`, the share of each equation's innovation variance that is its
own once the earlier ones are projected out.

**The ordering is the column order of the `.inp`**, and a different order gives a
different `P`. That is the same class of silent modelling decision as the choice
of the `Y₁` block, so the output says it.

**The normalisation check.** `B = [I_r ; B₂]` assumes the `Y₁` block genuinely
appears in every cointegrating relation. When it does not, `B₂` inflates and the
fit describes a relation among the *other* series — silently, because nothing
about the output looks wrong. The check reports, per relation, the share of the
weight carried by `Y₁`, measured unit-free as `|coefficient| · sd(series)`:

```
Normalisation check (which series carry each cointegrating relation):
  relation 1: the Y1 block carries  75.5% of the weight
```

Below 5 % it is marked `<-- DUBIOUS` and a warning goes to stderr. The fix is to
reorder the columns of the `.inp` so that a series that does appear in the
relations sits in the `Y₁` block.

`datasets/synthetic/badnorm.inp` is a case built to fire it: two series that
cointegrate plus an independent random walk placed in `Y₁`. It reports 0.6 %.

### The hypotheses, reported without being asked

A VEC model exists to say something about **relations**, so every run prints a
Wald block on them. It costs no estimation: the covariance of the parameters is
already there — it is where the standard errors printed beside `Λ` and `B₂` come
from — and a Wald statistic on a subvector is arithmetic on it. For a single
coefficient it is exactly the square of the `t` ratio you can read off the
report, which is what the suite's check [8i] verifies.

| block | null | reference |
|---|---|---|
| **weak exogeneity**, one row of `Λ` at a time | variable `i` does not respond to the disequilibrium | χ² with `r` df, and it is **valid**: with `Λ ≠ 0` overall, `B` stays identified under the null (Johansen 1992) |
| **exclusion**, one row of `B₂` at a time | variable `i` does not enter the long-run relation | χ² with `r` df, valid — `β` is superconsistent. Only the `∇Y₂` block can be excluded: `B = [I_r ; B₂]` normalises on `Y₁`, whose coefficients are `1` and `0` by construction |
| **the short run** — last lag of `F` and `Θ`, all cross effects, and each component's two directions | the coefficients are zero | χ². **Read with care**: `F` and `Θ` act on `Ȳₜ = (∇Y₂ₜ′, Wₜ′)′`, so a cross effect is between a *differenced* variable and an *equilibrium error* — not a statement about Granger causality among the levels |
| `Λ = 0` | nothing adjusts | printed, and printed **declaring that it is not a test**. Under that null `B` multiplies a zero and is not identified at all: a nuisance parameter disappears (Davies), and the χ² is the distribution of nothing. The instrument is `-lrtest`, with `-bootstrap N` |

Two conditions on reading any of them. First, `-fdhess`: by default the
covariance is the factor the BFGS accumulated on the way to the optimum, and the
block says so at the bottom whenever it was not asked for. Second, with `-fixb2`
or `-alpha` the corresponding matrix is *imposed*, not estimated — there is no
covariance to test it with, and the block says that instead of producing a
number.

---

## 4a. The entry gate, and what it certifies

At the diagonal rung — `r = 0` with `-diagar -diagma -diagcov` — the exact
likelihood **factorises** into the univariate models, and every run there
verifies two things before anything else is read.

**The crossing identity.** The joint fit must equal the sum of the univariate
fits exactly. That single number tests everything upstream of the likelihood at
once: the transformation, the differencing the rank implies, the parameter
walk, the deterministic terms subtracted and the scaling. If it holds, the
univariate rung crossed intact and a model built on top of it is worth reading;
if it does not, the base is wrong and nothing above it means anything — and the
fault is never in the likelihood routine itself.

**The optimality certificate**, whenever the run was seeded. The gap between the
fit and the values brought in is non-negative by construction and is zero if and
only if those values were the univariate optima, so it says whether what arrived
was a `.pre` — an optimum in re-runnable form — or a specification that still
needed estimating. Both are legitimate inputs; the point is to know which.

This is the same gate the suite's transfer-function program uses, and it is the
place to start: certify the base, then add structure to it.

## 4b. The roots of the estimated operators

Every fit reports the moduli of the roots of the autoregressive and
moving-average operators. The model is stationary and invertible when all of
them exceed one; a modulus at one is marked, and an infinite modulus simply
means the last coefficient matrix of that operator is singular.

```
Roots of the AR and MA operators (moduli; the model is stationary and
invertible when every modulus exceeds one):

  AR (Phi)          inf    1.17582    1.17582    1.74400
  MA (Theta)    1.06441    0.99995*
```

A marked root is worth acting on. The likelihood is defined only inside the
invertible region, so an estimate that reaches its boundary is a constrained
optimum: standard errors are not defined along the binding direction, and
`-fdhess` will decline to compute them and say why. A moving-average root on the
unit circle further suggests the data have been differenced more than they
require, which in this model is governed by the declared rank — `s = M − r`
series are differenced — so the rank is the first thing to re-examine. The
reasoning is set out in [CONVERGENCE.md](CONVERGENCE.md) §2b.

## 5. Residual diagnostics

Every successful fit ends with a diagnosis of its residuals, in two parts.

**The suite's standard block**, `multivariate_diagnostics` copied unchanged from
`drtran`: Hosking's multivariate portmanteau and a multivariate Jarque–Bera.
Copied rather than written here on purpose — the same residual has to read the
same way in `drvarma`, in `drtran` and here, and a private statistic, however
correct, forces comparisons of unlike things.

**And what `drvec` adds**, because a portmanteau cannot answer the question this
model class raises: the **cross-correlation matrices** `R(k)` for `k = 0…K`, with
anything past the ±2/√n band marked.

```
R(k)[i][j] = corr( a_i(t), a_j(t−k) )
```

* the **diagonal** is each equation's own residual ACF — own dynamics not
  captured;
* the **off-diagonal** is a cross effect the model has missed, and **its `k` is
  its order**;
* `R(k)[i][j]` and `R(k)[j][i]` are different statements — that is the
  *direction* of the effect.

**Lag 0 is reported apart and is not counted as a defect.** The contemporaneous
off-diagonal is `Σ`'s, and `Σ` is estimated; counting it would fire the alarm on
every model with correlated innovations, which is the normal case. Under
`-diagcov` it *is* a defect, because then the restriction is imposed, and the
output says so.

This matters when the univariate ARMA is already settled — identified from clean
ACF/PACF work upstream, as the suite's ladder intends. What is left to decide is
whether there are **cross effects and of what order**, and that is a question
about the off-diagonal of `R(k)`, not about the likelihood.

---

## 5b. Forecasting

```
drvec file p q r -case 2 -f 12
```

`-f H` writes an `H`-step forecast **in levels**, in the `.inp`'s column order,
with `±1.96` standard-error bands. Needs `r ≥ 1`: with `r = 0` there is no `W`
block to invert back to levels, and the program says so instead of
approximating.

The forecast is computed on the transformed system, where the model is
stationary, and the transformation is inverted afterwards — the same route the
bootstrap already takes. Every forecast prints a **one-step self-check** against
the engine's own residuals; with the exact default it is at machine zero, and
under `-m 2` (approximate) with `q ≥ 1` its residue is the `ξ` truncation, of
order `xitol`.

The bands are **theoretical**. They come from the model's own innovation
covariance and say nothing about whether the specification is right, and
`-f` forecasts from the end of the sample with parameters estimated on all of
it — so it is **not** an out-of-sample measurement. See
[FORECAST.md](FORECAST.md) for the algorithms, their provenance and the
certificates.

### The `.pre`'s rescaling factor, and why it matters here

A `.pre` describes a model of `w = refactor · BoxCox(z)`, so its deterministic
coefficients are in the units of `w`. The suite's `.pre` files are normally
written with `refactor = 100`, because the optimiser converges there and hangs
at raw scale. `-interv` divides by it before subtracting, and says so; if the
`.pre` was estimated with a Box-Cox `λ ≠ 1` the program warns, because it cannot
check whether the `.inp` you handed it carries the series already transformed —
that one is yours to get right.

Until 2026-08-20 the factor was not applied, which was only harmless while every
case tested had `refactor = 1`. See [HOMOLOGATION.md](HOMOLOGATION.md) §4u.

### The origin of the report: `-O g`

```
drvec file p q r -case 2 -estwin 84 -f 4 -O -1
```

The estimation sample and the origin of the forecast report are two independent
choices, as in drtran and drvarma. `-O g` puts the origin at observation `g` of
the `.inp`; `-O -1` at the current end of the data. The parameters and σ² stay
those of the estimation, and the residuals up to the origin come from the data
cut at the origin. With `-estwin E -O -1` this is **tracking**: observations
have arrived after the window, the model is the same, the ERR column of fuf's
table carries their one-step errors and the forecast leaves from the last one.
Without `-O` the report leaves from the end of the estimation sample, as
before. Needs `-f H`.

### Out of sample: `-estwin E -f H`

```
drvec file p q r -case 2 -estwin 84 -f 4
```

Estimates **once** on observations `1..E`, holds the parameters **fixed**, and
rolls the origin forward one datum at a time over `E … n−H`, comparing each
forecast with what actually happened: MAE, RMSE and MAPE by horizon and series.
The parameters never see the data they are scored against. This is the only
measurement here that says whether one specification forecasts better than
another; a likelihood, an AIC and a theoretical band do not.

The comparison worth making is against the **diagonal rung** — `r = 0` with
`-diagar -diagma -diagcov`, which by Theorem 9 is an ARIMA on each series — and
`tools/forecast_vs_univariate.py` runs it over the bank. What it measures is in
[HOMOLOGATION.md](HOMOLOGATION.md) §4t, and it is not flattering.

### What the `.out` looks like

It follows `drvarma`'s, because that is the multivariate program of the suite
and the one `drvec` shares its engine with. A `key : value` header, then blocks
separated by a line of `=`:

| block | what is in it |
|---|---|
| header | what the run was: model, rank, deterministic case, MA class, flags, calendar, series, observations |
| `OPTIMIZER ...` | the engine's own convergence banner, then the note, `sigma2`, `logelf`, `npar`, AIC, BIC |
| `Estimated Parameters and Standard Deviations` | one row per **free** parameter, grouped by block and named: `D.mink <- ec1`, `muskrat in ec1`, `D.muskrat <- D.mink(-1)`. Estimate, standard error, `t`, `p`, significance codes. A structural zero has no row — that is the difference between a zero that was estimated and one that was assumed |
| `Vector Error Correction Model` | the matrices: `E[W]`, `alpha`, `Gamma(k)`, `theta(k)`, `beta_2`, `beta`, `Pi` with its eigenvalues, `Q`, `Sigma`, `|Sigma|`, `P`, `D` |
| `Cointegration Diagnostics` | the rank condition with its verdict, and the normalisation share |
| `Joint Hypothesis Tests (Wald)` | each `H0`, its χ², its p and the conclusion |
| `Multivariate Residual Diagnostics` | Hosking, Jarque-Bera, and the `R(k)` matrices |
| roots, then `Forecast` | inverse roots and the forecast table |

**The report is in Johansen's notation, not the algorithm's.** Someone who
knows VAR-VECM should not have to translate: `alpha`, `beta`, `Gamma(k)`,
`Pi = alpha beta'`. Internally the model is parameterised Mauricio's way — that
is what makes the exact likelihood computable — and the map is
`alpha = -Lambda`, `beta = B`, `Gamma_k = F_k`, documented in
[MODEL.md](MODEL.md). **The sign matters**: the internal equation carries
`-Lambda`, so a *negative* `alpha` is error-correcting, as in Johansen.

**The `.out` carries results and tests, not commentary.** Lines beginning `!`
are the exception, and there are four of them: they mark the cases where a
number cannot be read at face value — `Λ = 0` is not a test, `Π`'s zero
eigenvalues prove nothing about `r`, the forecast s.e. are theoretical, and
without `-fdhess` the standard errors come from the BFGS factor. Why each of
those is so is argued here and in [INFERENCE.md](INFERENCE.md), which is where an
argument belongs.

### The files a run writes

The suite names every product after the same base, and `drvec` follows it:

| file | when | what is in it |
|---|---|---|
| `<file>.out` | always | the estimation report: convergence, parameters with standard errors, roots, the rank condition, residual diagnostics, the hypothesis block, and the forecast table |
| `<file>.forecast` | with `-f H` | the forecast as a **product**: one block per series, each row **dated** from the `.inp`'s calendar, with level, low, high and standard error |
| `<file>.recursive` | with `-estwin E` | one row per (origin, horizon, series): the actual value, the forecast and the error. This is what a Diebold–Mariano test needs — an aggregate RMSE cannot give one — and it is written **without being asked for**. `-C FILE` redirects it |

Before 0.9 the forecast lived only inside the `.out`, undated, and the
per-origin errors existed only if you remembered `-C`. The measurement that
decides this program's version number was made that way, against a temporary
file; a measurement that carries the version cannot depend on remembering an
option.

## 6. Exit behaviour

### The exit status

| code | meaning |
|---|---|
| `0` | the fit ran to completion. **This includes a termcode-3 stop** — «last global step failed to locate a lower point» — which is an explained stop with its convergence note, not a failure; see [CONVERGENCE.md](CONVERGENCE.md) |
| `1` | the command line or the input file was refused: an unknown option, a value out of range, a file that cannot be read, or a model with at least as many parameters as data points. Nothing was estimated |
| `2` | the estimation was attempted and could not be completed (`ifault ≠ 0`). The `.out` says which of the six conditions failed |

A script can therefore tell the three apart, which it could not before
2026-08-20: every outcome used to exit 0.

### Refused, not ignored

Any argument `drvec` does not recognise stops the run:

```
$ drvec mink_muskrat 2 1 1 -diagcv
drvec: unknown option `-diagcv'
       did you mean `-diagcov'?
```

This is deliberate and it is the suite's convention. A silently ignored option
would estimate a **different model** and report it as the one that was asked
for — and on this data the difference between `Θ` free and `Θ` diagonal is the
difference between a fit that denies its own rank and one that does not
([SPECIFICATION_PLAN.md](SPECIFICATION_PLAN.md) §8). The same applies to values:
`-case 9`, `-m 3`, `-multistart 0` and `-rankadm -1` are all refused.

### Queries

`drvec -h` (or `--help`) prints the option list and exits 0; the last block of
it is generated from the same table the parser uses, so the set of options
documented there **is** the set accepted. `drvec --version` prints the version
and exits 0.

### Messages

`drvec` writes `file.out` whatever happens. `ERROR` messages on stderr mean the
run did not produce an estimate; `WARNING` messages mean it did, but something
about the specification deserves attention. The suite treats
`ERROR output` and `ERROR init_guess` as failures, since both mean the parameter
vector was walked inconsistently.

### `-fixb2row`: a hypothesis on one coefficient of beta

`-fixb2` holds all of `B₂`; most hypotheses on `β` hold **one** coefficient and
leave the rest free — purchasing-power parity in a price system (`β_USA = −1`),
an exclusion, a unit elasticity. `-fixb2row i v` holds row `i` at `v` and the LR
against the free model is the test. Use it rather than the Wald printed in the
exclusion block when the hypothesis is not "this row is zero" in the
normalisation you happen to have: the Wald depends on the normalisation, the LR
does not.

Measured on the case that motivated it (Ecuador, trivariate ln G/Y, ln CPI_USA,
ln CPI_EC; case 3, p = 2, r = 1). The same hypothesis written in two
normalisations — `β_USA = −1` with `β` normalised on CPI_EC, and row USA `= 0`
once CPI_EC is replaced by the gap CPI_EC − CPI_USA:

| | Wald (exclusion block, `-fdhess`) | `-fixb2row` LR |
|---|---|---|
| normalised on CPI_EC, `-fixb2row 2 -1` | 4.17, p = 0.041 | **6.2131573620**, p = 0.0127 |
| normalised on the gap, `-fixb2row 2 0` | 2.02, p = 0.155 | **6.2131573621**, p = 0.0127 |

The joint test with weak exogeneity of CPI_USA (`-fixb2row ... -weakex 2`, 2 df)
gives 6.2695198728 and 6.2695198729. With `s = 1`, `-fixb2row 1 v` and `-fixb2 v`
are the same model and reach the same optimum (−269.7263742490 on the bivariate
of the same study); the suite checks it on mink–muskrat.

### `-xlink`: exogenous transfer inputs, embedded in the VEC

A hybrid of drtran and drvec: a transfer function `ν(B) = ω(B)/δ(B)·Bᵇ` from an
exogenous series `X` to the **level** of a series of the system, with the VEC as
the noise:

    N_t = Y_t − Σ_k ν_k(B) X_{k,t},     N is the VEC process

(drtran's cast "by subtraction"; `ω(B) = ω₀ − ω₁B − …`, `δ(B) = 1 − δ₁B − …`). The
transfer relates levels and the differencing belongs to the noise: by linearity
`∇Y₂` receives `ν(B)∇X` and `W` receives `(ν₁ + B₂′ν₂)(B) X`.

- **X is frozen at its `.pre`** and built as drtran builds it
  (`apply_univariate_model`): `refactor·BoxCox(z)` **minus its own
  deterministics** (an intervention of X is not transmitted); it keeps its mean,
  so `ν(1)·E[X]` goes to the free mean of `W` — hence case 2 or 3 (case 1 is
  refused). X must be observed to the end of the system's sample.
- **Why by subtraction, and so why a backcast.** drtran's dispatch
  (`links_need_subtracting`, BUG-8 there): the embedded cast — the transfer as
  off-diagonal coefficients, the exact likelihood integrating the presample out,
  no backcast — needs input and output to share their differencing operator and
  the input to be a series of the system with its own row. An I(0) input of an
  I(1) output crosses operators, and a frozen X is outside the system, so the
  cast is by subtraction and the presample of X is built as drtran's
  `build_pre_sample` does: real observations of X before the system's sample
  first, then a **backcast with X's ARMA** (on `∇X` when `d = 1`, cumulated back
  to levels). With `b = r = s = 0` no presample is needed and both casts
  coincide (drtran-note, Proposition *Exactness* iii).
- **I(1) inputs** (`d = 1`) are allowed: in levels, the gain `ν(1)` enters `W`,
  i.e. X enters the cointegrating relation. Their embedded alternative — X as a
  weakly exogenous series of the VEC with its own row — is pending (TODO.md
  MEJORA-2), and so is the rank test with I(1) inputs (Harbo et al. 1998).
- **The rung below.** The VEC without inputs is fitted first (with the ladder
  seed, as a plain run); the inputs' fit starts there with `ω = 0, δ = 0`, and
  the logL at that point must equal the VEC's (reported as the bridge
  difference, `0.00e+00`). The LR against the VEC is χ² with Σ(s+1+r) df, with
  the rank held and X fixed; the rank test is NOT recalibrated for the inputs.
- The report gives `ω`, `δ`, the gain `ν(1) = ω(1)/δ(1)` with its delta-method
  s.e., and a Wald per link.

Example (the study that motivated it): `GY.pre GAP.pre 4 0 1 -case 2 -xpre
BXE.pre -xlink net.txt` with `GAP <- BXE 0 0 0`: bridge exact, `ω₀ = −0.0173`
(s.e. 0.0077), LR 5.14, p = 0.023; `β` does not move (−0.372).

### `-xsys`: an input embedded in the system (drtran's embedded cast)

drtran dispatches on the differencing operators: when input and output share
theirs, the transfer goes **inside** the model, the input is a series of the
system with its own row, and the exact likelihood integrates its presample out —
no backcast, nothing subtracted. In a VEC that is the case of an **I(1) input**
(net transfers, a foreign price), and inside means: X is one more series of the
VEC whose equation is its own model, i.e. X is **strongly exogenous**,

    α_X = 0                  (weak exogeneity: X does not adjust, Johansen 1992)
    Γ_k[X][j] = 0, j ≠ X     (no feedback: nothing else in X's short run)

while the rows of the outputs keep everything that makes up the transfer: X's
entry in `β` (the long-run gain), `Γ_k[Y][X]` (the lags) and `Q[Y][X]` (ω₀, the
SVAR identity of drtran-note Prop. 3). It is the conditional VEC of Johansen
(1992) / Harbo et al. (1998) with X's marginal model written out, so the
likelihood is the joint one; the diagonal rung of the ladder is X's own `.pre`,
as for any series.

- X must sit in the `∇Y₂` block (the first `M − r` series): an input does not
  adjust, so no relation can be solved for it.
- The free VEC is fitted with the same search and the LR of the mask is
  reported: **strong exogeneity**. Not rejecting it is what licenses reading the
  outputs' rows as a transfer from X. With `-fixb2row` the inputs stay embedded in
  both models and the LR is about `β` inside the conditional VEC (e.g. the gain
  of X = 0).
- The rank test is not available (Harbo et al.'s tables, or a bootstrap
  conditional on X: TODO.md MEJORA-2); `q = 0` only for now (the masks have not
  been taken through the MA classes). Forecasts work: X is forecast by its own
  row.
- With `-diagar` the `Γ` mask is empty and `-xsys i` is exactly `-weakex i`
  (checked by the suite).

Example (the study that motivated it): `IT.pre GY.pre GAP.pre 4 0 1 -case 2
-xsys 1`, IT = (income + transfers received)/(income + transfers paid), I(1).
Strong exogeneity of IT: LR 3.17, 7 df, p = 0.87. IT in `β`: −0.028 (s.e.
0.056); G/Y −0.372, as without IT. The subtracting cast on the same data
(`GAP <- IT 0 0 0`, `-xlink`) agrees: ω₀ = −0.0021 (0.0024), LR 0.73, p = 0.39.

### `-gzero`: entries of `Γ(k)` held at zero (no feedback in the short run)

`Λ` and the `F_k` are the VEC's own parameters — `vec_shootx` builds `Ȳ`'s VARMA
from them with `C̄` and `C⁻¹` — so a zero in `F_k` **is** a zero in `Γ_k`, whatever
the `r/s` partition. `-gzero i j` holds `Γ_k[i][j] = 0` for `k = 1..p−1`: series
`j` does not enter the short run of equation `i`.

Its use is the **conditional model**. With some series weakly exogenous
(`α = Aψ`, `-alpha`/`-weakex`), the system reads as the others conditional on
them — a transfer network, drtran's ground — only if the outputs do not enter
the inputs' short run either (Johansen 1992; Harbo et al. 1998). `-gzero` for
every (input, output) pair, with `-alpha` on the same fit, is that joint
restriction, and its LR against the free VEC is the test.

- `-xsys i` is the special case "every other series out of `i`'s row" for an
  input in the `∇Y₂` block; `-gzero` names entries, and may hold a `Y1`
  equation's (the series a relation is normalised on). In a bivariate system
  `-gzero 1 2 -weakex 1` is exactly `-xsys 1` (checked by the suite).
- The free VEC (no mask, `α` free) is fitted with the same search and the LR
  reported, df = (p−1)·entries held, plus (M − sa)·r when `α = Aψ` is imposed.
- The diagonal is never held (it is the series' own model, the ladder's rung);
  `p ≥ 2` (at `p = 1` there is no `Γ`); `q = 0` only for now, as `-xsys`.

Example (Martín Manjón and Treadway 1997, the target and two market rates,
1985–2008): `R0T.pre R30.pre R3.pre 4 0 1 -case pre`, normalised on R3. R30 and
R3 weakly exogenous (`-alpha` with `A = e₁`): LR 1.70, 2 df, p = 0.43. R0T out of
their short run (`-gzero 2 1 -gzero 3 1`): LR 6.81, 6 df, p = 0.34. Both, the
conditional model R0T | (R30, R3): LR 7.83, 8 df, p = 0.45.

### `-case pre`, `-nodrift`, `-trend`: the deterministics series by series

Cases 1–3 treat the `∇Y₂` block as a block. A system of prices with drift and a
ratio without one (ln G/Y, ln CPI_USA, ln CPI_EC) is neither case 2 nor case 3,
and in case 3 the ladder's bottom rung cannot reproduce the ratio's univariate
model (G/Y's M1, without a mean, gives −222.91 there instead of its −223.42).

- `-nodrift i` holds the drift of series `i` at zero inside case 3.
- `-case pre` reads that from the `.pre` files: the drift is free if and only if
  the univariate model frees its mean. A mean held at a non-zero value cannot be
  carried and goes free, with a warning. The gate's factorisation contract then
  holds exactly with mixed drifts (checked by the suite). With `r ≥ 1` the drift
  of the Y1 block is `−β₂′E[∇Y₂]`, since W has none; its own `.pre` mean does not
  enter.
- `-trend` adds case 4 (Johansen 1995, ch. 6): `E[W_t] = E[W] + d·(t − t_c)`.
  The equilibrium may drift (convergence, Balassa–Samuelson), and the Y1 block's
  drift becomes `d − β₂′E[∇Y₂]`. In the cast it is a deterministic term of W,
  subtracted from the data. With `-lrtest` every rank r >= 1 carries its r
  slopes and rank 0 none. No table is printed: `-bootstrap N` calibrates the
  statistic, and its samples carry the trend (HOMOLOGATION §4x: at T = 150
  the test of the true rank rejects 3 % at a nominal 5 %).

Measured on the case that motivated it (Ecuador; ln G/Y, ln CPI_USA, ln CPI_EC;
p = 2, r = 1). The test of PPA (`-fixb2row 2 -1`, LR, 1 df):

| deterministics | logL free | PPA LR, p | θ under PPA |
|---|---|---|---|
| case 3 | −279.8178 | 6.21, p 0.013 | 0.19 |
| `-case pre` (G/Y without drift; LR against case 3: 1.74, p 0.19) | −280.6899 | 5.09, p 0.024 | 0.19 |
| `-case pre -trend` | −280.6890 | **0.15, p 0.70** | **0.45** |

Without the trend, PPA ties CPI_EC's drift to CPI_USA's. With it, the
differential has somewhere to go: the trend takes −0.25 (p 0.09) and PPA is no
longer rejected.

