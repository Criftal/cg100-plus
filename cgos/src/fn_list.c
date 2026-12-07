/* CG100+: lists in Calculate (fn_list.h). Rules from the manual's "List
   Calculations" and its Catalog section Statistics, and from the real OS:
   - {1,2,3}, List 1-26, List Ans, List "SUB"; List 1[2]; storing to any of them;
     a -> Dim(List 1) makes a list of zeros;
   - + - x / ^ and every scalar function work element by element, list with
     list (the same length, else Dimension ERROR) or list with number;
   - a list answer goes to List Ans; an empty list variable is "No Data". */
#include "fn_list.h"
#include "theme.h"
#include "vars.h"
#include "matrix_ui.h"
#include "os.h"
#include "osfont.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define NLIST 27                            /* List 1-26 and List Ans */

int ev_error(void);                         /* eval.c: the line's error so far */

static value_t *shadow[NLIST];              /* exact elements of the stored doubles (until power off) */
static int shadow_n[NLIST];

static value_t nothing(void) { return ev_real(0); }
static bool is_list(value_t v) { return v.kind == EVK_LIST; }
static int len_of(value_t v) { return mat_of(v)->rows * mat_of(v)->cols; }
static value_t need_list(void) { ev_fail(EV_NEEDLIST, "This function works on a list"); return nothing(); }
static value_t dim_error(void) { ev_fail(EV_DIM, "The lists must have the same number of elements"); return nothing(); }
static value_t syntax(char const *why) { ev_fail(EV_SYNTAX, why); return nothing(); }

value_t lst_new(int n)
{
    if(n < 1 || n > VARS_LIST_MAX) { ev_fail(EV_MEMORY, "A list has 1 to 999 elements"); return nothing(); }
    ev_mat_t *m = mat_new(1, n);
    return m ? mat_value(m, EVK_LIST) : nothing();
}

value_t lst_from(double const *d, int n)
{
    value_t v = lst_new(n);
    if(v.kind) for(int i = 0; i < n; i++) {
        double x = d[i];
        mat_of(v)->v[i] = (x == floor(x) && fabs(x) < 1e15) ? ev_frac((int64_t)x, 1) : ev_real(x);
    }
    return v;
}

bool lst_any(value_t const *a, int n)
{
    for(int i = 0; i < n; i++) if(is_list(a[i])) return true;
    return false;
}

bool lst_big(value_t const *v) { return is_list(*v) && v->obj && !v->n && len_of(*v) > LST_INLINE; }

/* SolveN's answer when there is none: drawn as the words (the OS), and List Ans keeps what it had */
value_t lst_none(void)
{
    value_t v = lst_new(1);
    if(v.kind) v.n = 1;
    return v;
}

//--- The variables -----------------------------------------------------------------

/* SAVE1: the exact copy kept in the store (and its file), after a restart */
static void adopt(int slot)
{
    int n;
    value_t const *x = vars_exact(VX_LIST, slot, &n);
    if(x && (shadow[slot] = malloc(n * sizeof *x))) { memcpy(shadow[slot], x, n * sizeof *x); shadow_n[slot] = n; }
}

static value_t var_get(int slot, int i)
{
    if(!shadow[slot]) adopt(slot);      /* SAVE1 */
    double d = vars_list_get(slot, i);
    if(shadow[slot] && shadow_n[slot] == vars_list_len(slot) && i < shadow_n[slot] && shadow[slot][i].d == d)
        return shadow[slot][i];
    if(d == floor(d) && fabs(d) < 1e15) return ev_frac((int64_t)d, 1);
    return ev_real(d);
}

static bool needs_shadow(value_t v)
{
    int64_t k;
    return v.exact && !ev_whole(v, &k);
}

static bool var_store(int slot, ev_mat_t const *m)
{
    int n = m->rows * m->cols;
    double *d = malloc(n * sizeof *d);
    if(!d) return false;
    bool exact = false;
    for(int i = 0; i < n; i++) { d[i] = m->v[i].d; exact |= needs_shadow(m->v[i]); }
    bool ok = vars_list_store(slot, d, n);
    free(d);
    if(!ok) return false;
    free(shadow[slot]);
    shadow[slot] = NULL;
    if(exact && (shadow[slot] = malloc(n * sizeof(value_t)))) {
        memcpy(shadow[slot], m->v, n * sizeof(value_t));
        shadow_n[slot] = n;
    }
    vars_set_exact(VX_LIST, slot, shadow[slot], shadow[slot] ? shadow_n[slot] : 0);     /* SAVE1 */
    return true;
}

static bool var_put(int slot, int i, value_t v)
{
    int n = vars_list_len(slot);
    if(needs_shadow(v) && !(shadow[slot] && shadow_n[slot] == n)) {
        value_t *x = malloc(n * sizeof *x);
        if(x) {
            for(int k = 0; k < n; k++) x[k] = var_get(slot, k);
            free(shadow[slot]);
            shadow[slot] = x;
            shadow_n[slot] = n;
        }
    }
    if(shadow[slot] && shadow_n[slot] == n) { shadow[slot][i] = v; vars_put_exact(VX_LIST, slot, i, &v, n); }  /* SAVE1 */
    return vars_list_set(slot, i, v.d);
}

static value_t load(int slot)
{
    int n = vars_list_len(slot);
    if(n < 1) { ev_fail(EV_NODATA, "This list is empty"); return nothing(); }
    value_t v = lst_new(n);
    if(!v.kind) return v;
    for(int i = 0; i < n; i++) mat_of(v)->v[i] = var_get(slot, i);
    mat_of(v)->src = (int8_t)slot;
    return v;
}

void lst_ans(ev_mat_t const *m)
{
    for(int i = 0; i < m->rows * m->cols; i++) if(m->v[i].im) return;
    var_store(VARS_ANS, m);
}

/* What follows "List": 1-26, Ans or "SUB". The slot, or -1 */
static int list_name(char const **pp)
{
    char const *s = *pp;
    while(*s == ' ') s++;
    int slot = -1;
    if(!strncmp(s, "Ans", 3)) slot = VARS_ANS, s += 3;
    else if(*s >= '0' && *s <= '9') {
        int k = 0;
        while(*s >= '0' && *s <= '9' && k < 100) k = k * 10 + (*s++ - '0');
        if(k >= 1 && k <= VARS_LISTS) slot = k - 1;
    }
    else if(*s == '"') {
        char const *e = strchr(s + 1, '"');
        int n = e ? (int)(e - s - 1) : (int)strlen(s + 1);
        for(int i = 0; i < VARS_LISTS && slot < 0 && n > 0; i++) {
            char const *sub = vars_list_sub(i);
            if((int)strlen(sub) == n && !strncmp(sub, s + 1, n)) slot = i;
        }
        s = e ? e + 1 : s + 1 + n;
    }
    *pp = s;
    return slot;
}

static int named(char const **pp)
{
    int slot = list_name(pp);
    if(slot < 0) ev_fail(EV_SYNTAX, "List needs a number from 1 to 26, Ans or a sub-name");
    return slot;
}

/* "[k]" after a list's name: k - 1 */
static bool index_of(char const **pp, mat_sub_t sub, int len, int *i)
{
    ++*pp;
    value_t v = sub();
    if(**pp == ']') ++*pp;
    int64_t k;
    if(ev_error()) return false;
    if(v.kind || !ev_whole(v, &k)) { ev_fail(EV_ARG, "An element number is a whole number"); return false; }
    if(k < 1 || k > len) { ev_fail(EV_DIM, "The list has no element with that number"); return false; }
    *i = (int)k - 1;
    return true;
}

//--- Element by element ------------------------------------------------------------

/* The common length of the lists among a[0..n-1] (0: they differ) */
static int common(value_t const *a, int n)
{
    int len = -1;
    for(int i = 0; i < n; i++) {
        if(!is_list(a[i])) continue;
        if(len >= 0 && len_of(a[i]) != len) return 0;
        len = len_of(a[i]);
    }
    return len;
}

static bool scalars(value_t const *a, int n)
{
    for(int i = 0; i < n; i++)
        if(a[i].kind && !is_list(a[i])) { ev_fail(EV_TYPE, "A list and a matrix or vector cannot be mixed"); return false; }
    return true;
}

value_t lst_op(int op, value_t a, value_t b)
{
    value_t v[2] = { a, b };
    if(!scalars(v, 2)) return nothing();
    int len = common(v, 2);
    if(!len) return dim_error();
    value_t r = lst_new(len);
    if(!r.kind) return r;
    for(int i = 0; i < len && !ev_error(); i++) {
        value_t x = is_list(a) ? mat_of(a)->v[i] : a, y = is_list(b) ? mat_of(b)->v[i] : b;
        mat_of(r)->v[i] = op == '+' ? ev_add(x, y) : op == '*' ? ev_mul(x, y) : op == '/' ? ev_div(x, y) : ev_pow(x, y);
    }
    return r;
}

value_t lst_each(char const *at, value_t const *a, int n, lst_again_t again)
{
    if(!scalars(a, n)) return nothing();
    int len = common(a, n);
    if(!len) return dim_error();
    value_t r = lst_new(len);
    if(!r.kind) return r;
    value_t e[8];
    for(int i = 0; i < len && !ev_error(); i++) {
        for(int k = 0; k < n && k < 8; k++) e[k] = is_list(a[k]) ? mat_of(a[k])->v[i] : a[k];
        mat_of(r)->v[i] = again(at, e, n);
    }
    return r;
}

value_t lst_infix(value_t (*fn)(value_t, value_t), value_t a, value_t b)
{
    value_t v[2] = { a, b };
    if(!scalars(v, 2)) return nothing();
    int len = common(v, 2);
    if(!len) return dim_error();
    value_t r = lst_new(len);
    if(!r.kind) return r;
    for(int i = 0; i < len && !ev_error(); i++)
        mat_of(r)->v[i] = fn(is_list(a) ? mat_of(a)->v[i] : a, is_list(b) ? mat_of(b)->v[i] : b);
    return r;
}

value_t lst_postfix(value_t (*fn)(value_t), value_t a)
{
    value_t r = lst_new(len_of(a));
    if(!r.kind) return r;
    for(int i = 0; i < len_of(a) && !ev_error(); i++) mat_of(r)->v[i] = fn(mat_of(a)->v[i]);
    return r;
}

//--- The Catalog's functions -------------------------------------------------------

#define NEED(i) if(!is_list(a[i])) return need_list()

static value_t f_dim(value_t const *a, int n) { (void)n; NEED(0); return ev_frac(len_of(a[0]), 1); }

static value_t f_fill(value_t const *a, int n)
{
    (void)n;
    if(a[0].kind) { ev_fail(EV_TYPE, "Fill's value is a number"); return nothing(); }
    NEED(1);
    int slot = mat_of(a[1])->src;
    if(slot < 0) { ev_fail(EV_ARG, "Fill needs a list variable"); return nothing(); }
    if(a[0].im) { ev_fail(EV_NONREAL, "A stored element must be real"); return nothing(); }
    value_t r = lst_new(len_of(a[1]));
    if(!r.kind) return r;
    for(int i = 0; i < len_of(r); i++) mat_of(r)->v[i] = a[0];
    if(!var_store(slot, mat_of(r))) ev_fail(EV_MEMORY, "Not enough memory");
    return r;
}

static int cmp_d(void const *x, void const *y)
{
    double a = ((value_t const *)x)->d, b = ((value_t const *)y)->d;
    return a < b ? -1 : a > b;
}

static value_t pick(value_t const *a, int n, int sign)
{
    NEED(0);
    ev_mat_t const *x = mat_of(a[0]);
    int len = len_of(a[0]);
    if(n == 2) {
        NEED(1);
        if(len_of(a[1]) != len) return dim_error();
        value_t r = lst_new(len);
        if(!r.kind) return r;
        for(int i = 0; i < len; i++) {
            value_t y = mat_of(a[1])->v[i];
            mat_of(r)->v[i] = sign * (y.d - x->v[i].d) > 0 ? y : x->v[i];
        }
        return r;
    }
    value_t best = x->v[0];
    for(int i = 1; i < len; i++) if(sign * (x->v[i].d - best.d) > 0) best = x->v[i];
    return best;
}
static value_t f_min(value_t const *a, int n) { return pick(a, n, -1); }
static value_t f_max(value_t const *a, int n) { return pick(a, n, 1); }

static value_t f_sum(value_t const *a, int n)
{
    (void)n; NEED(0);
    value_t s = ev_frac(0, 1);
    for(int i = 0; i < len_of(a[0]); i++) s = ev_add(s, mat_of(a[0])->v[i]);
    return s;
}

static value_t f_prod(value_t const *a, int n)
{
    (void)n; NEED(0);
    value_t s = ev_frac(1, 1);
    for(int i = 0; i < len_of(a[0]); i++) s = ev_mul(s, mat_of(a[0])->v[i]);
    return s;
}

static value_t f_cuml(value_t const *a, int n)
{
    (void)n; NEED(0);
    value_t r = lst_new(len_of(a[0])), s = ev_frac(0, 1);
    if(!r.kind) return r;
    for(int i = 0; i < len_of(r); i++) mat_of(r)->v[i] = s = ev_add(s, mat_of(a[0])->v[i]);
    return r;
}

static value_t f_percent(value_t const *a, int n)
{
    value_t total = f_sum(a, n);
    if(ev_error()) return nothing();
    if(total.d == 0) { ev_fail(EV_MATH, "The elements add up to 0"); return nothing(); }
    value_t r = lst_new(len_of(a[0]));
    if(!r.kind) return r;
    for(int i = 0; i < len_of(r); i++)
        mat_of(r)->v[i] = ev_div(ev_mul(mat_of(a[0])->v[i], ev_frac(100, 1)), total);
    return r;
}

static value_t f_augment(value_t const *a, int n)
{
    (void)n; NEED(0); NEED(1);
    int la = len_of(a[0]), lb = len_of(a[1]);
    value_t r = lst_new(la + lb);
    if(!r.kind) return r;
    memcpy(mat_of(r)->v, mat_of(a[0])->v, la * sizeof(value_t));
    memcpy(mat_of(r)->v + la, mat_of(a[1])->v, lb * sizeof(value_t));
    return r;
}

/* Data and an optional frequency list (whole or not, none negative, not all 0).
   *w: the frequencies' sum */
static bool freq_ok(value_t const *a, int n, double *w)
{
    if(!is_list(a[0]) || (n > 1 && !is_list(a[1]))) { need_list(); return false; }
    int len = len_of(a[0]);
    if(n > 1 && len_of(a[1]) != len) { dim_error(); return false; }
    *w = 0;
    for(int i = 0; i < len; i++) {
        if(mat_of(a[0])->v[i].im || (n > 1 && mat_of(a[1])->v[i].im)) { ev_fail(EV_NONREAL, "This needs real numbers"); return false; }
        double f = n > 1 ? mat_of(a[1])->v[i].d : 1;
        if(f < 0) { ev_fail(EV_MATH, "A frequency cannot be negative"); return false; }
        *w += f;
    }
    if(*w <= 0) { ev_fail(EV_MATH, "The frequencies add up to 0"); return false; }
    return true;
}
#define FREQ(i) (n > 1 ? mat_of(a[1])->v[i].d : 1)

static value_t f_mean(value_t const *a, int n)
{
    double w, s = 0;
    if(!freq_ok(a, n, &w)) return nothing();
    if(n == 1) return ev_div(f_sum(a, 1), ev_frac(len_of(a[0]), 1));
    for(int i = 0; i < len_of(a[0]); i++) s += mat_of(a[0])->v[i].d * FREQ(i);
    return ev_real(s / w);
}

static value_t f_median(value_t const *a, int n)
{
    double w;
    if(!freq_ok(a, n, &w)) return nothing();
    int len = len_of(a[0]);
    value_t *s = malloc(len * sizeof *s);
    if(!s) { ev_fail(EV_MEMORY, "Not enough memory"); return nothing(); }
    for(int i = 0; i < len; i++) {          /* the frequency rides in im */
        s[i] = mat_of(a[0])->v[i];
        s[i].im = FREQ(i);
    }
    qsort(s, len, sizeof *s, cmp_d);
    value_t out = nothing();
    double c = 0;
    for(int i = 0; i < len; i++) {
        if(s[i].im == 0) continue;
        c += s[i].im;
        if(c < w / 2) continue;
        value_t x = s[i];
        x.im = 0;
        out = x;
        if(c == w / 2) {                    /* exactly half below: the mean of this value and the next */
            int k = i + 1;
            while(k < len && s[k].im == 0) k++;
            if(k < len) { value_t y = s[k]; y.im = 0; out = ev_div(ev_add(x, y), ev_frac(2, 1)); }
        }
        break;
    }
    free(s);
    return out;
}

/* The variance: over the frequencies' sum (pop) or one less */
static value_t spread(value_t const *a, int n, bool pop, bool root)
{
    double w, m = 0, ss = 0;
    if(!freq_ok(a, n, &w)) return nothing();
    int len = len_of(a[0]);
    for(int i = 0; i < len; i++) m += mat_of(a[0])->v[i].d * FREQ(i);
    m /= w;
    for(int i = 0; i < len; i++) { double d = mat_of(a[0])->v[i].d - m; ss += d * d * FREQ(i); }
    if(!pop && w - 1 <= 0) { ev_fail(EV_MATH, "A sample needs more than one value"); return nothing(); }
    double v = ss / (pop ? w : w - 1);
    return ev_real(root ? sqrt(v) : v);
}
static value_t f_sd(value_t const *a, int n)   { return spread(a, n, false, true); }
static value_t f_sdp(value_t const *a, int n)  { return spread(a, n, true, true); }
static value_t f_var(value_t const *a, int n)  { return spread(a, n, false, false); }
static value_t f_varp(value_t const *a, int n) { return spread(a, n, true, false); }

/* RanSamp#(list, n[, 1]): n elements picked at random; each element once at most unless the third value is 1 */
double fn_uniform(void);                    /* fn_prob.c */
static value_t f_ransamp(value_t const *a, int n)
{
    NEED(0);
    int64_t k, rep = 0;
    int len = len_of(a[0]);
    if(a[1].kind || !ev_whole(a[1], &k) || (n > 2 && (a[2].kind || !ev_whole(a[2], &rep)))) { ev_fail(EV_ARG, "RanSamp#(list, how many[, 1 to pick again])"); return nothing(); }
    if(k < 1 || k > VARS_LIST_MAX || (!rep && k > len)) { ev_fail(EV_ARG, "There are not that many elements to pick"); return nothing(); }
    value_t r = lst_new((int)k), pool = lst_new(len);
    if(!r.kind || !pool.kind) return nothing();
    memcpy(mat_of(pool)->v, mat_of(a[0])->v, len * sizeof(value_t));
    for(int i = 0; i < k; i++) {
        int j = (int)(fn_uniform() * len);
        if(j >= len) j = len - 1;
        mat_of(r)->v[i] = mat_of(pool)->v[j];
        if(!rep) mat_of(pool)->v[j] = mat_of(pool)->v[--len];
    }
    return r;
}

/* shared: also a matrix function's name (matrix.c answers unless a value is a list) */
static struct { char const *name; uint8_t min, max, shared; ev_fn_t fn; } const fns[] = {
    { "Dim(", 1, 1, 1, f_dim }, { "Fill(", 2, 2, 1, f_fill }, { "Augment(", 2, 2, 1, f_augment },
    { "Min(", 1, 2, 0, f_min }, { "Max(", 1, 2, 0, f_max }, { "Mean(", 1, 2, 0, f_mean },
    { "Median(", 1, 2, 0, f_median }, { "Sum(", 1, 1, 0, f_sum }, { "Prod(", 1, 1, 0, f_prod },
    { "Cuml(", 1, 1, 0, f_cuml }, { "Percent(", 1, 1, 0, f_percent },
    { "StdDev(", 1, 2, 0, f_sd }, { "StdDev_?(", 1, 2, 0, f_sdp },
    { "Variance(", 1, 2, 0, f_var }, { "Variance_?^2(", 1, 2, 0, f_varp },
    { "RanSamp#(", 2, 3, 2, f_ransamp },        /* (2: registered by fn_prob.c) */
};
#define NFN (sizeof fns / sizeof *fns)

void evx_list(void)
{
    for(unsigned i = 0; i < NFN; i++)
        if(fns[i].shared == 0) ev_register(fns[i].name, fns[i].min, fns[i].max, fns[i].fn);
}

bool lst_call(char const *name, char const *at, value_t const *a, int n, lst_again_t again, value_t *out)
{
    bool any = lst_any(a, n);
    for(unsigned i = 0; i < NFN; i++) {
        if(strcmp(name, fns[i].name) || (fns[i].shared == 1 && !any)) continue;
        *out = fns[i].fn(a, n);
        return true;
    }
    if(!any || mat_function(name)) return false;
    *out = lst_each(at, a, n, again);
    return true;
}

//--- Parsing ----------------------------------------------------------------------

bool lst_starts(char const *s)
{
    if(*s == '{') return !strstr(s, ">Dim(Mat") && !strstr(s, ">Dim(Vct");
    return !strncmp(s, "List", 4) || !strncmp(s, "?List", 5) || !strncmp(s, "Seq(", 4) || !strncmp(s, "Mat>List(", 9);
}

static value_t literal(char const **pp, mat_sub_t sub)
{
    value_t *e = NULL, out = nothing();
    int n = 0, cap = 0;
    ++*pp;
    while(1) {
        value_t v = sub();
        if(ev_error()) goto done;
        if(v.kind) { ev_fail(EV_TYPE, "An element of a list is a number"); goto done; }
        if(n == cap) {
            if(cap >= VARS_LIST_MAX) { ev_fail(EV_MEMORY, "A list has at most 999 elements"); goto done; }
            cap = cap ? 2 * cap : 16;
            value_t *g = realloc(e, cap * sizeof *g);
            if(!g) { ev_fail(EV_MEMORY, "Not enough memory"); goto done; }
            e = g;
        }
        e[n++] = v;
        if(**pp != ',') break;
        ++*pp;
    }
    if(**pp == '}') ++*pp;
    else if(**pp && **pp != '>' && **pp != '`') { syntax("A list ends with }"); goto done; }     /* WA1: "`>" is the store too */
    out = lst_new(n);
    if(out.kind) memcpy(mat_of(out)->v, e, n * sizeof *e);
done:
    free(e);
    return out;
}

/* The end of one argument's text: the next , or ) outside brackets */
static char const *skip_arg(char const *s)
{
    for(int depth = 0; *s; s++) {
        if(*s == '(' || *s == '[' || *s == '{') depth++;
        else if(*s == ')' || *s == ']' || *s == '}') { if(depth-- == 0) break; }
        else if(*s == ',' && depth == 0) break;
    }
    return s;
}

static int alpha_index(char const *s, int *len)
{
    *len = 1;
    if(*s >= 'A' && *s <= 'Z') return *s - 'A';
    if(!strncmp(s, "theta", 5)) { *len = 5; return 27; }
    if(*s == 'x') return 26;
    if(*s == 'r') return 28;
    return -1;
}

/* Seq(f(x), x, first, last, step) */
static value_t seq(char const **pp, mat_sub_t sub)
{
    char const *f = *pp + 4, *s = skip_arg(f);
    int vl, vi;
    if(*s != ',' || (vi = alpha_index(s + 1, &vl)) < 0 || s[1 + vl] != ',') return syntax("Seq(expression, variable, first, last, step)");
    *pp = s + 2 + vl;
    value_t lim[3];
    for(int i = 0; i < 3; i++) {
        lim[i] = sub();
        if(ev_error()) return nothing();
        if(lim[i].kind || lim[i].im) { ev_fail(EV_TYPE, "Seq's limits and step are numbers"); return nothing(); }
        if(i < 2) {
            if(**pp != ',') return syntax("Seq(expression, variable, first, last, step)");
            ++*pp;
        }
    }
    if(**pp == ')') ++*pp;
    char const *after = *pp;
    double span = (lim[1].d - lim[0].d) / lim[2].d;
    if(lim[2].d == 0 || !(span >= 0)) { ev_fail(EV_ARG, "Seq's step must lead from the first value to the last"); return nothing(); }
    if(span > VARS_LIST_MAX) { ev_fail(EV_MEMORY, "A list has at most 999 elements"); return nothing(); }
    int count = (int)floor(span + 1e-9) + 1;
    value_t r = lst_new(count), old = ev_vars[vi];
    if(!r.kind) return r;
    for(int k = 0; k < count && !ev_error(); k++) {
        ev_vars[vi] = ev_add(lim[0], ev_mul(lim[2], ev_frac(k, 1)));
        *pp = f;
        value_t v = sub();
        if(!ev_error() && v.kind) ev_fail(EV_TYPE, "Seq's expression gives a number");
        mat_of(r)->v[k] = v;
    }
    ev_vars[vi] = old;
    *pp = after;
    return r;
}

value_t lst_primary(char const **pp, mat_sub_t sub)
{
    if(**pp == '{') return literal(pp, sub);
    if(!strncmp(*pp, "Seq(", 4)) return seq(pp, sub);
    if(!strncmp(*pp, "?List", 5)) {             /* (delta)List n: the differences */
        *pp += 5;
        int slot = named(pp);
        if(slot < 0) return nothing();
        value_t v = load(slot);
        if(!v.kind) return v;
        if(len_of(v) < 2) { ev_fail(EV_DIM, "The list needs two elements or more"); return nothing(); }
        value_t r = lst_new(len_of(v) - 1);
        if(!r.kind) return r;
        for(int i = 0; i < len_of(r); i++) mat_of(r)->v[i] = ev_sub(mat_of(v)->v[i + 1], mat_of(v)->v[i]);
        return r;
    }
    if(!strncmp(*pp, "Mat>List(", 9)) {          /* Mat>List(Mat A, column) */
        *pp += 9;
        value_t m = sub();
        if(**pp != ',') return syntax("Mat\xe6\x91List(matrix, column)");
        ++*pp;
        value_t c = sub();
        if(**pp == ')') ++*pp;
        if(ev_error()) return nothing();
        int64_t k;
        if(m.kind != EVK_MAT && m.kind != EVK_VCT) { ev_fail(EV_NEEDMAT, "Mat\xe6\x91List needs a matrix"); return nothing(); }
        if(c.kind || !ev_whole(c, &k)) { ev_fail(EV_ARG, "A column number is a whole number"); return nothing(); }
        ev_mat_t const *x = mat_of(m);
        if(k < 1 || k > x->cols) { ev_fail(EV_DIM, "The matrix has no column with that number"); return nothing(); }
        value_t r = lst_new(x->rows);
        if(!r.kind) return r;
        for(int i = 0; i < x->rows; i++) mat_of(r)->v[i] = x->v[i * x->cols + (k - 1)];
        return r;
    }
    *pp += 4;                                    /* "List" */
    if(!strncmp(*pp, ">Mat(", 5)) {              /* List>Mat(List 1, List 2, ...): the lists as columns */
        *pp += 5;
        value_t col[16];
        int n = 0;
        while(1) {
            if(n == 16) return syntax("Too many lists");
            col[n] = sub();
            if(ev_error()) return nothing();
            if(!is_list(col[n])) return need_list();
            if(len_of(col[n]) != len_of(col[0])) return dim_error();
            n++;
            if(**pp != ',') break;
            ++*pp;
        }
        if(**pp == ')') ++*pp;
        ev_mat_t *m = mat_new(len_of(col[0]), n);
        if(!m) return nothing();
        for(int i = 0; i < m->rows; i++)
            for(int j = 0; j < n; j++) m->v[i * n + j] = mat_of(col[j])->v[i];
        return mat_value(m, EVK_MAT);
    }
    int slot = named(pp);
    if(slot < 0) return nothing();
    if(**pp == '[') {
        int i, len = vars_list_len(slot);
        if(len < 1) { ev_fail(EV_NODATA, "This list is empty"); return nothing(); }
        if(!index_of(pp, sub, len, &i)) return nothing();
        return var_get(slot, i);
    }
    return load(slot);
}

bool lst_store(char const **pp, value_t *v, mat_sub_t sub)
{
    char const *s = *pp;
    if(!strncmp(s, "Dim(List", 8)) {             /* a -> Dim(List n): n zeros */
        s += 8;
        int slot = named(&s);
        if(*s == ')') s++;
        *pp = s;
        if(slot < 0) return true;
        int64_t k;
        if(v->kind || !ev_whole(*v, &k)) { ev_fail(EV_ARG, "A list's length is a whole number"); return true; }
        if(k < 1 || k > VARS_LIST_MAX) { ev_fail(EV_DIM, "A list has 1 to 999 elements"); return true; }
        value_t z = lst_new((int)k);
        if(z.kind && !var_store(slot, mat_of(z))) ev_fail(EV_MEMORY, "Not enough memory");
        return true;
    }
    if(strncmp(s, "List", 4)) {
        /* (measured: {1,2} -> A is Invalid Type; {r,c} -> Dim(Mat A) is matrix.c's) */
        if(is_list(*v) && strncmp(s, "Dim(", 4)) { ev_fail(EV_TYPE, "A list is stored in a list"); return true; }
        return false;
    }
    s += 4;
    int slot = named(&s);
    *pp = s;
    if(slot < 0) return true;
    if(**pp == '[') {
        int i, len = vars_list_len(slot);
        if(v->kind) { ev_fail(EV_TYPE, "An element of a list is a number"); return true; }
        if(v->im) { ev_fail(EV_NONREAL, "A stored element must be real"); return true; }
        /* (the OS lets the element after the last one be stored: the list grows by one) */
        ++*pp;
        value_t k = sub();
        if(**pp == ']') ++*pp;
        int64_t at;
        if(ev_error()) return true;
        if(k.kind || !ev_whole(k, &at)) { ev_fail(EV_ARG, "An element number is a whole number"); return true; }
        if(at < 1 || at > len + 1 || at > VARS_LIST_MAX) { ev_fail(EV_DIM, "The list has no element with that number"); return true; }
        i = (int)at - 1;
        if(!var_put(slot, i, *v)) ev_fail(EV_MEMORY, "Not enough memory");
        return true;
    }
    if(!is_list(*v)) { ev_fail(EV_TYPE, "Only a list can be stored in a list"); return true; }
    for(int i = 0; i < len_of(*v); i++)
        if(mat_of(*v)->v[i].im) { ev_fail(EV_NONREAL, "A stored list must be real"); return true; }
    if(!var_store(slot, mat_of(*v))) ev_fail(EV_MEMORY, "Not enough memory");
    return true;
}

//--- The answer --------------------------------------------------------------------

void lst_insert_ans(cursor_t *c)
{
    m2_insert_char(c, TOK_LIST);
    m2_insert_char(c, TOK_ANS);
}

void lst_show(value_t v, int mode, expr_t *out)
{
    if(!v.obj) return;
    m2_clear(out);
    cursor_t c = { out, 0 };
    if(v.n) { m2_insert_string(&c, "No Solution"); return; }
    if(lst_big(&v)) { m2_insert_string(&c, "List Result"); return; }
    ev_mat_t const *m = mat_of(v);
    expr_t *t = m2_new(NULL, 0, false);
    m2_insert_char(&c, '{');
    for(int i = 0; i < m->rows * m->cols; i++) {
        if(i) m2_insert_char(&c, ',');
        ev_show(m->v[i], mode, t);
        m2_insert_expr(&c, t);
    }
    m2_insert_char(&c, '}');
    m2_free(t);
}

/* The Ans window of a list (measured on OS 02.20, Seq(x,x,1,40,1)): "Ans" in blue at (6, 27); the elements
   as one column, their numbers right-aligned to x 36, 24 rows apart from y 54, five on screen; thin blue
   brackets at x 39 and x 129 whose ends show only beside the first and the last element; the lit element
   in full at the bottom right. UP and DOWN go round. */
extern bopti_image_t img_calc_status, img_calc_status_deg, img_calc_status_gra, img_calc_tabs;
extern bopti_image_t img_mod_shift, img_mod_alpha, img_mod_alock;
int keypad_mod(void);
bool keypad_type(cursor_t *c, int k);
#define WIN_BLUE 0x001f

static void win_draw(ev_mat_t const *m, int r, int *top)
{
    int n = m->rows * m->cols, vr = (at_bottom(171) - 51) / 24;
    if(r < *top) *top = r;
    if(r >= *top + vr) *top = r - vr + 1;
    int nr = n - *top < vr ? n - *top : vr;
    os_clear();
    os_status(ev_angle == ANGLE_DEG ? &img_calc_status_deg : ev_angle == ANGLE_GRA ? &img_calc_status_gra : &img_calc_status);
    int mod = keypad_mod();
    if(mod == 1 || mod == 4) dimage(FR_X + 16, FR_Y, &img_mod_shift);
    else if(mod == 2) dimage(FR_X + 16, FR_Y, &img_mod_alpha);
    else if(mod == 3) dimage(FR_X + 16, FR_Y, &img_mod_alock);
    os_text(FR_X + 6, FR_Y + 27, OSF_MENU, WIN_BLUE, "Ans");

    bool at_top = *top == 0, at_end = *top + nr == n;
    int y0 = at_top ? 54 : 48, y1 = at_end ? 54 + 24 * nr - 12 : 48 + 24 * nr - 5;
    for(int side = 0; side < 2; side++) {
        int x = side ? 129 : 39, x2 = side ? x - 6 : x;
        drect(FR_X + x, FR_Y + y0, FR_X + x, FR_Y + y1, WIN_BLUE);
        if(at_top) drect(FR_X + x2, FR_Y + y0, FR_X + x2 + 6, FR_Y + y0, WIN_BLUE);
        if(at_end) drect(FR_X + x2, FR_Y + y1, FR_X + x2 + 6, FR_Y + y1, WIN_BLUE);
    }
    for(int i = 0; i < nr; i++) {
        char t[16];
        int k = *top + i, y = 54 + 24 * i;
        snprintf(t, sizeof t, "%d", k + 1);
        os_text(FR_X + 36 - os_text_width(OSF_MENU, t), FR_Y + y, OSF_MENU, OS_BLACK, t);
        if(k == r) { drect(FR_X + 48, FR_Y + y - 3, FR_X + 119, FR_Y + y + 17, OS_BLACK);
                     theme_sel_rect(FR_X + 48, FR_Y + y - 3, FR_X + 119, FR_Y + y + 17); }
        vars_element_text(m->v[k].d, t, sizeof t);
        os_text(FR_X + 120 - os_text_width(OSF_MENU, t), FR_Y + y, OSF_MENU, k == r ? OS_WHITE : OS_BLACK, t);
    }
    expr_t *e = m2_new(NULL, 0, false);
    ev_show(m->v[r], m->v[r].exact ? 1 : 2, e);
    int ew, up, down;
    m2_measure(e, &ew, &up, &down);
    m2_draw(e, at_right(378) - ew, down > 21 ? at_bottom(191) - down : at_bottom(168), NULL);
    m2_free(e);
    os_tabs(&img_calc_tabs);
}

void lst_window(value_t const *v)
{
    if(!is_list(*v)) { mat_ui_window(v); return; }
    if(!v->obj) return;
    ev_mat_t const *m = mat_of(*v);
    int n = m->rows * m->cols, r = 0, top = 0;
    key_wait_release();
    while(1) {
        win_draw(m, r, &top);
        dupdate();
        int k = key_wait();
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(NULL, k); continue; }
        if(k == K_BACK || k == K_OK || k == K_EXE || k == K_AC || k == K_HOME) break;
        if(k == K_UP || k == K_LEFT) r = (r + n - 1) % n;
        else if(k == K_DOWN || k == K_RIGHT) r = (r + 1) % n;
    }
    key_wait_release();
}
