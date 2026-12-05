/* WK1 (Sayer 3 Dec: "the point of CG+ is not just the answer but the METHOD"): the mark scheme's lines,
   in TOOLS > Show Working, for the AS questions that had none. Each command works the answer out and logs
   the formula, the substitution, each step and the answer (cas_work), as the other tools do:
   cosrule(a, b, C) the side c; cosrulea(a, b, c) the angle opposite c; trisin(a, b, C) 1/2 ab sin C;
   trigexact(cos x = 5/6) the other exact ratios, x acute; quadtp((p, q), (x, y)) y = a(x-p)^2+q;
   gradpt(f, k) where dy/dx = k; vmag(a) |a| and the unit vector, vmag(A, B) |AB|, vmag(a, L) length L along a;
   vratio(A, B, m, n) P dividing AB in m:n; vpar(u, v) u parallel to v (a letter in u);
   vpgram(A, B, C) D with ABCD a parallelogram; cexample(f) the first N (P: prime) with f not prime;
   nproof(f) f(N) a multiple of a number, or odd / even, for every whole N (by cases N = 2M, 2M+1) */
#include "cas.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define R0 "\x06" "0"
#define R1 "\x06" "1"
#define R2 "\x06" "2"
#define R3 "\x06" "3"
#define R4 "\x06" "4"
#define SQ "\xe5\xc2"
#define TIMES "\xa9"
#define FR "\x01"
#define DN "\x02"
#define OUT "\x03"
#define PW "\x04"
#define RT "\x05"

char const *const cas_wk1_usage[12] = {
    "cosrule(a, b, C): sides a, b and the angle C between them",
    "cosrulea(a, b, c): three sides; the angle opposite c",
    "trisin(a, b, C): sides a, b and the angle C between them",
    "trigexact(cos x=5/6): sin, cos or tan of an acute x",
    "quadtp((p,q),(x,y)): turning point, then a point",
    "gradpt(f, k): the points where dy/dx = k",
    "vmag(a), vmag(A,B) or vmag(a, length)",
    "vratio(A, B, m, n): P divides AB in m:n",
    "vpar(u, v): u with a letter, parallel to v",
    "vpgram(A, B, C): ABCD a parallelogram",
    "cexample(f): f in N, or P for primes",
    "nproof(f): f in N with whole-number coefficients",
};

static char const *unit(void) { return cas_angle_unit == 1 ? "\x9c" : ""; }

static bool has_fn(cx a)
{
    if(c_type(a) == C_FN) return true;
    for(int i = 0; i < c_n(a); i++) if(has_fn(c_arg(a, i))) return true;
    return false;
}

/* sin or cos of an angle in the Settings unit: exact when it has an exact value, else a decimal */
static cx trig_at(int f, cx ang)
{
    int e0 = cas_error;
    cx rad = cas_angle_unit ? c_mul(c_div(c_sym(S_PI), cas_trig_half()), ang) : ang;
    cx t = cas_simplify(c_fn(f, rad));
    if(!cas_error && t && !has_fn(t)) return t;
    cas_error = e0;
    double v = cas_eval(c_fn(f, rad), NULL);
    return isfinite(v) ? c_flt(v) : 0;
}

static double sf3(double v)
{
    if(v == 0 || !isfinite(v)) return v;
    double m = pow(10, 3 - ceil(log10(fabs(v))));
    return round(v * m) / m;
}

/* "c = 7.55 (3 s.f.)" under an exact answer that is not a whole number */
static void decimal_line(char const *name, cx v)
{
    int64_t n;
    if(c_integer(v, &n) || c_type(v) == C_FLT) return;
    double d = cas_eval(v, NULL);
    if(!isfinite(d)) return;
    char t[48];
    snprintf(t, sizeof t, "%s = " R0 " (3 s.f.)", name);
    cas_work_text("", t, (cx[]){ c_flt(sf3(d)) }, 1);
}

static bool number(cx a) { return a && !cas_has_letter(a) && isfinite(cas_eval(a, NULL)); }

static bool vec(cx v, cx *o, int *n)
{
    if(!v || c_type(v) != C_LIST || c_n(v) < 2 || c_n(v) > 3) return false;
    *n = c_n(v);
    for(int i = 0; i < 3; i++) o[i] = i < *n ? cas_simplify(c_arg(v, i)) : c_int(0);
    return true;
}
static cx vl(cx const *v, int n) { cx t[3]; for(int i = 0; i < n; i++) t[i] = cas_simplify(v[i]); return c_list(t, n); }
static cx vlen2(cx const *v, int n) { cx s = c_int(0); for(int i = 0; i < n; i++) s = c_add(s, c_powi(v[i], 2)); return cas_simplify(s); }

/* "|a| = √(3² + (-4)²) = 5": the sum of squares as written */
static cx mag_line(char const *name, cx const *v, int n)
{
    char t[120];
    int k = snprintf(t, sizeof t, "%s = " RT, name);
    for(int i = 0; i < n; i++) {
        bool neg = cas_eval(v[i], NULL) < 0 || c_type(v[i]) == C_ADD;
        k += snprintf(t + k, sizeof t - k, "%s%s\x06%c%s" SQ, i ? " + " : "", neg ? "(" : "", '0' + i, neg ? ")" : "");
    }
    cx l2 = vlen2(v, n), l = cas_simplify(c_sqrt(l2));
    k += snprintf(t + k, sizeof t - k, OUT " = " RT R3 OUT);
    int64_t w;
    if(c_integer(l, &w) || c_cmp(l, c_sqrt(l2))) snprintf(t + k, sizeof t - k, " = " R4);
    cas_work_text("", t, (cx[]){ v[0], v[1], v[2], l2, l }, 5);
    return l;
}

static void lname(int s, char *o)
{
    if(s == S_X) strcpy(o, "x");
    else if(s == S_THETA) strcpy(o, "\xe6\x47");
    else if(s >= 0 && s < 26) { o[0] = (char)('A' + s); o[1] = 0; }
    else strcpy(o, "n");
}

//--- trigonometry ------------------------------------------------------------------------------------

static cx cosrule(cx a, cx b, cx C)
{
    if(!number(a) || !number(b) || !number(C)) return 0;
    cx cs = trig_at(F_COS, C);
    if(!cs) return 0;
    cx a2 = cas_simplify(c_powi(a, 2)), b2 = cas_simplify(c_powi(b, 2)), t = cas_simplify(c_mul(c_mul(c_int(2), c_mul(a, b)), cs));
    cx c2 = cas_simplify(c_sub(c_add(a2, b2), t));
    if(!(cas_eval(c2, NULL) > 0)) return 0;
    char s[120];
    cas_work_text("Cosine rule:", "c" SQ " = a" SQ " + b" SQ " - 2ab cos C", NULL, 0);
    snprintf(s, sizeof s, "c" SQ " = " R0 SQ " + " R1 SQ " - 2" TIMES R0 TIMES R1 TIMES "cos " R2 "%s", unit());
    cas_work_text("", s, (cx[]){ a, b, C }, 3);
    bool neg = cas_eval(t, NULL) < 0;
    cas_work_text("", neg ? "c" SQ " = " R0 " + " R1 " + " R2 : "c" SQ " = " R0 " + " R1 " - " R2, (cx[]){ a2, b2, neg ? cas_simplify(c_neg(t)) : t }, 3);
    cas_work_text("", "c" SQ " = " R0, (cx[]){ c2 }, 1);
    cx c = cas_simplify(c_sqrt(c2));
    if(c_cmp(c, c_sqrt(c2)) || c_type(c2) != C_NUM) cas_work_text("", "c = " RT R0 OUT " = " R1, (cx[]){ c2, c }, 2);
    else cas_work_text("", "c = " R0, (cx[]){ c }, 1);
    decimal_line("c", c);
    return c;
}

static cx angle_of(double cv)
{
    double half = cas_angle_unit == 1 ? 180 : cas_angle_unit == 2 ? 200 : M_PI;
    double g = acos(cv > 1 ? 1 : cv < -1 ? -1 : cv) * half / M_PI;
    if(cas_angle_unit && fabs(g - round(g)) < 1e-9) return c_int((int64_t)round(g));
    return c_flt(g);
}

static cx cosrulea(cx a, cx b, cx c)
{
    if(!number(a) || !number(b) || !number(c)) return 0;
    double A = cas_eval(a, NULL), B = cas_eval(b, NULL), C = cas_eval(c, NULL);
    if(!(A > 0 && B > 0 && C > 0) || A + B <= C || A + C <= B || B + C <= A) return 0;
    if(C >= A && C >= B) cas_work_text("", "The largest angle is opposite the longest side, " R0, (cx[]){ c }, 1);
    cas_work_text("Cosine rule:", "cos C = " FR "a" SQ " + b" SQ " - c" SQ DN "2ab" OUT, NULL, 0);
    cx cv = cas_simplify(c_div(c_sub(c_add(c_powi(a, 2), c_powi(b, 2)), c_powi(c, 2)), c_mul(c_int(2), c_mul(a, b))));
    cas_work_text("", "cos C = " FR R0 SQ " + " R1 SQ " - " R2 SQ DN "2" TIMES R0 TIMES R1 OUT " = " R3, (cx[]){ a, b, c, cv }, 4);
    double v = cas_eval(cv, NULL);
    if(v < 0) cas_work_text("", "cos C < 0, so C is obtuse", NULL, 0);
    cx g = angle_of(v);
    char s[80];
    snprintf(s, sizeof s, "C = cos" "\xe5\xca" "(" R0 ") = " R1 "%s", unit());
    cas_work_text("", s, (cx[]){ cv, g }, 2);
    return g;
}

static cx trisin(cx a, cx b, cx C)
{
    if(!number(a) || !number(b) || !number(C)) return 0;
    cx sn = trig_at(F_SIN, C);
    if(!sn) return 0;
    cx area = cas_simplify(c_mul(c_rat(1, 2), c_mul(c_mul(a, b), sn)));
    char s[100];
    cas_work_text("Area:", "Area = " FR "1" DN "2" OUT "ab sin C", NULL, 0);
    snprintf(s, sizeof s, "Area = " FR "1" DN "2" OUT TIMES R0 TIMES R1 TIMES "sin " R2 "%s", unit());
    cas_work_text("", s, (cx[]){ a, b, C }, 3);
    if(c_type(sn) != C_FLT) { snprintf(s, sizeof s, "sin " R0 "%s = " R1, unit()); cas_work_text("", s, (cx[]){ C, sn }, 2); }
    cas_work_text("", "Area = " R0, (cx[]){ area }, 1);
    decimal_line("Area", area);
    return area;
}

static cx trigexact(cx eq)
{
    if(!eq || c_type(eq) != C_REL || c_kind(eq) != R_EQ) return 0;
    cx L = c_arg(eq, 0), r = c_arg(eq, 1);
    if(c_type(L) != C_FN || !number(r)) { cx t = L; L = r; r = t; }
    if(c_type(L) != C_FN || !number(r) || c_type(c_arg(L, 0)) != C_SYM) return 0;
    int f = c_kind(L);
    cx x = c_arg(L, 0);
    double v = cas_eval(r, NULL);
    if(f == F_TAN ? !(v > 0) : !(v > 0 && v < 1)) return 0;
    char n[4], t[120];
    lname(c_kind(x), n);
    cx s, c, tn;
    if(f == F_COS || f == F_SIN) {
        char const *other = f == F_COS ? "sin" : "cos", *given = f == F_COS ? "cos" : "sin";
        cas_work_text("Use:", "sin" SQ "x + cos" SQ "x = 1", NULL, 0);
        cx o2 = cas_simplify(c_sub(c_int(1), c_powi(r, 2))), o = cas_simplify(c_sqrt(o2));
        snprintf(t, sizeof t, "%s" SQ "%s = 1 - (" R0 ")" SQ " = " R1, other, n);
        cas_work_text("", t, (cx[]){ r, o2 }, 2);
        snprintf(t, sizeof t, "%s acute, so %s %s > 0: %s %s = " RT R0 OUT " = " R1, n, other, n, other, n);
        cas_work_text("", t, (cx[]){ o2, o }, 2);
        s = f == F_COS ? o : r; c = f == F_COS ? r : o;
        tn = cas_simplify(c_div(s, c));
        snprintf(t, sizeof t, "tan %s = " FR "sin %s" DN "cos %s" OUT " = " FR R0 DN R1 OUT " = " R2, n, n, n);
        cas_work_text("", t, (cx[]){ s, c, tn }, 3);
        (void)given;
        cx out[2] = { c_rel(R_EQ, c_fn(f == F_COS ? F_SIN : F_COS, x), o), c_rel(R_EQ, c_fn(F_TAN, x), tn) };
        return c_list(out, 2);
    }
    if(f != F_TAN) return 0;
    cas_work_text("Use:", "1 + tan" SQ "x = " FR "1" DN "cos" SQ "x" OUT, NULL, 0);
    cx c2 = cas_simplify(c_div(c_int(1), c_add(c_int(1), c_powi(r, 2))));
    c = cas_simplify(c_sqrt(c2));
    snprintf(t, sizeof t, "cos" SQ "%s = " FR "1" DN "1 + (" R0 ")" SQ OUT " = " R1 ", so cos %s = " R2 " (%s acute)", n, n, n);
    cas_work_text("", t, (cx[]){ r, c2, c }, 3);
    s = cas_simplify(c_mul(r, c));
    snprintf(t, sizeof t, "sin %s = tan %s cos %s = " R0, n, n, n);
    cas_work_text("", t, (cx[]){ s }, 1);
    cx out[2] = { c_rel(R_EQ, c_fn(F_SIN, x), s), c_rel(R_EQ, c_fn(F_COS, x), c) };
    return c_list(out, 2);
}

//--- quadratics and differentiation -------------------------------------------------------------------

static cx quadtp(cx tp, cx pt)
{
    cx T[3], P[3];
    int n1, n2;
    if(!vec(tp, T, &n1) || !vec(pt, P, &n2) || n1 != 2 || n2 != 2) return 0;
    if(!number(T[0]) || !number(T[1]) || !number(P[0]) || !number(P[1]) || !c_cmp(T[0], P[0])) return 0;
    cx A = c_sym(0), X = c_sym(S_X);
    cx e = c_add(c_mul(A, c_powi(c_sub(X, T[0]), 2)), T[1]);
    cas_work_text("Turning point form:", "y = a(x - p)" SQ " + q", NULL, 0);
    cas_work_text("", "Turning point (" R0 ", " R1 "): y = " R2, (cx[]){ T[0], T[1], e }, 3);
    cx raw = cas_subst_raw(e, S_X, P[0]);
    cas_work_text("", "Through (" R0 ", " R1 "): " R1 " = " R2, (cx[]){ P[0], P[1], raw }, 3);
    cx eq = c_rel(R_EQ, P[1], cas_simplify(cas_subst(e, S_X, P[0])));
    cas_work("", eq);
    int nw = cas_work_n();
    cx sol = cas_solve(eq, 0);
    cas_work_trim(nw);
    if(!sol || c_type(sol) != C_LIST || c_n(sol) != 1) return 0;
    cx a = c_arg(sol, 0);
    cas_work_text("", "a = " R0, (cx[]){ a }, 1);
    cx y = cas_subst(e, 0, a);
    cas_work("y =", y);
    cas_work("y =", cas_expand(y));
    return c_rel(R_EQ, c_sym(24), y);
}

static cx gradpt(cx f, cx k)
{
    if(!f || !number(k)) return 0;
    int v = cas_main_symbol(f);
    if(v < 0) return 0;
    cx d = cas_simplify(cas_diff(f, v));
    if(cas_error) return 0;
    char n[4], t[80];
    lname(v, n);
    snprintf(t, sizeof t, "dy/d%s =", n);
    cas_work(t, d);
    cas_work_text("", R0 " = " R1, (cx[]){ d, k }, 2);
    int nw = cas_work_n();
    cx sol = cas_solve(c_rel(R_EQ, d, k), v);
    cas_work_trim(nw);
    if(!sol || c_type(sol) != C_LIST || !c_n(sol) || c_n(sol) > 6) return 0;
    cx pts[6];
    int m = 0;
    for(int i = 0; i < c_n(sol); i++) {
        cx x = c_arg(sol, i), y = cas_simplify(cas_subst(f, v, x));
        if(!number(x) || !number(y)) continue;
        snprintf(t, sizeof t, "%s = " R0 " in y = " R1 ": y = " R2, n);
        cas_work_text("", t, (cx[]){ x, f, y }, 3);
        pts[m++] = c_list((cx[]){ x, y }, 2);
    }
    if(!m) return 0;
    cas_work("Point:", m == 1 ? pts[0] : c_list(pts, m));
    return m == 1 ? pts[0] : c_list(pts, m);
}

//--- vectors -----------------------------------------------------------------------------------------

static cx vmag(cx u, cx const *e, int ne)
{
    cx A[3], B[3], D[3];
    int n, m;
    if(!vec(u, A, &n)) return 0;
    if(ne == 1 && vec(e[0], B, &m)) {                       /* |AB| */
        if(m != n) return 0;
        for(int i = 0; i < 3; i++) D[i] = cas_simplify(c_sub(B[i], A[i]));
        cas_work_text("", "AB = OB - OA = " R0 " - " R1 " = " R2, (cx[]){ vl(B, n), vl(A, n), vl(D, n) }, 3);
        return mag_line("|AB|", D, n);
    }
    cx l = mag_line("|a|", A, n);
    if(c_is(l, 0)) return 0;
    cx U[3];
    for(int i = 0; i < 3; i++) U[i] = cas_simplify(c_div(A[i], l));
    if(ne == 1 && number(e[0])) {                           /* length L along a */
        cx L = e[0], W[3];
        for(int i = 0; i < 3; i++) W[i] = cas_simplify(c_mul(L, U[i]));
        cas_work_text("", "Unit vector: " FR "1" DN R0 OUT R1, (cx[]){ l, vl(A, n) }, 2);
        cas_work_text("", "Length " R0 ": " FR R0 DN R1 OUT R2 " = " R3, (cx[]){ L, l, vl(A, n), vl(W, n) }, 4);
        return vl(W, n);
    }
    if(ne) return 0;
    cas_work_text("", "Unit vector = " FR "a" DN "|a|" OUT " = " FR "1" DN R0 OUT R1 " = " R2, (cx[]){ l, vl(A, n), vl(U, n) }, 3);
    return l;
}

static cx vratio(cx a, cx const *e, int ne)
{
    cx A[3], B[3], D[3], P[3];
    int n, m;
    if(ne != 3 || !vec(a, A, &n) || !vec(e[0], B, &m) || m != n || !number(e[1]) || !number(e[2])) return 0;
    cx s = cas_simplify(c_add(e[1], e[2]));
    if(c_is(s, 0)) return 0;
    cx k = cas_simplify(c_div(e[1], s));
    for(int i = 0; i < 3; i++) { D[i] = cas_simplify(c_sub(B[i], A[i])); P[i] = cas_simplify(c_add(A[i], c_mul(k, D[i]))); }
    cas_work_text("", "AB = OB - OA = " R0, (cx[]){ vl(D, n) }, 1);
    cas_work_text("", "AP:PB = " R0 ":" R1 ", so AP = " FR R0 DN R2 OUT "AB", (cx[]){ e[1], e[2], s }, 3);
    cas_work_text("", "OP = OA + " FR R0 DN R1 OUT "AB", (cx[]){ e[1], s }, 2);
    cas_work_text("", "OP = " R0 " + " R1 R2, (cx[]){ vl(A, n), k, vl(D, n) }, 3);
    cas_work_text("", "OP = " R0, (cx[]){ vl(P, n) }, 1);
    return vl(P, n);
}

static cx vpar(cx u, cx const *e, int ne)
{
    cx U[3], V[3];
    int n, m;
    if(ne != 1 || !vec(u, U, &n) || !vec(e[0], V, &m) || m != n) return 0;
    int sym = cas_main_symbol(u);
    if(sym < 0) return 0;
    cx eq = 0;
    for(int j = 0; j < n && !eq; j++)
        if(c_is(V[j], 0)) {
            static char const *const part[3] = { "i", "j", "k" };
            char t[96];
            snprintf(t, sizeof t, "Parallel to " R0 ": no %s part, so", part[j]);
            cas_work_text("", t, (cx[]){ vl(V, n) }, 1);
            eq = c_rel(R_EQ, U[j], c_int(0));
        }
    if(!eq) {
        cas_work_text("Parallel:", "one is a multiple of the other, so the ratios are equal", NULL, 0);
        cas_work_text("", FR R0 DN R1 OUT " = " FR R2 DN R3 OUT, (cx[]){ U[0], V[0], U[1], V[1] }, 4);
        eq = c_rel(R_EQ, cas_simplify(c_mul(U[0], V[1])), cas_simplify(c_mul(U[1], V[0])));
    }
    cas_work("", eq);
    int nw = cas_work_n();
    cx sol = cas_solve(eq, sym);
    cas_work_trim(nw);
    if(!sol || c_type(sol) != C_LIST || !c_n(sol)) return 0;
    for(int i = 0; i < c_n(sol) && i < 3; i++) {
        cx k = c_arg(sol, i), W[3];
        cas_work("", c_rel(R_EQ, c_sym(sym), k));
        for(int j = 0; j < 3; j++) W[j] = cas_simplify(cas_subst(U[j], sym, k));
        int jn = 0;
        while(jn < n && c_is(V[jn], 0)) jn++;
        if(jn == n) continue;
        cx lam = cas_simplify(c_div(W[jn], V[jn]));
        cas_work_text("", "Check: " R0 " = " R1 R2, (cx[]){ vl(W, n), lam, vl(V, n) }, 3);
    }
    return c_n(sol) == 1 ? c_rel(R_EQ, c_sym(sym), c_arg(sol, 0)) : sol;
}

static cx vpgram(cx a, cx const *e, int ne)
{
    cx A[3], B[3], C[3], D[3], E[3];
    int n, m, k;
    if(ne != 2 || !vec(a, A, &n) || !vec(e[0], B, &m) || !vec(e[1], C, &k) || m != n || k != n) return 0;
    for(int i = 0; i < 3; i++) { E[i] = cas_simplify(c_sub(C[i], B[i])); D[i] = cas_simplify(c_add(A[i], E[i])); }
    cas_work_text("ABCD a parallelogram:", "AD = BC", NULL, 0);
    cas_work_text("", "BC = OC - OB = " R0 " - " R1 " = " R2, (cx[]){ vl(C, n), vl(B, n), vl(E, n) }, 3);
    cas_work_text("", "OD = OA + BC = " R0 " + " R1 " = " R2, (cx[]){ vl(A, n), vl(E, n), vl(D, n) }, 3);
    return vl(D, n);
}

//--- proof ---------------------------------------------------------------------------------------------

static bool prime(int64_t v)
{
    if(v < 2) return false;
    for(int64_t p = 2; p * p <= v; p++) if(v % p == 0) return false;
    return true;
}

static void factor_text(int64_t v, char *t, int size)
{
    int k = 0;
    int64_t m = v;
    for(int64_t p = 2; p * p <= m && k < size - 24; p++) {
        int e = 0;
        while(m % p == 0) { m /= p; e++; }
        if(e) k += snprintf(t + k, size - k, e > 1 ? "%s%lld" PW "%d" OUT : "%s%lld", k ? TIMES : "", (long long)p, e);
    }
    if(m > 1) snprintf(t + k, size - k, "%s%lld", k ? TIMES : "", (long long)m);
}

static cx cexample(cx f)
{
    int sym = cas_main_symbol(f);
    if(sym < 0) return 0;
    bool primes = sym == 15;                /* P: the claim is for every prime p */
    char n[4], t[160];
    lname(sym, n);
    cas_work_text("Claim:", R0 " is prime", (cx[]){ f }, 1);
    snprintf(t, sizeof t, primes ? "Try the primes %s = 2, 3, 5, 7, ..." : "Try %s = 1, 2, 3, ...", n);
    cas_work_text("", t, NULL, 0);
    int shown = 0, first = -1, last = -1, count = 0;
    for(int64_t i = primes ? 2 : 1; i < 2000; i++) {
        if(primes && !prime(i)) continue;
        int64_t v;
        cx val = cas_simplify(cas_subst(f, sym, c_int(i)));
        if(cas_error || !c_integer(val, &v)) return 0;
        if(prime(v)) {
            if(shown < 5) { snprintf(t, sizeof t, "%s = %lld: " R0 ", prime", n, (long long)i); cas_work_text("", t, (cx[]){ val }, 1); shown++; }
            else { if(first < 0) first = (int)i; last = (int)i; count++; }
            continue;
        }
        if(first >= 0) {
            snprintf(t, sizeof t, first == last ? "%s = %d: prime" : "%s = %d to %d: all prime (%d cases)", n, first, last, count);
            cas_work_text("", t, NULL, 0);
        }
        char fs[64] = "";
        if(v > 1) factor_text(v, fs, sizeof fs);
        int k = snprintf(t, sizeof t, "%s = %lld: " R0 " = " R1, n, (long long)i);
        if(v > 1) snprintf(t + k, sizeof t - k, " = %s", fs);
        cas_work_text("", t, (cx[]){ cas_subst_raw(f, sym, c_int(i)), val }, 2);
        cas_work_text("", v > 1 ? "Not prime: a counter-example" : "Not prime (a prime is 2 or more): a counter-example", NULL, 0);
        return c_rel(R_EQ, c_sym(sym), c_int(i));
    }
    return 0;
}

/* f(N) = 2q + p (p 0 or 1) for N = 2M (odd 0) or 2M + 1 (odd 1): the line, and p; -1 if not whole */
static int parity_case(cx e, int sym, int M, int odd, char const *n)
{
    cx s = odd ? c_add(c_mul(c_int(2), c_sym(M)), c_int(1)) : c_mul(c_int(2), c_sym(M));
    cx g = cas_expand(cas_subst(e, sym, s));
    cx c0 = cas_simplify(cas_subst(g, M, c_int(0)));
    int64_t v;
    if(!c_integer(c0, &v)) return -1;
    int64_t p = ((v % 2) + 2) % 2, r = (v - p) / 2;
    cx q = cas_expand(c_add(c_div(c_sub(g, c0), c_int(2)), c_int(r)));
    cx c[9];
    int d = cas_poly(q, M, c, 8);
    if(d < 0) return -1;
    for(int i = 0; i <= d; i++) { int64_t w; if(!c_integer(c[i], &w)) return -1; }
    char t[120], mm[4];
    lname(M, mm);
    snprintf(t, sizeof t, "%s %s, %s = %s: " R0, n, odd ? "odd" : "even", n, odd ? (M == 12 ? "2M + 1" : "2K + 1") : (M == 12 ? "2M" : "2K"));
    cas_work_text("", t, (cx[]){ g }, 1);
    cas_work_text("", p ? "= 2(" R0 ") + 1: odd" : "= 2(" R0 "): even", (cx[]){ q }, 1);
    return (int)p;
}

static cx nproof(cx f, char *word, int size)
{
    int sym = cas_main_symbol(f);
    if(sym < 0) return 0;
    cx e = cas_expand(f);
    cx c[9];
    int d = cas_poly(e, sym, c, 8);
    if(d < 1) return 0;
    int64_t g = 0;
    for(int i = 0; i <= d; i++) {
        int64_t w;
        if(!c_integer(c[i], &w)) return 0;
        while(w) { int64_t t = g % w; g = w; w = t; }
    }
    if(g < 0) g = -g;
    char n[4], t[120];
    lname(sym, n);
    if(c_cmp(e, f)) cas_work_text("Expand:", R0 " = " R1, (cx[]){ f, e }, 2);
    else cas_work_text("Collect:", R0, (cx[]){ e }, 1);
    if(g >= 2) {
        cx q = cas_simplify(c_div(e, c_int(g)));
        cas_work_text("", "= " R0 "(" R1 ")", (cx[]){ c_int(g), q }, 2);
        snprintf(t, sizeof t, R0 " is a whole number when %s is, so this is a multiple of " R1, n);
        cas_work_text("", t, (cx[]){ q, c_int(g) }, 2);
        snprintf(word, size, "Multiple of %lld", (long long)g);
        return 0;
    }
    if(d == 2 && !c_cmp(c[2], c[1])) {
        cx nn = c_mul(c_sym(sym), c_add(c_sym(sym), c_int(1)));
        cas_work_text("", R0 " = " R1 R2 " + " R3, (cx[]){ e, c[2], nn, c[0] }, 4);
        snprintf(t, sizeof t, R0 " is even: one of %s, %s + 1 is even", n, n);
        cas_work_text("", t, (cx[]){ nn }, 1);
    }
    int M = c_free_of(e, 12) ? 12 : 10;
    int p0 = parity_case(e, sym, M, 0, n), p1 = parity_case(e, sym, M, 1, n);
    if(p0 < 0 || p1 < 0) return 0;
    if(p0 == p1) {
        snprintf(t, sizeof t, "%s in both cases: %s for every whole number %s", p0 ? "Odd" : "Even", p0 ? "odd" : "even", n);
        cas_work_text("", t, NULL, 0);
        snprintf(word, size, p0 ? "Always Odd" : "Always Even");
    }
    else {
        snprintf(t, sizeof t, "%s when %s is even, %s when %s is odd", p0 ? "Odd" : "Even", n, p1 ? "odd" : "even", n);
        cas_work_text("", t, NULL, 0);
        snprintf(word, size, "Not Always Odd or Even");
    }
    return 0;
}

//--- the entry ---------------------------------------------------------------------------------------

cx cas_wk1(int which, cx a, cx const *e, int ne, char *word, int size)
{
    word[0] = 0;
    switch(which) {
    case 0: return ne == 2 ? cosrule(a, e[0], e[1]) : 0;
    case 1: return ne == 2 ? cosrulea(a, e[0], e[1]) : 0;
    case 2: return ne == 2 ? trisin(a, e[0], e[1]) : 0;
    case 3: return ne == 0 ? trigexact(a) : 0;
    case 4: return ne == 1 ? quadtp(a, e[0]) : 0;
    case 5: return ne == 1 ? gradpt(a, e[0]) : 0;
    case 6: return vmag(a, e, ne);
    case 7: return vratio(a, e, ne);
    case 8: return vpar(a, e, ne);
    case 9: return vpgram(a, e, ne);
    case 10: return ne == 0 ? cexample(a) : 0;
    case 11: return ne == 0 ? nproof(a, word, size) : 0;
    }
    return 0;
}

/* E13, E14: linmodel(1 or 2, gradient, intercept) of the log10 straight line */
cx cas_linmodel_mc(int kind, cx m, cx c)
{
    if(!number(m) || !number(c)) return 0;
    int64_t w;
    /* the values as the question gives them: decimals (2.25 is typed as 9/4) */
    if(!c_integer(m, &w)) m = c_flt(cas_eval(m, NULL));
    if(!c_integer(c, &w)) c = c_flt(cas_eval(c, NULL));
    cx a = c_integer(c, &w) && w >= 0 && w < 10 ? cas_simplify(c_pow(c_int(10), c)) : c_flt(pow(10, cas_eval(c, NULL)));
    if(kind == 1) {
        cas_work_text("Power model:", "y = ax" PW "n" OUT ", so log y = log a + n log x", NULL, 0);
        cas_work_text("", "Gradient: n = " R0, (cx[]){ m }, 1);
        cas_work_text("", "Intercept: log a = " R0 ", so a = 10" PW R0 OUT " = " R1, (cx[]){ c, a }, 2);
        cas_work_text("", "y = " R0 "x" PW R1 OUT, (cx[]){ a, m }, 2);
        return c_rel(R_EQ, c_sym(24), c_mul(a, c_pow(c_sym(23), m)));
    }
    cx b = c_integer(m, &w) && w >= 0 && w < 10 ? cas_simplify(c_pow(c_int(10), m)) : c_flt(pow(10, cas_eval(m, NULL)));
    cas_work_text("Exponential model:", "y = ab" PW "x" OUT ", so log y = log a + x log b", NULL, 0);
    cas_work_text("", "Gradient: log b = " R0 ", so b = 10" PW R0 OUT " = " R1, (cx[]){ m, b }, 2);
    cas_work_text("", "Intercept: log a = " R0 ", so a = 10" PW R0 OUT " = " R1, (cx[]){ c, a }, 2);
    cas_work_text("", "y = " R0 TIMES R1 PW "x" OUT, (cx[]){ a, b }, 2);
    return c_rel(R_EQ, c_sym(24), c_mul(a, c_pow(b, c_sym(23))));
}
