/* Host harness for eqroots.c (driven by eqroots_test.py). Reads lines:
     P deg c0 ... cdeg            polynomial
     L n  a11 ... a1n b1 ... bn   linear system, row by row
   Coefficients are doubles (taken as typed decimals). Prints the results. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "equation.h"

static value_t coef(double d)
{
    if(d == floor(d) && fabs(d) < 1e15) return eq_rational((long long)d, 1);
    return eq_number(d);
}

static void show(value_t v)
{
    printf(" %.17g %d", v.d, v.exact);
    if(v.exact) {
        printf(" %d", v.n);
        for(int i = 0; i < v.n; i++)
            printf(" %lld %lld %d", (long long)v.t[i].p, (long long)v.t[i].q, (int)v.t[i].s);
    }
}

int main(void)
{
    char kind;
    int n;
    while(scanf(" %c %d", &kind, &n) == 2) {
        if(kind == 'P') {
            value_t c[EQ_MAXDEG + 1];
            for(int i = 0; i <= n; i++) { double d; if(scanf("%lf", &d) != 1) return 1; c[i] = coef(d); }
            eqpoly_t r;
            int rc = eq_poly(c, n, &r);
            printf("%d %d", rc, rc ? 0 : r.n);
            if(!rc) for(int i = 0; i < r.n; i++) { printf(" %d", r.r[i].mult); show(r.r[i].re); show(r.r[i].im); }
            if(!rc && r.has_disc) show(r.disc);
            printf("\n");
        }
        else {
            value_t m[EQ_MAXVAR][EQ_MAXVAR + 1], x[EQ_MAXVAR];
            for(int i = 0; i < n; i++)
                for(int j = 0; j <= n; j++) { double d; if(scanf("%lf", &d) != 1) return 1; m[i][j] = coef(d); }
            int rc = eq_linear((value_t const (*)[EQ_MAXVAR + 1])m, n, x);
            printf("%d", rc);
            if(!rc) for(int i = 0; i < n; i++) show(x[i]);
            printf("\n");
        }
    }
    return 0;
}
