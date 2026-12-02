/* CG100+: lists in Calculate (LST1): {1,2,3}, List 1-26, List Ans and List "SUB"
   of the shared store (vars.c), arithmetic and functions element by element, and
   the Catalog's Statistics functions. A list value is a value_t of kind EVK_LIST
   whose obj is a 1 x n ev_mat_t (matrix.h), so its elements stay exact. */
#pragma once
#include "matrix.h"

#define LST_INLINE 20       /* elements a result line shows; a longer answer is "List Result" and the Ans window */

//--- Calls from eval.c ----------------------------------------------------------
bool lst_starts(char const *s);              /* "{", "List..", "Seq(", the list functions written without ( */
value_t lst_primary(char const **pp, mat_sub_t sub);
value_t lst_op(int op, value_t a, value_t b);        /* '+' '*' '/' '^' with a list on either side */
/* eval.c's "this function again, with these values" (at: where its name starts) */
typedef value_t (*lst_again_t)(char const *at, value_t const *a, int n);
bool lst_any(value_t const *a, int n);
/* A scalar function over the lists among its n values, element by element */
value_t lst_each(char const *at, value_t const *a, int n, lst_again_t again);
/* A registered function called with these values: true when the list package answers
   (its own functions, or a scalar function mapped over a list) */
bool lst_call(char const *name, char const *at, value_t const *a, int n, lst_again_t again, value_t *out);
value_t lst_infix(value_t (*fn)(value_t, value_t), value_t a, value_t b);
value_t lst_postfix(value_t (*fn)(value_t), value_t a);
/* After the arrow: "List 1", "List 1[2]", "Dim(List 1)"; false if *pp is not such a target */
bool lst_store(char const **pp, value_t *v, mat_sub_t sub);

//--- Calls from matrix.c (the answer) --------------------------------------------
void lst_show(value_t v, int mode, expr_t *out);
void lst_ans(ev_mat_t const *m);             /* fills List Ans */

//--- For other packages and calc.c -----------------------------------------------
value_t lst_new(int n);                      /* n zeros (NULL obj and Memory ERROR past 999); elements: mat_of(v)->v[i] */
value_t lst_from(double const *d, int n);
value_t lst_none(void);                      /* "No Solution" */
bool lst_big(value_t const *v);              /* shown as "List Result" */
void lst_insert_ans(cursor_t *c);            /* "List Ans" */
/* The Ans window of a list (a column, as the OS shows it) or of a matrix */
void lst_window(value_t const *v);
