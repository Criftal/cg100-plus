/* CG100+ symbolic core, part 8: differential equations (CLC12).
   cas_dsolve(f, x, Y, x0, y0): dy/dx = f(x, Y). Separable (g(x) h(Y)) first,
   then linear (dY/dx + P Y = Q, integrating factor). x0/y0 (or 0): the
   constant from Y(x0) = y0. The result is Y = ... or, when it cannot be made
   explicit, H(Y) = G(x) + C.
   cas_dsolve2(a, b, c, f, x, Y, y0, dy0): a Y'' + b Y' + c Y = f(x), constant
   a, b, c: complementary function from the auxiliary equation, particular
   integral by a trial function (coefficients found numerically, made exact
   and checked symbolically). y0/dy0 (or 0): Y(0) and Y'(0). */
#include "cas.h"
#include <math.h>
#include <stddef.h>

#define CA c_sym(0)                 /* the constants: A, B, C */
#define CB c_sym(1)
#define CC c_sym(S_C)

static bool is_ln_abs(cx a, cx *inside)
{
    if(c_type(a) == C_FN && c_kind(a) == F_LN) {
        cx u = c_arg(a, 0);
        *inside = (c_type(u) == C_FN && c_kind(u) == F_ABS) ? c_arg(u, 0) : u;
        return true;
    }
    return false;
}

/* e^E with k ln|g| terms of E turned into g^k (A-level drops the modulus). UX3: the sign
   of g is the one that is positive where the solution lives: at the condition's x0 (else at
   x = 0), so ln|x^2-4| at x0 = 0 gives (4-x^2)^k, not (x^2-4)^k, which is not real there */
static int xs_;
static cx x0_;
static cx signed_inside(cx g)
{
    double sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = NAN;
    sv[xs_] = x0_ ? cas_eval(x0_, NULL) : 0;
    double v = cas_eval(g, sv);
    return isfinite(v) && v < 0 ? cas_expand(c_neg(g)) : g;
}
static cx exp_of(cx E)
{
    cx t[24], rest[24], fac[24];
    int n = c_type(E) == C_ADD ? c_n(E) : 1, nr = 0, nf = 0;
    for(int i = 0; i < n && i < 24; i++) t[i] = c_type(E) == C_ADD ? c_arg(E, i) : E;
    for(int i = 0; i < n && i < 24; i++) {
        cx k = c_int(1), l = t[i], in;
        if(c_type(l) == C_MUL && c_n(l) == 2 && c_type(c_arg(l, 0)) == C_NUM) { k = c_arg(l, 0); l = c_arg(l, 1); }
        if(is_ln_abs(l, &in)) fac[nf++] = c_pow(signed_inside(in), k);
        else rest[nr++] = t[i];
    }
    cx r = c_prod(fac, nf);
    if(nr) r = c_mul(r, c_pow(c_sym(S_E), c_sum(rest, nr)));
    return r;
}

static cx fix_constant(cx rel, int Ys, int xs, cx x0, cx y0, cx k)
{
    /* rel: Y = expr(x, k) or H(Y) = G(x)+k: put x0, y0 in, solve for k */
    cx eq = cas_subst(cas_subst(rel, xs, x0), Ys, y0);
    cx v = cas_solve(eq, c_kind(k));
    if(!v || c_n(v) < 1 || cas_error) return 0;
    cas_work("Using the condition:", c_rel(R_EQ, k, c_arg(v, 0)));
    return c_rel(R_EQ, c_arg(rel, 0), cas_expand(cas_subst(c_arg(rel, 1), c_kind(k), c_arg(v, 0))));
}

cx cas_dsolve(cx f, int xs, int Ys, cx x0, cx y0)
{
    cx Y = c_sym(Ys);
    xs_ = xs; x0_ = x0;
    /* separable: f = g(x) h(Y) */
    cx g = c_int(1), h = c_int(1);
    bool sep = true;
    int n = c_type(f) == C_MUL ? c_n(f) : 1;
    for(int i = 0; i < n; i++) {
        cx t = c_type(f) == C_MUL ? c_arg(f, i) : f;
        if(c_type(t) == C_POW && c_type(c_arg(t, 0)) == C_SYM && c_kind(c_arg(t, 0)) == S_E && c_type(c_arg(t, 1)) == C_ADD) {
            /* e^(x - Y) = e^x e^-Y */
            cx E = c_arg(t, 1), ex[16], ey[16];
            int nx = 0, ny = 0;
            for(int j = 0; j < c_n(E) && j < 16; j++) {
                cx u = c_arg(E, j);
                if(c_free_of(u, Ys)) ex[nx++] = u; else if(c_free_of(u, xs)) ey[ny++] = u; else { sep = false; break; }
            }
            if(sep) { g = c_mul(g, c_pow(c_sym(S_E), c_sum(ex, nx))); h = c_mul(h, c_pow(c_sym(S_E), c_sum(ey, ny))); }
            continue;
        }
        if(c_free_of(t, Ys)) g = c_mul(g, t);
        else if(c_free_of(t, xs)) h = c_mul(h, t);
        else sep = false;
    }
    if(sep) {
        cx G = cas_integrate(g, xs);
        if(!G) return 0;
        if(c_is(h, 1) || c_free_of(h, Ys)) {
            cas_work("Integrate:", c_rel(R_EQ, Y, c_add(c_mul(h, G), CC)));
            cx r = c_rel(R_EQ, Y, c_add(c_mul(h, G), CC));
            return x0 ? fix_constant(r, Ys, xs, x0, y0, CC) : r;
        }
        cas_work("Separate:", c_rel(R_EQ, c_pow(h, c_int(-1)), g));
        cx H = cas_integrate(c_pow(h, c_int(-1)), Ys);
        if(!H) return 0;
        cas_work("Integrate both sides:", c_rel(R_EQ, H, c_add(G, CC)));
        /* k ln|a Y + b| = G + C  ->  Y = (A e^(G/k) - b)/a */
        cx k = c_int(1), l = H, in, co[2];
        if(c_type(l) == C_MUL && c_n(l) == 2 && c_type(c_arg(l, 0)) == C_NUM) { k = c_arg(l, 0); l = c_arg(l, 1); }
        cx r = 0;
        if(is_ln_abs(l, &in) && cas_poly(in, Ys, co, 1) == 1 && c_free_of(co[0], xs)) {
            cx e = exp_of(c_div(G, k));
            r = c_rel(R_EQ, Y, cas_simplify(c_div(c_sub(c_mul(CA, e), co[0]), co[1])));
            cas_work("Take e of both sides (A = \xb1" "e^C):", r);
            return x0 ? fix_constant(r, Ys, xs, x0, y0, CA) : r;
        }
        cx sol = cas_solve(c_rel(R_EQ, H, c_add(G, CC)), Ys);
        if(sol && !cas_error && c_n(sol) == 1) r = c_rel(R_EQ, Y, c_arg(sol, 0));
        else r = c_rel(R_EQ, H, c_add(G, CC));
        cas_error = 0;
        return x0 ? fix_constant(r, Ys, xs, x0, y0, CC) : r;
    }
    /* linear: f = -P Y + Q */
    cx co[2];
    if(cas_poly(f, Ys, co, 1) == 1 && c_free_of(co[1], Ys) && c_free_of(co[0], Ys)) {
        cx P = c_neg(co[1]), Q = co[0];
        cas_work("Linear: dY/dx+PY=Q with P=", P);
        cx IP = cas_integrate(P, xs);
        if(!IP) return 0;
        cx I = exp_of(IP);
        cas_work("Integrating factor e^\xe6\xbb" "Pdx=", I);
        cx J = cas_integrate(cas_simplify(c_mul(I, Q)), xs);
        if(!J) return 0;
        cas_work("\xe6\xbb" "(IQ)dx=", J);
        cx r = c_rel(R_EQ, Y, cas_expand(c_div(c_add(J, CC), I)));
        if(!x0) return r;
        /* UX3: with the constant found, one fraction over the integrating factor when I is a
           power of a polynomial: (asin(x/2)+2)/sqrt(4-x^2), as the mark scheme writes it */
        cx rr = fix_constant(r, Ys, xs, x0, y0, CC);
        int64_t p, q;
        if(rr && c_type(I) == C_POW && c_rational(c_arg(I, 1), &p, &q) && q > 1 && !cas_error) {
            cx num = cas_simplify(cas_expand(c_mul(c_arg(rr, 1), I)));
            if(!cas_error && num && c_free_of(num, S_I)) rr = c_rel(R_EQ, Y, c_raw(C_MUL, (cx[]){ num, c_pow(I, c_int(-1)) }, 2));
        }
        else if(rr && !cas_error) {
            /* the shorter of the expanded answer and one simplified fraction */
            int e0 = cas_error;
            cx t = cas_simplify(c_arg(rr, 1));
            char b1[320], b2[320];
            if(!cas_error && t && cas_text(t, b1, sizeof b1) < cas_text(c_arg(rr, 1), b2, sizeof b2)) rr = c_rel(R_EQ, Y, t);
            cas_error = e0;
        }
        return rr;
    }
    return 0;
}

//--- Second order, constant coefficients -----------------------------------------------------

#define MAXK 8

static cx L(cx T, int xs, cx a, cx b, cx c)
{
    cx d1 = cas_diff(T, xs), d2 = cas_diff(d1, xs);
    return c_add(c_add(c_mul(a, d2), c_mul(b, d1)), c_mul(c, T));
}

/* multiplicity of r as a root of a m^2 + b m + c */
static int mult(cx a, cx b, cx c, cx r)
{
    cx v = cas_simplify(c_add(c_add(c_mul(a, c_mul(r, r)), c_mul(b, r)), c));
    if(!c_is(v, 0)) return 0;
    cx d = cas_simplify(c_add(c_mul(c_mul(c_int(2), a), r), b));
    return c_is(d, 0) ? 2 : 1;
}

/* p/q close to v */
static cx rationalise(double v)
{
    for(int q = 1; q <= 5000; q++) {
        double p = round(v * q);
        if(fabs(v - p / q) < 1e-9 * (1 + fabs(v))) return c_rat((int64_t)p, q);
    }
    return 0;
}

static int gauss(double M[MAXK][MAXK + 1], int n)
{
    for(int c = 0; c < n; c++) {
        int p = c;
        for(int r = c + 1; r < n; r++) if(fabs(M[r][c]) > fabs(M[p][c])) p = r;
        if(fabs(M[p][c]) < 1e-12) return 0;
        for(int k = 0; k <= n; k++) { double t = M[p][k]; M[p][k] = M[c][k]; M[c][k] = t; }
        for(int r = 0; r < n; r++) if(r != c) {
            double m = M[r][c] / M[c][c];
            for(int k = c; k <= n; k++) M[r][k] -= m * M[c][k];
        }
    }
    for(int r = 0; r < n; r++) M[r][n] /= M[r][r];
    return 1;
}

static cx particular(cx f, int xs, cx a, cx b, cx c)
{
    cx X = c_sym(xs), basis[MAXK];
    int nb = 0;
    cx t[16];
    int n = c_type(f) == C_ADD ? c_n(f) : 1;
    int pdeg = -1;
    for(int i = 0; i < n && i < 16; i++) t[i] = c_type(f) == C_ADD ? c_arg(f, i) : f;
    for(int i = 0; i < n && i < 16; i++) {
        cx pc[8], k = c_int(1), u = t[i];
        if(c_type(u) == C_MUL && c_n(u) == 2 && c_free_of(c_arg(u, 0), xs)) { k = c_arg(u, 0); u = c_arg(u, 1); }
        (void)k;
        int d = cas_poly(t[i], xs, pc, 6);
        if(d >= 0) { if(d > pdeg) pdeg = d; continue; }
        if(c_type(u) == C_POW && c_type(c_arg(u, 0)) == C_SYM && c_kind(c_arg(u, 0)) == S_E) {
            cx e = c_arg(u, 1), co[2];
            if(cas_poly(e, xs, co, 1) != 1 || !c_is(co[0], 0)) return 0;
            int m = mult(a, b, c, co[1]);
            if(nb < MAXK) basis[nb++] = c_mul(c_powi(X, m), u);
            continue;
        }
        if(c_type(u) == C_FN && (c_kind(u) == F_SIN || c_kind(u) == F_COS)) {
            cx co[2];
            if(cas_poly(c_arg(u, 0), xs, co, 1) != 1 || !c_is(co[0], 0)) return 0;
            cx w = co[1];
            /* resonance: c - a w^2 = 0 and b = 0 */
            bool res = c_is(b, 0) && c_is(cas_simplify(c_sub(c, c_mul(a, c_mul(w, w)))), 0);
            cx xm = res ? X : c_int(1);
            if(nb + 2 <= MAXK) { basis[nb++] = c_mul(xm, c_fn(F_COS, c_arg(u, 0))); basis[nb++] = c_mul(xm, c_fn(F_SIN, c_arg(u, 0))); }
            continue;
        }
        return 0;
    }
    if(pdeg >= 0) {
        int m = c_is(c, 0) ? (c_is(b, 0) ? 2 : 1) : 0;
        for(int k = 0; k <= pdeg && nb < MAXK; k++) basis[nb++] = c_powi(X, k + m);
    }
    /* remove duplicates */
    for(int i = 0; i < nb; i++) for(int j = i + 1; j < nb; j++) if(!c_cmp(basis[i], basis[j])) { basis[j--] = basis[--nb]; }
    if(!nb) return c_int(0);
    cx Lb[MAXK];
    for(int j = 0; j < nb; j++) Lb[j] = L(basis[j], xs, a, b, c);
    double M[MAXK][MAXK + 1], sv[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0;
    for(int r = 0; r < nb; r++) {
        sv[xs] = 0.31 + 0.53 * r;
        for(int j = 0; j < nb; j++) M[r][j] = cas_eval(Lb[j], sv);
        M[r][nb] = cas_eval(f, sv);
    }
    if(!gauss(M, nb)) return 0;
    cx terms[MAXK];
    for(int j = 0; j < nb; j++) {
        cx k = rationalise(M[j][nb]);
        if(!k) return 0;
        terms[j] = c_mul(k, basis[j]);
    }
    cx T = c_sum(terms, nb);
    /* exact check: L[T] - f simplifies to 0, or at least vanishes at other points */
    cx R = cas_simplify(cas_expand(c_sub(L(T, xs, a, b, c), f)));
    if(!c_is(R, 0)) {
        for(int i = 0; i < 6; i++) {
            sv[xs] = -1.7 + 0.91 * i;
            double v = cas_eval(R, sv), s = cas_eval(f, sv);
            if(!isfinite(v) || fabs(v) > 1e-9 * (1 + fabs(s))) return 0;
        }
    }
    return T;
}

cx cas_dsolve2(cx a, cx b, cx c, cx f, int xs, int Ys, cx y0, cx dy0)
{
    cx X = c_sym(xs);
    double av = cas_eval(a, NULL), bv = cas_eval(b, NULL), cv = cas_eval(c, NULL);
    if(!isfinite(av) || !isfinite(bv) || !isfinite(cv) || av == 0) return 0;
    cx D = cas_simplify(c_sub(c_mul(b, b), c_mul(c_int(4), c_mul(a, c))));
    double dv = cas_eval(D, NULL);
    cx two_a = c_mul(c_int(2), a), CF;
    cas_work("Discriminant:", D);
    if(fabs(dv) < 1e-15) {
        cx m = c_div(c_neg(b), two_a);
        cas_work("Repeated root m=", m);
        CF = c_mul(c_add(CA, c_mul(CB, X)), c_pow(c_sym(S_E), c_mul(m, X)));
    }
    else if(dv > 0) {
        cx m1 = cas_simplify(c_div(c_sub(c_neg(b), c_sqrt(D)), two_a)), m2 = cas_simplify(c_div(c_add(c_neg(b), c_sqrt(D)), two_a));
        cas_work("Roots m=", c_list((cx[]){ m1, m2 }, 2));
        CF = c_add(c_mul(CA, c_pow(c_sym(S_E), c_mul(m1, X))), c_mul(CB, c_pow(c_sym(S_E), c_mul(m2, X))));
    }
    else {
        cx p = c_div(c_neg(b), two_a), q = cas_simplify(c_div(c_sqrt(c_neg(D)), two_a));
        cas_work("Roots m=p\xb1qi, p=", p);
        cas_work("q=", q);
        CF = c_mul(c_pow(c_sym(S_E), c_mul(p, X)), c_add(c_mul(CA, c_fn(F_COS, c_mul(q, X))), c_mul(CB, c_fn(F_SIN, c_mul(q, X)))));
    }
    cas_work("CF: Y=", CF);
    cx PI = c_int(0);
    if(f && !c_is(f, 0)) {
        PI = particular(f, xs, a, b, c);
        if(!PI) return 0;
        cas_work("PI: Y=", PI);
    }
    cx sol = c_add(CF, PI);
    if(y0 && dy0) {
        /* Y(0) = y0, Y'(0) = dy0: two linear equations in A, B */
        cx e1 = c_sub(cas_subst(sol, xs, c_int(0)), y0), e2 = c_sub(cas_subst(cas_diff(sol, xs), xs, c_int(0)), dy0);
        cx s = cas_simult((cx[]){ cas_simplify(e1), cas_simplify(e2) }, 2, (int[]){ 0 });
        if(!s || c_n(s) != 2) return 0;
        for(int i = 0; i < 2; i++) {
            cx rel = c_arg(s, i);
            sol = cas_subst(sol, c_kind(c_arg(rel, 0)), c_arg(rel, 1));
        }
        cas_work("Using Y(0) and Y'(0):", s);
        sol = cas_simplify(sol);
    }
    return c_rel(R_EQ, c_sym(Ys), sol);
}
