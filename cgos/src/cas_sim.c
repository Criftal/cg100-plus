/* CG100+ symbolic core, part 6: simultaneous equations (K2).
   cas_simult(eqs, n, &status): unknowns are the letters in the equations
   (x, y, z first). Linear systems: exact elimination (status 1 = infinitely
   many, 2 = none). Otherwise one equation linear in some unknown gives it in
   terms of the rest, which goes into the others (A-level "one linear, one
   quadratic"); real solutions only. Result: {x=1,y=2} or a list of those. */
#include "cas.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define MAXV 3

/* PFIX4: a with sym replaced by w, nothing simplified: x^2 (4/x) + 4(4/x)^3 = 8x, the line before tidying */
cx cas_subst_raw(cx a, int sym, cx w)
{
    if(c_type(a) == C_SYM && c_kind(a) == sym) return w;
    int n = c_n(a);
    if(c_free_of(a, sym) || n == 0) return a;
    if(n > 16) return cas_subst(a, sym, w);
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = cas_subst_raw(c_arg(a, i), sym, w);
    switch(c_type(a)) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    default: return c_raw(c_type(a), v, n);
    }
}

/* PFIX4: the top of a as one fraction (factors with a negative power left out), expanded */
cx cas_top(cx a)
{
    a = cas_together(a);
    if(c_type(a) == C_POW && c_type(c_arg(a, 1)) == C_NUM && c_float(c_arg(a, 1)) < 0) return c_int(1);
    if(c_type(a) != C_MUL) return cas_expand(a);
    cx t = c_int(1);
    for(int i = 0; i < c_n(a); i++) {
        cx f = c_arg(a, i);
        if(c_type(f) == C_POW && c_type(c_arg(f, 1)) == C_NUM && c_float(c_arg(f, 1)) < 0) continue;
        t = c_mul(t, f);
    }
    return cas_expand(t);
}

/* PFIX4: P = 0 as a student writes it: x^4 = 64 when it has two terms, else P = 0 led by a positive term */
cx cas_poly_line(cx P, int s)
{
    cx c[13];
    int d = cas_poly(P, s, c, 12);
    if(d < 1) return c_rel(R_EQ, P, c_int(0));
    int nz = 0, k = 0;
    for(int i = 1; i <= d; i++) if(!c_is(c[i], 0)) { nz++; k = i; }
    if(nz == 1 && !c_is(c[0], 0) && c_type(c[k]) == C_NUM && c_type(c[0]) == C_NUM)
        return c_rel(R_EQ, c_powi(c_sym(s), k), c_neg(c_div(c[0], c[k])));
    if(c_type(c[d]) == C_NUM && c_float(c[d]) < 0) P = cas_expand(c_neg(P));
    return c_rel(R_EQ, P, c_int(0));
}

/* PFIX4: v = k sqrt(m) with |k| > 1 and k, m whole: k^2 m with k's sign (2 sqrt 2: 8, -2 sqrt 2: -8), else 0 */
int64_t cas_surd_whole(cx v)
{
    if(c_type(v) != C_MUL || c_n(v) != 2) return 0;
    cx k = c_arg(v, 0), r = c_arg(v, 1);
    int64_t kv, m, p, q;
    if(!c_integer(k, &kv) || kv == 1 || kv == -1 || kv == 0) return 0;
    if(c_type(r) != C_POW || !c_integer(c_arg(r, 0), &m) || !c_rational(c_arg(r, 1), &p, &q) || p != 1 || q != 2) return 0;
    if(kv > 3000000 || kv < -3000000 || m > 1000000) return 0;
    return (kv < 0 ? -1 : 1) * kv * kv * m;
}

/* PFIX4: the real roots on one Working line, then each surd's other form (2 sqrt 2 = sqrt 8) */
static void roots_lines(cx roots, int s)
{
    cx re[CAS_WORK_REFS];
    int n = 0;
    for(int k = 0; k < c_n(roots) && n < 6; k++) if(c_free_of(c_arg(roots, k), S_I)) re[n++] = c_arg(roots, k);
    if(!n) { cas_work("No real roots", 0); return; }
    char t[100];
    int k = 0;
    for(int i = 0; i < n; i++) {
        k += snprintf(t + k, sizeof t - k, i ? " or %c = " : "%c = ", s == S_X ? 'x' : s < 26 ? 'A' + s : '?');
        t[k++] = 6; t[k++] = (char)('0' + i); t[k] = 0;
    }
    cas_work_text("Solve:", t, re, n);
    int64_t done[6];
    int nd = 0;
    for(int i = 0; i < n; i++) {
        int64_t w = cas_surd_whole(re[i]);
        if(w < 0) w = -w;
        bool seen = !w;
        for(int j = 0; j < nd; j++) if(done[j] == w) seen = true;
        if(seen) continue;
        done[nd++] = w;
        cx a = c_type(c_arg(re[i], 0)) == C_NUM && c_float(c_arg(re[i], 0)) < 0 ? c_neg(re[i]) : re[i];
        snprintf(t, sizeof t, "\x06" "0 = \x05%lld\x03", (long long)w);
        cas_work_text("", t, &a, 1);
    }
}

static int unknowns(cx const *f, int n, int *v)
{
    static int const order[] = { S_X, 24, 25, 23, S_THETA, S_R };   /* x, Y, Z, X, theta, r */
    int nv = 0;
    for(unsigned k = 0; k < sizeof order / sizeof *order && nv < MAXV; k++)
        for(int i = 0; i < n; i++) if(!c_free_of(f[i], order[k])) { v[nv++] = order[k]; break; }
    for(int s = 0; s < 26 && nv < MAXV; s++) {
        bool have = false;
        for(int k = 0; k < nv; k++) if(v[k] == s) have = true;
        if(have) continue;
        for(int i = 0; i < n; i++) if(!c_free_of(f[i], s)) { v[nv++] = s; break; }
    }
    return nv;
}

static bool linear_in_all(cx f, int const *v, int nv, cx *coef, cx *rest)
{
    cx g = cas_expand(f);
    for(int j = 0; j < nv; j++) {
        cx c[2];
        int d = cas_poly(g, v[j], c, 1);
        if(d < 0) return false;
        coef[j] = d == 1 ? c[1] : c_int(0);
        for(int k = 0; k < nv; k++) if(!c_free_of(coef[j], v[k])) return false;
    }
    cx r = g;
    for(int j = 0; j < nv; j++) r = cas_subst(r, v[j], c_int(0));
    *rest = r;
    return true;
}

static cx assign(int const *v, cx const *val, int nv)
{
    cx e[MAXV];
    for(int j = 0; j < nv; j++) e[j] = c_rel(R_EQ, c_sym(v[j]), val[j]);
    return c_list(e, nv);
}

cx cas_simult(cx const *eqs, int n, int *status)
{
    cx f[MAXV];
    *status = 0;
    if(n < 2 || n > MAXV) return 0;
    for(int i = 0; i < n; i++)
        f[i] = c_type(eqs[i]) == C_REL ? (c_kind(eqs[i]) == R_EQ ? c_sub(c_arg(eqs[i], 0), c_arg(eqs[i], 1)) : 0) : eqs[i];
    for(int i = 0; i < n; i++) if(!f[i]) return 0;
    int v[MAXV], nv = unknowns(f, n, v);
    if(nv != n) return 0;
    /* linear: M x = b */
    cx M[MAXV][MAXV + 1];
    bool lin = true;
    for(int i = 0; i < n && lin; i++) {
        cx r;
        lin = linear_in_all(f[i], v, nv, M[i], &r);
        if(lin) M[i][nv] = c_neg(r);
    }
    if(lin) {
        int row = 0, piv[MAXV];
        for(int c = 0; c < nv && row < n; c++) {
            int p = -1;
            for(int r = row; r < n; r++) if(!c_is(M[r][c], 0)) { p = r; break; }
            if(p < 0) continue;
            for(int k = 0; k <= nv; k++) { cx t = M[p][k]; M[p][k] = M[row][k]; M[row][k] = t; }
            cx pv = M[row][c];
            for(int k = 0; k <= nv; k++) M[row][k] = c_div(M[row][k], pv);
            for(int r = 0; r < n; r++)
                if(r != row && !c_is(M[r][c], 0)) {
                    cx m = M[r][c];
                    for(int k = 0; k <= nv; k++) M[r][k] = c_sub(M[r][k], c_mul(m, M[row][k]));
                }
            piv[row++] = c;
        }
        if(cas_error) return 0;
        cas_work("Linear: eliminate one unknown at a time", 0);
        for(int r = row; r < n; r++) if(!c_is(cas_simplify(M[r][nv]), 0)) { cas_work("Left with 0 = a non-zero number", 0); *status = 2; return c_list(NULL, 0); }
        if(row < nv) cas_work("An equation cancels to 0 = 0", 0);
        if(row < nv) { *status = 1; return c_list(NULL, 0); }
        cx val[MAXV];
        for(int r = 0; r < row; r++) val[piv[r]] = cas_simplify(M[r][nv]);
        return assign(v, val, nv);
    }
    if(n != 2) return 0;
    /* substitution: an equation linear in one unknown with a number in front */
    for(int i = 0; i < 2; i++)
        for(int j = 0; j < 2; j++) {
            cx c[2], g = cas_expand(f[i]);
            if(cas_poly(g, v[j], c, 1) != 1 || c_type(c[1]) != C_NUM) continue;
            int o = v[1 - j];
            cx expr = c_neg(c_div(c[0], c[1]));                    /* v[j] = expr(o) */
            cx other = cas_subst(f[1 - i], v[j], expr);
            int e0 = cas_error;
            cx roots = cas_solve(other, o);
            if(cas_error || !roots) { cas_error = e0; return 0; }
            cas_work(i ? "From equation 2:" : "From equation 1:", c_rel(R_EQ, c_sym(v[j]), expr));
            {   /* PFIX4: the other equation with it put in, as written; then as a polynomial (x^4 = 64); the real roots */
                cx e = eqs[1 - i];
                cas_work("Substitute:", c_type(e) == C_REL ? c_rel(R_EQ, cas_subst_raw(c_arg(e, 0), v[j], expr), cas_subst_raw(c_arg(e, 1), v[j], expr))
                                                           : c_rel(R_EQ, cas_subst_raw(e, v[j], expr), c_int(0)));
                cx top = cas_top(other);
                if(!cas_error && cas_poly(top, o, (cx[13]){ 0 }, 12) >= 1) cas_work("So", cas_poly_line(top, o));
                else cas_work("So", c_rel(R_EQ, cas_together(cas_expand(other)), c_int(0)));
                cas_error = e0;
            }
            roots_lines(roots, o);
            cx sols[16];
            int ns = 0;
            for(int k = 0; k < c_n(roots) && ns < 16; k++) {
                cx ro = c_arg(roots, k);
                if(!c_free_of(ro, S_I)) continue;
                cx val[2];
                val[1 - j] = ro;
                val[j] = cas_simplify(cas_subst(expr, o, ro));
                sols[ns++] = assign(v, val, 2);
            }
            if(ns == 0) { *status = 2; return c_list(NULL, 0); }
            for(int a = 1; a < ns; a++) {                          /* in order of the first unknown */
                cx t = sols[a]; double tv = cas_eval(c_arg(c_arg(t, 0), 1), NULL); int b = a;
                while(b > 0 && cas_eval(c_arg(c_arg(sols[b - 1], 0), 1), NULL) > tv) { sols[b] = sols[b - 1]; b--; }
                sols[b] = t;
            }
            return ns == 1 ? sols[0] : c_list(sols, ns);
        }
    return 0;
}
