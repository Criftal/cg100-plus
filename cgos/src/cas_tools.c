/* CG100+ symbolic core, part 9: small A-level tools on top of the engines.
   compsq (ALG05), polydiv (ALG07), sumseries (CLC07), newton (NUM03),
   trap (NUM01), implicit and parametric dy/dx (CLC03, CLC04), verify (ALG10).
   Each logs its Working lines. */
#include "cas.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define ZERO c_int(0)
#define ONE c_int(1)

/* a x^2 + b x + c  ->  a (x + p)^2 + q */
cx cas_compsq(cx f, int s)
{
    cx c[3];
    if(cas_poly(f, s, c, 2) != 2) return 0;
    cx a = c[2], p = cas_simplify(c_div(c[1], c_mul(c_int(2), a)));
    cx q = cas_simplify(c_sub(c[0], c_div(c_mul(c[1], c[1]), c_mul(c_int(4), a))));
    cx sq = c_powi(c_add(c_sym(s), p), 2);
    cx r = c_add(c_is(a, 1) ? sq : c_raw(C_MUL, (cx[]){ a, sq }, 2), q);
    cas_work("Turning point:", c_list((cx[]){ c_neg(p), q }, 2));
    cas_work("Discriminant:", cas_simplify(c_sub(c_mul(c[1], c[1]), c_mul(c_int(4), c_mul(a, c[0])))));
    return r;
}

#define PD 16
/* p / d: {quotient, remainder} */
cx cas_polydiv(cx p, cx d, int s)
{
    cx pc[PD + 1], dc[PD + 1], qc[PD + 1];
    int dp = cas_poly(p, s, pc, PD), dd = cas_poly(d, s, dc, PD);
    if(dp < 0 || dd < 1) return 0;
    cx q = ZERO, r;
    if(dp >= dd) {
        cx qt[PD + 1];
        int nq = 0;
        for(int k = dp - dd; k >= 0; k--) {
            qc[k] = cas_simplify(c_div(pc[k + dd], dc[dd]));
            for(int j = 0; j <= dd; j++) pc[k + j] = cas_simplify(c_sub(pc[k + j], c_mul(qc[k], dc[j])));
            if(!c_is(qc[k], 0)) qt[nq++] = c_mul(qc[k], c_powi(c_sym(s), k));
        }
        q = c_sum(qt, nq);
        dp = dd - 1;
    }
    cx rt[PD + 1];
    int nr = 0;
    for(int k = dp; k >= 0; k--) if(!c_is(pc[k], 0)) rt[nr++] = c_mul(pc[k], c_powi(c_sym(s), k));
    r = c_sum(rt, nr);
    cas_work("Quotient:", q);
    cas_work("Remainder:", r);
    if(c_is(r, 0)) cas_work("Remainder 0: it is a factor", 0);
    return c_list((cx[]){ q, r }, 2);
}

/* sum of k^j for k = 1..N, j = 0..4 */
static cx power_sum(int j, cx N)
{
    cx N1 = c_add(N, ONE);
    switch(j) {
    case 0: return N;
    case 1: return c_div(c_mul(N, N1), c_int(2));
    case 2: return c_div(c_mul(c_mul(N, N1), c_add(c_mul(c_int(2), N), ONE)), c_int(6));
    case 3: return c_div(c_mul(c_powi(N, 2), c_powi(N1, 2)), c_int(4));
    case 4: return c_div(c_mul(c_mul(c_mul(N, N1), c_add(c_mul(c_int(2), N), ONE)),
                               c_sub(c_add(c_mul(c_int(3), c_powi(N, 2)), c_mul(c_int(3), N)), ONE)), c_int(30));
    }
    return 0;
}

/* sum of f for s = lo .. hi (hi may be a letter): polynomials up to degree 4
   and geometric terms k c^(m s + q); the result factorised */
static cx sumseries_sym(cx f, int s, cx lo, cx hi);
cx cas_sumseries(cx f, int s, cx lo, cx hi)
{
    int e0 = cas_error;
    cx r = sumseries_sym(f, s, lo, hi);
    int64_t a, b;
    if(r && !cas_error) return r;
    /* UX8: a term the sum formulas do not cover (nCr, r!): whole-number limits, term by term */
    if(!c_integer(lo, &a) || !c_integer(hi, &b) || b < a || b - a > 200) return r;
    cas_error = e0;
    cx t = ZERO;
    for(int64_t i = a; i <= b && !cas_error; i++) t = c_add(t, cas_simplify(cas_subst(f, s, c_int(i))));
    return cas_error ? 0 : t;
}
static cx sumseries_sym(cx f, int s, cx lo, cx hi)
{
    cx g = cas_expand(f), terms[24], out[24];
    int n = c_type(g) == C_ADD ? c_n(g) : 1, no = 0;
    cx lo1 = c_sub(lo, ONE);
    bool geo = false;
    for(int i = 0; i < n && i < 24; i++) terms[i] = c_type(g) == C_ADD ? c_arg(g, i) : g;
    for(int i = 0; i < n && i < 24; i++) {
        cx t = terms[i], pc[5];
        int d = cas_poly(t, s, pc, 4);
        if(d >= 0) {
            for(int j = 0; j <= d; j++) {
                if(c_is(pc[j], 0)) continue;
                cx up = power_sum(j, hi), dn = c_is(lo, 1) ? ZERO : power_sum(j, lo1);
                out[no++] = c_mul(pc[j], c_sub(up, dn));
            }
            continue;
        }
        /* k * c^(m s + q) */
        cx k = ONE, u = t;
        if(c_type(t) == C_MUL) {
            cx kv[8]; int nk = 0; u = 0;
            for(int j = 0; j < c_n(t) && nk < 8; j++) { cx x = c_arg(t, j); if(c_free_of(x, s)) kv[nk++] = x; else if(!u) u = x; else return 0; }
            k = c_prod(kv, nk);
            if(!u) return 0;
        }
        cx e[2];
        if(c_type(u) != C_POW || !c_free_of(c_arg(u, 0), s) || cas_poly(c_arg(u, 1), s, e, 1) != 1) return 0;
        cx base = c_arg(u, 0), ratio = c_pow(base, e[1]);
        cx first = c_mul(k, c_pow(base, c_add(c_mul(e[1], lo), e[0])));
        cx count = c_add(c_sub(hi, lo), ONE);
        geo = true;
        /* UX4: as taught: a, r, n, the sum formula, the numbers put in */
        cx a1 = cas_simplify(first), r1 = cas_simplify(ratio), n1 = cas_simplify(count);
        if(c_type(hi) == C_SYM && c_kind(hi) == S_INF) {
            double rv = cas_eval(ratio, NULL);
            cas_work_text("Geometric:", "a = \x06" "0, r = \x06" "1", (cx[]){ a1, r1 }, 2);
            if(!(fabs(rv) < 1)) { cas_error = CAS_MATH; return 0; }
            cas_work_text("Sum to infinity:", "S = \x01" "a\x02" "1 - r\x03 = \x01\x06" "0\x02" "1 - \x06" "1\x03", (cx[]){ a1, r1 }, 2);
            out[no++] = c_div(first, c_sub(ONE, ratio));
        }
        else {
            cas_work_text("Geometric:", "a = \x06" "0, r = \x06" "1, n = \x06" "2", (cx[]){ a1, r1, n1 }, 3);
            cas_work_text("Sum of n terms:", "S = \x01" "a(1 - r\x04n\x03)\x02" "1 - r\x03 = \x01\x06" "0(1 - \x06" "1\x04\x06" "2\x03)\x02" "1 - \x06" "1\x03",
                          (cx[]){ a1, r1, n1 }, 3);
            out[no++] = c_div(c_mul(first, c_sub(c_pow(ratio, count), ONE)), c_sub(ratio, ONE));
        }
    }
    if(!no) return ZERO;
    cx r = c_sum(out, no);
    if(geo) return cas_tidy_surd(cas_simplify(r));      /* UX4: rationalised, the common number out */
    cas_work("Standard results for the sums of r, r\xe5\xc2" ", r\xe5\xc3", 0);
    cx ex = cas_expand(r);
    cx fa = cas_factor(ex);
    return fa ? fa : ex;
}

int cas_iter_first = 1;
/* PFIX3: the iteration's own names: x with subscript n, n+1, and a number */
#define XN   "x\xE5\xDE"
#define XN1  "x\xE5\xDE\xE5\xDB\xE5\xCE"
static int x_sub(char *out, int size, int m)
{
    char dg[8];
    snprintf(dg, sizeof dg, "%d", m);
    int sl = snprintf(out, size, "x");
    for(char const *p = dg; *p && sl < size - 3; p++) sl += snprintf(out + sl, size - sl, *p == '1' ? "\xe5\xd1" : "\xe7%c", *p);
    return sl;
}
/* f with x as x-sub-n (a Formula Solver slot named that way: cas_show writes it) */
#define XN_SLOT 14
static cx as_xn(cx f, int s)
{
    cas_slot_name[XN_SLOT] = XN;
    return cas_subst(f, s, c_sym(S_F0 + XN_SLOT));
}
/* no x under a fraction bar (a power below 0 of something with x in it) */
static bool no_x_below(cx a, int s)
{
    if(c_type(a) == C_POW && !c_free_of(c_arg(a, 0), s)) {
        double e = cas_eval(c_arg(a, 1), NULL);
        if(!(e >= 0)) return false;
    }
    for(int i = 0; i < c_n(a); i++) if(!no_x_below(c_arg(a, i), s)) return false;
    return true;
}

/* Newton-Raphson from x0: the iterates (decimals). first: the start's number (0: x0, 1: x1, as the question
   names it). PFIX3: the Working has the general step with f and f' put in, then made one fraction, as a
   mark scheme prints it (AQA 7357/1 Jun25 Q15b), before the numbers */
cx cas_newton(cx f, int s, cx x0, int n, int first)
{
    cx d = cas_simplify(cas_diff(f, s)), it[24];
    double sv[S_COUNT], x = cas_eval(x0, NULL);
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    if(!isfinite(x) || n < 1 || n > 20) return 0;
    cas_work("f'(x)=", d);
    cas_work("Each step: new x = x - f(x)/f'(x)", 0);     /* TPL1: then each step with its numbers, as a mark scheme writes it */
    {
        int e0 = cas_error;
        cx xn = as_xn(c_sym(s), s), fn = as_xn(f, s), dn = as_xn(d, s);
        cas_work_text("", XN1 " = \x06" "0 - \x01\x06" "1\x02\x06" "2\x03", (cx[]){ xn, fn, dn }, 3);
        if(no_x_below(d, s) && no_x_below(f, s)) {
            cx top = cas_expand(c_sub(c_mul(xn, dn), fn));
            if(top && !cas_error) {
                cas_work_text("", "= \x01\x06" "0(\x06" "1) - (\x06" "2)\x02\x06" "1\x03", (cx[]){ xn, dn, fn }, 3);
                cas_work_text("", "= \x01\x06" "0\x02\x06" "1\x03", (cx[]){ top, dn }, 2);
            }
        }
        cas_error = e0;
    }
    int k = 0;
    it[k++] = c_flt(x);
    for(int i = 0; i < n; i++) {
        sv[s] = x;
        double fv = cas_eval(f, sv), dv = cas_eval(d, sv);
        if(!isfinite(fv) || !isfinite(dv)) { cas_work("f or f' has no value here: it fails", 0); break; }
        if(dv == 0) { cas_work("f'(x)=0 here: it fails (a turning point)", 0); break; }
        double nx = x - fv / dv;
        {
            char t[80];
            int sl = x_sub(t, sizeof t, k + first);         /* PFIX3: named from the start's number */
            snprintf(t + sl, sizeof t - sl, " = \x06" "0 - \x01\x06" "1\x02\x06" "2\x03 = \x06" "3");
            cas_work_text("", t, (cx[]){ c_flt(x), c_flt(fv), c_flt(dv), c_flt(nx) }, 4);
        }
        it[k++] = c_flt(nx);
        if(fabs(nx - x) < 1e-12 * (1 + fabs(nx))) { x = nx; break; }
        if(fabs(nx) > 1e12) { cas_work("The iterates grow: it diverges", 0); break; }
        x = nx;
    }
    return c_list(it, k);
}

/* NOV0FIX2: the rule with the values put in, as a student writes it: 0.4/2(-3+0+2(-2.943-2.752)) */
#define TRAP_NUM(out, size, x) snprintf(out, size, dec4 ? "%.4g" : "%.10g", x)
static void trap_line(double h, double const *y, int n, bool dec4)
{
    char t[72], v[24];
    int k = TRAP_NUM(t, sizeof t, h);
    k += snprintf(t + k, sizeof t - k, "/2(");
    TRAP_NUM(v, sizeof v, y[0]); k += snprintf(t + k, sizeof t - k, "%s", v);
    TRAP_NUM(v, sizeof v, y[n]); k += snprintf(t + k, sizeof t - k, "%s%s", y[n] < 0 ? "" : "+", v);
    if(n > 1) {
        k += snprintf(t + k, sizeof t - k, "%s+2(", k > 30 ? " " : "");
        for(int i = 1; i < n; i++) {
            TRAP_NUM(v, sizeof v, y[i]);
            k += snprintf(t + k, sizeof t - k, "%s%s", i > 1 && y[i] >= 0 ? "+" : "", v);
        }
        k += snprintf(t + k, sizeof t - k, ")");
    }
    k += snprintf(t + k, sizeof t - k, ")");
    if(k < (int)sizeof t - 1) cas_work(t, 0);       /* too long to show: the rule's words alone */
}

/* NOV0FIX2: the rule on a table's y values (equally spaced, from a to b) */
cx cas_trap_list(cx ys, cx a, cx b)
{
    double av = cas_eval(a, NULL), bv = cas_eval(b, NULL), y[51];
    int n = c_type(ys) == C_LIST ? c_n(ys) - 1 : 0;
    if(!isfinite(av) || !isfinite(bv) || n < 1 || n > 50) return 0;
    double h = (bv - av) / n, sum = 0;
    for(int i = 0; i <= n; i++) {
        y[i] = cas_eval(c_arg(ys, i), NULL);
        if(!isfinite(y[i])) return 0;
        sum += (i == 0 || i == n) ? y[i] : 2 * y[i];
    }
    cas_work("h=", c_flt(h));
    cas_work("h/2 (first + last + 2(the rest))", 0);
    trap_line(h, y, n, false);
    return c_flt(sum * h / 2);
}

/* trapezium rule with n strips */
cx cas_trap(cx f, int s, cx a, cx b, int n)
{
    double sv[S_COUNT], av = cas_eval(a, NULL), bv = cas_eval(b, NULL);
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    if(!isfinite(av) || !isfinite(bv) || n < 1 || n > 200) return 0;
    double h = (bv - av) / n, sum = 0, yv[9];
    cx ys[9];
    for(int i = 0; i <= n; i++) {
        sv[s] = av + i * h;
        double y = cas_eval(f, sv);
        if(!isfinite(y)) { cas_error = CAS_MATH; return 0; }
        sum += (i == 0 || i == n) ? y : 2 * y;
        if(i < 9) { ys[i] = c_flt(y); yv[i] = y; }
    }
    cas_work("h=", cas_simplify(c_div(c_sub(b, a), c_int(n))));
    cas_work("Ordinates:", c_list(ys, n + 1 < 9 ? n + 1 : 9));
    cas_work("h/2 (first + last + 2(the rest))", 0);
    if(n < 9) trap_line(h, yv, n, true);          /* NOV0FIX2: the values put in (4 s.f.) */
    /* over or under: the sign of f'' on the interval */
    cx d2 = cas_diff(cas_diff(f, s), s);
    int pos = 0, neg = 0;
    for(int i = 0; i <= 40; i++) {
        sv[s] = av + (bv - av) * i / 40;
        double v = cas_eval(d2, sv);
        if(v > 1e-12) pos++; else if(v < -1e-12) neg++;
    }
    if(pos && !neg) cas_work("Curve convex (f''>0): an overestimate", 0);
    else if(neg && !pos) cas_work("Curve concave (f''<0): an underestimate", 0);
    return c_flt(sum * h / 2);
}

/* F(x, y) = 0: dy/dx = -Fx/Fy (PFIX4: the Working term by term, below lt_ref) */

/* x(t), y(t): dy/dx = (dy/dt)/(dx/dt) */
cx cas_paramdiff(cx x, cx y, int ts)
{
    cx dx = cas_diff(x, ts), dy = cas_diff(y, ts);
    if(c_is(cas_simplify(dx), 0)) return 0;
    cas_work("dx/dt=", dx);
    cas_work("dy/dt=", dy);
    return cas_simplify(c_div(dy, dx));
}

/* 1 identical (symbolically), 2 equal at every point tried, 0 not: *where = a value they differ at */
int cas_verify(cx l, cx r, int s, double *where)
{
    cx d = cas_simplify(cas_expand(c_sub(l, r)));
    if(c_is(d, 0)) return 1;
    static double const pts[] = { 0.37, 1.29, 2.71, -0.83, 0.61, 3.3, -1.7, 0.13, 4.4, -3.9 };
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.3 + 0.17 * i;
    int good = 0;
    for(unsigned i = 0; i < sizeof pts / sizeof *pts; i++) {
        if(s >= 0) sv[s] = pts[i];
        double a = cas_eval(l, sv), b = cas_eval(r, sv);
        if(!isfinite(a) || !isfinite(b)) continue;
        if(fabs(a - b) > 1e-9 * (1 + fabs(a) + fabs(b))) { *where = pts[i]; return 0; }
        good++;
    }
    return good >= 3 ? 2 : 0;
}

//--- Batch 2: limit, inverse, trig expand, rationalise, combine logs, sign change --------------

static void frac_split(cx a, cx *nu, cx *de)
{
    cx nv[32], dv[32];
    int nn = 0, nd = 0, n = c_type(a) == C_MUL ? c_n(a) : 1;
    for(int i = 0; i < n && i < 32; i++) {
        cx t = c_type(a) == C_MUL ? c_arg(a, i) : a;
        if(c_type(t) == C_POW && c_type(c_arg(t, 1)) == C_NUM && c_float(c_arg(t, 1)) < 0) dv[nd++] = c_pow(c_arg(t, 0), c_neg(c_arg(t, 1)));
        else nv[nn++] = t;
    }
    *nu = c_prod(nv, nn);
    *de = c_prod(dv, nd);
}

/* the value of e at s = a, or 0 when it has none (errors swallowed) */
static cx value_at(cx e, int s, cx a, double *v)
{
    int e0 = cas_error;
    cx r = cas_simplify(cas_subst(e, s, a));
    if(cas_error) { cas_error = e0; return 0; }
    *v = cas_eval(r, NULL);
    bool letters = false;
    for(int q = 0; q < S_PI; q++) if(!c_free_of(r, q)) letters = true;
    if(!letters && !isfinite(*v)) return 0;
    return r;
}

/* lim f as s -> a (a finite): substitution, then L'Hopital on top/bottom */
cx cas_limit(cx f, int s, cx a)
{
    double v;
    cx r = value_at(f, s, a, &v);
    if(r) { cas_work("Substituting gives a value", 0); return r; }
    cx nu, de;
    frac_split(cas_together(f), &nu, &de);
    for(int k = 0; k < 6; k++) {
        double nv, dv;
        cx n0 = value_at(nu, s, a, &nv), d0 = value_at(de, s, a, &dv);
        if(!n0 || !d0) return 0;
        if(!c_is(d0, 0)) return cas_simplify(c_div(n0, d0));
        if(!c_is(n0, 0)) { cas_work("Top is not 0 but the bottom is: no finite limit", 0); cas_error = CAS_MATH; return 0; }
        cas_work(k ? "Still 0/0: differentiate again" : "0/0: differentiate top and bottom", 0);
        nu = cas_simplify(cas_diff(nu, s));
        de = cas_simplify(cas_diff(de, s));
        cas_work("Top:", nu);
        cas_work("Bottom:", de);
    }
    return 0;
}

/* compound and multiple angles written out */
static cx texp(cx a, int depth)
{
    int n = c_n(a);
    if(!n || depth > 8) return a;
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = texp(c_arg(a, i), depth + 1);
    if(c_type(a) == C_FN && (c_kind(a) == F_SIN || c_kind(a) == F_COS || c_kind(a) == F_TAN)) {
        cx u = v[0], A = 0, B = 0;
        int64_t k;
        if(c_type(u) == C_ADD) {
            A = c_arg(u, 0);
            cx rest[16];
            int nr = 0;
            for(int i = 1; i < c_n(u) && nr < 16; i++) rest[nr++] = c_arg(u, i);
            B = c_sum(rest, nr);
        }
        else if(c_type(u) == C_MUL && c_integer(c_arg(u, 0), &k) && (k >= 2 || k <= -2) && k < 8 && k > -8) {
            cx w = c_div(u, c_arg(u, 0));
            if(k < 0) return texp(c_fn(c_kind(a), u), depth + 1);      /* the sign comes out in c_fn */
            A = c_mul(c_int(k - 1), w); B = w;
        }
        if(A) {
            cx sA = texp(c_fn(F_SIN, A), depth + 1), cA = texp(c_fn(F_COS, A), depth + 1);
            cx sB = texp(c_fn(F_SIN, B), depth + 1), cB = texp(c_fn(F_COS, B), depth + 1);
            if(c_kind(a) == F_SIN) return c_add(c_mul(sA, cB), c_mul(cA, sB));
            if(c_kind(a) == F_COS) return c_sub(c_mul(cA, cB), c_mul(sA, sB));
            cx tA = texp(c_fn(F_TAN, A), depth + 1), tB = texp(c_fn(F_TAN, B), depth + 1);
            return c_div(c_add(tA, tB), c_sub(ONE, c_mul(tA, tB)));
        }
        return c_fn(c_kind(a), u);
    }
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}
static bool has_tan(cx a)
{
    if(c_type(a) == C_FN && c_kind(a) == F_TAN) return true;
    for(int i = 0; i < c_n(a); i++) if(has_tan(c_arg(a, i))) return true;
    return false;
}
cx cas_trigexpand(cx f)
{
    cx r = texp(f, 0);
    if(cas_error) return 0;
    /* tan(A+B) stays one fraction: expanding would split it in two */
    return has_tan(r) ? cas_together(r) : cas_expand(r);
}

static bool has_surd(cx a)
{
    int64_t p, q;
    if(c_type(a) == C_POW && c_rational(c_arg(a, 1), &p, &q) && q == 2) return true;
    for(int i = 0; i < c_n(a); i++) if(has_surd(c_arg(a, i))) return true;
    return false;
}

/* a surd bottom p + q made rational with its conjugate */
cx cas_rationalise(cx f)
{
    cx nu, de;
    frac_split(f, &nu, &de);
    de = cas_expand(de);
    if(!has_surd(de)) return 0;
    for(int pass = 0; pass < 3 && has_surd(de); pass++) {
        cx conj;
        if(c_type(de) == C_ADD && c_n(de) >= 2) {
            /* the surd terms change sign */
            cx t[16];
            int n = c_n(de) < 16 ? c_n(de) : 16;
            bool flipped = false;
            for(int i = 0; i < n; i++) {
                t[i] = c_arg(de, i);
                if(has_surd(t[i]) && !flipped) { t[i] = c_neg(t[i]); flipped = true; }
            }
            conj = c_sum(t, n);
        }
        else conj = de;                    /* k sqrt(a): times itself */
        cas_work("Multiply top and bottom by", conj);
        nu = cas_expand(c_mul(nu, conj));
        de = cas_expand(c_mul(de, conj));
        if(cas_error) return 0;
    }
    return cas_simplify(c_div(nu, de));
}

/* UX4: a surd bottom made rational and the common number taken out, as a mark scheme writes it:
   -30 sqrt(2)/(-128+64 sqrt(2)) is 15(1+sqrt(2))/32. v as it was when that is not shorter or not possible */
static int64_t tgcd(int64_t a, int64_t b) { if(a < 0) a = -a; if(b < 0) b = -b; while(b) { int64_t r = a % b; a = b; b = r; } return a; }
cx cas_tidy_surd(cx v)
{
    if(!v || !has_surd(v)) return v;
    int w = cas_work_n(), err = cas_error;
    cx nu0, de0;
    frac_split(v, &nu0, &de0);
    cx r = has_surd(cas_expand(de0)) ? cas_rationalise(v) : v;
    cas_work_trim(w);
    if(cas_error || !r) { cas_error = err; return v; }
    cx s = cas_expand(r);
    if(cas_error || c_type(s) != C_ADD || c_n(s) > 16) { cas_error = err; return r; }
    /* the terms' numbers: p/q each; G their tops' gcd, L their bottoms' lcm */
    int64_t G = 0, L = 1;
    bool neg = true;
    for(int i = 0; i < c_n(s); i++) {
        cx t = c_arg(s, i), k = t;
        if(c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM) k = c_arg(t, 0);
        int64_t p = 1, q = 1;
        if(c_type(k) == C_NUM && !c_rational(k, &p, &q)) return r;
        if(c_type(k) != C_NUM) { p = 1; q = 1; }
        if(c_has_float(t)) return r;
        if(p > 0) neg = false;
        G = tgcd(G, p);
        if(L / tgcd(L, q) > 1000000 / q) return r;
        L = L / tgcd(L, q) * q;
    }
    if(!G) return r;
    if(neg) G = -G;
    cx k = c_rat(G, L);
    if(c_is(k, 1)) return r;
    cx rest = cas_expand(c_mul(s, c_rat(L, G)));
    if(cas_error) { cas_error = err; return r; }
    cx out = c_raw(C_MUL, (cx[]){ k, rest }, 2);
    char a[200], b[200];
    return cas_text(out, a, sizeof a) <= cas_text(v, b, sizeof b) + 6 ? out : r;
}

/* k ln a + m ln b + ... -> ln(a^k b^m ...) (+ the terms that are not logs) */
/* PFIX4: logs of one base together: k ln a = ln a^k, ln a + ln b = ln ab; log_3(2x) - log_3(x) is
   (ln 2x - ln x)/ln 3, so the terms are grouped by what multiplies their ln (1/ln 3: base 3) */
static bool no_letters(cx a)
{
    for(int q = 0; q < S_PI; q++) if(!c_free_of(a, q)) return false;
    return true;
}
int cas_log_groups;                     /* PFIX4: set by cas_logcombine: how many bases (groups) it made */
cx cas_logcombine(cx f)
{
    cx g = cas_expand(f), other[24], base[6], prod[6];
    int n = c_type(g) == C_ADD ? c_n(g) : 1, no = 0, logs = 0, nb = 0, cnt[6] = { 0 };
    bool ln_only = true, moved = false;
    cas_log_groups = 0;
    for(int i = 0; i < n && i < 24; i++) {
        cx t = c_type(g) == C_ADD ? c_arg(g, i) : g, k = ONE, l = 0, B = ONE;
        for(int j = 0; j < (c_type(t) == C_MUL ? c_n(t) : 1); j++) {
            cx fc = c_type(t) == C_MUL ? c_arg(t, j) : t;
            if(c_type(fc) == C_NUM) k = c_mul(k, fc);
            else if(c_type(fc) == C_FN && c_kind(fc) == F_LN && !l) l = fc;
            else B = c_mul(B, fc);
        }
        if(l && !no_letters(B)) l = 0;
        int j = 0;
        while(l && j < nb && c_cmp(base[j], B)) j++;
        if(!l || j >= 6) { other[no++] = t; continue; }
        if(j == nb) { base[nb] = B; prod[nb] = ONE; nb++; }
        prod[j] = c_mul(prod[j], c_pow(c_arg(l, 0), k));
        if(!c_is(B, 1)) ln_only = false;
        if(!c_is(k, 1)) moved = true;
        cnt[j]++;
        logs++;
    }
    if(logs < 1) return 0;
    int most = 0;
    for(int j = 0; j < nb; j++) if(cnt[j] > most) most = cnt[j];
    if(!ln_only && most < 2 && !moved) return 0;          /* log_2 x + log_3 x: no two of one base */
    cas_work(ln_only ? "k ln a = ln a^k, then ln a + ln b = ln ab" : "Same base: k log a = log a^k, log a + log b = log ab", 0);
    for(int j = 0; j < nb && no < 24; j++) other[no++] = c_mul(base[j], c_fn(F_LN, cas_simplify(prod[j])));
    cas_log_groups = nb;
    return c_sum(other, no);
}

/* f(a) and f(b): 1 a sign change, 0 none, -1 no value; *jump: f is not continuous between */
int cas_signchange(cx f, int s, cx a, cx b, double *fa, double *fb, bool *jump)
{
    double sv[S_COUNT], av = cas_eval(a, NULL), bv = cas_eval(b, NULL);
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[s] = av; *fa = cas_eval(f, sv);
    sv[s] = bv; *fb = cas_eval(f, sv);
    *jump = false;
    if(!isfinite(*fa) || !isfinite(*fb)) return -1;
    double prev = *fa, big = fabs(*fa) + fabs(*fb) + 1;
    for(int i = 1; i <= 400; i++) {
        sv[s] = av + (bv - av) * i / 400;
        double v = cas_eval(f, sv);
        if(!isfinite(v) || fabs(v - prev) > 50 * big) { *jump = true; break; }
        prev = v;
    }
    return (*fa < 0) != (*fb < 0) && *fa != 0 && *fb != 0;
}

//--- Show That (PG02) ------------------------------------------------------------------------

/* Lines from l that end on r, each one a named step; 1: shown by algebra,
   2: equal at every value tried but not reached by algebra, 0: not equal
   (*where: a value they differ at), -1: equations that are not multiples */
static cx tan_out(cx a)
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = tan_out(c_arg(a, i));
    switch(c_type(a)) {
    case C_FN: return c_kind(a) == F_TAN ? c_div(c_fn(F_SIN, v[0]), c_fn(F_COS, v[0])) : c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

static bool has_den(cx a)
{
    if(c_type(a) == C_POW && c_type(c_arg(a, 1)) == C_NUM && c_float(c_arg(a, 1)) < 0) return true;
    for(int i = 0; i < c_n(a); i++) if(has_den(c_arg(a, i))) return true;
    return false;
}

/* sin(u)^2k -> (1 - cos(u)^2)^k */
static cx sin2_out(cx a)
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    int64_t k;
    if(c_type(a) == C_POW && c_type(c_arg(a, 0)) == C_FN && c_kind(c_arg(a, 0)) == F_SIN
       && c_integer(c_arg(a, 1), &k) && k >= 2 && k % 2 == 0)
        return c_powi(c_sub(ONE, c_powi(c_fn(F_COS, c_arg(c_arg(a, 0), 0)), 2)), (int)(k / 2));
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = sin2_out(c_arg(a, i));
    switch(c_type(a)) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

/* PFIX1: an equation to an equation by taking ln (log, or e / 10 to the power) of both sides, with the log laws */
static bool lt_free(cx a)                   /* no letters (numbers, pi, e, ln of numbers) */
{
    for(int q = 0; q < S_PI; q++) if(!c_free_of(a, q)) return false;
    return true;
}

/* a = k ln(P), k free of letters */
static bool ln_side(cx a, cx *k, cx *P)
{
    if(c_type(a) == C_FN && c_kind(a) == F_LN) { *k = ONE; *P = c_arg(a, 0); return !lt_free(*P); }
    if(c_type(a) != C_MUL) return false;
    cx kk = ONE, p = 0;
    for(int i = 0; i < c_n(a); i++) {
        cx f = c_arg(a, i);
        if(c_type(f) == C_FN && c_kind(f) == F_LN && !p && !lt_free(f)) { p = c_arg(f, 0); continue; }
        if(!lt_free(f)) return false;
        kk = c_mul(kk, f);
    }
    if(!p) return false;
    *k = kk; *P = p;
    return true;
}

/* a = c ln(z), c anything (n ln x) */
static bool ln_term(cx a, cx *c, cx *z)
{
    cx k = ONE, p = 0;
    for(int i = 0; i < (c_type(a) == C_MUL ? c_n(a) : 1); i++) {
        cx f = c_type(a) == C_MUL ? c_arg(a, i) : a;
        if(c_type(f) == C_FN && c_kind(f) == F_LN && !p) p = c_arg(f, 0);
        else k = c_mul(k, f);
    }
    if(!p) return false;
    *c = k; *z = p;
    return true;
}

/* "ln", "log" (k = 1/ln 10), else NULL */
static char const *ln_name(cx k)
{
    if(c_is(k, 1)) return "ln";
    int e0 = cas_error;
    bool ten = c_is(cas_simplify(c_mul(k, c_fn(F_LN, c_int(10)))), 1);
    cas_error = e0;
    return ten ? "log" : NULL;
}

static bool neg_lead(cx a)
{
    if(c_type(a) == C_NUM) return c_float(a) < 0;
    return c_type(a) == C_MUL && c_type(c_arg(a, 0)) == C_NUM && c_float(c_arg(a, 0)) < 0;
}

typedef struct { char t[100]; int n; cx ref[CAS_WORK_REFS]; int nr; bool ok; } lt_text_t;
static void lt_put(lt_text_t *o, char const *s)
{
    while(*s) { if(o->n >= (int)sizeof o->t - 1) { o->ok = false; return; } o->t[o->n++] = *s++; }
    o->t[o->n] = 0;
}
static void lt_ref(lt_text_t *o, cx v)
{
    if(o->nr >= CAS_WORK_REFS) { o->ok = false; return; }
    char r[3] = { 6, (char)('0' + o->nr), 0 };
    o->ref[o->nr++] = v;
    lt_put(o, r);
}

static cx x_lead(cx a, int xs);
/* PFIX4: one term's d/dx with y a function of x, as text: a + b dy/dx (a: its x part, b: dy/dx's
   coefficient); first: no + in front. False when it is 0 */
static bool dterm(lt_text_t *o, cx a, cx b, bool first)
{
    bool any = false;
    cx part[2] = { cas_simplify(a), cas_simplify(b) };
    for(int k = 0; k < 2; k++) {
        cx p = part[k];
        if(c_is(p, 0)) continue;
        bool ng = neg_lead(p);
        if(ng) p = cas_simplify(c_neg(p));
        lt_put(o, first && !any ? (ng ? "\x87" : "") : ng ? " - " : " + ");
        bool one = k == 1 && c_is(p, 1), br = k == 1 && c_type(p) == C_ADD;
        if(br) lt_put(o, "(");
        if(!one) lt_ref(o, x_lead(p, S_X));
        if(br) lt_put(o, ")");
        if(k == 1) lt_put(o, one ? "dy/dx" : " dy/dx");
        any = true;
    }
    return any;
}
/* PFIX4: for the eye only: products with the number, then x, first (2xY, x^2Y), as a mark scheme writes them */
static cx x_lead(cx a, int xs)
{
    int n = c_n(a), t = c_type(a);
    if(n == 0 || n > 16 || t == C_FN || t == C_REL || t == C_LIST) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = x_lead(c_arg(a, i), xs);
    if(t == C_MUL) {
        cx w[16];
        int k = 0;
        for(int pass = 0; pass < 3; pass++)
            for(int i = 0; i < n; i++) {
                int p = c_type(v[i]) == C_NUM ? 0 : !c_free_of(v[i], xs) && c_free_of(c_arg(a, i), 24) ? 1 : 2;
                if(p == pass) w[k++] = v[i];
            }
        return c_raw(C_MUL, w, n);
    }
    return c_raw(t, v, n);
}
static int xdeg(cx t, int xs) { cx c[13]; int d = cas_poly(t, xs, c, 12); return d < 0 ? 0 : d; }
static int nterms(cx a) { return c_type(a) == C_ADD ? c_n(a) : c_is(a, 0) ? 0 : 1; }
static cx term(cx a, int i) { return c_type(a) == C_ADD ? c_arg(a, i) : a; }

/* F(x, y) = G(x, y): the A-level lines: d/dx of each term (y terms get dy/dx), the equation, dy/dx,
   and where dy/dx = 0 (its top = 0, made y = .. or x = ..) */
static cx implicit_top;                     /* PFIX4: dy/dx's top (8 - 2xy), set by cas_implicit */
static bool implicit_stat;                  /* NOV3FIX2: the stationary points' line only when they are asked for (statpts) */
cx cas_implicit(cx F, int xs, int ys)
{
    cx L = c_type(F) == C_REL ? c_arg(F, 0) : F, Rt = c_type(F) == C_REL ? c_arg(F, 1) : ZERO;
    F = c_sub(L, Rt);
    implicit_top = 0;
    cx fx = cas_diff(F, xs), fy = cas_diff(F, ys);
    if(c_is(cas_simplify(fy), 0)) return 0;
    cas_work("Differentiate each term (y terms get dy/dx)", 0);
    lt_text_t eq = { .ok = true };
    for(int side = 0; side < 2; side++) {
        cx S = side ? Rt : L, ts[16];
        bool first = true;
        int nt = nterms(S) < 16 ? nterms(S) : 16;
        for(int i = 0; i < nt; i++) ts[i] = term(S, i);
        for(int i = 1; i < nt; i++)                 /* x's highest power first, as typed: x^2y + 4y^3 */
            for(int j = i; j > 0 && xdeg(ts[j], xs) > xdeg(ts[j - 1], xs); j--) { cx t = ts[j]; ts[j] = ts[j - 1]; ts[j - 1] = t; }
        for(int i = 0; i < nt; i++) {
            cx t = ts[i];
            if(c_free_of(t, xs) && c_free_of(t, ys)) continue;
            cx a = cas_diff(t, xs), b = cas_diff(t, ys);
            if(cas_error) return 0;
            lt_text_t o = { .ok = true };
            lt_put(&o, "d/dx(");
            lt_ref(&o, x_lead(t, xs));
            lt_put(&o, ") = ");
            if(!dterm(&o, a, b, true)) lt_put(&o, "0");
            if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
            if(dterm(&eq, a, b, first)) first = false;
        }
        if(first) lt_put(&eq, "0");
        if(!side) lt_put(&eq, " = ");
    }
    if(eq.ok) cas_work_text("", eq.t, eq.ref, eq.nr);
    cx d = cas_simplify(c_neg(c_div(fx, fy)));
    if(cas_error) return 0;
    cas_work("dy/dx =", x_lead(d, xs));
    /* the stationary points' line: dy/dx = 0 when its top is 0 */
    int e0 = cas_error;
    cx top = cas_top(d);
    if(cas_error || (c_free_of(top, xs) && c_free_of(top, ys))) { cas_error = e0; return d; }
    if(neg_lead(term(top, 0))) top = cas_expand(c_neg(top));
    implicit_top = top;
    for(int k = 0; k < 2 && implicit_stat; k++) {
        int s = k ? xs : ys;
        if(c_free_of(top, s)) continue;
        cx r = cas_solve(c_rel(R_EQ, top, ZERO), s);
        if(cas_error || !r || c_type(r) != C_LIST || !c_n(r)) { cas_error = e0; continue; }
        lt_text_t o = { .ok = true };
        lt_put(&o, "dy/dx = 0: ");
        lt_ref(&o, x_lead(top, xs));
        lt_put(&o, " = 0, so ");
        for(int i = 0; i < c_n(r) && i < 3; i++) {
            if(i) lt_put(&o, " or ");
            lt_put(&o, s == ys ? "y = " : "x = ");
            lt_ref(&o, c_arg(r, i));
        }
        if(o.ok) { cas_work_text("Stationary points:", o.t, o.ref, o.nr); break; }
    }
    return d;
}

/* NOV3FIX2: "at" for implicit() and paramdiff() (AQA 7357/1 Jun21 Q12a, Q14a): a point (4,0), x=.., T=.., or
   y=0 / x=0 (meets the x-axis / y-axis), with the mark scheme's lines: the crossings, the one on the positive
   axis, the values put in, the gradient */
static bool at_letter(cx at, int *s, cx *k)
{
    if(!at || c_type(at) != C_REL || c_kind(at) != R_EQ) return false;
    for(int side = 0; side < 2; side++) {
        cx l = c_arg(at, side), r = c_arg(at, 1 - side);
        if(c_type(l) == C_SYM && c_free_of(r, S_I) && isfinite(cas_eval(r, NULL))) { *s = c_kind(l); *k = cas_simplify(r); return true; }
    }
    return false;
}
static bool at_point(cx at, cx *px, cx *py)
{
    if(!at || c_type(at) != C_LIST || c_n(at) != 2) return false;
    *px = cas_simplify(c_arg(at, 0)); *py = cas_simplify(c_arg(at, 1));
    return isfinite(cas_eval(*px, NULL)) && isfinite(cas_eval(*py, NULL));
}
/* the real roots of eq in s (at most max), in order (up: rising, else falling); -1 when it can't solve */
static int real_roots(cx eq, int s, cx *out, int max, bool up)
{
    int e0 = cas_error, nw = cas_work_n();
    cx r = cas_solve(eq, s);
    cas_work_trim(nw);
    if(cas_error || !r || c_type(r) != C_LIST) { cas_error = e0; return -1; }
    int n = 0;
    for(int i = 0; i < c_n(r) && n < max; i++) {
        cx v = c_arg(r, i);
        if(c_free_of(v, S_I) && isfinite(cas_eval(v, NULL))) out[n++] = v;
    }
    for(int i = 1; i < n; i++)
        for(int j = i; j > 0 && (up ? cas_eval(out[j], NULL) < cas_eval(out[j - 1], NULL) : cas_eval(out[j], NULL) > cas_eval(out[j - 1], NULL)); j--) {
            cx t = out[j]; out[j] = out[j - 1]; out[j - 1] = t;
        }
    return n;
}
static void or_line(char const *name, cx const *v, int n)
{
    lt_text_t o = { .ok = true };
    for(int i = 0; i < n && i < 5; i++) { if(i) lt_put(&o, " or "); lt_put(&o, name); lt_put(&o, " = "); lt_ref(&o, v[i]); }
    if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
}
static cx put2(cx e, int s1, cx v1, int s2, cx v2)
{
    if(s1 >= 0) e = cas_subst(e, s1, v1);
    if(s2 >= 0) e = cas_subst(e, s2, v2);
    return cas_simplify(e);
}
/* e's terms with the values put in, each worked out: 2 - 8 */
static void put_terms(lt_text_t *o, cx e, int s1, cx v1, int s2, cx v2)
{
    bool any = false;
    for(int pass = 0; pass < 2; pass++)         /* the positive values first: 8 - 4 */
    for(int i = 0; i < nterms(e); i++) {
        cx t = put2(term(e, i), s1, v1, s2, v2);
        if(c_is(t, 0)) continue;
        bool ng = cas_eval(t, NULL) < 0;
        if(ng != (pass == 1)) continue;
        if(ng) t = cas_simplify(c_neg(t));
        lt_put(o, !any ? (ng ? "\x87" : "") : ng ? " - " : " + ");
        lt_ref(o, t);
        any = true;
    }
    if(!any) lt_put(o, "0");
}
/* a polynomial in s with v put in, as written: 8(4) - 3(4)² (the positive terms first); false when not a polynomial */
static bool put_poly(lt_text_t *o, cx e, int s, cx v)
{
    cx c[9];
    int d = cas_poly(e, s, c, 8);
    if(d < 1) return false;
    bool any = false;
    for(int pass = 0; pass < 2; pass++)
        for(int k = d; k >= 0; k--) {
            cx ck = cas_simplify(c[k]);
            if(c_is(ck, 0)) continue;
            bool ng = cas_eval(ck, NULL) < 0;
            if(ng != (pass == 1)) continue;
            cx mag = ng ? cas_simplify(c_neg(ck)) : ck;
            lt_put(o, !any ? (ng ? "\x87" : "") : ng ? " - " : " + ");
            if(!c_is(mag, 1) || k == 0) lt_ref(o, mag);
            if(k > 0) { lt_put(o, "("); lt_ref(o, v); lt_put(o, ")"); }
            if(k > 1) { char p[4] = { 4, (char)('0' + k), 3, 0 }; lt_put(o, p); }
            any = true;
        }
    return any;
}
/* dy/dx = top/bottom at (px, py), each term worked out: (2 - 8)/(8 - 4) = -3/2; 0 when the bottom is 0 there */
static cx grad_line(cx nu, cx de, int xs, int ys, cx px, cx py, bool show)
{
    cx tv = put2(nu, xs, px, ys, py), bv = put2(de, xs, px, ys, py);
    if(cas_error || !tv || !bv) return 0;
    lt_text_t o = { .ok = true };
    lt_put(&o, "dy/dx at ("); lt_ref(&o, px); lt_put(&o, ", "); lt_ref(&o, py); lt_put(&o, ")");
    if(c_is(bv, 0)) {
        lt_put(&o, ": 0 on the bottom, the tangent is upright");
        if(show && o.ok) cas_work_text("", o.t, o.ref, o.nr);
        return 0;
    }
    cx g = cas_simplify(c_div(tv, bv));
    if(!show) return g;
    lt_put(&o, " = ");
    if(!c_is(de, 1)) { lt_put(&o, "\x01"); put_terms(&o, nu, xs, px, ys, py); lt_put(&o, "\x02"); put_terms(&o, de, xs, px, ys, py); lt_put(&o, "\x03 = "); }
    lt_ref(&o, g);
    if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
    else cas_work_text("", "dy/dx at (\x06" "0, \x06" "1) = \x06" "2", (cx[]){ px, py, g }, 3);
    return g;
}
static void axis_word(lt_text_t *o, cx v, bool xaxis)
{
    double d = cas_eval(v, NULL);
    lt_put(o, d > 0 ? "positive " : d < 0 ? "negative " : "");
    lt_put(o, d == 0 ? "the origin" : xaxis ? "x-axis" : "y-axis");
}
cx cas_implicit_at(cx F, cx d, cx at, int xs, int ys, char const **why)
{
    cx L = c_type(F) == C_REL ? c_arg(F, 0) : F, Rt = c_type(F) == C_REL ? c_arg(F, 1) : ZERO;
    cx nu, de, k, px, py, P[6][2];
    frac_split(d, &nu, &de);
    nu = x_lead(nu, xs); de = x_lead(de, xs);
    int s, np = 0, other = -1;
    bool axis = false;
    *why = NULL;
    if(at_point(at, &px, &py)) {
        cx off = cas_simplify(c_sub(put2(L, xs, px, ys, py), put2(Rt, xs, px, ys, py)));
        if(cas_error) return 0;
        if(!c_is(off, 0) && !(fabs(cas_eval(off, NULL)) < 1e-9)) { *why = "That point is not on the curve"; return 0; }
        P[0][0] = px; P[0][1] = py; np = 1;
    }
    else if(at_letter(at, &s, &k) && (s == xs || s == ys)) {
        other = s == xs ? ys : xs;
        cx l2 = put2(L, s, k, -1, 0), r2 = put2(Rt, s, k, -1, 0);
        if(cas_error) return 0;
        lt_text_t o = { .ok = true };
        lt_put(&o, s == xs ? "x = " : "y = "); lt_ref(&o, k); lt_put(&o, ": ");
        lt_ref(&o, x_lead(l2, xs)); lt_put(&o, " = "); lt_ref(&o, x_lead(r2, xs));
        if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
        cx rt[6];
        int n = real_roots(c_rel(R_EQ, l2, r2), other, rt, 6, false);
        if(n < 0) { *why = "Can't solve the curve there exactly"; return 0; }
        if(n == 0) { *why = s == ys ? "The curve never has this y\n(no real x)" : "The curve never has this x\n(no real y)"; return 0; }
        or_line(other == xs ? "x" : "y", rt, n);
        for(int i = 0; i < n; i++) { P[np][s == xs ? 0 : 1] = k; P[np][s == xs ? 1 : 0] = rt[i]; np++; }
        axis = c_is(k, 0);
    }
    else { *why = "at: a point like (4,0),\nor x=4, or y=0"; return 0; }
    int pick = np == 1 ? 0 : -1;
    int oi = other == xs ? 0 : 1;
    if(np > 1 && axis) {
        int npos = 0;
        for(int i = 0; i < np; i++) if(cas_eval(P[i][oi], NULL) > 0) { npos++; pick = i; }
        if(npos != 1) pick = -1;
        if(pick >= 0) {
            lt_text_t o = { .ok = true };
            lt_put(&o, oi == 0 ? "Positive x-axis: P = (" : "Positive y-axis: P = (");
            lt_ref(&o, P[pick][0]); lt_put(&o, ", "); lt_ref(&o, P[pick][1]); lt_put(&o, ")");
            if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
        }
    }
    if(pick >= 0) {
        cx g = grad_line(nu, de, xs, ys, P[pick][0], P[pick][1], true);
        if(!g) { if(!cas_error) *why = "dy/dx has 0 on the bottom there:\nthe tangent is upright"; return 0; }
        for(int i = 0; i < np; i++) {               /* the other crossings, in case the question means one of them */
            if(i == pick) continue;
            cx g2 = grad_line(nu, de, xs, ys, P[i][0], P[i][1], false);
            lt_text_t o = { .ok = true };
            lt_put(&o, "("); lt_ref(&o, P[i][0]); lt_put(&o, ", "); lt_ref(&o, P[i][1]); lt_put(&o, "), ");
            axis_word(&o, P[i][oi], oi == 0);
            if(g2) { lt_put(&o, ": dy/dx = "); lt_ref(&o, g2); }
            else lt_put(&o, ": upright tangent");
            if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
        }
        return g;
    }
    cx gs[6];
    int ng = 0;
    for(int i = 0; i < np; i++) { cx g = grad_line(nu, de, xs, ys, P[i][0], P[i][1], true); if(g) gs[ng++] = g; }
    if(!ng) { if(!cas_error) *why = "dy/dx has 0 on the bottom there:\nthe tangent is upright"; return 0; }
    return ng == 1 ? gs[0] : c_list(gs, ng);
}
/* one value of T: dy/dt, dx/dt put in, dy/dx = their quotient */
static cx pgrad(cx dx, cx dy, int ts, cx t, char const **why)
{
    cx v[2], e[2] = { dy, dx };
    char const *nm[2] = { "dy/dt = ", "dx/dt = " };
    for(int i = 0; i < 2; i++) {
        v[i] = cas_simplify(cas_subst(e[i], ts, t));
        if(cas_error) return 0;
        lt_text_t o = { .ok = true };
        lt_put(&o, nm[i]);
        if(put_poly(&o, e[i], ts, t)) lt_put(&o, " = ");
        lt_ref(&o, v[i]);
        if(o.ok) cas_work_text("", o.t, o.ref, o.nr);
        else cas_work_text(nm[i], "\x06" "0", &v[i], 1);
    }
    if(c_is(v[1], 0)) { cas_work("dx/dt = 0 there: the tangent is upright", 0); *why = "dx/dt = 0 there:\nthe tangent is upright"; return 0; }
    cx g = cas_simplify(c_div(v[0], v[1]));
    int64_t a, b;
    bool lowest = c_integer(v[0], &a) && c_integer(v[1], &b) && b > 0;
    if(lowest) { int64_t p = a < 0 ? -a : a, q = b; while(q) { int64_t r = p % q; p = q; q = r; } lowest = p == 1; }
    if(c_is(v[1], 1)) cas_work_text("", "dy/dx = \x06" "0", &g, 1);
    else if(lowest) cas_work_text("", "dy/dx = \x01\x06" "0\x02\x06" "1\x03", v, 2);
    else cas_work_text("", "dy/dx = \x01\x06" "0\x02\x06" "1\x03 = \x06" "2", (cx[]){ v[0], v[1], g }, 3);
    return g;
}
cx cas_paramdiff_at(cx x, cx y, cx at, int ts, char const **why)
{
    cx dx = cas_simplify(cas_diff(x, ts)), dy = cas_simplify(cas_diff(y, ts)), k, px, py, tv[6];
    int s, nt = 0;
    *why = NULL;
    if(cas_error) return 0;
    if(at_letter(at, &s, &k) && s == ts) { tv[0] = k; nt = 1; }
    else if(at_letter(at, &s, &k) && (s == S_X || s == 24)) {
        cx e = s == S_X ? x : y, o = s == S_X ? y : x;
        lt_text_t ln = { .ok = true };
        lt_put(&ln, s == S_X ? "x = " : "y = "); lt_ref(&ln, k); lt_put(&ln, ": "); lt_ref(&ln, e); lt_put(&ln, " = "); lt_ref(&ln, k);
        if(ln.ok) cas_work_text("", ln.t, ln.ref, ln.nr);
        nt = real_roots(c_rel(R_EQ, e, k), ts, tv, 6, true);
        if(nt < 0) { *why = "Can't solve for T exactly"; return 0; }
        if(nt == 0) { *why = s == S_X ? "No real T gives this x" : "No real T gives this y"; return 0; }
        char nm[2] = { (char)('A' + ts), 0 };
        if(ts >= 26) nm[0] = 'T';
        or_line(nm, tv, nt);
        if(nt > 1 && c_is(k, 0)) {
            /* on an axis: the other coordinate of each, the positive one picked */
            int npos = 0, pick = -1;
            cx ov[6];
            for(int i = 0; i < nt; i++) { ov[i] = cas_simplify(cas_subst(o, ts, tv[i])); if(cas_eval(ov[i], NULL) > 0) { npos++; pick = i; } }
            for(int i = 0; i < nt; i++) {
                lt_text_t q = { .ok = true };
                lt_put(&q, nm); lt_put(&q, " = "); lt_ref(&q, tv[i]); lt_put(&q, s == S_X ? ": y = " : ": x = "); lt_ref(&q, ov[i]);
                if(npos == 1 && i == pick) lt_put(&q, " (positive)");
                if(q.ok) cas_work_text("", q.t, q.ref, q.nr);
            }
            if(npos == 1) { tv[0] = tv[pick]; nt = 1; }
        }
    }
    else if(at_point(at, &px, &py)) {
        cx c[6];
        int n = real_roots(c_rel(R_EQ, x, px), ts, c, 6, true);
        for(int i = 0; i < n; i++) {
            cx yy = cas_simplify(c_sub(cas_subst(y, ts, c[i]), py));
            if(!cas_error && (c_is(yy, 0) || fabs(cas_eval(yy, NULL)) < 1e-9)) tv[nt++] = c[i];
        }
        if(!nt) { *why = "No value of T gives that point"; return 0; }
        for(int i = 0; i < nt; i++) cas_work_text("", "T = \x06" "0 gives (\x06" "1, \x06" "2)", (cx[]){ tv[i], px, py }, 3);
    }
    else { *why = "at: like y=0 (meets the x-axis),\nT=2, or a point (4,0)"; return 0; }
    cx gs[6];
    int ng = 0;
    for(int i = 0; i < nt; i++) {
        if(nt > 1) cas_work_text("", "T = \x06" "0:", &tv[i], 1);
        cx g = pgrad(dx, dy, ts, tv[i], why);
        if(g) gs[ng++] = g;
    }
    if(!ng) return 0;
    *why = NULL;
    return ng == 1 ? gs[0] : c_list(gs, ng);
}

/* the start rearranged to P = Q, then L of both sides, split by the log laws, to the target (k L(P) = T2) */
static int log_take(cx l, cx P, cx k, cx T2, cx r)
{
    char const *L = ln_name(k);
    if(!L) return -1;
    int e0 = cas_error;
    cx Q = 0;
    bool moved = false;
    if(c_is(cas_expand(c_sub(c_arg(l, 0), P)), 0)) Q = c_arg(l, 1);
    else if(c_is(cas_expand(c_sub(c_arg(l, 1), P)), 0)) Q = c_arg(l, 0);
    else {
        for(int side = 0; side < 2 && !Q; side++) {          /* theta = 21 - A e^(-kt): 21 - theta = A e^(-kt) */
            cx a = c_arg(l, side);
            if(c_type(a) != C_SYM || c_free_of(P, c_kind(a))) continue;
            cx q = cas_expand(cas_subst(P, c_kind(a), c_arg(l, 1 - side)));
            if(!cas_error && c_free_of(q, c_kind(a))) Q = q;
            cas_error = e0;
        }
        for(int v = 0; v < S_PI && !Q; v++) {
            if(c_free_of(P, v) || c_free_of(l, v)) continue;
            int nw = cas_work_n();
            cx sol = cas_solve(l, v);
            cas_work_trim(nw);
            if(!sol || cas_error || c_type(sol) != C_LIST || c_n(sol) != 1) { cas_error = e0; continue; }
            cx q = cas_expand(cas_subst(P, v, c_arg(sol, 0)));
            if(!cas_error && c_free_of(q, v)) Q = q;
            cas_error = e0;
        }
        moved = true;
    }
    if(!Q || cas_error) return -1;
    /* the log laws, factor by factor: ln(A e^(-kt)) = ln A + ln e^(-kt) = ln A - kt */
    int nf = c_type(Q) == C_MUL ? c_n(Q) : 1;
    if(nf > 6) return -1;
    cx fac[6], co[6], ar[6], S = ZERO;
    bool laws = nf > 1;
    for(int i = 0; i < nf; i++) {
        cx f = fac[i] = c_type(Q) == C_MUL ? c_arg(Q, i) : Q;
        co[i] = ONE; ar[i] = f;
        if(c_type(f) == C_NUM && c_float(f) <= 0) return -1;
        if(c_type(f) == C_POW) {
            cx b = c_arg(f, 0);
            if(c_type(b) == C_NUM && c_float(b) <= 0) return -1;
            co[i] = c_arg(f, 1);
            ar[i] = c_type(b) == C_SYM && c_kind(b) == S_E && L[1] == 'n' ? 0 : b;
            laws = true;
        }
        S = c_add(S, ar[i] ? c_mul(co[i], c_fn(F_LN, ar[i])) : co[i]);
    }
    if(cas_error) return -1;
    if(!c_is(cas_simplify(cas_expand(c_sub(c_mul(k, S), T2))), 0) || cas_error) { cas_error = e0; return -1; }
    cas_work("Start:", l);
    if(moved) cas_work("Rearrange:", c_rel(R_EQ, Q, P));
    char lab[40];
    snprintf(lab, sizeof lab, "Take %s of both sides:", L);
    lt_text_t o = { .ok = true };
    lt_put(&o, L); lt_put(&o, "(\x06" "0) = "); lt_put(&o, L); lt_put(&o, "(\x06" "1)");
    o.ref[0] = Q; o.ref[1] = P; o.nr = 2;
    cas_work_text(lab, o.t, o.ref, o.nr);
    if(laws) {
        lt_text_t a = { .ok = true }, b = { .ok = true };
        for(int i = 0; i < nf; i++) {
            if(i) lt_put(&a, " + ");
            lt_put(&a, L); lt_put(&a, " "); lt_ref(&a, fac[i]);
            bool ng = neg_lead(co[i]);
            cx c = ng ? c_neg(co[i]) : co[i];
            lt_put(&b, i ? (ng ? " - " : " + ") : ng ? "\x87" : "");
            if(!ar[i]) { lt_ref(&b, c); continue; }
            if(!c_is(c, 1)) {
                if(c_type(c) == C_ADD) { lt_put(&b, "("); lt_ref(&b, c); lt_put(&b, ")"); }
                else lt_ref(&b, c);
                lt_put(&b, " ");
            }
            lt_put(&b, L); lt_put(&b, " "); lt_ref(&b, ar[i]);
        }
        lt_put(&a, " = "); lt_put(&a, L); lt_put(&a, " "); lt_ref(&a, P);
        lt_put(&b, " = "); lt_put(&b, L); lt_put(&b, " "); lt_ref(&b, P);
        if(!a.ok || !b.ok) return -1;
        cas_work_text(nf > 1 ? "Log laws:" : "Log of a power:", a.t, a.ref, a.nr);
        cas_work_text("", b.t, b.ref, b.nr);
    }
    if(L[1] == 'o') {
        /* log base 10 written as log: log Y = log A + N log X */
        lt_text_t g = { .ok = true };
        lt_put(&g, "log "); lt_ref(&g, P); lt_put(&g, " = ");
        cx T = cas_expand(T2);
        int n = c_type(T) == C_ADD ? c_n(T) : 1;
        for(int i = 0; i < n && g.ok; i++) {
            cx t = c_mul(c_type(T) == C_ADD ? c_arg(T, i) : T, c_fn(F_LN, c_int(10))), c = ONE, z = 0;
            bool ng = neg_lead(t);
            if(ng) t = c_neg(t);
            lt_put(&g, i ? (ng ? " - " : " + ") : ng ? "\x87" : "");
            for(int j = 0; j < (c_type(t) == C_MUL ? c_n(t) : 1); j++) {
                cx f = c_type(t) == C_MUL ? c_arg(t, j) : t;
                if(c_type(f) == C_FN && c_kind(f) == F_LN && !z) z = c_arg(f, 0);
                else c = c_mul(c, f);
            }
            if(!z) { g.ok = false; break; }
            if(!c_is(c, 1)) { lt_ref(&g, c); lt_put(&g, " "); }
            lt_put(&g, "log "); lt_ref(&g, z);
        }
        if(g.ok && !cas_error) cas_work_text("Rearrange:", g.t, g.ref, g.nr);
        else { cas_error = e0; cas_work("Rearrange:", r); }
    }
    else cas_work("Rearrange:", r);
    cas_work("As required", 0);
    return 1;
}

/* the start k L(P) = S2: e (or 10) to the power of both sides, the powers split, then to the target */
static int exp_take(cx l, cx P, cx k, cx S2, cx r)
{
    char const *L = ln_name(k);
    if(!L) return -1;
    int e0 = cas_error;
    bool ten = L[1] == 'o';
    cx B = ten ? c_int(10) : c_sym(S_E), lnB = ten ? c_fn(F_LN, c_int(10)) : ONE;
    int nt = c_type(S2) == C_ADD ? c_n(S2) : 1;
    if(nt > 6) return -1;
    cx pw[6], val[6], E = ONE;
    for(int i = 0; i < nt; i++) {
        cx t = c_type(S2) == C_ADD ? c_arg(S2, i) : S2, c, z;
        pw[i] = c_raw(C_POW, (cx[]){ B, t }, 2);
        cx m = cas_expand(c_mul(t, lnB));
        val[i] = !cas_error && ln_term(m, &c, &z) ? c_pow(z, c) : c_pow(B, t);    /* e^(ln A) = A, e^(n ln x) = x^n */
        E = c_mul(E, val[i]);
    }
    if(cas_error) { cas_error = e0; return -1; }
    /* the target: the same equation P = E (up to a constant factor) */
    cx d = cas_expand(c_sub(P, E)), dt = cas_expand(c_sub(c_arg(r, 0), c_arg(r, 1)));
    if(cas_error || c_is(d, 0)) { cas_error = e0; return -1; }
    cx m = cas_simplify(c_div(dt, d));
    if(cas_error || !lt_free(m) || c_is(m, 0)) { cas_error = e0; return -1; }
    cas_work("Start:", l);
    cas_work_text(ten ? "Take 10 to the power of both sides:" : "Take e to the power of both sides:", "\x06" "0 = \x06" "1",
                  (cx[]){ P, c_raw(C_POW, (cx[]){ B, S2 }, 2) }, 2);
    if(nt > 1) cas_work_text("", "= \x06" "0", (cx[]){ c_raw(C_MUL, pw, nt) }, 1);
    cas_work_text("", "= \x06" "0", &E, 1);
    cas_work("So", c_rel(R_EQ, P, E));
    cas_work("Rearrange:", r);
    cas_work("As required", 0);
    return 1;
}

static int showthat_logs(cx l, cx r)
{
    cx k, P;
    int nw = cas_work_n(), e0 = cas_error;
    for(int side = 0; side < 2; side++) {       /* the target has ln(P): take ln */
        if(!ln_side(c_arg(r, side), &k, &P)) continue;
        if(log_take(l, P, k, c_arg(r, 1 - side), r) == 1) return 1;
        cas_work_trim(nw); cas_error = e0;
    }
    for(int side = 0; side < 2; side++) {       /* the start has ln(P): e to the power */
        if(!ln_side(c_arg(l, side), &k, &P)) continue;
        if(exp_take(l, P, k, c_arg(l, 1 - side), r) == 1) return 1;
        cas_work_trim(nw); cas_error = e0;
    }
    return -1;
}

/* AS2: cos^2 -> 1 - sin^2 (the other way to sin2_out), for a target in sin only */
static cx cos2_out(cx a)
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    int64_t k;
    if(c_type(a) == C_POW && c_type(c_arg(a, 0)) == C_FN && c_kind(c_arg(a, 0)) == F_COS
       && c_integer(c_arg(a, 1), &k) && k >= 2 && k % 2 == 0)
        return c_powi(c_sub(ONE, c_powi(c_fn(F_SIN, c_arg(c_arg(a, 0), 0)), 2)), (int)(k / 2));
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = cos2_out(c_arg(a, i));
    switch(c_type(a)) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

static bool any_trig(cx a);
static bool fn_in(cx a, int f)
{
    if(c_type(a) == C_FN && c_kind(a) == f) return true;
    for(int i = 0; i < c_n(a); i++) if(fn_in(c_arg(a, i), f)) return true;
    return false;
}

/* AS2: a trig equation to a quadratic in cos (or sin): tan = sin/cos, times the bottom, sin^2 = 1 - cos^2,
   all on one side, then the target up to a constant factor (3 sin x tan x = 5 cos x - 2 to (4cos x-3)(2cos x+1) = 0) */
static int showthat_trig_eq(cx l, cx r, int s)
{
    int e0 = cas_error;
    cx t = tan_out(l);
    cx L = c_sub(c_arg(t, 0), c_arg(t, 1)), R = cas_expand(c_sub(c_arg(r, 0), c_arg(r, 1)));
    cx nu, de;
    frac_split(cas_together(cas_expand(L)), &nu, &de);
    bool to_sin = !fn_in(R, F_COS) && fn_in(R, F_SIN);
    cx n2 = cas_expand(to_sin ? cos2_out(nu) : sin2_out(nu));
    /* the constant factor: n2/R where R is not 0 (x = 0, then 1/2, 1/3, 1/4 of a half turn), then n2 - kR must expand to 0 */
    cx k = 0;
    for(int i = 1; i < 5 && !k && !cas_error; i++) {
        cx at = i > 1 ? c_div(cas_trig_half(), c_int(i)) : ZERO;
        cx rv = cas_simplify(cas_trig_exact_values(cas_subst(R, s, at)));
        if(!cas_error && rv && !c_is(rv, 0) && !cas_has_letter(rv)) k = cas_simplify(c_div(cas_simplify(cas_trig_exact_values(cas_subst(n2, s, at))), rv));
    }
    if(cas_error || !k || c_is(k, 0) || cas_has_letter(k) || !c_is(cas_expand(c_sub(n2, c_mul(k, R))), 0)) { cas_error = e0; return -1; }
    cas_work("Start:", l);
    if(c_cmp(t, l)) cas_work("tan = sin/cos:", t);
    cx nf = cas_expand(nu);
    if(!c_is(de, 1)) { cas_work("Multiply by", de); cas_work("All on one side:", c_rel(R_EQ, nf, ZERO)); }
    else if(c_cmp(c_rel(R_EQ, nf, ZERO), l)) cas_work("All on one side:", c_rel(R_EQ, nf, ZERO));
    if(c_cmp(n2, nf)) cas_work(to_sin ? "Use cos\xe5\xc2=1-sin\xe5\xc2:" : "Use sin\xe5\xc2=1-cos\xe5\xc2:", c_rel(R_EQ, n2, ZERO));
    if(!c_is(k, 1)) { cas_work("Divide by", k); cas_work("", c_rel(R_EQ, R, ZERO)); }
    if(c_cmp(c_rel(R_EQ, R, ZERO), r)) cas_work("Factorise:", r);
    cas_work("As required", 0);
    return 1;
}

/* NOV0FIX3: a square root (a power p/2, p odd) anywhere in a */
static bool has_half(cx a)
{
    int64_t p, q;
    if(c_type(a) == C_POW && c_rational(c_arg(a, 1), &p, &q) && q == 2) return true;
    for(int i = 0; i < c_n(a); i++) if(has_half(c_arg(a, i))) return true;
    return false;
}

int cas_showthat(cx l, cx r, int s, double *where)
{
    if(c_type(l) == C_REL || c_type(r) == C_REL) {
        int e0 = cas_error;
        /* equations: the same up to a constant factor */
        if(c_type(l) != C_REL || c_type(r) != C_REL || c_kind(l) != R_EQ || c_kind(r) != R_EQ) return -1;
        cx L = cas_expand(c_sub(c_arg(l, 0), c_arg(l, 1))), R = cas_expand(c_sub(c_arg(r, 0), c_arg(r, 1)));
        if(c_is(R, 0)) return -1;
        cx k = cas_simplify(c_div(L, R));
        bool letters = false;
        for(int q = 0; q < S_PI; q++) if(!c_free_of(k, q)) letters = true;
        if((cas_error || letters || c_is(k, 0)) && (any_trig(l) || any_trig(r))) {       /* AS2 */
            cas_error = e0;
            int v = showthat_trig_eq(l, r, s);
            if(v >= 0) return v;
        }
        if(cas_error || letters || c_is(k, 0)) { cas_error = e0; return showthat_logs(l, r); }      /* PFIX1 */
        cas_work("Start:", l);
        cas_work("All on one side:", c_rel(R_EQ, L, ZERO));
        if(!c_is(k, 1)) { cas_work("Divide by", k); cas_work("", c_rel(R_EQ, R, ZERO)); }
        if(c_cmp(c_rel(R_EQ, R, ZERO), r) && (c_is(k, 1) || c_cmp(c_rel(R_EQ, L, ZERO), r))) cas_work("Rearrange:", r);
        cas_work("As required", 0);
        return 1;
    }
    cx rt = tan_out(r);
    int v = cas_verify(tan_out(l), rt, s, where);
    if(!v) return 0;
    cas_work("Start:", l);
    cx cur = l;
    if(c_cmp(tan_out(l), l)) { cur = tan_out(l); cas_work("tan = sin/cos:", cur); }
    bool compound_target = c_cmp(cas_trigexpand(r), cas_expand(r)) != 0;
    cx seen[6];
    int nseen = 0;
    seen[nseen++] = cur;
    bool rationalised = false;
    {
        /* NOV0FIX3: a root in a two-term bottom that the target has not: rationalise it, as taught.
           Multiply by (1-√2√n)/(1-√2√n); one fraction over 1-2n; the top expanded */
        int e0 = cas_error;
        cx n1, d1, n2, d2;
        frac_split(cur, &n1, &d1);
        frac_split(r, &n2, &d2);
        if(!cas_error && c_type(d1) == C_ADD && c_n(d1) == 2 && has_half(d1) && !has_half(d2)) {
            int ri = has_half(c_arg(d1, 1)) ? 1 : 0;
            cx A = c_arg(d1, 1 - ri), B = c_arg(d1, ri);
            if(!has_half(A)) {
                cx conj = cas_eval(A, NULL) < 0 ? c_sub(B, A) : c_sub(A, B), top = cas_expand(c_mul(n1, conj)), bot = cas_expand(c_mul(d1, conj));
                if(!cas_error && !has_half(bot)) {
                    cas_work_text("Multiply top and bottom by", "\x01\x06" "0\x02\x06" "0\x03", &conj, 1);
                    if(c_is(n1, 1)) cas_work_text("", "\x01\x06" "0\x02\x06" "1\x03", (cx[]){ conj, bot }, 2);
                    else {
                        cas_work_text("", "\x01(\x06" "0)(\x06" "1)\x02\x06" "2\x03", (cx[]){ n1, conj, bot }, 3);
                        cas_work_text("Expand the top:", "\x01\x06" "0\x02\x06" "1\x03", (cx[]){ top, bot }, 2);
                    }
                    cur = c_mul(top, c_pow(bot, c_int(-1)));
                    seen[nseen++] = cur;
                    rationalised = true;
                }
            }
        }
        cas_error = e0;
    }
    for(int step = 0; step < 5 && !rationalised && c_cmp(cur, r) && c_cmp(cur, rt); step++) {
        int e0 = cas_error;
        cx nx = 0;
        char const *label = "";
        if(step == 0 && !compound_target) {
            /* only when the angles change (it expands brackets too) */
            nx = cas_trigexpand(cur);
            if(nx && !c_cmp(nx, cas_expand(cur))) nx = 0;
            label = "Compound and double angles:";
        }
        if(step == 1 && c_cmp(sin2_out(cur), cur)) { nx = cas_together(cas_expand(sin2_out(cur))); label = "Use sin\xe5\xc2=1-cos\xe5\xc2:"; }
        if(step == 2) { nx = cas_together(cur); label = has_den(cur) ? "One fraction:" : "Expand:"; }
        if(step == 3) { nx = cas_expand(cur); label = "Expand:"; }
        if(step == 4) { nx = cas_simplify(cur); label = "Simplify:"; }
        if(cas_error || !nx) { cas_error = e0; continue; }
        bool old = false;                   /* no step back to an earlier line */
        for(int i = 0; i < nseen; i++) if(!c_cmp(nx, seen[i])) old = true;
        if(!old) { cas_work(label, nx); cur = nx; if(nseen < 6) seen[nseen++] = nx; }
    }
    /* reached it by algebra, even if the numeric check could not prove it */
    if(v == 2 && (!c_cmp(cur, rt) || c_is(cas_simplify(cas_expand(sin2_out(c_sub(cur, rt)))), 0))) v = 1;
    /* or the target's own double-angle form: cos 2x = 2cos^2 x - 1 */
    if(v == 2 && compound_target) {
        int e0 = cas_error;
        cx re = cas_together(cas_expand(sin2_out(cas_trigexpand(rt))));
        if(!cas_error && c_is(cas_simplify(cas_expand(sin2_out(c_sub(cur, re)))), 0)) {
            cas_work("Double angle form of the answer:", re);
            v = 1;
        }
        cas_error = e0;
    }
    if(v == 2) {
        cas_work("Not reached by algebra: equal at every value tried", 0);
        return 2;
    }
    if(c_cmp(cur, r)) {
        /* PFIX1: -60/(r²-r) and 60/(r-r²) are written alike (a bottom leads with a positive term): no second line */
        cx n1, d1, n2, d2;
        frac_split(cur, &n1, &d1);
        frac_split(r, &n2, &d2);
        int e0 = cas_error;
        bool same = !c_cmp(cas_expand(c_neg(n1)), cas_expand(n2)) && !c_cmp(cas_expand(c_neg(d1)), cas_expand(d2));
        cas_error = e0;
        if(rationalised && same) cas_work("Multiply top and bottom by -1:", r);     /* NOV0FIX3: 1-2n to 2n-1, as the target */
        else if(!same) cas_work(rationalised ? "Simplify:" : "Rearrange:", r);
    }
    cas_work("As required", 0);
    return 1;
}

//--- Stationary points (PG20) ------------------------------------------------------------------

/* the part of dy/dx that can be 0: factors that never are (e to a power,
   numbers, denominators) dropped, and e^u common to every term divided out */
static cx zero_part(cx d1, int s);
/* s to a negative power somewhere in a */
static bool neg_power(cx a, int s)
{
    if(c_type(a) == C_POW && !c_free_of(c_arg(a, 0), s) && c_type(c_arg(a, 1)) == C_NUM && c_float(c_arg(a, 1)) < 0) return true;
    for(int i = 0; i < c_n(a); i++) if(neg_power(c_arg(a, i), s)) return true;
    return false;
}
cx cas_drop_never0(cx d1, int s) { return zero_part(d1, s); }
static cx zero_part(cx d1, int s)
{
    (void)s;
    /* factors that are never 0 (e to a power, numbers) do not give roots */
    cx g = d1, fl = cas_factor(cas_together(d1));
    if(!cas_error && fl && c_type(fl) == C_MUL) {
        cx keep[16];
        int nk = 0;
        for(int i = 0; i < c_n(fl) && nk < 16; i++) {
            cx t = c_arg(fl, i);
            bool never0 = c_type(t) == C_NUM || (c_type(t) == C_POW && c_type(c_arg(t, 0)) == C_SYM && c_kind(c_arg(t, 0)) == S_E)
                       || (c_type(t) == C_POW && c_type(c_arg(t, 1)) == C_NUM && c_float(c_arg(t, 1)) < 0);
            if(!never0) keep[nk++] = t;
        }
        if(nk && nk < c_n(fl)) g = c_prod(keep, nk);
    }
    /* e^u in every term of a sum: divide it out (x e^x + e^x -> x + 1) */
    cx ex = cas_expand(g), t0 = c_type(ex) == C_ADD ? c_arg(ex, 0) : 0;
    for(int i = 0; t0 && i < (c_type(t0) == C_MUL ? c_n(t0) : 1); i++) {
        cx f0 = c_type(t0) == C_MUL ? c_arg(t0, i) : t0;
        if(c_type(f0) == C_POW && c_type(c_arg(f0, 0)) == C_SYM && c_kind(c_arg(f0, 0)) == S_E) {
            cx q = cas_expand(c_div(ex, f0));
            if(!cas_error && c_free_of(q, S_E)) { g = q; break; }
        }
    }
    /* WA1: x (or x^n) in every term: x times the rest (x + 2x ln x -> x(1 + 2 ln x)); x = 0 is then a
       root of its own, dropped later where f is not defined (statpts solves each factor) */
    ex = cas_expand(g); t0 = c_type(ex) == C_ADD ? c_arg(ex, 0) : 0;
    for(int i = 0; t0 && i < (c_type(t0) == C_MUL ? c_n(t0) : 1); i++) {
        cx f0 = c_type(t0) == C_MUL ? c_arg(t0, i) : t0;
        int64_t pn = 1;
        if((c_type(f0) == C_SYM && c_kind(f0) == s)
           || (c_type(f0) == C_POW && c_type(c_arg(f0, 0)) == C_SYM && c_kind(c_arg(f0, 0)) == s && c_integer(c_arg(f0, 1), &pn) && pn > 0)) {
            cx q = cas_expand(c_div(ex, f0));
            if(!cas_error && !neg_power(q, s) && !c_free_of(q, s)) { g = c_mul(f0, q); break; }
        }
    }
    return g;
}

/* f's stationary points as a list of {x, y}; the Working names each one's
   nature (second derivative, or the sign of dy/dx either side when it is 0)
   and where f increases and decreases */
char cas_statpts_kind[8];           /* UX4: each point's kind: 'M' maximum, 'm' minimum, 'i' inflection, '?' */
#define MAXSOL_ST 12
static cx statpts_(cx f, int s);
static bool only_in_trig(cx a, int s);
static bool any_trig(cx a);
cx cas_statpts(cx f, int s)
{
    if(!cas_angle_unit || !cas_has_trig(f, s)) return statpts_(f, s);
    /* WA1: Degree (Grad). x only inside sin/cos/tan: the calculus in radians, every point in one
       turn, then each x in the unit. Else the angles made radians, one turn of x being 0 to 360. */
    int unit = cas_angle_unit;
    cx half = cas_trig_half(), r;
    if(only_in_trig(f, s)) {
        cas_work("Calculus in radians, x in degrees at the end", 0);
        cas_angle_unit = 0;
        r = statpts_(f, s);
        cas_angle_unit = unit;
        if(!r || cas_error || c_type(r) != C_LIST) return r;
        cx v[8], xs[8];
        int n = c_n(r) < 8 ? c_n(r) : 8;
        for(int i = 0; i < n; i++) {
            cx p = c_arg(r, i), d = cas_simplify(c_div(c_mul(c_arg(p, 0), half), c_sym(S_PI)));
            if(c_type(d) != C_NUM) d = c_flt(cas_eval(d, NULL));
            xs[i] = d;
            cx y = c_arg(p, 1);
            if(any_trig(y)) y = c_flt(cas_eval(y, NULL));       /* radian sin/cos would be read in degrees */
            v[i] = c_list((cx[]){ d, y }, 2);
        }
        if(n) {
            char t[100];
            int k = 0;
            for(int i = 0; i < n && i < CAS_WORK_REFS && k < 80; i++) {
                k += snprintf(t + k, sizeof t - k, i ? ", " : "x = ");
                t[k++] = 6; t[k++] = (char)('0' + i); t[k] = 0;
            }
            cas_work_text(unit == 2 ? "In grads:" : "In degrees:", t, xs, n < CAS_WORK_REFS ? n : CAS_WORK_REFS);
        }
        return c_list(v, n);
    }
    cx fr = cas_trig_radians(f), hi0 = cas_turn_hi;
    cas_turn_hi = c_mul(c_int(2), half);
    cas_angle_unit = 0;
    r = statpts_(fr, s);
    cas_angle_unit = unit;
    cas_turn_hi = hi0;
    return r;
}

/* a sin, cos, tan or inverse in a */
static bool any_trig(cx a)
{
    if(c_type(a) == C_FN && (c_kind(a) == F_SIN || c_kind(a) == F_COS || c_kind(a) == F_TAN || c_kind(a) == F_ASIN || c_kind(a) == F_ACOS || c_kind(a) == F_ATAN)) return true;
    for(int i = 0; i < c_n(a); i++) if(any_trig(c_arg(a, i))) return true;
    return false;
}

/* s appears only inside sin, cos and tan */
static bool only_in_trig(cx a, int s)
{
    if(c_type(a) == C_FN && (c_kind(a) == F_SIN || c_kind(a) == F_COS || c_kind(a) == F_TAN)) return true;
    if(c_type(a) == C_SYM) return c_kind(a) != s;
    for(int i = 0; i < c_n(a); i++) if(!only_in_trig(c_arg(a, i), s)) return false;
    return true;
}

static cx statpts_(cx f, int s)
{
    /* UX4: written as a mark scheme has it: dy/dx, where it is 0, each point with y and its nature */
    cx d1 = cas_simplify(cas_diff(f, s));
    if(cas_error) return 0;
    cas_work("dy/dx =", d1);
    cx g = zero_part(d1, s);
    cx sol = 0;
    if(c_type(g) == C_MUL) {
        /* WA1: each factor on its own (x(1 + 2 ln x): cas_solve does not split it) */
        cx all[MAXSOL_ST];
        int na = 0;
        for(int i = 0; i < c_n(g) && !cas_error; i++) {
            cx t = c_arg(g, i);
            if(c_free_of(t, s)) continue;
            if(c_type(t) == C_POW && c_type(c_arg(t, 1)) == C_NUM && c_float(c_arg(t, 1)) > 0) t = c_arg(t, 0);
            cx r = cas_solve_turn(t, s);
            if(cas_error || !r || c_type(r) != C_LIST) { na = -1; break; }
            for(int j = 0; j < c_n(r) && na < MAXSOL_ST; j++) {
                bool dup = false;
                for(int k = 0; k < na; k++) if(!c_cmp(all[k], c_arg(r, j))) dup = true;
                if(!dup) all[na++] = c_arg(r, j);
            }
        }
        if(na >= 0 && !cas_error) {
            for(int p = 1; p < na; p++) for(int j = p; j > 0 && cas_eval(all[j - 1], NULL) > cas_eval(all[j], NULL); j--) { cx t = all[j]; all[j] = all[j - 1]; all[j - 1] = t; }
            sol = c_list(all, na);
        }
    }
    if(!sol && !cas_error) sol = cas_solve_turn(g, s);          /* CQ1: a trig dy/dx: every root in one turn (WA1: Degree too, see cas_statpts) */
    if(cas_error || !sol || c_type(sol) != C_LIST) return 0;
    cx d2 = cas_simplify(cas_diff(d1, s));
    cx pts[8], xs[8];
    int n = 0, nx = 0;
    for(int i = 0; i < c_n(sol) && nx < 5; i++) {
        cx a = c_arg(sol, i);
        if(!c_free_of(a, S_I) || cas_undefined_at(f, s, a)) continue;     /* UX3: x=0 from e^x/x's top (x^2-x): not in the domain */
        xs[nx++] = a;
    }
    if(nx) {                                        /* "dy/dx = 0: x = -1 or x = 3" */
        char t[100];
        cx ref[CAS_WORK_REFS];
        int k = 0;
        for(int i = 0; i < nx; i++) {
            k += snprintf(t + k, sizeof t - k, i ? " or x = " : "x = ");
            t[k++] = 6; t[k++] = (char)('0' + i); t[k] = 0;
            ref[i] = xs[i];
        }
        cas_work_text("dy/dx = 0:", t, ref, nx);
        cas_work("d\xe5\xc2y/dx\xe5\xc2 =", d2);
    }
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    for(int i = 0; i < nx && n < 8; i++) {
        cx a = xs[i];
        cx y = cas_simplify(cas_subst(f, s, a)), k = cas_simplify(cas_subst(d2, s, a));
        if(cas_error) return 0;
        double kv = cas_eval(k, NULL), av = cas_eval(a, NULL);
        char const *what;
        if(isnan(kv)) what = "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = \x06" "2: its sign decides";
        else if(kv < 0) what = "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = \x06" "2 < 0: maximum";
        else if(kv > 0) what = "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = \x06" "2 > 0: minimum";
        else {
            /* the sign of dy/dx either side */
            double h = 1e-3 * (1 + fabs(av));
            sv[s] = av - h; double lo = cas_eval(d1, sv);
            sv[s] = av + h; double hi = cas_eval(d1, sv);
            what = lo > 0 && hi < 0 ? "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = 0, dy/dx + then -: maximum"
                 : lo < 0 && hi > 0 ? "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = 0, dy/dx - then +: minimum"
                 : "x = \x06" "0: y = \x06" "1, d\xe5\xc2y/dx\xe5\xc2 = 0, dy/dx keeps its sign: inflection";
        }
        cas_work_text("", what, (cx[]){ a, y, k }, 3);
        cas_statpts_kind[n] = isnan(kv) ? '?' : strstr(what, "maximum") ? 'M' : strstr(what, "minimum") ? 'm' : strstr(what, "inflection") ? 'i' : '?';
        pts[n++] = c_list((cx[]){ a, y }, 2);
    }
    if(!n) cas_work("dy/dx = 0 has no real roots: no stationary points", 0);
    bool all = false;
    int e0 = cas_error;
    for(int up = 1; up >= 0; up--) {
        int before = cas_work_n();                  /* (the inequality's own lines are not wanted here) */
        cx r = cas_solve_ineq(c_rel(up ? R_GT : R_LT, d1, ZERO), s, &all);
        cas_work_trim(before);
        if(!r || cas_error) { cas_error = e0; continue; }
        if(all) { cas_work(up ? "Increasing for every x" : "Decreasing for every x", 0); continue; }
        char t[100];
        cx ref[CAS_WORK_REFS];
        int k = 0, nr = 0;
        int m = c_type(r) == C_LIST ? c_n(r) : 1;
        for(int i = 0; i < m && nr < CAS_WORK_REFS && k < 80; i++) {
            if(i) k += snprintf(t + k, sizeof t - k, " or ");
            t[k++] = 6; t[k++] = (char)('0' + nr); t[k] = 0;
            ref[nr++] = c_type(r) == C_LIST ? c_arg(r, i) : r;
        }
        if(nr) cas_work_text(up ? "Increasing (dy/dx > 0):" : "Decreasing (dy/dx < 0):", t, ref, nr);
    }
    cas_error = e0;
    return c_list(pts, n);
}

/* PFIX4: the tangent and normal through (px, py) with gradient m (m = 0 as a pointer: dx/dt = 0, upright),
   as a mark scheme writes them: out[0] y - py = m(x - px), out[1] y = mx + c, out[2] y - py = -1/m (x - px),
   out[3] y = ...; an upright line is x = px (one row). Returns how many rows (Tangent: the first half) */
static cx pt_line(cx m, cx px, cx py)
{
    cx Y = c_sym(24), X = c_sym(S_X);
    cx l = c_is(py, 0) ? Y : c_raw(C_ADD, (cx[]){ Y, c_neg(py) }, 2);
    cx r = c_is(px, 0) ? X : c_raw(C_ADD, (cx[]){ X, c_neg(px) }, 2);
    if(c_is(m, 1)) return c_rel(R_EQ, l, r);
    return c_rel(R_EQ, l, c_raw(C_MUL, (cx[]){ m, r }, 2));
}
int cas_tangent_lines(cx m, cx px, cx py, cx *out)
{
    cx Y = c_sym(24), X = c_sym(S_X);
    int n = 0;
    if(!m) { out[n++] = c_rel(R_EQ, X, px); out[n++] = c_rel(R_EQ, Y, py); return n; }
    out[n++] = c_is(m, 0) ? c_rel(R_EQ, Y, py) : pt_line(m, px, py);
    if(!c_is(m, 0)) out[n++] = c_rel(R_EQ, Y, cas_expand(c_add(c_mul(m, c_sub(X, px)), py)));
    if(c_is(m, 0)) { out[n++] = c_rel(R_EQ, X, px); return n; }
    cx k = cas_simplify(c_neg(c_div(c_int(1), m)));
    out[n++] = pt_line(k, px, py);
    out[n++] = c_rel(R_EQ, Y, cas_expand(c_add(c_mul(k, c_sub(X, px)), py)));
    return cas_error ? 0 : n;
}

/* PFIX4: stationary points of a curve F(x, y) = G(x, y) (implicit): dy/dx = 0 where its top is 0; that
   made y = g(x) (or x = h(y)) and put into the curve; the points; d2y/dx2 = -F_xx/F_y there (dy/dx = 0) */
cx cas_statpts_implicit(cx eq, int xs, int ys)
{
    implicit_stat = true;
    cx d = cas_implicit(eq, xs, ys);
    implicit_stat = false;
    if(!d || cas_error) return 0;
    if(!implicit_top) {                     /* dy/dx's top has no x or y: never 0 (y^2 = x: 1/(2y)) */
        int e0 = cas_error;
        cx top = cas_top(d);
        if(cas_error || !c_free_of(top, xs) || !c_free_of(top, ys) || c_is(cas_simplify(top), 0)) { cas_error = e0; return 0; }
        cas_work("dy/dx is never 0: no stationary points", 0);
        return c_list(NULL, 0);
    }
    cx L = c_type(eq) == C_REL ? c_arg(eq, 0) : eq, Rt = c_type(eq) == C_REL ? c_arg(eq, 1) : ZERO;
    cx F = c_sub(L, Rt), top = implicit_top;
    cx fy = cas_diff(F, ys), d2 = cas_simplify(c_neg(c_div(cas_diff(cas_diff(F, xs), xs), fy)));
    if(cas_error) return 0;
    cx px[MAXSOL_ST], py[MAXSOL_ST];
    int np = 0, e0 = cas_error;
    bool solved = false, by_y = false;
    for(int k = 0; k < 2 && !solved; k++) {
        int s = k ? xs : ys, o = k ? ys : xs;          /* s made the subject of top = 0, then o solved for */
        if(c_free_of(top, s)) continue;
        cx r = cas_solve(c_rel(R_EQ, top, ZERO), s);
        if(cas_error || !r || c_type(r) != C_LIST || !c_n(r)) { cas_error = e0; continue; }
        bool ok = true;
        for(int i = 0; i < c_n(r); i++) if(!c_free_of(c_arg(r, i), s)) ok = false;
        if(!ok) continue;
        solved = true;
        by_y = !k;
        for(int i = 0; i < c_n(r) && i < 3; i++) {
            cx g = c_arg(r, i);
            cas_work("Put into the curve:", c_rel(R_EQ, cas_subst_raw(L, s, g), cas_subst_raw(Rt, s, g)));
            cx h = cas_subst(F, s, g), P = cas_top(h);
            if(cas_error) return 0;
            if(c_free_of(P, o)) {
                if(c_is(cas_simplify(P), 0)) { cas_work("This holds for every point: no single points", 0); return 0; }
                cas_work("This has no solution: no stationary point here", 0);
                continue;
            }
            cas_work("So", cas_poly_line(P, o));
            cx roots = cas_solve(c_rel(R_EQ, P, ZERO), o);
            if(cas_error || !roots || c_type(roots) != C_LIST) return 0;
            int before = cas_work_n();
            for(int j = 0; j < c_n(roots) && np < MAXSOL_ST; j++) {
                cx a = c_arg(roots, j);
                if(!c_free_of(a, S_I) || cas_undefined_at(g, o, a)) continue;
                cx b = cas_simplify(cas_subst(g, o, a));
                cx X = k ? b : a, Y = k ? a : b;
                double sv[S_COUNT];
                for(int q = 0; q < S_COUNT; q++) sv[q] = NAN;
                sv[xs] = cas_eval(X, NULL); sv[ys] = cas_eval(Y, NULL);
                if(isnan(sv[xs]) || isnan(sv[ys]) || fabs(cas_eval(fy, sv)) < 1e-12) continue;      /* not on the curve, or dy/dx's bottom 0 */
                px[np] = X; py[np] = Y; np++;
            }
            cas_work_trim(before);
            /* "x = -2 sqrt 2 or x = 2 sqrt 2", then 2 sqrt 2 = sqrt 8 */
            cx rr[CAS_WORK_REFS];
            int nr = 0;
            for(int j = 0; j < c_n(roots) && nr < 6; j++) if(c_free_of(c_arg(roots, j), S_I)) rr[nr++] = c_arg(roots, j);
            if(nr) {
                char t[100];
                int m = 0;
                for(int j = 0; j < nr; j++) {
                    m += snprintf(t + m, sizeof t - m, j ? " or %s = " : "%s = ", o == xs ? "x" : "y");
                    t[m++] = 6; t[m++] = (char)('0' + j); t[m] = 0;
                }
                cas_work_text("", t, rr, nr);
                for(int j = 0; j < nr; j++) {
                    int64_t w = cas_surd_whole(rr[j]);
                    if(w <= 0) continue;
                    snprintf(t, sizeof t, "\x06" "0 = \x05%lld\x03", (long long)w);
                    cas_work_text("", t, &rr[j], 1);
                    break;
                }
            }
            else cas_work("No real roots: no stationary point here", 0);
        }
    }
    if(!solved) return 0;
    if(by_y && !c_free_of(top, xs)) {
        /* NOV1FIX2: x eliminated too (AQA 7357/1 Jun23 Q15a shows y^2(y-2)=0): "Or put x=2y: (2y)^2+2y^3-4(2y)y=0",
           then the equation in y, factorised, and its roots */
        int e1 = cas_error, nw = cas_work_n();
        cx r = cas_solve(c_rel(R_EQ, top, ZERO), xs);
        cx co[5];
        if(!cas_error && r && c_type(r) == C_LIST && c_n(r) == 1 && c_free_of(c_arg(r, 0), xs) && cas_poly(c_arg(r, 0), ys, co, 4) >= 1) {   /* x=2y, not x=4/y */
            cx g = c_arg(r, 0), P = cas_top(cas_subst(F, xs, g)), roots = 0;
            if(!cas_error && !c_free_of(P, ys)) roots = cas_solve(c_rel(R_EQ, P, ZERO), ys);
            if(!cas_error && roots && c_type(roots) == C_LIST && c_n(roots)) {
                cas_work_text("", "Or put x = \x06" "0: \x06" "1", (cx[]){ g, c_rel(R_EQ, cas_subst_raw(L, xs, g), cas_subst_raw(Rt, xs, g)) }, 2);
                cas_work("So", cas_poly_line(P, ys));
                cx fp = cas_factor(P);
                if(!cas_error && c_type(fp) == C_MUL && c_type(c_arg(fp, 0)) == C_NUM && c_n(fp) > 1) {     /* 2y^2(y-2)=0: y^2(y-2)=0 */
                    cx rest[8];
                    int nrest = 0;
                    for(int j = 1; j < c_n(fp) && nrest < 8; j++) rest[nrest++] = c_arg(fp, j);
                    fp = nrest == 1 ? rest[0] : c_raw(C_MUL, rest, nrest);
                }
                if(!cas_error && (c_type(fp) == C_MUL || c_type(fp) == C_POW)) cas_work("", c_rel(R_EQ, fp, ZERO));
                cx rr[CAS_WORK_REFS];
                int nr = 0;
                char t[100];
                int m = 0;
                for(int j = 0; j < c_n(roots) && nr < 6; j++) if(c_free_of(c_arg(roots, j), S_I)) rr[nr++] = c_arg(roots, j);
                for(int j = 0; j < nr; j++) {
                    m += snprintf(t + m, sizeof t - m, j ? " or y = " : "so y = ");
                    t[m++] = 6; t[m++] = (char)('0' + j); t[m] = 0;
                }
                if(nr) cas_work_text("", t, rr, nr);
            }
        }
        if(cas_error) { cas_error = e1; cas_work_trim(nw); }
    }
    /* in order of x */
    for(int i = 1; i < np; i++)
        for(int j = i; j > 0 && cas_eval(px[j - 1], NULL) > cas_eval(px[j], NULL); j--) {
            cx t = px[j]; px[j] = px[j - 1]; px[j - 1] = t;
            t = py[j]; py[j] = py[j - 1]; py[j - 1] = t;
        }
    if(!np) { cas_work("dy/dx = 0 at no point of the curve: no stationary points", 0); return c_list(NULL, 0); }
    cas_work_text("Differentiate again, with dy/dx = 0:", "d\xe5\xc2y/dx\xe5\xc2 = \x06" "0", &d2, 1);
    cx pts[8];
    int n = 0;
    for(int i = 0; i < np && n < 8; i++) {
        cx k2 = cas_simplify(cas_subst(cas_subst(d2, xs, px[i]), ys, py[i]));
        if(cas_error) return 0;
        double kv = cas_eval(k2, NULL);
        char const *what = isnan(kv) || !c_free_of(k2, S_I) ? "(\x06" "0, \x06" "1): d\xe5\xc2y/dx\xe5\xc2 = \x06" "2: its sign decides the nature"
                         : kv < 0 ? "(\x06" "0, \x06" "1): d\xe5\xc2y/dx\xe5\xc2 = \x06" "2 < 0: maximum"
                         : kv > 0 ? "(\x06" "0, \x06" "1): d\xe5\xc2y/dx\xe5\xc2 = \x06" "2 > 0: minimum"
                         : "(\x06" "0, \x06" "1): d\xe5\xc2y/dx\xe5\xc2 = 0: the nature is not decided here";
        cas_work_text("", what, (cx[]){ px[i], py[i], k2 }, 3);
        cas_statpts_kind[n] = isnan(kv) ? '?' : kv < 0 ? 'M' : kv > 0 ? 'm' : '?';
        pts[n++] = c_list((cx[]){ px[i], py[i] }, 2);
    }
    return c_list(pts, n);
}

//--- Solve: logs and roots, roots checked (PG29, PG35) ---------------------------------------

static bool has_fn(cx a, int f)
{
    if(c_type(a) == C_FN && c_kind(a) == f) return true;
    for(int i = 0; i < c_n(a); i++) if(has_fn(c_arg(a, i), f)) return true;
    return false;
}
static bool is_root_pow(cx a)
{
    int64_t p, q;
    return c_type(a) == C_POW && c_rational(c_arg(a, 1), &p, &q) && q == 2;
}

/* cas_solve, plus the routes it lacks: logs combined then undone, a square
   root isolated and squared away. Every root is put back into the original
   equation; those outside its domain or failing it are named and dropped */
cx cas_solve_more(cx eq, int s)
{
    cx f = c_type(eq) == C_REL ? c_sub(c_arg(eq, 0), c_arg(eq, 1)) : eq;
    int e0 = cas_error;
    cx sol = cas_solve(eq, s);
    if(!sol || cas_error || c_type(sol) != C_LIST) {
        cas_error = e0;
        cx g = 0;
        if(has_fn(f, F_LN)) {
            cx lc = cas_logcombine(f), P = 0, rest = ZERO;
            for(int i = 0; lc && i < (c_type(lc) == C_ADD ? c_n(lc) : 1); i++) {
                cx t = c_type(lc) == C_ADD ? c_arg(lc, i) : lc;
                if(!P && c_type(t) == C_FN && c_kind(t) == F_LN) P = c_arg(t, 0);
                else rest = c_add(rest, t);
            }
            if(P && c_free_of(rest, s)) {
                cx rhs = cas_simplify(c_pow(c_sym(S_E), c_neg(rest)));
                cas_work("Combine the logs:", c_rel(R_EQ, c_fn(F_LN, P), c_neg(rest)));
                cas_work("Undo ln:", c_rel(R_EQ, P, rhs));
                g = c_sub(P, rhs);
            }
        }
        else {
            cx t = 0, rest = ZERO;
            int n = c_type(f) == C_ADD ? c_n(f) : 1;
            for(int i = 0; i < n; i++) {
                cx u = n > 1 ? c_arg(f, i) : f;
                bool root = is_root_pow(u) && !c_free_of(u, s);
                for(int j = 0; !root && c_type(u) == C_MUL && j < c_n(u); j++)
                    root = is_root_pow(c_arg(u, j)) && !c_free_of(c_arg(u, j), s);
                if(root && !t) t = u;
                else rest = c_add(rest, u);
            }
            if(t) {
                cas_work("Root on its own:", c_rel(R_EQ, t, c_neg(rest)));
                cx l2 = cas_expand(c_powi(t, 2)), r2 = cas_expand(c_powi(rest, 2));
                cas_work("Square both sides:", c_rel(R_EQ, l2, r2));
                g = c_sub(l2, r2);
            }
        }
        if(!g || cas_error) { cas_error = e0; return 0; }
        sol = cas_solve(g, s);
        if(!sol || cas_error || c_type(sol) != C_LIST) { cas_error = e0; return 0; }
    }
    /* letters besides s: the check cannot be made */
    for(int q = 0; q < S_PI; q++) if(q != s && !c_free_of(f, q)) return sol;
    cx keep[16];
    int nk = 0;
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    for(int i = 0; i < c_n(sol) && nk < 16; i++) {
        cx a = c_arg(sol, i);
        if(!c_free_of(a, S_I)) { keep[nk++] = a; continue; }
        if(cas_undefined_at(f, s, a)) continue;                /* UX3: exact test, reason in the Working */
        sv[s] = cas_eval(a, NULL);
        int n = c_type(f) == C_ADD ? c_n(f) : 1;
        double v = 0, mag = 0;
        for(int j = 0; j < n; j++) { double t = cas_eval(n > 1 ? c_arg(f, j) : f, sv); v += t; mag += fabs(t); }
        if(!isfinite(v)) { cas_work("Rejected (outside the domain: a log or root of a negative):", c_rel(R_EQ, c_sym(s), a)); continue; }
        if(fabs(v) > 1e-9 * (1 + mag)) { cas_work("Rejected (does not fit the original equation):", c_rel(R_EQ, c_sym(s), a)); continue; }
        keep[nk++] = a;
    }
    return c_list(keep, nk);
}

//--- First principles, factor theorem, induction (PG51, PG42, PG27) ------------------------------

/* f'(x) from first principles. h is worked as H and shown as "h" */
static int shown_sym;
static cx shown(cx a) { return cas_subst(a, shown_sym, c_sym(S_F0)); }
cx cas_firstp(cx f, int s)
{
    int H = 7;
    if(!c_free_of(f, H) || s == H) H = S_F0;
    shown_sym = H;
    cas_slot_name[0] = "h";
    cx fh = cas_subst(f, s, c_add(c_sym(s), c_sym(H)));
    cas_work("f(x+h)=", shown(fh));
    cx d = cas_expand(c_sub(fh, f));
    cas_work("f(x+h)-f(x)=", shown(d));
    cx q = cas_expand(cas_together(c_div(d, c_sym(H))));
    cas_work("Divide by h:", shown(q));
    cx r = cas_simplify(cas_subst(q, H, ZERO));
    if(cas_error) return 0;
    cas_work("As h\xe6\x9e" "0:", r);
    return r;
}

#include <stdio.h>
/* p(a): 0 means (x - a) is a factor (qx - p for a = p/q). *rem: p(a) */
/* NOV2FIX2: p as a sum of c x^k with each c as typed (a product kept, 2(B+2)); false when it is not that */
static bool fthm_terms(cx p, int s, cx *tc, int deg)
{
    int n = c_type(p) == C_ADD ? c_n(p) : 1;
    for(int i = 0; i < n; i++) {
        cx x = c_type(p) == C_ADD ? c_arg(p, i) : p, fs[8];
        int nf = c_type(x) == C_MUL ? c_n(x) : 1, m = 0, k = 0;
        for(int j = 0; j < nf; j++) {
            cx f = c_type(x) == C_MUL ? c_arg(x, j) : x;
            int64_t e;
            if(c_free_of(f, s)) { if(m == 8) return false; fs[m++] = f; }
            else if(c_type(f) == C_SYM && c_kind(f) == s) k += 1;
            else if(c_type(f) == C_POW && c_type(c_arg(f, 0)) == C_SYM && c_kind(c_arg(f, 0)) == s && c_integer(c_arg(f, 1), &e) && e > 0) k += (int)e;
            else return false;
        }
        if(k > deg || tc[k]) return false;
        tc[k] = !m ? ONE : m == 1 ? fs[0] : c_raw(C_MUL, fs, m);
    }
    return true;
}

/* a coefficient with a letter factorised, as it is typed: 2B+4 is 2(B+2) */
static cx fthm_coef(cx ck)
{
    if(!ck || cas_main_symbol(ck) < 0 || c_type(ck) != C_ADD) return ck;
    int e0 = cas_error;
    cx f = cas_factor(ck);
    if(!f || cas_error) { cas_error = e0; return ck; }
    return f;
}

int cas_factorthm(cx p, int s, cx a, cx *rem)
{
    /* CQ1: the factor as printed (x-1, x+3, 2x-1): the value that makes it 0 */
    cx given = 0, lin[2];
    if(!c_free_of(a, s)) {
        if(cas_poly(a, s, lin, 1) != 1) { cas_error = CAS_MATH; return -1; }
        given = a;
        a = cas_together(c_div(c_neg(lin[0]), lin[1]));
        cas_work("Factor:", given);
    }
    cx v = cas_simplify(cas_subst(p, s, a));
    if(cas_error) return -1;
    *rem = v;
    int64_t P, Q;
    cx fac = c_rational(a, &P, &Q) ? c_sub(c_mul(c_int(Q), c_sym(s)), c_int(P)) : c_sub(c_sym(s), a);
    if(given) fac = given;
    char fl[40] = "f=";
    if(c_rational(a, &P, &Q) && P > -100000 && P < 100000 && Q < 100000) {
        if(Q == 1) snprintf(fl, sizeof fl, "f(%d)=", (int)P);
        else snprintf(fl, sizeof fl, "f(%d/%d)=", (int)P, (int)Q);
    }
    cas_work("Put x=", a);
    /* NOV0FIX3: the substituted line the mark scheme wants ("must see -1/2 bracketed correctly") */
    {
        /* 4(-1/2)³+8(-1/2)²+11(-1/2)+4=0: the powers from the highest, a in brackets */
        cx c[10], ref[CAS_WORK_REFS];
        int deg = cas_poly(p, s, c, 8), nr = 0, len = 0;
        char t[100];
        /* NOV2FIX2: each coefficient as typed (2(B+2), not 2B+4) when p is a sum of terms c x^k */
        cx tc[10] = { 0 };
        bool typed = deg >= 1 && deg <= 8 && fthm_terms(p, s, tc, deg);
        ref[nr++] = a;
        for(int k = deg; k >= 0 && deg >= 1 && nr < CAS_WORK_REFS - 1 && len < 80; k--) {
            cx ck = fthm_coef(typed ? tc[k] : cas_simplify(c[k]));
            if(!ck) continue;
            if(cas_error || c_is(ck, 0)) continue;
            bool neg = cas_eval(ck, NULL) < 0;
            cx mag = neg ? cas_simplify(c_neg(ck)) : ck;
            if(neg) t[len++] = '-'; else if(len) t[len++] = '+';
            if(!c_is(mag, 1) || k == 0) { ref[nr] = mag; t[len++] = 6; t[len++] = (char)('0' + nr++); }
            if(k > 0) { memcpy(t + len, "(\x06" "0)", 4); len += 4; }
            if(k > 1) { t[len++] = 4; t[len++] = (char)('0' + k); t[len++] = 3; }      /* the power as a template, as x³ is drawn */
        }
        if(deg >= 1 && len && !cas_error) {
            t[len++] = '='; t[len++] = 6; t[len++] = (char)('0' + nr);
            t[len] = 0;
            ref[nr++] = v;
            cas_work_text(fl, t, ref, nr);
            /* NOV2FIX2: the powers worked out, letters kept: = -8+4(B+2)-4(B+2)+8 = 0 */
            nr = 0; len = 0;
            t[len++] = '=';
            for(int k = deg; k >= 0 && nr < CAS_WORK_REFS - 1 && len < 80; k--) {
                cx ck = fthm_coef(typed ? tc[k] : cas_simplify(c[k]));
                if(!ck || c_is(ck, 0)) continue;
                cx kn = ONE, rest[8];
                int nrest = 0;
                int nf = c_type(ck) == C_MUL ? c_n(ck) : 1;
                for(int i = 0; i < nf; i++) {
                    cx f = c_type(ck) == C_MUL ? c_arg(ck, i) : ck;
                    int64_t pp, qq;
                    if(c_rational(f, &pp, &qq) || nrest == 8) kn = c_mul(kn, f); else rest[nrest++] = f;
                }
                cx ev = cas_simplify(c_mul(kn, c_powi(a, k)));
                if(c_is(ev, 0)) { continue; }
                bool neg = cas_eval(ev, NULL) < 0;
                cx mag = neg ? cas_simplify(c_neg(ev)) : ev, term;
                if(!nrest) term = mag;
                else {
                    cx fs[9];
                    int m = 0;
                    if(!c_is(mag, 1)) fs[m++] = mag;
                    for(int i = 0; i < nrest; i++) fs[m++] = rest[i];
                    term = m == 1 ? fs[0] : c_raw(C_MUL, fs, m);
                }
                if(neg) t[len++] = '-'; else if(len > 1) t[len++] = '+';
                ref[nr] = term; t[len++] = 6; t[len++] = (char)('0' + nr++);
            }
            t[len++] = '='; t[len++] = 6; t[len++] = (char)('0' + nr);
            t[len] = 0;
            ref[nr++] = v;
            if(nr > 2 && !cas_error) { cas_work_text("", t, ref, nr); cas_work_mark_asis(); }
        }
        cas_error = cas_error == CAS_MATH && deg < 1 ? 0 : cas_error;
    }
    cas_work(fl, v);
    int other = -1;                         /* NOV2FIX2: a letter besides x left in f: 0 for every value of it */
    for(int k = 0; k < 26 && other < 0; k++) if(k != s && !c_free_of(p, k)) other = k;
    if(c_is(v, 0) && other >= 0) {
        char t[120];
        size_t fl_n = strlen(fl);
        memcpy(t, fl, fl_n);
        strcpy(t + fl_n - 1, "=0 for every \x06" "0, so (\x06" "1) is a factor for all values of \x06" "0");
        cas_work_text("", t, (cx[]){ c_sym(other), fac }, 2);
        return 1;
    }
    if(c_is(v, 0)) { cas_work("f=0, so by the factor theorem this is a factor:", fac); return 1; }
    cas_work("Not 0, so not a factor. The remainder is", v);
    return 0;
}

/* UX8: factorials in the step: each (k+c)! written as (k+m)! (k+m+1)...(k+c), m the smallest
   c in the line, so that (k+1)!(k+2) and (k+2)! meet */
static void fact_min(cx a, int K, int64_t *m, bool *any)
{
    if(c_type(a) == C_FN && c_kind(a) == F_FACT) {
        int64_t c;
        if(c_integer(cas_simplify(c_sub(c_arg(a, 0), c_sym(K))), &c)) { if(!*any || c < *m) *m = c; *any = true; }
    }
    for(int i = 0; i < c_n(a); i++) fact_min(c_arg(a, i), K, m, any);
}
static cx fact_shift(cx a, int K, int64_t m)
{
    if(c_type(a) == C_FN && c_kind(a) == F_FACT) {
        int64_t c;
        if(!c_integer(cas_simplify(c_sub(c_arg(a, 0), c_sym(K))), &c) || c <= m || c - m > 20) return a;
        cx r = c_fn(F_FACT, c_add(c_sym(K), c_int(m)));
        for(int64_t j = m + 1; j <= c; j++) r = c_mul(r, c_add(c_sym(K), c_int(j)));
        return r;
    }
    int n = c_n(a);
    if(!n || c_type(a) == C_NUM || c_type(a) == C_SYM || c_type(a) == C_FLT) return a;
    cx v[n];
    bool ch = false;
    for(int i = 0; i < n; i++) { v[i] = fact_shift(c_arg(a, i), K, m); if(v[i] != c_arg(a, i)) ch = true; }
    if(!ch) return a;
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    }
    return a;
}

/* sum of term(r) for r = 1..n = formula(n), by induction: 1 proved, 0 the
   step fails, -1 the base case fails. k is worked as K and shown as "k" */
int cas_induct(cx term, int r, cx formula, int n)
{
    int K = 10;
    if(!c_free_of(term, K) || !c_free_of(formula, K)) K = S_F0;
    shown_sym = K;
    cas_slot_name[0] = "k";
    cx t1 = cas_simplify(cas_subst(term, r, ONE)), f1 = cas_simplify(cas_subst(formula, n, ONE));
    cas_work("n=1: left side=", t1);
    cas_work("right side=", f1);
    if(cas_error || c_cmp(t1, f1)) { cas_work("Not equal: false for n=1", 0); return -1; }
    cas_work("So it is true for n=1", 0);
    cx fk = cas_subst(formula, n, c_sym(K));
    cas_work("Assume true for n=k: the sum to k is", shown(fk));
    cx next = cas_subst(term, r, c_add(c_sym(K), ONE));
    cx sum = c_add(fk, next);
    cas_work("Sum to k+1 = (sum to k) + term k+1 =", shown(sum));
    cx want = cas_subst(formula, n, c_add(c_sym(K), ONE));
    int64_t fm = 0;
    bool facts = false;
    fact_min(sum, K, &fm, &facts);
    fact_min(want, K, &fm, &facts);
    cx want_s = want;
    if(facts) { sum = fact_shift(sum, K, fm); want_s = fact_shift(want, K, fm); }      /* UX8 */
    int e0 = cas_error;
    cx tog = cas_factor(cas_together(sum));
    if(cas_error || !tog) { cas_error = e0; tog = cas_together(sum); }
    cas_work("=", shown(tog));
    cas_work("The formula with n=k+1:", shown(want));
    if(facts && c_cmp(want, want_s)) cas_work("=", shown(want_s));
    if(!c_is(cas_simplify(cas_expand(c_sub(sum, want_s))), 0)) { cas_work("Not equal: the step fails", 0); return 0; }
    cas_work("They are equal, so true for n=k+1", 0);
    cas_work("True for n=1; n=k gives n=k+1: true for all n\x12" "1 by induction", 0);
    return 1;
}

//--- Range on an interval (PG22); PFIX2: all real x, open ends, asymptotes, set notation ------------

/* PFIX2: the range of f for x in (a, b), a or b 0 = no end (all real x that way). The points
   where f can turn or break (stationary points, zeros of a bottom, a root's or ln's inside)
   cut the x-axis into pieces where f is continuous and monotonic; each piece gives the values
   between its ends (the value where f is defined there, else the limit), the union of those
   is the range. Every step is checked by values. */
#define RG_MAXP 14
#define RG_N (RG_MAXP + 2)
#define INF_T "\x7f\x53"
#define ARROW " \xe6\x91 "
typedef struct { cx lo, hi; double lv, hv; bool lc, hc; } ivl_t;     /* lo / hi 0: no bound */
static struct {
    int n;                          /* nodes 0..n-1: the ends and the cut points */
    cx x[RG_N]; double xv[RG_N];    /* x 0: an infinite end */
    bool def[RG_N]; cx val[RG_N];   /* f defined there (an end: included) */
    int lk[RG_N], rk[RG_N];         /* the limit from the left / right: 0 value, 1 +inf, -1 -inf, 2 none */
    cx lv[RG_N], rv[RG_N];
    bool piece[RG_N];               /* f defined between node i and i+1 */
    ivl_t out[2 * RG_N]; int nout;  /* the range */
    ivl_t dom[RG_N]; int ndom;      /* the domain (within a..b) */
} RG;
char const *cas_range_why;          /* why there is no range (the error line) */
static cx rg_mask;                  /* also undefined where this is (a composite's inner function), or 0 */
int cas_range_first = -1;           /* the first Working line of the summary (the Result shows from it) */
cx cas_draw_fn, cas_draw_lo, cas_draw_hi;

static double f_at(cx f, int s, double x)
{
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[s] = x;
    return cas_eval(f, sv);
}
static bool rg_same(double a, double b) { return isfinite(a) && isfinite(b) ? fabs(a - b) <= 1e-9 * (1 + fabs(a) + fabs(b)) : a == b; }

/* the real roots of e = 0 into pts (no Working) */
static void rg_roots(cx e, int s, cx *pts, int *n)
{
    int e0 = cas_error, w0 = cas_work_n();
    cx sol = c_free_of(e, s) ? 0 : cas_solve(e, s);
    cas_work_trim(w0);
    if(cas_error || !sol || c_type(sol) != C_LIST) { cas_error = e0; return; }
    for(int i = 0; i < c_n(sol) && *n < RG_MAXP; i++) {
        cx r = c_arg(sol, i);
        if(c_type(r) == C_REL || !c_free_of(r, S_I) || cas_main_symbol(r) >= 0 || !isfinite(cas_eval(r, NULL))) continue;
        pts[(*n)++] = r;
    }
}
/* where f can break: a bottom's zeros, a root's or ln's inside at 0 */
static void rg_sing(cx e, int s, cx *pts, int *n, int depth)
{
    if(depth > 12 || c_free_of(e, s)) return;
    int64_t p, q;
    if(c_type(e) == C_POW && c_rational(c_arg(e, 1), &p, &q) && (p < 0 || q != 1)) rg_roots(c_arg(e, 0), s, pts, n);
    if(c_type(e) == C_FN && c_kind(e) == F_LN) rg_roots(c_arg(e, 0), s, pts, n);
    for(int i = 0; i < c_n(e); i++) rg_sing(c_arg(e, i), s, pts, n, depth + 1);
}

/* f as x -> p from one side (side -1 from the left, 1 from the right; p infinite: x -> p) */
static int rg_side(cx f, int s, double p, int side, double *L)
{
    double v[4];
    for(int i = 0; i < 4; i++) {
        double x = isfinite(p) ? p + side * fmax(1, fabs(p)) * pow(10, -3 - 2 * i) : p > 0 ? pow(10, 2 + 2 * i) : -pow(10, 2 + 2 * i);
        v[i] = f_at(f, s, x);
    }
    if(isinf(v[3]) && !isnan(v[2])) return v[3] > 0 ? 1 : -1;
    if(!isfinite(v[1]) || !isfinite(v[2]) || !isfinite(v[3])) return 2;
    double d1 = v[2] - v[1], d2 = v[3] - v[2];
    if(fabs(d2) <= 1e-6 * (1 + fabs(v[3]))) { *L = v[3]; return 0; }
    if((d1 > 0) == (d2 > 0) && fabs(d2) >= 0.5 * fabs(d1)) return d2 > 0 ? 1 : -1;
    return 2;
}
/* the limit's exact value where it can (else the decimal) */
static cx rg_limval(cx f, int s, cx at, double p, double L, int side)
{
    int e0 = cas_error, w0 = cas_work_n();
    cx r = 0;
    if(at) r = cas_limit(f, s, at);
    else { int st = 2; r = cas_limit_inf(f, s, side, &st); if(st) r = 0; }
    if(cas_error || (r && !(fabs(cas_eval(r, NULL) - L) <= 1e-6 * (1 + fabs(L))))) { cas_error = e0; r = 0; }
    if(!r && at) { r = cas_limit_num(f, s, at); if(cas_error || (r && !(fabs(cas_eval(r, NULL) - L) <= 1e-6 * (1 + fabs(L))))) { cas_error = e0; r = 0; } }
    cas_work_trim(w0);
    (void)p;
    if(!r) {
        if(fabs(L) < 1e-6) L = 0;
        if(fabs(L - round(L)) < 1e-6 * (1 + fabs(L))) L = round(L);
        if(L == floor(L) && fabs(L) < 1e9) r = c_int((int64_t)L);
        else r = c_flt(L);
    }
    return r;
}

/* an end of a piece: node i seen from the side (1: from the right of it, -1 from the left) */
static bool rg_end(int i, int side, cx *v, double *d, bool *closed)
{
    if(RG.def[i]) { *v = RG.val[i]; *d = cas_eval(*v, NULL); *closed = true; return true; }
    int k = side > 0 ? RG.rk[i] : RG.lk[i];
    *closed = false;
    if(k == 0) { *v = side > 0 ? RG.rv[i] : RG.lv[i]; *d = cas_eval(*v, NULL); return true; }
    if(k == 1 || k == -1) { *v = 0; *d = k * INFINITY; return true; }
    return false;
}

static int ivl_cmp(ivl_t const *a, ivl_t const *b)
{
    if(a->lv != b->lv && !rg_same(a->lv, b->lv)) return a->lv < b->lv ? -1 : 1;
    return a->lc == b->lc ? 0 : a->lc ? -1 : 1;
}
/* sorted and joined where they meet */
static int ivl_merge(ivl_t *v, int n)
{
    for(int i = 1; i < n; i++) for(int j = i; j > 0 && ivl_cmp(&v[j], &v[j - 1]) < 0; j--) { ivl_t t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
    int m = 0;
    for(int i = 0; i < n; i++) {
        if(m) {
            ivl_t *c = &v[m - 1];
            bool meet = v[i].lv < c->hv && !rg_same(v[i].lv, c->hv);
            if(!meet && rg_same(v[i].lv, c->hv) && (c->hc || v[i].lc)) meet = true;
            if(meet) {
                if(v[i].hv > c->hv && !rg_same(v[i].hv, c->hv)) { c->hi = v[i].hi; c->hv = v[i].hv; c->hc = v[i].hc; }
                else if(rg_same(v[i].hv, c->hv)) c->hc |= v[i].hc;
                continue;
            }
        }
        v[m++] = v[i];
    }
    return m;
}

static bool rg_fail(char const *why) { cas_range_why = why; return false; }

/* the analysis (no Working lines) */
static bool rg_run2(cx f, int s, cx a, cx b);
static bool rg_run(cx f, int s, cx a, cx b)
{
    int w0 = cas_work_n();
    bool ok = rg_run2(f, s, a, b);
    cas_work_trim(w0);
    return ok;
}
static bool rg_run2(cx f, int s, cx a, cx b)
{
    memset(&RG, 0, sizeof RG);
    double av = a ? cas_eval(a, NULL) : -INFINITY, bv = b ? cas_eval(b, NULL) : INFINITY;
    if((a && !isfinite(av)) || (b && !isfinite(bv))) return rg_fail("From and To: numbers, or empty");
    if(!(av < bv)) return rg_fail("From must be less than To");
    for(int q = 0; q <= S_X; q++)
        if(q != s && !c_free_of(f, q)) return rg_fail("f has a letter as well as x");
    cx pts[RG_MAXP];
    int np = 0, e0 = cas_error;
    cx d1 = cas_simplify(cas_diff(f, s));
    if(cas_error || !d1) { cas_error = e0; return rg_fail("No derivative found"); }
    rg_roots(zero_part(d1, s), s, pts, &np);
    rg_sing(f, s, pts, &np, 0);
    rg_sing(d1, s, pts, &np, 0);
    if(rg_mask) rg_sing(rg_mask, s, pts, &np, 0);
    /* the nodes: a, the points inside in order, b */
    int n = 0;
    RG.x[n] = a; RG.xv[n++] = av;
    for(int pass = 0; pass < np; pass++) {
        int best = -1; double bvv = INFINITY;
        for(int i = 0; i < np; i++) {
            if(!pts[i]) continue;
            double v = cas_eval(pts[i], NULL);
            if(!(v > av) || !(v < bv) || rg_same(v, av) || rg_same(v, bv)) { pts[i] = 0; continue; }
            if(v < bvv) { bvv = v; best = i; }
        }
        if(best < 0) break;
        if(!rg_same(bvv, RG.xv[n - 1]) && n < RG_N - 1) { RG.x[n] = pts[best]; RG.xv[n++] = bvv; }
        pts[best] = 0;
    }
    RG.x[n] = b; RG.xv[n++] = bv;
    RG.n = n;
    for(int i = 0; i < n; i++) {
        double p = RG.xv[i];
        RG.lk[i] = RG.rk[i] = 2;
        if(RG.x[i]) {
            e0 = cas_error;
            bool und = cas_undefined_at(f, s, RG.x[i]) || (rg_mask && !isfinite(f_at(rg_mask, s, p)));
            cx v = und ? 0 : cas_simplify(cas_subst(f, s, RG.x[i]));
            if(cas_error) { cas_error = e0; v = 0; }
            if(v && cas_main_symbol(v) < 0 && isfinite(cas_eval(v, NULL)) && c_free_of(v, S_INF)) { RG.def[i] = true; RG.val[i] = v; continue; }
        }
        double L = 0;
        if(i > 0) { RG.lk[i] = rg_side(f, s, p, isfinite(p) ? -1 : 1, &L); if(!RG.lk[i]) RG.lv[i] = rg_limval(f, s, RG.x[i], p, L, 1); }
        if(i < n - 1) { RG.rk[i] = rg_side(f, s, p, isfinite(p) ? 1 : -1, &L); if(!RG.rk[i]) RG.rv[i] = rg_limval(f, s, RG.x[i], p, L, -1); }
    }
    /* each piece: defined at its middle?, its values, checked by values inside */
    int no = 0, nd = 0;
    for(int i = 0; i + 1 < n; i++) {
        double l = RG.xv[i], r = RG.xv[i + 1];
        double sx[25];
        for(int j = 0; j < 25; j++) {
            double t = (j + 0.5) / 25;
            if(isfinite(l) && isfinite(r)) sx[j] = l + (r - l) * t;
            else if(isfinite(l)) sx[j] = l + pow(2, j - 8) * fmax(1, fabs(l));
            else if(isfinite(r)) sx[j] = r - pow(2, j - 8) * fmax(1, fabs(r));
            else sx[j] = (j & 1 ? 1 : -1) * pow(2, j / 2 - 4);
        }
        int fin = 0;
        for(int j = 0; j < 25; j++) fin += isfinite(f_at(f, s, sx[j])) && (!rg_mask || isfinite(f_at(rg_mask, s, sx[j])));
        if(!fin) continue;
        if(fin < 25) return rg_fail("f is undefined in places");
        RG.piece[i] = true;
        cx v1, v2; double d1v, d2v; bool c1, c2;
        if(!rg_end(i, 1, &v1, &d1v, &c1) || !rg_end(i + 1, -1, &v2, &d2v, &c2)) return rg_fail("f has no limit at an end: give From, To");
        ivl_t *o = &RG.out[no++];
        if(d1v <= d2v) *o = (ivl_t){ v1, v2, d1v, d2v, c1, c2 };
        else *o = (ivl_t){ v2, v1, d2v, d1v, c2, c1 };
        if(!isfinite(o->lv)) o->lo = 0;
        if(!isfinite(o->hv)) o->hi = 0;
        for(int j = 0; j < 25; j++) {
            double v = f_at(f, s, sx[j]), tol = 1e-6 * (1 + fabs(v));
            if(v < o->lv - tol || v > o->hv + tol) return rg_fail("f turns where it cannot be found");
        }
        if(nd && RG.dom[nd - 1].hv == l && (RG.def[i] || RG.dom[nd - 1].hc)) { RG.dom[nd - 1].hi = RG.x[i + 1]; RG.dom[nd - 1].hv = r; RG.dom[nd - 1].hc = RG.def[i + 1]; }
        else RG.dom[nd++] = (ivl_t){ RG.x[i], RG.x[i + 1], l, r, RG.def[i], RG.def[i + 1] };
    }
    for(int i = 0; i < n; i++) {          /* a point on its own (both sides undefined) */
        if(!RG.def[i] || (i && RG.piece[i - 1]) || (i + 1 < n && RG.piece[i])) continue;
        double v = cas_eval(RG.val[i], NULL);
        RG.out[no++] = (ivl_t){ RG.val[i], RG.val[i], v, v, true, true };
        RG.dom[nd++] = (ivl_t){ RG.x[i], RG.x[i], RG.xv[i], RG.xv[i], true, true };
    }
    if(!no) return rg_fail(a || b ? "f is undefined from From to To" : "f is undefined for every x");
    RG.nout = ivl_merge(RG.out, no);
    RG.ndom = ivl_merge(RG.dom, nd);
    return true;
}

/* text with values: \x06 k marks ref k (cas_work_text) */
typedef struct { char t[160]; cx r[10]; int nr; } tb_t;
static void tb(tb_t *b, char const *s) { size_t l = strlen(b->t); snprintf(b->t + l, sizeof b->t - l, "%s", s); }
static void tbv(tb_t *b, cx v)
{
    if(b->nr >= 10) return;
    char m[3] = { 6, (char)('0' + b->nr), 0 };
    b->r[b->nr++] = v;
    tb(b, m);
}
static void tb_ineq(tb_t *b, ivl_t const *v, char const *V)
{
    if(!v->lo && !v->hi) { tb(b, V); tb(b, " any real value"); return; }
    if(v->lo && v->hi && rg_same(v->lv, v->hv)) { tb(b, V); tb(b, " = "); tbv(b, v->lo); return; }
    if(!v->hi) { tb(b, V); tb(b, v->lc ? " \x12 " : " > "); tbv(b, v->lo); return; }
    if(!v->lo) { tb(b, V); tb(b, v->hc ? " \x10 " : " < "); tbv(b, v->hi); return; }
    tbv(b, v->lo); tb(b, v->lc ? " \x10 " : " < "); tb(b, V); tb(b, v->hc ? " \x10 " : " < "); tbv(b, v->hi);
}
static void tb_list(tb_t *b, ivl_t const *v, int n, char const *V)
{
    for(int i = 0; i < n; i++) { if(i) tb(b, " or "); tb_ineq(b, &v[i], V); }
}
static void tb_interval(tb_t *b, ivl_t const *v)
{
    if(v->lo && v->hi && rg_same(v->lv, v->hv)) { tb(b, "{"); tbv(b, v->lo); tb(b, "}"); return; }
    tb(b, v->lo && v->lc ? "[" : "(");
    if(v->lo) tbv(b, v->lo); else tb(b, "\x87" INF_T);
    tb(b, ", ");
    if(v->hi) tbv(b, v->hi); else tb(b, INF_T);
    tb(b, v->hi && v->hc ? "]" : ")");
}
static void tb_put(char const *label, tb_t *b) { cas_work_text(label, b->t, b->r, b->nr); }

/* "As x -> 0+, f(x) -> inf" */
static void rg_limit_line(int i, int side, char const *fname)
{
    int k = side > 0 ? RG.rk[i] : RG.lk[i];
    if(k == 2) return;
    tb_t b = { "", {0}, 0 };
    tb(&b, "As x" ARROW);
    if(!RG.x[i]) tb(&b, RG.xv[i] > 0 ? INF_T : "\x87" INF_T);
    else { tbv(&b, RG.x[i]); tb(&b, side > 0 ? "\xe5\xcb" : "\xe5\xcc"); }
    tb(&b, ", "); tb(&b, fname); tb(&b, ARROW);
    if(k == 1) tb(&b, INF_T);
    else if(k == -1) tb(&b, "\x87" INF_T);
    else tbv(&b, side > 0 ? RG.rv[i] : RG.lv[i]);
    tb_put("", &b);
}

/* where the least (hi 0) or greatest (hi 1) value is */
static void rg_extreme_line(int hi, char const *fname, char const *sname)
{
    ivl_t const *v = &RG.out[hi ? RG.nout - 1 : 0];
    cx w = hi ? v->hi : v->lo;
    bool cl = hi ? v->hc : v->lc;
    tb_t b = { "", {0}, 0 };
    if(!w) { tb_put(hi ? "No upper bound" : "No lower bound", &b); return; }
    if(!cl) {
        tb(&b, hi ? "No greatest value: " : "No least value: "); tb(&b, fname); tb(&b, " never reaches "); tbv(&b, w);
        tb_put("", &b);
        return;
    }
    double d = cas_eval(w, NULL);
    for(int i = 0; i < RG.n; i++) {
        if(!RG.def[i] || !rg_same(cas_eval(RG.val[i], NULL), d)) continue;
        tb(&b, hi ? "Greatest value at x = " : "Least value at x = "); tbv(&b, RG.x[i]); tb(&b, ": "); tb(&b, sname); tb(&b, " = "); tbv(&b, w);
        tb_put("", &b);
        return;
    }
}

/* the range as relations: 5 <= f(x) <= 6, f(x) >= 5, a list when there are gaps */
static cx rg_relation(ivl_t const *v)
{
    cx F = c_sym(S_F0);
    if(!v->lo && !v->hi) return c_rel(R_LT, c_rel(R_LT, c_neg(c_sym(S_INF)), F), c_sym(S_INF));
    if(v->lo && v->hi && rg_same(v->lv, v->hv)) return c_rel(R_EQ, F, v->lo);
    if(!v->hi) return c_rel(v->lc ? R_GE : R_GT, F, v->lo);
    if(!v->lo) return c_rel(v->hc ? R_LE : R_LT, F, v->hi);
    return c_rel(v->hc ? R_LE : R_LT, c_rel(v->lc ? R_LE : R_LT, v->lo, F), v->hi);
}
static cx rg_result(void)
{
    cx r[2 * RG_N];
    for(int i = 0; i < RG.nout; i++) r[i] = rg_relation(&RG.out[i]);
    return RG.nout == 1 ? r[0] : c_list(r, RG.nout);
}

/* the summary lines: the range three ways, least / greatest, open ends, gaps */
static void rg_summary(char const *fname, char const *sname, bool ends_given)
{
    tb_t b = { "", {0}, 0 };
    tb(&b, "{y : ");
    for(int i = 0; i < RG.nout; i++) {
        if(i) tb(&b, "} \xe6\xc3 {y : ");
        if(!RG.out[i].lo && !RG.out[i].hi) tb(&b, "y any real value");
        else tb_ineq(&b, &RG.out[i], "y");
    }
    tb(&b, "}");
    tb_put("Set notation:", &b);
    memset(&b, 0, sizeof b);
    for(int i = 0; i < RG.nout; i++) { if(i) tb(&b, " \xe6\xc3 "); tb_interval(&b, &RG.out[i]); }
    tb_put("Interval:", &b);
    rg_extreme_line(0, sname, sname);
    rg_extreme_line(1, sname, sname);
    /* the given ends where f is undefined: left out */
    int nu = 0, ui[2];
    if(ends_given) {
        if(RG.x[0] && !RG.def[0]) ui[nu++] = 0;
        if(RG.x[RG.n - 1] && !RG.def[RG.n - 1]) ui[nu++] = RG.n - 1;
    }
    if(nu) {
        memset(&b, 0, sizeof b);
        tb(&b, "f is undefined at x = "); tbv(&b, RG.x[ui[0]]);
        if(nu > 1) { tb(&b, " and x = "); tbv(&b, RG.x[ui[1]]); }
        tb_put("", &b);
        memset(&b, 0, sizeof b);
        tb(&b, "The range is for ");
        tb_ineq(&b, &RG.dom[0], "x");
        tb_put("", &b);
    }
    for(int i = 0; i < RG.n; i++) {
        if(RG.def[i]) continue;
        if(i > 0 && RG.piece[i - 1]) rg_limit_line(i, -1, fname);
        if(i + 1 < RG.n && RG.piece[i]) rg_limit_line(i, 1, fname);
    }
    for(int i = 0; i + 1 < RG.n; i++) {
        if(RG.piece[i]) continue;
        memset(&b, 0, sizeof b);
        ivl_t g = { RG.x[i], RG.x[i + 1], RG.xv[i], RG.xv[i + 1], !RG.def[i], !RG.def[i + 1] };
        tb(&b, "Undefined for "); tb_ineq(&b, &g, "x");
        tb_put("", &b);
    }
}

/* f's range for a <= x <= b (0: no end that way). 0 when there is none (cas_range_why says why) */
cx cas_fnrange(cx f, int s, cx a, cx b)
{
    cas_range_why = NULL;
    cas_range_first = -1;
    if(!rg_run(f, s, a, b)) return 0;
    /* the method: the ends, dy/dx, the stationary points */
    if(a && RG.def[0]) { cas_work("At x=", a); cas_work("f(x)=", RG.val[0]); }
    if(b && RG.def[RG.n - 1]) { cas_work("At x=", b); cas_work("f(x)=", RG.val[RG.n - 1]); }
    cx d1 = cas_simplify(cas_diff(f, s));
    cas_work("dy/dx=", d1);
    for(int i = 1; i + 1 < RG.n; i++) {
        if(!RG.def[i]) continue;
        double g = f_at(d1, s, RG.xv[i]);
        if(!(fabs(g) < 1e-9)) continue;
        cas_work("Stationary at x=", RG.x[i]); cas_work("f(x)=", RG.val[i]);
    }
    cas_range_first = cas_work_n();
    rg_summary("f(x)", "f", a || b);
    cas_slot_name[0] = "f(x)";
    return rg_result();
}

/* PFIX2: the domain lines and the range of a function made here (inverse, composite) */
static void rg_domain_line(char const *label)
{
    tb_t b = { "", {0}, 0 };
    if(RG.ndom == 1 && !RG.dom[0].lo && !RG.dom[0].hi) tb(&b, "all real x");
    else tb_list(&b, RG.dom, RG.ndom, "x");
    tb_put(label, &b);
}
static void rg_range_line(char const *label, char const *V)
{
    tb_t b = { "", {0}, 0 };
    if(RG.nout == 1 && !RG.out[0].lo && !RG.out[0].hi) { tb(&b, "all real values"); }
    else tb_list(&b, RG.out, RG.nout, V);
    tb_put(label, &b);
}

/* PFIX2: k*sqrt(u) with k rational -> sqrt(k^2 u) when that has whole-number coefficients (sqrt(4x-20)/2 -> sqrt(x-5)) */
static cx tidy_root(cx g, int s)
{
    if(c_type(g) == C_ADD) {
        int n = c_n(g);
        cx v[n];
        for(int i = 0; i < n; i++) v[i] = tidy_root(c_arg(g, i), s);
        return c_sum(v, n);
    }
    cx k = ONE, r = g;
    if(c_type(g) == C_MUL && c_n(g) == 2 && c_type(c_arg(g, 0)) == C_NUM) { k = c_arg(g, 0); r = c_arg(g, 1); }
    int64_t p, q;
    if(c_type(r) != C_POW || !c_rational(c_arg(r, 1), &p, &q) || p != 1 || q != 2 || !c_rational(k, &p, &q) || c_is(k, 1) || c_is(k, -1)) return g;
    int e0 = cas_error;
    cx u = cas_expand(c_mul(c_powi(c_rational(k, &p, &q) && p < 0 ? c_neg(k) : k, 2), c_arg(r, 0)));
    cx co[8];
    int d = cas_poly(u, s, co, 7);
    if(cas_error || d < 0) { cas_error = e0; return g; }
    for(int i = 0; i <= d; i++) if(!c_integer(co[i], &p)) return g;
    cx t = c_sqrt(u);
    return c_rational(k, &p, &q) && p < 0 ? c_neg(t) : t;
}

/* the inverse of f (in s): y = f(x) solved for x, then written in x. PFIX2: its domain (the range of f);
   when f is many-to-one: two x with the same f(x), and the inverse on each side of the turning point */
cx cas_inverse(cx f, int s)
{
    int Y = s == 24 ? 25 : 24;
    cas_range_first = -1;
    cas_draw_fn = cas_draw_lo = cas_draw_hi = 0;
    cas_work("Let Y =", f);
    int e0 = cas_error;
    cx sol = cas_solve(c_sub(f, c_sym(Y)), s);
    if(cas_error || !sol || c_n(sol) < 1) { cas_error = e0; return 0; }
    cx out[8];
    int n = c_n(sol) < 8 ? c_n(sol) : 8;
    for(int i = 0; i < n; i++) out[i] = tidy_root(cas_subst(c_arg(sol, i), Y, c_sym(s)), s);
    cx shown_sol[8];
    for(int i = 0; i < n; i++) shown_sol[i] = cas_subst(out[i], s, c_sym(Y));
    cas_work("Make x the subject:", c_rel(R_EQ, c_sym(s), n == 1 ? shown_sol[0] : c_list(shown_sol, n)));
    cas_range_first = cas_work_n();
    if(n == 1) {
        cas_draw_fn = out[0];
        /* the domain of the inverse is the range of f */
        int w0 = cas_work_n();
        if(rg_run(f, s, 0, 0) && !(RG.nout == 1 && !RG.out[0].lo && !RG.out[0].hi)) {
            cas_work_trim(w0);
            tb_t b = { "", {0}, 0 };
            tb(&b, "f\xe5\xca(x) = "); tbv(&b, out[0]); tb(&b, ", "); tb_list(&b, RG.out, RG.nout, "x");
            tb_put("", &b);
            cas_work_text("The domain of f\xe5\xca is the range of f", "", NULL, 0);
            cx r[2] = { out[0], rg_relation(&RG.out[0]) };
            if(RG.nout == 1) { cas_draw_lo = RG.out[0].lo; cas_draw_hi = RG.out[0].hi; r[1] = cas_subst(r[1], S_F0, c_sym(s)); return c_list(r, 2); }
            return out[0];
        }
        cas_work_trim(w0);
        tb_t b = { "", {0}, 0 };
        tb(&b, "f\xe5\xca(x) = "); tbv(&b, out[0]);
        tb_put("", &b);
        return out[0];
    }
    /* more than one x for a y: not one-to-one */
    int w0 = cas_work_n();
    cx x0 = 0, x1 = 0, y0 = 0;
    for(int t = 1; t <= 4 && !x0; t++) {
        cx xt = c_int(t);
        e0 = cas_error;
        cx yt = cas_simplify(cas_subst(f, s, xt));
        if(cas_error || !yt || !isfinite(cas_eval(yt, NULL))) { cas_error = e0; continue; }
        for(int j = 0; j < n && !x0; j++) {
            cx xo = cas_simplify(cas_subst(out[j], s, yt));
            double v = cas_error ? NAN : cas_eval(xo, NULL);
            if(cas_error) { cas_error = e0; continue; }
            if(isfinite(v) && !rg_same(v, t) && rg_same(f_at(f, s, v), cas_eval(yt, NULL))) {
                x0 = v < t ? xo : xt; x1 = v < t ? xt : xo; y0 = yt;
            }
        }
    }
    cas_work_trim(w0);
    cx pts[RG_MAXP];
    int np = 0;
    cx d1 = cas_simplify(cas_diff(f, s));
    if(!cas_error && d1) rg_roots(zero_part(d1, s), s, pts, &np);
    cas_error = e0;
    if(x0) {
        tb_t b = { "", {0}, 0 };
        tb(&b, "f(");  tbv(&b, x0); tb(&b, ") = f("); tbv(&b, x1); tb(&b, ") = "); tbv(&b, y0);
        tb_put("f is not one-to-one:", &b);
        cas_work_text("So f has no inverse for all real x", "", NULL, 0);
    }
    if(np == 1) {
        /* each side of the turning point: one branch, the domain of the inverse = the range of f there */
        cx c = pts[0], keep = 0, keepdom = 0;
        double cv = cas_eval(c, NULL);
        for(int side = 1; side >= -1; side -= 2) {
            if(!rg_run(f, s, side > 0 ? c : 0, side > 0 ? 0 : c) || RG.nout != 1) continue;
            double xt = cv + side, yt = f_at(f, s, xt);
            for(int j = 0; j < n; j++) {
                if(!rg_same(f_at(out[j], s, yt), xt)) continue;
                tb_t b = { "", {0}, 0 };
                tb(&b, side > 0 ? "On x \x12 " : "On x \x10 "); tbv(&b, c); tb(&b, ": f\xe5\xca(x) = "); tbv(&b, out[j]);
                tb(&b, ", "); tb_ineq(&b, &RG.out[0], "x");
                tb_put("", &b);
                if(!keep) { keep = out[j]; keepdom = cas_subst(rg_relation(&RG.out[0]), S_F0, c_sym(s)); cas_draw_fn = keep; cas_draw_lo = RG.out[0].lo; cas_draw_hi = RG.out[0].hi; }
                break;
            }
        }
        if(keep) { cx r[2] = { keep, keepdom }; return c_list(r, 2); }
    }
    cas_work("More than one: restrict the domain to choose", 0);
    return c_list(out, n);
}

/* PFIX2: gf(x) = g(f(x)), its domain and range */
cx cas_compose(cx g, cx f, int s)
{
    cas_range_first = -1;
    cas_draw_fn = cas_draw_lo = cas_draw_hi = 0;
    cas_work("Put f(x) in place of x in g:", 0);
    int e0 = cas_error;
    cx r = cas_simplify(cas_subst(g, s, f));
    if(cas_error || !r) return 0;
    r = tidy_root(r, s);
    cas_draw_fn = r;
    cas_range_first = cas_work_n();
    tb_t b = { "", {0}, 0 };
    tbv(&b, r);
    tb_put("gf(x) = g(f(x)) =", &b);
    int w0 = cas_work_n();
    rg_mask = f;                        /* gf is defined only where f is */
    bool ok = rg_run(r, s, 0, 0);
    rg_mask = 0;
    if(ok) {
        cas_work_trim(w0);
        rg_domain_line("Domain:");
        rg_range_line("Range:", "gf(x)");
        if(RG.ndom == 1) { cas_draw_lo = RG.dom[0].lo; cas_draw_hi = RG.dom[0].hi; }
        rg_summary("gf(x)", "gf", false);
    }
    else { cas_work_trim(w0); cas_error = e0; }
    return r;
}

//--- Distributions with letters (PG07) -----------------------------------------------------------

static int first_letter(cx a)
{
    for(int q = 0; q < 26; q++) if(!c_free_of(a, q)) return q;
    return -1;
}
/* the letter after q (none after none) */
static int next_letter(cx a, int q)
{
    for(q++; q > 0 && q < 26; q++) if(!c_free_of(a, q)) return q;
    return -1;
}

/* Nov21: s is t[0]+...+t[k-1] with letters and nothing collected (C+K), so the sum is written once */
static bool as_is(cx s, cx const *t, int k)
{
    if(first_letter(s) < 0 || c_type(s) != C_ADD || c_n(s) != k) return false;
    for(int i = 0; i < k; i++) if(c_type(t[i]) == C_ADD) return false;
    return true;
}

/* k from "the total is 1": the root that makes sense (positive), or 0 */
static cx solve_total(cx total, int u)
{
    cas_work("Total probability = 1:", c_rel(R_EQ, total, ONE));
    int e0 = cas_error;
    cx sol = cas_solve(c_sub(total, ONE), u);
    if(cas_error || !sol || c_type(sol) != C_LIST) { cas_error = e0; return 0; }
    for(int i = 0; i < c_n(sol); i++) {
        cx r = c_arg(sol, i);
        if(c_free_of(r, S_I) && cas_eval(r, NULL) > 0) { cas_work("So", c_rel(R_EQ, c_sym(u), r)); return r; }
    }
    return 0;
}

static cx named(int slot, char const *name, cx v)
{
    cas_slot_name[slot] = name;
    return c_rel(R_EQ, c_sym(S_F0 + slot), v);
}

/* G7: Discrete (Table)'s Find: P(From<=X<=To) */
double cas_dt_from = NAN, cas_dt_to = NAN;
int cas_dt_strict, cas_dt_step = -1, cas_dt_sum = -1;

static void dt_num(double v, char *out, int size)
{
    snprintf(out, size, "%.10g", v);
    for(char *p = out; *p; p++) if(*p == '-') *p = '\x87';
}
/* "P(1<=X<5)", "P(X>=2)", "P(X<5)" (lo, hi NAN: no end that way; slo, shi: < at that end) */
static void dt_name(char *out, int size, double lo, double hi, bool slo, bool shi)
{
    char a[24], b[24];
    dt_num(lo, a, sizeof a);
    dt_num(hi, b, sizeof b);
    if(isnan(hi)) snprintf(out, size, "P(X%s%s)", slo ? ">" : "\x12", a);
    else if(isnan(lo)) snprintf(out, size, "P(X%s%s)", shi ? "<" : "\x10", b);
    else snprintf(out, size, "P(%s%sX%s%s)", a, slo ? "<" : "\x10", shi ? "<" : "\x10", b);
}

/* P(From<=X<=To) as it is written: X<5 as X<=4 when every x is a whole number (the trap in
   "fewer than 5"), which P(X=x) are in, their values added, the total. The sum is over the
   table's own x values, so it is right for any table. 0: an x that is not a number */
static cx dt_prob(cx xs, cx const *p, int n)
{
    static char name[32];
    double lo = cas_dt_from, hi = cas_dt_to, x[24];
    bool slo = (cas_dt_strict & 1) && !isnan(lo), shi = (cas_dt_strict & 2) && !isnan(hi), whole = true;
    for(int i = 0; i < n; i++) {
        x[i] = cas_eval(c_arg(xs, i), NULL);
        if(!isfinite(x[i])) return 0;
        whole = whole && x[i] == floor(x[i]);
    }
    char in[32], lab[72];
    dt_name(name, sizeof name, lo, hi, slo, shi);
    snprintf(in, sizeof in, "%s", name);
    if(whole && (slo || shi)) {
        dt_name(in, sizeof in, slo ? floor(lo) + 1 : lo, shi ? ceil(hi) - 1 : hi, false, false);
        snprintf(lab, sizeof lab, "%s=%s", name, in);
        cas_dt_step = cas_work_n();
        cas_work(lab, 0);
    }
    cx t[24];
    int k = 0, len = snprintf(lab, sizeof lab, "%s=", cas_dt_step >= 0 ? "" : in);
    for(int i = 0; i < n; i++) {
        double e = 1e-9 * fmax(1, fabs(x[i]));
        if(!isnan(lo) && (slo ? x[i] <= lo + e : x[i] < lo - e)) continue;
        if(!isnan(hi) && (shi ? x[i] >= hi - e : x[i] > hi + e)) continue;
        char v[24];
        dt_num(x[i], v, sizeof v);
        if(len < (int)sizeof lab) len += snprintf(lab + len, sizeof lab - len, "%sP(X=%s)", k ? "+" : "", v);
        t[k++] = p[i];
    }
    if(k && len < (int)sizeof lab) cas_work(lab, 0);
    cx S = k ? cas_simplify(c_sum(t, k)) : ZERO;
    if(k > 1 && k <= CAS_WORK_REFS && !as_is(S, t, k)) {
        char txt[100];
        int m = 0;
        for(int i = 0; i < k; i++) m += snprintf(txt + m, sizeof txt - m, i ? "+\x06%c" : "=\x06%c", '0' + i);
        cas_dt_sum = cas_work_n();
        cas_work_text("", txt, t, k);
    }
    snprintf(lab, sizeof lab, "%s=", name);
    cas_work(cas_dt_step >= 0 || k ? "=" : lab, S);
    return named(3, name, S);
}

/* Nov21 Q16: two letters (7C, 5C, 3C, C, K): the total is one equation, not both values. The lines
   a student writes (the table, adding to 1, Find's probability in the letters), then where the
   second equation goes; never a value */
static cx dt_two(cx xs, cx *p, int n, cx total, int u, int w)
{
    for(int i = 0; i < n; i++) p[i] = cas_simplify(p[i]);
    cas_work("P(X=x):", c_list(p, n));
    cx eq = c_rel(R_EQ, total, ONE), out[2];
    if(n <= CAS_WORK_REFS) {
        /* 7C+5C+3C+C+K=1, so 16C+K=1 (the show-that's sum) */
        char txt[100];
        int m = 0;
        for(int i = 0; i < n; i++) m += snprintf(txt + m, sizeof txt - m, i ? "+\x06%c" : "\x06%c", '0' + i);
        snprintf(txt + m, sizeof txt - m, "=1");
        cas_work_text("Total probability = 1:", txt, p, n);
        if(!as_is(total, p, n)) cas_work("So", eq);
    }
    else cas_work("Total probability = 1:", eq);
    int no = 0;
    out[no++] = eq;
    cx P = !isnan(cas_dt_from) || !isnan(cas_dt_to) ? dt_prob(xs, p, n) : 0;
    if(P) out[no++] = P;
    cas_work(P ? "Two letters: set this equal to the value given," : "Two letters: a second equation is needed,", 0);
    cx xy[2] = { c_sym(u), c_sym(w) };      /* the letters as the Result shows them (c, k) */
    cas_work_text("then Equation > Simultaneous", "(\x06" "0 as X, \x06" "1 as Y)", xy, 2);
    return c_list(out, no);
}

/* a discrete table: x values and P(X=x), maybe with one letter (two: the equations, dt_two) */
cx cas_dtable(cx xs, cx ps)
{
    cas_dt_step = cas_dt_sum = -1;
    if(c_type(xs) != C_LIST || c_type(ps) != C_LIST || c_n(xs) != c_n(ps) || c_n(xs) < 1 || c_n(xs) > 24) return 0;
    int n = c_n(xs);
    cx p[24], out[4];
    int no = 0;
    for(int i = 0; i < n; i++) p[i] = c_arg(ps, i);
    cx total = cas_simplify(c_sum(p, n));
    int u = first_letter(total), w = next_letter(total, u);
    if(w >= 0) return next_letter(total, w) >= 0 ? 0 : dt_two(xs, p, n, total, u, w);   /* three letters: no */
    if(u >= 0) {
        cx k = solve_total(total, u);
        if(!k) return 0;
        for(int i = 0; i < n; i++) p[i] = cas_simplify(cas_subst(p[i], u, k));
        cas_work("P(X=x):", c_list(p, n));
        cas_slot_name[0] = "";
        out[no++] = c_rel(R_EQ, c_sym(u), k);
    }
    else if(!c_is(total, 1)) cas_work("The probabilities do not add to 1:", total);
    for(int i = 0; i < n; i++) {
        double v = cas_eval(p[i], NULL);
        if(!(v >= -1e-12 && v <= 1 + 1e-12)) { cas_work("A probability is outside 0 to 1:", p[i]); break; }
    }
    if(!isnan(cas_dt_from) || !isnan(cas_dt_to)) {
        cx P = dt_prob(xs, p, n);
        if(P) out[no++] = P;
    }
    cx ex[24], ex2[24];
    for(int i = 0; i < n; i++) {
        ex[i] = c_mul(c_arg(xs, i), p[i]);
        ex2[i] = c_mul(c_powi(c_arg(xs, i), 2), p[i]);
    }
    cx E = cas_simplify(c_sum(ex, n)), E2 = cas_simplify(c_sum(ex2, n));
    cx V = cas_simplify(c_sub(E2, c_powi(E, 2)));
    cas_work("E(X)=\xe5\x9bxp=", E);
    cas_work("E(X\xe5\xc2)=\xe5\x9bx\xe5\xc2p=", E2);
    cas_work("Var(X)=E(X\xe5\xc2)-E(X)\xe5\xc2=", V);
    out[no++] = named(1, "E(X)", E);
    out[no++] = named(2, "Var(X)", V);
    return c_list(out, no);
}

/* the integral of f from a to b (exact), or 0 */
static cx defint(cx f, int s, cx a, cx b)
{
    int nw = cas_work_n();                  /* the integrator's own lines: not here */
    cx F = cas_integrate(f, s);
    cas_work_trim(nw);
    if(!F || cas_error) return 0;
    return cas_simplify(c_sub(cas_subst(F, s, b), cas_subst(F, s, a)));
}

/* a continuous pdf f on [a, b], maybe with one letter: k, E(X), Var(X), median */
cx cas_cpdf(cx f, int s, cx a, cx b)
{
    cx out[4];
    int no = 0;
    cx total = defint(f, s, a, b);
    if(!total) return 0;
    int u = first_letter(total);
    if(u >= 0 && u != s) {
        cx k = solve_total(total, u);
        if(!k) return 0;
        f = cas_simplify(cas_subst(f, u, k));
        cas_work("f(x)=", f);
        out[no++] = c_rel(R_EQ, c_sym(u), k);
    }
    else if(!c_is(total, 1)) cas_work("The total is not 1:", total);
    cx E = defint(c_mul(c_sym(s), f), s, a, b), E2 = defint(c_mul(c_powi(c_sym(s), 2), f), s, a, b);
    if(!E || !E2) return 0;
    cx V = cas_simplify(c_sub(E2, c_powi(E, 2)));
    cas_work("E(X)=\xe6\xbbxf(x)dx=", E);
    cas_work("E(X\xe5\xc2)=\xe6\xbbx\xe5\xc2" "f(x)dx=", E2);
    cas_work("Var(X)=E(X\xe5\xc2)-E(X)\xe5\xc2=", V);
    out[no++] = named(1, "E(X)", E);
    out[no++] = named(2, "Var(X)", V);
    /* median: F(m) = 1/2 inside [a, b] */
    int nw = cas_work_n();
    cx F = cas_integrate(f, s);
    cas_work_trim(nw);
    if(F && !cas_error) {
        cx eq = cas_simplify(c_sub(c_sub(F, cas_subst(F, s, a)), c_rat(1, 2)));
        cas_work("Median: F(m)=1/2:", c_rel(R_EQ, eq, ZERO));
        int e0 = cas_error;
        cx sol = cas_solve(eq, s);
        double av = cas_eval(a, NULL), bv = cas_eval(b, NULL);
        for(int i = 0; sol && !cas_error && c_type(sol) == C_LIST && i < c_n(sol); i++) {
            cx m = c_arg(sol, i);
            double mv = cas_eval(m, NULL);
            if(c_free_of(m, S_I) && mv >= av - 1e-12 && mv <= bv + 1e-12) { out[no++] = named(3, "median", m); break; }
        }
        cas_error = e0;
    }
    return c_list(out, no);
}

//--- Matrices with letters (PG25) ------------------------------------------------------------------

/* a list of n lists of n: the entries in e[i*n+j]; n, or 0 */
static int as_square(cx m, cx *e)
{
    if(c_type(m) != C_LIST) return 0;
    int n = c_n(m);
    if(n < 1 || n > 4) return 0;
    for(int i = 0; i < n; i++) {
        cx r = c_arg(m, i);
        if(c_type(r) != C_LIST || c_n(r) != n) return 0;
        for(int j = 0; j < n; j++) e[i * n + j] = c_arg(r, j);
    }
    return n;
}

static cx det_of(cx const *e, int n)
{
    if(n == 1) return e[0];
    if(n == 2) return cas_expand(c_sub(c_mul(e[0], e[3]), c_mul(e[1], e[2])));
    cx t[4], sub[9];
    for(int j = 0; j < n; j++) {
        int k = 0;
        for(int r = 1; r < n; r++) for(int c = 0; c < n; c++) if(c != j) sub[k++] = e[r * n + c];
        cx m = c_mul(e[j], det_of(sub, n - 1));
        t[j] = j % 2 ? c_neg(m) : m;
    }
    return cas_expand(c_sum(t, n));
}

/* the determinant; with a letter, the values that make it singular */
cx cas_mdet(cx m)
{
    cx e[16];
    int n = as_square(m, e);
    if(!n) return 0;
    if(n == 3) cas_work("Expand along the top row", 0);
    cx d = cas_simplify(det_of(e, n));
    cas_work("det=", d);
    int u = -1;
    for(int q = 0; q < S_PI && u < 0; q++) if(!c_free_of(d, q)) u = q;
    if(u >= 0) {
        int e0 = cas_error;
        cx sol = cas_solve(d, u);
        if(!cas_error && sol && c_type(sol) == C_LIST) {
            cas_work("Singular (no inverse) when det=0:", sol);
            cas_work("Otherwise it has an inverse", 0);
        }
        cas_error = e0;
    }
    else cas_work(c_is(d, 0) ? "det=0: singular, no inverse" : "det\xe6\x93" "0: it has an inverse", 0);
    return d;
}

/* the inverse, adjugate over determinant (2x2 and 3x3) */
cx cas_minv(cx m)
{
    cx e[16];
    int n = as_square(m, e);
    if(n < 2 || n > 3) return 0;
    cx d = cas_simplify(det_of(e, n));
    cas_work("det=", d);
    if(c_is(d, 0)) { cas_work("det=0: singular, no inverse", 0); cas_error = CAS_MATH; return 0; }
    cx rows[3];
    for(int i = 0; i < n; i++) {
        cx row[3];
        for(int j = 0; j < n; j++) {
            /* cofactor of (j, i): the adjugate is the transposed cofactors */
            cx sub[4];
            int k = 0;
            for(int r = 0; r < n; r++) for(int c = 0; c < n; c++) if(r != j && c != i) sub[k++] = e[r * n + c];
            cx cf = n == 2 ? sub[0] : det_of(sub, 2);
            if((i + j) % 2) cf = c_neg(cf);
            row[j] = cas_simplify(c_div(cf, d));
        }
        rows[i] = c_list(row, n);
    }
    cas_work("Inverse = (1/det) \xa9 adjugate (cofactors, transposed)", 0);
    return c_list(rows, n);
}

//--- Vectors with letters (PG19) ------------------------------------------------------------------

static bool vec3(cx v, cx *o, int *n)
{
    if(c_type(v) != C_LIST || c_n(v) < 2 || c_n(v) > 3) return false;
    *n = c_n(v);
    for(int i = 0; i < 3; i++) o[i] = i < *n ? c_arg(v, i) : ZERO;
    return true;
}
static cx vlist(cx const *v, int n) { cx t[3]; for(int i = 0; i < n; i++) t[i] = cas_simplify(v[i]); return c_list(t, n); }
static cx vdot(cx const *a, cx const *b) { return cas_simplify(c_add(c_add(c_mul(a[0], b[0]), c_mul(a[1], b[1])), c_mul(a[2], b[2]))); }
static void vcross(cx const *a, cx const *b, cx *o)
{
    o[0] = cas_simplify(c_sub(c_mul(a[1], b[2]), c_mul(a[2], b[1])));
    o[1] = cas_simplify(c_sub(c_mul(a[2], b[0]), c_mul(a[0], b[2])));
    o[2] = cas_simplify(c_sub(c_mul(a[0], b[1]), c_mul(a[1], b[0])));
}
static cx vlen(cx const *a) { return cas_simplify(c_sqrt(vdot(a, a))); }

/* the angle between u and v: cos, then the angle (degrees) */
cx cas_vangle(cx u, cx v)
{
    cx a[3], b[3];
    int n, m;
    if(!vec3(u, a, &n) || !vec3(v, b, &m) || n != m) return 0;
    cx d = vdot(a, b), la = vlen(a), lb = vlen(b);
    cas_work("a.b=", d);
    cas_work("|a|=", la);
    cas_work("|b|=", lb);
    cx c = cas_simplify(c_div(d, c_mul(la, lb)));
    cas_work("cos\xe6\x47=a.b/(|a||b|)=", c);
    double cv = cas_eval(c, NULL);
    if(!isfinite(cv)) return c;
    double deg = acos(cv > 1 ? 1 : cv < -1 ? -1 : cv) * 180 / M_PI;
    cas_work(fabs(cv) < 1e-12 ? "a.b=0: perpendicular" : "\xe6\x47 (degrees)=", fabs(cv) < 1e-12 ? 0 : c_flt(deg));
    return c_flt(deg);
}

/* the lines a1 + L d1 and a2 + M d2: {L, M, point}, or a word in the Working */
cx cas_vmeet(cx a1, cx d1, cx a2, cx d2, int *kind)
{
    cx A[3], D[3], B[3], E[3];
    int n1, n2, n3, n4;
    if(!vec3(a1, A, &n1) || !vec3(d1, D, &n2) || !vec3(a2, B, &n3) || !vec3(d2, E, &n4)) return 0;
    int n = n1;
    cx cr[3];
    vcross(D, E, cr);
    if(c_is(cr[0], 0) && c_is(cr[1], 0) && c_is(cr[2], 0)) {
        cas_work("The directions are multiples: parallel", 0);
        *kind = 1;
        return ZERO;
    }
    int L = 11, M = 12;                     /* lambda, mu as L, M */
    cx eq[3];
    for(int i = 0; i < n; i++) {
        eq[i] = c_rel(R_EQ, c_add(A[i], c_mul(c_sym(L), D[i])), c_add(B[i], c_mul(c_sym(M), E[i])));
        cas_work(i == 0 ? "Equate the parts:" : "", eq[i]);
    }
    int st = 0;
    cx sol = 0;
    /* two of the equations that fix L and M */
    for(int p = 0; p < n && !sol; p++)
        for(int q = p + 1; q < n && !sol; q++) {
            cx two[2] = { eq[p], eq[q] };
            int e0 = cas_error;
            sol = cas_simult(two, 2, &st);
            if(cas_error || st) { cas_error = e0; sol = 0; }
        }
    if(!sol) { *kind = 2; cas_work("No L, M fit: the lines do not meet (skew)", 0); return ZERO; }
    /* sol: {L=.., M=..} */
    cx lv = 0, mv = 0;
    for(int i = 0; i < c_n(sol); i++) {
        cx r = c_arg(sol, i);
        if(c_type(r) == C_REL && c_type(c_arg(r, 0)) == C_SYM) {
            if(c_kind(c_arg(r, 0)) == L) lv = c_arg(r, 1);
            if(c_kind(c_arg(r, 0)) == M) mv = c_arg(r, 1);
        }
    }
    if(!lv || !mv) return 0;
    cas_work("Solve two of them:", sol);
    for(int i = 0; i < n; i++) {
        cx chk = cas_simplify(c_sub(c_add(A[i], c_mul(lv, D[i])), c_add(B[i], c_mul(mv, E[i]))));
        if(!c_is(chk, 0)) { *kind = 2; cas_work("The other part does not fit: skew", 0); return ZERO; }
    }
    cx P[3];
    for(int i = 0; i < 3; i++) P[i] = cas_simplify(c_add(A[i], c_mul(lv, D[i])));
    cas_work("Every part fits: they meet at", vlist(P, n));
    *kind = 0;
    return vlist(P, n);
}

/* the plane through p, q, r: n.r = d as {n, d} */
cx cas_vplane(cx p, cx q, cx r)
{
    cx P[3], Q[3], R[3], u[3], v[3], N[3];
    int a, b, c;
    if(!vec3(p, P, &a) || !vec3(q, Q, &b) || !vec3(r, R, &c) || a != 3 || b != 3 || c != 3) return 0;
    for(int i = 0; i < 3; i++) { u[i] = cas_simplify(c_sub(Q[i], P[i])); v[i] = cas_simplify(c_sub(R[i], P[i])); }
    cas_work("PQ=", vlist(u, 3));
    cas_work("PR=", vlist(v, 3));
    vcross(u, v, N);
    cas_work("n=PQ\xa9PR=", vlist(N, 3));
    cx d = vdot(N, P);
    cas_work("d=n.P=", d);
    cas_slot_name[0] = "x"; cas_slot_name[1] = "y"; cas_slot_name[2] = "z";
    cx lhs = c_add(c_add(c_mul(N[0], c_sym(S_F0)), c_mul(N[1], c_sym(S_F0 + 1))), c_mul(N[2], c_sym(S_F0 + 2)));
    return c_rel(R_EQ, lhs, d);
}

/* the distance from point p to the line a + t d */
cx cas_vdist(cx p, cx a, cx d)
{
    cx P[3], A[3], D[3], w[3], cr[3];
    int n1, n2, n3;
    if(!vec3(p, P, &n1) || !vec3(a, A, &n2) || !vec3(d, D, &n3)) return 0;
    for(int i = 0; i < 3; i++) w[i] = cas_simplify(c_sub(P[i], A[i]));
    cas_work("AP=", vlist(w, n1));
    vcross(w, D, cr);
    cas_work("AP\xa9" "d=", vlist(cr, 3));
    cx r = cas_simplify(c_div(vlen(cr), vlen(D)));
    cas_work("distance=|AP\xa9" "d|/|d|=", r);
    return r;
}

//--- Complex equations in z and z* (PG53), parametric curves (PG44) -----------------------------

/* real and imaginary parts of an expanded expression (i appears to the first power) */
static void re_im(cx e, cx *re, cx *im)
{
    e = cas_expand(e);
    int n = c_type(e) == C_ADD ? c_n(e) : 1;
    cx r = ZERO, m = ZERO;
    for(int k = 0; k < n; k++) {
        cx t = n > 1 ? c_arg(e, k) : e;
        if(c_free_of(t, S_I)) r = c_add(r, t);
        else m = c_add(m, cas_simplify(c_div(t, c_sym(S_I))));
    }
    *re = cas_simplify(r);
    *im = cas_simplify(m);
}

/* an equation in Z (z) and W (z*): z = x + iy, real and imaginary parts equal */
cx cas_zsolve(cx eq)
{
    int Z = 25, W = 22, X = 23, Y = 24;
    cx f = c_type(eq) == C_REL ? c_sub(c_arg(eq, 0), c_arg(eq, 1)) : eq;
    if(!c_free_of(f, X) || !c_free_of(f, Y)) return 0;
    cx z = c_add(c_sym(X), c_mul(c_sym(S_I), c_sym(Y))), zc = c_sub(c_sym(X), c_mul(c_sym(S_I), c_sym(Y)));
    cas_work("Put z=x+iy, z*=x-iy", 0);
    cx g = cas_expand(cas_subst(cas_subst(f, Z, z), W, zc));
    cx re, im;
    re_im(g, &re, &im);
    cas_work("Real parts:", c_rel(R_EQ, re, ZERO));
    cas_work("Imaginary parts:", c_rel(R_EQ, im, ZERO));
    cx two[2] = { c_rel(R_EQ, re, ZERO), c_rel(R_EQ, im, ZERO) };
    int st = 0, e0 = cas_error;
    cx sol = cas_simult(two, 2, &st);
    if(!cas_error && st == 2) { cas_work("The parts cannot both be 0: no z", 0); return c_list(NULL, 0); }
    /* several solution sets: each {X=.., Y=..} to x + iy */
    if(!cas_error && sol && !st && c_type(sol) == C_LIST && c_n(sol) && c_type(c_arg(sol, 0)) == C_LIST) {
        cx outs[8];
        int no = 0;
        for(int k = 0; k < c_n(sol) && no < 8; k++) {
            cx set = c_arg(sol, k), xv = 0, yv = 0;
            for(int i = 0; i < c_n(set); i++) {
                cx r = c_arg(set, i);
                if(c_type(r) == C_REL && c_type(c_arg(r, 0)) == C_SYM) {
                    if(c_kind(c_arg(r, 0)) == X) xv = c_arg(r, 1);
                    if(c_kind(c_arg(r, 0)) == Y) yv = c_arg(r, 1);
                }
            }
            if(xv && yv && c_free_of(xv, S_I) && c_free_of(yv, S_I)) outs[no++] = cas_simplify(c_add(xv, c_mul(c_sym(S_I), yv)));
        }
        cas_work("z=", c_list(outs, no));
        return c_list(outs, no);
    }
    if(cas_error || !sol || st) {
        cas_error = e0;
        /* one of them in one letter: solve it, then the other */
        sol = 0;
        for(int k = 0; k < 2 && !sol; k++) {
            cx a = k ? im : re, b = k ? re : im;
            int v = c_free_of(a, X) ? Y : c_free_of(a, Y) ? X : -1;
            if(v < 0) continue;
            cx s1 = cas_solve(a, v);
            if(cas_error || !s1 || c_type(s1) != C_LIST) { cas_error = e0; continue; }
            cx outs[8];
            int no = 0;
            for(int i = 0; i < c_n(s1) && no < 8; i++) {
                cx bv = cas_subst(b, v, c_arg(s1, i));
                int w = v == X ? Y : X;
                cx s2 = cas_solve(bv, w);
                if(cas_error || !s2 || c_type(s2) != C_LIST) { cas_error = e0; continue; }
                for(int j = 0; j < c_n(s2) && no < 8; j++) {
                    cx xv = v == X ? c_arg(s1, i) : c_arg(s2, j), yv = v == Y ? c_arg(s1, i) : c_arg(s2, j);
                    if(!c_free_of(xv, S_I) || !c_free_of(yv, S_I)) continue;
                    outs[no++] = cas_simplify(c_add(xv, c_mul(c_sym(S_I), yv)));
                }
            }
            if(no) sol = c_list(outs, no);
        }
        if(!sol) return 0;
        cas_work("z=", sol);
        return sol;
    }
    cx xv = 0, yv = 0;
    for(int i = 0; i < c_n(sol); i++) {
        cx r = c_arg(sol, i);
        if(c_type(r) == C_REL && c_type(c_arg(r, 0)) == C_SYM) {
            if(c_kind(c_arg(r, 0)) == X) xv = c_arg(r, 1);
            if(c_kind(c_arg(r, 0)) == Y) yv = c_arg(r, 1);
        }
    }
    if(!xv || !yv) return 0;
    cas_work("So", sol);
    return cas_simplify(c_add(xv, c_mul(c_sym(S_I), yv)));
}

/* every copy of the subtree from replaced by to */
static cx subst_expr(cx a, cx from, cx to)
{
    if(!c_cmp(a, from)) return to;
    int n = c_n(a);
    if(!n || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = subst_expr(c_arg(a, i), from, to);
    switch(c_type(a)) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

/* x(t), y(t) -> an equation in x and y (X, Y): t eliminated, or sin^2 + cos^2 = 1 */
char const *cas_pcart_why;               /* UX7: the eliminations tried, when none works */
/* PFIX4: a number as Casio text: -1/4 as a minus and a fraction; false when it is not a fraction or whole */
static bool num_text(cx v, char *t, int size)
{
    int64_t p, q;
    if(!c_rational(v, &p, &q)) return false;
    char const *m = p < 0 ? "\x87" : "";
    if(p < 0) p = -p;
    if(q == 1) snprintf(t, size, "%s%lld", m, (long long)p);
    else snprintf(t, size, "%s\x01%lld\x02%lld\x03", m, (long long)p, (long long)q);
    return true;
}

/* PFIX4: x = k u^2 + c (u linear in t) gives two t; the T range (cas_pcart_lo/hi) picks one: the sign of u
   there ("4T+1 = sqrt(x)/2 (positive root, since 4T+1 >= 0 for -1/4 <= T <= 0)"); with no range, the
   first, saying the range decides. Other two-root cases: the root that gives back T over the range */
cx cas_pcart_lo, cas_pcart_hi, cas_pcart_u, cas_pcart_w;
int cas_pcart_sign;
static cx pcart_pick(cx x, int t, cx sol)
{
    cas_pcart_u = cas_pcart_w = 0;
    int X = 23;
    cx lo = cas_pcart_lo, hi = cas_pcart_hi;
    double l = lo ? cas_eval(lo, NULL) : NAN, h = hi ? cas_eval(hi, NULL) : NAN;
    bool range = !isnan(l) && !isnan(h) && l <= h;
    /* the u^2 form */
    cx u = 0, k = 0, c = ZERO;
    for(int i = 0; i < nterms(x); i++) {
        cx tm = term(x, i), kk = ONE, b = tm;
        if(c_free_of(tm, t)) { c = c_add(c, tm); continue; }
        if(c_type(tm) == C_MUL && c_n(tm) == 2 && c_free_of(c_arg(tm, 0), t)) { kk = c_arg(tm, 0); b = c_arg(tm, 1); }
        int64_t p;
        cx pc[3];
        if(u || c_type(b) != C_POW || !c_integer(c_arg(b, 1), &p) || p != 2 || cas_poly(c_arg(b, 0), t, pc, 1) != 1) { u = 0; k = 0; break; }
        u = c_arg(b, 0); k = kk;
    }
    if(u && k) {
        cx w = cas_simplify(c_sqrt(cas_simplify(c_div(c_sub(c_sym(X), c), k))));
        double ul = range ? cas_eval(cas_subst(u, t, lo), NULL) : NAN, uh = range ? cas_eval(cas_subst(u, t, hi), NULL) : NAN;
        int sg = !range ? 1 : ul >= -1e-12 && uh >= -1e-12 ? 1 : ul <= 1e-12 && uh <= 1e-12 ? -1 : 0;
        if(cas_error) return 0;
        cx rhs = sg < 0 ? c_neg(w) : w;
        cas_pcart_u = u; cas_pcart_w = rhs; cas_pcart_sign = range ? sg : 2;
        char txt[100], a[24], b[24];
        if(range && num_text(lo, a, sizeof a) && num_text(hi, b, sizeof b)) {
            if(sg) snprintf(txt, sizeof txt, sg > 0 ? "\x06" "0 = \x06" "1 (positive root: \x06" "0 \x12 0 for %s \x10 T \x10 %s)"
                                                : "\x06" "0 = \x06" "1 (negative root: \x06" "0 \x10 0 for %s \x10 T \x10 %s)", a, b);
            else snprintf(txt, sizeof txt, "\x06" "0 = \x06" "1: both roots (\x06" "0 changes sign for %s \x10 T \x10 %s)", a, b);
            cas_work_text("", txt, (cx[]){ u, rhs }, 2);
        }
        else
            cas_work_text("", "\x06" "0 = \x06" "1 (the positive root; the range of T decides: give For T from, to)", (cx[]){ u, w }, 2);
        cx r = cas_solve(c_rel(R_EQ, u, rhs), t);
        if(!cas_error && r && c_type(r) == C_LIST && c_n(r) == 1) return c_arg(r, 0);
        return c_arg(sol, 0);
    }
    if(!range) {
        cas_work("Two values of t: the first is taken (the range of T decides)", 0);
        return c_arg(sol, 0);
    }
    /* the root that gives back T across the range */
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    for(int j = 0; j < c_n(sol); j++) {
        bool ok = true;
        for(int q = 0; q <= 4 && ok; q++) {
            double tt = l + (h - l) * q / 4;
            sv[t] = tt;
            sv[X] = cas_eval(x, sv);
            double back = cas_eval(c_arg(sol, j), sv);
            ok = !isnan(back) && fabs(back - tt) < 1e-6 * (1 + fabs(tt));
        }
        if(ok) { cas_work_text("The root that gives T for", "\x06" "0 \x10 T \x10 \x06" "1", (cx[]){ lo, hi }, 2); return c_arg(sol, j); }
    }
    cas_work("Two values of t: the range of T needs both", 0);
    return c_arg(sol, 0);
}

cx cas_pcart(cx x, cx y, int t)
{
    int X = 23, Y = 24;
    cas_pcart_why = NULL;
    if(has_fn(x, F_SIN) || has_fn(x, F_COS)) {
        /* x = a + b cos t (or sin), y = c + d sin t (or cos) */
        cx cx_[2], cy[2];
        cx cs = c_fn(F_COS, c_sym(t)), sn = c_fn(F_SIN, c_sym(t));
        int K = 10;
        /* write x and y as polynomials in cos t / sin t of degree 1 */
        cx xk = cas_expand(cas_subst(x, t, c_sym(t))), yk = cas_expand(cas_subst(y, t, c_sym(t)));
        cx px = 0, py = 0;
        for(int which = 0; which < 2 && !(px && py); which++) {
            cx tx = which ? sn : cs, ty = which ? cs : sn;
            /* replace the trig function by K and read off a + bK */
            cx gx = cas_expand(subst_expr(xk, tx, c_sym(K))), gy = cas_expand(subst_expr(yk, ty, c_sym(K)));
            if(!c_free_of(gx, t) || !c_free_of(gy, t)) continue;
            if(cas_poly(gx, K, cx_, 1) != 1 || cas_poly(gy, K, cy, 1) != 1) continue;
            px = cas_simplify(c_div(c_sub(c_sym(X), cx_[0]), cx_[1]));
            py = cas_simplify(c_div(c_sub(c_sym(Y), cy[0]), cy[1]));
            cas_work(which ? "sin t=" : "cos t=", px);
            cas_work(which ? "cos t=" : "sin t=", py);
        }
        if(!px) { cas_pcart_why = "Tried sin\xe5\xc2+cos\xe5\xc2=1; x and y must be a+b cos t and c+d sin t"; return 0; }
        cas_work("Use sin\xe5\xc2t+cos\xe5\xc2t=1", 0);
        return c_rel(R_EQ, c_add(c_powi(px, 2), c_powi(py, 2)), ONE);
    }
    cas_pcart_why = NULL;
    {   /* UX7: x = a + b t^m, y = c + d t^n: (x-a)/b = t^m, (y-c)/d = t^n, so ((x-a)/b)^n = ((y-c)/d)^m
           (x = 2 + t^3, y = t^2 - 1: (x-2)^2 = (y+1)^3, AQA 7357/2 SQP Q3b). A linear one is made t's subject below. */
        cx px[13], py[13];
        int dx = cas_poly(cas_expand(x), t, px, 12), dy = cas_poly(cas_expand(y), t, py, 12);
        bool mono = dx >= 2 && dy >= 2;
        for(int i = 1; mono && i < dx; i++) mono = c_is(px[i], 0);
        for(int i = 1; mono && i < dy; i++) mono = c_is(py[i], 0);
        if(mono && c_free_of(px[0], t) && c_free_of(px[dx], t) && c_free_of(py[0], t) && c_free_of(py[dy], t)) {
            int g = dx, h = dy;
            while(h) { int r = g % h; g = h; h = r; }
            cx u = cas_simplify(c_div(c_sub(c_sym(X), px[0]), px[dx])), v = cas_simplify(c_div(c_sub(c_sym(Y), py[0]), py[dy]));
            cas_work("Powers of t:", c_rel(R_EQ, c_powi(c_sym(t), dx), u));
            cas_work("and", c_rel(R_EQ, c_powi(c_sym(t), dy), v));
            char lab[48];
            snprintf(lab, sizeof lab, "Powers %d and %d: both are T^%d", dy / g, dx / g, dx * dy / g);
            cas_work(lab, 0);
            return c_rel(R_EQ, c_powi(u, dy / g), c_powi(v, dx / g));
        }
        if(dy == 1 && dx != 1 && c_free_of(py[0], t) && c_free_of(py[1], t)) {
            /* y linear: t from y, into x */
            cx tv = cas_simplify(c_div(c_sub(c_sym(Y), py[0]), py[1]));
            cas_work("Make t the subject:", c_rel(R_EQ, c_sym(t), tv));
            cx xv = cas_simplify(cas_expand(cas_subst(x, t, tv)));
            cas_work("Put it into x:", c_rel(R_EQ, c_sym(X), xv));
            return c_rel(R_EQ, c_sym(X), xv);
        }
        cas_error = 0;
    }
    int e0 = cas_error;
    cx sol = cas_solve(c_sub(x, c_sym(X)), t);
    if(cas_error || !sol || c_type(sol) != C_LIST || c_n(sol) < 1) {
        cas_error = e0;
        cas_pcart_why = "Tried t from x or y, powers of t and sin\xe5\xc2+cos\xe5\xc2=1; none works";
        return 0;
    }
    cx tv = c_arg(sol, 0);
    if(c_n(sol) >= 2) tv = pcart_pick(x, t, sol);       /* PFIX4: which root, and why */
    if(!tv) return 0;
    cas_work("Make t the subject:", c_rel(R_EQ, c_sym(t), tv));
    cx yv = cas_simplify(cas_subst(y, t, tv));
    cas_work("Put it into y:", c_rel(R_EQ, c_sym(Y), yv));
    return c_rel(R_EQ, c_sym(Y), yv);
}

/* the area under a parametric curve: the integral of y dx/dt from t1 to t2 */
cx cas_parea(cx x, cx y, int t, cx t1, cx t2)
{
    cx dx = cas_simplify(cas_diff(x, t));
    cas_work("dx/dt=", dx);
    cx f = cas_simplify(cas_expand(c_mul(y, dx)));
    cas_work("Area=\xe6\xbby (dx/dt) dt, y dx/dt=", f);
    int nw = cas_work_n();
    cx F = cas_integrate(f, t);
    cas_work_trim(nw);
    if(!F || cas_error) return 0;
    cas_work("Integral:", F);
    cx A = cas_simplify(c_sub(cas_subst(F, t, t2), cas_subst(F, t, t1)));
    cas_work("Between the limits:", A);
    return A;
}

//--- Fixed-point iteration (PG46) -----------------------------------------------------------------

/* x(n+1) = g(x(n)) from x0, n steps: the values; the Working says whether it
   converges (|g'| < 1 at the root) and how (staircase or cobweb) */
cx cas_fixedpt(cx g, int s, cx x0, int n, int first)
{
    double sv[S_COUNT], x = cas_eval(x0, NULL);
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    if(!isfinite(x) || n < 1 || n > 30) return 0;
    cx vals[31];
    int k = 0;
    vals[k++] = c_flt(x);
    /* PFIX3: the rearrangement as the iteration, then each value from the one before */
    {
        int e0 = cas_error;
        cas_work_text("Iterate:", XN1 " = \x06" "0", (cx[]){ as_xn(g, s) }, 1);
        cas_error = e0;
    }
    for(int i = 0; i < n; i++) {
        sv[s] = x;
        double was = x;
        x = cas_eval(g, sv);
        if(!isfinite(x)) { cas_work("g has no value here: the iteration stops", 0); break; }
        vals[k++] = c_flt(x);
        if(k <= 12) {
            char t[60];
            int sl = x_sub(t, sizeof t, k - 1 + first);
            snprintf(t + sl, sizeof t - sl, " = g(\x06" "0) = \x06" "1");
            cas_work_text("", t, (cx[]){ c_flt(was), c_flt(x) }, 2);
        }
    }
    cx d = cas_simplify(cas_diff(g, s));
    cas_work("g'(x)=", d);
    sv[s] = x;
    double gd = cas_eval(d, sv);
    if(isfinite(gd)) {
        cas_work("g' at the last value=", c_flt(gd));
        cas_work(fabs(gd) < 1 ? "|g'|<1 there: it converges" : "|g'|>1 there: it diverges (try another rearrangement)", 0);
        cas_work(gd > 0 ? "g'>0: a staircase diagram" : "g'<0: a cobweb diagram", 0);
    }
    if(k >= 2) {
        double a = c_float(vals[k - 2]), b = c_float(vals[k - 1]);
        if(fabs(a - b) < 1e-9 * (1 + fabs(b))) cas_work("The values have settled: the root to this accuracy", 0);
    }
    /* NOV3FIX2: "an interval of width 0.001" (AQA 7357/1 Jun21 Q7d): the first two values next to each other in one
       0.001 step, the root's step found by x - g(x) changing sign at its ends (a staircase never has the root between them) */
    for(int i = 1; i < k; i++) {
        double a = c_float(vals[i - 1]), b = c_float(vals[i]), lo = a < b ? a : b, hi = a < b ? b : a;
        double l = floor(lo * 1000 + 1e-9), h = ceil(hi * 1000 - 1e-9);
        if(h < l + 1) h = l + 1;
        if(h - l > 2 || fabs(lo) > 1e6) continue;
        for(double c = l; c < h; c++) {
            double e[2];
            for(int j = 0; j < 2; j++) { sv[s] = (c + j) / 1000; e[j] = (c + j) / 1000 - cas_eval(g, sv); }
            if(!isfinite(e[0]) || !isfinite(e[1]) || e[0] * e[1] > 0) continue;
            char t[100], n0[16], n1[16];
            int sl = x_sub(t, sizeof t, i - 1 + first);
            sl += snprintf(t + sl, sizeof t - sl, ", ");
            sl += x_sub(t + sl, sizeof t - sl, i + first);
            snprintf(n0, sizeof n0, "%.3f", c / 1000);
            snprintf(n1, sizeof n1, "%.3f", (c + 1) / 1000);
            snprintf(t + sl, sizeof t - sl, ": root in %s\x10x\x10%s", n0, n1);     /* one row on the result */
            cas_work(t, 0);
            i = k;
            break;
        }
    }
    return c_list(vals, k);
}

//--- Name a transformation (PG33) -----------------------------------------------------------------

static bool letters_free(cx a, int s) { return c_free_of(a, s); }

/* the first function of s inside a (0: none) */
static cx fn_node(cx a, int s)
{
    if(c_type(a) == C_FN) return a;
    for(int i = 0; i < c_n(a); i++) if(!c_free_of(c_arg(a, i), s)) return fn_node(c_arg(a, i), s);
    return 0;
}

/* g = a f(x + c) + d read off the arguments of a function (sin(x) to
   sin(x + pi/3), cos(2x) to cos(2x - pi/2)); a sin + b cos is put in R form first */
static int transf_fn(cx f, cx g, int s)
{
    cx cf[2], cg[2], d = ZERO, v[4], nf = fn_node(f, s), ng;
    int e0 = cas_error, nw = cas_work_n();
    if(!nf || cas_poly(c_arg(nf, 0), s, cf, 1) != 1) return 0;
    if(c_kind(nf) <= F_COS && c_type(g) == C_ADD) {
        cx t = ZERO;
        for(int i = 0; i < c_n(g); i++) if(c_free_of(c_arg(g, i), s)) d = c_add(d, c_arg(g, i)); else t = c_add(t, c_arg(g, i));
        for(int form = 0; form < 2 && c_type(t) == C_ADD; form++) {
            /* R sin(x+-alpha) or R cos(x+-alpha): the form that fits (checked at a point) */
            double sv[S_COUNT] = { 0 };
            sv[s] = 0.7;
            cx r = cas_rform(t, s, (c_kind(nf) == F_SIN ? 1 : 3) + form, cas_trig_half());   /* UX7: alpha in the angle setting, as the input's own shifts */
            if(r && !cas_error && !cas_rform_why && fabs(cas_eval(cas_trig_radians(r), sv) - cas_eval(cas_trig_radians(t), sv)) < 1e-9) { g = c_add(r, d); break; }
            cas_error = e0;
            cas_work_trim(nw);
        }
    }
    if(!(ng = fn_node(g, s)) || c_kind(ng) != c_kind(nf) || cas_poly(c_arg(ng, 0), s, cg, 1) != 1 || c_cmp(cf[1], cg[1])) return 0;
    cx c = cas_simplify(c_div(c_sub(cg[0], cf[0]), cf[1])), xc = c_add(c_sym(s), c);
    if(c_is(c, 0)) return 0;
    cx moved = subst_expr(cas_subst(f, s, xc), cas_subst(c_arg(nf, 0), s, xc), c_arg(ng, 0));
    /* both linear in the function: a from its two coefficients */
    if(cas_poly(subst_expr(moved, ng, c_sym(S_F0 + 1)), S_F0 + 1, v, 1) != 1 || cas_poly(subst_expr(g, ng, c_sym(S_F0 + 1)), S_F0 + 1, v + 2, 1) != 1) return 0;
    cx a = cas_simplify(c_div(v[3], v[1]));
    d = cas_simplify(cas_expand(c_sub(v[2], c_mul(a, v[0]))));
    if(cas_error || !c_free_of(d, s) || !c_free_of(a, s)) { cas_error = e0; cas_work_trim(nw); return 0; }
    cas_work("a f(x+c)+d with c=", c);
    if(!c_is(a, 1)) cas_work("Stretch parallel to the y-axis, scale factor", a);
    cas_work(c_is(a, 1) ? "Translation by the vector" : "then translation by the vector", c_list((cx[]){ cas_simplify(c_neg(c)), d }, 2));
    return c_is(a, 1) ? 1 : 7;
}

/* which transformation takes y = f(x) to y = g(x): 1 translation, 2 stretch
   parallel to y, 3 stretch parallel to x, 4 reflection in the x-axis,
   5 reflection in the y-axis, 6 identical, 0 not found. Details in the Working */
int cas_transf(cx f, cx g, int s)
{
    cx d = cas_simplify(cas_expand(c_sub(g, f)));
    if(letters_free(d, s)) {
        if(c_is(d, 0)) { cas_work("g(x)=f(x): the same curve", 0); return 6; }
        cas_work("g(x)=f(x)+", d);
        cas_work("Translation by the vector", c_list((cx[]){ ZERO, d }, 2));
        return 1;
    }
    cx k = cas_simplify(c_div(g, f));
    if(letters_free(k, s) && !c_is(k, 0)) {
        cas_work("g(x)=k f(x), k=", k);
        if(c_is(k, -1)) { cas_work("Reflection in the x-axis", 0); return 4; }
        cas_work("Stretch parallel to the y-axis, scale factor", k);
        return 2;
    }
    if(c_is(cas_simplify(cas_expand(c_sub(g, cas_subst(f, s, c_neg(c_sym(s)))))), 0)) {
        cas_work("g(x)=f(-x): reflection in the y-axis", 0);
        return 5;
    }
    /* f(x + c) + d: c from one point, then the rest checked */
    int C = S_F0 + 1;
    cx x0 = c_rat(7, 10);
    int e0 = cas_error;
    cx g0 = cas_simplify(cas_subst(g, s, x0));
    for(int pass = 0; pass < 2; pass++) {
        /* pass 0: f(x + c) (+ d); pass 1: f(bx) */
        cx arg = pass ? c_mul(c_sym(C), c_sym(s)) : c_add(c_sym(s), c_sym(C));
        cx fx = cas_subst(f, s, arg);
        cx eq = pass ? c_sub(cas_subst(fx, s, x0), g0) : c_sub(cas_subst(fx, s, x0), cas_subst(f, s, c_add(x0, c_sym(C))));
        (void)eq;
        /* try the roots of f(x0 + c) = g(x0) (pass 0) or f(b x0) = g(x0) (pass 1) */
        /* pass 0: d drops out of the gradients, f'(x0 + c) = g'(x0) */
        cx x1 = c_rat(1, 10);       /* WA1: pass 1 at a small x: b x in the principal range (sin 4x) */
        cx sol = pass ? cas_solve(c_sub(cas_subst(fx, s, x1), cas_simplify(cas_subst(g, s, x1))), C)
                      : cas_solve(c_sub(cas_subst(cas_diff(f, s), s, c_add(x0, c_sym(C))), cas_subst(cas_diff(g, s), s, x0)), C);
        if(cas_error || !sol || c_type(sol) != C_LIST) { cas_error = e0; sol = 0; }
        for(int i = 0; sol && i < c_n(sol); i++) {
            cx c = c_arg(sol, i);
            if(!c_free_of(c, S_I) || c_is(c, 0)) continue;
            {   /* WA1: (10/7)sin^-1(sin(7/5)) is 2: a root that is a small fraction (of pi) made exact */
                double cv = cas_eval(c, NULL);
                for(int q = 1; q <= 12 && isfinite(cv) && c_type(c) != C_NUM; q++) {
                    if(fabs(cv * q - round(cv * q)) < 1e-9) c = c_rat((int64_t)round(cv * q), q);
                    else if(fabs(cv * q / M_PI - round(cv * q / M_PI)) < 1e-9) c = c_mul(c_rat((int64_t)round(cv * q / M_PI), q), c_sym(S_PI));
                }
            }
            cx moved = cas_subst(fx, C, c);
            cx rest = cas_simplify(cas_expand(c_sub(g, moved)));
            if(cas_error) { cas_error = e0; continue; }
            if(!letters_free(rest, s)) continue;
            if(pass == 0) {
                cas_work("g(x)=f(x+c)+d with c=", c);
                cas_work("d=", rest);
                cas_work("Translation by the vector", c_list((cx[]){ cas_simplify(c_neg(c)), rest }, 2));
                return 1;
            }
            if(!c_is(rest, 0)) continue;
            cas_work("g(x)=f(bx), b=", c);
            cas_work("Stretch parallel to the x-axis, scale factor", cas_simplify(c_div(ONE, c)));
            return 3;
        }
    }
    { int k = transf_fn(f, g, s); if(k) return k; }      /* trig shifts, R form */
    /* a f(x) + d */
    cx a = 0;
    {
        cx f1 = cas_simplify(cas_subst(f, s, c_rat(3, 10))), f2 = cas_simplify(cas_subst(f, s, c_rat(13, 10)));
        cx g1 = cas_simplify(cas_subst(g, s, c_rat(3, 10))), g2 = cas_simplify(cas_subst(g, s, c_rat(13, 10)));
        cx df = cas_simplify(c_sub(f2, f1));
        if(!cas_error && !c_is(df, 0)) a = cas_simplify(c_div(c_sub(g2, g1), df));
    }
    if(a && !cas_error) {
        cx dd = cas_simplify(cas_expand(c_sub(g, c_mul(a, f))));
        if(letters_free(dd, s)) {
            cas_work("g(x)=a f(x)+d, a=", a);
            cas_work("d=", dd);
            cas_work("Stretch parallel to the y-axis, scale factor", a);
            cas_work("then translation by the vector", c_list((cx[]){ ZERO, dd }, 2));
            return 7;
        }
    }
    cas_error = e0;
    cas_work("No single translation, stretch or reflection found", 0);
    return 0;
}

//--- Circles (PG49) ------------------------------------------------------------------------------

/* x^2 + y^2 + Dx + Ey + F = 0 (X, Y): {centre, radius} by completing the square */
cx cas_circle(cx eq)
{
    int X = 23, Y = 24;
    cx f = cas_expand(c_type(eq) == C_REL ? c_sub(c_arg(eq, 0), c_arg(eq, 1)) : eq);
    cx cx_[3], cy[3];
    if(cas_poly(f, X, cx_, 2) != 2 || cas_poly(cx_[0], Y, cy, 2) != 2) return 0;
    cx a = cx_[2];
    /* the same x\xe5\xc2 and y\xe5\xc2 coefficient, no xy term */
    if(c_cmp(a, cy[2]) || !c_free_of(a, Y) || !c_free_of(cx_[1], Y)) return 0;
    cx D = cas_simplify(c_div(cx_[1], a)), E = cas_simplify(c_div(cy[1], a)), F = cas_simplify(c_div(cy[0], a));
    cx h = cas_simplify(c_div(c_neg(D), c_int(2))), k = cas_simplify(c_div(c_neg(E), c_int(2)));
    cx r2 = cas_simplify(c_sub(c_add(c_mul(h, h), c_mul(k, k)), F));
    cas_work("Complete the square:", c_rel(R_EQ, c_add(c_powi(c_sub(c_sym(X), h), 2), c_powi(c_sub(c_sym(Y), k), 2)), r2));
    cas_work("Centre:", c_list((cx[]){ h, k }, 2));
    if(cas_eval(r2, NULL) <= 0) { cas_work("r\xe5\xc2 is not positive: not a circle", 0); return 0; }
    cx r = cas_simplify(c_sqrt(r2));
    cas_work("Radius:", r);
    return c_list((cx[]){ c_list((cx[]){ h, k }, 2), r }, 2);
}

/* the circle through three points */
cx cas_circle3(cx p, cx q, cx r)
{
    cx P[3], Q[3], R[3];
    int a, b, c;
    if(!vec3(p, P, &a) || !vec3(q, Q, &b) || !vec3(r, R, &c) || a != 2 || b != 2 || c != 2) return 0;
    int D = 3, E = 4, F = 5;
    cx eqs[3];
    cx const *pts[3] = { P, Q, R };
    for(int i = 0; i < 3; i++) {
        cx const *v = pts[i];
        eqs[i] = c_rel(R_EQ, c_add(c_add(c_mul(c_sym(D), v[0]), c_mul(c_sym(E), v[1])), c_sym(F)),
                       c_neg(c_add(c_mul(v[0], v[0]), c_mul(v[1], v[1]))));
    }
    cas_work("x\xe5\xc2+y\xe5\xc2+Dx+Ey+F=0 through each point:", c_list(eqs, 3));
    int st = 0;
    cx sol = cas_simult(eqs, 3, &st);
    if(cas_error || !sol || st) { cas_work("The points are on a line: no circle", 0); return 0; }
    cx dv = 0, ev = 0, fv = 0;
    for(int i = 0; i < c_n(sol); i++) {
        cx s = c_arg(sol, i);
        if(c_type(s) != C_REL || c_type(c_arg(s, 0)) != C_SYM) continue;
        if(c_kind(c_arg(s, 0)) == D) dv = c_arg(s, 1);
        if(c_kind(c_arg(s, 0)) == E) ev = c_arg(s, 1);
        if(c_kind(c_arg(s, 0)) == F) fv = c_arg(s, 1);
    }
    if(!dv || !ev || !fv) return 0;
    cx circ = c_add(c_add(c_add(c_add(c_powi(c_sym(23), 2), c_powi(c_sym(24), 2)), c_mul(dv, c_sym(23))), c_mul(ev, c_sym(24))), fv);
    cas_work("So", c_rel(R_EQ, circ, ZERO));
    return cas_circle(c_rel(R_EQ, circ, ZERO)) ? c_rel(R_EQ, circ, ZERO) : 0;
}

//--- r-th success on trial n (PG55) ----------------------------------------------------------------

static cx ncr(int64_t n, int64_t k)
{
    cx c = ONE;
    for(int64_t i = 1; i <= k; i++) c = c_mul(c, c_rat(n - k + i, i));
    return c;
}

/* P(the r-th success is on trial n) = C(n-1, r-1) p^r (1-p)^(n-r) */
cx cas_rth(cx r, cx n, cx p)
{
    int64_t R, N;
    if(!c_integer(r, &R) || !c_integer(n, &N) || R < 1 || N < R || N > 200) return 0;
    cas_work("The first n-1 trials hold r-1 successes, then a success:", 0);
    cx c = ncr(N - 1, R - 1);
    cas_work("C(n-1, r-1)=", c);
    cx v = c_mul(c, c_mul(c_powi(p, (int)R), c_powi(c_sub(ONE, p), (int)(N - R))));
    if(first_letter(p) < 0) v = cas_simplify(v);         /* with a letter: left factorised */
    cas_work("P=C(n-1,r-1) p^r (1-p)^(n-r)=", v);
    if(!c_has_float(v) && first_letter(v) < 0) cas_work("=", c_flt(cas_eval(v, NULL)));
    return v;
}

//--- Triangle from vectors (PG59), linearised models (PG61) ---------------------------------------

/* the triangle ABC from position vectors: area; sides and a verdict in the Working */
cx cas_vtri(cx a, cx b, cx c)
{
    cx A[3], B[3], C[3], ab[3], ac[3], bc[3], cr[3];
    int n1, n2, n3;
    if(!vec3(a, A, &n1) || !vec3(b, B, &n2) || !vec3(c, C, &n3)) return 0;
    for(int i = 0; i < 3; i++) {
        ab[i] = cas_simplify(c_sub(B[i], A[i]));
        ac[i] = cas_simplify(c_sub(C[i], A[i]));
        bc[i] = cas_simplify(c_sub(C[i], B[i]));
    }
    cx lab = vlen(ab), lac = vlen(ac), lbc = vlen(bc);
    cas_work("AB=", vlist(ab, n1)); cas_work("|AB|=", lab);
    cas_work("AC=", vlist(ac, n1)); cas_work("|AC|=", lac);
    cas_work("BC=", vlist(bc, n1)); cas_work("|BC|=", lbc);
    vcross(ab, ac, cr);
    cx area = cas_simplify(c_mul(c_rat(1, 2), vlen(cr)));
    cas_work("Area=(1/2)|AB\xa9" "AC|=", area);
    cx d1 = vdot(ab, ac);
    cx ba[3];
    for(int i = 0; i < 3; i++) ba[i] = c_neg(ab[i]);
    cx dB = vdot(ba, bc), dC = vdot(ac, bc);
    if(c_is(d1, 0)) cas_work("AB.AC=0: right angle at A", 0);
    else if(c_is(dB, 0)) cas_work("BA.BC=0: right angle at B", 0);
    else if(c_is(dC, 0)) cas_work("CA.CB=0: right angle at C", 0);
    if(!c_cmp(lab, lac) || !c_cmp(lab, lbc) || !c_cmp(lac, lbc))
        cas_work(!c_cmp(lab, lac) && !c_cmp(lab, lbc) ? "All sides equal: equilateral" : "Two sides equal: isosceles", 0);
    return area;
}

/* y = a x^n (kind 1) or y = a b^x (kind 2) through two points: the model, and its straight line */
cx cas_linmodel(int kind, cx p, cx q)
{
    cx P[3], Q[3];
    int n1, n2;
    if(!vec3(p, P, &n1) || !vec3(q, Q, &n2) || n1 != 2 || n2 != 2) return 0;
    double x1 = cas_eval(P[0], NULL), y1 = cas_eval(P[1], NULL), x2 = cas_eval(Q[0], NULL), y2 = cas_eval(Q[1], NULL);
    if(!(y1 > 0 && y2 > 0) || x1 == x2 || (kind == 1 && !(x1 > 0 && x2 > 0))) return 0;
    if(kind == 1) {
        cas_work_text("Power model:", "y = ax\x04n\x03, so log y = log a + n log x", NULL, 0);    /* HOMES4: no caret */
        cas_work("A straight line, gradient n", 0);
        double nn = (log(y2) - log(y1)) / (log(x2) - log(x1)), a = y1 / pow(x1, nn);
        cas_work("n=(log y2-log y1)/(log x2-log x1)=", c_flt(nn));
        cas_work("a=", c_flt(a));
        return c_rel(R_EQ, c_sym(24), c_mul(c_flt(a), c_pow(c_sym(23), c_flt(nn))));
    }
    cas_work_text("Exponential model:", "y = ab\x04x\x03, so log y = log a + x log b", NULL, 0);
    cas_work("A straight line, gradient log b", 0);
    double b = exp((log(y2) - log(y1)) / (x2 - x1)), a = y1 / pow(b, x1);
    cas_work("log b=(log y2-log y1)/(x2-x1), b=", c_flt(b));
    cas_work("a=", c_flt(a));
    return c_rel(R_EQ, c_sym(24), c_mul(c_flt(a), c_pow(c_flt(b), c_sym(23))));
}

//--- Least n (PG50) -------------------------------------------------------------------------------

/* the least n with P(at least one success in n trials) > t, success chance p */
cx cas_leastn(cx p, cx t)
{
    double pv = cas_eval(p, NULL), tv = cas_eval(t, NULL);
    if(!(pv > 0 && pv < 1 && tv > 0 && tv < 1)) return 0;
    cas_work("P(at least one)=1-(1-p)^n > t", 0);
    cas_work("(1-p)^n < 1-t, take logs (log(1-p)<0 flips the sign):", 0);
    double b = log(1 - tv) / log(1 - pv);
    cas_work("n > log(1-t)/log(1-p)=", c_flt(b));
    double n = floor(b) + 1;
    cas_work("Check n-1:", c_flt(1 - pow(1 - pv, n - 1)));
    cas_work("Check n:", c_flt(1 - pow(1 - pv, n)));
    return c_int((int64_t)n);
}

//--- C+iS series sums (PG18) ---------------------------------------------------------------------

static cx cis_e(cx x) { return c_pow(c_sym(S_E), c_mul(c_sym(S_I), x)); }
static int64_t gcd64(int64_t a, int64_t b) { while(b) { int64_t t = a % b; a = b; b = t; } return a < 0 ? -a : a; }

/* e^(ix) - 1 = 2i e^(ix/2) sin(x/2), or 1 + e^(ix) = 2 cos(x/2) e^(ix/2) */
static cx cis_id(bool minus)
{
    cx x = c_sym(S_X), h = c_div(x, c_int(2)), r = c_mul(c_int(2), cis_e(h));
    return minus ? c_rel(R_EQ, c_sub(cis_e(x), ONE), c_mul(c_mul(r, c_sym(S_I)), c_fn(F_SIN, h)))
                 : c_rel(R_EQ, c_add(ONE, cis_e(x)), c_mul(r, c_fn(F_COS, h)));
}

/* the n expressions times one whole number: fractions cleared, the common factor out */
static void tidy(cx *v, int n)
{
    int64_t L = 1, g = 0, p, q;
    for(int pass = 0; pass < 2; pass++)
        for(int j = 0; j < n; j++) {
            if(!pass) v[j] = cas_expand(v[j]);
            int m = c_type(v[j]) == C_ADD ? c_n(v[j]) : 1;
            for(int i = 0; i < m; i++) {
                cx t = m > 1 ? c_arg(v[j], i) : v[j];
                if(c_type(t) == C_MUL) t = c_arg(t, 0);
                if(!c_rational(t, &p, &q)) p = q = 1;
                if(!pass) L = L / gcd64(L, q) * q;
                else g = gcd64(g, p * (L / q));
            }
        }
    if(g) for(int j = 0; j < n; j++) v[j] = cas_expand(c_mul(v[j], c_rat(L, g)));
}

static cx tidy_frac(cx nu, cx de)
{
    cx v[2] = { nu, de };
    tidy(v, 2);
    return c_div(v[0], v[1]);
}

/* the sum of w(k) cos(al k + be) or w(k) sin(al k + be), w geometric, for
   k = lo..hi (hi = infinity allowed), as the real or imaginary part of a
   geometric series in e^(i theta). binom: the terms carry C(n, k), k = 0..n */
cx cas_cis(cx term, int k, cx lo, cx hi, int binom)
{
    cx w = ONE, tr = 0, e[2];
    int n = c_type(term) == C_MUL ? c_n(term) : 1;
    for(int i = 0; i < n; i++) {
        cx t = n > 1 ? c_arg(term, i) : term;
        if(!tr && c_type(t) == C_FN && (c_kind(t) == F_SIN || c_kind(t) == F_COS) && !c_free_of(t, k)) tr = t;
        else w = c_mul(w, t);
    }
    if(!tr || cas_poly(c_arg(tr, 0), k, e, 1) != 1) return 0;
    int f = c_kind(tr);
    char const *take = f == F_SIN ? "Take the imag. part:" : "Take the real part:";
    cx al = e[1], R = cas_simplify(c_div(cas_subst(w, k, c_add(c_sym(k), ONE)), w));
    if(cas_error || !c_free_of(R, k) || !c_free_of(R, S_I)) return 0;
    cx a0 = cas_simplify(cas_subst(w, k, lo)), ph = cas_simplify(c_add(c_mul(al, lo), e[0]));
    cx r = c_mul(R, cis_e(al)), a = c_mul(a0, cis_e(ph)), h = c_div(al, c_int(2));
    if(binom) {
        if(!c_is(lo, 0) || !c_is(R, 1)) return 0;
        cx m = c_pow(c_mul(c_int(2), c_fn(F_COS, h)), hi), mid = c_add(ph, c_mul(hi, h));
        cas_work("Binomial: C+iS=", c_mul(a, c_pow(c_add(ONE, cis_e(al)), hi)));
        cas_work("Use", cis_id(false));
        cas_work("So C+iS=", c_mul(c_mul(a0, m), cis_e(mid)));
        cx res = c_mul(c_mul(a0, m), c_fn(f, mid));
        cas_work(take, res);
        return res;
    }
    cx T[3];
    for(int j = 0; j < 3; j++) T[j] = cas_subst(c_mul(w, cis_e(c_arg(tr, 0))), k, c_add(lo, c_int(j)));
    cas_work("C+iS, first terms:", c_list(T, 3));
    cas_work("Geometric: a=", a);
    cas_work("r=", r);
    bool inf = c_type(hi) == C_SYM && c_kind(hi) == S_INF;
    cx N = inf ? ZERO : cas_simplify(c_add(c_sub(hi, lo), ONE)), one_r = c_sub(ONE, r);
    if(!inf && c_is(R, 1)) {
        int64_t m;
        cx turn = c_mul(c_int(2), c_sym(S_PI));
        if(c_integer(cas_simplify(c_div(c_mul(N, al), turn)), &m) && !c_integer(cas_simplify(c_div(al, turn)), &m)) {
            cas_work("r^n=1, so the sum=", ZERO);
            return ZERO;
        }
        cx mid = cas_simplify(c_add(ph, c_mul(c_sub(N, ONE), h))), q = c_div(c_fn(F_SIN, c_mul(N, h)), c_fn(F_SIN, h));
        cas_work("Sum a(r^n-1)/(r-1)=", c_div(c_mul(a, c_sub(cis_e(c_mul(N, al)), ONE)), c_sub(cis_e(al), ONE)));
        cas_work("Use", cis_id(true));
        cas_work("So C+iS=", c_mul(c_mul(a0, cis_e(mid)), q));
        cx res = c_mul(c_mul(a0, c_fn(f, mid)), q);
        cas_work(take, res);
        return res;
    }
    int64_t p = 0, q = 1;
    if(!c_rational(R, &p, &q)) q = 1;
    cx sc = c_int(q), qn = ONE;
    if(inf) {
        double rv = cas_eval(R, NULL);
        if(isnan(rv)) cas_work("Needs |r|<1, |r|=", c_fn(F_ABS, R));
        else if(fabs(rv) < 1) cas_work("|r|<1 as |r|=", c_fn(F_ABS, R));
        else { cas_work("|r|<1 fails: no sum", 0); return 0; }
        cas_work("S\x7f\x53" "=a/(1-r)=", tidy_frac(a, one_r));
    }
    else {
        cas_work("Sum a(1-r^n)/(1-r)=", c_div(c_mul(a, c_sub(ONE, c_mul(c_pow(R, N), cis_e(c_mul(N, al))))), one_r));
        if(p == 1 && q > 1) qn = c_pow(sc, N);
    }
    cas_work("Top, bottom times", c_sub(sc, c_mul(c_mul(sc, R), cis_e(c_neg(al)))));
    if(qn != ONE) cas_work("and by", qn);
    /* a (1 - r^n)(1 - r*): two terms, and two more with r^n (v[1], v[3]) */
    cx hi1 = cas_simplify(c_add(hi, ONE));
    cx co[4] = { ONE, c_neg(R), c_neg(qn == ONE ? c_pow(R, N) : ONE), qn == ONE ? c_pow(R, c_add(N, ONE)) : R };
    cx an[4] = { ph, cas_simplify(c_sub(ph, al)), c_add(e[0], c_mul(al, hi1)), c_add(e[0], c_mul(al, hi)) };
    cx v[5] = { ZERO, ZERO, ZERO, ZERO, c_add(c_sub(ONE, c_mul(c_mul(c_int(2), R), c_fn(F_COS, al))), c_powi(R, 2)) };
    for(int j = 0; j < (inf ? 2 : 4); j++) {
        v[j / 2 * 2] = c_add(v[j / 2 * 2], c_mul(c_mul(a0, co[j]), cis_e(an[j])));
        v[j / 2 * 2 + 1] = c_add(v[j / 2 * 2 + 1], c_mul(c_mul(a0, co[j]), c_fn(f, an[j])));
    }
    tidy(v, 5);
    cx de = c_mul(qn, v[4]);
    cas_work("Bottom:", de);
    cas_work("Top:", c_add(c_mul(qn, v[0]), v[2]));
    v[0] = v[4];
    tidy(v, 4);
    cx res = c_div(c_add(c_mul(qn, v[1]), v[3]), c_mul(qn, v[0]));
    cas_work(take, res);
    return res;
}

//--- Roots with a stated relationship (PG39) -----------------------------------------------------

static struct { cx pat, cond, sols[6], eq0[4]; int n, nsol; } rp;

static cx numer(cx e)
{
    cx nu, de;
    frac_split(cas_together(e), &nu, &de);
    return cas_expand(nu);
}

/* a root with a surd or complex bottom made tidy */
static cx rp_tidy(cx r)
{
    cx nu, de, x, y;
    r = cas_simplify(r);
    if(c_type(r) == C_ADD && !c_free_of(r, S_I)) {
        cx s = ZERO;
        for(int i = 0; i < c_n(r); i++) s = c_add(s, rp_tidy(c_arg(r, i)));
        return cas_simplify(s);
    }
    if(!c_free_of(r, S_I)) {
        frac_split(r, &nu, &de);
        de = cas_expand(de);
        if(!c_free_of(de, S_I)) {
            re_im(de, &x, &y);
            r = cas_simplify(c_div(cas_expand(c_mul(nu, c_sub(x, c_mul(c_sym(S_I), y)))), c_add(c_mul(x, x), c_mul(y, y))));
        }
    }
    int nw = cas_work_n();
    cx t = cas_rationalise(r);
    cas_work_trim(nw);
    return t ? t : r;
}

static bool is_zero(cx e)
{
    if(c_is(cas_simplify(cas_expand(e)), 0)) return true;
    return fabs(cas_eval(e, NULL)) < 1e-9;
}

/* rel with sym = v: false only when it clearly fails (true when it does not decide) */
static bool rel_ok(cx rel, int sym, cx v)
{
    if(!rel || c_type(rel) != C_REL || c_free_of(rel, sym)) return true;
    double d = cas_eval(cas_subst(c_sub(c_arg(rel, 0), c_arg(rel, 1)), sym, v), NULL);
    switch(c_kind(rel)) {
    case R_LT: return !(d >= 0);
    case R_GT: return !(d <= 0);
    case R_LE: return !(d > 0);
    case R_GE: return !(d < 0);
    case R_NE: return d != 0;
    }
    return true;
}

/* the equations left (eq, 0 = used) and the letters found so far (val):
   one-letter equations first, then a linear one to substitute with, the
   unknown coefficients last. Returns the number of root sets reached */
static int rp_go(cx const *eq0, cx const *val0, int lu, cx lv)
{
    cx eq[4], val[26], c[2];
    for(int i = 0; i < 4; i++) eq[i] = eq0[i];
    for(int q = 0; q < 26; q++) val[q] = val0[q];
    for(;;) {
        int pick = -1, pu = -1, kind = 9;
        for(int i = 0; i < rp.n; i++) {
            if(!eq[i]) continue;
            int cnt = 0, np = 0, u = -1, k = 9;
            for(int q = 0; q < 26; q++) if(!c_free_of(eq[i], q)) { cnt++; u = q; if(!c_free_of(rp.pat, q)) np++; }
            if(!cnt) {
                if(!is_zero(eq[i])) { if(lu >= 0) cas_work("Rejected, sums fail:", c_rel(R_EQ, c_sym(lu), lv)); return 0; }
                eq[i] = 0;
                continue;
            }
            if(cnt == 1) k = np ? 0 : 2;
            else if(cnt == 2 && np == 2) {
                for(int q = 25; q >= 0; q--)
                    if(!c_free_of(eq[i], q) && cas_poly(eq[i], q, c, 1) == 1 && c_type(c[1]) == C_NUM) { k = 1; u = q; break; }
            }
            if(k == 9 && cnt == 2 && np == 2) {       /* two letters, not linear: solve for the one of lower degree */
                cx c3[3];
                int d0 = 9;
                for(int q = 0; q < 26; q++) {
                    int d = c_free_of(eq[i], q) ? -1 : cas_poly(eq[i], q, c3, 2);
                    if(d > 0 && d < d0) { d0 = d; u = q; k = 3; }
                }
            }
            if(k < kind) { kind = k; pick = i; pu = u; }
        }
        if(pick < 0) break;
        cx sol;
        int e0 = cas_error;
        if(kind == 1) {
            cas_poly(eq[pick], pu, c, 1);
            sol = c_list((cx[]){ cas_simplify(c_neg(c_div(c[0], c[1]))) }, 1);
        }
        else sol = cas_solve(eq[pick], pu);
        if(cas_error || !sol || c_type(sol) != C_LIST || !c_n(sol)) { cas_error = e0; return 0; }
        int ns = c_n(sol), hits = 0;
        if(ns > 1) cas_work("Solve:", c_rel(R_EQ, eq[pick], ZERO));
        for(int j = 0; j < ns; j++) {
            cx rt = kind == 1 ? c_arg(sol, j) : rp_tidy(c_arg(sol, j)), rel = c_rel(R_EQ, c_sym(pu), rt), eq2[4], val2[26];
            if(!rel_ok(rp.cond, pu, rt)) { cas_work("Fails the condition:", rel); continue; }
            for(int i = 0; i < 4; i++) eq2[i] = i == pick || !eq[i] ? 0 : numer(cas_subst(eq[i], pu, rt));
            for(int q = 0; q < 26; q++) val2[q] = val[q] ? cas_simplify(cas_subst(val[q], pu, rt)) : 0;
            val2[pu] = rt;
            if(cas_error) { cas_error = e0; continue; }
            if(ns == 1) {
                if(c_cmp(eq[pick], rp.eq0[pick]) || c_cmp(eq[pick], c_sub(c_sym(pu), rt))) cas_work("So", rel);     /* (not B = 2 twice) */
                for(int i = 0; i < 4; i++) eq[i] = eq2[i];
                for(int q = 0; q < 26; q++) val[q] = val2[q];
                if(kind != 1) { lu = pu; lv = rt; }
                break;
            }
            int nw = cas_work_n(), had = rp.nsol;
            cas_work("Case", rel);
            int hh = rp_go(eq2, val2, pu, rt);
            if(hh && rp.nsol == had) { cas_work_trim(nw); cas_work("The same roots from", rel); }
            hits += hh;
        }
        if(ns > 1) return hits;
    }
    for(int i = 0; i < rp.n; i++) if(eq[i]) return 0;
    cx roots[4];
    int e0 = cas_error;
    for(int i = 0; i < rp.n; i++) {
        cx r = c_arg(rp.pat, i);
        for(int q = 0; q < 26; q++) if(val[q]) r = cas_subst(r, q, val[q]);
        roots[i] = rp_tidy(r);
    }
    if(cas_error) { cas_error = e0; return 0; }
    for(int s = 0; s < rp.nsol; s++) {
        /* the same set in another order? */
        cx old = c_arg(rp.sols[s], 0);
        int used = 0, m = 0;
        for(int i = 0; i < rp.n; i++)
            for(int j = 0; j < rp.n; j++)
                if(!(used >> j & 1) && is_zero(c_sub(roots[i], c_arg(old, j)))) { used |= 1 << j; m++; break; }
        if(m == rp.n) return 1;
    }
    if(rp.nsol < 6) {
        cx o[8];
        int no = 0;
        o[no++] = c_list(roots, rp.n);
        for(int q = 0; q < 26 && no < 8; q++) if(val[q] && c_free_of(rp.pat, q)) o[no++] = c_rel(R_EQ, c_sym(q), val[q]);
        rp.sols[rp.nsol++] = c_list(o, no);
        cas_work("Roots:", o[0]);
    }
    return 1;
}

/* HOMES2: the equation in w whose roots are p's roots (in s) changed: kind 1 k.a, 2 a+k,
   3 1/a, 4 a^2. By substitution, as taught (w=2x so x=w/2 ...); integer coefficients
   when they are rational, the first one positive */
cx cas_rootmap(cx p, int s, int kind, cx k)
{
    cx c[9], d[17];
    if(c_type(p) == C_REL) p = c_sub(c_arg(p, 0), c_arg(p, 1));
    int n = cas_poly(cas_expand(p), s, c, 8);
    int W = 'W' - 'A';
    if(n < 1 || kind < 1 || kind > 4 || !c_free_of(p, W) || (kind == 1 && c_is(k, 0))) return 0;
    cx w = c_sym(W), x = c_sym(s), q;
    if(kind <= 2) {
        cx sub = kind == 1 ? c_div(w, k) : c_sub(w, k);
        cas_work("Let", c_rel(R_EQ, w, kind == 1 ? c_mul(k, x) : c_add(x, k)));
        cas_work("so", c_rel(R_EQ, x, cas_simplify(sub)));
        q = cas_expand(cas_subst(p, s, sub));
        cas_work("Put it in f(x)=0:", c_rel(R_EQ, q, ZERO));
    }
    else if(kind == 3) {
        cx t[9];
        for(int i = 0; i <= n; i++) t[i] = c_mul(c[i], c_powi(w, n - i));
        cas_work("Let", c_rel(R_EQ, w, c_div(ONE, x)));
        cas_work("so", c_rel(R_EQ, x, c_div(ONE, w)));
        cas_work("Put it in f(x)=0, times", c_powi(w, n));
        q = cas_expand(c_sum(t, n + 1));
    }
    else {
        cx E = ZERO, O = ZERO;
        for(int i = 0; i <= n; i++) {
            if(i % 2) O = c_add(O, c_mul(c[i], c_powi(w, (i - 1) / 2)));
            else E = c_add(E, c_mul(c[i], c_powi(w, i / 2)));
        }
        E = cas_simplify(E);
        O = cas_simplify(O);
        cas_work("Let", c_rel(R_EQ, w, c_powi(x, 2)));
        cas_work("so", c_rel(R_EQ, x, c_sqrt(w)));
        cas_work("Even powers on one side:", c_rel(R_EQ, E, c_neg(c_mul(O, c_sqrt(w)))));
        cas_work("Square both sides:", c_rel(R_EQ, c_powi(E, 2), c_mul(w, c_powi(O, 2))));
        q = cas_expand(c_sub(c_powi(E, 2), c_mul(w, c_powi(O, 2))));
    }
    if(cas_error) return 0;
    int m = cas_poly(q, W, d, 16);
    if(m < 1) return 0;
    /* times the denominators' lcm, the first coefficient positive */
    int64_t L = 1;
    for(int i = 0; i <= m; i++) {
        int64_t P, Q;
        if(!c_rational(d[i], &P, &Q)) { L = 1; break; }
        int64_t g = L, b = Q;
        while(b) { int64_t t = g % b; g = b; b = t; }
        if(L / g > 1000000000 / Q) { L = 1; break; }
        L = L / g * Q;
    }
    double lead = cas_eval(d[m], NULL);
    if(lead < 0) L = -L;
    if(L != 1) {
        q = cas_expand(c_mul(c_int(L), q));
        if(L > 1) cas_work("Multiply by", c_int(L));
    }
    cx r = c_rel(R_EQ, q, ZERO);
    cas_work("So the new equation is", r);
    return r;
}

/* a cubic or quartic p (in s) whose roots follow the pattern pat ({A, 1/A, B}):
   the sum, pairs, triples and product equations, solved for the roots and
   for the letters among the coefficients. cond: a condition such as A>0, or 0 */
cx cas_rootpat(cx p, int s, cx pat, cx cond)
{
    static char const *const name[4] = { "Sum of roots:", "Sum of pairs:", "Sum of triples:", "Product of roots:" };
    cx c[5], eq[4], val[26] = { 0 };
    if(c_type(p) == C_REL) p = c_sub(c_arg(p, 0), c_arg(p, 1));
    if(c_type(pat) != C_LIST || !c_free_of(pat, s)) return 0;
    int n = c_n(pat);
    if(n < 3 || n > 4 || cas_poly(cas_expand(p), s, c, 4) != n) return 0;
    for(int q = 0; q < 26; q++) if(!c_free_of(pat, q) && !c_free_of(p, q)) return 0;
    rp.pat = pat; rp.cond = cond; rp.n = n; rp.nsol = 0;
    for(int j = 1; j <= n; j++) {
        cx sum = ZERO;
        for(int m = 1; m < 1 << n; m++) {
            cx t = ONE;
            int bits = 0;
            for(int i = 0; i < n; i++) if(m >> i & 1) { bits++; t = c_mul(t, c_arg(pat, i)); }
            if(bits == j) sum = c_add(sum, t);
        }
        cx rhs = cas_simplify(c_div(j % 2 ? c_neg(c[n - j]) : c[n - j], c[n]));
        rp.eq0[j - 1] = eq[j - 1] = numer(c_sub(cas_simplify(sum), rhs));
        if(!c_is(eq[j - 1], 0)) cas_work(name[j == n ? 3 : j - 1], c_rel(R_EQ, sum, rhs));       /* (not 0 = 0) */
    }
    if(cas_error) return 0;
    rp_go(eq, val, -1, 0);
    if(!rp.nsol) return 0;
    return rp.nsol == 1 ? rp.sols[0] : c_list(rp.sols, rp.nsol);
}

//--- Series from known results, validity, a value to estimate (PG28) -----------------------------

static struct { int s; cx v[2]; double b; } sx;     /* the letter; the tightest range so far and its bound */

/* r up to x^n */
static cx sx_trunc(cx r, int n)
{
    cx c[26], o = ZERO;
    int d = cas_poly(cas_expand(r), sx.s, c, 25);
    if(d < 0) return 0;
    for(int k = 0; k <= d && k <= n; k++) o = c_add(o, c_mul(c[k], c_powi(c_sym(sx.s), k)));
    return o;
}

/* |u| < 1 (le: -1 < u <= 1) for u = c x^m, as a range of x; kept when it is the tightest */
static void sx_valid(cx u, bool le)
{
    cx c[13];
    int d = cas_poly(u, sx.s, c, 12), m = 0;
    for(int k = 0; k <= d; k++) if(!c_is(c[k], 0)) { if(m) return; m = k; }
    if(m < 1) return;
    cx x = c_sym(sx.s), B = c_pow(c_fn(F_ABS, c_div(ONE, c[m])), c_rat(1, m)), v[2] = { c_rel(R_LT, c_fn(F_ABS, x), B), 0 };
    double cv = cas_eval(c[m], NULL), b = cas_eval(B, NULL);
    if(le && m == 1 && !isnan(cv)) {
        cx e = c_div(ONE, c[1]);
        v[0] = c_rel(cv > 0 ? R_GT : R_LT, x, c_neg(e));
        v[1] = c_rel(cv > 0 ? R_LE : R_GE, x, e);
    }
    cas_work(le ? "Valid for -1<u\x10" "1:" : "Valid for |u|<1:", v[0]);
    if(v[1]) cas_work("and", v[1]);
    if(!sx.v[0] || b < sx.b) { sx.v[0] = v[0]; sx.v[1] = v[1]; sx.b = b; }
}

/* the standard series in u (f: a function, -1 e^u, -2 (1+u)^p) with u put in, up to x^n */
static cx sx_std(int f, cx p, cx u, int n)
{
    static char const *const lab[] = { "Binomial (1+u)^n=", "Series of e^u=", "Series of sin u=", "Series of cos u=", "Series of tan\xe5\xc1 u=",
                                       "Series of sinh u=", "Series of cosh u=", "Series of ln(1+u)=" };
    static signed char const li[F_COUNT] = { [F_SIN] = 2, [F_COS] = 3, [F_ATAN] = 4, [F_SINH] = 5, [F_COSH] = 6, [F_LN] = 7 };
    cx c[13], U = c_sym(20), known = ZERO, r = ZERO, uk = ONE, coef = ONE;
    int d = cas_poly(u, sx.s, c, 12), m = 1;
    if(d < 1 || !c_is(c[0], 0)) return 0;
    while(c_is(c[m], 0)) m++;
    int64_t fact = 1;
    for(int k = 0; k * m <= n && uk; k++) {
        if(k) { fact *= k; coef = c_mul(coef, c_div(c_sub(p, c_int(k - 1)), c_int(k))); }
        int sign = k / 2 % 2 ? -1 : 1;
        switch(f) {
        case -2: break;
        case F_SIN: case F_SINH: coef = k % 2 ? c_rat(f == F_SIN ? sign : 1, fact) : ZERO; break;
        case F_COS: case F_COSH: coef = k % 2 ? ZERO : c_rat(f == F_COS ? sign : 1, fact); break;
        case F_LN: coef = k ? c_rat(k % 2 ? 1 : -1, k) : ZERO; break;
        case F_ATAN: coef = k % 2 ? c_rat(sign, k) : ZERO; break;
        default: coef = c_rat(1, fact);
        }
        known = c_add(known, c_mul(coef, c_powi(U, k)));
        r = c_add(r, c_mul(coef, uk));
        uk = sx_trunc(c_mul(uk, u), n);
    }
    r = sx_trunc(r, n);
    if(f < 0) cas_work_text("", f == -2 ? "Binomial (1+u)\x04" "n\x03=\x06" "0" : "Series of e\x04" "u\x03=\x06" "0", &known, 1);   /* NOV0FIX3: the power raised, not ^ */
    else cas_work(lab[li[f]], known);
    cas_work("with u=", u);
    if(r) cas_work("Gives:", r);
    return r;
}

static cx sx_go(cx f, int n)
{
    cx c[26], g, g0, u, r;
    int s = sx.s, t = c_type(f);
    if(cas_poly(f, s, c, 25) >= 0) return sx_trunc(f, n);
    if(t == C_ADD || t == C_MUL) {
        r = t == C_ADD ? ZERO : ONE;
        for(int i = 0; i < c_n(f) && r; i++) {
            if(!(g = sx_go(c_arg(f, i), n))) return 0;
            r = t == C_ADD ? c_add(r, g) : sx_trunc(c_mul(r, g), n);
        }
        return r;
    }
    cx a0 = c_arg(f, 0), p = t == C_POW ? c_arg(f, 1) : 0;
    bool whole = cas_poly(a0, s, c, 25) >= 0;      /* a range of x only for a polynomial inside */
    if(p && c_free_of(p, s)) {                       /* g^p */
        if(c_is(p, 2) && c_type(a0) == C_FN && c_kind(a0) <= F_COS) {
            cx id = c_div(c_add(ONE, c_mul(c_int(c_kind(a0) == F_SIN ? -1 : 1), c_fn(F_COS, c_mul(c_int(2), c_arg(a0, 0))))), c_int(2));
            cas_work("Double angle:", c_rel(R_EQ, f, id));
            return sx_go(id, n);
        }
        int64_t pn;
        if(!(g = sx_go(a0, n))) return 0;
        if(c_integer(p, &pn) && pn > 0) return sx_trunc(c_pow(g, p), n);
        g0 = cas_subst(g, s, ZERO);
        if(c_is(g0, 0)) return 0;
        u = sx_trunc(c_sub(c_div(g, g0), ONE), n);
        if(!c_is(g0, 1)) cas_work("Take out the factor:", c_mul(c_pow(g0, p), c_pow(c_add(ONE, u), p)));
        r = sx_std(-2, p, u, n);
        if(whole) sx_valid(u, false);
        return r ? sx_trunc(c_mul(c_pow(g0, p), r), n) : 0;
    }
    if(p && c_free_of(a0, s)) {                      /* a^g = e^(g ln a) */
        if(!(g = sx_go(c_type(a0) == C_SYM && c_kind(a0) == S_E ? p : c_mul(p, c_fn(F_LN, a0)), n))) return 0;
        g0 = cas_subst(g, s, ZERO);
        r = sx_std(-1, ONE, c_sub(g, g0), n);
        return r ? sx_trunc(c_mul(c_pow(c_sym(S_E), g0), r), n) : 0;
    }
    if(t == C_FN) {
        int fk = c_kind(f);
        if(!(g = sx_go(a0, n))) return 0;
        g0 = cas_subst(g, s, ZERO);
        if(fk == F_LN && !c_is(g0, 0)) {             /* ln(g0 (1+u)) */
            u = sx_trunc(c_sub(c_div(g, g0), ONE), n);
            r = sx_std(F_LN, ONE, u, n);
            if(whole) sx_valid(u, true);
            return r ? c_add(c_fn(F_LN, g0), r) : 0;
        }
        if(c_is(g0, 0) && (fk <= F_COS || fk == F_ATAN || fk == F_SINH || fk == F_COSH)) return sx_std(fk, ONE, g, n);
    }
    int nw = cas_work_n();
    r = cas_series(f, s, n);
    cas_work_trim(nw);
    if(r) cas_work("By differentiating:", c_rel(R_EQ, f, r));
    return r;
}

/* the series of f up to x^n from the standard results (a substitution, the
   binomial series, partial fractions first), with where it is valid.
   at (or 0): a value of x to test and put in, or a surd to estimate */
cx cas_seriesx(cx f, int s, int n, cx at)
{
    cx nu, de, c[26], o[5], x = c_sym(s);
    int no = 1, e0 = cas_error, nw = cas_work_n();
    if(n < 1 || n > 8) return 0;
    sx.s = s; sx.v[0] = sx.v[1] = 0; sx.b = 0;
    frac_split(cas_together(f), &nu, &de);
    if(cas_poly(nu, s, c, 25) >= 0 && cas_poly(cas_expand(de), s, c, 25) >= 2) {
        cx pf = cas_partfrac(f, s);
        cas_error = e0;
        cas_work_trim(nw);
        if(pf && c_type(pf) == C_ADD) { cas_work("Partial fractions:", pf); f = pf; }
    }
    o[0] = sx_go(f, n);
    if(!o[0] || cas_error) return 0;
    for(int i = 0; i < 2; i++) if(sx.v[i]) { o[no++] = sx.v[i]; cas_work(i ? "and" : "So valid for", sx.v[i]); }
    if(at && (has_surd(at) || c_type(at) == C_POW)) {
        /* a surd q^(1/r): x with a + bx = q/k^r, or k^r/q, the smallest |bx/a| */
        cx b = f, best = 0, bval = 0, co[2];
        int64_t pp, r = 0;
        if(c_type(b) == C_MUL) for(int i = 0; i < c_n(f); i++) if(!c_free_of(c_arg(f, i), s)) b = c_arg(f, i);
        if(c_type(b) != C_POW || !c_rational(c_arg(b, 1), &pp, &r) || r < 2 || cas_poly(c_arg(b, 0), s, co, 1) != 1) return 0;
        cx q = cas_simplify(c_pow(at, c_int(r)));
        double bu = 1;
        for(int k = 1; k <= 10 && (k <= 5 || !best); k++) {
            cx kr = c_pow(c_int(k > 5 ? k - 5 : k), c_int(r)), val = k > 5 ? c_div(kr, q) : c_div(q, kr), xv = c_div(c_sub(val, co[0]), co[1]);
            double uv = fabs(cas_eval(c_div(c_mul(co[1], xv), co[0]), NULL));
            if(uv > 0 && uv < bu) { bu = uv; best = xv; bval = val; }
        }
        if(!(at = best)) return 0;
        cas_work("Choose x so that", c_rel(R_EQ, c_arg(b, 0), bval));
        de = cas_simplify(c_div(cas_subst(f, s, at), cas_simplify(c_pow(q, c_rat(1, r)))));
        if(has_surd(de)) return 0;
        o[no++] = c_rel(R_EQ, x, at);
    }
    else de = 0;
    if(at) {
        cas_work("At", c_rel(R_EQ, x, at));
        if(!rel_ok(sx.v[0], s, at) || !rel_ok(sx.v[1], s, at)) cas_work("NOT valid: outside", sx.v[0]);
        else {
            if(sx.v[0]) cas_work("Valid: it is inside", sx.v[0]);
            cx v = cas_simplify(cas_subst(o[0], s, at));
            cas_work("The series gives", v);
            /* the next three terms at this x: all of one sign says which side it is on */
            int nw2 = cas_work_n(), pos = 0, neg = 0;
            for(int m = n + 3; m <= 12 && !pos && !neg; m += 12 - n - 3 ? 12 - n - 3 : 1) {      /* (then up to x^12) */
                cx more = sx_go(f, m);
                cas_work_trim(nw2);
                int d = more ? cas_poly(more, s, c, 25) : -1;
                double av = cas_eval(at, NULL), sg = de ? cas_eval(de, NULL) : 1;
                for(int k = n + 1; k <= d; k++) {
                    double t = cas_eval(c[k], NULL) * pow(av, k) * sg;
                    if(t > 0) pos++; else if(t < 0) neg++; else if(t != 0) pos = neg = 9;
                }
            }
            cas_error = e0;
            if(pos && !neg) cas_work("Next terms are positive: an under-estimate", 0);
            if(neg && !pos) cas_work("Next terms are negative: an over-estimate", 0);
            if(de) { cas_work("= the surd times", de); v = cas_simplify(c_div(v, de)); cas_work("Estimate:", v); }
            o[no++] = v;
        }
    }
    return no > 1 ? c_list(o, no) : o[0];
}

/* r from pw = w, pw linear in r (0 if it is not) */
static cx solve_r(cx pw, cx w)
{
    cx c[2];
    if(cas_poly(c_sub(pw, w), S_R, c, 1) != 1) return 0;
    return cas_simplify(c_neg(c_div(c[0], c[1])));
}

/* the term in x^w of (a x^m + b x^k)^n: the general term, r from the power of x */
cx cas_binterm(cx f, int s, cx w)
{
    int64_t n, ri, d;
    cx x = c_sym(s), R = c_sym(S_R), e[2], t[2];
    if(c_type(f) != C_POW || !c_integer(c_arg(f, 1), &n) || n < 1 || n > 60 || c_type(c_arg(f, 0)) != C_ADD || c_n(c_arg(f, 0)) != 2) return 0;
    for(int i = 0; i < 2; i++) {
        t[i] = c_arg(c_arg(f, 0), i);
        e[i] = cas_simplify(c_div(c_mul(x, cas_diff(t[i], s)), t[i]));
        if(!c_rational(e[i], &ri, &d)) return 0;
    }
    if(!c_free_of(t[0], s) && c_free_of(t[1], s)) { cx h = t[0]; t[0] = t[1]; t[1] = h; h = e[0]; e[0] = e[1]; e[1] = h; }
    cx N = c_int(n), pw = cas_simplify(c_add(c_mul(e[0], c_sub(N, R)), c_mul(e[1], R)));
    cas_work("Term r: nCr times", c_raw(C_MUL, (cx[]){ c_raw(C_POW, (cx[]){ t[0], c_sub(N, R) }, 2), c_raw(C_POW, (cx[]){ t[1], R }, 2) }, 2));
    cas_work("Power of x:", c_rel(R_EQ, pw, w));
    cx rv = solve_r(pw, w);
    if(!rv || !c_integer(rv, &ri) || ri < 0 || ri > n) { cas_work("No term: r not whole", 0); return 0; }
    cas_work("So r=", rv);
    cas_work("Term:", c_raw(C_MUL, (cx[]){ ncr(n, ri), c_raw(C_POW, (cx[]){ t[0], c_int(n - ri) }, 2), c_raw(C_POW, (cx[]){ t[1], rv }, 2) }, 3));
    return cas_simplify(c_mul(ncr(n, ri), c_mul(c_powi(t[0], (int)(n - ri)), c_powi(t[1], (int)ri))));
}

/* NOV1FIX2: the capital letters of a partial-fraction identity, 1/(16-9x^2) = A/(4-3x) + B/(4+3x) (AQA 7357/1
   Jun23 Q16a "find the values of A and B"): both sides times the bottom, then x at each root of the bottom
   (the cover-up), then other x values while a letter is left; checked at a few points. The fraction side must
   be one partfrac can split. A list A=1/8, B=1/8, or 0 (not this shape) */
cx cas_pf_letters(cx eq, int s)
{
    if(c_type(eq) != C_REL || c_kind(eq) != R_EQ || s < 0) return 0;
    cx L = c_arg(eq, 0), R = c_arg(eq, 1);
    int let[3], nl = 0;
    bool inL = false, inR = false;
    for(int k = 0; k < 3; k++) {
        bool l = !c_free_of(L, k), r = !c_free_of(R, k);
        if(l && r) return 0;
        if(l || r) { let[nl++] = k; inL |= l; inR |= r; }
    }
    if(nl < 2 || (inL && inR)) return 0;
    for(int k = 3; k < 26; k++) if(k != s && !c_free_of(eq, k)) return 0;
    cx P = inL ? R : L, Q = inL ? L : R, x = c_sym(s);
    if(c_free_of(P, s) || c_free_of(Q, s)) return 0;
    int e0 = cas_error, nw = cas_work_n();
    /* Q = A M0 + B M1 (+ C M2), each M a function of x alone */
    cx M[3], sum = c_int(0), D = 0;
    for(int i = 0; i < nl; i++) {
        M[i] = cas_simplify(cas_diff(Q, let[i]));
        for(int j = 0; j < nl; j++) if(!c_free_of(M[i], let[j])) return 0;
        sum = c_add(sum, c_mul(c_sym(let[i]), M[i]));
    }
    cx rest = cas_simplify(c_sub(Q, sum));
    if(cas_error || !c_is(rest, 0)) { cas_error = e0; return 0; }
    cx pf = cas_partfrac(P, s);
    cas_work_trim(nw);
    if(cas_error || !pf) { cas_error = e0; return 0; }
    /* the bottom: every bottom of the M's, a factor once (its highest power) */
    for(int i = 0; i < nl; i++) {
        cx nu, de;
        frac_split(cas_together(M[i]), &nu, &de);
        if(c_free_of(de, s)) continue;
        if(!D) { D = de; continue; }
        cx a1, b1;
        frac_split(cas_together(c_div(D, de)), &a1, &b1);
        if(c_free_of(b1, s)) continue;                   /* de divides D */
        frac_split(cas_together(c_div(de, D)), &a1, &b1);
        D = c_free_of(b1, s) ? de : c_mul(D, de);
    }
    if(!D || cas_error) { cas_error = e0; return 0; }
    {   /* the fraction side's own bottom, as typed (16-9x^2), when every M times it is whole */
        cx nu, de, a1, b1;
        bool whole = true;
        frac_split(P, &nu, &de);
        for(int i = 0; i < nl && whole; i++) { frac_split(cas_together(c_mul(M[i], de)), &a1, &b1); whole = c_free_of(b1, s); }
        if(whole && !c_free_of(de, s)) D = de;
    }
    cx Pn = cas_together(c_mul(P, D)), MD[3], rhs = c_int(0), t1, t2;
    frac_split(Pn, &t1, &t2);
    if(!c_free_of(t2, s)) return 0;
    Pn = cas_factor(Pn);
    for(int i = 0; i < nl; i++) {
        MD[i] = cas_together(c_mul(M[i], D));
        frac_split(MD[i], &t1, &t2);
        if(!c_free_of(t2, s)) { cas_error = e0; return 0; }
        {   /* (x-1)(x+2) factorised; 4-3x as it is, not -(3x-4) */
            cx f = cas_factor(MD[i]);
            bool neg = c_type(f) == C_MUL && c_type(c_arg(f, 0)) == C_NUM && c_float(c_arg(f, 0)) < 0;
            MD[i] = neg ? cas_expand(MD[i]) : f;
        }
        rhs = c_add(rhs, c_is(MD[i], 1) ? c_sym(let[i]) : c_raw(C_MUL, (cx[]){ c_sym(let[i]), MD[i] }, 2));
    }
    if(cas_error) { cas_error = e0; return 0; }
    cas_work("Times the bottom:", c_rel(R_EQ, Pn, rhs));
    /* the x values: the roots of D's linear factors first, then small whole numbers */
    cx xs[16];
    int nx = 0;
    cx fac[8];
    int mult[8];
    cx content;
    int nf = cas_factor_list(cas_expand(D), s, &content, fac, mult, 8);
    for(int i = 0; i < nf && nx < 8; i++) {
        cx c[2];
        if(cas_poly(fac[i], s, c, 1) == 1) xs[nx++] = c_neg(c_div(c[0], c[1]));
    }
    static int const more[] = { 0, 1, -1, 2, -2, 3, -3, 4 };
    for(unsigned i = 0; i < sizeof more / sizeof *more && nx < 16; i++) {
        bool seen = false;
        for(int j = 0; j < nx; j++) seen |= !c_cmp(xs[j], c_int(more[i]));
        double dv = cas_eval(cas_subst(D, s, c_int(more[i])), NULL);
        if(!seen && isfinite(dv) && dv != 0) xs[nx++] = c_int(more[i]);
    }
    cx val[3] = { 0, 0, 0 };
    int known = 0;
    bool used[16] = { false };
    for(int pass = 0; pass < 3 && known < nl; pass++)
        for(int j = 0; j < nx && known < nl; j++) {
            if(used[j]) continue;
            cx lv = cas_simplify(cas_subst(Pn, s, xs[j])), k[3], shown = c_int(0), left = lv;
            int unk = -1, nu = 0;
            for(int i = 0; i < nl; i++) {
                k[i] = cas_simplify(cas_subst(MD[i], s, xs[j]));
                if(c_is(k[i], 0)) continue;
                shown = c_add(shown, c_mul(k[i], c_sym(let[i])));
                if(val[i]) left = c_sub(left, c_mul(k[i], val[i]));
                else { unk = i; nu++; }
            }
            if(cas_error) { cas_error = e0; return 0; }
            if(nu != 1) continue;
            used[j] = true;
            val[unk] = cas_simplify(c_div(left, k[unk]));
            known++;
            cas_work_text("", "x=\x06" "0: \x06" "1, \x06" "2", (cx[]){ xs[j], c_rel(R_EQ, lv, shown), c_rel(R_EQ, c_sym(let[unk]), val[unk]) }, 3);
        }
    if(known < nl || cas_error) { cas_error = e0; cas_work_trim(nw); return 0; }
    /* checked: both sides at a few x values */
    static double const pts[] = { 0.37, 1.29, 2.71, -0.83, 5.9, -3.3 };
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.3 + 0.17 * i;
    cx q = Q;
    for(int i = 0; i < nl; i++) q = cas_subst(q, let[i], val[i]);
    int good = 0;
    for(unsigned i = 0; i < sizeof pts / sizeof *pts; i++) {
        sv[s] = pts[i];
        double a = cas_eval(P, sv), b = cas_eval(q, sv);
        if(!isfinite(a) || !isfinite(b)) continue;
        if(fabs(a - b) > 1e-8 * (1 + fabs(a))) { cas_work_trim(nw); return 0; }
        good++;
    }
    if(good < 3 || cas_error) { cas_error = e0; cas_work_trim(nw); return 0; }
    (void)x;
    cx out[3];
    for(int i = 0; i < nl; i++) out[i] = c_rel(R_EQ, c_sym(let[i]), val[i]);
    return c_list(out, nl);
}

//--- ODEs with letters and conditions (PG45) -----------------------------------------------------

/* the sign of e when every letter is positive: 1, -1, 0, or 2 (it depends on them) */
static int pos_sign(cx e)
{
    double sv[S_COUNT];
    int s = 0;
    if(c_is(e, 0)) return 0;
    for(int k = 0; k < 6; k++) {
        for(int i = 0; i < S_COUNT; i++) sv[i] = 0.37 + 0.29 * ((i * 7 + k * 5) % 11);
        double v = cas_eval(e, sv);
        int t = v > 0 ? 1 : v < 0 ? -1 : 2;
        if(t == 2 || (k && t != s)) return 2;
        s = t;
    }
    return s;
}

/* the square root of e, its letters positive: whole squares come out */
static cx pos_sqrt(cx e)
{
    cx out = ONE, in = ONE;
    int64_t p;
    e = cas_factor(e);
    for(int i = 0; i < (c_type(e) == C_MUL ? c_n(e) : 1); i++) {
        cx t = c_type(e) == C_MUL ? c_arg(e, i) : e;
        if(c_type(t) == C_POW && c_integer(c_arg(t, 1), &p) && p % 2 == 0) out = c_mul(out, c_pow(c_arg(t, 0), c_int(p / 2)));
        else in = c_mul(in, t);
    }
    return c_mul(out, c_sqrt(cas_expand(in)));
}

/* the sign of the rate m in a term with e^(mx): 0 when it has none */
static int ode_rate(cx t, int xs)
{
    for(int q = 0; q < (c_type(t) == C_MUL ? c_n(t) : 1); q++) {
        cx u = c_type(t) == C_MUL ? c_arg(t, q) : t;
        if(c_type(u) == C_POW && !c_free_of(c_arg(u, 1), xs)) return pos_sign(cas_diff(c_arg(u, 1), xs));
    }
    return 0;
}

/* a Y'' + b Y' + c Y = 0, letters taken as positive: the general solution with
   the constants k[0], k[1]; *nn: "n = ..." when a root needed a name */
static cx ode_cf(cx a, cx b, cx c, int xs, cx const *k, cx *nn)
{
    cx X = c_sym(xs), M = c_sym(12), E = c_sym(S_E), two_a = c_mul(c_int(2), a);
    cas_work("Auxiliary equation:", c_rel(R_EQ, c_add(c_add(c_mul(a, c_powi(M, 2)), c_mul(b, M)), c), ZERO));
    cx D = cas_simplify(cas_expand(c_sub(c_mul(b, b), c_mul(c_int(4), c_mul(a, c)))));
    cas_work("Discriminant:", D);
    int sg = pos_sign(D);
    cx p = cas_simplify(c_div(c_neg(b), two_a));
    if(sg == 2) { cas_work("Sign is not fixed", 0); return 0; }
    if(sg == 0) { cas_work("Repeated root m=", p); return c_mul(c_add(k[0], c_mul(k[1], X)), c_pow(E, c_mul(p, X))); }
    cx q = cas_simplify(c_div(pos_sqrt(sg > 0 ? D : c_neg(D)), two_a));
    if(has_surd(q) && first_letter(q) >= 0) {
        cx n = c_sym(c_free_of(D, 13) ? 13 : 22);       /* N, or W */
        *nn = c_rel(R_EQ, n, q);
        cas_work("Let", *nn);
        q = n;
    }
    if(sg > 0) {
        cx m1 = cas_simplify(c_add(p, q)), m2 = cas_simplify(c_sub(p, q));
        cas_work("Roots m=", c_list((cx[]){ m1, m2 }, 2));
        return c_add(c_mul(k[0], c_pow(E, c_mul(m1, X))), c_mul(k[1], c_pow(E, c_mul(m2, X))));
    }
    cas_work("Roots m=p\xb1qi, p=", p);
    cas_work("q=", q);
    return c_mul(c_pow(E, c_mul(p, X)), c_add(c_mul(k[0], c_fn(F_COS, c_mul(q, X))), c_mul(k[1], c_fn(F_SIN, c_mul(q, X)))));
}

/* two constants that the letters in v[0..n-1] leave free */
static bool ode_consts(cx const *v, int n, cx *k)
{
    int nk = 0;
    for(char const *l = "ABPQGH"; *l && nk < 2; l++) {
        bool is_free = true;
        for(int i = 0; i < n; i++) if(v[i] && !c_free_of(v[i], *l - 'A')) is_free = false;
        if(is_free) k[nk++] = c_sym(*l - 'A');
    }
    return nk == 2;
}

/* ne (1 or 2) equations eq[i] = 0, linear in the letters u[]: their values by
   Cramer's rule, each logged */
static bool lin_solve(cx const *eq, int ne, int const *u, cx *v)
{
    cx m[2][3] = { { ONE, ZERO, ZERO }, { ZERO, ONE, ZERO } }, co[2];
    for(int i = 0; i < ne; i++) {
        if(cas_poly(eq[i], u[0], co, 1) < 0) return false;
        m[i][0] = co[1]; m[i][2] = co[0];
        if(ne == 2) { if(cas_poly(m[i][2], u[1], co, 1) < 0) return false; m[i][1] = co[1]; m[i][2] = co[0]; }
    }
    cx det = cas_simplify(c_sub(c_mul(m[0][0], m[1][1]), c_mul(m[1][0], m[0][1])));
    if(c_is(det, 0)) return false;
    v[0] = c_div(c_sub(c_mul(m[0][1], m[1][2]), c_mul(m[1][1], m[0][2])), det);
    v[1] = c_div(c_sub(c_mul(m[1][0], m[0][2]), c_mul(m[0][0], m[1][2])), det);
    for(int i = 0; i < ne; i++) {
        v[i] = cas_simplify(v[i]);
        cas_work("So", c_rel(R_EQ, c_sym(u[i]), v[i]));
    }
    return true;
}

/* a Y'' + b Y' + c Y = f, letters allowed in a, b, c (f then a constant), with
   the conditions cond[]: L = .. (Y tends to it as x grows; a bare L: Y stays
   finite), Y = .. and D = .. (Y and Y' at x = 0) */
cx cas_dsolvex(cx a, cx b, cx c, cx f, int xs, int Ys, cx const *cond, int nc)
{
    cx k[2], nn = 0, sol, eq[2];
    int ne = 0;
    if(!ode_consts((cx[]){ a, b, c, f }, 4, k)) return 0;
    if(first_letter(a) < 0 && first_letter(b) < 0 && first_letter(c) < 0) {
        cx r = cas_dsolve2(a, b, c, f, xs, Ys, 0, 0);
        if(!r) return 0;
        sol = c_arg(r, 1);
    }
    else {
        if(f && (!c_free_of(f, xs) || c_is(c, 0))) return 0;
        if(!(sol = ode_cf(a, b, c, xs, k, &nn))) return 0;
        if(f && !c_is(f, 0)) { cas_work("PI (a constant): Y=", c_div(f, c)); sol = c_add(sol, c_div(f, c)); }
    }
    cas_work("General solution: Y=", sol);
    for(int pass = 0; pass < 2; pass++)
        for(int i = 0; i < nc; i++) {
            cx lhs = cond[i], rhs = 0;
            if(c_type(lhs) == C_REL) { rhs = c_arg(lhs, 1); lhs = c_arg(lhs, 0); }
            if(c_type(lhs) != C_SYM) return 0;
            int w = c_kind(lhs);
            if(w != 11 && (w != Ys && w != 3)) return 0;
            if(pass != (w != 11)) continue;
            if(w == 11) {
                /* the terms that grow: e^(mx) with m > 0 */
                for(int j = 0; j < 2; j++) {
                    cx t = cas_subst(cas_subst(c_sub(sol, cas_subst(sol, c_kind(k[j]), ZERO)), c_kind(k[j]), ONE), c_kind(k[!j]), ZERO);
                    if(ode_rate(t, xs) != 1) continue;
                    cas_work("Grows with x:", c_mul(k[j], t));
                    cas_work("Y stays finite, so", c_rel(R_EQ, k[j], ZERO));
                    sol = cas_subst(sol, c_kind(k[j]), ZERO);
                }
                cx lim = ZERO, ex = cas_expand(sol);
                for(int j = 0; j < (c_type(ex) == C_ADD ? c_n(ex) : 1); j++) {
                    cx t = c_type(ex) == C_ADD ? c_arg(ex, j) : ex;
                    if(ode_rate(t, xs) >= 0) lim = c_add(lim, t);
                }
                if(rhs && c_free_of(lim, xs)) {
                    cas_work("Then Y tends to", lim);
                    if(!c_is(cas_simplify(c_sub(lim, rhs)), 0)) { cas_work("which is not", rhs); return 0; }
                }
            }
            else if(rhs && ne < 2) {
                cas_work(w == 3 ? "Y'(0)=" : "Y(0)=", rhs);
                eq[ne++] = cas_simplify(c_sub(cas_subst(w == 3 ? cas_diff(sol, xs) : sol, xs, ZERO), rhs));
            }
        }
    if(ne) {
        int left[2], nl = 0;
        for(int j = 0; j < 2; j++) if(!c_free_of(sol, c_kind(k[j]))) left[nl++] = c_kind(k[j]);
        if(nl != ne) return 0;
        cx v[2];
        if(!lin_solve(eq, ne, left, v)) return 0;
        for(int i = 0; i < ne; i++) sol = cas_subst(sol, left[i], v[i]);
    }
    if(nc) sol = cas_expand(sol);
    if(nc && first_letter(sol) < 0) {
        int e0 = cas_error, nw = cas_work_n();
        cx z = cas_solve(sol, xs);
        cas_work_trim(nw);
        if(!cas_error && z && c_type(z) == C_LIST && c_n(z) && c_free_of(z, S_I) && !cas_solve_approx()) cas_work("Y=0 when x=", z);
        cas_error = e0;
    }
    cx o[2] = { c_rel(R_EQ, c_sym(Ys), sol), nn };
    return nn ? c_list(o, 2) : o[0];
}

/* x' = px + qy, y' = rx + sy (x, y functions of T): the second-order equation
   for x, its general solution, then y from the first equation */
cx cas_dsolvesys(cx p, cx q, cx r, cx s, cx x0, cx y0)
{
    cx k[2], nn = 0, o[3];
    if(c_is(q, 0) || !ode_consts((cx[]){ p, q, r, s, x0, y0 }, 6, k)) return 0;
    cx b = cas_simplify(c_neg(c_add(p, s))), c = cas_simplify(cas_expand(c_sub(c_mul(p, s), c_mul(q, r))));
    cas_work("x''=px'+qy'", 0);
    cas_work("y'=rx+sy, qy=x'-px:", 0);
    cas_work("x''+bx'+cx=0, b=", b);
    cas_work("c=", c);
    cx x = ode_cf(ONE, b, c, 19, k, &nn);
    if(!x) return 0;
    cx y = ZERO;
    for(int j = 0; j < 2 && y; j++) {
        /* each e^(mT) term times (m - p)/q */
        cx t = cas_subst(cas_subst(x, c_kind(k[j]), ONE), c_kind(k[!j]), ZERO);
        cx m = cas_simplify(c_div(c_sub(c_div(cas_diff(t, 19), t), p), q));
        y = c_free_of(m, 19) ? c_add(y, c_mul(c_mul(m, k[j]), t)) : 0;
    }
    if(!y) y = cas_simplify(c_div(c_sub(cas_diff(x, 19), c_mul(p, x)), q));
    cas_work("General solution: x=", x);
    cas_work("y=(x'-px)/q=", y);
    if(x0 && y0) {
        /* x(0) = x0, y(0) = y0 */
        cx v[2], eq[2] = { c_sub(cas_subst(x, 19, ZERO), x0), c_sub(cas_subst(y, 19, ZERO), y0) };
        int u[2] = { c_kind(k[0]), c_kind(k[1]) };
        cas_work("At T=0: x, y=", c_list((cx[]){ x0, y0 }, 2));
        if(!lin_solve(eq, 2, u, v)) return 0;
        for(int i = 0; i < 2; i++) { x = cas_subst(x, u[i], v[i]); y = cas_subst(y, u[i], v[i]); }
    }
    o[0] = named(0, "x", x); o[1] = named(1, "y", y); o[2] = nn;
    return c_list(o, nn ? 3 : 2);
}

//--- K2: integration working that reaches the printed form (PG14) ------------------------------
#include <stdio.h>
#include <string.h>

/* a tree rebuilt from the leaves up, fn applied to every node */
static cx k2_map(cx a, cx (*fn)(cx))
{
    int n = c_n(a);
    if(!n) return fn(a);
    if(n > 16) return a;
    cx v[16], r = a;
    for(int i = 0; i < n; i++) v[i] = k2_map(c_arg(a, i), fn);
    switch(c_type(a)) {
    case C_FN: r = c_fn(c_kind(a), v[0]); break;
    case C_ADD: r = c_sum(v, n); break;
    case C_MUL: r = c_prod(v, n); break;
    case C_POW: r = c_pow(v[0], v[1]); break;
    case C_REL: r = c_rel(c_kind(a), v[0], v[1]); break;
    case C_LIST: r = c_list(v, n); break;
    }
    return fn(r);
}

static bool k2_letters(cx a)
{
    for(int q = 0; q < S_PI; q++) if(!c_free_of(a, q)) return true;
    return false;
}

/* how a letter is written in a label */
static char const *k2_name(int s)
{
    static char b[4][4];
    static int w;
    char *o = b[w++ & 3];
    o[1] = o[2] = 0;
    if(s < 26) o[0] = (char)('A' + s);
    else if(s == S_THETA) { o[0] = '\xe6'; o[1] = '\x47'; }
    else o[0] = s == S_R ? 'r' : 'x';
    return o;
}

/* arsinh, arcosh, artanh as logarithms */
static cx k2_ln1(cx a)
{
    if(c_type(a) != C_FN) return a;
    cx x = c_arg(a, 0);
    switch(c_kind(a)) {
    case F_ASINH: return c_fn(F_LN, c_add(x, c_sqrt(c_add(c_powi(x, 2), ONE))));
    case F_ACOSH: return c_fn(F_LN, c_add(x, c_sqrt(c_sub(c_powi(x, 2), ONE))));
    case F_ATANH: return c_mul(c_rat(1, 2), c_fn(F_LN, c_div(c_add(ONE, x), c_sub(ONE, x))));
    }
    return a;
}

/* sinh, cosh, tanh of a logarithm as powers of e */
static cx k2_hyp1(cx a)
{
    if(c_type(a) != C_FN || c_kind(a) < F_SINH || c_kind(a) > F_TANH || !has_fn(c_arg(a, 0), F_LN)) return a;
    cx p = c_pow(c_sym(S_E), c_arg(a, 0)), q = c_pow(c_sym(S_E), c_neg(c_arg(a, 0)));
    if(c_kind(a) == F_TANH) return c_div(c_sub(p, q), c_add(p, q));
    return c_div(c_kind(a) == F_SINH ? c_sub(p, q) : c_add(p, q), c_int(2));
}

/* sinh^2 and cosh^2 through cosh of the double angle */
static cx k2_dbl1(cx a)
{
    if(c_type(a) != C_POW || !c_is(c_arg(a, 1), 2) || c_type(c_arg(a, 0)) != C_FN) return a;
    int f = c_kind(c_arg(a, 0));
    if(f != F_SINH && f != F_COSH) return a;
    cx c2 = c_fn(F_COSH, c_mul(c_int(2), c_arg(c_arg(a, 0), 0)));
    return c_div(f == F_SINH ? c_sub(c2, ONE) : c_add(c2, ONE), c_int(2));
}

static cx k2_find(cx a, int f)
{
    if(c_type(a) == C_FN && c_kind(a) == f) return a;
    for(int i = 0; i < c_n(a); i++) { cx r = k2_find(c_arg(a, i), f); if(r) return r; }
    return 0;
}

/* the square root of a one-term product of squares (letters positive), or 0 */
static cx k2_root(cx c)
{
    cx out = ONE;
    int n = c_type(c) == C_MUL ? c_n(c) : 1;
    for(int i = 0; i < n; i++) {
        cx t = c_type(c) == C_MUL ? c_arg(c, i) : c;
        int64_t p;
        if(c_type(t) == C_NUM) { if(c_float(t) < 0) return 0; out = c_mul(out, c_sqrt(t)); }
        else if(c_type(t) == C_POW && c_integer(c_arg(t, 1), &p) && p % 2 == 0) out = c_mul(out, c_pow(c_arg(t, 0), c_int(p / 2)));
        else if(c_type(t) == C_POW && c_type(c_arg(t, 0)) == C_NUM) out = c_mul(out, c_sqrt(t));
        else return 0;
    }
    return out;
}

static int k2_us;                    /* the letter the maps below work in */
static char const *k2_id;            /* the identity k2_pyth1 used */

/* a root of 1+sinh^2, cosh^2-1, 1-sin^2, 1-cos^2 (times anything) taken exactly */
static cx k2_pyth1(cx a)
{
    static const signed char tab[4][4] = { { F_SINH, F_COSH, 1, -1 }, { F_COSH, F_SINH, 1, 1 }, { F_SIN, F_COS, -1, 1 }, { F_COS, F_SIN, -1, 1 } };
    static char const *const name[4] = { "1+sinh\xe5\xc2u=cosh\xe5\xc2u:", "cosh\xe5\xc2u-1=sinh\xe5\xc2u:", "1-sin\xe5\xc2u=cos\xe5\xc2u:", "1-cos\xe5\xc2u=sin\xe5\xc2u:" };
    int64_t p, q;
    if(c_type(a) != C_POW || !c_rational(c_arg(a, 1), &p, &q) || q != 2 || c_free_of(c_arg(a, 0), k2_us)) return a;
    int e0 = cas_error;
    cx T = cas_together(tan_out(c_arg(a, 0))), nu, de;
    frac_split(T, &nu, &de);
    nu = cas_expand(nu);
    for(int k = -1; k < 4 && !cas_error; k++) {
        cx N = nu;
        if(k >= 0) {
            cx f = k2_find(nu, tab[k][0]);
            if(!f) continue;
            cx rep = c_add(c_mul(c_int(tab[k][2]), c_powi(c_fn(tab[k][1], c_arg(f, 0)), 2)), c_int(tab[k][3]));
            N = cas_expand(subst_expr(nu, c_powi(f, 2), rep));
        }
        cx rn = k2_root(N), rd = k2_root(de);
        if(rn && rd && !cas_error) {
            if(k >= 0) k2_id = has_fn(c_arg(a, 0), F_TAN) ? "1+tan\xe5\xc2u=sec\xe5\xc2u:" : name[k];
            return c_pow(c_div(rn, rd), c_int(p));
        }
    }
    cas_error = e0;
    return a;
}

/* a root of an exact square taken: (x^2)^(3/2) -> x^3 */
static cx k2_rt1(cx a)
{
    int64_t p, q;
    cx r;
    if(c_type(a) != C_POW || !c_rational(c_arg(a, 1), &p, &q) || q != 2 || c_type(c_arg(a, 0)) == C_NUM || !(r = k2_root(c_arg(a, 0)))) return a;
    return c_pow(r, c_int(p));
}

/* |a| is a when a is positive wherever it is tried */
static cx k2_abs1(cx a)
{
    static const double at[4] = { -2.3, -0.4, 0.6, 3.1 };
    if(c_type(a) != C_FN || c_kind(a) != F_ABS) return a;
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.7;
    for(int i = 0; i < 4; i++) { sv[k2_us] = at[i]; if(!(cas_eval(c_arg(a, 0), sv) > 0)) return a; }
    return c_arg(a, 0);
}

/* one fraction with a rational bottom, when the bottom has a surd */
static cx k2_rat(cx e)
{
    int e0 = cas_error, n = c_type(e) == C_ADD ? c_n(e) : 1;
    cx nu[24], de[24], D = ONE, N = ZERO;
    bool surd = false;
    if(n > 24) return e;
    for(int i = 0; i < n; i++) {
        frac_split(c_type(e) == C_ADD ? c_arg(e, i) : e, &nu[i], &de[i]);
        if(has_surd(de[i]) && !k2_letters(de[i])) surd = true;
    }
    if(!surd) return e;
    for(int i = 0; i < n; i++) {
        bool seen = false;
        for(int j = 0; j < i; j++) if(!c_cmp(de[i], de[j])) seen = true;
        if(!seen) D = c_mul(D, de[i]);
    }
    for(int i = 0; i < n; i++) N = c_add(N, cas_expand(c_mul(nu[i], c_div(D, de[i]))));
    cx r = cas_rationalise(c_raw(C_MUL, (cx[]){ N, c_pow(cas_expand(D), c_int(-1)) }, 2));
    if(r && !cas_error) return r;
    cas_error = e0;
    return e;
}

/* an exact value in the form a mark scheme prints: inverse hyperbolics as
   ln, the logs made one, bottoms rational. *rest + *k ln(*arg) is the result
   (*k 0: no single log) */
static cx k2_exact(cx v, cx *rest, cx *kp, cx *argp)
{
    cx k = 0, arg = 0, other[24], lc[8], la[8];
    int no = 0, nl = 0, e0 = cas_error;
    cx w = k2_map(v, k2_ln1);
    if(c_cmp(w, v)) {
        cas_work(has_fn(v, F_ASINH) ? "arsinh x=ln(x+\x86(x\xe5\xc2+1)):" : has_fn(v, F_ACOSH) ? "arcosh x=ln(x+\x86(x\xe5\xc2-1)):" : "artanh x=(1/2)ln((1+x)/(1-x)):", w);
        v = w;
    }
    w = k2_map(v, k2_hyp1);
    if(c_cmp(w, v)) { cas_work("sinh, cosh as powers of e:", w); v = w; }
    v = cas_expand(v);
    int n = c_type(v) == C_ADD ? c_n(v) : 1;
    if(n > 24 || cas_error) { cas_error = e0; if(rest) *rest = v; if(kp) *kp = 0; return v; }
    for(int i = 0; i < n; i++) {
        cx t = c_type(v) == C_ADD ? c_arg(v, i) : v, c = ONE, l = t;
        if(c_type(t) == C_MUL && c_n(t) == 2 && c_type(c_arg(t, 0)) == C_NUM) { c = c_arg(t, 0); l = c_arg(t, 1); }
        if(c_type(l) == C_FN && c_kind(l) == F_LN && nl < 8) { lc[nl] = c; la[nl++] = c_arg(l, 0); }
        else other[no++] = t;
    }
    cx R = k2_rat(c_sum(other, no));
    if(nl) {
        /* k: the smallest coefficient; the others whole multiples of it */
        int m = 0, neg = 0;
        for(int i = 1; i < nl; i++) if(fabs(c_float(lc[i])) < fabs(c_float(lc[m]))) m = i;
        k = lc[m];
        if(c_float(k) < 0) k = c_neg(k);
        arg = ONE;
        for(int i = 0; i < nl && k; i++) {
            int64_t z;
            if(!c_integer(c_div(lc[i], k), &z)) { k = 0; break; }
            if(z < 0) neg++;
            arg = c_mul(arg, c_pow(la[i], c_int(z)));
        }
        if(k && neg == nl) { k = c_neg(k); arg = c_pow(arg, c_int(-1)); }
        if(k) {
            if(nl > 1) {
                if(c_type(arg) == C_NUM) { cas_work(c_is(k, 1) ? "One logarithm, ln(a): a=" : "One logarithm, k ln(a): a=", arg); if(!c_is(k, 1)) cas_work("k=", k); }
                else cas_work("One logarithm:", c_mul(k, c_fn(F_LN, arg)));
            }
            cx a2 = k2_rat(arg);
            if(c_cmp(a2, arg)) { arg = a2; cas_work("Rationalise:", c_mul(k, c_fn(F_LN, arg))); }
            R = c_add(R, c_mul(k, c_fn(F_LN, arg)));
        }
        else {
            for(int i = 0; i < nl; i++) other[i] = c_mul(lc[i], c_fn(F_LN, la[i]));
            R = c_add(R, c_sum(other, nl));
        }
    }
    if(rest) *rest = k ? c_sub(R, c_mul(k, c_fn(F_LN, arg))) : R;
    if(kp) *kp = k;
    if(argp) *argp = arg;
    if(cas_error) { cas_error = e0; if(kp) *kp = 0; if(rest) *rest = v; return v; }
    return R;
}

/* an exact number that is not a fraction: its decimal too */
static void k2_decimal(cx r)
{
    double v = cas_eval(r, NULL);
    if(c_type(r) != C_NUM && c_type(r) != C_FLT && !k2_letters(r) && isfinite(v)) cas_work("As a decimal:", c_flt(v));
}

/* F between the limits, written out, then in the printed shape */
static cx k2_limits(cx F, int s, cx lo, cx hi)
{
    if(c_type(F) == C_ADD) {
        /* two or more logs: one logarithm before the limits go in */
        int logs = 0;
        for(int i = 0; i < c_n(F); i++) if(has_fn(c_arg(F, i), F_LN)) logs++;
        if(logs > 1) F = k2_exact(F, NULL, NULL, NULL);
    }
    cx Fb = cas_subst(F, s, hi), Fa = cas_subst(F, s, lo);
    cas_work("At the upper limit:", Fb);
    cas_work("At the lower limit:", Fa);
    cx v = c_sub(Fb, Fa);
    cas_work("Upper - lower:", v);
    cx r = k2_exact(v, NULL, NULL, NULL);
    if(c_cmp(r, v) && c_cmp(r, cas_expand(v)) && c_cmp(r, cas_work_expr(cas_work_n() - 1))) cas_work("Value:", r);
    k2_decimal(r);
    return r;
}

/* f has a value all the way between two numbers (letters: not looked at) */
static bool k2_defined(cx f, int s, cx lo, cx hi)
{
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL), sv[S_COUNT];
    if(!c_free_of(lo, s) || !c_free_of(hi, s)) return false;
    if(!isfinite(a) || !isfinite(b)) return true;
    for(int q = 0; q < S_PI; q++) if(q != s && !c_free_of(f, q)) return true;
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0;
    double px = 0, pv = 0;
    for(int i = 1; i < 60; i++) {
        double x = a + (b - a) * i / 60, v;
        sv[s] = x; v = cas_eval(f, sv);
        if(!isfinite(v) || fabs(v) > 1e15) return false;
        if(i > 1 && (v < 0) != (pv < 0)) {
            /* a sign change: a root, or a jump to infinity? */
            double l = px, r = x, lv = pv;
            for(int k = 0; k < 50; k++) {
                double m = (l + r) / 2, mv;
                sv[s] = m; mv = cas_eval(f, sv);
                if(!isfinite(mv)) return false;
                if((mv < 0) == (lv < 0)) { l = m; lv = mv; } else r = m;
            }
            if(fabs(lv) > 1e6) return false;
        }
        px = x; pv = v;
    }
    return true;
}

/* the exact value r against the midpoint rule (catches a jump the grid missed); letters: not checked */
static bool k2_agrees(cx f, int s, cx lo, cx hi, cx r)
{
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL), v = cas_eval(r, NULL), sv[S_COUNT], sum = 0;
    if(!isfinite(a) || !isfinite(b) || !isfinite(v)) return true;
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0;
    for(int i = 0; i < 2000; i++) { sv[s] = a + (b - a) * (i + 0.5) / 2000; sum += cas_eval(f, sv); }
    sum *= (b - a) / 2000;
    return fabs(sum - v) <= 0.05 * (1 + fabs(v));
}

/* the number common to a sum's terms (signed as its constant term, else its first term), or 0 */
static cx k2_content(cx de)
{
    int64_t G = 0, Lc = 1, p, q;
    int sign = 0;
    if(c_type(de) != C_ADD) return 0;
    for(int pass = 0; pass < 2; pass++)
        for(int i = 0; i < c_n(de); i++) {
            cx t = c_arg(de, i), c = c_type(t) == C_NUM ? t : c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM ? c_arg(t, 0) : ONE;
            if(!c_rational(c, &p, &q)) return 0;
            if(!pass) { Lc = Lc / gcd64(Lc, q) * q; continue; }
            G = gcd64(G, p * (Lc / q));
            if(c_type(t) == C_NUM || !sign) sign = p < 0 ? -1 : 1;
        }
    return G ? c_rat(sign * G, Lc) : 0;
}

/* a square number taken out of a root: (4U-4)^(1/2) -> 2(U-1)^(1/2) */
static cx k2_sq1(cx a)
{
    int64_t p, q;
    if(c_type(a) != C_POW || !c_rational(c_arg(a, 1), &p, &q) || q != 2) return a;
    cx c = k2_content(c_arg(a, 0));
    if(!c) return a;
    if(c_float(c) < 0) c = c_neg(c);
    cx root = c_sqrt(c);
    if(c_is(c, 1) || c_type(root) != C_NUM) return a;
    return c_mul(c_pow(root, c_int(p)), c_pow(cas_expand(c_div(c_arg(a, 0), c)), c_arg(a, 1)));
}

/* sin(asin u) = u, cos(asin u) = sqrt(1-u^2), ... */
static cx k2_fi1(cx a)
{
    static const unsigned char tab[12][3] = { { F_SIN, F_ASIN, 0 }, { F_COS, F_ACOS, 0 }, { F_TAN, F_ATAN, 0 }, { F_SINH, F_ASINH, 0 }, { F_COSH, F_ACOSH, 0 }, { F_TANH, F_ATANH, 0 },
        { F_COS, F_ASIN, 1 }, { F_SIN, F_ACOS, 1 }, { F_COSH, F_ASINH, 2 }, { F_SINH, F_ACOSH, 3 }, { F_SIN, F_ATAN, 4 }, { F_COS, F_ATAN, 5 } };
    if(c_type(a) != C_FN || c_type(c_arg(a, 0)) != C_FN) return a;
    cx u = c_arg(c_arg(a, 0), 0), u2 = c_powi(u, 2);
    for(int i = 0; i < 12; i++)
        if(c_kind(a) == tab[i][0] && c_kind(c_arg(a, 0)) == tab[i][1])
            switch(tab[i][2]) {
            case 0: return u;
            case 1: return c_sqrt(c_sub(ONE, u2));
            case 2: return c_sqrt(c_add(ONE, u2));
            case 3: return c_sqrt(c_sub(u2, ONE));
            case 4: return c_div(u, c_sqrt(c_add(ONE, u2)));
            default: return c_div(ONE, c_sqrt(c_add(ONE, u2)));
            }
    return a;
}

/* the root of g(u) = x for u nearest 0 (real), or 0 */
static cx k2_inv(cx g, int us, cx x)
{
    int e0 = cas_error, nw = cas_work_n();
    cx sol = cas_solve(c_sub(g, x), us), best = 0;
    cas_work_trim(nw);
    double sv[S_COUNT], bv = 0;
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.7;
    for(int i = 0; sol && !cas_error && c_type(sol) == C_LIST && i < c_n(sol); i++) {
        cx r = c_arg(sol, i);
        double w = cas_eval(r, sv), v = fabs(w) - (w > 0 ? 1e-9 : 0);      /* a tie: the positive one */
        if(c_free_of(r, S_I) && isfinite(v) && (!best || v < bv)) { best = r; bv = v; }
    }
    cas_error = e0;
    return best;
}

static cx k2_pw;                     /* x^k2_pn is k2_pw (k2_us: x) */
static int k2_pn;

/* powers of x that are whole powers of x^n written with what x^n is */
static cx k2_pw1(cx a)
{
    int64_t m;
    if(c_type(a) != C_POW || c_type(c_arg(a, 0)) != C_SYM || c_kind(c_arg(a, 0)) != k2_us || !c_integer(c_arg(a, 1), &m) || m % k2_pn) return a;
    return c_pow(k2_pw, c_int(m / k2_pn));
}

/* substitution with a given U = g(x) or x = g(U): every line of the change of
   variable. target: the printed integrand in U with an unknown constant */
static cx cas_intsub(cx f, cx sub, cx lo, cx hi, cx target, bool *indef)
{
    if(c_type(sub) != C_REL || c_kind(sub) != R_EQ) return 0;
    cx L = c_arg(sub, 0), g = c_arg(sub, 1);
    if(c_type(L) != C_SYM) { L = g; g = c_arg(sub, 0); }
    if(c_type(L) != C_SYM) return 0;
    int ls = c_kind(L), xs, us, e0 = cas_error, nw;
    bool rev = !c_free_of(f, ls) && c_free_of(g, ls);
    if(rev) { xs = ls; us = c_free_of(g, 20) ? cas_main_symbol(g) : 20; }
    else { us = ls; xs = cas_main_symbol(f); }
    if(xs < 0 || us < 0 || xs == us || c_free_of(g, rev ? us : xs) || !c_free_of(f, us)) return 0;
    if(lo && (!k2_defined(f, xs, lo, hi) || !c_free_of(lo, us) || !c_free_of(hi, us))) return 0;
    cx U = c_sym(us), h = 0, dh = 0, raw, fu, fs0 = 0;
    char lab[72];
    char const *un = k2_name(us), *xn = k2_name(xs);
    double sv[S_COUNT], xm = lo ? (cas_eval(lo, NULL) + cas_eval(hi, NULL)) / 2 : 1.3;
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.7;
    if(!isfinite(xm)) xm = 1.3;
    if(rev) {
        h = g;
        dh = cas_simplify(cas_diff(g, us));
        snprintf(lab, sizeof lab, "Let %s=", xn); cas_work(lab, g);
        snprintf(lab, sizeof lab, "d%s/d%s=", xn, un); cas_work(lab, dh);
    }
    else {
        cx dg = cas_simplify(cas_diff(g, xs));
        snprintf(lab, sizeof lab, "Let %s=", un); cas_work(lab, g);
        snprintf(lab, sizeof lab, "d%s/d%s=", un, xn); cas_work(lab, dg);
        /* f/(dU/dx) may already be a function of g alone: no x = h(U) needed */
        cx fs = subst_expr(c_div(f, dg), g, U), pc[13];
        cx sol = 0;
        int pd = cas_poly(g, xs, pc, 12);
        if(!cas_error && !c_free_of(fs, xs) && pd > 1) {
            /* U = a x^n + b: x^n = (U - b)/a goes in for the powers of x left over */
            bool mono = true;
            for(int i = 1; i < pd; i++) if(!c_is(pc[i], 0)) mono = false;
            if(mono) {
                k2_us = xs; k2_pn = pd; k2_pw = c_div(c_sub(U, pc[0]), pc[pd]);
                cx f2 = k2_map(fs, k2_pw1);
                if(!cas_error && c_free_of(f2, xs)) {
                    fs = f2;
                    snprintf(lab, sizeof lab, "%s^%d=", xn, pd); cas_work(lab, k2_pw);
                }
            }
        }
        nw = cas_work_n();
        if(cas_error || !c_free_of(fs, xs)) { cas_error = e0; sol = cas_solve(c_sub(U, g), xs); cas_work_trim(nw); }
        else fs0 = fs;
        sv[xs] = xm;
        sv[us] = cas_eval(g, sv);
        for(int i = 0; sol && !cas_error && c_type(sol) == C_LIST && i < c_n(sol) && !h; i++)
            if(c_free_of(c_arg(sol, i), S_I) && fabs(cas_eval(c_arg(sol, i), sv) - xm) < 1e-9 * (1 + fabs(xm))) h = k2_map(c_arg(sol, i), k2_sq1);
        cas_error = e0;
        if(h) {
            dh = k2_map(cas_simplify(cas_diff(h, us)), k2_sq1);
            snprintf(lab, sizeof lab, "%s=", xn); cas_work(lab, h);
            snprintf(lab, sizeof lab, "d%s/d%s=", xn, un); cas_work(lab, dh);
        }
    }
    if(cas_error) return 0;
    if(h) {
        raw = c_mul(cas_subst(f, xs, h), dh);
        if(rev) { snprintf(lab, sizeof lab, "Put in %s and d%s:", xn, xn); cas_work(lab, raw); }
        k2_us = us;
        k2_id = NULL;
        cx w = k2_map(k2_map(raw, k2_fi1), k2_pyth1);
        if(k2_id && c_cmp(w, raw)) cas_work(k2_id, w);
        fu = cas_simplify(has_fn(w, F_TAN) ? tan_out(w) : w);
    }
    else {
        /* no x = h(U): divide by dU/dx and look for g itself */
        raw = c_div(f, cas_diff(g, xs));
        fu = fs0;
        if(cas_error || !fu || !c_free_of(fu, xs)) { cas_error = e0; fu = subst_expr(cas_simplify(raw), g, U); }
        snprintf(lab, sizeof lab, "d%s=d%s \xb9 (d%s/d%s)", xn, un, un, xn); cas_work(lab, 0);
        if(cas_error || !c_free_of(fu, xs)) { cas_error = e0; return 0; }
        fu = cas_simplify(fu);
        sv[xs] = xm;
        sv[us] = cas_eval(g, sv);
        double a = cas_eval(fu, sv), b = cas_eval(raw, sv);
        if(!(fabs(a - b) <= 1e-7 * (1 + fabs(b)))) return 0;
    }
    if(cas_error) { cas_error = e0; return 0; }
    /* the new limits */
    cx ul = 0, uh = 0;
    if(lo) {
        ul = rev ? k2_inv(g, us, lo) : cas_simplify(cas_subst(g, xs, lo));
        uh = rev ? k2_inv(g, us, hi) : cas_simplify(cas_subst(g, xs, hi));
        if(!ul || !uh || cas_error) { cas_error = e0; return 0; }
    }
    /* the same function? (a root taken with the wrong sign is put right) */
    if(h) {
        static const double at[4] = { 0.7, 0.35, 1.9, 2.6 };
        double um = lo ? (cas_eval(ul, sv) + cas_eval(uh, sv)) / 2 : NAN, a = NAN, b = NAN;
        for(int i = -1; i < 4 && !(isfinite(a) && isfinite(b)); i++) {
            sv[us] = i < 0 ? um : at[i];
            if(!isfinite(sv[us])) continue;
            a = cas_eval(fu, sv); b = cas_eval(raw, sv);
        }
        if(!(isfinite(a) && isfinite(b))) return 0;
        if(fabs(a - b) > 1e-7 * (1 + fabs(b))) {
            if(fabs(a + b) > 1e-7 * (1 + fabs(b))) return 0;
            fu = c_neg(fu);
        }
    }
    snprintf(lab, sizeof lab, "Integral in %s, of:", un); cas_work(lab, fu);
    if(lo) {
        snprintf(lab, sizeof lab, "Lower limit: %s=", un); cas_work(lab, ul);
        snprintf(lab, sizeof lab, "Upper limit: %s=", un); cas_work(lab, uh);
    }
    if(target) {
        int ks = -1;
        for(int q = 0; q < 26 && ks < 0; q++) if(q != us && !c_free_of(target, q) && c_free_of(fu, q)) ks = q;
        if(ks >= 0) {
            nw = cas_work_n();
            cx sol = cas_solve(c_sub(target, fu), ks);
            cas_work_trim(nw);
            if(sol && !cas_error && c_type(sol) == C_LIST && c_n(sol) == 1 && c_free_of(c_arg(sol, 0), us)) {
                cas_work("Compare with the printed form:", target);
                snprintf(lab, sizeof lab, "So %s=", k2_name(ks)); cas_work(lab, c_arg(sol, 0));
                if(!lo) return c_rel(R_EQ, c_sym(ks), c_arg(sol, 0));
            }
            else { cas_error = e0; cas_work("Not the printed form:", target); }
        }
        else cas_work(c_is(cas_simplify(c_sub(target, fu)), 0) ? "This is the printed form:" : "Not the printed form:", target);
        cas_error = e0;
    }
    nw = cas_work_n();
    cx F = cas_integrate(fu, us);
    cas_work_trim(nw);
    if(!F || cas_error) {
        cas_error = e0;
        cx w2 = cas_expand(k2_map(fu, k2_dbl1));
        F = c_cmp(w2, cas_expand(fu)) ? cas_integrate(w2, us) : 0;
        cas_work_trim(nw);
        if(!F || cas_error) { cas_error = e0; return 0; }
        cas_work("cosh 2u=1+2sinh\xe5\xc2u=2cosh\xe5\xc2u-1:", w2);
    }
    if(lo) cas_work("Integrate:", F);
    else cas_work_text("Integrate:", "\x06" "0+c", &F, 1);        /* PFIX1: the constant comes in as they integrate */
    if(lo) {
        cx r = k2_limits(F, us, ul, uh);
        if(!k2_agrees(f, xs, lo, hi, r)) return 0;
        cas_area_check(f, xs, rev ? 0 : cas_subst(F, us, g), lo, hi);      /* PFIX3: the area when f crosses the x-axis */
        return r;
    }
    *indef = true;
    cx uinv = rev ? k2_inv(c_sub(g, c_sym(xs)), us, ZERO) : g;
    if(!uinv) { snprintf(lab, sizeof lab, "(%s is not put back)", xn); cas_work(lab, 0); return F; }
    k2_us = xs;
    cx back = k2_map(k2_map(k2_map(cas_subst(F, us, uinv), k2_fi1), k2_rt1), k2_abs1);
    if(cas_error) { cas_error = e0; return F; }
    snprintf(lab, sizeof lab, "Back in %s:", xn); cas_work_text(lab, "\x06" "0+c", &back, 1);
    if(c_type(back) == C_ADD) {
        cx t[24], num = ZERO;
        int n = 0;
        for(int i = 0; i < c_n(back) && n < 24; i++) { if(k2_letters(c_arg(back, i))) t[n++] = c_arg(back, i); else num = c_add(num, c_arg(back, i)); }
        if(n < c_n(back) && n) {
            /* PFIX1: the number joins the constant: = ... + k, where k = c + 1 */
            back = c_sum(t, n);
            bool ng = cas_eval(num, NULL) < 0;
            cas_work_text("", ng ? "= \x06" "0+k, where k=c-\x06" "1" : "= \x06" "0+k, where k=c+\x06" "1", (cx[]){ back, ng ? c_neg(num) : num }, 2);
        }
    }
    return back;
}

/* by parts, every line: u, dv/dx, du/dx, v, uv, the integral left */
static cx cas_intparts(cx f, int s, cx u, cx lo, cx hi, bool *indef)
{
    if(lo && !k2_defined(f, s, lo, hi)) return 0;
    if(!u) {
        int n = c_type(f) == C_MUL ? c_n(f) : 1;
        cx poly = ONE, c[9];
        for(int i = 0; i < n && !u; i++) {
            cx t = c_type(f) == C_MUL ? c_arg(f, i) : f, b = c_type(t) == C_POW ? c_arg(t, 0) : t;
            if(c_free_of(t, s)) continue;
            int k = c_type(b) == C_FN ? c_kind(b) : -1;
            if(k == F_LN || (k >= F_ASIN && k <= F_ATAN) || (k >= F_ASINH && k <= F_ATANH)) u = t;
            else if(cas_poly(t, s, c, 8) >= 1) poly = c_mul(poly, t);
        }
        if(!u && !c_is(poly, 1)) u = poly;
    }
    if(!u || c_free_of(u, s)) return 0;
    int e0 = cas_error, nw = cas_work_n();
    cx dv = cas_simplify(c_div(f, u)), v = cas_integrate(dv, s);
    cas_work_trim(nw);
    if(!v || cas_error) { cas_error = e0; return 0; }
    cx du = cas_simplify(cas_diff(u, s)), uv = c_mul(u, v), w = cas_simplify(c_mul(v, du));
    cas_work("u=", u);
    cas_work("dv/dx=", dv);
    cas_work("du/dx=", du);
    cas_work("v=", v);
    cas_work("uv=", uv);
    cas_work("v(du/dx)=", w);
    nw = cas_work_n();
    cx W = cas_integrate(w, s);
    if(!W || cas_error) { cas_error = e0; return 0; }
    if(!cas_int_method() || !strstr(cas_int_method(), "arts")) cas_work_trim(nw);
    cas_work("\xe6\xbbv(du/dx)dx=", W);
    cx F = c_sub(uv, W);
    if(lo) cas_work("Integral:", F);
    else cas_work_text("Integral:", "\x06" "0+c", &F, 1);        /* PFIX1: + c as they integrate */
    if(lo) {
        cx r = k2_limits(F, s, lo, hi);
        if(!k2_agrees(f, s, lo, hi, r)) return 0;
        cas_area_check(f, s, F, lo, hi);        /* PFIX3: the area when f crosses the x-axis */
        return r;
    }
    *indef = true;
    return F;
}

/* a number written in a printed shape with unknown letters: K ln(A),
   A+B sqrt(2), ...: the letters, as a list of K = ... */
static cx cas_matchform(cx v, cx shape)
{
    cx rest = 0, k = 0, arg = 0, vq[24], vk[24], sk[12], sc[12], eqs[14], val[26];
    bool used[24] = { false };
    int nv = 0, ns = 0, ne = 0, e0 = cas_error, nu = 0, lnu = -1;
    cx r = k2_exact(v, &rest, &k, &arg);
    cas_work("Exact value:", r);
    cas_work("Printed form:", shape);
    for(int q = 0; q < 26; q++) { val[q] = 0; if(!c_free_of(shape, q)) nu++; }
    if(!nu || k2_letters(r)) return 0;
    /* the printed form: a letter part times a fixed part, term by term */
    cx S = cas_expand(shape);
    for(int i = 0; i < (c_type(S) == C_ADD ? c_n(S) : 1); i++) {
        cx t = c_type(S) == C_ADD ? c_arg(S, i) : S, co = ONE, ke = ONE;
        for(int j = 0; j < (c_type(t) == C_MUL ? c_n(t) : 1); j++) {
            cx fa = c_type(t) == C_MUL ? c_arg(t, j) : t, b = c_type(fa) == C_POW ? c_arg(fa, 0) : fa;
            if(c_type(fa) == C_NUM || (c_type(b) == C_SYM && c_kind(b) < 26 && (b == fa || c_type(c_arg(fa, 1)) == C_NUM))) co = c_mul(co, fa);
            else ke = c_mul(ke, fa);
        }
        int at = 0;
        while(at < ns && c_cmp(sk[at], ke)) at++;
        if(at == ns) { if(ns >= 12) return 0; sk[ns] = ke; sc[ns++] = ZERO; }
        sc[at] = c_add(sc[at], co);
        if(k2_letters(ke)) { if(lnu >= 0 || c_type(ke) != C_FN || c_kind(ke) != F_LN) return 0; lnu = at; }
    }
    /* the value: rational times fixed part */
    cx V = cas_expand(lnu >= 0 || !k ? rest : r);
    if(lnu >= 0 && !k) return 0;
    for(int i = 0; i < (c_type(V) == C_ADD ? c_n(V) : 1) && nv < 24 && !c_is(V, 0); i++) {
        cx t = c_type(V) == C_ADD ? c_arg(V, i) : V;
        vq[nv] = ONE; vk[nv] = t;
        if(c_type(t) == C_NUM) { vq[nv] = t; vk[nv] = ONE; }
        else if(c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM) { vq[nv] = c_arg(t, 0); vk[nv] = c_div(t, c_arg(t, 0)); }
        nv++;
    }
    for(int i = 0; i < ns; i++) {
        if(i == lnu) {
            if(k2_letters(sc[i])) { eqs[ne++] = c_rel(R_EQ, sc[i], k); eqs[ne++] = c_rel(R_EQ, c_arg(sk[i], 0), arg); }
            else eqs[ne++] = c_rel(R_EQ, c_arg(sk[i], 0), cas_simplify(c_pow(arg, c_div(k, sc[i]))));
            continue;
        }
        cx q = ZERO;
        for(int j = 0; j < nv; j++) if(!used[j] && !c_cmp(vk[j], sk[i])) { q = vq[j]; used[j] = true; }
        eqs[ne++] = c_rel(R_EQ, sc[i], q);
    }
    for(int j = 0; j < nv; j++) if(!used[j]) { cas_work("The value has a part the form lacks:", vk[j]); return 0; }
    cx out[4];
    int no = 0;
    char lab[24];
    for(int pass = 0; pass < 4; pass++)
        for(int i = 0; i < ne; i++) {
            if(!eqs[i]) continue;
            cx e = c_sub(c_arg(eqs[i], 0), c_arg(eqs[i], 1));
            int u = -1, cnt = 0;
            for(int q = 0; q < 26; q++) if(!c_free_of(e, q)) { if(val[q]) e = cas_subst(e, q, val[q]); else { u = q; cnt++; } }
            if(cnt > 1) continue;
            if(!cnt) { if(!c_is(cas_simplify(e), 0)) { cas_work("No values fit:", eqs[i]); cas_error = e0; return 0; } eqs[i] = 0; continue; }
            cas_work("Compare parts:", eqs[i]);
            int nw = cas_work_n();
            cx sol = cas_solve(e, u), pick = 0;
            cas_work_trim(nw);
            for(int j = 0; sol && !cas_error && c_type(sol) == C_LIST && j < c_n(sol); j++) {
                cx z = c_arg(sol, j);
                if(c_free_of(z, S_I) && (!pick || (cas_eval(pick, NULL) < 0 && cas_eval(z, NULL) > 0))) pick = z;
            }
            if(!pick || no >= 4) { cas_error = e0; return 0; }
            val[u] = k2_rat(pick);
            snprintf(lab, sizeof lab, "So %s=", k2_name(u)); cas_work(lab, val[u]);
            out[no++] = c_rel(R_EQ, c_sym(u), val[u]);
            eqs[i] = 0;
        }
    if(no != nu) return 0;
    return no == 1 ? out[0] : c_list(out, no);
}

static cx cas_meanval_(cx f, int s, cx a, cx b, bool rms);
/* mean value (rms: root mean square) of f for a <= s <= b; target: the printed value */
static cx cas_meanval(cx f, int s, cx a, cx b, bool rms, cx target)
{
    cx m = cas_meanval_(f, s, a, b, rms);
    if(!m) return 0;
    k2_decimal(m);
    if(target) {
        int e0 = cas_error;
        bool same = c_is(cas_simplify(c_sub(m, target)), 0) && !cas_error;
        cas_error = e0;
        cas_work(same ? "Equal to the printed form:" : "NOT the printed form:", target);
    }
    return m;
}

static cx cas_meanval_(cx f, int s, cx a, cx b, bool rms)
{
    if(!k2_defined(f, s, a, b)) return 0;
    cx w = cas_simplify(c_sub(b, a)), g = f;
    if(c_is(w, 0)) return 0;
    cas_work(rms ? "RMS=\x86(mean of f\xe5\xc2), mean=(\xe6\xbb" "f\xe5\xc2" "dx)/(b-a)" : "Mean=(\xe6\xbb" "f dx)/(b-a)", 0);
    if(rms) { g = cas_expand(c_mul(f, f)); cas_work("f\xe5\xc2=", g); }
    int nw = cas_work_n(), e0 = cas_error;
    cx F = cas_integrate(g, s);
    cas_work_trim(nw);
    if(!F || cas_error) { cas_error = e0; return 0; }
    cas_work("Integrate:", F);
    cx I = cas_simplify(c_sub(cas_subst(F, s, b), cas_subst(F, s, a)));
    cas_work("Upper - lower:", I);
    if(!k2_agrees(g, s, a, b, I)) return 0;
    cas_work("b-a=", w);
    cx m = k2_exact(cas_simplify(c_div(I, w)), NULL, NULL, NULL);
    if(!rms || cas_error) return m;
    cas_work("Mean of f\xe5\xc2=", m);
    cx t = cas_together(m), nu, de;
    frac_split(t, &nu, &de);
    cx rn = k2_root(cas_factor(nu)), rd = k2_root(cas_factor(de));
    return k2_rat(rn && rd ? c_div(rn, rd) : c_sqrt(m));
}

//--- K2: forming a differential equation (PG10) -------------------------------------------------

static char k2_dn[2][16];            /* names of the derivative symbols (slots 13, 12) */
static int k2_dep = -1, k2_ind, k2_form;   /* the last equation formed: for dsolve(Ans) */

/* the symbol shown as a derivative: d<a>/d<b> (or the text itself) */
static cx k2_deriv(int slot, char const *a, char const *b)
{
    if(b) snprintf(k2_dn[slot], sizeof k2_dn[slot], "d%s/d%s", a, b);
    else snprintf(k2_dn[slot], sizeof k2_dn[slot], "%s", a);
    cas_slot_name[13 - slot] = k2_dn[slot];
    return c_sym(S_F0 + 13 - slot);
}

/* a fraction with the number common to the bottom's terms cancelled:
   5x/(1000-5T) -> x/(200-T); a sum term by term */
static cx k2_neat(cx e)
{
    if(c_type(e) == C_ADD && c_n(e) <= 16) {
        cx t[16];
        for(int i = 0; i < c_n(e); i++) t[i] = k2_neat(c_arg(e, i));
        return c_sum(t, c_n(e));
    }
    cx nu, de;
    frac_split(e, &nu, &de);
    cx content = k2_content(de);
    if(!content) return e;
    return c_div(c_div(nu, content), cas_expand(c_div(de, content)));
}

static char k2_fnm[3][16];           /* decimals written as symbol names (slots 9-11) */
static int k2_nf;

/* coefficients as decimals when they all end: -3/250 (H-5) -> -0.012(H-5); 0 when nothing changes */
static cx k2_dec(cx e)
{
    if(c_type(e) == C_ADD && c_n(e) <= 16) {
        cx t[16];
        bool any = false;
        for(int i = 0; i < c_n(e); i++) { t[i] = k2_dec(c_arg(e, i)); if(t[i]) any = true; else t[i] = c_arg(e, i); }
        return any ? c_sum(t, c_n(e)) : 0;
    }
    cx c = c_type(e) == C_NUM ? e : c_type(e) == C_MUL && c_type(c_arg(e, 0)) == C_NUM ? c_arg(e, 0) : 0;
    int64_t p, q;
    if(!c || !c_rational(c, &p, &q) || q == 1) return 0;
    while(q % 2 == 0) q /= 2;
    while(q % 5 == 0) q /= 5;
    if(q != 1 || !c_free_of(e, S_PI)) return 0;
    cx rest = c_div(e, c);
    if(c_is(rest, 1) || c_type(rest) == C_ADD) return c_is(rest, 1) ? c_flt(c_float(c)) : c_raw(C_MUL, (cx[]){ c_flt(c_float(c)), rest }, 2);
    /* in front of letters a decimal is written as a named symbol (cas_show puts a float after them) */
    char *o = k2_fnm[k2_nf % 3];
    c_rational(c, &p, &q);
    int64_t a = p < 0 ? -p : p, r = a % q;
    int n = snprintf(o, 8, "%d", (int)(a / q));
    o[n++] = '.';
    while(r && n < 15) { r *= 10; o[n++] = (char)('0' + r / q); r %= q; }
    o[n] = 0;
    cas_slot_name[9 + k2_nf % 3] = o;
    return c_raw(C_MUL, (cx[]){ c_int(p < 0 ? -1 : 1), c_sym(S_F0 + 9 + k2_nf++ % 3), rest }, 3);
}

/* the printed equation (D for the derivative, or just its right side): is it the one formed? */
static void k2_check(cx target, cx D, cx rhs)
{
    if(!target) return;
    int e0 = cas_error;
    cx t = c_type(target) == C_REL ? cas_subst(target, 3, D) : c_rel(R_EQ, D, target);
    cx d = cas_simplify(cas_subst(c_sub(c_arg(t, 0), c_arg(t, 1)), c_kind(D), rhs));
    bool same = !cas_error && c_is(d, 0);
    cas_error = e0;
    if(c_type(target) == C_REL || !same) cas_work(same ? "Rearrange to the printed form:" : "NOT the printed form:", t);
    if(same) cas_work(c_type(target) == C_REL ? "As required" : "The printed form, as required", 0);
}

/* remember the equation for dsolve(Ans) and say so (only when it has just the two letters) */
static void k2_hand(int dep, int ind, int form, cx rhs)
{
    k2_dep = -1;
    for(int q = 0; q < S_PI; q++) if(q != dep && q != ind && !c_free_of(rhs, q)) return;
    k2_dep = dep; k2_ind = ind; k2_form = form;
    cas_work("To solve it: dsolve(Ans)", 0);
}

/* dsolve(Ans) after a formed equation: its right side as f(x, Y), or 0 */
cx cas_de_take(cx a, int *dep, int *ind)
{
    if(k2_dep < 0 || c_type(a) != C_REL || c_type(c_arg(a, 0)) != C_SYM || c_kind(c_arg(a, 0)) != S_F0 + 13) return 0;
    cx f = c_arg(a, 1);
    if(k2_form == 2) f = c_div(f, c_sym(k2_dep));
    if(k2_form == 4) f = c_div(f, c_mul(c_int(2), c_sym(k2_dep)));
    for(int q = 0; q < S_PI; q++) if(q != k2_dep && q != k2_ind && !c_free_of(f, q)) return 0;
    *dep = k2_dep; *ind = k2_ind;
    char lab[48];
    snprintf(lab, sizeof lab, "Solve with Y for %s, x for %s", k2_name(k2_dep), k2_name(k2_ind));
    cas_work(lab, 0);
    f = cas_subst(cas_subst(f, k2_dep, c_sym(S_K1)), k2_ind, c_sym(S_K2));
    return cas_subst(cas_subst(f, S_K1, c_sym(24)), S_K2, c_sym(S_X));
}
cx cas_de_back(cx r, int dep, int ind)
{
    r = cas_subst(cas_subst(r, 24, c_sym(S_K1)), S_X, c_sym(S_K2));
    return cas_subst(cas_subst(r, S_K1, c_sym(dep)), S_K2, c_sym(ind));
}

/* "the rate of change of Q is (inversely) proportional to ex", kind 1 / 2,
   negative: decreasing; cond (Q = value, or a list) and the size of the rate there give k */
static cx cas_deprop(cx Q, cx ex, cx kind, cx cond, cx rate, cx target)
{
    static const signed char kl[6] = { 10, 2, 0, 1, 12, 13 };
    int64_t kd;
    if(c_type(Q) != C_SYM || !c_integer(kind, &kd) || !kd || kd > 2 || kd < -2) return 0;
    int q = c_kind(Q), t = q == 19 ? S_X : 19, ks = -1, e0 = cas_error;
    for(int i = 0; i < 6 && ks < 0; i++) if(kl[i] != q && c_free_of(ex, kl[i]) && (!target || c_free_of(target, kl[i]))) ks = kl[i];
    if(ks < 0) return 0;
    cx D = k2_deriv(0, k2_name(q), k2_name(t)), K = c_sym(ks);
    cx law = c_mul(c_int(kd < 0 ? -1 : 1), kd == 1 || kd == -1 ? c_mul(K, ex) : c_div(K, ex)), res = law;
    char lab[72];
    snprintf(lab, sizeof lab, "%s, %s (%s>0):", kd == 1 || kd == -1 ? "Proportional" : "Inversely proportional", kd < 0 ? "decreasing" : "increasing", k2_name(ks));
    cas_work(lab, c_rel(R_EQ, D, law));
    if(cond) {
        cx sub = law, rr = rate, kv = 0, d;
        for(int i = 0; i < (c_type(cond) == C_LIST ? c_n(cond) : 1); i++) {
            cx c = c_type(cond) == C_LIST ? c_arg(cond, i) : cond;
            if(c_type(c) != C_REL || c_type(c_arg(c, 0)) != C_SYM) return 0;
            if(c_kind(c_arg(c, 0)) == ks) kv = c_arg(c, 1);          /* K = 0.2: the constant is given */
            sub = cas_subst(sub, c_kind(c_arg(c, 0)), c_arg(c, 1));
        }
        snprintf(lab, sizeof lab, "So %s=", k2_name(ks));
        if(!kv) {
            if(!rr) return 0;
            if(cas_eval(rr, NULL) < 0) rr = c_neg(rr);
            if(kd < 0) rr = c_neg(rr);
            cas_work("Put in the values:", c_rel(R_EQ, rr, sub));
            int nw = cas_work_n();
            cx sol = cas_solve(c_sub(rr, sub), ks);
            cas_work_trim(nw);
            if(!sol || cas_error || c_type(sol) != C_LIST || c_n(sol) != 1) { cas_error = e0; return 0; }
            kv = c_arg(sol, 0);
            cas_work(lab, kv);
            if((d = k2_dec(kv))) cas_work(lab, d);
        }
        res = cas_subst(law, ks, kv);
        if((kd == 1 || kd == -1) && c_type(ex) == C_ADD && c_type(kv) == C_NUM) res = c_raw(C_MUL, (cx[]){ kd < 0 ? c_neg(kv) : kv, ex }, 2);
        if((d = k2_dec(res))) cas_work("In decimals:", c_rel(R_EQ, D, d));
    }
    k2_check(target, D, res);
    k2_hand(q, t, 0, res);
    return c_rel(R_EQ, D, res);
}

/* a tank: volume v0, liquid in and out (per unit time), solute in (per unit
   time); x is the amount of solute at time T, mixed evenly */
static cx cas_detank(cx v0, cx fin, cx fout, cx sin, cx target)
{
    int T = 19;
    cx x = c_sym(S_X), V = c_add(v0, c_mul(c_sub(fin, fout), c_sym(T)));
    if(!c_free_of(V, S_X) || !c_free_of(sin, S_X) || !c_free_of(fout, S_X) || c_is(V, 0)) return 0;
    cx D = k2_deriv(0, "x", "T");
    cas_work("Volume at time T:", V);
    cas_work("Concentration = x/volume:", c_div(x, V));
    cx out = k2_neat(c_div(c_mul(fout, x), V));
    cas_work("Rate out = outflow \xa9 concentration:", out);
    cas_work("Rate in:", sin);
    cx res = c_sub(sin, out);
    cas_work("Rate of change = rate in - rate out", 0);
    k2_check(target, D, res);
    k2_hand(S_X, T, 0, res);
    return c_rel(R_EQ, D, res);
}

/* Newton's second law for a list of forces along the motion (signed), mass m.
   form 1: dV/dT, 2: V dV/dx, 3: d2x/dT2, 4: d(V^2)/dx */
static cx cas_deforce(cx m, cx forces, cx form, cx target)
{
    static char const *const nm[4] = { "dV/dT", "V dV/dx", "d\xe5\xc2x/dT\xe5\xc2", "d(V\xe5\xc2)/dx" };
    int64_t fm;
    if(!c_integer(form, &fm) || fm < 1 || fm > 4 || c_is(m, 0)) return 0;
    bool many = c_type(forces) == C_LIST || c_type(forces) == C_ADD;      /* a list, or the forces added up */
    int n = many ? c_n(forces) : 1;
    if(n < 1 || n > 12) return 0;
    cx t[12], sum, acc;
    for(int i = 0; i < n; i++) { t[i] = many ? c_arg(forces, i) : forces; if(c_type(t[i]) == C_REL || c_type(t[i]) == C_LIST) return 0; }
    sum = c_sum(t, n);
    for(int i = 0; i < n; i++) t[i] = k2_neat(c_div(t[i], m));
    acc = c_sum(t, n);
    if(cas_error) return 0;
    if(fm == 3) {
        /* V in a force is dx/dT here, and is written so */
        cx xd = k2_deriv(1, "x", "T");
        sum = cas_subst(sum, 21, xd); acc = cas_subst(acc, 21, xd);
        if(target) target = cas_subst(target, 21, xd);
    }
    cx A = k2_deriv(fm == 4, nm[fm == 4 ? 1 : fm - 1], NULL), D = A, res = acc;
    cas_work("Resultant force:", sum);
    cas_work("F=ma:", c_rel(R_EQ, c_mul(m, A), sum));
    if(fm == 4) {
        cas_work("Divide by the mass:", c_rel(R_EQ, A, acc));
        D = k2_deriv(0, nm[3], NULL);
        res = c_mul(c_int(2), acc);
        if(c_type(acc) == C_ADD) res = cas_expand(res);
        cas_work("d(V\xe5\xc2)/dx=2V dV/dx:", c_rel(R_EQ, D, res));
    }
    if(fm == 2 && target) k2_check(target, k2_deriv(1, "V", "x"), c_div(res, c_sym(21)));
    else k2_check(target, D, res);
    if(fm != 3) k2_hand(21, fm == 1 ? 19 : S_X, fm == 1 ? 0 : (int)fm, res); else k2_dep = -1;
    return c_rel(R_EQ, D, res);
}

/* connected rates: geo is V = g(H); the rate of one of them (given) is known.
   extra: H = 3 (the value there) or the printed equation */
static cx cas_derates(cx geo, cx given, cx rate, cx extra)
{
    if(c_type(geo) != C_REL || c_kind(geo) != R_EQ || c_type(c_arg(geo, 0)) != C_SYM || c_type(given) != C_SYM) return 0;
    int o = c_kind(c_arg(geo, 0)), gv = c_kind(given), in = -1, T = 19, e0 = cas_error, var;
    cx g = c_arg(geo, 1);
    if(gv != o) in = gv;
    else {
        for(int q = 0; q < S_PI && in < 0; q++) if(q != o && q != T && !c_free_of(g, q) && !c_free_of(rate, q)) in = q;
        for(int q = 0; q < S_PI && in < 0; q++) if(q != o && q != T && !c_free_of(g, q)) in = q;
    }
    if(in < 0 || in == T || o == T || c_free_of(g, in) || !c_free_of(g, o)) return 0;
    char const *on = k2_name(o), *hn = k2_name(in);
    char lab[72];
    cx dg = cas_simplify(cas_diff(g, in)), D, res;
    if(cas_error || c_is(dg, 0)) return 0;
    if(gv == o && !c_free_of(rate, in)) {
        /* the rate of V given in H: the equation in V alone */
        cx hv = k2_inv(c_sub(g, c_sym(o)), in, ZERO), d = k2_dec(rate);
        if(!hv) { cas_error = e0; return 0; }
        D = k2_deriv(0, on, "T");
        cas_work("Given:", c_rel(R_EQ, D, d ? d : rate));
        cas_work("and", geo);
        cas_work("so", c_rel(R_EQ, c_sym(in), hv));
        res = cas_expand(cas_subst(rate, in, hv));
        snprintf(lab, sizeof lab, "Put in %s:", hn); cas_work(lab, c_rel(R_EQ, D, res));
        var = o;
    }
    else {
        snprintf(lab, sizeof lab, "d%s/d%s=", on, hn); cas_work(lab, dg);
        snprintf(lab, sizeof lab, "Chain rule: d%s/dT=d%s/d%s \xa9 d%s/dT", on, on, hn, hn); cas_work(lab, 0);
        if(gv == o) {
            D = k2_deriv(0, hn, "T"); res = k2_neat(cas_simplify(c_div(rate, dg))); var = in;
            snprintf(lab, sizeof lab, "d%s/dT=d%s/dT \xb9 d%s/d%s", hn, on, on, hn); cas_work(lab, 0);
        }
        else { D = k2_deriv(0, on, "T"); res = cas_simplify(c_mul(dg, rate)); var = o; }
    }
    if(cas_error) { cas_error = e0; return 0; }
    if(extra && c_type(extra) == C_REL && c_type(c_arg(extra, 0)) == C_SYM && c_kind(c_arg(extra, 0)) != 3 && c_free_of(c_arg(extra, 1), 3)) {
        cas_work("In general:", c_rel(R_EQ, D, res));
        snprintf(lab, sizeof lab, "Put in %s=", k2_name(c_kind(c_arg(extra, 0)))); cas_work(lab, c_arg(extra, 1));
        res = cas_simplify(cas_subst(res, c_kind(c_arg(extra, 0)), c_arg(extra, 1)));
        k2_dep = -1;
        return c_rel(R_EQ, D, res);
    }
    cx d = k2_dec(res);
    if(d) cas_work("In decimals:", c_rel(R_EQ, D, d));
    k2_check(extra, D, res);
    k2_hand(var, T, 0, res);
    return c_rel(R_EQ, D, res);
}

/* a quadratic with an x term in a bottom or under a root (to complete the square), or 0 */
static cx k2_quad(cx a, int s)
{
    cx c[3], r;
    if(c_type(a) == C_POW && c_type(c_arg(a, 1)) == C_NUM && c_float(c_arg(a, 1)) < 0 && cas_poly(c_arg(a, 0), s, c, 2) == 2 && !c_is(c[1], 0)) return c_arg(a, 0);
    for(int i = 0; i < c_n(a); i++) if((r = k2_quad(c_arg(a, i), s))) return r;
    return 0;
}

char const *const cas_k2_usage[9] = {
    "intsub(f, U=g(x) or x=g(U)[, from, to][, k sin(U)])",
    "intparts(f[, u][, from, to])",
    "intform(f, from, to[, K ln(A)]) or intform(value, A+B\x86(2))",
    "meanval(f, from, to[, printed])",
    "rmsval(f, from, to[, printed])",
    "deprop(Q, expression, 1 or 2 (- falls)[, Q=value, rate[, printed]])",
    "detank(volume, flow in, flow out, solute in[, printed])",
    "deforce(mass, forces, 1 dV/dT 2 VdV/dx 3 x'' 4 d(V\xe5\xc2)/dx[, printed])",
    "derates(V=g(H), V or H (rate known), rate[, H=value or printed])",
};

/* the K2 commands by number (the order of cas_k2_usage); e[0..n-1]: the arguments */
cx cas_k2(int which, cx const *e, int n, bool *indef)
{
    int s;
    *indef = false;
    static const unsigned char rel_ok[9] = { 0x02, 0, 0, 0, 0, 0x78, 0x10, 0x0a, 0x09 };    /* the arguments that may be an equation or a list */
    if(n < 1) return 0;
    k2_nf = 0;
    for(int i = 0; i < n; i++) if(!e[i] || (!((rel_ok[which] >> i) & 1) && (c_type(e[i]) == C_REL || c_type(e[i]) == C_LIST))) return 0;
    if((s = cas_main_symbol(e[0])) < 0) s = S_X;
    switch(which) {
    case 0:
        if(n == 2 || n == 3) return cas_intsub(e[0], e[1], 0, 0, n == 3 ? e[2] : 0, indef);
        if(n == 4 || n == 5) return cas_intsub(e[0], e[1], e[2], e[3], n == 5 ? e[4] : 0, indef);
        break;
    case 1:
        if(n >= 1 && n <= 4) return cas_intparts(e[0], s, n == 2 || n == 4 ? e[1] : 0, n > 2 ? e[n - 2] : 0, n > 2 ? e[n - 1] : 0, indef);
        break;
    case 2:
        if(n == 2) return cas_matchform(e[0], e[1]);
        if((n == 3 || n == 4) && k2_defined(e[0], s, e[1], e[2])) {
            int nw = cas_work_n();
            cx qd = k2_quad(e[0], s), F = cas_integrate(e[0], s);
            if(qd && F) qd = cas_compsq(qd, s);
            cas_work_trim(nw);
            if(!F || cas_error) return 0;
            if(qd) cas_work("Complete the square:", qd);
            cas_work("Integrate:", F);
            cx v = k2_limits(F, s, e[1], e[2]);
            if(!k2_agrees(e[0], s, e[1], e[2], v)) return 0;
            return n == 3 ? v : cas_matchform(v, e[3]);
        }
        break;
    case 3: case 4:
        if(n == 3 || n == 4) return cas_meanval(e[0], s, e[1], e[2], which == 4, n == 4 ? e[3] : 0);
        break;
    case 5: {
        /* the equations after the kind are the data (Q = value, or K = value); then the rate, then the printed form */
        int nc = 0;
        while(3 + nc < n && nc < 3 && c_type(e[3 + nc]) == C_REL) nc++;
        if(n < 3 || n > 5 + nc) break;
        cx cond = nc > 1 ? c_list(e + 3, nc) : nc ? e[3] : n > 3 ? e[3] : 0;
        if(n > 3 && !nc) break;
        return cas_deprop(e[0], e[1], e[2], cond, n > 3 + nc ? e[3 + nc] : 0, n > 4 + nc ? e[4 + nc] : 0);
    }
    case 6:
        if(n == 4 || n == 5) return cas_detank(e[0], e[1], e[2], e[3], n == 5 ? e[4] : 0);
        break;
    case 7:
        if(n == 3 || n == 4) return cas_deforce(e[0], e[1], e[2], n == 4 ? e[3] : 0);
        break;
    case 8:
        if(n == 3 || n == 4) return cas_derates(e[0], e[1], e[2], n == 4 ? e[3] : 0);
        break;
    }
    return 0;
}


//--- Complex roots (UX3): z^n = w by de Moivre, polynomials with complex coefficients ---------

typedef struct { double re, im; } cd;
static cd cd_mul(cd a, cd b) { return (cd){ a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; }
static cd cd_div(cd a, cd b) { double d = b.re * b.re + b.im * b.im; return (cd){ (a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d }; }

/* c = re + im i with re, im free of i (i^2 = -1 after expanding) */
static bool cparts(cx c, cx *re, cx *im)
{
    int e0 = cas_error;
    cx e = cas_expand(c), co[5];
    int d = cas_poly(e, S_I, co, 4);
    if(cas_error || d < 0) { cas_error = e0; return false; }
    cx r[5] = { ZERO, ZERO, ZERO, ZERO, ZERO };
    for(int k = 0; k <= d; k++) r[k] = co[k];
    *re = cas_simplify(c_add(c_sub(r[0], r[2]), r[4]));
    *im = cas_simplify(c_sub(r[1], r[3]));
    return !cas_error && c_free_of(*re, S_I) && c_free_of(*im, S_I);
}

static cx c_complex(cx re, cx im) { return cas_simplify(c_add(re, c_mul(im, c_sym(S_I)))); }

static cx flt_root(double re, double im)
{
    double m = fabs(re) > fabs(im) ? fabs(re) : fabs(im);
    if(fabs(re) < 1e-12 * (1 + m)) re = 0;
    if(fabs(im) < 1e-12 * (1 + m)) im = 0;
    cx a = re ? c_flt(re) : ZERO, b = im ? c_mul(c_flt(im), c_sym(S_I)) : ZERO;
    return im ? (re ? c_add(a, b) : b) : a;
}

/* an angle in radians as the user's unit writes it */
static cx ang_unit(cx a) { return cas_angle_unit == 1 ? cas_simplify(c_div(c_mul(a, c_int(180)), c_sym(S_PI))) : a; }

/* exact p/q or +-sqrt(p/q) near v (small q), else 0 */
static cx snap_part(double v)
{
    /* loose (a double root is only found to ~1e-8): the candidate is checked exactly after */
    if(fabs(v) < 1e-6) return ZERO;
    for(int q = 1; q <= 24; q++) {
        double p = round(v * q);
        if(fabs(v - p / q) < 1e-6 * (1 + fabs(v))) return c_rat((int64_t)p, q);
        double p2 = round(v * v * q);
        if(p2 > 0 && p2 < 1e9 && fabs(v * v - p2 / q) < 1e-6 * (1 + v * v)) {
            cx r = c_sqrt(c_rat((int64_t)p2, q));
            return v < 0 ? c_neg(r) : r;
        }
    }
    return 0;
}

static bool simple_surd(cx a)
{
    int64_t p, q;
    if(c_type(a) == C_NUM) return true;
    if(c_type(a) == C_POW) return c_type(c_arg(a, 0)) == C_NUM && c_rational(c_arg(a, 1), &p, &q) && q == 2;
    if(c_type(a) == C_MUL) { for(int i = 0; i < c_n(a); i++) if(!simple_surd(c_arg(a, i))) return false; return true; }
    return false;
}

cx cas_csolve(cx eq, int s, bool any)
{
    cx f = c_type(eq) == C_REL ? c_sub(c_arg(eq, 0), c_arg(eq, 1)) : eq;
    for(int q = 0; q < S_PI; q++) if(q != s && !c_free_of(f, q)) return 0;
    int e0 = cas_error;
    f = cas_expand(f);
    cx co[33];
    int n = cas_poly(f, s, co, 32);
    if(cas_error || n < 1) { cas_error = e0; return 0; }
    cx re[33], im[33];
    for(int k = 0; k <= n; k++) if(!cparts(co[k], &re[k], &im[k])) return 0;
    bool binom = true, has_im = false;
    for(int k = 1; k < n; k++) if(!c_is(re[k], 0) || !c_is(im[k], 0)) binom = false;
    for(int k = 0; k <= n; k++) if(!c_is(im[k], 0)) has_im = true;
    if(!any && !has_im && !(binom && n >= 3)) return 0;      /* real coefficients: cas_solve does them */
    cx out[32];
    if(binom && n >= 2) {
        /* z^n = w: modulus and argument, then the n roots (de Moivre) */
        cx lead = c_complex(re[n], im[n]), w = cas_simplify(c_div(c_neg(c_complex(re[0], im[0])), lead));
        cx wr, wi;
        if(!cparts(w, &wr, &wi)) return 0;
        double a = cas_eval(wr, NULL), b = cas_eval(wi, NULL);
        if(!isfinite(a) || !isfinite(b)) return 0;
        cas_work("Write it as", c_rel(R_EQ, c_powi(c_sym(s), n), w));
        if(a == 0 && b == 0) { out[0] = ZERO; cas_work("w=0: the only root is 0", 0); return c_list(out, 1); }
        cx r = cas_simplify(c_sqrt(cas_simplify(c_add(c_mul(wr, wr), c_mul(wi, wi)))));
        cas_work("Modulus |w|=", r);
        double th = atan2(b, a), k12 = th / M_PI * 12;
        bool nice = fabs(k12 - round(k12)) < 1e-9;
        int64_t K = (int64_t)llround(k12);              /* theta = K pi/12 when nice */
        cas_work("Argument arg w=", ang_unit(nice ? c_mul(c_rat(K, 12), c_sym(S_PI)) : c_flt(th)));
        cx r2 = cas_simplify(c_add(c_mul(wr, wr), c_mul(wi, wi)));
        cx R = cas_simplify(c_pow(r2, c_rat(1, 2 * n)));       /* |w|^(1/n) = (|w|^2)^(1/2n): 2^(1/6), not (sqrt 2)^(1/3) */
        bool simpleR = simple_surd(R);
        double Rv = cas_eval(R, NULL);
        cas_work("Each root has modulus", R);
        cx args[32];
        bool polar[32] = { false };
        for(int k = 0; k < n && k < 32; k++) {
            /* (theta + 2k pi)/n, written between -pi and pi */
            double phi = (th + 2 * M_PI * k) / n;
            int64_t num = K + 24 * k, den = 12 * n;       /* phi = num/den pi */
            if(phi > M_PI + 1e-12) { phi -= 2 * M_PI; num -= 2 * den; }
            /* exact a+bi when the root's angle is a multiple of pi/6 or pi/4 and its modulus a surd */
            int64_t k12r = (num * 12) % den == 0 ? (num * 12) / den : 1;
            bool ex = nice && simpleR && (num * 12) % den == 0 && (k12r % 2 == 0 || k12r % 3 == 0);
            args[k] = nice ? cas_simplify(c_mul(c_rat(num, den), c_sym(S_PI))) : c_flt(phi);
            cx z = 0;
            if(ex) {
                cx cz = c_fn(F_COS, args[k]), sz = c_fn(F_SIN, args[k]);
                z = cas_simplify(cas_expand(c_add(c_mul(R, cz), c_mul(c_mul(R, sz), c_sym(S_I)))));
                if(cas_error) { cas_error = e0; z = 0; }
            }
            if(!z) { z = flt_root(Rv * cos(phi), Rv * sin(phi)); polar[k] = true; }
            out[k] = z;
        }
        cx au[32];
        for(int k = 0; k < n && k < 32; k++) au[k] = ang_unit(args[k]);
        cas_work(cas_angle_unit == 1 ? "Arguments (arg w + 360k)/n:" : "Arguments (arg w + 2\xe6\x4fk)/n:", c_list(au, n < 32 ? n : 32));
        for(int k = 0; k < n && k < 32; k++) {
            if(polar[k]) cas_work("Root (modulus, argument):", c_list((cx[]){ R, au[k] }, 2));
            cas_work("Root:", c_rel(R_EQ, c_sym(s), out[k]));
        }
        return c_list(out, n < 32 ? n : 32);
    }
    if(n > 4) return 0;
    /* degree 1 to 4: every root numerically (Durand-Kerner), then exact where p/q or a surd fits */
    cd c[5], z[4];
    for(int k = 0; k <= n; k++) c[k] = (cd){ cas_eval(re[k], NULL), cas_eval(im[k], NULL) };
    for(int k = 0; k <= n; k++) if(!isfinite(c[k].re) || !isfinite(c[k].im)) return 0;
    for(int k = 0; k <= n; k++) c[k] = cd_div(c[k], c[n]);
    cd seed = { 0.4, 0.9 };
    z[0] = (cd){ 1, 0 };
    for(int k = 1; k < n; k++) z[k] = cd_mul(z[k - 1], seed);
    for(int it = 0; it < 500; it++) {
        double moved = 0;
        for(int k = 0; k < n; k++) {
            cd p = { 1, 0 };                       /* monic: p(z) by Horner */
            for(int j = n - 1; j >= 0; j--) { p = cd_mul(p, z[k]); p.re += c[j].re; p.im += c[j].im; }
            cd d = { 1, 0 };
            for(int j = 0; j < n; j++) if(j != k) d = cd_mul(d, (cd){ z[k].re - z[j].re, z[k].im - z[j].im });
            cd step = cd_div(p, d);
            z[k].re -= step.re; z[k].im -= step.im;
            moved += fabs(step.re) + fabs(step.im);
        }
        if(moved < 1e-15) break;
    }
    bool all = true;
    for(int k = 0; k < n; k++) {
        cx a = snap_part(z[k].re), b = snap_part(z[k].im), x = 0;
        if(a && b) {
            x = c_complex(a, b);
            cx chk = cas_simplify(cas_expand(cas_subst(f, s, x)));
            if(cas_error || !c_is(chk, 0)) { cas_error = e0; x = 0; }
        }
        if(!x) { x = flt_root(z[k].re, z[k].im); all = false; }
        out[k] = x;
    }
    cas_work(all ? "Every root found numerically, then checked exactly" : "Roots found numerically (decimals)", 0);
    return c_list(out, n);
}


/* UX3: how many non-real roots a polynomial with real number coefficients has (degree 2 to 12;
   Durand-Kerner, a root counts as non-real when its imaginary part is clearly not 0); -1: not one */
int cas_complex_count(cx eq, int s)
{
    cx f = c_type(eq) == C_REL ? c_sub(c_arg(eq, 0), c_arg(eq, 1)) : eq;
    for(int q = 0; q < S_COUNT; q++) if(q != s && q != S_PI && q != S_E && !c_free_of(f, q)) return -1;
    int e0 = cas_error;
    cx co[13];
    int n = cas_poly(cas_expand(f), s, co, 12);
    if(cas_error || n < 2) { cas_error = e0; return -1; }
    cd c[13], z[12];
    for(int k = 0; k <= n; k++) { c[k] = (cd){ cas_eval(co[k], NULL), 0 }; if(!isfinite(c[k].re)) return -1; }
    for(int k = 0; k <= n; k++) c[k] = cd_div(c[k], (cd){ cas_eval(co[n], NULL), 0 });
    z[0] = (cd){ 1, 0 };
    for(int k = 1; k < n; k++) z[k] = cd_mul(z[k - 1], (cd){ 0.4, 0.9 });
    for(int it = 0; it < 800; it++) {
        double moved = 0;
        for(int k = 0; k < n; k++) {
            cd p = { 1, 0 };
            for(int j = n - 1; j >= 0; j--) { p = cd_mul(p, z[k]); p.re += c[j].re; p.im += c[j].im; }
            cd d = { 1, 0 };
            for(int j = 0; j < n; j++) if(j != k) d = cd_mul(d, (cd){ z[k].re - z[j].re, z[k].im - z[j].im });
            if(d.re == 0 && d.im == 0) continue;
            cd st = cd_div(p, d);
            z[k].re -= st.re; z[k].im -= st.im;
            moved += fabs(st.re) + fabs(st.im);
        }
        if(moved < 1e-15) break;
    }
    int nc = 0;
    for(int k = 0; k < n; k++) if(fabs(z[k].im) > 1e-4 * (1 + fabs(z[k].re))) nc++;
    return nc;
}
