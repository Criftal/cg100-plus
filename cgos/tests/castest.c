/* Host harness for cas.c: one command per line on stdin.
     parse E | expand E | diff E   (d/dx)   | zero E (expand, then "ZERO" if it is exactly 0)
   Output: "OK <text>" (Python/SymPy syntax) or "ERR <code>". */
#include "cas.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static void show_work(void)
{
    static char t[4096];
    if(!getenv("CAS_WORK")) return;
    for(int i = 0; i < cas_work_n(); i++) {
        t[0] = 0;
        if(cas_work_expr(i)) cas_text(cas_work_expr(i), t, sizeof t);
        fprintf(stderr, "    | %s %s\n", cas_work_label(i), t);
    }
}
int main(void)
{
    static char in[4096], out[16384];
    while(fgets(in, sizeof in, stdin)) {
        in[strcspn(in, "\r\n")] = 0;
        char *sp = strchr(in, ' ');
        if(!sp) { puts("ERR 9"); continue; }
        *sp++ = 0;
        cas_reset();
        cas_work_reset();
        if(!strcmp(in, "simult")) {                  /* simult E;E[;E] */
            cx e[3]; int n = 0, st; char *p = sp, *q;
            while(n < 3 && p) { q = strchr(p, ';'); if(q) *q = 0; e[n++] = cas_parse(p); p = q ? q + 1 : NULL; }
            cx r = cas_simult(e, n, &st);
            if(!r || cas_error) { printf("ERR %d\n", cas_error); continue; }
            if(st) { printf("OK STATUS %d\n", st); continue; }
            cas_text(r, out, sizeof out); printf("OK %s\n", out); fflush(stdout); show_work(); continue;
        }
        if(!strcmp(in, "tool")) {       /* tool NAME;arg;arg... */
            cx e[8] = { 0 }; int n = 0; char *p = sp, *q, *name = sp;
            q = strchr(p, ';'); if(!q) { puts("ERR 9"); continue; } *q = 0; p = q + 1;
            while(n < 8 && p) { q = strchr(p, ';'); if(q) *q = 0; e[n++] = cas_parse(p); p = q ? q + 1 : NULL; }
            cx r = 0; double w = 0; int64_t k = 5;
            if(!strcmp(name, "compsq")) r = cas_compsq(e[0], S_X);
            else if(!strcmp(name, "polydiv")) r = cas_polydiv(e[0], e[1], S_X);
            else if(!strcmp(name, "sum")) r = cas_sumseries(e[0], S_R, e[1], e[2]);
            else if(!strcmp(name, "newton")) { if(n > 2) c_integer(e[2], &k); r = cas_newton(e[0], S_X, e[1], (int)k, 1); }
            else if(!strcmp(name, "trap")) { c_integer(e[3], &k); r = cas_trap(e[0], S_X, e[1], e[2], (int)k); }
            else if(!strcmp(name, "implicit")) r = cas_implicit(e[0], S_X, 24);
            else if(!strcmp(name, "param")) r = cas_paramdiff(e[0], e[1], 19);
            else if(!strcmp(name, "limit")) r = cas_limit(e[0], S_X, e[1]);
            else if(!strcmp(name, "inverse")) r = cas_inverse(e[0], S_X);
            else if(!strcmp(name, "texpand")) r = cas_trigexpand(e[0]);
            else if(!strcmp(name, "rational")) r = cas_rationalise(e[0]);
            else if(!strcmp(name, "logs")) r = cas_logcombine(e[0]);
            else if(!strcmp(name, "stat")) r = cas_statpts(e[0], S_X);
            else if(!strcmp(name, "leastn")) r = cas_leastn(e[0], e[1]);
            else if(!strcmp(name, "vtri")) r = cas_vtri(e[0], e[1], e[2]);
            else if(!strcmp(name, "linmodel")) { int64_t k = 1; c_integer(e[0], &k); r = cas_linmodel((int)k, e[1], e[2]); }
            else if(!strcmp(name, "rth")) r = cas_rth(e[0], e[1], e[2]);
            else if(!strcmp(name, "circle")) r = cas_circle(e[0]);
            else if(!strcmp(name, "circle3")) r = cas_circle3(e[0], e[1], e[2]);
            else if(!strcmp(name, "transf")) { printf("OK TRANSF %d\n", cas_transf(e[0], e[1], S_X)); continue; }
            else if(!strcmp(name, "fixedpt")) r = cas_fixedpt(e[0], S_X, e[1], 6, 1);
            else if(!strcmp(name, "zsolve")) r = cas_zsolve(e[0]);
            else if(!strcmp(name, "pcart")) r = cas_pcart(e[0], e[1], 19);
            else if(!strcmp(name, "parea")) r = cas_parea(e[0], e[1], 19, e[2], e[3]);
            else if(!strcmp(name, "vangle")) r = cas_vangle(e[0], e[1]);
            else if(!strcmp(name, "vmeet")) { int k; r = cas_vmeet(e[0], e[1], e[2], e[3], &k); if(r && k) { printf("OK KIND %d\n", k); continue; } }
            else if(!strcmp(name, "vplane")) r = cas_vplane(e[0], e[1], e[2]);
            else if(!strcmp(name, "vdist")) r = cas_vdist(e[0], e[1], e[2]);
            else if(!strcmp(name, "mdet")) r = cas_mdet(e[0]);
            else if(!strcmp(name, "minv")) r = cas_minv(e[0]);
            else if(!strcmp(name, "dtable")) r = cas_dtable(e[0], e[1]);
            else if(!strcmp(name, "cpdf")) r = cas_cpdf(e[0], S_X, e[1], e[2]);
            else if(!strcmp(name, "range")) r = cas_fnrange(e[0], S_X, e[1], e[2]);
            else if(!strcmp(name, "firstp")) r = cas_firstp(e[0], S_X);
            else if(!strcmp(name, "fthm")) { cx rem; printf("OK FTHM %d\n", cas_factorthm(e[0], S_X, e[1], &rem)); continue; }
            else if(!strcmp(name, "induct")) { printf("OK INDUCT %d\n", cas_induct(e[0], cas_main_symbol(e[0]), e[1], cas_main_symbol(e[1]))); continue; }
            else if(!strcmp(name, "cis")) r = cas_cis(e[0], 10, e[1], n > 2 ? e[2] : c_sym(S_INF), 0);
            else if(!strcmp(name, "cisbin")) r = cas_cis(e[0], 10, c_int(0), e[1], 1);
            else if(!strcmp(name, "seriesx")) { k = 3; if(n > 1) c_integer(e[1], &k); r = cas_seriesx(e[0], S_X, (int)k, n > 2 ? e[2] : 0); }
            else if(!strcmp(name, "binterm")) r = cas_binterm(e[0], S_X, e[1]);
            else if(!strcmp(name, "dsolvex")) r = cas_dsolvex(e[0], e[1], e[2], e[3], S_X, 24, e + 4, n - 4);
            else if(!strcmp(name, "dsolvesys")) r = cas_dsolvesys(e[0], e[1], e[2], e[3], n > 5 ? e[4] : 0, n > 5 ? e[5] : 0);
            else if(!strcmp(name, "rootpat")) r = cas_rootpat(e[0], S_X, e[1], n > 2 ? e[2] : 0);
            else if(!strcmp(name, "k2")) { int64_t w = 0; bool ind; c_integer(e[0], &w); r = cas_k2((int)w, e + 1, n - 1, &ind); }   /* k2;number;args */
            else if(!strcmp(name, "solvem")) r = cas_solve_more(e[0], S_X);
            else if(!strcmp(name, "show")) { double w; printf("OK SHOW %d\n", cas_showthat(e[0], e[1], S_X, &w)); continue; }
            else if(!strcmp(name, "sign")) { double fa, fb; bool j; int v = cas_signchange(e[0], S_X, e[1], e[2], &fa, &fb, &j); printf("OK SIGN %d %.6f %.6f %d\n", v, fa, fb, (int)j); continue; }
            else if(!strcmp(name, "verify")) { int v = cas_verify(e[0], e[1], S_X, &w); printf("OK VERIFY %d\n", v); continue; }
            if(!r || cas_error) { printf("ERR %d\n", cas_error); continue; }
            cas_text(r, out, sizeof out); printf("OK %s\n", out); fflush(stdout); show_work(); continue;
        }
        if(!strcmp(in, "dsolve") || !strcmp(in, "dsolve2") || !strcmp(in, "dsolvec")) {   /* fields split by ; */
            cx e[6] = { 0 }; int n = 0; char *p = sp, *q;
            while(n < 6 && p) { q = strchr(p, ';'); if(q) *q = 0; e[n++] = cas_parse(p); p = q ? q + 1 : NULL; }
            cx r = !strcmp(in, "dsolve") ? cas_dsolve(e[0], S_X, 24, 0, 0)
                 : !strcmp(in, "dsolvec") ? cas_dsolve(e[0], S_X, 24, e[1], e[2])
                 : cas_dsolve2(e[0], e[1], e[2], n > 3 ? e[3] : 0, S_X, 24, n > 5 ? e[4] : 0, n > 5 ? e[5] : 0);
            if(!r || cas_error) { printf("ERR %d\n", cas_error); continue; }
            cas_text(r, out, sizeof out); printf("OK %s\n", out); fflush(stdout); show_work(); continue;
        }
        cx a = cas_parse(sp);
        if(a && !strcmp(in, "expand")) a = cas_expand(a);
        if(a && !strcmp(in, "diff")) a = cas_diff(a, S_X);
        if(a && !strcmp(in, "zero")) a = cas_simplify(a);
        if(a && !strcmp(in, "simplify")) a = cas_simplify(a);
        if(a && !strcmp(in, "factor")) a = cas_factor(a);
        if(a && !strcmp(in, "integrate")) a = cas_integrate(a, S_X);
        if(a && !strcmp(in, "partfrac")) a = cas_partfrac(a, S_X);
        if(a && !strcmp(in, "series")) a = cas_series(a, S_X, 4);
        if(a && !strcmp(in, "rformrad")) a = cas_rform(a, S_X, 0, c_sym(S_PI));
        if(a && !strcmp(in, "rformdeg")) a = cas_rform(a, S_X, 0, c_int(180));
        if(a && !strcmp(in, "binomial")) { cx v; a = cas_binomial(a, S_X, 3, &v); if(a && v) a = c_list((cx[]){ a, v }, 2); }
        if(a && !strcmp(in, "trigrad")) a = cas_trigsolve(a, S_X, c_int(0), c_mul(c_int(2), c_sym(S_PI)), c_sym(S_PI));
        if(a && !strcmp(in, "trigdeg")) a = cas_trigsolve(a, S_X, c_int(0), c_int(360), c_int(180));
        if(a && !strcmp(in, "ineq")) { bool all; a = cas_solve_ineq(a, S_X, &all); if(a && all) { puts("OK ALL"); continue; } }
        if(a && !strcmp(in, "solve")) a = cas_solve(a, cas_main_symbol(a));
        if(!a || cas_error) { printf("ERR %d\n", cas_error); continue; }
        cas_text(a, out, sizeof out);
        printf("OK %s\n", out); fflush(stdout); show_work();
    }
    return 0;
}
