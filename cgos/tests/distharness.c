/* disttest.py: runs distmath.h over distvalues.txt (see distvalues.py) */
#include <stdio.h>
#include <stdlib.h>
#define DM_IMPLEMENTATION
#include "../src/distmath.h"

static bool near(double got, double want, double rel)
{
    return fabs(got - want) <= rel * fabs(want) + (want == 0 ? 1e-12 : 0);
}

int main(void)
{
    char line[256];
    int good = 0, n = 0;
    while(fgets(line, sizeof line, stdin)) {
        int d, tail, code;
        double a, b, c, x1, x2, p, want, got = 0;
        bool ok = false;
        if(sscanf(line, "p %d %d %lf %lf %lf %lf %lf %lf", &d, &tail, &a, &b, &c, &x1, &x2, &want) == 8) {
            dist_t D = { d, a, b, c };
            got = dm_prob(&D, tail, x1, x2);
            /* the screens show 10 digits */
            ok = dm_valid(&D) && near(got, want, 5e-11);
        }
        else if(sscanf(line, "i %d %d %lf %lf %lf %lf %lf", &d, &tail, &a, &b, &c, &p, &want) == 7) {
            dist_t D = { d, a, b, c };
            ok = dm_inverse(&D, tail, p, &got) && near(got, want, 1e-9);
        }
        else if(sscanf(line, "c %lf %lf %lf %lf", &a, &b, &p, &want) == 4) {
            dist_t D = { D_NORMAL, a, b, 0 };
            ok = dm_central(&D, p, &got) && near(got, want, 1e-9);
        }
        else if(sscanf(line, "d %d %lf %lf %lf %d", &d, &a, &b, &c, &code) == 5) {
            dist_t D = { d, a, b, c };
            got = dm_domain(&D);
            want = code;
            ok = got == code;
        }
        else continue;
        n++;
        good += ok;
        if(!ok) printf("value wrong: got %.17g for %s", got, line);
    }
    printf("%d %d\n", good, n);
    return 0;
}
