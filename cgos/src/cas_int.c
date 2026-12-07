/* CG100+ symbolic core, part 3: integration (K2). Built on cas.h only.
   cas_integrate(f, s) tries, in order: the table of standard integrals (inner
   argument a*s+b, quadratics by completing the square), sums and constant
   factors, substitution u = g(s) when f / g' is a function of g alone,
   expanding, trig identities (sin^2, cos^2, tan^2, sin.cos products), partial
   fractions, integration by parts (repeated), e^(ax).sin(bx). Every answer is
   checked: its derivative must equal f at several points, or it is refused. */
#include "cas.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define ZERO c_int(0)
#define ONE c_int(1)
#define TMP S_K3                   /* the substitution variable */
#define MAXDEPTH 7

static int depth;
static bool wlog;                  /* the next method found is logged (only the outermost one) */
#define USYM c_sym(20)             /* the substitution variable as shown: U */
static char const *method;         /* the first method used (for the working) */
char const *cas_int_method(void) { return method; }

static cx integ(cx f, int s);
static cx cq_more(cx f, int s);    /* CQ1: sqrt of a quadratic, even powers, sec^2 by parts, U = e^x */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* u = a*s + b with a != 0 (a, b free of s) */
static bool linear(cx u, int s, cx *a)
{
    cx c[2];
    if(c_free_of(u, s)) return false;
    if(cas_poly(u, s, c, 1) != 1) return false;
    *a = c[1];
    return true;
}

static bool is_sym(cx a, int s) { return c_type(a) == C_SYM && c_kind(a) == s; }
static bool is_fn(cx a, int f) { return c_type(a) == C_FN && c_kind(a) == f; }
static bool num(cx a, double *v) { if(c_type(a) != C_NUM) return false; *v = c_float(a); return true; }

static cx rebuild(cx a, cx const *v)
{
    switch(c_type(a)) {
    case C_ADD: return c_sum(v, c_n(a));
    case C_MUL: return c_prod(v, c_n(a));
    case C_POW: return c_pow(v[0], v[1]);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, c_n(a));
    }
    return a;
}

/* every copy of the subtree u in a becomes w */
static cx replace(cx a, cx u, cx w)
{
    if(!c_cmp(a, u)) return w;
    int n = c_n(a);
    if(!n) return a;
    cx v[n];
    bool ch = false;
    for(int i = 0; i < n; i++) { v[i] = replace(c_arg(a, i), u, w); if(v[i] != c_arg(a, i)) ch = true; }
    return ch ? rebuild(a, v) : a;
}

static cx ln_abs(cx u) { return c_fn(F_LN, c_fn(F_ABS, u)); }

//--- The table -----------------------------------------------------------------------------

/* b = p X^2 + K with X = s + h: integrals of b^-1 and b^-1/2 */
static cx quad_table(cx b, cx e, int s)
{
    cx c[3];
    if(cas_poly(b, s, c, 2) != 2) return 0;
    double pv, qv, rv;
    if(!num(c[2], &pv) || !num(c[0], &rv)) return 0;
    if(!num(c[1], &qv) && !c_is(c[1], 0)) return 0;
    cx p = c[2], X = c_add(c_sym(s), c_div(c[1], c_mul(c_int(2), p)));
    cx K = c_sub(c[0], c_div(c_mul(c[1], c[1]), c_mul(c_int(4), p)));
    double kv = c_float(K);
    if(c_type(K) != C_NUM) return 0;
    if(c_is(e, -1)) {
        if(kv == 0) return c_neg(c_pow(c_mul(p, X), c_int(-1)));
        if(pv * kv > 0)                         /* 1/sqrt(pK) atan(X sqrt(p/K)) */
            return c_mul(c_pow(c_sqrt(c_mul(p, K)), c_int(-1)), c_fn(F_ATAN, c_mul(X, c_sqrt(c_div(p, K)))));
        if(pv < 0) { p = c_neg(p); K = c_neg(K); }
        cx sp = c_sqrt(p), sk = c_sqrt(c_neg(K));
        cx r = c_mul(c_pow(c_mul(c_int(2), c_mul(sp, sk)), c_int(-1)),
                     ln_abs(c_div(c_sub(c_mul(sp, X), sk), c_add(c_mul(sp, X), sk))));
        return pv < 0 ? c_neg(r) : r;
    }
    if(c_cmp(e, c_rat(-1, 2))) return 0;
    if(pv > 0 && kv > 0) return c_div(c_fn(F_ASINH, c_mul(X, c_sqrt(c_div(p, K)))), c_sqrt(p));
    if(pv > 0 && kv < 0) return c_div(c_fn(F_ACOSH, c_mul(X, c_sqrt(c_div(p, c_neg(K))))), c_sqrt(p));
    if(pv < 0 && kv > 0) return c_div(c_fn(F_ASIN, c_mul(X, c_sqrt(c_div(c_neg(p), K)))), c_sqrt(c_neg(p)));
    return 0;
}

static cx table(cx f, int s)
{
    cx a;
    if(c_free_of(f, s)) return c_mul(f, c_sym(s));
    if(is_sym(f, s)) return c_mul(c_rat(1, 2), c_powi(f, 2));
    if(c_type(f) == C_POW) {
        cx b = c_arg(f, 0), e = c_arg(f, 1);
        if(c_free_of(e, s) && linear(b, s, &a)) {
            if(c_is(e, -1)) return c_div(ln_abs(b), a);
            cx e1 = c_add(e, ONE);
            return c_div(c_pow(b, e1), c_mul(e1, a));
        }
        if(c_free_of(b, s) && linear(e, s, &a)) {
            if(is_sym(b, S_E)) return c_div(f, a);
            return c_div(f, c_mul(a, c_fn(F_LN, b)));
        }
        if(c_is(e, -2) && c_type(b) == C_FN && linear(c_arg(b, 0), s, &a)) {
            cx u = c_arg(b, 0);
            if(is_fn(b, F_COS)) return c_div(c_fn(F_TAN, u), a);
            if(is_fn(b, F_SIN)) return c_neg(c_div(c_fn(F_COS, u), c_mul(a, c_fn(F_SIN, u))));
            if(is_fn(b, F_COSH)) return c_div(c_fn(F_TANH, u), a);
        }
        if(c_is(e, -1) && is_fn(b, F_COS) && linear(c_arg(b, 0), s, &a)) {   /* sec u = ln|sec u + tan u| */
            cx u = c_arg(b, 0);
            return c_div(ln_abs(c_add(f, c_fn(F_TAN, u))), a);
        }
        if(c_is(e, -1) && is_fn(b, F_SIN) && linear(c_arg(b, 0), s, &a)) {   /* cosec u = -ln|cosec u + cot u| */
            cx u = c_arg(b, 0);
            return c_neg(c_div(ln_abs(c_add(f, c_div(c_fn(F_COS, u), c_fn(F_SIN, u)))), a));
        }
        if(c_is(e, -1) && c_type(b) == C_ADD && c_n(b) == 2) {     /* 1/(1 +- cos u) by the half angle */
            for(int sg = 1; sg >= -1; sg -= 2) {
                cx cu = c_arg(b, 0) == ONE ? c_arg(b, 1) : c_arg(b, 0), u, half;
                if(sg < 0) cu = c_neg(cu);
                if(!is_fn(cu, F_COS) || !linear(c_arg(cu, 0), s, &a)) continue;
                if(c_cmp(b, c_add(ONE, sg > 0 ? cu : c_neg(cu)))) continue;
                u = c_arg(cu, 0); half = c_mul(c_rat(1, 2), u);
                if(sg > 0) return c_div(c_fn(F_TAN, half), a);
                return c_neg(c_div(c_fn(F_COS, half), c_mul(a, c_fn(F_SIN, half))));
            }
        }
        if(c_free_of(e, s)) return quad_table(b, e, s);
        return 0;
    }
    if(c_type(f) == C_FN && linear(c_arg(f, 0), s, &a)) {
        cx u = c_arg(f, 0);
        switch(c_kind(f)) {
        case F_SIN: return c_neg(c_div(c_fn(F_COS, u), a));
        case F_COS: return c_div(c_fn(F_SIN, u), a);
        case F_TAN: return c_neg(c_div(ln_abs(c_fn(F_COS, u)), a));
        case F_SINH: return c_div(c_fn(F_COSH, u), a);
        case F_COSH: return c_div(c_fn(F_SINH, u), a);
        case F_TANH: return c_div(c_fn(F_LN, c_fn(F_COSH, u)), a);
        case F_LN: return c_div(c_sub(c_mul(u, f), u), a);
        }
        return 0;
    }
    if(c_type(f) == C_MUL && c_n(f) == 2) {      /* sec u tan u, cosh/sinh pairs are left to substitution */
        cx x = c_arg(f, 0), y = c_arg(f, 1);
        if(is_fn(x, F_TAN)) { cx t = x; x = y; y = t; }
        if(is_fn(y, F_TAN) && c_type(x) == C_POW && c_is(c_arg(x, 1), -1) && is_fn(c_arg(x, 0), F_COS)
           && !c_cmp(c_arg(c_arg(x, 0), 0), c_arg(y, 0)) && linear(c_arg(y, 0), s, &a))
            return c_div(x, a);
    }
    return 0;
}

//--- Helpers for the methods ---------------------------------------------------------------

/* try a method: errors it raises on the way (ln of a negative number...) just mean "no" */
#define TRY(expr) do { int e0_ = cas_error; cx r_ = (expr); if(cas_error) { cas_error = e0_; r_ = 0; } \
                       if(r_) return r_; } while(0)

static int collect(cx a, int s, cx *out, int n, int max)
{
    if(c_free_of(a, s) || is_sym(a, s) || n >= max) return n;
    bool dup = false;
    for(int i = 0; i < n; i++) if(!c_cmp(out[i], a)) dup = true;
    cx lc;
    if(!dup && !linear(a, s, &lc)) out[n++] = a;
    for(int i = 0; i < c_n(a); i++) n = collect(c_arg(a, i), s, out, n, max);
    return n;
}

static cx by_substitution(cx f, int s)
{
    cx cand[24];
    int n = collect(f, s, cand, 0, 24);
    for(int i = 0; i < n; i++) {
        cx u = cand[i];
        if(!c_cmp(u, f)) continue;
        cx du = cas_diff(u, s);
        if(c_is(du, 0)) continue;
        for(int pass = 0; pass < 2; pass++) {
            int e0 = cas_error;
            cx q = c_div(f, du);
            if(pass) q = cas_simplify(q);
            cx r = replace(q, u, c_sym(TMP));
            if(cas_error) { cas_error = e0; continue; }
            if(!c_free_of(r, s)) continue;
            bool me = wlog;
            wlog = false;
            cx F = integ(r, TMP);
            if(cas_error) { cas_error = e0; wlog = me; continue; }
            if(F) {
                if(me) {
                    cas_work("Substitution: U=", u);
                    cas_work("dU/dx=", du);
                    cas_work("Integral in U:", cas_subst(r, TMP, USYM));
                    cas_work("Integrated:", cas_subst(F, TMP, USYM));
                }
                return cas_subst(F, TMP, u);
            }
            wlog = me;
        }
    }
    return 0;
}

static cx linear_root_sub(cx f, int s, int k, cx const *cand0)
{
    (void)k; (void)cand0;
    /* find a power b^e with b linear, e not a whole number */
    cx stack[64];
    int sp = 0;
    stack[sp++] = f;
    while(sp) {
        cx a = stack[--sp], c;
        if(c_type(a) == C_POW && linear(c_arg(a, 0), s, &c) && c_type(c_arg(a, 1)) == C_NUM) {
            int64_t p, q;
            c_rational(c_arg(a, 1), &p, &q);
            if(q != 1) {
                cx b = c_arg(a, 0), coef[2];
                cas_poly(b, s, coef, 1);
                cx back = c_div(c_sub(c_sym(TMP), coef[0]), coef[1]);           /* s in terms of u */
                cx g = cas_expand(c_div(cas_subst(replace(f, b, c_sym(TMP)), s, back), coef[1]));
                if(!c_free_of(g, s)) return 0;
                bool me = wlog;
                wlog = false;
                cx F = integ(g, TMP);
                if(F && me) {
                    cas_work("Substitution: U=", b);
                    cas_work("Integral in U:", cas_subst(g, TMP, USYM));
                    cas_work("Integrated:", cas_subst(F, TMP, USYM));
                }
                if(!F) wlog = me;
                return F ? cas_subst(F, TMP, b) : 0;
            }
        }
        for(int i = 0; i < c_n(a) && sp < 64; i++) stack[sp++] = c_arg(a, i);
    }
    return 0;
}

/* sin^2 u, cos^2 u, tan^2 u and products of sin/cos of linear arguments */
static cx trig_rewrite(cx a, int s, bool *ch)
{
    cx l;
    if(c_type(a) == C_POW && c_is(c_arg(a, 1), 2) && c_type(c_arg(a, 0)) == C_FN && linear(c_arg(c_arg(a, 0), 0), s, &l)) {
        cx u = c_arg(c_arg(a, 0), 0), c2 = c_fn(F_COS, c_mul(c_int(2), u));
        switch(c_kind(c_arg(a, 0))) {
        case F_SIN: *ch = true; return c_mul(c_rat(1, 2), c_sub(ONE, c2));
        case F_COS: *ch = true; return c_mul(c_rat(1, 2), c_add(ONE, c2));
        case F_TAN: *ch = true; return c_sub(c_pow(c_fn(F_COS, u), c_int(-2)), ONE);
        }
    }
    int64_t k;
    if(c_type(a) == C_POW && c_integer(c_arg(a, 1), &k) && k >= 3 && k % 2 && (is_fn(c_arg(a, 0), F_SIN) || is_fn(c_arg(a, 0), F_COS))
       && linear(c_arg(c_arg(a, 0), 0), s, &l)) {
        /* odd powers: sin^(2j+1) u = sin u (1 - cos^2 u)^j, ready for u = cos */
        cx b = c_arg(a, 0), u = c_arg(b, 0), o = c_fn(is_fn(b, F_SIN) ? F_COS : F_SIN, u);
        *ch = true;
        return c_mul(b, c_powi(c_sub(ONE, c_powi(o, 2)), (int)(k / 2)));
    }
    if(c_type(a) == C_MUL) {
        int n = c_n(a), t1 = -1, t2 = -1;
        for(int i = 0; i < n; i++) {
            cx x = c_arg(a, i);
            if((is_fn(x, F_SIN) || is_fn(x, F_COS)) && linear(c_arg(x, 0), s, &l)) { if(t1 < 0) t1 = i; else if(t2 < 0) t2 = i; }
        }
        if(t1 >= 0 && t2 >= 0) {
            cx x = c_arg(a, t1), y = c_arg(a, t2), A = c_arg(x, 0), B = c_arg(y, 0), r;
            if(is_fn(x, F_COS) && is_fn(y, F_SIN)) { cx t = x; x = y; y = t; A = c_arg(x, 0); B = c_arg(y, 0); }
            cx sum = c_add(A, B), dif = c_sub(A, B);
            if(is_fn(x, F_SIN) && is_fn(y, F_COS)) r = c_add(c_fn(F_SIN, sum), c_fn(F_SIN, dif));
            else if(is_fn(x, F_SIN)) r = c_sub(c_fn(F_COS, dif), c_fn(F_COS, sum));
            else r = c_add(c_fn(F_COS, dif), c_fn(F_COS, sum));
            cx v[n];
            int o = 0;
            for(int i = 0; i < n; i++) if(i != t1 && i != t2) v[o++] = c_arg(a, i);
            v[o++] = c_mul(c_rat(1, 2), r);
            *ch = true;
            return c_prod(v, o);
        }
    }
    int n = c_n(a);
    if(!n) return a;
    cx v[n];
    bool any = false;
    for(int i = 0; i < n; i++) { bool c = false; v[i] = trig_rewrite(c_arg(a, i), s, &c); any |= c; }
    if(!any) return a;
    *ch = true;
    return rebuild(a, v);
}

/* numerator and denominator: factors with negative whole exponents go down */
static void split_frac(cx a, cx *nu, cx *de)
{
    cx nv[32], dv[32];
    int nn = 0, nd = 0, n = c_type(a) == C_MUL ? c_n(a) : 1;
    for(int i = 0; i < n && i < 32; i++) {
        cx t = c_type(a) == C_MUL ? c_arg(a, i) : a;
        int64_t k;
        if(c_type(t) == C_POW && c_integer(c_arg(t, 1), &k) && k < 0) dv[nd++] = c_powi(c_arg(t, 0), (int)-k);
        else if(c_type(t) == C_NUM) {
            int64_t p, q;
            c_rational(t, &p, &q);
            nv[nn++] = c_int(p);
            if(q != 1) dv[nd++] = c_int(q);
        }
        else nv[nn++] = t;
    }
    *nu = c_prod(nv, nn);
    *de = c_prod(dv, nd);
}

#define PFD 12
/* Partial fractions of a rational function, then each piece from the table */
static bool pf_only;               /* cas_partfrac: stop at the decomposition */
static cx by_partial_fractions(cx f, int s)
{
    cx nu, de;
    split_frac(cas_together(f), &nu, &de);
    if(c_free_of(de, s)) return 0;
    cx nc[PFD + 1], dc[PFD + 1], qc[PFD + 1];
    int dn = cas_poly(nu, s, nc, PFD), dd = cas_poly(de, s, dc, PFD);
    if(dn < 0 || dd < 1) return 0;
    cx parts[48];
    int np = 0;
    if(dn >= dd) {                                  /* polynomial part */
        for(int k = dn - dd; k >= 0; k--) {
            qc[k] = c_div(nc[k + dd], dc[dd]);
            for(int j = 0; j <= dd; j++) nc[k + j] = c_sub(nc[k + j], c_mul(qc[k], dc[j]));
            parts[np++] = c_mul(c_div(qc[k], c_int(k + 1)), c_powi(c_sym(s), k + 1));
        }
        dn = dd - 1;
    }
    for(int k = dn + 1; k < dd; k++) nc[k] = ZERO;
    cx content, fac[PFD];
    int mult[PFD];
    int nf = cas_factor_list(de, s, &content, fac, mult, PFD);
    if(nf < 1) return 0;
    /* unknowns: A/(lin)^k, (Bs+C)/(quad)^k */
    int deg[PFD], nu_ = 0;
    for(int i = 0; i < nf; i++) {
        cx t[3];
        deg[i] = cas_poly(fac[i], s, t, 2);
        if(deg[i] < 1) return 0;
        if(deg[i] == 2 && mult[i] > 1) return 0;
        nu_ += deg[i] * mult[i];
    }
    if(nu_ != dd || dd > PFD) return 0;
    cx M[PFD][PFD + 1], basis_den[PFD];
    int col = 0, cfac[PFD], cpow[PFD], cx_s[PFD];
    for(int i = 0; i < nf; i++)
        for(int k = 1; k <= mult[i]; k++)
            for(int j = deg[i] - 1; j >= 0; j--) {
                cx v[PFD + 1];
                int o = 0;
                v[o++] = content;
                for(int m = 0; m < nf; m++) {
                    int e = mult[m] - (m == i ? k : 0);
                    if(e) v[o++] = c_powi(fac[m], e);
                }
                if(j) v[o++] = c_sym(s);
                cx b[PFD + 1];
                int db = cas_poly(c_prod(v, o), s, b, PFD);
                for(int r = 0; r < dd; r++) M[r][col] = r <= db ? b[r] : ZERO;
                basis_den[col] = c_mul(content, c_powi(fac[i], k));
                cfac[col] = i; cpow[col] = k; cx_s[col] = j;
                col++;
            }
    for(int r = 0; r < dd; r++) M[r][dd] = r <= dn ? nc[r] : ZERO;
    /* Gauss-Jordan over exact numbers */
    for(int c = 0; c < dd; c++) {
        int p = -1;
        for(int r = c; r < dd; r++) if(!c_is(M[r][c], 0)) { p = r; break; }
        if(p < 0) return 0;
        if(p != c) for(int k = 0; k <= dd; k++) { cx t = M[p][k]; M[p][k] = M[c][k]; M[c][k] = t; }
        cx piv = M[c][c];
        for(int k = c; k <= dd; k++) M[c][k] = c_div(M[c][k], piv);
        for(int r = 0; r < dd; r++)
            if(r != c && !c_is(M[r][c], 0)) {
                cx m = M[r][c];
                for(int k = c; k <= dd; k++) M[r][k] = c_sub(M[r][k], c_mul(m, M[c][k]));
            }
        if(cas_error) return 0;
    }
    method = "Partial fractions";
    bool me = wlog;
    wlog = false;
    cx dec[PFD + 1 + PFD];
    int ndec = 0;
    for(int k = 0; k < np; k++) {                                       /* the polynomial part */
        cx t = cas_diff(parts[k], s);
        if(!c_is(t, 0)) dec[ndec++] = t;
    }
    for(int c = 0; c < dd; c++) {
        if(cx_s[c] && c + 1 < dd) {                  /* (B s + C)/(quadratic)^k as one fraction */
            int64_t p1, q1, p0, q0;
            cx top = c_add(c_mul(M[c][dd], c_sym(s)), M[c + 1][dd]);
            if(c_rational(M[c][dd], &p1, &q1) && c_rational(M[c + 1][dd], &p0, &q0)) {
                int64_t g = q1, h = q0;                  /* whole numbers on top: (12x+1)/(5(x^2+1)) */
                while(h) { int64_t t = g % h; g = h; h = t; }
                int64_t L = q1 / g * q0;
                top = c_add(c_mul(c_int(p1 * (L / q1)), c_sym(s)), c_int(p0 * (L / q0)));
                if(!c_is(top, 0)) {
                    cx k = c_div(c_int(1), c_mul(c_int(L), content)), q = c_powi(fac[cfac[c]], -cpow[c]);
                    dec[ndec++] = c_is(k, 1) ? c_mul(top, q) : c_raw(C_MUL, (cx[]){ k, top, q }, 3);
                }
                c++;
                continue;
            }
            if(!c_is(top, 0)) dec[ndec++] = c_div(top, basis_den[c]);
            c++;
            continue;
        }
        if(!c_is(M[c][dd], 0)) dec[ndec++] = c_div(M[c][dd], basis_den[c]);
    }
    if(pf_only) {
        wlog = me;
        cas_work("Factorise:", cas_factor(de));
        cas_work("Then match coefficients", 0);
        return ndec > 1 ? c_raw(C_ADD, dec, ndec) : dec[0];
    }
    for(int c = 0; c < dd; c++) {
        if(c_is(M[c][dd], 0)) continue;
        cx term = c_div(M[c][dd], basis_den[c]);
        if(cx_s[c]) {
            /* B s/(p s^2 + q s + r): (B/2p)(2ps + q)/(..) - (Bq/2p)/(..) */
            cx t[3];
            cas_poly(fac[cfac[c]], s, t, 2);
            cx B = c_div(M[c][dd], content), k2 = c_div(B, c_mul(c_int(2), t[2]));
            parts[np++] = c_mul(k2, c_fn(F_LN, c_fn(F_ABS, fac[cfac[c]])));
            if(!c_is(t[1], 0)) {
                cx g = integ(c_div(c_neg(c_mul(k2, t[1])), fac[cfac[c]]), s);
                if(!g) { wlog = me; return 0; }
                parts[np++] = g;
            }
            continue;
        }
        (void)cpow;
        cx g = integ(term, s);
        if(!g) { wlog = me; return 0; }
        parts[np++] = g;
    }
    if(me) cas_work("Partial fractions:", ndec > 1 ? c_raw(C_ADD, dec, ndec) : dec[0]);
    return c_sum(parts, np);
}

static bool is_poly(cx a, int s) { cx c[PFD + 1]; return !c_free_of(a, s) && cas_poly(a, s, c, PFD) >= 0; }

static cx parts_V, parts_T, parts_rest;    /* NOV2FIX2: the last by-parts (u = ln): v, u and the integral left */
static bool parts_top;                    /* NOV2FIX2: the integral was done by parts as a whole (F(x) as written) */
static bool ln_product(cx f, int s)
{
    if(c_type(f) != C_MUL) return false;
    int ln = 0, sum = 0;
    for(int i = 0; i < c_n(f); i++) {
        cx x = c_arg(f, i);
        if(c_free_of(x, s)) continue;
        if(is_poly(x, s)) { sum += c_type(x) == C_ADD; continue; }
        if(c_type(x) == C_FN && c_kind(x) == F_LN) ln++;
        else return false;
    }
    return ln == 1 && sum;
}

static cx by_parts(cx f, int s)
{
    cx P = ONE, T = 0;
    int n = c_type(f) == C_MUL ? c_n(f) : 1;
    for(int i = 0; i < n; i++) {
        cx x = c_type(f) == C_MUL ? c_arg(f, i) : f;
        if(c_free_of(x, s) || is_poly(x, s)) P = c_mul(P, x);
        else if(!T) T = x;
        else return 0;
    }
    if(!T) return 0;
    cx a;
    bool lnlike = (c_type(T) == C_FN && (c_kind(T) == F_LN || c_kind(T) == F_ATAN || c_kind(T) == F_ASIN
                   || c_kind(T) == F_ACOS || c_kind(T) == F_ASINH || c_kind(T) == F_ACOSH || c_kind(T) == F_ATANH))
               || (c_type(T) == C_POW && is_fn(c_arg(T, 0), F_LN) && c_type(c_arg(T, 1)) == C_NUM);
    bool me = wlog;
    wlog = false;
    if(lnlike) {                                   /* u = T, dv = P */
        cx V = integ(P, s);
        if(!V) { wlog = me; return 0; }
        cx du = cas_expand(c_mul(cas_diff(T, s), V));
        cx rest = integ(du, s);
        if(!rest) rest = integ(du = c_mul(cas_diff(T, s), V), s);
        if(!rest) { wlog = me; return 0; }
        if(me) {
            /* NOV2FIX2: u, dv/dx, du/dx, v, then uv - the integral left, as the mark scheme sets it up */
            cas_work("By parts: u=", T); cas_work("dv/dx=", P); cas_work("du/dx=", cas_diff(T, s)); cas_work("v=", V);
            bool br = c_type(V) == C_ADD;
            cas_work_text("", br ? "uv - \xe6\xbb" "v(du/dx)dx=(\x06" "0)\x06" "1-\xe6\xbb(\x06" "2)dx"
                                 : "uv - \xe6\xbb" "v(du/dx)dx=\x06" "0\x06" "1-\xe6\xbb(\x06" "2)dx", (cx[]){ V, T, du }, 3);
        }
        parts_V = V; parts_T = T; parts_rest = rest;   /* NOV2FIX2: F(x) shown as (x^2-8x)ln x - ... */
        return c_sub(c_mul(T, V), rest);
    }
    wlog = me;
    if(c_is(P, 1)) return 0;
    bool expo = c_type(T) == C_POW && c_free_of(c_arg(T, 0), s) && linear(c_arg(T, 1), s, &a);
    bool trig = c_type(T) == C_FN && (c_kind(T) == F_SIN || c_kind(T) == F_COS || c_kind(T) == F_SINH || c_kind(T) == F_COSH)
                && linear(c_arg(T, 0), s, &a);
    if(!expo && !trig) return 0;
    cx V = table(T, s);                            /* u = P, dv = T */
    if(!V) return 0;
    wlog = false;
    cx vdu = c_mul(cas_diff(P, s), V), rest = integ(vdu, s);
    if(!rest) { wlog = me; return 0; }
    if(me) {
        cas_work("By parts: u=", P); cas_work("dv/dx=", T); cas_work("v=", V);
        cas_work("uv - \xe6\xbb" "" "v(du/dx)dx, with v(du/dx)=", vdu);
    }
    return c_sub(c_mul(P, V), rest);
}

/* e^(a s + c) times sin or cos of (b s + d) */
static cx exp_trig(cx f, int s)
{
    if(c_type(f) != C_MUL || c_n(f) != 2) return 0;
    cx E = c_arg(f, 0), T = c_arg(f, 1), a, b;
    if(c_type(T) == C_POW) { cx t = E; E = T; T = t; }
    if(!(c_type(E) == C_POW && is_sym(c_arg(E, 0), S_E) && linear(c_arg(E, 1), s, &a))) return 0;
    if(!((is_fn(T, F_SIN) || is_fn(T, F_COS)) && linear(c_arg(T, 0), s, &b))) return 0;
    cx u = c_arg(T, 0), sn = c_fn(F_SIN, u), cs = c_fn(F_COS, u);
    cx k = c_div(E, c_add(c_mul(a, a), c_mul(b, b)));
    if(is_fn(T, F_SIN)) return c_mul(k, c_sub(c_mul(a, sn), c_mul(b, cs)));
    return c_mul(k, c_add(c_mul(a, cs), c_mul(b, sn)));
}

//--- The driver ----------------------------------------------------------------------------

static cx integ(cx f, int s)
{
    if(cas_error || depth >= MAXDEPTH) return 0;
    depth++;
    cx r = 0;
    do {
        if((r = table(f, s))) { if(wlog) { wlog = false; cas_work("Standard integral", 0); } break; }
        if(c_type(f) == C_ADD) {
            if(wlog) { wlog = false; cas_work("Integrate term by term", 0); }
            int n = c_n(f);
            cx v[n];
            bool ok = true;
            for(int i = 0; i < n && ok; i++) ok = (v[i] = integ(c_arg(f, i), s)) != 0;
            if(ok) r = c_sum(v, n);
            break;
        }
        if(c_type(f) == C_MUL) {                   /* constant factors out */
            int n = c_n(f), nk = 0, nv = 0;
            cx k[n], v[n];
            for(int i = 0; i < n; i++) { cx x = c_arg(f, i); if(c_free_of(x, s)) k[nk++] = x; else v[nv++] = x; }
            if(nk) {
                /* PFIX1: the number taken out in the Working: "Take out 4: ∫x sin(2x) dx" */
                int64_t kp, kq;
                if(wlog && depth == 1 && c_rational(c_prod(k, nk), &kp, &kq) && !(kq == 1 && (kp == 1 || kp == -1)))
                    cas_work_text("", "Take out \x06" "0: \xe6\xbb\x06" "1 dx", (cx[]){ c_prod(k, nk), c_prod(v, nv) }, 2);
                cx g = integ(c_prod(v, nv), s);
                if(g) r = c_mul(c_prod(k, nk), g);
                break;
            }
        }
        int e0 = cas_error;
        if((r = exp_trig(f, s))) { if(!method) method = "Parts, twice"; if(wlog) { wlog = false; cas_work("By parts twice (the integral comes back)", 0); } break; }
        if((r = by_substitution(f, s))) { if(!method) method = "Substitution"; break; }
        cas_error = e0;
        /* NOV2FIX2: a polynomial times ln (or an inverse trig): by parts, not expanded and term by term */
        if(depth == 1 && ln_product(f, s) && (r = by_parts(f, s))) { if(!method) method = "Parts"; parts_top = true; break; }
        cas_error = e0;
        cx g = cas_expand(f), nu_, de_;
        split_frac(f, &nu_, &de_);
        bool rational = !c_free_of(de_, s);            /* a fraction: partial fractions first */
        if(rational && (r = by_partial_fractions(f, s))) break;
        cas_error = e0;
        if(c_cmp(g, f) && c_type(g) == C_ADD) { if((r = integ(g, s))) break; }
        bool ch = false;
        g = trig_rewrite(f, s, &ch);
        if(ch) {
            if(!method) method = "Trig identities";
            bool me = wlog;
            wlog = false;
            if((r = integ(cas_expand(g), s))) { if(me) cas_work("Identity:", g); break; }
            wlog = me;
        }
        cas_error = e0;
        if((r = by_partial_fractions(f, s))) break;
        cas_error = e0;
        if((r = by_parts(f, s))) { if(!method) method = "Parts"; break; }
        cas_error = e0;
        if((r = linear_root_sub(f, s, 0, NULL))) { if(!method) method = "Substitution"; break; }
        cas_error = e0;
        if((r = cq_more(f, s))) break;             /* CQ1 */
        cas_error = e0;
    } while(0);
    depth--;
    return r;
}

/* d/ds of F equals f at a few points? (where both are real) */
static bool checks(cx F, cx f, int s)
{
    cx d = cas_diff(F, s);
    if(cas_error) return false;
    static double const pts[] = { 0.37, 1.29, 2.71, -0.83, 0.61, 3.3, -1.7, 0.13, 4.4, -3.9, 5.9, 7.1, -6.3, 10.3 };
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.3 + 0.17 * i;
    int good = 0;
    for(unsigned i = 0; i < sizeof pts / sizeof *pts; i++) {
        sv[s] = pts[i];
        double a = cas_eval(d, sv), b = cas_eval(f, sv);
        if(!isfinite(a) || !isfinite(b)) continue;
        if(fabs(a - b) > 1e-7 * (1 + fabs(b))) return false;
        good++;
    }
    return good >= 2;
}

/* the partial fractions of a rational function (checked at a few points), or 0 */
cx cas_partfrac(cx f, int s)
{
    depth = 0;
    method = NULL;
    parts_top = false;
    wlog = true;
    pf_only = true;
    int e0 = cas_error;
    cx r = by_partial_fractions(f, s);
    pf_only = false;
    if(cas_error) { cas_error = e0; return 0; }
    if(!r) return 0;
    static double const pts[] = { 0.37, 1.29, 2.71, -0.83, 5.9, -3.3 };
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0.3 + 0.17 * i;
    int good = 0;
    for(unsigned i = 0; i < sizeof pts / sizeof *pts; i++) {
        sv[s] = pts[i];
        double a = cas_eval(r, sv), b = cas_eval(f, sv);
        if(!isfinite(a) || !isfinite(b)) continue;
        if(fabs(a - b) > 1e-8 * (1 + fabs(b))) return 0;
        good++;
    }
    return good >= 3 ? r : 0;
}

cx cas_integrate(cx f, int s)
{
    depth = 0;
    method = NULL;
    parts_top = false;
    wlog = true;
    int e0 = cas_error;
    cx F = integ(f, s);
    if(cas_error) { cas_error = e0; F = 0; }
    if(!F || !checks(F, f, s)) { cas_error = e0; return 0; }
    return F;
}

//--- CQ1: more integrals; |f| between limits; infinite limits ------------------------------------

/* b = p X^2 + K with X = s + h, p and K numbers (K not 0) */
static bool quad_parts(cx b, int s, cx *p, cx *X, cx *K, bool *centred)
{
    cx c[3];
    double v;
    if(cas_poly(b, s, c, 2) != 2 || !num(c[2], &v) || !num(c[0], &v)) return false;
    if(!num(c[1], &v) && !c_is(c[1], 0)) return false;
    *p = c[2];
    *X = c_add(c_sym(s), c_div(c[1], c_mul(c_int(2), c[2])));
    *K = c_sub(c[0], c_div(c_mul(c[1], c[1]), c_mul(c_int(4), c[2])));
    *centred = c_is(c[1], 0);
    return c_type(*K) == C_NUM && !c_is(*K, 0);
}

/* the integral of sqrt(b), b a quadratic */
static cx root_quad(cx b, int s)
{
    cx p, X, K;
    bool cen;
    if(!quad_parts(b, s, &p, &X, &K, &cen)) return 0;
    double pv = c_float(p), kv = c_float(K);
    cx half = c_mul(c_rat(1, 2), c_mul(X, c_sqrt(b))), t;
    char const *how;
    if(pv < 0 && kv > 0) { t = c_mul(c_div(K, c_mul(c_int(2), c_sqrt(c_neg(p)))), c_fn(F_ASIN, c_mul(X, c_sqrt(c_div(c_neg(p), K))))); how = "Standard result (from x = a sin u)"; }
    else if(pv > 0 && kv > 0) { t = c_mul(c_div(K, c_mul(c_int(2), c_sqrt(p))), c_fn(F_ASINH, c_mul(X, c_sqrt(c_div(p, K))))); how = "Standard result (from x = a sinh u)"; }
    else if(pv > 0 && kv < 0) { t = c_mul(c_div(K, c_mul(c_int(2), c_sqrt(p))), c_fn(F_ACOSH, c_mul(X, c_sqrt(c_div(p, c_neg(K)))))); how = "Standard result (from x = a cosh u)"; }
    else return 0;
    if(wlog) { wlog = false; cas_work(how, 0); }
    return c_add(half, t);
}

/* even powers of sin, cos, sinh, cosh by the double angle */
static cx even_rewrite(cx a, int s, bool *ch)
{
    cx l;
    int64_t k;
    if(c_type(a) == C_POW && c_integer(c_arg(a, 1), &k) && k >= 2 && k <= 8 && k % 2 == 0 && c_type(c_arg(a, 0)) == C_FN
       && linear(c_arg(c_arg(a, 0), 0), s, &l)) {
        cx u = c_arg(c_arg(a, 0), 0), d = c_mul(c_int(2), u), sq = 0;
        switch(c_kind(c_arg(a, 0))) {
        case F_SIN: sq = c_mul(c_rat(1, 2), c_sub(ONE, c_fn(F_COS, d))); break;
        case F_COS: sq = c_mul(c_rat(1, 2), c_add(ONE, c_fn(F_COS, d))); break;
        case F_SINH: sq = c_mul(c_rat(1, 2), c_sub(c_fn(F_COSH, d), ONE)); break;
        case F_COSH: sq = c_mul(c_rat(1, 2), c_add(c_fn(F_COSH, d), ONE)); break;
        }
        if(sq) { *ch = true; return c_powi(sq, (int)(k / 2)); }
    }
    int n = c_n(a);
    if(!n) return a;
    cx v[n];
    bool any = false;
    for(int i = 0; i < n; i++) { bool c = false; v[i] = even_rewrite(c_arg(a, i), s, &c); any |= c; }
    if(!any) return a;
    *ch = true;
    return rebuild(a, v);
}

/* e^(k s) -> TMP^k everywhere (k a number) */
static cx exp_rewrite(cx a, int s, bool *ch)
{
    cx c[2];
    if(c_type(a) == C_POW && is_sym(c_arg(a, 0), S_E) && cas_poly(c_arg(a, 1), s, c, 1) == 1 && c_is(c[0], 0) && c_type(c[1]) == C_NUM) {
        *ch = true;
        return c_pow(c_sym(TMP), c[1]);
    }
    int n = c_n(a);
    if(!n) return a;
    cx v[n];
    bool any = false;
    for(int i = 0; i < n; i++) { bool c2 = false; v[i] = exp_rewrite(c_arg(a, i), s, &c2); any |= c2; }
    if(!any) return a;
    *ch = true;
    return rebuild(a, v);
}

/* |sum of positive things| without the bars (e^x + 1) */
static bool positive(cx a)
{
    if(c_type(a) == C_NUM) return c_float(a) > 0;
    if(c_type(a) == C_POW && is_sym(c_arg(a, 0), S_E)) return true;
    if(c_type(a) == C_ADD || c_type(a) == C_MUL) {
        for(int i = 0; i < c_n(a); i++) if(!positive(c_arg(a, i))) return false;
        return true;
    }
    return false;
}
static cx abs_off(cx a)
{
    int n = c_n(a);
    if(!n) return a;
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = abs_off(c_arg(a, i));
    if(is_fn(a, F_ABS) && positive(v[0])) return v[0];
    return rebuild(a, v);
}

static cx cq_more(cx f, int s)
{
    int e0 = cas_error;
    cx p, X, K;
    bool cen, me = wlog;
    if(c_type(f) == C_POW && !c_cmp(c_arg(f, 1), c_rat(1, 2))) TRY(root_quad(c_arg(f, 0), s));
    if(c_type(f) == C_MUL && c_n(f) == 2) {
        /* x^2/sqrt(b) and 1/(x^2 sqrt(b)), b = p x^2 + K */
        cx B = c_arg(f, 0), O = c_arg(f, 1);
        if(!(c_type(B) == C_POW && !c_cmp(c_arg(B, 1), c_rat(-1, 2)))) { cx t = B; B = O; O = t; }
        if(c_type(B) == C_POW && !c_cmp(c_arg(B, 1), c_rat(-1, 2)) && quad_parts(c_arg(B, 0), s, &p, &X, &K, &cen) && cen
           && c_type(O) == C_POW && is_sym(c_arg(O, 0), s)) {
            cx b = c_arg(B, 0);
            if(c_is(c_arg(O, 1), -2)) {
                if(wlog) { wlog = false; cas_work("Standard result (from x = a sec u or a sin u)", 0); }
                return c_neg(c_div(c_sqrt(b), c_mul(K, c_sym(s))));
            }
            if(c_is(c_arg(O, 1), 2)) {
                cx g = c_sub(c_div(c_sqrt(b), p), c_mul(c_div(K, p), B));
                wlog = false;
                cx r = integ(g, s);
                if(cas_error) { cas_error = e0; r = 0; }
                if(r) { if(me) cas_work("Top rewritten with the bottom:", g); return r; }
                wlog = me;
            }
        }
    }
    {
        bool ch = false;
        cx g = even_rewrite(f, s, &ch);
        if(ch) {
            wlog = false;
            cx r = integ(cas_expand(g), s);
            if(cas_error) { cas_error = e0; r = 0; }
            if(r) { if(me) cas_work("Identity:", g); if(!method) method = "Identities"; return r; }
            wlog = me;
        }
    }
    if(c_type(f) == C_MUL) {
        /* by parts with dv = sec^2, cosec^2, sech^2 */
        cx P = ONE, T = 0, a;
        bool ok = true;
        for(int i = 0; i < c_n(f) && ok; i++) {
            cx x = c_arg(f, i);
            if(c_free_of(x, s) || is_poly(x, s)) P = c_mul(P, x);
            else if(!T) T = x;
            else ok = false;
        }
        if(ok && T && !c_is(P, 1) && c_type(T) == C_POW && c_is(c_arg(T, 1), -2) && c_type(c_arg(T, 0)) == C_FN
           && (is_fn(c_arg(T, 0), F_COS) || is_fn(c_arg(T, 0), F_SIN) || is_fn(c_arg(T, 0), F_COSH)) && linear(c_arg(c_arg(T, 0), 0), s, &a)) {
            cx V = table(T, s);
            if(V) {
                wlog = false;
                cx vdu = cas_expand(c_mul(cas_diff(P, s), V)), rest = integ(vdu, s);
                if(cas_error) { cas_error = e0; rest = 0; }
                if(rest) {
                    if(me) {
                        cas_work("By parts: u=", P); cas_work("dv/dx=", T); cas_work("v=", V);
                        cas_work("uv - \xe6\xbb" "" "v(du/dx)dx, with v(du/dx)=", vdu);
                    }
                    if(!method) method = "Parts";
                    return c_sub(c_mul(P, V), rest);
                }
                wlog = me;
            }
        }
    }
    if(s != TMP) {
        /* a function of e^x alone: U = e^x */
        bool ch = false;
        cx g = exp_rewrite(f, s, &ch);
        if(ch && c_free_of(g, s)) {
            g = c_div(g, c_sym(TMP));
            wlog = false;
            cx F = integ(g, TMP);
            if(cas_error) { cas_error = e0; F = 0; }
            if(F) {
                cx ex = c_pow(c_sym(S_E), c_sym(s));
                if(me) {
                    cas_work("Substitution: U=", ex);
                    cas_work("dU/dx=", ex);
                    cas_work("Integral in U:", cas_subst(g, TMP, USYM));
                    cas_work("Integrated:", cas_subst(F, TMP, USYM));
                }
                if(!method) method = "Substitution";
                F = replace(F, ln_abs(c_sym(TMP)), c_fn(F_LN, c_sym(TMP)));
                return abs_off(cas_subst(F, TMP, ex));
            }
            wlog = me;
        }
    }
    return 0;
}

static double ival(cx f, int s, double x)
{
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[s] = x;
    return cas_eval(f, sv);
}

/* the limit of e as s goes to +infinity (sign 1) or -infinity (-1).
   *status: 0 found, 1 no finite limit (it grows), 2 not found */
cx cas_limit_inf(cx e, int s, int sign, int *status)
{
    *status = 0;
    if(c_free_of(e, s)) return e;
    double v1 = ival(e, s, sign * 1e4), v2 = ival(e, s, sign * 1e8), v3 = ival(e, s, sign * 1e16);
    bool conv = isfinite(v1) && isfinite(v2) && isfinite(v3) && fabs(v3 - v2) <= 1e-6 * (1 + fabs(v3)) && fabs(v2 - v1) <= 1e-3 * (1 + fabs(v2));
    if(!conv) {
        bool grows = (isinf(v3) || isinf(v2)) || (isfinite(v1) && isfinite(v2) && isfinite(v3) && fabs(v3) > fabs(v2) && fabs(v2) > fabs(v1) && fabs(v3) > 10);
        *status = grows ? 1 : 2;
        return 0;
    }
    if(fabs(v3) < 1e-9 && fabs(v2) < 1e-5) return ZERO;
    int st;
    if(c_type(e) == C_ADD) {
        cx sum = ZERO;
        bool ok = true;
        for(int i = 0; i < c_n(e) && ok; i++) {
            cx t = cas_limit_inf(c_arg(e, i), s, sign, &st);
            if(!t || st) ok = false; else sum = c_add(sum, t);
        }
        if(ok) return sum;
    }
    if(c_type(e) == C_MUL) {
        cx k = ONE, rest = ONE;
        for(int i = 0; i < c_n(e); i++) { cx x = c_arg(e, i); if(c_free_of(x, s)) k = c_mul(k, x); else rest = c_mul(rest, x); }
        if(!c_is(k, 1)) {
            cx t = cas_limit_inf(rest, s, sign, &st);
            if(t && !st) return c_mul(k, t);
        }
    }
    if(is_fn(e, F_ATAN)) {
        double u = ival(c_arg(e, 0), s, sign * 1e8);
        if(isfinite(u) && fabs(u) > 1e6) return c_mul(c_rat(u > 0 ? 1 : -1, 2), c_sym(S_PI));
    }
    if(is_fn(e, F_TANH)) {
        double u = ival(c_arg(e, 0), s, sign * 1e8);
        if(isfinite(u) && fabs(u) > 1e6) return c_int(u > 0 ? 1 : -1);
    }
    for(int q = 1; q <= 12; q++) {
        double pr = round(v3 * q), pp = round(v3 * q / M_PI);
        if(fabs(v3 - pr / q) < 1e-9 * (1 + fabs(v3))) return c_rat((int64_t)pr, q);
        if(pp != 0 && fabs(v3 - pp * M_PI / q) < 1e-9 * (1 + fabs(v3))) return c_mul(c_rat((int64_t)pp, q), c_sym(S_PI));
    }
    *status = 2;
    return 0;
}

/* the limit of e as s goes to a from both sides, by values (0 when they do not settle); exact when 0, p/q */
cx cas_limit_num(cx e, int s, cx a)
{
    double av = cas_eval(a, NULL), side[2] = { NAN, NAN };
    if(!isfinite(av)) return 0;
    for(int k = 0; k < 2; k++) {
        double sg = k ? -1 : 1, v1 = ival(e, s, av + sg * 1e-6), v2 = ival(e, s, av + sg * 1e-9), v3 = ival(e, s, av + sg * 1e-12 * (1 + fabs(av)));
        if(!isfinite(v1) || !isfinite(v2) || !isfinite(v3)) continue;
        if(fabs(v3 - v2) > 1e-6 * (1 + fabs(v3)) || fabs(v2 - v1) > 1e-3 * (1 + fabs(v2))) return 0;
        side[k] = v3;
    }
    if(isnan(side[0]) && isnan(side[1])) return 0;
    double v = isnan(side[0]) ? side[1] : side[0];
    if(!isnan(side[0]) && !isnan(side[1]) && fabs(side[0] - side[1]) > 1e-6 * (1 + fabs(v))) return 0;
    if(fabs(v) < 1e-7) return ZERO;
    for(int q = 1; q <= 12; q++) {
        double pr = round(v * q);
        if(fabs(v - pr / q) < 1e-7 * (1 + fabs(v))) return c_rat((int64_t)pr, q);
    }
    return 0;
}

static int abs_args(cx a, int s, cx *out, int n, int max)
{
    if(c_free_of(a, s)) return n;
    if(is_fn(a, F_ABS)) {
        bool dup = false;
        for(int i = 0; i < n; i++) if(!c_cmp(out[i], c_arg(a, 0))) dup = true;
        if(!dup && n < max) out[n++] = c_arg(a, 0);
    }
    for(int i = 0; i < c_n(a); i++) n = abs_args(c_arg(a, i), s, out, n, max);
    return n;
}

/* PFIX3 (moved out of cas_defint): every sign change of g between a and b, up to max; exact from the
   roots in exact (a list), else p/q or a part of pi, else a decimal */
static int sign_changes(cx g, int s, double a, double b, cx exact, cx *found, int max)
{
    int nf = 0;
    double px = a, pv = ival(g, s, a);
    for(int k = 1; k <= 2000 && nf < max; k++) {
        double x = a + (b - a) * k / 2000, v = ival(g, s, x);
        if(isfinite(pv) && isfinite(v) && ((pv < 0 && v > 0) || (pv > 0 && v < 0) || (v == 0 && k < 2000))) {
            double l = px, h = x, lv = pv;
            for(int it = 0; it < 80 && v != 0; it++) {
                double m = (l + h) / 2, mv = ival(g, s, m);
                if(mv == 0) { l = h = m; break; }
                if((lv < 0) == (mv < 0)) { l = m; lv = mv; } else h = m;
            }
            double root = v == 0 ? x : (l + h) / 2;
            cx ex = 0;
            for(int j = 0; exact && j < c_n(exact) && !ex; j++) if(fabs(cas_eval(c_arg(exact, j), NULL) - root) < 1e-9 * (1 + fabs(root))) ex = c_arg(exact, j);
            for(int q = 1; q <= 12 && !ex; q++) {
                double pr = round(root * q), pp = round(root * q / M_PI);
                if(fabs(root - pr / q) < 1e-10 * (1 + fabs(root))) ex = c_rat((int64_t)pr, q);
                else if(fabs(root - pp * M_PI / q) < 1e-10 * (1 + fabs(root))) ex = c_mul(c_rat((int64_t)pp, q), c_sym(S_PI));
            }
            found[nf++] = ex ? ex : c_flt(root);
        }
        px = x; pv = v;
    }
    return nf;
}

/* The integral of f from lo to hi (numbers; S_INF or minus it for an infinite
   end). |..| is split where its inside is 0; an infinite end is the limit of
   F(x). *status: 0 a value, 1 it diverges, 2 no integral or limit found,
   3 f is undefined between the limits. Logs its Working. */
/* NOV0FIX3: F(b)-F(a) with the limits put in, as a student writes it: each power's base worked out
   (2x+1 at 4 is 9) but the power kept (9^(5/2)), each term worked out when it has no such power,
   the terms of a sum kept: F(4)-F(0)=(2*9^(5/2)/5-9^(3/2)/3)-(2/5-1/3) */
static bool limits_fn;          /* NOV1FIX3: a function was kept with a limit in it */
static cx subst_shown(cx a, int s, cx w, bool *simple)
{
    *simple = true;
    if(c_free_of(a, s)) return a;
    if(c_type(a) == C_SYM) return w;
    int n = c_n(a);
    if(n == 0 || n > 16 || c_type(a) == C_LIST || c_type(a) == C_REL) return cas_simplify(cas_subst(a, s, w));
    if(c_type(a) == C_POW) {
        cx b = cas_simplify(cas_subst(c_arg(a, 0), s, w)), e = cas_simplify(cas_subst(c_arg(a, 1), s, w));
        int64_t k;
        if(cas_error) return a;
        if(c_integer(e, &k) || c_is(b, 0) || c_is(b, 1)) return cas_simplify(c_pow(b, e));
        *simple = false;
        return c_raw(C_POW, (cx[]){ b, e }, 2);
    }
    if(c_type(a) == C_FN) {
        /* NOV1FIX3: the function kept with the limit in it (mark scheme R1: "explicitly substituting correct
           limits": -(pi/2)cos(2pi)/4+sin(2pi)/16), unless it has no value to show (|x|, a whole number) */
        cx in = cas_simplify(cas_subst(c_arg(a, 0), s, w));
        int k = c_kind(a);
        if(k != F_SIN && k != F_COS && k != F_TAN && k != F_LN) {
            cx f = c_fn(k, in);
            if(c_type(f) == C_NUM) return f;            /* |-2| is 2 */
            *simple = false;
            return f;
        }
        *simple = false;
        limits_fn = true;
        return c_fn_raw(k, in);
    }
    cx v[16];
    bool all = true;
    for(int i = 0; i < n; i++) { bool si; v[i] = subst_shown(c_arg(a, i), s, w, &si); all = all && si; }
    if(c_type(a) == C_MUL) for(int i = 0; i < n; i++) if(c_is(v[i], 0)) return ZERO;    /* NOV1FIX3: -0cos(0)/4 is 0 */
    if(c_type(a) == C_MUL && !all) {
        /* NOV1FIX3: with a function kept as written, the numbers in front made one: -pi/8 cos(2pi) */
        bool fn = false;
        for(int i = 0; i < n; i++) if(c_type(v[i]) == C_FN) fn = true;
        if(fn) {
            cx k = c_int(1), t[16];
            int m = 0;
            for(int i = 0; i < n; i++) if(c_type(v[i]) == C_FN || c_type(v[i]) == C_POW) t[m++] = v[i]; else k = c_mul(k, v[i]);
            k = cas_simplify(k);
            if(!c_is(k, 1)) {
                /* -1/8 and pi as factors of their own: -pi cos(2pi)/8 */
                int nk = c_type(k) == C_MUL ? c_n(k) : 1;
                if(m + nk > 16) nk = 0;
                for(int i = m - 1; i >= 0 && nk; i--) t[i + nk] = t[i];
                for(int i = 0; i < nk; i++) t[i] = c_type(k) == C_MUL ? c_arg(k, i) : k;
                m += nk;
            }
            for(int i = 0; i < m; i++) v[i] = t[i];
            n = m;
        }
    }
    cx r = c_raw(c_type(a), v, n);
    if(c_type(a) == C_ADD) { *simple = false; return r; }
    if(all) return cas_simplify(r);
    *simple = false;
    return r;
}
void cas_work_limits(cx F, int s, cx lo, cx hi)
{
    int e0 = cas_error;
    bool si;
    limits_fn = false;
    cx b = subst_shown(F, s, hi, &si), a = subst_shown(F, s, lo, &si);
    if(cas_error || !a || !b) { cas_error = e0; return; }
    if(limits_fn) {
        /* NOV1FIX3: sin, cos, tan, ln kept with the limit in: each end on a line of its own (one line is too
           wide): F(pi/2)=sin(2pi)/16-pi cos(2pi)/8, F(0)=sin(0)/16 */
        cas_work_text("", "F(\x06" "0)=\x06" "1", (cx[]){ hi, b }, 2);
        cas_work_mark_asis();
        cas_work_text("", "F(\x06" "0)=\x06" "1", (cx[]){ lo, a }, 2);
        cas_work_mark_asis();
        return;
    }
    char t[80];
    snprintf(t, sizeof t, "F(\x06" "0)-F(\x06" "1)=%s\x06" "2%s-%s\x06" "3%s",
             c_type(b) == C_ADD ? "(" : "", c_type(b) == C_ADD ? ")" : "", c_type(a) == C_ADD ? "(" : "", c_type(a) == C_ADD ? ")" : "");
    cas_work_text("", t, (cx[]){ hi, lo, b, a }, 4);
    cas_work_mark_asis();
}


/* NOV2FIX2: a sum written term by term as Working text (cas_show sorts sums): each term's ref from ref[*nr],
   "-" before a negative one; first: no "+" before the first */
static void sum_text(cx A, char *t, int size, cx *ref, int *nr, bool first)
{
    int n = c_type(A) == C_ADD ? c_n(A) : 1, len = strlen(t), k = 0;
    for(int pass = 0; pass < 2; pass++)         /* the positive terms first */
        for(int i = 0; i < n && *nr < CAS_WORK_REFS && len < size - 4; i++) {
            cx x = c_type(A) == C_ADD ? c_arg(A, i) : A;
            bool neg = cas_eval(x, (double[S_COUNT]){ [0 ... S_COUNT - 1] = 1.5 }) < 0;
            if(neg != pass) continue;
            if(neg) x = c_neg(x);
            len += snprintf(t + len, size - len, "%s\x06%c", neg ? "-" : first && !k ? "" : "+", '0' + *nr);
            ref[(*nr)++] = x;
            k++;
        }
}

/* NOV2FIX2: (33-64ln 2)/2 as 33/2-32ln(2): a number times a sum, multiplied out, a positive term first (raw) */
static cx split_sum(cx A)
{
    if(!A || c_type(A) != C_MUL) return A;
    cx sum = 0, k = ONE;
    for(int i = 0; i < c_n(A); i++) {
        cx x = c_arg(A, i);
        if(c_type(x) == C_ADD && !sum) sum = x; else k = c_mul(k, x);
    }
    if(!sum || c_n(sum) > 8) return A;
    cx pos[8], neg[8];
    int np = 0, nn = 0;
    for(int i = 0; i < c_n(sum); i++) {
        cx t = c_mul(k, c_arg(sum, i));
        if(cas_eval(t, NULL) < 0) neg[nn++] = t; else pos[np++] = t;
    }
    for(int i = 0; i < nn; i++) pos[np++] = neg[i];
    return c_raw(C_ADD, pos, np);
}

/* NOV2FIX2: F(b)-F(a) for a by-parts F, each end as put in: F(4)-F(1)=(-16ln(4)+24)-15/2 */
static cx parts_end(cx F, int s, cx at)
{
    cx full = cas_simplify(cas_subst(F, s, at));
    int64_t p, q;
    if(c_rational(full, &p, &q)) return full;
    cx v = cas_simplify(cas_subst(parts_V, s, at)), r = cas_simplify(cas_subst(c_neg(parts_rest), s, at));
    cx t = c_type(parts_T) == C_FN ? c_fn_raw(c_kind(parts_T), cas_simplify(cas_subst(c_arg(parts_T, 0), s, at))) : cas_subst_raw(parts_T, s, at);
    cx k[2];
    int n = 0;
    if(!c_is(v, 0)) k[n++] = c_is(v, 1) ? t : c_raw(C_MUL, (cx[]){ v, t }, 2);
    if(!c_is(r, 0)) k[n++] = r;
    return n == 2 ? c_raw(C_ADD, k, 2) : n ? k[0] : ZERO;
}
static void parts_limits(cx F, int s, cx lo, cx hi)
{
    int e0 = cas_error;
    cx b = parts_end(F, s, hi), a = parts_end(F, s, lo);
    if(cas_error || !a || !b) { cas_error = e0; return; }
    int64_t p, q;
    bool ab = c_type(a) == C_ADD || (c_rational(a, &p, &q) && p < 0);
    char t[60];
    cx tot = split_sum(cas_simplify(c_sub(cas_subst(F, s, hi), cas_subst(F, s, lo)))), ref[CAS_WORK_REFS] = { hi, lo, b, a };
    int n = 4;
    snprintf(t, sizeof t, "F(\x06" "0)-F(\x06" "1)=%s\x06" "2%s-%s\x06" "3%s=",
             c_type(b) == C_ADD ? "(" : "", c_type(b) == C_ADD ? ")" : "", ab ? "(" : "", ab ? ")" : "");
    sum_text(tot, t, sizeof t, ref, &n, true);
    cas_work_text("", t, ref, n);
    cas_work_mark_asis();
}

cx cas_defint(cx f, int s, cx lo, cx hi, int *status)
{
    *status = 2;
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL);
    if(isnan(a) || isnan(b)) return 0;
    bool ia = isinf(a), ib = isinf(b);
    if(ia && a > 0) return 0;
    if(ib && b < 0) return 0;
    /* defined all the way (the finite part, a wide window of an infinite one) */
    double wa = ia ? fmin(-60, b - 60) : a, wb = ib ? fmax(60, a + 60) : b;
    for(int i = 0; i <= 400; i++) {
        double x = wa + (wb - wa) * (i + 0.5 * (i == 0) - 0.5 * (i == 400)) / 400;
        if(!isfinite(ival(f, s, x))) { *status = 3; return 0; }
    }
    /* breakpoints: where the inside of an |..| is 0 */
    enum { MAXB = 12 };
    cx inside[4], bp[MAXB + 2];
    double bx[MAXB + 2];
    int na = abs_args(f, s, inside, 0, 4), nb = 0;
    bp[nb] = lo; bx[nb++] = a;
    for(int i = 0; i < na; i++) {
        int e0 = cas_error, nw0 = cas_work_n();
        cx r = cas_solve_turn(inside[i], s);
        if(cas_error || !r) { cas_error = e0; r = cas_solve_numeric(inside[i], s); }
        if(cas_error || !r) { cas_error = e0; r = c_list(NULL, 0); }
        cas_work_trim(nw0);
        if(!ia && !ib) {
            /* every sign change of the inside between the limits; exact from the roots above, p/q or a part of pi */
            cx found[MAXB];
            int nf = sign_changes(inside[i], s, a, b, r, found, MAXB);
            r = c_list(found, nf);
        }
        for(int k = 0; k < c_n(r) && nb < MAXB; k++) {
            cx v = c_arg(r, k);
            double x = c_free_of(v, S_I) ? cas_eval(v, NULL) : NAN;
            if(!(x > a && x < b)) continue;
            bool dup = false;
            for(int j = 0; j < nb; j++) if(fabs(bx[j] - x) < 1e-12 * (1 + fabs(x))) dup = true;
            if(dup) continue;
            int j = nb++;
            while(j > 1 && bx[j - 1] > x) { bp[j] = bp[j - 1]; bx[j] = bx[j - 1]; j--; }
            bp[j] = v; bx[j] = x;
        }
    }
    bp[nb] = hi; bx[nb++] = b;
    if(na && nb > 2) {
        cx mid[MAXB];
        for(int j = 1; j < nb - 1; j++) mid[j - 1] = bp[j];
        cas_work("Split where the inside of |..| is 0: x=", nb == 3 ? mid[0] : c_list(mid, nb - 2));
    }
    cx total = ZERO, lastF = 0;
    for(int j = 0; j + 1 < nb; j++) {
        double m = isinf(bx[j]) ? bx[j + 1] - 1 : isinf(bx[j + 1]) ? bx[j] + 1 : (bx[j] + bx[j + 1]) / 2;
        cx g = f;
        for(int i = 0; i < na; i++) {
            double v = ival(inside[i], s, m);
            g = replace(g, c_fn(F_ABS, inside[i]), v < 0 ? c_neg(inside[i]) : inside[i]);
        }
        int nw = cas_work_n();
        cx F = cas_integrate(g, s);
        if(!F) { *status = 2; return 0; }
        lastF = F;
        if(na) {
            cas_work_trim(nw);
            cas_work("For", c_rel(R_LT, c_rel(R_LT, bp[j], c_sym(s)), bp[j + 1]));
            cas_work("the function is", g);
        }
        bool pt = parts_top && !na && parts_V && parts_T;
        if(pt) {                                    /* NOV2FIX2: F(x)=(x^2-8x)ln(x)-x^2/2+8x, as by parts gives it */
            cx nr = c_neg(parts_rest), ref[CAS_WORK_REFS] = { parts_V, parts_T };
            char t[80];
            int n = 2;
            snprintf(t, sizeof t, c_type(parts_V) == C_ADD ? "F(x)=(\x06" "0)\x06" "1" : "F(x)=\x06" "0\x06" "1");
            if(!c_is(nr, 0)) sum_text(nr, t, sizeof t, ref, &n, false);
            cas_work_text("", t, ref, n);
        }
        else cas_work("F(x)=", F);
        cx end[2];
        for(int k = 0; k < 2; k++) {
            cx at = bp[j + k];
            if(isinf(bx[j + k])) {
                int st;
                end[k] = cas_limit_inf(F, s, bx[j + k] > 0 ? 1 : -1, &st);
                if(st == 1) cas_work(bx[j + k] > 0 ? "F(x) has no finite limit as x\xe6\x9e\x7f\x53" : "F(x) has no finite limit as x\xe6\x9e\x87\x7f\x53", 0);
                if(st) { *status = st; return 0; }
                cas_work(bx[j + k] > 0 ? "As x\xe6\x9e\x7f\x53, F(x)\xe6\x9e" : "As x\xe6\x9e\x87\x7f\x53, F(x)\xe6\x9e", end[k]);
            }
            else end[k] = cas_subst(F, s, at);
        }
        if(pt && !isinf(bx[j]) && !isinf(bx[j + 1])) parts_limits(F, s, bp[j], bp[j + 1]);
        else if(!isinf(bx[j]) && !isinf(bx[j + 1]) && !(na && nb > 2)) cas_work_limits(F, s, bp[j], bp[j + 1]);    /* NOV0FIX3 */
        cx piece = cas_simplify(c_sub(end[1], end[0]));
        if(piece && !cas_error) piece = cas_simplify(cas_tidy(piece));
        if(cas_error || !piece) return 0;
        if(na && nb > 2) cas_work("Integral of this part=", piece);
        total = c_add(total, piece);
    }
    total = cas_simplify(total);
    if(cas_error || !total) return 0;
    if(!ia && !ib && b - a <= 200 && cas_main_symbol(total) < 0) {
        /* the answer against Simpson's rule: one that disagrees is refused */
        double h = (b - a) / 2000, ends = ival(f, s, a + h * 1e-9) + ival(f, s, b - h * 1e-9), tv = cas_eval(total, NULL), odd = 0, even = 0, quarter = 0;
        for(int k = 1; k < 2000; k++) {
            double v = ival(f, s, a + k * h);
            if(k % 2) odd += v; else if(k % 4) quarter += v; else even += v;
        }
        /* 2000 strips, and 1000 from the same values: only when the two agree is the rule trusted */
        double fine = (ends + 4 * odd + 2 * (even + quarter)) * h / 3, coarse = (ends + 4 * quarter + 2 * even) * 2 * h / 3;
        if(isfinite(fine) && isfinite(coarse) && isfinite(tv) && fabs(fine - coarse) < 1e-5 * (1 + fabs(fine))
           && fabs(fine - tv) > 1e-3 * (1 + fabs(fine))) { *status = 2; return 0; }
    }
    cas_work(na && nb > 2 ? "Total=" : "F(b)-F(a)=", total);
    if(!na && !ia && !ib) cas_area_check(f, s, lastF, lo, hi);     /* PFIX3: the area when f crosses the x-axis */
    /* NOV2FIX2: negative with the curve under the axis all the way: the area is minus it (in the Working only) */
    if(!na && !ia && !ib && !cas_area_n && cas_eval(total, NULL) < 0) {
        bool below = true;
        for(int k = 1; k < 200 && below; k++) { double v = ival(f, s, a + (b - a) * k / 200); if(v > 1e-12) below = false; }
        if(below) {
            cx A = split_sum(cas_simplify(c_neg(total))), ref[CAS_WORK_REFS];
            char t[80] = "Negative: the region is below the x-axis, so Area=";
            int n = 0;
            sum_text(A, t, sizeof t, ref, &n, true);
            if(!cas_error) cas_work_text("", t, ref, n);
        }
    }
    *status = 0;
    return total;
}

/* PFIX3: the area between y = f and the x-axis from lo to hi when f changes sign there (AQA 7357/1 Jun25
   Q14: the integral of 4x sin 2x from 0 to pi is -2pi, the area pi + 3pi = 4pi). The Working gets the
   mark scheme's lines: where it crosses, each part [F(x)] between them, Area = the parts' sizes added.
   F: f's integral (0: worked out here). Sets cas_area_n (0: no crossing, the integral is the area),
   cas_area_x[], cas_area_val. */
int cas_area_n;
cx cas_area_x[CAS_AREA_MAX], cas_area_val;
bool cas_area_wanted;
void cas_area_check(cx f, int s, cx F, cx lo, cx hi)
{
    cas_area_n = 0;
    cas_area_val = 0;
    if(!cas_area_wanted) return;        /* NOV1FIX3: a definite integral is its value; the area only when asked */
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL);
    if(!isfinite(a) || !isfinite(b) || !(a < b) || !c_free_of(lo, s) || !c_free_of(hi, s)) return;
    for(int q = 0; q < S_COUNT; q++) if(q != s && q != S_PI && q != S_E && !c_free_of(f, q)) return;   /* letters: no values */
    int e0 = cas_error, nw = cas_work_n();
    cx r = cas_solve_turn(f, s);
    if(cas_error || !r || c_type(r) != C_LIST) { cas_error = e0; r = 0; }
    cas_work_trim(nw);
    cx found[CAS_AREA_MAX + 4], bp[CAS_AREA_MAX + 2];
    double bx[CAS_AREA_MAX + 2];
    int nf = sign_changes(f, s, a, b, r, found, CAS_AREA_MAX + 4), nb = 0;
    bp[nb] = lo; bx[nb++] = a;
    double tol = 1e-9 * (b - a);
    for(int k = 0; k < nf && nb < CAS_AREA_MAX + 1; k++) {
        double x = cas_eval(found[k], NULL);
        if(x > a + tol && x < b - tol && x > bx[nb - 1] + tol) { bp[nb] = found[k]; bx[nb++] = x; }
    }
    bp[nb] = hi; bx[nb++] = b;
    /* only where the sign changes (a curve that touches the axis is one part) */
    int sg[CAS_AREA_MAX + 2];
    for(int j = 0; j + 1 < nb; j++) { double v = ival(f, s, (bx[j] + bx[j + 1]) / 2); sg[j] = v > 0 ? 1 : v < 0 ? -1 : 0; }
    int o = 1;
    for(int j = 1; j + 1 < nb; j++)
        if(sg[j - 1] && sg[j] && sg[j - 1] != sg[j]) { bp[o] = bp[j]; bx[o++] = bx[j]; }
    bp[o] = bp[nb - 1]; bx[o++] = bx[nb - 1];
    nb = o;
    if(nb < 3) return;
    if(!F) {
        nw = cas_work_n();
        F = cas_integrate(f, s);
        cas_work_trim(nw);
        if(!F || cas_error) { cas_error = e0; return; }
    }
    cx piece[CAS_AREA_MAX + 1], size[CAS_AREA_MAX + 1];
    for(int j = 0; j + 1 < nb; j++) {
        cx p = cas_simplify(c_sub(cas_subst(F, s, bp[j + 1]), cas_subst(F, s, bp[j])));
        if(p && !cas_error) p = cas_simplify(cas_tidy(p));
        double v = p && !cas_error ? cas_eval(p, NULL) : NAN;
        if(!isfinite(v)) { cas_error = e0; return; }
        piece[j] = p;
        size[j] = v < 0 ? cas_simplify(c_neg(p)) : p;
    }
    cx area = cas_simplify(c_sum(size, nb - 1));
    if(!area || cas_error) { cas_error = e0; return; }
    /* "Crosses the x-axis at x = pi/2", the parts, "Area = pi + |-3pi| = 4pi" */
    char t[100];
    int len = snprintf(t, sizeof t, "Crosses the x-axis at x = ");
    for(int j = 1; j + 1 < nb && j <= 8; j++) len += snprintf(t + len, sizeof t - len, j > 1 ? ", \x06%c" : "\x06%c", '0' + j - 1);
    cas_work_text("", t, bp + 1, nb - 2 < 8 ? nb - 2 : 8);
    snprintf(t, sizeof t, "So the area is in %d parts:", nb - 1);
    cas_work(t, 0);
    for(int j = 0; j + 1 < nb; j++)
        cas_work_text("", "[F(x)] from \x06" "0 to \x06" "1 = \x06" "2", (cx[]){ bp[j], bp[j + 1], piece[j] }, 3);
    cx ref[CAS_WORK_REFS];
    int nr = 0;
    len = snprintf(t, sizeof t, "Area = ");
    for(int j = 0; j + 1 < nb && nr < CAS_WORK_REFS - 1; j++) {
        bool neg = cas_eval(piece[j], NULL) < 0;
        len += snprintf(t + len, sizeof t - len, "%s%s\x06%c%s", j ? " + " : "", neg ? "|" : "", '0' + nr, neg ? "|" : "");
        ref[nr++] = piece[j];
    }
    snprintf(t + len, sizeof t - len, " = \x06%c", '0' + nr);
    ref[nr++] = area;
    cas_work_text("", t, ref, nr);
    cas_area_n = nb - 2 < CAS_AREA_MAX ? nb - 2 : CAS_AREA_MAX;
    for(int j = 0; j < cas_area_n; j++) cas_area_x[j] = bp[j + 1];
    cas_area_val = area;
}



/* NOV3FIX3: Equation > Area (AQA 7357/1 Jun21 Q10b: y=tan²x and the horizontal line through the curve at x=±π/4;
   Jun22 Q14b: (2x-8)ln x and the x-axis). The region between y=f and a line from lo to hi, with the lines a student
   writes. mode 0: the x-axis (integrate()'s own Working and area lines); 1: the line y=g; 2: the horizontal line
   through the curve at lo and hi. The area, exact when it is found, else a decimal; 0 with cas_area_why set */
char const *cas_area_why;
static double area_simpson(cx h, int s, double a, double b, int n)
{
    double w = (b - a) / n, t = ival(h, s, a) + ival(h, s, b);
    for(int k = 1; k < n; k++) t += (k % 2 ? 4 : 2) * ival(h, s, a + k * w);
    return t * w / 3;
}
/* |h| integrated from a to b, split where h changes sign: NAN when the two step sizes disagree */
static double area_numeric(cx h, int s, double a, double b)
{
    double cut[34], prev = ival(h, s, a), total = 0;
    int nc = 0;
    cut[nc++] = a;
    for(int k = 1; k <= 400 && nc < 32; k++) {
        double x = a + (b - a) * k / 400, v = ival(h, s, x);
        if(isfinite(prev) && isfinite(v) && (prev < 0) != (v < 0) && prev != 0 && v != 0) {
            double lo = x - (b - a) / 400, hi = x, vl = prev;
            for(int i = 0; i < 80; i++) {
                double m = (lo + hi) / 2, vm = ival(h, s, m);
                if((vm < 0) == (vl < 0)) { lo = m; vl = vm; } else hi = m;
            }
            cut[nc++] = (lo + hi) / 2;
        }
        prev = v;
    }
    cut[nc++] = b;
    for(int j = 0; j + 1 < nc; j++) {
        double f1 = area_simpson(h, s, cut[j], cut[j + 1], 2000), f2 = area_simpson(h, s, cut[j], cut[j + 1], 1000);
        if(!isfinite(f1) || fabs(f1 - f2) > 1e-7 * (1 + fabs(f1))) return NAN;
        total += fabs(f1);
    }
    return total;
}
/* f with s put in, nothing worked out: tan²(π/4) as the line's height is written */
static cx area_raw(cx a, int s, cx with)
{
    int t = c_type(a), n = c_n(a);
    if(t == C_SYM) return c_kind(a) == s ? with : a;
    if(t == C_FN && n == 1) return c_fn_raw(c_kind(a), area_raw(c_arg(a, 0), s, with));
    if((t == C_ADD || t == C_MUL || t == C_POW) && n <= 16) {
        cx v[16];
        for(int i = 0; i < n; i++) v[i] = area_raw(c_arg(a, i), s, with);
        return c_raw(t, v, n);
    }
    return c_free_of(a, s) ? a : cas_subst(a, s, with);
}
/* tan²: integrate's "Identity:" row as the student writes it, tan²x = sec²x - 1 */
static void area_identity(cx f, int s, int from)
{
    char lab[40];
    for(int i = from; i < cas_work_n(); i++) {
        if(!cas_work_expr(i) || strcmp(cas_work_label(i), "Identity:") || i != cas_work_n() - 1) continue;
        bool tan2 = c_type(f) == C_POW && c_type(c_arg(f, 0)) == C_FN && c_kind(c_arg(f, 0)) == F_TAN && c_is(c_arg(f, 1), 2)
                    && c_type(c_arg(c_arg(f, 0), 0)) == C_SYM && c_kind(c_arg(c_arg(f, 0), 0)) == s;
        if(!tan2) return;
        cas_work_trim(i);
        snprintf(lab, sizeof lab, "tan\xe5\xc2%s = sec\xe5\xc2%s - 1", s == S_X ? "\x90" : "\xe6\x47", s == S_X ? "\x90" : "\xe6\x47");
        cas_work(lab, 0);
        return;
    }
}
/* NOV4FIX1: a term as its sign and the rest, nothing worked out: -2e^(x/2) -> (-, 2e^(x/2)) */
typedef struct { bool neg; cx v; } aterm;
static aterm aterm_of(cx x)
{
    aterm r = { false, x };
    int64_t p, q;
    if(c_rational(x, &p, &q)) { if(p < 0) { r.neg = true; r.v = c_rat(-p, q); } return r; }
    if(c_type(x) == C_FLT) { if(c_float(x) < 0) { r.neg = true; r.v = c_flt(-c_float(x)); } return r; }
    if(c_type(x) == C_MUL && c_n(x) <= 16 && c_rational(c_arg(x, 0), &p, &q) && p < 0) {
        cx v[16];
        int n = c_n(x);
        for(int i = 0; i < n; i++) v[i] = c_arg(x, i);
        v[0] = c_rat(-p, q);
        r.neg = true;
        r.v = p == -1 && q == 1 ? (n == 2 ? v[1] : c_raw(C_MUL, v + 1, n - 1)) : c_raw(C_MUL, v, n);
    }
    return r;
}
/* the signed term as one value */
static cx aterm_cx(aterm a)
{
    if(!a.neg) return a.v;
    int64_t p, q;
    if(c_rational(a.v, &p, &q)) return c_rat(-p, q);
    if(c_type(a.v) == C_MUL && c_n(a.v) <= 16 && c_rational(c_arg(a.v, 0), &p, &q)) {
        cx v[16];
        for(int i = 0; i < c_n(a.v); i++) v[i] = c_arg(a.v, i);
        v[0] = c_rat(-p, q);
        return c_raw(C_MUL, v, c_n(a.v));
    }
    return c_neg(a.v);
}
/* terms in the order given as Working text, "-" before a negative one */
static void terms_text(aterm const *T, int n, char *t, int size, cx *ref, int *nr)
{
    int len = strlen(t);
    for(int i = 0; i < n && *nr < CAS_WORK_REFS && len < size - 5; i++) {
        len += snprintf(t + len, size - len, "%s\x06%c", T[i].neg ? "-" : i ? "+" : "", '0' + *nr);
        ref[(*nr)++] = T[i].v;
    }
}
/* a term with the limit put in, each function's argument and each power worked out, nothing else:
   6x at ln 4 -> 6ln(4), e^(x/2) -> e^(ln(2)) (the mark scheme's "explicit evaluation") */
static cx area_at(cx a, int s, cx L)       /* worked out, but L as typed when that is all it is (e^(ln 4)) */
{
    cx v = cas_simplify(cas_tidy(cas_simplify(cas_subst(a, s, L))));
    return v && !cas_error && !c_cmp(v, cas_simplify(L)) ? L : v;
}
static cx area_shown(cx a, int s, cx L)
{
    if(c_free_of(a, s)) return a;
    int t = c_type(a), n = c_n(a);
    if(t == C_SYM) return L;
    if(t == C_FN && n == 1) return c_fn_raw(c_kind(a), area_at(c_arg(a, 0), s, L));
    if(t == C_POW && n == 2 && c_free_of(c_arg(a, 0), s)) return c_raw(C_POW, (cx[]){ c_arg(a, 0), area_at(c_arg(a, 1), s, L) }, 2);
    if((t == C_ADD || t == C_MUL || t == C_POW) && n <= 16) {
        cx v[16];
        for(int i = 0; i < n; i++) v[i] = area_shown(c_arg(a, i), s, L);
        return c_raw(t, v, n);
    }
    return cas_subst(a, s, L);
}
/* s only in sums, products and whole powers (6x, x²/2): its value is kept as written (6ln 4) */
static bool area_plain(cx a, int s)
{
    if(c_free_of(a, s)) return true;
    int t = c_type(a);
    if(t == C_SYM) return true;
    if(t == C_POW) return c_free_of(c_arg(a, 1), s) && area_plain(c_arg(a, 0), s);
    if(t != C_ADD && t != C_MUL) return false;
    for(int i = 0; i < c_n(a); i++) if(!area_plain(c_arg(a, i), s)) return false;
    return true;
}
static double area_val(cx a) { return cas_eval(a, NULL); }
/* the integration's own rows when they are only "Standard integral" and the like (no method to copy) */
static void area_trim_plain(int from)
{
    for(int i = from; i < cas_work_n(); i++) {
        char const *l = cas_work_label(i);
        if(cas_work_expr(i) || cas_work_txt(i)[0] || !(!strcmp(l, "Standard integral") || !strcmp(l, "Integrate term by term")
           || !strcmp(l, "Standard result") || !strcmp(l, "Standard integrals") || !strncmp(l, "Take out", 8))) return;
    }
    cas_work_trim(from);
}
/* NOV4FIX1: the area between top and bot from lo to hi as the mark scheme writes it (AQA 7357/1 Jun20 Q15):
   Area = ∫ (top - bot) dx, the integral term by term, each end put in, the values, the area in the limits' own
   form (6ln 4 - 5), then the other form (= 12ln 2 - 5). 0 when a step can't be done (the caller's lines then) */
#define AT_MAX 10
static cx area_between(cx top, cx bot, int s, cx lo, cx hi)
{
    int e0 = cas_error, nw = cas_work_n();
    aterm R[AT_MAX], D[AT_MAX], I[AT_MAX], Sh[AT_MAX], Sl[AT_MAX], V[AT_MAX + 1], A[AT_MAX + 1];
    int nr = 0, nd = 0, ni = 0;
    cx part[2] = { top, bot };
    for(int p = 0; p < 2; p++) {
        int n = c_type(part[p]) == C_ADD ? c_n(part[p]) : 1;
        for(int i = 0; i < n; i++) {
            if(nr >= AT_MAX) return 0;
            aterm a = aterm_of(c_type(part[p]) == C_ADD ? c_arg(part[p], i) : part[p]);
            if(c_is(a.v, 0)) continue;
            if(p) a.neg = !a.neg;
            R[nr++] = a;
        }
    }
    for(int pass = 0; pass < 2; pass++)             /* a positive term first, as sum_text */
        for(int i = 0; i < nr; i++) if(R[i].neg == pass) D[nd++] = R[i];
    for(int i = 0; i < nd; i++) {
        int w = cas_work_n();
        cx F = cas_integrate(D[i].v, s);
        if(!F || cas_error) { cas_error = e0; cas_work_trim(nw); return 0; }
        area_trim_plain(w);
        F = cas_simplify(F);
        int n = c_type(F) == C_ADD ? c_n(F) : 1;
        for(int j = 0; j < n; j++) {
            if(ni >= AT_MAX) { cas_work_trim(nw); return 0; }
            aterm a = aterm_of(c_type(F) == C_ADD ? c_arg(F, j) : F);
            if(D[i].neg) a.neg = !a.neg;
            I[ni++] = a;
        }
    }
    int64_t p, q;
    bool rlo = c_rational(lo, &p, &q) || c_has_float(lo), rhi = c_rational(hi, &p, &q) || c_has_float(hi);     /* a decimal end: values */
    cx lowsum = ZERO;
    bool low0 = true, changed = false;
    int nv = 0;
    double want = 0;
    for(int i = 0; i < ni; i++) {
        cx w = aterm_cx(I[i]);
        cx vh = cas_simplify(cas_tidy(cas_simplify(cas_subst(w, s, hi)))), vl = cas_simplify(cas_tidy(cas_simplify(cas_subst(w, s, lo))));
        if(cas_error || !vh || !vl) { cas_error = e0; cas_work_trim(nw); return 0; }
        want += area_val(vh) - area_val(vl);
        lowsum = c_add(lowsum, vl);
        if(!c_is(vl, 0)) low0 = false;
        Sl[i] = rlo ? aterm_of(vl) : (aterm){ I[i].neg, area_shown(I[i].v, s, lo) };
        Sh[i] = rhi ? aterm_of(vh) : (aterm){ I[i].neg, area_shown(I[i].v, s, hi) };
        V[nv] = c_rational(vh, &p, &q) || c_type(vh) == C_FLT || !area_plain(I[i].v, s) ? aterm_of(vh) : Sh[i];
        if(c_cmp(V[nv].v, Sh[i].v) || V[nv].neg != Sh[i].neg) changed = true;
        nv++;
    }
    lowsum = cas_simplify(lowsum);
    if(cas_error || !lowsum || !(want > 0)) { cas_error = e0; cas_work_trim(nw); return 0; }
    if(!c_is(lowsum, 0)) { aterm l = aterm_of(lowsum); l.neg = !l.neg; V[nv++] = l; }
    /* the area: the values that are numbers added, the others as written */
    int na = 0;
    cx num = ZERO;
    bool nums = false;
    for(int i = 0; i < nv; i++) {
        if(c_rational(V[i].v, &p, &q) || c_type(V[i].v) == C_FLT) { num = c_add(num, aterm_cx(V[i])); nums = true; }
        else A[na++] = V[i];
    }
    num = cas_simplify(num);
    if(nums && (!c_is(num, 0) || !na)) A[na++] = aterm_of(num);
    cx at[AT_MAX + 1];
    for(int i = 0; i < na; i++) at[i] = aterm_cx(A[i]);
    cx area = na == 1 ? at[0] : c_raw(C_ADD, at, na);
    double got = area_val(area);
    if(cas_error || !(fabs(got - want) <= 1e-9 * (1 + fabs(want)))) { cas_error = e0; cas_work_trim(nw); return 0; }
    char t[100];
    cx ref[CAS_WORK_REFS];
    int n = 0;
    /* Area = ∫ from lo to hi of (6 - e^(x/2) - e^x) dx */
    snprintf(t, sizeof t, "Area = \x06I(");
    terms_text(D, nd, t, sizeof t, ref, &n);
    snprintf(t + strlen(t), sizeof t - strlen(t), ")\x02\x06%c\x02\x06%c\x03", '0' + n, '0' + n + 1);
    ref[n++] = lo; ref[n++] = hi;
    cas_work_text("", t, ref, n);
    /* = [6x - 2e^(x/2) - e^x] from 0 to ln 4 */
    n = 0;
    snprintf(t, sizeof t, "= [");
    terms_text(I, ni, t, sizeof t, ref, &n);
    snprintf(t + strlen(t), sizeof t - strlen(t), "] from \x06%c to \x06%c", '0' + n, '0' + n + 1);
    ref[n++] = lo; ref[n++] = hi;
    cas_work_text("", t, ref, n);
    /* = (6ln4 - 2e^(ln 2) - e^(ln 4)) - (0 - 2 - 1) */
    n = 0;
    snprintf(t, sizeof t, ni > 1 || Sh[0].neg ? "= (" : "= ");
    terms_text(Sh, ni, t, sizeof t, ref, &n);
    if(low0) snprintf(t + strlen(t), sizeof t - strlen(t), "%s - 0", ni > 1 || Sh[0].neg ? ")" : "");
    else {
        bool br = ni > 1 || Sl[0].neg;
        snprintf(t + strlen(t), sizeof t - strlen(t), "%s - %s", ni > 1 || Sh[0].neg ? ")" : "", br ? "(" : "");
        terms_text(Sl, ni, t, sizeof t, ref, &n);
        if(br) snprintf(t + strlen(t), sizeof t - strlen(t), ")");
    }
    if(n >= CAS_WORK_REFS) { cas_work_trim(nw); return 0; }
    cas_work_text("", t, ref, n);
    /* = 6ln4 - 4 - 4 + 3 */
    if(changed || !low0) {
        n = 0;
        snprintf(t, sizeof t, "= ");
        terms_text(V, nv, t, sizeof t, ref, &n);
        cas_work_text("", t, ref, n);
    }
    /* Area = 6ln4 - 5, then = 12ln 2 - 5 */
    n = 0;
    snprintf(t, sizeof t, "Area = ");
    terms_text(A, na, t, sizeof t, ref, &n);
    cas_work_text("", t, ref, n);
    cx other = split_sum(cas_simplify(area));
    if(other && !cas_error && c_type(other) == C_ADD && c_n(other) <= AT_MAX) {     /* a positive term first: 12ln 2 - 5 */
        cx o[AT_MAX];
        int no = 0;
        for(int pass = 0; pass < 2; pass++)
            for(int i = 0; i < c_n(other); i++) if((area_val(c_arg(other, i)) < 0) == pass) o[no++] = c_arg(other, i);
        other = c_raw(C_ADD, o, no);
    }
    char s1[120], s2[120];
    if(other && !cas_error && cas_text(area, s1, sizeof s1) >= 0 && cas_text(other, s2, sizeof s2) >= 0 && strcmp(s1, s2)) {
        aterm O[AT_MAX];
        int no = c_type(other) == C_ADD ? c_n(other) : 1;
        for(int i = 0; i < no; i++) O[i] = aterm_of(c_type(other) == C_ADD ? c_arg(other, i) : other);
        n = 0;
        snprintf(t, sizeof t, "= ");
        terms_text(O, no, t, sizeof t, ref, &n);
        cas_work_text("", t, ref, n);
    }
    cas_error = e0;
    return area;
}
static int64_t area_gcd(int64_t a, int64_t b) { while(b) { int64_t t = a % b; a = b; b = t; } return a < 0 ? -a : a; }
/* NOV4FIX1: h a sum of numbers and c b^(qx) (one base b): the unit b^(kx) (each q a whole multiple of k) and h
   as a polynomial in U, the unit (times a power of U when a q is negative); 0 unless it is a quadratic in U */
static cx area_exp_quad(cx h, int s, cx *unit, cx *kk, cx *base_out)
{
    h = cas_expand(h);
    int n = c_type(h) == C_ADD ? c_n(h) : 1;
    if(n > 8 || cas_error) return 0;
    cx coef[8], base = 0;
    int64_t qp[8], qq[8], gp = 0, lq = 1;
    bool ex[8];
    int ne = 0;
    for(int i = 0; i < n; i++) {
        cx t = c_type(h) == C_ADD ? c_arg(h, i) : h, P = 0, c = ONE;
        ex[i] = false;
        if(c_free_of(t, s)) { coef[i] = t; continue; }
        if(c_type(t) == C_MUL) {
            for(int j = 0; j < c_n(t); j++) {
                cx y = c_arg(t, j);
                if(c_free_of(y, s)) c = c_mul(c, y);
                else if(P) return 0;
                else P = y;
            }
        }
        else P = t;
        if(c_type(P) != C_POW || !c_free_of(c_arg(P, 0), s)) return 0;
        cx e = c_arg(P, 1);
        int64_t p = 1, q = 1;
        if(c_type(e) == C_SYM && c_kind(e) == s) ;
        else if(!(c_type(e) == C_MUL && c_n(e) == 2 && c_rational(c_arg(e, 0), &p, &q) && c_type(c_arg(e, 1)) == C_SYM && c_kind(c_arg(e, 1)) == s)) return 0;
        if(base && c_cmp(base, c_arg(P, 0))) return 0;
        base = c_arg(P, 0);
        coef[i] = c; qp[i] = p; qq[i] = q; ex[i] = true; ne++;
        gp = area_gcd(gp, p);
        lq = lq / area_gcd(lq, q) * q;
        if(lq > 1000 || gp > 1000) return 0;
    }
    if(ne < 2 || !gp) return 0;
    int m[8], mlo = 0, mhi = 0;
    for(int i = 0; i < n; i++) {
        m[i] = ex[i] ? (int)(qp[i] * lq / (qq[i] * gp)) : 0;
        if(m[i] < mlo) mlo = m[i];
        if(m[i] > mhi) mhi = m[i];
    }
    if(mhi - mlo != 2) return 0;
    cx g = ZERO, c3[3];
    for(int i = 0; i < n; i++) g = c_add(g, c_mul(coef[i], c_powi(USYM, m[i] - mlo)));
    g = cas_expand(g);
    if(cas_error || cas_poly(g, 20, c3, 2) != 2) return 0;
    if(area_val(c3[2]) < 0) g = cas_expand(c_neg(g));
    *kk = c_rat(gp, lq);
    *unit = c_pow(base, c_mul(*kk, c_sym(s)));
    *base_out = base;
    return cas_error ? 0 : g;
}
/* NOV4FIX1: where the curve f meets the line g next to the typed end (after it when To is the empty one), with
   the lines a student writes (AQA 7357/1 Jun20 Q15: e^x = 6 - e^(x/2), U = e^(x/2): U²+U-6 = 0 ...);
   0 and cas_area_why when they never meet */
static cx area_meet(cx f, cx g, int s, cx end, bool after)
{
    int e0 = cas_error;
    double e = area_val(end), d = after ? 1 : -1;
    char const *never = after ? "They never meet after From" : "They never meet before To";
    cas_work_text("", "\x06" "0 = \x06" "1", (cx[]){ f, g }, 2);
    cx h = cas_simplify(c_sub(f, g));
    if(!h || cas_error) { cas_error = e0; cas_area_why = never; return 0; }
    /* the first crossing from the typed end, by sign changes (it stops where the curve is undefined) */
    double xn = NAN, x0 = e + d * 1e-9, v0 = ival(h, s, x0);
    for(double dist = 0; dist < 200 && isnan(xn) && isfinite(v0); ) {
        double st = dist < 10 ? 0.005 : 0.05, x1 = x0 + d * st, v1 = ival(h, s, x1);
        if(!isfinite(v1)) break;
        if(v1 == 0 || (v0 < 0) != (v1 < 0)) {
            double lo = x0, hi = x1, vl = v0;
            for(int k = 0; k < 80 && v1 != 0; k++) {
                double mid = (lo + hi) / 2, vm = ival(h, s, mid);
                if(!isfinite(vm)) break;
                if(vm != 0 && (vm < 0) == (vl < 0)) { lo = mid; vl = vm; } else hi = mid;
            }
            xn = v1 == 0 ? x1 : (lo + hi) / 2;
            if(!(fabs(ival(h, s, xn)) < 1e-6 * (1 + fabs(v0)))) { xn = NAN; break; }     /* a jump, not a meeting */
        }
        x0 = x1; v0 = v1; dist += st;
    }
    cx unit, kk, base, Q = area_exp_quad(h, s, &unit, &kk, &base);
    if(Q) {
        /* a quadratic in U = e^(kx): factorise, a negative U rejected, x from each U */
        cas_work_text("", "u = \x06" "0: \x06" "1 = 0", (cx[]){ unit, Q }, 2);
        cx fac = cas_factor(Q);
        if(!cas_error && fac && (c_type(fac) == C_MUL || c_type(fac) == C_POW)) cas_work_text("", "\x06" "0 = 0", (cx[]){ fac }, 1);
        cas_error = e0;
        int w = cas_work_n();
        cx us = cas_solve(c_rel(R_EQ, Q, ZERO), 20);
        cas_work_trim(w);
        if(!us || cas_error || c_type(us) != C_LIST || !c_n(us)) { cas_error = e0; cas_area_why = never; return 0; }
        cx best = 0, xs[8];
        double bx = 0;
        int nx = 0;
        for(int i = 0; i < c_n(us) && i < 8; i++) {
            cx r = c_arg(us, i);
            if(!(area_val(r) > 0)) { cas_work_text("", "u = \x06" "0 rejected (\x06" "1 > 0)", (cx[]){ r, unit }, 2); continue; }
            cx x = cas_simplify(c_div(c_fn(F_LN, r), c_mul(kk, c_fn(F_LN, base)))), own = x;
            int64_t p, q, rp, rq;
            if(c_type(base) == C_SYM && c_kind(base) == S_E && c_rational(kk, &p, &q) && p == 1 && q <= 6 && c_rational(r, &rp, &rq))
                own = c_fn_raw(F_LN, c_powi(r, (int)q));
            if(cas_error || !x) { cas_error = e0; cas_area_why = never; return 0; }
            char s1[80], s2[80];
            if(cas_text(x, s1, sizeof s1) >= 0 && cas_text(own, s2, sizeof s2) >= 0 && strcmp(s1, s2))
                cas_work_text("", "u = \x06" "0: x = \x06" "1 = \x06" "2", (cx[]){ r, x, own }, 3);
            else cas_work_text("", "u = \x06" "0: x = \x06" "1", (cx[]){ r, own }, 2);
            xs[nx++] = own;
            double v = area_val(own);
            if((after ? v > e + 1e-9 : v < e - 1e-9) && (!best || fabs(v - e) < fabs(bx - e))) { best = own; bx = v; }
        }
        if(!best) { cas_area_why = never; return 0; }
        if(nx > 1) cas_work_text("", after ? "So To = \x06" "0" : "So From = \x06" "0", &best, 1);
        return best;
    }
    /* the exact solver: the root next to the typed end, when no crossing comes before it */
    int w = cas_work_n();
    cx r = cas_solve_turn(h, s);
    cas_work_trim(w);
    if(cas_error || !r || c_type(r) != C_LIST) { cas_error = e0; r = 0; }
    cx best = 0;
    double bx = 0;
    int nr = 0;
    for(int i = 0; r && i < c_n(r); i++) {
        cx x = c_arg(r, i);
        double v = area_val(x);
        if(c_has_float(x) || !isfinite(v)) continue;
        nr++;
        if((after ? v > e + 1e-9 : v < e - 1e-9) && (!best || fabs(v - e) < fabs(bx - e))) { best = x; bx = v; }
    }
    if(best && (isnan(xn) || fabs(bx - e) <= fabs(xn - e) + 1e-7)) {
        if(nr > 1 && nr <= 6) {
            char t[100];
            cx ref[6];
            int len = snprintf(t, sizeof t, "Meet at x = "), k = 0;
            for(int i = 0; i < c_n(r) && k < 6; i++) {
                cx x = c_arg(r, i);
                if(c_has_float(x) || !isfinite(area_val(x))) continue;
                len += snprintf(t + len, sizeof t - len, k ? ", \x06%c" : "\x06%c", '0' + k);
                ref[k++] = x;
            }
            cas_work_text("", t, ref, k);
            cas_work_text("", after ? "So To = \x06" "0" : "So From = \x06" "0", &best, 1);
        }
        else cas_work_text("", "Meet at x = \x06" "0", &best, 1);
        return best;
    }
    if(isfinite(xn)) {
        cx x = c_flt(xn);
        cas_work_text("", "Meet at x = \x06" "0 (no exact x: a decimal)", &x, 1);
        return x;
    }
    cas_area_why = never;
    return 0;
}
/* a value in a Working text: in brackets when it is a sum or negative ("π/2-(2-π/2)") */
static bool area_br(cx v) { return c_type(v) == C_ADD || cas_eval(v, NULL) < 0; }
cx cas_area_region(cx f, int s, cx lo, cx hi, int mode, cx g)
{
    cas_area_why = NULL;
    for(int q = 0; q < S_COUNT; q++)
        if(q != s && q != S_PI && q != S_E && (!c_free_of(f, q) || (g && !c_free_of(g, q)))) { cas_area_why = "Curve and Line: in x only"; return 0; }
    if(!lo || !hi) {
        /* NOV4FIX1: Line y= with an empty end: where the curve and the line meet */
        if(mode != 1 || !g || (!lo && !hi)) { cas_area_why = "Fill in From= or To="; return 0; }
        cx end = lo ? lo : hi;
        if(!isfinite(cas_eval(end, NULL)) || !c_free_of(end, s)) { cas_area_why = "From, To: numbers"; return 0; }
        cx m = area_meet(f, g, s, end, !hi);
        if(!m) return 0;
        if(!hi) hi = m; else lo = m;
    }
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL);
    if(!isfinite(a) || !isfinite(b) || !c_free_of(lo, s) || !c_free_of(hi, s)) { cas_area_why = "From, To: numbers"; return 0; }
    if(!(a < b)) { cas_area_why = "To must be more than From"; return 0; }
    for(int i = 0; i <= 400; i++) {
        double x = a + (b - a) * (i + 0.5 * (i == 0) - 0.5 * (i == 400)) / 400;
        if(!isfinite(ival(f, s, x))) { cas_area_why = "Curve undefined between From, To"; return 0; }
    }
    int e0 = cas_error, nw0 = cas_work_n();
    cx k = 0;
    if(mode == 2) {
        /* the line's height: the curve's at To, the same at From */
        cx ka = cas_simplify(cas_tidy(cas_simplify(cas_subst(f, s, lo)))), kb = cas_simplify(cas_tidy(cas_simplify(cas_subst(f, s, hi))));
        if(cas_error || !ka || !kb) return 0;
        double va = cas_eval(ka, NULL), vb = cas_eval(kb, NULL);
        if(!(fabs(va - vb) <= 1e-9 * (1 + fabs(va)))) { cas_area_why = "Not one height at From and To"; return 0; }
        k = kb;
        cas_work_text("", "Line: y = \x06" "0 = \x06" "1", (cx[]){ area_raw(f, s, hi), k }, 2);
    }
    else if(mode == 1) k = g;
    cx h = mode ? cas_simplify(c_sub(f, k)) : f;           /* curve - line */
    if(cas_error || !h) return 0;
    if(mode == 0) {
        bool was = cas_area_wanted;
        int st = 0;
        cas_area_wanted = true;
        cx t = cas_defint(f, s, lo, hi, &st);
        cas_area_wanted = was;
        if(t && !cas_error) {
            if(cas_area_n) return cas_area_val;
            return split_sum(cas_eval(t, NULL) < 0 ? cas_simplify(c_neg(t)) : t);
        }
        cas_error = e0;
    }
    else {
        /* where the curve meets the line between From and To (a touch is no crossing) */
        int nw = cas_work_n();
        cx r = cas_solve_turn(h, s), found[8], bp[10];
        if(cas_error || !r || c_type(r) != C_LIST) { cas_error = e0; r = 0; }
        cas_work_trim(nw);
        int nf = sign_changes(h, s, a, b, r, found, 8), nb = 0;
        double bx[10];
        bp[nb] = lo; bx[nb++] = a;
        for(int j = 0; j < nf && nb < 9; j++) {
            double x = cas_eval(found[j], NULL);
            if(x > a + 1e-9 * (b - a) && x < b - 1e-9 * (b - a) && x > bx[nb - 1] + 1e-9 * (b - a)) { bp[nb] = found[j]; bx[nb++] = x; }
        }
        bp[nb] = hi; bx[nb++] = b;
        bool flat = c_free_of(k, s);
        cx ref[CAS_WORK_REFS], R = 0;
        char t[100];
        int n;
        if(flat && nb == 2) {
            /* Rectangle: (π/4 - (-π/4)) × 1 = π/2 */
            R = cas_simplify(c_mul(k, c_sub(hi, lo)));
            if(cas_error || !R) { cas_error = e0; goto numeric; }
            ref[0] = hi; ref[1] = lo; ref[2] = k; ref[3] = R;
            snprintf(t, sizeof t, "Rectangle: (\x06" "0 - %s\x06" "1%s) \xa9 %s\x06" "2%s = \x06" "3",
                     a < 0 ? "(" : "", a < 0 ? ")" : "", area_br(k) ? "(" : "", area_br(k) ? ")" : "");
            cas_work_text("", t, ref, 4);
        }
        int nwf = cas_work_n();
        if(!flat && nb == 2) {
            /* NOV4FIX1: a sloped line or a curve: Area = ∫ (top - bottom) dx, as the mark scheme */
            double m = 0;
            for(int i = 1; i < 40; i++) m += ival(h, s, a + (b - a) * i / 40);
            cx A = area_between(m > 0 ? f : k, m > 0 ? k : f, s, lo, hi);
            if(A) return A;
            cas_work_trim(nwf);
            cas_error = e0;
        }
        cx F = cas_integrate(f, s);                         /* its Working: the identity, by parts ... */
        cx G = F && !cas_error ? (flat ? c_mul(k, c_sym(s)) : cas_integrate(k, s)) : 0;
        if(F && G && !cas_error) {
            F = cas_simplify(F);
            area_identity(f, s, nwf);
            /* ∫tan²x dx = tan x - x */
            ref[0] = f; n = 1;
            snprintf(t, sizeof t, "\xe6\xbb\x06" "0 dx = ");
            sum_text(F, t, sizeof t, ref, &n, true);
            cas_work_text("", t, ref, n);
            if(nb == 2) {
                double m = 0;
                for(int i = 1; i < 40; i++) m += ival(h, s, a + (b - a) * i / 40);
                bool above = m > 0;                         /* the curve above the line */
                cx I = cas_simplify(cas_tidy(cas_simplify(c_sub(cas_subst(F, s, hi), cas_subst(F, s, lo)))));
                if(!flat) R = cas_simplify(cas_tidy(cas_simplify(c_sub(cas_subst(G, s, hi), cas_subst(G, s, lo)))));
                if(cas_error || !I || !R) { cas_error = e0; goto numeric; }
                if(!flat) {
                    cas_work_text("", "\xe6\xbb\x06" "0 dx = \x06" "1", (cx[]){ k, G }, 2);
                    cas_work_text("", "[\x06" "0] from \x06" "1 to \x06" "2 = \x06" "3", (cx[]){ G, lo, hi, R }, 4);
                }
                /* [tan x - x] from -π/4 to π/4 = 2 - π/2 */
                n = 0;
                snprintf(t, sizeof t, "[");
                sum_text(F, t, sizeof t, ref, &n, true);
                snprintf(t + strlen(t), sizeof t - strlen(t), "] from \x06%c to \x06%c = ", '0' + n, '0' + n + 1);
                ref[n++] = lo; ref[n++] = hi;
                sum_text(split_sum(I), t, sizeof t, ref, &n, true);
                cas_work_text("", t, ref, n);
                cx A = cas_simplify(above ? c_sub(I, R) : c_sub(R, I)), p = above ? I : R, q = above ? R : I;
                if(cas_error || !A) { cas_error = e0; goto numeric; }
                n = 0;
                snprintf(t, sizeof t, "Area = %s", area_br(p) && c_type(p) != C_ADD ? "(" : "");
                sum_text(split_sum(p), t, sizeof t, ref, &n, true);
                snprintf(t + strlen(t), sizeof t - strlen(t), "%s - %s", area_br(p) && c_type(p) != C_ADD ? ")" : "", area_br(q) ? "(" : "");
                sum_text(split_sum(q), t, sizeof t, ref, &n, true);
                snprintf(t + strlen(t), sizeof t - strlen(t), "%s = ", area_br(q) ? ")" : "");
                sum_text(split_sum(A), t, sizeof t, ref, &n, true);
                cas_work_text("", t, ref, n);
                return split_sum(A);
            }
            /* it crosses the line: each part between the crossings, their sizes added */
            cx H = cas_simplify(c_sub(F, G)), piece[9], size[9];
            for(int j = 0; j + 1 < nb; j++) {
                cx p = cas_simplify(cas_tidy(cas_simplify(c_sub(cas_subst(H, s, bp[j + 1]), cas_subst(H, s, bp[j])))));
                double v = p && !cas_error ? cas_eval(p, NULL) : NAN;
                if(!isfinite(v)) { cas_error = e0; goto numeric; }
                piece[j] = p;
                size[j] = v < 0 ? cas_simplify(c_neg(p)) : p;
            }
            cx area = cas_simplify(c_sum(size, nb - 1));
            if(!area || cas_error) { cas_error = e0; goto numeric; }
            int len = snprintf(t, sizeof t, "Meets the line at x = ");
            for(int j = 1; j + 1 < nb && j <= 8; j++) len += snprintf(t + len, sizeof t - len, j > 1 ? ", \x06%c" : "\x06%c", '0' + j - 1);
            cas_work_text("", t, bp + 1, nb - 2);
            snprintf(t, sizeof t, "So the area is in %d parts:", nb - 1);
            cas_work(t, 0);
            for(int j = 0; j + 1 < nb; j++)
                cas_work_text("", "[\x06" "0] from \x06" "1 to \x06" "2 = \x06" "3", (cx[]){ H, bp[j], bp[j + 1], piece[j] }, 4);
            int nr = 0;
            len = snprintf(t, sizeof t, "Area = ");
            for(int j = 0; j + 1 < nb && nr < CAS_WORK_REFS - 1; j++) {
                bool neg = cas_eval(piece[j], NULL) < 0;
                len += snprintf(t + len, sizeof t - len, "%s%s\x06%c%s", j ? " + " : "", neg ? "|" : "", '0' + nr, neg ? "|" : "");
                ref[nr++] = piece[j];
            }
            snprintf(t + len, sizeof t - len, " = \x06%c", '0' + nr);
            ref[nr++] = area;
            cas_work_text("", t, ref, nr);
            return split_sum(area);
        }
        cas_error = e0;
    }
numeric:
    {
        cas_work_trim(nw0 + (mode == 2));       /* (the line's height stays) */
        double v = area_numeric(h, s, a, b);
        if(!isfinite(v)) { cas_area_why = "No exact or sure decimal area"; return 0; }
        cas_work("No exact integral: the area as a decimal", 0);
        return c_flt(v);
    }
}
