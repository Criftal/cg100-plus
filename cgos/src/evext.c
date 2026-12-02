/* The evaluator's extension packages. Each one is a file that defines its
   evx_<name>() and registers its functions and operators there (eval.h). A
   package that is not built yet is an empty weak function here, so adding a
   package is one new file; a NEW package name needs one line in each list. */
#include "eval.h"

#define PKG(fn) __attribute__((weak)) void fn(void) {}
PKG(evx_prob)       /* nPr, nCr, Ran#, RanInt#, factorial extras   (Catalog: Probability) */
PKG(evx_numeric)    /* MOD, GCD/LCM extras, Int division, Rmdr, SolveN, FMin, FMax (Numeric Calc) */
PKG(evx_dist)       /* NormPD ... InvPoissonCD                    (Catalog: Distribution) */
PKG(evx_cplx)       /* Abs, Arg, Conjg, ReP, ImP, polar mark       (Complex Number) */
void evx_vecmat(void);  /* matrix.c: vectors and matrices */
void evx_list(void);    /* fn_list.c: lists and the Catalog's Statistics functions */
PKG(evx_units)      /* unit conversions and engineering symbols */
PKG(evx_logic)      /* relations, And, Or, Xor, Not */
PKG(evx_stat)       /* regression and statistics variables */
PKG(evx_cas)        /* symbolic algebra */
PKG(evx_extra)      /* anything else */
PKG(evx_fnmem)      /* GT4: y1(2), the function memories (fn_fnmem.c) */

void ev_init(void)
{
    evx_prob(); evx_numeric(); evx_dist(); evx_cplx(); evx_vecmat(); evx_list();
    evx_units(); evx_logic(); evx_stat(); evx_cas(); evx_extra(); evx_fnmem();
}
