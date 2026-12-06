/* CG100+: the exact binomial test (STH01). */
#pragma once
#include <stdbool.h>

#define BINOM_MAXN 2000

typedef struct {
    int x, n, tail;
    double alpha;
    double p;           /* the observed tail probability */
    double compare;     /* what p is compared with: alpha, or alpha/2 two-tailed */
    bool reject;
    int lo_c;           /* critical region X <= lo_c (-1: none) */
    double lo_sig, lo_next;     /* P(X <= lo_c), P(X <= lo_c + 1) */
    int hi_c;           /* critical region X >= hi_c (n + 1: none) */
    double hi_sig, hi_next;     /* P(X >= hi_c), P(X >= hi_c - 1) */
    double actual;      /* actual significance level */
} binom_result_t;

/* work: n + 1 doubles. 0 on bad input. */
int binom_test(int x, int n, double p0, double alpha, int tail, binom_result_t *r, double *work);

/* CG100+ (G9): a test's conclusion in the question's context, worded as AQA's mark schemes give
   the R1 mark: "Sufficient evidence at the 5% level to suggest that the mean ___ has increased".
   The verb comes from H1 (rel '<' decreased, '>' increased, else changed), the noun from the test
   (what); ___ is for the student to fill from the question. Never definite, never "accept H1". */
enum { TC_MEAN, TC_PROP, TC_CORR };
#define TC_MAX 128
void test_conclusion(char *out, int size, bool reject, int what, char rel, double level);
/* t cut at spaces into lines of at most w characters (ASCII: a byte is a character); returns how many */
#define TC_W 72
int test_lines(char const *t, int w, char (*out)[TC_W], int max);
