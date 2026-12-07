/* CG100+: the Equation app (Simultaneous, Polynomial; the Solver is in
   solver.c, the maths in eqroots.c).

   Measured on OS 02.20 (scrape: Equation/...):
   Type: "Equation" in the maths font, blue, at (0, 24); three 48-row items
   from row 48 (menu font at x 18, row + 15; pictures cut from the OS at x
   295); the selected one is a black bar x 0-378.
   Unknowns / Degree: maths font, 24-row lines: the question on row 48,
   "Current ... :" on 72 with the number at x 342, four choices from row 96;
   scroll bar x 380-382 over rows 96-191.
   Editor: the form of the equation in blue, menu font, at (6, 25). A cell is
   82 x 21 (black when selected, from 3 rows above the text): its sign at the
   left, the size of the coefficient right-aligned to x0 + 82 (6 characters,
   cut), the letter after it at x0 + 83. Simultaneous: 3 cells a row 103
   apart from x 50, rows 24 apart from 52, row numbers at x 24, brackets at
   x 38 and 359 (the right one only with the last column), blue arrows at row
   44 when columns are off screen. Polynomial: 3 cells a row 115 apart from x
   24; "=0" takes the cell after the last. The cell's full value is in the
   maths font at the bottom right (ending at x 378, row 168); typing is at
   the bottom left.
   Result: rows 24 apart from 54; cells x 51-122 (51-218 with a complex
   root) with the value ending at x1 + 1, brackets at x 39 and x1 + 7; the
   selected value exactly at the bottom right (ending at x 384). */
#include "equation.h"
#include "theme.h"
#include "catalog.h"
#include "vars.h"
#include "eqapp.h"
#include "x_eqx.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern bopti_image_t img_calc_status, img_calc_status_deg, img_calc_status_gra;
extern bopti_image_t img_eq_status_abi, img_eq_tabs, img_eq_icons;
extern bopti_image_t img_mod_shift, img_mod_alpha, img_mod_alock;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);

#define NEG "\x87"

enum { TYPE_SIMUL, TYPE_POLY, TYPE_SOLVER };
enum { SCR_TYPE, SCR_NUMBER, SCR_EDITOR, SCR_RESULT, SCR_SOLVER };
enum { CPLX_REAL, CPLX_RECT, CPLX_POLAR };

/* One of the two coefficient tables; kept while CG100+ runs */
typedef struct {
    int num;                    /* unknowns or degree; 0: none picked yet */
    int row, col;               /* the editor's cell (Polynomial: col only) */
    int scroll;                 /* Simultaneous: first column shown */
    value_t c[EQ_MAXVAR][EQ_MAXVAR + 1];
} table_t;

static table_t tab[2];
static int screen;
static int type;                /* the kind picked */
static int tsel;                /* Type: the item lit */
static int nsel, ntop;          /* Unknowns/Degree: item lit, first in view */

static int complex_mode;        /* CPLX_* (Settings; kept in Equation) */
static bool root_pi = true;     /* Settings: sqrt pi Result */

/* The result */
static eqpoly_t poly;
static value_t sol[EQ_MAXVAR];
static int res_rows;            /* rows in the table */
static int res_roots;           /* roots listed (the discriminant follows) */
static int res_index[EQ_MAXDEG];    /* Polynomial: which root each row is */
static bool res_complex;
static int res_sel;
static bool res_decimal;        /* FORMAT: show the decimal */
static int res_top;             /* first row in view */

#define ROWS_SEEN 5             /* rows in view (6 unknowns: measured) */

//--- Drawing helpers -----------------------------------------------------------

void eq_bar(int x0, int y0, int x1, int y1, uint16_t c)
{
    drect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1, c);
}

/* THEME1: a lit row or cell takes the theme's selection colours */
static void eq_sel(int x0, int y0, int x1, int y1)
{
    theme_sel_rect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1);
}

int eq_put(int x, int y, osfont_t f, uint16_t c, char const *s)
{
    return os_text(FR_X + x, FR_Y + y, f, c, s) - FR_X;
}

static void image(int x, int y, bopti_image_t const *img)
{
    dimage(FR_X + x, FR_Y + y, img);
}

static void part(int x, int y, bopti_image_t const *img, int left, int top, int w, int h)
{
    dsubimage(FR_X + x, FR_Y + y, img, left, top, w, h, DIMAGE_NONE);
}

void eq_blank(void)
{
    os_clear();
    os_status(complex_mode == CPLX_RECT ? &img_eq_status_abi : &img_calc_status);
    if(ev_angle != ANGLE_RAD)
        part(77, 0, ev_angle == ANGLE_DEG ? &img_calc_status_deg : &img_calc_status_gra,
             77, 0, 25, 23);
    if(complex_mode == CPLX_POLAR) {
        /* no capture of this one: "Real" is painted over in the menu font */
        eq_bar(196, 3, 232, 20, OS_BLACK);
        eq_put(198, 3, OSF_MENU, OS_WHITE, "r\x7f\x54\xe6\x47");
    }
    int mod = keypad_mod();
    if(mod == 1 || mod == 4) image(16, 0, &img_mod_shift);
    else if(mod == 2) image(16, 0, &img_mod_alpha);
    else if(mod == 3) image(16, 0, &img_mod_alock);
}

void eq_tab_bar(int which)
{
    os_strip_rows(at_bottom(193), &img_eq_tabs, 23 * which, 23, OS_SPLIT);
}

void eq_error(char const *l1, char const *l2, void (*behind)(void))
{
    popup_message(l1, l2, behind);
}

bool eq_types_something(int k)
{
    switch(k) {
    case K_UP: case K_DOWN: case K_LEFT: case K_RIGHT: case K_OK: case K_EXE: case K_BACK:
    case K_HOME: case K_ON: case K_TOOLS: case K_SETTINGS: case K_CATALOG: case K_VARIABLE:
    case K_FORMAT: case K_PGUP: case K_PGDOWN: case K_PREVTAB: case K_NEXTTAB: case K_AC:
    case K_DEL: case K_SHIFT: case K_ALPHA:
        return false;
    default:
        return true;
    }
}

/* e in the maths font, its bottom on row 188 (a plain number's top row is
   168), ending before x = right; both measured in the OS's 384 x 216 and hung
   on the bottom right corner */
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

//--- Numbers as text -------------------------------------------------------------

/* v in at most len characters: 10 significant digits, then cut (the OS shows
   -0.4142135624 as -0.414 and 1.732050808 as 1.732). Very small and very
   large numbers take an exponent (not captured). */
static void cell_text(double v, int len, char *out, int size)
{
    char t[48];
    double a = fabs(v);
    if(a >= 0.01 || a == 0) {
        ev_num_text(v, 10, NEG[0], t, sizeof t);
        if(!strchr(t, 'E')) {
            if((int)strlen(t) <= len) { snprintf(out, size, "%s", t); return; }
            char const *dot = strchr(t, '.');
            if(dot && dot - t <= len) {
                t[len] = 0;
                if(t[len - 1] == '.') t[len - 1] = 0;
                else if(strchr(t, '.')) {
                    int n = (int)strlen(t);
                    while(t[n - 1] == '0') t[--n] = 0;
                    if(t[n - 1] == '.') t[--n] = 0;
                }
                snprintf(out, size, "%s", t);
                return;
            }
        }
    }
    int e = (int)floor(log10(a));
    double m = v / pow(10, e);
    if(fabs(m) >= 9.9999999995) { e++; m /= 10; }
    char ex[12];
    snprintf(ex, sizeof ex, "E%s%d", e < 0 ? "-" : "+", e < 0 ? -e : e);
    int room = len - (int)strlen(ex);
    ev_num_text(m, 10, NEG[0], t, sizeof t);
    if(room < 1) room = 1;
    if((int)strlen(t) > room) t[room] = 0;
    int n = (int)strlen(t);
    if(n > 1 && (t[n - 1] == '.' || t[n - 1] == NEG[0])) t[n - 1] = 0;
    snprintf(out, size, "%s%s", t, ex);
}

static double angle_of(double radians)
{
    return ev_angle == ANGLE_DEG ? radians * 180 / 3.14159265358979323846
         : ev_angle == ANGLE_GRA ? radians * 200 / 3.14159265358979323846 : radians;
}

/* A result cell's text: a real number, a+bi, or r<theta */
static void root_text(value_t const *re, value_t const *im, char *out, int size)
{
    char a[24], b[24];
    if(!im || im->d == 0) { cell_text(re->d, 6, out, size); return; }
    if(complex_mode == CPLX_POLAR) {
        cell_text(hypot(re->d, im->d), 6, a, sizeof a);
        cell_text(angle_of(atan2(im->d, re->d)), 6, b, sizeof b);
        snprintf(out, size, "%s\x7f\x54%s", a, b);
        return;
    }
    a[0] = 0;
    if(re->d != 0) cell_text(re->d, 6, a, sizeof a);
    cell_text(fabs(im->d), 6, b, sizeof b);
    char const *sign = im->d < 0 ? (re->d != 0 ? "-" : NEG) : (re->d != 0 ? "+" : "");
    snprintf(out, size, "%s%s%s\x7f\x50", a, sign, strcmp(b, "1") ? b : "");
}

/* Move src's items onto the end of dst */
static void append(expr_t *dst, expr_t const *src)
{
    for(int i = 0; i < src->n; i++) {
        cursor_t c = { dst, dst->n };
        m2_insert_char(&c, ' ');
        int at = dst->n - 1;
        item_t it = src->it[i];
        if(it.a) it.a = m2_copy(it.a, dst, at);
        if(it.b) it.b = m2_copy(it.b, dst, at);
        if(it.c) it.c = m2_copy(it.c, dst, at);
        if(it.d) it.d = m2_copy(it.d, dst, at);
        dst->it[at] = it;
    }
}

/* One number as the bottom line shows it: exact if it can be, else decimal */
static void show_real(value_t v, bool decimal, expr_t *out)
{
    ev_show(v, (decimal || !v.exact) ? 2 : 1, out);
}

static void show_root(value_t re, value_t im, bool decimal, expr_t *out)
{
    if(im.d == 0) { show_real(re, decimal, out); return; }
    if(complex_mode == CPLX_POLAR) {
        value_t r = eq_number(hypot(re.d, im.d)), t = eq_number(angle_of(atan2(im.d, re.d)));
        show_real(r, true, out);
        cursor_t c = { out, out->n };
        m2_insert_string(&c, "\x7f\x54");
        expr_t *s = m2_new(NULL, 0, false);
        show_real(t, true, s);
        append(out, s);
        m2_free(s);
        return;
    }
    m2_clear(out);
    cursor_t c = { out, 0 };
    if(re.d != 0) show_real(re, decimal, out);
    c.pos = out->n;
    bool neg = im.d < 0;
    if(neg) {
        im.d = -im.d;
        for(int i = 0; i < im.n; i++) im.t[i].p = -im.t[i].p;
    }
    if(neg) m2_insert_string(&c, re.d != 0 ? "-" : NEG);
    else if(re.d != 0) m2_insert_string(&c, "+");
    if(!(fabs(im.d - 1) < 1e-12)) {
        expr_t *s = m2_new(NULL, 0, false);
        show_real(im, decimal, s);
        append(out, s);
        m2_free(s);
    }
    c.pos = out->n;
    m2_insert_string(&c, "\x7f\x50");
}

//--- Type ---------------------------------------------------------------------------

static char const *const type_names[3] = { "Simultaneous", "Polynomial", "Solver" };

/* TPL1: with CG100+'s extras the list goes on below Solver (x_eqx.c) and scrolls */
static int ntypes(void) { return os_extras ? 3 + XQ_NTYPES : 3; }
static int ttop;

static void draw_type(void)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Equation");
    int nt = ntypes();
    if(tsel < ttop) ttop = tsel;
    if(tsel > ttop + 2) ttop = tsel - 2;
    for(int r = 0; r < 3 && ttop + r < nt; r++) {
        int k = ttop + r, y = 48 + 48 * r;
        bool s = (k == tsel);
        /* UX9: with the extras' scroll bar the lit row stops short of it, so that it shows from the first screen */
        if(s) { eq_bar(0, y, at_right(378), y + 47, OS_BLACK);
                eq_sel(0, y, nt > 3 ? at_right(375) : at_right(378), y + 47); }
        eq_put(18, y + 15, OSF_MENU, s ? OS_WHITE : OS_BLACK, k < 3 ? type_names[k] : xq_type_name(k - 3));
        if(k < 3) part(at_right(295), y, &img_eq_icons, 0, 48 * (k + (s ? 3 : 0)), 84, 48);
        else xq_type_icon(k - 3, at_right(295), y, s);
        if(s && nt > 3) eq_bar(at_right(376), y, at_right(379), y + 47, OS_WHITE);
    }
    if(nt > 3) {                        /* the Solver's scroll bar, by rows */
        int y0 = 48 + 144 * ttop / nt, y1 = 48 + 144 * (ttop + 3) / nt - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
    eq_tab_bar(TB_TYPE);
    if(tsel != TYPE_SIMUL) {
        /* the second tab's name follows the item lit (only "Unknowns" was
           captured; the others are written over it) */
        char const *name = tsel == TYPE_POLY ? "Degree" : "Setup";
        int w0 = os_text_width(OSF_MENU, "Unknowns"), w = os_text_width(OSF_MENU, name);
        eq_bar(233, at_bottom(195), 233 + w0 - 1, at_bottom(212), OS_BLACK);
        eq_put(233 + (w0 - w) / 2, at_bottom(195), OSF_MENU, OS_WHITE, name);
    }
}

//--- Unknowns / Degree -----------------------------------------------------------------

#define NUMBERS 5               /* 2 to 6 */

/* A choice of the Degree list: a5 X^5 + a4 X^4 + dots + a0 = 0 (the OS's
   codes: its subscript 1 comes from another page than the other digits) */
static void degree_label(int n, char *out, int size)
{
    int len = 0;
    for(int k = n; k >= 0; k--) {
        if(n > 3 && k < n - 1 && k > 0) {
            if(k == n - 2) len += snprintf(out + len, size - len, "\xe6\xaa\xe6\xaa\xe6\xaa+");
            continue;
        }
        len += snprintf(out + len, size - len, k == 1 ? "a\xe5\xd1" : "a\xe7%c", 0x30 + k);
        if(k >= 1) len += snprintf(out + len, size - len, "X");
        if(k >= 2) len += snprintf(out + len, size - len, "\xe5%c", 0xc0 + k);
        if(k) len += snprintf(out + len, size - len, "+");
    }
    snprintf(out + len, size - len, "=0");
}

static void draw_number(void)
{
    table_t const *t = &tab[type];
    if(nsel < ntop) ntop = nsel;
    if(nsel > ntop + 3) ntop = nsel - 3;
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, type_names[type]);
    eq_put(0, 48, OSF_MATH, OS_BLACK, type == TYPE_SIMUL ? "Number of Unknowns?" : "Degree of Polynomial?");
    eq_put(0, 72, OSF_MATH, OS_BLACK, type == TYPE_SIMUL ? "Current Number" : "Current Degree");
    eq_put(324, 72, OSF_MATH, OS_BLACK, ":");
    if(t->num) {
        char s[4];
        snprintf(s, sizeof s, "%d", t->num);
        eq_put(342, 72, OSF_MATH, OS_BLACK, s);
    }
    for(int k = 0; k < 4; k++) {
        int i = ntop + k, y = 96 + 24 * k;
        bool s = (i == nsel);
        uint16_t fg = s ? OS_WHITE : OS_BLACK;
        if(s) { eq_bar(0, y, at_right(378), y + 23, OS_BLACK); eq_sel(0, y, at_right(378), y + 23); }
        char label[96];
        if(type == TYPE_SIMUL) {
            snprintf(label, sizeof label, "%d", i + 2);
            eq_put(18, y, OSF_MATH, fg, label);
            eq_put(54, y, OSF_MATH, fg, "Unknowns");
        }
        else {
            degree_label(i + 2, label, sizeof label);
            eq_put(18, y, OSF_MATH, fg, label);
        }
    }
    /* four of the five in view: 76 of the track's 96 rows (it runs to the
       bottom) */
    int track = at_bottom(96);
    int y0 = 96 + track * ntop / NUMBERS, y1 = y0 + track * 4 / NUMBERS - 1;
    eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
    eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    eq_tab_bar(type == TYPE_SIMUL ? TB_UNKNOWNS : TB_DEGREE);
}

static void clear_table(table_t *t)
{
    for(int i = 0; i < EQ_MAXVAR; i++)
        for(int j = 0; j <= EQ_MAXVAR; j++) t->c[i][j] = eq_rational(0, 1);
}

/* Pick n unknowns / degree n: a new size starts from zeros, the same size
   keeps its coefficients (measured) */
static void choose_number(int n)
{
    table_t *t = &tab[type];
    if(t->num != n) {
        t->num = n;
        clear_table(t);
    }
    t->row = t->col = t->scroll = 0;
}

//--- Editor --------------------------------------------------------------------------

static char const var_letter[EQ_MAXVAR][2] = { "X", "Y", "Z", "T", "U", "V" };

static int ncols(void) { return tab[type].num + 1; }

static void header(void)
{
    char s[96];
    int len = 0, n = tab[type].num;
    if(type == TYPE_SIMUL) {
        for(int i = 0; i < n; i++)
            len += snprintf(s + len, sizeof s - len, "%s%c\xe5\xde%s", i ? "+" : "", 'a' + i, var_letter[i]);
        snprintf(s + len, sizeof s - len, "=%c\xe5\xde", 'a' + n);
    }
    else {
        for(int k = n; k >= 0; k--) {
            len += snprintf(s + len, sizeof s - len, "%sa\xe5%c", k < n ? "+" : "", 0xd0 + k);
            if(k >= 1) len += snprintf(s + len, sizeof s - len, "X");
            if(k >= 2) len += snprintf(s + len, sizeof s - len, "\xe5%c", 0xc0 + k);
        }
        snprintf(s + len, sizeof s - len, "=0");
    }
    eq_put(6, 25, OSF_MENU, EQ_BLUE, s);
}

/* A cell at x0, text row y: sign, size and the letter after it */
static void draw_cell(int x0, int y, value_t const *v, bool show_plus, bool sel, char const *after)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    if(sel) { eq_bar(x0, y - 3, x0 + 81, y + 17, OS_BLACK); eq_sel(x0, y - 3, x0 + 81, y + 17); }
    char s[24];
    cell_text(fabs(v->d), 6, s, sizeof s);
    if(v->d < 0) eq_put(x0, y, OSF_MENU, fg, "-");
    else if(show_plus) eq_put(x0, y, OSF_MENU, fg, "+");
    eq_put(x0 + 82 - os_text_width(OSF_MENU, s), y, OSF_MENU, fg, s);
    if(after && *after) eq_put(x0 + 83, y, OSF_MENU, OS_BLACK, after);
}

/* A side of the table; its ends are drawn when that end of it is in view */
static void bracket(int x, int y0, int y1, int dir, bool top, bool end)
{
    eq_bar(x, y0, x, y1, OS_BLACK);
    if(top) eq_bar(dir > 0 ? x : x - 6, y0, dir > 0 ? x + 6 : x, y0, OS_BLACK);
    if(end) eq_bar(dir > 0 ? x : x - 6, y1, dir > 0 ? x + 6 : x, y1, OS_BLACK);
}

/* typed / cur: the line being entered (NULL: none) */
static void draw_editor_with(expr_t const *typed, cursor_t const *cur)
{
    table_t *t = &tab[type];
    int n = t->num;
    eq_blank();
    header();
    if(type == TYPE_SIMUL) {
        if(t->col < t->scroll) t->scroll = t->col;
        if(t->col > t->scroll + 2) t->scroll = t->col - 2;
        static int etop;
        if(t->row < etop) etop = t->row;
        if(t->row > etop + ROWS_SEEN - 1) etop = t->row - ROWS_SEEN + 1;
        if(etop > n - ROWS_SEEN) etop = n > ROWS_SEEN ? n - ROWS_SEEN : 0;
        int seen = n < ROWS_SEEN ? n : ROWS_SEEN;
        for(int k = 0; k < seen; k++) {
            int r = etop + k, y = 52 + 24 * k;
            char num[4];
            snprintf(num, sizeof num, "%d", r + 1);
            eq_put(24, y, OSF_MENU, OS_BLACK, num);
            for(int s = 0; s < 3 && t->scroll + s < ncols(); s++) {
                int j = t->scroll + s;
                char after[4] = "";
                if(j < n) snprintf(after, sizeof after, "%s%s", var_letter[j], j == n - 1 ? "=" : "");
                draw_cell(50 + (103 + FR_DR / 2) * s, y, &t->c[r][j], j > 0 && j < n,
                          r == t->row && j == t->col, after);
            }
        }
        int bottom = 52 + 24 * (seen - 1) + 14;
        bool first = etop == 0, last = etop + seen == n;
        bracket(38, 52, bottom, 1, first, last);
        if(t->scroll + 3 >= ncols()) bracket(at_right(359), 52, bottom, -1, first, last);
        else eq_put(at_right(365), 44, OSF_MENU, EQ_BLUE, "\xe6\x91");
        if(t->scroll > 0) eq_put(6, 44, OSF_MENU, EQ_BLUE, "\xe6\x90");
    }
    else {
        for(int j = 0; j <= n + 1; j++) {
            int x0 = 24 + (115 + FR_DR / 2) * (j % 3), y = 52 + 24 * (j / 3), power = n - j;
            if(j == n + 1) {
                eq_put(x0, y, OSF_MENU, OS_BLACK, "=0");
                break;
            }
            char after[8] = "";
            if(power >= 2) snprintf(after, sizeof after, "X\xe5%c", 0xc0 + power);
            else if(power == 1) snprintf(after, sizeof after, "X");
            draw_cell(x0, y, &t->c[0][j], j > 0, j == t->col, after);
        }
    }
    if(typed) {
        int w, up, down;
        m2_measure(typed, &w, &up, &down);
        eq_bar(0, at_bottom(189) - down - up - 1, FR_W - 1, at_bottom(192), OS_WHITE);
        /* INP2 (measured): the OS shows no cursor in the value being typed for a cell */
        m2_cursor_off = true;
        field_line(typed, cur, 0, at_right(377), at_bottom(189) - down, at_bottom(189) - down - up - 1, at_bottom(192));   /* PERF2: scrolls sideways */
        m2_cursor_off = false;
    }
    else {
        value_t v = t->c[type == TYPE_SIMUL ? t->row : 0][t->col];
        expr_t *e = m2_new(NULL, 0, false);
        show_real(v, !root_pi, e);
        draw_value(e, plain(e) ? 378 : 371);
        m2_free(e);
    }
    eq_tab_bar(TB_EDITOR);
}

static void draw_editor(void) { draw_editor_with(NULL, NULL); }

static void editor_next(void)
{
    table_t *t = &tab[type];
    if(t->col + 1 < ncols()) t->col++;
    else if(type == TYPE_SIMUL && t->row + 1 < t->num) { t->row++; t->col = 0; }
}

static bool go_home;

/* The value of a typed line; Ans is left as it was */
static int evaluate(expr_t const *e, value_t *out)
{
    char ascii[200];
    m2_to_ascii(e, ascii, sizeof ascii);
    value_t keep = ev_ans;
    expr_t *res = m2_new(NULL, 0, false);
    int rc = ev_line(ascii, res);
    m2_free(res);
    if(rc == EV_OK) {
        *out = ev_ans;
        if(out->im) rc = EV_NONREAL;
    }
    ev_ans = keep;
    return rc;
}

/* (UX8: the VARIABLE and CATALOG keys go through field_type, catalog.h, which dims the
   whole frame as this app's popups do) */

/* The line being typed, behind the popup */
static expr_t const *typing_e;
static cursor_t const *typing_c;
static void draw_typing(void) { draw_editor_with(typing_e, typing_c); }

/* Type into the selected cell. first: the key already pressed, or -1 to
   edit the present value (Tools > Edit). K_VARIABLE: the menu opens over the
   editor and a pick starts the line with that name (measured) */
static void edit_cell(int first)
{
    table_t *t = &tab[type];
    value_t *v = &t->c[type == TYPE_SIMUL ? t->row : 0][t->col];
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    /* the line as it was filled in: left unchanged, the cell keeps its value
       to full precision (a fraction stays a fraction) */
    char before[200] = "";
    typing_e = e;
    typing_c = &c;
    if(field_popup_key(first)) {
        /* UX8: CATALOG and VARIABLE open over the editor, as on the OS (tests/ux8_ref) */
        field_type(&c, first, draw_editor);
        if(m2_empty(e)) { m2_free(e); return; }
    }
    else if(first >= 0) keypad_type(&c, first);
    else if(v->d != 0) {
        ev_show(*v, v->exact ? 1 : 2, e);
        c.pos = e->n;
        m2_to_ascii(e, before, sizeof before);
    }
    while(1) {
        draw_editor_with(e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK || ((k == K_UP || k == K_DOWN) && !keypad_type(&c, k))) {
            if(m2_empty(e)) break;
            char now[200];
            m2_to_ascii(e, now, sizeof now);
            if(!before[0] || strcmp(now, before)) {
                value_t r;
                int rc = evaluate(e, &r);
                if(rc != EV_OK) { eq_error(ev_message(rc), NULL, draw_editor); continue; }
                *v = r;
            }
            if(k == K_EXE || k == K_OK) editor_next();
            else if(type == TYPE_SIMUL)
                t->row = (t->row + (k == K_UP ? t->num - 1 : 1)) % t->num;
            break;
        }
        if(k == K_UP || k == K_DOWN) continue;
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        field_type(&c, k, draw_typing);         /* UX8: the one field editor (catalog.h) */
    }
    m2_free(e);
}

//--- Solving ---------------------------------------------------------------------------

static void solve(void)
{
    table_t const *t = &tab[type];
    int n = t->num, rc;
    if(type == TYPE_SIMUL) {
        rc = eq_linear((value_t const (*)[EQ_MAXVAR + 1])t->c, n, sol);
        if(rc == EQ_NONE) { eq_error("No Solution", NULL, draw_editor); return; }
        if(rc == EQ_INFINITE) { eq_error("Infinitely Many", "Solutions", draw_editor); return; }
        if(rc != EQ_OK) { eq_error("Math ERROR", NULL, draw_editor); return; }
        res_roots = res_rows = n;
        res_complex = false;
    }
    else {
        rc = eq_poly(t->c[0], n, &poly);
        if(rc != EQ_OK) { eq_error("Math ERROR", NULL, draw_editor); return; }
        res_roots = 0;
        res_complex = false;
        for(int i = 0; i < poly.n; i++) {
            bool real = poly.r[i].im.d == 0;
            if(!real && complex_mode == CPLX_REAL) continue;
            if(!real) res_complex = true;
            res_index[res_roots++] = i;
        }
        if(!res_roots) {
            eq_error("No Real Roots.", poly.has_disc ? "\xe5\x43 is negative." : NULL, draw_editor);
            return;
        }
        res_rows = res_roots + (poly.has_disc ? 1 : 0);
    }
    res_sel = res_top = 0;
    res_decimal = false;
    screen = SCR_RESULT;
}

//--- Result ----------------------------------------------------------------------------

static void row_value(int i, value_t *re, value_t *im, int *mult)
{
    *im = eq_rational(0, 1);
    *mult = 1;
    if(type == TYPE_SIMUL) *re = sol[i];
    else if(i < res_roots) {
        eqroot_t const *r = &poly.r[res_index[i]];
        *re = r->re;
        *im = r->im;
        *mult = r->mult;
    }
    else *re = poly.disc;
}

static int width_of(expr_t const *e)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    return w;
}

/* The selected value at the bottom right. A complex one too wide for the
   screen goes to decimals, then onto two lines (not captured) */
static void draw_detail(value_t re, value_t im, bool decimal)
{
    expr_t *e = m2_new(NULL, 0, false);
    show_root(re, im, decimal, e);
    if(width_of(e) > FR_W && !decimal) show_root(re, im, true, e);
    if(width_of(e) > FR_W && im.d != 0 && complex_mode == CPLX_POLAR) {
        value_t r = eq_number(hypot(re.d, im.d)), t = eq_number(angle_of(atan2(im.d, re.d)));
        show_real(t, true, e);
        cursor_t c = { e, 0 };
        m2_insert_string(&c, "\x7f\x54");
        draw_value(e, 384);
        show_real(r, true, e);
        m2_draw(e, FR_W - width_of(e), at_bottom(144), NULL);
    }
    else if(width_of(e) > FR_W && im.d != 0 && re.d != 0 && complex_mode == CPLX_RECT) {
        show_root(eq_rational(0, 1), im, true, e);
        if(im.d > 0) {
            cursor_t c = { e, 0 };
            m2_insert_string(&c, "+");
        }
        draw_value(e, 384);
        expr_t *top = m2_new(NULL, 0, false);
        show_real(re, true, top);
        m2_draw(top, FR_W - width_of(top), at_bottom(144), NULL);
        m2_free(top);
    }
    /* measured: plain numbers end at 384, fractions and roots at 377 */
    else draw_value(e, plain(e) ? 384 : 377);
    m2_free(e);
}

static void draw_result(void)
{
    eq_blank();
    header();
    int x1 = res_complex ? 218 : 122;
    if(res_sel < res_top) res_top = res_sel;
    if(res_sel > res_top + ROWS_SEEN - 1) res_top = res_sel - ROWS_SEEN + 1;
    int seen = res_rows < ROWS_SEEN ? res_rows : ROWS_SEEN;
    for(int line = 0; line < seen; line++) {
        int i = res_top + line, y = 54 + 24 * line, mult;
        value_t re, im;
        row_value(i, &re, &im, &mult);
        if(type == TYPE_SIMUL) eq_put(26, y, OSF_MENU, OS_BLACK, var_letter[i]);
        else if(i < res_roots) {
            char s[8];
            snprintf(s, sizeof s, "X%d", i + 1);
            eq_put(14, y, OSF_MENU, OS_BLACK, s);
        }
        else eq_put(26, y, OSF_MENU, OS_BLACK, "\xe5\x43");
        bool s = (i == res_sel);
        if(s) { eq_bar(51, y - 3, x1, y + 17, OS_BLACK); eq_sel(51, y - 3, x1, y + 17); }
        char text[48];
        root_text(&re, &im, text, sizeof text);
        eq_put(x1 + 1 - os_text_width(OSF_MENU, text), y, OSF_MENU, s ? OS_WHITE : OS_BLACK, text);
        /* a repeated root: "x3" in magenta right of the table (placed from
           the manual's figure; not captured) */
        if(mult > 1) {
            char m[8];
            snprintf(m, sizeof m, "%d", mult);
            eq_put(x1 + 34, y, OSF_MENU, 0xf81f, "\xa9");
            eq_put(x1 + 48, y, OSF_MENU, 0xf81f, m);
        }
    }
    int bottom = 54 + 24 * (seen - 1) + 12;
    bracket(39, 54, bottom, 1, res_top == 0, res_top + seen == res_rows);
    bracket(x1 + 7, 54, bottom, -1, res_top == 0, res_top + seen == res_rows);

    value_t re, im;
    int mult;
    row_value(res_sel, &re, &im, &mult);
    draw_detail(re, im, res_decimal || !root_pi);
    eq_tab_bar(TB_RESULT);
}

//--- Menus -------------------------------------------------------------------------------

/* The OS's list popup with its whole frame, as in Distribution */
static int menu(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void))
{
    popup_whole_frame = true;
    int r = popup_list(title, items, n, sel, behind);
    popup_whole_frame = false;
    return r;
}

/* The fraction pictures of the Fraction Result and FORMAT Key lists */
static uint32_t const frac_art[16] = { 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000,
    0x3ffe0000, 0x00000000, 0xffff8000, 0xffff8000, 0x00000000, 0x3ffe0000, 0x3ffe0000, 0x30060000,
    0x30060000, 0x3ffe0000, 0x3ffe0000 };
static uint32_t const mixed_art[16] = { 0x000fff80, 0x000fff80, 0x000c0180, 0x000c0180, 0x000fff80,
    0xff8fff80, 0xff800000, 0xffbfffe0, 0xffbfffe0, 0xff800000, 0xff8fff80, 0x000fff80, 0x000c0180,
    0x000c0180, 0x000fff80, 0x000fff80 };

/* x, y: popup coordinates (the middle of the panel) */
static void bits(int x, int y, uint32_t const *r, int h, int w, uint16_t c)
{
    for(int j = 0; j < h; j++)
        for(int i = 0; i < w; i++)
            if((r[j] >> (31 - i)) & 1)
                gint_vram[DWIDTH * (OS_Y + y + j) + OS_X + x + i] = c;
}

static void fraction_rows(int i, int y, bool sel)
{
    bits(86, y + 1, i ? mixed_art : frac_art, 16, i ? 27 : 17, sel ? OS_WHITE : OS_BLACK);
}

static void format_rows(int i, int y, bool sel)
{
    if(i) return;
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    bits(86, y + 1, frac_art, 16, 17, fg);
    eq_put(at_mid_x(104), at_mid_y(y), OSF_MENU, fg, "\xe6\x4f");
    eq_put(at_mid_x(115), at_mid_y(y), OSF_MENU, fg, "\x86");
    eq_put(at_mid_x(130), at_mid_y(y), OSF_MENU, fg, "\xe6\x94");
    eq_put(at_mid_x(150), at_mid_y(y), OSF_MENU, fg, "Decimal");
}

/* A Settings submenu: n choices, a check on cur */
static int choose(char const *title, char const *const *labels, int n, int cur, void (*behind)(void))
{
    popitem_t o[10];
    for(int i = 0; i < n; i++) {
        o[i].label = labels[i]; o[i].value = NULL;
        o[i].flags = POP_CHECK_ANY | (i == cur ? POP_CHECK : 0);
    }
    return menu(title, o, n, 0, behind);
}

/* The Display lists. Number formats are shown but not applied yet (they
   belong to the shared settings, package P3). */
static void display_menu(void (*behind)(void))
{
    static char const *const fix[10] = { "Fix0: 0.", "Fix1: 0.1", "Fix2: 0.12", "Fix3: 0.123",
        "Fix4: 0.1234", "Fix5: 0.12345", "Fix6: 0.123456", "Fix7: 0.1234567",
        "Fix8: 0.12345678", "Fix9: 0.123456789" };
#define E1 "\xa9" "10\xe5\xca"
    static char const *const sci[10] = { "Sci1: 1" E1, "Sci2: 1.2" E1, "Sci3: 1.23" E1,
        "Sci4: 1.234" E1, "Sci5: 1.2345" E1, "Sci6: 1.23456" E1, "Sci7: 1.234567" E1,
        "Sci8: 1.2345678" E1, "Sci9: 1.23456789" E1, "Sci10: 1.234567890" E1 };
#undef E1
    static char const *const norm[2] = { "Norm1: 1.23\xa9" "10\xe5\xcc\xe5\xc3", "Norm2: 0.00123" };
    int sel = 0;
    while(1) {
        popitem_t const o[4] = {
            { "Fix", NULL, POP_CHEVRON | POP_CHECK_ANY },
            { "Sci", NULL, POP_CHEVRON | POP_CHECK_ANY },
            { "Norm", "Norm1", POP_CHEVRON | POP_CHECK_ANY | POP_CHECK },
            { "Engineer Symbol", NULL, POP_TOGGLE_OFF },
        };
        sel = menu("Settings > Display", o, 4, sel, behind);
        if(sel < 0) return;
        if(sel == 0) {
            popitem_t f[10];
            for(int i = 0; i < 10; i++) { f[i].label = fix[i]; f[i].value = NULL; f[i].flags = POP_CHECK_ANY; }
            menu("Settings > Display > Fix", f, 10, 0, behind);
        }
        if(sel == 1) {
            popitem_t f[10];
            for(int i = 0; i < 10; i++) { f[i].label = sci[i]; f[i].value = NULL; f[i].flags = POP_CHECK_ANY; }
            menu("Settings > Display > Sci", f, 10, 0, behind);
        }
        if(sel == 2) choose("Settings > Display > Norm", norm, 2, 0, behind);
    }
}

static char const *const complex_names[3] = { "Real", "a+b\x7f\x50", "r\x7f\x54\xe6\x47" };

/* Angle, Complex Mode and sqrt pi Result work; the rest show their lists */
static void settings_menu(void (*behind)(void))
{
    static char const *const angles[3] = { "Degree", "Radian", "Gradian" };
    int sel = 0;
    while(1) {
        int ai = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_GRA ? 2 : 1;
        popitem_t const items[8] = {
            { "Angle", angles[ai], POP_CHEVRON },
            { "Complex Mode", complex_names[complex_mode], POP_CHEVRON },
            { "Display", "Norm1", POP_CHEVRON },
            { "Fraction Result", "\x01", POP_CHEVRON },
            { "\x86 \xe6\x4f Result", NULL, root_pi ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
            { "\xa9" "10\xe6\xe9 Key", "\xe6\xf4\xe6\xf5\xe6\xe8", POP_CHEVRON },
            { "Show Option Numbers", NULL, POP_TOGGLE_ON },
            { "FORMAT Key", "Toggle", POP_CHEVRON },
        };
        sel = menu("Settings", items, 8, sel, behind);
        if(sel < 0) return;
        if(sel == 0) {
            static int const code[3] = { ANGLE_DEG, ANGLE_RAD, ANGLE_GRA };
            int c = choose("Settings > Angle", angles, 3, ai, behind);
            if(c >= 0) ev_angle = code[c];
        }
        if(sel == 1) {
            int c = choose("Settings > Complex Mode", complex_names, 3, complex_mode, behind);
            if(c >= 0) complex_mode = c;
        }
        if(sel == 2) display_menu(behind);
        if(sel == 3) {
            static char const *const none[2] = { "", "" };
            popup_art = fraction_rows;
            choose("Settings > Fraction Result", none, 2, 0, behind);
            popup_art = NULL;
        }
        if(sel == 4) root_pi = !root_pi;
        if(sel == 5) {
            static char const *const o[3] = { "\xa9" "10\xe6\xe8 (Power)",
                "\xe6\xfb\xb5 (Sci Notation)", "\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)" };
            choose("Settings > \xa9" "10\xe6\xe9 Key", o, 3, 2, behind);
        }
        if(sel == 7) {
            static char const *const o[2] = { "", "Format Menu" };
            popup_art = format_rows;
            choose("Settings > FORMAT Key", o, 2, 0, behind);
            popup_art = NULL;
        }
    }
}

static void editor_tools(void)
{
    /* HOMES2: Polynomial's extra tools (CG100+ extras only), on the coefficients typed */
    static popitem_t const tools[5] = { { "Edit", NULL, 0 }, { "Delete All", NULL, 0 },
        { "Divide", NULL, POP_CHEVRON }, { "Factor Theorem", NULL, 0 }, { "Root Patterns", NULL, POP_CHEVRON } };
    int r = menu("Tools", tools, os_extras && type == TYPE_POLY ? 5 : 2, 0, draw_editor);
    if(r >= 2) {
        if(xq_poly(r - 2, tab[type].c[0], tab[type].num, draw_editor)) go_home = true;
        return;
    }
    if(r == 0) edit_cell(-1);
    if(r == 1) {
        static char const *const yes[2] = { "OK", "Cancel" };
        if(popup_ask("Delete All?", yes, 2, draw_editor) == 0) {
            clear_table(&tab[type]);
            tab[type].row = tab[type].col = tab[type].scroll = 0;
        }
    }
}

//--- Keys -------------------------------------------------------------------------------

static bool forward(int k) { return k == K_OK || k == K_EXE || k == K_RIGHT || k == K_NEXTTAB; }

static void open_type(void)
{
    if(tsel >= 3) { if(xq_run(tsel - 3, draw_type)) go_home = true; return; }
    type = tsel;
    if(type == TYPE_SOLVER) {
        solver_open();
        screen = SCR_SOLVER;
    }
    else {
        screen = SCR_NUMBER;
        nsel = ntop = 0;
    }
}

static void key_type(int k)
{
    if(k == K_TOOLS && os_extras) { bool x_formula_menu(void (*)(void)); go_home = x_formula_menu(draw_type); }
    if(k == K_UP) tsel = (tsel + ntypes() - 1) % ntypes();
    if(k == K_DOWN) tsel = (tsel + 1) % ntypes();
    if(forward(k)) open_type();
}

static void key_number(int k)
{
    if(k == K_UP) nsel = (nsel + NUMBERS - 1) % NUMBERS;
    if(k == K_DOWN) nsel = (nsel + 1) % NUMBERS;
    if(k == K_BACK || k == K_PREVTAB || k == K_LEFT) screen = SCR_TYPE;
    if(forward(k)) {
        choose_number(nsel + 2);
        screen = SCR_EDITOR;
    }
}

static void key_editor(int k)
{
    table_t *t = &tab[type];
    if(k == K_BACK || k == K_PREVTAB) {
        screen = SCR_NUMBER;
        nsel = t->num - 2;
        return;
    }
    if(k == K_NEXTTAB || k == K_OK) { solve(); return; }
    /* INP1: EXE with nothing typed solves, from any cell, as on the OS (a typed
       value and EXE goes on to the next cell: edit_cell) */
    if(k == K_EXE) { solve(); return; }
    if(type == TYPE_SIMUL) {
        if(k == K_UP) t->row = (t->row + t->num - 1) % t->num;
        if(k == K_DOWN) t->row = (t->row + 1) % t->num;
        if(k == K_LEFT && t->col > 0) t->col--;
        if(k == K_RIGHT && t->col < t->num) t->col++;
    }
    else {
        if(k == K_LEFT && t->col > 0) t->col--;
        if(k == K_RIGHT && t->col < t->num) t->col++;
        if(k == K_UP && t->col >= 3) t->col -= 3;
        if(k == K_DOWN && t->col + 3 <= t->num) t->col += 3;
    }
    if(k == K_TOOLS) editor_tools();
    else if(field_popup_key(k)) edit_cell(k);           /* UX8: CATALOG too (the OS opens it) */
    else if(k == K_SHIFT || k == K_ALPHA) keypad_type(&(cursor_t){ NULL, 0 }, k);
    else if(eq_types_something(k)) edit_cell(k);
}

static void key_result(int k)
{
    int old = res_sel;
    if(k == K_BACK || k == K_PREVTAB) { screen = SCR_EDITOR; return; }
    if(k == K_UP) res_sel = (res_sel + res_rows - 1) % res_rows;
    if(k == K_DOWN) res_sel = (res_sel + 1) % res_rows;
    if(res_sel != old) res_decimal = false;
    if(k == K_FORMAT) res_decimal = !res_decimal;
}

static void eq_pack(void), eq_unpack(void);     /* SAVE1: at the end of this file */

os_next_t eq_run(void)
{
    static bool inited;
    if(!inited) {
        inited = true;
        clear_table(&tab[0]);
        clear_table(&tab[1]);
        eq_unpack();
    }
    vars_app_hook(eq_pack);
    key_wait_release();
    while(1) {
        if(screen == SCR_TYPE) draw_type();
        else if(screen == SCR_NUMBER) draw_number();
        else if(screen == SCR_EDITOR) draw_editor();
        else if(screen == SCR_RESULT) draw_result();
        else if(solver_on_result()) solver_draw_result();
        else solver_draw_setup();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_SETTINGS) {
            /* the OS ignores SETTINGS on a result */
            if(screen == SCR_RESULT || (screen == SCR_SOLVER && solver_on_result())) continue;
            settings_menu(screen == SCR_TYPE ? draw_type : screen == SCR_NUMBER ? draw_number
                        : screen == SCR_EDITOR ? draw_editor : solver_draw_setup);
        }
        else if(screen == SCR_TYPE) key_type(k);
        else if(screen == SCR_NUMBER) key_number(k);
        else if(screen == SCR_EDITOR) key_editor(k);
        else if(screen == SCR_RESULT) key_result(k);
        else {
            int r = solver_key(k);
            if(r == SV_TO_TYPE) screen = SCR_TYPE;
            if(r == SV_HOME) return GO_HOME;
        }
        if(go_home) { go_home = false; return GO_HOME; }
    }
}

//--- SAVE1: Equation's state in CG100P.VAR -------------------------------------------
/* The real OS keeps both coefficient tables, the tab and the lit cell when
   Equation is left (emulator, 2 Dec 2026), so all of it is kept here, and the
   Solver's own record (solver.c). A record that does not read back whole
   leaves the defaults. */
void solver_save(void);
void solver_load(void);
#define EQ_STATE 1

static void eq_pack(void)
{
    vpack_t w;
    vp_begin(&w, EQ_STATE);
    vp_u8(&w, screen); vp_u8(&w, type); vp_u8(&w, tsel); vp_u8(&w, nsel); vp_u8(&w, ntop);
    vp_u8(&w, res_sel); vp_u8(&w, res_top); vp_u8(&w, res_decimal);
    for(int t = 0; t < 2; t++) {
        table_t const *x = &tab[t];
        vp_u8(&w, x->num); vp_u8(&w, x->row); vp_u8(&w, x->col); vp_u8(&w, x->scroll);
        for(int r = 0; r < EQ_MAXVAR; r++)
            for(int c = 0; c <= EQ_MAXVAR; c++) vp_value(&w, &x->c[r][c]);
    }
    vp_end(&w, VA_APP_EQ);
    solver_save();
}

static void eq_unpack(void)
{
    solver_load();
    vread_t r;
    if(!vr_begin(&r, VA_APP_EQ, EQ_STATE)) return;
    table_t *t2 = malloc(2 * sizeof *t2);
    if(!t2) return;
    int s = vr_u8(&r), ty = vr_u8(&r), ts = vr_u8(&r), ns = vr_u8(&r), nt = vr_u8(&r);
    int rs = vr_u8(&r), rt = vr_u8(&r), rd = vr_u8(&r);
    bool ok = s <= SCR_SOLVER && ty <= TYPE_SOLVER && ts <= TYPE_SOLVER && ns < NUMBERS && nt < NUMBERS
           && (ty < 2 || s == SCR_SOLVER || s == SCR_TYPE);
    for(int t = 0; t < 2; t++) {
        table_t *x = &t2[t];
        x->num = vr_u8(&r); x->row = vr_u8(&r); x->col = vr_u8(&r); x->scroll = vr_u8(&r);
        ok = ok && (x->num == 0 || (x->num >= 2 && x->num <= EQ_MAXVAR))
                && x->row < EQ_MAXVAR && x->col <= EQ_MAXVAR && x->scroll <= EQ_MAXVAR;
        for(int i = 0; i < EQ_MAXVAR; i++)
            for(int c = 0; c <= EQ_MAXVAR; c++) x->c[i][c] = vr_value(&r);
    }
    if(ok && s >= SCR_EDITOR && s <= SCR_RESULT && !t2[ty].num) ok = false;
    if(ok && vr_done(&r)) {
        memcpy(tab, t2, sizeof tab);
        screen = s; type = ty; tsel = ts; nsel = ns; ntop = nt;
        if(screen == SCR_RESULT) {
            screen = SCR_EDITOR;
            solve();                        /* the result shown again (as it was: same table) */
            if(screen == SCR_RESULT && rs < res_rows && rt <= rs) { res_sel = rs; res_top = rt; res_decimal = rd != 0; }
        }
    }
    free(t2);
}
