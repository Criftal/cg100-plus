/* CG100+ symbolic core, part 7: series (CLC09 Maclaurin, CLC10 binomial).
   cas_series(f, s, n): the Maclaurin terms up to s^n, f^(k)(0)/k! each (exact,
   by repeated differentiation). cas_binomial(f, s, n, &valid): f = c (a + b s)^p
   expanded the same way, plus where it is valid (|s| < |a/b| when p is not a
   whole number >= 0; valid = 0 for every s). */
#include "cas.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define MAXN 12

static cx at0(cx d, int s)
{
    return cas_simplify(cas_subst(d, s, c_int(0)));
}

static cx series_(cx f, int s, int n, bool top);

cx cas_series(cx f, int s, int n) { return series_(f, s, n, true); }

/* PFIX1: "sin(5x) = 5x+..." (the series up to s^n, then the dots) */
static void series_line(cx t, cx st)
{
    cas_work_text("", "\x06" "0 = \x06" "1+\xe5\x94", (cx[]){ t, st }, 2);
}

/* a product: the factors' series multiplied, terms above s^n dropped.
   PFIX1: top: one Working line per factor's series (and per sin, cos, ... inside a sum), then the product */
static cx product_series(cx f, int s, int n, bool top)
{
    cx r = c_int(1), c[2 * MAXN + 2];
    for(int pass = 0; pass < 2; pass++)
    for(int i = 0; i < c_n(f); i++) {
        cx t = c_arg(f, i);
        bool below = c_type(t) == C_POW && c_type(c_arg(t, 1)) == C_NUM && c_float(c_arg(t, 1)) < 0;
        if(below != (pass == 1)) continue;          /* PFIX1: the top's factors, then the bottom's */
        cx st = c_free_of(t, s) ? t : series_(t, s, n, false);
        if(!st) return 0;
        if(top && !c_free_of(t, s)) {
            if(c_type(t) == C_ADD) {
                cx q[2];
                for(int j = 0; j < c_n(t); j++) {
                    cx u = c_arg(t, j), k = 0;
                    if(c_type(u) == C_MUL && c_type(c_arg(u, 0)) == C_NUM) { k = c_arg(u, 0); u = c_div(u, k); }
                    if(c_free_of(u, s) || cas_poly(u, s, q, MAXN) >= 0) continue;
                    cx su = series_(u, s, n, false);
                    if(!su) return 0;
                    series_line(u, su);
                }
            }
            series_line(t, st);
        }
        r = cas_expand(c_mul(r, st));
        int d = cas_poly(r, s, c, 2 * MAXN + 1);
        if(d < 0) return 0;
        cx keep[MAXN + 1];
        int nk = 0;
        for(int k = 0; k <= d && k <= n; k++) if(!c_is(c[k], 0)) keep[nk++] = c_mul(c[k], c_powi(c_sym(s), k));
        r = nk ? c_sum(keep, nk) : c_int(0);
    }
    return r;
}

static cx series_(cx f, int s, int n, bool top)
{
    if(n < 0 || n > MAXN) return 0;
    int nonconst = 0;
    if(c_type(f) == C_MUL) for(int i = 0; i < c_n(f); i++) if(!c_free_of(c_arg(f, i), s)) nonconst++;
    if(nonconst >= 2) {
        cx r = product_series(f, s, n, top);
        if(top && r) cas_work("Multiply the factors' series:", r);
        return r;
    }
    cx terms[MAXN + 1], d = f;
    int nt = 0;
    int64_t fact = 1;
    static char const *const lab[] = { "f(0)=", "f'(0)=", "f''(0)=", "f'''(0)=" };
    for(int k = 0; k <= n; k++) {
        if(k) { d = cas_simplify(cas_diff(d, s)); fact *= k; }
        if(cas_error) return 0;
        cx v = at0(d, s);
        if(cas_error) return 0;
        if(!isfinite(cas_eval(v, NULL)) && c_free_of(v, S_I)) {
            /* f or a derivative has no value at 0: no Maclaurin series */
            bool letters = false;
            for(int q = 0; q < 26; q++) if(!c_free_of(v, q)) letters = true;
            if(!letters) { cas_error = CAS_MATH; return 0; }
        }
        if(k < 4 && top) cas_work(lab[k], v);
        if(!c_is(v, 0)) terms[nt++] = c_mul(c_div(v, c_int(fact)), c_powi(c_sym(s), k));
    }
    return nt ? c_sum(terms, nt) : c_int(0);
}

/* f = c * (a + b s)^p ? */
static bool binom_form(cx f, int s, cx *c, cx *a, cx *b, cx *p)
{
    cx base = 0, k = c_int(1);
    int n = c_type(f) == C_MUL ? c_n(f) : 1;
    for(int i = 0; i < n; i++) {
        cx t = c_type(f) == C_MUL ? c_arg(f, i) : f;
        if(c_free_of(t, s)) { k = c_mul(k, t); continue; }
        if(base) return false;
        base = t;
    }
    if(!base) return false;
    cx e = c_int(1), lin = base;
    if(c_type(base) == C_POW) { lin = c_arg(base, 0); e = c_arg(base, 1); }
    if(!c_free_of(e, s)) return false;
    cx co[2];
    if(cas_poly(lin, s, co, 1) != 1) return false;
    *c = k; *a = co[0]; *b = co[1]; *p = e;
    return true;
}

cx cas_binomial(cx f, int s, int n, cx *valid)
{
    cx c, a, b, p;
    *valid = 0;
    if(!binom_form(f, s, &c, &a, &b, &p)) return 0;
    if(c_is(a, 0)) return 0;
    int64_t pn;
    bool whole = c_integer(p, &pn) && pn >= 0;
    /* UX4: written as taught, powers as powers (no caret) */
    cas_work_text("Expand", "(a+bx)\x04n\x03 with a = \x06" "0, b = \x06" "1, n = \x06" "2", (cx[]){ a, b, p }, 3);
    if(whole) { if(pn > MAXN) return 0; n = (int)pn; }
    else {
        cx r = c_fn(F_ABS, c_div(a, b));
        *valid = c_rel(R_LT, c_fn(F_ABS, c_sym(s)), r);
        cx w = c_mul(c_pow(a, p), c_pow(c_add(c_int(1), c_mul(c_div(b, a), c_sym(s))), p));
        cas_work_text("Write as", "a\x04n\x03(1+\x01" "b\x02" "a\x03x)\x04n\x03 = \x06" "0", &w, 1);
        cas_work_text("Valid while", "|\x01" "b\x02" "a\x03x| < 1: \x06" "0", valid, 1);
    }
    cx r = 0, terms[MAXN + 1];
    int nt = 0;
    /* coefficient k: c a^p C(p,k) (b/a)^k, C(p,k) = p(p-1)..(p-k+1)/k! */
    cx coef = c_mul(c, c_pow(a, p)), ratio = c_div(b, a);
    for(int k = 0; k <= n; k++) {
        if(k) coef = c_mul(coef, c_div(c_mul(c_sub(p, c_int(k - 1)), ratio), c_int(k)));
        if(cas_error) return 0;
        if(!c_is(coef, 0)) terms[nt++] = c_mul(coef, c_powi(c_sym(s), k));
    }
    r = nt ? c_sum(terms, nt) : c_int(0);
    return r;
}

//--- PFIX1: small angles ---------------------------------------------------------------------------
/* f with sin u ~ u, tan u ~ u, cos u ~ 1 - u^2/2 for u = k s (radians), written as a mark scheme has it:
   the approximations used, the substituted fraction, one fraction, factorised, cancelled, then y ~ ...
   (or, when it is not a polynomial after cancelling, the series to first and second order) */
#define APPROX "\xe6\xb1"
char const *cas_small_why;

static bool sa_trig(cx a, int s)
{
    return c_type(a) == C_FN && (c_kind(a) == F_SIN || c_kind(a) == F_COS || c_kind(a) == F_TAN) && !c_free_of(c_arg(a, 0), s);
}

static bool sa_has(cx a, int s)
{
    if(sa_trig(a, s)) return true;
    for(int i = 0; i < c_n(a); i++) if(sa_has(c_arg(a, i), s)) return true;
    return false;
}

/* every sin, cos, tan of s in a, in the order met; false: one is not of k s */
static bool sa_collect(cx a, int s, cx *t, int *n, int max)
{
    if(sa_trig(a, s)) {
        cx c[2];
        if(cas_poly(c_arg(a, 0), s, c, 1) != 1 || !c_is(c[0], 0)) return false;
        for(int i = 0; i < *n; i++) if(!c_cmp(t[i], a)) return true;
        if(*n < max) t[(*n)++] = a;
        return true;
    }
    for(int i = 0; i < c_n(a); i++) if(!sa_collect(c_arg(a, i), s, t, n, max)) return false;
    return true;
}

static cx sa_approx(cx a)
{
    cx u = c_arg(a, 0);
    return c_kind(a) == F_COS ? c_sub(c_int(1), c_div(c_mul(u, u), c_int(2))) : u;
}

static cx sa_sub(cx a, int s)
{
    if(sa_trig(a, s)) return sa_approx(a);
    int n = c_n(a);
    if(!n || n > 24 || !sa_has(a, s)) return a;
    cx v[24];
    for(int i = 0; i < n; i++) v[i] = sa_sub(c_arg(a, i), s);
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

/* a = top / bottom: numbers p/q split, negative powers to the bottom */
static void sa_split(cx a, cx *top, cx *bot)
{
    cx t[24], b[24];
    int nt = 0, nb = 0, n = c_type(a) == C_MUL ? c_n(a) : 1;
    for(int i = 0; i < n && i < 24; i++) {
        cx f = c_type(a) == C_MUL ? c_arg(a, i) : a;
        int64_t p, q;
        if(c_type(f) == C_NUM && c_rational(f, &p, &q)) { t[nt++] = c_int(p); if(q != 1) b[nb++] = c_int(q); }
        else if(c_type(f) == C_POW && c_type(c_arg(f, 1)) == C_NUM && c_float(c_arg(f, 1)) < 0) b[nb++] = c_pow(c_arg(f, 0), c_neg(c_arg(f, 1)));
        else t[nt++] = f;
    }
    *top = nt ? c_prod(t, nt) : c_int(1);
    *bot = nb ? c_prod(b, nb) : c_int(1);
}

/* a sum with fractions in it as one fraction: 1-x^2/2 = (2-x^2)/2 */
static cx sa_clear(cx a)
{
    if(c_type(a) != C_ADD) return a;
    int64_t L = 1, p, q;
    for(int i = 0; i < c_n(a); i++) {
        cx t = c_arg(a, i), k = c_type(t) == C_NUM ? t : c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM ? c_arg(t, 0) : 0;
        if(!k || !c_rational(k, &p, &q) || q == 1) continue;
        int64_t g = L, b = q;
        while(b) { int64_t r = g % b; g = b; b = r; }
        if(L / g > 1000000 / q) return a;
        L = L / g * q;
    }
    if(L == 1) return a;
    return c_raw(C_MUL, (cx[]){ c_rat(1, L), cas_expand(c_mul(a, c_int(L))) }, 2);
}

/* the substituted line as Casio text: the question's own shape, each sin, cos, tan replaced */
typedef struct { char t[100]; int n; cx ref[CAS_WORK_REFS]; int nr; bool ok; } satext_t;

static void sa_put(satext_t *o, char const *s)
{
    while(*s) { if(o->n >= (int)sizeof o->t - 1) { o->ok = false; return; } o->t[o->n++] = *s++; }
    o->t[o->n] = 0;
}
static void sa_ref(satext_t *o, cx v)
{
    if(o->nr >= CAS_WORK_REFS) { o->ok = false; return; }
    char r[3] = { 6, (char)('0' + o->nr), 0 };
    o->ref[o->nr++] = v;
    sa_put(o, r);
}
static void sa_int(satext_t *o, int64_t k)
{
    char d[24];
    int n = 0;
    do { d[n++] = (char)('0' + k % 10); k /= 10; } while(k && n < 20);
    char r[24];
    for(int i = 0; i < n; i++) r[i] = d[n - 1 - i];
    r[n] = 0;
    sa_put(o, r);
}

static void sa_expr(satext_t *o, cx a, int s, bool alone);

static bool sa_neg(cx t)
{
    if(c_type(t) == C_NUM) return c_float(t) < 0;
    return c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM && c_float(c_arg(t, 0)) < 0;
}

/* one factor of a product (with something beside it: sums and replaced cos in brackets) */
static void sa_factor(satext_t *o, cx f, int s, bool alone, bool prev)
{
    if(sa_trig(f, s)) {
        cx u = c_arg(f, 0);
        bool cs = c_kind(f) == F_COS, br = !alone && (cs || c_type(u) != C_SYM || prev);
        if(br) sa_put(o, "(");
        if(cs) { sa_put(o, "1-\x01"); sa_ref(o, u); sa_put(o, "\x04" "2\x03\x02" "2\x03"); }
        else sa_ref(o, u);
        if(br) sa_put(o, ")");
        return;
    }
    if(!sa_has(f, s)) { sa_ref(o, f); return; }
    if(c_type(f) == C_ADD) { if(!alone) sa_put(o, "("); sa_expr(o, f, s, true); if(!alone) sa_put(o, ")"); return; }
    int64_t e;
    if(c_type(f) == C_POW && c_integer(c_arg(f, 1), &e) && e > 1) {
        cx b = c_arg(f, 0);
        if(sa_trig(b, s) && c_kind(b) != F_COS && c_type(c_arg(b, 0)) == C_SYM) sa_ref(o, c_arg(b, 0));
        else { sa_put(o, "("); sa_expr(o, b, s, true); sa_put(o, ")"); }
        sa_put(o, "\x04"); sa_int(o, e); sa_put(o, "\x03");
        return;
    }
    o->ok = false;                  /* a root or a function of a trig: no shape to keep */
}

/* a positive term: number, factors, over the factors with negative powers */
static void sa_term(satext_t *o, cx t, int s, bool alone)
{
    cx f[24], d[24];
    int nf = 0, nd = 0, n = c_type(t) == C_MUL ? c_n(t) : 1;
    int64_t p = 1, q = 1;
    for(int i = 0; i < n && i < 24; i++) {
        cx x = c_type(t) == C_MUL ? c_arg(t, i) : t, ex = c_type(x) == C_POW ? c_arg(x, 1) : 0;
        if(c_type(x) == C_NUM) { if(!c_rational(x, &p, &q)) o->ok = false; if(p < 0) p = -p; }
        else if(ex && c_type(ex) == C_NUM && c_float(ex) < 0) d[nd++] = c_pow(c_arg(x, 0), c_neg(ex));
        else f[nf++] = x;
    }
    bool frac = nd || q != 1;
    if(frac) sa_put(o, "\x01");
    if(p != 1 || !nf) sa_int(o, p);
    for(int i = 0; i < nf; i++) sa_factor(o, f[i], s, (frac || alone) && nf == 1 && p == 1, i > 0);
    if(frac) {
        sa_put(o, "\x02");
        if(q != 1) sa_int(o, q);
        for(int i = 0; i < nd; i++) sa_factor(o, d[i], s, nd == 1 && q == 1, i > 0);
        sa_put(o, "\x03");
    }
}

static void sa_expr(satext_t *o, cx a, int s, bool alone)
{
    if(c_type(a) != C_ADD) {
        if(sa_neg(a)) sa_put(o, "\x87");
        sa_term(o, a, s, alone && !sa_neg(a));
        return;
    }
    for(int i = 0; i < c_n(a); i++) {
        cx t = c_arg(a, i);
        bool ng = sa_neg(t);
        if(i) sa_put(o, ng ? "-" : "+");
        else if(ng) sa_put(o, "\x87");
        sa_term(o, t, s, !ng);              /* -cos 2x: -(1-(2x)^2/2) */
    }
}

/* NOV2FIX2: how many terms the substituted line has (each term of f replaced on its own) */
static int sa_count(cx f, int s)
{
    int n = c_type(f) == C_ADD ? c_n(f) : 1, k = 0;
    for(int i = 0; i < n; i++) { cx t = cas_expand(sa_sub(c_type(f) == C_ADD ? c_arg(f, i) : f, s)); k += c_type(t) == C_ADD ? c_n(t) : 1; }
    return k;
}

/* NOV2FIX2: the first (1+u)^p in a, u a sum in s with no constant (p not whole), or 0 */
static cx sa_root(cx a, int s)
{
    int64_t e;
    if(c_type(a) == C_POW && c_type(c_arg(a, 0)) == C_ADD && !c_free_of(c_arg(a, 0), s)
       && c_type(c_arg(a, 1)) == C_NUM && !c_integer(c_arg(a, 1), &e)) return a;
    if(c_type(a) == C_ADD || c_type(a) == C_MUL)
        for(int i = 0; i < c_n(a); i++) { cx r = sa_root(c_arg(a, i), s); if(r) return r; }
    return 0;
}
/* "sqrt(1-x^2/2)=(1+u)^(1/2), u=-x^2/2: ~ 1+u/2 = 1-x^2/4" (with the u^2 term when u has an x term) */
static void sa_binomial(cx N, int s)
{
    int e0 = cas_error;
    cx P = sa_root(N, s);
    if(!P) return;
    cx base = c_arg(P, 0), p = c_arg(P, 1), u = cas_expand(c_sub(base, c_int(1)));
    cx co[MAXN + 1];
    int64_t a, b;
    if(!c_free_of(cas_subst(u, s, c_int(0)), s) || !c_is(cas_simplify(cas_subst(u, s, c_int(0))), 0) || !c_rational(p, &a, &b)) return;
    bool lin = cas_poly(u, s, co, MAXN) >= 1 && !c_is(co[1], 0);
    cx to2 = series_(P, s, 2, false);
    if(!to2 || cas_error) { cas_error = e0; return; }
    char t[100];
    int n = snprintf(t, sizeof t, "\x06" "0=(1+u)\x04\x06" "1\x03, u=\x06" "2: " APPROX " 1");
    int64_t aa = a < 0 ? -a : a;
    if(aa == 1) n += snprintf(t + n, sizeof t - n, "%s\x01u\x02%d\x03", a < 0 ? "-" : "+", (int)b);
    else n += snprintf(t + n, sizeof t - n, "%s\x01%du\x02%d\x03", a < 0 ? "-" : "+", (int)aa, (int)b);
    if(lin) n += snprintf(t + n, sizeof t - n, "+\x06" "3u\x04" "2\x03");
    snprintf(t + n, sizeof t - n, "=\x06" "4");
    cx k2 = cas_simplify(c_div(c_mul(p, c_sub(p, c_int(1))), c_int(2)));
    cas_work_text("Expand:", t, (cx[]){ P, p, u, k2, to2 }, 5);
}

cx cas_smallangle(cx f, int s)
{
    cx tr[CAS_WORK_REFS];
    int nt = 0;
    cas_small_why = NULL;
    if(!sa_has(f, s)) { cas_small_why = "No sin, cos or tan of x to replace"; return 0; }
    cx ft, fb;
    sa_split(f, &ft, &fb);
    if(!sa_collect(ft, s, tr, &nt, 6) || !sa_collect(fb, s, tr, &nt, 6)) { cas_small_why = "Small angles: sin, cos, tan of kx only"; return 0; }
    /* Small angles: sin 5x ~ 5x, cos 2x ~ 1-(2x)^2/2, tan x ~ x (the ones used, as the question writes them) */
    {
        satext_t o = { .ok = true };
        for(int i = 0; i < nt; i++) {
            if(i) sa_put(&o, ", ");
            sa_ref(&o, tr[i]);
            sa_put(&o, " " APPROX " ");
            sa_factor(&o, tr[i], s, true, false);
        }
        if(o.ok) cas_work_text("Small angles:", o.t, o.ref, o.nr);
        else for(int i = 0; i < nt; i++) cas_work_text(i ? "" : "Small angles:", "\x06" "0 " APPROX " \x06" "1", (cx[]){ tr[i], sa_approx(tr[i]) }, 2);
    }
    cx g = sa_sub(f, s);
    if(cas_error) return 0;
    {
        satext_t o = { .ok = true };
        sa_expr(&o, f, s, true);
        if(o.ok) cas_work_text("Substitute:", o.t, o.ref, o.nr);
        else cas_work("Substitute:", g);
    }
    /* one fraction N/D, factorised, cancelled */
    cx nt1, nb1, dt1, db1;
    sa_split(sa_clear(cas_together(sa_sub(ft, s))), &nt1, &nb1);
    sa_split(sa_clear(cas_together(sa_sub(fb, s))), &dt1, &db1);
    cx N = cas_expand(c_mul(nt1, db1)), D = cas_expand(c_mul(nb1, dt1));
    if(cas_error) return 0;
    if(!c_is(D, 1)) {
        cas_work_text("One fraction:", "\x01\x06" "0\x02\x06" "1\x03", (cx[]){ N, D }, 2);
        cx FN = cas_factor(N), FD = cas_factor(D);
        if(!cas_error && (c_cmp(FN, N) || c_cmp(FD, D)))
            cas_work_text("Factorise:", "\x01\x06" "0\x02\x06" "1\x03", (cx[]){ FN, FD }, 2);
    }
    else if(!sa_root(N, s) || sa_count(f, s) != (c_type(N) == C_ADD ? c_n(N) : 1)) cas_work("Expand:", N);    /* NOV2FIX2: not when it expands nothing (a root of 1+u, the terms as substituted) */
    if(c_is(D, 1)) sa_binomial(N, s);       /* NOV2FIX2: a root of 1+u: the binomial step */
    cx r = cas_together(c_div(N, D));
    if(cas_error) return 0;
    cx rt, rb;
    sa_split(r, &rt, &rb);
    cx q1[MAXN + 1], q2[MAXN + 1];
    int d0 = cas_poly(D, s, q1, MAXN), d1 = cas_poly(rb, s, q2, MAXN);
    if(!c_is(D, 1) && d1 >= 0 && d1 < d0) cas_work("Cancel:", r);       /* a factor of the bottom went */    cx co[MAXN + 1];
    if(cas_poly(r, s, co, MAXN) >= 0) {
        cas_work_text("", "y " APPROX " \x06" "0", &r, 1);
        return r;
    }
    /* not a polynomial: the simplest fraction stays, and its series says y ~ a + bx */
    cx s1 = series_(r, s, 1, false), s2 = s1 ? series_(r, s, 2, false) : 0;
    if(!s1 || cas_error) return r;
    cas_work_text("To first order:", "y " APPROX " \x06" "0", &s1, 1);
    if(s2 && c_cmp(s2, s1)) cas_work_text("To second order:", "y " APPROX " \x06" "0", &s2, 1);
    /* NOV2FIX2: the answer to the order the small-angle forms give (cos x ~ 1-x^2/2: the x^2 term counts) */
    return s2 && !cas_error ? s2 : s1;
}
