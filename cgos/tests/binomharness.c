#include "binomtest.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv)
{
    static double w[BINOM_MAXN + 1];
    binom_result_t r;
    int x = atoi(argv[1]), n = atoi(argv[2]), t = atoi(argv[5]);
    if(!binom_test(x, n, atof(argv[3]), atof(argv[4]), t, &r, w)) { puts("ERR"); return 0; }
    printf("%.10f %d %d %.10f %.10f %.10f %.10f %.10f %d\n", r.p, r.lo_c, r.hi_c, r.lo_sig, r.lo_next, r.hi_sig, r.hi_next, r.actual, r.reject);
    return 0;
}
