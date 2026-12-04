/*
 * vector.c -- la pagina 3 POR EL VECTOR: la identificacion de la ruta V
 * (Tiao y Box) y de la forma echelon (docs/ESTUDIO-ruta-v.md §4.4).
 *
 * La pestaña de la CCF de la puerta (identifica.c) es la de la ruta U: los
 * univariantes en la diagonal y la dinamica cruzada que les falta. Por la V
 * lo propio de cada serie es un AR(p)/MA(q) libre, y lo que se identifica es
 * el orden del vector entero:
 *
 * 1. LA TABLA DE ORDENES (sima lag_order): VAR(1..pmax) por la V, cada uno
 *    por MV exacta con drvarma (p 0 -route v), con la LR de cada paso contra
 *    el anterior, AIC y BIC. Tiao y Box leen la columna de arriba abajo y se
 *    paran donde ningun paso mas es significativo. La tabla EMPIEZA EN
 *    VAR(1) (decision 3 del estudio): el VAR(0) de la V no es la diagonal
 *    univariante, y la LR de VAR(0) a VAR(1) compararia dos clases de parte
 *    propia. La diagonal (la puerta) se cita aparte, con su AIC y su BIC,
 *    que si se comparan con la misma muestra. Al lado, la LR de cada VAR(p)
 *    contra el mismo modelo sin cruzados, que escribe el motor.
 *    Un VAR(p) por debajo del VAR(p-1) que anida no es un optimo: se
 *    reintenta desde cero (con q = 0 el motor arranca por mco), se queda el
 *    mejor y la tabla lo dice (sima, BUG-0019).
 *
 * 2. LA BUSQUEDA DE INDICES (sima identify_echelon): drvarma -echelon
 *    search, Lutkepohl y Poskitt (etapas I y II) por SC o HQ. La tabla de
 *    candidatos sale del .out (lib/outvarma). Con MA en el modelo, la forma
 *    echelon es la que esta identificada.
 *
 * «Al modelo» lleva el VAR(p) (ruta V, q = 0) o los indices (forma echelon)
 * a la pagina 4. Las corridas son artefactos del sistema, como la puerta:
 * <caso>_ordenv<p> y <caso>_indices; al abrir el sistema se releen.
 *
 * 3. LA IDENTIFICACION POR MATRICES (sima identify_matrices; fase 3b):
 *    drvarma -matrices escribe, sobre las estacionarias de la puerta, R_k,
 *    S_k, S_k(q) y la autorregresion por pasos de Tiao y Box con M(l); aqui
 *    se leen (lib/outvarma) y se enseñan como Tiao y Box: por cada k, los
 *    simbolos + - . de R_k, S_k y Phi_k, y M(k) con su p. El calculo es del
 *    motor (y de su porte, identification_mv), no de la GUI.
 */

#include <math.h>
#include <string.h>
#include <glib/gstdio.h>

#include "sim.h"

/* --- lo que se lee ------------------------------------------------------- */

static void propone( Sim *m );

static gchar *firma( Sim *m )
{
    GString *g = g_string_new( NULL );
    int i;
    for (i = 0; i < m->sis.n; i++) g_string_append_printf( g, "%s\n", m->sis.s[i].ruta );
    return g_string_free( g, FALSE );
}

static gchar *base_orden( Sim *m, int p, gboolean cero )
{
    gchar *nom = g_strdup_printf( "ordenv%d%s", p, cero ? "z" : "" ), *r = sim_artefacto( m, nom );
    g_free( nom );
    return r;
}

/* Lee una fila de su .out. FALSE si no esta o no trae la logL. */
static gboolean lee_fila( const char *out, VvFila *f )
{
    VarmaOut *v = g_new0( VarmaOut, 1 );
    gboolean ok = ov_parse_file( out, v ) == 0 && v->tiene_logl && !v->fallo;

    if (ok) {
        f->logl = v->logl;
        f->npar = v->npar;
        f->nobs = v->nobs;
        f->it = v->iteraciones;
        f->optim = v->optim;
        f->tiene_sc = v->tiene_lr && v->lr_sin_cruzados;
        f->lr_sc = v->lr; f->p_sc = v->lr_p; f->df_sc = v->lr_df;
        f->ok = TRUE;
    }
    g_free( v );
    return ok;
}

/* La fila p, la mejor de sus dos corridas (la del motor y, si la hubo, la
 * reintentada desde cero).                                             */
static gboolean carga_fila( Sim *m, int p )
{
    PagVector *V = &m->vv;
    VvFila a = { 0 }, b = { 0 };
    gchar *s, *o;
    gboolean ha, hb;

    s = base_orden( m, p, FALSE ); o = g_strdup_printf( "%s.out", s );
    ha = lee_fila( o, &a ); g_free( o ); g_free( s );
    s = base_orden( m, p, TRUE ); o = g_strdup_printf( "%s.out", s );
    hb = lee_fila( o, &b ); g_free( o ); g_free( s );
    if (hb && ( !ha || b.logl > a.logl + 1e-6 )) { a = b; a.cero = TRUE; }
    a.p = p;
    V->fila[p] = a;
    return ha || hb;
}

/* LA LECTURA: las LR de cada paso, AIC, BIC y los tres ordenes. */
static void calcula( Sim *m )
{
    PagVector *V = &m->vv;
    const VarmaOut *g = m->pp.v;
    int p, ult = 1;
    double maic = HUGE_VAL, mbic = HUGE_VAL;

    V->p_lr = V->p_aic = V->p_bic = 0;
    for (p = 1; p <= V->pmax; p++) {
        VvFila *f = &V->fila[p];
        double aic, bic;
        if (!f->ok) continue;
        f->debajo = p > 1 && V->fila[p - 1].ok && f->logl < V->fila[p - 1].logl - 1e-6;
        aic = -2 * f->logl + 2 * f->npar;
        bic = -2 * f->logl + f->npar * log( f->nobs > 0 ? f->nobs : 1 );
        if (aic < maic) { maic = aic; V->p_aic = p; }
        if (bic < mbic) { mbic = bic; V->p_bic = p; }
        if (p > 1 && V->fila[p - 1].ok) {
            double lr = 2 * ( f->logl - V->fila[p - 1].logl );
            int df = f->npar - V->fila[p - 1].npar;
            if (df > 0 && sis_chi2_p( lr > 0 ? lr : 0, df ) < 0.05) ult = p;
        }
    }
    V->p_lr = V->fila[1].ok ? ult : 0;
    V->npar_diag = 0;
    if (g && g->tiene_logl && puerta_estado( m ) == 1) {
        int n = V->fila[1].ok ? V->fila[1].nobs : g->nobs;
        V->logl_diag = g->logl;
        V->npar_diag = g->npar;
        V->aic_diag = -2 * g->logl + 2 * g->npar;
        V->bic_diag = -2 * g->logl + g->npar * log( n > 0 ? n : 1 );
    }
}

void vector_desde( Sim *m )
{
    PagVector *V = &m->vv;
    gchar *s, *o;
    int p;

    V->pmax = 0;
    for (p = 1; p <= VV_PMAX && carga_fila( m, p ); p++) V->pmax = p;
    calcula( m );
    s = sim_artefacto( m, "indices" );
    o = g_strdup_printf( "%s.out", s );
    if (!V->bus) V->bus = g_new0( VarmaOut, 1 );
    if (ov_parse_file( o, V->bus ) != 0 || !V->bus->busqueda) { g_free( V->bus ); V->bus = NULL; }
    g_free( o ); g_free( s );
    s = sim_artefacto( m, "matrices" );
    o = g_strdup_printf( "%s.out", s );
    if (!V->mat) V->mat = g_new0( VarmaOut, 1 );
    if (ov_parse_file( o, V->mat ) != 0 || !V->mat->mat.hay) { g_free( V->mat ); V->mat = NULL; }
    g_free( o ); g_free( s );
    g_free( V->firma );
    V->firma = firma( m );
    propone( m );
}

void vector_olvida( Sim *m )
{
    PagVector *V = &m->vv;
    if (V->trabajo) { V->pmax_pedido = -1; engine_stop( V->trabajo ); }
    V->pila = V->ver_pide = V->s_pmax = V->b_ordenes = V->tabla = V->ver_ordenes = NULL;
    V->s_usar_p = V->b_usar_var = V->s_nmax = V->cb_crit = V->b_buscar = V->tabla_ind = NULL;
    V->ver_indices = V->b_usar_ind = V->b_usar_otro = V->b_parar = NULL;
    V->b_matrices = V->s_kmat = V->tabla_mat = V->ver_mat = NULL;
}

void vector_libera( Sim *m )
{
    g_free( m->vv.bus );   m->vv.bus = NULL;
    g_free( m->vv.mat );   m->vv.mat = NULL;
    g_free( m->vv.firma ); m->vv.firma = NULL;
}

/* El p que se propone llevar al modelo: el de la LR. */
static void propone( Sim *m )
{
    PagVector *V = &m->vv;
    if (!V->s_usar_p || V->pmax < 1) return;
    gtk_spin_button_set_range( GTK_SPIN_BUTTON(V->s_usar_p), 1, V->pmax );
    gtk_spin_button_set_value( GTK_SPIN_BUTTON(V->s_usar_p), V->p_lr > 0 ? V->p_lr : 1 );
}

/* --- lo que corre -------------------------------------------------------- */

static gboolean lanza( Sim *m );

static gboolean pulso( gpointer d )
{
    Sim *m = d;
    if (!m->vv.corriendo || !m->avance) return G_SOURCE_REMOVE;
    gtk_progress_bar_pulse( GTK_PROGRESS_BAR(m->avance) );
    return G_SOURCE_CONTINUE;
}

static void acaba( Sim *m, const char *fmt, ... ) G_GNUC_PRINTF(2, 3);
static void acaba( Sim *m, const char *fmt, ... )
{
    va_list ap;
    gchar *t;

    m->vv.corriendo = FALSE;
    m->vv.trabajo = NULL;
    m->vv.que = 0;
    if (!m->ventana) return;
    if (m->avance) gtk_widget_hide( m->avance );
    va_start( ap, fmt );
    t = g_strdup_vprintf( fmt, ap );
    va_end( ap );
    sim_estado( m, "%s", t );
    g_free( t );
    sim_refresca( m );
}

static void on_done( const EngineResult *r, gpointer d )
{
    Sim *m = d;
    PagVector *V = &m->vv;

    (void) r;
    V->trabajo = NULL;
    if (!m->ventana) { V->corriendo = FALSE; return; }
    if (V->que == 3) {
        gchar *s = sim_artefacto( m, "matrices" ), *o = g_strdup_printf( "%s.out", s );
        if (!V->mat) V->mat = g_new0( VarmaOut, 1 );
        if (ov_parse_file( o, V->mat ) != 0 || !V->mat->mat.hay || !V->mat->mat.nM) {
            g_free( V->mat ); V->mat = NULL;
            acaba( m, "La identificación por matrices no dejó sus tablas (mira %s).", o );
        } else
            acaba( m, "Las matrices de Tiao y Box: %d retardos; por M(l), l = %d.", V->mat->mat.K,
                   V->mat->mat.p_ml );
        g_free( o ); g_free( s );
        return;
    }
    if (V->que == 2) {
        gchar *s = sim_artefacto( m, "indices" ), *o = g_strdup_printf( "%s.out", s );
        if (!V->bus) V->bus = g_new0( VarmaOut, 1 );
        if (ov_parse_file( o, V->bus ) != 0 || !V->bus->busqueda) {
            g_free( V->bus ); V->bus = NULL;
            acaba( m, "La búsqueda de índices no dejó su tabla (mira %s).", o );
        } else
            acaba( m, "Índices de la forma echelon: %s por %s (%s por %s).", V->bus->elegido,
                   V->bus->criterio_busqueda, V->bus->otro, V->bus->otro_criterio );
        g_free( o ); g_free( s );
        return;
    }
    /* la tabla de ordenes: la fila cur acaba de correr */
    if (V->pmax_pedido < 0) {                     /* lo paro el analista */
        V->pmax = V->cur - 1;
        while (V->pmax >= 1 && !carga_fila( m, V->pmax )) V->pmax--;
        calcula( m );
        propone( m );
        acaba( m, "Detenido: la tabla llega hasta VAR(%d).", V->pmax );
        return;
    }
    if (!carga_fila( m, V->cur ) && !V->reintento) {
        V->pmax = V->cur - 1;
        calcula( m );
        propone( m );
        acaba( m, "El VAR(%d) por la ruta V no se pudo estimar: la tabla llega hasta VAR(%d).",
               V->cur, V->pmax );
        return;
    }
    V->pmax = V->cur;
    calcula( m );
    if (!V->reintento && V->cur > 1 && V->fila[V->cur].debajo) {
        V->reintento = TRUE;                      /* otra vez, desde cero */
        if (lanza( m )) return;
    }
    V->reintento = FALSE;
    V->cur++;
    if (V->cur <= V->pmax_pedido && lanza( m )) return;
    propone( m );
    acaba( m, "Tabla de órdenes por la ruta V: VAR(1) a VAR(%d).", V->pmax );
}

static gboolean lanza( Sim *m )
{
    PagVector *V = &m->vv;
    const char *av[SIS_MAX_SER + 32];
    char buf[4096];
    gchar *base, *dir;
    int k;

    if (V->que == 3) {
        base = sim_artefacto( m, "matrices" );
        k = sis_orden_matrices( &m->sis, V->cur, base, buf, sizeof buf, av, G_N_ELEMENTS(av) - 1 );
    } else if (V->que == 2) {
        int nmax = gtk_spin_button_get_value_as_int( GTK_SPIN_BUTTON(V->s_nmax) );
        const char *c = gtk_combo_box_get_active( GTK_COMBO_BOX(V->cb_crit) ) == 1 ? "HQ" : "SC";
        base = sim_artefacto( m, "indices" );
        k = sis_orden_busqueda( &m->sis, nmax, c, base, buf, sizeof buf, av, G_N_ELEMENTS(av) - 1 );
    } else {
        SisModelo mo;
        sis_modelo_orden_v( &mo, m->sis.n, V->cur );
        if (V->reintento) mo.arranque = SIS_ARRANQUE_CERO;
        base = base_orden( m, V->cur, V->reintento );
        k = sis_orden_modelo( &m->sis, &mo, base, buf, sizeof buf, av, G_N_ELEMENTS(av) - 1 );
    }
    if (k < 0) { g_free( base ); return FALSE; }
    av[k] = NULL;
    {
        gchar *o = g_strdup_printf( "%s.out", base );
        g_remove( o );
        g_free( o );
    }
    dir = g_path_get_dirname( base );
    V->trabajo = engine_start( dir, "drvarma", av, NULL, NULL, on_done, m );
    g_free( dir );
    g_free( base );
    if (V->trabajo && m->ventana)
        sim_estado( m, V->que == 3 ? "drvarma calcula las matrices de Tiao y Box…"
                       : V->que == 2 ? "drvarma busca los índices de la forma echelon…"
                                   : V->reintento ? "drvarma: el VAR(%d) otra vez, desde cero…"
                                                  : "drvarma estima el VAR(%d) por la ruta V…", V->cur );
    return V->trabajo != NULL;
}

/* Lo que tiene que estar antes de lanzar nada. */
static gboolean puede( Sim *m )
{
    char why[512];
    gchar *mot;

    if (m->vv.corriendo || m->pe.corriendo || m->pp.corriendo || m->pd.corriendo) return FALSE;
    if (m->sis.n < 2) { sim_estado( m, "Hacen falta al menos dos series («1 · Series»)." ); return FALSE; }
    if (puerta_estado( m ) != 1) {
        sim_estado( m, "Antes, la puerta superada («2 · Puerta»): la ruta V parte de los mismos "
                       "univariantes." );
        return FALSE;
    }
    if (!sim_caso_al_dia( m, why, sizeof why )) { sim_estado( m, "%s", why ); return FALSE; }
    if (!( mot = sim_hermano( "drvarma" ) )) {
        sim_estado( m, "No encuentro drvarma («make» en engines/drvarma)." );
        return FALSE;
    }
    g_free( mot );
    return TRUE;
}

static void empieza( Sim *m )
{
    m->vv.corriendo = TRUE;
    g_free( m->vv.firma );
    m->vv.firma = firma( m );
    if (m->avance) { gtk_widget_show( m->avance ); g_timeout_add( 120, pulso, m ); }
    sim_refresca( m );
}

gboolean vector_ordenes( Sim *m, int pmax )
{
    PagVector *V = &m->vv;
    int p;

    if (pmax < 1 || pmax > VV_PMAX || !puede( m )) return FALSE;
    for (p = 0; p <= VV_PMAX; p++) memset( &V->fila[p], 0, sizeof V->fila[p] );
    V->pmax = 0;
    V->pmax_pedido = pmax;
    V->cur = 1;
    V->reintento = FALSE;
    V->que = 1;
    if (!lanza( m )) { V->que = 0; sim_estado( m, "No pude lanzar drvarma." ); return FALSE; }
    empieza( m );
    return TRUE;
}

gboolean vector_buscar( Sim *m, int nmax, const char *criterio )
{
    PagVector *V = &m->vv;

    if (!puede( m )) return FALSE;
    if (nmax >= 1) gtk_spin_button_set_value( GTK_SPIN_BUTTON(V->s_nmax), nmax );
    if (criterio) gtk_combo_box_set_active( GTK_COMBO_BOX(V->cb_crit), !strcmp( criterio, "HQ" ) );
    V->que = 2;
    if (!lanza( m )) { V->que = 0; sim_estado( m, "No pude lanzar drvarma." ); return FALSE; }
    empieza( m );
    return TRUE;
}

gboolean vector_matrices( Sim *m, int K )
{
    PagVector *V = &m->vv;

    if (!puede( m )) return FALSE;
    V->que = 3;
    V->cur = K;
    if (!lanza( m )) { V->que = 0; sim_estado( m, "No pude lanzar drvarma." ); return FALSE; }
    empieza( m );
    return TRUE;
}

/* --- al modelo ----------------------------------------------------------- */

static void a_la_ruta( Sim *m, int ruta )
{
    int a, b;
    m->mod.clase = SIS_VARMA;
    m->mod.ruta = ruta;
    m->mod.fixarma = 0;
    m->mod.zero[0] = 0;
    m->mod.factortest = sis_hay_factor_fila( &m->sis );
    if (m->mod.arranque == SIS_ARRANQUE_ECHELON && ruta != SIS_RUTA_E)
        m->mod.arranque = SIS_ARRANQUE_MOTOR;
    for (a = 0; a < m->sis.n; a++)
        for (b = 0; b < m->sis.n; b++) m->mod.enlace[a][b] = a != b;
    m->mod.diagcov = 0;
}

gboolean vector_usar_var( Sim *m, int p )
{
    if (p < 1) { sim_estado( m, "Antes, la tabla de órdenes." ); return FALSE; }
    a_la_ruta( m, SIS_RUTA_V );
    m->mod.p = p;
    m->mod.q = 0;
    sim_refresca( m );
    if (m->libro) gtk_notebook_set_current_page( GTK_NOTEBOOK(m->libro), PG_MODELO );
    sim_estado( m, "Al modelo: VAR(%d) por la ruta V, Σ completa.", p );
    return TRUE;
}

gboolean vector_usar_indices( Sim *m, gboolean otro )
{
    const VarmaOut *b = m->vv.bus;
    int ind[SIS_MAX_SER], k, i;

    if (!b) { sim_estado( m, "Antes, la búsqueda de índices." ); return FALSE; }
    k = ov_lee_indices( otro ? b->otro : b->elegido, ind, SIS_MAX_SER );
    if (k != m->sis.n) {
        sim_estado( m, "Los índices de la búsqueda no son de estas series: búscalos otra vez." );
        return FALSE;
    }
    a_la_ruta( m, SIS_RUTA_E );
    for (i = 0; i < k; i++) m->mod.indices[i] = ind[i];
    sim_refresca( m );
    if (m->libro) gtk_notebook_set_current_page( GTK_NOTEBOOK(m->libro), PG_MODELO );
    sim_estado( m, "Al modelo: la forma echelon con índices %s.", otro ? b->otro : b->elegido );
    return TRUE;
}

/* --- lo que se enseña ---------------------------------------------------- */

static const char *como( const VvFila *f )
{
    if (f->optim == OV_OPT_PARED_MA) return "pared";
    if (f->optim == OV_OPT_PARADO) return "parado";
    return f->cero ? "cero" : "";
}

static gchar *tabla_ordenes( Sim *m )
{
    PagVector *V = &m->vv;
    GString *g = g_string_new( NULL );
    int p;

    g_string_append( g, "   p        logL    k         LR   gl  p-valor        AIC        BIC"
                        "   sin cruzados: LR   gl  p-valor\n" );
    if (V->npar_diag)
        g_string_append_printf( g, "  uni %10.2f %4d %25s %10.2f %10.2f   (la diagonal: la puerta)\n",
                                V->logl_diag, V->npar_diag, "", V->aic_diag, V->bic_diag );
    for (p = 1; p <= V->pmax; p++) {
        const VvFila *f = &V->fila[p];
        if (!f->ok) { g_string_append_printf( g, "  %2d   (no se pudo estimar)\n", p ); continue; }
        g_string_append_printf( g, "  %2d  %10.2f %4d", p, f->logl, f->npar );
        if (p > 1 && V->fila[p - 1].ok) {
            double lr = 2 * ( f->logl - V->fila[p - 1].logl );
            int df = f->npar - V->fila[p - 1].npar;
            g_string_append_printf( g, " %10.2f %4d %8.4f", lr, df, sis_chi2_p( lr > 0 ? lr : 0, df ) );
        } else
            g_string_append_printf( g, " %24s", "" );
        g_string_append_printf( g, " %10.2f %10.2f", -2 * f->logl + 2 * f->npar,
                                -2 * f->logl + f->npar * log( f->nobs > 0 ? f->nobs : 1 ) );
        if (f->tiene_sc)
            g_string_append_printf( g, " %18.2f %4d %8.4f", f->lr_sc, f->df_sc, f->p_sc );
        else
            g_string_append_printf( g, " %32s", "" );
        if (como( f )[0] || f->debajo)
            g_string_append_printf( g, "  %s%s%s", como( f ), como( f )[0] && f->debajo ? ", " : "",
                                    f->debajo ? "por debajo del anterior" : "" );
        g_string_append_c( g, '\n' );
    }
    return g_string_free( g, FALSE );
}

static gchar *lectura_ordenes( Sim *m )
{
    PagVector *V = &m->vv;
    GString *g = g_string_new( NULL ), *h = g_string_new( NULL );
    int p, cero = 0, debajo = 0;

    for (p = 2; p <= V->p_lr; p++)
        if (V->fila[p].ok && V->fila[p - 1].ok) {
            double lr = 2 * ( V->fila[p].logl - V->fila[p - 1].logl );
            int df = V->fila[p].npar - V->fila[p - 1].npar;
            if (sis_chi2_p( lr > 0 ? lr : 0, df ) >= 0.05)
                g_string_append_printf( h, "%s%d", h->len ? ", " : "", p );
        }
    for (p = 1; p <= V->pmax; p++) { cero += V->fila[p].cero; debajo += V->fila[p].debajo; }
    g_string_append_printf( g, "Por la LR, el último paso significativo lleva a VAR(%d)", V->p_lr );
    if (h->len) g_string_append_printf( g, " (no significativos por el camino: %s)", h->str );
    g_string_append_printf( g, ". El AIC es mínimo en VAR(%d), el BIC en VAR(%d).", V->p_aic, V->p_bic );
    if (V->npar_diag) {
        double mb = HUGE_VAL;
        for (p = 1; p <= V->pmax; p++)
            if (V->fila[p].ok) {
                double b = -2 * V->fila[p].logl + V->fila[p].npar * log( V->fila[p].nobs > 0 ? V->fila[p].nobs : 1 );
                if (b < mb) mb = b;
            }
        if (V->bic_diag <= mb)
            g_string_append( g, " Ojo: por el BIC, los univariantes en diagonal ganan a todos los VAR de la tabla." );
    }
    if (V->p_lr == V->pmax && V->pmax > 1)
        g_string_append_printf( g, " El último paso contrastado es significativo: puede hacer falta "
                                "VAR(%d).", V->pmax + 1 );
    if (cero)
        g_string_append( g, " Alguna fila salió por debajo de la anterior y se repitió desde cero "
                            "(«cero»): su logL es la mejor de las dos." );
    if (debajo)
        g_string_append( g, " Alguna sigue por debajo del VAR que anida: no es un óptimo, y su LR no vale." );
    g_string_free( h, TRUE );
    return g_string_free( g, FALSE );
}

static gchar *tabla_indices( Sim *m )
{
    const VarmaOut *b = m->vv.bus;
    GString *g = g_string_new( NULL );
    int i;

    g_string_append( g, "  índices      dim      log|S|          HQ          SC\n" );
    for (i = 0; i < b->ncand; i++) {
        const OvCand *c = &b->cand[i];
        g_string_append_printf( g, "  %-10s %5d %11.4f %11.4f %11.4f%s\n", c->indices, c->dim,
                                c->logdet, c->hq, c->sc,
                                !strcmp( c->indices, b->elegido ) ? "  <-" : "" );
    }
    return g_string_free( g, FALSE );
}

/* Una fila de simbolos de una matriz m x m: «. -». */
static void fila_simbolos( GString *g, const char *sim, int m, int i )
{
    int j;
    for (j = 0; j < m; j++) g_string_append_printf( g, "%s%c", j ? " " : "", sim[0] ? sim[i * m + j] : ' ' );
}

/* Como Tiao y Box: por cada k, los simbolos de R_k, S_k y Phi_k, y M(k). */
static gchar *tabla_matrices( Sim *m )
{
    const OvMatrices *x = &m->vv.mat->mat;
    GString *g = g_string_new( NULL );
    int k, i, n = x->m, w = 2 * n - 1, K = x->K < OV_MAX_MLAG ? x->K : OV_MAX_MLAG;

    g_string_append_printf( g, "   k   %-*s   %-*s   %-*s        M(k)   p-valor\n", w < 3 ? 3 : w, "R_k",
                            w < 3 ? 3 : w, "S_k", w < 5 ? 5 : w, "Phi_k" );
    for (k = 0; k < K; k++)
        for (i = 0; i < n; i++) {
            if (i == 0) g_string_append_printf( g, "  %2d   ", k + 1 ); else g_string_append( g, "       " );
            fila_simbolos( g, x->r[k], n, i );   g_string_append_printf( g, "%*s   ", ( w < 3 ? 3 : w ) - w, "" );
            fila_simbolos( g, x->s[k], n, i );   g_string_append_printf( g, "%*s   ", ( w < 3 ? 3 : w ) - w, "" );
            fila_simbolos( g, x->ph[k], n, i );  g_string_append_printf( g, "%*s", ( w < 5 ? 5 : w ) - w, "" );
            if (i == 0 && k < x->nM) g_string_append_printf( g, "  %10.2f  %8.4f", x->M[k], x->pM[k] );
            g_string_append_c( g, '\n' );
        }
    return g_string_free( g, FALSE );
}

static gchar *lectura_matrices( Sim *m )
{
    const OvMatrices *x = &m->vv.mat->mat;
    GString *g = g_string_new( NULL ), *h = g_string_new( NULL );
    int l;

    for (l = 1; l < x->p_ml; l++)
        if (x->pM[l - 1] >= 0.05) g_string_append_printf( h, "%s%d", h->len ? ", " : "", l );
    g_string_append_printf( g, "Por M(l) al 5 %%, el último l significativo es %d", x->p_ml );
    if (h->len) g_string_append_printf( g, " (no significativos por el camino: %s)", h->str );
    g_string_append_printf( g, ". M(l) contrasta Φ_l = 0 con %d g.l., por mínimos cuadrados sobre las "
                            "estacionarias de la puerta (%d observaciones comunes). Un corte de S_k tras p "
                            "sugiere un AR(p); uno de R_k tras q, un MA(q). Es una guía: el orden se "
                            "contrasta luego por MV exacta, en la tabla de arriba.", x->df, x->T );
    g_string_free( h, TRUE );
    return g_string_free( g, FALSE );
}

void vector_refresca( Sim *m )
{
    PagVector *V = &m->vv;
    gboolean libre, puerta = puerta_estado( m ) == 1 && m->sis.n >= 2;
    gchar *f, *t;

    if (!V->tabla) return;
    /* LA VISTA DE LA PAGINA 3 SIGUE A LA RUTA DEL MODELO cuando esta cambia:
       la CCF de la puerta para la U, el vector para la V y la forma echelon. */
    if (V->pila && m->mod.ruta != V->ruta_vista) {
        V->ruta_vista = m->mod.ruta;
        gtk_stack_set_visible_child_name( GTK_STACK(V->pila), m->mod.ruta == SIS_RUTA_U ? "u" : "v" );
    }
    /* LO CALCULADO ES DE ESTAS SERIES: si cambian, no vale. */
    f = firma( m );
    if (!V->corriendo && V->firma && strcmp( f, V->firma )) {
        V->pmax = 0;
        g_free( V->bus ); V->bus = NULL;
        g_free( V->mat ); V->mat = NULL;
        g_free( V->firma ); V->firma = NULL;
    }
    g_free( f );
    libre = !V->corriendo && !m->pe.corriendo && !m->pp.corriendo && !m->pd.corriendo;
    gtk_widget_set_sensitive( V->b_ordenes, libre && puerta );
    gtk_widget_set_sensitive( V->b_matrices, libre && puerta );
    if (V->mat) {
        t = tabla_matrices( m );
        gtk_label_set_text( GTK_LABEL(V->tabla_mat), t );
        g_free( t );
        t = lectura_matrices( m );
        sim_veredicto( V->ver_mat, SIM_VERDE, "%s", t );
        g_free( t );
    } else {
        gtk_label_set_text( GTK_LABEL(V->tabla_mat), "" );
        gtk_label_set_text( GTK_LABEL(V->ver_mat), "" );
    }
    gtk_widget_set_sensitive( V->b_buscar, libre && puerta );
    gtk_widget_set_sensitive( V->b_parar, V->corriendo );

    if (!puerta)
        sim_veredicto( V->ver_pide, SIM_AMBAR, "%s",
                       m->sis.n < 2 ? "Pide al menos dos series («1 · Series»)."
                                    : "Pide la puerta superada («2 · Puerta»): la ruta V parte de "
                                      "los mismos univariantes, y su puerta es la misma." );
    else
        sim_veredicto( V->ver_pide, SIM_VERDE, "Por la ruta V (Tiao y Box) lo propio de cada serie "
                       "es un AR(p) libre, y lo que se identifica es el orden del vector entero. "
                       "Los factores estacionales de cada univariante multiplican su fila." );

    if (V->pmax > 0) {
        t = tabla_ordenes( m );
        gtk_label_set_text( GTK_LABEL(V->tabla), t );
        g_free( t );
        t = lectura_ordenes( m );
        sim_veredicto( V->ver_ordenes, SIM_VERDE, "%s", t );
        g_free( t );
    } else {
        gtk_label_set_text( GTK_LABEL(V->tabla), "" );
        gtk_label_set_text( GTK_LABEL(V->ver_ordenes), "" );
    }
    gtk_widget_set_sensitive( V->b_usar_var, libre && V->pmax > 0 );
    gtk_widget_set_sensitive( V->s_usar_p, libre && V->pmax > 0 );

    if (V->bus) {
        t = tabla_indices( m );
        gtk_label_set_text( GTK_LABEL(V->tabla_ind), t );
        g_free( t );
        sim_veredicto( V->ver_indices, SIM_VERDE,
                       "Elegidos por %s: %s (por %s: %s). Etapa I, un VAR(%d) largo; etapa II, "
                       "%d observaciones para todos. Es una identificación por mínimos cuadrados: "
                       "el modelo se estima luego por MV exacta. El orden de las series es parte "
                       "de la forma echelon.", V->bus->criterio_busqueda, V->bus->elegido,
                       V->bus->otro_criterio, V->bus->otro, V->bus->busqueda_var, V->bus->busqueda_obs );
        t = g_strdup_printf( "Al modelo: forma echelon %s (%s)", V->bus->elegido, V->bus->criterio_busqueda );
        gtk_button_set_label( GTK_BUTTON(V->b_usar_ind), t );
        g_free( t );
        t = g_strdup_printf( "Al modelo: %s (%s)", V->bus->otro, V->bus->otro_criterio );
        gtk_button_set_label( GTK_BUTTON(V->b_usar_otro), t );
        g_free( t );
        gtk_widget_set_visible( V->b_usar_otro, strcmp( V->bus->otro, V->bus->elegido ) != 0 );
    } else {
        gtk_label_set_text( GTK_LABEL(V->tabla_ind), "" );
        gtk_label_set_text( GTK_LABEL(V->ver_indices), "" );
        gtk_button_set_label( GTK_BUTTON(V->b_usar_ind), "Al modelo: forma echelon" );
        gtk_widget_hide( V->b_usar_otro );
    }
    gtk_widget_set_sensitive( V->b_usar_ind, libre && V->bus );
    gtk_widget_set_sensitive( V->b_usar_otro, libre && V->bus );
}

/* --- la caja ------------------------------------------------------------- */

static void on_ordenes( GtkButton *b, Sim *m )
{
    (void) b;
    vector_ordenes( m, gtk_spin_button_get_value_as_int( GTK_SPIN_BUTTON(m->vv.s_pmax) ) );
}

static void on_buscar( GtkButton *b, Sim *m ) { (void) b; vector_buscar( m, -1, NULL ); }
static void on_matrices( GtkButton *b, Sim *m )
{
    (void) b;
    vector_matrices( m, gtk_spin_button_get_value_as_int( GTK_SPIN_BUTTON(m->vv.s_kmat) ) );
}

/* 0 retardos es «los del motor», max(6, la frecuencia): se ve «auto». */
static gboolean on_kmat_texto( GtkSpinButton *s, gpointer d )
{
    (void) d;
    if ( gtk_spin_button_get_value_as_int( s ) != 0 ) return FALSE;
    gtk_entry_set_text( GTK_ENTRY(s), "auto" );
    return TRUE;
}

static void on_usar_var( GtkButton *b, Sim *m )
{
    (void) b;
    vector_usar_var( m, gtk_spin_button_get_value_as_int( GTK_SPIN_BUTTON(m->vv.s_usar_p) ) );
}

static void on_usar_ind( GtkButton *b, Sim *m ) { vector_usar_indices( m, GTK_WIDGET(b) == m->vv.b_usar_otro ); }

static void on_parar( GtkButton *b, Sim *m )
{
    (void) b;
    if (m->vv.trabajo) {
        m->vv.pmax_pedido = -1;           /* que no siga con la fila siguiente */
        engine_stop( m->vv.trabajo );
    }
}

static GtkWidget *veredicto( void )
{
    GtkWidget *l = gtk_label_new( "" );
    gtk_label_set_xalign( GTK_LABEL(l), 0 );
    gtk_label_set_line_wrap( GTK_LABEL(l), TRUE );
    return l;
}

static GtkWidget *titulo( const char *markup )
{
    GtkWidget *t = gtk_label_new( NULL );
    gtk_label_set_markup( GTK_LABEL(t), markup );
    gtk_widget_set_halign( t, GTK_ALIGN_START );
    return t;
}

GtkWidget *vector_caja_new( Sim *m )
{
    PagVector *V = &m->vv;
    GtkWidget *caja = gtk_box_new( GTK_ORIENTATION_VERTICAL, 8 );
    GtkWidget *fila, *l;

    gtk_container_set_border_width( GTK_CONTAINER(caja), 12 );
    V->ver_pide = veredicto();
    gtk_box_pack_start( GTK_BOX(caja), V->ver_pide, FALSE, FALSE, 0 );

    /* 0. la identificacion por matrices (Tiao y Box) */
    gtk_box_pack_start( GTK_BOX(caja), titulo( "<b>Las matrices de Tiao y Box, por mínimos cuadrados</b>" ),
                        FALSE, FALSE, 4 );
    V->b_matrices = gtk_button_new_with_label( "Calcular las matrices" );
    gtk_widget_set_tooltip_text( V->b_matrices, "R_k, S_k y la autorregresión por pasos con M(l), sobre "
                                 "las estacionarias de la puerta (drvarma -matrices)" );
    g_signal_connect( V->b_matrices, "clicked", G_CALLBACK(on_matrices), m );
    {
        GtkWidget *fk = gtk_box_new( GTK_ORIENTATION_HORIZONTAL, 6 );
        gtk_box_pack_start( GTK_BOX(fk), V->b_matrices, FALSE, FALSE, 0 );
        gtk_box_pack_start( GTK_BOX(fk), gtk_label_new( "hasta k =" ), FALSE, FALSE, 0 );
        V->s_kmat = gtk_spin_button_new_with_range( 0, 24, 1 );
        gtk_spin_button_set_value( GTK_SPIN_BUTTON(V->s_kmat), 0 );
        gtk_entry_set_width_chars( GTK_ENTRY(V->s_kmat), 4 );
        gtk_widget_set_tooltip_text( V->s_kmat, "Los retardos de las matrices. «auto»: los del motor, "
                                     "max(6, la frecuencia), dentro de lo que da la muestra." );
        g_signal_connect( V->s_kmat, "output", G_CALLBACK(on_kmat_texto), NULL );
        gtk_box_pack_start( GTK_BOX(fk), V->s_kmat, FALSE, FALSE, 0 );
        gtk_box_pack_start( GTK_BOX(caja), fk, FALSE, FALSE, 0 );
    }
    V->tabla_mat = sim_mono( "" );
    gtk_box_pack_start( GTK_BOX(caja), V->tabla_mat, FALSE, FALSE, 0 );
    V->ver_mat = veredicto();
    gtk_box_pack_start( GTK_BOX(caja), V->ver_mat, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(caja), gtk_separator_new( GTK_ORIENTATION_HORIZONTAL ), FALSE, FALSE, 6 );

    /* 1. la tabla de ordenes */
    gtk_box_pack_start( GTK_BOX(caja), titulo( "<b>El orden del VAR, por máxima verosimilitud exacta</b>" ),
                        FALSE, FALSE, 4 );
    fila = gtk_box_new( GTK_ORIENTATION_HORIZONTAL, 8 );
    gtk_box_pack_start( GTK_BOX(fila), gtk_label_new( "Hasta VAR(" ), FALSE, FALSE, 0 );
    V->s_pmax = gtk_spin_button_new_with_range( 1, VV_PMAX, 1 );
    gtk_spin_button_set_value( GTK_SPIN_BUTTON(V->s_pmax), 3 );
    gtk_box_pack_start( GTK_BOX(fila), V->s_pmax, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(fila), gtk_label_new( ")" ), FALSE, FALSE, 0 );
    V->b_ordenes = gtk_button_new_with_label( "Tabla de órdenes" );
    gtk_widget_set_tooltip_text( V->b_ordenes, "VAR(1), VAR(2), … por la ruta V, cada uno por MV "
                                 "exacta, y la LR de cada paso contra el anterior" );
    g_signal_connect( V->b_ordenes, "clicked", G_CALLBACK(on_ordenes), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_ordenes, FALSE, FALSE, 0 );
    V->b_parar = gtk_button_new_with_label( "Parar" );
    g_signal_connect( V->b_parar, "clicked", G_CALLBACK(on_parar), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_parar, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(caja), fila, FALSE, FALSE, 0 );
    V->tabla = sim_mono( "" );
    gtk_box_pack_start( GTK_BOX(caja), V->tabla, FALSE, FALSE, 0 );
    V->ver_ordenes = veredicto();
    gtk_box_pack_start( GTK_BOX(caja), V->ver_ordenes, FALSE, FALSE, 0 );
    l = veredicto();
    gtk_label_set_text( GTK_LABEL(l), "La tabla empieza en VAR(1): el VAR(0) de la ruta V no es la "
                        "diagonal univariante, y la LR entre los dos compararía dos clases de parte "
                        "propia. La diagonal (la puerta) va aparte, con su AIC y su BIC. La última "
                        "columna es la LR de cada VAR contra el mismo modelo sin términos cruzados." );
    gtk_box_pack_start( GTK_BOX(caja), l, FALSE, FALSE, 0 );
    fila = gtk_box_new( GTK_ORIENTATION_HORIZONTAL, 8 );
    gtk_box_pack_start( GTK_BOX(fila), gtk_label_new( "p =" ), FALSE, FALSE, 0 );
    V->s_usar_p = gtk_spin_button_new_with_range( 1, VV_PMAX, 1 );
    gtk_box_pack_start( GTK_BOX(fila), V->s_usar_p, FALSE, FALSE, 0 );
    V->b_usar_var = gtk_button_new_with_label( "Al modelo: VAR(p) por la ruta V" );
    gtk_widget_set_tooltip_text( V->b_usar_var, "La ruta V, ese p, q = 0, todos los pares y Σ "
                                 "completa, a «4 · Modelo»" );
    g_signal_connect( V->b_usar_var, "clicked", G_CALLBACK(on_usar_var), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_usar_var, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(caja), fila, FALSE, FALSE, 0 );

    /* 2. la busqueda de indices */
    gtk_box_pack_start( GTK_BOX(caja), gtk_separator_new( GTK_ORIENTATION_HORIZONTAL ), FALSE, FALSE, 6 );
    gtk_box_pack_start( GTK_BOX(caja), titulo( "<b>Con MA: los índices de Kronecker de la forma echelon</b>" ),
                        FALSE, FALSE, 4 );
    fila = gtk_box_new( GTK_ORIENTATION_HORIZONTAL, 8 );
    gtk_box_pack_start( GTK_BOX(fila), gtk_label_new( "Índices hasta" ), FALSE, FALSE, 0 );
    V->s_nmax = gtk_spin_button_new_with_range( 1, 6, 1 );
    gtk_spin_button_set_value( GTK_SPIN_BUTTON(V->s_nmax), 3 );
    gtk_box_pack_start( GTK_BOX(fila), V->s_nmax, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(fila), gtk_label_new( "por" ), FALSE, FALSE, 0 );
    V->cb_crit = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text( GTK_COMBO_BOX_TEXT(V->cb_crit), "SC (Schwarz)" );
    gtk_combo_box_text_append_text( GTK_COMBO_BOX_TEXT(V->cb_crit), "HQ (Hannan y Quinn)" );
    gtk_combo_box_set_active( GTK_COMBO_BOX(V->cb_crit), 0 );
    gtk_widget_set_tooltip_text( V->cb_crit, "SC por omisión; HQ tiende a sobreajustar" );
    gtk_box_pack_start( GTK_BOX(fila), V->cb_crit, FALSE, FALSE, 0 );
    V->b_buscar = gtk_button_new_with_label( "Buscar índices" );
    gtk_widget_set_tooltip_text( V->b_buscar, "Lütkepohl y Poskitt: un VAR largo y mínimos "
                                 "cuadrados por candidato (drvarma -echelon search)" );
    g_signal_connect( V->b_buscar, "clicked", G_CALLBACK(on_buscar), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_buscar, FALSE, FALSE, 0 );
    gtk_box_pack_start( GTK_BOX(caja), fila, FALSE, FALSE, 0 );
    V->tabla_ind = sim_mono( "" );
    gtk_box_pack_start( GTK_BOX(caja), V->tabla_ind, FALSE, FALSE, 0 );
    V->ver_indices = veredicto();
    gtk_box_pack_start( GTK_BOX(caja), V->ver_indices, FALSE, FALSE, 0 );
    fila = gtk_box_new( GTK_ORIENTATION_HORIZONTAL, 8 );
    V->b_usar_ind = gtk_button_new_with_label( "Al modelo: forma echelon" );
    g_signal_connect( V->b_usar_ind, "clicked", G_CALLBACK(on_usar_ind), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_usar_ind, FALSE, FALSE, 0 );
    V->b_usar_otro = gtk_button_new_with_label( "" );
    g_signal_connect( V->b_usar_otro, "clicked", G_CALLBACK(on_usar_ind), m );
    gtk_box_pack_start( GTK_BOX(fila), V->b_usar_otro, FALSE, FALSE, 0 );
    gtk_widget_set_no_show_all( V->b_usar_otro, TRUE );
    gtk_box_pack_start( GTK_BOX(caja), fila, FALSE, FALSE, 0 );
    return caja;
}
