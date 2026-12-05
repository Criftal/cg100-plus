/* CG100+ symbolic core, part 2: rational expressions (one fraction, cancel),
   factorising over the rationals, and solving equations exactly.
   Built on cas.h's public interface only. */
#include "cas.h"
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.71828182845904523536
#endif
#include <stdlib.h>
#include <string.h>

#define PD 32                      /* highest polynomial degree handled */
#define ZERO c_int(0)
#define ONE c_int(1)

static bool neg_exponent(cx e)
{
    int64_t p, q;
    if(c_rational(e, &p, &q)) return p < 0;
    if(c_type(e) == C_MUL && c_rational(c_arg(e, 0), &p, &q)) return p < 0;
    return false;
}

/* The letter to work in: x, theta, T, then the first letter present */
int cas_main_symbol(cx a)
{
    static int8_t const order[] = { S_X, S_THETA, 19, 23, 24, 25 };
    for(unsigned i = 0; i < sizeof order; i++) if(!c_free_of(a, order[i])) return order[i];
    for(int s = 0; s < 26; s++) if(!c_free_of(a, s)) return s;
    if(!c_free_of(a, S_R)) return S_R;
    if(!c_free_of(a, S_N)) return S_N;
    return -1;
}

//--- Polynomials with exact coefficients (arrays of cx, c[0] the constant) ---------------------

static cx poly_build(cx const *c, int deg, int s)
{
    cx t[PD + 1], x = c_sym(s);
    for(int i = 0; i <= deg; i++) t[i] = c_mul(c[i], c_powi(x, i));
    return c_sum(t, deg + 1);
}

static bool all_numbers(cx const *c, int deg)
{
    for(int i = 0; i <= deg; i++) if(c_type(c[i]) != C_NUM) return false;
    return true;
}

/* a = q b + r; returns the degree of r (-1: zero). Coefficients are divided
   by b's leading one, so it must not be zero. */
static int poly_divmod(cx const *a, int da, cx const *b, int db, cx *q, int *dq, cx *r)
{
    for(int i = 0; i <= da; i++) r[i] = a[i];
    *dq = da - db;
    for(int i = 0; i <= (da >= db ? da - db : 0); i++) q[i] = ZERO;
    if(da < db) { *dq = -1; }
    cx lead = c_pow(b[db], c_int(-1));
    for(int k = da - db; k >= 0; k--) {
        cx f = cas_expand(c_mul(r[k + db], lead));
        q[k] = f;
        for(int j = 0; j <= db; j++) r[k + j] = cas_expand(c_sub(r[k + j], c_mul(f, b[j])));
    }
    int dr = (da < db ? da : db - 1);
    while(dr >= 0 && c_is(r[dr], 0)) dr--;
    return dr;
}

/* Greatest common divisor of two polynomials with number coefficients (monic) */
static int poly_gcd(cx const *a, int da, cx const *b, int db, cx *g)
{
    cx u[PD + 1], v[PD + 1], q[PD + 1], r[PD + 1];
    int du = da, dv = db, dq;
    memcpy(u, a, (da + 1) * sizeof *u);
    memcpy(v, b, (db + 1) * sizeof *v);
    while(dv >= 0 && !(dv == 0 && c_is(v[0], 0))) {
        int dr = poly_divmod(u, du, v, dv, q, &dq, r);
        memcpy(u, v, (dv + 1) * sizeof *u); du = dv;
        if(dr < 0) break;
        memcpy(v, r, (dr + 1) * sizeof *v); dv = dr;
        if(cas_error) return -1;
    }
    cx lead = c_pow(u[du], c_int(-1));
    for(int i = 0; i <= du; i++) g[i] = c_mul(u[i], lead);
    return du;
}

/* Number coefficients -> whole numbers with no common factor, positive
   leading one; returns the number taken out (c = content * primitive) */
static cx poly_primitive(cx *c, int deg)
{
    int64_t p, q, L = 1, G = 0;
    for(int i = 0; i <= deg; i++) {
        c_rational(c[i], &p, &q);
        int64_t g = L, b = q;
        while(b) { int64_t t = g % b; g = b; b = t; }
        if(L / g > INT64_MAX / 4 / q) return 0;
        L = L / g * q;
    }
    for(int i = 0; i <= deg; i++) {
        c[i] = c_mul(c[i], c_int(L));
        c_rational(c[i], &p, &q);
        int64_t a = p < 0 ? -p : p, b = G;
        while(b) { int64_t t = a % b; a = b; b = t; }
        G = a;
    }
    if(G == 0) G = 1;
    c_rational(c[deg], &p, &q);
    if(p < 0) G = -G;
    for(int i = 0; i <= deg; i++) c[i] = c_div(c[i], c_int(G));
    return c_rat(G, L);
}

//--- One fraction ---------------------------------------------------------------------------------

static void numden(cx a, cx *n, cx *d)
{
    int64_t p, q;
    switch(c_type(a)) {
    case C_NUM:
        c_rational(a, &p, &q);
        *n = c_int(p); *d = c_int(q);
        return;
    case C_ADD: {
        cx N = ZERO, D = ONE;
        for(int i = 0; i < c_n(a); i++) {
            cx ni, di;
            numden(c_arg(a, i), &ni, &di);
            if(c_cmp(di, D) == 0) N = c_add(N, ni);
            else if(c_is(di, 1)) N = c_add(N, cas_expand(c_mul(ni, D)));
            else {
                N = c_add(cas_expand(c_mul(N, di)), cas_expand(c_mul(ni, D)));
                D = cas_expand(c_mul(D, di));
            }
        }
        *n = N; *d = D;
        return; }
    case C_MUL: {
        cx N = ONE, D = ONE;
        for(int i = 0; i < c_n(a); i++) {
            cx ni, di;
            numden(c_arg(a, i), &ni, &di);
            N = c_mul(N, ni); D = c_mul(D, di);
        }
        *n = cas_expand(N); *d = cas_expand(D);
        return; }
    case C_POW: {
        cx b = c_arg(a, 0), e = c_arg(a, 1);
        int64_t k;
        if(c_integer(e, &k)) {
            cx bn, bd;
            numden(b, &bn, &bd);
            if(k > 0) { *n = cas_expand(c_pow(bn, e)); *d = cas_expand(c_pow(bd, e)); }
            else { *n = cas_expand(c_pow(bd, c_int(-k))); *d = cas_expand(c_pow(bn, c_int(-k))); }
            return;
        }
        if(neg_exponent(e)) { *n = ONE; *d = c_pow(b, c_neg(e)); return; }
        break; }
    }
    *n = a; *d = ONE;
}

/* n/d with common polynomial factors cancelled */
static cx cancel(cx n, cx d)
{
    if(c_is(d, 0)) { cas_error = CAS_MATH; return ZERO; }
    if(c_type(d) == C_NUM || c_type(d) == C_FLT) return c_div(n, d);
    int s = cas_main_symbol(d);
    cx a[PD + 1], b[PD + 1], g[PD + 1], q1[PD + 1], q2[PD + 1], r[PD + 1];
    int da = cas_poly(n, s, a, PD), db = cas_poly(d, s, b, PD), dq1, dq2;
    if(da >= 0 && db >= 0 && all_numbers(a, da) && all_numbers(b, db)) {
        int dg = poly_gcd(a, da, b, db, g);
        if(dg > 0) {
            poly_divmod(a, da, g, dg, q1, &dq1, r);
            poly_divmod(b, db, g, dg, q2, &dq2, r);
            memcpy(a, q1, (dq1 + 1) * sizeof *a); da = dq1;
            memcpy(b, q2, (dq2 + 1) * sizeof *b); db = dq2;
        }
        /* whole-number coefficients below, the number left over in front */
        cx cb = poly_primitive(b, db);
        if(!cb) return c_div(n, d);
        cx num = c_div(poly_build(a, da, s), cb);
        if(db == 0) return cas_expand(c_div(num, b[0]));
        return c_mul(cas_expand(num), c_pow(poly_build(b, db, s), c_int(-1)));
    }
    if(da >= 0 && db >= 0 && da >= db && !c_is(b[db], 0)) {
        /* letters in the coefficients: does the bottom divide the top exactly? */
        int dr = poly_divmod(a, da, b, db, q1, &dq1, r);
        if(dr < 0 && !cas_error) return poly_build(q1, dq1, s);
    }
    return c_mul(n, c_pow(d, c_int(-1)));
}

cx cas_together(cx a)
{
    cx n, d;
    if(c_type(a) == C_REL) return c_rel(c_kind(a), cas_together(c_arg(a, 0)), cas_together(c_arg(a, 1)));
    if(c_type(a) == C_LIST) {
        int cnt = c_n(a);
        cx v[cnt ? cnt : 1];
        for(int i = 0; i < cnt; i++) v[i] = cas_together(c_arg(a, i));
        return c_list(v, cnt);
    }
    numden(a, &n, &d);
    n = cas_expand(n);
    if(c_is(n, 0)) return n;
    return cancel(n, cas_expand(d));
}

/* sin(u)^2 + cos(u)^2 -> 1 inside sums: k R sin^2 + k R cos^2 = k R */
static cx pythagoras(cx a)
{
    if(c_type(a) != C_ADD) return a;
    int n = c_n(a);
    for(int i = 0; i < n; i++)
        for(int j = 0; j < n; j++) {
            if(i == j) continue;
            /* term i / sin(u)^2 must equal term j / cos(u)^2 for some u in term i */
            cx ti = c_arg(a, i), tj = c_arg(a, j);
            int cnt = (c_type(ti) == C_MUL) ? c_n(ti) : 1;
            for(int k = 0; k < cnt; k++) {
                cx f = (c_type(ti) == C_MUL) ? c_arg(ti, k) : ti;
                if(c_type(f) != C_POW || !c_is(c_arg(f, 1), 2) || c_type(c_arg(f, 0)) != C_FN || c_kind(c_arg(f, 0)) != F_SIN) continue;
                cx u = c_arg(c_arg(f, 0), 0);
                cx rest = c_div(ti, f);
                if(c_cmp(c_mul(rest, c_pow(c_fn(F_COS, u), c_int(2))), tj) == 0) {
                    cx v[n];
                    int o = 0;
                    for(int m = 0; m < n; m++) if(m != i && m != j) v[o++] = c_arg(a, m);
                    v[o++] = rest;
                    return pythagoras(c_sum(v, o));
                }
            }
        }
    return a;
}

cx cas_simplify(cx a)
{
    if(c_type(a) == C_REL) return c_rel(c_kind(a), cas_simplify(c_arg(a, 0)), cas_simplify(c_arg(a, 1)));
    cx t = cas_together(a);
    if(cas_error) return 0;
    /* identities on the top and the bottom */
    if(c_type(t) == C_ADD) return pythagoras(t);
    if(c_type(t) == C_MUL) {
        int n = c_n(t);
        cx v[n];
        for(int i = 0; i < n; i++) {
            cx f = c_arg(t, i);
            if(c_type(f) == C_ADD) f = pythagoras(f);
            else if(c_type(f) == C_POW && c_type(c_arg(f, 0)) == C_ADD) f = c_pow(pythagoras(c_arg(f, 0)), c_arg(f, 1));
            v[i] = f;
        }
        return c_prod(v, n);
    }
    return t;
}

//--- Factorising over the rationals ---------------------------------------------------------------

/* Value of the whole-number polynomial c at p/q, times q^deg; false on overflow */
static bool eval_frac(int64_t const *c, int deg, int64_t p, int64_t q, int64_t *out)
{
    int64_t acc = 0, qp = 1;
    for(int i = deg; i >= 0; i--) {
        /* acc = acc * p + c[i] * q^(deg - i) */
        int64_t t;
        if(__builtin_mul_overflow(acc, p, &acc) || __builtin_mul_overflow(c[i], qp, &t) || __builtin_add_overflow(acc, t, &acc)) return false;
        if(i && __builtin_mul_overflow(qp, q, &qp)) return false;
    }
    *out = acc;
    return true;
}

static int divisors(int64_t n, int64_t *d, int max)
{
    int k = 0;
    if(n < 0) n = -n;
    for(int64_t i = 1; i * i <= n && k < max - 1 && i < 200000; i++)
        if(n % i == 0) { d[k++] = i; if(i != n / i) d[k++] = n / i; }
    return k;
}

/* Divide the whole-number polynomial by (q x - p) in place (exact) */
static void deflate(int64_t *c, int *deg, int64_t p, int64_t q)
{
    /* c(x) = (q x - p) * b(x): b[deg-1] = c[deg]/q, b[i-1] = (c[i] + p b[i]) / q */
    int64_t b[PD + 1];
    int n = *deg;
    b[n - 1] = c[n] / q;
    for(int i = n - 1; i >= 1; i--) b[i - 1] = (c[i] + p * b[i]) / q;
    memcpy(c, b, n * sizeof *c);
    *deg = n - 1;
}

/* Does the whole-number quadratic (a, b, c) divide the polynomial? If so divide. */
static bool try_quadratic(int64_t *c, int *deg, int64_t qa, int64_t qb, int64_t qc)
{
    int64_t r[PD + 1], quo[PD + 1];
    int n = *deg;
    memcpy(r, c, (n + 1) * sizeof *r);
    for(int k = n - 2; k >= 0; k--) {
        if(r[k + 2] % qa) return false;
        int64_t f = r[k + 2] / qa, t1, t2;
        quo[k] = f;
        if(__builtin_mul_overflow(f, qb, &t1) || __builtin_mul_overflow(f, qc, &t2)) return false;
        r[k + 2] = 0; r[k + 1] -= t1; r[k] -= t2;
    }
    if(r[1] || r[0]) return false;
    memcpy(c, quo, (n - 1) * sizeof *c);
    *deg = n - 2;
    return true;
}

static cx int_poly(int64_t const *c, int deg, int s)
{
    cx v[PD + 1];
    for(int i = 0; i <= deg; i++) v[i] = c_int(c[i]);
    return poly_build(v, deg, s);
}

/* Factors of a polynomial in s with number coefficients: fac[i]^mult[i],
   and the number in front. Returns the count, or -1 if a is not such a
   polynomial. Linear factors are found by the rational root test, then
   quadratic ones by a bounded search; what is left stays whole. */
int cas_factor_list(cx a, int s, cx *content, cx *fac, int *mult, int max)
{
    cx cf[PD + 1];
    int deg = cas_poly(a, s, cf, PD), nf = 0;
    if(deg < 0 || !all_numbers(cf, deg)) return -1;
    *content = poly_primitive(cf, deg);
    if(!*content) return -1;
    int64_t c[PD + 1], q;
    for(int i = 0; i <= deg; i++) c_rational(cf[i], &c[i], &q);
    /* x^k */
    int k = 0;
    while(k < deg && c[k] == 0) k++;
    if(k) {
        memmove(c, c + k, (deg - k + 1) * sizeof *c);
        deg -= k;
        fac[nf] = c_sym(s); mult[nf++] = k;
    }
    /* rational roots p/q: p | c[0], q | c[deg] */
    int64_t dp[160], dq[160];
    bool found = true;
    while(deg >= 1 && found && nf < max) {
        found = false;
        int np = divisors(c[0], dp, 160), nq = divisors(c[deg], dq, 160);
        for(int i = 0; i < np && !found; i++)
            for(int j = 0; j < nq && !found; j++)
                for(int sg = 1; sg >= -1 && !found; sg -= 2) {
                    int64_t p = sg * dp[i], qq = dq[j], v, a1 = dp[i], b1 = qq;
                    while(b1) { int64_t t = a1 % b1; a1 = b1; b1 = t; }
                    if(a1 != 1) continue;
                    if(!eval_frac(c, deg, p, qq, &v) || v != 0) continue;
                    int m = 0;
                    do { deflate(c, &deg, p, qq); m++; } while(deg >= 1 && eval_frac(c, deg, p, qq, &v) && v == 0);
                    int64_t lin[2] = { -p, qq };
                    fac[nf] = int_poly(lin, 1, s); mult[nf++] = m;
                    found = true;
                }
    }
    /* quadratic factors a x^2 + b x + c of what is left (degree 4 or more) */
    found = true;
    while(deg >= 4 && found && nf < max) {
        found = false;
        int na = divisors(c[deg], dp, 40), nc = divisors(c[0], dq, 40);
        int64_t bound = 0;
        for(int i = 0; i <= deg; i++) bound += c[i] < 0 ? -c[i] : c[i];
        if(bound > 400) bound = 400;
        for(int i = 0; i < na && !found; i++)
            for(int j = 0; j < nc && !found; j++)
                for(int sg = 1; sg >= -1 && !found; sg -= 2)
                    for(int64_t b = -bound; b <= bound && !found; b++) {
                        int64_t quad[3] = { sg * dq[j], b, dp[i] };
                        int m = 0;
                        while(deg >= 2 && try_quadratic(c, &deg, quad[2], quad[1], quad[0])) m++;
                        if(m) { fac[nf] = int_poly(quad, 2, s); mult[nf++] = m; found = true; }
                    }
    }
    if(deg >= 1 && nf < max) {
        if(c[deg] < 0) { for(int i = 0; i <= deg; i++) c[i] = -c[i]; *content = c_neg(*content); }
        fac[nf] = int_poly(c, deg, s); mult[nf++] = 1;
    }
    else if(deg == 0 && c[0] != 1) *content = c_mul(*content, c_int(c[0]));
    return nf;
}

/* The factorised form, built without re-simplifying (so it stays factorised) */
static cx factored(cx content, cx const *fac, int const *mult, int nf)
{
    cx v[nf + 1];
    int o = 0;
    if(!c_is(content, 1)) v[o++] = content;
    for(int i = 0; i < nf; i++) v[o++] = (mult[i] == 1) ? fac[i] : c_raw(C_POW, (cx[]){ fac[i], c_int(mult[i]) }, 2);
    if(o == 0) return ONE;
    if(o == 1) return v[0];
    return c_raw(C_MUL, v, o);
}

cx cas_factor(cx a)
{
    cx n, d, cn, cd, fn[PD], fd[PD];
    int mn[PD], md[PD];
    numden(a, &n, &d);
    n = cas_expand(n); d = cas_expand(d);
    int s = cas_main_symbol(n);
    if(s < 0) s = cas_main_symbol(d);
    if(s < 0) return cas_together(a);
    int kn = cas_factor_list(n, s, &cn, fn, mn, PD);
    if(kn < 0) return cas_together(a);
    if(c_is(d, 1)) return factored(cn, fn, mn, kn);
    int kd = cas_factor_list(d, s, &cd, fd, md, PD);
    if(kd < 0) return cas_together(a);
    /* cancel equal factors, then top over bottom */
    for(int i = 0; i < kn; i++)
        for(int j = 0; j < kd; j++)
            if(mn[i] && md[j] && c_cmp(fn[i], fd[j]) == 0) {
                int m = mn[i] < md[j] ? mn[i] : md[j];
                mn[i] -= m; md[j] -= m;
            }
    cx v[2 * PD + 1];
    int o = 0;
    cx k = c_div(cn, cd);
    if(!c_is(k, 1)) v[o++] = k;
    for(int i = 0; i < kn; i++) if(mn[i]) v[o++] = (mn[i] == 1) ? fn[i] : c_raw(C_POW, (cx[]){ fn[i], c_int(mn[i]) }, 2);
    for(int j = 0; j < kd; j++) if(md[j]) v[o++] = c_raw(C_POW, (cx[]){ fd[j], c_int(-md[j]) }, 2);
    if(o == 0) return ONE;
    if(o == 1) return v[0];
    return c_raw(C_MUL, v, o);
}

//--- Solving -----------------------------------------------------------------------------------------

#define MAXSOL 24
static cx sols[MAXSOL];
static int nsols;
static bool approx_used;            /* some roots are decimals found numerically */
bool cas_solve_approx(void) { return approx_used; }

static void add_sol(cx v)
{
    for(int i = 0; i < nsols; i++) if(c_cmp(sols[i], v) == 0) return;
    if(nsols < MAXSOL) sols[nsols++] = v;
}

/* Real roots of a number polynomial by bisection on sign changes (those of
   odd multiplicity; the exact methods have taken the rational ones first) */
static void numeric_roots(double const *c, int deg)
{
    double B = 0;
    for(int i = 0; i < deg; i++) { double t = fabs(c[i] / c[deg]); if(t > B) B = t; }
    B += 1;
    int N = 4000;
    double prev_x = -B, prev = 0;
    for(int i = 0; i <= N; i++) {
        double x = -B + 2 * B * i / N, v = 0;
        for(int k = deg; k >= 0; k--) v = v * x + c[k];
        if(i && ((prev < 0 && v > 0) || (prev > 0 && v < 0))) {
            double lo = prev_x, hi = x, flo = prev;
            for(int it = 0; it < 80; it++) {
                double mid = (lo + hi) / 2, fm = 0;
                for(int k = deg; k >= 0; k--) fm = fm * mid + c[k];
                if((flo < 0) == (fm < 0)) { lo = mid; flo = fm; } else hi = mid;
            }
            add_sol(c_flt((lo + hi) / 2));
            approx_used = true;
        }
        else if(v == 0) { add_sol(c_flt(x)); approx_used = true; }
        prev_x = x; prev = v;
    }
}

static void solve_poly(cx const *c, int deg, int s);

/* Roots of a x^2 + b x + c (exact; complex ones come out with i) */
static void solve_quadratic(cx a, cx b, cx c)
{
    cx disc = cas_expand(c_sub(c_pow(b, c_int(2)), c_mul(c_int(4), c_mul(a, c))));
    cx two_a = c_mul(c_int(2), a);
    if(c_is(disc, 0)) { add_sol(cas_together(c_div(c_neg(b), two_a))); return; }
    cx root = c_sqrt(disc);
    /* with letters: one fraction, (-b+sqrt(...))/(2a); numbers: 1+sqrt(2) */
    bool letters = cas_main_symbol(a) >= 0 || cas_main_symbol(b) >= 0 || cas_main_symbol(c) >= 0;
    cx r1 = c_div(c_add(c_neg(b), root), two_a), r2 = c_div(c_sub(c_neg(b), root), two_a);
    add_sol(letters ? r1 : cas_expand(r1));
    add_sol(letters ? r2 : cas_expand(r2));
}

/* CQ1: a x^n + c with nothing between (and no rational root): x = (-c/a)^(1/n), exact */
static bool binomial_root(cx const *c, int deg)
{
    int64_t p, q;
    for(int i = 1; i < deg; i++) if(!c_is(c[i], 0)) return false;
    cx v = c_div(c_neg(c[0]), c[deg]);
    if(!c_rational(v, &p, &q) || p == 0) return false;
    cx root = c_pow(c_rat(p < 0 ? -p : p, q), c_rat(1, deg));
    if(deg % 2) add_sol(p < 0 ? c_neg(root) : root);
    else if(p > 0) { add_sol(c_neg(root)); add_sol(root); }
    else return false;
    return true;
}

static void solve_poly(cx const *c, int deg, int s)
{
    if(deg == 0) return;
    if(deg == 1) { add_sol(cas_together(c_div(c_neg(c[0]), c[1]))); return; }
    if(deg == 2) { solve_quadratic(c[2], c[1], c[0]); return; }
    if(!all_numbers(c, deg)) { cas_error = cas_error ? cas_error : CAS_MATH; return; }
    cx content, fac[PD];
    int mult[PD];
    int nf = cas_factor_list(poly_build(c, deg, s), s, &content, fac, mult, PD);
    for(int i = 0; i < nf; i++) {
        cx fc[PD + 1];
        int d = cas_poly(fac[i], s, fc, PD);
        if(d <= 2) solve_poly(fc, d, s);
        else if(binomial_root(fc, d)) ;          /* CQ1: a x^n + c: the exact n-th root */
        else {
            double dc[PD + 1];
            for(int k = 0; k <= d; k++) dc[k] = c_float(fc[k]);
            numeric_roots(dc, d);
        }
    }
}

/* Replace every subtree equal to `from` by `to` */
static cx replace(cx a, cx from, cx to)
{
    if(c_cmp(a, from) == 0) return to;
    int n = c_n(a);
    if(n == 0) return a;
    cx v[n];
    bool same = true;
    for(int i = 0; i < n; i++) { v[i] = replace(c_arg(a, i), from, to); if(v[i] != c_arg(a, i)) same = false; }
    if(same) return a;
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    default: return c_list(v, n);
    }
}

/* The first part of a that has s inside something other than a whole power:
   a function of s, a number to a power with s, or a root of something with s */
static cx find_kernel(cx a, int s)
{
    int64_t k;
    if(c_free_of(a, s)) return 0;
    switch(c_type(a)) {
    case C_FN: return a;
    case C_POW:
        if(c_integer(c_arg(a, 1), &k)) return find_kernel(c_arg(a, 0), s);
        return a;
    case C_ADD: case C_MUL:
        for(int i = 0; i < c_n(a); i++) {
            cx kn = find_kernel(c_arg(a, i), s);
            if(kn) return kn;
        }
    }
    return 0;
}

static void solve_expr(cx f, int s, int depth);

/* kernel = value: undo the kernel, then solve what is inside it */
static void invert(cx kernel, cx value, int s, int depth)
{
    cx inside, target = 0;
    double v = cas_eval(value, NULL);
    if(c_type(kernel) == C_FN) {
        inside = c_arg(kernel, 0);
        switch(c_kind(kernel)) {
        case F_SIN: if(v == v && fabs(v) > 1) return; target = c_fn(F_ASIN, value); break;
        case F_COS: if(v == v && fabs(v) > 1) return; target = c_fn(F_ACOS, value); break;
        case F_TAN: target = c_fn(F_ATAN, value); break;
        case F_LN: target = c_pow(c_sym(S_E), value); break;
        case F_ASIN: target = c_fn(F_SIN, value); break;
        case F_ACOS: target = c_fn(F_COS, value); break;
        case F_ATAN: target = c_fn(F_TAN, value); break;
        /* WA1: with a number, the logs a mark scheme prints: cosh x = 2 gives ln(2 +- sqrt 3) */
        case F_SINH: target = v == v ? c_fn(F_LN, c_add(value, c_sqrt(c_add(c_powi(value, 2), ONE)))) : c_fn(F_ASINH, value); break;
        case F_COSH:
            if(v == v && v < 1) return;
            if(v == v) {
                cx r = c_sqrt(c_sub(c_powi(value, 2), ONE));
                target = c_fn(F_LN, c_add(value, r));
                if(v > 1) solve_expr(c_sub(inside, c_fn(F_LN, c_sub(value, r))), s, depth + 1);
            } else { target = c_fn(F_ACOSH, value); solve_expr(c_add(inside, target), s, depth + 1); }
            break;
        case F_TANH: if(v == v && fabs(v) >= 1) return; target = v == v ? c_mul(c_rat(1, 2), c_fn(F_LN, c_div(c_add(ONE, value), c_sub(ONE, value)))) : c_fn(F_ATANH, value); break;
        case F_FACT: return;                    /* UX8: n! = value is not solved */
        case F_ABS:
            if(v == v && v < 0) return;
            solve_expr(c_add(inside, value), s, depth + 1);
            target = value;
            break;
        default: return;
        }
    }
    else {
        cx b = c_arg(kernel, 0), e = c_arg(kernel, 1);
        if(c_free_of(b, s)) {
            /* b^e = value: e = ln(value)/ln(b) */
            if(v == v && v <= 0) return;
            inside = e;
            target = c_div(c_fn(F_LN, value), c_fn(F_LN, b));
        }
        else if(c_free_of(e, s)) {
            /* b^(p/q) = value: b = value^(q/p); an even root cannot be negative */
            int64_t p, q;
            if(c_rational(e, &p, &q) && q % 2 == 0 && v == v && v < 0) return;
            inside = b;
            target = c_pow(value, c_pow(e, c_int(-1)));
        }
        else return;
    }
    solve_expr(c_sub(inside, target), s, depth + 1);
}

/* Rewrite base^(k rest) as u^k everywhere (k a number) */
static cx rewrite_exp(cx a, cx base, cx rest, cx u)
{
    int n = c_n(a);
    if(n == 0) return a;
    if(c_type(a) == C_POW && c_cmp(c_arg(a, 0), base) == 0) {
        cx e = c_arg(a, 1), k = c_int(1), r = e, c0 = 0;
        int64_t p, q;
        if(c_type(e) == C_ADD) {        /* AS2: b^(2x+1) = b u^2 */
            cx v = ZERO;
            c0 = ZERO;
            for(int i = 0; i < c_n(e); i++) { if(cas_has_letter(c_arg(e, i))) v = c_add(v, c_arg(e, i)); else c0 = c_add(c0, c_arg(e, i)); }
            e = r = v;
        }
        if(c_type(e) == C_MUL && c_rational(c_arg(e, 0), &p, &q)) { k = c_arg(e, 0); r = c_div(e, k); }
        if(c_cmp(r, rest) == 0) return c0 ? c_mul(c_pow(base, c0), c_pow(u, k)) : c_pow(u, k);
    }
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = rewrite_exp(c_arg(a, i), base, rest, u);
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    default: return c_list(v, n);
    }
}

/* All exponentials of one base as powers of one of them: e^(2x), e^x ->
   u^2, u with u = e^x. Returns the unit (u's meaning), or 0. */
static cx exp_unit(cx f, int s, cx *rewritten)
{
    cx k = find_kernel(f, s);
    int64_t p, q;
    if(!k || c_type(k) != C_POW || !c_free_of(c_arg(k, 0), s)) return 0;
    cx base = c_arg(k, 0), e = c_arg(k, 1);
    if(c_type(e) == C_ADD) {            /* AS2: the constant in 3^(2x+1) is a factor 3, not part of the unit */
        cx v = ZERO;
        for(int i = 0; i < c_n(e); i++) if(cas_has_letter(c_arg(e, i))) v = c_add(v, c_arg(e, i));
        if(!c_is(v, 0)) e = v;
    }
    cx rest = e;
    if(c_type(e) == C_MUL && c_rational(c_arg(e, 0), &p, &q)) rest = c_div(e, c_arg(e, 0));
    *rewritten = rewrite_exp(f, base, rest, c_sym(S_K3));
    return c_pow(base, rest);
}

static void solve_expr(cx f, int s, int depth)
{
    cx n, d, c[PD + 1];
    if(depth > 6 || cas_error) return;
    numden(f, &n, &d);
    n = cas_expand(n);
    if(c_free_of(n, s)) return;
    int deg = cas_poly(n, s, c, PD);
    int before = nsols;
    if(deg >= 0) solve_poly(c, deg, s);
    else {
        cx k = find_kernel(n, s), u = c_sym(S_K3), g = 0, unit;
        if(!k) { cas_error = CAS_MATH; return; }
        g = replace(n, k, u);
        if(!c_free_of(g, s)) {
            /* exponentials with different multiples: e^(2x) - 3e^x + 2 */
            cx rw;
            unit = exp_unit(n, s, &rw);
            if(unit) {
                cx gd;
                numden(rw, &g, &gd);
                g = cas_expand(g);
                k = unit;
            }
            if(!unit || !c_free_of(g, s)) { cas_error = CAS_MATH; return; }
        }
        /* solve for the kernel's value, then undo the kernel for each */
        cx save[MAXSOL];
        int ns = nsols;
        memcpy(save, sols, sizeof save);
        nsols = 0;
        solve_expr(g, S_K3, depth + 1);
        cx vals[MAXSOL];
        int nv = nsols;
        memcpy(vals, sols, sizeof vals);
        memcpy(sols, save, sizeof save);
        nsols = ns;
        for(int i = 0; i < nv && !cas_error; i++) invert(k, vals[i], s, depth);
    }
    /* drop values that make the bottom zero or do not satisfy the equation */
    double sv[S_COUNT];
    for(int i = before; i < nsols; ) {
        bool keep = true;
        if(cas_main_symbol(sols[i]) < 0 || c_has_float(sols[i])) {
            double x = cas_eval(sols[i], NULL);
            if(x == x) {
                for(int k = 0; k < S_COUNT; k++) sv[k] = NAN;
                sv[s] = x;
                double vd = cas_eval(d, sv), vf = cas_eval(f, sv);
                if(vd == vd && fabs(vd) < 1e-12) keep = false;
                if(vf == vf && fabs(vf) > 1e-6 * (1 + fabs(x))) keep = false;
            }
        }
        if(keep) i++;
        else { memmove(sols + i, sols + i + 1, (nsols - i - 1) * sizeof *sols); nsols--; }
    }
}

/* CQ1: as cas_solve, but the unknown inside sin/cos/tan (no other letter)
   gives every root in one turn from 0, as solve( and trigsolve( do */
cx cas_solve(cx eq, int s);
cx cas_solve_turn(cx eq, int s)
{
    if(!cas_error) {
        cx t = cas_solve_trig(eq, s);
        if(t || cas_error) return cas_error ? 0 : t;
    }
    return cas_solve(eq, s);
}

static cx rebuild_(cx a, cx const *v, int n)
{
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    default: return c_list(v, n);
    }
}

/* sinh, cosh, tanh of something with s, written with exponentials */
static cx hyp_exp(cx a, int s, bool *ch)
{
    int n = c_n(a);
    if(n == 0 || c_free_of(a, s)) return a;
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = hyp_exp(c_arg(a, i), s, ch);
    if(c_type(a) == C_FN && (c_kind(a) == F_SINH || c_kind(a) == F_COSH || c_kind(a) == F_TANH)) {
        cx p = c_pow(c_sym(S_E), v[0]), m = c_pow(c_sym(S_E), c_neg(v[0]));
        *ch = true;
        if(c_kind(a) == F_SINH) return c_div(c_sub(p, m), c_int(2));
        if(c_kind(a) == F_COSH) return c_div(c_add(p, m), c_int(2));
        return c_div(c_sub(p, m), c_add(p, m));
    }
    return rebuild_(a, v, n);
}

/* Solve eq (lhs = rhs, or an expression = 0) for s: a list of the values */
/* AS2: ln of a product of positive numbers and powers of positive numbers, by the log laws; 0 otherwise */
static cx ln_side(cx a, int s)
{
    if(c_free_of(a, s)) return cas_eval(a, NULL) > 0 ? c_fn(F_LN, a) : 0;
    if(c_type(a) == C_POW && c_free_of(c_arg(a, 0), s) && cas_eval(c_arg(a, 0), NULL) > 0)
        return c_type(c_arg(a, 0)) == C_SYM && c_kind(c_arg(a, 0)) == S_E ? c_arg(a, 1) : c_mul(c_arg(a, 1), c_fn(F_LN, c_arg(a, 0)));
    if(c_type(a) != C_MUL) return 0;
    int n = c_n(a);
    cx v[n];
    for(int i = 0; i < n; i++) if(!(v[i] = ln_side(c_arg(a, i), s))) return 0;
    cx t = v[0];
    for(int i = 1; i < n; i++) t = c_add(t, v[i]);
    return t;
}

/* AS2: ln of both sides when each is a product of positive numbers and powers of them (3^x = 20: x ln 3 = ln 20), or 0 */
cx cas_ln_both(cx eq, int s)
{
    if(c_type(eq) != C_REL || c_kind(eq) != R_EQ) return 0;
    int e0 = cas_error;
    cx l = ln_side(c_arg(eq, 0), s), r = l ? ln_side(c_arg(eq, 1), s) : 0;
    if(cas_error || !l || !r) { cas_error = e0; return 0; }      /* (not simplified: ln 20 stays ln 20) */
    return c_rel(R_EQ, l, r);
}

/* AS2: the Working of an equation in exponentials of one base (2^(2x) - 5 2^x + 4 = 0): u = 2^x, the
   quadratic in u, its roots. false when it is not one */
static cx split_exp(cx a, int s)      /* b^(e + c) -> b^c b^e (3^(2x+1) = 3 3^(2x)) */
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    if(c_type(a) == C_POW && c_free_of(c_arg(a, 0), s) && c_type(c_arg(a, 1)) == C_ADD) {
        cx e = c_arg(a, 1), k = ZERO, r = ZERO;
        for(int i = 0; i < c_n(e); i++) { if(c_free_of(c_arg(e, i), s)) k = c_add(k, c_arg(e, i)); else r = c_add(r, c_arg(e, i)); }
        if(!c_is(k, 0) && !c_is(r, 0)) return c_mul(c_pow(c_arg(a, 0), k), c_pow(c_arg(a, 0), r));
        return a;
    }
    cx v[16];
    bool ch = false;
    for(int i = 0; i < n; i++) { v[i] = split_exp(c_arg(a, i), s); if(v[i] != c_arg(a, i)) ch = true; }
    if(!ch) return a;
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    }
    return a;
}

bool cas_exp_working(cx f, int s)
{
    int e0 = cas_error;
    cx rw, g, gd;
    f = cas_expand(split_exp(f, s));
    cx unit = exp_unit(f, s, &rw);
    if(!unit || cas_error) { cas_error = e0; return false; }
    numden(rw, &g, &gd);
    g = cas_expand(g);
    if(cas_error || !c_free_of(g, s)) { cas_error = e0; return false; }
    cx U = c_sym(20), c[PD + 1];             /* the letter U */
    g = cas_expand(replace(g, c_sym(S_K3), U));
    if(cas_error || cas_poly(g, 20, c, PD) < 2) { cas_error = e0; return false; }
    cas_work("Let U =", unit);
    cas_work("A quadratic in U:", c_rel(R_EQ, g, ZERO));
    cx fac = cas_factor(g);
    if(!cas_error && fac && (c_type(fac) == C_MUL || c_type(fac) == C_POW)) cas_work("Factorise:", c_rel(R_EQ, fac, ZERO));
    cx us = cas_error ? 0 : cas_solve(c_rel(R_EQ, g, ZERO), 20);
    if(us && !cas_error) cas_work("U =", us);
    cas_work("Then each U =", unit);
    cas_error = e0;
    return true;
}

cx cas_solve(cx eq, int s)
{
    cx f = eq;
    if(c_type(eq) == C_REL) {
        if(c_kind(eq) != R_EQ) return 0;
        f = c_sub(c_arg(eq, 0), c_arg(eq, 1));
    }
    approx_used = false;
    nsols = 0;
    int e0 = cas_error;
    solve_expr(f, s, 0);
    if(cas_error && !e0) {
        /* CQ1: sinh, cosh, tanh written with e^x, then as before */
        bool ch = false;
        cx g = hyp_exp(f, s, &ch);
        if(ch) { cas_error = 0; nsols = 0; solve_expr(g, s, 0); }
    }
    if(cas_error && !e0 && c_type(eq) == C_REL) {
        /* AS2: a^(px+q) = b^(rx+s): ln of both sides, then linear (2^x = 3^(x-1): ln 3/(ln 3 - ln 2)) */
        cx l = ln_side(c_arg(eq, 0), s), r = l ? ln_side(c_arg(eq, 1), s) : 0;
        if(l && r) {
            cx d = c_sub(l, r);         /* the side with more x first: a positive x term, ln 3/(ln 3 - ln 2) */
            if(cas_eval(cas_subst(d, s, c_int(1)), NULL) < cas_eval(cas_subst(d, s, c_int(0)), NULL)) d = c_sub(r, l);
            cas_error = 0; nsols = 0; solve_expr(d, s, 0);
        }
    }
    if(cas_error) return 0;
    /* in increasing order when they are numbers */
    for(int i = 1; i < nsols; i++) {
        cx v = sols[i];
        double x = cas_eval(v, NULL);
        int j = i;
        while(j > 0 && cas_eval(sols[j - 1], NULL) > x) { sols[j] = sols[j - 1]; j--; }
        sols[j] = v;
    }
    return c_list(sols, nsols);
}

//--- CQ1: numeric fall-back, tidier forms -----------------------------------------------------------

static double nval(cx f, int s, double x)
{
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[s] = x;
    return cas_eval(f, sv);
}

/* f is exactly 0 at s = v */
static bool zero_at(cx f, int s, cx v)
{
    int e0 = cas_error;
    cx r = cas_simplify(cas_subst(f, s, v));
    if(cas_error || !r) { cas_error = e0; return false; }
    if(c_is(r, 0)) return true;
    if(cas_main_symbol(r) >= 0) return false;
    double d = cas_eval(r, NULL);
    return d == d && fabs(d) < 1e-13;
}

/* a root found as a decimal: p/q or +-sqrt(p/q) when that is exactly a root, else the decimal */
static cx snap_root(cx f, int s, double x)
{
    for(int q = 1; q <= 24; q++) {
        double p = round(x * q);
        if(fabs(x - p / q) < 1e-9 * (1 + fabs(x)) && fabs(p) < 1e9) {
            cx c = c_rat((int64_t)p, q);
            if(zero_at(f, s, c)) return c;
        }
        double p2 = round(x * x * q);
        if(q <= 6 && p2 > 0 && p2 < 1e6 && fabs(x * x - p2 / q) < 1e-9 * (1 + x * x)) {
            cx c = c_sqrt(c_rat((int64_t)p2, q));
            if(x < 0) c = c_neg(c);
            if(c_type(c) != C_NUM && zero_at(f, s, c)) return c;
        }
        for(int k = 0; q <= 6 && k < 2; k++) {        /* WA1: p/q e, p/q pi (ln x = x/e at e) */
            double u = k ? M_PI : M_E, pk = round(x * q / u);
            if(pk != 0 && fabs(x - pk * u / q) < 1e-9 * (1 + fabs(x)) && fabs(pk) < 1e6) {
                cx c = c_mul(c_rat((int64_t)pk, q), c_sym(k ? S_PI : S_E));
                if(zero_at(f, s, c)) return c;
            }
        }
    }
    return c_flt(x);
}

/* Every real root of eq found by sign changes for x from about -1500 to 1500
   (close steps near 0, wider further out), each exact where p/q or a square
   root fits exactly, else a decimal (cas_solve_approx() then says so).
   0 when eq has another letter. */
cx cas_solve_numeric(cx eq, int s)
{
    cx f = eq;
    if(c_type(eq) == C_REL) f = c_sub(c_arg(eq, 0), c_arg(eq, 1));
    for(int q = 0; q < S_PI; q++) if(q != s && !c_free_of(f, q)) return 0;
    if(c_free_of(f, s)) return 0;
    cx g = cas_trig_radians(f);
    cx out[MAXSOL];
    int no = 0;
    enum { N = 4000 };
    double px = 0, pv = NAN, ppx = 0, ppv = NAN;
    approx_used = false;
    for(int i = 0; i <= N && no < MAXSOL; i++) {
        double t = -8.0 + 16.0 * i / N, x = sinh(t), v = nval(g, s, x);
        if(i == N / 2) x = 0, v = nval(g, s, 0);
        bool hit = false;
        double root = 0;
        if(v == 0) {
            /* UX3: exactly 0 here, but not in a run of zeros (e^x underflows to 0 below about -745) */
            double nx = i < N ? nval(g, s, sinh(-8.0 + 16.0 * (i + 1) / N)) : 1;
            hit = (i == 0 || pv != 0) && nx != 0;
            root = x;
        }
        else if(i && isfinite(pv) && isfinite(v) && ((pv < 0 && v > 0) || (pv > 0 && v < 0))) {
            double lo = px, hi = x, flo = pv;
            bool ok = true;
            for(int it = 0; it < 90; it++) {
                double mid = (lo + hi) / 2, fm = nval(g, s, mid);
                if(!isfinite(fm)) { ok = false; break; }
                if(fm == 0) { lo = hi = mid; break; }
                if((flo < 0) == (fm < 0)) { lo = mid; flo = fm; } else hi = mid;
            }
            root = (lo + hi) / 2;
            double fr = nval(g, s, root);
            hit = ok && isfinite(fr) && fabs(fr) < 1e-6 * (1 + fabs(pv) + fabs(v));     /* not a jump */
        }
        if(!hit && i >= 2 && isfinite(ppv) && isfinite(pv) && isfinite(v) && pv != 0 && (ppv < 0) == (pv < 0) && (pv < 0) == (v < 0)
           && fabs(pv) <= fabs(ppv) && fabs(pv) <= fabs(v)) {
            /* WA1: a root that only touches the axis (e^x = ex at 1): the least |f| between the neighbours, if 0 */
            double lo = ppx, hi = x;
            for(int it = 0; it < 120; it++) {
                double m1 = lo + (hi - lo) * 0.381966, m2 = lo + (hi - lo) * 0.618034;
                if(fabs(nval(g, s, m1)) < fabs(nval(g, s, m2))) hi = m2; else lo = m1;
            }
            root = (lo + hi) / 2;
            double fr = nval(g, s, root);
            hit = isfinite(fr) && fabs(fr) < 1e-12 * (1 + fabs(ppv) + fabs(v));
            if(hit) {
                /* sharpen: where f' (central differences) changes sign, so 1.000000016 snaps to 1 */
                double d = 1e-6 * (1 + fabs(root)), l = root - 100 * d, r = root + 100 * d;
                double dl = nval(g, s, l + d) - nval(g, s, l - d), dr = nval(g, s, r + d) - nval(g, s, r - d);
                if(isfinite(dl) && isfinite(dr) && (dl < 0) != (dr < 0)) {
                    for(int it = 0; it < 60; it++) {
                        double m = (l + r) / 2, dm = nval(g, s, m + d) - nval(g, s, m - d);
                        if((dm < 0) == (dl < 0)) { l = m; dl = dm; } else r = m;
                    }
                    double m = (l + r) / 2;
                    if(fabs(nval(g, s, m)) <= fabs(fr) * 10 + 1e-15) root = m;
                }
                /* not where f is undefined (tan x cos x = 1 touches at x = 90 deg, where tan has no value) */
                for(int q = 1; q <= 24 && hit; q++) {
                    double pq = round(root * q);
                    if(fabs(root - pq / q) < 1e-6 * (1 + fabs(root)) && fabs(pq) < 1e9) {
                        int nw = cas_work_n();          /* (cas_undefined_at writes its reason: not wanted here) */
                        if(cas_undefined_at(f, s, c_rat((int64_t)pq, q))) hit = false;
                        cas_work_trim(nw);
                        break;
                    }
                }
            }
        }
        if(hit) {
            cx c = snap_root(f, s, root);
            if(cas_undefined_at(f, s, c)) { ppx = px; ppv = pv; px = x; pv = v; continue; }     /* UX3: a bottom is 0 there (exact test) */
            bool dup = false;
            for(int k = 0; k < no; k++) if(fabs(cas_eval(out[k], NULL) - root) < 1e-9 * (1 + fabs(root))) dup = true;
            if(!dup) { out[no++] = c; if(c_type(c) == C_FLT) approx_used = true; }
        }
        ppx = px; ppv = pv;
        px = x; pv = v;
    }
    return c_list(out, no);
}

static bool surd_in(cx a)
{
    int64_t p, q;
    if(c_type(a) == C_POW && c_rational(c_arg(a, 1), &p, &q) && q == 2) return true;
    for(int i = 0; i < c_n(a); i++) if(surd_in(c_arg(a, i))) return true;
    return false;
}

static bool constant(cx a)
{
    for(int q = 0; q < S_COUNT; q++) if(q != S_PI && q != S_E && !c_free_of(a, q)) return false;
    return true;
}

static bool fn_in(cx a, int f)
{
    if(c_type(a) == C_FN && c_kind(a) == f) return true;
    for(int i = 0; i < c_n(a); i++) if(fn_in(c_arg(a, i), f)) return true;
    return false;
}

/* ln of a product of powers of numbers: the powers come out in front */
static cx ln_apart(cx c)
{
    int64_t p, q;
    if(c_type(c) == C_NUM) return c_fn(F_LN, c);
    if(c_type(c) == C_SYM && c_kind(c) == S_E) return ONE;
    if(c_type(c) == C_POW && c_rational(c_arg(c, 1), &p, &q)) {
        cx in = ln_apart(c_arg(c, 0));
        return in ? c_mul(c_arg(c, 1), in) : 0;
    }
    if(c_type(c) == C_MUL) {
        cx sum = ZERO;
        for(int i = 0; i < c_n(c); i++) {
            cx t = ln_apart(c_arg(c, i));
            if(!t) return 0;
            sum = c_add(sum, t);
        }
        return sum;
    }
    return 0;
}

/* |number| without the bars, ln of roots and fractions of numbers apart,
   sinh/cosh/tanh of a ln worked out, sqrt(u^2) = |u| */
cx cas_tidy(cx a)
{
    int n = c_n(a);
    if(n == 0) return a;
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = cas_tidy(c_arg(a, i));
    if(c_type(a) == C_FN && constant(v[0]) && c_free_of(v[0], S_I)) {
        double d = cas_eval(v[0], NULL);
        int f = c_kind(a);
        if(f == F_ABS && isfinite(d) && d != 0) return d > 0 ? v[0] : c_neg(v[0]);
        if(f == F_LN && isfinite(d) && d > 0) { cx t = ln_apart(v[0]); if(t) return t; }
        if((f == F_SINH || f == F_COSH || f == F_TANH) && fn_in(v[0], F_LN)) {
            cx p = c_pow(c_sym(S_E), v[0]), m = c_pow(c_sym(S_E), c_neg(v[0]));
            cx r = f == F_SINH ? c_div(c_sub(p, m), c_int(2)) : f == F_COSH ? c_div(c_add(p, m), c_int(2)) : c_div(c_sub(p, m), c_add(p, m));
            if(!fn_in(r, F_LN)) return cas_together(r);
        }
    }
    if(c_type(a) == C_POW && c_type(v[0]) == C_POW) {
        int64_t k, p, q;
        if(c_integer(c_arg(v[0], 1), &k) && k > 0 && k % 2 == 0 && c_rational(v[1], &p, &q) && q % 2 == 0) {
            /* (u^k)^(p/q), k even, q even: |u|^(kp/q) */
            cx e = c_mul(c_int(k), v[1]), u = c_arg(v[0], 0);
            int64_t w;
            if(c_integer(e, &w) && w % 2 == 0) return c_pow(u, e);
            return c_pow(c_fn(F_ABS, u), e);
        }
    }
    return rebuild_(a, v, n);
}

static int size_of(cx a)
{
    int k = 1;
    for(int i = 0; i < c_n(a); i++) k += size_of(c_arg(a, i));
    return k;
}

/* one rewriting of the trig in a: 0 tan = sin/cos, 1 cos^2 = 1-sin^2, 2 sin^2 = 1-cos^2,
   3 compound and multiple angles written out, 4 cosh^2 = 1+sinh^2 */
static cx trig_rw(cx a, int how)
{
    int n = c_n(a);
    if(n == 0) return a;
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = trig_rw(c_arg(a, i), how);
    if(how == 0 && c_type(a) == C_FN && c_kind(a) == F_TAN) return c_div(c_fn(F_SIN, v[0]), c_fn(F_COS, v[0]));
    if(c_type(a) == C_POW && c_type(v[0]) == C_FN) {
        int64_t k;
        int f = c_kind(v[0]);
        cx u = c_arg(v[0], 0);
        if(c_integer(v[1], &k) && k % 2 == 0 && k != 0 && k >= -4 && k <= 6) {
            cx sq = 0;
            if(how == 1 && f == F_COS) sq = c_sub(ONE, c_powi(c_fn(F_SIN, u), 2));
            if(how == 2 && f == F_SIN) sq = c_sub(ONE, c_powi(c_fn(F_COS, u), 2));
            if(how == 4 && f == F_COSH) sq = c_add(ONE, c_powi(c_fn(F_SINH, u), 2));
            if(sq) return c_powi(sq, (int)(k / 2));
        }
    }
    return rebuild_(a, v, n);
}

static cx trig_step(cx a, int how)
{
    int e0 = cas_error;
    cx r = how == 3 ? cas_trigexpand(a) : trig_rw(a, how);
    if(r && !cas_error) r = cas_simplify(r);
    if(!r || cas_error) { cas_error = e0; return 0; }
    return r;
}

/* simplify( as typed: cas_simplify, then the forms a mark scheme prints: a
   surd or complex bottom made rational, |x| for sqrt(x^2), trig identities
   tried one and two deep and kept only when the result is shorter */
cx cas_simplify_more(cx a)
{
    if(c_type(a) == C_REL) return c_rel(c_kind(a), cas_simplify_more(c_arg(a, 0)), cas_simplify_more(c_arg(a, 1)));
    if(c_type(a) == C_LIST) {
        int cnt = c_n(a);
        cx v[cnt ? cnt : 1];
        for(int i = 0; i < cnt; i++) v[i] = cas_simplify_more(c_arg(a, i));
        return c_list(v, cnt);
    }
    cx t = cas_simplify(cas_tidy(a));
    if(cas_error || !t) return 0;
    cx n, d;
    numden(t, &n, &d);
    n = cas_expand(n); d = cas_expand(d);
    if(!cas_error && cas_main_symbol(d) < 0 && c_type(d) != C_NUM && c_type(d) != C_FLT && !c_has_float(d)) {
        bool cplx = !c_free_of(d, S_I);
        for(int pass = 0; pass < 3 && (cplx ? !c_free_of(d, S_I) : surd_in(d)) && !cas_error; pass++) {
            cx conj;
            if(cplx) conj = cas_subst(d, S_I, c_neg(c_sym(S_I)));
            else if(c_type(d) == C_ADD) {
                cx w[16];
                int k = c_n(d) < 16 ? c_n(d) : 16;
                bool flipped = false;
                for(int i = 0; i < k; i++) {
                    w[i] = c_arg(d, i);
                    if(surd_in(w[i]) && !flipped) { w[i] = c_neg(w[i]); flipped = true; }
                }
                conj = c_sum(w, k);
                bool allneg = true;
                for(int i = 0; i < k; i++) if(cas_eval(w[i], NULL) > 0) allneg = false;
                if(allneg) conj = c_neg(conj);
            }
            else conj = d;
            cas_work("Multiply top and bottom by", conj);
            n = cas_expand(c_mul(n, conj));
            d = cas_expand(c_mul(d, conj));
        }
        if(cas_error) return 0;
        if(c_type(d) == C_NUM) t = cas_expand(c_div(n, d));
    }
    if(cas_error) return 0;
    bool trig = false;
    for(int f = F_SIN; f <= F_TANH; f++) if(f <= F_TAN || f >= F_SINH) trig = trig || fn_in(t, f);
    if(trig && size_of(t) <= 80) {
        cx best = t;
        int bs = size_of(t);
        for(int i = 0; i < 5; i++) {
            cx c1 = trig_step(t, i);
            if(!c1 || c_cmp(c1, t) == 0) continue;
            int s1 = size_of(c1);
            if(s1 < bs) { best = c1; bs = s1; }
            if(s1 > 120) continue;
            for(int j = 0; j < 5; j++) {
                if(j == i) continue;
                cx c2 = trig_step(c1, j);
                if(!c2) continue;
                int s2 = size_of(c2);
                if(s2 < bs) { best = c2; bs = s2; }
            }
        }
        t = best;
    }
    return t;
}

/* A sum of fractions (a quotient rule's two terms) as one fraction over the
   lowest common bottom; the bottom stays in its factors: -2/(x-1)^2 */
/* s or e in a negative power somewhere in a */
static bool neg_pow_in(cx a, int s)
{
    if(c_type(a) == C_POW && (!c_free_of(c_arg(a, 0), s) || !c_free_of(c_arg(a, 0), S_E)) && c_type(c_arg(a, 1)) == C_NUM && c_float(c_arg(a, 1)) < 0) return true;
    for(int i = 0; i < c_n(a); i++) if(neg_pow_in(c_arg(a, i), s)) return true;
    return false;
}

/* WA1: a common e^u or x^n taken out of a quotient's top: (x e^x - e^x)/x^2 -> e^x(x-1)/x^2 */
cx cas_top_common(cx r, int s)
{
    if(c_type(r) != C_MUL) return r;
    bool quot = false;
    for(int i = 0; i < c_n(r); i++) if(c_type(c_arg(r, i)) == C_POW && c_type(c_arg(c_arg(r, i), 1)) == C_NUM && c_float(c_arg(c_arg(r, i), 1)) < 0) quot = true;
    if(!quot) return r;
    int n = c_n(r), e0 = cas_error;
    cx v[n];
    bool ch = false;
    for(int i = 0; i < n; i++) {
        cx f = c_arg(r, i);
        v[i] = f;
        if(c_type(f) != C_ADD) continue;
        cx t0 = c_arg(f, 0);
        for(int k = 0; k < (c_type(t0) == C_MUL ? c_n(t0) : 1); k++) {
            cx f0 = c_type(t0) == C_MUL ? c_arg(t0, k) : t0, b = c_type(f0) == C_POW ? c_arg(f0, 0) : f0;
            int64_t pn = 1;
            bool ok = (c_type(f0) == C_POW && c_type(b) == C_SYM && c_kind(b) == S_E)
                   || (c_type(b) == C_SYM && c_kind(b) == s && (f0 == b || (c_integer(c_arg(f0, 1), &pn) && pn > 0)));
            if(!ok) continue;
            cx q = cas_expand(c_div(f, f0));
            if(cas_error) { cas_error = e0; return r; }
            if(neg_pow_in(q, s) || c_type(q) != C_ADD) continue;
            v[i] = c_mul(f0, q);
            ch = true;
            break;
        }
    }
    return ch ? c_prod(v, n) : r;
}

cx cas_one_fraction(cx r)
{
    if(c_type(r) == C_MUL) {
        int n = c_n(r);
        cx v[n];
        bool ch = false;
        for(int i = 0; i < n; i++) {
            cx f = c_arg(r, i);
            v[i] = f;
            if(c_type(f) == C_ADD) v[i] = cas_one_fraction(f);
            else if(c_type(f) == C_POW && c_type(c_arg(f, 0)) == C_ADD) v[i] = c_pow(cas_one_fraction(c_arg(f, 0)), c_arg(f, 1));
            if(v[i] != f) ch = true;
        }
        return ch ? c_prod(v, n) : r;
    }
    if(c_type(r) != C_ADD) return r;
    enum { MB = 12 };
    cx base[MB], ex[MB];
    int nb = 0, with = 0;
    for(int i = 0; i < c_n(r); i++) {
        cx t = c_arg(r, i);
        int nf = c_type(t) == C_MUL ? c_n(t) : 1;
        bool any = false;
        for(int k = 0; k < nf; k++) {
            cx f = c_type(t) == C_MUL ? c_arg(t, k) : t;
            if(c_type(f) != C_POW || c_type(c_arg(f, 1)) != C_NUM || c_float(c_arg(f, 1)) >= 0 || c_type(c_arg(f, 0)) == C_NUM) continue;
            cx b = c_arg(f, 0), e = c_neg(c_arg(f, 1));
            any = true;
            int j = 0;
            for(; j < nb; j++) if(c_cmp(base[j], b) == 0) break;
            if(j == nb) { if(nb == MB) return r; base[nb] = b; ex[nb++] = e; }
            else if(c_float(e) > c_float(ex[j])) ex[j] = e;
        }
        with += any;
    }
    if(with == 0 || nb == 0) return r;
    cx lcd = ONE;
    for(int j = 0; j < nb; j++) lcd = c_mul(lcd, c_pow(base[j], ex[j]));
    cx N = ZERO;
    for(int i = 0; i < c_n(r); i++) N = c_add(N, cas_expand(c_mul(c_arg(r, i), lcd)));
    if(c_type(N) == C_ADD) N = pythagoras(N);
    if(cas_error) return r;
    if(c_is(N, 0)) return N;
    /* the top is one of the bottom's factors (or minus it): cancel */
    for(int j = 0; j < nb; j++) {
        int64_t k;
        if(!c_integer(ex[j], &k) || k < 1 || c_type(base[j]) != C_ADD) continue;
        cx eb = cas_expand(base[j]);
        int sg = c_cmp(N, eb) == 0 ? 1 : c_cmp(N, cas_expand(c_neg(eb))) == 0 ? -1 : 0;
        if(sg) { N = c_int(sg); ex[j] = c_int(k - 1); break; }
    }
    /* fractions inside the top go under the bar */
    int64_t L = 1;
    for(int i = 0; i < (c_type(N) == C_ADD ? c_n(N) : 1); i++) {
        cx t = c_type(N) == C_ADD ? c_arg(N, i) : N, c0 = c_type(t) == C_MUL ? c_arg(t, 0) : t;
        int64_t p, q;
        if(c_rational(c0, &p, &q) && q > 1 && L < 100000) { int64_t g = L, b = q; while(b) { int64_t m = g % b; g = b; b = m; } L = L / g * q; }
    }
    if(L > 1) N = cas_expand(c_mul(N, c_int(L)));
    cx out = N;
    if(L > 1) out = c_raw(C_MUL, (cx[]){ c_rat(1, L), N }, 2);
    cx den = ONE;
    for(int j = 0; j < nb; j++) den = c_mul(den, c_pow(base[j], c_neg(ex[j])));
    if(L > 1 && c_type(N) == C_ADD) {
        /* (1/L) * sum * bottoms, kept as written */
        cx w[MB + 2];
        int o = 0;
        w[o++] = c_rat(1, L); w[o++] = N;
        if(c_type(den) == C_MUL) for(int k = 0; k < c_n(den) && o < MB + 2; k++) w[o++] = c_arg(den, k);
        else if(!c_is(den, 1)) w[o++] = den;
        return c_raw(C_MUL, w, o);
    }
    return c_mul(out, den);
}

