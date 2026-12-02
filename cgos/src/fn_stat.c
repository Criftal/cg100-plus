/* CG100+ (ST3): the statistics result variables in the evaluator (evx_stat).

   The Catalog's Variable Data > Statistics types each as one token; its ASCII
   is "(@S<name>())" (stat_token_ascii, asked by catalog.c like
   dist_token_ascii), a function of no arguments registered here. Statistics
   sets the values after Calculate Summary Statistics (1-Variable, 2-Variable,
   a regression), keeps them in CG100P.VAR (record VA_APP_STATV) when it is
   left, and any app reads them back from there after a restart. A variable
   no calculation has set is 0 (NOT VERIFIED on the real OS). Mod is the first
   mode. */
#include "eval.h"
#include "fn_stat.h"
#include "vars.h"

#include <string.h>

double stat_vars[SV_COUNT];
static bool loaded;             /* read from CG100P.VAR once, or set since */
#define STATV_STATE 1

static void stat_vars_load(void)
{
    if(loaded) return;
    loaded = true;
    vread_t r;
    if(!vr_begin(&r, VA_APP_STATV, STATV_STATE)) return;
    double v[SV_COUNT];
    int n = vr_u8(&r);
    if(n != SV_COUNT) return;
    for(int i = 0; i < SV_COUNT; i++) v[i] = vr_d(&r);
    if(!vr_done(&r)) return;
    memcpy(stat_vars, v, sizeof v);
}

void stat_vars_pack(void)
{
    stat_vars_load();
    vpack_t w;
    vp_begin(&w, STATV_STATE);
    vp_u8(&w, SV_COUNT);
    for(int i = 0; i < SV_COUNT; i++) vp_d(&w, stat_vars[i]);
    vp_end(&w, VA_APP_STATV);
}

void stat_vars_one(sm_one_t const *x)
{
    stat_vars_load();
    double *v = stat_vars;
    v[SV_XM] = x->mean; v[SV_SGX] = x->sd; v[SV_SX] = x->ssd; v[SV_N] = x->count;
    v[SV_SUMX] = x->sum; v[SV_SUMX2] = x->sum2; v[SV_MINX] = x->min; v[SV_MAXX] = x->max;
    v[SV_Q1] = x->q1; v[SV_MED] = x->med; v[SV_Q3] = x->q3;
    v[SV_MOD] = x->nmode > 0 ? x->mode[0] : 0;
}

void stat_vars_two(sm_one_t const *x, sm_one_t const *y, double sumxy)
{
    stat_vars_load();
    double *v = stat_vars;
    v[SV_XM] = x->mean; v[SV_SGX] = x->sd; v[SV_SX] = x->ssd; v[SV_N] = x->count;
    v[SV_SUMX] = x->sum; v[SV_SUMX2] = x->sum2; v[SV_MINX] = x->min; v[SV_MAXX] = x->max;
    v[SV_YM] = y->mean; v[SV_SGY] = y->sd; v[SV_SY] = y->ssd;
    v[SV_SUMY] = y->sum; v[SV_SUMY2] = y->sum2; v[SV_MINY] = y->min; v[SV_MAXY] = y->max;
    v[SV_SUMXY] = sumxy;
}

void stat_vars_reg(sm_reg_t const *r, int type)
{
    (void)type;
    stat_vars_load();
    double *v = stat_vars;
    v[SV_A] = r->a; v[SV_B] = r->b; v[SV_C] = r->c; v[SV_D] = r->d; v[SV_E] = r->e;
    v[SV_R] = r->r; v[SV_R2] = r->r2; v[SV_MSE] = r->mse;
}

static value_t sv(int i) { stat_vars_load(); return ev_real(stat_vars[i]); }
#define V(i) static value_t sv##i(value_t const *a, int n) { (void)a; (void)n; return sv(i); }
V(0) V(1) V(2) V(3) V(4) V(5) V(6) V(7) V(8) V(9) V(10) V(11) V(12) V(13)
V(14) V(15) V(16) V(17) V(18) V(19) V(20) V(21) V(22) V(23) V(24) V(25) V(26) V(27)
#define VAR(casio, name, i) { casio, "@S" name "(", "(@S" name "())", sv##i }
static struct { char casio[16]; char name[10]; char call[13]; ev_fn_t fn; } const vars[SV_COUNT] = {
    VAR("\xc2", "xm", 0), VAR("\xe6\x51x", "sgx", 1), VAR("sx", "sx", 2), VAR("n (Statistics)", "n", 3),
    VAR("\xe5\x51x", "Sx", 4), VAR("\xe5\x51x\xe5\xc2", "Sx2", 5), VAR("minX", "minX", 6), VAR("maxX", "maxX", 7),
    VAR("\xc3", "ym", 8), VAR("\xe5\x51y", "Sy", 9), VAR("\xe5\x51y\xe5\xc2", "Sy2", 10), VAR("\xe5\x51xy", "Sxy", 11),
    VAR("\xe6\x51y", "sgy", 12), VAR("sy", "sy", 13), VAR("minY", "minY", 14), VAR("maxY", "maxY", 15),
    VAR("a (Regression)", "a", 16), VAR("b (Regression)", "b", 17), VAR("c (Regression)", "c", 18),
    VAR("d (Regression)", "d", 19), VAR("e (Regression)", "e", 20), VAR("r (Regression)", "r", 21), VAR("r\xe5\xc2", "r2", 22), VAR("MSe", "MSe", 23),
    VAR("Q\xe5\xd1", "Q1", 24), VAR("Med", "Med", 25), VAR("Q\xe5\xd3", "Q3", 26), VAR("Mod", "Mod", 27),
};

void evx_stat(void)
{
    for(int i = 0; i < SV_COUNT; i++) ev_register(vars[i].name, 0, 0, vars[i].fn);
}

/* casio: the Catalog item's whole label ("a (Regression)", "n (Statistics)":
   not Recursion's "n (Recursion)") */
char const *stat_token_ascii(char const *casio)
{
    for(int i = 0; i < SV_COUNT; i++)
        if(!strcmp(casio, vars[i].casio)) return vars[i].call;
    return NULL;
}
