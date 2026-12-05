/* CG100+: the evaluator packages for probability, numeric and analysis
   functions (fn_prob.c, fn_num.c, fn_solve.c) and what they share */
#ifndef FN_PREP_H
#define FN_PREP_H

#include "eval.h"

/* eval.c reads an operator that starts with a letter as a variable (17Rmdr7),
   and hands a registered function values, not its expression text. This
   rewrites those forms in m2_to_ascii's output (fn_solve.c); the names it
   makes start with a backquote, which nothing can type. */
void fn_prep(char *ascii, int size);
char const *fn_slot_text(int i);      /* PERF2: the text fn_prep put aside as number i, or NULL */

/* The OS's own text for one of these packages' errors, or NULL */
char const *fn_error_name(char const *reason);
extern char const fn_why_integer[], fn_why_relation[], fn_why_range[],
    fn_why_solve[], fn_why_none[], fn_why_list[];

/* A real whole number with |n| < 1e10, else the error is raised */
bool fn_int(value_t v, int64_t *n);
/* A real number, else the error is raised */
bool fn_real(value_t v);
/* v as a fraction (denominator to 10000) when it is one within tol */
value_t fn_snap(double v, double tol);

#endif
