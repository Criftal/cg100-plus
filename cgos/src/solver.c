/* CG100+: the Equation app's Solver.

   Measured on OS 02.20 (scrape: Equation/wf2, wf3): "Solver" blue on row 24;
   maths-font lines from row 48 in a 144-row window: the equation (as tall as
   its 2D form), "Solve for     :x", one line per variable with its value
   (indented to x 90; the manual's figure shows all of them, in the order
   they appear), Lower and Upper (x 18), then the Execute button. A list only
   just too long (one variable) opens scrolled to its end; after that it
   scrolls to keep the lit line and the one below it in view. Result: the equation blue on
   row 54, "x=3" at x 36 on row 78, Lft= and Rgt= below.

   Newton's method from the variable's present value, as the manual says;
   where that fails, a search for a change of sign (bisect). */
#include "equation.h"
#include "catalog.h"
#include "eqapp.h"
#include "cas.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern bopti_image_t img_eq_execute, img_eq_continue;
bool keypad_type(cursor_t *c, int k);

/* what a line of Setup is; L_VALUE lines are one per variable */
enum { L_EQ, L_FOR, L_VALUE, L_LOWER, L_UPPER, L_EXEC };

#define MAXVARS 29

static expr_t *eqn;             /* the equation, or NULL */
static int vars[MAXVARS], nvars;    /* the variables in it, in order of appearance */
static int target;              /* index into vars: the one to solve for */
static int line;                /* Setup: the line lit */
static int off;                 /* the window's scroll */
static double lower = -9e99, upper = 9e99;
static bool fresh;              /* the equation was just entered */
static bool on_result, converged;
static double res_x, res_lft, res_rgt;

bool solver_on_result(void) { return on_result; }
void solver_open(void) { on_result = false; }

//--- Variables ----------------------------------------------------------------------

/* ev_vars index of a Casio code that names a variable, or -1 */
static int var_of(int code)
{
    if(code >= 'A' && code <= 'Z') return code - 'A';
    if(code == 0x90) return 26;
    if(code == 0xE647) return 27;
    if(code == 'r') return 28;
    return -1;
}

static void collect(expr_t const *e)
{
    if(!e) return;
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind == IT_CHAR) {
            int v = var_of(it->code);
            bool have = false;
            for(int k = 0; k < nvars; k++) if(vars[k] == v) have = true;
            if(v >= 0 && !have && nvars < MAXVARS) vars[nvars++] = v;
        }
        collect(it->a); collect(it->b); collect(it->c); collect(it->d);
    }
}

static void var_name(int v, char *out)
{
    if(v < 26) { out[0] = (char)m2_shown_letter('A' + v); out[1] = 0; }     /* EZ3: as the equation draws it */
    else strcpy(out, v == 26 ? "\x90" : v == 27 ? "\xe6\x47" : "r");
}

static int line_count(void) { return 2 + nvars + 3; }

static int kind_of(int i)
{
    if(i == 0) return L_EQ;
    if(i == 1) return L_FOR;
    if(i < 2 + nvars) return L_VALUE;
    return L_LOWER + (i - 2 - nvars);
}

/* the variable of a L_VALUE line */
static int line_var(int i) { return vars[i - 2]; }

//--- Text ------------------------------------------------------------------------------

/* v as the Solver's lines show it (Norm1, with the OS's exponent) */
static void number_text(double v, char *out, int size)
{
    if(fabs(v) > 8.9e99) { snprintf(out, size, "%s9\xe6\xfc\xe6\xfd\xe5\xc9\xe5\xc9", v < 0 ? "\x87" : ""); return; }
    value_t n = eq_number(v);
    expr_t *e = m2_new(NULL, 0, false);
    ev_show(n, 2, e);
    m2_to_linear(e, out, size);
    m2_free(e);
}

//--- Setup ------------------------------------------------------------------------------

static int eq_up(expr_t const *e)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    return up;
}

static int eq_height(expr_t const *e)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    return up + down + 3;       /* 24 for plain text; the manual's fraction */
}

static void pencil_at(int y)
{
    static uint16_t const rows[15] = { 0x0018, 0x003c, 0x001e, 0x00ce, 0x01e4, 0x03f0, 0x07f0,
        0x0fe0, 0x1fc0, 0x3f80, 0x7f00, 0xfe00, 0xfc00, 0xf800, 0xf000 };
    for(int j = 0; j < 15; j++)
        for(int i = 0; i < 15; i++)
            if((rows[j] >> (15 - i)) & 1) eq_bar(at_right(362 + i), y + 4 + j, at_right(362 + i), y + 4 + j, OS_WHITE);
}

static void chevron_at(int y)
{
    static uint8_t const rows[10] = { 0xc0, 0xe0, 0x70, 0x38, 0x1c, 0x1c, 0x38, 0x70, 0xe0, 0xc0 };
    for(int j = 0; j < 10; j++)
        for(int i = 0; i < 6; i++)
            if((rows[j] >> (7 - i)) & 1) eq_bar(at_right(366 + i), y + 7 + j, at_right(366 + i), y + 7 + j, OS_WHITE);
}

/* The lines other than the equation, at screen row y */
static void setup_line(int i, int y, bool lit, expr_t const *edit, cursor_t const *cur)
{
    int k = kind_of(i);
    uint16_t fg = lit ? OS_WHITE : OS_BLACK;
    if(k == L_EXEC) {
        if(y + 24 <= 192)
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, lit ? 24 : 0, 90, 24, DIMAGE_NONE);
        return;
    }
    if(lit) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
    char name[4], num[64];
    var_name(k == L_VALUE ? line_var(i) : vars[target], name);
    int x = 18;
    if(k == L_FOR) {
        eq_put(0, y, OSF_MATH, fg, "Solve for");
        eq_put(234, y, OSF_MATH, fg, ":");
        eq_put(252, y, OSF_MATH, fg, name);
        if(lit) chevron_at(y);
        return;
    }
    if(k == L_VALUE) { x = eq_put(90, y, OSF_MATH, fg, name); x = eq_put(x, y, OSF_MATH, fg, "="); }
    if(k == L_LOWER) x = eq_put(18, y, OSF_MATH, fg, "Lower=");
    if(k == L_UPPER) x = eq_put(18, y, OSF_MATH, fg, "Upper=");
    if(edit) field_line(edit, cur, x, at_right(377), y, -1000, 1000);     /* PERF2: scrolls sideways */
    else {
        number_text(k == L_VALUE ? ev_vars[line_var(i)].d : k == L_LOWER ? lower : upper, num, sizeof num);
        eq_put(x, y, OSF_MATH, fg, num);
        if(lit) pencil_at(y);
    }
}

/* edit_line >= 0: that line is being typed (edit, cur) */
static void draw_setup_with(int edit_line, expr_t const *edit, cursor_t const *cur)
{
    eq_blank();
    expr_t const *shown = edit_line == L_EQ ? edit : eqn;
    if(!eqn || edit_line == L_EQ) {
        /* only the equation line until there is one */
        bool lit = edit_line != L_EQ;
        int up = shown ? eq_up(shown) : 0;
        if(lit) eq_bar(0, 48, at_right(378), 48 + 23, OS_BLACK);
        eq_put(0, 48 + up, OSF_MATH, lit ? OS_WHITE : OS_BLACK, "Eq:");
        if(shown && cur) field_line(shown, cur, 54, at_right(377), 48 + up, 48, at_bottom(191));    /* PERF2: scrolls sideways */
        else if(shown) m2_draw(shown, 54, 48 + up, cur);
    }
    else {
        int h = eq_height(eqn), up = eq_up(eqn);
        int count = line_count();
        int total = h + (count - 1) * 24;
        int max = total > 144 ? total - 144 : 0;
        int top = line == L_EQ ? 0 : h + (line - 1) * 24;       /* in the list */
        int bot = line == L_EQ ? h : top + 24;
        if(fresh) { off = max < 24 ? max : 0; fresh = false; }
        if(off > max) off = max;
        if(top < off) off = top;
        /* going down, the line after the lit one stays in view too (the
           manual's figure with Lower lit shows Upper) */
        int next = line + 1 < count ? bot + 24 : bot;
        if(next - off > 144) off = next - 144;
        for(int k = 1; k < count; k++) {
            int y = 48 - off + h + (k - 1) * 24;
            if(y >= 48 && y + 24 <= 192)
                setup_line(k, y, k == line && edit_line < 0, k == edit_line ? edit : NULL, cur);
        }
        int ey = 48 - off;
        bool lit = line == L_EQ && edit_line < 0;
        if(ey > 24) {
            if(lit) eq_bar(0, ey, at_right(378), ey + h - 1, OS_BLACK);
            eq_put(0, ey + up, OSF_MATH, lit ? OS_WHITE : OS_BLACK, "Eq:");
            m2_clip(48, at_bottom(191));
            if(lit) m2_draw_color(eqn, 54, ey + up, OS_WHITE);
            else m2_draw(eqn, 54, ey + up, NULL);
            m2_clip(-1000, 1000);
        }
        if(max) {
            int track = at_bottom(144);     /* to the bottom */
            int len = track * 144 / total, y0 = 48 + track * off / total, y1 = y0 + len - 1;
            eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
            eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
        }
    }
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Solver");
    eq_tab_bar(TB_SETUP);
}

void solver_draw_setup(void) { draw_setup_with(-1, NULL, NULL); }

/* PERF2 (+ on): the root found, exactly, when the symbolic core solves the equation exactly
   and one of its roots is the number found (only the letter solved for in it); NULL if not, or
   if the exact form is just the number. Worked out once per answer. */
static expr_t *res_exact;
static bool res_small;                  /* (res_exact is in the small font) */
static void exact_root(void)
{
    static double for_x = NAN;
    static char for_text[400];
    static int for_target = -1, for_extras = -1;
    char all[400] = "";
    if(eqn) m2_to_ascii(eqn, all, sizeof all);
    if(!strcmp(all, for_text) && for_target == target && for_extras == os_extras
       && (res_x == for_x || (isnan(res_x) && isnan(for_x)))) return;
    memcpy(for_text, all, sizeof all);
    for_target = target; for_x = res_x; for_extras = os_extras;
    if(res_exact) { m2_free(res_exact); res_exact = NULL; }
    if(!os_extras || !eqn || !converged || !isfinite(res_x) || !cas_init(0, 0, 0)) return;
    cas_reset();
    cx a = cas_parse(all);
    int v = vars[target];
    if(!a || cas_error || v >= S_PI) return;
    for(int s = 0; s < S_PI; s++) if(s != v && !c_free_of(a, s)) return;     /* other letters: their values are decimals */
    if(ev_angle != ANGLE_RAD && cas_has_trig(a, v)) return;
    cx eq = c_type(a) == C_REL ? a : c_rel(R_EQ, a, c_int(0));
    if(c_type(eq) != C_REL || c_kind(eq) != R_EQ) return;
    cx sol = cas_solve(eq, v);
    if(!sol || cas_error || c_type(sol) != C_LIST) return;
    for(int j = 0; j < c_n(sol); j++) {
        cx s = c_arg(sol, j);
        if(c_type(s) == C_REL) s = c_arg(s, 1);
        double d = cas_eval(s, NULL);
        if(c_has_float(s) || !(fabs(d - res_x) <= 1e-7 * (1 + fabs(res_x)))) continue;
        if(c_type(s) == C_NUM && d == floor(d) && d == res_x) return;     /* a whole number: the number shown */
        res_exact = m2_new(NULL, 0, false);
        if(res_exact) cas_show(s, res_exact);
        if(cas_error && res_exact) { m2_free(res_exact); res_exact = NULL; }
        int w, u, dn;
        if(res_exact) m2_measure(res_exact, &w, &u, &dn);
        res_small = res_exact && (u > 6 || dn > 24);
        if(res_small) m2_set_small(res_exact);     /* a fraction: small, so Lft and Rgt stay above the tabs */
        return;
    }
}


/* NOV0FIX3 (+ on): the Solver's Working and its other roots. The Solver finds one root (Casio's lines stay as
   they are); under them, when the CAS solves the equation, "Other roots: K=1/4", and a grey row "TOOLS: Working"
   (NOV1FIX1: TOOLS on a solved result, which does nothing on the OS, lists Show Working; EXE stays Casio's). The Working: the equation, Lft-Rgt=0, the root found,
   the check Lft=Rgt, the other roots. Worked out once per answer. */
#include "working.h"
extern char working_title[48];
void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
#define SV_WMAX 6
static expr_t *sv_work[SV_WMAX], *sv_other;
static int sv_nwork;
static expr_t *row_text(char const *s)
{
    expr_t *e = m2_new(NULL, 0, false);
    if(e) { cursor_t c = { e, 0 }; m2_insert_string(&c, s); }
    return e;
}
static void work_extras(void)
{
    static double for_x = NAN;
    static char for_text[400];
    static int for_target = -1, for_extras = -1, for_conv = -1;
    char all[400] = "";
    if(eqn) m2_to_ascii(eqn, all, sizeof all);
    if(!strcmp(all, for_text) && for_target == target && for_extras == os_extras && for_conv == converged
       && (res_x == for_x || (isnan(res_x) && isnan(for_x)))) return;
    memcpy(for_text, all, sizeof all);
    for_target = target; for_x = res_x; for_extras = os_extras; for_conv = converged;
    for(int i = 0; i < sv_nwork; i++) m2_free(sv_work[i]);
    sv_nwork = 0;
    if(sv_other) { m2_free(sv_other); sv_other = NULL; }
    if(!os_extras || !eqn || !converged || !isfinite(res_x)) return;
    char name[4], num[64], t[160];
    var_name(vars[target], name);
    int v = vars[target];
    cx a = 0;
    if(cas_init(0, 0, 0)) {
        cas_reset();
        a = cas_parse(all);
        if(!a || cas_error || v >= S_PI || c_type(a) != C_REL || c_kind(a) != R_EQ) a = 0;
        for(int s = 0; s < S_PI && a; s++) if(s != v && !c_free_of(a, s)) a = 0;     /* other letters: no algebra */
    }
    /* Lft-Rgt=0: 80K-320K²=0 */
    if(a) {
        cx d = cas_expand(c_sub(c_arg(a, 0), c_arg(a, 1)));
        expr_t *e = row_text("Lft-Rgt=0: "), *de = m2_new(NULL, 0, false);
        if(e && de && d && !cas_error) {
            bool p0 = cas_show_posfirst;
            cas_show_posfirst = true;           /* 80K-320K², as written */
            cas_show(d, de);
            cas_show_posfirst = p0;
            cursor_t c = { e, 0 };
            c.pos = e->n;
            m2_insert_expr(&c, de);
            m2_insert_string(&c, "=0");
            sv_work[sv_nwork++] = e;
            e = NULL;
        }
        m2_free(e);
        m2_free(de);
        cas_error = 0;
    }
    /* the root found, and the check */
    number_text(res_x, num, sizeof num);
    snprintf(t, sizeof t, "Root found: %s=%s", name, num);
    if((sv_work[sv_nwork] = row_text(t))) sv_nwork++;
    char l[64], r[64];
    number_text(res_lft, l, sizeof l);
    number_text(res_rgt, r, sizeof r);
    snprintf(t, sizeof t, "Check: Lft=%s, Rgt=%s%s", l, r, !strcmp(l, r) ? ", so Lft=Rgt" : "");
    if((sv_work[sv_nwork] = row_text(t))) sv_nwork++;
    /* every other real root, exact */
    if(a && (ev_angle == ANGLE_RAD || !cas_has_trig(a, v))) {
        cx sol = cas_solve(a, v);
        if(sol && !cas_error && c_type(sol) == C_LIST) {
            expr_t *e = row_text("Other roots: ");
            int n = 0;
            for(int j = 0; j < c_n(sol) && e; j++) {
                cx s = c_arg(sol, j);
                if(c_type(s) == C_REL) s = c_arg(s, 1);
                double d = cas_eval(s, NULL);
                if(!isfinite(d) || fabs(d - res_x) <= 1e-7 * (1 + fabs(res_x))) continue;
                expr_t *se = m2_new(NULL, 0, false);
                if(!se) break;
                cas_show(s, se);
                cursor_t c = { e, 0 };
                c.pos = e->n;
                if(n++) m2_insert_string(&c, ", ");
                m2_insert_string(&c, name);
                m2_insert_char(&c, '=');
                m2_insert_expr(&c, se);
                m2_free(se);
            }
            if(n && e && !cas_error) {
                sv_other = m2_copy(e, NULL, 0);
                if(sv_nwork < SV_WMAX) sv_work[sv_nwork++] = e;
                else m2_free(e);
            }
            else m2_free(e);
        }
        cas_error = 0;
    }
}
/* under Rgt (bottom y): the other roots and the grey row, as far as they fit; the grey row on the title row when not */
static void draw_extras(int y)
{
    work_extras();
    if(!sv_nwork) return;
    int B = at_bottom(193);
    if(sv_other) {
        expr_t *s = m2_copy(sv_other, NULL, 0);
        if(s) {
            m2_set_small(s);
            wvline_t L[4];
            int n = wv_wrap(s, L, 0, 4, 360);
            for(int k = 0; k < n; k++) {
                int h = wv_line_h(&L[k]);
                if(y + h > B) break;
                wv_draw_at(&L[k], 0, y, OS_BLACK, 48, B);
                y += h;
            }
            m2_free(s);
        }
    }
    int w = os_text_width(OSF_MENU, "TOOLS: Working");
    int hy = y + 19 <= B ? y : 24;
    os_text(FR_X + at_right(377) - w, FR_Y + hy, OSF_MENU, 0x7bef, "TOOLS: Working");
}

void solver_draw_result(void)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Solver");
    int h = eq_height(eqn), up = eq_up(eqn);
    int y = 48 + up;
    eq_put(0, y, OSF_MATH, EQ_BLUE, "Eq:");
    m2_draw_color(eqn, 54, y, EQ_BLUE);
    y = 48 + h;
    char name[4], num[64];
    var_name(vars[target], name);
    exact_root();
    if(res_exact) {
        /* PERF2: the exact root on a row of its own (blue, as Graph Solve's), the OS's decimal under it */
        int w, eu, ed;
        m2_measure(res_exact, &w, &eu, &ed);
        bool small = res_small;
        int ly = y + eu, my = y + eu, rh = eu + (ed > 24 ? ed : 24);
        if(small) {                             /* its bar level with the "=" (measured: 14 px under the label's top) */
            ly = y; my = y + 14;
            if(my - eu < y) { ly += y - (my - eu); my = y + eu; }
            rh = (ly + 24 > my + ed ? ly + 24 : my + ed) - y;
        }
        int ex = eq_put(36, ly, OSF_MATH, EQ_BLUE, name);
        ex = eq_put(ex, ly, OSF_MATH, EQ_BLUE, "=");
        m2_clip_x(ex, at_right(377));
        m2_draw_color(res_exact, ex, my, EQ_BLUE);
        m2_clip_x(-1000, 1000);
        y += rh;
    }
    int x = eq_put(36, y, OSF_MATH, OS_BLACK, name);
    x = eq_put(x, y, OSF_MATH, OS_BLACK, "=");
    number_text(res_x, num, sizeof num);
    eq_put(x, y, OSF_MATH, OS_BLACK, num);
    number_text(res_lft, num, sizeof num);
    x = eq_put(0, y + 24, OSF_MATH, OS_BLACK, "Lft=");
    eq_put(x, y + 24, OSF_MATH, OS_BLACK, num);
    number_text(res_rgt, num, sizeof num);
    x = eq_put(0, y + 48, OSF_MATH, OS_BLACK, "Rgt=");
    eq_put(x, y + 48, OSF_MATH, OS_BLACK, num);
    draw_extras(y + 72);                        /* NOV0FIX3 */
    /* not converged: the Continue button (the manual's picture of it; its
       place was not captured, so it sits where Execute does) */
    if(!converged) dimage(FR_X + at_right(282), FR_Y + at_bottom(168), &img_eq_continue);
    eq_tab_bar(TB_SOLVED);
}

//--- Solving ----------------------------------------------------------------------------

static char left_text[200], right_text[200];

static bool sides(void)
{
    char all[400];
    m2_to_ascii(eqn, all, sizeof all);
    char *eqs = strchr(all, '=');
    if(eqs) {
        *eqs = 0;
        if(strchr(eqs + 1, '=')) return false;
        snprintf(right_text, sizeof right_text, "%s", eqs + 1);
    }
    else strcpy(right_text, "0");
    snprintf(left_text, sizeof left_text, "%s", all);
    return left_text[0] && right_text[0];
}

static bool side_values(int v, double x, double *l, double *r)
{
    ev_vars[v] = eq_number(x);
    return ev_value(left_text, l) && ev_value(right_text, r);
}

static bool f_at(int v, double x, double *f)
{
    double l, r;
    if(!side_values(v, x, &l, &r)) return false;
    *f = l - r;
    return isfinite(*f);
}

/* Newton from x0, kept inside the limits. Returns 0 converged, 1 stopped
   short (Continue), 2 no usable value */
static int newton(int v, double x0, double *root)
{
    double x = x0, f;
    if(x < lower) x = lower;
    if(x > upper) x = upper;
    if(!f_at(v, x, &f)) {
        /* the start is outside the function's domain: try nearby ones */
        static double const also[6] = { 1, -1, 0.5, 10, -10, 0 };
        int i = 0;
        for(; i < 6; i++)
            if(also[i] >= lower && also[i] <= upper && f_at(v, also[i], &f)) break;
        if(i == 6) return 2;
        x = also[i];
    }
    bool ran_out = true;
    for(int it = 0; it < 200; it++) {
        if(f == 0) { *root = x; return 0; }
        double h = 1e-7 * (fabs(x) > 1e-3 ? fabs(x) : 1e-3), fp, fm, d;
        bool up = f_at(v, x + h, &fp), dn = f_at(v, x - h, &fm);
        if(up && dn) d = (fp - fm) / (2 * h);
        else if(up) d = (fp - f) / h;
        else if(dn) d = (f - fm) / h;
        else { ran_out = false; break; }
        if(d == 0 || !isfinite(d)) {
            x += x == 0 ? 0.1 : fabs(x) * 0.1;      /* off the flat spot */
            if(x > upper || !f_at(v, x, &f)) break;
            continue;
        }
        double step = f / d, next = x - step, fn;
        if(next < lower) next = (x + lower) / 2;
        if(next > upper) next = (x + upper) / 2;
        /* halve a step that leaves the domain */
        int halves = 0;
        while(!f_at(v, next, &fn) && halves++ < 60) next = (x + next) / 2;
        if(halves > 60) break;
        bool small = fabs(next - x) <= 1e-14 * (fabs(next) > 1 ? fabs(next) : 1);
        x = next; f = fn;
        if(small) {
            /* a step that stalls away from a root has not converged */
            double l, r;
            side_values(v, x, &l, &r);
            if(fabs(l - r) <= 1e-8 * (1 + fabs(l) + fabs(r))) { *root = x; return 0; }
            break;
        }
    }
    *root = x;
    double l, r;
    if(!side_values(v, x, &l, &r)) return 2;
    /* still moving after every step: not converged, however small Lft - Rgt
       looks (1/x = 0 runs off to infinity) */
    if(ran_out) return 1;
    return fabs(l - r) <= 1e-8 * (1 + fabs(l) + fabs(r)) ? 0 : 1;
}

/* When Newton goes round in circles or runs off: look outwards from x0 for a
   change of sign inside the limits and halve it down. A jump across a pole
   changes sign too, so the two sides must really meet. */
static bool bisect(int v, double x0, double *root)
{
    if(x0 < lower) x0 = lower;
    if(x0 > upper) x0 = upper;
    double at[2] = { x0, x0 }, fat[2];
    bool have[2];
    have[0] = have[1] = f_at(v, x0, &fat[0]);
    fat[1] = fat[0];
    double step = 0.01;
    for(int i = 0; i < 120; i++, step *= 1.25) {
        for(int side = 0; side < 2; side++) {
            double x = at[side] + (side ? step : -step), f = 0;
            if(x < lower) x = lower;
            if(x > upper) x = upper;
            if(x == at[side]) continue;
            bool ok = f_at(v, x, &f);
            if(ok && have[side] && (f == 0 || (f < 0) != (fat[side] < 0))) {
                double a = at[side], b = x, fa = fat[side];
                for(int k = 0; k < 200 && f != 0; k++) {
                    double m = (a + b) / 2, fm;
                    if(m == a || m == b || !f_at(v, m, &fm)) break;
                    if(fm == 0) { a = b = m; break; }
                    if((fm < 0) == (fa < 0)) { a = m; fa = fm; }
                    else b = m;
                }
                double m = f == 0 ? x : (a + b) / 2, l, r;
                if(side_values(v, m, &l, &r) && fabs(l - r) <= 1e-8 * (1 + fabs(l) + fabs(r))) {
                    *root = m;
                    return true;
                }
            }
            at[side] = x; fat[side] = f; have[side] = ok;
        }
    }
    return false;
}

static void execute(void)
{
    if(!sides()) { eq_error("Syntax ERROR", NULL, solver_draw_setup); return; }
    int v = vars[target];
    value_t keep = ev_vars[v];
    double x;
    int rc = lower > upper ? 2 : newton(v, keep.d, &x);
    if(rc && lower <= upper) {
        double other;
        if(bisect(v, keep.d, &other)) { x = other; rc = 0; }
    }
    if(rc == 2) {
        ev_vars[v] = keep;
        eq_error(lower > upper ? "Range ERROR" : "Can\x27t Solve!", NULL, solver_draw_setup);
        return;
    }
    /* a root within rounding of a short decimal is that decimal */
    char t[32];
    ev_num_text(x, 14, '-', t, sizeof t);
    double tidy, l, r, l2, r2;
    if(ev_value(t, &tidy) && side_values(v, tidy, &l, &r) && side_values(v, x, &l2, &r2)
       && fabs(l - r) <= fabs(l2 - r2)) x = tidy;
    side_values(v, x, &res_lft, &res_rgt);
    ev_vars[v] = eq_number(x);
    res_x = x;
    converged = rc == 0;
    on_result = true;
}

//--- Entry -----------------------------------------------------------------------------

/* UX8: the line being typed, behind the Catalog and Variable */
static int typing_line;
static expr_t const *typing_e;
static cursor_t const *typing_c;
static void draw_typing(void) { draw_setup_with(typing_line, typing_e, typing_c); }

/* Type on a line; first: the key pressed, or -1 to edit what is there.
   True when EXE or OK accepted it */
static bool enter(int k_line, int first)
{
    expr_t *e = (first < 0 && k_line == L_EQ && eqn) ? m2_copy(eqn, NULL, 0) : m2_new(NULL, 0, false);
    cursor_t c = { e, e->n };
    typing_line = k_line;
    typing_e = e;
    typing_c = &c;
    if(field_popup_key(first)) {
        /* UX8: the Eq line takes CATALOG and VARIABLE, as on the OS (tests/ux8_ref) */
        field_type(&c, first, solver_draw_setup);
        if(m2_empty(e)) { m2_free(e); return false; }
    }
    else if(first >= 0) keypad_type(&c, first);
    else if(k_line != L_EQ) {
        int kd = kind_of(k_line);
        double v = kd == L_VALUE ? ev_vars[line_var(k_line)].d : kd == L_LOWER ? lower : upper;
        char t[32];
        ev_num_text(v, 10, '\x87', t, sizeof t);
        if(!strchr(t, 'E')) m2_insert_string(&c, t);
    }
    char before[160] = "";
    if(first < 0 && k_line != L_EQ) m2_to_ascii(e, before, sizeof before);
    bool done = false, keep = false;
    while(!done) {
        draw_setup_with(k_line, e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e)) break;
            if(k_line == L_EQ) {
                if(eqn) m2_free(eqn);
                eqn = e;
                keep = true;
                int old = nvars ? vars[target] : -1;
                nvars = 0;
                collect(eqn);
                target = 0;
                for(int i = 0; i < nvars; i++) if(vars[i] == old) target = i;
                if(!nvars) { eqn = NULL; keep = false; eq_error("Variable ERROR", NULL, solver_draw_setup); break; }
                line = 1;                       /* Solve for */
                fresh = true;
                return true;
            }
            char ascii[160];
            m2_to_ascii(e, ascii, sizeof ascii);
            double r;
            if(before[0] && !strcmp(ascii, before)) {   /* unchanged: kept exactly */
                if(line < line_count() - 1) line++;
                m2_free(e);
                return true;
            }
            if(!ev_value(ascii, &r)) { eq_error("Syntax ERROR", NULL, solver_draw_setup); continue; }
            if(kind_of(k_line) == L_VALUE) ev_vars[line_var(k_line)] = eq_number(r);
            if(kind_of(k_line) == L_LOWER) lower = r;
            if(kind_of(k_line) == L_UPPER) upper = r;
            if(line < line_count() - 1) line++;
            m2_free(e);
            return true;
        }
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        if(k_line == L_EQ) field_type(&c, k, draw_typing);      /* UX8: the one field editor */
        else keypad_type(&c, k);
    }
    if(!keep) m2_free(e);
    return false;
}

static void delete_equation(void)
{
    if(eqn) m2_free(eqn);
    eqn = NULL;
    nvars = target = line = 0;
}

static void solve_for_menu(void)
{
    popitem_t it[MAXVARS];
    static char names[MAXVARS][4];
    for(int i = 0; i < nvars; i++) {
        var_name(vars[i], names[i]);
        it[i].label = names[i];
        it[i].value = NULL;
        it[i].flags = POP_CHECK_ANY | (i == target ? POP_CHECK : 0);
    }
    popup_whole_frame = true;
    int r = popup_list("Solve for", it, nvars, target, solver_draw_setup);
    popup_whole_frame = false;
    /* INP1: a pick moves on to the next line, as on the OS (EXE EXE from Solve for reaches the value) */
    if(r >= 0) { target = r; if(line < line_count() - 1) line++; }
}

/* Tools: Recall, Delete (as captured, on an empty line). Recall needs the
   shared function memory (P2): it only closes. */
static void tools(void)
{
    static popitem_t const it[2] = { { "Recall", NULL, 0 }, { "Delete", NULL, 0 } };
    popup_whole_frame = true;
    int r = popup_list("Tools", it, 2, 0, solver_draw_setup);
    popup_whole_frame = false;
    if(r == 1) delete_equation();
}

int solver_key(int k)
{
    if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); return SV_STAY; }
    if(on_result) {
        if(k == K_BACK || k == K_PREVTAB) on_result = false;
        else if((k == K_OK || k == K_EXE) && !converged) { on_result = false; execute(); }
        else if(k == K_TOOLS && os_extras && sv_nwork) {    /* NOV0FIX3, NOV1FIX1: the grey row names this route */
            static popitem_t const it[1] = { { "Show Working", NULL, 0 } };
            popup_whole_frame = true;
            int r = popup_list("Tools", it, 1, 0, solver_draw_result);
            popup_whole_frame = false;
            if(r == 0) {
                snprintf(working_title, sizeof working_title, "Working: Solver");
                working_view(eqn, sv_work, sv_nwork);
            }
        }
        return SV_STAY;
    }
    if(k == K_BACK || k == K_PREVTAB) return SV_TO_TYPE;
    if(!eqn) {
        line = 0;
        if(k == K_TOOLS) tools();
        else if(k == K_OK || k == K_EXE) enter(L_EQ, -1);
        else if(eq_types_something(k) || field_popup_key(k)) enter(L_EQ, k);
        return SV_STAY;
    }
    if(k == K_UP) line = (line + line_count() - 1) % line_count();
    if(k == K_DOWN) line = (line + 1) % line_count();
    int kd = kind_of(line);
    if(k == K_TOOLS) tools();
    else if(k == K_NEXTTAB) execute();
    else if(k == K_DEL && kd == L_EQ) delete_equation();
    else if(k == K_OK || k == K_EXE || k == K_RIGHT) {
        if(kd == L_FOR) solve_for_menu();
        else if(kd == L_EXEC) { if(k != K_RIGHT) execute(); }
        else enter(line, -1);
    }
    else if(kd != L_FOR && kd != L_EXEC && (eq_types_something(k) || (kd == L_EQ && field_popup_key(k)))) enter(line, k);
    return SV_STAY;
}

//--- SAVE1: the Solver's state in CG100P.VAR (equation.c calls these) --------------------
/* The equation, the unknown, the lit line, the bounds and the result shown;
   the variables' values are Alpha variables (kept by vars.c). */
#include "vars.h"
#define SV_STATE 1

void solver_save(void)
{
    vpack_t w;
    vp_begin(&w, SV_STATE);
    vp_expr(&w, eqn);
    vp_u8(&w, target); vp_u8(&w, line); vp_u16(&w, off);
    vp_d(&w, lower); vp_d(&w, upper);
    vp_u8(&w, on_result); vp_u8(&w, converged);
    vp_d(&w, res_x); vp_d(&w, res_lft); vp_d(&w, res_rgt);
    vp_end(&w, VA_APP_SOLVER);
}

void solver_load(void)
{
    vread_t r;
    if(!vr_begin(&r, VA_APP_SOLVER, SV_STATE)) return;
    expr_t *e = vr_expr(&r);
    int t = vr_u8(&r), l = vr_u8(&r), o = vr_u16(&r);
    double lo = vr_d(&r), up = vr_d(&r);
    int onr = vr_u8(&r), conv = vr_u8(&r);
    double x = vr_d(&r), lf = vr_d(&r), rg = vr_d(&r);
    if(!vr_done(&r)) { if(e) m2_free(e); return; }
    if(eqn) m2_free(eqn);
    eqn = e;
    nvars = 0;
    collect(eqn);
    if(!nvars && eqn) { m2_free(eqn); eqn = NULL; }
    target = t < nvars ? t : 0;
    line = l < line_count() ? l : 0;
    off = o < 2000 ? o : 0;
    lower = lo; upper = up;
    on_result = onr && eqn; converged = conv != 0;
    res_x = x; res_lft = lf; res_rgt = rg;
}
