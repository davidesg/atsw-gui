/*****************************************************************************/
/*  matrices.c -- -matrices: LA IDENTIFICACION POR MATRICES                  */
/*                                                                           */
/*  Las tablas de Jenkins y Alavi (1981, §3.3) y de Tiao y Box (1981, §4.1)  */
/*  sobre las series estacionarias de la puerta, w_t (las de -echelon        */
/*  search). Es identification_mv del porte (drvarma-python), operacion por  */
/*  operacion; sima las lee en identify_matrices y lag_order.                */
/*                                                                           */
/*   R_k   las matrices de correlacion muestral, r_ij(k) = corr(w_i,t ,      */
/*         w_j,t-k), con el error tipico de Bartlett (3.13): para r_ij(k),   */
/*         sqrt((1 + 2 SUM_{h<k} r_ii(h) r_jj(h)) / n). Un corte tras q      */
/*         sugiere un MA(q).                                                 */
/*   S_k   las matrices de correlacion parcial: la ultima matriz del AR(k)   */
/*         de Yule-Walker (3.11) sobre las series tipificadas, error tipico  */
/*         1/sqrt(n). Un corte tras p sugiere un AR(p).                      */
/*   S_k(q) las de Alavi (1973), (3.14)-(3.15): la ultima matriz del AR(k)   */
/*         con las covarianzas desde q + 1. Un corte tras p, un ARMA(p, q).  */
/*   La autorregresion por pasos (Tiao y Box, §4.1): cada AR(l) por minimos  */
/*         cuadrados con constante sobre la MISMA muestra t = L+1..n; Phi_l  */
/*         con sus t, M(l) = -(N - 1/2 - l m) ln(|S(l)|/|S(l-1)|) (4.3),     */
/*         N = n - L - 1, chi-cuadrado con m^2 g.l.; la diagonal de          */
/*         Sigma(l) = S(l)/(n - L) y AIC = N ln|S(l)/N| + 2 l m^2.           */
/*                                                                           */
/*  Solo da las tablas: no estima por maxima verosimilitud.                  */
/*  Copyright (C) 2026 A.B. Treadway & D.E. Guerrero. GNU GPL v2+.           */
/*****************************************************************************/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "main.h"
#include "matrices.h"

static double **mat(int r, int c)
{
    int i;
    double **a = (double **)calloc((size_t)(r > 0 ? r : 1), sizeof(double *));
    for (i = 0; i < r; i++) a[i] = (double *)calloc((size_t)(c > 0 ? c : 1), sizeof(double));
    return a;
}
static void free_mat(double **a, int r) { int i; for (i = 0; i < r; i++) free(a[i]); free(a); }

/* C(k) = (1/n) SUM_t (x_t - xbar)(x_{t-k} - xbar)'; C(-k) = C(k)'. x ya centrada. */
static void cov(double **x, int n, int m, int k, double **C)
{
    int i, j, t, kk = k < 0 ? -k : k;
    for (i = 0; i < m; i++)
        for (j = 0; j < m; j++) {
            double s = 0.0;
            for (t = kk; t < n; t++) s += x[t][i] * x[t - kk][j];
            if (k >= 0) C[i][j] = s / n; else C[j][i] = s / n;
        }
}

/* Gauss con pivote parcial: resuelve A X = B (A n x n, B n x r), en su sitio.
   Devuelve el determinante de A (0 si es singular).                        */
static double resuelve(double **A, double **B, int n, int r)
{
    int i, j, k, piv;
    double det = 1.0;
    for (k = 0; k < n; k++) {
        double mx = fabs(A[k][k]);
        piv = k;
        for (i = k + 1; i < n; i++) if (fabs(A[i][k]) > mx) { mx = fabs(A[i][k]); piv = i; }
        if (mx == 0.0) return 0.0;
        if (piv != k) {
            double *t = A[k]; A[k] = A[piv]; A[piv] = t;
            if (B) { t = B[k]; B[k] = B[piv]; B[piv] = t; }
            det = -det;
        }
        det *= A[k][k];
        for (i = k + 1; i < n; i++) {
            double f = A[i][k] / A[k][k];
            if (f == 0.0) continue;
            for (j = k; j < n; j++) A[i][j] -= f * A[k][j];
            if (B) for (j = 0; j < r; j++) B[i][j] -= f * B[k][j];
        }
    }
    if (B)
        for (k = n - 1; k >= 0; k--)
            for (j = 0; j < r; j++) {
                double s = B[k][j];
                for (i = k + 1; i < n; i++) s -= A[k][i] * B[i][j];
                B[k][j] = s / A[k][k];
            }
    return det;
}

static double det_de(double **M, int m)
{
    double **A = mat(m, m), d;
    int i, j;
    for (i = 0; i < m; i++) for (j = 0; j < m; j++) A[i][j] = M[i][j];
    d = resuelve(A, NULL, m, 0);
    free_mat(A, m);
    return d;
}

/* La ultima matriz del AR(k) desde las covarianzas C(q+1..q+k):
   SUM_l Phi_l C(h - l) = C(h), h = q+1..q+k. Deja Phi_k en P (m x m).     */
static void ultima_ar(double **z, int n, int m, int k, int q, double **P)
{
    int K = k + q, l, j, h, a, b, mk = m * k;
    double ***C = (double ***)calloc((size_t)(2 * K + 1), sizeof(double **));
    double **M = mat(mk, mk), **R = mat(mk, m);

    for (h = -K; h <= K; h++) { C[h + K] = mat(m, m); cov(z, n, m, h, C[h + K]); }
    /* Phi M = rhs con Phi m x mk; se resuelve M' Phi' = rhs' */
    for (l = 1; l <= k; l++)
        for (j = 0, h = q + 1; h <= q + k; j++, h++)
            for (a = 0; a < m; a++)
                for (b = 0; b < m; b++)
                    M[j * m + b][(l - 1) * m + a] = C[h - l + K][a][b];        /* (M')[col][row] */
    for (j = 0, h = q + 1; h <= q + k; j++, h++)
        for (a = 0; a < m; a++)
            for (b = 0; b < m; b++) R[j * m + b][a] = C[h + K][a][b];          /* rhs' */
    resuelve(M, R, mk, m);
    for (a = 0; a < m; a++)
        for (b = 0; b < m; b++) P[a][b] = R[(k - 1) * m + b][a];
    for (h = 0; h < 2 * K + 1; h++) free_mat(C[h], m);
    free(C); free_mat(M, mk); free_mat(R, mk);
}

/* Minimos cuadrados del AR(l) con constante sobre x[L..n-1]: B ((1+lm) x m),
   los residuos e y la diagonal de (X'X)^-1.                                */
static void ls_var(double **x, int n, int m, int l, int L, double **B, double **e, double *xxi)
{
    int T = n - L, k = 1 + l * m, t, i, j, c;
    double **X = mat(T, k), **A = mat(k, k), **Y = mat(k, m), **I = mat(k, k);

    for (t = 0; t < T; t++) {
        X[t][0] = 1.0;
        for (j = 1; j <= l; j++)
            for (c = 0; c < m; c++) X[t][1 + (j - 1) * m + c] = x[L + t - j][c];
    }
    for (i = 0; i < k; i++)
        for (j = 0; j < k; j++) {
            double s = 0.0;
            for (t = 0; t < T; t++) s += X[t][i] * X[t][j];
            A[i][j] = s;
        }
    for (i = 0; i < k; i++) I[i][i] = 1.0;
    resuelve(A, I, k, k);                                    /* I = (X'X)^-1 */
    for (i = 0; i < k; i++) xxi[i] = I[i][i];
    for (i = 0; i < k; i++)
        for (c = 0; c < m; c++) {
            double s = 0.0;
            for (t = 0; t < T; t++) s += X[t][i] * x[L + t][c];
            Y[i][c] = s;                                     /* X'Y */
        }
    for (i = 0; i < k; i++)
        for (c = 0; c < m; c++) {
            double s = 0.0;
            for (j = 0; j < k; j++) s += I[i][j] * Y[j][c];
            B[i][c] = s;
        }
    for (t = 0; t < T; t++)
        for (c = 0; c < m; c++) {
            double s = 0.0;
            for (i = 0; i < k; i++) s += X[t][i] * B[i][c];
            e[t][c] = x[L + t][c] - s;
        }
    free_mat(X, T); free_mat(A, k); free_mat(Y, k); free_mat(I, k);
}

static char simbolo(double v, double se) { return v > 2.0 * se ? '+' : v < -2.0 * se ? '-' : '.'; }

/* Una pila de matrices: una linea por k y serie, con sus simbolos. */
static void escribe_pila(FILE *o, const char *nom, double ***M, double ***SE, double se1, int K, int m,
                         char names[][ESC_NAMELEN_M])
{
    int k, i, j;
    fprintf(o, "  %-4s  k  %-12s", "", "series");
    for (j = 0; j < m; j++) fprintf(o, " %10.10s", names[j]);
    fprintf(o, "   symbols\n");
    for (k = 0; k < K; k++)
        for (i = 0; i < m; i++) {
            fprintf(o, "  %-4s %2d  %-12.12s", nom, k + 1, names[i]);
            for (j = 0; j < m; j++) fprintf(o, " %10.4f", M[k][i][j]);
            fprintf(o, "   ");
            for (j = 0; j < m; j++) fprintf(o, "%s%c", j ? " " : "", simbolo(M[k][i][j], SE ? SE[k][i][j] : se1));
            fprintf(o, "\n");
        }
}

int tb_matrices(FILE *out, double **w, int n, int m, char names[][ESC_NAMELEN_M], int K, int qmax)
{
    double **z, ***R, ***Rse, ***S, ****Sq = NULL, **Sprev, **e0, **B0, *xxi;
    double se1, N;
    int i, j, k, t, q, l, f, L = K, T, sig_last = 0;
    int sig[64];

    if (m < 2 || K < 1 || n - L - 1 - L * m < 2) {
        for (f = 0; f < 2; f++)
            fprintf(f ? out : stdout, "ERROR: -matrices: %d observations are too few for %d lags of %d series\n",
                    n, K, m);
        return 1;
    }
    /* tipificadas */
    z = mat(n, m);
    for (j = 0; j < m; j++) {
        double s = 0.0, v = 0.0;
        for (t = 0; t < n; t++) s += w[t][j];
        s /= n;
        for (t = 0; t < n; t++) v += (w[t][j] - s) * (w[t][j] - s);
        v = sqrt(v / n);
        for (t = 0; t < n; t++) z[t][j] = (w[t][j] - s) / v;
    }
    se1 = 1.0 / sqrt((double)n);
    R = (double ***)calloc((size_t)K, sizeof(double **));
    Rse = (double ***)calloc((size_t)K, sizeof(double **));
    S = (double ***)calloc((size_t)K, sizeof(double **));
    for (k = 0; k < K; k++) {
        R[k] = mat(m, m); Rse[k] = mat(m, m); S[k] = mat(m, m);
        cov(z, n, m, k + 1, R[k]);
        ultima_ar(z, n, m, k + 1, 0, S[k]);
    }
    for (k = 0; k < K; k++)                     /* Bartlett (3.13) */
        for (i = 0; i < m; i++)
            for (j = 0; j < m; j++) {
                double v = 1.0;
                for (l = 0; l < k; l++) v += 2.0 * R[l][i][i] * R[l][j][j];
                Rse[k][i][j] = sqrt(v / n);
            }
    if (qmax > 0) {
        Sq = (double ****)calloc((size_t)qmax, sizeof(double ***));
        for (q = 0; q < qmax; q++) {
            Sq[q] = (double ***)calloc((size_t)K, sizeof(double **));
            for (k = 0; k < K; k++) { Sq[q][k] = mat(m, m); ultima_ar(z, n, m, k + 1, q + 1, Sq[q][k]); }
        }
    }

    for (f = 0; f < 2; f++) {
        FILE *o = f ? out : stdout;
        fprintf(o, "=============================================================\n");
        fprintf(o, "  THE IDENTIFICATION BY MATRICES (Jenkins and Alavi 1981; Tiao and Box 1981)\n");
        fprintf(o, "=============================================================\n");
        fprintf(o, "  On the stationary series of the gate, w_t, %d observations, %d lags.\n", n, K);
        fprintf(o, "  Series, in order:");
        for (j = 0; j < m; j++) fprintf(o, " %s", names[j]);
        fprintf(o, "\n  The (i, j) element is the effect of series j at lag k on series i.\n");
        fprintf(o, "  Symbols: + and - beyond two standard errors, . within.\n\n");
        fprintf(o, "  R_k, the sample correlation matrices, r_ij(k) = corr(w_i,t , w_j,t-k);\n"
                   "  Bartlett's standard errors (3.13). A cut-off after q suggests an MA(q).\n");
        escribe_pila(o, "R", R, Rse, 0.0, K, m, names);
        fprintf(o, "\n  S_k, the partial correlation matrices (Yule-Walker on the standardised\n"
                   "  series, 3.11); standard error %.4f. A cut-off after p suggests an AR(p).\n", se1);
        escribe_pila(o, "S", S, NULL, se1, K, m, names);
        for (q = 0; q < qmax; q++) {
            char nm[16];
            snprintf(nm, sizeof nm, "S(%d)", q + 1);
            fprintf(o, "\n  S_k(%d), Alavi's q-conditioned partial correlation matrices (3.14-3.15);\n"
                       "  a cut-off after p suggests an ARMA(p, %d). Unstable at higher k: read the\n"
                       "  cut-off, not the size.\n", q + 1, q + 1);
            escribe_pila(o, nm, Sq[q], NULL, se1, K, m, names);
        }
        if (m >= 3) {
            fprintf(o, "\n  Determinants (scalar guides with the same cut-offs):\n    k      |R_k|      |S_k|");
            for (q = 0; q < qmax; q++) fprintf(o, "   |S_k(%d)|", q + 1);
            fprintf(o, "\n");
            for (k = 0; k < K; k++) {
                fprintf(o, "  D    %2d %10.4g %10.4g", k + 1, det_de(R[k], m), det_de(S[k], m));
                for (q = 0; q < qmax; q++) fprintf(o, " %10.4g", det_de(Sq[q][k], m));
                fprintf(o, "\n");
            }
        }
    }

    /* la autorregresion por pasos, sobre la muestra comun t = L+1..n */
    T = n - L;
    N = n - L - 1;
    e0 = mat(T, m); B0 = mat(1, m); xxi = (double *)calloc((size_t)(1 + L * m), sizeof(double));
    ls_var(w, n, m, 0, L, B0, e0, xxi);
    Sprev = mat(m, m);
    for (i = 0; i < m; i++)
        for (j = 0; j < m; j++) { double s = 0; for (t = 0; t < T; t++) s += e0[t][i] * e0[t][j]; Sprev[i][j] = s; }
    for (f = 0; f < 2; f++) {
        FILE *o = f ? out : stdout;
        fprintf(o, "\n  THE STEPWISE AUTOREGRESSION (Tiao and Box 1981, 4.1): each AR(l) by least\n"
                   "  squares with a constant, on the same %d observations; M(l) (4.3), chi-squared\n"
                   "  with %d d.f. under Phi_l = 0; diag Sigma(l) = S(l)/%d.\n", T, m * m, T);
        fprintf(o, "          l       M(l)   df  p-value          AIC   diag Sigma\n");
    }
    {
        double ***P = (double ***)calloc((size_t)L, sizeof(double **)), ***Tr = (double ***)calloc((size_t)L, sizeof(double **));
        for (l = 1; l <= L; l++) {
            int kc = 1 + l * m, r0 = 1 + (l - 1) * m;
            double **B = mat(kc, m), **e = mat(T, m), **Sl = mat(m, m), *xx = (double *)calloc((size_t)kc, sizeof(double));
            double Ml, pv, aic, dof = T - kc, d1, d0;
            ls_var(w, n, m, l, L, B, e, xx);
            for (i = 0; i < m; i++)
                for (j = 0; j < m; j++) { double s = 0; for (t = 0; t < T; t++) s += e[t][i] * e[t][j]; Sl[i][j] = s; }
            d1 = det_de(Sl, m); d0 = det_de(Sprev, m);
            Ml = -(N - 0.5 - l * m) * log(d1 / d0);
            pv = 1.0 - chisq(Ml, m * m);
            if (pv < 0) pv = 0;
            { double **Sn = mat(m, m); for (i = 0; i < m; i++) for (j = 0; j < m; j++) Sn[i][j] = Sl[i][j] / N;
              aic = N * log(det_de(Sn, m)) + 2.0 * l * m * m; free_mat(Sn, m); }
            P[l - 1] = mat(m, m); Tr[l - 1] = mat(m, m);
            for (i = 0; i < m; i++)
                for (j = 0; j < m; j++) {
                    double se = sqrt(Sl[i][i] / dof * xx[r0 + j]);
                    P[l - 1][i][j] = B[r0 + j][i];
                    Tr[l - 1][i][j] = se > 0 ? P[l - 1][i][j] / se : 0.0;
                }
            sig[l - 1] = pv < 0.05;
            if (pv < 0.05) sig_last = l;
            for (f = 0; f < 2; f++) {
                FILE *o = f ? out : stdout;
                fprintf(o, "  M    %2d %10.4f %4d %8.4f %12.4f  ", l, Ml, m * m, pv, aic);
                for (i = 0; i < m; i++) fprintf(o, " %12.6f", Sl[i][i] / T);
                fprintf(o, "\n");
            }
            for (i = 0; i < m; i++) for (j = 0; j < m; j++) Sprev[i][j] = Sl[i][j];
            free_mat(B, kc); free_mat(e, T); free_mat(Sl, m); free(xx);
        }
        for (f = 0; f < 2; f++) {
            FILE *o = f ? out : stdout;
            fprintf(o, "\n  Phi_l, the last matrix of each AR(l), with its t-ratios (symbols at +-2):\n");
            fprintf(o, "          l  %-12s", "series");
            for (j = 0; j < m; j++) fprintf(o, " %10.10s", names[j]);
            fprintf(o, "  ");
            for (j = 0; j < m; j++) fprintf(o, " %8.8s", names[j]);
            fprintf(o, "   symbols\n");
            for (l = 0; l < L; l++)
                for (i = 0; i < m; i++) {
                    fprintf(o, "  P    %2d  %-12.12s", l + 1, names[i]);
                    for (j = 0; j < m; j++) fprintf(o, " %10.4f", P[l][i][j]);
                    fprintf(o, "  ");
                    for (j = 0; j < m; j++) fprintf(o, " %8.2f", Tr[l][i][j]);
                    fprintf(o, "   ");
                    for (j = 0; j < m; j++) fprintf(o, "%s%c", j ? " " : "", simbolo(Tr[l][i][j], 1.0));
                    fprintf(o, "\n");
                }
            fprintf(o, "\n  By M(l) at 5%%, the last significant l: %d", sig_last);
            {
                int g = 0;
                for (l = 1; l < sig_last; l++)
                    if (!sig[l - 1]) { fprintf(o, "%s%d", g ? ", " : " (not significant on the way: ", l); g = 1; }
                if (g) fprintf(o, ")");
            }
            fprintf(o, ".\n  These are identifications by least squares: the orders they suggest are\n"
                       "  then fitted by exact maximum likelihood.\n\n");
        }
        for (l = 0; l < L; l++) { free_mat(P[l], m); free_mat(Tr[l], m); }
        free(P); free(Tr);
    }
    free_mat(e0, T); free_mat(B0, 1); free(xxi); free_mat(Sprev, m);
    for (k = 0; k < K; k++) { free_mat(R[k], m); free_mat(Rse[k], m); free_mat(S[k], m); }
    free(R); free(Rse); free(S);
    for (q = 0; q < qmax; q++) { for (k = 0; k < K; k++) free_mat(Sq[q][k], m); free(Sq[q]); }
    free(Sq);
    free_mat(z, n);
    return 0;
}
