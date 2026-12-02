/* CG100+: the Num Ineq app (numineq.c). The solution set is worked out
   separately from the drawing, so tests/numineqtest.py can check it as text
   (SIM_APP=numineq with SIM_NUMINEQ set, see the end of numineq.c). */
#ifndef NUMINEQ_H
#define NUMINEQ_H

#include "equation.h"

#define NI_MAXDEG 4

enum { NI_GT, NI_LT, NI_GE, NI_LE };                /* the Type list's order */
enum { NI_LIST, NI_NONE, NI_ALL, NI_MATH };         /* what ni_solve found */

typedef struct {
    int kind;                       /* NI_* */
    int n;                          /* the ends listed, X1 ascending */
    value_t x[NI_MAXDEG];
    char text[96];                  /* "X<X1, X2<X" in OS character codes */
} ni_result_t;

/* c[0] X^deg + ... + c[deg]  rel  0. NI_MATH: c[0] is 0, or overflow. */
int ni_solve(value_t const *c, int deg, int rel, ni_result_t *out);

#endif
