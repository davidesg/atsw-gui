/*
 * sistema.c -- ver sistema.h.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "sistema.h"
#include "outvarma.h"
#include "fue_pre_reader.h"

static void copia( char *d, size_t n, const char *s )
{
   size_t k = strlen( s ? s : "" );
   if ( !n ) return;
   if ( k >= n ) k = n - 1;
   memcpy( d, s ? s : "", k );
   d[k] = 0;
}

/* Los ordenes de una lista de factores: «6», «1·12» (regular por anual).
 * Los vectores del lector van de 1 a n, como los del motor.             */
static void ordenes( char *out, size_t n, int nr, const int *pr, int na, const int *pa, int s )
{
   char b[32];
   int i;

   out[0] = 0;
   for ( i = 1; i <= nr; i++ ) {
      snprintf( b, sizeof b, "%s%d", out[0] ? "+" : "", pr[i] );
      strncat( out, b, n - strlen( out ) - 1 );
   }
   for ( i = 1; i <= na; i++ ) {
      snprintf( b, sizeof b, "%s%d", out[0] ? "·" : "", pa[i] * ( s > 0 ? s : 1 ) );
      strncat( out, b, n - strlen( out ) - 1 );
   }
   if ( !out[0] ) copia( out, n, "-" );
}

static int termina( const char *s, const char *suf )
{
   size_t a = strlen( s ), b = strlen( suf );
   return a >= b && strcmp( s + a - b, suf ) == 0;
}

int sis_anade( Sistema *s, const char *ruta, char *why, size_t n )
{
   struct Tusmodel tm;
   struct Tseries  ts;
   real          **dm = NULL;
   SisSerie       *x;
   int             i;

   if ( why && n ) why[0] = 0;
   if ( s->n >= SIS_MAX_SER ) {
      if ( why ) snprintf( why, n, "Un sistema lleva como mucho %d series.", SIS_MAX_SER );
      return 1;
   }
   memset( &tm, 0, sizeof tm );
   memset( &ts, 0, sizeof ts );
   if ( read_fue_pre( ruta, &tm, &ts, &dm ) != 0 ) {
      if ( why ) snprintf( why, n, "%s no es un fichero de fue que drvarma sepa leer.", ruta );
      return 1;
   }
   for ( i = 0; i < s->n; i++ )
      if ( ts.name && strcmp( s->s[i].nombre, ts.name ) == 0 ) {
         if ( why ) snprintf( why, n, "%s ya está en el sistema (de %s).", ts.name, s->s[i].ruta );
         free_fue_pre( &tm, &ts, dm );
         return 1;
      }

   x = &s->s[s->n];
   memset( x, 0, sizeof *x );
   copia( x->ruta, sizeof x->ruta, ruta );
   copia( x->nombre, sizeof x->nombre, ts.name ? ts.name : "?" );
   x->es_pre   = termina( ruta, ".pre" );
   x->freq     = ts.freq;
   x->nobs     = ts.nobs;
   x->ini_per  = ts.begtime;  x->ini_anio = ts.begyear;
   {  /* el lector no rellena el final: se cuenta desde el principio */
      int f = ts.freq > 0 ? ts.freq : 1;
      long fin = (long) ts.begyear * f + ts.begtime - 1 + ts.nobs - 1;
      x->fin_per = (int)( fin % f ) + 1;
      x->fin_anio = (int)( fin / f );
   }
   x->lambda   = tm.boxlam;
   x->d        = tm.nrdiff;
   x->D        = tm.nadiff;
   x->ndet     = tm.NdetVar;
   x->media    = tm.Imu != 0 || tm.mu != 0;
   ordenes( x->ar, sizeof x->ar, tm.NumAr1, tm.p1, tm.NumAr2, tm.p2, tm.sper );
   ordenes( x->ma, sizeof x->ma, tm.NumMa1, tm.q1, tm.NumMa2, tm.q2, tm.sper );
   x->factor_fila = tm.NumAr2 + tm.NumMa2 + tm.NumAr1f + tm.NumMa1f > 0;
   s->n++;
   free_fue_pre( &tm, &ts, dm );
   return 0;
}

void sis_quita( Sistema *s, int i )
{
   if ( i < 0 || i >= s->n ) return;
   memmove( &s->s[i], &s->s[i + 1], (size_t)( s->n - i - 1 ) * sizeof s->s[0] );
   s->n--;
}

void sis_mueve( Sistema *s, int i, int j )
{
   SisSerie t;

   if ( i < 0 || i >= s->n || j < 0 || j >= s->n || i == j ) return;
   t = s->s[i];
   if ( i < j ) memmove( &s->s[i], &s->s[i + 1], (size_t)( j - i ) * sizeof t );
   else         memmove( &s->s[j + 1], &s->s[j], (size_t)( i - j ) * sizeof t );
   s->s[j] = t;
}

static long absoluta( int freq, int anio, int per )
{
   return (long) anio * freq + per - 1;
}

/* La primera observacion ESTACIONARIA: las diferencias se comen d + s*D. */
static long primera( const SisSerie *x )
{
   return absoluta( x->freq, x->ini_anio, x->ini_per ) + x->d + (long) x->D * x->freq;
}

void sis_fecha( int freq, long abs, char *out, size_t n )
{
   if ( freq < 1 ) freq = 1;
   snprintf( out, n, "%d/%d", (int)( abs % freq ) + 1, (int)( abs / freq ) );
}

int sis_ventana( const Sistema *s, SisVentana *v, char *why, size_t n )
{
   int i;

   memset( v, 0, sizeof *v );
   if ( why && n ) why[0] = 0;
   if ( s->n < 1 ) {
      if ( why ) snprintf( why, n, "No hay series." );
      return 1;
   }
   v->freq = s->s[0].freq;
   v->hasta = absoluta( v->freq, s->s[0].fin_anio, s->s[0].fin_per );
   v->desde = primera( &s->s[0] );
   for ( i = 1; i < s->n; i++ ) {
      const SisSerie *x = &s->s[i];
      long fin;
      char a[32], b[32];
      if ( x->freq != v->freq ) {
         if ( why ) snprintf( why, n, "%s tiene %d observaciones por año y %s %d: "
                              "no se pueden modelar juntas. Rehaz una de las dos "
                              "con la misma frecuencia.",
                              x->nombre, x->freq, s->s[0].nombre, v->freq );
         return 1;
      }
      fin = absoluta( v->freq, x->fin_anio, x->fin_per );
      if ( fin != v->hasta ) {
         sis_fecha( v->freq, v->hasta, a, sizeof a );
         sis_fecha( v->freq, fin, b, sizeof b );
         if ( why ) snprintf( why, n, "Las series no acaban en la misma fecha: %s acaba "
                              "en %s y %s en %s. drvarma alinea por el final y "
                              "emparejaría observaciones de fechas distintas. Rehaz "
                              "los modelos sobre la misma muestra.",
                              s->s[0].nombre, a, x->nombre, b );
         return 1;
      }
      if ( primera( x ) > v->desde ) v->desde = primera( x );
   }
   v->nobs = (int)( v->hasta - v->desde + 1 );
   for ( i = 0; i < s->n; i++ )
      v->recorta[i] = (int)( v->desde - primera( &s->s[i] ) );
   return 0;
}

int sis_diferenciadas( const Sistema *s )
{
   int i, k = 0;
   for ( i = 0; i < s->n; i++ ) k += s->s[i].d + s->s[i].D > 0;
   return k;
}

int sis_orden_puerta( const Sistema *s, const char *salida, const char **argv, int max )
{
   int i, k = 0;

   if ( s->n + 5 > max ) return -1;
   for ( i = 0; i < s->n; i++ ) argv[k++] = s->s[i].ruta;
   argv[k++] = "0";
   argv[k++] = "0";
   argv[k++] = "-diagcov";
   argv[k++] = "-o";
   argv[k++] = salida;
   return k;
}

/* ------------------------------------------------------------------------ */

int sis_rango_admite( const Sistema *s, char *why, size_t n )
{
   int i;

   if ( why && n ) why[0] = 0;
   if ( s->n < 2 )
      { if ( why ) snprintf( why, n, "hacen falta al menos dos series" ); return 0; }
   for ( i = 0; i < s->n; i++ )
      {
      const SisSerie *x = &s->s[i];
      if ( x->D > 0 )
         { if ( why ) snprintf( why, n, "%s lleva diferencia estacional (D = %d): la prueba "
                                "del rango es para series I(1) sin raices estacionales",
                                x->nombre, x->D );
           return 0; }
      if ( x->d >= 2 )
         { if ( why ) snprintf( why, n, "%s lleva d = %d: la prueba del rango es para series "
                                "I(1)", x->nombre, x->d );
           return 0; }
      if ( x->d == 0 )
         { if ( why ) snprintf( why, n, "%s no esta diferenciada (d = 0): el caso mixto, con "
                                "series I(0) dentro, lo hace sima (prepare_vec, mixed)", x->nombre );
           return 0; }
      }
   return 1;
}

void sis_rango_defecto( SisRango *r )
{
   memset( r, 0, sizeof *r );
   r->p = 2;
   r->q = 0;
   snprintf( r->caso, sizeof r->caso, "pre" );
   r->B = 199;
}

int sis_orden_rango( const Sistema *s, const SisRango *r, const char *nombre,
                     char *buf, size_t nbuf, const char **argv, int max )
{
   int i, k = 0, w;
   char *p = buf, *q, *b;

   if ( s->n + 12 > max ) return -1;
   w = snprintf( buf, nbuf, "%d%c%d%c%d", r->p, 0, r->q, 0, r->B );
   if ( w < 0 || (size_t) w >= nbuf ) return -1;
   q = p + strlen( p ) + 1;
   b = q + strlen( q ) + 1;
   for ( i = 0; i < s->n; i++ ) argv[k++] = s->s[i].ruta;
   argv[k++] = p;
   argv[k++] = q;
   argv[k++] = "0";
   argv[k++] = "-case";
   argv[k++] = r->caso;
   argv[k++] = "-lrtest";
   if ( r->B > 0 ) { argv[k++] = "-bootstrap"; argv[k++] = b; }
   argv[k++] = "-name";
   argv[k++] = nombre;
   return k;
}

int sis_vec_ny1( const SisModelo *mo, int m )
{
   int i, k = 0;
   for ( i = 0; i < m && i < SIS_MAX_SER; i++ ) k += mo->y1[i] != 0;
   return k;
}

void sis_vec_y1_defecto( SisModelo *mo, int m )
{
   int i;
   for ( i = 0; i < SIS_MAX_SER; i++ ) mo->y1[i] = i < m && i >= m - mo->r;
}

int sis_normalizacion( const Sistema *s, const SisModelo *mo, char *out, size_t n )
{
   int i;
   size_t k = 0;

   if ( !n ) return 0;
   out[0] = 0;
   for ( i = 0; i < s->n; i++ )
      if ( mo->y1[i] )
         {
         int w = snprintf( out + k, n - k, "%s%s", k ? ", " : "", s->s[i].nombre );
         if ( w < 0 || (size_t) w >= n - k ) break;
         k += (size_t) w;
         }
   return (int) k;
}

int sis_orden_vec( const Sistema *s, const SisModelo *mo, const char *nombre,
                   char *buf, size_t nbuf, const char **argv, int max )
{
   int i, k = 0, w;
   char *p = buf, *q, *r;

   if ( s->n + 10 > max || mo->r < 1 || mo->r >= s->n || sis_vec_ny1( mo, s->n ) != mo->r )
      return -1;
   w = snprintf( buf, nbuf, "%d%c%d%c%d", mo->p, 0, mo->q, 0, mo->r );
   if ( w < 0 || (size_t) w >= nbuf ) return -1;
   q = p + strlen( p ) + 1;
   r = q + strlen( q ) + 1;
   for ( i = 0; i < s->n; i++ ) if ( !mo->y1[i] ) argv[k++] = s->s[i].ruta;
   for ( i = 0; i < s->n; i++ ) if ( mo->y1[i] )  argv[k++] = s->s[i].ruta;
   argv[k++] = p;
   argv[k++] = q;
   argv[k++] = r;
   argv[k++] = "-case";
   argv[k++] = mo->caso;
   argv[k++] = "-fdhess";
   argv[k++] = "-name";
   argv[k++] = nombre;
   return k;
}

void sis_modelo_defecto( SisModelo *mo, int m )
{
   int a, b;

   memset( mo, 0, sizeof *mo );
   mo->p = 1;
   mo->metodo = 1;
   mo->clase = SIS_VARMA;
   mo->r = 1;
   snprintf( mo->caso, sizeof mo->caso, "pre" );
   for ( a = 0; a < m && a < SIS_MAX_SER; a++ )
      for ( b = 0; b < m && b < SIS_MAX_SER; b++ )
         mo->enlace[a][b] = a != b;
}

int sis_enlaces( const SisModelo *mo, int m )
{
   int a, b, k = 0;
   for ( a = 0; a < m; a++ )
      for ( b = 0; b < m; b++ )
         k += a != b && mo->enlace[a][b];
   return k;
}

int sis_enlaces_texto( const Sistema *s, const SisModelo *mo, char *out, size_t n )
{
   int a, b, m = s->n;
   size_t usado = 0;

   if ( !n ) return -1;
   out[0] = 0;
   if ( sis_enlaces( mo, m ) == m * ( m - 1 ) ) return 0;
   for ( a = 0; a < m; a++ )
      for ( b = 0; b < m; b++ ) {
         int k;
         if ( a == b || !mo->enlace[a][b] ) continue;
         k = snprintf( out + usado, n - usado, "%s%s<-%s", usado ? "," : "",
                       s->s[a].nombre, s->s[b].nombre );
         if ( k < 0 || (size_t) k >= n - usado ) { out[0] = 0; return -1; }
         usado += (size_t) k;
      }
   return (int) usado;
}

int sis_retroalimenta( const SisModelo *mo, int m )
{
   int a, b;
   for ( a = 0; a < m; a++ )
      for ( b = a + 1; b < m; b++ )
         if ( mo->enlace[a][b] && mo->enlace[b][a] ) return 1;
   return 0;
}

/* La forma echelon (Lutkepohl y Poskitt; drvarma USER_GUIDE, -echelon): en
 * la fila r, el AR cruzado r <- c esta en los retardos n_r - n_rc + 1 ...
 * n_r, con n_rc = min(n_r + 1, n_c) si c va antes que r y min(n_r, n_c) si
 * no. El retardo 0, si sale, es AR0[r<-c]. El MA cruzado, en 1 ... n_r.  */
static int ech_ar_desde( const SisModelo *mo, int r, int c )
{
   int nr = mo->indices[r], nc = mo->indices[c];
   int nrc = c < r ? ( nr + 1 < nc ? nr + 1 : nc ) : ( nr < nc ? nr : nc );
   return nr - nrc + 1;
}

int sis_parametros_cruzados( const SisModelo *mo, int m )
{
   int r, c, n = 0;

   if ( mo->ruta != SIS_RUTA_E )
      return sis_enlaces( mo, m ) * ( mo->p + mo->q ) + ( mo->diagcov ? 0 : m * ( m - 1 ) / 2 );
   for ( r = 0; r < m; r++ )
      for ( c = 0; c < m; c++ )
         if ( r != c ) n += ( mo->indices[r] - ech_ar_desde( mo, r, c ) + 1 ) + mo->indices[r];
   return n + ( mo->diagcov ? 0 : m * ( m - 1 ) / 2 );
}

int sis_hay_factor_fila( const Sistema *s )
{
   int i;
   for ( i = 0; i < s->n; i++ )
      if ( s->s[i].factor_fila ) return 1;
   return 0;
}

char sis_ruta_letra( int ruta )
{
   return ruta == SIS_RUTA_V ? 'V' : ruta == SIS_RUTA_E ? 'E' : 'U';
}

int sis_ruta_de_letra( char c )
{
   return c == 'U' || c == 'u' ? SIS_RUTA_U : c == 'V' || c == 'v' ? SIS_RUTA_V
        : c == 'E' || c == 'e' ? SIS_RUTA_E : -1;
}

int sis_indices_texto( const SisModelo *mo, int m, char *out, size_t n )
{
   size_t usado = 0;
   int i, w;

   if ( !n ) return 0;
   out[0] = 0;
   for ( i = 0; i < m && i < SIS_MAX_SER; i++ ) {
      w = snprintf( out + usado, n - usado, "%s%d", i ? "," : "", mo->indices[i] );
      if ( w < 0 || (size_t) w >= n - usado ) return -1;
      usado += (size_t) w;
   }
   return (int) usado;
}

void sis_modelo_de_out( const Sistema *s, SisModelo *mo, const void *varmaout )
{
   const VarmaOut *v = varmaout;
   int i;

   mo->p = v->p;
   mo->q = v->q;
   mo->ruta = v->ruta == 'V' ? SIS_RUTA_V : v->ruta == 'E' ? SIS_RUTA_E : SIS_RUTA_U;
   memset( mo->indices, 0, sizeof mo->indices );
   for ( i = 0; i < v->nindices && i < SIS_MAX_SER; i++ ) mo->indices[i] = v->indices[i];
   mo->diagcov = v->sigma_diagonal;
   /* «re-estimated» a secas es -redet (todos); «re-estimated: interv (12 of
    * 23); ...» es un -det parcial, que la GUI no maneja todavia.        */
   mo->redet = !strcmp( v->deterministas, "re-estimated" );
   mo->fixarma = v->arma_fijos;
   sis_enlaces_de_texto( s, mo, v->enlaces );
   copia( mo->zero, sizeof mo->zero, v->ceros );
   mo->factortest = v->factor != 0;
}

void sis_modelo_vara( const SisModelo *mo, SisModelo *vara )
{
   int a, b;
   *vara = *mo;
   vara->p = vara->q = 0;
   vara->diagcov = 1;
   vara->ruta = SIS_RUTA_U;
   memset( vara->indices, 0, sizeof vara->indices );
   vara->zero[0] = 0;
   /* sin cruzados, -links sobra (y drvarma lo rechaza con p = q = 0) */
   for ( a = 0; a < SIS_MAX_SER; a++ )
      for ( b = 0; b < SIS_MAX_SER; b++ ) vara->enlace[a][b] = a != b;
   vara->arranque = SIS_ARRANQUE_MOTOR;
   vara->factortest = 0;
}

/* Guarda una cadena en buf, tras lo usado; NULL si no cabe. */
static char *guarda( char *buf, size_t nbuf, size_t *usado, const char *txt )
{
   size_t k = strlen( txt ) + 1;
   char *d;
   if ( *usado + k > nbuf ) return NULL;
   d = buf + *usado;
   memcpy( d, txt, k );
   *usado += k;
   return d;
}

int sis_orden_modelo( const Sistema *s, const SisModelo *mo, const char *salida,
                      char *buf, size_t nbuf, const char **argv, int max )
{
   int i, k = 0, e = mo->ruta == SIS_RUTA_E, u = mo->ruta == SIS_RUTA_U;
   size_t usado = 0;
   char tmp[2048];
   const char *x;

#define PON( a ) do { if ( k >= max ) return -1; argv[k++] = ( a ); } while ( 0 )
#define GUARDA( t ) ( ( x = guarda( buf, nbuf, &usado, ( t ) ) ) ? x : NULL )

   for ( i = 0; i < s->n; i++ ) PON( s->s[i].ruta );
   snprintf( tmp, sizeof tmp, "%d", e ? 0 : mo->p );
   if ( !GUARDA( tmp ) ) return -1;
   PON( x );
   snprintf( tmp, sizeof tmp, "%d", e ? 0 : mo->q );
   if ( !GUARDA( tmp ) ) return -1;
   PON( x );
   if ( mo->ruta == SIS_RUTA_V ) { PON( "-route" ); PON( "v" ); }
   if ( e ) {
      if ( sis_indices_texto( mo, s->n, tmp, sizeof tmp ) < 0 || !GUARDA( tmp ) ) return -1;
      PON( "-echelon" ); PON( x );
   }
   if ( mo->diagcov ) PON( "-diagcov" );
   if ( !e ) {
      int l = sis_enlaces_texto( s, mo, tmp, sizeof tmp );
      if ( l < 0 ) return -1;
      if ( l > 0 ) {
         if ( !GUARDA( tmp ) ) return -1;
         PON( "-links" ); PON( x );
      }
   }
   if ( mo->redet ) PON( "-redet" );
   if ( mo->fixarma && u ) PON( "-fixarma" );
   if ( mo->metodo == 2 ) { PON( "-m" ); PON( "2" ); }
   if ( mo->hessian == 1 ) { PON( "-hessian" ); PON( "bfgs" ); }
   /* -zero, con los coeficientes que el modelo tiene. */
   if ( sis_ceros_validos( s, mo, tmp, sizeof tmp ) > 0 ) {
      if ( !GUARDA( tmp ) ) return -1;
      PON( "-zero" ); PON( x );
   }
   if ( mo->lik == 1 ) { PON( "-lik" ); PON( "shea" ); }
   if ( mo->lik == 2 ) { PON( "-lik" ); PON( "both" ); }
   switch ( mo->arranque ) {
   case SIS_ARRANQUE_CERO:    PON( "-start" ); PON( "zero" ); break;
   case SIS_ARRANQUE_OLS:     PON( "-start" ); PON( "ols" ); break;
   case SIS_ARRANQUE_ECHELON: if ( e ) { PON( "-start" ); PON( "echelon" ); } break;
   default: break;
   }
   if ( mo->det[0] ) {
      if ( !GUARDA( mo->det ) ) return -1;
      PON( "-det" ); PON( x );
   }
   if ( mo->detbase == 1 ) { PON( "-detbase" ); PON( "file" ); }
   if ( mo->detbase == 2 ) { PON( "-detbase" ); PON( "gate" ); }
   if ( mo->factortest && !u ) PON( "-factortest" );
   PON( "-o" );
   PON( salida );
   return k;
#undef PON
#undef GUARDA
}

void sis_modelo_orden_v( SisModelo *mo, int m, int p )
{
   sis_modelo_defecto( mo, m );
   mo->ruta = SIS_RUTA_V;
   mo->p = p;
   mo->q = 0;
}

int sis_orden_busqueda( const Sistema *s, int nmax, const char *criterio,
                        const char *salida, char *buf, size_t nbuf,
                        const char **argv, int max )
{
   int i, k = 0;
   size_t usado = 0;
   char tmp[32];
   const char *x;

#define PON( a ) do { if ( k >= max ) return -1; argv[k++] = ( a ); } while ( 0 )
   for ( i = 0; i < s->n; i++ ) PON( s->s[i].ruta );
   PON( "0" ); PON( "0" );
   PON( "-echelon" ); PON( "search" );
   if ( nmax > 0 ) {
      snprintf( tmp, sizeof tmp, "%d", nmax );
      if ( !( x = guarda( buf, nbuf, &usado, tmp ) ) ) return -1;
      PON( "-nmax" ); PON( x );
   }
   if ( criterio && criterio[0] ) {
      if ( strcmp( criterio, "SC" ) && strcmp( criterio, "HQ" ) ) return -1;
      PON( "-criterion" ); PON( criterio );
   }
   PON( "-o" );
   PON( salida );
   return k;
#undef PON
}

int sis_orden_matrices( const Sistema *s, int K, const char *salida,
                        char *buf, size_t nbuf, const char **argv, int max )
{
   int i, k = 0;
   size_t usado = 0;
   char tmp[32];
   const char *x;

#define PON( a ) do { if ( k >= max ) return -1; argv[k++] = ( a ); } while ( 0 )
   for ( i = 0; i < s->n; i++ ) PON( s->s[i].ruta );
   PON( "0" ); PON( "0" );
   PON( "-matrices" );
   if ( K > 0 ) {
      snprintf( tmp, sizeof tmp, "%d", K );
      if ( !( x = guarda( buf, nbuf, &usado, tmp ) ) ) return -1;
      PON( x );
   }
   PON( "-o" );
   PON( salida );
   return k;
#undef PON
}

int sis_enlaces_de_texto( const Sistema *s, SisModelo *mo, const char *txt )
{
   unsigned char e[SIS_MAX_SER][SIS_MAX_SER];
   char buf[2048], *tok;
   int a, b, m = s->n;

   memset( e, 0, sizeof e );
   if ( !txt || !*txt ) {
      for ( a = 0; a < m; a++ ) for ( b = 0; b < m; b++ ) e[a][b] = a != b;
      memcpy( mo->enlace, e, sizeof e );
      return 0;
   }
   copia( buf, sizeof buf, txt );
   for ( tok = strtok( buf, ", " ); tok; tok = strtok( NULL, ", " ) ) {
      char *f = strstr( tok, "<-" );
      int ia = -1, ib = -1, i;
      if ( !f ) return 1;
      *f = 0;
      for ( i = 0; i < m; i++ ) {
         if ( !strcmp( s->s[i].nombre, tok ) ) ia = i;
         if ( !strcmp( s->s[i].nombre, f + 2 ) ) ib = i;
      }
      if ( ia < 0 || ib < 0 || ia == ib ) return 1;
      e[ia][ib] = 1;
   }
   memcpy( mo->enlace, e, sizeof e );
   return 0;
}

/* ------------------------------------------------------------------------ */

static int indice( const Sistema *s, const char *nom )
{
   int i;
   for ( i = 0; i < s->n; i++ ) if ( !strcmp( s->s[i].nombre, nom ) ) return i;
   return -1;
}

int sis_ceros_validos( const Sistema *s, const SisModelo *mo, char *out, size_t n )
{
   char buf[2048], *tok;
   size_t usado = 0;
   int cuantos = 0, e = mo->ruta == SIS_RUTA_E;

   if ( !n ) return 0;
   out[0] = 0;
   copia( buf, sizeof buf, mo->zero );
   for ( tok = strtok( buf, "," ); tok; tok = strtok( NULL, "," ) ) {
      char kind[8] = "", a[SIS_NOMBRE] = "", b[SIS_NOMBRE] = "", cola[4] = "";
      int k = 0, ia, ib, top, w;
      while ( *tok == ' ' ) tok++;
      if ( sscanf( tok, "%2[ARM]%d[%63[^<]<-%63[^]]]", kind, &k, a, b ) == 4 ) {
         ia = indice( s, a ); ib = indice( s, b );
         if ( k < 1 || ia < 0 || ib < 0 || ia == ib ) continue;
         if ( e ) {
            int lo = !strcmp( kind, "AR" ) ? ech_ar_desde( mo, ia, ib ) : 1;
            if ( strcmp( kind, "AR" ) && strcmp( kind, "MA" ) ) continue;
            if ( k < lo || k > mo->indices[ia] ) continue;
         } else {
            top = !strcmp( kind, "AR" ) ? mo->p : !strcmp( kind, "MA" ) ? mo->q : 0;
            if ( k > top || !mo->enlace[ia][ib] ) continue;
         }
         w = snprintf( out + usado, n - usado, "%s%s%d[%s<-%s]", usado ? "," : "", kind, k, a, b );
      } else if ( sscanf( tok, "%5[a-z]_%63[^[][B^%d%1[]]", kind, a, &k, cola ) == 4 &&
                  ( !strcmp( kind, "phi" ) || !strcmp( kind, "theta" ) ) ) {
         /* lo propio: solo en la V y en la forma echelon */
         ia = indice( s, a );
         if ( mo->ruta == SIS_RUTA_U || ia < 0 || k < 1 ) continue;
         top = e ? mo->indices[ia] : !strcmp( kind, "phi" ) ? mo->p : mo->q;
         if ( k > top ) continue;
         w = snprintf( out + usado, n - usado, "%s%s_%s[B^%d]", usado ? "," : "", kind, a, k );
      } else
         continue;
      if ( w < 0 || (size_t) w >= n - usado ) break;
      usado += (size_t) w;
      cuantos++;
   }
   return cuantos;
}

/* La gamma incompleta regularizada Q(a, x), por la serie o la fraccion
 * continua (Numerical Recipes, gammq).                                   */
static double lgam( double x ) { return lgamma( x ); }

double sis_chi2_p( double x, int df )
{
   double a = df / 2.0, xx = x / 2.0, sum, del, ap, b, c, d, h, an;
   int i;

   if ( df <= 0 ) return 1.0;
   if ( x <= 0 ) return 1.0;
   if ( xx < a + 1.0 ) {                      /* la serie: P, y Q = 1 - P */
      ap = a; sum = del = 1.0 / a;
      for ( i = 0; i < 500; i++ ) {
         ap += 1.0; del *= xx / ap; sum += del;
         if ( fabs( del ) < fabs( sum ) * 1e-14 ) break;
      }
      return 1.0 - sum * exp( -xx + a * log( xx ) - lgam( a ) );
   }
   b = xx + 1.0 - a; c = 1.0 / 1e-300; d = 1.0 / b; h = d;   /* la fraccion */
   for ( i = 1; i < 500; i++ ) {
      an = -i * ( i - a ); b += 2.0;
      d = an * d + b; if ( fabs( d ) < 1e-300 ) d = 1e-300;
      c = b + an / c; if ( fabs( c ) < 1e-300 ) c = 1e-300;
      d = 1.0 / d; del = d * c; h *= del;
      if ( fabs( del - 1.0 ) < 1e-14 ) break;
   }
   return exp( -xx + a * log( xx ) - lgam( a ) ) * h;
}

void sis_modelo_sin_par( const SisModelo *mo, SisModelo *r, int a, int b )
{
   *r = *mo;
   if ( a >= 0 && b >= 0 && a < SIS_MAX_SER && b < SIS_MAX_SER ) r->enlace[a][b] = 0;
}

int sis_modelo_triangular( const SisModelo *mo, SisModelo *r, const int *perm, int m )
{
   int pos[SIS_MAX_SER], i, a, b, quita = 0;

   *r = *mo;
   for ( i = 0; i < m; i++ ) pos[perm[i]] = i;
   for ( a = 0; a < m; a++ )
      for ( b = 0; b < m; b++ )
         if ( a != b && r->enlace[a][b] && pos[b] > pos[a] ) { r->enlace[a][b] = 0; quita++; }
   return quita;
}

int sis_vec_desde( const Sistema *s, SisModelo *mo, int r, int p, int q, const char *caso,
                   const char serie[][64], int m )
{
    int i, j, n = 0;

    mo->clase = SIS_VEC;
    mo->r = r;
    mo->p = p;
    mo->q = q;
    if (caso && caso[0]) snprintf( mo->caso, sizeof mo->caso, "%s", caso );
    memset( mo->y1, 0, sizeof mo->y1 );
    for (j = m - r; j < m; j++)
        for (i = 0; i < s->n; i++)
            if (j >= 0 && !strcmp( s->s[i].nombre, serie[j] )) { mo->y1[i] = 1; n++; }
    return n;
}
