/* CG100+ Distribution: the probability maths, in double precision.
   The functions are compiled once, in distmath.c (DM_IMPLEMENTATION), for
   the Distribution app, Statistics and the Catalog commands. Uses only exp, log, sqrt,
   floor, ceil, fabs from the maths library: lgamma, erfc, log1p and expm1
   are done here.

   Binomial, Poisson and hypergeometric point probabilities use Loader's
   saddle-point form (accurate for large counts, unlike differences of
   log-gammas); cumulative values use the regularised incomplete gamma and
   beta functions (series / Lentz continued fractions), so both tails are
   computed directly rather than as 1 - (the other one). */
#ifndef DISTMATH_H
#define DISTMATH_H

#include <math.h>
#include <stdbool.h>

#define DM_PI     3.14159265358979323846
#define DM_LN2PI  1.83787706640934548356
#define DM_EPS    1e-16
#define DM_TINY   1e-300
#define DM_ITMAX  200000

enum { D_BINOMIAL, D_NORMAL, D_POISSON, D_GEOMETRIC, D_HYPER, D_STUDENT, D_CHI2, D_F, D_COUNT };
/* (TAIL_LT, TAIL_GT: CG100+'s strict tails of a discrete distribution, Binomial's
   "fewer than" and "more than") */
enum { TAIL_LE, TAIL_RANGE, TAIL_GE, TAIL_EQ, TAIL_LT, TAIL_GT };

/* Parameters: binomial n, p; normal mu, sigma; Poisson lambda; geometric p;
   hypergeometric n, M, N; t df; chi2 df; F n:df, d:df */
typedef struct { int d; double a, b, c; } dist_t;

double dm_log1p(double x);
void dm_gamma_pq(double a, double x, double *lo, double *hi);
void dm_norm_pq(double z, double *lo, double *hi);
bool dm_discrete(int d);
bool dm_valid(dist_t const *D);
void dm_support(dist_t const *D, double *lo, double *hi);
double dm_pdf(dist_t const *D, double x);
void dm_cdf(dist_t const *D, double x, double *lo, double *hi);
double dm_prob(dist_t const *D, int tail, double x1, double x2);
bool dm_inverse(dist_t const *D, int tail, double p, double *x);
bool dm_is_int(double v);

/* The OS's limits: 0 accepted, DM_DOMAIN "Out of Domain", DM_INTEGER
   "Input value must be integer" (see dm_domain) */
enum { DM_OK, DM_DOMAIN, DM_INTEGER };
int dm_domain(dist_t const *D);
bool dm_central(dist_t const *D, double p, double *h);

#endif

#if defined(DM_IMPLEMENTATION) && !defined(DISTMATH_BODIES)
#define DISTMATH_BODIES

double dm_log1p(double x)
{
    if(fabs(x) > 0.4) return log(1 + x);
    double r = x / (2 + x), r2 = r * r, t = r, s = r;
    for(int k = 3; k < 60; k += 2) {
        t *= r2;
        double u = s + t / k;
        if(u == s) break;
        s = u;
    }
    return 2 * s;
}

static double dm_expm1(double x)
{
    if(fabs(x) > 0.4) return exp(x) - 1;
    double t = x, s = x;
    for(int k = 2; k < 40; k++) {
        t *= x / k;
        if(s + t == s) break;
        s += t;
    }
    return s;
}

/* log gamma, x > 0: Stirling's series from x >= 10 */
static double dm_lgamma(double x)
{
    double shift = 1;
    while(x < 10) { shift *= x; x += 1; }
    double z = 1 / (x * x);
    double s = (1.0 / 12 - z * (1.0 / 360 - z * (1.0 / 1260 - z * (1.0 / 1680
        - z * (1.0 / 1188 - z * (691.0 / 360360 - z / 156)))))) / x;
    return (x - 0.5) * log(x) - x + 0.5 * DM_LN2PI + s - log(shift);
}

/* log(n!) - Stirling's approximation of it */
static double dm_stirlerr(double n)
{
    if(n <= 15)
        return dm_lgamma(n + 1) - (n + 0.5) * log(n) + n - 0.5 * DM_LN2PI;
    double z = 1 / (n * n);
    return (1.0 / 12 - z * (1.0 / 360 - z * (1.0 / 1260 - z * (1.0 / 1680 - z / 1188)))) / n;
}

/* x log(x/np) + np - x, without cancellation near x = np */
static double dm_bd0(double x, double np)
{
    if(fabs(x - np) < 0.1 * (x + np)) {
        double v = (x - np) / (x + np), s = (x - np) * v, ej = 2 * x * v, v2 = v * v;
        for(int j = 1; j < 1000; j++) {
            ej *= v2;
            double s1 = s + ej / (2 * j + 1);
            if(s1 == s) return s1;
            s = s1;
        }
        return s;
    }
    return x * log(x / np) + np - x;
}

static double dm_binom_pmf(double k, double n, double p)
{
    if(k < 0 || k > n || k != floor(k)) return 0;
    double q = 1 - p;
    if(p <= 0) return k == 0 ? 1 : 0;
    if(q <= 0) return k == n ? 1 : 0;
    if(n == 0) return 1;
    if(k == 0) return exp(n * dm_log1p(-p));
    if(k == n) return exp(n * log(p));
    double lc = dm_stirlerr(n) - dm_stirlerr(k) - dm_stirlerr(n - k)
              - dm_bd0(k, n * p) - dm_bd0(n - k, n * q);
    return exp(lc) * sqrt(n / (2 * DM_PI * k * (n - k)));
}

static double dm_pois_pmf(double k, double lam)
{
    if(k < 0 || k != floor(k)) return 0;
    if(lam <= 0) return k == 0 ? 1 : 0;
    if(k == 0) return exp(-lam);
    return exp(-dm_stirlerr(k) - dm_bd0(k, lam)) / sqrt(2 * DM_PI * k);
}

/* Regularised incomplete gamma: *lo = P(a, x), *hi = Q(a, x) */
void dm_gamma_pq(double a, double x, double *lo, double *hi)
{
    if(x <= 0) { *lo = 0; *hi = 1; return; }
    double pre = exp(a * log(x) - x - dm_lgamma(a));
    if(x < a + 1) {
        double ap = a, del = 1 / a, sum = del;
        for(int i = 0; i < DM_ITMAX; i++) {
            ap += 1;
            del *= x / ap;
            sum += del;
            if(fabs(del) < fabs(sum) * DM_EPS) break;
        }
        *lo = sum * pre; *hi = 1 - *lo;
    }
    else {
        double b = x + 1 - a, c = 1 / DM_TINY, d = 1 / b, h = d;
        for(int i = 1; i < DM_ITMAX; i++) {
            double an = -(double)i * (i - a);
            b += 2;
            d = an * d + b; if(fabs(d) < DM_TINY) d = DM_TINY;
            c = b + an / c; if(fabs(c) < DM_TINY) c = DM_TINY;
            d = 1 / d;
            double del = d * c;
            h *= del;
            if(fabs(del - 1) < DM_EPS * 4) break;     /* 1 +- 1 ulp */
        }
        *hi = h * pre; *lo = 1 - *hi;
    }
}

static double dm_betacf(double a, double b, double x)
{
    double qab = a + b, qap = a + 1, qam = a - 1, c = 1, d = 1 - qab * x / qap;
    if(fabs(d) < DM_TINY) d = DM_TINY;
    d = 1 / d;
    double h = d;
    for(int m = 1; m < DM_ITMAX; m++) {
        int m2 = 2 * m;
        double aa = m * (b - m) * x / ((qam + m2) * (a + m2));
        d = 1 + aa * d; if(fabs(d) < DM_TINY) d = DM_TINY;
        c = 1 + aa / c; if(fabs(c) < DM_TINY) c = DM_TINY;
        d = 1 / d;
        h *= d * c;
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2));
        d = 1 + aa * d; if(fabs(d) < DM_TINY) d = DM_TINY;
        c = 1 + aa / c; if(fabs(c) < DM_TINY) c = DM_TINY;
        d = 1 / d;
        double del = d * c;
        h *= del;
        if(fabs(del - 1) < DM_EPS * 4) break;     /* 1 +- 1 ulp */
    }
    return h;
}

/* log of x^a y^b / B(a, b), y = 1 - x; accurate for large a, b */
static double dm_lbeta_kernel(double a, double b, double x, double y)
{
    if(a >= 10 && b >= 10) {
        double n = a + b;
        return 0.5 * log(a * b / (2 * DM_PI * n)) + dm_stirlerr(n) - dm_stirlerr(a)
             - dm_stirlerr(b) - dm_bd0(a, n * x) - dm_bd0(b, n * y);
    }
    return dm_lgamma(a + b) - dm_lgamma(a) - dm_lgamma(b) + a * log(x) + b * log(y);
}

/* Regularised incomplete beta: *lo = I_x(a, b), *hi = 1 - it. y = 1 - x is
   passed in so that it keeps its precision when x is close to 1. */
static void dm_beta_pq(double a, double b, double x, double y, double *lo, double *hi)
{
    if(x <= 0) { *lo = 0; *hi = 1; return; }
    if(y <= 0) { *lo = 1; *hi = 0; return; }
    double bt = exp(dm_lbeta_kernel(a, b, x, y));
    if(x < (a + 1) / (a + b + 2)) {
        *lo = bt * dm_betacf(a, b, x) / a; *hi = 1 - *lo;
    }
    else {
        *hi = bt * dm_betacf(b, a, y) / b; *lo = 1 - *hi;
    }
}

/* Standard normal: *lo = P(Z <= z), *hi = P(Z >= z) */
void dm_norm_pq(double z, double *lo, double *hi)
{
    double p, q;
    dm_gamma_pq(0.5, z * z / 2, &p, &q);
    double far = q / 2, near = 0.5 + p / 2;
    if(z >= 0) { *lo = near; *hi = far; }
    else       { *lo = far; *hi = near; }
}

bool dm_discrete(int d)
{
    return d == D_BINOMIAL || d == D_POISSON || d == D_GEOMETRIC || d == D_HYPER;
}

bool dm_is_int(double v) { return v == floor(v); }

/* Are the parameters acceptable? */
bool dm_valid(dist_t const *D)
{
    double a = D->a, b = D->b, c = D->c;
    switch(D->d) {
    case D_BINOMIAL:  return dm_is_int(a) && a >= 0 && a <= 1e9 && b >= 0 && b <= 1;
    case D_NORMAL:    return b > 0 && fabs(a) < 1e99 && b < 1e99;
    case D_POISSON:   return a > 0 && a <= 1e7;
    case D_GEOMETRIC: return a > 0 && a <= 1;
    case D_HYPER:     return dm_is_int(a) && dm_is_int(b) && dm_is_int(c) && a >= 0 && b >= 0
                          && c >= 1 && a <= c && b <= c && c <= 1e9;
    case D_STUDENT:
    case D_CHI2:      return a > 0 && a <= 1e7;
    case D_F:         return a > 0 && b > 0 && a <= 1e7 && b <= 1e7;
    }
    return false;
}

/* The OS's limits (manual, Precision and Input Ranges), on top of the
   definitions' own: 0 accepted, DM_DOMAIN "Out of Domain", DM_INTEGER
   "Input value must be integer". df is also held to 1e10 here (the manual
   allows 1e16 for chi-squared): beyond that the sums above lose their digits. */
int dm_domain(dist_t const *D)
{
    double a = D->a, b = D->b, c = D->c;
    bool bad = false;
    if((D->d == D_BINOMIAL && !dm_is_int(a)) || (D->d == D_HYPER && !(dm_is_int(a) && dm_is_int(b)
       && dm_is_int(c))) || (D->d == D_CHI2 && !dm_is_int(a))
       || (D->d == D_F && !(dm_is_int(a) && dm_is_int(b)))) return DM_INTEGER;
    switch(D->d) {
    case D_BINOMIAL:  bad = a >= 100000 || (b > 0 && b <= 0.00001) || (b >= 0.99999 && b < 1); break;
    case D_NORMAL:    bad = fabs(a) >= 1e10 || (a != 0 && fabs(a) <= 1e-10) || b >= 1e10; break;
    case D_POISSON:   bad = a >= 1000; break;
    case D_GEOMETRIC: bad = a <= 0.00001 || (a >= 0.99999 && a < 1); break;
    case D_HYPER:     bad = a >= 201 || b >= 100000 || c >= 100000; break;
    case D_CHI2:      bad = a > 1e10; break;
    case D_F:         bad = a >= 2000001 || b >= 2000001; break;
    }
    if(!bad) {
        dist_t E = *D;
        /* dm_valid's own limit for chi-squared is lower than the OS's */
        if(E.d == D_CHI2 && E.a > 1e7) E.a = 1e7;
        bad = !dm_valid(&E);
    }
    return bad ? DM_DOMAIN : DM_OK;
}

/* The support of a discrete distribution (hi = 1e300: unbounded) */
void dm_support(dist_t const *D, double *lo, double *hi)
{
    *lo = 0; *hi = 1e300;
    if(D->d == D_BINOMIAL) *hi = D->a;
    if(D->d == D_GEOMETRIC) { *lo = 1; if(D->a >= 1) *hi = 1; }
    if(D->d == D_HYPER) {
        double n = D->a, M = D->b, N = D->c;
        *lo = n + M - N > 0 ? n + M - N : 0;
        *hi = n < M ? n : M;
    }
}

/* Density (continuous) or point probability (discrete) */
double dm_pdf(dist_t const *D, double x)
{
    double a = D->a, b = D->b, c = D->c;
    switch(D->d) {
    case D_BINOMIAL: return dm_binom_pmf(x, a, b);
    case D_POISSON:  return dm_pois_pmf(x, a);
    case D_GEOMETRIC:
        if(x < 1 || !dm_is_int(x)) return 0;
        if(a >= 1) return x == 1 ? 1 : 0;
        return a * exp((x - 1) * dm_log1p(-a));
    case D_HYPER: {
        /* n drawn from N with M marked */
        double lo, hi;
        dm_support(D, &lo, &hi);
        if(x < lo || x > hi || !dm_is_int(x)) return 0;
        if(a == 0) return 1;
        if(a == c) return 1;
        double p = a / c;
        return dm_binom_pmf(x, b, p) * dm_binom_pmf(a - x, c - b, p) / dm_binom_pmf(a, c, p);
    }
    case D_NORMAL: {
        double z = (x - a) / b;
        return exp(-z * z / 2) / (b * sqrt(2 * DM_PI));
    }
    case D_STUDENT:
        return exp(dm_lgamma((a + 1) / 2) - dm_lgamma(a / 2) - (a + 1) / 2 * dm_log1p(x * x / a))
             / sqrt(a * DM_PI);
    case D_CHI2:
        if(x < 0) return 0;
        if(x == 0) return a < 2 ? 1e300 : a == 2 ? 0.5 : 0;
        return exp((a / 2 - 1) * log(x) - x / 2 - a / 2 * log(2.0) - dm_lgamma(a / 2));
    case D_F:
        if(x < 0) return 0;
        if(x == 0) return a < 2 ? 1e300 : a == 2 ? 1 : 0;
        return exp(a / 2 * log(a / b) + (a / 2 - 1) * log(x) - (a + b) / 2 * dm_log1p(a * x / b)
             - dm_lgamma(a / 2) - dm_lgamma(b / 2) + dm_lgamma((a + b) / 2));
    }
    return 0;
}

/* *lo = P(X <= x), *hi: continuous P(X >= x), discrete P(X > x) */
void dm_cdf(dist_t const *D, double x, double *lo, double *hi)
{
    double a = D->a, b = D->b;
    if(dm_discrete(D->d)) {
        double s0, s1, k = floor(x);
        dm_support(D, &s0, &s1);
        if(k < s0) { *lo = 0; *hi = 1; return; }
        if(k >= s1) { *lo = 1; *hi = 0; return; }
        switch(D->d) {
        case D_BINOMIAL:
            if(b <= 0) { *lo = 1; *hi = 0; return; }
            if(b >= 1) { *lo = 0; *hi = 1; return; }
            dm_beta_pq(a - k, k + 1, 1 - b, b, lo, hi);
            return;
        case D_POISSON:
            dm_gamma_pq(k + 1, a, hi, lo);
            return;
        case D_GEOMETRIC: {
            double l = k * dm_log1p(-a);
            *lo = -dm_expm1(l); *hi = exp(l);
            return;
        }
        default: {
            /* hypergeometric: add up the side that does not hold the mode,
               away from x until the terms stop mattering */
            double mode = floor((a + 1) * (b + 1) / (D->c + 2));
            bool below = k < mode;
            double j = below ? k : k + 1, sum = 0, t = dm_pdf(D, j);
            double n = a, M = b, N = D->c;
            for(long i = 0; i < 20000000L && j >= s0 && j <= s1; i++) {
                sum += t;
                if(t < sum * 1e-18) break;
                if(below) {
                    t *= j * (N - M - n + j) / ((M - j + 1) * (n - j + 1));
                    j -= 1;
                }
                else {
                    t *= (M - j) * (n - j) / ((j + 1) * (N - M - n + j + 1));
                    j += 1;
                }
            }
            if(sum > 1) sum = 1;
            if(below) { *lo = sum; *hi = 1 - sum; }
            else      { *hi = sum; *lo = 1 - sum; }
            return;
        }
        }
    }
    switch(D->d) {
    case D_NORMAL:
        dm_norm_pq((x - a) / b, lo, hi);
        return;
    case D_STUDENT: {
        double t2 = x * x, p, q;
        dm_beta_pq(a / 2, 0.5, a / (a + t2), t2 / (a + t2), &p, &q);
        double far = p / 2, near = 0.5 + q / 2;
        if(x >= 0) { *lo = near; *hi = far; }
        else       { *lo = far; *hi = near; }
        return;
    }
    case D_CHI2:
        if(x <= 0) { *lo = 0; *hi = 1; return; }
        dm_gamma_pq(a / 2, x / 2, lo, hi);
        return;
    case D_F:
        if(x <= 0) { *lo = 0; *hi = 1; return; }
        dm_beta_pq(a / 2, b / 2, a * x / (a * x + b), b / (a * x + b), lo, hi);
        return;
    }
    *lo = 0; *hi = 0;
}

/* The probability a tail asks for. x1 is x (or Lower), x2 Upper. */
double dm_prob(dist_t const *D, int tail, double x1, double x2)
{
    double l1, h1, l2, h2;
    if(tail == TAIL_EQ) return dm_pdf(D, x1);
    /* whole numbers: X<10 is X<=9, X>12 is X>=13 */
    if(tail == TAIL_LT) return dm_prob(D, TAIL_LE, ceil(x1) - 1, 0);
    if(tail == TAIL_GT) return dm_prob(D, TAIL_GE, floor(x1) + 1, 0);
    if(tail == TAIL_LE) { dm_cdf(D, x1, &l1, &h1); return l1; }
    if(tail == TAIL_GE) {
        if(dm_discrete(D->d)) { dm_cdf(D, ceil(x1) - 1, &l1, &h1); return h1; }
        dm_cdf(D, x1, &l1, &h1);
        return h1;
    }
    if(dm_discrete(D->d)) {
        double k0 = ceil(x1), k1 = floor(x2);
        if(k1 < k0) return 0;
        if(k1 == k0) return dm_pdf(D, k0);
        dm_cdf(D, k0 - 1, &l1, &h1);
        dm_cdf(D, k1, &l2, &h2);
    }
    else {
        if(x2 < x1) return 0;
        dm_cdf(D, x1, &l1, &h1);
        dm_cdf(D, x2, &l2, &h2);
    }
    /* subtract on the side where the numbers are small */
    double r = l1 > 0.5 ? h1 - h2 : l2 - l1;
    return r < 0 ? 0 : r;
}

/* Normal's central inverse: the half-width h with P(mu - h <= X <= mu + h) = p
   (measured: mu 50, sigma 4, p 0.5 gives 47.3020409.. to 52.697959..) */
bool dm_central(dist_t const *D, double p, double *h)
{
    if(D->d != D_NORMAL || !(p >= 0 && p < 1)) return false;
    if(p == 0) { *h = 0; return true; }
    dist_t S = { D_NORMAL, 0, 1, 0 };
    double z;
    if(!dm_inverse(&S, TAIL_GE, (1 - p) / 2, &z)) return false;
    *h = z * D->b;
    return true;
}

/* Inverse, for the X<= and X>= tails. Continuous: the x with that
   probability. Discrete, as Casio's inverse: for X<= the smallest x with
   P(X <= x) >= p; for X>= the largest x with P(X >= x) >= p.
   false: no answer (p out of range). */
bool dm_inverse(dist_t const *D, int tail, double p, double *x)
{
    if(!(p >= 0 && p <= 1) || (tail != TAIL_LE && tail != TAIL_GE)) return false;
    bool disc = dm_discrete(D->d);
    if(disc) {
        double s0, s1;
        dm_support(D, &s0, &s1);
        if(p <= 0) { *x = tail == TAIL_LE ? s0 : s1; return *x < 1e300; }
        if(p >= 1) { *x = tail == TAIL_LE ? s1 : s0; return *x < 1e300; }
        /* allow for rounding in a probability typed to 10 digits */
        double want = p * (1 - 1e-11);
        double lo = s0, hi = s1;
        if(hi >= 1e300) {
            hi = s0 + 1;
            for(int i = 0; i < 80; i++) {
                if(tail == TAIL_LE ? dm_prob(D, TAIL_LE, hi, 0) >= want
                                   : dm_prob(D, TAIL_GE, hi, 0) < want) break;
                hi = s0 + (hi - s0) * 2;
            }
        }
        while(lo < hi) {
            if(tail == TAIL_LE) {
                double m = floor((lo + hi) / 2);
                if(dm_prob(D, TAIL_LE, m, 0) >= want) hi = m; else lo = m + 1;
            }
            else {
                double m = ceil((lo + hi) / 2);
                if(dm_prob(D, TAIL_GE, m, 0) >= want) lo = m; else hi = m - 1;
            }
        }
        *x = lo;
        return true;
    }
    if(p <= 0 || p >= 1) return false;
    /* work with the probability below x, from whichever side is small */
    bool upper = (tail == TAIL_GE);
    if(p > 0.5) { p = 1 - p; upper = !upper; }
    double lo = -1, hi = 1;
    if(D->d == D_NORMAL) { lo = -40; hi = 40; }
    if(D->d == D_CHI2 || D->d == D_F) lo = 0;
    dist_t S = *D;
    if(D->d == D_NORMAL) { S.a = 0; S.b = 1; }
    for(int i = 0; i < 1100; i++) {
        double l, h;
        dm_cdf(&S, hi, &l, &h);
        if(upper ? h < p : l > p) break;
        hi *= 2;
    }
    if(D->d == D_STUDENT)
        for(int i = 0; i < 1100; i++) {
            double l, h;
            dm_cdf(&S, lo, &l, &h);
            if(upper ? h > p : l < p) break;
            lo *= 2;
        }
    for(int i = 0; i < 1200; i++) {
        double m = lo + (hi - lo) / 2, l, h;
        if(m <= lo || m >= hi) break;
        dm_cdf(&S, m, &l, &h);
        bool below = upper ? h > p : l < p;     /* the answer is above m */
        if(below) lo = m; else hi = m;
        if(hi - lo <= 1e-15 * fabs(m)) break;
        /* an answer of 0 (the middle of Normal or t) needs no more */
        if((D->d == D_NORMAL || D->d == D_STUDENT) && hi - lo < 1e-14) break;
    }
    double r = lo + (hi - lo) / 2;
    if((D->d == D_NORMAL || D->d == D_STUDENT) && fabs(r) < 1e-13) r = 0;
    *x = D->d == D_NORMAL ? D->a + D->b * r : r;
    return fabs(*x) <= 1e99;        /* beyond the calculator's range: no answer */
}

#endif
