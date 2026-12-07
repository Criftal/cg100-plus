/* CG100+: the exact binomial test (STH01) and the test conclusion (STH02).
   X ~ B(n, p0), observed x, level alpha, tail -1 (H1: p < p0), 1 (p > p0),
   2 (p != p0: each tail alpha/2, the A-level way). Probabilities summed from
   the mass function built by its ratio (no factorials), in doubles. */
#include "binomtest.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static double pmf_all(int n, double p, double *out)    /* out[0..n]; returns their sum */
{
    if(p <= 0 || p >= 1) {
        for(int k = 0; k <= n; k++) out[k] = 0;
        out[p <= 0 ? 0 : n] = 1;
        return 1;
    }
    /* start at the mode and go both ways, so nothing underflows early */
    int m = (int)((n + 1) * p);
    if(m > n) m = n;
    out[m] = 1;
    for(int k = m; k < n; k++) out[k + 1] = out[k] * (double)(n - k) / (k + 1) * p / (1 - p);
    for(int k = m; k > 0; k--) out[k - 1] = out[k] * (double)k / (n - k + 1) * (1 - p) / p;
    double s = 0;
    for(int k = 0; k <= n; k++) s += out[k];
    for(int k = 0; k <= n; k++) out[k] /= s;
    return 1;
}

int binom_test(int x, int n, double p0, double alpha, int tail, binom_result_t *r, double *work)
{
    if(n < 1 || n > BINOM_MAXN || x < 0 || x > n || p0 < 0 || p0 > 1 || alpha <= 0 || alpha >= 1) return 0;
    pmf_all(n, p0, work);
    double a = tail == 2 ? alpha / 2 : alpha;
    double le = 0;                       /* P(X <= k) */
    r->lo_c = -1; r->lo_sig = 0; r->lo_next = 0;
    r->hi_c = n + 1; r->hi_sig = 0; r->hi_next = 0;
    for(int k = 0; k <= n; k++) {
        le += work[k];
        if(le <= a + 1e-15) { r->lo_c = k; r->lo_sig = le; }
        else { r->lo_next = le; break; }
    }
    double ge = 0;                       /* P(X >= k) */
    for(int k = n; k >= 0; k--) {
        ge += work[k];
        if(ge <= a + 1e-15) { r->hi_c = k; r->hi_sig = ge; }
        else { r->hi_next = ge; break; }
    }
    double px_le = 0, px_ge = 0;
    for(int k = 0; k <= x; k++) px_le += work[k];
    for(int k = x; k <= n; k++) px_ge += work[k];
    r->tail = tail;
    r->x = x; r->n = n;
    r->alpha = alpha;
    if(tail == -1) r->p = px_le;
    else if(tail == 1) r->p = px_ge;
    else r->p = (x < n * p0) ? px_le : px_ge;       /* compared with alpha/2 */
    r->compare = a;
    r->reject = r->p <= a + 1e-15;
    r->actual = tail == -1 ? r->lo_sig : tail == 1 ? r->hi_sig : r->lo_sig + r->hi_sig;
    if(tail == -1) r->hi_c = n + 1;
    if(tail == 1) r->lo_c = -1;
    return 1;
}

void test_conclusion(char *out, int size, bool reject, int what, char rel, double level)
{
    static char const *const verb[3] = { "changed", "decreased", "increased" };
    int v = rel == '<' ? 1 : rel == '>' ? 2 : 0;
    char pc[16];
    snprintf(pc, sizeof pc, "%.6g", level * 100);
    int k = snprintf(out, size, "%s evidence at the %s%% level to suggest ", reject ? "Sufficient" : "Insufficient", pc);
    if(k < 0 || k >= size) return;
    if(what == TC_CORR)         /* AQA's pmcc test: no "has", the correlation is the claim */
        snprintf(out + k, size - k, "a %scorrelation between ___ and ___", v == 1 ? "negative " : v == 2 ? "positive " : "");
    else snprintf(out + k, size - k, "that the %s ___ has %s", what == TC_PROP ? "proportion of" : "mean", verb[v]);
}

int test_lines(char const *t, int w, char (*out)[TC_W], int max)
{
    int n = 0;
    if(w >= TC_W) w = TC_W - 1;
    while(n < max) {
        while(*t == ' ') t++;
        if(!*t) break;
        int cut = (int)strlen(t);
        if(cut > w) {
            cut = w;
            while(cut > 0 && t[cut] != ' ') cut--;
            if(!cut) cut = w;           /* one word longer than a line: cut it */
        }
        memcpy(out[n], t, cut);
        out[n++][cut] = 0;
        t += cut;
    }
    return n;
}
