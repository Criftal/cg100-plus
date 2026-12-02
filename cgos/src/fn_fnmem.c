/* CG100+ (GT4): function memories as functions (fn_fnmem.h) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "fn_fnmem.h"
#include "eval.h"
#include "vars.h"

expr_t const *(*fnmem_rows)(int f, int part, int *type);
bool fnmem_stack_hit;

bool ev_inner(char const *ascii, value_t *out);         /* eval.c (GT4) */

//--- fnmem_prep: the italic y's ASCII ------------------------------------------------

void fnmem_prep(char *s, int size)
{
    if(!strstr(s, "`y")) return;
    char out[1024];
    int n = 0, depth = 0, nopen = 0, open_at[16];
    for(int i = 0; s[i] && n < (int)sizeof out - 16; ) {
        if(s[i] == '`' && s[i + 1] == 'y') {
            i += 2;
            int k = 0, digits = 0;
            while(s[i] >= '0' && s[i] <= '9' && digits < 3) { k = k * 10 + (s[i++] - '0'); digits++; }
            if(digits && s[i] == '(') {
                i++;
                if(nopen < 16) open_at[nopen] = depth;
                nopen++;
                depth++;
                n += snprintf(out + n, sizeof out - n, "yfn(%d,%d,", k, nopen > 9 ? 9 : nopen);
            }
            else n += snprintf(out + n, sizeof out - n, "yfn(%d,0)", digits ? k : 0);
            continue;
        }
        if(s[i] == '(') depth++;
        else if(s[i] == ')') {
            depth--;
            if(nopen && nopen <= 16 && open_at[nopen - 1] == depth) nopen--;
            else if(nopen > 16) nopen--;
        }
        out[n++] = s[i++];
    }
    out[n] = 0;
    snprintf(s, size, "%s", out);
}

//--- the memories' text, kept ------------------------------------------------------

#define TEXT 256
static char *text[VARS_FUNCS];        /* malloc'd when first used */
static uint8_t have[VARS_FUNCS], kind[VARS_FUNCS];
static expr_t const *(*text_from)(int, int, int *);

void fnmem_forget(void) { memset(have, 0, sizeof have); }

/* memory f's text (part 0) and its type; NULL: empty */
static char const *body(int f, int *type)
{
    if(text_from != fnmem_rows) { fnmem_forget(); text_from = fnmem_rows; }
    if(!fnmem_rows) {                 /* the shared store: read each time (it may change under us) */
        static char t[TEXT];
        if(vars_fn_empty(f)) return NULL;
        *type = vars_fn_attr(f).type;
        vars_fn_ascii(f, 0, t, sizeof t);
        return t[0] ? t : NULL;
    }
    if(!have[f]) {
        if(!text[f] && !(text[f] = malloc(TEXT))) return NULL;
        int ty = 0;
        expr_t const *e = fnmem_rows(f, 0, &ty);
        text[f][0] = 0;
        if(e && !m2_empty(e)) m2_to_ascii(e, text[f], TEXT);
        kind[f] = ty;
        have[f] = 1;
    }
    *type = kind[f];
    return text[f][0] ? text[f] : NULL;
}

//--- yfn(k, depth [, value]) ------------------------------------------------------

static int chain;           /* memories being worked out inside one another */

static value_t f_yfn(value_t const *a, int n)
{
    int64_t k, d;
    if(!ev_whole(a[0], &k) || !ev_whole(a[1], &d)) return ev_fail(EV_SYNTAX, NULL);
    if(d > 5 || chain >= VARS_FUNCS) {
        fnmem_stack_hit = true;
        return ev_fail(EV_STACK, "Function memories are used inside one another too deeply (or one uses itself)");
    }
    if(k < 1 || k > VARS_FUNCS) return ev_fail(EV_TYPE, "y needs the number of a function memory: y1 to y20");
    int type = 0;
    char const *t = body((int)k - 1, &type);
    if(!t) return ev_fail(EV_TYPE, "That function memory is empty");
    static int const var_of[] = { 26, 27, 19, 24 };       /* y= x, r= theta, Param T, X= Y */
    if(type > 3) return ev_fail(EV_TYPE, "An equation row cannot be used as a function");
    char copy[TEXT];
    snprintf(copy, sizeof copy, "%s", t);   /* a memory inside it may replace the kept text */
    int var = var_of[type];
    value_t old = ev_vars[var], v;
    if(n > 2) ev_vars[var] = a[2];
    chain++;
    ev_inner(copy, &v);
    chain--;
    ev_vars[var] = old;
    return v;
}

void evx_fnmem(void)
{
    ev_register("yfn(", 2, 3, f_yfn);
}
