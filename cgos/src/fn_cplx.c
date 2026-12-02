/* CG100+ (CX1): the evaluator's complex numbers, angles and relations.

   evx_cplx: Catalog > Complex Number (Abs is the |z| template: eval.c hands a complex value
   to cx_abs; Arg, Conjg, ReP, ImP, the result forms >r<theta and >a+bi), the polar mark
   (SHIFT 8, priority 9 of the manual's Calculation Priority Sequence; "Invalid Polar Form"
   when r or theta is complex), complex powers and logarithms (eval.c hands them here:
   cx_pow, cx_ln), Catalog > Angle/Coord/Sexa (the degree, radian and gradian marks, Pol(,
   Rec( as lists, >DMS).
   evx_logic: = != < > <= >= (priority 13: 1 or 0), And (14), Or, Xor (15), Not(.

   A complex value keeps its parts as doubles (eval.h), so the exact forms the OS shows
   (sqrt(3)i, sqrt(2)/2+sqrt(2)/2 i, pi i, 1+sqrt(3)i) are found again from the doubles by
   cx_exact: a fraction, +-sqrt of a fraction, or a part of pi. Measured on the real OS 02.20
   (tests/cplx_ref): (1+2i)/(3-4i) = -0.2+0.4i (a rational part is a decimal unless the line
   had a fraction, root or pi, as for real answers), (1+i)^8 = 16, sqrt(-3) = sqrt(3)i,
   e^(i pi) = -1, i^i = 0.2078795764, ln(-1) = pi i, (-8)^(1/3) = 1+sqrt(3)i in a+bi but -2 in
   Real, sin(i) = Non-Real ERROR in every mode. */
#include "eval.h"
#include "fn_prep.h"
#include "fn_list.h"
#include <math.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int cx_form;                    /* this line's own result form: 1 >a+bi, 2 >r<theta, 3 >DMS (eval.c resets it) */

static char const why_polar[] = "r and the angle of r<theta must be real numbers";
static char const why_nonreal[] = "This needs real numbers";

static value_t cplx(double re, double im)
{
    double mag = fabs(re) > fabs(im) ? fabs(re) : fabs(im);
    if(fabs(im) < 1e-15 * mag) im = 0;           /* cos(pi) and friends: no stray parts */
    if(fabs(re) < 1e-15 * mag) re = 0;
    value_t v = ev_real(re);
    v.im = im;
    return v;
}

static value_t pi_times(value_t k)
{
    value_t p = ev_frac(1, 1);
    p.t[0].pi = 1;
    p.d = M_PI;
    return ev_mul(k, p);
}

/* p/q (q to 10000), +-sqrt of one, or (p/q)pi (q to 12) when x is one to 1e-11 of its size;
   else the decimal */
value_t cx_exact(double x)
{
    if(x == 0) return ev_frac(0, 1);
    if(!isfinite(x) || fabs(x) > 1e9) return ev_real(x);
    double tol = 1e-11 * (fabs(x) > 1 ? fabs(x) : 1);
    value_t r = fn_snap(x, tol);
    if(r.exact) return r;
    value_t s = fn_snap(x * x, 2 * fabs(x) * tol);
    if(s.exact && s.d > 0) {
        value_t w = ev_sqrt(s);
        if(w.exact && fabs(w.d - fabs(x)) <= 4 * tol) return x < 0 ? ev_sub(ev_frac(0, 1), w) : w;
    }
    double k = x / M_PI * 12;
    if(fabs(k - round(k)) < 1e-9 * (fabs(k) > 1 ? fabs(k) : 1) && fabs(k) < 1e6)
        return pi_times(ev_frac((int64_t)llround(k), 12));
    return ev_real(x);
}

/* An angle th in radians, in the angle unit; exact for a multiple of 15 degrees when exact */
static value_t angle_out(double th, bool exact)
{
    double k = th / M_PI * 12;
    if(exact && fabs(k - round(k)) < 1e-9) {
        int64_t kk = llround(k);
        if(ev_angle == ANGLE_RAD) return pi_times(ev_frac(kk, 12));
        if(ev_angle == ANGLE_DEG) return ev_frac(kk * 15, 1);
        return ev_frac(kk * 50, 3);
    }
    return ev_real(ev_angle == ANGLE_DEG ? th * 180 / M_PI : ev_angle == ANGLE_GRA ? th * 200 / M_PI : th);
}

/* An angle in the angle unit, in radians */
static double to_rad(double a)
{
    return ev_angle == ANGLE_DEG ? a * M_PI / 180 : ev_angle == ANGLE_GRA ? a * M_PI / 200 : a;
}

/* The OS's range: -pi < theta <= pi */
static double arg_of(double re, double im)
{
    if(im == 0) return re < 0 ? M_PI : 0;
    return atan2(im, re);
}

//--- Called from eval.c ----------------------------------------------------------

value_t cx_abs(value_t a)
{
    double r2 = a.d * a.d + a.im * a.im;
    value_t s = fn_snap(r2, 1e-12 * (r2 > 1 ? r2 : 1));
    if(s.exact) {
        value_t w = ev_sqrt(s);
        if(w.exact) return w;
    }
    return ev_real(hypot(a.d, a.im));
}

/* a^b with a or b complex, or a < 0 with b not whole in a complex mode: the principal value */
value_t cx_pow(value_t a, value_t b)
{
    if(a.d == 0 && a.im == 0) {
        if(b.d > 0) return ev_frac(0, 1);
        return ev_fail(EV_MATH, "Zero to a negative power");
    }
    double lr = log(hypot(a.d, a.im)), th = arg_of(a.d, a.im);
    double er = b.d * lr - b.im * th, ei = b.d * th + b.im * lr;
    double m = exp(er);
    if(!isfinite(m)) return ev_fail(EV_MATH, "The answer is 10^100 or more");
    return cplx(m * cos(ei), m * sin(ei));
}

/* ln a (ten: log a) for a complex, or a < 0 in a complex mode */
value_t cx_ln(value_t a, bool ten)
{
    if(a.d == 0 && a.im == 0) return ev_fail(EV_MATH, "ln of zero");
    double re = log(hypot(a.d, a.im)), im = arg_of(a.d, a.im);
    if(ten) { re /= log(10); im /= log(10); }
    return cplx(re, im);
}

//--- Catalog > Complex Number ------------------------------------------------------

static value_t f_arg(value_t const *a, int n)
{
    (void)n;
    bool exact = a[0].im ? true : a[0].exact;
    return angle_out(arg_of(a[0].d, a[0].im), exact);
}

static value_t f_conjg(value_t const *a, int n)
{
    (void)n;
    value_t v = a[0];
    v.im = -v.im;
    return v;
}

static value_t f_rep(value_t const *a, int n)
{
    (void)n;
    return a[0].im ? cx_exact(a[0].d) : a[0];
}

static value_t f_imp(value_t const *a, int n)
{
    (void)n;
    return a[0].im ? cx_exact(a[0].im) : ev_frac(0, 1);
}

static value_t to_polar(value_t v) { cx_form = 2; return v; }
static value_t to_rect(value_t v) { cx_form = 1; return v; }

/* r<theta: theta in the angle unit */
static value_t op_polar(value_t r, value_t th)
{
    if(r.im || th.im) return ev_fail(EV_POLAR, why_polar);
    if(th.exact && th.n == 0) return r;                  /* r<0 */
    double t = to_rad(th.d);
    return cplx(r.d * cos(t), r.d * sin(t));
}

//--- Catalog > Angle/Coord/Sexa --------------------------------------------------

/* x in the unit "from" (ANGLE_*), in the angle unit */
static value_t angle_mark(value_t x, int from)
{
    if(x.im) return ev_fail(EV_NONREAL, why_nonreal);
    int to = ev_angle;
    if(from == to) return x;
    /* through degrees */
    value_t deg;
    if(from == ANGLE_DEG) deg = x;
    else if(from == ANGLE_GRA) deg = ev_mul(x, ev_frac(9, 10));
    else if(x.exact && x.n == 1 && x.t[0].pi == 1) {     /* (p/q)pi radians: exact */
        value_t k = x;
        k.t[0].pi = 0;
        k.d = x.d / M_PI;
        deg = ev_mul(k, ev_frac(180, 1));
    }
    else if(x.exact && x.n == 0) deg = x;
    else deg = ev_real(x.d * 180 / M_PI);
    if(to == ANGLE_DEG) return deg;
    if(to == ANGLE_GRA) return ev_mul(deg, ev_frac(10, 9));
    if(!deg.exact) return ev_real(deg.d * M_PI / 180);
    ev_want_exact();
    return pi_times(ev_div(deg, ev_frac(180, 1)));
}

static value_t mark_deg(value_t x) { return angle_mark(x, ANGLE_DEG); }
static value_t mark_rad(value_t x) { return angle_mark(x, ANGLE_RAD); }
static value_t mark_gra(value_t x) { return angle_mark(x, ANGLE_GRA); }
static value_t to_dms(value_t v) { cx_form = 3; return v; }

static value_t pair(value_t a, value_t b)
{
    value_t v = lst_new(2);
    if(!v.kind) return v;
    mat_of(v)->v[0] = a;
    mat_of(v)->v[1] = b;
    return v;
}

/* Pol(x, y) = {r, theta} */
static value_t f_pol(value_t const *a, int n)
{
    (void)n;
    if(a[0].im || a[1].im) return ev_fail(EV_NONREAL, why_nonreal);
    value_t r = ev_sqrt(ev_add(ev_mul(a[0], a[0]), ev_mul(a[1], a[1])));
    if(!r.exact) r = ev_real(hypot(a[0].d, a[1].d));
    return pair(r, angle_out(arg_of(a[0].d, a[1].d), a[0].exact && a[1].exact));
}

/* Rec(r, theta) = {x, y} */
static value_t f_rec(value_t const *a, int n)
{
    (void)n;
    if(a[0].im || a[1].im) return ev_fail(EV_NONREAL, why_nonreal);
    double t = to_rad(a[1].d), x = a[0].d * cos(t), y = a[0].d * sin(t);
    double mag = fabs(a[0].d);
    if(fabs(x) < 1e-15 * mag) x = 0;
    if(fabs(y) < 1e-15 * mag) y = 0;
    bool ex = a[0].exact && a[1].exact;
    return pair(ex ? cx_exact(x) : ev_real(x), ex ? cx_exact(y) : ev_real(y));
}

void evx_cplx(void)
{
    ev_register("Arg(", 1, 1, f_arg);
    ev_register("Conjg(", 1, 1, f_conjg);
    ev_register("?ReP(", 1, 1, f_rep);
    ev_register("ImP(", 1, 1, f_imp);
    ev_register_postfix("?r?theta", to_polar);          /* >r<theta (the Catalog's text) */
    ev_register_postfix("?a+b?", to_rect);              /* >a+bi */
    ev_register_infix("`ang", 9, op_polar);            /* the polar mark 7F54 (math2d.c) */
    ev_register_postfix("`dg", mark_deg);              /* the marks 9C, AC, BC (math2d.c) */
    ev_register_postfix("`rd", mark_rad);
    ev_register_postfix("`gr", mark_gra);
    ev_register_postfix("?DMS", to_dms);
    ev_register("Pol(", 2, 2, f_pol);
    ev_register("Rec(", 2, 2, f_rec);
}

//--- Relations and logic -----------------------------------------------------------

static bool same(value_t a, value_t b)
{
    if(a.exact && b.exact) { value_t d = ev_sub(a, b); if(d.exact) return d.n == 0; }
    double s = fabs(a.d) + fabs(b.d) + fabs(a.im) + fabs(b.im);
    return fabs(a.d - b.d) <= 1e-13 * s && fabs(a.im - b.im) <= 1e-13 * s;
}

static value_t truth(bool t) { return ev_frac(t ? 1 : 0, 1); }

/* The order of two real values: -1, 0 or 1 (equal as =) */
static int order(value_t a, value_t b, bool *ok)
{
    *ok = !a.im && !b.im;
    if(!*ok) { ev_fail(EV_NONREAL, why_nonreal); return 0; }
    if(same(a, b)) return 0;
    return a.d < b.d ? -1 : 1;
}

static value_t op_eq(value_t a, value_t b) { return truth(same(a, b)); }
static value_t op_ne(value_t a, value_t b) { return truth(!same(a, b)); }
static value_t op_lt(value_t a, value_t b) { bool ok; int o = order(a, b, &ok); return truth(ok && o < 0); }
static value_t op_gt(value_t a, value_t b) { bool ok; int o = order(a, b, &ok); return truth(ok && o > 0); }
static value_t op_le(value_t a, value_t b) { bool ok; int o = order(a, b, &ok); return truth(ok && o <= 0); }
static value_t op_ge(value_t a, value_t b) { bool ok; int o = order(a, b, &ok); return truth(ok && o >= 0); }

static bool yes(value_t a) { return a.d != 0 || a.im != 0; }
static value_t op_and(value_t a, value_t b) { return truth(yes(a) && yes(b)); }
static value_t op_or(value_t a, value_t b) { return truth(yes(a) || yes(b)); }
static value_t op_xor(value_t a, value_t b) { return truth(yes(a) != yes(b)); }
static value_t f_not(value_t const *a, int n) { (void)n; return truth(!yes(a[0])); }

void evx_logic(void)
{
    ev_register_infix("=", 13, op_eq);
    ev_register_infix("!=", 13, op_ne);
    ev_register_infix("<>", 13, op_ne);                /* WA1: what math2d.c writes for the not-equal sign */
    ev_register_infix("<", 13, op_lt);
    ev_register_infix(">", 13, op_gt);                 /* WA1: the store is "`>" */
    ev_register_infix("<=", 13, op_le);
    ev_register_infix(">=", 13, op_ge);
    ev_register_infix("And", 14, op_and);
    ev_register_infix("Or", 15, op_or);
    ev_register_infix("Xor", 15, op_xor);
    ev_register("Not(", 1, 1, f_not);
}
