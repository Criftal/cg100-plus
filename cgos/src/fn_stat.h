/* CG100+ (ST3): the statistics result variables (Catalog > Variable Data >
   Statistics) for Calculate and the other apps: Statistics sets them after a
   calculation, fn_stat.c registers them with the evaluator and keeps them in
   CG100P.VAR (record VA_APP_STATV) */
#ifndef FN_STAT_H
#define FN_STAT_H

#include "statmath.h"

enum { SV_XM, SV_SGX, SV_SX, SV_N, SV_SUMX, SV_SUMX2, SV_MINX, SV_MAXX,
       SV_YM, SV_SUMY, SV_SUMY2, SV_SUMXY, SV_SGY, SV_SY, SV_MINY, SV_MAXY,
       SV_A, SV_B, SV_C, SV_D, SV_E, SV_R, SV_R2, SV_MSE, SV_Q1, SV_MED, SV_Q3, SV_MOD,
       SV_COUNT };
extern double stat_vars[SV_COUNT];

/* After a calculation in Statistics */
void stat_vars_one(sm_one_t const *x);
void stat_vars_two(sm_one_t const *x, sm_one_t const *y, double sumxy);
void stat_vars_reg(sm_reg_t const *r, int type);

/* The Catalog item's label of a variable ("\xc2", "minX", "a (Regression)") as
   the evaluator's ASCII ("(@Sxm())"), else NULL (catalog.c asks) */
char const *stat_token_ascii(char const *casio);

void stat_vars_pack(void);      /* stat.c's SAVE1 hook */

#endif
