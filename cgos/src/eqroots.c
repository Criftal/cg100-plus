/* CG100+: polynomial roots and linear systems for the Equation app.

   Exact where Casio is exact. With rational coefficients the polynomial is
   scaled to whole numbers and exact factors are pulled out of it: a root
   (or a pair of roots) found numerically is rounded to a small fraction
   (x - r, or x^2 - s x + t) and kept only if that factor divides with no
   remainder at all, as often as it divides (a repeated root keeps its count
   and full accuracy). Roots of the derivatives catch what the rounding
   misses. Quadratics give (-b +- sqrt(D)) / 2a as rational + k sqrt(s).
   Anything left over, and every case where 64 bits are not enough, is given
   as doubles. tests/eqroots_test.py checks all of this against NumPy. */
#include "equation.h"

#include <math.h>
#include <string.h>

//--- Rationals that notice overflow --------------------------------------------

typedef struct { int64_t p, q; } rat_t;

static bool bad;            /* a rational result did not fit */

static int64_t igcd(int64_t a, int64_t b)
{
    if(a < 0) a = -a;
    if(b < 0) b = -b;
    while(b) { int64_t t = a % b; a = b; b = t; }
    return a;
}

static int64_t imul(int64_t a, int64_t b)
{
    int64_t r;
    if(__builtin_mul_overflow(a, b, &r) || r == INT64_MIN) { bad = true; return 0; }
    return r;
}

static int64_t iadd(int64_t a, int64_t b)
{
    int64_t r;
    if(__builtin_add_overflow(a, b, &r) || r == INT64_MIN) { bad = true; return 0; }
    return r;
}

static rat_t rmake(int64_t p, int64_t q)
{
    rat_t r = { 0, 1 };
    if(!q) { bad = true; return r; }
    if(q < 0) { p = -p; q = -q; }
    int64_t g = igcd(p, q);
    if(g > 1) { p /= g; q /= g; }
    r.p = p; r.q = q;
    return r;
}

static rat_t radd(rat_t a, rat_t b)
{
    int64_t g = igcd(a.q, b.q);
    return rmake(iadd(imul(a.p, b.q / g), imul(b.p, a.q / g)), imul(a.q / g, b.q));
}

static rat_t rneg(rat_t a) { a.p = -a.p; return a; }
static rat_t rsub(rat_t a, rat_t b) { return radd(a, rneg(b)); }

static rat_t rmulr(rat_t a, rat_t b)
{
    int64_t g1 = igcd(a.p, b.q), g2 = igcd(b.p, a.q);
    if(g1 < 1) g1 = 1;
    if(g2 < 1) g2 = 1;
    return rmake(imul(a.p / g1, b.p / g2), imul(a.q / g2, b.q / g1));
}

static rat_t rdivr(rat_t a, rat_t b)
{
    if(!b.p) { bad = true; return a; }
    rat_t i = { b.p < 0 ? -b.q : b.q, b.p < 0 ? -b.p : b.p };
    return rmulr(a, i);
}

static double rd(rat_t a) { return (double)a.p / (double)a.q; }

/* x as a fraction with a denominator up to maxq, within rel of x */
static bool rationalise(double x, double rel, int64_t maxq, rat_t *out)
{
    if(!(fabs(x) < 1e13)) return false;
    double v = fabs(x), tol = rel * (v > 1 ? v : 1);
    int64_t h0 = 0, k0 = 1, h1 = 1, k1 = 0;
    double t = v;
    for(int i = 0; i < 40; i++) {
        double a = floor(t);
        if(a > 1e13) break;
        int64_t ai = (int64_t)a;
        if(k1 && (double)ai * (double)k1 + (double)k0 > (double)maxq) break;
        int64_t h2 = ai * h1 + h0, k2 = ai * k1 + k0;
        h0 = h1; k0 = k1; h1 = h2; k1 = k2;
        if(fabs((double)h1 / (double)k1 - v) <= tol) {
            out->p = x < 0 ? -h1 : h1;
            out->q = k1;
            return true;
        }
        if(t - a < 1e-15) break;
        t = 1 / (t - a);
    }
    return false;
}

//--- Values ----------------------------------------------------------------------

value_t eq_number(double d)
{
    value_t v;
    memset(&v, 0, sizeof v);
    v.d = d;
    return v;
}

static value_t vrat(rat_t r)
{
    value_t v = eq_number(rd(r));
    v.exact = true;
    if(r.p) {
        v.n = 1;
        v.t[0].p = r.p; v.t[0].q = r.q; v.t[0].s = 1; v.t[0].pi = 0;
    }
    return v;
}

value_t eq_rational(long long p, long long q) { return vrat(rmake(p, q)); }

/* a + w sqrt(s) (w may be negative; s square-free) */
static value_t vsurd(rat_t a, rat_t w, int64_t s)
{
    double d = rd(a) + rd(w) * sqrt((double)s);
    if(s == 1) {
        bad = false;
        rat_t r = radd(a, w);
        if(bad) { bad = false; return eq_number(d); }
        value_t v = vrat(r);
        v.d = d;
        return v;
    }
    if(s > 2000000000LL || !w.p) return w.p ? eq_number(d) : vrat(a);
    value_t v = vrat(a);
    v.t[v.n].p = w.p; v.t[v.n].q = w.q; v.t[v.n].s = (int32_t)s; v.t[v.n].pi = 0;
    v.n++;
    v.d = d;
    return v;
}

/* The coefficient as a fraction; decimals typed as 0.1 count */
static bool as_rat(value_t v, rat_t *r)
{
    if(v.exact) {
        if(v.n == 0) { r->p = 0; r->q = 1; return true; }
        if(v.n == 1 && v.t[0].s == 1 && !v.t[0].pi) { r->p = v.t[0].p; r->q = v.t[0].q; return true; }
        return false;
    }
    if(v.im) return false;
    if(v.d == 0) { r->p = 0; r->q = 1; return true; }
    if(fabs(v.d) < 1e-9) return false;
    /* a typed decimal: up to 9 places */
    double scale = 1;
    for(int k = 0; k <= 9; k++, scale *= 10) {
        double s = v.d * scale, w = floor(s + 0.5);
        if(fabs(w) < 1e15 && fabs(s - w) <= 4e-16 * fabs(s)) {
            *r = rmake((int64_t)w, (int64_t)scale);
            return true;
        }
    }
    /* or a worked-out fraction such as 1/7.0. The small denominator keeps
       irrational numbers (sin 1) from passing as fractions */
    return rationalise(v.d, 4e-16, 100000, r);
}

/* sqrt(m) = k sqrt(s) with s square-free, for 0 <= m <= 4e12 */
static bool split_root(int64_t m, int64_t *k, int64_t *s)
{
    if(m < 0) return false;
    int64_t whole = (int64_t)llround(sqrt((double)m));
    if(whole < 3000000000LL && whole * whole == m) { *k = whole; *s = 1; return true; }
    if(m > 4000000000000LL) return false;
    int64_t kk = 1;
    for(int64_t f = 2; f * f <= m; f += (f == 2 ? 1 : 2))
        while(m % (f * f) == 0) { m /= f * f; kk *= f; }
    *k = kk; *s = m;
    return true;
}

//--- Numeric roots -----------------------------------------------------------------

typedef struct { double re, im; } cx_t;

static cx_t cmul(cx_t a, cx_t b) { cx_t r = { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; return r; }
static cx_t csub(cx_t a, cx_t b) { cx_t r = { a.re - b.re, a.im - b.im }; return r; }
static cx_t cadd(cx_t a, cx_t b) { cx_t r = { a.re + b.re, a.im + b.im }; return r; }
static cx_t cdivx(cx_t a, cx_t b)
{
    cx_t r;
    if(fabs(b.re) >= fabs(b.im)) {
        double t = b.im / b.re, d = b.re + b.im * t;
        r.re = (a.re + a.im * t) / d; r.im = (a.im - a.re * t) / d;
    }
    else {
        double t = b.re / b.im, d = b.re * t + b.im;
        r.re = (a.re * t + a.im) / d; r.im = (a.im * t - a.re) / d;
    }
    return r;
}
static double cmag(cx_t a) { return hypot(a.re, a.im); }

/* p(z) and p'(z) */
static void ceval(double const *c, int n, cx_t z, cx_t *p, cx_t *dp)
{
    cx_t v = { c[0], 0 }, d = { 0, 0 };
    for(int i = 1; i <= n; i++) {
        d = cadd(cmul(d, z), v);
        v = cmul(v, z);
        v.re += c[i];
    }
    *p = v; *dp = d;
}

/* All n roots of c[0] z^n + ... + c[n] (c[0] != 0), Aberth's iteration */
static void aberth(double const *c, int n, cx_t *z)
{
    int zeros = 0;
    while(n - zeros > 0 && c[n - zeros] == 0) { z[n - 1 - zeros].re = z[n - 1 - zeros].im = 0; zeros++; }
    n -= zeros;
    if(n == 0) return;
    double radius = 0;
    for(int i = 1; i <= n; i++) {
        double t = pow(fabs(c[i] / c[0]), 1.0 / i);
        if(t > radius) radius = t;
    }
    if(!(radius > 0)) radius = 1;
    for(int i = 0; i < n; i++) {
        double a = 2 * 3.14159265358979323846 * i / n + 0.4;
        z[i].re = radius * cos(a); z[i].im = radius * sin(a);
    }
    for(int it = 0; it < 400; it++) {
        double worst = 0;
        for(int i = 0; i < n; i++) {
            cx_t p, dp;
            ceval(c, n, z[i], &p, &dp);
            if(p.re == 0 && p.im == 0) continue;
            if(dp.re == 0 && dp.im == 0) { z[i].re += radius * 1e-6; worst = 1; continue; }
            cx_t ratio = cdivx(p, dp), sum = { 0, 0 };
            for(int j = 0; j < n; j++) {
                if(j == i) continue;
                cx_t d = csub(z[i], z[j]), one = { 1, 0 };
                if(d.re == 0 && d.im == 0) d.re = 1e-12;
                sum = cadd(sum, cdivx(one, d));
            }
            cx_t one = { 1, 0 };
            cx_t step = cdivx(ratio, csub(one, cmul(ratio, sum)));
            z[i] = csub(z[i], step);
            double rel = cmag(step) / (cmag(z[i]) + 1e-300);
            if(cmag(step) > 1e-300 && rel > worst) worst = rel;
        }
        if(worst < 1e-15) break;
    }
    /* tidy: real roots lose their rounding noise; pairs are made exact pairs */
    for(int i = 0; i < n; i++) {
        if(fabs(z[i].im) <= 1e-9 * (fabs(z[i].re) + 1e-3 * radius)) {
            z[i].im = 0;
            for(int k = 0; k < 3; k++) {
                cx_t p, dp;
                ceval(c, n, z[i], &p, &dp);
                if(!dp.re) break;
                double next = z[i].re - p.re / dp.re;
                cx_t zn = { next, 0 }, p2, d2;
                ceval(c, n, zn, &p2, &d2);
                if(fabs(p2.re) >= fabs(p.re)) break;
                z[i].re = next;
            }
        }
        if(fabs(z[i].re) <= 1e-12 * fabs(z[i].im)) z[i].re = 0;
    }
}

//--- Collecting roots --------------------------------------------------------------

static void add_root(eqpoly_t *out, value_t re, value_t im, int mult)
{
    if(out->n < EQ_MAXDEG) {
        out->r[out->n].re = re;
        out->r[out->n].im = im;
        out->r[out->n].mult = mult;
        out->n++;
    }
}

static void add_numeric(eqpoly_t *out, cx_t z, int mult)
{
    add_root(out, eq_number(z.re), eq_number(z.im), mult);
}

/* a x^2 + b x + c = 0 with rational a, b, c (a != 0), exact where possible */
static void quad_exact(eqpoly_t *out, rat_t a, rat_t b, rat_t c, int mult)
{
    bad = false;
    rat_t two = { 2, 1 }, four = { 4, 1 };
    rat_t D = rsub(rmulr(b, b), rmulr(four, rmulr(a, c)));
    rat_t re = rdivr(rneg(b), rmulr(two, a));
    int64_t k = 0, s = 0;
    bool ok = !bad;
    if(ok) {
        int64_t num = D.p < 0 ? -D.p : D.p;
        int64_t m = imul(num, D.q);
        ok = !bad && split_root(m, &k, &s);
    }
    rat_t w = { 0, 1 };
    if(ok) {
        /* sqrt|D| / |2a| = k sqrt(s) / (D.q |2a|) */
        rat_t t = rmake(k, D.q), den = rmulr(two, a);
        if(den.p < 0) den.p = -den.p;
        w = rdivr(t, den);
        ok = !bad;
    }
    if(!ok) {
        double A = rd(a), B = rd(b), C = rd(c), d = B * B - 4 * A * C;
        if(d >= 0) {
            double q = -0.5 * (B + (B >= 0 ? sqrt(d) : -sqrt(d)));
            double x1 = q / A, x2 = q ? C / q : 0;
            add_root(out, eq_number(x1), eq_number(0), mult);
            if(d > 0) add_root(out, eq_number(x2), eq_number(0), mult);
            else out->r[out->n - 1].mult = 2 * mult;
        }
        else {
            double x = -B / (2 * A), y = sqrt(-d) / fabs(2 * A);
            add_root(out, eq_number(x), eq_number(y), mult);
            add_root(out, eq_number(x), eq_number(-y), mult);
        }
        bad = false;
        return;
    }
    rat_t zero = { 0, 1 };
    if(!D.p) add_root(out, vrat(re), vrat(zero), 2 * mult);
    else if(D.p > 0) {
        value_t x1 = vsurd(re, w, s), x2 = vsurd(re, rneg(w), s);
        add_root(out, x1, vrat(zero), mult);
        add_root(out, x2, vrat(zero), mult);
    }
    else {
        add_root(out, vrat(re), vsurd(zero, w, s), mult);
        add_root(out, vrat(re), vsurd(zero, rneg(w), s), mult);
    }
}

//--- Whole-number factors ------------------------------------------------------------

/* c[0] x^deg + ... + c[deg], whole numbers with no common factor */
typedef struct { int deg; int64_t c[EQ_MAXDEG + 1]; } ipoly_t;

/* f's coefficients scaled to whole numbers; false if they do not fit */
static bool to_whole(rat_t const *r, int deg, ipoly_t *f)
{
    bad = false;
    int64_t l = 1, g = 0;
    for(int i = 0; i <= deg; i++) l = imul(l / igcd(l, r[i].q), r[i].q);
    f->deg = deg;
    for(int i = 0; i <= deg && !bad; i++) {
        f->c[i] = imul(r[i].p, l / r[i].q);
        g = igcd(g, f->c[i]);
    }
    if(bad) { bad = false; return false; }
    if(g > 1) for(int i = 0; i <= deg; i++) f->c[i] /= g;
    return true;
}

/* f = d q with nothing left over? d is primitive, so q is whole (Gauss) */
static bool divides(ipoly_t const *f, ipoly_t const *d, ipoly_t *q)
{
    if(d->deg > f->deg) return false;
    ipoly_t rem = *f, quo;
    quo.deg = f->deg - d->deg;
    bad = false;
    for(int i = 0; i <= quo.deg; i++) {
        if(rem.c[i] % d->c[0]) return false;
        int64_t k = rem.c[i] / d->c[0];
        quo.c[i] = k;
        for(int j = 0; j <= d->deg; j++) rem.c[i + j] = iadd(rem.c[i + j], -imul(k, d->c[j]));
        if(bad) { bad = false; return false; }
    }
    for(int i = quo.deg + 1; i <= f->deg; i++)
        if(rem.c[i]) return false;
    *q = quo;
    return true;
}

/* Divide the factor out of f as often as it goes; returns how often */
static int take(ipoly_t *f, ipoly_t const *d)
{
    ipoly_t q;
    int m = 0;
    while(f->deg >= d->deg && divides(f, d, &q)) { *f = q; m++; }
    return m;
}

static bool take_root(eqpoly_t *out, ipoly_t *f, rat_t r)
{
    ipoly_t d = { 1, { r.q, -r.p } };
    int m = take(f, &d);
    if(m) add_root(out, vrat(r), eq_rational(0, 1), m);
    return m > 0;
}

static int nroots_z(ipoly_t const *f, cx_t *z)
{
    double c[EQ_MAXDEG + 1];
    for(int i = 0; i <= f->deg; i++) c[i] = (double)f->c[i];
    aberth(c, f->deg, z);
    return f->deg;
}

/* A rational root or a rational quadratic factor guessed from the numeric
   roots. The guess may be rough (repeated roots are): only an exact division
   accepts it. */
static bool guess_factor(eqpoly_t *out, ipoly_t *f)
{
    static double const tol[3] = { 1e-9, 1e-6, 1e-3 };
    static int const maxq[3] = { 1000000, 1000, 60 };
    cx_t z[EQ_MAXDEG];
    int n = nroots_z(f, z);
    for(int pass = 0; pass < 3; pass++)
        for(int i = 0; i < n; i++) {
            if(fabs(z[i].im) > tol[pass] * (1 + fabs(z[i].re))) continue;
            rat_t r;
            if(rationalise(z[i].re, tol[pass], maxq[pass], &r) && take_root(out, f, r)) return true;
        }
    if(f->deg < 4) return false;
    for(int pass = 0; pass < 3; pass++)
        for(int i = 0; i < n; i++)
            for(int j = i + 1; j < n; j++) {
                cx_t sum = cadd(z[i], z[j]), prod = cmul(z[i], z[j]);
                if(fabs(sum.im) > tol[pass] * (1 + cmag(sum)) || fabs(prod.im) > tol[pass] * (1 + cmag(prod)))
                    continue;
                rat_t s, t;
                if(!rationalise(sum.re, tol[pass], maxq[pass], &s) || !rationalise(prod.re, tol[pass], maxq[pass], &t))
                    continue;
                bad = false;
                rat_t q[3] = { { 1, 1 }, rneg(s), t };
                ipoly_t d, quo;
                if(!to_whole(q, 2, &d) || !divides(f, &d, &quo)) continue;
                int m = take(f, &d);
                quad_exact(out, rmake(d.c[0], 1), rmake(d.c[1], 1), rmake(d.c[2], 1), m);
                return true;
            }
    return false;
}

/* What the guesses miss: a root repeated m times is only roughly found, but
   it is a simple (accurate) root of the (m-1)th derivative */
static bool derivative_root(eqpoly_t *out, ipoly_t *f)
{
    double c[EQ_MAXDEG + 1];
    for(int i = 0; i <= f->deg; i++) c[i] = (double)f->c[i];
    for(int deg = f->deg - 1; deg >= 1; deg--) {
        /* the (f->deg - deg)th derivative */
        double d[EQ_MAXDEG + 1];
        for(int i = 0; i <= deg; i++) {
            d[i] = c[i];
            for(int k = f->deg - i; k > deg - i; k--) d[i] *= k;
        }
        cx_t z[EQ_MAXDEG];
        aberth(d, deg, z);
        for(int i = 0; i < deg; i++) {
            if(z[i].im) continue;
            rat_t r;
            if(rationalise(z[i].re, 1e-9, 1000000, &r) && take_root(out, f, r)) return true;
        }
    }
    return false;
}

/* The numeric roots of what is left, equal ones listed once with a count */
static void numeric_roots(eqpoly_t *out, double const *c, int deg)
{
    cx_t z[EQ_MAXDEG];
    aberth(c, deg, z);
    bool used[EQ_MAXDEG] = { 0 };
    for(int i = 0; i < deg; i++) {
        if(used[i]) continue;
        int m = 1;
        cx_t sum = z[i];
        for(int j = i + 1; j < deg; j++)
            if(!used[j] && cmag(csub(z[i], z[j])) <= 1e-6 * cmag(z[i])) {
                used[j] = true; sum = cadd(sum, z[j]); m++;
            }
        sum.re /= m; sum.im /= m;
        if(fabs(sum.im) <= 1e-7 * fabs(sum.re)) sum.im = 0;
        add_numeric(out, sum, m);
    }
}

/* Every root of a whole-number polynomial, exact factors first */
static void whole_roots(eqpoly_t *out, ipoly_t f)
{
    if(!f.c[f.deg]) {
        rat_t zero = { 0, 1 };
        take_root(out, &f, zero);
    }
    while(f.deg > 2)
        if(!guess_factor(out, &f) && !derivative_root(out, &f)) break;
    if(f.deg > 2) {
        double c[EQ_MAXDEG + 1];
        for(int i = 0; i <= f.deg; i++) c[i] = (double)f.c[i];
        numeric_roots(out, c, f.deg);
    }
    else if(f.deg == 2)
        quad_exact(out, rmake(f.c[0], 1), rmake(f.c[1], 1), rmake(f.c[2], 1), 1);
    else if(f.deg == 1) {
        rat_t r = rmake(-f.c[1], f.c[0]);
        add_root(out, vrat(r), eq_rational(0, 1), 1);
    }
    bad = false;
}

//--- Polynomials: the entry point ----------------------------------------------------

static bool before(eqroot_t const *a, eqroot_t const *b)
{
    bool ar = a->im.d == 0, br = b->im.d == 0;
    if(ar != br) return ar;
    if(ar) return a->re.d > b->re.d;
    double tol = 1e-9 * (1 + fabs(a->re.d));
    if(fabs(a->re.d - b->re.d) > tol) return a->re.d > b->re.d;
    double x = fabs(a->im.d), y = fabs(b->im.d);
    if(fabs(x - y) > 1e-9 * (1 + x)) return x > y;
    return a->im.d > b->im.d;
}

int eq_poly(value_t const *c, int deg, eqpoly_t *out)
{
    memset(out, 0, sizeof *out);
    if(deg < 1 || deg > EQ_MAXDEG || c[0].d == 0) return EQ_MATH;
    double dc[EQ_MAXDEG + 1];
    for(int i = 0; i <= deg; i++) {
        dc[i] = c[i].d;
        if(!(fabs(dc[i]) < 1e100) || c[i].im) return EQ_MATH;
    }
    rat_t f[EQ_MAXDEG + 1];
    bool rational = true;
    for(int i = 0; i <= deg; i++)
        if(!as_rat(c[i], &f[i])) { rational = false; break; }

    if(deg == 2) {
        out->has_disc = true;
        double d = dc[1] * dc[1] - 4 * dc[0] * dc[2];
        out->disc = eq_number(d);
        if(rational) {
            bad = false;
            rat_t four = { 4, 1 };
            rat_t D = rsub(rmulr(f[1], f[1]), rmulr(four, rmulr(f[0], f[2])));
            if(!bad) out->disc = vrat(D);
            bad = false;
        }
    }

    ipoly_t w;
    if(rational && deg == 2) quad_exact(out, f[0], f[1], f[2], 1);
    else if(rational && to_whole(f, deg, &w)) whole_roots(out, w);
    else if(deg == 2) {
        double A = dc[0], B = dc[1], C = dc[2], d = B * B - 4 * A * C;
        cx_t z = { -B / (2 * A), 0 };
        if(fabs(d) <= 1e-12 * (B * B + fabs(4 * A * C))) add_numeric(out, z, 2);
        else if(d > 0) {
            double q = -0.5 * (B + (B >= 0 ? sqrt(d) : -sqrt(d)));
            cx_t z0 = { q / A, 0 }, z1 = { C / q, 0 };
            add_numeric(out, z0, 1); add_numeric(out, z1, 1);
        }
        else {
            z.im = sqrt(-d) / fabs(2 * A);
            add_numeric(out, z, 1);
            z.im = -z.im;
            add_numeric(out, z, 1);
        }
    }
    else numeric_roots(out, dc, deg);

    /* a factor found twice over (x^2 - 2 met again) is one root with a count */
    for(int i = 0; i < out->n; i++)
        for(int j = i + 1; j < out->n; j++)
            if(out->r[i].re.d == out->r[j].re.d && out->r[i].im.d == out->r[j].im.d) {
                out->r[i].mult += out->r[j].mult;
                memmove(&out->r[j], &out->r[j + 1], (out->n - j - 1) * sizeof *out->r);
                out->n--; j--;
            }

    for(int i = 1; i < out->n; i++)
        for(int j = i; j > 0 && before(&out->r[j], &out->r[j - 1]); j--) {
            eqroot_t t = out->r[j]; out->r[j] = out->r[j - 1]; out->r[j - 1] = t;
        }
    for(int i = 0; i < out->n; i++)
        if(!(fabs(out->r[i].re.d) < 1e100) || !(fabs(out->r[i].im.d) < 1e100)) return EQ_MATH;
    return EQ_OK;
}

//--- Linear systems ------------------------------------------------------------------

/* Gauss-Jordan on fractions; -1 if they overflow */
static int linear_exact(value_t const m[][EQ_MAXVAR + 1], int n, value_t *x)
{
    rat_t a[EQ_MAXVAR][EQ_MAXVAR + 1];
    for(int i = 0; i < n; i++)
        for(int j = 0; j <= n; j++)
            if(!as_rat(m[i][j], &a[i][j])) return -1;
    bad = false;
    int rank = 0;
    for(int col = 0; col < n && rank < n; col++) {
        int piv = -1;
        for(int i = rank; i < n; i++)
            if(a[i][col].p) { piv = i; break; }
        if(piv < 0) continue;
        for(int j = 0; j <= n; j++) { rat_t t = a[piv][j]; a[piv][j] = a[rank][j]; a[rank][j] = t; }
        rat_t lead = a[rank][col];
        for(int j = 0; j <= n; j++) a[rank][j] = rdivr(a[rank][j], lead);
        for(int i = 0; i < n; i++) {
            if(i == rank || !a[i][col].p) continue;
            rat_t f = a[i][col];
            for(int j = 0; j <= n; j++) a[i][j] = rsub(a[i][j], rmulr(f, a[rank][j]));
        }
        rank++;
        if(bad) { bad = false; return -1; }
    }
    if(rank < n) {
        for(int i = rank; i < n; i++)
            if(a[i][n].p) return EQ_NONE;
        return EQ_INFINITE;
    }
    for(int i = 0; i < n; i++) x[i] = vrat(a[i][n]);
    return EQ_OK;
}

static int linear_double(value_t const m[][EQ_MAXVAR + 1], int n, value_t *x)
{
    double a[EQ_MAXVAR][EQ_MAXVAR + 1], scale[EQ_MAXVAR];
    for(int i = 0; i < n; i++) {
        scale[i] = 0;
        for(int j = 0; j <= n; j++) {
            a[i][j] = m[i][j].d;
            if(!(fabs(a[i][j]) < 1e100) || m[i][j].im) return EQ_MATH;
            if(fabs(a[i][j]) > scale[i]) scale[i] = fabs(a[i][j]);
        }
        if(scale[i] == 0) scale[i] = 1;
        for(int j = 0; j <= n; j++) a[i][j] /= scale[i];
    }
    int rank = 0;
    for(int col = 0; col < n && rank < n; col++) {
        int piv = rank;
        for(int i = rank + 1; i < n; i++)
            if(fabs(a[i][col]) > fabs(a[piv][col])) piv = i;
        if(fabs(a[piv][col]) < 1e-12) continue;
        for(int j = 0; j <= n; j++) { double t = a[piv][j]; a[piv][j] = a[rank][j]; a[rank][j] = t; }
        double lead = a[rank][col];
        for(int j = 0; j <= n; j++) a[rank][j] /= lead;
        for(int i = 0; i < n; i++) {
            if(i == rank) continue;
            double f = a[i][col];
            for(int j = 0; j <= n; j++) a[i][j] -= f * a[rank][j];
        }
        rank++;
    }
    if(rank < n) {
        for(int i = rank; i < n; i++)
            if(fabs(a[i][n]) > 1e-10) return EQ_NONE;
        return EQ_INFINITE;
    }
    for(int i = 0; i < n; i++) {
        if(!(fabs(a[i][n]) < 1e100)) return EQ_MATH;
        x[i] = eq_number(a[i][n]);
    }
    return EQ_OK;
}

int eq_linear(value_t const m[][EQ_MAXVAR + 1], int n, value_t *x)
{
    if(n < 1 || n > EQ_MAXVAR) return EQ_MATH;
    int r = linear_exact(m, n, x);
    return r >= 0 ? r : linear_double(m, n, x);
}
