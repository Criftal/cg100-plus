/* CG100+: Statistics' Hypothesis Tests and Confidence Intervals (package S2).

   Measured on OS 02.20 (emulator, 29 Nov 2026): each form is the type's name
   on row 48 over the lines of its table below; a value typed once is shared
   by every form that has it, and a run on lists writes back x-bar, sx, n and
   df (n is also the proportion tests' n and n1, and x their x1). Results are
   stat.c's six lines from row 48. maths: statdist.c. */
#include "os.h"
#include "theme.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"
#include "vars.h"
#include "statdist.h"
#include "stattests.h"
#include "x_statnotes.h"
#include "matrix_ui.h"
#include "binomtest.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CG100+ (UX6): the Two-Way test's tables, row by column as the Observed matrix:
   tw_show 1 the expected frequencies, 2 each cell's (O-E)^2/E; 0 neither */
static int tw_show, tw_rows, tw_cols;
static double *tw_obs, *tw_exp;

#define MU "\xe6\x4b"
#define SIG "\xe6\x51"
#define XB "\xc2"
#define PHAT "\x7f\xc7"
#define BETA "\xe6\x41"
#define RHO "\xe6\x50"
#define CHI2 "\xe6\x56\xe5\xc2"
#define LAMBDA "\xe6\x4a"
#define NE "\x11"

int st_test = SK_Z1, st_interval = SK_IZ1;
int st_view = SV_TEXT;

/* the forms' values, shared by name */
static double mu0, sigma[2] = { 1, 1 }, mean[2], sx[2], num[2], ex[2], p0, clevel = 0.95,
              dfree = 1;
static bool by_values, pooled;          /* Data: Variable */
static int list1 = 0, list2 = 1, freq1 = -1, freq2 = -1, colour = 1;
static int xlist = 0, ylist = 1, lfreq = -1;
static int obs_list = 0, exp_list = 1, cntrb_list = 2;
static int mat_obs = 0, mat_exp = 1;
static int how_many = 1, fac_a = 0, fac_b = 1, dep = 1;
/* CG100+: the model fit's inputs */
static gof_model_t model = { GM_POISSON, 0, 0, 10, 0.5, true, true, NULL };
static int ratio_list = 3;

//--- The kinds ----------------------------------------------------------------------

/* the fields, a letter each (see fields[] below): with Data: List, and with
   Data: Variable where the form has that row */
typedef struct { char const *name, *lists, *values; } kind_t;
static kind_t const kinds[] = {
    [SK_Z1] = { "1-Sample Z Test", "DAusLfC", "DAusmnC" },
    [SK_Z2] = { "2-Sample Z Test", "DA12ldFGC", "DA12MNqrC" },
    [SK_P1] = { "1-Prop Z Test", "ApabC", NULL },
    [SK_P2] = { "2-Prop Z Test", "AcNerC", NULL },
    [SK_T1] = { "1-Sample t Test", "DAuLfC", "DAumxnC" },
    [SK_T2] = { "2-Sample t Test", "DAldFGPC", "DAMXNqyrPC" },
    [SK_LR] = { "LinearReg t Test", "Aijf", NULL },
    [SK_GOF] = { CHI2 "GOF Test", "oEkTC", NULL },
    [SK_TW] = { CHI2 " Two-Way Test", "OWC", NULL },
    [SK_F] = { "2-Sample F Test", "DAldFGC", "DAXNyrC" },
    [SK_ANOVA] = { "ANOVA", "HIY", NULL },
    [SK_MODEL] = { CHI2 "GOF Model Test", NULL, NULL },
    [SK_BINOM] = { "Binomial Test", NULL, NULL },
    [SK_IZ1] = { "1-Sample Z Interval", "DhsLf", "Dhsmn" },
    [SK_IZ2] = { "2-Sample Z Interval", "Dh12ldFG", "Dh12MNqr" },
    [SK_IP1] = { "1-Prop Z Interval", "hab", NULL },
    [SK_IP2] = { "2-Prop Z Interval", "hcNer", NULL },
    [SK_IT1] = { "1-Sample t Interval", "DhLf", "Dhmxn" },
    [SK_IT2] = { "2-Sample t Interval", "DhldFGP", "DhMXNqyrP" },
};

/* a number: its label and where it is */
static struct { char c; char const *label; double *v; } const numbers[] = {
    { 'u', MU "0", &mu0 }, { 's', SIG, &sigma[0] }, { '1', SIG "1", &sigma[0] },
    { '2', SIG "2", &sigma[1] }, { 'm', XB, &mean[0] }, { 'x', "sx", &sx[0] },
    { 'n', "n", &num[0] }, { 'M', XB "1", &mean[0] }, { 'X', "sx1", &sx[0] },
    { 'N', "n1", &num[0] }, { 'q', XB "2", &mean[1] }, { 'y', "sx2", &sx[1] },
    { 'r', "n2", &num[1] }, { 'p', "p0", &p0 }, { 'a', "x", &ex[0] }, { 'b', "n", &num[0] },
    { 'c', "x1", &ex[0] }, { 'e', "x2", &ex[1] }, { 'h', "C-Level", &clevel },
    { 'k', "df", &dfree }, { 't', "n", &model.trials }, { 'w', "p", &model.param },
};
#define NNUM ((int)(sizeof numbers / sizeof *numbers))

/* a list number: its label (the popup's title too) and "1" allowed (Freq) */
static struct { char c; char const *label; int *l; bool one; } const lists[] = {
    { 'L', "List", &list1, false }, { 'f', "Freq", &freq1, true },
    { 'l', "List(1)", &list1, false }, { 'd', "List(2)", &list2, false },
    { 'F', "Freq(1)", &freq1, true }, { 'G', "Freq(2)", &freq2, true },
    { 'i', "XList", &xlist, false }, { 'j', "YList", &ylist, false },
    { 'o', "Observed", &obs_list, false }, { 'E', "Expected", &exp_list, false },
    { 'T', "CNTRB", &cntrb_list, false }, { 'I', "Factor A", &fac_a, false },
    { 'J', "Factor B", &fac_b, false }, { 'Y', "Dependnt", &dep, false },
    { 'Q', "Ratio", &ratio_list, false },
};
#define NLISTS ((int)(sizeof lists / sizeof *lists))

static int kind_of(bool interval) { return interval ? st_interval : st_test; }

static bool counted(void) { return model.model == GM_BINOMIAL || model.model == GM_POISSON; }

int st_lines(bool interval, int *k)
{
    int kd = kind_of(interval), n = 0;
    k[n++] = ST_FIELD + '=';            /* the name line */
    char const *s = kinds[kd].lists;
    if(by_values && kinds[kd].values) s = kinds[kd].values;
    char t[12];
    if(kd == SK_ANOVA) s = how_many == 2 ? "HIJYC" : "HIY";
    if(kd == SK_MODEL) {
        snprintf(t, sizeof t, "oz%s%sKTC",
                 model.model == GM_BINOMIAL ? "tv" : model.model == GM_POISSON ? "v"
                     : model.model == GM_RATIO ? "Q" : "",
                 !counted() ? "" : model.estimate ? "S" : "wS");
        s = t;
    }
    for(; *s; s++) k[n++] = ST_FIELD + *s;
    return n;
}

char const *st_name(bool interval) { return kinds[kind_of(interval)].name; }

/* the alternative hypothesis row: label, and what follows the relation */
static void alt_texts(int kd, char const **label, char const **rhs)
{
    *label = MU;
    *rhs = MU "0";
    if(kd == SK_Z2 || kd == SK_T2) { *label = MU "1"; *rhs = MU "2"; }
    if(kd == SK_P1) { *label = "Prop"; *rhs = "p0"; }
    if(kd == SK_P2) { *label = "p1"; *rhs = "p2"; }
    if(kd == SK_LR) { *label = BETA " & " RHO; *rhs = "0"; }
    if(kd == SK_F) { *label = SIG "1"; *rhs = SIG "2"; }
}

static char rel_char(void)
{
    return tdata_tail == ST_NE ? NE[0] : tdata_tail == ST_LT ? '<' : '>';
}

static char const *const model_names[4] = { "Uniform", "Binomial", "Poisson", "Ratios" };

void st_field(int f, bool interval, char const **label, char *val, int size, int *sw)
{
    int c = f - ST_FIELD;
    *label = "";
    val[0] = 0;
    for(int i = 0; i < NNUM; i++)
        if(numbers[i].c == c) {
            *label = numbers[i].label;
            if(c == 'w' && model.model == GM_POISSON) *label = LAMBDA;
            stat_fit_text(*numbers[i].v, 10, val, size);
            return;
        }
    for(int i = 0; i < NLISTS; i++)
        if(lists[i].c == c) {
            *label = lists[i].label;
            stat_list_name(*lists[i].l, val, size);
            return;
        }
    char const *rhs;
    switch(c) {
    case 'D': *label = "Data"; snprintf(val, size, by_values ? "Variable" : "List"); break;
    case 'A':
        alt_texts(kind_of(interval), label, &rhs);
        snprintf(val, size, "%c%s", rel_char(), rhs);
        break;
    case 'P': *label = "Pooled"; snprintf(val, size, pooled ? "On" : "Off"); break;
    case 'C': *label = "Color"; *sw = colour; break;
    case 'O': case 'W':
        *label = c == 'O' ? "Observed" : "Expected";
        snprintf(val, size, "Mat %c", 'A' + (c == 'O' ? mat_obs : mat_exp));
        break;
    case 'H': *label = "How Many"; snprintf(val, size, "%d", how_many); break;
    case 'z': *label = "Model"; snprintf(val, size, "%s", model_names[model.model]); break;
    case 'v':
        *label = model.model == GM_BINOMIAL ? "p from" : LAMBDA " from";
        snprintf(val, size, model.estimate ? "Data" : "Value");
        break;
    case 'S': *label = "First x"; stat_fit_text(model.first, 10, val, size); break;
    case 'K': *label = "Pool <5"; snprintf(val, size, model.pool ? "On" : "Off"); break;
    }
}

static double first_x;                  /* 'S' is typed over as a number */

double *st_value(int f)
{
    int c = f - ST_FIELD;
    for(int i = 0; i < NNUM; i++)
        if(numbers[i].c == c) return numbers[i].v;
    if(c == 'S') {
        first_x = model.first;
        return &first_x;
    }
    return NULL;
}

/* stat.c typed over st_value(f) */
void st_value_set(int f)
{
    if(f == ST_FIELD + 'S')
        model.first = first_x >= 0 && first_x <= 1e6 ? (int)floor(first_x + 0.5) : 0;
}

/* a field's popup: up to three choices get the small panel (measured with two) */
static int choose_of(char const *title, char const *const *items, int n, int cur, int sel)
{
    return stat_pick(title, items, n, cur, 0, sel, n < 4);
}

void st_open(int f, bool interval)
{
    int c = f - ST_FIELD, r;
    for(int i = 0; i < NLISTS; i++)
        if(lists[i].c == c) {
            char t[16];
            snprintf(t, sizeof t, "%s:", lists[i].label);
            stat_pick_list(t, lists[i].l, lists[i].one);
            return;
        }
    switch(c) {
    case 'D': {
        static char const *const t[2] = { "List", "Variable" };
        r = choose_of("Data:", t, 2, by_values, by_values);
        if(r >= 0) by_values = r;
        break;
    }
    case 'A': {
        char const *label, *rhs;
        alt_texts(kind_of(interval), &label, &rhs);
        char title[24];
        static char const *const items[3] = { "\x11", "<", ">" };      /* measured */
        snprintf(title, sizeof title, "%s:", label);
        r = choose_of(title, items, 3, tdata_tail, tdata_tail);
        if(r >= 0) tdata_tail = r;
        break;
    }
    case 'P': {
        static char const *const t[2] = { "On", "Off" };
        r = choose_of("Pooled:", t, 2, !pooled, 0);
        if(r >= 0) pooled = !r;
        break;
    }
    case 'C': stat_colour_popup(&colour); break;
    case 'O': case 'W': {
        /* the matrices A to Z (the OS's own picker: not captured) */
        static char s[27][16];
        char const *items[27];
        int *m = c == 'O' ? &mat_obs : &mat_exp;
        /* CG100+ (UX6): a row types the table here, in Calculate's matrix editor (its size first
           when it is empty), then comes back to this form. UX9: the first row, Observed and
           Expected alike (it was the 27th, under Mat Z, Observed only) */
        int ed = os_extras ? 1 : 0;
        if(ed) { snprintf(s[0], sizeof s[0], "Edit Mat %c", 'A' + *m); items[0] = s[0]; }
        for(int i = 0; i < 26; i++) {
            snprintf(s[i + ed], sizeof s[i + ed], "Mat %c", 'A' + i);
            items[i + ed] = s[i + ed];
        }
        r = choose_of(c == 'O' ? "Observed:" : "Expected:", items, 26 + ed, *m + ed, *m + ed);
        if(ed && r == 0) {
            if(mat_ui_list_key(false, *m, K_OK, stat_draw_form)) stat_go_home = true;
            break;
        }
        if(r >= 0) *m = r - ed;
        break;
    }
    case 'H': {
        static char const *const t[2] = { "1", "2" };
        r = choose_of("How Many:", t, 2, how_many - 1, how_many - 1);
        if(r >= 0) how_many = r + 1;
        break;
    }
    case 'z':
        r = choose_of("Model:", model_names, 4, model.model, model.model);
        if(r >= 0) model.model = r;
        break;
    case 'v': {
        static char const *const t[2] = { "Data (estimate)", "Value" };
        r = choose_of(model.model == GM_BINOMIAL ? "p from:" : LAMBDA " from:", t, 2,
                      !model.estimate, !model.estimate);
        if(r >= 0) model.estimate = !r;
        break;
    }
    case 'K': {
        static char const *const t[2] = { "On", "Off" };
        r = choose_of("Pool <5:", t, 2, !model.pool, !model.pool);
        if(r >= 0) model.pool = !r;
        break;
    }
    }
}

//--- The type menus -------------------------------------------------------------------

/* "Select Hypothesis Test:" / "Select Confidence Interval:": groups that open
   their own list (n = 1: the group is the test itself) */
typedef struct { char const *name; unsigned char n, kind[4]; } group_t;

void st_choose(bool interval)
{
    static group_t const tests[6] = {
        { "Z Test", 4, { SK_Z1, SK_Z2, SK_P1, SK_P2 } },
        { "t Test", 3, { SK_T1, SK_T2, SK_LR } },
        { CHI2 " Test", 2, { SK_GOF, SK_TW, SK_MODEL } },  /* the third: CG100+ */
        { "2-Sample F Test", 1, { SK_F } },
        { "ANOVA", 1, { SK_ANOVA } },
        { "Binomial Test", 1, { SK_BINOM } },             /* CG100+ */
    };
    static group_t const intervals[2] = {
        { "Z Confidence Interval", 4, { SK_IZ1, SK_IZ2, SK_IP1, SK_IP2 } },
        { "t Confidence Interval", 2, { SK_IT1, SK_IT2 } },
    };
    static char const *const sub_names[] = {
        [SK_Z1] = "1-Sample Z Test", [SK_Z2] = "2-Sample Z Test",
        [SK_P1] = "1-Proportion Z Test", [SK_P2] = "2-Proportion Z Test",
        [SK_T1] = "1-Sample t Test", [SK_T2] = "2-Sample t Test",
        [SK_LR] = "Linear Regression t Test", [SK_GOF] = CHI2 " Goodness-of-Fit Test",
        [SK_TW] = CHI2 " Two-Way Test", [SK_MODEL] = CHI2 " GOF: Expected Model",
        [SK_IZ1] = "1-Sample Z Interval", [SK_IZ2] = "2-Sample Z Interval",
        [SK_IP1] = "1-Proportion Z Interval", [SK_IP2] = "2-Proportion Z Interval",
        [SK_IT1] = "1-Sample t Interval", [SK_IT2] = "2-Sample t Interval",
    };
    group_t const *g = interval ? intervals : tests;
    int ng = interval ? 2 : os_extras ? 6 : 5;
    char const *title = interval ? "Select Confidence Interval:" : "Select Hypothesis Test:";
    int *cur = interval ? &st_interval : &st_test;
    char const *top[6];
    unsigned sub = 0;
    int at = 0;
    for(int i = 0; i < ng; i++) {
        top[i] = g[i].name;
        if(g[i].n > 1) sub |= 1u << i;
        for(int j = 0; j < 3 + (g[i].n == 4); j++)
            if(j < g[i].n + (i == 2) && g[i].kind[j] == *cur) at = i;
    }
    int sel = 0;
    while(1) {
        int r = stat_pick(title, top, ng, at, sub, sel, false);
        if(r < 0 || stat_go_home) return;
        sel = r;
        if(g[r].n == 1) { *cur = g[r].kind[0]; return; }
        int n = g[r].n + (!interval && r == 2 && os_extras), here = -2;
        char const *items[4];
        for(int j = 0; j < n; j++) {
            items[j] = sub_names[g[r].kind[j]];
            if(g[r].kind[j] == *cur) here = j;
        }
        int q = stat_pick(title, items, n, here, 0, 0, false);
        if(stat_go_home) return;
        if(q < 0) continue;
        *cur = g[r].kind[q];
        return;
    }
}

//--- Running ----------------------------------------------------------------------------

#define SD_PLOT 4                       /* graph.dist: the Interaction Plot */

static st_anova_t anova;
/* two-way ANOVA's Interaction Plot: each cell's mean, from the heap */
#define IP_MAX 20
typedef struct { int ka, kb; double a[IP_MAX], mean[IP_MAX][IP_MAX]; } plot_t;
static plot_t *ip;
static gof_fit_t *fit;                  /* from the heap, kept for its screen */
static int run_kind;
/* what the graph shows: the statistic on its distribution */
static struct { int dist; double df1, df2, stat, p; int tail; } graph;
static bool graph_ok;

/* The OS's error, with a plain-English cause for CG100+'s explanations */
static char const *fail(char const *why, char const *reason)
{
    ev_reason = reason;
    return why;
}

static char const *explain(char const *why)
{
    if(!why) return NULL;
    if(!strcmp(why, "Out of Domain"))
        return fail(why, "A value is out of range: check n, x, the s.d., p0, df or C-Level");
    if(!strcmp(why, "Dimension ERROR"))
        return fail(why, "The lists (or the matrix) are not the sizes this needs");
    if(!strcmp(why, "Math ERROR"))
        return fail(why, "The data give no answer: too few values, or no spread");
    return fail(why, NULL);
}

/* cut to n characters, then no zeros or point left at the end */
static void cut(char *t, int n)
{
    if((int)strlen(t) <= n || !strchr(t, '.') || strchr(t, '.') - t > n) return;
    int k = n;
    while(t[k - 1] == '0') k--;
    if(t[k - 1] == '.') k--;
    t[k] = 0;
}

/* A result (measured): rounded to 9 significant digits, 8 for a negative
   one, then cut to 10 characters; under 0.01 a mantissa of 5 digits, the OS's
   small x10 and a two-digit power */
static void result_text(double v, char *out, int size)
{
    double a = fabs(v);
    if((a != 0 && a < 1e-99) || a >= 1e10) { stat_fit_text(v, 10, out, size); return; }
    if(a == 0 || a >= 0.01) {
        ev_num_text(v, v < 0 ? 8 : 9, '\x87', out, size);
        cut(out, 10);
        return;
    }
    int e = (int)floor(log10(a));
    double m = v / pow(10, e);
    if(fabs(m) >= 9.99995) { e++; m /= 10; }
    char t[32];
    ev_num_text(m, 5, '\x87', t, sizeof t);
    int n = e < 0 ? -e : e;
    snprintf(out, size, "%s\xe6\xfc%s\xe5%c\xe5%c", t, e < 0 ? "\xe6\xfe" : "\xe6\xfd",
             0xc0 + n / 10, 0xc0 + n % 10);
}

static void num_line(char const *name, double v)
{
    char t[40];
    result_text(v, t, sizeof t);
    stat_line(name, '=', t);
    stat_note_value(v);
}

/* one sample from its list (with Data: List) into slot i */
static char const *sample(int i, int l, int f)
{
    if(by_values) return NULL;
    double *x, *y, *w;
    char const *why = NULL;
    int n = stat_gather(l, -1, f, &x, &y, &w, &why);
    if(!n) return why;
    double count = 0, sum = 0;
    for(int j = 0; j < n; j++) {
        if(w[j] != floor(w[j])) return "Out of Domain";
        count += w[j];
        sum += w[j] * x[j];
    }
    if(!(count > 0)) return "Math ERROR";
    double m = sum / count, ss = 0;
    for(int j = 0; j < n; j++) ss += w[j] * (x[j] - m) * (x[j] - m);
    mean[i] = m;
    num[i] = count;
    sx[i] = count > 1 ? sqrt(ss / (count - 1)) : 0;
    return NULL;
}

static st_two_t both(void)
{
    st_two_t s = { { mean[0], mean[1] }, { sx[0], sx[1] }, { num[0], num[1] },
                   { sigma[0], sigma[1] } };
    return s;
}

/* the last lines of the two-sample results: x-bars, sx, sp, n. With Data:
   Variable the Z results have no sx, the F results no x-bar (F: measured) */
static void two_summary(int kd, bool sp, double spv)
{
    if(!(kd == SK_F && by_values)) {
        num_line(XB "1", mean[0]);
        num_line(XB "2", mean[1]);
    }
    if(!((kd == SK_Z2 || kd == SK_IZ2) && by_values)) {
        num_line("sx1", sx[0]);
        num_line("sx2", sx[1]);
    }
    if(sp) num_line("sp", spv);
    num_line("n1", num[0]);
    num_line("n2", num[1]);
}

/* a test's first lines: the hypothesis, the statistic and p; the graph */
static double last_p = NAN;              /* CG100+: the last test's p, for the hypotheses */
static void test_head(int kd, char const *name, st_test_t const *r, int dist, double df1,
                      double df2)
{
    char const *label, *rhs;
    last_p = r->p;
    alt_texts(kd, &label, &rhs);
    char t[24];
    if(kd == SK_Z1 || kd == SK_T1) stat_fit_text(mu0, 10, t, sizeof t);
    else if(kd == SK_P1) stat_fit_text(p0, 10, t, sizeof t);
    else snprintf(t, sizeof t, "%s", rhs);
    if(dist != SD_CHI2) stat_line(label, rel_char(), t);
    num_line(name, r->stat);
    num_line("p", r->p);
    graph.dist = dist;
    graph.df1 = df1;
    graph.df2 = df2;
    graph.stat = r->stat;
    graph.p = r->p;
    graph.tail = dist == SD_CHI2 ? ST_GT : tdata_tail;
    graph_ok = true;
}

/* G13: |v| to 4 decimal places (as the formulae booklet's Normal table), trailing zeros cut,
   Casio's minus. |v| < 1e4 */
static void dp4_text(double v, char *out, int size)
{
    long long m = (long long)(fabs(v) * 10000 + 0.5), r = m % 10000;
    char f[6];
    int n = 0;
    for(int s = 1000; r > 0; s /= 10) { f[n++] = (char)('0' + r / s); r %= s; }
    f[n] = 0;
    snprintf(out, size, "%s%lld%s%s", m && v < 0 ? "\x87" : "", m / 10000, n ? "." : "", f);
}

/* CG100+ (STH02): the conclusion at the Level, on the 1-sample tests */
static void conclusion(int kd, double p, double z)
{
    if(!os_extras || !(tlevel > 0 && tlevel < 1)) return;
    /* issue 3: the level used, written out ("p=0.03564899<0.05"); p as Casio's p line above */
    char pt[40], lt[24], t[40];
    result_text(p, pt, sizeof pt);
    stat_fit_text(tlevel, 10, lt, sizeof lt);
    snprintf(t, sizeof t, "p=%s%c%s", pt, p <= tlevel ? '<' : '>', lt);
    stat_line("", 0, t);
    /* G13: z against the critical value, the mark schemes' other comparison ("2.10 > 1.96"), on
       AQA's Normal-mean test. Two-tailed: the one on z's side. The sign comes from the decision and
       both numbers share one rounding, so the row can tie (then <= / >=) but never reads the other way */
    double cv = kd == SK_Z1 ? -st_quantile(SD_Z, 0, 0, tdata_tail == ST_NE ? tlevel / 2 : tlevel) : NAN;
    if(isfinite(cv) && fabs(z) < 1e4) {
        bool up = tdata_tail == ST_GT || (tdata_tail == ST_NE && z >= 0), rej = p <= tlevel;
        char zt[16], ct[16], rc = up == rej ? '>' : '<';
        dp4_text(z, zt, sizeof zt);
        dp4_text(up ? cv : -cv, ct, sizeof ct);
        if(!strcmp(zt, ct)) rc = rc == '>' ? '\x12' : '\x10';
        snprintf(t, sizeof t, "z=%s%c%s", zt, rc, ct);       /* at most 2+10+1+8 of the 21 cells */
        stat_line("", 0, t);
    }
    stat_line("", 0, p <= tlevel ? "Reject H0" : "Do not reject H0");
    /* G9: in context (the R1 mark) for AQA A-level's tests: mean, proportion, pmcc. The 2-sample, F
       and chi-squared tests are Further Maths (PLAN: AQA A-level only): their line stays as it was */
    int what = kd == SK_Z1 || kd == SK_T1 ? TC_MEAN : kd == SK_P1 ? TC_PROP : kd == SK_LR ? TC_CORR : -1;
    if(what < 0) { stat_line("", 0, p <= tlevel ? "Evidence for H1" : "No evidence for H1"); return; }
    char c[TC_MAX], ln[6][TC_W];
    test_conclusion(c, sizeof c, p <= tlevel, what, rel_char(), tlevel);
    /* 21 of the results font's 18 px cells fit left of the scroll bar */
    for(int i = 0, n = test_lines(c, 21, ln, 6); i < n; i++) stat_line("", 0, ln[i]);
}

/* writes v to a list; false: no memory */
static bool store(int l, double const *v, int n)
{
    return vars_list_store(l, v, n);
}

static char const *run_gof(st_test_t *r)
{
    double *x, *y, *w;
    char const *why = NULL;
    int n = stat_gather(obs_list, exp_list, -1, &x, &y, &w, &why);
    if(!n) return why;
    why = st_gof(n, x, y, dfree, w, r);
    if(why) return why;
    if(!store(cntrb_list, w, n)) return "Memory ERROR";
    return NULL;
}

static void cntrb_line(void)
{
    char t[16];
    stat_list_name(cntrb_list, t, sizeof t);
    stat_line("CNTRB", ':', t);
}

static void cell_name(int r, char *out, int size);

static char const *run_model(void)
{
    double *x, *y, *w;
    char const *why = NULL;
    int n = stat_gather(obs_list, -1, -1, &x, &y, &w, &why);
    if(!n) return why;
    if(!fit && !(fit = malloc(sizeof *fit))) return "Memory ERROR";
    gof_model_t m = model;
    m.k = n;
    if(m.model == GM_RATIO) {
        if(vars_list_len(ratio_list) != n) return "Dimension ERROR";
        m.ratio = vars_list_data(ratio_list);
    }
    why = st_gof_model(&m, x, fit);
    if(why) return why;
    if(!store(cntrb_list, fit->cntrb, fit->cells)) return "Memory ERROR";
    st_test_t r = { .stat = fit->chi2, .p = fit->p, .df = fit->df };
    stat_results_clear(kinds[SK_MODEL].name);
    test_head(SK_MODEL, CHI2, &r, SD_CHI2, r.df, 0);
    num_line("df", r.df);
    cntrb_line();
    char t[48], v[16];
    stat_fit_text(fit->df, 6, v, sizeof v);
    if(counted() && model.estimate)
        snprintf(t, sizeof t, "df=%s (%s estimated)", v,
                 model.model == GM_BINOMIAL ? "p" : LAMBDA);
    else snprintf(t, sizeof t, "df=%s", v);
    stat_line("", 0, t);
    if(counted()) {
        stat_fit_text(fit->param, 8, v, sizeof v);
        snprintf(t, sizeof t, "%s=%s", model.model == GM_BINOMIAL ? "p" : LAMBDA, v);
        stat_line("", 0, t);
    }
    /* which of the cells were joined to reach 5 */
    for(int i = 0; i < fit->cells; i++)
        if(fit->to[i] > fit->from[i]) {
            char name[24];
            cell_name(i, name, sizeof name);
            snprintf(t, sizeof t, "Pooled: %s", name);
            stat_line("", 0, t);
        }
    if(fit->small) stat_line("", 0, "Warning: some E<5");
    stat_line("", 0, "TOOLS: show cells");
    dfree = fit->df;
    st_view = SV_TEXT;
    return NULL;
}

/* v's place among the k sorted levels in at[], added if new */
static int level(double *at, int *k, double v)
{
    int i = 0;
    while(i < *k && at[i] < v) i++;
    if(i < *k && at[i] == v) return i;
    return -1;
}

static void add_level(double *at, int *k, double v)
{
    if(level(at, k, v) >= 0 || *k >= IP_MAX) return;
    int i = (*k)++;
    for(; i > 0 && at[i - 1] > v; i--) at[i] = at[i - 1];
    at[i] = v;
}

/* the cell means for the plot (st_anova has checked a balanced layout) */
static bool interaction(int n, double const *a, double const *b, double const *y)
{
    if(!ip && !(ip = malloc(sizeof *ip))) return false;
    double bs[IP_MAX];
    ip->ka = ip->kb = 0;
    for(int i = 0; i < n; i++) {
        add_level(ip->a, &ip->ka, a[i]);
        add_level(bs, &ip->kb, b[i]);
    }
    int each = n / (ip->ka * ip->kb);
    memset(ip->mean, 0, sizeof ip->mean);
    for(int i = 0; i < n; i++)
        ip->mean[level(ip->a, &ip->ka, a[i])][level(bs, &ip->kb, b[i])] += y[i] / each;
    return true;
}

static char const *run_anova(void)
{
    double *a, *b, *y;
    char const *why = NULL;
    /* the three lists: gather() copies at most three at a time */
    int n = stat_gather(fac_a, dep, how_many == 2 ? fac_b : -1, &a, &y, &b, &why);
    if(!n) return why;
    why = st_anova(n, a, how_many == 2 ? b : NULL, y, &anova);
    if(why) return why;
    stat_results_clear("ANOVA");
    st_view = SV_TABLE;
    if(how_many == 2 && interaction(n, a, b, y)) {
        graph.dist = SD_PLOT;
        graph_ok = true;
    }
    return NULL;
}

static void table_reset(void);


/* CG100+ (PG06): the hypotheses written out after the OS's lines, and the
   conclusion at the Level for the tests that had none */
static void hyp_lines(int kd)
{
    if(!os_extras) return;
    char a[40], b[40], v[24];
    char rc = rel_char();
    a[0] = b[0] = 0;
    switch(kd) {
    case SK_Z1: case SK_T1:
        ev_num_text(mu0, 10, '\x87', v, sizeof v);
        snprintf(a, sizeof a, "H\xe5\xd0:" MU "=%s", v);
        snprintf(b, sizeof b, "H\xe5\xd1:" MU "%c%s", rc, v);
        break;
    case SK_P1:
        ev_num_text(p0, 10, '\x87', v, sizeof v);
        snprintf(a, sizeof a, "H\xe5\xd0:p=%s", v);
        snprintf(b, sizeof b, "H\xe5\xd1:p%c%s", rc, v);
        break;
    case SK_Z2: case SK_T2:
        snprintf(a, sizeof a, "H\xe5\xd0:" MU "\xe5\xd1=" MU "\xe5\xd2");
        snprintf(b, sizeof b, "H\xe5\xd1:" MU "\xe5\xd1%c" MU "\xe5\xd2", rc);
        break;
    case SK_P2:
        snprintf(a, sizeof a, "H\xe5\xd0:p\xe5\xd1=p\xe5\xd2");
        snprintf(b, sizeof b, "H\xe5\xd1:p\xe5\xd1%cp\xe5\xd2", rc);
        break;
    case SK_F:
        snprintf(a, sizeof a, "H\xe5\xd0:\xe6\x51\xe5\xd1=\xe6\x51\xe5\xd2");
        snprintf(b, sizeof b, "H\xe5\xd1:\xe6\x51\xe5\xd1%c\xe6\x51\xe5\xd2", rc);
        break;
    case SK_LR:
        snprintf(a, sizeof a, "H\xe5\xd0:" RHO "=0");
        snprintf(b, sizeof b, "H\xe5\xd1:" RHO "%c0", rc);
        break;
    case SK_GOF: case SK_MODEL:
        snprintf(a, sizeof a, "H\xe5\xd0:the model fits");
        snprintf(b, sizeof b, "H\xe5\xd1:it does not fit");
        break;
    case SK_TW:
        snprintf(a, sizeof a, "H\xe5\xd0:no association");
        snprintf(b, sizeof b, "H\xe5\xd1:an association");
        break;
    default: return;
    }
    stat_line("", 0, a);
    stat_line("", 0, b);
    if(kd != SK_Z1 && kd != SK_T1 && isfinite(last_p)) conclusion(kd, last_p, NAN);
}

static char const *test_(int kd);
static char const *test(int kd)
{
    last_p = NAN;
    char const *why = test_(kd);
    if(!why) hyp_lines(kd);
    return why;
}

static char const *test_(int kd)
{
    st_test_t r = { 0 };
    st_two_t s;
    char const *why = NULL;
    if(kd == SK_MODEL) return run_model();
    if(kd == SK_ANOVA) return run_anova();
    if(kd == SK_LR) {
        double *x, *y, *w;
        int n = stat_gather(xlist, ylist, lfreq, &x, &y, &w, &why);
        if(!n) return why;
        st_linreg_t g;
        why = st_linreg(n, x, y, w, tdata_tail, &g);
        if(why) return why;
        stat_results_clear(kinds[kd].name);
        char t[32];
        snprintf(t, sizeof t, " " BETA "%c0 & " RHO "%c0", rel_char(), rel_char());
        stat_line("", 0, t);
        num_line("t", g.t);
        num_line("p", g.p);
        last_p = g.p;
        num_line("df", g.df);
        num_line("a", g.a);
        num_line("b", g.b);
        num_line("se", g.se);
        num_line("r", g.r);
        num_line("r\xe5\xc2", g.r2);
        if(os_extras) {                     /* CG100+ (PG12): how strong */
            double a = fabs(g.r);
            char t[40];
            snprintf(t, sizeof t, "%s %s", a >= 0.9 ? "Strong" : a >= 0.7 ? "Moderate" : a >= 0.4 ? "Weak" : "Very weak",
                     g.r >= 0 ? "positive" : "negative");
            stat_line("", 0, t);
            stat_line("", 0, "linear correlation");
            stat_line("", 0, "Predict only inside");
            stat_line("", 0, "the data range");
        }
        dfree = g.df;
        return NULL;
    }
    if(kd == SK_GOF) {
        why = run_gof(&r);
        if(why) return why;
        stat_results_clear(kinds[kd].name);
        test_head(kd, "\xe6\x56\xe5\xc2", &r, SD_CHI2, r.df, 0);
        num_line("df", r.df);
        cntrb_line();
        return NULL;
    }
    if(kd == SK_TW) {
        vars_mat_t const *o = vars_mat(mat_obs);
        if(!o) return "Not Enough Elements";    /* measured: no Mat A */
        int rows = o->rows, cols = o->cols;
        double *e = malloc((size_t)rows * cols * sizeof *e);
        if(!e) return "Memory ERROR";
        why = st_twoway(rows, cols, o->v, e, &r);
        if(!why && !vars_set_mat(mat_exp, rows, cols, e)) why = "Memory ERROR";
        if(why) { free(e); return why; }
        /* UX6: kept for the Expected and Contribution tables */
        free(tw_exp); free(tw_obs);
        tw_exp = e;
        tw_obs = malloc((size_t)rows * cols * sizeof *tw_obs);
        tw_rows = tw_obs ? rows : 0; tw_cols = cols;
        if(tw_obs) memcpy(tw_obs, o->v, (size_t)rows * cols * sizeof *tw_obs);
        stat_results_clear(kinds[kd].name);
        test_head(kd, "\xe6\x56\xe5\xc2", &r, SD_CHI2, r.df, 0);
        num_line("df", r.df);
        char t[24];
        snprintf(t, sizeof t, " Expected:Mat %c", 'A' + mat_exp);
        stat_line("", 0, t);
        dfree = r.df;
        return NULL;
    }
    bool two = kd == SK_Z2 || kd == SK_T2 || kd == SK_F;
    if(kd != SK_P1 && kd != SK_P2) {
        why = sample(0, list1, freq1);
        if(!why && two) why = sample(1, list2, freq2);
        if(why) return why;
    }
    s = both();
    switch(kd) {
    case SK_Z1: why = st_z1(mu0, sigma[0], mean[0], num[0], tdata_tail, &r); break;
    case SK_Z2: why = st_z2(&s, tdata_tail, &r); break;
    case SK_P1: why = st_prop1(p0, ex[0], num[0], tdata_tail, &r); break;
    case SK_P2: why = st_prop2(ex[0], num[0], ex[1], num[1], tdata_tail, &r); break;
    case SK_T1: why = st_t1(mu0, mean[0], sx[0], num[0], tdata_tail, &r); break;
    case SK_T2: why = st_t2(&s, pooled, tdata_tail, &r); break;
    case SK_F: why = st_f2(&s, tdata_tail, &r); break;
    }
    if(why) return why;
    stat_results_clear(kinds[kd].name);
    if(kd == SK_T1 || kd == SK_T2) test_head(kd, "t", &r, SD_T, r.df, 0);
    else if(kd == SK_F) test_head(kd, "F", &r, SD_F, num[0] - 1, num[1] - 1);
    else test_head(kd, "z", &r, SD_Z, 0, 0);
    switch(kd) {
    case SK_Z1: case SK_T1:
        conclusion(kd, r.p, r.stat);
        num_line(XB, mean[0]);
        if(!by_values || kd == SK_T1) num_line("sx", sx[0]);
        num_line("n", num[0]);
        break;
    case SK_Z2: two_summary(kd, false, 0); break;
    case SK_P1:
        num_line(PHAT, r.phat[0]);
        num_line("n", num[0]);
        break;
    case SK_P2:
        num_line(PHAT "1", r.phat[0]);
        num_line(PHAT "2", r.phat[1]);
        num_line(PHAT, r.phat[2]);
        num_line("n1", num[0]);
        num_line("n2", num[1]);
        break;
    case SK_T2:
        num_line("df", r.df);
        two_summary(kd, pooled, r.sp);
        dfree = r.df;
        break;
    case SK_F: two_summary(kd, false, 0); break;
    }
    return NULL;
}

static char const *estimate(int kd)
{
    st_int_t v = { 0 };
    char const *why = NULL;
    bool two = kd == SK_IZ2 || kd == SK_IT2;
    if(kd != SK_IP1 && kd != SK_IP2) {
        why = sample(0, list1, freq1);
        if(!why && two) why = sample(1, list2, freq2);
        if(why) return why;
    }
    st_two_t s = both();
    switch(kd) {
    case SK_IZ1: why = st_int_z1(clevel, sigma[0], mean[0], num[0], &v); break;
    case SK_IZ2: why = st_int_z2(clevel, &s, &v); break;
    case SK_IP1: why = st_int_prop1(clevel, ex[0], num[0], &v); break;
    case SK_IP2: why = st_int_prop2(clevel, ex[0], num[0], ex[1], num[1], &v); break;
    case SK_IT1: why = st_int_t1(clevel, mean[0], sx[0], num[0], &v); break;
    case SK_IT2: why = st_int_t2(clevel, &s, pooled, &v); break;
    }
    if(why) return why;
    stat_results_clear(kinds[kd].name);
    num_line("Lower", v.lo);
    num_line("Upper", v.hi);
    switch(kd) {
    case SK_IZ1: case SK_IT1:
        num_line(XB, mean[0]);
        if(!by_values || kd == SK_IT1) num_line("sx", sx[0]);
        num_line("n", num[0]);
        break;
    case SK_IZ2: two_summary(kd, false, 0); break;
    case SK_IP1:
        num_line(PHAT, v.phat[0]);
        num_line("n", num[0]);
        break;
    case SK_IP2:
        num_line(PHAT "1", v.phat[0]);
        num_line(PHAT "2", v.phat[1]);
        num_line("n1", num[0]);
        num_line("n2", num[1]);
        break;
    case SK_IT2:
        num_line("df", v.df);
        two_summary(kd, pooled, v.sp);
        dfree = v.df;
        break;
    }
    /* CG100+ (PG21): what the interval means */
    if(os_extras) {
        char t[40];
        int pc = (int)(clevel * 100 + 0.5);
        char const *par = kd == SK_IP1 ? "p" : kd == SK_IP2 ? "p\xe5\xd1-p\xe5\xd2" : kd == SK_IZ2 || kd == SK_IT2 ? MU "\xe5\xd1-" MU "\xe5\xd2" : MU;
        snprintf(t, sizeof t, "%d%% of intervals", pc);
        stat_line("", 0, t);
        stat_line("", 0, "made this way");
        snprintf(t, sizeof t, "contain %s", par);
        stat_line("", 0, t);
        if(kd == SK_IZ2 || kd == SK_IT2 || kd == SK_IP2) {
            bool in = v.lo <= 0 && v.hi >= 0;
            stat_line("", 0, in ? "0 inside: no" : "0 outside: they");
            stat_line("", 0, in ? "clear difference" : "really differ");
        }
    }
    return NULL;
}

char const *st_run(bool interval)
{
    int kd = kind_of(interval);
    run_kind = kd;
    graph_ok = false;
    st_view = SV_TEXT;
    table_reset();
    if(!interval && kd == SK_BINOM) return NULL;     /* stat.c's own */
    return explain(interval ? estimate(kd) : test(kd));
}

bool st_has_graph(void) { return graph_ok; }

bool st_form_graphs(void)
{
    return st_test != SK_LR && st_test != SK_BINOM && (st_test != SK_ANOVA || how_many == 2);
}

//--- Tables: ANOVA, and CG100+'s cells of a model fit ----------------------------------

/* Measured (one-way ANOVA): the title on row 24; lines on columns 36, 120,
   204, 288 and 372 over rows 48-117; the heads over row 72; rows of data 24
   apart from row 73; the cursor is a black cell over the six characters, and
   its whole value is in the maths font on row 168 */
static int tcol, trow, tleft, ttop;
static bool cells_shown;                /* the model fit's table, not ANOVA's */
static void table_reset(void)
{
    tcol = trow = tleft = ttop = 0;
    cells_shown = false;
    tw_show = 0;
}

static int table_cols(void) { return tw_show ? tw_cols : cells_shown ? 3 : 5; }
static int table_rows(void) { return tw_show ? tw_rows : cells_shown ? fit->cells : anova.rows; }
#define TVIS (tw_show || cells_shown ? 3 : 4)      /* columns in view */

/* false: the cell is empty */
static bool table_value(int r, int c, double *v)
{
    if(tw_show) {
        double o = tw_obs[r * tw_cols + c], e = tw_exp[r * tw_cols + c];
        *v = tw_show == 1 ? e : e != 0 ? (o - e) * (o - e) / e : 0;
        return true;
    }
    if(cells_shown) {
        *v = c == 0 ? fit->obs[r] : c == 1 ? fit->exp[r] : fit->cntrb[r];
        return true;
    }
    *v = anova.v[r][c];
    return c < 3 || r + 1 < anova.rows;     /* ERR has no F or P */
}

/* a model cell: the x values (or the given cells' numbers) it holds */
static void cell_name(int r, char *out, int size)
{
    int a = fit->from[r], b = fit->to[r], k = fit->to[fit->cells - 1];
    if(!counted()) {
        if(a == b) snprintf(out, size, "%d", a + 1);
        else snprintf(out, size, "%d-%d", a + 1, b + 1);
        return;
    }
    int x = model.first;
    if(a == 0 && x > 0) snprintf(out, size, "x\x10%d", x + b);
    else if(b == k) snprintf(out, size, "x\x12%d", x + a);
    else if(a == b) snprintf(out, size, "x=%d", x + a);
    else snprintf(out, size, "x=%d-%d", x + a, x + b);
}

static void row_name(int r, char *out, int size)
{
    if(tw_show) { snprintf(out, size, "Row %d", r + 1); return; }
    if(cells_shown) { cell_name(r, out, size); return; }
    char k = anova.kind[r];
    snprintf(out, size, "%s", k == 'E' ? "ERR" : k == 'X' ? "AB" : k == 'A' ? "A" : "B");
}

static void tpx(int x, int y, uint16_t c)
{
    if(x >= 0 && x < FR_W && y >= 0 && y < FR_H)
        gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

static void tbar(int x0, int y0, int x1, int y1, uint16_t c)
{
    drect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1, c);
}

static void tput(int x, int y, osfont_t f, uint16_t c, char const *s)
{
    os_text(FR_X + x, FR_Y + y, f, c, s);
}

void st_table_draw(void)
{
    static char const *const an_heads[5] = { "df", "ss", "ms", "F", "P" };
    static char const *const cell_heads[3] = { "O", "E", "(O-E)\xe5\xc2/E" };
    int nc = table_cols(), nr = table_rows(), vis = TVIS, first = cells_shown || tw_show ? 120 : 36;
    if(tcol < tleft) tleft = tcol;
    if(tcol >= tleft + vis) tleft = tcol - vis + 1;
    if(trow < ttop) ttop = trow;
    if(trow >= ttop + 4) ttop = trow - 3;
    int shown = nr < 4 ? nr : 4, bottom = 69 + 24 * (shown < 2 ? 2 : shown);
    stat_draw_blank();
    tput(0, 24, OSF_MATH, 0x001f, tw_show == 1 ? "Expected Frequencies" : tw_show == 2 ? "Contribution (O-E)\xe5\xc2/E"
                                  : cells_shown ? "Expected Cells" : "ANOVA");
    for(int k = 0; k <= vis; k++) tbar(first + 84 * k, 48, first + 84 * k, bottom, OS_BLACK);
    tbar(0, 72, first + 84 * vis, 72, OS_BLACK);
    for(int k = 0; k < vis && tleft + k < nc; k++) {
        int c = tleft + k, x = first + 84 * k;
        char const *h = cells_shown ? cell_heads[c] : an_heads[c < 5 ? c : 0];
        char hb[12];
        if(tw_show) { snprintf(hb, sizeof hb, "Col %d", c + 1); h = hb; }
        int w = os_text_width(OSF_MENU, h), hx = x + 42 - w / 2;
        if(!k && tleft) { stat_arrow(x + 13, 57, true); hx = x + 32; }
        if(k == vis - 1 && c + 1 < nc) { stat_arrow(x + 61, 57, false); hx = x + 37; }
        tput(hx, 54, OSF_MENU, OS_BLACK, h);
    }
    for(int j = 0; j < shown && ttop + j < nr; j++) {
        int r = ttop + j, y = 73 + 24 * j;
        char t[32];
        row_name(r, t, sizeof t);
        tput(0, y + 5, OSF_MENU, OS_BLACK, t);
        for(int k = 0; k < vis && tleft + k < nc; k++) {
            int c = tleft + k, x = first + 84 * k;
            bool sel = r == trow && c == tcol;
            if(sel) tbar(x + 12, y + 2, x + 83, y + 22, OS_BLACK);
            double v;
            if(!table_value(r, c, &v)) continue;
            if(tw_show && v >= 0 && v < 200000) {      /* 4 d.p., zeros kept: 1.8240 (UX6) */
                int q = (int)(v * 1e4 + 0.5);
                snprintf(t, sizeof t, "%d.%04d", q / 10000, q % 10000);
            }
            else stat_fit_text(v, 6, t, sizeof t);
            tput(x + 84 - os_text_width(OSF_MENU, t), y + 5, OSF_MENU,
                 sel ? OS_WHITE : OS_BLACK, t);
        }
    }
    double v;
    if(table_value(trow, tcol, &v)) {
        char t[32];
        stat_fit_text(v, 20, t, sizeof t);
        tput(at_right(OS_W - 6) - os_text_width(OSF_MATH, t), at_bottom(168), OSF_MATH, OS_BLACK, t);
    }
    stat_tabs_table(graph_ok);
}

void st_table_key(int k)
{
    int nc = table_cols(), nr = table_rows();
    if(k == K_LEFT && tcol > 0) tcol--;
    if(k == K_RIGHT && tcol + 1 < nc) tcol++;
    if(k == K_UP && trow > 0) trow--;
    if(k == K_DOWN && trow + 1 < nr) trow++;
}

//--- Save Result in List, and the Results tab's Tools --------------------------------

static int ask_list(char const *title)
{
    int l = -1;
    if(!stat_list_no(&l, title, st_view == SV_TABLE ? st_table_draw : stat_draw_results))
        return -1;
    return l;
}

static void message(char const *t)
{
    popup_message(t, NULL, st_view == SV_TABLE ? st_table_draw : stat_draw_results);
}

/* every number on the tab to an empty list; ANOVA: its five columns to five
   lists from the one given (manual: overwriting is not allowed) */
static void save_result(void)
{
    int l = ask_list("Save Result in List");
    if(l < 0) return;
    bool table = st_view == SV_TABLE;
    int cols = table ? table_cols() : 1;
    int n = table ? table_rows() : 0, count = stat_line_count();
    double *v = malloc((table ? n : count + 1) * sizeof *v);
    if(!v) { message("Memory ERROR"); return; }
    if(l + cols > VARS_LISTS) { message("Out of Domain"); free(v); return; }
    for(int c = 0; c < cols; c++)
        if(vars_list_len(l + c)) {      /* measured */
            message("Data is in use");
            free(v);
            return;
        }
    for(int c = 0; c < cols; c++) {
        int m = 0;
        if(table)
            for(int r = 0; r < n; r++) {
                double x;
                v[m++] = table_value(r, c, &x) ? x : 0;
            }
        else
            for(int i = 0; i < count; i++) {
                double x;
                if(stat_line_value(i, &x)) v[m++] = x;
            }
        if(!vars_list_store(l + c, v, m)) message("Memory ERROR");
    }
    free(v);
}

/* LinearReg t Test's a and b: line i's number, a the fourth of the numbers, b the fifth (t, p, df, a, b) */
static void lr_ab(double *a, double *b)
{
    int seen = 0;
    *a = *b = 0;
    for(int i = 0; i < stat_line_count(); i++) {
        double v;
        if(!stat_line_value(i, &v)) continue;
        if(seen == 3) *a = v;
        if(seen == 4) *b = v;
        seen++;
    }
}

static void save_residuals(void)
{
    int l = ask_list("Save Residuals in List");
    if(l < 0) return;
    double *x, *y, *w, a, b;
    char const *why = NULL;
    lr_ab(&a, &b);
    int n = stat_gather(xlist, ylist, -1, &x, &y, &w, &why);
    if(!n) { message(why); return; }
    for(int i = 0; i < n; i++) w[i] = y[i] - (a + b * x[i]);
    if(!vars_list_store(l, w, n)) message("Memory ERROR");
}

void st_result_tools(void)
{
    void (*behind)(void) = st_view == SV_TABLE ? st_table_draw : stat_draw_results;
    bool lr = run_kind == SK_LR && !cells_shown;
    popitem_t it[6];
    int n = 0, ia = -1, ie = -1, ic = -1, ir = -1;
    if(lr) it[n++] = (popitem_t){ "Save Function", NULL, 0 };
    it[n++] = (popitem_t){ "Save Result in List", NULL, 0 };
    if(lr) it[n++] = (popitem_t){ "Save Residuals in List", NULL, 0 };
    if(run_kind == SK_MODEL)            /* CG100+ */
        it[n++] = (popitem_t){ cells_shown ? "Show Results" : "Show Expected & Cells", NULL, 0 };
    if(os_extras && run_kind == SK_TW && tw_rows) {     /* CG100+ (UX6): the tables behind the answer */
        if(tw_show != 1) { ie = n; it[n++] = (popitem_t){ "Expected Frequencies", NULL, 0 }; }
        if(tw_show != 2) { ic = n; it[n++] = (popitem_t){ "Contributions", NULL, 0 }; }
        if(tw_show) { ir = n; it[n++] = (popitem_t){ "Show Results", NULL, 0 }; }
    }
    if(os_extras) { ia = n; it[n++] = (popitem_t){ "Assumptions", NULL, 0 }; }     /* CG100+ (STW1) */
    popup_whole_frame = true;
    int r = popup_list("Tools", it, n, 0, behind);
    popup_whole_frame = false;
    if(r < 0) return;
    if(r >= 0 && (r == ie || r == ic || r == ir)) {
        tw_show = r == ie ? 1 : r == ic ? 2 : 0;
        st_view = tw_show ? SV_TABLE : SV_TEXT;
        tcol = trow = tleft = ttop = 0;
        return;
    }
    if(r == ia) {
        sn_test_assumptions(&(sn_test_t){ run_kind, p0, ex[0], num[0], ex[1], num[1], mu0, sigma[0], tlevel, clevel, pooled });
        return;
    }
    if(lr) {
        if(r == 1) save_result();
        if(r == 2) save_residuals();
        if(r == 0) { double a, b; lr_ab(&a, &b); stat_save_line(a, b, behind); }    /* APPS1: b x + a, as the OS */
        return;
    }
    if(r == 0) save_result();
    else if(run_kind == SK_MODEL) {
        cells_shown = !cells_shown;
        st_view = cells_shown ? SV_TABLE : SV_TEXT;
        tcol = trow = tleft = ttop = 0;
    }
}

//--- Test graphs ------------------------------------------------------------------------

/* Measured: Z and t are drawn over x -3.2..3.2 and y -0.13..0.45, F over x
   -0.5..5.8 and y -0.249..0.773 (for any df), chi-squared with 0 on column 45,
   x up to 1.5 df + 8.5 and its peak on row 40. The plot runs from column 3 to
   381 and rows 27 to 191, to 215 while a value is shown (the tabs go). */
static struct { double xmin, xs, ys, row0, xstep, ystep; } gw;
static int gmode;                       /* 0 graph, 1 the statistic, 2 P */
static int gside;                       /* two-tailed: which of the two */

/* Full Screen: as the other statistics graphs, the picture keeps its scale,
   stays centred sideways and keeps its height above the bottom edge */
#define GDX (FR_DR / 2)
#define GDY FR_DB
static double gx_of(int col) { return gw.xmin + (col - GDX - 3) / gw.xs; }
static int gcol(double x)
{
    double v = 3 + (x - gw.xmin) * gw.xs;
    return GDX + (v < -999 ? -999 : v > 999 ? 999 : (int)floor(v + 0.5));
}
static int grow(double y)
{
    double v = gw.row0 - y * gw.ys;
    return GDY + (v < -999 ? -999 : v > 999 ? 999 : (int)floor(v + 0.5));
}

/* a gridline's row. Z and t (measured, rows 43 76 109 141 174 206): cut off
   from 174.3 at the window's own scale, 189 rows over 0.58 */
static int grid_row(double y)
{
    if(graph.dist == SD_Z || graph.dist == SD_T)
        return GDY + (int)floor(174.3 - y * (189 / 0.58) + 1e-9);
    return grow(y);
}

static void graph_window(void)
{
    if(graph.dist == SD_Z || graph.dist == SD_T) {
        gw.xmin = -3.2;
        gw.xs = 378 / 6.4;
        gw.ys = 327.5;
        gw.row0 = 174;
        gw.xstep = 1;
        gw.ystep = 0.1;
    }
    else if(graph.dist == SD_F) {
        gw.xmin = -0.5;
        gw.xs = 378 / 6.3;
        gw.ys = 185;
        gw.row0 = 170;
        gw.xstep = 1;
        gw.ystep = 0.2;
    }
    else {
        bool low = graph.df1 <= 2;      /* (df 1 and 2 share a window, measured) */
        double xmax = 1.5 * (low ? 2 : graph.df1) + 8.5;
        gw.xmin = low ? -1 : -xmax / 8;
        gw.xs = 378 / (xmax - gw.xmin);
        double peak = low ? 0.5 : st_density(SD_CHI2, graph.df1, 0, graph.df1 - 2);
        gw.ys = (low ? 143 : 130) / (peak > 0 ? peak : 1);
        gw.row0 = 170;
        /* the labels: 1, 2 or 5 x 10^k, at least 38 columns and 40 rows apart
           (fits df 6, 10 and 114) */
        double *steps[2] = { &gw.xstep, &gw.ystep };
        double need[2] = { 38 / gw.xs, 40 / gw.ys };
        for(int i = 0; i < 2; i++) {
            if(i && low) { gw.ystep = 0.1; break; }
            double p = pow(10, floor(log10(need[i])));
            *steps[i] = p >= need[i] ? p : 2 * p >= need[i] ? 2 * p : 5 * p >= need[i] ? 5 * p : 10 * p;
        }
    }
}

/* where the shaded tails start: lo (below it) and hi (above it); NAN: none */
static void tail_ends(double *lo, double *hi)
{
    *lo = *hi = NAN;
    if(graph.tail == ST_LT) *lo = graph.stat;
    else if(graph.tail == ST_GT) *hi = graph.stat;
    else if(graph.dist == SD_F) {
        /* the other end holds the same probability (measured) */
        bool upper = st_pvalue(SD_F, graph.df1, graph.df2, graph.stat, ST_GT) <= 0.5;
        double other = st_quantile(SD_F, graph.df1, graph.df2,
                                   upper ? graph.p / 2 : 1 - graph.p / 2);
        *lo = upper ? other : graph.stat;
        *hi = upper ? graph.stat : other;
    }
    else {
        *lo = -fabs(graph.stat);
        *hi = fabs(graph.stat);
    }
}

static int plot_bottom(void) { return gmode ? at_bottom(213) : at_bottom(191); }

static void gpx(int x, int y, uint16_t c)
{
    if(x >= 3 && x <= at_right(381) && y >= 27 && y <= plot_bottom()) tpx(x, y, c);
}

static void label(double v, double step, char *out, int size)
{
    ev_num_text(fabs(v) < step / 2 ? 0 : v, 6, '-', out, size);
}

static void draw_axes(void)
{
    int bottom = plot_bottom(), ax = gcol(0), ay = grow(0);
    char t[24];
    double x0 = ceil(gx_of(3) / gw.xstep), x1 = floor(gx_of(at_right(381)) / gw.xstep + 1e-9);
    double y0 = ceil((gw.row0 - (bottom - GDY)) / gw.ys / gw.ystep),
           y1 = floor((gw.row0 + GDY - 27) / gw.ys / gw.ystep);
    if(x1 - x0 > 60 || y1 - y0 > 60) return;
    for(double i = x0; i <= x1; i++)
        for(int y = 27; y <= bottom; y++) gpx(gcol(i * gw.xstep), y, theme_grid_colour());
    for(double i = y0; i <= y1; i++)
        for(int x = 3; x <= at_right(381); x++) gpx(x, grid_row(i * gw.ystep), theme_grid_colour());
    for(int y = 27; y <= bottom; y++) gpx(ax, y, OS_BLACK);
    for(int x = 3; x <= at_right(381); x++) gpx(x, ay, OS_BLACK);
    for(double i = x0; i <= x1; i++) {
        if(i == 0 || (i < 0 && graph.dist >= SD_CHI2)) continue;
        int c = gcol(i * gw.xstep);
        for(int y = 1; y <= 3; y++) gpx(c, ay - y, OS_BLACK);
        label(i * gw.xstep, gw.xstep, t, sizeof t);
        stat_graph_text(c, ay + 3, t, 0, bottom);
    }
    for(double i = y0; i <= y1; i++) {
        if(i == 0) continue;
        int r = grid_row(i * gw.ystep);
        for(int x = 1; x <= 3; x++) gpx(ax + x, r, OS_BLACK);
        label(i * gw.ystep, gw.ystep, t, sizeof t);
        stat_graph_text(ax - 2, r - 4, t, 1, bottom);
    }
    stat_axis_marks(ax, ay, at_right(373));
    /* the origin's whole O (the statistics graphs cut theirs) */
    static uint16_t const o[13] = { 0x07c, 0x0fe, 0x1c7, 0x183, 0x183, 0x183, 0x183, 0x183,
        0x183, 0x183, 0x1c7, 0x0fe, 0x07c };
    for(int j = 0; j < 13; j++)
        for(int i = 0; i < 9; i++)
            if((o[j] >> (8 - i)) & 1) gpx(ax - 13 + i, ay + 5 + j, OS_BLACK);
}

/* the pointer of Calculate Z / T / CHI / F Value: 19 x 19 (measured), its
   outline in magenta over a white middle */
static void pointer(int x, int y)
{
    static uint32_t const edge[10] = { 0x01fc0, 0x01fc0, 0x01830, 0x01830, 0x01830, 0x01830,
        0x7f8ff, 0x7faff, 0x60e03, 0x61f03 };
    static uint32_t const fill[10] = { 0, 0, 0x00700, 0x00700, 0x00700, 0x00700,
        0x00700, 0x00500, 0x1f1fc, 0x1e0fc };
    for(int j = 0; j < 19; j++) {
        int r = j < 10 ? j : 18 - j;
        for(int i = 0; i < 19; i++) {
            if((edge[r] >> (18 - i)) & 1) gpx(x - 9 + i, y - 9 + j, 0xf81f);
            else if((fill[r] >> (18 - i)) & 1) gpx(x - 9 + i, y - 9 + j, OS_WHITE);
        }
    }
}

/* a 3 x 3 brush along the line (the OS's thick curve) */
static void thick_line(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for(int n = 0; n < 1200; n++) {
        for(int i = -1; i <= 1; i++)
            for(int j = -1; j <= 1; j++) gpx(x0 + i, y0 + j, c);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}

static double dens(double x)
{
    if(graph.dist >= SD_CHI2 && x <= 0) return 0;
    /* the OS draws the F curve with n1 and n2 as its degrees of freedom, one
       more than the test's own (measured on two curves); p and the tails
       use n - 1 */
    int one_more = graph.dist == SD_F;
    return st_density(graph.dist, graph.df1 + one_more, graph.df2 + one_more, x);
}

/* two statistics to show (a two-tailed test), the smaller first */
static int value_count(void) { return graph.tail == ST_NE && graph.dist != SD_CHI2 ? 2 : 1; }

static void thick_line(int x0, int y0, int x1, int y1, uint16_t c);

/* Measured (2 x 2): A's levels a twentieth of their range in from the sides,
   the means over 111.6 rows from row 176.3, a grid line a unit (1, 2 or 5 x
   10^k when that is closer than 15 rows) and an open square at each mean */
static void draw_plot(uint16_t col)
{
    double lo = ip->mean[0][0], hi = lo;
    for(int i = 0; i < ip->ka; i++)
        for(int j = 0; j < ip->kb; j++) {
            if(ip->mean[i][j] < lo) lo = ip->mean[i][j];
            if(ip->mean[i][j] > hi) hi = ip->mean[i][j];
        }
    double d = ip->a[ip->ka - 1] - ip->a[0], ys = 111.6 / (hi > lo ? hi - lo : 1);
    gw.xmin = ip->a[0] - d / 20;
    gw.xs = 378 / (d * 1.1);
    gw.ys = ys;
    gw.row0 = 176.3 + lo * ys;
    double need = 15 / ys, p = pow(10, floor(log10(need)));
    double step = p >= need ? p : 2 * p >= need ? 2 * p : 5 * p >= need ? 5 * p : 10 * p;
    int right = at_right(381);
    for(double v = ceil((gw.row0 - 191) / ys / step); v * step <= (gw.row0 - 27) / ys; v++) {
        int r = (int)floor(gw.row0 - v * step * ys);
        for(int x = 3; x <= right; x++) gpx(x, r, theme_grid_colour());
        for(int x = 3; x <= 5; x++) gpx(x, r, OS_BLACK);
    }
    for(int i = 0; i < ip->ka; i++)
        for(int y = 27; y <= plot_bottom(); y++) gpx(gcol(ip->a[i]), y, theme_grid_colour());
    for(int j = 0; j < ip->kb; j++)
        for(int i = 0; i < ip->ka; i++) {
            int x = gcol(ip->a[i]), y = (int)floor(gw.row0 - ip->mean[i][j] * ys);
            if(i + 1 < ip->ka)
                thick_line(x, y, gcol(ip->a[i + 1]),
                           (int)floor(gw.row0 - ip->mean[i + 1][j] * ys), col);
            for(int u = -4; u <= 4; u++)
                for(int w = -4; w <= 4; w++)
                    if(abs(u) >= 3 || abs(w) >= 3) gpx(x + u, y + w, col);
        }
}

static double value_at(int side)
{
    if(value_count() == 1) return graph.stat;
    double lo, hi;
    tail_ends(&lo, &hi);
    return side ? hi : lo;
}

void st_graph_draw(void)
{
    uint16_t col = popup_colours[colour];
    if(graph.dist == SD_PLOT) {
        stat_draw_blank();
        draw_plot(col);
        stat_tabs_test(1);
        return;
    }
    graph_window();
    stat_draw_blank();
    int right = at_right(381), ay = grow(0);
    double lo, hi;
    tail_ends(&lo, &hi);
    /* (measured) the shading first, the grid and axes over it, then the curve */
    int from = graph.dist >= SD_CHI2 ? gcol(0) : 3;
    for(int c = from; c <= right; c++) {
        double y = dens(gx_of(c));
        int r = y > 1e6 ? -999 : grow(y);
        bool in = (!isnan(lo) && c <= gcol(lo)) || (!isnan(hi) && c >= gcol(hi));
        if(in)
            for(int v = r > 27 ? r : 27; v < ay; v++)
                if((c + v) & 1) gpx(c, v, col);
    }
    draw_axes();
    int prev = 0;
    for(int c = 2; c <= right + 1; c++) {
        double y = dens(gx_of(c));
        int r = y > 1e6 ? -999 : grid_row(y);       /* the gridlines' own rows */
        if(c > 2) thick_line(c - 1, prev, c, r, col);
        prev = r;
    }
    if(!gmode) { stat_tabs_test(1); return; }
    char t[48], line[56];
    double v = gmode == 2 ? graph.p : value_at(gside);
    static char const letters[4] = { 'Z', 'T', 'C', 'F' };
    if(v != 0 && fabs(v) < 0.01) {      /* measured: 4.13892598E-3 */
        int e = (int)floor(log10(fabs(v)));
        ev_num_text(v / pow(10, e), 9, '\x87', t, sizeof t);
        int n = (int)strlen(t);
        snprintf(t + n, sizeof t - n, "\x0f%s%d", e < 0 ? "\x87" : "", e < 0 ? -e : e);
    }
    else ev_num_text(v, 10, '\x87', t, sizeof t);
    snprintf(line, sizeof line, "%c=%s", gmode == 2 ? 'P' : letters[graph.dist], t);
    if(gmode == 1) {
        int c = gcol(v);
        if(c >= 3 && c <= right) pointer(c, grid_row(dens(gx_of(c))));
    }
    stat_value_text(0, at_bottom(198), line);
}

void st_graph_open(void) { gmode = gside = 0; }

static void graph_tools(void)
{
    if(graph.dist == SD_PLOT) {         /* Trace is not built */
        static popitem_t const t[2] = { { "Trace", NULL, 0 }, { "View Window", NULL, 0 } };
        popup_whole_frame = true;
        popup_list("Tools", t, 2, 0, st_graph_draw);
        popup_whole_frame = false;
        return;
    }
    static char const *const names[4] = { "Calculate Z Value", "Calculate T Value",
        "Calculate CHI Value", "Calculate F Value" };
    popitem_t const it[3] = { { names[graph.dist], NULL, 0 }, { "Calculate P Value", NULL, 0 },
                              { "View Window", NULL, 0 } };
    popup_whole_frame = true;
    int r = popup_list("Tools", it, 3, 0, st_graph_draw);
    popup_whole_frame = false;
    if(r == 0) { gmode = 1; gside = 0; }
    if(r == 1) gmode = 2;
}

bool st_graph_key(int k)
{
    if(k == K_TOOLS) graph_tools();
    else if(gmode) {
        if((k == K_LEFT || k == K_RIGHT) && gmode == 1 && value_count() == 2) gside ^= 1;
        if(k == K_BACK || k == K_AC || k == K_EXE || k == K_OK) gmode = 0;
    }
    else if(k == K_BACK || k == K_PREVTAB) return false;
    return true;
}


void st_note_one(double m, double s, double n)
{
    mean[0] = m;
    sx[0] = s;
    num[0] = n;
}

//--- SAVE1: the test and interval forms in CG100P.VAR (stat.c calls these) ----------------
#define STT_STATE 1

void stattests_pack(void)
{
    vpack_t w;
    vp_begin(&w, STT_STATE);
    vp_u8(&w, st_test); vp_u8(&w, st_interval); vp_u8(&w, st_view);
    double const d[] = { mu0, sigma[0], sigma[1], mean[0], mean[1], sx[0], sx[1], num[0], num[1], ex[0], ex[1],
                         p0, clevel, dfree, model.trials, model.param };
    for(unsigned i = 0; i < sizeof d / sizeof *d; i++) vp_d(&w, d[i]);
    int const n[] = { by_values, pooled, list1, list2, freq1, freq2, colour, xlist, ylist, lfreq, obs_list, exp_list,
                      cntrb_list, mat_obs, mat_exp, how_many, fac_a, fac_b, dep, model.model, model.first,
                      model.estimate, model.pool, ratio_list };
    for(unsigned i = 0; i < sizeof n / sizeof *n; i++) vp_i32(&w, n[i]);
    vp_end(&w, VA_APP_STATT);
}

void stattests_unpack(void)
{
    vread_t r;
    if(!vr_begin(&r, VA_APP_STATT, STT_STATE)) return;
    int t = vr_u8(&r), iv = vr_u8(&r), v = vr_u8(&r);
    double d[16];
    int n[24];
    for(int i = 0; i < 16; i++) d[i] = vr_d(&r);
    for(int i = 0; i < 24; i++) n[i] = vr_i32(&r);
    bool ok = vr_done(&r) && t < SK_IZ1 && iv >= SK_IZ1 && iv <= SK_IT2 && v <= SV_TABLE;
    for(int i = 2; i < 19; i++) ok = ok && n[i] >= -1 && n[i] < 27;     /* lists, matrices (0-26), counts, colour */
    ok = ok && n[19] >= GM_UNIFORM && n[19] <= GM_RATIO && n[20] >= -100000 && n[20] <= 100000 && n[23] >= 0 && n[23] < 26;
    if(!ok) return;
    st_test = t; st_interval = iv; st_view = v;
    mu0 = d[0]; sigma[0] = d[1]; sigma[1] = d[2]; mean[0] = d[3]; mean[1] = d[4]; sx[0] = d[5]; sx[1] = d[6];
    num[0] = d[7]; num[1] = d[8]; ex[0] = d[9]; ex[1] = d[10]; p0 = d[11]; clevel = d[12]; dfree = d[13];
    model.trials = d[14]; model.param = d[15];
    by_values = n[0] != 0; pooled = n[1] != 0; list1 = n[2]; list2 = n[3]; freq1 = n[4]; freq2 = n[5]; colour = n[6];
    xlist = n[7]; ylist = n[8]; lfreq = n[9]; obs_list = n[10]; exp_list = n[11]; cntrb_list = n[12];
    mat_obs = n[13]; mat_exp = n[14]; how_many = n[15]; fac_a = n[16]; fac_b = n[17]; dep = n[18];
    model.model = n[19]; model.first = n[20]; model.estimate = n[21] != 0; model.pool = n[22] != 0; ratio_list = n[23];
}
