/* CG100+: the symbolic core. See cas.h for the model. */
#include "cas.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.7182818284590452354
#endif

typedef struct { uint8_t type, sub; uint16_t n; uint32_t a; } cnode;
typedef struct { int64_t p, q; } cnum;

static cnode *N;
static uint16_t *K;
static cnum *Q;
static int nn, nk, nq, NMAX, KMAX, QMAX;
int cas_mem_hit;
int cas_gen;                        /* PERF2: counts cas_reset()s: a kept cx is good while this is the same */                    /* PERF2: set (never cleared here) when the arena ran out: gt_exact_points redoes that point alone */
int cas_error;
char const *cas_why;            /* UX3: what the first CAS_MATH was, where it is known (1/0, 0^0, ln 0, tan 90) */
#define MATH_WHY(w) (cas_error ? 0 : (cas_why = (w))), cas_error = CAS_MATH

#define T(x)     (N[x].type)
#define NC(x)    (N[x].n)
#define CH(x, i) (K[N[x].a + (i)])
#define ZERO 1
#define ONE 2
#define MINUS1 3
#define TWO 4
#define HALF 5

//--- Arena -------------------------------------------------------------------------

bool cas_init(int nodes, int kids, int nums)
{
    if(N) return true;
    NMAX = nodes ? nodes : 12000;
    KMAX = kids ? kids : 30000;
    QMAX = nums ? nums : 4000;
    N = malloc(NMAX * sizeof *N);
    K = malloc(KMAX * sizeof *K);
    Q = malloc(QMAX * sizeof *Q);
    if(!N || !K || !Q) { free(N); free(K); free(Q); N = NULL; return false; }
    cas_reset();
    return true;
}

static cx mk(int type, int sub, int n, cx const *ch)
{
    if(nn >= NMAX || nk + n > KMAX) { cas_error = cas_mem_hit = CAS_MEMORY; return ZERO; }
    N[nn].type = type; N[nn].sub = sub; N[nn].n = n; N[nn].a = nk;
    for(int i = 0; i < n; i++) K[nk++] = ch[i];
    return nn++;
}

static cx mknum(int64_t p, int64_t q)
{
    if(nn >= NMAX || nq >= QMAX) { cas_error = cas_mem_hit = CAS_MEMORY; return ZERO; }
    N[nn].type = C_NUM; N[nn].sub = 0; N[nn].n = 0; N[nn].a = nq;
    Q[nq].p = p; Q[nq].q = q; nq++;
    return nn++;
}

void cas_reset(void)
{
    if(!N && !cas_init(0, 0, 0)) return;
    nn = 1; nk = 0; nq = 0;
    cas_gen++;
    cas_error = CAS_OK;
    cas_why = NULL;
    mknum(0, 1); mknum(1, 1); mknum(-1, 1); mknum(2, 1); mknum(1, 2);
}

//--- Exact numbers -----------------------------------------------------------------

static int64_t gcd64(int64_t a, int64_t b)
{
    if(a < 0) a = -a;
    if(b < 0) b = -b;
    while(b) { int64_t t = a % b; a = b; b = t; }
    return a;
}

/* r = a op b in lowest terms; false on overflow */
static bool q_norm(cnum *r, int64_t p, int64_t q)
{
    if(q == 0) return false;
    if(q < 0) { if(p == INT64_MIN || q == INT64_MIN) return false; p = -p; q = -q; }
    int64_t g = gcd64(p, q);
    if(g > 1) { p /= g; q /= g; }
    r->p = p; r->q = q;
    return true;
}
static bool q_add(cnum *r, cnum a, cnum b)
{
    int64_t g = gcd64(a.q, b.q), x, y, s, d;
    if(__builtin_mul_overflow(a.p, b.q / g, &x) || __builtin_mul_overflow(b.p, a.q / g, &y)
       || __builtin_add_overflow(x, y, &s) || __builtin_mul_overflow(a.q, b.q / g, &d)) return false;
    return q_norm(r, s, d);
}
static bool q_mul(cnum *r, cnum a, cnum b)
{
    int64_t g1 = gcd64(a.p, b.q), g2 = gcd64(b.p, a.q), x, y;
    if(g1 == 0) g1 = 1;
    if(g2 == 0) g2 = 1;
    if(__builtin_mul_overflow(a.p / g1, b.p / g2, &x) || __builtin_mul_overflow(a.q / g2, b.q / g1, &y)) return false;
    return q_norm(r, x, y);
}
static double q_d(cnum a) { return (double)a.p / (double)a.q; }

cx c_rat(int64_t p, int64_t q)
{
    cnum r;
    if(!q_norm(&r, p, q)) { if(q) cas_error = CAS_MATH; else MATH_WHY("It divides by 0"); return ZERO; }
    if(r.q == 1) {
        if(r.p == 0) return ZERO;
        if(r.p == 1) return ONE;
        if(r.p == -1) return MINUS1;
        if(r.p == 2) return TWO;
    }
    if(r.p == 1 && r.q == 2) return HALF;
    return mknum(r.p, r.q);
}
cx c_int(int64_t n) { return c_rat(n, 1); }

cx c_flt(double d)
{
    if(nn >= NMAX || nq >= QMAX) { cas_error = cas_mem_hit = CAS_MEMORY; return ZERO; }
    N[nn].type = C_FLT; N[nn].sub = 0; N[nn].n = 0; N[nn].a = nq;
    memcpy(&Q[nq].p, &d, sizeof d); Q[nq].q = 1; nq++;
    return nn++;
}

static cnum qv(cx a) { return Q[N[a].a]; }
double c_float(cx a)
{
    if(T(a) == C_NUM) return q_d(qv(a));
    double d = NAN;
    if(T(a) == C_FLT) memcpy(&d, &Q[N[a].a].p, sizeof d);
    return d;
}
static bool isnum(cx a) { return T(a) == C_NUM || T(a) == C_FLT; }

cx c_sym(int s) { return mk(C_SYM, s, 0, NULL); }

int c_type(cx a) { return T(a); }
int c_kind(cx a) { return N[a].sub; }
int c_n(cx a) { return (T(a) <= C_SYM) ? 0 : NC(a); }
cx c_arg(cx a, int i) { return CH(a, i); }
bool c_rational(cx a, int64_t *p, int64_t *q)
{
    if(T(a) != C_NUM) return false;
    *p = qv(a).p; *q = qv(a).q;
    return true;
}
bool c_integer(cx a, int64_t *n) { int64_t q; return c_rational(a, n, &q) && q == 1; }
bool c_is(cx a, int64_t n) { int64_t v; return c_integer(a, &v) && v == n; }

//--- Order ---------------------------------------------------------------------------

int c_cmp(cx a, cx b)
{
    if(a == b) return 0;
    int ta = T(a), tb = T(b);
    if(isnum(a) && isnum(b)) {
        if(ta == C_NUM && tb == C_NUM) {
            /* exact comparison of fractions */
            cnum x = qv(a), y = qv(b);
            if(x.p == y.p && x.q == y.q) return 0;
            int64_t l, r;
            if(!__builtin_mul_overflow(x.p, y.q, &l) && !__builtin_mul_overflow(y.p, x.q, &r))
                return l < r ? -1 : l > r ? 1 : 0;
            double d = q_d(x) - q_d(y);
            return d < 0 ? -1 : d > 0 ? 1 : (x.p < y.p ? -1 : 1);
        }
        double d = c_float(a) - c_float(b);
        return d < 0 ? -1 : d > 0 ? 1 : (ta < tb ? -1 : ta > tb ? 1 : 0);
    }
    if(isnum(a)) return -1;
    if(isnum(b)) return 1;
    if(ta != tb) return ta < tb ? -1 : 1;
    if(ta == C_SYM) return N[a].sub < N[b].sub ? -1 : N[a].sub > N[b].sub ? 1 : 0;
    if(ta == C_FN || ta == C_REL) {
        if(N[a].sub != N[b].sub) return N[a].sub < N[b].sub ? -1 : 1;
    }
    int na = NC(a), nb = NC(b);
    for(int i = 0; i < na && i < nb; i++) {
        int c = c_cmp(CH(a, i), CH(b, i));
        if(c) return c;
    }
    return na < nb ? -1 : na > nb ? 1 : 0;
}

bool c_free_of(cx a, int sym)
{
    if(T(a) == C_SYM) return N[a].sub != sym;
    if(T(a) <= C_FLT) return true;
    for(int i = 0; i < NC(a); i++)
        if(!c_free_of(CH(a, i), sym)) return false;
    return true;
}

bool c_has_float(cx a)
{
    if(T(a) == C_FLT) return true;
    if(T(a) <= C_SYM) return false;
    for(int i = 0; i < NC(a); i++)
        if(c_has_float(CH(a, i))) return true;
    return false;
}

//--- Sums ----------------------------------------------------------------------------

/* t = coef * rest (rest has no leading number) */
static void split_term(cx t, cnum *coef, cx *rest)
{
    coef->p = 1; coef->q = 1;
    *rest = t;
    if(T(t) == C_MUL && T(CH(t, 0)) == C_NUM) {
        *coef = qv(CH(t, 0));
        *rest = (NC(t) == 2) ? CH(t, 1) : mk(C_MUL, 0, NC(t) - 1, &CH(t, 1));
    }
}

static cx with_coef(cnum c, cx rest)
{
    if(c.p == 1 && c.q == 1) return rest;
    cx k = c_rat(c.p, c.q);
    if(T(rest) == C_MUL) {
        int n = NC(rest);
        cx v[n + 1];
        v[0] = k;
        for(int i = 0; i < n; i++) v[i + 1] = CH(rest, i);
        return mk(C_MUL, 0, n + 1, v);
    }
    cx v[2] = { k, rest };
    return mk(C_MUL, 0, 2, v);
}

cx c_sum(cx const *v, int n)
{
    int m = 0;
    for(int i = 0; i < n; i++) m += (T(v[i]) == C_ADD) ? NC(v[i]) : 1;
    if(m == 0) return ZERO;
    cx rest[m];
    cnum coef[m];
    cnum cst = { 0, 1 };
    double fsum = 0;
    bool isf = false;
    int k = 0;
    for(int i = 0; i < n; i++) {
        int cnt = (T(v[i]) == C_ADD) ? NC(v[i]) : 1;
        for(int j = 0; j < cnt; j++) {
            cx t = (T(v[i]) == C_ADD) ? CH(v[i], j) : v[i];
            if(T(t) == C_NUM) {
                if(isf) fsum += q_d(qv(t));
                else if(!q_add(&cst, cst, qv(t))) { isf = true; fsum = q_d(cst) + q_d(qv(t)); }
            }
            else if(T(t) == C_FLT) {
                if(!isf) { isf = true; fsum = q_d(cst); }
                fsum += c_float(t);
            }
            else { split_term(t, &coef[k], &rest[k]); k++; }
        }
    }
    /* sort by rest, merge equal */
    for(int i = 1; i < k; i++) {
        cx r = rest[i]; cnum c = coef[i];
        int j = i;
        while(j > 0 && c_cmp(rest[j - 1], r) > 0) { rest[j] = rest[j - 1]; coef[j] = coef[j - 1]; j--; }
        rest[j] = r; coef[j] = c;
    }
    cx out[k + 1];
    int o = 0;
    out[o++] = ZERO;                        /* place of the constant */
    for(int i = 0; i < k; ) {
        cnum c = coef[i];
        int j = i + 1;
        bool over = false;
        double fc = q_d(c);
        while(j < k && c_cmp(rest[j], rest[i]) == 0) {
            if(!over && !q_add(&c, c, coef[j])) over = true;
            fc += q_d(coef[j]);
            j++;
        }
        if(over) { cx pr[2] = { c_flt(fc), rest[i] }; out[o++] = c_prod(pr, 2); }
        else if(c.p != 0) out[o++] = (j == i + 1 && c.p == 1 && c.q == 1) ? rest[i] : with_coef(c, rest[i]);
        i = j;
    }
    cx cst_node = isf ? c_flt(fsum) : c_rat(cst.p, cst.q);
    bool has_c = isf ? (fsum != 0) : (cst.p != 0);
    if(o == 1) return cst_node;
    if(!has_c) { if(o == 2) return out[1]; return mk(C_ADD, 0, o - 1, out + 1); }
    out[0] = cst_node;
    return mk(C_ADD, 0, o, out);
}

cx c_add(cx a, cx b) { cx v[2] = { a, b }; return c_sum(v, 2); }
cx c_neg(cx a) { return c_mul(MINUS1, a); }
cx c_sub(cx a, cx b) { return c_add(a, c_neg(b)); }

//--- Products --------------------------------------------------------------------------

cx c_prod(cx const *v, int n)
{
    int m = 0;
    for(int i = 0; i < n; i++) m += (T(v[i]) == C_MUL) ? NC(v[i]) : 1;
    if(m == 0) return ONE;
    cx base[m], ex[m], orig[m];
    cnum c = { 1, 1 };
    double fc = 1;
    bool isf = false;
    int k = 0;
    for(int i = 0; i < n; i++) {
        int cnt = (T(v[i]) == C_MUL) ? NC(v[i]) : 1;
        for(int j = 0; j < cnt; j++) {
            cx t = (T(v[i]) == C_MUL) ? CH(v[i], j) : v[i];
            if(T(t) == C_NUM) {
                if(qv(t).p == 0) return ZERO;
                if(!isf && !q_mul(&c, c, qv(t))) { isf = true; fc = q_d(c) * q_d(qv(t)); c.p = c.q = 1; }
                else if(isf) fc *= q_d(qv(t));
            }
            else if(T(t) == C_FLT) {
                if(!isf) { isf = true; fc = q_d(c); c.p = c.q = 1; }
                fc *= c_float(t);
            }
            else {
                orig[k] = t;
                if(T(t) == C_POW) { base[k] = CH(t, 0); ex[k] = CH(t, 1); }
                else { base[k] = t; ex[k] = ONE; }
                k++;
            }
        }
    }
    for(int i = 1; i < k; i++) {
        cx b = base[i], e = ex[i], og = orig[i];
        int j = i;
        while(j > 0 && c_cmp(base[j - 1], b) > 0) { base[j] = base[j - 1]; ex[j] = ex[j - 1]; orig[j] = orig[j - 1]; j--; }
        base[j] = b; ex[j] = e; orig[j] = og;
    }
    cx out[k + 1];
    int o = 1;
    bool again = false;
    for(int i = 0; i < k; ) {
        int j = i + 1;
        while(j < k && c_cmp(base[j], base[i]) == 0) j++;
        if(j == i + 1) out[o++] = orig[i];
        else {
            cx e = c_sum(&ex[i], j - i);
            cx f = c_pow(base[i], e);
            if(isnum(f) || T(f) == C_MUL) again = true;
            if(!c_is(f, 1)) out[o++] = f;
        }
        i = j;
    }
    cx cn = isf ? c_flt(fc) : c_rat(c.p, c.q);
    if(again) {
        out[0] = cn;
        return c_prod(out, o);
    }
    if(isf && fc == 0) return c_flt(0);
    bool has_c = isf || !(c.p == 1 && c.q == 1);
    if(o == 1) return cn;
    if(!has_c) { if(o == 2) return out[1]; return mk(C_MUL, 0, o - 1, out + 1); }
    if(o == 2 && T(out[1]) == C_ADD) {
        /* a number times one sum goes into the sum: 2(x+1) = 2x+2, -(1-x) = x-1
           (so a sum has one form; a factorised result is built raw by cas_factor) */
        int cnt = NC(out[1]);
        cx t[cnt];
        for(int i = 0; i < cnt; i++) t[i] = c_mul(cn, CH(out[1], i));
        return c_sum(t, cnt);
    }
    out[0] = cn;
    return mk(C_MUL, 0, o, out);
}

cx c_mul(cx a, cx b) { cx v[2] = { a, b }; return c_prod(v, 2); }
cx c_div(cx a, cx b) { return c_mul(a, c_pow(b, MINUS1)); }
cx c_powi(cx a, int n) { return c_pow(a, c_int(n)); }
cx c_sqrt(cx a) { return c_pow(a, HALF); }

//--- Powers ------------------------------------------------------------------------------

/* n^k for a fraction and a whole k; false on overflow */
static bool q_powi(cnum *r, cnum a, int64_t k)
{
    cnum b = a, acc = { 1, 1 };
    if(k < 0) {
        if(a.p == 0) return false;
        b.p = a.q; b.q = a.p;
        if(b.q < 0) { b.p = -b.p; b.q = -b.q; }
        k = -k;
    }
    while(k) {
        if(k & 1) { if(!q_mul(&acc, acc, b)) return false; }
        k >>= 1;
        if(k && !q_mul(&b, b, b)) return false;
    }
    *r = acc;
    return true;
}

/* (a positive whole number)^(p/q), 0 < p/q, as coefficient * product of
   prime^(fraction in (0,1)): the factors are appended to out. */
static int root_factors(int64_t a, int64_t p, int64_t q, cnum *coef, cx *out, int max)
{
    int o = 0;
    int64_t f = 2, tries = 0;
    while(a > 1 && o < max) {
        int e = 0;
        if(f * f > a || tries > 30000) { f = a; }
        while(a % f == 0) { a /= f; e++; }
        if(e) {
            /* f^(e p / q) = f^whole * f^(rem/q) */
            int64_t ep = e * p, whole = ep / q, rem = ep % q;
            cnum fq = { f, 1 }, t;
            if(whole && (!q_powi(&t, fq, whole) || !q_mul(coef, *coef, t))) return -1;
            if(rem) out[o++] = mk(C_POW, 0, 2, (cx[]){ c_int(f), c_rat(rem, q) });
        }
        f += (f == 2) ? 1 : 2;
        tries++;
    }
    return o;
}

cx c_pow(cx a, cx b)
{
    int64_t bp, bq;
    if(c_is(b, 1)) return a;
    if(c_is(b, 0)) {
        if(c_is(a, 0)) { MATH_WHY("0 to the power 0 has no value"); return ZERO; }
        return ONE;
    }
    if(c_is(a, 1)) return ONE;
    if(T(a) == C_FLT || (T(b) == C_FLT && isnum(a))) {
        if(isnum(b)) return c_flt(pow(c_float(a), c_float(b)));
    }
    if(T(a) == C_NUM && c_rational(b, &bp, &bq)) {
        cnum x = qv(a), r;
        if(x.p == 0) {
            if(bp < 0) { MATH_WHY("It divides by 0"); return ZERO; }
            return ZERO;
        }
        if(bq == 1) {
            if(bp > -4096 && bp < 4096 && q_powi(&r, x, bp)) return c_rat(r.p, r.q);
            return c_flt(pow(q_d(x), (double)bp));
        }
        /* a root: sign, then numerator and denominator over their primes */
        bool neg = x.p < 0;
        if(neg) x.p = -x.p;
        if(bp < 0) { int64_t t = x.p; x.p = x.q; x.q = t; bp = -bp; }
        cnum coef = { 1, 1 };
        cx fac[40];
        int n1 = root_factors(x.p, bp, bq, &coef, fac + 1, 18);
        if(n1 < 0) return c_flt(pow(q_d(qv(a)), (double)bp / bq));
        /* 1/d^(p/q) = d^(-ceil) * d^(frac): per prime, done by root_factors on d^(q*ceil - p) / d^ceil */
        int n2 = 0;
        if(x.q > 1) {
            int64_t up = (bp + bq - 1) / bq;                 /* ceil(p/q) */
            cnum dq = { x.q, 1 }, t;
            if(!q_powi(&t, dq, -up) || !q_mul(&coef, coef, t)) return c_flt(pow(q_d(qv(a)), (double)bp / bq));
            int64_t rem = up * bq - bp;                      /* d^(rem/q), 0 <= rem < q */
            if(rem) {
                n2 = root_factors(x.q, rem, bq, &coef, fac + 1 + n1, 18);
                if(n2 < 0) return c_flt(pow(q_d(qv(a)), (double)bp / bq));
            }
        }
        int n = 1 + n1 + n2;
        fac[0] = c_rat(coef.p, coef.q);
        if(neg) {
            /* (-1)^(p/q): i for a square root, a sign for an odd root */
            if(bq == 2) fac[n++] = c_sym(S_I);
            else if(bq % 2 == 1) { if(bp % 2) fac[n++] = MINUS1; }
            else fac[n++] = mk(C_POW, 0, 2, (cx[]){ MINUS1, c_rat(bp % (2 * bq), bq) });
        }
        return c_prod(fac, n);
    }
    if(T(a) == C_SYM && N[a].sub == S_I && c_integer(b, &bp)) {
        int k = (int)(((bp % 4) + 4) % 4);
        return k == 0 ? ONE : k == 1 ? a : k == 2 ? MINUS1 : c_neg(a);
    }
    if(T(a) == C_POW) {
        /* (x^y)^n: whole n always; (x^(1/2))^2 = x comes out of this too */
        if(c_integer(b, &bp)) return c_pow(CH(a, 0), c_mul(CH(a, 1), b));
    }
    if(T(a) == C_MUL) {
        if(c_integer(b, &bp)) {
            int n = NC(a);
            cx v[n];
            for(int i = 0; i < n; i++) v[i] = c_pow(CH(a, i), b);
            return c_prod(v, n);
        }
        /* (c * rest)^b with c a positive number: c^b * rest^b */
        if(T(CH(a, 0)) == C_NUM && qv(CH(a, 0)).p > 0 && T(b) == C_NUM) {
            cx rest = (NC(a) == 2) ? CH(a, 1) : mk(C_MUL, 0, NC(a) - 1, &CH(a, 1));
            cx v[2] = { c_pow(CH(a, 0), b), c_pow(rest, b) };
            return c_prod(v, 2);
        }
    }
    if(T(a) == C_SYM && N[a].sub == S_E) {
        /* e^(ln x) = x, e^(k ln x) = x^k */
        if(T(b) == C_FN && N[b].sub == F_LN) return CH(b, 0);
        if(T(b) == C_MUL && NC(b) == 2 && T(CH(b, 0)) == C_NUM && T(CH(b, 1)) == C_FN && N[CH(b, 1)].sub == F_LN)
            return c_pow(CH(CH(b, 1), 0), CH(b, 0));
    }
    cx v[2] = { a, b };
    return mk(C_POW, 0, 2, v);
}

//--- Functions ---------------------------------------------------------------------------

/* a = (p/q) * pi ? */
static bool pi_multiple(cx a, int64_t *p, int64_t *q)
{
    if(c_is(a, 0)) { *p = 0; *q = 1; return true; }
    if(T(a) == C_SYM && N[a].sub == S_PI) { *p = 1; *q = 1; return true; }
    if(T(a) == C_MUL && NC(a) == 2 && T(CH(a, 0)) == C_NUM && T(CH(a, 1)) == C_SYM && N[CH(a, 1)].sub == S_PI)
        return c_rational(CH(a, 0), p, q);
    return false;
}

/* sin(k pi/12), k = 0..6 */
static cx sin12(int k)
{
    switch(k) {
    case 0: return ZERO;
    case 1: return c_mul(c_rat(1, 4), c_sub(c_sqrt(c_int(6)), c_sqrt(TWO)));
    case 2: return HALF;
    case 3: return c_mul(HALF, c_sqrt(TWO));
    case 4: return c_mul(HALF, c_sqrt(c_int(3)));
    case 5: return c_mul(c_rat(1, 4), c_add(c_sqrt(c_int(6)), c_sqrt(TWO)));
    default: return ONE;
    }
}
static cx sin_k12(int k)       /* sin(k pi/12), any k */
{
    k = ((k % 24) + 24) % 24;
    int a = k % 12;
    cx s = sin12(a <= 6 ? a : 12 - a);
    return k < 12 ? s : c_neg(s);
}

/* Does the expression start with a minus sign (a negative leading number)? */
static bool negative_lead(cx a)
{
    if(T(a) == C_NUM) return qv(a).p < 0;
    if(T(a) == C_FLT) return c_float(a) < 0;
    if(T(a) == C_MUL) return negative_lead(CH(a, 0));
    if(T(a) == C_ADD) {
        /* a sum takes the sign of its first term with a letter: 1-x is -(x-1),
           so that sin(1-x) and -sin(x-1) are the same tree */
        for(int i = 0; i < NC(a); i++) if(!isnum(CH(a, i))) return negative_lead(CH(a, i));
        return false;
    }
    return false;
}

static double fn_eval(int f, double x)
{
    switch(f) {
    case F_SIN: return sin(x); case F_COS: return cos(x); case F_TAN: return tan(x);
    case F_ASIN: return asin(x); case F_ACOS: return acos(x); case F_ATAN: return atan(x);
    case F_SINH: return sinh(x); case F_COSH: return cosh(x); case F_TANH: return tanh(x);
    case F_ASINH: return asinh(x); case F_ACOSH: return acosh(x); case F_ATANH: return atanh(x);
    case F_LN: return log(x); case F_ABS: return fabs(x);
    case F_FACT: return tgamma(x + 1);
    }
    return NAN;
}

static bool has_asin(cx a)
{
    if(T(a) == C_FN && N[a].sub == F_ASIN) return true;
    if(T(a) <= C_SYM) return false;
    for(int i = 0; i < NC(a); i++) if(has_asin(CH(a, i))) return true;
    return false;
}

cx c_fn(int f, cx a)
{
    int64_t p, q;
    if(T(a) == C_FLT) return c_flt(fn_eval(f, c_float(a)));
    if(f == F_FACT) {
        /* UX8: n! of a whole number is its value; of anything else it stays n! */
        int64_t n;
        if(c_integer(a, &n)) {
            if(n < 0 || n > 20) { cas_error = CAS_MATH; return ZERO; }
            int64_t r = 1;
            for(int64_t k = 2; k <= n; k++) r *= k;
            return c_int(r);
        }
        if(T(a) == C_NUM) { cas_error = CAS_MATH; return ZERO; }
        return mk(C_FN, f, 1, &a);
    }
    /* odd and even functions: the sign comes out */
    static uint8_t const parity[F_COUNT] = { 1, 2, 1, 1, 0, 1, 1, 2, 1, 1, 0, 1, 0, 2, 0 };   /* 1 odd, 2 even */
    if(parity[f] && negative_lead(a)) {
        cx r = c_fn(f, c_neg(a));
        return parity[f] == 1 ? c_neg(r) : r;
    }
    if(f <= F_TAN && pi_multiple(a, &p, &q) && 12 % q == 0) {
        int k = (int)(((p * (12 / q)) % 24 + 24) % 24);
        if(f == F_SIN) return sin_k12(k);
        if(f == F_COS) return sin_k12(k + 6);
        cx c = sin_k12(k + 6);
        if(c_is(c, 0)) { MATH_WHY("tan is undefined there (cos is 0)"); return ZERO; }
        return c_div(sin_k12(k), c);
    }
    if(f >= F_ASIN && f <= F_ATAN && !c_has_float(a)) {
        /* exact angles: the values k pi/12 on [0, pi/2] (negative ones by the sign rule above) */
        if(f == F_ACOS) {
            /* UX4: only an exact angle is written through sin: cos\xe5\xca(-1/4) stays, not pi/2+sin\xe5\xca(1/4) */
            cx as = c_fn(F_ASIN, a);
            if(!has_asin(as)) return c_sub(c_mul(HALF, c_sym(S_PI)), as);
            return mk(C_FN, f, 1, &a);
        }
        bool symbols = false;
        for(int s = 0; s < S_COUNT && !symbols; s++)
            if(s != S_PI && s != S_E && !c_free_of(a, s)) symbols = true;
        if(!symbols) {
            for(int k = 0; k <= 6; k++) {
                cx val = (f == F_ASIN) ? sin_k12(k) : (k == 6 ? 0 : c_div(sin_k12(k), sin_k12(k + 6)));
                if(val && c_cmp(val, a) == 0) return c_mul(c_rat(k, 12), c_sym(S_PI));
            }
        }
    }
    if((f == F_SINH || f == F_TANH || f == F_ASINH || f == F_ATANH || f == F_ASIN || f == F_ATAN) && c_is(a, 0)) return ZERO;
    if(f == F_COSH && c_is(a, 0)) return ONE;
    if(f == F_ABS) {
        if(T(a) == C_NUM) return a;                        /* negative ones went above */
        if(T(a) == C_SYM && (N[a].sub == S_PI || N[a].sub == S_E)) return a;
    }
    if(f == F_LN) {
        if(c_is(a, 1)) return ZERO;
        if(T(a) == C_SYM && N[a].sub == S_E) return ONE;
        if(T(a) == C_POW && T(CH(a, 0)) == C_SYM && N[CH(a, 0)].sub == S_E) return CH(a, 1);
        if(T(a) == C_NUM) {
            cnum x = qv(a);
            if(x.p <= 0) { MATH_WHY("ln of 0 or a negative number"); return ZERO; }
            /* ln(n/d) = sum e ln(prime) - ...: so that logs of numbers collect */
            cx terms[40];
            int o = 0;
            for(int side = 0; side < 2; side++) {
                int64_t v = side ? x.q : x.p, fct = 2, tries = 0;
                while(v > 1 && o < 38) {
                    int e = 0;
                    if(fct * fct > v || tries > 30000) fct = v;
                    while(v % fct == 0) { v /= fct; e++; }
                    if(e) {
                        cx ln = mk(C_FN, F_LN, 1, (cx[]){ c_int(fct) });
                        terms[o++] = c_mul(c_int(side ? -e : e), ln);
                    }
                    fct += (fct == 2) ? 1 : 2;
                    tries++;
                }
            }
            return c_sum(terms, o);
        }
        /* ln of a number times roots of numbers: ln(2*3^(1/2)) = ln 2 + (1/2) ln 3 */
        if(T(a) == C_POW && T(CH(a, 0)) == C_NUM && T(CH(a, 1)) == C_NUM && qv(CH(a, 0)).p > 0)
            return c_mul(CH(a, 1), c_fn(F_LN, CH(a, 0)));
        if(T(a) == C_MUL) {
            bool all = true;
            for(int i = 0; i < NC(a); i++) {
                cx t = CH(a, i);
                if(!((T(t) == C_NUM && qv(t).p > 0) || (T(t) == C_POW && T(CH(t, 0)) == C_NUM && T(CH(t, 1)) == C_NUM && qv(CH(t, 0)).p > 0)))
                    all = false;
            }
            if(all) {
                int n = NC(a);
                cx v[n];
                for(int i = 0; i < n; i++) v[i] = c_fn(F_LN, CH(a, i));
                return c_sum(v, n);
            }
        }
    }
    return mk(C_FN, f, 1, &a);
}

cx c_raw(int type, cx const *v, int n) { return mk(type, 0, n, v); }
cx c_fn_raw(int f, cx a) { return mk(C_FN, f, 1, &a); }     /* NOV1FIX3: cos(2pi) kept as written (the limits put in) */
cx c_rel(int kind, cx a, cx b) { cx v[2] = { a, b }; return mk(C_REL, kind, 2, v); }
cx c_list(cx const *v, int n) { return mk(C_LIST, 0, n, v); }

//--- Numbers out -------------------------------------------------------------------------

double cas_eval(cx a, double const *sv)
{
    switch(T(a)) {
    case C_NUM: case C_FLT: return c_float(a);
    case C_SYM:
        if(N[a].sub == S_PI) return M_PI;
        if(N[a].sub == S_E) return M_E;
        if(N[a].sub == S_I) return NAN;
        if(N[a].sub == S_INF) return INFINITY;
        return sv ? sv[N[a].sub] : NAN;
    case C_ADD: { double s = 0; for(int i = 0; i < NC(a); i++) s += cas_eval(CH(a, i), sv); return s; }
    case C_MUL: { double s = 1; for(int i = 0; i < NC(a); i++) s *= cas_eval(CH(a, i), sv); return s; }
    case C_POW: {
        double b = cas_eval(CH(a, 0), sv), e = cas_eval(CH(a, 1), sv);
        int64_t p, q;
        /* an odd root of a negative number is real: (-8)^(1/3) = -2 */
        if(b < 0 && c_rational(CH(a, 1), &p, &q) && q % 2 == 1) return ((p % 2) ? -1 : 1) * pow(-b, e);
        return pow(b, e); }
    case C_FN: return fn_eval(N[a].sub, cas_eval(CH(a, 0), sv));
    }
    return NAN;
}

//--- Text out (Python / SymPy syntax) ------------------------------------------------------

static char const *const fn_names[F_COUNT] = { "sin", "cos", "tan", "asin", "acos", "atan", "sinh", "cosh", "tanh",
    "asinh", "acosh", "atanh", "log", "Abs", "factorial" };
static char const *const sym_names[S_COUNT - 26] = { "x", "theta", "r", "pi", "E", "I", "oo", "C", "K1", "K2", "K3", "n",
    "F0", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "F13", "F14" };
char const *cas_slot_name[15];
static char const *const rel_names[6] = { "==", "<", ">", "<=", ">=", "!=" };

static int put(char *out, int n, int size, char const *s)
{
    while(*s && n + 1 < size) out[n++] = *s++;
    if(size > 0) out[n < size ? n : size - 1] = 0;
    return n;
}

static int text(cx a, char *out, int n, int size)
{
    char buf[48];
    switch(T(a)) {
    case C_NUM: {
        cnum x = qv(a);
        if(x.q == 1) snprintf(buf, sizeof buf, x.p < 0 ? "(%lld)" : "%lld", (long long)x.p);
        else snprintf(buf, sizeof buf, "(%lld/%lld)", (long long)x.p, (long long)x.q);
        return put(out, n, size, buf); }
    case C_FLT:
        snprintf(buf, sizeof buf, "(%.17g)", c_float(a));
        return put(out, n, size, buf);
    case C_SYM:
        if(N[a].sub < 26) { buf[0] = 'A' + N[a].sub; buf[1] = 0; return put(out, n, size, buf); }
        return put(out, n, size, sym_names[N[a].sub - 26]);
    case C_ADD: case C_MUL:
        n = put(out, n, size, "(");
        for(int i = 0; i < NC(a); i++) {
            if(i) n = put(out, n, size, T(a) == C_ADD ? "+" : "*");
            n = text(CH(a, i), out, n, size);
        }
        return put(out, n, size, ")");
    case C_POW:
        n = put(out, n, size, "(");
        n = text(CH(a, 0), out, n, size);
        n = put(out, n, size, "**");
        n = text(CH(a, 1), out, n, size);
        return put(out, n, size, ")");
    case C_FN:
        n = put(out, n, size, fn_names[N[a].sub]);
        n = put(out, n, size, "(");
        n = text(CH(a, 0), out, n, size);
        return put(out, n, size, ")");
    case C_REL:
        n = text(CH(a, 0), out, n, size);
        n = put(out, n, size, rel_names[N[a].sub]);
        return text(CH(a, 1), out, n, size);
    case C_LIST:
        n = put(out, n, size, "[");
        for(int i = 0; i < NC(a); i++) {
            if(i) n = put(out, n, size, ",");
            n = text(CH(a, i), out, n, size);
        }
        return put(out, n, size, "]");
    }
    return n;
}

int cas_text(cx a, char *out, int size)
{
    if(size > 0) out[0] = 0;
    return text(a, out, 0, size);
}

//--- Text in: the calculator's ASCII line form ------------------------------------------------

//--- Ans ---------------------------------------------------------------------------
/* A symbolic answer outlives cas_reset() as bytes: preorder type, sub, n,
   16 bytes for a number, then the operands. */
static uint8_t ans_buf[4096];
static int ans_len = -1;            /* -1: Ans is the evaluator's number; -2: too large to keep */
cx (*cas_number_ans)(void);

static int save(cx a, int at)
{
    if(at < 0 || at + 4 + (int)sizeof(cnum) > (int)sizeof ans_buf) return -1;
    int t = T(a), n = c_n(a);
    ans_buf[at++] = t; ans_buf[at++] = N[a].sub;
    ans_buf[at++] = n & 255; ans_buf[at++] = n >> 8;
    if(t == C_NUM || t == C_FLT) { memcpy(ans_buf + at, &Q[N[a].a], sizeof(cnum)); return at + sizeof(cnum); }
    for(int i = 0; i < n && at >= 0; i++) at = save(CH(a, i), at);
    return at;
}

static cx load(int *at)
{
    uint8_t const *b = ans_buf + *at;
    int t = b[0], sub = b[1], n = b[2] | b[3] << 8;
    *at += 4;
    if(t == C_NUM || t == C_FLT) {
        cnum q; memcpy(&q, ans_buf + *at, sizeof q); *at += sizeof q;
        if(t == C_NUM) return c_rat(q.p, q.q);
        double d; memcpy(&d, &q.p, sizeof d); return c_flt(d);
    }
    if(t == C_SYM) return c_sym(sub);
    if(n > 64) { cas_error = cas_mem_hit = CAS_MEMORY; return ZERO; }
    cx v[64];
    for(int i = 0; i < n; i++) v[i] = load(at);
    switch(t) {
    case C_FN: return c_fn(sub, v[0]);
    case C_POW: return c_pow(v[0], v[1]);
    case C_MUL: return c_prod(v, n);
    case C_ADD: return c_sum(v, n);
    case C_REL: return c_rel(sub, v[0], v[1]);
    default: return c_list(v, n);
    }
}

void cas_set_ans(cx a)
{
    ans_len = a ? save(a, 0) : -1;
    if(a && ans_len < 0) ans_len = -2;
}
bool cas_ans_symbolic(void) { return ans_len != -1; }

static cx ans(void)
{
    if(ans_len >= 0) { int at = 0; return load(&at); }
    if(ans_len == -2 || !cas_number_ans) { cas_error = cas_mem_hit = CAS_MEMORY; return ZERO; }
    return cas_number_ans();
}

static char const *ps;
static cx p_rel(void);
static cx p_sum(void);

static void syntax(void) { if(!cas_error) cas_error = CAS_SYNTAX; }

static cx p_number(void)
{
    int64_t ip = 0, scale = 1;
    int digits = 0;
    bool dot = false, any = false;
    while((*ps >= '0' && *ps <= '9') || *ps == '.') {
        if(*ps == '.') { if(dot) { syntax(); return ZERO; } dot = true; }
        else {
            any = true;
            if(digits++ >= 17) { syntax(); return ZERO; }
            ip = ip * 10 + (*ps - '0');
            if(dot) scale *= 10;
        }
        ps++;
    }
    if(!any) { syntax(); return ZERO; }
    return c_rat(ip, scale);         /* a typed decimal is the exact fraction it says */
}

static struct { char const *name; int f; } const p_fns[] = {
    { "asinh(", F_ASINH }, { "acosh(", F_ACOSH }, { "atanh(", F_ATANH },
    { "asin(", F_ASIN }, { "acos(", F_ACOS }, { "atan(", F_ATAN },
    { "sinh(", F_SINH }, { "cosh(", F_COSH }, { "tanh(", F_TANH },
    { "sin(", F_SIN }, { "cos(", F_COS }, { "tan(", F_TAN }, { "ln(", F_LN }, { "abs(", F_ABS },
};

static bool eat(char const *s)
{
    size_t n = strlen(s);
    if(strncmp(ps, s, n)) return false;
    ps += n;
    return true;
}
static void close_paren(void) { if(*ps == ')') ps++; }

static cx p_primary(void)
{
    if(*ps == '(') {
        ps++;
        cx v = p_rel();
        close_paren();
        return v;
    }
    if(*ps == '{') {
        ps++;
        cx v[16];
        int n = 0;
        while(!cas_error && n < 16) {
            v[n++] = p_rel();
            if(*ps == ',') { ps++; continue; }
            break;
        }
        if(*ps == '}') ps++;
        return c_list(v, n);
    }
    for(unsigned i = 0; i < sizeof p_fns / sizeof *p_fns; i++)
        if(eat(p_fns[i].name)) {
            cx a = p_rel();
            close_paren();
            return c_fn(p_fns[i].f, a);
        }
    if(eat("sqrt(")) { cx a = p_rel(); close_paren(); return c_sqrt(a); }
    if(eat("exp(")) { cx a = p_rel(); close_paren(); return c_pow(c_sym(S_E), a); }
    if(eat("sec(")) { cx a = p_rel(); close_paren(); return c_pow(c_fn(F_COS, a), MINUS1); }
    if(eat("cosec(")) { cx a = p_rel(); close_paren(); return c_pow(c_fn(F_SIN, a), MINUS1); }
    if(eat("cot(")) { cx a = p_rel(); close_paren(); return c_div(c_fn(F_COS, a), c_fn(F_SIN, a)); }
    if(eat("log(")) { cx a = p_rel(); close_paren(); return c_div(c_fn(F_LN, a), c_fn(F_LN, c_int(10))); }
    if(eat("logb(") || eat("root(")) {
        bool root = ps[-2] == 't';
        cx a = p_rel();
        if(*ps != ',') { syntax(); return ZERO; }
        ps++;
        cx b = p_rel();
        close_paren();
        if(root) return c_pow(b, c_pow(a, MINUS1));
        return c_div(c_fn(F_LN, b), c_fn(F_LN, a));
    }
    if(eat("integ(")) {
        /* AS2: Casio's integral template inside an equation (the integral from 1 to k of 2x+1 = 18): F(b) - F(a) */
        cx f = p_rel();
        if(*ps != ',') { syntax(); return ZERO; }
        ps++;
        cx lo = p_rel();
        if(*ps != ',') { syntax(); return ZERO; }
        ps++;
        cx hi = p_rel();
        close_paren();
        cx F = cas_error ? 0 : cas_integrate(f, S_X);
        if(!F) { if(!cas_error) cas_error = CAS_MATH; return ZERO; }
        return c_sub(cas_subst(F, S_X, hi), cas_subst(F, S_X, lo));
    }
    if(eat("mixed(")) {
        cx a = p_rel();
        if(*ps != ',') { syntax(); return ZERO; }
        ps++;
        cx b = p_rel();
        if(*ps != ',') { syntax(); return ZERO; }
        ps++;
        cx c = p_rel();
        close_paren();
        cx f = c_div(b, c);
        return negative_lead(a) ? c_sub(a, f) : c_add(a, f);
    }
    if(eat("Ans")) return ans();
    if(eat("pi")) return c_sym(S_PI);
    if(eat("theta")) return c_sym(S_THETA);
    if(*ps == 'x') { ps++; return c_sym(S_X); }
    if(*ps == 'r') { ps++; return c_sym(S_R); }
    if(*ps == 'e') { ps++; return c_sym(S_E); }
    if(*ps == 'i') { ps++; return c_sym(S_I); }
    if(*ps >= 'A' && *ps <= 'Z') return c_sym(*ps++ - 'A');
    return p_number();
}

static cx p_fact(cx v);
static cx p_postfix(void)
{
    cx v = p_fact(p_primary());
    /* UX8: nCr and nPr from the Catalog ("`C", "`P" after fn_prep): n!/(r!(n-r)!), n!/(n-r)! */
    while(ps[0] == '`' && (ps[1] == 'C' || ps[1] == 'P')) {
        bool comb = ps[1] == 'C';
        ps += 2;
        cx r = p_fact(p_primary());
        cx q = c_fn(F_FACT, c_sub(v, r));
        v = c_div(c_fn(F_FACT, v), comb ? c_mul(c_fn(F_FACT, r), q) : q);
    }
    return v;
}
static cx p_fact(cx v)
{
    while(*ps == '!') {                 /* WA1: always n!; not-equal is "<>" */
        int64_t n;
        ps++;
        if(!c_integer(v, &n) && c_type(v) != C_NUM && c_type(v) != C_FLT) { v = c_fn(F_FACT, v); continue; }  /* UX8: (n+1)! */
        if(!c_integer(v, &n) || n < 0 || n > 20) { cas_error = CAS_MATH; return ZERO; }
        int64_t f = 1;
        for(int64_t k = 2; k <= n; k++) f *= k;
        v = c_int(f);
    }
    return v;
}

static cx p_unary(void);
static cx p_power(void)
{
    cx b = p_postfix();
    if(*ps == '^') {
        ps++;
        cx e;
        if(*ps == '(') { ps++; e = p_rel(); close_paren(); }
        else e = p_unary();
        if(*ps == '^') {                  /* a^(b)^(c) reads as a^(b^c), as in eval.c */
            ps++;
            cx e2;
            if(*ps == '(') { ps++; e2 = p_rel(); close_paren(); }
            else e2 = p_unary();
            e = c_pow(e, e2);
        }
        return c_pow(b, e);
    }
    return b;
}

static cx p_unary(void)
{
    if(*ps == '-' || *ps == '~') { ps++; return c_neg(p_unary()); }
    if(*ps == '+') { ps++; return p_unary(); }
    return p_power();
}

static bool starts_value(char c)
{
    return c == '(' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.';
}

static cx p_implied(void)
{
    cx v = p_unary();
    while(!cas_error && starts_value(*ps)) {
        if((*ps >= '0' && *ps <= '9') || *ps == '.') { syntax(); break; }
        v = c_mul(v, p_unary());
    }
    return v;
}

static cx p_term(void)
{
    cx v = p_implied();
    while(!cas_error) {
        if(*ps == '*') { ps++; v = c_mul(v, p_implied()); }
        else if(*ps == '/') { ps++; v = c_div(v, p_implied()); }
        else break;
    }
    return v;
}

static cx p_sum(void)
{
    cx v = p_term();
    while(!cas_error && (*ps == '+' || *ps == '-')) {
        char op = *ps++;
        cx t = p_term();
        v = (op == '+') ? c_add(v, t) : c_sub(v, t);
    }
    return v;
}

static cx p_rel(void)
{
    cx v = p_sum();
    int kind = -1;
    if(eat("<=")) kind = R_LE;
    else if(eat(">=")) kind = R_GE;
    else if(eat("<>") || eat("!=")) kind = R_NE;      /* WA1: "<>" from math2d.c */
    else if(*ps == '=') { ps++; kind = R_EQ; }
    else if(*ps == '<') { ps++; kind = R_LT; }
    else if(*ps == '>') { ps++; kind = R_GT; }
    if(kind < 0) return v;
    return c_rel(kind, v, p_sum());
}

/* One argument of a command: stops at the ',' or ')' that ends it */
cx cas_parse_arg(char const **s)
{
    ps = *s;
    cx v = p_rel();
    *s = ps;
    return cas_error ? 0 : v;
}

cx cas_parse(char const *ascii)
{
    ps = ascii;
    cx v = p_rel();
    if(*ps) syntax();
    return cas_error ? 0 : v;
}

//--- Expand ----------------------------------------------------------------------------------

/* Is there a power of a sum left that expanding would open (a whole power
   above 1, or a fraction above 1 such as (1+x)^(3/2))? */
static bool closed_power(cx a)
{
    int64_t p, q;
    if(T(a) == C_POW && T(CH(a, 0)) == C_ADD && c_rational(CH(a, 1), &p, &q) && (p > q || p < -q)) return true;
    if(T(a) == C_MUL)
        for(int i = 0; i < NC(a); i++) if(closed_power(CH(a, i))) return true;
    return false;
}

static cx expand_mul(cx a, cx b)
{
    if(T(a) != C_ADD && T(b) != C_ADD) {
        cx r = c_mul(a, b);
        /* two factors can merge into a power that opens again: sqrt(1+x) * sqrt(1+x) */
        return (T(r) == C_ADD || closed_power(r)) ? cas_expand(r) : r;
    }
    if(T(a) != C_ADD) { cx t = a; a = b; b = t; }
    int n = NC(a);
    cx v[n];
    for(int i = 0; i < n; i++) v[i] = expand_mul(CH(a, i), b);
    return c_sum(v, n);
}

cx cas_expand(cx a)
{
    switch(T(a)) {
    case C_ADD: {
        int n = NC(a);
        cx v[n];
        for(int i = 0; i < n; i++) v[i] = cas_expand(CH(a, i));
        return c_sum(v, n); }
    case C_MUL: {
        cx r = cas_expand(CH(a, 0));
        for(int i = 1; i < NC(a) && !cas_error; i++) r = expand_mul(r, cas_expand(CH(a, i)));
        return r; }
    case C_POW: {
        int64_t n;
        cx b = cas_expand(CH(a, 0)), e = CH(a, 1);
        if(T(b) == C_ADD && c_integer(e, &n) && n > 1 && n <= 64) {
            cx r = b;
            for(int64_t i = 1; i < n && !cas_error; i++) r = expand_mul(r, b);
            return r;
        }
        if(T(b) == C_ADD && c_integer(e, &n) && n < -1 && n >= -64)
            return c_pow(cas_expand(c_pow(b, c_int(-n))), MINUS1);
        int64_t ep, eq;
        if(T(b) == C_ADD && c_rational(e, &ep, &eq) && eq > 1 && (ep > eq || ep < -eq)) {
            /* (1+x)^(3/2) = (1+x) * (1+x)^(1/2): the whole part opens, the fraction stays */
            int64_t whole = ep / eq, rem = ep % eq;
            if(rem < 0) { rem += eq; whole--; }
            cx frac = mk(C_POW, 0, 2, (cx[]){ b, c_rat(rem, eq) });
            cx w = cas_expand(c_pow(b, c_int(whole)));
            if(T(w) != C_ADD) return c_mul(w, frac);
            int cnt = NC(w);
            cx t[cnt];
            for(int i = 0; i < cnt; i++) t[i] = c_mul(CH(w, i), frac);
            return c_sum(t, cnt);
        }
        return c_pow(b, cas_expand(e)); }
    case C_FN: return c_fn(N[a].sub, cas_expand(CH(a, 0)));
    case C_REL: return c_rel(N[a].sub, cas_expand(CH(a, 0)), cas_expand(CH(a, 1)));
    case C_LIST: {
        int n = NC(a);
        cx v[n ? n : 1];
        for(int i = 0; i < n; i++) v[i] = cas_expand(CH(a, i));
        return c_list(v, n); }
    }
    return a;
}

//--- Substitute ----------------------------------------------------------------------------------

cx cas_subst(cx a, int sym, cx with)
{
    switch(T(a)) {
    case C_SYM: return N[a].sub == sym ? with : a;
    case C_ADD: case C_MUL: case C_LIST: {
        int n = NC(a);
        cx v[n ? n : 1];
        bool same = true;
        for(int i = 0; i < n; i++) { v[i] = cas_subst(CH(a, i), sym, with); if(v[i] != CH(a, i)) same = false; }
        if(same) return a;
        return T(a) == C_ADD ? c_sum(v, n) : T(a) == C_MUL ? c_prod(v, n) : c_list(v, n); }
    case C_POW: {
        cx b = cas_subst(CH(a, 0), sym, with), e = cas_subst(CH(a, 1), sym, with);
        return (b == CH(a, 0) && e == CH(a, 1)) ? a : c_pow(b, e); }
    case C_FN: { cx x = cas_subst(CH(a, 0), sym, with); return x == CH(a, 0) ? a : c_fn(N[a].sub, x); }
    case C_REL: return c_rel(N[a].sub, cas_subst(CH(a, 0), sym, with), cas_subst(CH(a, 1), sym, with));
    }
    return a;
}

//--- Differentiate -----------------------------------------------------------------------------------

cx cas_diff(cx a, int s)
{
    if(c_free_of(a, s)) return ZERO;
    switch(T(a)) {
    case C_SYM: return ONE;
    case C_ADD: {
        int n = NC(a);
        cx v[n];
        for(int i = 0; i < n; i++) v[i] = cas_diff(CH(a, i), s);
        return c_sum(v, n); }
    case C_MUL: {
        int n = NC(a);
        cx terms[n], f[n];
        for(int i = 0; i < n; i++) {
            for(int j = 0; j < n; j++) f[j] = (j == i) ? cas_diff(CH(a, j), s) : CH(a, j);
            terms[i] = c_prod(f, n);
        }
        return c_sum(terms, n); }
    case C_POW: {
        cx u = CH(a, 0), v = CH(a, 1);
        if(c_free_of(v, s))                                      /* u^n */
            return c_mul(c_mul(v, c_pow(u, c_sub(v, ONE))), cas_diff(u, s));
        if(c_free_of(u, s))                                      /* a^v */
            return c_mul(c_mul(a, c_fn(F_LN, u)), cas_diff(v, s));
        return c_mul(a, c_add(c_mul(cas_diff(v, s), c_fn(F_LN, u)), c_mul(v, c_div(cas_diff(u, s), u)))); }
    case C_FN: {
        cx u = CH(a, 0), du = cas_diff(u, s), d = ZERO, u2 = c_pow(u, TWO);
        switch(N[a].sub) {
        case F_SIN: d = c_fn(F_COS, u); break;
        case F_COS: d = c_neg(c_fn(F_SIN, u)); break;
        case F_TAN: d = c_pow(c_fn(F_COS, u), c_int(-2)); break;
        case F_ASIN: d = c_pow(c_sub(ONE, u2), c_rat(-1, 2)); break;
        case F_ACOS: d = c_neg(c_pow(c_sub(ONE, u2), c_rat(-1, 2))); break;
        case F_ATAN: d = c_pow(c_add(ONE, u2), MINUS1); break;
        case F_SINH: d = c_fn(F_COSH, u); break;
        case F_COSH: d = c_fn(F_SINH, u); break;
        case F_TANH: d = c_pow(c_fn(F_COSH, u), c_int(-2)); break;
        case F_ASINH: d = c_pow(c_add(u2, ONE), c_rat(-1, 2)); break;
        case F_ACOSH: d = c_pow(c_sub(u2, ONE), c_rat(-1, 2)); break;
        case F_ATANH: d = c_pow(c_sub(ONE, u2), MINUS1); break;
        case F_LN: d = c_pow(u, MINUS1); break;
        case F_ABS: d = c_div(u, a); break;
        case F_FACT: cas_error = CAS_MATH; d = ZERO; break;     /* UX8: no derivative of n! */
        }
        return c_mul(d, du); }
    }
    return ZERO;
}

//--- Polynomials ---------------------------------------------------------------------------------------

/* term = coef * sym^k ? */
static bool monomial(cx t, int s, cx *coef, int64_t *k)
{
    if(c_free_of(t, s)) { *coef = t; *k = 0; return true; }
    if(T(t) == C_SYM) { *coef = ONE; *k = 1; return true; }
    if(T(t) == C_POW && T(CH(t, 0)) == C_SYM && N[CH(t, 0)].sub == s && c_integer(CH(t, 1), k) && *k > 0) {
        *coef = ONE;
        return true;
    }
    if(T(t) == C_MUL) {
        int n = NC(t), o = 0;
        cx v[n];
        *k = 0;
        bool found = false;
        for(int i = 0; i < n; i++) {
            cx f = CH(t, i), c;
            int64_t kk;
            if(c_free_of(f, s)) { v[o++] = f; continue; }
            if(found || T(f) == C_MUL || !monomial(f, s, &c, &kk)) return false;
            found = true;
            *k = kk;
        }
        *coef = c_prod(v, o);
        return true;
    }
    return false;
}

int cas_poly(cx a, int s, cx *c, int max_deg)
{
    a = cas_expand(a);
    int deg = 0;
    for(int i = 0; i <= max_deg; i++) c[i] = ZERO;
    int n = (T(a) == C_ADD) ? NC(a) : 1;
    for(int i = 0; i < n; i++) {
        cx t = (T(a) == C_ADD) ? CH(a, i) : a, coef;
        int64_t k;
        if(!monomial(t, s, &coef, &k) || k > max_deg) return -1;
        c[k] = c_add(c[k], coef);
        if(k > deg) deg = (int)k;
    }
    while(deg > 0 && c_is(c[deg], 0)) deg--;
    return deg;
}

//--- Working (K3) ------------------------------------------------------------------------

static struct { char label[72]; cx a; char txt[100]; cx ref[CAS_WORK_REFS]; } work[CAS_WORK_MAX];
static int nwork;
static bool work_asis[CAS_WORK_MAX];        /* NOV0FIX3 */
void cas_work_mark_asis(void) { if(nwork > 0) work_asis[nwork - 1] = true; }
bool cas_work_asis(int i) { return i >= 0 && i < nwork && work_asis[i]; }
void cas_work_reset(void) { nwork = 0; }
void cas_work(char const *label, cx a)
{
    if(nwork >= CAS_WORK_MAX) return;
    int i = 0;
    for(; label && label[i] && i < 71; i++) work[nwork].label[i] = label[i];
    work[nwork].label[i] = 0;
    work[nwork].txt[0] = 0;
    work_asis[nwork] = false;
    work[nwork++].a = a;
}
/* UX4: a line written as taught (Casio text with the marks of cas.h), values in ref[] */
void cas_work_text(char const *label, char const *txt, cx const *ref, int nref)
{
    if(nwork >= CAS_WORK_MAX) return;
    cas_work(label, 0);
    int i = 0;
    for(; txt[i] && i < (int)sizeof work[0].txt - 1; i++) work[nwork - 1].txt[i] = txt[i];
    work[nwork - 1].txt[i] = 0;
    for(int k = 0; k < nref && k < CAS_WORK_REFS; k++) work[nwork - 1].ref[k] = ref[k];
}
char const *cas_work_txt(int i) { return work[i].txt; }
cx cas_work_ref(int i, int k) { return k < CAS_WORK_REFS ? work[i].ref[k] : 0; }
int cas_work_n(void) { return nwork; }
void cas_work_trim(int n) { if(n >= 0 && n < nwork) nwork = n; }
char const *cas_work_label(int i) { return work[i].label; }
cx cas_work_expr(int i) { return work[i].a; }

bool cas_show_ascending;      /* cas_show.c: series in rising powers */

/* SAVE1: the symbolic Ans in CG100P.VAR (vars.c calls these). The bytes are
   ans_buf's, a number's p and q little-endian; a restore walks them first
   (types, operand counts, sizes, depth) and keeps nothing it cannot read whole. */
static int64_t ans_i64(uint8_t const *b) { uint64_t v = 0; for(int k = 7; k >= 0; k--) v = v << 8 | b[k]; return (int64_t)v; }

/* power: the operand is an exponent (kept small: the display works out degrees in int) */
static int ans_check_in(uint8_t const *b, int len, int at, int depth, bool power)
{
    if(depth > 60 || at < 0 || at + 4 > len) return -1;
    int t = b[at], sub = b[at + 1], n = b[at + 2] | b[at + 3] << 8;
    at += 4;
    if(t == C_NUM || t == C_FLT) {
        if(at + 16 > len) return -1;
        if(t == C_NUM) {
            int64_t p = ans_i64(b + at), q = ans_i64(b + at + 8), lim = power ? 1000 : (int64_t)1 << 53;
            if(q <= 0 || p > lim || p < -lim || q > lim) return -1;
        }
        else if(power) return -1;
        return at + 16;
    }
    if(t == C_SYM) return n == 0 && sub < S_COUNT ? at : -1;
    if(t > C_LIST || n > 64 || (t == C_FN && (n != 1 || sub >= F_COUNT)) || (t == C_POW && n != 2)
       || (t == C_REL && (n != 2 || sub > R_NE)) || ((t == C_MUL || t == C_ADD) && n < 1)) return -1;
    for(int i = 0; i < n && at >= 0; i++) at = ans_check_in(b, len, at, depth + 1, t == C_POW && i == 1);
    return at;
}
static int ans_check(uint8_t const *b, int len, int at, int depth) { return ans_check_in(b, len, at, depth, false); }

/* this machine's numbers to little-endian or back (the same reversal) */
static void ans_order(uint8_t *b, int len, int at)
{
    uint16_t one = 1;
    if(*(uint8_t *)&one == 1) return;
    while(at >= 0 && at + 4 <= len) {
        int t = b[at];
        at += 4;
        if(t == C_NUM || t == C_FLT) {
            for(int h = 0; h < 16; h += 8)
                for(int k = 0; k < 4; k++) { uint8_t x = b[at + h + k]; b[at + h + k] = b[at + h + 7 - k]; b[at + h + 7 - k] = x; }
            at += 16;
        }
    }
}

int cas_ans_export(uint8_t *out, int size)
{
    if(ans_len <= 0 || ans_len > size) return 0;
    memcpy(out, ans_buf, ans_len);
    ans_order(out, ans_len, 0);
    return ans_len;
}

void cas_ans_import(uint8_t const *d, int n)
{
    if(n <= 0 || n > (int)sizeof ans_buf || ans_check(d, n, 0, 0) != n) return;     /* checked as stored (little-endian) */
    memcpy(ans_buf, d, n);
    ans_order(ans_buf, n, 0);
    ans_len = n;
}
