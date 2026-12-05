/* CG100+: the Num Ineq app (2nd to 4th degree inequalities; the roots come
   from eqroots.c).

   Measured on OS 02.20 (scrape: Num Ineq/..., and tests/numineqref/):
   Degree, Type: maths font, 24-row lines: the title (blue) on row 24, the
   question on 48, "Current ... :" on 72 with its value at x 342, the choices
   from row 96; the one lit is a black bar x 0-378.
   Editor: Equation's Polynomial editor (the form in blue at (6, 25); cells
   82 x 21, three a row 115 apart from x 24, rows 52 and 76; "rel 0" takes
   the cell after the last).
   Result: the form, the solution on row 48 at x 14, then the ends X1.. rows
   24 apart from 78 (cells x 51-122, brackets at x 39 and 129). Only the rows
   that clear the selected value at the bottom right are shown: 4 under a
   plain number, 3 under a root, 2 under a fraction.

   The solution (all captured): the ends listed are only those the text
   names. Strict types join two intervals that meet at an excluded point into
   one with "and X<>Xk": the hole comes first when the interval has no lower
   end ("X<>X1 and X<X2"), otherwise after the bounds ("X1<X and X<>X2").
   Non-strict types list lone points as "X=Xk". */
#include "numineq.h"
#include "apps.h"
#include "catalog.h"
#include "eqapp.h"
#include "settings.h"
#include "vars.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

extern bopti_image_t img_calc_status, img_calc_status_deg, img_calc_status_gra;
extern bopti_image_t img_eq_tabs, img_mod_shift, img_mod_alpha, img_mod_alock;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);

/* OS character codes */
#define LE_ "\x10"
#define NE_ "\x11"
#define GE_ "\x12"

static char const *const rel_text[4] = { ">", "<", GE_, LE_ };

//--- The solution set -------------------------------------------------------------

/* "X<k>", k 1-based */
static char *name(char *p, int k)
{
    *p++ = 'X';
    *p++ = (char)('0' + k);
    return p;
}

static char *put(char *p, char const *s)
{
    while(*s) *p++ = *s++;
    return p;
}

/* A piece of the solution between roots lo and hi (-1: no end on that side),
   with the excluded points in holes (a bit per root) */
typedef struct { int lo, hi; unsigned holes; } piece_t;

/* eqroots.c is exact on repeated factors when the coefficients are fractions.
   With a surd or pi among them it works in doubles, where a root repeated
   three or four times comes out wrong in the 5th figure or not at all. So
   there the real roots are found from the derivative's: p is monotonic
   between them (halve where the sign changes), and one of them where p is 0
   is a repeated root. Ascending; returns how many. */
static double at(double const *c, int n, double x, double *size)
{
    double v = c[0], s = fabs(c[0]);
    for(int i = 1; i <= n; i++) {
        v = v * x + c[i];
        s = s * fabs(x) + fabs(c[i]);
    }
    if(size) *size = s;
    return v;
}

static int roots_by_sign(double const *c, int n, double *x, int *mult)
{
    if(n == 1) {
        x[0] = -c[1] / c[0];
        mult[0] = 1;
        return 1;
    }
    double d[NI_MAXDEG], t[NI_MAXDEG + 2], bound = 0;
    int dm[NI_MAXDEG], zero[NI_MAXDEG + 2] = { 0 };
    for(int i = 0; i < n; i++) d[i] = c[i] * (n - i);
    int k = roots_by_sign(d, n - 1, t + 1, dm);
    for(int i = 1; i <= n; i++)
        if(fabs(c[i] / c[0]) > bound) bound = fabs(c[i] / c[0]);
    t[0] = -1 - bound;
    t[k + 1] = 1 + bound;
    for(int j = 1; j <= k; j++) {
        if(fabs(t[j]) <= 1e-12 * bound) t[j] = 0;
        double size, v = at(c, n, t[j], &size);
        zero[j] = fabs(v) <= 1e-12 * size;
    }
    int found = 0;
    for(int j = 0; j <= k; j++) {
        if(zero[j]) {
            x[found] = t[j];
            mult[found++] = dm[j - 1] + 1;
        }
        else if(!zero[j + 1]) {
            double a = t[j], b = t[j + 1];
            bool up = at(c, n, b, NULL) > 0;
            if((at(c, n, a, NULL) > 0) == up) continue;
            for(int step = 0; step < 100; step++) {
                double mid = (a + b) / 2;
                if((at(c, n, mid, NULL) > 0) == up) b = mid;
                else a = mid;
            }
            x[found] = (a + b) / 2;
            mult[found++] = 1;
        }
    }
    if(zero[k + 1]) found = 0;          /* cannot be: the ends are past every root */
    return found;
}

static bool irrational(value_t v)
{
    if(!v.exact) return false;          /* a decimal: eqroots takes it as a fraction */
    for(int i = 0; i < v.n; i++)
        if(v.t[i].s != 1 || v.t[i].pi) return true;
    return false;
}

/* The distinct real roots, ascending, with how often each occurs; -1: none
   can be found (the first coefficient is 0, or overflow) */
static int real_roots(value_t const *c, int deg, value_t *x, int *mult)
{
    eqpoly_t poly;
    if(eq_poly(c, deg, &poly) != EQ_OK) return -1;
    bool surds = false;
    for(int i = 0; i <= deg; i++)
        if(irrational(c[i])) surds = true;
    if(surds && deg > 2) {
        double dc[NI_MAXDEG + 1], at_x[NI_MAXDEG];
        for(int i = 0; i <= deg; i++) dc[i] = c[i].d;
        int m = roots_by_sign(dc, deg, at_x, mult);
        for(int i = 0; i < m; i++) x[i] = eq_number(at_x[i]);
        return m;
    }
    /* eq_poly lists the real roots first, largest first */
    int m = 0;
    while(m < poly.n && poly.r[m].im.d == 0) m++;
    for(int i = 0; i < m; i++) {
        x[i] = poly.r[m - 1 - i].re;
        mult[i] = poly.r[m - 1 - i].mult;
    }
    return m;
}

int ni_solve(value_t const *c, int deg, int rel, ni_result_t *out)
{
    memset(out, 0, sizeof *out);
    out->kind = NI_MATH;
    if(deg < 2 || deg > NI_MAXDEG) return NI_MATH;
    value_t x[NI_MAXDEG];
    int mult[NI_MAXDEG], m = real_roots(c, deg, x, mult);
    if(m < 0) return NI_MATH;

    /* Which of the m + 1 intervals hold: the sign is the leading one's right
       of every root, and changes at a root of odd multiplicity */
    bool want_plus = rel == NI_GT || rel == NI_GE, strict = rel == NI_GT || rel == NI_LT;
    bool in[NI_MAXDEG + 1], plus = c[0].d > 0;
    for(int i = m; i >= 0; i--) {
        in[i] = (plus == want_plus);
        if(i && (mult[i - 1] & 1)) plus = !plus;
    }

    /* Interval i runs from root i-1 to root i */
    piece_t pc[2 * NI_MAXDEG + 1];
    int n = 0;
    if(strict) {
        for(int i = 0; i <= m; i++) {
            if(!in[i]) continue;
            if(i && in[i - 1]) {            /* the root between is a hole */
                pc[n - 1].holes |= 1u << (i - 1);
                pc[n - 1].hi = i < m ? i : -1;
            }
            else pc[n++] = (piece_t){ i - 1, i < m ? i : -1, 0 };
        }
    }
    else {
        /* every root belongs; an interval that holds joins its two ends */
        if(in[0]) pc[n++] = (piece_t){ -1, m ? 0 : -1, 0 };
        for(int i = 0; i < m; i++) {
            if(!(n && pc[n - 1].hi == i)) pc[n++] = (piece_t){ i, i, 0 };
            if(in[i + 1]) pc[n - 1].hi = i + 1 < m ? i + 1 : -1;
        }
    }

    if(!n) return out->kind = NI_NONE;
    if(n == 1 && pc[0].lo < 0 && pc[0].hi < 0 && !pc[0].holes) return out->kind = NI_ALL;

    /* number the roots the text names */
    unsigned used = 0;
    for(int i = 0; i < n; i++) {
        if(pc[i].lo >= 0) used |= 1u << pc[i].lo;
        if(pc[i].hi >= 0) used |= 1u << pc[i].hi;
        used |= pc[i].holes;
    }
    int id[NI_MAXDEG];
    for(int i = 0; i < m; i++)
        if(used & (1u << i)) {
            out->x[out->n] = x[i];
            id[i] = ++out->n;
        }

    char *p = out->text;
    for(int i = 0; i < n; i++) {
        piece_t const *q = &pc[i];
        char const *less = strict ? "<" : LE_;
        if(i) p = put(p, ", ");
        if(!strict && q->lo >= 0 && q->lo == q->hi) {
            p = name(put(p, "X="), id[q->lo]);
            continue;
        }
        bool bounds = q->lo >= 0 || q->hi >= 0, any = false;
        if(q->lo >= 0) {
            p = put(put(name(p, id[q->lo]), less), "X");
            if(q->hi >= 0) p = name(put(p, less), id[q->hi]);
            any = true;
        }
        for(int k = 0; k < m; k++)
            if(q->holes & (1u << k)) {
                if(any) p = put(p, " and ");
                p = name(put(p, "X" NE_), id[k]);
                any = true;
            }
        if(bounds && q->lo < 0) {
            if(any) p = put(p, " and ");
            p = name(put(put(p, "X"), less), id[q->hi]);
        }
    }
    *p = 0;
    return out->kind = NI_LIST;
}

//--- The app's state ---------------------------------------------------------------

enum { SCR_DEGREE, SCR_TYPE, SCR_EDITOR, SCR_RESULT };

static int screen;
static int degree;              /* 2..4; 0: none picked yet */
static int rel = -1;            /* NI_*; -1: none picked yet */
static int dsel, tsel;          /* Degree, Type: the row lit */
static int col;                 /* the editor's cell */
static value_t coef[NI_MAXDEG + 1];

static ni_result_t res;
static int res_sel, res_top;
static bool res_decimal;        /* FORMAT: show the decimal */
static bool go_home;

//--- Drawing -----------------------------------------------------------------------

static void blank(void)
{
    os_clear();
    os_status(&img_calc_status);
    eq_bar(196, 3, 232, 20, OS_BLACK);      /* no complex mode word here */
    if(ev_angle != ANGLE_RAD)
        dsubimage(FR_X + 77, FR_Y, ev_angle == ANGLE_DEG ? &img_calc_status_deg : &img_calc_status_gra,
            77, 0, 25, 23, DIMAGE_NONE);
    int mod = keypad_mod();
    bopti_image_t const *img = mod == 1 || mod == 4 ? &img_mod_shift : mod == 2 ? &img_mod_alpha
        : mod == 3 ? &img_mod_alock : NULL;
    if(img) dimage(FR_X + 16, FR_Y, img);
}

/* The Degree and Type tab bars are two of Equation's with another name
   written on them (no pictures of our own) */
static void tab_name(int x, int w, uint16_t bg, char const *s)
{
    uint16_t fg = bg == OS_WHITE ? OS_BLACK : OS_WHITE;
    eq_bar(x, at_bottom(195), x + w - 1, at_bottom(212), bg);
    eq_put(x + (w - os_text_width(OSF_MENU, s) + 1) / 2, at_bottom(195), OSF_MENU, fg, s);
}

/* "a4X4+a3X3+...+a0" in the maths font (the OS's codes: its subscript 1 comes
   from another page than the other digits) */
static char *form_label(char *p, int n)
{
    for(int k = n; k >= 0; k--) {
        if(n > 3 && k < n - 1 && k > 0) {
            if(k == n - 2) p = put(p, "\xe6\xaa\xe6\xaa\xe6\xaa+");
            continue;
        }
        if(k == 1) p = put(p, "a\xe5\xd1");
        else { p = put(p, "a\xe7"); *p++ = (char)('0' + k); }
        if(k >= 1) *p++ = 'X';
        if(k >= 2) { *p++ = '\xe5'; *p++ = (char)(0xc0 + k); }
        if(k) *p++ = '+';
    }
    *p = 0;
    return p;
}

/* Degree and Type: a title, the question, the present value, n choices */
static void draw_list(char const *title, char const *question, char const *current,
    char const *value, int n, int sel)
{
    blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, title);
    eq_put(0, 48, OSF_MATH, OS_BLACK, question);
    eq_put(0, 72, OSF_MATH, OS_BLACK, current);
    eq_put(324, 72, OSF_MATH, OS_BLACK, ":");
    eq_put(342, 72, OSF_MATH, OS_BLACK, value);
    for(int i = 0; i < n; i++) {
        int y = 96 + 24 * i;
        bool s = (i == sel);
        if(s) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
        char label[64];
        char *p = form_label(label, n == 4 ? degree : i + 2);
        if(n == 4) { p = put(put(p, rel_text[i]), "0"); *p = 0; }
        eq_put(18, y, OSF_MATH, s ? OS_WHITE : OS_BLACK, label);
    }
}

static void draw_degree(void)
{
    char v[2] = { degree ? (char)('0' + degree) : 0, 0 };
    draw_list("Numeric Inequality", "Degree of Inequality?", "Current Degree", v, 3, dsel);
    eq_tab_bar(TB_TYPE);                        /* "Type | Unknowns" */
    tab_name(67, 82, OS_WHITE, "Degree");
    tab_name(233, 82, OS_BLACK, "Type");
}

static void draw_type(void)
{
    draw_list("Type", "Type of Inequality?", "Current Type", rel >= 0 ? rel_text[rel] : "", 4, tsel);
    eq_tab_bar(TB_UNKNOWNS);                    /* "Unknowns | Editor" */
    tab_name(67, 82, OS_WHITE, "Type");
}

/* The form of the inequality in blue (Editor and Result) */
static void header(void)
{
    char s[64], *p = s;
    for(int k = degree; k >= 0; k--) {
        p = put(p, "a\xe5");
        *p++ = (char)(0xd0 + k);
        if(k >= 1) *p++ = 'X';
        if(k >= 2) { *p++ = '\xe5'; *p++ = (char)(0xc0 + k); }
        if(k) *p++ = '+';
    }
    p = put(put(p, rel_text[rel]), "0");
    *p = 0;
    eq_put(6, 25, OSF_MENU, EQ_BLUE, s);
}

#define NEG '\x87'              /* the sign of a number in a cell */

/* v in at most 6 characters, as the table cells show it: 10 significant
   digits, then cut (-1.414213562 is -1.414); an exponent below 0.01 and when
   the whole part does not fit (1.6E-4) */
static void cell_text(double v, char *out, int size)
{
    enum { LEN = 6 };
    char t[48];
    double a = fabs(v);
    if(a >= 0.01 || a == 0) {
        ev_num_text(v, 10, NEG, t, sizeof t);
        char *dot = strchr(t, '.');
        if(!strchr(t, 'E') && ((int)strlen(t) <= LEN || (dot && dot - t <= LEN))) {
            if((int)strlen(t) > LEN) {
                t[LEN] = 0;
                int n = LEN;
                if(strchr(t, '.')) {
                    while(t[n - 1] == '0') t[--n] = 0;
                    if(t[n - 1] == '.') t[--n] = 0;
                }
            }
            snprintf(out, size, "%s", t);
            return;
        }
    }
    int e = (int)floor(log10(a));
    double mant = v / pow(10, e);
    if(fabs(mant) >= 9.9999999995) { e++; mant /= 10; }
    char ex[12];
    snprintf(ex, sizeof ex, "\x0f%c%d", e < 0 ? NEG : '+', e < 0 ? -e : e);
    int room = LEN - (int)strlen(ex);
    ev_num_text(mant, 10, NEG, t, sizeof t);
    if(room < 1) room = 1;
    if((int)strlen(t) > room) t[room] = 0;
    int n = (int)strlen(t);
    if(n > 1 && (t[n - 1] == '.' || t[n - 1] == NEG)) t[n - 1] = 0;
    snprintf(out, size, "%s%s", t, ex);
}

/* One number as the bottom line shows it: exact if it can be and pi/root
   Result is on, else decimal. A fraction whose two terms are both negative
   keeps the signs on top here, (-1-√22)/3, where ev_show takes the minus out
   in front */
static void show_value(value_t v, bool decimal, expr_t *out)
{
    int mode = (decimal || !v.exact || !set_pirt()) ? 2 : 1;
    ev_show(v, mode, out);
    if(mode != 1 || v.n != 2 || v.t[0].p >= 0 || v.t[1].p >= 0) return;
    if(out->n != 2 || out->it[0].kind != IT_CHAR || out->it[1].kind != IT_FRAC) return;
    uint16_t minus = out->it[0].code;
    value_t w = v;
    w.d = -w.d;
    w.t[0].p = -w.t[0].p;
    w.t[1].p = -w.t[1].p;
    m2_clear(out);
    ev_show(w, 1, out);
    if(out->n != 1 || out->it[0].kind != IT_FRAC) return;
    expr_t *top = out->it[0].a;
    for(int i = 0; i < top->n; i++)
        if(top->it[i].kind == IT_CHAR && top->it[i].code == '+') top->it[i].code = '-';
    cursor_t c = { top, 0 };
    m2_insert_char(&c, minus);
}

/* e at the bottom right: its bottom on row 188, ending before x = right */
static void draw_value(expr_t const *e, int right)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    m2_draw(e, at_right(right) - w, at_bottom(189) - down, NULL);
}

static bool plain(expr_t const *e)
{
    for(int i = 0; i < e->n; i++)
        if(e->it[i].kind != IT_CHAR) return false;
    return true;
}

/* A cell at x0, text row y: sign, size and the letter after it */
static void draw_cell(int x0, int y, value_t const *v, bool show_plus, bool sel, char const *after)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    if(sel) eq_bar(x0, y - 3, x0 + 81, y + 17, OS_BLACK);
    char s[24];
    cell_text(fabs(v->d), s, sizeof s);
    if(v->d < 0) eq_put(x0, y, OSF_MENU, fg, "-");
    else if(show_plus) eq_put(x0, y, OSF_MENU, fg, "+");
    eq_put(x0 + 82 - os_text_width(OSF_MENU, s), y, OSF_MENU, fg, s);
    eq_put(x0 + 83, y, OSF_MENU, OS_BLACK, after);
}

/* typed / cur: the line being entered (NULL: none) */
static void draw_editor_with(expr_t const *typed, cursor_t const *cur)
{
    blank();
    header();
    for(int j = 0; j <= degree + 1; j++) {
        int x0 = 24 + (115 + FR_DR / 2) * (j % 3), y = 52 + 24 * (j / 3), power = degree - j;
        char after[8] = "";
        if(j > degree) {
            snprintf(after, sizeof after, "%s0", rel_text[rel]);
            eq_put(x0, y, OSF_MENU, OS_BLACK, after);
            break;
        }
        if(power >= 1) snprintf(after, sizeof after, power > 1 ? "X\xe5%c" : "X", 0xc0 + power);
        draw_cell(x0, y, &coef[j], j > 0, j == col, after);
    }
    if(typed) {
        int w, up, down;
        m2_measure(typed, &w, &up, &down);
        eq_bar(0, at_bottom(189) - down - up - 1, FR_W - 1, at_bottom(192), OS_WHITE);
        field_line(typed, cur, 0, at_right(377), at_bottom(189) - down, at_bottom(189) - down - up - 1, at_bottom(192));   /* PERF2: scrolls sideways */
    }
    else {
        expr_t *e = m2_new(NULL, 0, false);
        show_value(coef[col], false, e);
        draw_value(e, plain(e) ? 378 : 371);
        m2_free(e);
    }
    eq_tab_bar(TB_EDITOR);
}

static void draw_editor(void) { draw_editor_with(NULL, NULL); }

/* A side of the table; its ends are drawn when that end of it is in view */
static void bracket(int x, int y0, int y1, int dir, bool top, bool end)
{
    eq_bar(x, y0, x, y1, OS_BLACK);
    if(top) eq_bar(dir > 0 ? x : x - 6, y0, dir > 0 ? x + 6 : x, y0, OS_BLACK);
    if(end) eq_bar(dir > 0 ? x : x - 6, y1, dir > 0 ? x + 6 : x, y1, OS_BLACK);
}

static void draw_result(void)
{
    blank();
    header();
    eq_tab_bar(TB_RESULT);
    if(res.kind != NI_LIST) {
        eq_put(0, 72, OSF_MATH, OS_BLACK, res.kind == NI_NONE ? "No Solution" : "All Real Values of X");
        return;
    }
    eq_put(14, 48, OSF_MENU, OS_BLACK, res.text);
    expr_t *e = m2_new(NULL, 0, false);
    show_value(res.x[res_sel], res_decimal, e);
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    /* the rows that clear the value */
    int seen = (at_bottom(189) - up - down - 68) / 24;
    if(seen > res.n) seen = res.n;
    if(seen < 1) seen = 1;
    if(res_sel < res_top) res_top = res_sel;
    if(res_sel > res_top + seen - 1) res_top = res_sel - seen + 1;
    if(res_top > res.n - seen) res_top = res.n - seen;
    for(int line = 0; line < seen; line++) {
        int i = res_top + line, y = 78 + 24 * line;
        char s[24];
        *name(s, i + 1) = 0;
        eq_put(14, y, OSF_MENU, OS_BLACK, s);
        bool sel = (i == res_sel);
        if(sel) eq_bar(51, y - 3, 122, y + 17, OS_BLACK);
        cell_text(res.x[i].d, s, sizeof s);
        eq_put(123 - os_text_width(OSF_MENU, s), y, OSF_MENU, sel ? OS_WHITE : OS_BLACK, s);
    }
    bool first = res_top == 0, last = res_top + seen == res.n;
    int y0 = first ? 78 : 72, y1 = 78 + 24 * (seen - 1) + (last ? 12 : 18);
    bracket(39, y0, y1, 1, first, last);
    bracket(129, y0, y1, -1, first, last);
    /* plain numbers end at 384, fractions and roots at 377 */
    draw_value(e, plain(e) ? 384 : 377);
    m2_free(e);
}

static void draw(void)
{
    if(screen == SCR_DEGREE) draw_degree();
    else if(screen == SCR_TYPE) draw_type();
    else if(screen == SCR_EDITOR) draw_editor();
    else draw_result();
}

//--- Typing a coefficient -------------------------------------------------------------

/* An error panel; Settings > Error Reasons (CG100+) adds why */
static void error(int rc, char const *why, void (*behind)(void))
{
    eq_error(ev_message(rc), os_extras && set_reasons ? why : NULL, behind);
}

/* The value of a typed line; Ans is left as it was */
static int evaluate(expr_t const *e, value_t *out)
{
    char ascii[200];
    m2_to_ascii(e, ascii, sizeof ascii);
    value_t keep = ev_ans;
    expr_t *result = m2_new(NULL, 0, false);
    ev_reason = NULL;
    int rc = ev_line(ascii, result);
    m2_free(result);
    if(rc == EV_OK) {
        *out = ev_ans;
        if(out->im) { rc = EV_NONREAL; ev_reason = "A coefficient must be real"; }
        else if(out->kind) rc = EV_TYPE;
    }
    ev_ans = keep;
    return rc;
}

/* The line being typed, behind a popup */
static expr_t const *typing_e;
static cursor_t const *typing_c;
static void draw_typing(void) { draw_editor_with(typing_e, typing_c); }

static void open_menu(int k, cursor_t *c, void (*behind)(void))
{
    if(k == K_VARIABLE) {
        varmenu_whole_frame = true;
        varmenu_run(c, behind);
        varmenu_whole_frame = false;
    }
    else {
        /* The OS opens the Catalog on this Editor (captured); catalog.c has
           Num Ineq among the apps without one, so ask as Calculate (0), whose
           lists are the same */
        catalog_behind = behind;
        popup_whole_frame = true;
        catalog_run(c, 0);
        popup_whole_frame = false;
    }
}

/* Type into the selected cell. first: the key already pressed, or -1 to
   edit the present value (Tools > Edit). VARIABLE and CATALOG open over the
   editor and a pick starts the line. */
static void edit_cell(int first)
{
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    /* the line as it was filled in: left unchanged, the cell keeps its value
       to full precision (a fraction stays a fraction) */
    char before[200] = "";
    if(first == K_VARIABLE || first == K_CATALOG) {
        open_menu(first, &c, draw_editor);
        if(m2_empty(e)) { m2_free(e); return; }
    }
    else if(first >= 0) keypad_type(&c, first);
    else if(coef[col].d != 0) {
        ev_show(coef[col], coef[col].exact ? 1 : 2, e);
        c.pos = e->n;
        m2_to_ascii(e, before, sizeof before);
    }
    while(1) {
        draw_editor_with(e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e)) break;
            char now[200];
            m2_to_ascii(e, now, sizeof now);
            if(!before[0] || strcmp(now, before)) {
                value_t v;
                int rc = evaluate(e, &v);
                typing_e = e;
                typing_c = &c;
                if(rc != EV_OK) { error(rc, ev_reason, draw_typing); continue; }
                coef[col] = v;
            }
            if(col < degree) col++;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        if(k == K_VARIABLE || k == K_CATALOG) {
            typing_e = e;
            typing_c = &c;
            open_menu(k, &c, draw_typing);
            continue;
        }
        /* the tab keys, TOOLS, SETTINGS and FORMAT do nothing while typing;
           UP and DOWN only move inside a template */
        if(k == K_NEXTTAB || k == K_PREVTAB || k == K_TOOLS || k == K_SETTINGS || k == K_FORMAT)
            continue;
        keypad_type(&c, k);
    }
    m2_free(e);
}

//--- Keys -----------------------------------------------------------------------------

static void clear_coefficients(void)
{
    for(int i = 0; i <= NI_MAXDEG; i++) coef[i] = eq_rational(0, 1);
    col = 0;
}

static bool forward(int k) { return k == K_OK || k == K_EXE || k == K_NEXTTAB; }

static void key_degree(int k)
{
    if(k == K_UP) dsel = (dsel + 2) % 3;
    if(k == K_DOWN) dsel = (dsel + 1) % 3;
    if(forward(k)) {
        /* a new degree starts again: no type, all zeros */
        if(degree != dsel + 2) {
            degree = dsel + 2;
            rel = -1;
            clear_coefficients();
        }
        tsel = 0;
        screen = SCR_TYPE;
    }
}

static void key_type(int k)
{
    if(k == K_UP) tsel = (tsel + 3) % 4;
    if(k == K_DOWN) tsel = (tsel + 1) % 4;
    /* leaving the tab either way takes the row lit (measured) */
    if(k == K_BACK || k == K_PREVTAB) {
        rel = tsel;
        dsel = degree - 2;
        screen = SCR_DEGREE;
    }
    if(forward(k)) {
        rel = tsel;
        col = 0;
        screen = SCR_EDITOR;
    }
}

static void solve(void)
{
    ni_result_t r;
    if(ni_solve(coef, degree, rel, &r) == NI_MATH) {
        error(EV_MATH, coef[0].d == 0 ? "The first coefficient is 0" : "The numbers are too large",
            draw_editor);
        return;
    }
    res = r;
    res_sel = res_top = 0;
    res_decimal = false;
    screen = SCR_RESULT;
}

static void delete_all(void)
{
    static char const *const yes[2] = { "OK", "Cancel" };
    int keep = popup_ask_title_y;
    popup_ask_title_y = 49;             /* measured: as Graph&Table's */
    if(popup_ask("Delete All?", yes, 2, draw_editor) == 0) clear_coefficients();
    popup_ask_title_y = keep;
}

static void editor_tools(void)
{
    static popitem_t const tools[2] = { { "Edit", NULL, 0 }, { "Delete All", NULL, 0 } };
    popup_whole_frame = true;
    int r = popup_list("Tools", tools, 2, 0, draw_editor);
    popup_whole_frame = false;
    if(r == 0) edit_cell(-1);
    if(r == 1) delete_all();
}

static void key_editor(int k)
{
    int cells = degree + 1, last_row = degree / 3;
    switch(k) {
    case K_BACK: case K_PREVTAB:
        tsel = rel;
        screen = SCR_TYPE;
        break;
    case K_OK: case K_EXE: case K_NEXTTAB:
        solve();
        break;
    case K_LEFT:
        col = (col + cells - 1) % cells;
        break;
    case K_RIGHT:
        col = (col + 1) % cells;
        break;
    case K_DOWN:
        /* down a row; the short column ends on the last cell; wraps */
        if(col + 3 < cells) col += 3;
        else col = col / 3 == last_row ? col % 3 : cells - 1;
        break;
    case K_UP:
        if(col >= 3) col -= 3;
        else {
            col += 3 * last_row;
            if(col >= cells) col = cells - 1;
        }
        break;
    case K_AC:
        delete_all();
        break;
    case K_TOOLS:
        editor_tools();
        break;
    case K_VARIABLE: case K_CATALOG:
        edit_cell(k);
        break;
    case K_SHIFT: case K_ALPHA:
        keypad_type(&(cursor_t){ NULL, 0 }, k);
        break;
    default:
        if(eq_types_something(k)) edit_cell(k);
    }
}

static void key_result(int k)
{
    if(k == K_BACK || k == K_PREVTAB || k == K_AC) {
        col = 0;
        screen = SCR_EDITOR;
        return;
    }
    if(res.kind != NI_LIST) return;
    int old = res_sel;
    if(k == K_UP || k == K_LEFT) res_sel = (res_sel + res.n - 1) % res.n;
    if(k == K_DOWN || k == K_RIGHT) res_sel = (res_sel + 1) % res.n;
    if(res_sel != old) res_decimal = false;
    if(k == K_FORMAT) res_decimal = !res_decimal;
}

#ifdef M2_HOST
/* tests/numineqtest.py's values. SIM_NUMINEQ=1: each line of stdin is
   "rel c0 c1 [c2 ...]" (rel 0-3 as NI_*, the coefficients in the ASCII form,
   no spaces); the answer is "kind|text|x1 x2 ..." with the OS's codes for
   <=, <> and >= written as those. */
#include <stdlib.h>

static bool value_harness(void)
{
    if(!getenv("SIM_NUMINEQ")) return false;
    char line[600];
    while(fgets(line, sizeof line, stdin)) {
        char *tok = strtok(line, " \n");
        if(!tok) continue;
        int type = atoi(tok), n = 0;
        value_t c[NI_MAXDEG + 1];
        bool ok = true;
        while((tok = strtok(NULL, " \n")) && n <= NI_MAXDEG) {
            expr_t *out = m2_new(NULL, 0, false);
            if(ev_line(tok, out) != EV_OK) ok = false;
            m2_free(out);
            c[n++] = ev_ans;
        }
        ni_result_t r;
        if(!ok) { puts("input"); continue; }
        int kind = ni_solve(c, n - 1, type, &r);
        printf("%s|", kind == NI_LIST ? "list" : kind == NI_NONE ? "none" : kind == NI_ALL ? "all" : "math");
        if(kind == NI_LIST) {
            for(char const *p = r.text; *p; p++) {
                if(*p == 0x10) fputs("<=", stdout);
                else if(*p == 0x11) fputs("!=", stdout);
                else if(*p == 0x12) fputs(">=", stdout);
                else putchar(*p);
            }
            putchar('|');
            for(int i = 0; i < r.n; i++) printf("%.17g ", r.x[i].d);
        }
        putchar('\n');
    }
    fflush(stdout);
    exit(0);
}
#endif

static void numineq_pack(void), numineq_unpack(void);     /* SAVE1: at the end of this file */

os_next_t numineq_run(void)
{
#ifdef M2_HOST
    if(value_harness()) return GO_QUIT;
#endif
    static bool inited;
    if(!inited) {
        inited = true;
        clear_coefficients();
        numineq_unpack();
    }
    vars_app_hook(numineq_pack);
    key_wait_release();
    while(1) {
        draw();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_SETTINGS) {
            /* the OS ignores SETTINGS on the result */
            if(screen == SCR_RESULT) continue;
            int n;
            uint8_t const *items = settings_items(SA_NUMINEQ, &n);
            settings_run(items, n, draw);
        }
        else if(screen == SCR_DEGREE) key_degree(k);
        else if(screen == SCR_TYPE) key_type(k);
        else if(screen == SCR_EDITOR) key_editor(k);
        else key_result(k);
        if(go_home) { go_home = false; return GO_HOME; }
    }
}

//--- SAVE1: Num Ineq's state in CG100P.VAR ----------------------------------------------
/* The real OS keeps the degree, the type, the coefficients and the tab when
   Num Ineq is left (emulator, 2 Dec 2026). A result on show is worked out
   again from the same coefficients. */
#define NI_STATE 1

static void numineq_pack(void)
{
    vpack_t w;
    vp_begin(&w, NI_STATE);
    vp_u8(&w, screen); vp_u8(&w, degree); vp_u8(&w, rel + 1); vp_u8(&w, dsel); vp_u8(&w, tsel); vp_u8(&w, col);
    vp_u8(&w, res_sel); vp_u8(&w, res_top); vp_u8(&w, res_decimal);
    for(int i = 0; i <= NI_MAXDEG; i++) vp_value(&w, &coef[i]);
    vp_end(&w, VA_APP_NUMINEQ);
}

static void numineq_unpack(void)
{
    vread_t r;
    if(!vr_begin(&r, VA_APP_NUMINEQ, NI_STATE)) return;
    int s = vr_u8(&r), dg = vr_u8(&r), rl = vr_u8(&r) - 1, ds = vr_u8(&r), ts = vr_u8(&r), c = vr_u8(&r);
    int rs = vr_u8(&r), rt = vr_u8(&r), rd = vr_u8(&r);
    value_t v[NI_MAXDEG + 1];
    for(int i = 0; i <= NI_MAXDEG; i++) v[i] = vr_value(&r);
    if(!vr_done(&r) || s > SCR_RESULT || (dg && (dg < 2 || dg > NI_MAXDEG)) || rl < -1 || rl > NI_LE
       || ds > 2 || ts > 3 || c > NI_MAXDEG || (s >= SCR_EDITOR && (!dg || rl < 0)))
        return;
    memcpy(coef, v, sizeof coef);
    degree = dg; rel = rl; dsel = ds; tsel = ts; col = c;
    screen = s == SCR_RESULT ? SCR_EDITOR : s;
    if(s == SCR_RESULT) {
        ni_result_t x;
        if(ni_solve(coef, degree, rel, &x) != NI_MATH) {
            res = x;
            res_sel = rs; res_top = rt; res_decimal = rd != 0;
            screen = SCR_RESULT;
        }
    }
}
