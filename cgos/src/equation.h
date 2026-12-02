/* CG100+: the Equation app's maths (eqroots.c). Roots and solutions are kept
   exact (rationals, and k sqrt(s) from quadratic factors) when the
   coefficients are rational; otherwise they are doubles. No gint here, so it
   also builds in the host harness. */
#ifndef EQUATION_H
#define EQUATION_H

#include "eval.h"

#define EQ_MAXDEG 6
#define EQ_MAXVAR 6

typedef struct {
    value_t re;             /* real part */
    value_t im;             /* imaginary part (0 for a real root) */
    int mult;               /* how many times the root occurs */
} eqroot_t;

typedef struct {
    int n;                  /* distinct roots */
    eqroot_t r[EQ_MAXDEG];
    bool has_disc;          /* quadratic: b^2 - 4ac */
    value_t disc;
} eqpoly_t;

enum { EQ_OK, EQ_MATH, EQ_NONE, EQ_INFINITE };

/* c[0] x^deg + ... + c[deg] = 0. Real roots first (largest first), then
   the complex pairs, +i before -i. EQ_MATH: c[0] is 0, or overflow. */
int eq_poly(value_t const *c, int deg, eqpoly_t *out);

/* n equations in n unknowns: m[i][0..n-1] x = m[i][n]. EQ_NONE: no
   solution; EQ_INFINITE: infinitely many. */
int eq_linear(value_t const m[][EQ_MAXVAR + 1], int n, value_t *x);

/* helpers for the display and the tests */
value_t eq_number(double d);                        /* inexact */
value_t eq_rational(long long p, long long q);

#endif
