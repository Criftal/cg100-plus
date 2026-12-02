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
            cas_work("By parts: u=", T); cas_work("dv/dx=", P); cas_work("v=", V);
            cas_work("uv - \xe6\xbb" "" "v(du/dx)dx, with v(du/dx)=", du);
        }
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
        cas_work("F(x)=", F);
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
void cas_area_check(cx f, int s, cx F, cx lo, cx hi)
{
    cas_area_n = 0;
    cas_area_val = 0;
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

