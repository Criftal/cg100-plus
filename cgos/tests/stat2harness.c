/* Reads one case a line and prints statdist.c's answers: for stat2math_test.py
   (gcc -DDM_IMPLEMENTATION is not needed: distmath.c is compiled in). */
#include "statdist.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static char *tok;
static double num(void)
{
    tok = strtok(NULL, " \n");
    return tok ? atof(tok) : 0;
}
static void nums(double *v, int n) { for(int i = 0; i < n; i++) v[i] = num(); }

static void out(char const *why, int n, double const *v)
{
    if(why) { printf("err %s\n", why); return; }
    printf("ok");
    for(int i = 0; i < n; i++) printf(" %.17g", v[i]);
    printf("\n");
}

static st_two_t two(void)
{
    st_two_t s;
    for(int i = 0; i < 2; i++) { s.mean[i] = num(); s.sx[i] = num(); s.n[i] = num(); s.sigma[i] = num(); }
    return s;
}

int main(void)
{
    static char line[1 << 16];
    static double x[2000], y[2000], f[2000], g[2000];
    while(fgets(line, sizeof line, stdin)) {
        char const *op = strtok(line, " \n");
        if(!op) continue;
        st_test_t t = { 0 };
        st_int_t v = { 0 };
        char const *why = NULL;
        double a[8];
#define T() do { double r[7] = { t.stat, t.p, t.df, t.sp, t.phat[0], t.phat[1], t.phat[2] }; out(why, 7, r); } while(0)
#define V() do { double r[6] = { v.lo, v.hi, v.df, v.sp, v.phat[0], v.phat[1] }; out(why, 6, r); } while(0)
        if(!strcmp(op, "z1")) { nums(a, 5); why = st_z1(a[0], a[1], a[2], a[3], (int)a[4], &t); T(); }
        else if(!strcmp(op, "z2")) { st_two_t s = two(); why = st_z2(&s, (int)num(), &t); T(); }
        else if(!strcmp(op, "p1")) { nums(a, 4); why = st_prop1(a[0], a[1], a[2], (int)a[3], &t); T(); }
        else if(!strcmp(op, "p2")) { nums(a, 5); why = st_prop2(a[0], a[1], a[2], a[3], (int)a[4], &t); T(); }
        else if(!strcmp(op, "t1")) { nums(a, 5); why = st_t1(a[0], a[1], a[2], a[3], (int)a[4], &t); T(); }
        else if(!strcmp(op, "t2")) { st_two_t s = two(); nums(a, 2); why = st_t2(&s, a[0] != 0, (int)a[1], &t); T(); }
        else if(!strcmp(op, "f2")) { st_two_t s = two(); why = st_f2(&s, (int)num(), &t); T(); }
        else if(!strcmp(op, "iz1")) { nums(a, 4); why = st_int_z1(a[0], a[1], a[2], a[3], &v); V(); }
        else if(!strcmp(op, "iz2")) { double c = num(); st_two_t s = two(); why = st_int_z2(c, &s, &v); V(); }
        else if(!strcmp(op, "ip1")) { nums(a, 3); why = st_int_prop1(a[0], a[1], a[2], &v); V(); }
        else if(!strcmp(op, "ip2")) { nums(a, 5); why = st_int_prop2(a[0], a[1], a[2], a[3], a[4], &v); V(); }
        else if(!strcmp(op, "it1")) { nums(a, 4); why = st_int_t1(a[0], a[1], a[2], a[3], &v); V(); }
        else if(!strcmp(op, "it2")) { double c = num(); st_two_t s = two(); why = st_int_t2(c, &s, num() != 0, &v); V(); }
        else if(!strcmp(op, "lr")) {
            int n = (int)num(), tail = (int)num();
            nums(x, n); nums(y, n); nums(f, n);
            st_linreg_t r = { 0 };
            why = st_linreg(n, x, y, f, tail, &r);
            double o[8] = { r.t, r.p, r.df, r.a, r.b, r.se, r.r, r.r2 };
            out(why, 8, o);
        }
        else if(!strcmp(op, "gof")) {
            int n = (int)num(); double df = num();
            nums(x, n); nums(y, n);
            why = st_gof(n, x, y, df, f, &t);
            static double o[2002];
            o[0] = t.stat; o[1] = t.p;
            for(int i = 0; i < n; i++) o[2 + i] = f[i];
            out(why, 2 + n, o);
        }
        else if(!strcmp(op, "tw")) {
            int r = (int)num(), c = (int)num();
            nums(x, r * c);
            why = st_twoway(r, c, x, y, &t);
            static double o[2003];
            o[0] = t.stat; o[1] = t.p; o[2] = t.df;
            for(int i = 0; i < r * c; i++) o[3 + i] = y[i];
            out(why, 3 + r * c, o);
        }
        else if(!strcmp(op, "an")) {
            int n = (int)num(), ways = (int)num();
            nums(x, n); if(ways == 2) nums(g, n); nums(y, n);
            st_anova_t r;
            why = st_anova(n, x, ways == 2 ? g : NULL, y, &r);
            double o[21];
            int k = 0;
            o[k++] = why ? 0 : r.rows;
            for(int i = 0; !why && i < r.rows; i++)
                for(int j = 0; j < 5; j++) o[k++] = r.v[i][j];
            out(why, k, o);
        }
        else if(!strcmp(op, "gm")) {
            gof_model_t m = { 0 };
            m.model = (int)num(); m.k = (int)num(); m.first = (int)num(); m.trials = num();
            m.param = num(); m.estimate = num() != 0; m.pool = num() != 0;
            nums(x, m.k);
            if(m.model == GM_RATIO) nums(y, m.k);
            m.ratio = y;
            static gof_fit_t r;
            why = st_gof_model(&m, x, &r);
            static double o[6 + 5 * GM_MAX];
            int k = 0;
            if(!why) {
                o[k++] = r.cells; o[k++] = r.param; o[k++] = r.df; o[k++] = r.chi2; o[k++] = r.p;
                for(int i = 0; i < r.cells; i++) {
                    o[k++] = r.from[i]; o[k++] = r.to[i]; o[k++] = r.obs[i]; o[k++] = r.exp[i]; o[k++] = r.cntrb[i];
                }
            }
            out(why, k, o);
        }
        else if(!strcmp(op, "q")) { nums(a, 4); double o = st_quantile((int)a[0], a[1], a[2], a[3]); out(NULL, 1, &o); }
        else printf("err unknown op\n");
        fflush(stdout);
    }
    return 0;
}
