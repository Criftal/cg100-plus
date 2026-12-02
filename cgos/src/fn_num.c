/* CG100+: Catalog > Numeric Calc and its neighbours: MOD, MOD_Exp, Rmdr
   and Int÷ (priority level 11), Rnd, RndFix with one value, ▸Simp and the
   engineering symbols. (Abs, GCD, LCM, Int, Frac, Intg and RndFix(n,m) are
   eval.c's own.) */
#include "fn_prep.h"
#include "numfmt.h"
#include "settings.h"
#include <math.h>

//--- Whole-number division -----------------------------------------------------

/* As the OS (measured): Int÷ cuts the quotient towards zero, while Rmdr and
   MOD are never negative (-17 Int÷ 3 = -5, -17 Rmdr 3 = 1) */
static bool divide(value_t a, value_t m, int64_t *q, int64_t *r)
{
    int64_t x, y;
    if(!fn_int(a, &x) || !fn_int(m, &y)) return false;
    if(y == 0) { ev_fail(EV_MATH, "You divided by zero"); return false; }
    *q = x / y;
    *r = x % y;
    if(*r < 0) *r += y < 0 ? -y : y;
    return true;
}

static value_t op_rmdr(value_t a, value_t b)
{
    int64_t q, r;
    return divide(a, b, &q, &r) ? ev_frac(r, 1) : ev_real(0);
}
static value_t mod(value_t const *a, int n) { (void)n; return op_rmdr(a[0], a[1]); }
static value_t op_intdiv(value_t a, value_t b)
{
    int64_t q, r;
    return divide(a, b, &q, &r) ? ev_frac(q, 1) : ev_real(0);
}

/* a*b mod m for a, b < m < 10^10: the product needs more than 64 bits */
static uint64_t mulmod(uint64_t a, uint64_t b, uint64_t m)
{
    uint64_t r = 0;
    for(; b; b >>= 1, a = a * 2 % m)
        if(b & 1) r = (r + a) % m;
    return r;
}

/* MOD_Exp(n, p, m): n^p mod m */
static value_t mod_exp(value_t const *a, int n)
{
    (void)n;
    int64_t base, p, m, q, r;
    if(!divide(a[0], a[2], &q, &base) || !fn_int(a[1], &p) || !fn_int(a[2], &m)) return ev_real(0);
    if(p < 0) return ev_fail(EV_MATH, fn_why_range);
    uint64_t um = (uint64_t)(m < 0 ? -m : m), x = 1 % um, b = (uint64_t)base;
    for(; p; p >>= 1, b = mulmod(b, b, um))
        if(p & 1) x = mulmod(x, b, um);
    r = (int64_t)x;
    return ev_frac(r, 1);
}

//--- Rounding ------------------------------------------------------------------

/* v as the Display setting shows it, kept as a value: Fix n decimals, Sci n
   significant digits, Norm 10 */
static value_t round_shown(value_t v)
{
    if(!fn_real(v)) return v;
    double x = nf_round15(v.d);
    if(x == 0 || !isfinite(x)) return v;
    int d = set_v[SI_DISPLAY];
    int places;                                /* decimals kept */
    if(d < SD_SCI) places = d - SD_FIX;
    else places = (d < SD_NORM1 ? d - SD_SCI + 1 : 10) - 1 - (int)floor(log10(fabs(x)));
    if(places > 110) return v;
    double s = pow(10, places < 0 ? -places : places);
    double y = places < 0 ? fabs(x) / s : fabs(x) * s;
    if(y >= 1e15) return v;                    /* no digits that far down */
    y = floor(nf_round15(y) + 0.5);
    y = places < 0 ? y * s : y / s;
    int64_t whole;
    if(ev_whole(v, &whole) && y == fabs(v.d)) return v;
    return ev_real(x < 0 ? -y : y);
}

/* Rnd: the last answer, rounded */
static value_t rnd_ans(value_t const *a, int n) { (void)a; (void)n; return round_shown(ev_ans); }
/* RndFix(n) with no number of places */
static value_t rnd_display(value_t const *a, int n) { (void)n; return round_shown(a[0]); }

//--- ▸Simp ---------------------------------------------------------------------

/* With Settings > Simplify > Auto (all this evaluator does) the OS reduces
   the fraction whatever divisor follows: 4/8▸Simp 3 = 1/2 */
static value_t simp(value_t const *a, int n)
{
    (void)n;
    ev_want_exact();
    return a[0];
}

//--- Engineering symbols (priority level 3) -------------------------------------

static value_t times_ten(value_t v, int e)
{
    int64_t p = 1;
    for(int i = 0; i < (e < 0 ? -e : e) && i < 15; i++) p *= 10;
    if(e > 15 || e <= -15) return ev_mul(v, ev_real(pow(10, e)));
    return ev_mul(v, e < 0 ? ev_frac(1, p) : ev_frac(p, 1));
}

/* Casio's characters 01..0B: f p n μ m k M G T P E */
#define ENG(name, e) static value_t name(value_t v) { return times_ten(v, e); }
ENG(femto, -15) ENG(pico, -12) ENG(nano, -9) ENG(micro, -6) ENG(milli, -3)
ENG(kilo, 3) ENG(mega, 6) ENG(giga, 9) ENG(tera, 12) ENG(peta, 15) ENG(exa, 18)

void evx_numeric(void)
{
    ev_register("MOD(", 2, 2, mod);
    ev_register("MOD_Exp(", 3, 3, mod_exp);
    ev_register_infix("`R", 11, op_rmdr);
    ev_register_infix("`Q", 11, op_intdiv);
    ev_register("`rnd(", 0, 0, rnd_ans);
    ev_register("`rndd(", 1, 1, rnd_display);
    ev_register("`simp(", 1, 1, simp);
    static char const code[11][2] = { "\x01", "\x02", "\x03", "\x04", "\x05", "\x06",
        "\x07", "\x08", "\x09", "\x0a", "\x0b" };
    static value_t (*const fn[11])(value_t) = { femto, pico, nano, micro, milli, kilo,
        mega, giga, tera, peta, exa };
    for(int i = 0; i < 11; i++) ev_register_postfix(code[i], fn[i]);
}
