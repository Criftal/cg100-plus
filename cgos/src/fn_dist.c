/* CG100+: the Distribution commands (Catalog > Distribution, and P( Q( R( t().
   The maths is distmath.h's; this file is the command layer: argument lists,
   errors, result variables and the discrete-inverse warning.

   ASCII names are Casio's. The Catalog's P( Q( R( are "stdP(" ... in ASCII
   (a typed P( is the variable P times a bracket) and the result variables are
   "(@p())", "(@xInv())" ...: both from dist_token_ascii, which catalog.c
   asks. Both start as eval.c's implied multiplication wants (2p, 3P(1)).

   Argument counts, ranges and errors were measured on the real OS 02.20 in
   Calculate. Its commands do NOT apply the Distribution app's input ranges
   (BinomialPD(3,100000,0.5), PoissonPD(1,1000), GeoPD(1,0.000005) all
   answer). */
#include "eval.h"
#include "fn_dist.h"
#include "fn_list.h"
#include "distmath.h"
#include "os.h"
#include "osfont.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* "infinity", as the OS answers it */
#define OS_INF 9.99e99

double dist_vars[DV_COUNT];
dist_warn_t dist_warn;

/* The OS's own errors: ev_reason points at one of these (the plain-English
   cause), which is how dist_error_name() tells them from a plain Math ERROR */
static char const why_domain[]   = "A value is outside this distribution's range";
static char const why_integer[]  = "This value must be a whole number";
static char const why_relation[] = "Lower is above Upper, or n or M above N";
static char const why_nodata[]   = "Do a 1-Variable calculation in Statistics first";

char const *dist_error_name(char const *reason)
{
    if(reason == why_domain) return "Out of Domain";
    if(reason == why_integer) return "Input value must be integer";
    if(reason == why_relation) return "Wrong argument size\nrelationship.";
    if(reason == why_nodata) return "No Data";
    return NULL;
}

/* The last 1-Variable calculation's mean and population standard deviation
   (Statistics sets them), for t( */
static double one_mean, one_sd;
static bool one_done;

void dist_set_one_var(double mean, double sd)
{
    one_mean = mean; one_sd = sd; one_done = true;
}

static value_t domain(void) { return ev_fail(EV_MATH, why_domain); }
static value_t count_error(void) { return ev_fail(EV_SYNTAX, "Wrong number of values for this function"); }

enum { C_PD, C_CD, C_INV };

typedef struct { char name[15]; uint8_t dist, kind, np, min, max; } cmd_t;

/* np: the distribution's parameters, the last values of the list. Normal's mu
   and sigma may be left off one at a time; Binomial PD and CD with only n and
   P answer a list (not here yet) */
static cmd_t const cmds[] = {
    { "NormPD(",        D_NORMAL,    C_PD,  2, 1, 3 },
    { "NormCD(",        D_NORMAL,    C_CD,  2, 2, 4 },
    { "InvNormCD(",     D_NORMAL,    C_INV, 2, 1, 4 },
    { "tPD(",           D_STUDENT,   C_PD,  1, 2, 2 },
    { "tCD(",           D_STUDENT,   C_CD,  1, 3, 3 },
    { "InvTCD(",        D_STUDENT,   C_INV, 1, 2, 2 },
    { "ChiPD(",         D_CHI2,      C_PD,  1, 2, 2 },
    { "ChiCD(",         D_CHI2,      C_CD,  1, 3, 3 },
    { "InvChiCD(",      D_CHI2,      C_INV, 1, 2, 2 },
    { "FPD(",           D_F,         C_PD,  2, 3, 3 },
    { "FCD(",           D_F,         C_CD,  2, 4, 4 },
    { "InvFCD(",        D_F,         C_INV, 2, 3, 3 },
    { "BinomialPD(",    D_BINOMIAL,  C_PD,  2, 2, 3 },
    { "BinomialCD(",    D_BINOMIAL,  C_CD,  2, 2, 4 },
    { "InvBinomialCD(", D_BINOMIAL,  C_INV, 2, 3, 3 },
    { "PoissonPD(",     D_POISSON,   C_PD,  1, 2, 2 },
    { "PoissonCD(",     D_POISSON,   C_CD,  1, 2, 3 },
    { "InvPoissonCD(",  D_POISSON,   C_INV, 1, 2, 2 },
    { "GeoPD(",         D_GEOMETRIC, C_PD,  1, 2, 2 },
    { "GeoCD(",         D_GEOMETRIC, C_CD,  1, 2, 3 },
    { "InvGeoCD(",      D_GEOMETRIC, C_INV, 1, 2, 2 },
    { "HypergeoPD(",    D_HYPER,     C_PD,  3, 4, 4 },
    { "HypergeoCD(",    D_HYPER,     C_CD,  3, 4, 5 },
    { "InvHypergeoCD(", D_HYPER,     C_INV, 3, 4, 4 },
};
#define NCMD ((int)(sizeof cmds / sizeof *cmds))

/* The unit of the last significant digit of p (15 digits are kept), at most
   0.1: the second probability of a discrete inverse is p less this (measured:
   p = 1 takes 0.1 off) */
static double last_unit(double p)
{
    double unit = pow(10, floor(log10(p)) - 14);
    long long m = (long long)(p / unit + 0.5);
    while(m && m % 10 == 0) { m /= 10; unit *= 10; }
    return unit < 0.1 ? unit : 0.1;
}

/* The smallest x with P(X <= x) >= p; a Poisson or Geometric's for p = 1 is
   the OS's infinity */
static bool discrete_inverse(dist_t const *D, double p, double *x)
{
    double lo, hi;
    dm_support(D, &lo, &hi);
    if(p >= 1 && hi >= 1e300) { *x = OS_INF; return true; }
    return dm_inverse(D, TAIL_LE, p, x);
}

static void discrete_inverse_check(dist_t const *D, double p, double x)
{
    dist_vars[DV_XINV2] = x;
    if(p <= 0) return;
    double unit = last_unit(p), p2 = p - unit, x2;
    if(p2 < 0) p2 = 0;
    if(!discrete_inverse(D, p2, &x2)) return;
    dist_vars[DV_XINV2] = x2;
    if(x2 == x) return;
    dist_warn.pending = true;
    dist_warn.text = NULL;
    dist_warn.area = p;
    dist_warn.unit = unit;
    dist_warn.x = x;
    dist_warn.x2 = x2;
}

static value_t answer(double r)
{
    if(fabs(r) < 1e-99) r = 0;                 /* below the calculator's range */
    return ev_real(r);
}

static value_t store(int var, double r)
{
    if(fabs(r) < 1e-99) r = 0;
    dist_vars[var] = r;
    return ev_real(r);
}

/* A continuous inverse from one tail (TAIL_LE or TAIL_GE); p of 0 or 1 is an
   end of the support, which the OS writes as +-9.99x10^99 (or 0) */
static bool continuous_inverse(dist_t const *D, int tail, double p, double *x)
{
    if(!(p >= 0 && p <= 1)) return false;
    if(p == 0 || p == 1) {
        bool top = (p == 1) == (tail == TAIL_LE);
        bool positive = D->d == D_CHI2 || D->d == D_F;
        *x = top ? OS_INF : positive ? 0 : -OS_INF;
        return true;
    }
    return dm_inverse(D, tail, p, x);
}

/* InvNormCD(p[,mu[,sigma]]) and (tail,p,mu,sigma) or ("L",p[,mu[,sigma]]);
   tail -1 Left, 0 Centre, 1 Right. v: p and what follows it */
static value_t inv_normal(int tail, double const *v, int n)
{
    if(n < 1 || n > 3) return count_error();
    dist_t D = { D_NORMAL, n > 1 ? v[1] : 0, n > 2 ? v[2] : 1, 0 };
    if(!dm_valid(&D)) return domain();
    double p = v[0], x, x2;
    if(tail == 0) {
        /* Centre: p is the middle area; Lower is the answer */
        if(!(p >= 0 && p <= 1)
           || !continuous_inverse(&D, TAIL_LE, (1 - p) / 2, &x)
           || !continuous_inverse(&D, TAIL_GE, (1 - p) / 2, &x2))
            return domain();
        dist_vars[DV_X2INVN] = x2;
    }
    else if(!continuous_inverse(&D, tail < 0 ? TAIL_LE : TAIL_GE, p, &x)) return domain();
    return store(DV_X1INVN, x);
}

static bool whole(double v) { return v == floor(v); }

static value_t run(int id, value_t const *a, int n)
{
    cmd_t const *c = &cmds[id];
    double v[8] = { 0 };
    for(int i = 0; i < n; i++) {
        if(a[i].kind) return ev_fail(EV_MATH, "Lists are not supported here yet");
        if(a[i].im) return ev_fail(EV_NONREAL, NULL);
        v[i] = a[i].d;
    }

    if(c->dist == D_NORMAL && c->kind == C_INV) {
        if(n < 4) return inv_normal(-1, v, n);
        if(v[0] != -1 && v[0] != 0 && v[0] != 1) return domain();
        return inv_normal((int)v[0], v + 1, 3);
    }

    bool disc = dm_discrete(c->dist);
    /* the values before the parameters: x, or [Lower,] Upper, or p */
    int want = c->kind == C_CD ? 2 : 1;
    int lead = c->dist == D_NORMAL ? want : n - c->np;
    bool list = c->dist == D_BINOMIAL && c->kind != C_INV && lead == 0;
    bool omitted = c->kind == C_CD && disc && lead == 1;
    if(lead != want && !omitted && !list) return count_error();
    int np = n - lead;

    dist_t D = { c->dist, 0, 1, 0 };
    if(np > 0) D.a = v[lead];
    if(np > 1) D.b = v[lead + 1];
    if(np > 2) D.c = v[lead + 2];
    double lower = 0, x = list ? 0 : v[lead - 1];
    if(lead == 2) lower = v[0];

    /* x, the bounds and the counts n, M, N must be whole numbers */
    if(disc) {
        if(c->kind != C_INV && !(whole(x) && whole(lower))) return ev_fail(EV_MATH, why_integer);
        if((D.d == D_BINOMIAL || D.d == D_HYPER) && !whole(D.a)) return ev_fail(EV_MATH, why_integer);
        if(D.d == D_HYPER && !(whole(D.b) && whole(D.c))) return ev_fail(EV_MATH, why_integer);
    }
    if(D.d == D_HYPER && D.a >= 0 && D.b >= 0 && D.c >= 1 && (D.a > D.c || D.b > D.c))
        return ev_fail(EV_MATH, why_relation);
    /* GeoPD(1,0) is 0 on the OS */
    bool never = D.d == D_GEOMETRIC && D.a == 0 && c->kind != C_INV;
    if(!never && !dm_valid(&D)) return domain();
    if(c->kind == C_CD && lead == 2 && lower > x) return ev_fail(EV_MATH, why_relation);
    if(list) {              /* LST1: BinomialPD(n,p), BinomialCD(n,p): every x from 0 to n, as a list */
        value_t out = lst_new((int)(D.a < 999 ? D.a + 1 : 1000));
        if(!out.kind) return out;
        for(int k = 0; k <= (int)D.a; k++)
            mat_of(out)->v[k] = ev_real(c->kind == C_PD ? dm_pdf(&D, k) : dm_prob(&D, TAIL_RANGE, 0, k));
        return out;
    }

    if(c->kind == C_PD)
        return store(DV_P, never ? 0 : dm_pdf(&D, x));
    if(c->kind == C_CD) {
        double r = never || (disc && x < lower) ? 0 : dm_prob(&D, TAIL_RANGE, lower, x);
        if(D.d == D_NORMAL) {
            dist_vars[DV_ZLOW] = (lower - D.a) / D.b;
            dist_vars[DV_ZUP] = (x - D.a) / D.b;
        }
        if(D.d == D_STUDENT) dist_vars[DV_TLOW] = lower, dist_vars[DV_TUP] = x;
        return store(DV_P, r);
    }

    /* inverses: a continuous one answers with the Lower end of the upper
       tail (InvTCD(0.25,1) = 1), a discrete one with the smallest x */
    double r;
    if(!(x >= 0 && x <= 1)) return domain();
    if(!disc) {
        if(!continuous_inverse(&D, TAIL_GE, x, &r)) return domain();
        return store(DV_XINV, r);
    }
    if(!discrete_inverse(&D, x, &r)) return domain();
    dist_vars[DV_XINV] = r;
    discrete_inverse_check(&D, x, r);
    return r < OS_INF ? ev_frac((long long)r, 1) : ev_real(r);
}

/* The extension API passes no id: one small entry per command */
#define E(i) static value_t cmd##i(value_t const *a, int n) { return run(i, a, n); }
E(0) E(1) E(2) E(3) E(4) E(5) E(6) E(7) E(8) E(9) E(10) E(11)
E(12) E(13) E(14) E(15) E(16) E(17) E(18) E(19) E(20) E(21) E(22) E(23)
static ev_fn_t const entry[] = {
    cmd0, cmd1, cmd2, cmd3, cmd4, cmd5, cmd6, cmd7, cmd8, cmd9, cmd10, cmd11,
    cmd12, cmd13, cmd14, cmd15, cmd16, cmd17, cmd18, cmd19, cmd20, cmd21, cmd22, cmd23,
};
_Static_assert(sizeof entry / sizeof *entry == NCMD, "one entry per command");

/* InvNormCD("L",p[,mu,sigma]): the evaluator has no strings, so each letter
   is part of a registered name */
static value_t inv_tail(int tail, value_t const *a, int n)
{
    double v[3] = { 0 };
    for(int i = 0; i < n; i++) v[i] = a[i].d;
    return inv_normal(tail, v, n);
}
static value_t inv_left(value_t const *a, int n)   { return inv_tail(-1, a, n); }
static value_t inv_centre(value_t const *a, int n) { return inv_tail(0, a, n); }
static value_t inv_right(value_t const *a, int n)  { return inv_tail(1, a, n); }

/* Standard normal: P(t) below t, Q(t) between 0 and t, R(t) above t */
static value_t std_normal(int which, double t)
{
    double lo, hi;
    dm_norm_pq(t, &lo, &hi);
    if(which == 1) {
        double p, q;
        dm_gamma_pq(0.5, t * t / 2, &p, &q);
        return answer(p / 2);
    }
    return answer(which ? hi : lo);
}
static value_t std_p(value_t const *a, int n) { (void)n; return std_normal(0, a[0].d); }
static value_t std_q(value_t const *a, int n) { (void)n; return std_normal(1, a[0].d); }
static value_t std_r(value_t const *a, int n) { (void)n; return std_normal(2, a[0].d); }

static value_t std_t(value_t const *a, int n)
{
    (void)n;
    if(!one_done) return ev_fail(EV_MATH, why_nodata);
    if(!(one_sd > 0)) return ev_fail(EV_MATH, NULL);
    return answer((a[0].d - one_mean) / one_sd);
}

static value_t var_value(int i) { return ev_real(dist_vars[i]); }
#define V(i) static value_t var##i(value_t const *a, int n) { (void)a; (void)n; return var_value(i); }
V(0) V(1) V(2) V(3) V(4) V(5) V(6) V(7) V(8)
#define VAR(name, i) { "@" name "(", "(@" name "())", var##i }
static struct { char name[10]; char call[13]; ev_fn_t fn; } const vars[] = {
    VAR("p", 0), VAR("xInv", 1), VAR("x1InvN", 2), VAR("x2InvN", 3),
    VAR("zLow", 4), VAR("zUp", 5), VAR("tLow", 6), VAR("tUp", 7),
    VAR("*xInv", 8),
};

void evx_dist(void)
{
    for(int i = 0; i < NCMD; i++) ev_register(cmds[i].name, cmds[i].min, cmds[i].max, entry[i]);
    ev_register("InvNormCD(\"L\",", 1, 3, inv_left);
    ev_register("InvNormCD(\"C\",", 1, 3, inv_centre);
    ev_register("InvNormCD(\"R\",", 1, 3, inv_right);
    ev_register("stdP(", 1, 1, std_p);
    ev_register("stdQ(", 1, 1, std_q);
    ev_register("stdR(", 1, 1, std_r);
    ev_register("t(", 1, 1, std_t);
    for(unsigned i = 0; i < sizeof vars / sizeof *vars; i++) ev_register(vars[i].name, 0, 0, vars[i].fn);
}

/* The Catalog's P( Q( R( and result variable names -> the evaluator's ASCII,
   else NULL */
char const *dist_token_ascii(char const *casio)
{
    if(casio[0] && casio[1] == '(' && !casio[2]) {
        if(casio[0] == 'P') return "stdP(";
        if(casio[0] == 'Q') return "stdQ(";
        if(casio[0] == 'R') return "stdR(";
    }
    /* vars[] but *xInv, which the Catalog does not hold */
    for(unsigned i = 0; i + 1 < sizeof vars / sizeof *vars; i++) {
        char const *name = vars[i].name + 1;
        size_t n = strlen(name) - 1;           /* without the "(" */
        if(strlen(casio) == n && !strncmp(casio, name, n)) return vars[i].call;
    }
    return NULL;
}

//--- The warning -------------------------------------------------------------

/* A number as the warning writes it (Norm1): under 0.01 and from 10^10 with
   the OS's small x10 and exponent */
static void warn_number(double v, char *out, int size)
{
    if(v == 0 || (v >= 0.01 && v < 1e10)) {
        ev_num_text(v, 10, '-', out, size);
        return;
    }
    int e = (int)floor(log10(v));
    double m = v / pow(10, e);
    if(m >= 9.9999999995) m /= 10, e++;
    if(m < 1) m *= 10, e--;
    char t[24], ex[8];
    ev_num_text(m, 10, '-', t, sizeof t);
    int n = snprintf(out, size, "%s\xE6\xFC\xE6%c", t, e < 0 ? 0xFE : 0xFD);
    snprintf(ex, sizeof ex, "%d", e < 0 ? -e : e);
    for(char const *s = ex; *s && n + 3 <= size; s++) {
        out[n++] = (char)0xE5;
        out[n++] = (char)(0xC0 + *s - '0');
        out[n] = 0;
    }
}

/* The (!) sign, 19 rows: the half-widths of the black disc, of the yellow in
   it and of the black "!" (-1: none) */
static int8_t const sign[19][3] = {
    {3,-1,-1}, {5,2,-1}, {7,4,-1}, {7,6,-1}, {8,6,0}, {8,7,1}, {9,7,1}, {9,8,1}, {9,8,1}, {9,8,1},
    {9,8,0}, {9,8,-1}, {9,7,0}, {8,7,1}, {8,6,0}, {7,6,-1}, {7,4,-1}, {5,2,-1}, {3,-1,-1},
};

/* The OS's dialog after a discrete inverse (measured: Calculate, OS 02.20).
   OK, EXE, 1 or BACK close it, and AC (not measured) */
void dist_warning_show(void (*behind)(void))
{
    static char const *const labels[4] = { "Area: ", "xInv: ", "Area-", "*xInv: " };
    double const value[4] = { dist_warn.area, dist_warn.x, dist_warn.unit, dist_warn.x2 };
    dist_warn.pending = false;
    key_wait_release();
    behind();
    popup_dim();
    popup_frame(35, 156);
    for(int r = 0; r < 19; r++)
        for(int k = -9; k <= 9; k++) {
            int d = k < 0 ? -k : k;
            if(d > sign[r][0]) continue;
            gint_vram[DWIDTH * (OS_Y + 43 + r) + OS_X + 141 + k] =
                d > sign[r][1] || d <= sign[r][2] ? OS_BLACK : 0xffe0;
        }
    os_text(OS_X + 157, OS_Y + 45, OSF_MENU, OS_BLACK, "Warning");
    for(int x = 32; x <= 344; x += 2) gint_vram[DWIDTH * (OS_Y + 71) + OS_X + x] = OS_BLACK;
    if(dist_warn.text) os_text(OS_X + 43, OS_Y + 76, OSF_MENU, OS_BLACK, dist_warn.text);      /* LST1 */
    for(int i = 0; i < 4 && !dist_warn.text; i++) {
        char t[48];
        int n = snprintf(t, sizeof t, "%s", labels[i]);
        warn_number(value[i], t + n, sizeof t - n);
        os_text(OS_X + 43, OS_Y + 76 + 18 * i, OSF_MENU, OS_BLACK, t);
    }
    popup_row(160, true, false, false);
    popup_badge(40, 158, 0, true);
    os_text(OS_X + 67, OS_Y + 160, OSF_MENU, OS_WHITE, "OK");
    dupdate();
    int k;
    do k = key_wait();
    while(k != K_OK && k != K_EXE && k != K_1 && k != K_BACK && k != K_AC);
    dist_warn.text = NULL;
    key_wait_release();
}
