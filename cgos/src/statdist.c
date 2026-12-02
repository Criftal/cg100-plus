/* CG100+: see statdist.h. Probabilities come from distmath.h. */
#include "statdist.h"
#include "distmath.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define DOMAIN "Out of Domain"
#define MATHERR "Math ERROR"

static dist_t dist_of(int dist, double df1, double df2)
{
    static int const code[4] = { D_NORMAL, D_STUDENT, D_CHI2, D_F };
    dist_t D = { code[dist], df1, df2, 0 };
    if(dist == SD_Z) { D.a = 0; D.b = 1; }
    return D;
}

double st_pvalue(int dist, double df1, double df2, double s, int tail)
{
    dist_t D = dist_of(dist, df1, df2);
    double lo, hi;
    dm_cdf(&D, s, &lo, &hi);
    if(tail == ST_LT) return lo;
    if(tail == ST_GT) return hi;
    double p = 2 * (lo < hi ? lo : hi);
    return p > 1 ? 1 : p;
}

double st_density(int dist, double df1, double df2, double x)
{
    dist_t D = dist_of(dist, df1, df2);
    return dm_pdf(&D, x);
}

double st_quantile(int dist, double df1, double df2, double q)
{
    dist_t D = dist_of(dist, df1, df2);
    double x = 0;
    if(!dm_inverse(&D, TAIL_LE, q, &x)) return NAN;
    return x;
}

static bool whole(double v) { return v == floor(v); }
static bool count_ok(double n) { return n >= 1 && n <= 1e10 && whole(n); }

static char const *done(int dist, double df1, double df2, int tail, st_test_t *r)
{
    if(!isfinite(r->stat)) return MATHERR;
    r->p = st_pvalue(dist, df1, df2, r->stat, tail);
    return NULL;
}

char const *st_z1(double mu0, double sigma, double mean, double n, int tail, st_test_t *r)
{
    if(!(sigma > 0) || !count_ok(n)) return DOMAIN;
    r->stat = (mean - mu0) / (sigma / sqrt(n));
    return done(SD_Z, 0, 0, tail, r);
}

static bool two_sigma(st_two_t const *s)
{
    return s->sigma[0] > 0 && s->sigma[1] > 0 && count_ok(s->n[0]) && count_ok(s->n[1]);
}

static double z2_se(st_two_t const *s)
{
    return sqrt(s->sigma[0] * s->sigma[0] / s->n[0] + s->sigma[1] * s->sigma[1] / s->n[1]);
}

char const *st_z2(st_two_t const *s, int tail, st_test_t *r)
{
    if(!two_sigma(s)) return DOMAIN;
    r->stat = (s->mean[0] - s->mean[1]) / z2_se(s);
    return done(SD_Z, 0, 0, tail, r);
}

static bool prop_ok(double x, double n) { return count_ok(n) && x >= 0 && x <= n && whole(x); }

char const *st_prop1(double p0, double x, double n, int tail, st_test_t *r)
{
    if(!(p0 > 0 && p0 < 1) || !prop_ok(x, n)) return DOMAIN;
    r->phat[0] = x / n;
    r->stat = (r->phat[0] - p0) / sqrt(p0 * (1 - p0) / n);
    return done(SD_Z, 0, 0, tail, r);
}

char const *st_prop2(double x1, double n1, double x2, double n2, int tail, st_test_t *r)
{
    if(!prop_ok(x1, n1) || !prop_ok(x2, n2)) return DOMAIN;
    r->phat[0] = x1 / n1;
    r->phat[1] = x2 / n2;
    double p = r->phat[2] = (x1 + x2) / (n1 + n2);
    r->stat = (r->phat[0] - r->phat[1]) / sqrt(p * (1 - p) * (1 / n1 + 1 / n2));
    return done(SD_Z, 0, 0, tail, r);
}

static bool t_ok(double sx, double n) { return sx > 0 && count_ok(n) && n >= 2; }

char const *st_t1(double mu0, double mean, double sx, double n, int tail, st_test_t *r)
{
    if(!t_ok(sx, n)) return DOMAIN;
    r->df = n - 1;
    r->stat = (mean - mu0) / (sx / sqrt(n));
    return done(SD_T, r->df, 0, tail, r);
}

/* the standard error of the difference of two means, with its df */
static double t2_se(st_two_t const *s, bool pooled, double *df, double *sp)
{
    double n1 = s->n[0], n2 = s->n[1];
    double v1 = s->sx[0] * s->sx[0], v2 = s->sx[1] * s->sx[1];
    if(pooled) {
        *df = n1 + n2 - 2;
        *sp = sqrt(((n1 - 1) * v1 + (n2 - 1) * v2) / *df);
        return *sp * sqrt(1 / n1 + 1 / n2);
    }
    /* Welch's, with its own degrees of freedom */
    double a = v1 / n1, b = v2 / n2, c = a / (a + b);
    *df = 1 / (c * c / (n1 - 1) + (1 - c) * (1 - c) / (n2 - 1));
    return sqrt(a + b);
}

static bool two_t(st_two_t const *s) { return t_ok(s->sx[0], s->n[0]) && t_ok(s->sx[1], s->n[1]); }

char const *st_t2(st_two_t const *s, bool pooled, int tail, st_test_t *r)
{
    if(!two_t(s)) return DOMAIN;
    double se = t2_se(s, pooled, &r->df, &r->sp);
    r->stat = (s->mean[0] - s->mean[1]) / se;
    return done(SD_T, r->df, 0, tail, r);
}

char const *st_f2(st_two_t const *s, int tail, st_test_t *r)
{
    if(!two_t(s)) return DOMAIN;
    double q = s->sx[0] / s->sx[1];
    r->stat = q * q;
    return done(SD_F, s->n[0] - 1, s->n[1] - 1, tail, r);
}

/* mean-or-difference +- the critical value times se; df 0: normal */
static char const *interval(double c, double mid, double se, double df, st_int_t *r)
{
    if(!(c > 0 && c < 1)) return DOMAIN;
    double k = -st_quantile(df > 0 ? SD_T : SD_Z, df, 0, (1 - c) / 2);
    r->lo = mid - k * se;
    r->hi = mid + k * se;
    return isfinite(r->lo) && isfinite(r->hi) ? NULL : MATHERR;
}

char const *st_int_z1(double c, double sigma, double mean, double n, st_int_t *r)
{
    if(!(sigma > 0) || !count_ok(n)) return DOMAIN;
    return interval(c, mean, sigma / sqrt(n), 0, r);
}

char const *st_int_z2(double c, st_two_t const *s, st_int_t *r)
{
    if(!two_sigma(s)) return DOMAIN;
    return interval(c, s->mean[0] - s->mean[1], z2_se(s), 0, r);
}

char const *st_int_prop1(double c, double x, double n, st_int_t *r)
{
    if(!prop_ok(x, n)) return DOMAIN;
    double p = r->phat[0] = x / n;
    return interval(c, p, sqrt(p * (1 - p) / n), 0, r);
}

char const *st_int_prop2(double c, double x1, double n1, double x2, double n2, st_int_t *r)
{
    if(!prop_ok(x1, n1) || !prop_ok(x2, n2)) return DOMAIN;
    double p = r->phat[0] = x1 / n1, q = r->phat[1] = x2 / n2;
    return interval(c, p - q, sqrt(p * (1 - p) / n1 + q * (1 - q) / n2), 0, r);
}

char const *st_int_t1(double c, double mean, double sx, double n, st_int_t *r)
{
    if(!t_ok(sx, n)) return DOMAIN;
    r->df = n - 1;
    return interval(c, mean, sx / sqrt(n), r->df, r);
}

char const *st_int_t2(double c, st_two_t const *s, bool pooled, st_int_t *r)
{
    if(!two_t(s)) return DOMAIN;
    double se = t2_se(s, pooled, &r->df, &r->sp);
    return interval(c, s->mean[0] - s->mean[1], se, r->df, r);
}

char const *st_linreg(int n, double const *x, double const *y, double const *f, int tail,
                      st_linreg_t *g)
{
    double w = 0, mx = 0, my = 0;
    for(int i = 0; i < n; i++) {
        if(f[i] < 0 || !whole(f[i])) return DOMAIN;
        w += f[i];
        mx += f[i] * x[i];
        my += f[i] * y[i];
    }
    if(w < 3) return MATHERR;
    mx /= w;
    my /= w;
    double sxx = 0, syy = 0, sxy = 0;
    for(int i = 0; i < n; i++) {
        double u = x[i] - mx, v = y[i] - my;
        sxx += f[i] * u * u;
        syy += f[i] * v * v;
        sxy += f[i] * u * v;
    }
    if(!(sxx > 0) || !(syy > 0)) return MATHERR;
    g->df = w - 2;
    g->b = sxy / sxx;
    g->a = my - g->b * mx;
    g->r = sxy / sqrt(sxx * syy);
    g->r2 = g->r * g->r;
    double sse = syy - g->b * sxy;
    if(!(sse > syy * 1e-24)) return MATHERR;    /* a perfect line: t is infinite */
    g->se = sqrt(sse / g->df);
    g->t = g->b / (g->se / sqrt(sxx));
    g->p = st_pvalue(SD_T, g->df, 0, g->t, tail);
    return NULL;
}

char const *st_gof(int n, double const *obs, double const *expd, double df, double *cntrb,
                   st_test_t *r)
{
    if(!(df >= 1) || !whole(df) || df > 1e7) return DOMAIN;
    double sum = 0;
    for(int i = 0; i < n; i++) {
        if(!(obs[i] >= 0) || !(expd[i] > 0)) return DOMAIN;
        double d = obs[i] - expd[i], c = d * d / expd[i];
        if(cntrb) cntrb[i] = c;
        sum += c;
    }
    r->df = df;
    r->stat = sum;
    return done(SD_CHI2, df, 0, ST_GT, r);
}

char const *st_twoway(int rows, int cols, double const *obs, double *expd, st_test_t *r)
{
    if(rows < 2 || cols < 2) return "Dimension ERROR";
    double total = 0;
    for(int i = 0; i < rows * cols; i++) {
        if(!(obs[i] >= 0)) return DOMAIN;
        total += obs[i];
    }
    double sum = 0;
    for(int i = 0; i < rows; i++) {
        double rs = 0;
        for(int j = 0; j < cols; j++) rs += obs[i * cols + j];
        for(int j = 0; j < cols; j++) {
            double cs = 0;
            for(int k = 0; k < rows; k++) cs += obs[k * cols + j];
            double e = rs * cs / total;
            if(!(e > 0)) return MATHERR;
            double d = obs[i * cols + j] - e;
            expd[i * cols + j] = e;
            sum += d * d / e;
        }
    }
    r->df = (double)(rows - 1) * (cols - 1);
    r->stat = sum;
    return done(SD_CHI2, r->df, 0, ST_GT, r);
}

//--- ANOVA ----------------------------------------------------------------------

/* the distinct values of v[0..n-1] (at most AN_MAX), and each row's index */
#define AN_MAX 20
static int levels(int n, double const *v, unsigned char *at)
{
    double seen[AN_MAX];
    int k = 0;
    for(int i = 0; i < n; i++) {
        int j = 0;
        while(j < k && seen[j] != v[i]) j++;
        if(j == k) {
            if(k == AN_MAX) return -1;
            seen[k++] = v[i];
        }
        at[i] = j;
    }
    return k;
}

static void an_row(st_anova_t *r, char kind, double df, double ss)
{
    double *v = r->v[r->rows];
    r->kind[r->rows++] = kind;
    v[0] = df;
    v[1] = ss;
    v[2] = ss / df;
    v[3] = v[4] = 0;
}

/* The sum of squares between groups: group[i] in 0..k-1 */
static double between(int n, int k, int const *group, double const *y, double mean,
                      double *sum, int *count)
{
    memset(sum, 0, k * sizeof *sum);
    memset(count, 0, k * sizeof *count);
    for(int i = 0; i < n; i++) { sum[group[i]] += y[i]; count[group[i]]++; }
    double ss = 0;
    for(int j = 0; j < k; j++)
        if(count[j]) {
            double d = sum[j] / count[j] - mean;
            ss += count[j] * d * d;
        }
    return ss;
}

char const *st_anova(int n, double const *a, double const *b, double const *y, st_anova_t *r)
{
    char const *why = NULL;
    r->rows = 0;
    if(n < 3) return MATHERR;
    /* each row's two levels and its group; sums and counts for up to 400 cells */
    unsigned char *la = malloc(2 * n);
    if(!la) return "Memory ERROR";
    unsigned char *lb = la + n;
    double *sum = malloc(AN_MAX * AN_MAX * sizeof *sum);
    int *group = malloc((n + AN_MAX * AN_MAX) * sizeof *group), *count = group + n;
    if(!sum || !group) { why = "Memory ERROR"; goto out; }
    int ka = levels(n, a, la), kb = b ? levels(n, b, lb) : 1;
    if(ka < 0 || kb < 0) { why = DOMAIN; goto out; }
    if(ka < 2 || (b && kb < 2)) { why = MATHERR; goto out; }
    double mean = 0, total = 0;
    for(int i = 0; i < n; i++) mean += y[i];
    mean /= n;
    for(int i = 0; i < n; i++) total += (y[i] - mean) * (y[i] - mean);
    for(int i = 0; i < n; i++) group[i] = la[i];
    double ssa = between(n, ka, group, y, mean, sum, count);
    if(!b) {
        if(n - ka < 1) { why = MATHERR; goto out; }
        an_row(r, 'A', ka - 1, ssa);
        an_row(r, 'E', n - ka, total - ssa);
    }
    else {
        for(int i = 0; i < n; i++) group[i] = lb[i];
        double ssb = between(n, kb, group, y, mean, sum, count);
        for(int i = 0; i < n; i++) group[i] = la[i] * kb + lb[i];
        double cells = between(n, ka * kb, group, y, mean, sum, count);
        /* every cell must hold the same number of values */
        int each = count[0];
        for(int j = 0; j < ka * kb; j++)
            if(count[j] != each || !each) { why = DOMAIN; goto out; }
        double ab = cells - ssa - ssb;
        an_row(r, 'A', ka - 1, ssa);
        an_row(r, 'B', kb - 1, ssb);
        if(each > 1) {
            an_row(r, 'X', (ka - 1) * (kb - 1), ab);
            an_row(r, 'E', n - ka * kb, total - cells);
        }
        else an_row(r, 'E', (ka - 1) * (kb - 1), total - ssa - ssb);
    }
    double *err = r->v[r->rows - 1];
    if(!(err[1] > total * 1e-13)) { why = MATHERR; goto out; }
    for(int i = 0; i + 1 < r->rows; i++) {
        double *v = r->v[i];
        v[3] = v[2] / err[2];
        v[4] = st_pvalue(SD_F, v[0], err[0], v[3], ST_GT);
    }
out:
    free(group);
    free(sum);
    free(la);
    return why;
}

//--- CG100+: expected counts from a model ------------------------------------------

char const *st_gof_model(gof_model_t const *m, double const *obs, gof_fit_t *r)
{
    int k = m->k;
    if(k < 2) return "Not Enough Elements";
    if(k > GM_MAX) return DOMAIN;
    double total = 0, sum_x = 0;
    for(int i = 0; i < k; i++) {
        if(!(obs[i] >= 0)) return DOMAIN;
        total += obs[i];
        sum_x += obs[i] * (m->first + i);     /* an open cell counts at its end */
    }
    if(!(total > 0)) return MATHERR;
    bool counted = m->model == GM_BINOMIAL || m->model == GM_POISSON;
    dist_t D = { D_POISSON, 0, 0, 0 };
    r->param = 0;
    if(counted) {
        double N = m->trials;
        if(m->first < 0) return DOMAIN;
        if(m->model == GM_BINOMIAL) {
            if(!count_ok(N) || N > 1e5 || m->first + k - 1 > N) return DOMAIN;
            r->param = m->estimate ? sum_x / total / N : m->param;
            if(!(r->param > 0 && r->param < 1)) return DOMAIN;
            D.d = D_BINOMIAL; D.a = N; D.b = r->param;
        }
        else {
            r->param = m->estimate ? sum_x / total : m->param;
            if(!(r->param > 0 && r->param <= 1e4)) return DOMAIN;
            D.a = r->param;
        }
    }
    double parts = 0;
    if(m->model == GM_RATIO) {
        for(int i = 0; i < k; i++) {
            if(!(m->ratio[i] > 0)) return DOMAIN;
            parts += m->ratio[i];
        }
    }
    for(int i = 0; i < k; i++) {
        double p;
        if(m->model == GM_UNIFORM) p = 1.0 / k;
        else if(m->model == GM_RATIO) p = m->ratio[i] / parts;
        else {
            /* the end cells take the rest of the distribution */
            int x = m->first + i;
            p = i == 0 ? dm_prob(&D, TAIL_LE, x, 0)
              : i == k - 1 ? dm_prob(&D, TAIL_GE, x, 0) : dm_pdf(&D, x);
        }
        r->from[i] = r->to[i] = i;
        r->obs[i] = obs[i];
        r->exp[i] = total * p;
    }
    int cells = k;
    r->pooled = false;
    /* A-level's pooling: while a count is under 5, join the first such cell
       to the smaller of its neighbours (at an end, to the only one) */
    while(m->pool && cells > 1) {
        int i = 0;
        while(i < cells && r->exp[i] >= 5 - 1e-9) i++;
        if(i == cells) break;
        /* the smallest of the short cells first, so tails grow inwards */
        for(int j = i + 1; j < cells; j++) if(r->exp[j] < r->exp[i]) i = j;
        int j = i == 0 ? 1 : i == cells - 1 ? i - 1 : r->exp[i - 1] <= r->exp[i + 1] ? i - 1 : i + 1;
        int a = i < j ? i : j;
        r->obs[a] += r->obs[a + 1];
        r->exp[a] += r->exp[a + 1];
        r->to[a] = r->to[a + 1];
        for(int q = a + 1; q < cells - 1; q++) {
            r->obs[q] = r->obs[q + 1];
            r->exp[q] = r->exp[q + 1];
            r->from[q] = r->from[q + 1];
            r->to[q] = r->to[q + 1];
        }
        cells--;
        r->pooled = true;
    }
    r->cells = cells;
    r->total = total;
    r->df = cells - 1 - (counted && m->estimate ? 1 : 0);
    if(r->df < 1) return "Not Enough Elements";
    r->chi2 = 0;
    r->small = false;
    for(int i = 0; i < cells; i++) {
        if(!(r->exp[i] > 0)) return MATHERR;
        if(r->exp[i] < 5 - 1e-9) r->small = true;
        double d = r->obs[i] - r->exp[i];
        r->cntrb[i] = d * d / r->exp[i];
        r->chi2 += r->cntrb[i];
    }
    r->p = st_pvalue(SD_CHI2, r->df, 0, r->chi2, ST_GT);
    return NULL;
}
