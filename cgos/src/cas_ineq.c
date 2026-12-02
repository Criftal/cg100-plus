/* CG100+ symbolic core, part 5: inequalities (K2). The critical values are
   the exact real roots of the top and the bottom (cas_solve); the sign of
   lhs - rhs is tested between them, and the pieces where the relation holds
   are written A-level style: {x<-2, x>3}, {-2<x<3}, {-2<=x<=3}. A piece whose
   test points disagree (a domain edge cas_solve cannot see) is refused. */
#include "cas.h"
#include <math.h>
#include <stddef.h>

#define MAXC 24

static double val(cx f, int s, double t)
{
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[s] = t;
    return cas_eval(f, sv);
}

/* numerator and denominator: factors with negative whole exponents go down */
static void split(cx a, cx *nu, cx *de)
{
    cx nv[32], dv[32];
    int nn = 0, nd = 0, n = c_type(a) == C_MUL ? c_n(a) : 1;
    for(int i = 0; i < n && i < 32; i++) {
        cx t = c_type(a) == C_MUL ? c_arg(a, i) : a;
        int64_t k;
        if(c_type(t) == C_POW && c_integer(c_arg(t, 1), &k) && k < 0) dv[nd++] = c_powi(c_arg(t, 0), (int)-k);
        else nv[nn++] = t;
    }
    *nu = c_prod(nv, nn);
    *de = c_prod(dv, nd);
}

static bool edge_pass;
static int roots(cx f, int s, cx *out, int n, bool *top, bool is_top)
{
    if(c_free_of(f, s)) return n;
    int e0 = cas_error;
    cx r = cas_solve_turn(f, s);
    if(cas_error || !r) { cas_error = e0; r = cas_solve_numeric(f, s); }     /* CQ1: |x|, mixed equations: by sign changes */
    if(cas_error || !r) { cas_error = e0; return -1; }
    for(int i = 0; i < c_n(r) && n < MAXC; i++) {
        cx v = c_arg(r, i);
        if(!c_free_of(v, S_I) || !isfinite(cas_eval(v, NULL))) continue;
        double x = cas_eval(v, NULL);
        bool dup = false;
        for(int j = 0; j < n; j++) if(fabs(cas_eval(out[j], NULL) - x) < 1e-12 * (1 + fabs(x))) { dup = true; if(!is_top && !edge_pass) top[j] = false; }
        if(!dup) { top[n] = is_top; out[n++] = v; }
    }
    return n;
}

static bool holds(int kind, double v)
{
    if(v != v) return false;
    if(!isfinite(v)) v = v > 0 ? 1 : -1;        /* CQ1: e^1000 is still positive */
    switch(kind) {
    case R_LT: return v < 0;
    case R_GT: return v > 0;
    case R_LE: return v <= 0;
    case R_GE: return v >= 0;
    case R_NE: return v != 0;
    }
    return false;
}

/* domain edges: where the inside of a root (non-whole power) or ln is 0 */
static int edges(cx a, int s, cx *out, int n, bool *top, int *kind_edge)
{
    if(c_free_of(a, s)) return n;
    cx inside = 0;
    int64_t p, q;
    if(c_type(a) == C_POW && c_rational(c_arg(a, 1), &p, &q) && q != 1) inside = c_arg(a, 0);
    if(c_type(a) == C_FN && c_kind(a) == F_LN) inside = c_arg(a, 0);
    if(inside) {
        int before = n;
        n = roots(inside, s, out, n, top, false);
        if(n < 0) return -1;
        for(int i = before; i < n; i++) kind_edge[i] = 1;
    }
    for(int i = 0; i < c_n(a) && n >= 0; i++) n = edges(c_arg(a, i), s, out, n, top, kind_edge);
    return n;
}

/* CQ1: where a tan jumps (its cos is 0): critical values that are never included */
static int tan_jumps(cx a, int s, cx *out, int n, bool *top)
{
    if(n < 0 || c_free_of(a, s)) return n;
    if(c_type(a) == C_FN && c_kind(a) == F_TAN) n = roots(c_fn(F_COS, c_arg(a, 0)), s, out, n, top, false);
    for(int i = 0; i < c_n(a) && n >= 0; i++) n = tan_jumps(c_arg(a, i), s, out, n, top);
    return n;
}

cx cas_solve_ineq(cx rel, int s, bool *all)
{
    int kind = c_kind(rel);
    cx f = c_sub(c_arg(rel, 0), c_arg(rel, 1)), nu, de;
    split(cas_together(f), &nu, &de);
    cx crit[MAXC];
    bool top[MAXC];
    int edge[MAXC] = { 0 };
    /* CQ1: the unknown inside sin/cos/tan: one turn from 0, as solve( does for the equation */
    bool turn = cas_has_trig(f, s);
    for(int q = 0; q < S_PI; q++) if(q != s && !c_free_of(f, q)) turn = false;
    int e1 = cas_error;
    cx nz = cas_drop_never0(nu, s);                /* UX3: e^x(x-1): only x-1 gives critical values */
    if(cas_error || !nz) { cas_error = e1; nz = nu; }
    int n = roots(nz, s, crit, 0, top, true);
    if(n >= 0) n = roots(de, s, crit, n, top, false);
    edge_pass = true;
    if(n >= 0) n = edges(f, s, crit, n, top, edge);
    if(n >= 0 && turn) {
        n = tan_jumps(f, s, crit, n, top);
        cx end[2] = { c_int(0), c_mul(c_int(2), cas_trig_half()) };
        for(int e = 0; e < 2 && n >= 0 && n < MAXC; e++) {
            double x = cas_eval(end[e], NULL);
            bool dup = false;
            for(int j = 0; j < n; j++) if(fabs(cas_eval(crit[j], NULL) - x) < 1e-9) dup = true;
            if(!dup) { crit[n] = end[e]; top[n] = false; edge[n] = 1; n++; }
        }
        f = cas_trig_radians(f);                 /* values: the functions take radians */
    }
    edge_pass = false;
    if(n < 0) return 0;
    double x[MAXC];
    for(int i = 0; i < n; i++) x[i] = cas_eval(crit[i], NULL);
    for(int i = 1; i < n; i++) {                   /* sort */
        cx c = crit[i]; double v = x[i]; bool t = top[i]; int j = i, ed = edge[i];
        while(j > 0 && x[j - 1] > v) { crit[j] = crit[j - 1]; x[j] = x[j - 1]; top[j] = top[j - 1]; edge[j] = edge[j - 1]; j--; }
        crit[j] = c; x[j] = v; top[j] = t; edge[j] = ed;
    }
    /* interval k = (x[k-1], x[k]), k = 0..n (open ends at infinity) */
    bool in[MAXC + 1], at[MAXC], outside[MAXC + 1];
    for(int k = 0; k <= n; k++) {
        outside[k] = false;
        double lo = k ? x[k - 1] : (n ? x[0] - 1000 : -1000), hi = k < n ? x[k] : (n ? x[n - 1] + 1000 : 1000);
        static double const fr[] = { 0.5, 0.0001, 0.9999, 0.25, 0.75, 0.01, 0.99 };
        int yes = 0, no = 0, undef = 0, zero = 0;
        for(int i = 0; i < 7; i++) {
            double t = (k == 0 && n) ? hi - (hi - lo) * fr[i] * fr[i] : lo + (hi - lo) * (k == n && n ? fr[i] * fr[i] : fr[i]);
            double v = val(f, s, t);
            if(v == 0) { zero++; continue; }      /* UX3: no root inside the piece: e^-1000 underflowed */
            if(v != v) { undef++; continue; }     /* UX3: not real there, or inf - inf (e^1000 overflowed) */
            if(holds(kind, v)) yes++; else no++;
        }
        if(!yes && !no) { if(!undef && holds(kind, 0)) yes++; else no++; }
        outside[k] = undef && undef == 7 - zero;                   /* UX3: not in the domain (x<0 for ln x): left out of the table */
        if(turn && (k == 0 || k == n)) { in[k] = false; continue; }     /* outside the turn */
        if(yes && no) { cas_error = CAS_MATH; return 0; }
        in[k] = yes > 0;
    }
    if(turn) cas_work("One turn:", c_rel(R_LE, c_rel(R_LE, c_int(0), c_sym(s)), c_mul(c_int(2), cas_trig_half())));
    cas_work("Critical values:", c_list(crit, n));
    for(int k = 0; k <= n; k++) {
        if(turn && (k == 0 || k == n)) continue;
        if(outside[k]) continue;
        cx piece = (k == 0 && n) ? c_rel(R_LT, c_sym(s), crit[0]) : (k == n && n) ? c_rel(R_GT, c_sym(s), crit[n - 1])
                 : n ? c_rel(R_LT, c_rel(R_LT, crit[k - 1], c_sym(s)), crit[k]) : c_sym(s);
        cas_work(in[k] ? "Holds:" : "Fails:", piece);
    }
    for(int i = 0; i < n; i++) {
        at[i] = top[i] && (kind == R_LE || kind == R_GE);
        if(edge[i] && !top[i]) at[i] = isfinite(val(f, s, x[i])) && holds(kind, val(f, s, x[i]));    /* a domain edge: as it is there */
    }
    if(kind == R_NE) for(int i = 0; i < n; i++) at[i] = false;
    /* pieces: runs of intervals joined through included critical values */
    cx out[MAXC + 1];
    int no = 0;
    *all = false;
    for(int k = 0; k <= n; ) {
        if(!in[k]) {
            if(k < n && at[k] && !(k + 1 <= n && in[k + 1])) {   /* an isolated point: x = c */
                out[no++] = c_rel(R_EQ, c_sym(s), crit[k]);
            }
            k++;
            continue;
        }
        int j = k;
        while(j < n && at[j] && in[j + 1]) j++;
        /* run from interval k to interval j */
        bool left_inf = k == 0, right_inf = j == n;
        if(left_inf && right_inf) { *all = true; return c_list(out, 0); }
        bool lc = !left_inf && at[k - 1], rc = !right_inf && at[j];
        if(left_inf) out[no++] = c_rel(rc ? R_LE : R_LT, c_sym(s), crit[j]);
        else if(right_inf) out[no++] = c_rel(lc ? R_GE : R_GT, c_sym(s), crit[k - 1]);
        else out[no++] = c_rel(rc ? R_LE : R_LT, c_rel(lc ? R_LE : R_LT, crit[k - 1], c_sym(s)), crit[j]);
        k = j + 1;
    }
    return c_list(out, no);
}
