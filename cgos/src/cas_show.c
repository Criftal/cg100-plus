/* CG100+: a symbolic result written as Casio's natural display.
   Conventions (as the OS writes its own exact results, extended to letters):
   - a sum in a letter goes in descending powers, the constant last; a sum of
     numbers puts the rational part first and is one fraction: (6+√2)/2;
   - a term is sign, number, roots of numbers (one root per index: √6, not
     √2√3), π, letters and their powers, functions, then bracketed sums;
   - anything to a negative power, and the denominator of the coefficient, go
     under one fraction bar; x^(1/2) is √x, x^(1/n) an n-th root. */
#include "cas.h"
#include "math2d.h"
#include "eval.h"
#include <stdio.h>
#include <string.h>

static cursor_t *C;

static void show(cx a);
static void str(char const *s) { m2_insert_string(C, s); }
static void put_int(int64_t n)
{
    char b[24];
    snprintf(b, sizeof b, "%lld", (long long)n);
    str(b);
}

/* CQ1: ln 2 + ln 5 is written ln(10), (ln 3 - ln 2)/2 as ln(3/2)/2: the logs
   of whole numbers in one sum that share everything else become one log,
   shown through a stand-in symbol */
#define LN_SYM (S_F0 + 14)
static int64_t ln_p, ln_q;
static bool ln_busy;

static bool ln_term(cx t, cx *coef, cx *rest, int64_t *arg)
{
    int n = c_type(t) == C_MUL ? c_n(t) : 1;
    for(int i = 0; i < n; i++) {
        cx f = c_type(t) == C_MUL ? c_arg(t, i) : t;
        if(c_type(f) != C_FN || c_kind(f) != F_LN || !c_integer(c_arg(f, 0), arg) || *arg < 2) continue;
        cx r = c_div(t, f);
        *coef = c_int(1); *rest = r;
        if(c_type(r) == C_NUM) { *coef = r; *rest = c_int(1); }
        else if(c_type(r) == C_MUL && c_type(c_arg(r, 0)) == C_NUM) { *coef = c_arg(r, 0); *rest = c_div(r, *coef); }
        return true;
    }
    return false;
}

/* the sum a with its like logs as one (0: nothing to join); sets ln_p, ln_q */
static cx ln_joined(cx a)
{
    int n = c_n(a), first = -1, cnt = 0;
    if(n > 24) return 0;
    cx coef[24], rest[24];
    int64_t arg[24], K[24], D = 1, g = 0, p, q;
    bool in[24];
    for(int i = 0; i < n; i++) {
        in[i] = ln_term(c_arg(a, i), &coef[i], &rest[i], &arg[i]);
        if(in[i] && first < 0) first = i;
    }
    if(first < 0) return 0;
    {   /* WA1: a number beside ln(a)/ln(b) is k ln(b)/ln(b): 1 + ln 3/ln 2 shows as ln 6/ln 2 */
        cx r0 = rest[first], L;
        int64_t b, e;
        if(c_type(r0) == C_POW && c_integer(c_arg(r0, 1), &e) && e == -1 && c_type(L = c_arg(r0, 0)) == C_FN && c_kind(L) == F_LN
           && c_integer(c_arg(L, 0), &b) && b > 1)
            for(int i = 0; i < n; i++)
                if(!in[i] && c_type(c_arg(a, i)) == C_NUM) { in[i] = true; coef[i] = c_arg(a, i); rest[i] = r0; arg[i] = b; }
    }
    for(int i = 0; i < n; i++) {
        in[i] = in[i] && c_cmp(rest[i], rest[first]) == 0;
        if(!in[i]) continue;
        cnt++;
        c_rational(coef[i], &p, &q);
        int64_t x = D, y = q;
        while(y) { int64_t m = x % y; x = y; y = m; }
        if(D / x > 1000 / q) return 0;
        D = D / x * q;
    }
    if(cnt < 2) return 0;
    for(int i = 0; i < n; i++) {
        if(!in[i]) continue;
        c_rational(coef[i], &p, &q);
        K[i] = p * (D / q);
        int64_t x = g, y = K[i] < 0 ? -K[i] : K[i];
        while(y) { int64_t m = x % y; x = y; y = m; }
        g = x;
    }
    int64_t P = 1, Q = 1;
    for(int i = 0; i < n; i++) {
        if(!in[i]) continue;
        int64_t k = K[i] / g, *w = k > 0 ? &P : &Q;
        if(k < 0) k = -k;
        if(k > 40) return 0;
        for(int j = 0; j < k; j++) { if(*w > 1000000000 / arg[i]) return 0; *w *= arg[i]; }
    }
    int sign = 1;
    if(P == 1) { sign = -1; P = Q; Q = 1; }
    { int64_t x = P, y = Q; while(y) { int64_t m = x % y; x = y; y = m; } P /= x; Q /= x; }
    if(P == 1 && Q == 1) return 0;
    cx sum = c_mul(c_rat(sign * g, D), c_mul(c_sym(LN_SYM), rest[first]));
    for(int i = 0; i < n; i++) if(!in[i]) sum = c_add(sum, c_arg(a, i));
    ln_p = P; ln_q = Q;
    return sum;
}

extern bool cas_show_lower;
static void put_sym(int s)
{
    static char const *const names[S_F0 - 26] = {
        "\x90", "\xE6\x47", "r", "\xE6\x4F", "e", "\x7F\x50", "\x7F\x53", "C", "A", "B", "D", "n" };
    if(s == LN_SYM && ln_p) {                   /* CQ1: the one log a sum of logs was put into (put_sum) */
        m2_insert_char(C, TOK_LN);
        if(ln_q == 1) put_int(ln_p);
        else { m2_insert_frac(C); put_int(ln_p); m2_right(C); put_int(ln_q); m2_right(C); }
        str(")");
        return;
    }
    if(s >= S_F0) { str(cas_slot_name[s - S_F0] ? cas_slot_name[s - S_F0] : "?"); return; }
    /* UX4: the Formula Solver: G typed for g is shown as g (X stays: x is a letter of its own) */
    if(s < 26) { char t[2] = { (char)((cas_show_lower && s != 'X' - 'A' ? 'a' : 'A') + s), 0 }; str(t); }
    else str(names[s - 26]);
}
bool cas_show_lower;
bool cas_show_asis;                     /* NOV0FIX3 (cas.h) */
bool cas_show_posfirst;                 /* PFIX1: Show That's Working: a sum leads with a positive term (21-θ, not -θ+21) */
bool cas_show_work;                     /* PFIX1: a Working row: a fraction's bottom leads with a positive term, -60/(r²-r) is 60/(r-r²) */
static bool in_den;                     /* PFIX1: showing a fraction's bottom (cas_show_work) */
bool cas_show_tidy;                     /* UX9: a setup form's Result: e^(-x)(A cos x+B sin x), not (A cos x+B sin x)/e^x; sqrt(4-x^2), not sqrt(-x^2+4) */
static bool in_root;                    /* UX9: showing what is under a root (cas_show_tidy) */
static bool lt_num(cx a) { return c_type(a) == C_NUM || c_type(a) == C_FLT; }
bool cas_show_fsign;                    /* HOMES3: a negative decimal factor in a term gives the term its sign */
bool cas_show_paren;            /* HOMES2: lists as (1, 2, 3) (the Equation / Vector setups' Working) */

static bool is_sym(cx a, int s) { return c_type(a) == C_SYM && c_kind(a) == s; }

/* Degree of a term in the symbol s (0 if it is not a power of s times other things) */
static int degree(cx t, int s)
{
    int64_t n;
    if(is_sym(t, s)) return 1;
    if(c_type(t) == C_POW && is_sym(c_arg(t, 0), s) && c_integer(c_arg(t, 1), &n)) return (int)n;
    if(c_type(t) == C_MUL) {
        int d = 0;
        for(int i = 0; i < c_n(t); i++) d += degree(c_arg(t, i), s);
        return d;
    }
    return 0;
}

/* The letter a sum is ordered by: x, then theta, then the first of A-Z, r */
static int main_symbol(cx a)
{
    static int8_t const order[] = { S_X, S_THETA, 19 /* T */, 23 /* X */, 24 /* Y */, 25 /* Z */ };
    for(unsigned i = 0; i < sizeof order; i++) if(!c_free_of(a, order[i])) return order[i];
    for(int s = 0; s < 26; s++) if(!c_free_of(a, s)) return s;
    if(!c_free_of(a, S_R)) return S_R;
    if(!c_free_of(a, S_N)) return S_N;
    if(!c_free_of(a, S_F0 + 14)) return S_F0 + 14;     /* PFIX3: x-sub-n of an iteration's Working (cas_tools.c) */
    return -1;
}

/* t = sign * (p/q) * factors */
static int split(cx t, int *sign, int64_t *p, int64_t *q, cx *f, int max)
{
    int n = 0;
    *sign = 1; *p = 1; *q = 1;
    if(c_type(t) == C_NUM) c_rational(t, p, q);
    else if(c_type(t) == C_MUL) {
        int i = 0;
        if(c_type(c_arg(t, 0)) == C_NUM) { c_rational(c_arg(t, 0), p, q); i = 1; }
        for(; i < c_n(t) && n < max; i++) f[n++] = c_arg(t, i);
    }
    else f[n++] = t;
    if(*p < 0) { *sign = -1; *p = -*p; }
    return n;
}

static bool neg_exponent(cx e)
{
    int64_t p, q;
    if(c_rational(e, &p, &q)) return p < 0;
    if(!c_free_of(e, S_I)) return false;                /* e^(-i theta) stays a power */
    if(c_type(e) == C_MUL && c_rational(c_arg(e, 0), &p, &q)) return p < 0;
    return false;
}

static void put_float(double v)
{
    char b[40], *e;
    ev_num_text(v < 0 ? -v : v, 10, '-', b, sizeof b);
    if(v < 0) str("\x87");
    if((e = strchr(b, 'E'))) {
        *e++ = 0;
        str(b);
        str("\xE6\xF4\xE6\xF5");
        m2_insert_template(C, IT_POW);
        if(*e == '-') { str("\x87"); e++; }
        str(e);
        m2_right(C);
    }
    else str(b);
}

static void put_fn(cx a)
{
    static char const *const names[F_COUNT] = { NULL, NULL, NULL, NULL, NULL, NULL, "sinh(", "cosh(", "tanh(",
        "sinh\xe5\xca(", "cosh\xe5\xca(", "tanh\xe5\xca(", NULL, NULL, NULL };
    static uint16_t const toks[F_COUNT] = { TOK_SIN, TOK_COS, TOK_TAN, TOK_ASIN, TOK_ACOS, TOK_ATAN, 0, 0, 0, 0, 0, 0, TOK_LN, 0, 0 };
    int f = c_kind(a);
    if(f == F_FACT) {                       /* UX8: k!, (k+1)! */
        cx u = c_arg(a, 0);
        bool br = c_type(u) != C_SYM;
        if(br) str("(");
        show(u);
        str(br ? ")!" : "!");
        return;
    }
    if(f == F_ABS) {
        m2_insert_template(C, IT_ABS);
        show(c_arg(a, 0));
        m2_right(C);
        return;
    }
    if(toks[f]) m2_insert_char(C, toks[f]);
    else str(names[f]);
    show(c_arg(a, 0));
    str(")");
}

/* Does this need brackets as the base of a power? */
static bool plain_base(cx b)
{
    int64_t p, q;
    if(c_type(b) == C_SYM || c_type(b) == C_FN) return true;
    return c_rational(b, &p, &q) && q == 1 && p >= 0;
}

static void put_pow(cx b, cx e)
{
    int64_t p, q, bp, bq;
    if(c_rational(e, &p, &q) && p > 0 && q > 1 && !(cas_show_asis && c_type(b) == C_NUM)) {
        /* a root; a number under it takes the power inside: 2^(2/3) is the cube root of 4 */
        cx inside = b;
        bool whole = false;
        if(p > 1) {
            if(c_rational(b, &bp, &bq) && bq == 1 && bp > 0 && bp < 100 && p < 6) inside = c_powi(b, (int)p);
            else whole = true;
        }
        if(!whole) {
            if(q == 2) m2_insert_sqrt(C);
            else { m2_insert_template(C, IT_NROOT); put_int(q); m2_right(C); }
            bool was = in_root;
            in_root = cas_show_tidy;
            show(inside);
            in_root = was;
            m2_right(C);
            return;
        }
    }
    if(plain_base(b)) show(b);
    else { str("("); show(b); str(")"); }
    m2_insert_template(C, IT_POW);
    show(e);
    m2_right(C);
}

static void put_factor(cx f)
{
    switch(c_type(f)) {
    case C_SYM: put_sym(c_kind(f)); break;
    case C_POW: put_pow(c_arg(f, 0), c_arg(f, 1)); break;
    case C_FN: put_fn(f); break;
    case C_FLT: put_float(c_float(f)); break;
    case C_NUM: { int64_t p, q; c_rational(f, &p, &q); put_int(p); break; }
    default:
        if(c_type(f) == C_ADD && !ln_busy) {            /* CQ1: logs that join into one need no brackets */
            cx j = ln_joined(f);
            if(j && c_type(j) != C_ADD) { ln_busy = true; show(j); ln_busy = false; ln_p = 0; break; }
        }
        str("("); show(f); str(")"); break;
    }
}

/* Where a factor goes in a product: roots of numbers, pi, e and its powers,
   letters and their powers, i, functions, the rest */
static int rank(cx f)
{
    cx b = (c_type(f) == C_POW) ? c_arg(f, 0) : f;
    if(c_type(f) == C_POW && c_type(b) == C_NUM) return 0;
    if(c_type(f) == C_FLT) return 0;                /* UX4: a decimal leads, 4.123105626cos(x+75.96), not cos(...)4.12 */
    if(c_type(b) == C_SYM) {
        int s = c_kind(b);
        /* 2pi x, 6xe^(3x), 2xi: e alone sits with pi, e to a power after the letters */
        return s == S_PI ? 1 : s == S_E ? (c_type(f) == C_POW ? 3 : 1) : s == S_I ? 4 : 2;
    }
    if(c_type(b) == C_FN) return 5;
    return 6;
}

/* k times the factors (all with positive exponents), side by side */
static void put_product(int64_t k, cx *f, int n)
{
    int64_t p, q, bp, bq;
    if(k != 1 || n == 0) put_int(k);
    if(cas_show_asis && k != 1)                 /* NOV0FIX3: 2×9^(5/2), not 29^(5/2) */
        for(int i = 0; i < n; i++)
            if(c_type(f[i]) == C_POW && c_type(c_arg(f[i], 0)) == C_NUM) { str("\xa9"); break; }
    /* square roots of numbers: one root of their product */
    int64_t rad = 1;
    for(int i = 0; i < n; i++)
        if(c_type(f[i]) == C_POW && c_rational(c_arg(f[i], 0), &bp, &bq) && c_rational(c_arg(f[i], 1), &p, &q)
           && p == 1 && q == 2 && bq == 1 && rad < 1000000) { rad *= bp; f[i] = 0; }
    if(rad > 1) { m2_insert_sqrt(C); put_int(rad); m2_right(C); }
    for(int r = 0; r <= 6; r++)
        for(int i = 0; i < n; i++)
            if(f[i] && rank(f[i]) == r) put_factor(f[i]);
}

bool cas_show_logb;
/* PFIX4: ln of a whole number, or a sum of them (ln 10 = ln 2 + ln 5): that number, else 0 */
static int64_t ln_whole(cx a)
{
    if(c_type(a) == C_FN && c_kind(a) == F_LN) { int64_t b; return c_integer(c_arg(a, 0), &b) && b >= 2 ? b : 0; }
    if(c_type(a) != C_ADD) return 0;
    int64_t m = 1;
    for(int i = 0; i < c_n(a); i++) { int64_t b = ln_whole(c_arg(a, i)); if(!b || m > 100000) return 0; m *= b; }
    return m;
}

/* One term without its sign */
static void put_term(int64_t p, int64_t q, cx *f, int n)
{
    if(cas_show_logb && q == 1 && n == 2) {
        /* PFIX4: ln a / ln b as log_b a (log a when b is 10) */
        for(int k = 0; k < 2; k++) {
            cx d = f[k], l = f[1 - k];
            int64_t b;
            if(c_type(d) != C_POW || !c_is(c_arg(d, 1), -1) || !(b = ln_whole(c_arg(d, 0)))) continue;
            if(c_type(l) != C_FN || c_kind(l) != F_LN) continue;
            if(p != 1) put_int(p);
            if(b == 10) { m2_insert_char(C, TOK_LOG); show(c_arg(l, 0)); str(")"); return; }
            m2_insert_template(C, IT_LOGB);
            put_int(b);
            m2_right(C);
            show(c_arg(l, 0));
            m2_right(C);
            return;
        }
    }
    cx num[n + 1], den[n + 1];
    int nn = 0, nd = 0;
    for(int i = 0; i < n; i++) {
        if(c_type(f[i]) == C_POW && neg_exponent(c_arg(f[i], 1))
           && !((cas_show_posfirst || cas_show_tidy) && c_type(c_arg(f[i], 0)) == C_SYM && c_kind(c_arg(f[i], 0)) == S_E && !lt_num(c_arg(f[i], 1))))   /* PFIX1: Ae^(-kt) as typed (UX9: in every form's Result) */
            den[nd++] = c_pow(c_arg(f[i], 0), c_neg(c_arg(f[i], 1)));
        else num[nn++] = f[i];
    }
    if(q == 1 && nd == 0) { put_product(p, num, nn); return; }
    m2_insert_frac(C);
    if(p == 1 && nn == 1 && c_type(num[0]) == C_ADD) show(num[0]);     /* and alone on top */
    else put_product(p, num, nn);
    m2_right(C);
    if(q == 1 && nd == 1 && c_type(den[0]) == C_ADD) { bool was = in_den; in_den = cas_show_work; show(den[0]); in_den = was; }    /* a sum alone under the bar: no brackets */
    else put_product(q, den, nd);
    m2_right(C);
}

static void put_signed_term(cx t, bool first)
{
    int sign, n;
    int64_t p, q;
    cx f[24];
    if(c_type(t) == C_FLT) {
        double v = c_float(t);
        if(!first) str(v < 0 ? "-" : "+");
        else if(v < 0) str("\x87");
        put_float(v < 0 ? -v : v);
        return;
    }
    n = split(t, &sign, &p, &q, f, 24);
    if(cas_show_work && sign < 0 && q == 1) {
        /* PFIX1: -60/(r²-r) is 60/(r-r²): the sign into a bottom that has a negative term */
        int di = -1, nden = 0;
        for(int i = 0; i < n; i++)
            if(c_type(f[i]) == C_POW && neg_exponent(c_arg(f[i], 1))) { nden++; if(c_type(c_arg(f[i], 0)) == C_ADD && c_is(c_arg(f[i], 1), -1)) di = i; }
        if(nden == 1 && di >= 0) {
            cx b = c_arg(f[di], 0);
            bool negterm = false;
            for(int i = 0; i < c_n(b); i++) {
                int sg;
                int64_t p_, q_;
                cx f_[24];
                split(c_arg(b, i), &sg, &p_, &q_, f_, 24);
                if(sg < 0) negterm = true;
            }
            int e0 = cas_error;
            cx nb = negterm ? cas_expand(c_neg(b)) : 0;
            if(nb && !cas_error && c_type(nb) == C_ADD) { f[di] = c_pow(nb, c_int(-1)); sign = 1; }
            cas_error = e0;
        }
    }
    for(int i = 0; i < n && cas_show_fsign; i++)      /* HOMES3: -2.5e^x, not +-2.5e^x */
        if(c_type(f[i]) == C_FLT && c_float(f[i]) < 0) { f[i] = c_flt(-c_float(f[i])); sign = -sign; }
    if(n == 1 && c_type(f[0]) == C_ADD && p == 1 && q == 1) {
        /* a bracketed sum standing alone as a term */
        if(!first) str(sign < 0 ? "-" : "+");
        else if(sign < 0) str("\x87");
        str("("); show(f[0]); str(")");
        return;
    }
    if(!first) str(sign < 0 ? "-" : "+");
    else if(sign < 0) str("\x87");
    put_term(p, q, f, n);
}

bool cas_show_kfirst;               /* NOV1FIX3: the next sum shown has its constant first (7+√17cos(t+α)) */
static void put_sum(cx a)
{
    bool kfirst = cas_show_kfirst;
    cas_show_kfirst = false;
    if(!ln_busy) {
        cx j = ln_joined(a);
        if(j) { ln_busy = true; show(j); ln_busy = false; ln_p = 0; return; }
    }
    int n = c_n(a), s = main_symbol(a);
    cx t[n];
    int key[n];
    for(int i = 0; i < n; i++) {
        t[i] = c_arg(a, i);
        key[i] = (s >= 0) ? -degree(t[i], s) : (c_type(t[i]) == C_NUM ? -1 : !c_free_of(t[i], S_I) ? 1 : 0);   /* UX9: sqrt3+i, not i+sqrt3 */
        if(s >= 0 && c_free_of(t[i], s)) key[i] = 1000 + (c_type(t[i]) == C_NUM ? 1 : 0);   /* constants last */
        if(cas_show_ascending && s >= 0) key[i] = c_free_of(t[i], s) ? -1000 : degree(t[i], s);   /* series: 1+3x+3x^2 */
        if(kfirst && s >= 0 && c_free_of(t[i], s)) key[i] = -1000;
        int sg;
        int64_t p_, q_;
        cx f_[24];
        split(t[i], &sg, &p_, &q_, f_, 24);
        key[i] = 2 * key[i] + (sg < 0);                /* same degree: positive terms first (x ln x - x) */
    }
    for(int i = 1; i < n; i++) {                       /* stable sort by key */
        cx tt = t[i]; int k = key[i], j = i;
        while(j > 0 && key[j - 1] > k) { t[j] = t[j - 1]; key[j] = key[j - 1]; j--; }
        t[j] = tt; key[j] = k;
    }
    if(s >= 0 && n >= 2) {
        /* b^2-4ac rather than -4ac+b^2: when the terms are not all powers of
           one letter, a positive term leads */
        bool poly = true;
        for(int i = 0; i < n; i++) {
            cx c[2];
            if(cas_poly(t[i], s, c, 1) < 0 && degree(t[i], s) == 0) poly = false;
            for(int k = 0; k < 26; k++) if(k != s && !c_free_of(t[i], k)) poly = false;
        }
        int sign0, signi;
        int64_t p, q;
        cx f[24];
        split(t[0], &sign0, &p, &q, f, 24);
        if(!poly && sign0 < 0)
            for(int i = 1; i < n; i++) {
                int nf = split(t[i], &signi, &p, &q, f, 24);
                bool plain = true;            /* letters and their whole powers only: b^2, not a root */
                for(int k = 0; k < nf; k++) {
                    int64_t e;
                    if(!(c_type(f[k]) == C_SYM || (c_type(f[k]) == C_POW && c_type(c_arg(f[k], 0)) == C_SYM && c_integer(c_arg(f[k], 1), &e)))) plain = false;
                }
                if(signi > 0 && plain) { cx tt = t[i]; memmove(t + 1, t, i * sizeof *t); t[0] = tt; break; }
            }
    }
    if((cas_show_posfirst || in_den || in_root) && n >= 2) {
        /* PFIX1: a positive term leads (Show That's Working; a fraction's bottom in any Working) */
        int sg;
        int64_t p_, q_;
        cx f_[24];
        split(t[0], &sg, &p_, &q_, f_, 24);
        if(sg < 0)
            for(int i = 1; i < n; i++) {
                split(t[i], &sg, &p_, &q_, f_, 24);
                if(sg > 0) { cx tt = t[i]; memmove(t + 1, t, i * sizeof *t); t[0] = tt; break; }
            }
    }
    if(s < 0 && !cas_show_asis) {
        /* numbers only: one fraction over the common denominator */
        int64_t D = 1, p, q;
        int sign;
        cx f[24];
        bool ok = true;
        for(int i = 0; i < n; i++) {
            if(c_type(t[i]) == C_FLT) { ok = false; break; }
            int nf = split(t[i], &sign, &p, &q, f, 24);
            for(int j = 0; j < nf; j++) if(c_type(f[j]) == C_POW && neg_exponent(c_arg(f[j], 1))) ok = false;
            int64_t g = D, b = q;
            while(b) { int64_t r = g % b; g = b; b = r; }
            if(D / g > 1000000 / q) ok = false; else D = D / g * q;
        }
        if(ok && D > 1) {
            cx scaled = c_mul(a, c_int(D));
            m2_insert_frac(C);
            show(scaled);
            m2_right(C);
            put_int(D);
            m2_right(C);
            return;
        }
    }
    for(int i = 0; i < n; i++) put_signed_term(t[i], i == 0);
}

static void show(cx a)
{
    static char const *const rel[6] = { "=", "<", ">", "\x10", "\x12", "\x11" };
    switch(c_type(a)) {
    case C_ADD: put_sum(a); break;
    case C_REL:
        show(c_arg(a, 0));
        str(rel[c_kind(a)]);
        show(c_arg(a, 1));
        break;
    case C_LIST:
        if(cas_show_paren) {
            /* HOMES2: a vector (1, 2, 3); solutions k=2, k=-2 without brackets */
            bool rels = true;
            for(int i = 0; i < c_n(a); i++) if(c_type(c_arg(a, i)) != C_REL) rels = false;
            if(!rels) str("(");
            for(int i = 0; i < c_n(a); i++) { if(i) str(", "); show(c_arg(a, i)); }
            if(!rels) str(")");
            break;
        }
        str("{");
        for(int i = 0; i < c_n(a); i++) { if(i) str(","); show(c_arg(a, i)); }
        str("}");
        break;
    default: put_signed_term(a, true); break;
    }
}

void cas_show(cx a, expr_t *out)
{
    cursor_t c = { out, 0 };
    m2_clear(out);
    C = &c;
    show(a);
}
