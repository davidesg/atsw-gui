/*
 * sim.h -- el contexto de sim_gui, el GUI de los sistemas simultaneos.
 *
 * docs/DISENO-sim.md. Un solo GUI para VARMA (drvarma) y VEC (drvec), como
 * sima: VARMA o VEC se decide dentro del analisis, no al entrar. En la
 * primera version, solo VARMA.
 *
 * Siete paginas, como drtran_gui, y en el mismo orden donde son hermanas:
 *
 *   1 Series  2 Puerta  3 Identificacion  4 Modelo  5 Estimacion
 *   6 Diagnosis  7 Prevision
 *
 * La nueva es la 2, la PUERTA: el sistema diagonal tiene que reproducir los
 * univariantes, o nada de lo que se construya encima se puede creer.
 *
 * Parte de ficheros de fue YA HECHOS, no de datos crudos: el modelo de cada
 * serie se hace en US (fue); aqui se cruzan. sim_gui no transforma datos.
 */

#ifndef SIM_GUI_H
#define SIM_GUI_H

#include <gtk/gtk.h>

#include "sistema.h"
#include "outvarma.h"
#include "outvec.h"
#include "proyecto.h"
#include "engine.h"

/* El directorio de trabajo sin proyecto, bajo la cache del usuario. */
#define SIM_CACHE "sim_gui"

#define SIM_VERDE  "#1a7f37"
#define SIM_AMBAR  "#9a6700"
#define SIM_ROJO   "#b3261e"

/* PG_RANGO esta siempre en el cuaderno, pero solo se ve cuando la pregunta
 * existe (series I(1)): asi los indices de las demas no cambian.        */
enum { PG_SERIES, PG_PUERTA, PG_RANGO, PG_IDENT, PG_MODELO, PG_ESTIMA, PG_DIAG, PG_PREV, PG_N };

/* La pagina 1: las series, en el orden del sistema. */
typedef struct {
    GtkWidget *lista;
    GtkWidget *ver_ventana;   /* veredicto: la ventana comun               */
    GtkWidget *ver_orden;     /* veredicto: el orden es el de Cholesky     */
    GtkWidget *b_abrir, *b_quitar, *b_subir, *b_bajar;
} PagSeries;

/* La pagina 2: la puerta diagonal. */
typedef struct {
    GtkWidget *b_pasar;       /* Pasar la puerta                           */
    GtkWidget *orden;         /* la orden, copiable                        */
    GtkWidget *lista;         /* la tabla de la puerta                     */
    GtkWidget *ver_puerta;    /* veredicto: pasa, falla, no se ha pasado   */
    GtkWidget *ver_notas;     /* lo que se movio y por que                 */
    GtkWidget *ver_rango;     /* la pregunta de la cointegracion (N1c)     */

    EngineJob *trabajo;
    gboolean   corriendo;
    gboolean   hecha;         /* hay un .out de la puerta para ESTE sistema */
    int        rc;            /* como salio drvarma                        */
    gchar     *out;           /* el .out de la puerta                      */
    gchar     *firma;         /* las rutas del sistema cuando se paso      */
    VarmaOut  *v;             /* lo leido (lib/outvarma), en el monton     */
    int        version;       /* sube con cada puerta leida                */
} PagPuerta;

/* La pagina R · Rango: el rango de cointegracion, con drvec (S10b). */
typedef struct {
    GtkWidget *pagina;        /* la pagina entera: se esconde sin series I(1) */
    GtkWidget *s_p, *s_q, *s_B, *c_caso;
    GtkWidget *b_contrastar, *b_parar, *b_al_modelo;
    GtkWidget *orden;         /* la orden, copiable                        */
    GtkWidget *barra;         /* el avance del bootstrap                   */
    GtkWidget *l_pruebas;     /* r -> r+1: la LR y sus valores criticos    */
    GtkWidget *l_rangos;      /* por r: npar, logL, AIC, BIC               */
    GtkWidget *ver_propuesta; /* el rango que propone (la regla de sima)   */
    GtkWidget *ver_puerta;    /* la puerta de drvec                        */
    GtkWidget *ver_notas;     /* sin bootstrap, pocas replicas, no convergio */

    SisRango   cfg;
    EngineJob *trabajo;
    gboolean   corriendo, parando;
    guint      tic;           /* el temporizador del avance                */
    gboolean   hecha;
    int        rc;
    gchar     *out;           /* <sistema>_rango, sin .out                 */
    gchar     *firma;         /* las rutas y la configuracion de la prueba */
    VecOut    *v;
    int        version;
} PagRango;

/* La pagina 3: la identificacion (N2, sima identify_cross). */
typedef struct {
    GtkWidget *rejilla;       /* m x m miniaturas de la CCF de los residuos */
    GtkWidget *enlaces;       /* la caja de las casillas propuestas        */
    GtkWidget *ver_pide;      /* lo que falta (la puerta)                  */
    GtkWidget *ver_lectura;   /* retroalimentacion, una direccion, nada    */
    GtkWidget *ver_sigma;     /* la contemporanea: Sigma completa o no     */
    GtkWidget *b_al_modelo;   /* «Al modelo»                               */
    int        k_max;         /* los retardos que se leen como «cortos»    */
    unsigned char marca[SIS_MAX_SER][SIS_MAX_SER];   /* lo propuesto      */
    int        p_prop;        /* el retardo mas largo propuesto            */
    gboolean   sigma_prop;    /* la contemporanea sale de la banda         */
    gboolean   vale;          /* hay CCF que leer                          */
    int        version;       /* la de la puerta que se leyo; -1 ninguna   */
} PagIdent;

/* La pagina 3 por el VECTOR (la ruta V, Tiao y Box; docs/ESTUDIO-ruta-v.md
 * §4.4): la tabla de ordenes del VAR por MV exacta y la busqueda de los
 * indices de la forma echelon. vector.c                                 */
#define VV_PMAX 12
typedef struct {
    int      p, npar, nobs, it, optim;
    double   logl;
    gboolean ok;              /* el .out se leyo y trae la logL            */
    gboolean cero;            /* se reintento desde cero, y gano           */
    gboolean debajo;          /* aun asi, por debajo del VAR(p-1)          */
    gboolean tiene_sc;        /* la LR contra el mismo sin cruzados        */
    double   lr_sc, p_sc;
    int      df_sc;
} VvFila;

typedef struct {
    GtkWidget *pila;          /* la pagina 3: la CCF (U) o el vector (V)   */
    GtkWidget *ver_pide;
    GtkWidget *s_pmax, *b_ordenes, *tabla, *ver_ordenes, *s_usar_p, *b_usar_var;
    GtkWidget *s_nmax, *cb_crit, *b_buscar, *tabla_ind, *ver_indices;
    GtkWidget *b_usar_ind, *b_usar_otro;
    GtkWidget *b_matrices, *s_kmat, *tabla_mat, *ver_mat;   /* -matrices [K]: M(l), R_k, S_k */
    GtkWidget *b_parar;
    VvFila     fila[VV_PMAX + 1];   /* fila[p], p = 1..pmax                */
    int        pmax;          /* las filas que hay (0: ninguna)            */
    int        p_lr, p_aic, p_bic;
    double     logl_diag, aic_diag, bic_diag;   /* la puerta, aparte        */
    int        npar_diag;
    VarmaOut  *bus;           /* la busqueda de indices (en el monton)     */
    VarmaOut  *mat;           /* la identificacion por matrices            */
    /* lo que corre: 1 la tabla, 2 la busqueda, 3 las matrices             */
    int        que, cur, pmax_pedido;
    gboolean   reintento;
    gboolean   corriendo;
    EngineJob *trabajo;
    gchar     *firma;         /* las series de lo calculado                */
    int        ruta_vista;    /* la ruta del modelo cuando se eligio la vista */
} PagVector;

/* La pagina 4: el modelo (N3). Lo que se mandara a drvarma en S4.      */
typedef struct {
    GtkWidget *s_p, *s_q;
    GtkWidget *c_diag;        /* Sigma diagonal                            */
    GtkWidget *enlaces;       /* la caja con una casilla por par ordenado  */
    GtkWidget *c_redet, *c_fixarma, *c_m2, *cb_hessian, *cb_lik;
    GtkWidget *orden;         /* la orden, copiable                        */
    GtkWidget *ver_cuenta;    /* cuantos parametros cruzados               */
    GtkWidget *ver_ceros, *b_sin_ceros;   /* -zero: lo que dejo Simplificar */
    GtkWidget *ver_forma;     /* retroalimentacion o red                   */
    /* LA CLASE (S10c): VARMA en diferencias o VEC                         */
    GtkWidget *rb_varma, *rb_vec;
    GtkWidget *caja_varma;    /* los enlaces y las opciones de drvarma     */
    GtkWidget *caja_vec;      /* r, el caso y la normalizacion             */
    GtkWidget *s_r, *cb_caso, *y1;   /* y1: una casilla por serie          */
    GtkWidget *ver_vec;       /* lo que dice la normalizacion, o que falta */
    /* LA RUTA (docs/ESTUDIO-ruta-v.md §4.1): U, V o la forma echelon     */
    GtkWidget *rb_ru, *rb_rv, *rb_re;
    GtkWidget *indices;       /* la caja de los indices: uno por serie      */
    GtkWidget *caja_enlaces;  /* los enlaces y sus botones (no en echelon) */
    GtkWidget *cb_arranque, *c_factor;
    GtkWidget *ver_ruta;      /* lo que cambia con la ruta                 */
    gchar     *series_y1;     /* las series cuando se fijo Y1: si cambian, Y1 vuelve a la de por omision */
    gboolean   leyendo;       /* rellenando los controles: no leerlos      */
} PagModelo;

/* La pagina 5: la estimacion (N3). La unica, con la 2, que LANZA el motor. */
typedef struct {
    GtkWidget *b_estimar, *b_parar;
    GtkWidget *orden;         /* la orden de esta corrida, copiable        */
    GtkWidget *consola;       /* lo que dice drvarma, en vivo              */
    GtkWidget *ver_fin;       /* como acabo                                */
    GtkWidget *ver_donde;     /* a donde va la corrida                     */

    EngineJob *trabajo;
    gboolean   corriendo;
    int        rc;
    gchar     *out;           /* el .out de la corrida (con su extension)  */
    char       corrida[PR_ID];   /* su id en el sistema, con proyecto      */
    char       previa[PR_ID];    /* la anterior: el padre de la siguiente  */
    VarmaOut  *v;             /* lo leido; NULL si no hay corrida          */
    /* UN VEC (S10c): lo leido con lib/outvec y su diagnosis de residuos
     * (lib/outdiag lee la de drvec, que es la de lib/diagmv). Con un VEC,
     * v es NULL; con un VARMA, vec es NULL.                             */
    VecOut    *vec;
    Diagnosis *vdiag;
    char       vec_norm[256]; /* la normalizacion del VEC leido: «LRM»     */
    int        version;       /* sube con cada estimacion leida            */
} PagEstima;

/* La pagina 6: la diagnosis (N4). Lee, no calcula: lib/outvarma y
 * lib/outdiag sobre el .out de la corrida.                              */
typedef struct {
    GtkWidget *ver_pide;
    GtkWidget *libreta;
    GtkWidget *ver_lr, *ver_hosking, *ver_jb, *ver_raices, *ver_optim;
    GtkWidget *ver_ruta, *ver_factor;   /* las notas de la ruta V; el factor de fila */
    GtkWidget *l_par, *l_res;
    GtkWidget *t_sigma;
    GtkWidget *t_out;
    int        version;

    /* S7: simplificar (Tiao y Box por coeficiente, -zero) y «¿es una red?» */
    GtkWidget *b_simpl, *b_red, *b_pasar_mt;
    GtkWidget *ver_simpl, *ver_red, *t_red;
    gboolean   hay_ant;       /* hay un modelo del que este es la simplificacion */
    double     ll_ant;
    int        k_ant;
    char       co_ant[PR_ID];
    int        ver_simpl_de;  /* la estimacion a la que se refiere ver_simpl */

    EngineJob *trabajo;       /* la corrida de la estructura en marcha    */
    gboolean   corriendo;
    SisModelo *jobs;          /* los modelos restringidos                 */
    char     (*etiq)[160];    /* lo que contrasta cada uno                */
    int       *orden;         /* 1 si es un orden triangular, 0 un par    */
    int      (*perm)[SIS_MAX_SER];
    double    *ll;
    int       *kk;
    int        njobs, cur;
    gchar     *base;          /* <modelo>_est                              */
    int        orden_ok;      /* el orden triangular que se sostiene, o -1 */
    int        tri;           /* el modelo YA es triangular: perm_tri      */
    int        perm_tri[SIS_MAX_SER];
    int        version_red;   /* la estimacion a la que se refiere         */

    /* S10c: las restricciones del VEC (restricciones.c). La debil
     * exogeneidad de cada serie: drvec -weakex i, con la normalizacion del
     * VEC estimado (cada corrida ajusta el libre y el restringido).      */
    GtkWidget *b_weakex, *ver_wx, *t_wx;
    EngineJob *wx_trabajo;
    gboolean   wx_corriendo;
    int        wx_n, wx_cur, wx_version;
    char       wx_serie[SIS_MAX_SER][64];
    double     wx_lr[SIS_MAX_SER], wx_p[SIS_MAX_SER];
    int        wx_gl[SIS_MAX_SER], wx_ok[SIS_MAX_SER];
    gchar     *wx_base;
} PagDiag;

/* La pagina 7: la prevision y la evaluacion (N5, N6). drvarma preve en la
 * pasada en que estima, asi que prever es volver a correr EL MISMO modelo
 * con -forecast H: va a <modelo>_prev.* y no toca la estimacion. Evaluar
 * son otras dos corridas con -estwin N --con -estwin, drvarma preve desde
 * el final de la ventana, no de la muestra--: el sistema a <modelo>_eval.*
 * y la vara de medir, el sistema diagonal (los univariantes) con la misma
 * ventana, a <modelo>_diag.*                                            */
typedef struct {
    GtkWidget *s_hor, *c_eval, *s_win, *b_calc;
    GtkWidget *ver_pide, *ver_eval;
    GtkWidget *libreta;
    GtkWidget *t_prev, *l_eval, *t_irf, *t_fevd;
    GtkWidget *c_choque, *c_resp, *b_irf;   /* la IRF dibujada (fase P6)   */
    /* las bandas de la IRF por bootstrap (drvarma -irfboot N): otra corrida
     * del mismo modelo, en segundo plano, a <modelo>_irfboot.*; valen para
     * la estimacion bt_version. Sin ellas, las del metodo delta.         */
    GtkWidget *s_boot, *b_boot, *ver_boot;
    EngineJob *bt_trabajo;
    gboolean   bt_corriendo;
    int        bt_version;
    gchar     *bt_base;
    OvIrfBoot *bt;
    GtkWidget *graficos;      /* un boton por serie: su grafico           */

    EngineJob *trabajo;
    gboolean   corriendo;
    int        paso;          /* 1 prever, 2 evaluar el sistema, 3 el diagonal */
    gchar     *base;          /* <modelo>_prev, sin extension             */
    VarmaOut  *v;             /* la corrida de prevision                  */
    VarmaOut  *ve;            /* la evaluacion del sistema (-estwin)      */
    VarmaOut  *vd;            /* la del diagonal, con la misma ventana    */
    /* las previsiones de cada origen, para Diebold-Mariano: las del sistema
     * (-estwin, su .recursive) y las del diagonal (rdiag, mas abajo)     */
    OvRecursive rsis;
    int        version;       /* la estimacion de la que se previo        */
    /* CON UN VEC (S10c): la prevision de drvec (-f), su evaluacion
     * (-estwin, el .recursive) y la del diagonal de drvarma, alineadas por
     * el origen contado desde el final (la regla de sima, evaluate_vec). */
    gboolean   es_vec;
    OvecPrev  *fvec;          /* OVEC_MAX_SER, en el monton                */
    int        nfvec;
    OvecRec    rvec;
    int        vec_nobs_raw;
    OvRecursive rdiag;
} PagPrev;

typedef struct {
    GtkWidget *ventana;
    GtkWidget *libro;         /* el cuaderno de las paginas                */
    GtkWidget *estado;        /* la barra de abajo                         */
    GtkWidget *l_modelo;      /* a la derecha: el sistema que hay delante  */
    GtkWidget *avance;        /* mientras corre el motor                   */
    GtkToolItem *tb_estimar, *tb_ver, *tb_diag, *tb_prev;

    Sistema    sis;           /* las series, en orden                      */
    PagSeries  ps;
    PagPuerta  pp;
    PagRango   pr;
    PagIdent   pi;
    PagVector  vv;
    PagModelo  pm;
    SisModelo  mod;           /* el modelo que se va a estimar             */
    PagEstima  pe;
    PagDiag    pd;
    PagPrev    pv;
    gboolean   recolocando;   /* repintando la lista                       */

    /* EL PROYECTO, si se abrio con --proyecto; y el SISTEMA (un caso con
     * motor drvarma), si con --caso. Sin el, el programa trabaja en la
     * cache del usuario con nombres fijos.                              */
    Proyecto  *proy;
    char       caso[PR_ID];
    char       modelo_ini[PR_ID];
    gboolean   desfasado;     /* algun .pre ya no es el del alta           */
} Sim;

/* proyecto.c */
gboolean sim_proyecto_abre( Sim *m, const char *path, char *why, size_t n );
/* Carga el sistema de --caso: sus entradas EN SU ORDEN, comprobando el
 * sha256 de cada .pre. FALSE con el motivo; si un .pre cambio, carga igual
 * y lo dice en why (desfasado queda puesto).                            */
gboolean sim_caso_carga( Sim *m, char *why, size_t n );
/* Con el caso desfasado, antes de producir nada: el caso con estas entradas
 * y los .pre de hoy (uno que ya las tenga, o derivado), y se sigue en el. */
gboolean sim_caso_al_dia( Sim *m, char *why, size_t n );
/* El sha256 de un fichero (g_free), o NULL. */
gchar   *sim_sha( const char *path );
/* La ruta de un artefacto: sin caso, en la cache con nombre fijo
 * («puerta» -> <cache>/sim_gui/puerta); con caso, en el del sistema:
 * <raiz>/_casos/<caso>/work/<caso>_puerta. Crea el directorio. g_free. */
gchar   *sim_artefacto( Sim *m, const char *nombre );

/* ventana.c */
GtkWidget *sim_ventana_new( GtkApplication *app, Sim *m );
void       sim_refresca( Sim *m );
void       sim_estado( Sim *m, const char *fmt, ... ) G_GNUC_PRINTF(2, 3);
void       sim_veredicto( GtkWidget *w, const char *color, const char *fmt, ... )
           G_GNUC_PRINTF(3, 4);
GtkWidget *sim_mono( const char *txt );
/* Un criterio de parada de drvarma (qnewtopt.c), en castellano. */
const char *sim_criterio( const char *c );
/* drvarma o drvec, buscado al lado de sim_gui (el arbol, el paquete) antes
 * que en el PATH. SIM_DRVARMA y SIM_DRVEC en el entorno lo sustituyen (la
 * prueba). g_free.                                                      */
gchar     *sim_hermano( const char *programa );

/* series.c */
GtkWidget *series_pagina_new( Sim *m );
void       series_refresca( Sim *m );
/* Anade un fichero sin dialogo (el cuerpo de Abrir). TRUE si entro.     */
gboolean   series_anade( Sim *m, const char *ruta );

/* puerta.c */
GtkWidget *puerta_pagina_new( Sim *m );
void       puerta_refresca( Sim *m );
/* Lanza drvarma con p = q = 0 y Sigma diagonal. TRUE si arranco.        */
gboolean   puerta_pasar( Sim *m );
/* Lo que la puerta dice de ESTE sistema: 1 pasa, 0 no se ha pasado (o el
 * sistema cambio despues), -1 falla.                                    */
int        puerta_estado( Sim *m );

/* rango.c: la pagina R · Rango (S10b). */
GtkWidget *rango_pagina_new( Sim *m );
void       rango_refresca( Sim *m );
/* Si el sistema admite la prueba del rango (series I(1)); si no, por que. */
gboolean   rango_aplica( Sim *m, char *why, size_t n );
/* Lanza drvec -lrtest con lo de la pagina. TRUE si arranco.            */
gboolean   rango_contrastar( Sim *m );
/* 1 hay una prueba leida para ESTE sistema y configuracion; 0 no (o cambio). */
int        rango_estado( Sim *m );
/* Una prueba ya hecha, leida de su .out (la carga de un sistema).       */
gboolean   rango_desde( Sim *m, const char *out );
/* «Al modelo»: el rango propuesto, p, q y el caso a «4 · Modelo». Con r >= 1
 * un VEC (normalizado sobre las r ultimas); con r = 0, el VARMA en
 * diferencias. TRUE si habia una prueba que llevar.                    */
gboolean   rango_al_modelo( Sim *m );

/* identifica.c */
GtkWidget *identifica_pagina_new( Sim *m );
void       identifica_refresca( Sim *m );
/* Pasa lo marcado al modelo (pagina 4): los enlaces, p y Sigma. */
void       identifica_al_modelo( Sim *m );

/* vector.c: la pagina 3 por el vector (la ruta V y la forma echelon) */
GtkWidget *vector_caja_new( Sim *m );
void       vector_refresca( Sim *m );
/* La tabla de ordenes: VAR(1..pmax) por la V, uno tras otro. TRUE si se
 * lanzo; acaba con m->vv.corriendo a FALSE.                            */
gboolean   vector_ordenes( Sim *m, int pmax );
/* La busqueda de indices (-echelon search), criterio «SC» o «HQ».      */
gboolean   vector_buscar( Sim *m, int nmax, const char *criterio );
/* La identificacion por matrices (drvarma -matrices): M(l) de Tiao y Box
 * y los simbolos de R_k, S_k y Phi_l. K <= 0, el del motor.            */
gboolean   vector_matrices( Sim *m, int K );
/* Al modelo: el VAR(p) por la V, o los indices elegidos (otro: los del
 * otro criterio) por la forma echelon. TRUE si habia que llevar.       */
gboolean   vector_usar_var( Sim *m, int p );
gboolean   vector_usar_indices( Sim *m, gboolean otro );
/* Al abrir el sistema: lo que ya estaba calculado en su carpeta.       */
void       vector_desde( Sim *m );
void       vector_libera( Sim *m );
/* La ventana se cierra: para lo que corra y suelta los controles.     */
void       vector_olvida( Sim *m );

/* modelo.c */
GtkWidget *modelo_pagina_new( Sim *m );
void       modelo_refresca( Sim *m );
/* La orden del modelo, legible (los ficheros por su nombre). g_free. Con
 * la clase VEC es la de drvec.                                          */
gchar     *modelo_orden_texto( Sim *m );

/* estima.c */
GtkWidget *estima_pagina_new( Sim *m );
void       estima_refresca( Sim *m );
/* Lanza drvarma con el modelo de la pagina 4. Pide la puerta superada.
 * TRUE si arranco.                                                      */
gboolean   estima_lanzar( Sim *m );
/* Un sistema ya estimado, sin estimar: su .out en las paginas 5 y 6, y su
 * modelo (p, q, Sigma, enlaces) en la 4. La usa la carga de un sistema.  */
gboolean   estima_desde( Sim *m, const char *out );

/* diagnosis.c */
GtkWidget *diagnosis_pagina_new( Sim *m );
void       diagnosis_refresca( Sim *m );

/* prevision.c */
GtkWidget *prevision_pagina_new( Sim *m );
void       prevision_refresca( Sim *m );
/* Prever (y evaluar, si esta marcado) el sistema estimado. TRUE si arranco. */
gboolean   prevision_calcular( Sim *m );
/* El grafico de la prevision de la serie i, escrito y en la ventana de
 * graficos. TRUE si se pudo.                                             */
gboolean   prevision_grafico( Sim *m, int i );
/* La respuesta al impulso ortogonalizada de la serie resp a un choque en la
 * serie choque, y su acumulada, dibujadas (lib/fufplot), sin bandas: drvarma
 * no da sus errores tipicos. TRUE si se dibujo y se enseño.           */
gboolean   prevision_grafico_irf( Sim *m, int choque, int resp );
/* Las bandas de la IRF por bootstrap: drvarma -irfboot N, en segundo plano. */
gboolean   prevision_bootstrap( Sim *m, int N );

/* pagina.c: «Ver modelo», la pagina de la serie i (0..n-1) del sistema
 * estimado, con el dibujante de fue (lib/equation). */
gchar     *pagina_ruta( Sim *m, int i );
int        pagina_serie( Sim *m, int i, const char *pdf, char *why, size_t n );
gboolean   pagina_ver( Sim *m, int i );
/* Cuantos items cruzados lleva la ecuacion de la serie i (0: es la de fue
 * tal cual); -1 si no hay sistema estimado. Para la prueba.             */
int        pagina_cruzados( Sim *m, int i );
/* La nota de debajo de la ecuacion, en UTF-8 (con un VEC: que es ec_t).
 * g_free; NULL si no hay sistema estimado. Para la prueba.              */
gchar     *pagina_nota( Sim *m, int i );
/* Los residuos de la serie i, en las unidades del motor (con un VEC, los
 * de Y1 reconstruidos desde los de ec). Cuantos, o -1. Para la prueba.  */
int        pagina_residuos( Sim *m, int i, double *v, int max );

/* estructura.c: S7, simplificar y «¿es una red?» (sima simplify y structure). */
/* Los coeficientes cruzados con |t| < t a cero (-zero) y una estimacion
 * nueva, hija de la que se mira. TRUE si arranco.                       */
gboolean   estructura_simplificar( Sim *m, double t );
/* Cada par a cero y, con hasta 4 series, cada orden triangular, contra el
 * modelo estimado, por LR. TRUE si arranco.                             */
gboolean   estructura_red( Sim *m, double alfa );
/* Con un orden triangular que se sostiene y un sistema del proyecto: un
 * caso MT hermano, con las series en ese orden (la salida primero).    */
gboolean   estructura_pasar_mt( Sim *m, char *why, size_t n );
void       estructura_refresca( Sim *m );

/* restricciones.c: S10c, las restricciones del VEC. La debil exogeneidad
 * de cada serie, una corrida de drvec por serie. TRUE si arranco.       */
gboolean   restricciones_weakex( Sim *m );
void       restricciones_refresca( Sim *m );

/* puerta.c: una puerta ya pasada, leida de su .out (la carga de un sistema). */
gboolean   puerta_desde( Sim *m, const char *out );

#endif /* SIM_GUI_H */
