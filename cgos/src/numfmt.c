/* CG100+: the number formatter every app uses (Settings > Display).

   As the OS (02.20, checked on the real OS):
   - the value is first rounded to 15 significant digits (what the OS keeps),
     then to what is shown: 10 digits in Norm, n decimals in Fix n, n
     significant digits in Sci n (Sci10 has the menu's "0" badge);
   - Norm1 writes x10 for |x| < 10^-2 or |x| >= 10^10, Norm2 for |x| < 10^-9
     or |x| >= 10^10 (a 10-digit mantissa, trailing zeros cut);
   - Fix n keeps its n decimals, trailing zeros too, and the point even with
     no decimals ("1500." "0."); from 10^10 up it is written like Norm;
   - Sci n always has the x10 and n digits ("1.43x10^-01", "0.00x10^00");
   - the exponent always has two superscript digits.
   Rounding is half up on the decimal digits. */
#include "numfmt.h"
#include "settings.h"
#include <math.h>
#include <string.h>

#define MINUS 0x87

/* v > 0 as 15 decimal digits d[0..14] (d[0] != 0) and the exponent of d[0] */
static int digits15(double v, char *d)
{
    int e = (int)floor(log10(v));
    double s = v / pow(10, e - 14);
    long long m = (long long)(s + 0.5);
    if(m >= 1000000000000000LL) { e++; m = (long long)(v / pow(10, e - 14) + 0.5); }
    if(m < 100000000000000LL)   { e--; m = (long long)(v / pow(10, e - 14) + 0.5); }
    for(int i = 14; i >= 0; i--) { d[i] = (char)('0' + m % 10); m /= 10; }
    return e;
}

/* Round d (15 digits, exponent *e) to n digits, half up; carries move *e.
   n <= 0: the value is below the last digit kept (returns false if it
   rounds to zero) */
static bool round_to(char *d, int n, int *e)
{
    if(n < 0) return false;
    if(n == 0) {
        if(d[0] < '5') return false;
        memset(d, '0', 15); d[0] = '1'; (*e)++;
        return true;
    }
    if(n >= 15) return true;
    bool up = d[n] >= '5';
    for(int i = n; i < 15; i++) d[i] = '0';
    for(int i = n - 1; up && i >= 0; i--) {
        if(d[i] == '9') d[i] = '0';
        else { d[i]++; up = false; }
    }
    if(up) { memmove(d + 1, d, 14); d[0] = '1'; (*e)++; }
    return true;
}

static char *put(char *p, char const *end, char c)
{
    if(p < end) *p++ = c;
    return p;
}

/* x10 and the two-digit superscript exponent */
static char *put_exp(char *p, char const *end, int e)
{
    p = put(p, end, (char)0xE6); p = put(p, end, (char)0xFC);
    p = put(p, end, (char)0xE6); p = put(p, end, (char)(e < 0 ? 0xFE : 0xFD));
    if(e < 0) e = -e;
    if(e >= 100) { p = put(p, end, (char)0xE5); p = put(p, end, (char)(0xC0 + e / 100)); e %= 100; }
    p = put(p, end, (char)0xE5); p = put(p, end, (char)(0xC0 + e / 10));
    p = put(p, end, (char)0xE5); p = put(p, end, (char)(0xC0 + e % 10));
    return p;
}

/* Mantissa d[0].d[1..] with `keep` digits (trailing zeros cut unless zeros) */
static char *put_mant(char *p, char const *end, char const *d, int keep, bool zeros)
{
    int last = keep - 1;
    if(!zeros) while(last > 0 && d[last] == '0') last--;
    p = put(p, end, d[0]);
    if(last > 0) {
        p = put(p, end, '.');
        for(int i = 1; i <= last; i++) p = put(p, end, d[i]);
    }
    return p;
}

double nf_round15(double v)
{
    if(v == 0 || isnan(v) || isinf(v)) return v;
    char d[15];
    int e = digits15(fabs(v), d);
    double m = 0;
    for(int i = 0; i < 15; i++) m = m * 10 + (d[i] - '0');
    m *= pow(10, e - 14);
    return v < 0 ? -m : m;
}

/* Engineering symbols, 10^-15 .. 10^18 by threes: the OS's own codes
   0x01 f .. 0x05 m, 0x06 k .. 0x0B E (bold in the maths font; 0 = none) */
static char const eng_sym[12] = { 1, 2, 3, 4, 5, 0, 6, 7, 8, 9, 10, 11 };

int nf_format(double v, int disp, bool eng, char *out, int size)
{
    char *p = out, *end = out + size - 1;
    char d[15];
    bool sci = disp >= NF_SCI(1) && disp <= NF_SCI(10);
    bool fix = disp < 10;
    int nsci = sci ? disp - 10 + 1 : 0;       /* Sci1 .. Sci10 */

    if(v == 0 || isnan(v) || isinf(v)) {
        if(sci) {
            memset(d, '0', sizeof d);
            p = put_mant(p, end, d, nsci, true);
            p = put_exp(p, end, 0);
        }
        else {
            p = put(p, end, '0');
            if(fix) { p = put(p, end, '.'); for(int i = 0; i < disp; i++) p = put(p, end, '0'); }
        }
        *p = 0;
        return (int)(p - out);
    }
    bool neg = v < 0;
    int e = digits15(fabs(v), d);
    if(neg) p = put(p, end, (char)MINUS);

    if(sci) {
        round_to(d, nsci, &e);
        p = put_mant(p, end, d, nsci, true);
        p = put_exp(p, end, e);
        *p = 0;
        return (int)(p - out);
    }

    /* Norm's 10 digits decide the x10 form (Fix too, from 10^10 up) */
    char n10[15];
    memcpy(n10, d, 15);
    int e10 = e;
    round_to(n10, 10, &e10);
    int low = disp == NF_NORM2 ? -9 : -2;

    if(eng && !fix && e10 >= -15 && e10 < 21) {
        /* mantissa 1 to 999 and a symbol (no symbol for 10^0) */
        int e3 = (e10 >= 0 ? e10 / 3 : -((-e10 + 2) / 3)) * 3;
        int ip = e10 - e3 + 1;              /* digits before the point */
        int last = 9;
        while(last >= ip && n10[last] == '0') last--;
        for(int i = 0; i < ip; i++) p = put(p, end, n10[i]);
        if(last >= ip) {
            p = put(p, end, '.');
            for(int i = ip; i <= last; i++) p = put(p, end, n10[i]);
        }
        if(eng_sym[e3 / 3 + 5]) p = put(p, end, eng_sym[e3 / 3 + 5]);
        *p = 0;
        return (int)(p - out);
    }

    if(e10 >= 10 || (!fix && e10 < low)) {
        p = put_mant(p, end, n10, 10, false);
        p = put_exp(p, end, e10);
        *p = 0;
        return (int)(p - out);
    }

    if(fix) {
        /* n decimals: digits up to 10^-n */
        int keep = e + 1 + disp;
        if(!round_to(d, keep, &e)) {
            memset(d, '0', sizeof d);
            e = -1;
            if(neg) p = out;           /* -0.4 in Fix0: "0." */
        }
        if(e >= 0) for(int i = 0; i <= e; i++) p = put(p, end, i < 15 ? d[i] : '0');
        else p = put(p, end, '0');
        p = put(p, end, '.');
        for(int k = 1; k <= disp; k++) {
            int i = e + k;              /* digit index of 10^-k */
            p = put(p, end, i >= 0 && i < 15 ? d[i] : '0');
        }
        *p = 0;
        return (int)(p - out);
    }

    /* Norm: plain, 10 significant digits, trailing zeros cut */
    int last = 9;
    while(last > 0 && n10[last] == '0') last--;
    if(e10 >= 0) {
        for(int i = 0; i <= e10; i++) p = put(p, end, n10[i]);
        if(last > e10) { p = put(p, end, '.'); for(int i = e10 + 1; i <= last; i++) p = put(p, end, n10[i]); }
    }
    else {
        p = put(p, end, '0'); p = put(p, end, '.');
        for(int i = 0; i < -e10 - 1; i++) p = put(p, end, '0');
        for(int i = 0; i <= last; i++) p = put(p, end, n10[i]);
    }
    *p = 0;
    return (int)(p - out);
}

int nf_text(double v, char *out, int size)
{
    return nf_format(v, set_v[SI_DISPLAY], set_v[SI_ENG], out, size);
}

void nf_mode_name(int disp, char *out)
{
    if(disp == NF_NORM1 || disp == NF_NORM2) { strcpy(out, disp == NF_NORM1 ? "Norm1" : "Norm2"); return; }
    if(disp < 10) { strcpy(out, "Fix0"); out[3] = (char)('0' + disp); return; }
    int n = disp - 10 + 1;
    strcpy(out, "Sci");
    if(n == 10) strcpy(out + 3, "10");
    else { out[3] = (char)('0' + n); out[4] = 0; }
}
