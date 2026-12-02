/* CG100+: Catalog > Probability: nPr and nCr (priority level 9) and the
   random numbers. Input ranges: the manual's "Function Calculation Input
   Ranges". The random functions that return a list give its first value
   until there are lists; the seeded sequences (Ran# 1..9) repeat, but their
   numbers are not Casio's. */
#include "fn_prep.h"
#include "fn_list.h"
#include "cg.h"
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

char const fn_why_integer[]  = "This value must be a whole number";
char const fn_why_relation[] = "r must not be bigger than n (and neither negative)";
char const fn_why_range[]    = "A value is outside the range this function takes";
static char const why_type[] = "Ran#'s sequence number must be a whole number";
char const fn_why_solve[]    = "No solution found from this start value";
char const fn_why_none[]     = "The equation has no solution here";
char const fn_why_list[]     = "Lists are not supported here yet";

char const *fn_error_name(char const *reason)
{
    if(reason == fn_why_integer) return "Input value must be integer";
    if(reason == fn_why_range) return "Out of Domain";
    if(reason == why_type) return "Invalid Type";
    if(reason == fn_why_relation) return "Wrong argument size\nrelationship.";
    if(reason == fn_why_solve) return "Can't Solve!\nAdjust initial value or bounds.\nThen try again.";
    if(reason == fn_why_none) return "No Solution";
    return NULL;
}

bool fn_real(value_t v)
{
    if(v.kind) { ev_fail(EV_MATH, fn_why_list); return false; }
    if(v.im) { ev_fail(EV_MATH, "This needs real numbers"); return false; }
    return true;
}

bool fn_int(value_t v, int64_t *n)
{
    *n = 0;
    if(!fn_real(v)) return false;
    if(!(fabs(v.d) < 1e10)) { ev_fail(EV_MATH, fn_why_range); return false; }
    if(v.d != floor(v.d)) { ev_fail(EV_MATH, fn_why_integer); return false; }
    *n = (int64_t)v.d;
    return true;
}

//--- nPr, nCr ----------------------------------------------------------------

/* n!/(n-r)!, divided by r! for nCr; exact below 10^15 */
static value_t choose(value_t a, value_t b, bool comb)
{
    int64_t n, r;
    if(!fn_int(a, &n) || !fn_int(b, &r)) return ev_real(0);
    if(n < 0 || r < 0) return ev_fail(EV_MATH, fn_why_range);
    if(r > n) return ev_fail(EV_MATH, fn_why_relation);
    if(comb && r > n - r) r = n - r;
    /* the evaluator's own x and ÷: exact until the numbers grow too long.
       (10^100 is passed long before i is large: nCr's i-th value is at least
       2^i, nPr's at least i!) */
    value_t v = ev_frac(1, 1);
    for(int64_t i = 1; i <= r; i++) {
        v = ev_mul(v, ev_frac(comb ? n - r + i : n - i + 1, 1));
        if(comb) v = ev_div(v, ev_frac(i, 1));
        if(!(v.d < 1e100)) return ev_fail(EV_MATH, "The answer is 10^100 or more");
    }
    return v;
}
static value_t op_npr(value_t a, value_t b) { return choose(a, b, false); }
static value_t op_ncr(value_t a, value_t b) { return choose(a, b, true); }

//--- Random numbers ----------------------------------------------------------

static uint64_t rnd_state;                 /* the true random numbers */
static uint64_t seq_state;                 /* the seeded sequence in use */
static int seq_no;                         /* which one, 0: none */

static uint64_t next(uint64_t *s)          /* splitmix64 */
{
    uint64_t z = (*s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* A new 10-digit random number in [0, 1); a: sequence 1..9, 0: a true one */
static double uniform(int a)
{
    uint64_t *s = &rnd_state;
    if(a) {
        if(a != seq_no) { seq_no = a; seq_state = (uint64_t)a * 0x2545F4914F6CDD1DULL; }
        s = &seq_state;
    }
    else {
        seq_no = 0;                        /* a true one restarts the sequences */
        rnd_state ^= (uint64_t)cg_ms() << 20;      /* when the key was pressed */
    }
    return (double)(int64_t)(next(s) % 10000000000ULL) / 1e10;
}

/* Optional count (1..999) or sequence (1..9) in a[i] */
static bool optional(value_t const *a, int n, int i, int hi, int64_t *out)
{
    *out = 0;
    if(i >= n) return true;
    if(!fn_int(a[i], out)) return false;
    if(*out < 1 || *out > hi) { ev_fail(EV_MATH, fn_why_range); return false; }
    return true;
}

static value_t ran(value_t const *a, int n)
{
    int64_t s = 0;
    if(n) {
        if(fn_real(a[0]) && a[0].d != floor(a[0].d)) return ev_fail(EV_MATH, why_type);
        if(!fn_int(a[0], &s)) return ev_real(0);
        if(s < 0 || s > 9) return ev_fail(EV_MATH, fn_why_range);
        if(s == 0) { seq_no = 0; return ev_frac(0, 1); }   /* Ran# 0: start again */
    }
    return ev_real(uniform((int)s));
}

double fn_uniform(void) { return uniform(0); }      /* LST1: for RanSamp# (fn_list.c) */

/* LST1: the random functions with a count answer a list of that many */
static value_t ran_list(value_t const *a, int n)
{
    int64_t count, s;
    if(!optional(a, n, 0, 999, &count) || !optional(a, n, 1, 9, &s)) return ev_real(0);
    value_t out = lst_new((int)count);
    if(out.kind) for(int i = 0; i < count; i++) mat_of(out)->v[i] = ev_real(uniform((int)s));
    return out;
}
static value_t counted(ev_fn_t one, value_t const *a, int64_t count)
{
    value_t out = lst_new((int)count);
    if(out.kind) for(int i = 0; i < count; i++) mat_of(out)->v[i] = one(a, 2);
    return out;
}

static value_t ran_int(value_t const *a, int n)
{
    int64_t lo, hi, count;
    if(!fn_int(a[0], &lo) || !fn_int(a[1], &hi) || !optional(a, n, 2, 999, &count)) return ev_real(0);
    if(lo >= hi) return ev_fail(EV_MATH, fn_why_relation);
    if(hi - lo >= 10000000000LL) return ev_fail(EV_MATH, fn_why_range);
    if(n > 2) return counted(ran_int, a, count);
    uniform(0);
    return ev_frac(lo + (int64_t)(next(&rnd_state) % (uint64_t)(hi - lo + 1)), 1);
}

/* RanNorm#(sd, mean[, n]): Box-Muller */
static value_t ran_norm(value_t const *a, int n)
{
    int64_t count;
    if(!fn_real(a[0]) || !fn_real(a[1]) || !optional(a, n, 2, 999, &count)) return ev_real(0);
    if(!(a[0].d > 0)) return ev_fail(EV_MATH, fn_why_range);
    if(n > 2) return counted(ran_norm, a, count);
    double u = uniform(0), v = uniform(0);
    return ev_real(a[1].d + a[0].d * sqrt(-2 * log(1 - u)) * cos(2 * M_PI * v));
}

static value_t ran_bin(value_t const *a, int n)
{
    int64_t trials, count, hits = 0;
    if(!fn_int(a[0], &trials) || !fn_real(a[1]) || !optional(a, n, 2, 999, &count)) return ev_real(0);
    if(trials < 1 || trials > 100000 || !(a[1].d >= 0 && a[1].d <= 1)) return ev_fail(EV_MATH, fn_why_range);
    if(n > 2) return counted(ran_bin, a, count);
    uniform(0);
    int64_t cut = (int64_t)(a[1].d * 4294967296.0);
    for(int i = 0; i < (int)trials; i++) hits += (int64_t)(next(&rnd_state) >> 32) < cut;
    return ev_frac(hits, 1);
}

static value_t ran_samp(value_t const *a, int n)
{
    (void)a; (void)n;
    return ev_fail(EV_MATH, fn_why_list);
}

void evx_prob(void)
{
    ev_register_infix("`P", 9, op_npr);
    ev_register_infix("`C", 9, op_ncr);
    ev_register("`ran(", 0, 1, ran);
    ev_register("RanInt#(", 2, 3, ran_int);
    ev_register("RanNorm#(", 2, 3, ran_norm);
    ev_register("RanBin#(", 2, 3, ran_bin);
    ev_register("RanList#(", 1, 2, ran_list);
    ev_register("RanSamp#(", 2, 3, ran_samp);
}
