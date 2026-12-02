/* CG100+: the Statistics app's maths, in double precision.
   Checked against the OS's results for x = 1..8, y = 2 4 5 4 5 7 8 9:
   quartiles are the medians of the two halves (the middle value left out when
   n is odd); MSe divides by n minus the number of constants (logistic: n - 2);
   the exponential and power fits (and their r, MSe) are straight-line fits of
   the logarithms; SinReg's frequency does not go below 2 pi / (8 x x range)
   (the OS's answer for that data is exactly this limit). */
#ifndef STATMATH_H
#define STATMATH_H

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include "distmath.h"

/* rows: a list holds up to 999 (vars.h). Work space comes from the heap. */
#define SM_MAX 999

enum { REG_AXB, REG_ABX, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
       REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC, REG_COUNT };

typedef struct {
    double x, f;
} sm_pair_t;

/* Sorted (value, frequency) pairs, frequency > 0 */
typedef struct {
    int n;                  /* pairs */
    double count, sum, sum2, mean, sd, ssd;
    double min, q1, med, q3, max;
    double modef;           /* the highest frequency */
    int nmode;
    double mode[SM_MAX];
} sm_one_t;

typedef struct {
    double a, b, c, d, e;
    double r, r2, mse;
} sm_reg_t;

/* The value at place k (0-based) of the data written out with its repeats */
static double sm_at(sm_pair_t const *p, int n, double k)
{
    double c = 0;
    for(int i = 0; i < n; i++) {
        c += p[i].f;
        if(k < c) return p[i].x;
    }
    return n ? p[n - 1].x : 0;
}

/* The median of places [lo, lo + len) */
static double sm_med(sm_pair_t const *p, int n, double lo, double len)
{
    if(len <= 0) return sm_at(p, n, lo);
    double h = floor(len / 2);
    if(fmod(len, 2) == 1) return sm_at(p, n, lo + h);
    return (sm_at(p, n, lo + h - 1) + sm_at(p, n, lo + h)) / 2;
}

/* Settings > Q1Q3 Type: OnData takes Q1 and Q3 from the data itself, the
   first value whose cumulative frequency reaches 1/4 (3/4). Not checked
   against the OS: no capture of its results. */
static bool sm_ondata;

static double sm_reach(sm_pair_t const *p, int n, double want)
{
    double c = 0;
    for(int i = 0; i < n; i++) {
        c += p[i].f;
        if(c >= want - 1e-9) return p[i].x;
    }
    return n ? p[n - 1].x : 0;
}

static bool sm_one_in(double const *x, double const *f, int n, sm_one_t *o, sm_pair_t *p)
{
    int m = 0;
    for(int i = 0; i < n && m < SM_MAX; i++) {
        double w = f ? f[i] : 1;
        if(w < 0) return false;
        int j = m++;
        while(j > 0 && p[j - 1].x > x[i]) { p[j] = p[j - 1]; j--; }
        p[j].x = x[i];
        p[j].f = w;
    }
    /* equal values together, then drop the ones that never occur */
    int u = 0;
    for(int i = 0; i < m; i++) {
        if(u && p[u - 1].x == p[i].x) p[u - 1].f += p[i].f;
        else p[u++] = p[i];
    }
    int k = 0;
    for(int i = 0; i < u; i++) if(p[i].f > 0) p[k++] = p[i];
    m = k;
    if(!m) return false;
    o->n = m;
    o->count = o->sum = o->sum2 = 0;
    for(int i = 0; i < m; i++) {
        o->count += p[i].f;
        o->sum += p[i].f * p[i].x;
        o->sum2 += p[i].f * p[i].x * p[i].x;
    }
    o->mean = o->sum / o->count;
    double ss = 0;
    for(int i = 0; i < m; i++) ss += p[i].f * (p[i].x - o->mean) * (p[i].x - o->mean);
    o->sd = sqrt(ss / o->count);
    o->ssd = o->count > 1 ? sqrt(ss / (o->count - 1)) : 0;
    o->min = p[0].x;
    o->max = p[m - 1].x;
    double c = o->count, half = floor(c / 2);
    o->med = sm_med(p, m, 0, c);
    o->q1 = half > 0 ? sm_med(p, m, 0, half) : o->med;
    o->q3 = half > 0 ? sm_med(p, m, c - half, half) : o->med;
    if(sm_ondata) {
        o->q1 = sm_reach(p, m, c / 4);
        o->q3 = sm_reach(p, m, 3 * c / 4);
    }
    o->modef = 0;
    for(int i = 0; i < m; i++) if(p[i].f > o->modef) o->modef = p[i].f;
    o->nmode = 0;
    for(int i = 0; i < m; i++) if(p[i].f == o->modef) o->mode[o->nmode++] = p[i].x;
    return true;
}

static bool sm_one(double const *x, double const *f, int n, sm_one_t *o)
{
    sm_pair_t *p = malloc((n > 0 ? n : 1) * sizeof *p);
    bool ok = p && sm_one_in(x, f, n, o, p);
    free(p);
    return ok;
}

/* Least squares of y on k basis columns (k <= 5), by Householder QR;
   A: n rows of work space, v: n */
static bool sm_lsq_in(int n, int k, double const *x, double const *y, double const *w,
                      void (*basis)(double x, double arg, double *row), double arg, double *out,
                      double (*A)[6], double *v)
{
    for(int i = 0; i < n; i++) {
        double s = w ? sqrt(w[i]) : 1;
        basis(x[i], arg, A[i]);
        for(int j = 0; j < k; j++) A[i][j] *= s;
        A[i][k] = y[i] * s;
    }
    for(int j = 0; j < k; j++) {
        double norm = 0;
        for(int i = j; i < n; i++) norm += A[i][j] * A[i][j];
        norm = sqrt(norm);
        if(!(norm > 1e-12)) return false;
        double alpha = A[j][j] > 0 ? -norm : norm;
        double vv = 0;
        for(int i = j; i < n; i++) {
            v[i] = A[i][j] - (i == j ? alpha : 0);
            vv += v[i] * v[i];
        }
        if(!(vv > 0)) return false;
        for(int c = j; c <= k; c++) {
            double d = 0;
            for(int i = j; i < n; i++) d += v[i] * A[i][c];
            d = 2 * d / vv;
            for(int i = j; i < n; i++) A[i][c] -= d * v[i];
        }
    }
    for(int j = k - 1; j >= 0; j--) {
        double s = A[j][k];
        for(int c = j + 1; c < k; c++) s -= A[j][c] * out[c];
        out[j] = s / A[j][j];
    }
    return true;
}

static bool sm_lsq(int n, int k, double const *x, double const *y, double const *w,
                   void (*basis)(double x, double arg, double *row), double arg, double *out)
{
    if(n < k || n > SM_MAX) return false;
    double (*A)[6] = malloc(n * 7 * sizeof(double));
    bool ok = A && sm_lsq_in(n, k, x, y, w, basis, arg, out, A, (double *)(A + n));
    free(A);
    return ok;
}

static void sm_poly1(double x, double deg, double *r)
{
    double v = 1;
    for(int j = (int)deg; j >= 0; j--) { r[j] = v; v *= x; }
}

static void sm_sinbasis(double x, double b, double *r)
{
    r[0] = sin(b * x);
    r[1] = cos(b * x);
    r[2] = 1;
}

static double sm_eval(int type, sm_reg_t const *g, double x)
{
    switch(type) {
    case REG_AXB: case REG_MEDMED: return g->a * x + g->b;
    case REG_ABX: return g->a + g->b * x;
    case REG_QUAD: return (g->a * x + g->b) * x + g->c;
    case REG_CUBIC: return ((g->a * x + g->b) * x + g->c) * x + g->d;
    case REG_QUART: return (((g->a * x + g->b) * x + g->c) * x + g->d) * x + g->e;
    case REG_LOG: return x > 0 ? g->a + g->b * log(x) : NAN;
    case REG_EXPE: return g->a * exp(g->b * x);
    case REG_EXPAB: return g->a * pow(g->b, x);
    case REG_POWER: return x > 0 ? g->a * pow(x, g->b) : NAN;
    case REG_SIN: return g->a * sin(g->b * x + g->c) + g->d;
    case REG_LOGISTIC: return g->c / (1 + g->a * exp(-g->b * x));
    }
    return 0;
}

/* Residual sum of squares of SinReg with the frequency held at b */
static double sm_sin_at(int n, double const *x, double const *y, double b, double *co)
{
    if(!sm_lsq(n, 3, x, y, 0, sm_sinbasis, b, co)) return 1e300;
    double s = 0;
    for(int i = 0; i < n; i++) {
        double e = y[i] - co[0] * sin(b * x[i]) - co[1] * cos(b * x[i]) - co[2];
        s += e * e;
    }
    return s;
}

static int sm_cmp_med(double *v, int n, double *out)
{
    for(int i = 1; i < n; i++) {
        double t = v[i];
        int j = i;
        while(j > 0 && v[j - 1] > t) { v[j] = v[j - 1]; j--; }
        v[j] = t;
    }
    *out = (n & 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
    return n;
}

/* work: X, Y, F, T of n rows each, then three of SM_MAX (Med-Med's data
   written out with its repeats) */
static bool sm_regress_in(int type, int n, double const *xi, double const *yi,
                          double const *f, sm_reg_t *g, double *work)
{
    double *X = work, *Y = X + n, *F = Y + n, *T = F + n, co[6];
    bool lx = (type == REG_LOG || type == REG_POWER);
    bool ly = (type == REG_EXPE || type == REG_EXPAB || type == REG_POWER);
    double N = 0, xmin = 1e300, xmax = -1e300;
    for(int i = 0; i < n; i++) {
        if((lx && xi[i] <= 0) || (ly && yi[i] <= 0)) return false;
        X[i] = lx ? log(xi[i]) : xi[i];
        Y[i] = ly ? log(yi[i]) : yi[i];
        F[i] = f ? f[i] : 1;
        if(F[i] < 0) return false;
        N += F[i];
        if(xi[i] < xmin) xmin = xi[i];
        if(xi[i] > xmax) xmax = xi[i];
    }
    if(!(xmax > xmin)) return false;
    g->a = g->b = g->c = g->d = g->e = g->r = g->r2 = g->mse = 0;
    int nc = 2;

    if(type == REG_MEDMED) {
        double *sx = T + n, *sy = sx + SM_MAX, *t = sy + SM_MAX;
        /* the data written out with its repeats (whole frequencies only, up to
           SM_MAX points) */
        int m = 0;
        for(int i = 0; i < n; i++) {
            if(F[i] != floor(F[i]) || F[i] > SM_MAX - m) return false;
            for(int r = 0; r < (int)F[i]; r++) {
                int j = m++;
                while(j > 0 && sx[j - 1] > xi[i]) { sx[j] = sx[j - 1]; sy[j] = sy[j - 1]; j--; }
                sx[j] = xi[i];
                sy[j] = yi[i];
            }
        }
        if(m < 3) return false;
        n = m;
        int third = n / 3, rest = n % 3;
        int len[3] = { third + (rest == 2), third + (rest == 1), third + (rest == 2) };
        double mx[3], my[3];
        for(int s = 0, at = 0; s < 3; at += len[s], s++) {
            for(int i = 0; i < len[s]; i++) t[i] = sx[at + i];
            sm_cmp_med(t, len[s], &mx[s]);
            for(int i = 0; i < len[s]; i++) t[i] = sy[at + i];
            sm_cmp_med(t, len[s], &my[s]);
        }
        if(mx[2] == mx[0]) return false;
        g->a = (my[2] - my[0]) / (mx[2] - mx[0]);
        g->b = (my[0] + my[1] + my[2] - g->a * (mx[0] + mx[1] + mx[2])) / 3;
        return true;
    }

    if(type == REG_SIN) {
        if(n < 4) return false;
        double gap = xmax - xmin;
        for(int i = 0; i < n; i++)
            for(int j = 0; j < n; j++) {
                double d = fabs(xi[i] - xi[j]);
                if(d > 0 && d < gap) gap = d;
            }
        double lo = 2 * DM_PI / (8 * (xmax - xmin)), hi = DM_PI / gap;
        double best = 1e300, bb = lo;
        int steps = 400;
        for(int i = 0; i <= steps; i++) {
            double b = lo + (hi - lo) * i / steps, s = sm_sin_at(n, X, Y, b, co);
            if(s < best * (1 - 1e-9)) { best = s; bb = b; }
        }
        double step = (hi - lo) / steps;
        double a = bb - step > lo ? bb - step : lo, c = bb + step < hi ? bb + step : hi;
        for(int i = 0; i < 80; i++) {
            double m1 = a + (c - a) / 3, m2 = c - (c - a) / 3;
            if(sm_sin_at(n, X, Y, m1, co) < sm_sin_at(n, X, Y, m2, co)) c = m2;
            else a = m1;
        }
        double b = (a + c) / 2;
        if(sm_sin_at(n, X, Y, lo, co) <= sm_sin_at(n, X, Y, b, co)) b = lo;
        double s = sm_sin_at(n, X, Y, b, co);
        if(s >= 1e299) return false;
        g->a = hypot(co[0], co[1]);
        g->b = b;
        g->c = atan2(co[1], co[0]);
        g->d = co[2];
        g->mse = s / (n - 2);
        return true;
    }

    if(type == REG_LOGISTIC) {
        /* Levenberg-Marquardt, started from a straight line through
           ln(c / y - 1) with c a little above the largest y */
        double ym = 0;
        for(int i = 0; i < n; i++) {
            if(yi[i] <= 0) return false;
            if(yi[i] > ym) ym = yi[i];
        }
        double p[3] = { 1, 0, ym * 1.5 };
        for(int i = 0; i < n; i++) T[i] = log(p[2] / yi[i] - 1);
        if(!sm_lsq(n, 2, X, T, F, sm_poly1, 1, co)) return false;
        p[0] = exp(co[1]);
        p[1] = -co[0];
        double lam = 1e-3, cur = 1e300;
        for(int it = 0; it < 300; it++) {
            double M[3][4] = { { 0 } }, sse = 0;
            for(int i = 0; i < n; i++) {
                double u = exp(-p[1] * X[i]), den = 1 + p[0] * u, r = Y[i] - p[2] / den;
                double J[3] = { -p[2] * u / (den * den), p[2] * p[0] * X[i] * u / (den * den), 1 / den };
                sse += F[i] * r * r;
                for(int a = 0; a < 3; a++) {
                    for(int b = 0; b < 3; b++) M[a][b] += F[i] * J[a] * J[b];
                    M[a][3] += F[i] * J[a] * r;
                }
            }
            cur = sse;
            for(int a = 0; a < 3; a++) M[a][a] *= 1 + lam;
            for(int a = 0; a < 3; a++) {
                if(fabs(M[a][a]) < 1e-300) return false;
                for(int r = a + 1; r < 3; r++) {
                    double m = M[r][a] / M[a][a];
                    for(int c = a; c < 4; c++) M[r][c] -= m * M[a][c];
                }
            }
            double d[3], q[3], nsse = 0;
            for(int a = 2; a >= 0; a--) {
                double s = M[a][3];
                for(int c = a + 1; c < 3; c++) s -= M[a][c] * d[c];
                d[a] = s / M[a][a];
            }
            for(int a = 0; a < 3; a++) q[a] = p[a] + d[a];
            for(int i = 0; i < n; i++) {
                double r = Y[i] - q[2] / (1 + q[0] * exp(-q[1] * X[i]));
                nsse += F[i] * r * r;
            }
            if(nsse <= sse) {
                bool done = fabs(d[0]) < 1e-12 * fabs(p[0]) && fabs(d[2]) < 1e-12 * fabs(p[2]);
                for(int a = 0; a < 3; a++) p[a] = q[a];
                cur = nsse;
                lam /= 4;
                if(done) break;
            }
            else lam *= 6;
            if(lam > 1e12) break;
        }
        g->a = p[0];
        g->b = p[1];
        g->c = p[2];
        g->mse = N > 2 ? cur / (N - 2) : 0;
        return true;
    }

    int deg = type == REG_QUAD ? 2 : type == REG_CUBIC ? 3 : type == REG_QUART ? 4 : 1;
    nc = deg + 1;
    if(n < nc || !sm_lsq(n, nc, X, Y, F, sm_poly1, deg, co)) return false;
    double my = 0, sse = 0, sst = 0, mx = 0, sxx = 0, sxy = 0;
    for(int i = 0; i < n; i++) { my += F[i] * Y[i] / N; mx += F[i] * X[i] / N; }
    for(int i = 0; i < n; i++) {
        double r[6], v = 0;
        sm_poly1(X[i], deg, r);
        for(int j = 0; j < nc; j++) v += co[j] * r[j];
        sse += F[i] * (Y[i] - v) * (Y[i] - v);
        sst += F[i] * (Y[i] - my) * (Y[i] - my);
        sxx += F[i] * (X[i] - mx) * (X[i] - mx);
        sxy += F[i] * (X[i] - mx) * (Y[i] - my);
    }
    g->r2 = sst > 0 ? 1 - sse / sst : 1;
    g->r = (sxx > 0 && sst > 0) ? sxy / sqrt(sxx * sst) : 0;
    if(deg == 1) g->r2 = g->r * g->r;
    g->mse = N > nc ? sse / (N - nc) : 0;
    switch(type) {
    case REG_AXB: g->a = co[0]; g->b = co[1]; break;
    case REG_ABX: case REG_LOG: g->a = co[1]; g->b = co[0]; break;
    case REG_EXPE: g->a = exp(co[1]); g->b = co[0]; break;
    case REG_EXPAB: g->a = exp(co[1]); g->b = exp(co[0]); break;
    case REG_POWER: g->a = exp(co[1]); g->b = co[0]; break;
    default:
        g->a = co[0]; g->b = co[1]; g->c = co[2];
        if(deg >= 3) g->d = co[3];
        if(deg >= 4) g->e = co[4];
    }
    return true;
}

/* x, y, f (NULL: all 1): n rows. False when the fit cannot be made. */
static bool sm_regress(int type, int n, double const *xi, double const *yi,
                       double const *f, sm_reg_t *g)
{
    if(n < 2 || n > SM_MAX) return false;
    double *work = malloc((4 * n + (type == REG_MEDMED ? 3 * SM_MAX : 0)) * sizeof *work);
    bool ok = work && sm_regress_in(type, n, xi, yi, f, g, work);
    free(work);
    return ok;
}

/* The standard normal's z with probability p below it */
static double sm_invnorm(double p)
{
    double lo = -40, hi = 40;
    for(int i = 0; i < 200; i++) {
        double m = (lo + hi) / 2, l, h;
        dm_norm_pq(m, &l, &h);
        if(l < p) lo = m; else hi = m;
    }
    return (lo + hi) / 2;
}

#endif
