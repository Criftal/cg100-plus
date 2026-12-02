/* CG100+: the statistics behind Statistics' Hypothesis Tests and Confidence
   Intervals (package S2). Pure maths: no screen, no lists, so the PC harness
   (tests/stat2harness.c) checks every number against scipy. */
#pragma once
#include <stdbool.h>

/* the alternative hypothesis */
enum { ST_NE, ST_LT, ST_GT };

/* Which statistic: its distribution and degrees of freedom */
enum { SD_Z, SD_T, SD_CHI2, SD_F };

/* the p-value of statistic s (two-tailed: twice the smaller tail) */
double st_pvalue(int dist, double df1, double df2, double s, int tail);
/* the density (for the test graphs) and the x with probability q below it */
double st_density(int dist, double df1, double df2, double x);
double st_quantile(int dist, double df1, double df2, double q);

/* One or two samples' summaries (index 0 and 1) */
typedef struct { double mean[2], sx[2], n[2], sigma[2]; } st_two_t;

typedef struct {
    double stat, p, df;
    double sp;              /* pooled sx */
    double phat[3];         /* p1, p2, pooled */
} st_test_t;

typedef struct { double lo, hi, df, sp, phat[2]; } st_int_t;

/* Each returns NULL, or the OS's error: "Out of Domain", "Math ERROR" */
char const *st_z1(double mu0, double sigma, double mean, double n, int tail, st_test_t *r);
char const *st_z2(st_two_t const *s, int tail, st_test_t *r);
char const *st_prop1(double p0, double x, double n, int tail, st_test_t *r);
char const *st_prop2(double x1, double n1, double x2, double n2, int tail, st_test_t *r);
char const *st_t1(double mu0, double mean, double sx, double n, int tail, st_test_t *r);
char const *st_t2(st_two_t const *s, bool pooled, int tail, st_test_t *r);
char const *st_f2(st_two_t const *s, int tail, st_test_t *r);

char const *st_int_z1(double c, double sigma, double mean, double n, st_int_t *r);
char const *st_int_z2(double c, st_two_t const *s, st_int_t *r);
char const *st_int_prop1(double c, double x, double n, st_int_t *r);
char const *st_int_prop2(double c, double x1, double n1, double x2, double n2, st_int_t *r);
char const *st_int_t1(double c, double mean, double sx, double n, st_int_t *r);
char const *st_int_t2(double c, st_two_t const *s, bool pooled, st_int_t *r);

/* Linear regression t: y = a + bx over n rows with frequencies f */
typedef struct { double t, p, df, a, b, se, r, r2; } st_linreg_t;
char const *st_linreg(int n, double const *x, double const *y, double const *f, int tail,
                      st_linreg_t *r);

/* Chi-squared goodness of fit; cntrb (may be NULL) gets each (O-E)^2/E */
char const *st_gof(int n, double const *obs, double const *exp, double df, double *cntrb,
                   st_test_t *r);
/* Chi-squared two-way: obs and exp are rows x cols, row by row */
char const *st_twoway(int rows, int cols, double const *obs, double *exp, st_test_t *r);

/* ANOVA table: rows A, ERR (one-way) or A, B, AB, ERR (two-way; no AB with
   one value in each cell). Columns df, ss, ms, F, P. */
typedef struct {
    int rows;
    char kind[4];           /* 'A', 'B', 'X' (A x B), 'E' */
    double v[4][5];
} st_anova_t;
/* a, b: the factor levels of each of the n values (b NULL: one-way) */
char const *st_anova(int n, double const *a, double const *b, double const *y, st_anova_t *r);

/* CG100+ (the "Expected: Model" extra): expected counts for obs[0..k-1] */
enum { GM_UNIFORM, GM_BINOMIAL, GM_POISSON, GM_RATIO };
#define GM_MAX 60
typedef struct {
    int model;
    int k;                  /* cells given */
    int first;              /* Binomial, Poisson: the x of the first cell */
    double trials;          /* Binomial's n */
    double param;           /* p or lambda */
    bool estimate;          /* ... from the data instead */
    bool pool;              /* join cells until every expected count is 5 or more */
    double const *ratio;    /* GM_RATIO: k parts */
} gof_model_t;
typedef struct {
    int cells;              /* after pooling */
    int from[GM_MAX], to[GM_MAX];   /* the given cells (0-based) in each */
    double obs[GM_MAX], exp[GM_MAX], cntrb[GM_MAX];
    double param;           /* p or lambda used */
    double total, df, chi2, p;
    bool pooled;            /* some cells were joined */
    bool small;             /* an expected count under 5 is left */
} gof_fit_t;
char const *st_gof_model(gof_model_t const *m, double const *obs, gof_fit_t *r);
