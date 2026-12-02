/* CG100+ (+ mode): exact whole-number arithmetic with no size limit.

   bi_eval() re-reads the ASCII form of a line (see m2_to_ascii) and works
   it out with arbitrary-size integers. Anything that is not whole-number
   arithmetic (decimals, roots, division that leaves a remainder, functions,
   variables) makes it give up, and Calculate keeps Casio's own result.
   Numbers are base 10^9 limbs, least significant first. */
#include "bigint.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define BASE 1000000000u
#define MAXLIMBS 120            /* ~1080 digits (each number is on the stack) */

typedef struct { int neg, n; uint32_t d[MAXLIMBS]; } big_t;

static char const *p;
static int fail;

static void trim(big_t *a)
{
    while(a->n > 0 && a->d[a->n - 1] == 0) a->n--;
    if(a->n == 0) a->neg = 0;
}

static void set_u(big_t *a, uint64_t v)
{
    a->neg = 0; a->n = 0;
    while(v) { a->d[a->n++] = v % BASE; v /= BASE; }
}

static int cmp_abs(big_t const *a, big_t const *b)
{
    if(a->n != b->n) return a->n < b->n ? -1 : 1;
    for(int i = a->n - 1; i >= 0; i--)
        if(a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

static void add_abs(big_t *r, big_t const *a, big_t const *b)
{
    uint64_t c = 0;
    int n = a->n > b->n ? a->n : b->n;
    if(n + 1 > MAXLIMBS) { fail = 1; return; }
    for(int i = 0; i < n; i++) {
        c += (uint64_t)(i < a->n ? a->d[i] : 0) + (i < b->n ? b->d[i] : 0);
        r->d[i] = c % BASE; c /= BASE;
    }
    r->n = n;
    if(c) r->d[r->n++] = (uint32_t)c;
}

/* |a| >= |b| */
static void sub_abs(big_t *r, big_t const *a, big_t const *b)
{
    int64_t c = 0;
    for(int i = 0; i < a->n; i++) {
        c += (int64_t)a->d[i] - (i < b->n ? b->d[i] : 0);
        if(c < 0) { r->d[i] = (uint32_t)(c + BASE); c = -1; }
        else { r->d[i] = (uint32_t)c; c = 0; }
    }
    r->n = a->n;
    trim(r);
}

static void add(big_t *r, big_t const *a, big_t const *b, int bneg)
{
    big_t t;
    if(a->neg == bneg) { add_abs(&t, a, b); t.neg = a->neg; }
    else if(cmp_abs(a, b) >= 0) { sub_abs(&t, a, b); t.neg = a->neg; }
    else { sub_abs(&t, b, a); t.neg = bneg; }
    trim(&t);
    *r = t;
}

static void mul(big_t *r, big_t const *a, big_t const *b)
{
    static big_t t;
    if(a->n + b->n > MAXLIMBS) { fail = 1; return; }
    memset(t.d, 0, sizeof(uint32_t) * (a->n + b->n + 1));
    for(int i = 0; i < a->n; i++) {
        uint64_t c = 0;
        for(int j = 0; j < b->n; j++) {
            c += (uint64_t)a->d[i] * b->d[j] + t.d[i + j];
            t.d[i + j] = c % BASE; c /= BASE;
        }
        int k = i + b->n;
        while(c) { c += t.d[k]; t.d[k] = c % BASE; c /= BASE; k++; }
    }
    t.n = a->n + b->n;
    t.neg = a->neg != b->neg;
    trim(&t);
    *r = t;
}

/* a / small divisor; returns the remainder */
static uint32_t div_small(big_t *a, uint32_t d)
{
    uint64_t r = 0;
    for(int i = a->n - 1; i >= 0; i--) {
        r = r * BASE + a->d[i];
        a->d[i] = (uint32_t)(r / d);
        r %= d;
    }
    trim(a);
    return (uint32_t)r;
}

static int fits_u32(big_t const *a) { return a->n <= 1; }

static void expr(big_t *r);

static void number(big_t *r)
{
    set_u(r, 0);
    if(!(*p >= '0' && *p <= '9')) { fail = 1; return; }
    while(*p >= '0' && *p <= '9') {
        big_t ten, dg;
        set_u(&ten, 10);
        mul(r, r, &ten);
        set_u(&dg, *p - '0');
        add(r, r, &dg, 0);
        p++;
    }
    if(*p == '.') fail = 1;
}

static void primary(big_t *r)
{
    if(*p == '(') {
        p++;
        expr(r);
        if(*p == ')') p++;
        return;
    }
    number(r);
}

/* postfix ! */
static void factorial_pf(big_t *r)
{
    primary(r);
    while(!fail && *p == '!') {
        p++;
        if(r->neg || !fits_u32(r) || (r->n && r->d[0] > 3000)) { fail = 1; return; }
        uint32_t n = r->n ? r->d[0] : 0;
        set_u(r, 1);
        for(uint32_t k = 2; k <= n && !fail; k++) {
            big_t kk;
            set_u(&kk, k);
            mul(r, r, &kk);
        }
    }
}

static void power(big_t *r)
{
    factorial_pf(r);
    if(*p == '^') {
        p++;
        big_t e;
        power(&e);
        if(fail) return;
        if(e.neg || !fits_u32(&e) || (e.n && e.d[0] > 20000)) { fail = 1; return; }
        uint32_t n = e.n ? e.d[0] : 0;
        big_t base = *r, acc;
        set_u(&acc, 1);
        while(n && !fail) {
            if(n & 1) mul(&acc, &acc, &base);
            n >>= 1;
            if(n) mul(&base, &base, &base);
        }
        *r = acc;
    }
}

static void unary(big_t *r)
{
    if(*p == '-' || *p == '~') { p++; unary(r); if(r->n) r->neg = !r->neg; return; }
    if(*p == '+') { p++; unary(r); return; }
    power(r);
}

static void term(big_t *r)
{
    unary(r);
    while(!fail) {
        if(*p == '*') { p++; big_t b; unary(&b); mul(r, r, &b); }
        else if(*p == '/') {
            /* only exact division by a small whole number */
            p++;
            big_t b;
            unary(&b);
            if(fail || !fits_u32(&b) || b.n == 0) { fail = 1; return; }
            int neg = r->neg != b.neg;
            if(div_small(r, b.d[0])) { fail = 1; return; }
            r->neg = r->n ? neg : 0;
        }
        else if(*p == '(') { big_t b; unary(&b); mul(r, r, &b); }
        else break;
    }
}

static void expr(big_t *r)
{
    term(r);
    while(!fail && (*p == '+' || *p == '-')) {
        char op = *p++;
        big_t t;
        term(&t);
        add(r, r, &t, op == '-' ? !t.neg : t.neg);
    }
}

char *bi_eval(char const *ascii)
{
    static big_t r;
    p = ascii;
    fail = 0;
    expr(&r);
    if(fail || *p) return NULL;
    /* to decimal text: Casio's negative sign 0x87, then the digits */
    char *s = malloc(9 * (r.n ? r.n : 1) + 3);
    if(!s) return NULL;
    int k = 0;
    if(r.neg) s[k++] = (char)0x87;
    if(r.n == 0) { s[k++] = '0'; s[k] = 0; return s; }
    k += sprintf(s + k, "%u", r.d[r.n - 1]);
    for(int i = r.n - 2; i >= 0; i--) k += sprintf(s + k, "%09u", r.d[i]);
    return s;
}
