/* CG100+: vectors and matrices (Vct A-Z, Mat A-Z of the shared store) in
   Calculate: the values, the evaluator's side of them and the result form.

   A matrix value is a value_t of kind EVK_MAT or EVK_VCT whose obj is an
   ev_mat_t; its entries are value_t, so fractions and roots stay exact. Its
   d is NaN: a scalar function that is handed one answers Math ERROR. */
#pragma once
#include "eval.h"

enum { EVK_NUM, EVK_MAT, EVK_VCT, EVK_LIST /* Dim's answer */ };

#define MAT_MAX 1024        /* elements in one value (about 128 KB) */
/* An answer with more rows or columns than this, or larger than the screen,
   is shown in the Ans window (on the OS 6 x 6 and 1 x 6 fit the history;
   7 x 1 and 1 x 8 do not) */
#define MAT_SHOW_ROWS 6
#define MAT_SHOW_COLS 6

typedef struct ev_mat {
    uint16_t rows, cols;
    int8_t src;             /* the variable it was read from (mat_slot), or -1 */
    struct ev_mat *next;    /* the line's temporaries */
    value_t v[];            /* row by row */
} ev_mat_t;

static inline ev_mat_t *mat_of(value_t v) { return (ev_mat_t *)v.obj; }

//--- Calls from eval.c (kind dispatch) ----------------------------------------
typedef value_t (*mat_sub_t)(void);          /* eval.c's expression parser */
bool mat_starts(char const *s);              /* "[", "Mat..", "Vct..", "{..}>Dim(" */
value_t mat_primary(char const **pp, mat_sub_t sub);
value_t mat_add(value_t a, value_t b);
value_t mat_neg(value_t a);
value_t mat_mul(value_t a, value_t b);
value_t mat_div(value_t a, value_t b);
value_t mat_pow(value_t a, value_t b);
value_t mat_abs(value_t a);
value_t mat_bad(void);                       /* a matrix where a number is needed */
bool mat_function(char const *name);         /* a registered name that takes matrices */
/* "\xe2\x86\x92Mat A", "\xe2\x86\x92Vct A[1,2]", "\xe2\x86\x92Dim(Mat A)": false if *pp (after the arrow)
   is not such a target */
bool mat_store(char const **pp, value_t *v, mat_sub_t sub);
void mat_begin(void);                        /* a new line: frees the temporaries */
/* The line's answer is a matrix or a list: fills Mat Ans, Vct Ans or
   List Ans and keeps a copy for mat_take_result */
void mat_finish(value_t v);
void mat_show(value_t v, int mode, expr_t *out);

//--- Calls from calc.c --------------------------------------------------------
/* True if the last ev_line's answer was a matrix (or list): *v is
   then a copy that the caller owns and frees with mat_drop */
bool mat_take_result(value_t *v);
void mat_drop(value_t *v);
/* "Mat Ans" for the automatic Ans after a matrix answer */
void mat_insert_ans(cursor_t *c);

//--- The variables (slot 0-26: Mat A-Z, Ans; 27-53: Vct A-Z, Ans) ---------------
#define MAT_SLOT(vct, i) ((vct) ? 27 + (i) : (i))
bool mat_var_dim(int slot, int *rows, int *cols);          /* false: empty */
value_t mat_var_get(int slot, int r, int c);               /* one entry, exact where known */
/* Replaces the variable by m (NULL deletes it); false: out of memory or limits */
bool mat_var_store(int slot, ev_mat_t const *m);
/* New zeros of rows x cols (rows = 0 deletes) */
bool mat_var_dimension(int slot, int rows, int cols);
bool mat_var_put(int slot, int r, int c, value_t v);
/* A new matrix value, a temporary of this line (NULL and Memory ERROR when too big) */
ev_mat_t *mat_new(int rows, int cols);
value_t mat_value(ev_mat_t *m, int kind);
