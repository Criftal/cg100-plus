/* Host harness for the Formula Solver's engine (src/x_formula.c): textbook
   mechanics questions with closed-form answers, then random states with some
   fields hidden, which must come back.
     cd cgos && gcc -O1 -g -fsanitize=address,undefined -DXF_HOST -Isrc \
         tests/formtest.c src/x_formula.c src/cas.c -lm -o /tmp/formtest
   (tests/formtest.py does that and runs it.)   -v: every case */
#include "x_formula.h"
#include "cas.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define Q NAN                       /* unknown */
#define D2R (3.14159265358979323846 / 180)
#define g 9.8
#define SIND(x) sin((x) * D2R)
#define COSD(x) cos((x) * D2R)

static int passed, total, verbose;
static double sol[XF_SOLS][XF_MAXF];

static bool near_(double a, double b) { return fabs(a - b) <= 1e-8 * (1 + fabs(b)); }

static void show(int form, double const *v)
{
    for(int i = 0; i < xf_forms[form].nf; i++) printf(" %.12g", v[i]);
    printf("\n");
}

static bool has_set(int form, int n, double const *want)
{
    for(int k = 0; k < n; k++) {
        bool ok = true;
        for(int i = 0; i < xf_forms[form].nf; i++) if(!near_(sol[k][i], want[i])) ok = false;
        if(ok) return true;
    }
    return false;
}

/* exactly the nsets expected, in their order */
static void check(char const *what, int form, double const *known, int rc_want, int nsets,
                  double const want[][XF_MAXF])
{
    int n, rc = xf_solve(form, known, sol, &n);
    bool ok = rc == rc_want;
    if(ok && rc == XF_OK) {
        ok = n == nsets;
        for(int k = 0; ok && k < nsets; k++)
            for(int i = 0; i < xf_forms[form].nf; i++) if(!near_(sol[k][i], want[k][i])) ok = false;
    }
    total++;
    passed += ok;
    if(!ok || verbose) {
        printf("%s %s: rc %d (want %d), %d sets\n", ok ? "ok  " : "FAIL", what, rc, rc_want, n);
        if(rc == XF_OK) for(int k = 0; k < n; k++) show(form, sol[k]);
        if(!ok) for(int k = 0; k < nsets; k++) { printf(" want"); show(form, want[k]); }
    }
}

#define K(...) (double const[XF_MAXF]){ __VA_ARGS__ }
#define SETS(...) (double const[][XF_MAXF]){ __VA_ARGS__ }
#define ONE_(what, form, known, ...) check(what, form, known, XF_OK, 1, SETS({ __VA_ARGS__ }))
#define TWO_(what, form, known, a, b) check(what, form, known, XF_OK, 2, SETS(a, b))
#define ONE1(what, form, known, a) check(what, form, known, XF_OK, 1, SETS(a))
#define BAD(what, form, known, rc) check(what, form, known, rc, 0, NULL)
#define S(...) { __VA_ARGS__ }

enum { SUVAT, PROJ, UP, DOWN, MOM };

static void suvat(void)             /* s u v a t */
{
    double t = sqrt(40 / g);
    ONE_("dropped 20 m", SUVAT, K(20, 0, Q, g, Q), 20, 0, g * t, g, t);
    ONE_("car from rest", SUVAT, K(Q, 0, Q, 2.5, 8), 80, 0, 20, 2.5, 8);
    ONE_("braking", SUVAT, K(Q, 30, 0, -5, Q), 90, 30, 0, -5, 6);
    ONE_("find a, t", SUVAT, K(100, 10, 30, Q, Q), 100, 10, 30, 4, 5);
    ONE_("find u, a", SUVAT, K(60, Q, 20, Q, 4), 60, 10, 20, 2.5, 4);
    ONE_("find s, a", SUVAT, K(Q, 5, 17, Q, 6), 66, 5, 17, 2, 6);
    ONE_("find u, v", SUVAT, K(45, Q, Q, 2, 5), 45, 4, 14, 2, 5);
    ONE_("find s, u", SUVAT, K(Q, Q, 25, 3, 4), 76, 13, 25, 3, 4);
    ONE_("find v, a", SUVAT, K(50, 20, Q, Q, 5), 50, 20, 0, -4, 5);
    ONE_("find s, t", SUVAT, K(Q, 3, 15, 1.5, Q), 72, 3, 15, 1.5, 8);
    /* thrown up at 20, 15 m up: twice */
    double t1 = (20 - sqrt(400 - 2 * g * 15)) / g, t2 = (20 + sqrt(400 - 2 * g * 15)) / g;
    TWO_("up past 15 m", SUVAT, K(15, 20, Q, -g, Q),
         S(15, 20, 20 - g * t1, -g, t1), S(15, 20, 20 - g * t2, -g, t2));
    TWO_("back to the start", SUVAT, K(0, 19.6, Q, -9.8, Q),
         S(0, 19.6, 19.6, -9.8, 0), S(0, 19.6, -19.6, -9.8, 4));
    /* the very top: one t, found from a curve that only touches 0 */
    ONE_("top (touching)", SUVAT, K(400 / (2 * g), 20, Q, -g, Q), 400 / (2 * g), 20, 0, -g, 20 / g);
    ONE_("top, exact", SUVAT, K(20, 20, Q, -10, Q), 20, 20, 0, -10, 2);
    BAD("above the top", SUVAT, K(25, 20, Q, -10, Q), XF_NO_SOLUTION);
    TWO_("two close times", SUVAT, K(19.999999, 20, Q, -10, Q),
         S(19.999999, 20, sqrt(400 - 20 * 19.999999), -10, 2 - sqrt(400 - 20 * 19.999999) / 10),
         S(19.999999, 20, -sqrt(400 - 20 * 19.999999), -10, 2 + sqrt(400 - 20 * 19.999999) / 10));
    ONE_("down from a cliff", SUVAT, K(-30, 5, Q, -g, Q), -30, 5, -sqrt(25 + 2 * g * 30), -g,
         (5 + sqrt(25 + 2 * g * 30)) / g);
    ONE_("constant speed", SUVAT, K(100, 20, Q, 0, Q), 100, 20, 20, 0, 5);
    ONE_("huge time, tiny a", SUVAT, K(Q, 1.234567891e-7, 0, Q, 1e9), 1.234567891e-7 * 1e9 / 2, 1.234567891e-7, 0,
         -1.234567891e-16, 1e9);
    BAD("one value", SUVAT, K(10, Q, Q, Q, Q), XF_NOT_ENOUGH);
    BAD("two values", SUVAT, K(10, 2, Q, Q, Q), XF_NOT_ENOUGH);
    BAD("any time fits", SUVAT, K(0, 5, -5, Q, Q), XF_NOT_ENOUGH);
    BAD("negative time", SUVAT, K(Q, 1, Q, 1, -2), XF_RANGE);
    BAD("never gets there", SUVAT, K(10, 0, Q, -1, Q), XF_NO_SOLUTION);
    BAD("inconsistent", SUVAT, K(10, 0, 10, 1, 10), XF_NO_SOLUTION);
    BAD("all given", SUVAT, K(80, 0, 20, 2.5, 8), XF_NOTHING);
}

static void proj(void)              /* U angle h g t R H V */
{
#define PR(U, th, h, t) S(U, th, h, g, t, (U) * COSD(th) * (t), \
    (h) + pow((U) * SIND(th), 2) / (2 * g), sqrt((U) * (U) + 2 * g * (h)))
#define TF(U, th, h) (((U) * SIND(th) + sqrt(pow((U) * SIND(th), 2) + 2 * g * (h))) / g)
    ONE1("20 at 30", PROJ, K(20, 30, 0, g, Q, Q, Q, Q), PR(20, 30, 0, TF(20, 30, 0)));
    ONE1("25 at 60", PROJ, K(25, 60, 0, g, Q, Q, Q, Q), PR(25, 60, 0, TF(25, 60, 0)));
    ONE1("from a cliff", PROJ, K(15, 40, 50, g, Q, Q, Q, Q), PR(15, 40, 50, TF(15, 40, 50)));
    ONE1("horizontal", PROJ, K(12, 0, 20, g, Q, Q, Q, Q), PR(12, 0, 20, TF(12, 0, 20)));
    ONE_("straight up", PROJ, K(14, 90, 0, g, Q, Q, Q, Q), 14, 90, 0, g, 28 / g, 0, 10, 14);
    BAD("flat on the ground", PROJ, K(10, 0, 0, g, Q, Q, Q, Q), XF_NO_SOLUTION);
    /* any one of U, angle, R, t unknown, the others given */
    double t = TF(20, 35, 0), R = 20 * COSD(35) * t;
    ONE1("U unknown", PROJ, K(Q, 35, 0, g, t, R, Q, Q), PR(20, 35, 0, t));
    ONE1("angle unknown", PROJ, K(20, Q, 0, g, t, R, Q, Q), PR(20, 35, 0, t));
    ONE1("R unknown", PROJ, K(20, 35, 0, g, t, Q, Q, Q), PR(20, 35, 0, t));
    ONE1("t unknown", PROJ, K(20, 35, 0, g, Q, R, Q, Q), PR(20, 35, 0, t));
    /* every two of them */
    double t5 = TF(18, 50, 10), R5 = 18 * COSD(50) * t5;
    ONE1("U angle", PROJ, K(18, 50, 10, g, Q, Q, Q, Q), PR(18, 50, 10, t5));
    ONE1("U t", PROJ, K(18, Q, 10, g, t5, Q, Q, Q), PR(18, 50, 10, t5));
    ONE1("angle t", PROJ, K(Q, 50, 10, g, t5, Q, Q, Q), PR(18, 50, 10, t5));
    ONE1("angle R", PROJ, K(Q, 50, 10, g, Q, R5, Q, Q), PR(18, 50, 10, t5));
    ONE1("R t", PROJ, K(Q, Q, 10, g, t5, R5, Q, Q), PR(18, 50, 10, t5));
    /* U and R: a low and a high path */
    double a = asin(30 * g / 400) / D2R / 2;
    TWO_("U R: two angles", PROJ, K(20, Q, 0, g, Q, 30, Q, Q), PR(20, a, 0, TF(20, a, 0)),
         PR(20, 90 - a, 0, TF(20, 90 - a, 0)));
    ONE1("U R: longest throw", PROJ, K(20, Q, 0, g, Q, 400 / g, Q, Q), PR(20, 45, 0, TF(20, 45, 0)));
    BAD("U R: too far", PROJ, K(20, Q, 0, g, Q, 41, Q, Q), XF_NO_SOLUTION);
    ONE1("angle from H", PROJ, K(20, Q, 0, g, Q, Q, 5, Q),
         PR(20, asin(sqrt(10 * g) / 20) / D2R, 0, TF(20, asin(sqrt(10 * g) / 20) / D2R, 0)));
    ONE1("U from H", PROJ, K(Q, 30, 0, g, Q, Q, 5, Q),
         PR(sqrt(10 * g) / 0.5, 30, 0, TF(sqrt(10 * g) / 0.5, 30, 0)));
    ONE1("height from t", PROJ, K(10, 0, Q, g, 3, Q, Q, Q), PR(10, 0, 4.5 * g, 3.0));
    ONE_("g on the moon", PROJ, K(10, 45, 0, Q, Q, 61.7283950617284, Q, Q), 10, 45, 0, 1.62,
         2 * 10 * SIND(45) / 1.62, 61.7283950617284, 50 / (2 * 1.62), 10);
    ONE1("R H", PROJ, K(Q, Q, 10, g, Q, R5, 10 + pow(18 * SIND(50), 2) / (2 * g), Q), PR(18, 50, 10, t5));
    double a2 = atan(4 * 5 / 30.0) / D2R, U2 = sqrt(10 * g) / SIND(a2);
    ONE1("R H from the ground", PROJ, K(Q, Q, 0, g, Q, 30, 5, Q), PR(U2, a2, 0, TF(U2, a2, 0)));
    BAD("t H leave U open", PROJ, K(Q, Q, 0, g, 2, Q, 4.9, Q), XF_NOT_ENOUGH);
    BAD("angle only", PROJ, K(Q, 30, 0, g, Q, Q, Q, Q), XF_NOT_ENOUGH);
    /* landing 5 m above the launch: passed twice */
    double r5 = sqrt(pow(20 * SIND(60), 2) - 10 * g), ta = (20 * SIND(60) - r5) / g, tb = (20 * SIND(60) + r5) / g;
    TWO_("land higher up", PROJ, K(20, 60, -5, g, Q, Q, Q, Q), PR(20, 60, -5, ta), PR(20, 60, -5, tb));
    BAD("no time at all", PROJ, K(20, 60, 0, g, 0, Q, Q, Q), XF_RANGE);
    BAD("angle 120", PROJ, K(10, 120, 0, g, Q, Q, Q, Q), XF_RANGE);
    /* PG09: a maximum range given (at 45 degrees): U = sqrt(Rg) */
    ONE1("U from the maximum range", PROJ, K(Q, 45, 0, g, Q, 40, Q, Q), PR(sqrt(40 * g), 45, 0, TF(sqrt(40 * g), 45, 0)));
}

/* angle m g mu P a R F; dir +1: moving up (friction down the slope) */
static void forces(int form, int dir)
{
#define FS(th, m, mu, a) S(th, m, g, mu, (m) * g * SIND(th) + dir * (mu) * (m) * g * COSD(th) + (m) * (a), \
    a, (m) * g * COSD(th), (mu) * (m) * g * COSD(th))
    static double const cases[6][4] = { { 30, 5, 0.2, 1 }, { 0, 10, 0.5, 2 }, { 25, 2.5, 0.3, 0 },
        { 45, 8, 0.1, -1.5 }, { 10, 0.4, 0.8, 0.25 }, { 60, 12, 0.35, 3 } };
    for(int c = 0; c < 6; c++) {
        double th = cases[c][0], m = cases[c][1], mu = cases[c][2], a = cases[c][3];
        double w[XF_MAXF] = FS(th, m, mu, a);
        char name[64];
        /* each of P, a, mu, m as the unknown, with R and F unknown too */
        static int const hide[4] = { 4, 5, 3, 1 };
        for(int h = 0; h < 4; h++) {
            double k[XF_MAXF];
            memcpy(k, w, sizeof k);
            k[6] = k[7] = Q;
            k[hide[h]] = Q;
            if(hide[h] == 1 && fabs(w[4]) < 1e-9) continue;
            snprintf(name, sizeof name, "%s %d hide %d", dir > 0 ? "up" : "down", c, hide[h]);
            check(name, form, k, XF_OK, 1, (double const (*)[XF_MAXF])w);
        }
    }
    double th[XF_MAXF] = FS(35, 3, 0.25, 0.5);
    double k[XF_MAXF];
    memcpy(k, th, sizeof k); k[0] = Q; k[4] = Q; k[7] = Q;     /* angle from R */
    check("angle from R", form, k, XF_OK, 1, (double const (*)[XF_MAXF])th);
    memcpy(k, th, sizeof k); k[3] = Q; k[5] = Q; k[4] = Q;
    BAD("not enough", form, k, XF_NOT_ENOUGH);
}

static void forces_extra(void)
{
    /* sliding down a rough slope with no push (a up the slope is negative) */
    double a = -(g * SIND(30) - 0.2 * g * COSD(30));
    ONE_("slides down", DOWN, K(30, 4, g, 0.2, 0, Q, Q, Q), 30, 4, g, 0.2, 0, a,
         4 * g * COSD(30), 0.8 * g * COSD(30));
    /* slowing on a rough floor */
    ONE_("stops on the flat", UP, K(0, 3, g, 0.4, 0, Q, Q, Q), 0, 3, g, 0.4, 0, -0.4 * g, 3 * g, 1.2 * g);
    ONE_("mu from F, R", UP, K(0, 2, g, Q, 10, Q, Q, 4.9), 0, 2, g, 0.25, 10, (10 - 4.9) / 2, 2 * g, 4.9);
    BAD("no mu fits", UP, K(0, 2, g, Q, 1, 5, Q, Q), XF_NO_SOLUTION);
    BAD("mass 0", UP, K(0, 0, g, 0.1, 1, Q, Q, Q), XF_RANGE);
}

/* UX5: the reason the last solve gave (xf_why_*): equation e, field f (-1: an equation that does not
   hold, v its first side), v the root outside the range */
static void why_is(char const *what, int e, int f, double v)
{
    bool ok = xf_why_eq == e && xf_why_field == f && near_(f >= 0 ? xf_why_val : xf_why_lhs, v);
    total++;
    passed += ok;
    if(!ok || verbose)
        printf("%s %s: eq %d field %d val %.10g lhs %.10g rhs %.10g\n", ok ? "ok  " : "FAIL", what, xf_why_eq, xf_why_field, xf_why_val, xf_why_lhs, xf_why_rhs);
}
static uint16_t sout[XF_SOLS][XF_MAXF];
static void sym_check(char const *what, int form, char const *const *text, double const *known, char const *const *want);
#define T_(...) (char const *const[XF_MAXF]){ __VA_ARGS__ }

static void moments(void)           /* L W p q W1 d1 W2 d2 R1 R2 */
{
#define R2_(L, W, p, q, A, a, B, b) (((W) * ((L) / 2.0 - (p)) + (A) * ((a) - (p)) + (B) * ((b) - (p))) / ((q) - (p)))
/* UX5: q (the field) is support Y's distance from the right-hand end; q here is from the left */
#define MS(L, W, p, q, A, a, B, b) S(L, W, p, (L) - (q), A, a, B, b, \
    (W) + (A) + (B) - R2_(L, W, p, q, A, a, B, b), R2_(L, W, p, q, A, a, B, b))
    static double const c[7][8] = {
        { 6, 100, 1, 5, 50, 2, 0, 0 }, { 4, 200, 0, 4, 100, 1, 0, 0 }, { 5, 80, 1, 4, 40, 5, 0, 0 },
        { 8, 300, 2, 6, 150, 0, 90, 7 }, { 10, 0, 0, 10, 500, 3, 200, 8 }, { 3, 60, 0.5, 2, 20, 3, 10, 0 },
        { 12, 450, 3, 10, 120, 6, 75, 12 } };
    for(int i = 0; i < 7; i++) {
        double const *x = c[i];
        double w[XF_MAXF] = MS(x[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7]);
        double k[XF_MAXF];
        memcpy(k, w, sizeof k); k[8] = k[9] = Q;
        char name[32];
        snprintf(name, sizeof name, "beam %d", i);
        check(name, MOM, k, XF_OK, 1, (double const (*)[XF_MAXF])w);
    }
    /* about to tilt about q: R1 = 0, how far out can the load go? */
    ONE_("tipping distance", MOM, K(6, 100, 1, 2, 80, Q, 0, 0, 0, Q),
         6, 100, 1, 2, 80, 4 + 100 * 1.0 / 80, 0, 0, 0, 180);
    ONE_("tipping load", MOM, K(6, 100, 1, 2, Q, 6, 0, 0, 0, Q), 6, 100, 1, 2, 50, 6, 0, 0, 0, 150);
    ONE_("load from reactions", MOM, K(6, 100, 0, 0, Q, Q, 0, 0, 80, 60), 6, 100, 0, 0, 40, 1.5, 0, 0, 80, 60);
    ONE_("beam's weight", MOM, K(4, Q, 0, 0, 60, 1, 0, 0, Q, 65), 4, 100, 0, 0, 60, 1, 0, 0, 95, 65);
    ONE_("where the support is", MOM, K(6, 120, 0, Q, 60, 6, 0, 0, Q, 144), 6, 120, 0, 1, 60, 6, 0, 0, 36, 144);
    ONE_("beam and load", MOM, K(6, Q, 1, 1, Q, 2, 0, 0, 100, 50), 6, 50, 1, 1, 100, 2, 0, 0, 100, 50);
    ONE_("two loads", MOM, K(6, 100, 0, 0, Q, 1, Q, 5, 120, 100), 6, 100, 0, 0, 75, 1, 45, 5, 120, 100);
    BAD("two loads unknown", MOM, K(6, 100, 0, 0, Q, Q, 0, 0, Q, Q), XF_NOT_ENOUGH);
    BAD("reactions wrong", MOM, K(6, 100, 0, 0, 0, 0, 0, 0, 80, 60), XF_NO_SOLUTION);
    /* UX5, CRITIQUE-1 task 7 (AQA 7357/2 Jun23 Q17): plank PQ 7 m, X 1.4 m from P, Y 2 m from Q (as the
       question states it), R at X = 4g: the plank's weight 9.6g, R at Y = 5.6g */
    ONE_("aqa jun23 17: q from Q", MOM, K(7, Q, 1.4, 2, 0, 0, 0, 0, 4 * g, Q), 7, 9.6 * g, 1.4, 2, 0, 0, 0, 0, 4 * g, 5.6 * g);
    sym_check("aqa jun23 17: in g", MOM, T_(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "4*G"), K(7, Q, 1.4, 2, 0, 0, 0, 0, Q, Q),
              T_(NULL, "48*G/5", NULL, NULL, NULL, NULL, NULL, NULL, NULL, "28*G/5"));
    /* UX5: no solution says which equation: q read from P (5) puts Y at 2 m, the plank's weight below 0 */
    BAD("aqa jun23 17: q from P", MOM, K(7, Q, 1.4, 5, 0, 0, 0, 0, 4 * g, Q), XF_NO_SOLUTION);
    why_is("why: moments about Y gives W < 0", 2, 1, -1.6 * g);
    BAD("reactions wrong: why", MOM, K(6, 100, 0, 0, 0, 0, 0, 0, 80, 60), XF_NO_SOLUTION);
    why_is("why: resolving 140 = 100", 0, -1, 140);
}

//--- Random states ---------------------------------------------------------------------

static double rnd(double lo, double hi) { return lo + (hi - lo) * (rand() / (double)RAND_MAX); }

/* a true state of the form's physics */
static void truth(int form, double *w)
{
    if(form == SUVAT) {
        double u = rnd(-40, 40), a = rnd(-12, 12), t = rnd(0.05, 30);
        double v[XF_MAXF] = { u * t + a * t * t / 2, u, u + a * t, a, t };
        memcpy(w, v, sizeof v);
    }
    else if(form == PROJ) {
        double U = rnd(1, 80), th = rnd(1, 88), h = rand() & 1 ? 0 : rnd(0, 100), t = TF(U, th, h);
        double v[XF_MAXF] = PR(U, th, h, t);
        memcpy(w, v, sizeof v);
    }
    else if(form == UP || form == DOWN) {
        int dir = form == UP ? 1 : -1;
        double th = rnd(1, 85), m = rnd(0.1, 50), mu = rnd(0.01, 1.2), a = rnd(-8, 8);
        double v[XF_MAXF] = FS(th, m, mu, a);
        memcpy(w, v, sizeof v);
    }
    else if(form == 5) {            /* Collisions */
        double m = rnd(0.2, 9), n = rnd(0.2, 9), u = rnd(1, 12), u2 = rnd(-8, 0.9), e = rnd(0.05, 0.95);
        double v[XF_MAXF] = { m, n, u, u2, ((m - e * n) * u + n * (1 + e) * u2) / (m + n), ((n - e * m) * u2 + m * (1 + e) * u) / (m + n), e };
        v[7] = n * (v[5] - u2);
        v[8] = 0.5 * m * n / (m + n) * (1 - e * e) * (u - u2) * (u - u2);
        v[9] = 100 * v[8] / (0.5 * m * u * u + 0.5 * n * u2 * u2);
        v[10] = e * (u - u2);
        memcpy(w, v, sizeof v);
    }
    else if(form == XF_MORE + 1) {  /* a wall */
        double m = rnd(0.2, 9), p = rnd(0.5, 12), q = rnd(0.5, 12), e = rnd(0.05, 0.95);
        double v[XF_MAXF] = { m, p, q, hypot(p, q), atan2(q, p) / D2R, e, hypot(p, e * q), atan2(e * q, p) / D2R, 0,
            m * q * (1 + e), 0.5 * m * q * q * (1 - e * e), 100 * q * q * (1 - e * e) / (p * p + q * q) };
        v[8] = v[4] + v[7];
        memcpy(w, v, sizeof v);
    }
    else if(form == XF_MORE + 2) {  /* up a slope: v from the rest */
        double m = rnd(0.5, 20), u = rnd(4, 15), th = rnd(5, 60), mu = rnd(0, 0.6), R = rnd(0, 5), P = rnd(0, 40);
        double F = mu * m * g * COSD(th), d = rnd(0.2, 0.9) * 0.5 * m * u * u / (m * g * SIND(th) + F + R);
        double v[XF_MAXF] = { m, g, u, sqrt(u * u - 2 * g * d * SIND(th) + 2 * (P - F - R) * d / m), th, d, mu, R, P, d * SIND(th), F };
        memcpy(w, v, sizeof v);
    }
    else if(form == XF_MORE + 6) {  /* centre of mass */
        double v[XF_MAXF] = { rnd(1, 9), rnd(-5, 5), rnd(-5, 5), rnd(1, 9), rnd(-5, 5), rnd(-5, 5), rnd(1, 9), rnd(-5, 5), rnd(-5, 5) };
        v[9] = (v[0] * v[1] + v[3] * v[4] + v[6] * v[7]) / (v[0] + v[3] + v[6]);
        v[10] = (v[0] * v[2] + v[3] * v[5] + v[6] * v[8]) / (v[0] + v[3] + v[6]);
        memcpy(w, v, sizeof v);
    }
    else {
        double L = rnd(2, 20), W = rnd(0, 500), p = rnd(0, L / 3), q = rnd(2 * L / 3, L);
        double A = rnd(1, 300), a = rnd(0, L), B = rnd(1, 300), b = rnd(0, L);
        double v[XF_MAXF] = MS(L, W, p, q, A, a, B, b);
        memcpy(w, v, sizeof v);
    }
}

/* Hide 1 .. maxhide fields. Whatever is solved must contain the true state
   (a full list of XF_SOLS sets may not), and every set must satisfy the
   form. Returns how many were solved */
static void random_states(int form, int count, int minhide, int maxhide, char const *name)
{
    int solved = 0, stalled = 0, wrong = 0;
    for(int c = 0; c < count; c++) {
        double w[XF_MAXF], k[XF_MAXF];
        truth(form, w);
        memcpy(k, w, sizeof k);
        int hide = minhide + rand() % (maxhide - minhide + 1);
        /* (UX5: the pull's angle and the weight, added last, stay at their 0: they have tests of their own) */
        int nh = form == UP || form == DOWN ? 8 : form == 19 ? 11 : xf_forms[form].nf;
        for(int h = 0; h < hide;) {
            int i = rand() % nh;
            if(isnan(k[i])) continue;
            k[i] = Q; h++;
        }
        int n, rc = xf_solve(form, k, sol, &n);
        if(rc == XF_NOT_ENOUGH) { stalled++; continue; }
        if(rc == XF_OK && (has_set(form, n, w) || n == XF_SOLS)) { solved++; continue; }
        if(wrong++ < 4) {
            printf("FAIL %s random: rc %d n %d\n known", name, rc, n); show(form, k);
            printf(" truth"); show(form, w);
            if(rc == XF_OK) for(int j = 0; j < n; j++) show(form, sol[j]);
        }
    }
    total++;
    passed += !wrong;
    printf("%-8s random: %d solved, %d not enough values, %d wrong of %d\n", name, solved, stalled, wrong, count);
}

static void normal(void)
{
    ONE_("normal x from p", XF_NORMAL1, K(Q, 0.95, Q, 100.0, 15.0), 124.67280440427207, 0.95, 1.6448536269514715, 100.0, 15.0);
    ONE_("normal p from x", XF_NORMAL1, K(120.0, Q, Q, 100.0, 15.0), 120.0, 0.9087887802741321, 1.3333333333333333, 100.0, 15.0);
    ONE_("normal mu", XF_NORMAL1, K(52.0, 0.3, Q, Q, 4.0), 52.0, 0.3, -0.5244005127080407, 54.097602050832165, 4.0);
    ONE_("normal sigma", XF_NORMAL1, K(30.0, 0.9, Q, 25.0, Q), 30.0, 0.9, 1.2815515655446008, 25.0, 3.901520730361894);
    ONE_("normal z typed", XF_NORMAL1, K(Q, Q, 1.5, 10.0, 2.0), 13.0, 0.9331927987311419, 1.5, 10.0, 2.0);
    ONE_("normal mu sigma", XF_NORMAL2, K(50.0, 0.8, Q, 40.0, 0.1, Q, Q, Q), 50.0, 0.8, 0.8416212335729144, 40.0, 0.1, -1.2815515655446008, 46.03602102512462, 4.70993223168479);
    ONE_("normal mu sigma 2", XF_NORMAL2, K(2.5, 0.975, Q, 1.2, 0.05, Q, Q, Q), 2.5, 0.975, 1.9599639845400536, 1.2, 0.05, -1.6448536269514726, 1.7931811108058167, 0.36062850887540826);
    ONE_("normal mu sigma 3", XF_NORMAL2, K(120.0, 0.6, Q, 90.0, 0.3, Q, Q, Q), 120.0, 0.6, 0.2533471031357998, 90.0, 0.3, -0.5244005127080407, 110.22766133994806, 38.57292441514026);
    BAD("normal p 1.2", XF_NORMAL1, K(1, 1.2, Q, 0, 1), XF_RANGE);
    BAD("normal p 0", XF_NORMAL1, K(1, 0, Q, 0, 1), XF_RANGE);
    BAD("normal statements disagree", XF_NORMAL2, K(50, 0.1, Q, 40, 0.8, Q, Q, Q), XF_NO_SOLUTION);
}
/* Letters (PG01): each result checked against its formula at sample values */
static void sym_check(char const *what, int form, char const *const *text, double const *known, char const *const *want)
{
    int n, rc = xf_solve_sym(form, known, text, sout, &n);
    bool ok = rc == XF_OK && n >= 1;
    for(int i = 0; ok && i < xf_forms[form].nf; i++) {
        if(!want[i]) continue;
        cx w = cas_parse(want[i]);
        double sv[S_COUNT];
        for(int k = 0; k < S_COUNT; k++) sv[k] = 1.3 + 0.37 * k;
        double a = cas_eval(sout[0][i], sv), b = cas_eval(w, sv);
        if(!(fabs(a - b) <= 1e-9 * (1 + fabs(b)))) ok = false;
    }
    total++;
    passed += ok;
    if(!ok || verbose) {
        printf("%s %s: rc %d, %d sets\n", ok ? "ok  " : "FAIL", what, rc, n);
        for(int k = 0; rc == XF_OK && k < n; k++) {
            for(int i = 0; i < xf_forms[form].nf; i++) { char t[200]; cas_text(sout[k][i], t, sizeof t); printf("  %s", t); }
            printf("\n");
        }
    }
}
#define NN (double const[XF_MAXF]){ Q, Q, Q, Q, Q, Q, Q, Q, Q, Q, Q, Q, Q, Q, Q }
static void letters(void)
{
    /* suvat: s u v a t */
    sym_check("suvat s, v from u, -g, t", SUVAT, T_(NULL, "U", NULL, "~G", "T"), NN, T_("U*T-G*T^2/2", NULL, "U-G*T"));
    sym_check("suvat t from u, v, a", SUVAT, T_(NULL, "U", "V", "A", NULL), NN, T_("(V^2-U^2)/(2*A)", NULL, NULL, NULL, "(V-U)/A"));
    sym_check("suvat v^2 from u, a, s", SUVAT, T_("H", "0", NULL, "G", NULL), NN, T_(NULL, NULL, "sqrt(2*G*H)"));
    /* projectile: U, angle, h, g, t, R, H, V: range and time of flight in letters, launched from the ground */
    double k0[XF_MAXF] = { Q, Q, 0, Q, Q, Q, Q, Q };
    sym_check("projectile R and t in letters", PROJ, T_("U", "A", NULL, "G", NULL, NULL, NULL, NULL), k0,
              T_(NULL, NULL, NULL, NULL, "2*U*sin(A)/G", "2*U^2*sin(A)*cos(A)/G", "U^2*sin(A)^2/(2*G)"));
}

enum { COLL = 5, ENER, POWR, CIRC, ELAS, SHMF };
static void more_forms(void)
{
    /* m1 m2 u1 u2 v1 v2 e I loss */
    ONE_("collision", COLL, K(2, 3, 4, -1, Q, Q, 0.5, Q, Q, Q, Q), 2, 3, 4, -1, -0.5, 2, 0.5, 9, 11.25, 1125 / 17.5, 2.5);
    ONE_("collision e from speeds", COLL, K(2, 3, 4, -1, -0.5, 2, Q, Q, Q, Q, Q), 2, 3, 4, -1, -0.5, 2, 0.5, 9, 11.25, 1125 / 17.5, 2.5);
    ONE_("collision coalesce", COLL, K(1, 1, 6, 0, Q, Q, 0, Q, Q, Q, Q), 1, 1, 6, 0, 3, 3, 0, 3, 9, 50, 0);
    BAD("collision e 1.5", COLL, K(1, 1, 6, 0, Q, Q, 1.5, Q, Q, Q, Q), XF_RANGE);
    /* m g u v h W R d */
    ONE_("energy fall 5 m", ENER, K(2, 9.8, 0, Q, -5, 0, 0, 0), 2, 9.8, 0, 9.899494936611665, -5, 0, 0, 0);
    ONE_("energy resistance", ENER, K(2, 9.8, 10, 0, 0, 0, Q, 25), 2, 9.8, 10, 0, 0, 0, 4, 25);
    /* P F v R m g angle a */
    ONE_("power accel", POWR, K(30000, Q, 20, 500, 1200, 9.8, 0, Q), 30000, 1500, 20, 500, 1200, 9.8, 0, 1000.0 / 1200);
    ONE_("power max speed", POWR, K(30000, Q, Q, 500, 1200, 9.8, 0, 0), 30000, 500, 60, 500, 1200, 9.8, 0, 0);
    /* m r v w a F T */
    ONE_("circular", CIRC, K(0.5, 2, 3, Q, Q, Q, Q), 0.5, 2, 3, 1.5, 4.5, 2.25, 4.1887902047863905);
    /* lambda l x T EPE k */
    ONE_("elastic", ELAS, K(20, 0.5, 0.1, Q, Q, Q), 20, 0.5, 0.1, 4, 0.2, 40);
    /* w T a x v vmax amax */
    ONE_("shm", SHMF, K(2, Q, 0.5, 0.3, Q, Q, Q), 2, 3.14159265358979323846, 0.5, 0.3, 0.8, 1, 2);
    sym_check("collision in letters", COLL, T_("M", "M", "U", "0", NULL, NULL, "E", NULL, NULL), NN,
              T_(NULL, NULL, NULL, NULL, "U*(1-E)/2", "U*(1+E)/2", NULL, "M*U*(1+E)/2", "M*U^2*(1-E^2)/4"));
    sym_check("circular in letters", CIRC, T_("M", "R", "V", NULL, NULL, NULL, NULL), NN,
              T_(NULL, NULL, NULL, "V/R", "V^2/R", "M*V^2/R", "2*pi*R/V"));
}

enum { APF = 13, GPF, TRIF, ARCF };
static void pure_forms(void)
{
    /* a d n term sum (NOV4FIX3: the Sigma term, from, to rows first) */
    ONE_("ap", APF, K(Q, Q, Q, 3, 2, 10, Q, Q), 0, 0, 0, 3, 2, 10, 21, 120);
    ONE_("ap find d", APF, K(Q, Q, Q, 5, Q, 20, Q, 670), 0, 0, 0, 5, 3, 20, 62, 670);
    /* a r n term sum sinf */
    ONE_("gp", GPF, K(Q, Q, 8, 0.5, 4, Q, Q, Q), 0, 0, 8, 0.5, 4, 1, 15, 16);     /* NOV2FIX1: the Sigma term, n from rows first */
    /* a b c A B C area: 3-4-5 */
    ONE_("triangle sss", TRIF, K(3, 4, 5, Q, Q, Q, Q), 3, 4, 5, 36.86989764584402, 53.13010235415598, 90, 6);
    TWO_("triangle ambiguous", TRIF, K(5, 6, Q, 50, Q, Q, Q),
         S(5, 6, 1.8883931653743624, 50, 113.18283291181302, 16.817167088186988, 4.339779272276663),
         S(5, 6, 5.82505815086411, 50, 66.81716708818698, 63.18283291181302, 13.386760281943085));
    /* r theta arc sector segment chord perimeter */
    ONE_("sector", ARCF, K(2, 1.5, Q, Q, Q, Q, Q), 2, 1.5, 3, 3, 1.005010026791891, 2.7265550400933365, 7);
}

//--- Reverse solving (PG09) ------------------------------------------------------------
/* Each answer is the closed form (worked by hand; the paper parts against
   their mark schemes): the macros below are the forward physics. */
enum { OBL = XF_MORE, WALL, SLUP, SLDN, VCIRC, VOUT, COM };

/* like check(), with xf_solve_any */
static void any(char const *what, int form, double const *known, int rc_want, int nsets, double const want[][XF_MAXF])
{
    int n, rc = xf_solve_any(form, known, sol, &n);
    bool ok = rc == rc_want;
    if(ok && rc == XF_OK) {
        ok = n == nsets;
        for(int k = 0; ok && k < nsets; k++)
            for(int i = 0; i < xf_forms[form].nf; i++)
                if(!(isnan(want[k][i]) ? isnan(sol[k][i]) : near_(sol[k][i], want[k][i]))) ok = false;
    }
    total++;
    passed += ok;
    if(!ok || verbose) {
        printf("%s %s: rc %d (want %d), %d sets\n", ok ? "ok  " : "FAIL", what, rc, rc_want, n);
        if(rc == XF_OK) for(int k = 0; k < n; k++) show(form, sol[k]);
        if(!ok) for(int k = 0; k < nsets; k++) { printf(" want"); show(form, want[k]); }
    }
}
#define ANY1(what, form, known, a) any(what, form, known, XF_OK, 1, SETS(a))
#define ANYBAD(what, form, known, rc) any(what, form, known, rc, 0, NULL)

/* the Working of the exact search has a line that starts with this */
static void work_has(char const *what, int form, double const *known, char const *const *text, char const *label)
{
    int n;
    cas_work_reset();
    xf_solve_sym(form, known, text, sout, &n);
    bool ok = false;
    for(int i = 0; i < cas_work_n(); i++) if(!strncmp(cas_work_label(i), label, strlen(label))) ok = true;
    total++;
    passed += ok;
    if(!ok || verbose) {
        printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        for(int i = 0; i < cas_work_n(); i++) {
            char t[300] = "";
            if(cas_work_expr(i)) cas_text(cas_work_expr(i), t, sizeof t);
            printf("    %s %s\n", cas_work_label(i), t);
        }
    }
}

/* m1 m2 u1 u2 v1 v2 e I loss loss% v2-v1 */
#define CV1(m, n, u, w, e) ((((m) - (e) * (n)) * (u) + (n) * (1 + (e)) * (w)) / ((m) + (n)))
#define CV2(m, n, u, w, e) ((((n) - (e) * (m)) * (w) + (m) * (1 + (e)) * (u)) / ((m) + (n)))
#define CLOSS(m, n, u, w, e) (0.5 * (m) * (n) / ((m) + (n)) * (1 - (e) * (e)) * ((u) - (w)) * ((u) - (w)))
#define CO_(m, n, u, w, e) S(m, n, u, w, CV1(m, n, u, w, e), CV2(m, n, u, w, e), e, (n) * (CV2(m, n, u, w, e) - (w)), \
    CLOSS(m, n, u, w, e), 100 * CLOSS(m, n, u, w, e) / (0.5 * (m) * (u) * (u) + 0.5 * (n) * (w) * (w)), (e) * ((u) - (w)))
/* m1 m2 e u1 a1 u2 a2 P Q v1 b1 v2 b2 I loss: a, b the velocities along the line of centres before */
#define OA_(u, al) ((u) * COSD(al))
#define OB_(m, n, e, u, al, w, be) S(m, n, e, u, al, w, be, \
    CV1(m, n, OA_(u, al), OA_(w, be), e), CV2(m, n, OA_(u, al), OA_(w, be), e), \
    hypot(CV1(m, n, OA_(u, al), OA_(w, be), e), (u) * SIND(al)), \
    atan2((u) * SIND(al), CV1(m, n, OA_(u, al), OA_(w, be), e)) / D2R, \
    hypot(CV2(m, n, OA_(u, al), OA_(w, be), e), (w) * SIND(be)), \
    atan2((w) * SIND(be), CV2(m, n, OA_(u, al), OA_(w, be), e)) / D2R, \
    (n) * (CV2(m, n, OA_(u, al), OA_(w, be), e) - OA_(w, be)), CLOSS(m, n, OA_(u, al), OA_(w, be), e))
/* m "u along" "u perp" u angle e v angle-after turn I loss loss% */
#define WL(m, p, q, e) S(m, p, q, hypot(p, q), atan2(q, p) / D2R, e, hypot(p, (e) * (q)), atan2((e) * (q), p) / D2R, \
    atan2(q, p) / D2R + atan2((e) * (q), p) / D2R, (m) * (q) * (1 + (e)), 0.5 * (m) * (q) * (q) * (1 - (e) * (e)), \
    100 * (q) * (q) * (1 - (e) * (e)) / ((p) * (p) + (q) * (q)))

static void reverse(void)
{
    //--- Collisions
    ONE1("fwd with the new rows", COLL, K(2, 3, 4, -1, Q, Q, 0.5, Q, Q, Q, Q), CO_(2, 3, 4, -1, 0.5));
    /* y431 Jun24 Q4b: KE falls by 21%: e = 0.4 (v1 = 0.65, v2 = 1.05) */
    ONE_("y431 jun24 4b: loss 21%", COLL, K(3, 1, 1, 0, Q, Q, Q, Q, Q, 21, Q), 3, 1, 1, 0, 0.65, 1.05, 0.4, 1.05, 0.315, 21, 0.4);
    /* y421 jun19 Q11a, along the line of centres: uA = 9.5, uB = -2.5 */
    ONE_("y421 jun19 11a: u1, u2", COLL, K(0.2, 0.6, Q, Q, -4, 2, 0.5, Q, Q, Q, Q), 0.2, 0.6, 9.5, -2.5, -4, 2, 0.5, 2.7, 8.1, 810 / 10.9, 6);
    ONE1("e from the loss", COLL, K(2, 3, 4, -1, Q, Q, Q, Q, 11.25, Q, Q), CO_(2, 3, 4, -1, 0.5));
    ONE1("e from the impulse", COLL, K(2, 3, 4, -1, Q, Q, Q, 9, Q, Q, Q), CO_(2, 3, 4, -1, 0.5));
    ONE1("e from the separation speed", COLL, K(2, 3, 4, -1, Q, Q, Q, Q, Q, Q, 2.5), CO_(2, 3, 4, -1, 0.5));
    ONE1("A at rest after: u1", COLL, K(3, 5, Q, 1, 0, Q, 0.8, Q, Q, Q, Q), CO_(3, 5, 9, 1, 0.8));
    ONE1("m2 from v1", COLL, K(2, Q, 4, -1, -0.5, Q, 0.5, Q, Q, Q, Q), CO_(2, 3, 4, -1, 0.5));
    ONE1("m1 from the impulse", COLL, K(Q, 3, 4, -1, Q, Q, 0.5, 9, Q, Q, Q), CO_(2, 3, 4, -1, 0.5));
    /* loss % and e: 192.857 u^2 - 900 u + 514.29 = 0: u = 2/3 or 4 */
    TWO_("u1 from the loss %: two", COLL, K(2, 3, Q, -1, Q, Q, 0.5, Q, Q, 4500 / 70.0, Q),
         CO_(2, 3, 2 / 3.0, -1, 0.5), CO_(2, 3, 4, -1, 0.5));
    TWO_("u1 from the loss: either side", COLL, K(2, 3, Q, -1, Q, Q, 0.5, Q, 11.25, Q, Q),
         CO_(2, 3, -6, -1, 0.5), CO_(2, 3, 4, -1, 0.5));
    BAD("loss more than there is", COLL, K(2, 3, 4, -1, Q, Q, Q, Q, 30, Q, Q), XF_NO_SOLUTION);
    BAD("impulse needs e > 1", COLL, K(2, 3, 4, -1, Q, Q, Q, 13, Q, Q, Q), XF_NO_SOLUTION);
    ONE1("perfectly elastic: loss 0", COLL, K(2, 3, 4, -1, Q, Q, Q, Q, 0, Q, Q), CO_(2, 3, 4, -1, 1));
    /* y431 Nov20 Q6d: m and 3m, loss 5mu^2/24: e = 2/3 */
    sym_check("y431 nov20 6d: e from a loss in letters", COLL, T_("M", "3*M", "U", "0", NULL, NULL, NULL, NULL, "5/24*M*U^2", NULL, NULL), NN,
              T_(NULL, NULL, NULL, NULL, "~U/4", "5*U/12", "2/3", "5*M*U/4"));
    /* y431 Jun24 Q4a: vA = (3 - e)/4, vB = 3(1 + e)/4 */
    sym_check("y431 jun24 4a: speeds in e", COLL, T_("3", "1", "1", "0", NULL, NULL, "E", NULL, NULL, NULL, NULL), NN,
              T_(NULL, NULL, NULL, NULL, "(3-E)/4", "3*(1+E)/4", NULL, "3*(1+E)/4", "3*(1-E^2)/8"));
    sym_check("u from the impulse in letters", COLL, T_("M", "2*M", NULL, "0", NULL, NULL, "1/2", "M*W", NULL, NULL, NULL), NN,
              T_(NULL, NULL, "W", NULL, "0", "W/2"));
    /* y421 jun25 Q7a: 4 kg at 6 hits 6 kg at 3, which leaves at 5: vA = 3, e = 2/3 exactly */
    sym_check("y421 jun25 7a: e exact", COLL, T_(NULL), K(4, 6, 6, 3, Q, 5, Q, Q, Q, Q, Q), T_(NULL, NULL, NULL, NULL, "3", NULL, "2/3", "12", "6"));
    /* y421 jun23 Q12a(ii): m and km (k as L), B at rest: I = kmu(1+e)/(1+k) */
    sym_check("y421 jun23 12a: impulse in letters", COLL, T_("M", "L*M", "U", "0", NULL, NULL, "E", NULL, NULL, NULL, NULL), NN,
              T_(NULL, NULL, NULL, NULL, "U*(1-E*L)/(1+L)", "U*(1+E)/(1+L)", NULL, "L*M*U*(1+E)/(1+L)"));
    work_has("Working: e < 0 rejected", COLL, K(3, 1, 1, 0, Q, Q, Q, Q, Q, 21, Q), NULL, "Rejected: e < 0");
    work_has("Working: e > 1 rejected", COLL, K(2, 3, 4, -1, Q, Q, Q, 13, Q, Q, Q), NULL, "Rejected: e > 1");
    work_has("Working: the equation in e", COLL, K(3, 1, 1, 0, Q, Q, Q, Q, Q, 21, Q), NULL, "Loss as a percentage:");   /* (UX4: as taught) */

    //--- Oblique impact of two spheres
    any("oblique fwd", OBL, K(2, 3, 0.5, 4, 30, 2, 120, Q, Q, Q, Q, Q, Q, Q, Q), XF_OK, 1, SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    any("oblique head on", OBL, K(2, 3, 0.5, 4, 0, 1, 180, Q, Q, Q, Q, Q, Q, Q, Q), XF_OK, 1,
        SETS(S(2, 3, 0.5, 4, 0, 1, 180, -0.5, 2, 0.5, 180, 2, 0, 9, 11.25)));
    /* y421 nov21 Q5: B leaves at 45 degrees: wB = 2.5, wA = 1, e = 0.25 */
    any("y421 nov21 5: e from the angle after", OBL, K(2, 4, Q, 6, 0, 2.5, 90, Q, Q, Q, Q, Q, 45, Q, Q), XF_OK, 1,
        SETS(S(2, 4, 0.25, 6, 0, 2.5, 90, 1, 2.5, 1, 0, 2.5 * sqrt(2), 45, 10, 22.5)));
    /* y421 jun24 Q12b: A at rest after: uA = 9, b = 6.4, vB = 6.63 (c: 15.1 degrees);
       a sphere at rest has no direction: left unknown */
    xf_partial = true;
    any("y421 jun24 12b: A at rest (v along 0)", OBL, K(3, 5, 0.8, Q, 0, 2, 60, 0, Q, Q, Q, Q, Q, Q, Q), XF_OK, 1,
        SETS(S(3, 5, 0.8, 9, 0, 2, 60, 0, 6.4, 0, Q, sqrt(6.4 * 6.4 + 3), atan2(sqrt(3), 6.4) / D2R, 27, 21.6)));
    any("y421 jun24 12b: A at rest (speed 0)", OBL, K(3, 5, 0.8, Q, 0, 2, 60, Q, Q, 0, Q, Q, Q, Q, Q), XF_OK, 1,
        SETS(S(3, 5, 0.8, 9, 0, 2, 60, 0, 6.4, 0, Q, sqrt(6.4 * 6.4 + 3), atan2(sqrt(3), 6.4) / D2R, 27, 21.6)));
    xf_partial = false;
    any("oblique e from the loss", OBL, K(2, 3, Q, 4, 30, 2, 120, Q, Q, Q, Q, Q, Q, Q, 0.5 * 1.2 * 0.75 * pow(4 * COSD(30) + 1, 2)), XF_OK, 1,
        SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    any("oblique e from the impulse", OBL, K(2, 3, Q, 4, 30, 2, 120, Q, Q, Q, Q, Q, Q, 1.2 * 1.5 * (4 * COSD(30) + 1), Q), XF_OK, 1,
        SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    any("oblique u1 from B's angle after", OBL, K(2, 3, 0.5, Q, 30, 2, 120, Q, Q, Q, Q, Q, 45.900222343740850, Q, Q), XF_OK, 1,
        SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    any("oblique e from B's speed after", OBL, K(2, 3, Q, 4, 30, 2, 120, Q, Q, Q, Q, 2.4118937009606949, Q, Q, Q), XF_OK, 1,
        SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    any("oblique m2 from v1 along", OBL, K(2, Q, 0.5, 4, 30, 2, 120, -0.9 + 0.2 * sqrt(3), Q, Q, Q, Q, Q, Q, Q), XF_OK, 1,
        SETS(OB_(2, 3, 0.5, 4, 30, 2, 120)));
    ANYBAD("oblique: B moving off cannot stop A", OBL, K(3, 5, 0.8, Q, 0, 2, 120, 0, Q, Q, Q, Q, Q, Q, Q), XF_NO_SOLUTION);
    sym_check("y421 nov21 5: exact", OBL, T_(NULL), K(2, 4, Q, 6, 0, 2.5, 90, Q, Q, Q, Q, Q, 45, Q, Q),
              T_(NULL, NULL, "1/4", NULL, NULL, NULL, NULL, "1", "5/2"));
    work_has("Working: nov21 5 finds e", OBL, K(2, 4, Q, 6, 0, 2.5, 90, Q, Q, Q, Q, Q, 45, Q, Q), NULL, "e =");

    //--- A sphere and a wall
    ANY1("wall fwd from u, angle", WALL, K(2, Q, Q, 10, 30, 0.5, Q, Q, Q, Q, Q, Q), WL(2, 10 * COSD(30), 5.0, 0.5));
    ANY1("wall fwd from components", WALL, K(2, 3, 4, Q, Q, 0.25, Q, Q, Q, Q, Q, Q), WL(2, 3.0, 4.0, 0.25));
    /* y421 jun19 Q11b: B at 2i+3j, wall parallel to j, loss 1.152 J: e = 0.2; 11c: turned through 41.3 */
    ANY1("y421 jun19 11b: e from the loss", WALL, K(0.6, 3, 2, Q, Q, Q, Q, Q, Q, Q, 1.152, Q), WL(0.6, 3.0, 2.0, 0.2));
    /* y421 jun24 Q12d: KE after is 95% of before: 6.4^2 + 3e^2 = 0.95(6.4^2 + 3) */
    ANY1("y421 jun24 12d: e from 5% lost", WALL, K(5, 6.4, sqrt(3), Q, Q, Q, Q, Q, Q, Q, Q, 5),
         WL(5, 6.4, sqrt(3), sqrt((0.95 * 43.96 - 40.96) / 3)));
    ANY1("wall e from the angle after", WALL, K(1, Q, Q, 8, 40, Q, Q, 25, Q, Q, Q, Q), WL(1, 8 * COSD(40), 8 * SIND(40), tan(25 * D2R) / tan(40 * D2R)));
    ANY1("wall e from a right-angle turn", WALL, K(1, Q, Q, 8, 60, Q, Q, Q, 90, Q, Q, Q), WL(1, 8 * COSD(60), 8 * SIND(60), 1 / 3.0));
    ANY1("wall e from the impulse", WALL, K(0.5, Q, Q, 6, 30, Q, Q, Q, Q, 2.4, Q, Q), WL(0.5, 6 * COSD(30), 3.0, 0.6));
    ANY1("wall e from the speed after", WALL, K(2, 3, 4, Q, Q, Q, sqrt(10), Q, Q, Q, Q, Q), WL(2, 3.0, 4.0, 0.25));
    ANY1("wall u from v and the angles", WALL, K(2, Q, Q, Q, 30, 0.5, hypot(10 * COSD(30), 2.5), Q, Q, Q, Q, Q), WL(2, 10 * COSD(30), 5.0, 0.5));
    ANY1("wall mass from the loss", WALL, K(Q, 3, 4, Q, Q, 0.25, Q, Q, Q, Q, 15, Q), WL(2, 3.0, 4.0, 0.25));
    ANYBAD("wall impulse needs e > 1", WALL, K(0.5, Q, Q, 6, 30, Q, Q, Q, Q, 3.5, Q, Q), XF_NO_SOLUTION);
    work_has("Working: wall, speed < 0 rejected", WALL, K(0.6, 3, 2, Q, Q, Q, Q, Q, Q, Q, 1.152, Q), NULL, "Rejected: speed < 0");

    //--- Energy on a slope: m g u v angle d mu R P h F
    /* y431 Nov20 Q4: 20 kg, 9 to 4 m/s up 30 degrees, mu = sqrt(3)/49, no pull: x = 650/(10g + 6) = 6.25 */
    ANY1("y431 nov20 4: d", SLUP, K(20, g, 9, 4, 30, Q, sqrt(3) / 49, 0, 0, Q, Q), S(20, g, 9, 4, 30, 6.25, sqrt(3) / 49, 0, 0, 3.125, 6));
    ANY1("slope up: v", SLUP, K(2, g, 6, Q, 20, 3, 0.1, 1, 0, Q, Q),
         S(2, g, 6, sqrt(36 - 2 * g * 3 * SIND(20) - 2 * (0.1 * g * COSD(20) + 0.5) * 3), 20, 3, 0.1, 1, 0, 3 * SIND(20), 0.2 * g * COSD(20)));
    ANY1("slope up: steady pull", SLUP, K(5, g, 2, 2, 10, 4, 0.2, 0, Q, Q, Q),
         S(5, g, 2, 2, 10, 4, 0.2, 0, 5 * g * SIND(10) + g * COSD(10), 4 * SIND(10), g * COSD(10)));
    ANY1("slope up: angle", SLUP, K(1, g, 7, 0, Q, 5, 0, 0, 0, Q, Q), S(1, g, 7, 0, 30, 5, 0, 0, 0, 2.5, 0));
    ANY1("slope up: d from the height", SLUP, K(1, g, 7, Q, 30, Q, 0, 0, 0, 1.25, Q), S(1, g, 7, sqrt(49 - 2.5 * g), 30, 2.5, 0, 0, 0, 1.25, 0));
    ANY1("slope down: mu", SLDN, K(2, g, 0, 3, 30, 2, Q, 0, 0, Q, Q), S(2, g, 0, 3, 30, 2, 5.3 / (2 * g * COSD(30)), 0, 0, 1, 5.3));
    ANY1("slope down: u", SLDN, K(3, g, Q, 8, 25, 6, 0, 4, 0, Q, Q), S(3, g, sqrt(64 - 12 * g * SIND(25) + 16), 8, 25, 6, 0, 4, 0, 6 * SIND(25), 0));
    ANY1("slope down: resistance", SLDN, K(3, g, 2, 5, 25, 6, 0, Q, 0, Q, Q), S(3, g, 2, 5, 25, 6, 0, (3 * g * 6 * SIND(25) - 31.5) / 6, 0, 6 * SIND(25), 0));
    sym_check("y431 nov20 4: exact", SLUP, T_(NULL, NULL, NULL, NULL, NULL, NULL, "sqrt(3)/49"), K(20, g, 9, 4, 30, Q, Q, 0, 0, Q, Q),
              T_(NULL, NULL, NULL, NULL, NULL, "25/4", NULL, NULL, NULL, "25/8", "6"));
    sym_check("slope in letters: d to rest", SLUP, T_("M", "G", "U", "0", NULL, NULL, "0", "0", "0", NULL, NULL), K(Q, Q, Q, Q, 30, Q, Q, Q, Q, Q, Q),
              T_(NULL, NULL, NULL, NULL, NULL, "U^2/G", NULL, NULL, NULL, "U^2/(2*G)"));

    //--- Vertical circle: m r g u angle h v T "u min"
    ANY1("circle fwd", VCIRC, K(0.5, 2, g, 10, 60, Q, Q, Q, Q), S(0.5, 2, g, 10, 60, 1, sqrt(100 - 2 * g), 0.5 * (g * 0.5 + (100 - 2 * g) / 2), sqrt(10 * g)));
    ANY1("circle: u from a breaking tension", VCIRC, K(0.5, 2, g, Q, 0, Q, Q, 30, Q), S(0.5, 2, g, sqrt(2 * (60 - g)), 0, 0, sqrt(2 * (60 - g)), 30, sqrt(10 * g)));
    ANY1("circle: where the string goes slack", VCIRC, K(0.5, 2, g, 8, Q, Q, Q, 0, Q),
         S(0.5, 2, g, 8, acos((4 * g - 64) / (6 * g)) / D2R, 2 - 2 * (4 * g - 64) / (6 * g), sqrt(64 - 2 * g * (2 - 2 * (4 * g - 64) / (6 * g))), 0, sqrt(10 * g)));
    ANY1("circle: r from u min", VCIRC, K(1, Q, g, 7, 180, Q, Q, Q, 7), S(1, 1, g, 7, 180, 2, sqrt(g), 0, 7));
    ANY1("circle: u for T = 0 at the top", VCIRC, K(0.5, 2, g, Q, 180, Q, Q, 0, Q), S(0.5, 2, g, sqrt(10 * g), 180, 4, sqrt(2 * g), 0, sqrt(10 * g)));
    ANY1("circle: mass from the tension", VCIRC, K(Q, 2, g, 10, 60, Q, Q, 0.5 * (g * 0.5 + (100 - 2 * g) / 2), Q),
         S(0.5, 2, g, 10, 60, 1, sqrt(100 - 2 * g), 0.5 * (g * 0.5 + (100 - 2 * g) / 2), sqrt(10 * g)));
    /* y421 jun24 Q11b: 1 kg on 0.5 m, 3.2 m/s with the string horizontal; it breaks at 32 N,
       23.1 degrees below the horizontal (66.9 from the downward vertical) */
    ANY1("y421 jun24 11b: u from the speed at 90", VCIRC, K(1, 0.5, g, Q, 90, Q, 3.2, Q, Q), S(1, 0.5, g, sqrt(20.04), 90, 0.5, 3.2, 20.48, sqrt(5 * g * 0.5)));
    ANY1("y421 jun24 11b: angle where it breaks", VCIRC, K(1, 0.5, g, sqrt(20.04), Q, Q, Q, 32, Q),
         S(1, 0.5, g, sqrt(20.04), acos(11.52 / 29.4) / D2R, 0.5 - 0.5 * 11.52 / 29.4, sqrt(20.04 - g * (1 - 11.52 / 29.4)), 32, sqrt(5 * g * 0.5)));
    ANYBAD("circle: never that high", VCIRC, K(0.5, 2, g, 3, 90, Q, Q, Q, Q), XF_NO_SOLUTION);
    /* outside a sphere: m r g u angle h v R */
    ANY1("outside: leaves at cos = 2/3", VOUT, K(1, 2, g, 0, Q, Q, Q, 0), S(1, 2, g, 0, acos(2 / 3.0) / D2R, 2 / 3.0, sqrt(4 * g / 3), 0));
    ANY1("outside: reaction", VOUT, K(2, 3, g, 1, 30, Q, Q, Q),
         S(2, 3, g, 1, 30, 3 - 3 * COSD(30), sqrt(1 + 6 * g * (1 - COSD(30))), 2 * g * COSD(30) - 2 * (1 + 6 * g * (1 - COSD(30))) / 3));
    ANY1("outside: u to leave at 30", VOUT, K(2, 3, g, Q, 30, Q, Q, 0),
         S(2, 3, g, sqrt(3 * g * COSD(30) - 6 * g * (1 - COSD(30))), 30, 3 - 3 * COSD(30), sqrt(3 * g * COSD(30)), 0));
    sym_check("circle in letters: T at the bottom", VCIRC, T_("M", "R", "G", "U", NULL, NULL, NULL, NULL, NULL), K(Q, Q, Q, Q, 0, Q, Q, Q, Q),
              T_(NULL, NULL, NULL, NULL, NULL, "0", "U", "M*G+M*U^2/R", "sqrt(5*G*R)"));

    //--- Centre of mass: m1 x1 y1 m2 x2 y2 m3 x3 y3 xbar ybar
    /* (y421 nov21 Q2's x: 10m x = 1(3m) + 2(5m) + 5(2m), x = 2.3) */
    ANY1("com of three", COM, K(3, 1, 2, 5, 2, 1, 2, 5, 0, Q, Q), S(3, 1, 2, 5, 2, 1, 2, 5, 0, 2.3, 1.1));
    ANY1("com: the mass needed", COM, K(3, 0, 0, Q, 4, 0, 0, 0, 0, 1, Q), S(3, 0, 0, 1, 4, 0, 0, 0, 0, 1, 0));
    ANY1("com: the position needed", COM, K(4, 1, 0, 6, Q, 0, 0, 0, 0, 2.5, Q), S(4, 1, 0, 6, 3.5, 0, 0, 0, 0, 2.5, 0));
    ANY1("com: a part cut out", COM, K(16, 2, 2, -4, 3, 3, 0, 0, 0, Q, Q), S(16, 2, 2, -4, 3, 3, 0, 0, 0, 5 / 3.0, 5 / 3.0));
    ANY1("com: third mass from ybar", COM, K(3, 1, 2, 5, 2, 1, Q, 5, 0, Q, 1.1), S(3, 1, 2, 5, 2, 1, 2, 5, 0, 2.3, 1.1));
    /* y421 jun25 Q1: 7m, 2m, km at (-2,3), (4,2), (1,-2), centre of mass (0, d): k = 6, d = 13/15 */
    ANY1("y421 jun25 1: k and d", COM, K(7, -2, 3, 2, 4, 2, Q, 1, -2, 0, Q), S(7, -2, 3, 2, 4, 2, 6, 1, -2, 0, 13 / 15.0));
    sym_check("y421 jun25 1: d exact", COM, T_(NULL), K(7, -2, 3, 2, 4, 2, Q, 1, -2, 0, Q), T_(NULL, NULL, NULL, NULL, NULL, NULL, "6", NULL, NULL, NULL, "13/15"));
    sym_check("com in letters", COM, T_("M", "0", NULL, "2*M", "A", NULL, NULL, NULL, NULL, NULL, NULL), K(Q, Q, 0, Q, Q, 0, 0, 0, 0, Q, Q),
              T_(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "2*A/3", "0"));
}

/* The exact search (the Working) against the number search: every set it
   finds must be one of theirs */
static void exact_agrees(int form, int count, int maxhide, char const *name)
{
    int both = 0, wrong = 0;
    for(int c = 0; c < count; c++) {
        double w[XF_MAXF], k[XF_MAXF];
        truth(form, w);
        /* (to 3 figures: the exact search works in fractions) */
        for(int i = 0; i < xf_forms[form].nf; i++) k[i] = w[i];
        int hide = 1 + rand() % maxhide;
        /* (UX5: the pull's angle and the weight, added last, stay at their 0: they have tests of their own) */
        int nh = form == UP || form == DOWN ? 8 : form == 19 ? 11 : xf_forms[form].nf;
        for(int h = 0; h < hide;) {
            int i = rand() % nh;
            if(isnan(k[i])) continue;
            k[i] = Q; h++;
        }
        int n, m, rc = xf_solve(form, k, sol, &n);
        if(rc != XF_OK || n == XF_SOLS) continue;
        cas_work_reset();
        if(xf_solve_sym(form, k, NULL, sout, &m) != XF_OK) continue;
        both++;
        for(int s = 0; s < m; s++) {
            bool found = false;
            for(int j = 0; j < n && !found; j++) {
                found = true;
                for(int i = 0; i < xf_forms[form].nf; i++)
                    if(!(fabs(cas_eval(sout[s][i], NULL) - sol[j][i]) <= 1e-6 * (1 + fabs(sol[j][i])))) found = false;
            }
            if(!found && wrong++ < 3) {
                printf("FAIL %s exact: known", name); show(form, k);
                for(int i = 0; i < xf_forms[form].nf; i++) printf(" %.10g", cas_eval(sout[s][i], NULL));
                printf("\n");
            }
        }
    }
    total++;
    passed += !wrong && both > count / 4;
    printf("%-8s exact: %d agree, %d wrong of %d\n", name, both, wrong, count);
}

/* UX5 (CRITIQUE-1 finding 4): a weight instead of the mass, a pull at an angle */
static void ux5_forms(void)
{
    /* forces: angle m g mu P a R F alpha Weight */
    /* AQA 7357/2 Jun23 Q15: a weight of 0.65 N on rough level ground, mu 0.4, a = 0.91: P = 0.3204 */
    ANY1("aqa jun23 15: weight given", UP, K(0, Q, g, 0.4, Q, 0.91, Q, Q, 0, 0.65),
         S(0, 0.65 / g, g, 0.4, 0.26 + 0.91 * 0.65 / g, 0.91, 0.65, 0.26, 0, 0.65));
    ONE_("weight from the mass", UP, K(0, 2, g, 0.5, Q, 0, Q, Q, 0, Q), 0, 2, g, 0.5, g, 0, 2 * g, g, 0, 2 * g);
    {   /* P at 30 above a 20 degree slope, moving up: R = mg cos 20 - P sin 30 */
        double m = 4, mu = 0.3, a = 0.5, P = (m * a + m * g * SIND(20) + mu * m * g * COSD(20)) / (COSD(30) + mu * SIND(30));
        double R = m * g * COSD(20) - P * SIND(30);
        ONE_("pull at an angle, up", UP, K(20, m, g, mu, Q, a, Q, Q, 30, 0), 20, m, g, mu, P, a, R, mu * R, 30, 0);
        ONE_("pull at an angle: a from P", UP, K(20, m, g, mu, P, Q, Q, Q, 30, 0), 20, m, g, mu, P, a, R, mu * R, 30, 0);
        /* (at 60 the other angle with the same P is below 0) */
        double P60 = (m * a + m * g * SIND(20) + mu * m * g * COSD(20)) / (COSD(60) + mu * SIND(60)), R60 = m * g * COSD(20) - P60 * SIND(60);
        ONE_("pull at an angle: the angle", UP, K(20, m, g, mu, P60, a, Q, Q, Q, 0), 20, m, g, mu, P60, a, R60, mu * R60, 60, 0);
        double Pd = (m * a + m * g * SIND(20) - mu * m * g * COSD(20)) / (COSD(30) - mu * SIND(30));
        double Rd = m * g * COSD(20) - Pd * SIND(30);
        ONE_("pull at an angle, moving down", DOWN, K(20, m, g, mu, Q, a, Q, Q, 30, 0), 20, m, g, mu, Pd, a, Rd, mu * Rd, 30, 0);
    }
    /* energy: m g u v h W R d P alpha Weight */
    /* OCR Y421 Jun22 Q6b: 5 kg, P at 25 above a 15 degree slope, 3 N against it, 2 to 5 m/s over 10 m: P = 23.1 */
    double P6b = (0.5 * 5 * 21 + 5 * g * 10 * SIND(15) + 30) / (10 * COSD(25));
    ONE_("ocr jun22 6b: energy, P at 25", ENER, K(5, g, 2, 5, 10 * SIND(15), 0, 3, 10, Q, 25, 0),
         5, g, 2, 5, 10 * SIND(15), 0, 3, 10, P6b, 25, 0);
    ONE_("energy: the weight gives m", ENER, K(Q, g, 0, Q, -5, 0, 0, 0, 0, 0, 19.6), 2, g, 0, sqrt(98), -5, 0, 0, 0, 0, 0, 19.6);
    ONE_("energy: W and P together", ENER, K(2, g, 0, Q, 0, 10, 0, 5, 4, 60, 0), 2, g, 0, sqrt(20), 0, 10, 0, 5, 4, 60, 0);
    /* slope: m g u v angle d mu R P h F alpha Weight */
    ANY1("ocr jun22 6b: slope, P at 25", 19, K(5, g, 2, 5, 15, 10, 0, 3, Q, Q, Q, 25, 0),
         S(5, g, 2, 5, 15, 10, 0, 3, P6b, 10 * SIND(15), 0, 25, 0));
    {   /* mu 0.2 with a pull at 20 above a 10 degree slope: friction mu(mg cos 10 - P sin 20) */
        double m = 3, P = 30, F = 0.2 * (m * g * COSD(10) - P * SIND(20));
        double v = sqrt(4 + 2 * (P * COSD(20) * 6 - F * 6 - m * g * 6 * SIND(10)) / m);
        ANY1("slope: friction less by P sin alpha", 19, K(m, g, 2, Q, 10, 6, 0.2, 0, P, Q, Q, 20, 0),
             S(m, g, 2, v, 10, 6, 0.2, 0, P, 6 * SIND(10), F, 20, 0));
        ANY1("slope: mass from the weight", 19, K(Q, g, 2, v, 10, 6, 0.2, 0, P, Q, Q, 20, m * g),
             S(m, g, 2, v, 10, 6, 0.2, 0, P, 6 * SIND(10), F, 20, m * g));
    }
    /* power: P F v R m g angle a Weight */
    ONE_("power: the weight", POWR, K(30000, Q, Q, 500, Q, g, 0, 0, 1200 * g), 30000, 500, 60, 500, 1200, g, 0, 0, 1200 * g);
    /* the Working: the pull's angle and the weight are written as taught */
    work_has("working: P cos alpha", ENER, K(5, g, 2, 5, 10 * SIND(15), 0, 3, 10, Q, 25, 0), T_(NULL, NULL, NULL, NULL, "10*sin(15*pi/180)"), "Work-energy");
    work_has("working: weight line", UP, K(0, Q, g, 0.4, Q, 0.91, Q, Q, 0, 0.65), T_(NULL), "Weight");
    BAD("weight and mass disagree", UP, K(0, 1, g, 0.4, Q, 0.91, Q, Q, 0, 0.65), XF_NO_SOLUTION);
    why_is("why: the weight line", 4, -1, 0.65);
}

int main(int argc, char **argv)
{
    verbose = argc > 1 && !strcmp(argv[1], "-v");
    suvat();
    proj();
    forces(UP, 1);
    forces(DOWN, -1);
    forces_extra();
    moments();
    normal();
    letters();
    more_forms();
    pure_forms();
    reverse();
    ux5_forms();
    srand(1);
    random_states(SUVAT, 3000, 1, 2, "suvat");
    random_states(PROJ, 3000, 1, 5, "proj");
    random_states(UP, 2000, 1, 4, "up");
    random_states(DOWN, 2000, 1, 4, "down");
    random_states(MOM, 2000, 1, 2, "moments");
    random_states(COLL, 1500, 1, 4, "collide");
    random_states(WALL, 1500, 1, 5, "wall");
    random_states(SLUP, 1500, 1, 2, "slope");
    random_states(COM, 1000, 1, 2, "com");
    exact_agrees(SUVAT, 150, 2, "suvat");
    exact_agrees(COLL, 150, 4, "collide");
    exact_agrees(WALL, 150, 5, "wall");
    exact_agrees(SLUP, 150, 2, "slope");
    exact_agrees(COM, 150, 2, "com");
    printf("passed %d of %d\n", passed, total);
    return passed != total;
}
