/* CG100+: vectors and matrices (matrix.h). Rules from the manual's "Vector
   calculations" and "Matrix calculations" and its Catalog sections Vector and
   Matrix:
   - Vct A-Z and Mat A-Z, [[a,b][c,d]], Mat A[r,c], and storing to any of them;
   - + - between equal dimensions, x between matrices or by a number, powers
     and the inverse of a square matrix;
   - a matrix answer goes to Mat Ans (a vector-shaped one to Vct Ans too);
     storing one variable in another leaves them alone. */
#include "matrix.h"
#include "vars.h"
#include "fn_list.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define NSLOT 54

static ev_mat_t *temps;                 /* this line's values */
static ev_mat_t *shadow[NSLOT];         /* exact entries of the stored doubles */
static value_t result;
static bool has_result;
static bool assigned;                   /* the line only copied a variable */

//--- Values --------------------------------------------------------------------

void mat_begin(void)
{
    while(temps) {
        ev_mat_t *n = temps->next;
        free(temps);
        temps = n;
    }
    mat_drop(&result);
    has_result = false;
    assigned = false;
}

static size_t mat_size(int rows, int cols) { return sizeof(ev_mat_t) + (size_t)rows * cols * sizeof(value_t); }

ev_mat_t *mat_new(int rows, int cols)
{
    ev_mat_t *m = NULL;
    if(rows >= 1 && cols >= 1 && rows <= VARS_MAT_MAX && cols <= VARS_MAT_MAX && rows * cols <= MAT_MAX)
        m = calloc(1, mat_size(rows, cols));
    if(!m) { ev_fail(EV_MEMORY, "The matrix is too big for the memory"); return NULL; }
    m->rows = rows;
    m->cols = cols;
    m->src = -1;
    m->next = temps;
    temps = m;
    for(int i = 0; i < rows * cols; i++) m->v[i] = ev_frac(0, 1);
    return m;
}

value_t mat_value(ev_mat_t *m, int kind)
{
    value_t v;
    memset(&v, 0, sizeof v);
    if(!m) return ev_real(0);
    v.kind = kind;
    v.obj = m;
    v.d = NAN;
    return v;
}

static bool is_mat(value_t v) { return v.kind == EVK_MAT || v.kind == EVK_VCT; }
static int kind_of(value_t a, value_t b) { return (a.kind == EVK_VCT || b.kind == EVK_VCT) ? EVK_VCT : EVK_MAT; }
static value_t nothing(void) { return ev_real(0); }
static value_t dim_error(char const *why) { ev_fail(EV_DIM, why); return nothing(); }
value_t mat_bad(void) { ev_fail(EV_TYPE, "A matrix or vector cannot be used here"); return nothing(); }

static double mag(value_t v) { return v.im ? hypot(v.d, v.im) : fabs(v.d); }
static bool zero(value_t v) { return v.exact ? v.n == 0 : (v.d == 0 && v.im == 0); }

/* Elementwise f over one matrix with a number */
static value_t each(value_t a, value_t s, value_t (*f)(value_t, value_t))
{
    ev_mat_t const *x = mat_of(a);
    ev_mat_t *r = mat_new(x->rows, x->cols);
    if(!r) return nothing();
    for(int i = 0; i < x->rows * x->cols; i++) r->v[i] = f(x->v[i], s);
    return mat_value(r, a.kind);
}

value_t mat_neg(value_t a)
{
    if(!is_mat(a)) return mat_bad();
    return each(a, ev_frac(-1, 1), ev_mul);
}

value_t mat_add(value_t a, value_t b)
{
    if(!is_mat(a) || !is_mat(b)) return mat_bad();
    ev_mat_t const *x = mat_of(a), *y = mat_of(b);
    if(x->rows != y->rows || x->cols != y->cols) return dim_error("+ and - need two of the same size");
    ev_mat_t *r = mat_new(x->rows, x->cols);
    if(!r) return nothing();
    for(int i = 0; i < x->rows * x->cols; i++) r->v[i] = ev_add(x->v[i], y->v[i]);
    return mat_value(r, kind_of(a, b));
}

static ev_mat_t *product(ev_mat_t const *x, ev_mat_t const *y)
{
    ev_mat_t *r = mat_new(x->rows, y->cols);
    if(!r) return NULL;
    for(int i = 0; i < x->rows; i++)
        for(int j = 0; j < y->cols; j++) {
            value_t s = ev_frac(0, 1);
            for(int k = 0; k < x->cols; k++)
                s = ev_add(s, ev_mul(x->v[i * x->cols + k], y->v[k * y->cols + j]));
            r->v[i * r->cols + j] = s;
        }
    return r;
}

value_t mat_mul(value_t a, value_t b)
{
    if(a.kind && b.kind) {
        if(!is_mat(a) || !is_mat(b)) return mat_bad();
        if(mat_of(a)->cols != mat_of(b)->rows)
            return dim_error("\xa9: the columns of the first must equal the rows of the second");
        ev_mat_t *r = product(mat_of(a), mat_of(b));
        return r ? mat_value(r, kind_of(a, b)) : nothing();
    }
    value_t m = a.kind ? a : b, s = a.kind ? b : a;
    if(!is_mat(m)) return mat_bad();
    return each(m, s, ev_mul);
}

value_t mat_div(value_t a, value_t b)
{
    if(!is_mat(a) || b.kind) return mat_bad();
    if(zero(b)) { ev_fail(EV_MATH, "You divided by zero"); return nothing(); }
    return each(a, b, ev_div);
}

static value_t abs1(value_t v, value_t unused)
{
    (void)unused;
    if(v.im) return ev_real(mag(v));
    return v.d < 0 ? ev_mul(v, ev_frac(-1, 1)) : v;
}

value_t mat_abs(value_t a)
{
    if(!is_mat(a)) return mat_bad();
    return each(a, ev_frac(0, 1), abs1);
}

//--- Elimination -----------------------------------------------------------------

/* The largest entry: what counts as 0 after rounding is measured against it */
static double scale_of(ev_mat_t const *m)
{
    double s = 0;
    for(int i = 0; i < m->rows * m->cols; i++) if(mag(m->v[i]) > s) s = mag(m->v[i]);
    return s;
}

static void tidy(value_t *v, double eps)
{
    if(!v->exact && mag(*v) <= eps) *v = ev_frac(0, 1);
}

static ev_mat_t *copy_of(ev_mat_t const *a)
{
    ev_mat_t *m = mat_new(a->rows, a->cols);
    if(m) memcpy(m->v, a->v, (size_t)a->rows * a->cols * sizeof *m->v);
    return m;
}

static void swap_rows(ev_mat_t *m, int i, int j)
{
    for(int k = 0; i != j && k < m->cols; k++) {
        value_t t = m->v[i * m->cols + k];
        m->v[i * m->cols + k] = m->v[j * m->cols + k];
        m->v[j * m->cols + k] = t;
    }
}

/* Row echelon form with pivots of 1, the largest entry of each column taken
   as the pivot (the manual's Ref example shows that choice); reduced: also
   cleared above. *det, if given, gets the product of the pivots with the
   swaps' signs. Pivots are only looked for in the first cols columns. */
static int echelon(ev_mat_t *m, bool reduced, int cols, value_t *det)
{
    double eps = 1e-12 * scale_of(m);
    int row = 0, nc = m->cols;
    for(int col = 0; col < cols && row < m->rows; col++) {
        int best = row;
        for(int i = row + 1; i < m->rows; i++)
            if(mag(m->v[i * nc + col]) > mag(m->v[best * nc + col])) best = i;
        value_t p = m->v[best * nc + col];
        if(zero(p) || (!p.exact && mag(p) <= eps)) {
            for(int i = row; i < m->rows; i++) m->v[i * nc + col] = ev_frac(0, 1);
            continue;
        }
        if(det) {
            *det = ev_mul(*det, p);
            if(best != row) *det = ev_mul(*det, ev_frac(-1, 1));
        }
        swap_rows(m, row, best);
        for(int k = col + 1; k < nc; k++) m->v[row * nc + k] = ev_div(m->v[row * nc + k], p);
        m->v[row * nc + col] = ev_frac(1, 1);
        for(int i = reduced ? 0 : row + 1; i < m->rows; i++) {
            value_t f = m->v[i * nc + col];
            if(i == row || zero(f)) continue;
            for(int k = col + 1; k < nc; k++) {
                m->v[i * nc + k] = ev_sub(m->v[i * nc + k], ev_mul(f, m->v[row * nc + k]));
                tidy(&m->v[i * nc + k], eps);
            }
            m->v[i * nc + col] = ev_frac(0, 1);
        }
        row++;
    }
    return row;
}

/* Cofactors for up to 4 x 4 (surds and pi stay exact: no division), else by
   elimination. skip_r, skip_c: bit masks of the rows and columns left out. */
static value_t minor(ev_mat_t const *m, unsigned skip_r, unsigned skip_c)
{
    int n = m->rows, r = 0;
    while(r < n && (skip_r >> r & 1)) r++;
    if(r == n) return ev_frac(1, 1);
    value_t sum = ev_frac(0, 1);
    int sign = 1;
    for(int c = 0; c < n; c++) {
        if(skip_c >> c & 1) continue;
        value_t e = m->v[r * n + c];
        if(!zero(e)) {
            value_t t = ev_mul(e, minor(m, skip_r | 1u << r, skip_c | 1u << c));
            sum = sign > 0 ? ev_add(sum, t) : ev_sub(sum, t);
        }
        sign = -sign;
    }
    return sum;
}

static value_t determinant(ev_mat_t const *a)
{
    value_t d;
    if(a->rows <= 4) d = minor(a, 0, 0);
    else {
        ev_mat_t *m = copy_of(a);
        if(!m) return nothing();
        d = ev_frac(1, 1);
        if(echelon(m, false, m->cols, &d) < m->rows) return ev_frac(0, 1);
    }
    /* rounding: a singular matrix of decimals must give 0 */
    if(!d.exact) {
        double bound = 1;
        for(int i = 0; i < a->rows; i++) {
            double s = 0;
            for(int j = 0; j < a->cols; j++) s += mag(a->v[i * a->cols + j]) * mag(a->v[i * a->cols + j]);
            bound *= sqrt(s);
        }
        tidy(&d, 1e-14 * bound);
    }
    return d;
}

static ev_mat_t *inverse(ev_mat_t const *a)
{
    int n = a->rows;
    if(n <= 4) {
        value_t d = determinant(a);
        if(zero(d)) { ev_fail(EV_MATH, "This matrix has no inverse (its determinant is 0)"); return NULL; }
        ev_mat_t *r = mat_new(n, n);
        if(!r) return NULL;
        for(int i = 0; i < n; i++)
            for(int j = 0; j < n; j++) {
                value_t c = minor(a, 1u << j, 1u << i);
                if((i + j) & 1) c = ev_mul(c, ev_frac(-1, 1));
                r->v[i * n + j] = ev_div(c, d);
            }
        return r;
    }
    ev_mat_t *w = mat_new(n, 2 * n), *r = mat_new(n, n);
    if(!w || !r) return NULL;
    for(int i = 0; i < n; i++)
        for(int j = 0; j < n; j++) {
            w->v[i * 2 * n + j] = a->v[i * n + j];
            if(i == j) w->v[i * 2 * n + n + j] = ev_frac(1, 1);
        }
    if(echelon(w, true, n, NULL) < n) { ev_fail(EV_MATH, "This matrix has no inverse (its determinant is 0)"); return NULL; }
    for(int i = 0; i < n; i++)
        memcpy(&r->v[i * n], &w->v[i * 2 * n + n], n * sizeof *r->v);
    return r;
}

static ev_mat_t *identity(int n)
{
    ev_mat_t *r = mat_new(n, n);
    if(r) for(int i = 0; i < n; i++) r->v[i * n + i] = ev_frac(1, 1);
    return r;
}

value_t mat_pow(value_t a, value_t b)
{
    if(!is_mat(a) || b.kind) return mat_bad();
    ev_mat_t const *x = mat_of(a);
    int64_t n;
    if(!ev_whole(b, &n) || n < -1 || n > 32766) {
        ev_fail(EV_MATH, "A matrix power is -1 or a whole number from 0");
        return nothing();
    }
    if(x->rows != x->cols) return dim_error("Powers and the inverse need a square matrix");
    ev_mat_t *r;
    if(n < 0) r = inverse(x);
    else {
        r = identity(x->rows);
        ev_mat_t const *base = x;
        bool first = true;
        while(n && r) {
            if(n & 1) {
                r = first ? copy_of(base) : product(r, base);
                first = false;
            }
            n >>= 1;
            if(n) base = product(base, base);
            if(!base) return nothing();
        }
    }
    return r ? mat_value(r, a.kind) : nothing();
}

//--- The Catalog's functions ----------------------------------------------------

static bool need_mat(value_t const *a, int i, int code)
{
    if(is_mat(a[i])) return true;
    ev_fail(code, "This function was given a number");
    return false;
}
/* Det says "matrix"; the functions that take vectors too say both */
#define NEED(i) if(!need_mat(a, i, EV_NEEDMATVEC)) return nothing()
#define NEED_MAT(i) if(!need_mat(a, i, EV_NEEDMAT)) return nothing()
#define NEED_SQUARE(m) if((m)->rows != (m)->cols) return dim_error("This needs a square matrix")

static value_t fn_det(value_t const *a, int n)
{
    (void)n; NEED_MAT(0);
    NEED_SQUARE(mat_of(a[0]));
    ev_want_exact();
    return determinant(mat_of(a[0]));
}

static value_t fn_trn(value_t const *a, int n)
{
    (void)n; NEED(0);
    ev_mat_t const *x = mat_of(a[0]);
    ev_mat_t *r = mat_new(x->cols, x->rows);
    if(!r) return nothing();
    for(int i = 0; i < r->rows; i++)
        for(int j = 0; j < r->cols; j++) r->v[i * r->cols + j] = x->v[j * x->cols + i];
    return mat_value(r, a[0].kind);
}

static value_t fn_identity(value_t const *a, int n)
{
    (void)n;
    int64_t k;
    if(a[0].kind || !ev_whole(a[0], &k) || k < 1 || k > VARS_MAT_MAX) {
        ev_fail(EV_ARG, "Identity needs a whole number from 1");
        return nothing();
    }
    ev_mat_t *r = identity((int)k);
    return r ? mat_value(r, EVK_MAT) : nothing();
}

static value_t ref_of(value_t const *a, bool reduced)
{
    NEED_MAT(0);
    ev_mat_t *r = copy_of(mat_of(a[0]));
    if(!r) return nothing();
    echelon(r, reduced, r->cols, NULL);
    return mat_value(r, EVK_MAT);
}
static value_t fn_ref(value_t const *a, int n) { (void)n; return ref_of(a, false); }
static value_t fn_rref(value_t const *a, int n) { (void)n; return ref_of(a, true); }

static value_t fn_augment(value_t const *a, int n)
{
    (void)n; NEED(0); NEED(1);
    ev_mat_t const *x = mat_of(a[0]), *y = mat_of(a[1]);
    if(x->rows != y->rows) return dim_error("Augment needs the same number of rows");
    ev_mat_t *r = mat_new(x->rows, x->cols + y->cols);
    if(!r) return nothing();
    for(int i = 0; i < r->rows; i++) {
        memcpy(&r->v[i * r->cols], &x->v[i * x->cols], x->cols * sizeof *r->v);
        memcpy(&r->v[i * r->cols + x->cols], &y->v[i * y->cols], y->cols * sizeof *r->v);
    }
    return mat_value(r, EVK_MAT);
}

static value_t fn_fill(value_t const *a, int n)
{
    (void)n;
    if(a[0].kind) return mat_bad();
    NEED(1);
    ev_mat_t const *x = mat_of(a[1]);
    if(x->src < 0) { ev_fail(EV_ARG, "Fill needs a matrix or vector variable"); return nothing(); }
    ev_mat_t *r = mat_new(x->rows, x->cols);
    if(!r) return nothing();
    for(int i = 0; i < r->rows * r->cols; i++) r->v[i] = a[0];
    if(!mat_var_store(x->src, r)) { ev_fail(EV_MEMORY, "The matrix could not be stored"); return nothing(); }
    return mat_value(r, a[1].kind);            /* the answer is the filled matrix */
}

static value_t fn_dim(value_t const *a, int n)
{
    (void)n; NEED(0);
    ev_mat_t *r = mat_new(1, 2);
    if(!r) return nothing();
    r->v[0] = ev_frac(mat_of(a[0])->rows, 1);
    r->v[1] = ev_frac(mat_of(a[0])->cols, 1);
    return mat_value(r, EVK_LIST);
}

/* A vector: one row or one column */
static bool vector_shaped(ev_mat_t const *m) { return m->rows == 1 || m->cols == 1; }

static bool two_vectors(value_t const *a, ev_mat_t const **x, ev_mat_t const **y)
{
    if(!need_mat(a, 0, EV_NEEDMATVEC) || !need_mat(a, 1, EV_NEEDMATVEC)) return false;
    *x = mat_of(a[0]); *y = mat_of(a[1]);
    if(!vector_shaped(*x) || (*x)->rows != (*y)->rows || (*x)->cols != (*y)->cols) {
        ev_fail(EV_DIM, "The two vectors must have the same dimensions");
        return false;
    }
    return true;
}

static value_t dot(ev_mat_t const *x, ev_mat_t const *y)
{
    value_t s = ev_frac(0, 1);
    for(int i = 0; i < x->rows * x->cols; i++) s = ev_add(s, ev_mul(x->v[i], y->v[i]));
    return s;
}

static value_t fn_dotp(value_t const *a, int n)
{
    (void)n;
    ev_mat_t const *x, *y;
    if(!two_vectors(a, &x, &y)) return nothing();
    ev_want_exact();
    return dot(x, y);
}

static value_t fn_crossp(value_t const *a, int n)
{
    (void)n;
    ev_mat_t const *x, *y;
    if(!two_vectors(a, &x, &y)) return nothing();
    int len = x->rows * x->cols;
    if(len != 2 && len != 3) return dim_error("CrossP needs vectors of 2 or 3 elements");
    ev_mat_t *r = mat_new(x->rows == 1 ? 1 : 3, x->rows == 1 ? 3 : 1);
    if(!r) return nothing();
    value_t p[3], q[3];
    for(int i = 0; i < 3; i++) {
        p[i] = i < len ? x->v[i] : ev_frac(0, 1);
        q[i] = i < len ? y->v[i] : ev_frac(0, 1);
    }
    for(int i = 0; i < 3; i++) {
        int j = (i + 1) % 3, k = (i + 2) % 3;
        r->v[i] = ev_sub(ev_mul(p[j], q[k]), ev_mul(p[k], q[j]));
    }
    return mat_value(r, EVK_VCT);
}

/* sum of |entry|^2 */
static value_t norm2(ev_mat_t const *x)
{
    value_t s = ev_frac(0, 1);
    for(int i = 0; i < x->rows * x->cols; i++) {
        value_t e = x->v[i];
        s = ev_add(s, e.im ? ev_real(mag(e) * mag(e)) : ev_mul(e, e));
    }
    return s;
}

static value_t fn_norm(value_t const *a, int n)
{
    (void)n; NEED(0);
    ev_want_exact();
    return ev_sqrt(norm2(mat_of(a[0])));
}

static value_t fn_unitv(value_t const *a, int n)
{
    (void)n; NEED(0);
    ev_mat_t const *x = mat_of(a[0]);
    if(!vector_shaped(x)) return dim_error("UnitV needs a vector");
    value_t len = ev_sqrt(norm2(x));
    if(zero(len)) { ev_fail(EV_MATH, "The zero vector has no direction"); return nothing(); }
    ev_want_exact();
    return each(a[0], len, ev_div);
}

static value_t fn_angle(value_t const *a, int n)
{
    (void)n;
    ev_mat_t const *x, *y;
    if(!two_vectors(a, &x, &y)) return nothing();
    value_t d = dot(x, y), xx = norm2(x), yy = norm2(y);
    if(zero(xx) || zero(yy)) { ev_fail(EV_MATH, "The zero vector has no angle"); return nothing(); }
    double c = d.d / sqrt(xx.d * yy.d);
    c = c > 1 ? 1 : c < -1 ? -1 : c;
    double rad = acos(c), k = rad / M_PI * 12;
    /* near 0 and 180 degrees acos loses figures: the cross product's size keeps them */
    if(fabs(c) > 0.9) {
        double s = 1 - c * c;
        value_t cr = ev_sub(ev_mul(xx, yy), ev_mul(d, d));      /* |x|^2|y|^2 sin^2 */
        if(cr.exact) s = cr.d / (xx.d * yy.d);
        rad = atan2(sqrt(s > 0 ? s : 0), c);
        k = rad / M_PI * 12;
    }
    double unit = ev_angle == ANGLE_DEG ? 180 : ev_angle == ANGLE_GRA ? 200 : M_PI;
    value_t out = ev_real(rad / M_PI * unit);
    if(d.exact && xx.exact && yy.exact && fabs(k - round(k)) < 1e-7) {
        /* a whole multiple of 15 degrees: exact */
        long kk = lround(k);
        if(ev_angle == ANGLE_DEG) out = ev_frac(kk * 15, 1);
        else if(ev_angle == ANGLE_RAD) {
            out = ev_frac(kk, 12);
            if(out.n) out.t[0].pi = 1;
            out.d = kk * M_PI / 12;
        }
    }
    ev_want_exact();
    return out;
}

static struct { char const *name; uint8_t args; ev_fn_t fn; } const fns[] = {
    { "Det(", 1, fn_det }, { "Trn(", 1, fn_trn }, { "Identity(", 1, fn_identity }, { "Ref(", 1, fn_ref },
    { "Rref(", 1, fn_rref }, { "Augment(", 2, fn_augment }, { "Fill(", 2, fn_fill }, { "Dim(", 1, fn_dim },
    { "DotP(", 2, fn_dotp }, { "CrossP(", 2, fn_crossp }, { "Angle(", 2, fn_angle },
    { "UnitV(", 1, fn_unitv }, { "Norm(", 1, fn_norm },
};

void evx_vecmat(void)
{
    for(unsigned i = 0; i < sizeof fns / sizeof *fns; i++)
        ev_register(fns[i].name, fns[i].args, fns[i].args, fns[i].fn);
}

bool mat_function(char const *name)
{
    for(unsigned i = 0; i < sizeof fns / sizeof *fns; i++)
        if(!strcmp(name, fns[i].name)) return true;
    return false;
}

//--- The variables ----------------------------------------------------------------

static vars_mat_t const *stored(int slot) { return slot >= 27 ? vars_vct(slot - 27) : vars_mat(slot); }

bool mat_var_dim(int slot, int *rows, int *cols)
{
    vars_mat_t const *s = stored(slot);
    if(!s) return false;
    *rows = s->rows;
    *cols = s->cols;
    return true;
}

/* SAVE1: the exact copy kept in the store (and its file), after a restart */
static void adopt(int slot)
{
    int n, rows, cols;
    value_t const *v = vars_exact(VX_MAT, slot, &n);
    if(!v || !mat_var_dim(slot, &rows, &cols) || n != rows * cols || n > MAT_MAX) return;
    ev_mat_t *x = malloc(mat_size(rows, cols));
    if(!x) return;
    x->rows = rows; x->cols = cols; x->src = -1; x->next = NULL;
    memcpy(x->v, v, n * sizeof *v);
    shadow[slot] = x;
}

/* The store keeps doubles. The exact form is kept beside it (until power off)
   and used while it still has the same value; a whole number is exact by
   itself, anything else shows as a decimal. */
value_t mat_var_get(int slot, int r, int c)
{
    vars_mat_t const *s = stored(slot);
    if(!s || r < 0 || c < 0 || r >= s->rows || c >= s->cols) return ev_frac(0, 1);
    double d = s->v[r * s->cols + c];
    if(!shadow[slot]) adopt(slot);      /* SAVE1 */
    ev_mat_t const *x = shadow[slot];
    if(x && x->rows == s->rows && x->cols == s->cols && x->v[r * x->cols + c].d == d) return x->v[r * x->cols + c];
    if(d == floor(d) && fabs(d) < 1e15) return ev_frac((int64_t)d, 1);
    return ev_real(d);
}

/* Does an entry need the exact copy (anything but a whole number or a decimal)? */
static bool needs_shadow(value_t v)
{
    int64_t k;
    return v.exact && !ev_whole(v, &k);
}

static void drop_shadow(int slot)
{
    free(shadow[slot]);
    shadow[slot] = NULL;
    vars_set_exact(VX_MAT, slot, NULL, 0);      /* SAVE1 */
}

static bool raw_set(int slot, int rows, int cols, double const *d)
{
    return slot >= 27 ? vars_set_vct(slot - 27, rows, cols, d) : vars_set_mat(slot, rows, cols, d);
}

bool mat_var_store(int slot, ev_mat_t const *m)
{
    if(!m) { drop_shadow(slot); return raw_set(slot, 0, 0, NULL); }
    int n = m->rows * m->cols;
    double *d = malloc(n * sizeof *d);
    if(!d) return false;
    bool exact = false;
    for(int i = 0; i < n; i++) {
        d[i] = m->v[i].d;
        exact |= needs_shadow(m->v[i]);
    }
    ev_mat_t *keep = NULL;
    if(exact && (keep = malloc(mat_size(m->rows, m->cols)))) memcpy(keep, m, mat_size(m->rows, m->cols));
    bool ok = raw_set(slot, m->rows, m->cols, d);
    free(d);
    if(ok) {
        drop_shadow(slot);
        shadow[slot] = keep;
        vars_set_exact(VX_MAT, slot, keep ? keep->v : NULL, n);     /* SAVE1 */
    }
    else free(keep);
    return ok;
}

bool mat_var_dimension(int slot, int rows, int cols)
{
    drop_shadow(slot);
    return raw_set(slot, rows, cols, NULL);
}

bool mat_var_put(int slot, int r, int c, value_t v)
{
    vars_mat_t const *s = stored(slot);
    if(!s || r < 0 || c < 0 || r >= s->rows || c >= s->cols || v.im || v.kind) return false;
    int rows = s->rows, cols = s->cols, n = rows * cols;
    if(needs_shadow(v) && !shadow[slot] && n <= MAT_MAX) {
        ev_mat_t *x = malloc(mat_size(rows, cols));
        if(x) {
            x->rows = rows; x->cols = cols; x->src = -1; x->next = NULL;
            for(int i = 0; i < n; i++) x->v[i] = mat_var_get(slot, i / cols, i % cols);
            shadow[slot] = x;
        }
    }
    ev_mat_t *x = shadow[slot];
    if(x && x->rows == rows && x->cols == cols) { x->v[r * cols + c] = v; vars_put_exact(VX_MAT, slot, r * cols + c, &v, n); }  /* SAVE1 */
    if(slot >= 27) return vars_vct_put(slot - 27, r * cols + c, v.d);
    return vars_mat_put(slot, r, c, v.d);
}

/* The variable as a value of this line */
static value_t load(int slot)
{
    int rows, cols;
    if(!mat_var_dim(slot, &rows, &cols)) {
        ev_fail(EV_NODATA, "This variable is empty: give it a dimension first");
        return nothing();
    }
    ev_mat_t *m = mat_new(rows, cols);
    if(!m) return nothing();
    m->src = slot;
    for(int i = 0; i < rows * cols; i++) m->v[i] = mat_var_get(slot, i / cols, i % cols);
    return mat_value(m, slot >= 27 ? EVK_VCT : EVK_MAT);
}

//--- Parsing ----------------------------------------------------------------------

/* "Mat A", "MatA", "Vct Ans", "Mat x" (= Mat X): the slot, or -1 */
static int var_name(char const **pp)
{
    char const *s = *pp;
    int vct;
    if(!strncmp(s, "Mat", 3)) vct = 0;
    else if(!strncmp(s, "Vct", 3)) vct = 1;
    else return -1;
    s += 3;
    while(*s == ' ') s++;
    int i;
    if(!strncmp(s, "Ans", 3)) i = VARS_ANS, s += 3;
    else if(*s >= 'A' && *s <= 'Z') i = *s++ - 'A';
    else if(*s == 'x') i = 'X' - 'A', s++;
    else return -1;
    *pp = s;
    return MAT_SLOT(vct, i);
}

bool mat_starts(char const *s)
{
    return *s == '[' || !strncmp(s, "Mat", 3) || !strncmp(s, "Vct", 3) || (*s == '{' && strstr(s, ">Dim("));
}

static value_t syntax(char const *why) { ev_fail(EV_SYNTAX, why); return nothing(); }

/* "[r,c]" after a variable's name: the indices (1-based) as 0-based */
static bool indices(char const **pp, mat_sub_t sub, int slot, int *r, int *c)
{
    int64_t k[2];
    ++*pp;
    for(int i = 0; i < 2; i++) {
        value_t v = sub();
        if(v.kind || !ev_whole(v, &k[i])) { ev_fail(EV_ARG, "A row or column number is a whole number"); return false; }
        if(i == 0) {
            if(**pp != ',') { syntax("An element is written [row,column]"); return false; }
            ++*pp;
        }
    }
    if(**pp == ']') ++*pp;
    int rows, cols;
    if(!mat_var_dim(slot, &rows, &cols) || k[0] < 1 || k[0] > rows || k[1] < 1 || k[1] > cols) {
        ev_fail(EV_DIM, "There is no element with that row and column");
        return false;
    }
    *r = (int)k[0] - 1;
    *c = (int)k[1] - 1;
    return true;
}

/* [[a,b][c,d]] (linear input; a template reads the same) */
static value_t literal(char const **pp, mat_sub_t sub)
{
    if(*++*pp != '[') return syntax("A matrix is written [[1,2][3,4]]");
    value_t *e = NULL;
    int n = 0, cap = 0, rows = 0, cols = 0;
    value_t out = nothing();
    while(**pp == '[') {
        ++*pp;
        int k = 0;
        while(1) {
            value_t v = sub();
            if(v.kind) { mat_bad(); goto done; }
            if(n == cap) {
                if(cap >= MAT_MAX) { ev_fail(EV_MEMORY, "The matrix is too big for the memory"); goto done; }
                cap = cap ? 2 * cap : 16;
                value_t *g = realloc(e, cap * sizeof *g);
                if(!g) { ev_fail(EV_MEMORY, "Not enough memory"); goto done; }
                e = g;
            }
            e[n++] = v;
            k++;
            if(**pp != ',') break;
            ++*pp;
        }
        if(**pp == ']') ++*pp;
        else if(**pp) { syntax("A row of a matrix ends with ]"); goto done; }
        if(!rows) cols = k;
        else if(k != cols) { dim_error("Every row needs the same number of entries"); goto done; }
        rows++;
    }
    if(**pp == ']') ++*pp;
    else if(**pp) { syntax("A matrix ends with ]]"); goto done; }
    ev_mat_t *m = mat_new(rows, cols);
    if(!m) goto done;
    memcpy(m->v, e, (size_t)n * sizeof *e);
    out = mat_value(m, EVK_MAT);
done:
    free(e);
    return out;
}

value_t mat_primary(char const **pp, mat_sub_t sub)
{
    if(**pp == '[') return literal(pp, sub);
    if(**pp == '{') {               /* only in front of >Dim( */
        value_t k[2];
        ++*pp;
        k[0] = sub();
        if(**pp != ',') return syntax("A dimension is {rows,columns}");
        ++*pp;
        k[1] = sub();
        if(**pp == '}') ++*pp;
        ev_mat_t *m = mat_new(1, 2);
        if(!m) return nothing();
        m->v[0] = k[0]; m->v[1] = k[1];
        return mat_value(m, EVK_LIST);
    }
    int slot = var_name(pp);
    if(slot < 0) return syntax("Mat and Vct need a letter A to Z, or Ans");
    if(**pp == '[' && (*pp)[1] != '[') {
        int r, c;
        if(!indices(pp, sub, slot, &r, &c)) return nothing();
        return mat_var_get(slot, r, c);
    }
    return load(slot);
}

bool mat_store(char const **pp, value_t *v, mat_sub_t sub)
{
    char const *s = *pp;
    if(!strncmp(s, "Dim(", 4)) {
        s += 4;
        int slot = var_name(&s);
        if(slot < 0) { syntax("Dim( needs Mat or Vct and a letter"); return true; }
        if(*s == ')') s++;
        *pp = s;
        int64_t r, c;
        ev_mat_t const *l = v->kind == EVK_LIST ? mat_of(*v) : NULL;
        if(!l || l->rows * l->cols != 2 || !ev_whole(l->v[0], &r) || !ev_whole(l->v[1], &c)) {
            ev_fail(EV_ARG, "Store {rows,columns} into Dim(");
            return true;
        }
        if(r < 1 || c < 1 || r > VARS_MAT_MAX || c > VARS_MAT_MAX || (slot >= 27 && r != 1 && c != 1)) {
            ev_fail(EV_DIM, "That dimension is not allowed");
            return true;
        }
        if(!mat_var_dimension(slot, (int)r, (int)c)) ev_fail(EV_MEMORY, "Not enough memory");
        assigned = true;
        return true;
    }
    int slot = var_name(&s);
    if(slot < 0) {
        if(v->kind) { ev_fail(EV_SYNTAX, "A matrix is stored in Mat or Vct"); return true; }
        return false;
    }
    *pp = s;
    if(**pp == '[') {
        int r, c;
        if(v->kind) { mat_bad(); return true; }
        if(v->im) { ev_fail(EV_NONREAL, "A stored entry must be real"); return true; }
        if(!indices(pp, sub, slot, &r, &c)) return true;
        if(!mat_var_put(slot, r, c, *v)) ev_fail(EV_MEMORY, "Not enough memory");
        return true;
    }
    if(!is_mat(*v)) { ev_fail(EV_SYNTAX, "Only a matrix or vector can be stored in Mat or Vct"); return true; }
    ev_mat_t const *m = mat_of(*v);
    if(slot >= 27 && !vector_shaped(m)) { dim_error("A vector has one row or one column"); return true; }
    for(int i = 0; i < m->rows * m->cols; i++)
        if(m->v[i].im) { ev_fail(EV_NONREAL, "A stored matrix must be real"); return true; }
    assigned = m->src >= 0;
    if(!mat_var_store(slot, m)) ev_fail(EV_MEMORY, "Not enough memory");
    v->kind = slot >= 27 ? EVK_VCT : EVK_MAT;
    return true;
}

//--- The answer -------------------------------------------------------------------

/* A copy outside this line's temporaries */
static value_t keep(value_t v)
{
    if(!v.obj) return v;
    ev_mat_t const *m = mat_of(v);
    size_t n = mat_size(m->rows, m->cols);
    ev_mat_t *k = malloc(n);
    if(k) {
        memcpy(k, m, n);
        k->next = NULL;
        k->src = -1;
    }
    v.obj = k;
    return v;
}

void mat_drop(value_t *v)
{
    if(v->kind) free(v->obj);
    v->kind = EVK_NUM;
    v->obj = NULL;
}

void mat_finish(value_t v)
{
    if(is_mat(v) && !assigned) {
        ev_mat_t const *m = mat_of(v);
        bool real = true;
        for(int i = 0; i < m->rows * m->cols; i++) if(m->v[i].im) real = false;
        if(real) {
            mat_var_store(MAT_SLOT(0, VARS_ANS), m);
            if(vector_shaped(m)) mat_var_store(MAT_SLOT(1, VARS_ANS), m);
        }
    }
    if(v.kind == EVK_LIST && !assigned) {
        if(!v.n) lst_ans(mat_of(v));   /* LST1: the whole list (was its first two elements); n: "No Solution" */
    }
    mat_drop(&result);
    result = keep(v);
    has_result = true;
}

bool mat_take_result(value_t *v)
{
    if(!has_result) return false;
    has_result = false;
    *v = result;
    result.kind = EVK_NUM;
    result.obj = NULL;
    return true;
}

void mat_insert_ans(cursor_t *c)
{
    m2_insert_string(c, "Mat ");           /* after a vector answer too (the OS) */
    m2_insert_char(c, TOK_ANS);
}

/* Each entry as Calculate would write it: exact entries in their standard
   form (mode 2: every entry as a decimal) */
void mat_show(value_t v, int mode, expr_t *out)
{
    if(!v.obj) return;          /* no memory was left for a copy: the line stays */
    m2_clear(out);
    cursor_t c = { out, 0 };
    ev_mat_t const *m = mat_of(v);
    if(v.kind == EVK_LIST) { lst_show(v, mode, out); return; }      /* LST1 */
    if(v.kind == EVK_LIST) {
        expr_t *t = m2_new(NULL, 0, false);
        m2_insert_char(&c, '{');
        for(int i = 0; i < m->rows * m->cols; i++) {
            if(i) m2_insert_char(&c, ',');
            ev_show(m->v[i], 0, t);
            for(int k = 0; k < t->n; k++)
                if(t->it[k].kind == IT_CHAR) m2_insert_char(&c, t->it[k].code);
        }
        m2_insert_char(&c, '}');
        m2_free(t);
        return;
    }
    if(m->rows <= MAT_SHOW_ROWS && m->cols <= MAT_SHOW_COLS) {
        m2_insert_grid(&c, m->rows, m->cols);
        for(int i = 0; i < m->rows * m->cols; i++) {
            expr_t *e = m2_grid_cell(&out->it[0], i);
            if(e) ev_show(m->v[i], (mode != 2 && m->v[i].exact) ? 1 : 2, e);
        }
        int w, up, down;
        m2_measure(out, &w, &up, &down);
        if(w <= 377 && up + down < 170) return;
        m2_clear(out);
        c.e = out;
        c.pos = 0;
    }
    /* one row or one column: it is in Vct Ans too, and the OS says so */
    m2_insert_string(&c, vector_shaped(m) ? "Mat/Vct Result" : "Mat Result");
}
