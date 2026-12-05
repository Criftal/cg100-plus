/* CG100+: symbolic commands typed in Calculate (Catalog > Algebra, Calculus).
   A line that starts with a command name is run here instead of by the
   numeric evaluator; letters in it are symbols, whatever the variables hold. */
#include "cas.h"
#include "math2d.h"
#include "eval.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "binomtest.h"

enum { OP_EXPAND, OP_DIFF, OP_SIMPLIFY, OP_FACTOR, OP_SOLVE, OP_TOGETHER, OP_VALUE, OP_INTEGRATE, OP_TRIGSOLVE, OP_SIMULT, OP_PARTFRAC, OP_SERIES, OP_BINOMIAL, OP_RFORM, OP_DSOLVE, OP_DSOLVE2, OP_BINOMTEST,
       OP_COMPSQ, OP_POLYDIV, OP_SUMSERIES, OP_NEWTON, OP_TRAP, OP_IMPLICIT, OP_PARAMDIFF, OP_VERIFY,
       OP_LIMIT, OP_INVERSE, OP_TEXPAND, OP_RATIONALISE, OP_LOGCOMBINE, OP_SIGNCHANGE, OP_SHOWTHAT, OP_STATPTS, OP_FIRSTP, OP_FACTORTHM, OP_INDUCT, OP_FNRANGE, OP_COMPOSE, OP_DTABLE, OP_CPDF, OP_MDET, OP_MINV, OP_VANGLE, OP_VMEET, OP_VPLANE, OP_VDIST, OP_ZSOLVE, OP_PCART, OP_PAREA, OP_FIXEDPT, OP_TRANSF, OP_CIRCLE, OP_CIRCLE3, OP_RTH, OP_VTRI, OP_LINMODEL, OP_LEASTN, OP_CIS, OP_CISBIN, OP_ROOTPAT, OP_SERIESX, OP_BINTERM, OP_DSOLVEC, OP_DSOLVESYS,
       OP_INTSUB, OP_INTPARTS, OP_INTFORM, OP_MEANVAL, OP_RMSVAL, OP_DEPROP, OP_DETANK, OP_DEFORCE, OP_DERATES, OP_ROOTMAP, OP_SMALLANGLE,
       OP_COSRULE, OP_COSRULEA, OP_TRISIN, OP_TRIGEXACT, OP_QUADTP, OP_GRADPT, OP_VMAG, OP_VRATIO, OP_VPAR, OP_VPGRAM, OP_CEXAMPLE, OP_NPROOF };   /* WK1 (cas_wk1.c) */
static struct { char const *name; int op; } const cmds[] = {
    { "expand(", OP_EXPAND }, { "diff(", OP_DIFF }, { "simplify(", OP_SIMPLIFY }, { "factor(", OP_FACTOR },
    { "solve(", OP_SOLVE }, { "together(", OP_TOGETHER }, { "integrate(", OP_INTEGRATE }, { "trigsolve(", OP_TRIGSOLVE }, { "simult(", OP_SIMULT }, { "partfrac(", OP_PARTFRAC }, { "series(", OP_SERIES }, { "binomial(", OP_BINOMIAL }, { "rform(", OP_RFORM }, { "dsolve(", OP_DSOLVE }, { "dsolve2(", OP_DSOLVE2 }, { "binomtest(", OP_BINOMTEST },
    { "compsq(", OP_COMPSQ }, { "polydiv(", OP_POLYDIV }, { "sumseries(", OP_SUMSERIES }, { "newton(", OP_NEWTON },
    { "trap(", OP_TRAP }, { "implicit(", OP_IMPLICIT }, { "paramdiff(", OP_PARAMDIFF }, { "verify(", OP_VERIFY },
    { "limit(", OP_LIMIT }, { "inverse(", OP_INVERSE }, { "texpand(", OP_TEXPAND }, { "rationalise(", OP_RATIONALISE },
    { "logcombine(", OP_LOGCOMBINE }, { "signchange(", OP_SIGNCHANGE }, { "showthat(", OP_SHOWTHAT }, { "statpts(", OP_STATPTS }, { "firstp(", OP_FIRSTP }, { "factorthm(", OP_FACTORTHM }, { "induct(", OP_INDUCT }, { "fnrange(", OP_FNRANGE }, { "compose(", OP_COMPOSE }, { "dtable(", OP_DTABLE }, { "cpdf(", OP_CPDF }, { "mdet(", OP_MDET }, { "minv(", OP_MINV }, { "vangle(", OP_VANGLE }, { "vmeet(", OP_VMEET }, { "vplane(", OP_VPLANE }, { "vdist(", OP_VDIST }, { "zsolve(", OP_ZSOLVE }, { "pcart(", OP_PCART }, { "parea(", OP_PAREA }, { "fixedpt(", OP_FIXEDPT }, { "transf(", OP_TRANSF }, { "circle3(", OP_CIRCLE3 }, { "circle(", OP_CIRCLE }, { "rth(", OP_RTH }, { "vtri(", OP_VTRI }, { "linmodel(", OP_LINMODEL }, { "leastn(", OP_LEASTN },
    { "cis(", OP_CIS }, { "cisbin(", OP_CISBIN }, { "rootpat(", OP_ROOTPAT }, { "rootmap(", OP_ROOTMAP }, { "seriesx(", OP_SERIESX }, { "binterm(", OP_BINTERM }, { "dsolvec(", OP_DSOLVEC }, { "dsolvesys(", OP_DSOLVESYS },
    { "smallangle(", OP_SMALLANGLE }, { "intsub(", OP_INTSUB }, { "intparts(", OP_INTPARTS }, { "intform(", OP_INTFORM }, { "meanval(", OP_MEANVAL }, { "rmsval(", OP_RMSVAL },
    { "deprop(", OP_DEPROP }, { "detank(", OP_DETANK }, { "deforce(", OP_DEFORCE }, { "derates(", OP_DERATES },
    { "cosrule(", OP_COSRULE }, { "cosrulea(", OP_COSRULEA }, { "trisin(", OP_TRISIN }, { "trigexact(", OP_TRIGEXACT }, { "quadtp(", OP_QUADTP },
    { "gradpt(", OP_GRADPT }, { "vmag(", OP_VMAG }, { "vratio(", OP_VRATIO }, { "vpar(", OP_VPAR }, { "vpgram(", OP_VPGRAM }, { "cexample(", OP_CEXAMPLE }, { "nproof(", OP_NPROOF },
};

static bool typed_logs;          /* PFIX4: the line has log( or log_a( typed: answers keep logs (cas_show_logb) */
static int count_ln(cx a)
{
    int n = c_type(a) == C_FN && c_kind(a) == F_LN && !c_free_of(a, S_X) ? 1 : 0;
    for(int i = 0; i < c_n(a); i++) n += count_ln(c_arg(a, i));
    return n;
}

/* The symbol named after a comma (", x)"), or the default when there is none there */
static int arg_symbol(char const **s, int def)
{
    if(**s != ',') return def;
    char const *back = *s;
    (*s)++;
    cx v = cas_parse_arg(s);
    if(!v) return -1;
    if(c_type(v) == C_SYM && c_kind(v) < S_PI) return c_kind(v);
    *s = back;                  /* not a letter: the letter was left out and this is the next value (integrate(f, 0, 1)) */
    return def;
}

/* Ans as the evaluator left it (a number, exact where it was exact) */
static cx number_ans(void)
{
    value_t const *v = &ev_ans;
    if(v->kind) { cas_error = CAS_MATH; return c_int(0); }
    cx r;
    if(v->exact && v->n > 0) {
        cx t[EV_TERMS];
        for(int i = 0; i < v->n; i++) {
            ev_term_t const *e = &v->t[i];
            t[i] = c_rat(e->p, e->q);
            if(e->s != 1) t[i] = c_mul(t[i], c_sqrt(c_int(e->s)));
            if(e->pi) t[i] = c_mul(t[i], c_powi(c_sym(S_PI), e->pi));
        }
        r = c_sum(t, v->n);
    }
    else r = v->d == 0 ? c_int(0) : c_flt(v->d);
    if(v->im != 0) r = c_add(r, c_mul(c_flt(v->im), c_sym(S_I)));
    return r;
}

/* CQ1: a limit of integration or of limit(: a value, or infinity: the glyph
   7F 53 (which the line form writes as ?), with a minus before it, or a
   number of 1E99 or more as the OS's own lists use */
static cx limit_arg(char const **s)
{
    char const *p = *s;
    bool neg = *p == '~' || *p == '-';
    if(neg) p++;
    int len = (p[0] == 0x7f && p[1] == 0x53) ? 2 : (p[0] == '?') ? 1 : (p[0] == 'o' && p[1] == 'o') ? 2 : 0;
    if(len && (p[len] == ',' || p[len] == ')' || !p[len])) {
        *s = p + len;
        return neg ? c_neg(c_sym(S_INF)) : c_sym(S_INF);
    }
    cx v = cas_parse_arg(s);
    if(v && !cas_error && cas_main_symbol(v) < 0) {
        double d = cas_eval(v, NULL);
        if(d >= 1e99) return c_sym(S_INF);
        if(d <= -1e99) return c_neg(c_sym(S_INF));
    }
    return v;
}

/* a definite integral is exact only if the function is defined all the way:
   look at it on a fine grid between the limits */
static bool definite_ok(cx f, int v, cx lo, cx hi)
{
    double a = cas_eval(lo, NULL), b = cas_eval(hi, NULL), sv[S_COUNT];
    if(!isfinite(a) || !isfinite(b)) return false;
    for(int i = 0; i < S_COUNT; i++) sv[i] = 0;
    for(int i = 0; i <= 400; i++) {
        sv[v] = a + (b - a) * (i + 0.5 * (i == 0) - 0.5 * (i == 400)) / 400;
        if(!isfinite(cas_eval(f, sv))) return false;
    }
    return true;
}

/* Working for diff: the rule at the top of the expression */
static void log_diff(cx a, int v)
{
    if(c_free_of(a, v)) return;
    int nl = 0;
    cx lin[2];
    bool linear_arg = false;
    (void)lin; (void)nl;
    if(c_type(a) == C_ADD) { cas_work("Differentiate term by term", 0); return; }
    if(c_type(a) == C_MUL) {
        cx u = c_int(1), w = c_int(1), k = c_int(1);
        int nf = 0;
        bool quot = false;
        for(int i = 0; i < c_n(a); i++) {
            cx t = c_arg(a, i);
            int64_t e;
            if(c_free_of(t, v)) { k = c_mul(k, t); continue; }
            if(c_type(t) == C_POW && c_integer(c_arg(t, 1), &e) && e < 0 && !c_free_of(c_arg(t, 0), v)) { w = c_mul(w, c_powi(c_arg(t, 0), (int)-e)); quot = true; continue; }
            u = c_mul(u, t);
            nf++;
        }
        if(quot && nf >= 1) {
            cas_work("Quotient rule: u=", u); cas_work("v=", w);
            cas_work("du/dx=", cas_diff(u, v)); cas_work("dv/dx=", cas_diff(w, v));
            cas_work("(v du/dx - u dv/dx)/v\xe5\xc2" "", 0);
            return;
        }
        if(nf >= 2) {
            cx first = 0, rest = c_int(1);
            for(int i = 0; i < c_n(a); i++) { cx t = c_arg(a, i); if(c_free_of(t, v)) continue; if(!first) first = t; else rest = c_mul(rest, t); }
            cas_work("Product rule: u=", first); cas_work("v=", rest);
            cas_work("du/dx=", cas_diff(first, v)); cas_work("dv/dx=", cas_diff(rest, v));
            cas_work("u dv/dx + v du/dx", 0);
            return;
        }
        if(!c_is(k, 1) && nf == 1) { log_diff(u, v); return; }
    }
    cx inner = 0, cc[2];
    if(c_type(a) == C_POW) {
        if(!c_free_of(c_arg(a, 0), v) && c_free_of(c_arg(a, 1), v)) inner = c_arg(a, 0);
        else if(c_free_of(c_arg(a, 0), v)) inner = c_arg(a, 1);
    }
    if(c_type(a) == C_FN) inner = c_arg(a, 0);
    if(inner && !(c_type(inner) == C_SYM && c_kind(inner) == v)) {
        linear_arg = cas_poly(inner, v, cc, 1) == 1;
        cas_work("Chain rule: u=", inner);
        cas_work("du/dx=", cas_diff(inner, v));
        if(!linear_arg) cas_work("dy/dx = dy/du \xa9" " du/dx", 0);
        return;
    }
    cas_work("Standard result", 0);
}

/* Working for solve: factorise, or the quadratic formula */
static void log_solve(cx a, int v)
{
    cx f = c_type(a) == C_REL ? c_sub(c_arg(a, 0), c_arg(a, 1)) : a, c[4];
    int d = cas_poly(f, v, c, 3);
    if(d < 0) {         /* AS2: exponential equations: ln of both sides, or a quadratic in a^x */
        cx t = cas_ln_both(a, v), c4[5];
        if(t) { cas_work("Take ln of both sides:", t); return; }
        if(cas_exp_working(f, v)) return;
        if(cas_poly(f, v, c4, 4) == 4 && c_is(c4[1], 0) && c_is(c4[3], 0) && !c_is(c4[2], 0)) {
            /* a quadratic in x^2: x^4 - 5x^2 + 4 = 0 */
            cx U = c_sym(20);
            cx g = cas_expand(c_add(c_add(c_mul(c4[4], c_powi(U, 2)), c_mul(c4[2], U)), c4[0]));
            cas_work("Let U =", c_powi(c_sym(v), 2));
            cas_work("A quadratic in U:", c_rel(R_EQ, g, c_int(0)));
            cx fac = cas_factor(g);
            if(fac && !cas_error && (c_type(fac) == C_MUL || c_type(fac) == C_POW)) cas_work("Factorise:", c_rel(R_EQ, fac, c_int(0)));
            return;
        }
        /* k ln(g) = c (a log of any base): undo the log, g = e^(c/k) */
        if(c_type(a) == C_REL) {
            cx L = c_arg(a, 0), R = c_arg(a, 1);
            if(c_free_of(L, v)) { cx t2 = L; L = R; R = t2; }
            cx g = 0, k = c_int(1);
            int nl = 0;
            for(int i = 0; c_free_of(R, v) && i < (c_type(L) == C_MUL ? c_n(L) : 1); i++) {
                cx q = c_type(L) == C_MUL ? c_arg(L, i) : L;
                if(c_type(q) == C_FN && c_kind(q) == F_LN && !c_free_of(c_arg(q, 0), v)) { g = c_arg(q, 0); nl++; }
                else if(c_free_of(q, v)) k = c_mul(k, q);
                else nl = 9;
            }
            if(g && nl == 1) {
                int e0 = cas_error;
                cx val = cas_simplify(c_pow(c_sym(S_E), c_div(R, k)));
                if(!cas_error && val) cas_work("Undo the log:", c_rel(R_EQ, g, val));
                cas_error = e0;
            }
        }
        return;
    }
    if(d < 2) return;
    cx fac = cas_factor(f);
    bool split = c_type(fac) == C_MUL || (c_type(fac) == C_POW && c_type(c_arg(fac, 1)) == C_NUM);
    if(split) { cas_work("Factorise:", c_rel(R_EQ, fac, c_int(0))); return; }
    if(d == 2) {
        cas_work("Quadratic formula", 0);
        cas_work("b\xe5\xc2" "-4ac=", cas_simplify(c_sub(c_mul(c[1], c[1]), c_mul(c_int(4), c_mul(c[2], c[0])))));
        return;
    }
}

//--- Arguments as the keypad can type them ------------------------------------------
/* The calculator has no { } keys. Before a command runs, its line is rewritten:
     (6,2)            a group in plain brackets with a comma  -> the list {6,2}
     (6,2)(-1,1)      groups side by side                    -> {6,2},{-1,1}
     [1,2] [[1,2][3,4]]   square brackets (SHIFT 4, SHIFT 5; the m x n template) -> lists
     Vct A, Mat A     the stored vector or matrix            -> its list
   {6,2} goes through unchanged. A bracket straight after a name or a digit
   (logb(2,8), circle3( itself) is a function's own and is left alone. */
#include "vars.h"
#include "catalog.h"

bool cas_reason_show;
static char arg_reason[120];

static bool alnum(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }

static int put_num(char *o, int n, int size, double v)
{
    char t[32];
    if(v == (double)(long)v && fabs(v) < 1e9) snprintf(t, sizeof t, "%ld", (long)v);
    else {
        ev_num_text(v, 10, '-', t, sizeof t);
        for(char *p = t; *p; p++) if((unsigned char)*p == 0x87) *p = '-';
    }
    if(t[0] == '-') t[0] = '~';
    for(char const *p = t; *p && n < size - 2; ) o[n++] = *p++;
    return n;
}

/* Vct A / Mat A at p (len: its characters) as a list; -1 if it is not one or is empty */
static int put_stored(char *o, int n, int size, char const *p, int *len)
{
    bool mat = !strncmp(p, "Mat", 3);
    if(!mat && strncmp(p, "Vct", 3)) return -1;
    int k = 3 + (p[3] == ' ');
    if(p[k] < 'A' || p[k] > 'Z' || alnum(p[k + 1])) return -1;
    vars_mat_t const *v = mat ? vars_mat(p[k] - 'A') : vars_vct(p[k] - 'A');
    if(!v || v->rows * v->cols > 16 || n + 24 * v->rows * v->cols + 8 > size) return -1;
    *len = k + 1;
    o[n++] = '{';
    for(int r = 0; r < v->rows; r++) {
        if(mat) { if(r) o[n++] = ','; o[n++] = '{'; }
        for(int c = 0; c < v->cols; c++) {
            if(c || (!mat && r)) o[n++] = ',';
            n = put_num(o, n, size, v->v[r * v->cols + c]);
        }
        if(mat) o[n++] = '}';
    }
    o[n++] = '}';
    return n;
}

static void args_fix(char const *in, char *o, int size)
{
    struct { short at; bool call; short commas; } st[24];
    int d = 0, n = 0;
    for(char const *p = in; *p; p++) {
        char ch = *p;
        if(n > size - 32 || d == 24) { snprintf(o, size, "%s", in); return; }     /* too long or too deep: as typed */
        if(ch == 'V' || ch == 'M') {
            int len, m = put_stored(o, n, size, p, &len);
            if(m >= 0) { n = m; p += len - 1; continue; }
        }
        if(ch == '[') ch = '{';
        if(ch == ']') ch = '}';
        if(ch == '(' || ch == '{') {
            bool call = ch == '(' && n > 0 && alnum(o[n - 1]);
            if(n > 0 && o[n - 1] == '}') { o[n++] = ','; if(d) st[d - 1].commas++; }
            st[d].at = (short)n; st[d].call = call; st[d].commas = 0;
            d++;
            o[n++] = ch;
            continue;
        }
        if(ch == ',' && d) st[d - 1].commas++;
        if((ch == ')' || ch == '}') && d) {
            d--;
            if(ch == ')' && o[st[d].at] == '(' && !st[d].call && st[d].commas > 0) { o[st[d].at] = '{'; ch = '}'; }
        }
        o[n++] = ch;
    }
    while(d-- > 0) {                    /* brackets left open are closed */
        if(o[st[d].at] == '(' && !st[d].call && st[d].commas > 0) o[st[d].at] = '{';
        o[n++] = o[st[d].at] == '{' ? '}' : ')';
    }
    o[n] = 0;
}

/* The command's arguments (s: after its "(") against its row of the help
   table: how many there are, and a point, vector, list or matrix where one
   belongs. False: arg_reason says what was expected. */
static bool args_check(int h, char const *name, char const *s)
{
    cat_arg_t a[CAT_ARGS_MAX];
    bool more;
    int na = cat_help_args(h, a, CAT_ARGS_MAX, &more), min = 0, n = 0, d = 0, len[CAT_ARGS_MAX];
    char const *at[CAT_ARGS_MAX], *b = s;
    char cmd[24], sig[80];
    snprintf(cmd, sizeof cmd, "%s", name);
    cmd[strlen(cmd) - 1] = 0;
    for(int i = 0; i < na; i++) min += !a[i].opt;
    for(char const *p = s; ; p++) {
        if(*p == '(' || *p == '{') d++;
        else if((*p == ')' || *p == '}') && d > 0) d--;
        else if(!*p || ((*p == ',' || *p == ')') && d == 0)) {
            if(n < CAT_ARGS_MAX) { at[n] = b; len[n] = (int)(p - b); }
            n++;
            if(*p != ',') break;
            b = p + 1;
        }
    }
    if(n == 1 && len[0] == 0) n = 0;
    if(n < min || (!more && n > na)) {
        cat_help_signature(h, sig, sizeof sig, -1, NULL, NULL);
        if(more) snprintf(arg_reason, sizeof arg_reason, "%s needs %d or more values:\n%s", cmd, min, sig);
        else if(min == na) snprintf(arg_reason, sizeof arg_reason, "%s needs %d value%s:\n%s", cmd, na, na == 1 ? "" : "s", sig);
        else snprintf(arg_reason, sizeof arg_reason, "%s needs %d %s %d values:\n%s", cmd, min, na == min + 1 ? "or" : "to", na, sig);
        return false;
    }
    for(int i = 0; i < n && i < na; i++) {
        char const *t = at[i];
        int l = len[i], commas = 0;
        bool ans = false;
        for(int k = 0; k + 3 <= l; k++) if(!strncmp(t + k, "Ans", 3)) ans = true;
        if(ans) continue;                               /* its shape is known only when it runs */
        if(l == 0) { snprintf(arg_reason, sizeof arg_reason, "%s: %s is missing\n(%s)", cmd, a[i].name, cat_type_text(a[i].type)); return false; }
        bool list = t[0] == '{' && t[l - 1] == '}', nested = list && t[1] == '{';
        d = 0;
        for(int k = 1; k < l - 1; k++) {
            if(t[k] == '(' || t[k] == '{') d++;
            else if(t[k] == ')' || t[k] == '}') d--;
            else if(t[k] == ',' && d == 0) commas++;
        }
        bool ok = true;
        switch(a[i].type) {
        case 'p': ok = list && !nested && commas == 1; break;
        case 'c': ok = list && !nested && (commas == 1 || commas == 2); break;
        case 'l': ok = list; break;
        case 'm': ok = list && nested; break;
        case 'x': break;
        default:
            if(list) { snprintf(arg_reason, sizeof arg_reason, "%s: %s is %s,\nnot a list in brackets", cmd, a[i].name, cat_type_text(a[i].type)); return false; }
        }
        if(!ok) { snprintf(arg_reason, sizeof arg_reason, "%s: %s must be\n%s", cmd, a[i].name, cat_type_text(a[i].type)); return false; }
    }
    return true;
}

static bool work_ascending;      /* the Working of a series is written in rising powers too */
static bool work_posfirst;       /* PFIX1: Show That: sums lead with a positive term */

/* UX3: what CG100+ could not do, and where to go instead (no guessed cause) */
static bool has_i(cx a)
{
    if(!a) return false;
    if(c_type(a) == C_SYM && c_kind(a) == S_I) return true;
    for(int i = 0; i < c_n(a); i++) if(has_i(c_arg(a, i))) return true;
    return false;
}
static char const *cant_do(int op, cx a)
{
    switch(op) {
    case OP_SOLVE:
        if(has_i(a) && !ev_complex) return "It has i: set Complex Mode\nto a+bi in SETTINGS, then EXE";
        return "Can't solve this exactly:\nEquation > Solver gives a decimal";
    case OP_TRIGSOLVE: return "Can't solve this exactly:\nEquation > Solver gives a decimal";
    case OP_INTEGRATE: return "No exact integral. A decimal:\nCATALOG > Function Analysis > \xe6\xbb";
    case OP_DSOLVE: return "Can't solve this differential\nequation exactly";
    case OP_STATPTS: return "Can't solve dy/dx=0 exactly:\nGraph Solve finds turning points";
    }
    return "Can't work this out exactly";
}

static bool cas_line_(char const *ascii, expr_t *out, int *code)
{
    work_posfirst = !strncmp(ascii, "showthat(", 9);
    bool ascending = false;
    bool indefinite = false;
    int op = -1;
    char const *s = ascii;
    for(unsigned i = 0; i < sizeof cmds / sizeof *cmds; i++) {
        size_t n = strlen(cmds[i].name);
        if(!strncmp(ascii, cmds[i].name, n)) { op = cmds[i].op; s = ascii + n; }
    }
    /* after a symbolic answer, any line using Ans is symbolic too */
    if(op < 0 && cas_ans_symbolic() && strstr(ascii, "Ans")) op = OP_VALUE;
    if(op < 0) return false;
    cas_number_ans = number_ans;
    *code = EV_SYNTAX;
    ev_reason = NULL;
    if(!cas_init(0, 0, 0)) { *code = EV_MATH; ev_reason = "Not enough memory for symbolic maths"; return true; }
    cas_reset();
    cas_angle_unit = ev_angle == ANGLE_DEG ? 1 : ev_angle == ANGLE_GRA ? 2 : 0;
    cx a = cas_parse_arg(&s), r = 0;
    if(a && cas_angle_unit == 1) a = cas_trig_exact_values(a);     /* AS2: cos(60) = 1/2 in Degree */
    char const *typed_why = cas_error ? cas_why : NULL;    /* UX3: 1/0 in what was typed: a known cause */
    if(a) {
        switch(op) {
        case OP_VALUE: r = a; break;
        case OP_EXPAND: r = cas_expand(a); break;
        case OP_SIMPLIFY:
            r = cas_simplify_more(a);       /* CQ1 */
            if(r && !cas_error && typed_logs) {     /* PFIX4: logs of one base as one log (log_3(2x) - log_3(x) = log_3 2) */
                int nw = cas_work_n(), e0 = cas_error;
                cx c = cas_logcombine(r);
                if(c && !cas_error && count_ln(c) < count_ln(r)) r = c;
                else { cas_work_trim(nw); cas_error = e0; }
            }
            break;
        case OP_TOGETHER: r = cas_together(a); break;
        case OP_FACTOR: {
            int64_t n;
            if(c_integer(a, &n) && n > 1 && n < 1000000000000LL && (!*s || !strcmp(s, ")"))) {
                /* AS2: a whole number as its prime factors (a counter-example: 2047 = 23 x 89) */
                char t[160];
                int k = 0;
                int64_t m = n;
                for(int64_t p = 2; p * p <= m && k < 120; p++) {
                    int e = 0;
                    while(m % p == 0) { m /= p; e++; }
                    if(e) k += snprintf(t + k, sizeof t - k, e > 1 ? "%s%lld^(%d)" : "%s%lld", k ? "\xA9" : "", (long long)p, e);
                }
                if(m > 1) k += snprintf(t + k, sizeof t - k, "%s%lld", k ? "\xA9" : "", (long long)m);
                if(m == n) snprintf(t, sizeof t, "%lld is Prime", (long long)n);
                cursor_t c = { out, 0 };
                m2_insert_string(&c, t);
                *code = EV_OK;
                return true;
            }
            r = cas_factor(a);
            break; }
        case OP_SOLVE: {
            int v = arg_symbol(&s, cas_main_symbol(a));
            if(v >= 0 && c_type(a) == C_REL && c_kind(a) != R_EQ) {
                /* an inequality: the pieces where it holds */
                bool all = false;
                r = cas_solve_ineq(a, v, &all);
                if(!r) { if(!cas_error) { *code = EV_MATH; ev_reason = "Cannot solve this inequality exactly"; return true; } break; }
                if(all || c_n(r) == 0) {
                    cursor_t c = { out, 0 };
                    m2_insert_string(&c, all ? "All Real Numbers" : "No Solution");
                    *code = EV_OK;
                    return true;
                }
                break;
            }
            if(v >= 0 && !cas_error) {
                int nw = cas_work_n();
                if(ev_complex == 1) {
                    /* UX3: a+bi mode: z^n = w by de Moivre (n >= 3, or w with i) and polynomials with
                       complex coefficients (up to degree 4): every root */
                    int e1 = cas_error;
                    r = cas_csolve(a, v, false);
                    if(cas_error) { cas_error = e1; r = 0; cas_work_trim(nw); }
                }
                if(!r && !cas_error) r = cas_solve_trig(a, v);       /* CQ1: the unknown inside sin/cos/tan: every root in one turn, as trigsolve( */
                if(!r && !cas_error) { log_solve(a, v); r = cas_solve_more(a, v); }
                if(!r && !cas_error) {
                    /* CQ1: no exact method: every real root by sign changes */
                    cas_work_trim(nw);
                    r = cas_solve_numeric(a, v);
                    if(r && c_n(r) == 0) r = 0;
                    if(r) cas_work(cas_solve_approx() ? "No exact method. Numerical: sign change search" : "Found by a sign change search, then checked exactly", 0);
                    cas_error = 0;
                }
                if(r && !cas_error && c_n(r) == 0) {
                    /* UX3: never "No Solution" while a sign change search finds a root (x^x=4 said
                       No Solution: the exact route lost x=2) */
                    cx r2 = cas_solve_numeric(a, v);
                    if(cas_error) cas_error = 0, r2 = 0;
                    if(r2 && c_n(r2) > 0) {
                        r = r2;
                        cas_work(cas_solve_approx() ? "No exact method. Numerical: sign change search" : "Found by a sign change search, then checked exactly", 0);
                    }
                }
                if(r && !cas_error && c_n(r) == 0) {
                    cursor_t c = { out, 0 };
                    m2_insert_string(&c, "No Solution");
                    *code = EV_OK;
                    return true;
                }
            }
            if(!r && !cas_error) cas_error = CAS_MATH;
            if(r && !cas_error && !ev_complex) {
                /* Real mode: complex roots are left out; none real -> say so */
                cx keep[64];
                int n = c_n(r), k = 0;
                for(int i = 0; i < n && k < 64; i++)
                    if(c_free_of(c_arg(r, i), S_I)) keep[k++] = c_arg(r, i);
                {   /* UX3: say how many complex roots Real mode leaves out (a polynomial) */
                    int nc = cas_complex_count(a, v);       /* polynomials only: e^x+e^-x=1 has infinitely many */
                    if(nc > 0) snprintf(cas_note, sizeof cas_note, "+%d complex root%s (Complex Mode: a+bi)", nc, nc > 1 ? "s" : "");
                }
                if(n > 0 && k == 0) {
                    cursor_t c = { out, 0 };
                    m2_insert_string(&c, "No Real Roots");
                    *code = EV_OK;
                    return true;
                }
                if(k < n) r = c_list(keep, k);
            }
            break; }
        case OP_DIFF: {
            int v = arg_symbol(&s, S_X);
            int64_t nd = 1;
            if(v >= 0 && *s == ',') {           /* AS2: diff(f, x, 2): the second derivative */
                s++;
                cx nn = cas_parse_arg(&s);
                if(!nn || !c_integer(nn, &nd) || nd < 1 || nd > 5) { *code = EV_MATH; ev_reason = "diff(f, x, n): n is 1 to 5"; return true; }
            }
            if(v >= 0) { log_diff(a, v); r = cas_diff(a, v); }
            for(int i = 1; i < nd && r && !cas_error; i++) {
                cas_work("dy/dx=", r);
                r = cas_diff(cas_simplify(r), v);
                if(r && !cas_error) { r = cas_simplify(r); cas_work(i == 1 ? "Differentiate again: d\xe5\xc2y/dx\xe5\xc2=" : "Differentiate again:", r); }
            }
            if(r && !cas_error && c_type(a) != C_ADD) r = cas_top_common(cas_one_fraction(r), v);     /* CQ1: a quotient's answer as one fraction; WA1: its top factorised */
            break; }
        case OP_SMALLANGLE: {
            /* PFIX1: smallangle(f[, x]): sin, cos, tan of kx replaced, the mark scheme's lines in the Working */
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v < 0 || cas_error) break;
            r = cas_smallangle(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = cas_small_why ? cas_small_why : "Small angles: sin, cos, tan of kx only"; return true; }
            break; }
        case OP_SERIES: case OP_BINOMIAL: {
            /* series(f[, x[, n]]) / binomial(f[, x[, n]]): terms up to x^n (default x^3) */
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            int64_t n = 3;
            if(*s == ',') {
                s++;
                cx nn = cas_parse_arg(&s);
                if(!nn || !c_integer(nn, &n) || n < 1 || n > 12) { *code = EV_MATH; ev_reason = "The number of terms is 1 to 12"; return true; }
                if(op == OP_BINOMIAL) n--;      /* UX4: binomial's third argument is how many terms: up to x^(n-1) */
            }
            if(v < 0 || cas_error) break;
            cx valid = 0;
            r = op == OP_SERIES ? cas_series(a, v, (int)n) : cas_binomial(a, v, (int)n, &valid);
            if(!r && !cas_error && op == OP_BINOMIAL && n <= 8) { cas_work_reset(); r = cas_seriesx(a, v, (int)n, 0); }   /* (a+bx^m)^n, a rational function */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = op == OP_SERIES ? "No Maclaurin series (a value at 0 is missing)" : "Not of the form c(a+bx)^n"; return true; }
            if(r && valid) r = c_list((cx[]){ r, valid }, 2);
            ascending = true;
            break; }
        case OP_BINOMTEST: {
            /* binomtest(x, n, p0, alpha, tail) (STH01, STH02). UX3: tail as Statistics > Binomial Test's
               p row: 1 p!=p0, 2 p<p0, 3 p>p0 (before UX3: 1 <, 2 >, 3 both). Left out: the side x is
               on (x > np0: p > p0; x < np0: p < p0; x = np0: both), said in the first Working line. */
            double v[5] = { cas_eval(a, NULL), 0, 0, 0, 0 };
            int nv = 1;
            while(*s == ',' && nv < 5) { s++; cx t = cas_parse_arg(&s); if(!t) break; v[nv++] = cas_eval(t, NULL); }
            if(*s == ')') s++;
            binom_result_t br;
            int n = (int)v[1], tl = 0;                  /* tl: 1 <, 2 >, 3 both (as the Working below) */
            char const *why = NULL;
            if(*s || nv < 4) why = "binomtest needs x, n, p, level (and the tail)";
            else if(v[1] != n || n < 1 || n > BINOM_MAXN) why = "n must be a whole number from 1 to 2000";
            else if(v[0] != (int)v[0] || v[0] < 0 || v[0] > n) why = "x must be a whole number from 0 to n";
            else if(!(v[2] >= 0 && v[2] <= 1)) why = "p must be from 0 to 1";
            else if(!(v[3] > 0 && v[3] < 1)) why = "The level must be between 0 and 1, like 0.05";
            else if(nv == 5 && v[4] != 1 && v[4] != 2 && v[4] != 3) why = "Tail: 1 for p\x11, 2 for p<, 3 for p>";
            double *w = why ? NULL : malloc((n + 1) * sizeof *w);
            if(!why && !w) why = "Not enough memory for this n";
            if(!why) {
                tl = nv == 5 ? (v[4] == 1 ? 3 : v[4] == 2 ? 1 : 2) : v[0] > n * v[2] ? 2 : v[0] < n * v[2] ? 1 : 3;
                if(!binom_test((int)v[0], n, v[2], v[3], tl == 1 ? -1 : tl == 2 ? 1 : 2, &br, w)) why = "These values do not make a binomial test";
            }
            if(why) {
                free(w);
                *code = EV_MATH;
                ev_reason = why;
                return true;
            }
            free(w);
            char t[80], a1[24], a2[24], a3[24];
            static char const *const h1[3] = { "<", ">", "\x11" };
            ev_num_text(v[2], 6, '-', a1, sizeof a1);
            if(nv < 5) {
                /* no tail given: say which one is tested and why */
                ev_num_text(n * v[2], 6, '-', a2, sizeof a2);
                snprintf(t, sizeof t, "x = %d %s np = %s: testing H1: p%s%s", (int)v[0], tl == 1 ? "<" : tl == 2 ? ">" : "=", a2,
                         h1[tl - 1], a1);
                cas_work(t, 0);
            }
            snprintf(t, sizeof t, "X~B(%d,%s)", n, a1);
            cas_work(t, 0);
            snprintf(t, sizeof t, "H0: p=%s", a1);
            cas_work(t, 0);
            snprintf(t, sizeof t, "H1: p%s%s", h1[tl - 1], a1);
            cas_work(t, 0);
            ev_num_text(br.p, 5, '-', a2, sizeof a2);
            ev_num_text(br.compare, 5, '-', a3, sizeof a3);
            bool low = tl == 1 || (tl == 3 && br.x < n * v[2]);
            snprintf(t, sizeof t, "P(X%s%d)=%s", low ? "\x10" : "\x12", br.x, a2);
            cas_work(t, 0);
            snprintf(t, sizeof t, tl == 3 ? "Compare with half the level: %s" : "Compare with the level: %s", a3);
            cas_work(t, 0);
            if(br.lo_c >= 0) {
                ev_num_text(br.lo_sig, 5, '-', a2, sizeof a2); ev_num_text(br.lo_next, 5, '-', a3, sizeof a3);
                snprintf(t, sizeof t, "P(X\x10%d)=%s  P(X\x10%d)=%s", br.lo_c, a2, br.lo_c + 1, a3);
                cas_work(t, 0);
            }
            if(br.hi_c <= n) {
                ev_num_text(br.hi_sig, 5, '-', a2, sizeof a2); ev_num_text(br.hi_next, 5, '-', a3, sizeof a3);
                snprintf(t, sizeof t, "P(X\x12%d)=%s  P(X\x12%d)=%s", br.hi_c, a2, br.hi_c - 1, a3);
                cas_work(t, 0);
            }
            char cr[48];
            if(br.lo_c >= 0 && br.hi_c <= n) snprintf(cr, sizeof cr, "X\x10%d or X\x12%d", br.lo_c, br.hi_c);
            else if(br.lo_c >= 0) snprintf(cr, sizeof cr, "X\x10%d", br.lo_c);
            else if(br.hi_c <= n) snprintf(cr, sizeof cr, "X\x12%d", br.hi_c);
            else snprintf(cr, sizeof cr, "none");
            snprintf(t, sizeof t, "Critical region: %s", cr);
            cas_work(t, 0);
            ev_num_text(br.actual, 5, '-', a2, sizeof a2);
            snprintf(t, sizeof t, "Actual significance level: %s", a2);
            cas_work(t, 0);
            cas_work(br.reject ? "In the critical region: reject H0." : "Not in the critical region: do not reject H0.", 0);
            snprintf(t, sizeof t, "There is %s evidence that p is %s %s", br.reject ? "sufficient" : "insufficient",
                     tl == 1 ? "less than" : tl == 2 ? "greater than" : "different from", a1);
            cas_work(t, 0);
            /* the answer line: p and the critical region */
            ev_num_text(br.p, 5, '-', a2, sizeof a2);
            snprintf(t, sizeof t, "p=%s, CR: %s", a2, cr);
            cursor_t c = { out, 0 };
            m2_insert_string(&c, t);
            *code = EV_OK;
            return true; }
        case OP_INTSUB: case OP_INTPARTS: case OP_INTFORM: case OP_MEANVAL: case OP_RMSVAL:
        case OP_DEPROP: case OP_DETANK: case OP_DEFORCE: case OP_DERATES: {
            /* K2: integration working and forming a differential equation (cas_k2_usage has the arguments) */
            cx e[7] = { a };
            int ne = 1;
            while(*s == ',' && ne < 7) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            r = cas_k2(op - OP_INTSUB, e, ne, &indefinite);
            ascending = op == OP_DETANK || op == OP_DERATES;            /* 200-T, 4/25-9V\xe5\xc2/100: constants first, as printed */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = cas_k2_usage[op - OP_INTSUB]; return true; }
            break; }
        case OP_LEASTN: {
            /* leastn(p, t): least n with P(at least one success) > t */
            if(*s != ',') { *code = EV_MATH; ev_reason = "leastn(p, target)"; return true; }
            s++;
            cx t = cas_parse_arg(&s);
            if(!t || cas_error) break;
            r = cas_leastn(a, t);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "p and the target must be between 0 and 1"; return true; }
            break; }
        case OP_DSOLVEC: case OP_DSOLVESYS: {
            /* dsolvec(a, b, c[, f][, L=0][, Y=1][, D=0]): aY''+bY'+cY=f, letters allowed; L: Y as x grows, Y and D: Y(0), Y'(0)
               dsolvesys(p, q, r, s[, x0, y0]): x'=px+qy, y'=rx+sy; x0, y0: x and y at T=0 */
            cx e[6];
            int ne = 0;
            while(*s == ',' && ne < 6) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(op == OP_DSOLVESYS) { if(ne == 3 || ne == 5) r = cas_dsolvesys(a, e[0], e[1], e[2], ne == 5 ? e[3] : 0, ne == 5 ? e[4] : 0); }
            else if(ne > 1) {
                int fi = ne > 2 && c_type(e[2]) != C_REL && !(c_type(e[2]) == C_SYM && c_kind(e[2]) == 11) ? 3 : 2;
                r = cas_dsolvex(a, e[0], e[1], fi == 3 ? e[2] : 0, S_X, 24, e + fi, ne - fi);
            }
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = op == OP_DSOLVEC ? "dsolvec(a, b, c[, f][, L=0][, Y=1][, D=0])" : "dsolvesys(p, q, r, s[, x(0), y(0)]): x'=px+qy, y'=rx+sy"; return true; }
            break; }
        case OP_SERIESX: case OP_BINTERM: {
            /* seriesx(f[, highest power[, x value or surd]]) / binterm((ax^m+bx^k)^n, power) */
            cx e[2];
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            int64_t k = 3;
            if(op == OP_BINTERM) { if(ne == 1) r = cas_binterm(a, v, e[0]); }
            else if(!ne || c_integer(e[0], &k)) r = cas_seriesx(a, v, (int)k, ne > 1 ? e[1] : 0);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = op == OP_BINTERM ? "binterm((ax^m+bx^k)^n, power of x)" : "seriesx(f[, highest power 1-8[, x or a surd]])"; return true; }
            ascending = true;
            break; }
        case OP_ROOTMAP: {
            /* HOMES2: rootmap(polynomial, 1 k.a / 2 a+k / 3 1/a / 4 a^2, k): Equation > Polynomial > TOOLS > Root Patterns */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int64_t kind = 0;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            if(ne == 2 && c_integer(e[0], &kind)) r = cas_rootmap(a, v, (int)kind, e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "rootmap(polynomial, 1 to 4, k)"; return true; }
            break; }
        case OP_CIS: case OP_CISBIN: case OP_ROOTPAT: {
            /* cis(term, letter, from[, to]) / cisbin(term, letter, n) / rootpat(polynomial, A, 1/A, B[, condition]) (or {A,1/A,B}) */
            static char const *const usage[] = { "cis(term, letter, from[, to]): a^k cos or sin, |r|<1", "cisbin(term, letter, n)", "rootpat(cubic or quartic, A, 1/A, B[, A>0])" };
            cx e[5], cond = 0;
            int ne = 0;
            while(*s == ',' && ne < 5) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(op == OP_ROOTPAT) {
                if(ne && c_type(e[ne - 1]) == C_REL) cond = e[--ne];
                if(ne) r = cas_rootpat(a, cas_main_symbol(a), c_type(e[0]) == C_LIST ? e[0] : c_list(e, ne), cond);
            }
            else if(ne > 1 && c_type(e[0]) == C_SYM)
                r = op == OP_CIS ? cas_cis(a, c_kind(e[0]), e[1], ne > 2 ? e[2] : c_sym(S_INF), 0) : cas_cis(a, c_kind(e[0]), c_int(0), e[1], 1);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = usage[op - OP_CIS]; return true; }
            break; }
        case OP_VTRI: case OP_LINMODEL: {
            /* vtri(A, B, C) / linmodel(1 or 2, {x1,y1}, {x2,y2}) */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int64_t k = 0;
            if(ne == 2 && op == OP_VTRI) r = cas_vtri(a, e[0], e[1]);
            if(ne == 2 && op == OP_LINMODEL && c_integer(a, &k) && (k == 1 || k == 2))
                r = c_type(e[0]) != C_LIST && c_type(e[1]) != C_LIST ? cas_linmodel_mc((int)k, e[0], e[1]) : cas_linmodel((int)k, e[0], e[1]);  /* WK1: gradient, intercept */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = op == OP_VTRI ? "vtri((a,b,c),(a,b,c),(a,b,c))" : "linmodel(1: y=ax^n or 2: y=ab^x, (x,y), (x,y))"; return true; }
            break; }
        case OP_COSRULE: case OP_COSRULEA: case OP_TRISIN: case OP_TRIGEXACT: case OP_QUADTP: case OP_GRADPT:
        case OP_VMAG: case OP_VRATIO: case OP_VPAR: case OP_VPGRAM: case OP_CEXAMPLE: case OP_NPROOF: {
            /* WK1: the AS tools whose point is the Working (cas_wk1.c) */
            cx e[4] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 4) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            char word[48];
            r = cas_wk1(op - OP_COSRULE, a, e, ne, word, sizeof word);
            if(!r && word[0] && !cas_error) {
                if(*s == ')') s++;
                cursor_t c = { out, 0 };
                m2_insert_string(&c, word);
                *code = EV_OK;
                return true;
            }
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = cas_wk1_usage[op - OP_COSRULE]; return true; }
            break; }
        case OP_RTH: {
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(ne == 2) r = cas_rth(a, e[0], e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "rth(r, n, p): whole numbers r <= n"; return true; }
            break; }
        case OP_CIRCLE:
            r = cas_circle(a);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Not a circle in X and Y"; return true; }
            break;
        case OP_CIRCLE3: {
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(ne != 2) { *code = EV_MATH; ev_reason = "circle3((x,y),(x,y),(x,y))"; return true; }
            r = cas_circle3(a, e[0], e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "The points are on a line"; return true; }
            break; }
        case OP_TRANSF: {
            /* transf(f, g): y=f(x) to y=g(x) */
            if(*s != ',') { *code = EV_MATH; ev_reason = "transf(f, g)"; return true; }
            s++;
            cx b = cas_parse_arg(&s);
            if(!b || cas_error) break;
            if(*s == ')') s++;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            int k = cas_transf(a, b, v);
            static char const *const word[8] = { "Not Found", "Translation", "Stretch (y)", "Stretch (x)",
                "Reflection (x-axis)", "Reflection (y-axis)", "Same Curve", "Stretch (y), Translation" };
            cursor_t c = { out, 0 };
            m2_insert_string(&c, word[k]);
            *code = EV_OK;
            return true; }
        case OP_FIXEDPT: {
            /* fixedpt(g, x0[, steps]) */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int64_t k = 6;
            if(ne < 1 || (ne == 2 && (!c_integer(e[1], &k) || k < 1 || k > 30))) { *code = EV_MATH; ev_reason = "fixedpt(g, start[, steps up to 30])"; return true; }
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            r = cas_fixedpt(a, v, e[0], (int)k, cas_iter_first);       /* PFIX3: x0 or x1 */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "fixedpt(g, start[, steps up to 30])"; return true; }
            break; }
        case OP_ZSOLVE:
            r = cas_zsolve(a);
            if(!r && !cas_error) {
                *code = EV_MATH;
                /* UX3: the old reason ("Use Z for z") was shown when Z was used too */
                ev_reason = c_free_of(a, 25) && c_free_of(a, 22) ? "Use Z for z and W for z* (X and Y are taken)"
                          : "zsolve does z and z* equations.\nFor z to a power = w: EXE, a+bi";
                return true;
            }
            if(r && c_type(r) == C_LIST && c_n(r) == 0) {
                if(*s == ')') s++;
                cursor_t c = { out, 0 };
                m2_insert_string(&c, "No Solution");
                *code = EV_OK;
                return true;
            }
            break;
        case OP_PCART: case OP_PAREA: {
            /* pcart(x(T), y(T)) / parea(x(T), y(T), from, to) */
            cx e[3] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 3) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int t = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : cas_main_symbol(e[0]);
            if(t < 0 || (op == OP_PCART ? ne != 1 && ne != 3 : ne != 3)) { *code = EV_MATH; ev_reason = op == OP_PCART ? "pcart(x in T, y in T)" : "parea(x in T, y in T, from, to)"; return true; }
            if(op == OP_PCART) { cas_pcart_lo = ne == 3 ? e[1] : 0; cas_pcart_hi = ne == 3 ? e[2] : 0; }     /* PFIX4: For T from, to */
            r = op == OP_PCART ? cas_pcart(a, e[0], t) : cas_parea(a, e[0], t, e[1], e[2]);
            cas_pcart_lo = cas_pcart_hi = 0;
            if(!r && op == OP_PCART && cas_pcart_why) { cas_error = 0; *code = EV_MATH; ev_reason = cas_pcart_why; return true; }   /* UX7 */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Cannot take t out / no exact integral"; return true; }
            break; }
        case OP_VANGLE: case OP_VMEET: case OP_VPLANE: case OP_VDIST: {
            cx e[3] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 3) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int need = op == OP_VANGLE ? 1 : op == OP_VMEET ? 3 : 2;
            char const *use = op == OP_VANGLE ? "vangle((a,b,c),(d,e,f))" : op == OP_VMEET ? "vmeet(point1, dir1, point2, dir2)"
                            : op == OP_VPLANE ? "vplane(P, Q, R)" : "vdist(point, line point, line direction)";
            if(ne != need) { *code = EV_MATH; ev_reason = use; return true; }
            int kind = 0;
            if(op == OP_VANGLE) r = cas_vangle(a, e[0]);
            if(op == OP_VMEET) r = cas_vmeet(a, e[0], e[1], e[2], &kind);
            if(op == OP_VPLANE) r = cas_vplane(a, e[0], e[1]);
            if(op == OP_VDIST) r = cas_vdist(a, e[0], e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = use; return true; }
            if(op == OP_VMEET && kind) {
                if(*s == ')') s++;
                cursor_t c = { out, 0 };
                m2_insert_string(&c, kind == 1 ? "Parallel" : "Skew (Do Not Meet)");
                *code = EV_OK;
                return true;
            }
            break; }
        case OP_MDET:
            r = cas_mdet(a);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Give ((row),(row)): a square of up to 4 x 4"; return true; }
            break;
        case OP_MINV:
            r = cas_minv(a);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Give ((row),(row)): 2 x 2 or 3 x 3"; return true; }
            if(!r && cas_error == CAS_MATH) { *code = EV_MATH; ev_reason = "det=0: no inverse"; return true; }
            break;
        case OP_DTABLE: {
            /* dtable({x values}, {probabilities}) */
            if(*s != ',') { *code = EV_MATH; ev_reason = "dtable((x values), (probabilities))"; return true; }
            s++;
            cx ps = cas_parse_arg(&s);
            if(!ps || cas_error) break;
            r = cas_dtable(a, ps);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Two lists of the same length; at most one letter"; return true; }
            break; }
        case OP_CPDF: {
            /* cpdf(f, from, to) */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(ne != 2) { *code = EV_MATH; ev_reason = "cpdf(f, from, to)"; return true; }
            int v = c_free_of(a, S_X) ? cas_main_symbol(a) : S_X;
            r = cas_cpdf(a, v < 0 ? S_X : v, e[0], e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "No exact integral, or no k that makes the total 1"; return true; }
            break; }
        case OP_FNRANGE: {
            /* fnrange(f, a, b): the range for a <= x <= b. PFIX2: a or b left out (or infinity): no end that way,
               fnrange(f): all real x; an end where f is undefined is left out (the limit there) */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) {
                s++;
                if(*s == ',' || *s == ')' || !*s) { e[ne++] = 0; continue; }
                e[ne] = limit_arg(&s);
                if(!e[ne] || cas_error) break;
                if(c_type(e[ne]) == C_SYM && c_kind(e[ne]) == S_INF) e[ne] = 0;
                else if(!c_free_of(e[ne], S_INF)) e[ne] = 0;
                ne++;
            }
            if(cas_error) break;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            r = cas_fnrange(a, v, e[0], e[1]);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = cas_range_why ? cas_range_why : "No range found"; return true; }
            break; }
        case OP_COMPOSE: {
            /* PFIX2: compose(g, f) = g(f(x)) */
            if(*s != ',') { *code = EV_MATH; ev_reason = "compose(outer g, inner f)"; return true; }
            s++;
            cx fi = cas_parse_arg(&s);
            if(!fi || cas_error) break;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : cas_main_symbol(fi) >= 0 ? cas_main_symbol(fi) : S_X;
            r = cas_compose(a, fi, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Cannot put f into g"; return true; }
            break; }
        case OP_FIRSTP: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v < 0 || cas_error) break;
            r = cas_firstp(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "No derivative found"; return true; }
            break; }
        case OP_FACTORTHM: {
            /* factorthm(p, a): is (x - a) a factor */
            if(*s != ',') { *code = EV_MATH; ev_reason = "factorthm(polynomial, value)"; return true; }
            s++;
            cx at = cas_parse_arg(&s);
            if(!at || cas_error) break;
            if(*s == ')') s++;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            cx rem = 0;
            int ok = cas_factorthm(a, v, at, &rem);
            if(ok < 0) break;
            cursor_t c = { out, 0 };
            m2_insert_string(&c, ok ? "Factor" : "Not a Factor");
            *code = EV_OK;
            return true; }
        case OP_INDUCT: {
            /* induct(term in r, sum formula in n) */
            if(*s != ',') { *code = EV_MATH; ev_reason = "induct(term in r, sum to n)"; return true; }
            s++;
            cx fn = cas_parse_arg(&s);
            if(!fn || cas_error) break;
            if(*s == ')') s++;
            int rv = cas_main_symbol(a), nv = cas_main_symbol(fn);
            if(rv < 0 || nv < 0) { *code = EV_MATH; ev_reason = "The term needs a letter (r) and the formula one (n)"; return true; }
            int ok = cas_induct(a, rv, fn, nv);
            cursor_t c = { out, 0 };
            m2_insert_string(&c, ok == 1 ? "Proved" : ok == 0 ? "Step Fails" : "False for n=1");
            *code = EV_OK;
            return true; }
        case OP_STATPTS: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v < 0 || cas_error) break;
            if(!c_free_of(a, S_X) && !c_free_of(a, 24) && v == S_X) {
                /* PFIX4: a curve in x and Y (x^2Y+4Y^3=8x): implicit differentiation */
                r = cas_statpts_implicit(a, S_X, 24);
                if(!r && !cas_error) { *code = EV_MATH; ev_reason = "dy/dx=0 cannot be solved exactly on this curve"; return true; }
            }
            else r = cas_statpts(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "dy/dx=0 cannot be solved exactly"; return true; }
            if(r && c_n(r) == 0) {
                cursor_t c = { out, 0 };
                m2_insert_string(&c, "No Stationary Points");
                *code = EV_OK;
                return true;
            }
            break; }
        case OP_SHOWTHAT: {
            /* showthat(start, printed result): named steps that end on it */
            if(*s != ',') { *code = EV_MATH; ev_reason = "showthat(start, the result to reach)"; return true; }
            s++;
            cx b = cas_parse_arg(&s);
            if(!b || cas_error) break;
            if(*s == ')') s++;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : cas_main_symbol(b);
            double w = 0;
            int ok = cas_showthat(a, b, v, &w);
            char t[64], num[24];
            ev_num_text(w, 6, '-', num, sizeof num);
            if(ok == 0) { snprintf(t, sizeof t, "They differ at %s", num); cas_work(t, 0); }
            cursor_t c = { out, 0 };
            m2_insert_string(&c, ok == 1 ? "Shown" : ok == 2 ? "Equal, Not Shown" : ok == 0 ? "Not Equal" : "Cannot Reach Form");
            *code = EV_OK;
            return true; }
        case OP_LIMIT: {
            /* limit(f, a) or limit(f, x, a), a finite */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = limit_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            cx at = ne == 1 ? e[0] : 0;
            if(ne == 2 && c_type(e[0]) == C_SYM && c_kind(e[0]) != S_INF) { v = c_kind(e[0]); at = e[1]; }
            if(at && isinf(cas_eval(at, NULL))) {
                /* CQ1: as x goes to infinity */
                int st = 0;
                r = cas_limit_inf(cas_simplify(a), v, cas_eval(at, NULL) > 0 ? 1 : -1, &st);
                if(st == 1) { *code = EV_MATH; ev_reason = "No finite limit"; return true; }
                if(!r && !cas_error) { *code = EV_MATH; ev_reason = "No limit found"; return true; }
                if(r) cas_work("From the values as x grows", 0);
                break;
            }
            if(at) r = cas_limit(a, v, at);
            if(!r && at && !cas_error) {
                /* CQ1: no rule fits: the values either side */
                r = cas_limit_num(a, v, at);
                if(r) cas_work("From the values close to it on both sides", 0);
            }
            if(!r && at && cas_error == CAS_MATH) { *code = EV_MATH; ev_reason = "No finite limit"; return true; }
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = at ? "No limit found" : "limit(f, value) or limit(f, x, value)"; return true; }
            break; }
        case OP_INVERSE: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v < 0 || cas_error) break;
            r = cas_inverse(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Cannot make x the subject"; return true; }
            break; }
        case OP_TEXPAND: r = cas_trigexpand(a); break;
        case OP_RATIONALISE:
            r = cas_rationalise(a);
            if(!r && !cas_error) { cas_work("No surd left in the bottom", 0); r = cas_simplify(a); }
            break;
        case OP_LOGCOMBINE:
            r = cas_logcombine(a);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = typed_logs ? "No two logs of one base to combine" : "No ln terms to combine"; return true; }
            break;
        case OP_SIGNCHANGE: {
            /* signchange(f, a, b): f(a), f(b), and is there a root between */
            cx e[2] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 2) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            if(ne != 2) { *code = EV_MATH; ev_reason = "signchange(f, a, b)"; return true; }
            if(*s == ')') s++;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            double fa, fb;
            bool jump;
            int k = cas_signchange(a, v, e[0], e[1], &fa, &fb, &jump);
            if(k < 0) { *code = EV_MATH; ev_reason = "f has no value at a or b"; return true; }
            char t[72], na[24], nb[24], xa[24], xb[24];
            ev_num_text(cas_eval(e[0], NULL), 6, '-', xa, sizeof xa);
            ev_num_text(cas_eval(e[1], NULL), 6, '-', xb, sizeof xb);
            ev_num_text(fa, 6, '-', na, sizeof na);
            ev_num_text(fb, 6, '-', nb, sizeof nb);
            snprintf(t, sizeof t, "f(%s)=%s", xa, na); cas_work(t, 0);
            snprintf(t, sizeof t, "f(%s)=%s", xb, nb); cas_work(t, 0);
            if(jump) cas_work("f is not continuous between them: no conclusion", 0);
            else if(k) cas_work("Continuous and the sign changes: a root lies between", 0);
            else cas_work("Same sign: no root shown (there may be an even number)", 0);
            cursor_t c = { out, 0 };
            m2_insert_string(&c, jump ? "Not Continuous" : k ? "Sign Change" : "No Sign Change");
            *code = EV_OK;
            return true; }
        case OP_COMPSQ: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v >= 0 && !cas_error) r = cas_compsq(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Give a quadratic"; return true; }
            break; }
        case OP_POLYDIV: case OP_PARAMDIFF: case OP_VERIFY: case OP_SUMSERIES: case OP_NEWTON: case OP_TRAP: {
            /* further arguments, all expressions */
            cx e[4] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 4) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            int v = cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X;
            int64_t k = 0;
            char const *usage = NULL;
            if(op == OP_POLYDIV) { if(ne == 1) r = cas_polydiv(a, e[0], v); usage = "polydiv(polynomial, divisor)"; }
            if(op == OP_PARAMDIFF) {
                if(ne == 1) { if(cas_main_symbol(a) < 0) v = cas_main_symbol(e[0]); r = cas_paramdiff(a, e[0], v < 0 ? 19 : v); }
                usage = "paramdiff(x in t, y in t)";
            }
            if(op == OP_SUMSERIES) {
                /* sumseries(f, r, from, to): the second argument is the letter summed over */
                if(ne == 3 && c_type(e[0]) == C_SYM) r = cas_sumseries(a, c_kind(e[0]), e[1], e[2]);
                usage = "sumseries(term, letter, from, to)";
            }
            if(op == OP_NEWTON) {
                k = 5;
                if(ne >= 1 && (ne < 2 || (c_integer(e[1], &k) && k >= 1 && k <= 20))) r = cas_newton(a, v, e[0], (int)k, cas_iter_first);    /* PFIX3: x0 or x1 */
                usage = "newton(f, start[, steps up to 20])";
            }
            if(op == OP_TRAP) {
                if(ne == 3 && c_integer(e[2], &k) && k >= 1 && k <= 200) r = cas_trap(a, v, e[0], e[1], (int)k);
                usage = "trap(f, from, to, strips)";
            }
            if(op == OP_VERIFY) {
                usage = "verify(left side, right side)";
                if(ne == 1) {
                    if(v < 0 || cas_main_symbol(a) < 0) v = cas_main_symbol(e[0]);
                    double w = 0;
                    int ok = cas_verify(a, e[0], v, &w);
                    if(*s == ')') s++;
                    char t[64], num[24];
                    ev_num_text(w, 6, '-', num, sizeof num);
                    if(ok == 1) snprintf(t, sizeof t, "Identity");
                    else if(ok == 2) { snprintf(t, sizeof t, "Identity"); cas_work("Equal at every value tried (not proved by algebra)", 0); }
                    else snprintf(t, sizeof t, "Not an identity");
                    if(!ok) { char u[64]; snprintf(u, sizeof u, "They differ at %s", num); cas_work(u, 0); }
                    cursor_t c = { out, 0 };
                    m2_insert_string(&c, t);
                    *code = EV_OK;
                    return true;
                }
            }
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = usage; return true; }
            break; }
        case OP_IMPLICIT: {
            /* implicit(F(x, Y) = 0): dY/dx */
            if(!cas_error) r = cas_implicit(a, S_X, 24);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Give an equation in x and Y"; return true; }
            break; }
        case OP_DSOLVE: {
            /* dsolve(f[, x0, y0]): dY/dx = f(x, Y) */
            cx x0 = 0, y0 = 0;
            if(*s == ',') { s++; x0 = cas_parse_arg(&s); if(*s != ',') break; s++; y0 = cas_parse_arg(&s); if(!x0 || !y0) break; }
            if(cas_error) break;
            int dep = 0, ind = 0;
            cx formed = cas_de_take(a, &dep, &ind);      /* dsolve(Ans) after deprop, detank, deforce, derates */
            if(formed) a = formed;
            r = cas_dsolve(a, S_X, 24, x0, y0);
            if(r && formed && !cas_error) r = cas_de_back(r, dep, ind);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Not separable or linear in Y"; return true; }
            break; }
        case OP_DSOLVE2: {
            /* dsolve2(a, b, c[, f[, Y(0), Y'(0)]]): a Y'' + b Y' + c Y = f(x) */
            cx e[5] = { 0 };
            int ne = 0;
            while(*s == ',' && ne < 5) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error || ne < 2) break;
            r = cas_dsolve2(a, e[0], e[1], ne > 2 ? e[2] : 0, S_X, 24, ne > 4 ? e[3] : 0, ne > 4 ? e[4] : 0);
            if(!r && !cas_error && ne < 5) { cas_work_reset(); r = cas_dsolvex(a, e[0], e[1], ne > 2 ? e[2] : 0, S_X, 24, e, 0); }   /* letters in a, b, c */
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "a, b, c must be numbers; f: polynomial, e^kx, sin, cos"; return true; }
            break; }
        case OP_RFORM: {
            /* rform(a sin x + b cos x[, x[, k]]): k 1 R sin(x+a), 2 R sin(x-a), 3 R cos(x+a), 4 R cos(x-a) */
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            int64_t k = 0;
            if(*s == ',') { s++; cx kk = cas_parse_arg(&s); if(!kk || !c_integer(kk, &k) || k < 1 || k > 4) { *code = EV_MATH; ev_reason = "Form 1 Rsin(x+a), 2 Rsin(x-a), 3 Rcos(x+a), 4 Rcos(x-a)"; return true; } }
            if(v < 0 || cas_error) break;
            cx half = ev_angle == ANGLE_DEG ? c_int(180) : ev_angle == ANGLE_GRA ? c_int(200) : c_sym(S_PI);
            r = cas_rform(a, v, (int)k, half);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = cas_rform_why ? cas_rform_why : "Give a sin(x) + b cos(x)"; return true; }
            if(r && cas_rform_why) snprintf(cas_note, sizeof cas_note, "%s", cas_rform_why);   /* UX7: signed alpha; the form that fits */
            break; }
        case OP_PARTFRAC: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            if(v < 0 || cas_error) break;
            r = cas_partfrac(a, v);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Not a fraction with a bottom that factorises"; return true; }
            break; }
        case OP_SIMULT: {
            /* simult(eq, eq[, eq]) */
            cx e[3] = { a };
            int ne = 1, st = 0;
            while(*s == ',' && ne < 3) { s++; e[ne] = cas_parse_arg(&s); if(!e[ne]) break; ne++; }
            if(cas_error) break;
            r = cas_simult(e, ne, &st);
            if(!r && !cas_error) { *code = EV_MATH; ev_reason = "Give 2 or 3 equations in as many unknowns"; return true; }
            if(r && st) {
                cursor_t c = { out, 0 };
                m2_insert_string(&c, st == 1 ? "Infinitely Many Solutions" : "No Solution");
                *code = EV_OK;
                return true;
            }
            break; }
        case OP_TRIGSOLVE: {
            /* trigsolve(eq[, x[, from, to]]): every root in the interval, in the angle unit */
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            cx half = ev_angle == ANGLE_DEG ? c_int(180) : ev_angle == ANGLE_GRA ? c_int(200) : c_sym(S_PI);
            cx lo = c_int(0), hi = c_mul(c_int(2), half);
            if(*s == ',') { s++; lo = cas_parse_arg(&s); if(*s != ',') break; s++; hi = cas_parse_arg(&s); }
            if(v < 0 || !lo || !hi || cas_error) break;
            r = cas_trigsolve(a, v, lo, hi, half);
            if(r && !cas_error && c_n(r) == 0) {
                cursor_t c = { out, 0 };
                m2_insert_string(&c, "No Solution");
                *code = EV_OK;
                return true;
            }
            break; }
        case OP_INTEGRATE: {
            int v = arg_symbol(&s, cas_main_symbol(a) >= 0 ? cas_main_symbol(a) : S_X);
            cx lo = 0, hi = 0;
            if(*s == ',') { s++; lo = limit_arg(&s); if(*s == ',') { s++; hi = limit_arg(&s); } if(!hi) lo = 0; }
            if(v < 0 || cas_error) break;
            if(hi) {
                /* CQ1: between limits: |..| split at its zeros, an infinite limit as the limit of F(x) */
                int st = 0;
                r = cas_defint(a, v, lo, hi, &st);
                if(st == 1 && !cas_error) {
                    cursor_t c = { out, 0 };
                    m2_insert_string(&c, "Diverges");
                    *code = EV_OK;
                    return true;
                }
                if(!r && !cas_error && st != 3 && (cas_has_letter(lo) || cas_has_letter(hi))) {
                    /* AS2: a letter as a limit (the integral from 1 to k = 18): F(k) - F(1) */
                    cx F = cas_integrate(a, v);
                    if(F && !cas_error) {
                        cas_work("F(x)=", F);
                        r = cas_simplify(c_sub(cas_subst(F, v, hi), cas_subst(F, v, lo)));
                        if(r && !cas_error) r = cas_simplify(cas_tidy(r));
                        cas_work("F(b)-F(a)=", r);
                        break;
                    }
                }
                if(!r && !cas_error) {
                    *code = EV_MATH;
                    ev_reason = st == 3 ? "The function is undefined between the limits" : "No exact integral found";
                    return true;
                }
                break;
            }
            r = cas_integrate(a, v);
            if(!r) {
                if(!cas_error) { *code = EV_MATH; ev_reason = "No exact integral. A decimal:\nCATALOG > Function Analysis > \xe6\xbb"; return true; }
                break;
            }
            if(!hi) {
                indefinite = true;
                if(cas_work_n()) cas_work_text("", "= \x06" "0+c", &r, 1);     /* PFIX1: the constant, as the answer is written */
                break;
            }
            if(!definite_ok(a, v, lo, hi)) { *code = EV_MATH; ev_reason = "The function is undefined between the limits"; return true; }
            cas_work("F(x)=", r);
            r = cas_simplify(c_sub(cas_subst(r, v, hi), cas_subst(r, v, lo)));
            if(r && !cas_error) r = cas_simplify(cas_tidy(r));          /* CQ1: -ln(|sqrt(2)/2|) is ln(2)/2 */
            cas_work("F(b)-F(a)=", r);
            break; }
        }
    }
    if(*s == ')') s++;
    if(!r || *s || cas_error) {
        /* UX3: a cause only when it is known (1/0 typed); otherwise what failed and the other route */
        if(cas_error == CAS_MATH) { *code = EV_MATH; ev_reason = typed_why ? typed_why : cant_do(op, a); }
        if(cas_error == CAS_MEMORY) { *code = EV_MATH; ev_reason = "The expression is too large to work on"; }
        return true;
    }
    cas_last = r;
    if(!cas_keep_ans) cas_set_ans(r);
    work_ascending = ascending;
    cas_show_logb = typed_logs && (op == OP_LOGCOMBINE || op == OP_SIMPLIFY);     /* PFIX4: log_3 2, not ln 2/ln 3 */
    cas_show_ascending = ascending;
    cas_show(r, out);
    cas_show_ascending = false;
    if(op == OP_STATPTS && c_type(r) == C_LIST) {
        /* UX4: each point labelled: max (-1, 10)  min (3, -22) (Ans keeps the list) */
        m2_clear(out);
        cursor_t c = { out, 0 };
        for(int i = 0; i < c_n(r) && i < 8; i++) {
            cx p = c_arg(r, i);
            if(c_type(p) != C_LIST || c_n(p) != 2) continue;
            char k = cas_statpts_kind[i];
            if(i) m2_insert_string(&c, "  ");
            m2_insert_string(&c, k == 'M' ? "max " : k == 'm' ? "min " : k == 'i' ? "inflection " : "");
            m2_insert_char(&c, '(');
            for(int j = 0; j < 2; j++) {
                expr_t *t = m2_new(NULL, 0, false);
                if(!t) break;
                cas_show(c_arg(p, j), t);
                m2_insert_expr(&c, t);
                m2_free(t);
                if(!j) m2_insert_string(&c, ", ");
            }
            m2_insert_char(&c, ')');
        }
    }
    if(indefinite) {                          /* + C, after the terms */
        cursor_t c = { out, out->n };
        m2_insert_string(&c, "+C");
    }
    *code = EV_OK;
    return true;
}

expr_t **cas_work_rows;
int cas_work_nrows;

/* the logged method lines as rows for Calculate's Working viewer */
/* UX4: a value in a taught line needs brackets: a sum, a negative, or anything not one symbol or
   number raised to a power */
static bool ref_brackets(cx a, bool powered)
{
    int t = c_type(a);
    if(t == C_ADD) return true;
    bool neg = false;
    if(t == C_NUM || t == C_FLT) neg = cas_eval(a, NULL) < 0;
    else if(t == C_MUL && c_n(a) && (c_type(c_arg(a, 0)) == C_NUM || c_type(c_arg(a, 0)) == C_FLT)) neg = cas_eval(c_arg(a, 0), NULL) < 0;
    if(neg) return true;
    if(!powered) return false;
    int64_t p, q;
    if(t == C_NUM) return !c_rational(a, &p, &q) || q != 1;
    return t != C_FLT && t != C_SYM;
}

static void put_taught(cursor_t *c, int i)
{
    char const *t = cas_work_txt(i);
    char run[100];
    int n = 0, depth = 0;
    unsigned char last = 0;                                 /* the last thing put in that is not a space */
    bool slot = false, slot_was = false;                    /* PFIX1: just inside a fraction's top or bottom */
    while(1) {
        unsigned char ch = (unsigned char)*t;
        if(ch == ' ' && depth > 0) { t++; continue; }      /* no spaces inside a fraction, power or root */
        if(ch && ch > 6) {
            int len = (ch == 0xE5 || ch == 0xE6 || ch == 0xE7 || ch == 0x7F || ch == 0xF7) && t[1] ? 2 : 1;
            if(n + len < (int)sizeof run) { memcpy(run + n, t, len); n += len; }
            if(ch != ' ') { last = len == 1 ? ch : (ch == 0xE6 && (unsigned char)t[1] == 0xB1) ? '=' : 'a'; slot = false; }     /* PFIX1: after "≈" as after "=" */
            t += len;
            continue;
        }
        if(n) { run[n] = 0; m2_insert_string(c, run); n = 0; }
        if(!ch) break;
        t++;
        if(ch == 1) { m2_insert_template(c, IT_FRAC); depth++; slot = true; continue; }     /* PFIX1: a value alone on top or below needs no brackets */
        else if(ch == 2) { m2_right(c); slot = true; continue; }
        slot_was = slot;
        slot = false;
        if(ch == 3) { m2_right(c); depth--; }
        else if(ch == 4) { m2_insert_template(c, IT_POW); depth++; }
        else if(ch == 5) { m2_insert_template(c, IT_SQRT); depth++; }
        else if(ch == 6 && *t) {
            cx v = cas_work_ref(i, (unsigned char)*t++ - '0');
            if(!v) continue;
            expr_t *e = m2_new(NULL, 0, false);
            if(!e) continue;
            cas_show(v, e);
            /* (after "=", ",", ":" or "(" a value needs no brackets unless it is raised to a power) */
            bool sep = !last || last == '=' || last == ',' || last == ':' || last == '(' || last == '|';     /* PFIX3: |-3pi| */
            bool br = ref_brackets(v, *t == 4) && (*t == 4 || !sep) && !(slot_was && (*t == 2 || *t == 3));
            last = 'a';
            if(br) m2_insert_char(c, '(');
            m2_insert_expr(c, e);
            if(br) m2_insert_char(c, ')');
            m2_free(e);
        }
    }
}

void cas_work_row_text(int i, char *out, int size)
{
    out[0] = 0;
    expr_t *row = m2_new(NULL, 0, false);
    if(!row) return;
    bool w0 = cas_show_work, p0 = cas_show_posfirst;      /* PFIX1: as cas_render_work shows it */
    cas_show_work = true;
    cas_show_posfirst = work_posfirst;
    cursor_t c = { row, 0 };
    put_taught(&c, i);
    m2_to_linear(row, out, size);
    m2_free(row);
    cas_show_work = w0;
    cas_show_posfirst = p0;
}

static void render_work_(void);
void cas_render_work(void)
{
    bool w0 = cas_show_work, p0 = cas_show_posfirst;
    cas_show_work = true;
    cas_show_posfirst = work_posfirst;
    render_work_();
    cas_show_work = w0;
    cas_show_posfirst = p0;
}
static void render_work_(void)
{
    int n = cas_work_n();
    if(!n) return;
    expr_t **rows = malloc(2 * n * sizeof *rows);
    if(!rows) return;
    int o = 0;
    for(int i = 0; i < n; i++) {
        expr_t *row = m2_new(NULL, 0, false);
        if(cas_work_txt(i)[0]) {                    /* UX4: "label: the taught line" */
            cursor_t c = { row, 0 };
            m2_insert_string(&c, cas_work_label(i));
            size_t ll = strlen(cas_work_label(i));
            if(ll) m2_insert_char(&c, ' ');
            put_taught(&c, i);
            rows[o++] = row;
            continue;
        }
        if(cas_work_expr(i)) cas_show(cas_work_expr(i), row);
        int ew, u, d, lw;
        m2_measure(row, &ew, &u, &d);
        char const *l = cas_work_label(i);
        size_t len = strlen(l);
        expr_t *lab = m2_new(NULL, 0, false);
        cursor_t lc = { lab, 0 };
        m2_insert_string(&lc, l);
        m2_measure(lab, &lw, &u, &d);
        if(0 && cas_work_expr(i) && lw + 16 + ew > 370 && ew <= 370 && len) {     /* UX4: the viewer wraps rows itself */
            rows[o++] = lab;                    /* label and expression do not fit on one row: two rows */
            rows[o++] = row;
            continue;
        }
        m2_free(lab);
        cursor_t c = { row, 0 };
        m2_insert_string(&c, l);
        if(cas_work_expr(i) && len && (l[len - 1] != '=' || (len > 1 && l[len - 2] == ' '))) m2_insert_char(&c, ' ');     /* ("x=", "x = ") */
        rows[o++] = row;
    }
    cas_work_rows = rows;
    cas_work_nrows = o;
}

char cas_note[48];
char cas_area_note[48], cas_area_note_dec[48];

/* PFIX3: a short line's brackets around a lone number or pi go: (pi)/(2) is pi/2 */
static void unbracket(char *t)
{
    for(char *p = t; *p; p++) {
        if(*p != '(') continue;
        unsigned char b = p > t ? (unsigned char)p[-1] : ' ';
        if((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')) continue;      /* sin( and the like */
        char *q = p + 1;
        while(*q && ((*q >= '0' && *q <= '9') || *q == '.' || ((unsigned char)*q == 0xE6 && q[1] == 0x4F))) q += (unsigned char)*q == 0xE6 ? 2 : 1;
        if(*q != ')' || q == p + 1) continue;
        memmove(q, q + 1, strlen(q + 1) + 1);
        memmove(p, p + 1, strlen(p + 1) + 1);
        p--;
    }
}

/* PFIX3: the line under the answer when the curve crosses the x-axis between the limits:
   "Area (crosses at pi/2) = 4pi", and with decimals for FORMAT */
static void area_note(void)
{
    if(!cas_area_n || !cas_area_val) return;
    for(int dec = 0; dec < 2; dec++) {
        char *dst = dec ? cas_area_note_dec : cas_area_note;
        for(int form = 0; form < 2; form++) {
            cx ref[5];
            char t[100], out[120] = "";
            int len = snprintf(t, sizeof t, form ? "Area (crosses the x-axis) = " : "Area (crosses at "), n = 0;
            for(int j = 0; !form && j < cas_area_n && j < 3; j++) {
                len += snprintf(t + len, sizeof t - len, j ? ", \x06%c" : "\x06%c", '0' + n);
                ref[n++] = dec ? c_flt(cas_eval(cas_area_x[j], NULL)) : cas_area_x[j];
            }
            if(!form && cas_area_n > 3) len += snprintf(t + len, sizeof t - len, ", ...");
            snprintf(t + len, sizeof t - len, form ? "\x06%c" : ") = \x06%c", '0' + n);
            ref[n++] = dec ? c_flt(cas_eval(cas_area_val, NULL)) : cas_area_val;
            int nw = cas_work_n();
            cas_work_text("", t, ref, n);
            if(cas_work_n() <= nw) return;
            cas_work_row_text(nw, out, sizeof out);
            cas_work_trim(nw);
            unbracket(out);
            for(char *q = out; *q; q++) if((unsigned char)*q == 0xB9) *q = '/';      /* the menu font draws its divide as a divide sign */
            if(out[0] && strlen(out) < sizeof cas_area_note) { strcpy(dst, out); break; }
        }
    }
}

/* UX3: SHIFT EXE after a symbolic answer: its numbers as decimals ({3+ln(14314)/ln(5)} -> {8.945549862});
   letters and non-real parts stay as they are. false: no symbolic answer to show */
static cx to_dec(cx a)
{
    int t = c_type(a);
    if(t == C_LIST || t == C_REL) {
        int n = c_n(a);
        cx v[n > 0 ? n : 1];
        for(int i = 0; i < n; i++) v[i] = to_dec(c_arg(a, i));
        return t == C_LIST ? c_list(v, n) : c_rel(c_kind(a), v[0], v[1]);
    }
    bool constant = true;
    for(int q = 0; q < S_COUNT; q++) if(q != S_PI && q != S_E && !c_free_of(a, q)) constant = false;
    if(!constant && (t == C_ADD || t == C_MUL || t == C_FN || t == C_POW) && c_n(a) <= 24) {
        /* UX4: the numbers inside an expression in x (sqrt(17)cos(x+atan(4)) -> 4.123105626cos(x+1.325817664));
           a power's whole-number exponent stays */
        int n = c_n(a);
        cx v[24];
        for(int i = 0; i < n; i++) v[i] = to_dec(c_arg(a, i));
        if(t == C_POW) {
            int64_t p, q;
            if(c_rational(c_arg(a, 1), &p, &q) && q == 1) v[1] = c_arg(a, 1);
            return c_pow(v[0], v[1]);
        }
        if(t == C_FN) return c_fn(c_kind(a), v[0]);
        return t == C_ADD ? c_sum(v, n) : c_prod(v, n);
    }
    if(!constant || t == C_FLT) return a;
    int64_t whole;
    if(t == C_NUM && c_integer(a, &whole)) return a;        /* PFIX1: whole numbers stay: r(1-r), not r(-1r+1) */
    double d = cas_eval(a, NULL);
    return isfinite(d) ? c_flt(d) : a;
}
cx cas_to_decimal(cx a) { return to_dec(a); }

bool cas_line_decimal(expr_t *out)
{
    if(!cas_ans_symbolic()) return false;
    cx a = cas_parse("Ans");
    if(!a || cas_error) return false;
    cx d = to_dec(a);
    if(cas_error) return false;
    m2_clear(out);
    cas_show(d, out);
    return true;
}

/* UX4: FORMAT on any symbolic answer in the history: its numbers as decimals (false: none to turn) */
bool cas_expr_decimal(expr_t const *in, expr_t *out)
{
    static char a[400];
    m2_to_ascii(in, a, sizeof a);
#ifdef M2_HOST
    if(getenv("DECDBG")) fprintf(stderr, "DEC [%s]\n", a);
#endif
    if(!cas_init(0, 0, 0)) return false;
    cas_reset();
    cas_angle_unit = ev_angle == ANGLE_DEG ? 1 : ev_angle == ANGLE_GRA ? 2 : 0;
    if(!strncmp(a, "max", 3) || !strncmp(a, "min", 3) || !strncmp(a, "inflection", 10)) {
        /* statpts' labelled points: each (x, y) in decimals, the words kept */
        m2_clear(out);
        cursor_t c = { out, 0 };
        bool any = false;
        for(char const *p = a; *p; ) {
            if(*p != '(') {
                char w[2] = { *p == ' ' && p[1] == ' ' ? ' ' : *p, 0 };
                m2_insert_string(&c, w);
                p++;
                continue;
            }
            char const *q = p;
            for(int depth = 0; *q; q++) {
                if(*q == '(') depth++;
                if(*q == ')' && --depth == 0) break;
            }
            if(!*q || q - p > 180) return false;
            /* the two numbers between the brackets, split at the comma outside any bracket */
            char const *cm = NULL;
            int dp = 0;
            for(char const *r = p + 1; r < q; r++) {
                if(*r == '(' || *r == '{') dp++;
                if(*r == ')' || *r == '}') dp--;
                if(*r == ',' && !dp) { cm = r; break; }
            }
            if(!cm) return false;
            cx d[2];
            for(int j = 0; j < 2; j++) {
                char g[200];
                char const *b0 = j ? cm + 1 : p + 1, *b1 = j ? q : cm;
                while(*b0 == ' ') b0++;
                memcpy(g, b0, b1 - b0);
                g[b1 - b0] = 0;
                cx e = cas_parse(g);
                if(!e || cas_error) return false;
                d[j] = to_dec(e);
                if(c_cmp(d[j], e)) any = true;
            }
            m2_insert_char(&c, '(');
            for(int j = 0; j < 2; j++) {
                expr_t *t = m2_new(NULL, 0, false);
                if(!t) return false;
                cas_show(d[j], t);
                m2_insert_expr(&c, t);
                m2_free(t);
                if(!j) m2_insert_string(&c, ", ");
            }
            m2_insert_char(&c, ')');
            p = q + 1;
        }
        return any;
    }
    cx e = cas_parse(a);
    if(!e || cas_error) return false;
    cx d = to_dec(e);
    if(cas_error || !c_cmp(d, e)) return false;
    m2_clear(out);
    cas_show(d, out);
    return true;
}

bool cas_keep_ans;
cx cas_last;

/* WK1: vectors and points as (1, 2), not braces, in the answer and the Working */
static bool cas_line_main(char const *ascii, expr_t *out, int *code);
bool cas_line(char const *ascii, expr_t *out, int *code)
{
    static char const *const paren[] = { "vmag(", "vratio(", "vpar(", "vpgram(", "quadtp(", "gradpt(" };
    bool was = cas_show_paren;
    for(unsigned i = 0; i < sizeof paren / sizeof *paren; i++) if(!strncmp(ascii, paren[i], strlen(paren[i]))) cas_show_paren = true;
    bool r = cas_line_main(ascii, out, code);
    cas_show_paren = was;
    return r;
}
static bool cas_line_main(char const *ascii, expr_t *out, int *code)
{
    typed_logs = strstr(ascii, "logb(") || strstr(ascii, "log(");      /* PFIX4 */
    cas_show_logb = false;
    cas_note[0] = 0;
    cas_area_note[0] = cas_area_note_dec[0] = 0;
    cas_area_n = 0;                 /* PFIX3 */
    cas_last = 0;
    cas_work_reset();
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    work_ascending = false;
    cas_reason_show = false;
    /* a command: its arguments in the forms the keypad types, checked against the help table */
    char fixed[400];
    int h = -1;
    for(unsigned i = 0; i < sizeof cmds / sizeof *cmds; i++) {
        size_t n = strlen(cmds[i].name);
        if(strncmp(ascii, cmds[i].name, n)) continue;
        args_fix(ascii, fixed, sizeof fixed);
        h = cat_help_by_name(cmds[i].name);
        if(h >= 0 && !args_check(h, cmds[i].name, fixed + n)) {
            *code = EV_ARG;
            ev_reason = arg_reason;
            cas_reason_show = true;
            return true;
        }
        ascii = fixed;
        break;
    }
    cas_solve_note = NULL;
    bool r = cas_line_(ascii, out, code);
    if(r && *code == EV_OK && cas_solve_note && !cas_note[0]) snprintf(cas_note, sizeof cas_note, "%s", cas_solve_note);    /* WA1 */
    if(r && *code == EV_OK) area_note();      /* PFIX3: the integral is not the area (a line of its own) */
    extern bool os_extras;
    if(r && *code == EV_OK && !cas_note[0] && os_extras && ev_angle != ANGLE_RAD) {
        /* UX7: CG100+'s calculus is radian maths: under Deg / Gra an answer with trig in it (or from it) says so */
        static char const *const calc[] = { "integrate(", "diff(", "dsolve", "intsub(", "intparts(", "intform(", "meanval(",
            "rmsval(", "series(", "seriesx(", "smallangle(", "paramdiff(", "implicit(", "parea(", "cpdf(" };
        bool is_calc = false;
        for(unsigned i = 0; i < sizeof calc / sizeof *calc; i++) if(!strncmp(ascii, calc[i], strlen(calc[i]))) is_calc = true;
        char lin[200] = "";
        if(is_calc) m2_to_linear(out, lin, sizeof lin);
        if(is_calc && (strstr(ascii, "sin(") || strstr(ascii, "cos(") || strstr(ascii, "tan(")
                       || strstr(lin, "sin") || strstr(lin, "cos") || strstr(lin, "tan")))
            snprintf(cas_note, sizeof cas_note, "%s", EV_CALC_NOTE);
    }
    if(r && *code == EV_SYNTAX && h >= 0 && !ev_reason) {      /* still say what the command takes */
        char sig[80];
        cat_help_signature(h, sig, sizeof sig, -1, NULL, NULL);
        snprintf(arg_reason, sizeof arg_reason, "Check the brackets and commas:\n%s", sig);
        ev_reason = arg_reason;
        cas_reason_show = true;
    }
    if(r && *code && ev_reason) cas_reason_show = true;     /* a command's own reason is always shown */
    cas_show_ascending = work_ascending;
    if(r && *code == EV_OK) cas_render_work();
    cas_show_ascending = false;
    return r;
}
