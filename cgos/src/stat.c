/* CG100+: the Statistics app.

   Measured on OS 02.20 (scrape: Statistics/wf1..wf6):
   List Editor: lines on columns 37, 121, 205, 289, 373 over rows 24-167 and
   on rows 46 and 70; four rows of data from row 71, 24 apart; the cursor is a
   black cell; the entry line (maths font) is at (0, 168), where the value of
   the cell under the cursor shows right-aligned.
   Setup: the kind of calculation as a blue title on row 24, then 24-row lines
   in the maths font.
   Results: blue title, six lines from row 48; names at x 18, '=' at 108,
   values with 10 significant digits cut to 10 characters.
   Graphs: columns 3-381; the data's smallest and largest x leave a sixth of
   their difference at each side; the smallest y is on row 176 and the
   largest on row 64.

   Coordinates are the frame's (os.h). With Full Screen on, what the OS hangs
   on the right or bottom edge follows that edge, the list's columns and rows
   spread, and a graph keeps its scale and fills the larger plot. The pop_
   helpers draw on top of popups, in the popup's own centred coordinates. */
#include "os.h"
#include "theme.h"
#include "osfont.h"
#include "math2d.h"
#include "catalog.h"
#include "eval.h"
#include "statmath.h"
#include "vars.h"
#include "binomtest.h"
#include "fn_dist.h"
#include "stattests.h"
#include "fn_stat.h"
#include "x_statnotes.h"
#include "x_eqx.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern bopti_image_t img_stat_status, img_stat_tabs, img_dist_execute;
extern bopti_image_t img_calc_status_deg, img_calc_status_gra;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);

#define BLUE  0x001f
#define CYAN  0x07ff
#define NEG   ((char)0x87)

#define NLIST VARS_LISTS
#define LROWS VARS_LIST_MAX

enum { TB_LIST, TB_CALC_SETUP, TB_RESULTS, TB_GRAPH_SETUP, TB_TEST_SETUP,
       TB_GRAPH_MORE, TB_GRAPH, TB_PIE, TB_TEST_RESULTS };
#define TB_GRESULT TB_TEST_RESULTS     /* "Results | Graph" */

enum { SC_LIST, SC_SETUP, SC_SUB, SC_OUT };
enum { ST_CALC, ST_GRAPH, ST_TEST, ST_INTERVAL };

/* the lists themselves are the shared variables (vars.h) */
static int list_colour[NLIST];          /* Tools > Color; 0 black */

static int screen;
static int lcol, lrow, ltop, lleft;     /* lrow: -1 the name, 0 SUB, 1.. data */
static int stype;                       /* ST_* */
static int row, rtop;                   /* selected line of the form */
static int gsel;                        /* which graph the sub-form shows */
bool stat_go_home;
#define go_home stat_go_home

/* Calculate Statistics */
enum { C_1VAR, C_2VAR, C_REG0, C_COUNT = C_REG0 + REG_COUNT };
static int ctype;
static int c1x = 0, c1f = -1, c2x = 0, c2y = 1, c2f = -1;   /* list, -1: frequency 1 */

/* Draw Statistic Graph */
enum { G_NONE, G_SCATTER, G_XYLINE, G_BOX, G_HIST, G_BROKEN, G_PIE, G_BAR, G_NPP,
       G_NORMAL, G_LINEAR, G_MEDMED, G_QUAD, G_CUBIC, G_QUART, G_LOG, G_EXPE,
       G_EXPAB, G_POWER, G_SIN, G_LOGISTIC, G_COUNT };
typedef struct { int type, x, y, f, mark, colour; } graph_t;
static graph_t graphs[3] = { { G_SCATTER, 0, 1, -1, 0, 1 }, { G_NONE, 0, 1, -1, 0, 2 },
                             { G_NONE, 0, 1, -1, 0, 4 } };
static int drawn = 0;                   /* the graph being shown */
static bool grid_off;                   /* the OS's grid goes after a histogram */
static double hist_start = 1, hist_width = 1;

/* Tests and intervals: stattests.c; here CG100+'s binomial test */
static double bin_x, bin_n = 10, bin_p = 0.5;
double tlevel = 0.05;                   /* CG100+: the conclusion's Level */
int tdata_tail;                         /* 0 not equal, 1 less, 2 greater */

static int out_kind;                    /* what SC_OUT shows */
enum { O_CALC, O_GRAPH, O_TEST, O_INTERVAL, O_GRESULT, O_TGRAPH,     /* TGRAPH: a test's graph */
       O_RGRAPH };      /* ST3: the Results' "Regression Graph" tab */
static int otop;

//--- Drawing helpers -----------------------------------------------------------

static void px(int x, int y, uint16_t c)
{
    if(x >= 0 && x < FR_W && y >= 0 && y < FR_H)
        gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

static void bar(int x0, int y0, int x1, int y1, uint16_t c)
{
    drect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1, c);
}

static int put_text(int x, int y, osfont_t f, uint16_t c, char const *s)
{
    return os_text(FR_X + x, FR_Y + y, f, c, s) - FR_X;
}

static void bits(int x, int y, uint32_t const *r, int h, int w, uint16_t c)
{
    for(int j = 0; j < h; j++)
        for(int i = 0; i < w; i++)
            if((r[j] >> (31 - i)) & 1) px(x + i, y + j, c);
}

/* The same on top of a popup: x, y in the popup's coordinates */
static void pop_px(int x, int y, uint16_t c) { px(at_mid_x(x), at_mid_y(y), c); }
static void pop_bar(int x0, int y0, int x1, int y1, uint16_t c)
{
    bar(at_mid_x(x0), at_mid_y(y0), at_mid_x(x1), at_mid_y(y1), c);
}
static void pop_text(int x, int y, osfont_t f, uint16_t c, char const *s)
{
    put_text(at_mid_x(x), at_mid_y(y), f, c, s);
}
static void pop_bits(int x, int y, uint32_t const *r, int h, int w, uint16_t c)
{
    bits(at_mid_x(x), at_mid_y(y), r, h, w, c);
}
static void pop_swatch(int x, int y, uint16_t fill, uint16_t edge)
{
    popup_swatch(at_mid_x(x), at_mid_y(y), fill, edge);
}

static uint32_t const chevron[10] = { 0xc0000000, 0xe0000000, 0x70000000, 0x38000000, 0x1c000000,
    0x1c000000, 0x38000000, 0x70000000, 0xe0000000, 0xc0000000 };
static uint32_t const pencil[15] = { 0x00180000, 0x003c0000, 0x001e0000, 0x00ce0000, 0x01e40000,
    0x03f00000, 0x07f00000, 0x0fe00000, 0x1fc00000, 0x3f800000, 0x7f000000, 0xfe000000,
    0xfc000000, 0xf8000000, 0xf0000000 };

static void blank(void)
{
    os_clear();
}

static void status_bar(void)
{
    os_status(&img_stat_status);
    if(ev_angle != ANGLE_RAD)
        dsubimage(FR_X + 77, FR_Y, ev_angle == ANGLE_DEG ? &img_calc_status_deg
                  : &img_calc_status_gra, 77, 0, 25, 23, DIMAGE_NONE);
}

static void tabs(int k)
{
    os_strip_rows(at_bottom(193), &img_stat_tabs, 23 * k, 23, OS_SPLIT);
}

/* A scroll bar over rows y0..191 (to the bottom): vis of n lines in view from
   line top */
static void scrollbar(int y0, int n, int vis, int top)
{
    if(n <= vis) return;
    int h = at_bottom(191) - y0, a = y0 + h * top / n, b = y0 + h * (top + vis) / n - 1;
    int x = at_right(381);
    for(int y = a; y <= b; y++) px(x, y, OS_BLACK);
    for(int y = a + 1; y < b; y++) { px(x - 1, y, OS_BLACK); px(x + 1, y, OS_BLACK); }
}

//--- Numbers as text -------------------------------------------------------------

/* v with 10 significant digits, then cut to fit n characters; below 0.01 in
   Norm 1's exponent form */
static void fit_text(double v, int n, char *out, int size)
{
    char t[48];
    double a = fabs(v);
    if(!(a < 1e300)) { snprintf(out, size, "Error"); return; }
    if(a < 1e-13) v = a = 0;
    if(a > 0 && a < 0.01) {
        int e = (int)floor(log10(a));
        double m = v / pow(10, e);
        if(fabs(m) >= 9.9999999995) { e++; m /= 10; }
        ev_num_text(m, 10, NEG, t, sizeof t);
        char ex[12];
        snprintf(ex, sizeof ex, "\x0f%s%02d", e < 0 ? "\x87" : "", e < 0 ? -e : e);
        int room = n - (int)strlen(ex);
        if(room < 1) room = 1;
        if((int)strlen(t) > room) t[room] = 0;
        int k = (int)strlen(t);
        if(k && t[k - 1] == '.') t[k - 1] = 0;
        snprintf(out, size, "%s%s", t, ex);
        return;
    }
    ev_num_text(v, 10, NEG, t, sizeof t);
    if((int)strlen(t) > n) {
        char *dot = strchr(t, '.');
        if(dot && !strchr(t, '\x0f') && !strchr(t, 'E') && dot - t <= n) {
            t[n] = 0;
            if(t[n - 1] == '.') t[n - 1] = 0;
            if(strchr(t, '.')) {        /* no zeros left at the end */
                int k = (int)strlen(t);
                while(k && t[k - 1] == '0') t[--k] = 0;
                if(k && t[k - 1] == '.') t[--k] = 0;
            }
        }
        else
            for(int sig = 9; sig >= 1 && (int)strlen(t) > n; sig--)
                ev_num_text(v, sig, NEG, t, sizeof t);
    }
    snprintf(out, size, "%s", t);
}

static void list_name(int l, char *out, int size)
{
    if(l < 0) snprintf(out, size, "1");
    else snprintf(out, size, "List%d", l + 1);
}

/* Badges F-K (the Graph list's items 16-21), cut from the OS */
static uint32_t const badge_fk[6][22] = {
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x0700e0, 0x0700e0, 0x0f3ff0, 0x0f3ff0, 0x1f3ff8, 0x1f01f8, 0x1f01f8, 0x1f3ff8, 0x0f3ff0, 0x0f3ff0, 0x073fe0, 0x073fe0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x07c1e0, 0x0780e0, 0x0f1cf0, 0x0f3ff0, 0x1f3ff8, 0x1f30f8, 0x1f30f8, 0x1f3cf8, 0x0f3cf0, 0x0f1cf0, 0x0780e0, 0x07c1e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x073ce0, 0x073ce0, 0x0f3cf0, 0x0f3cf0, 0x1f3cf8, 0x1f00f8, 0x1f00f8, 0x1f3cf8, 0x0f3cf0, 0x0f3cf0, 0x073ce0, 0x073ce0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x0781e0, 0x0781e0, 0x0fe7f0, 0x0fe7f0, 0x1fe7f8, 0x1fe7f8, 0x1fe7f8, 0x1fe7f8, 0x0fe7f0, 0x0fe7f0, 0x0781e0, 0x0781e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x07f9e0, 0x07f9e0, 0x0ff9f0, 0x0ff9f0, 0x1ff9f8, 0x1ff9f8, 0x1ff9f8, 0x1ff9f8, 0x0ff9f0, 0x0f31f0, 0x0703e0, 0x0787e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x073ce0, 0x0738e0, 0x0f39f0, 0x0f31f0, 0x1f23f8, 0x1f07f8, 0x1f03f8, 0x1f11f8, 0x0f39f0, 0x0f38f0, 0x073ce0, 0x073ce0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 } };

/* Pie Area's "Auto" swatch */
static uint32_t const auto_art[17] = { 0x7fffffe0, 0xeaaaaab0, 0xc0555550, 0xaeaa0ab0, 0xce556550, 0x8e006030, 0xdb36f390, 0x9b36f7d0, 0xdb3666d0, 0x9b3666d0, 0xbfb666d0, 0xbfb666d0, 0xb1be77d0, 0xb19e3390, 0x84000010, 0xeaaaaab0, 0x7fffffe0 };

/* x, y: popup coordinates */
static void badge_at(int x, int y, int k, bool sel)
{
    if(k < 15) { popup_badge(x, y, k, sel); return; }
    if(k >= 15 + 6) return;             /* no badge past the art cut (A to K) */
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool on = (badge_fk[k - 15][r] >> (23 - i)) & 1;
            if(sel) on = !on;
            if(on) pop_px(x + i, y + r, OS_BLACK);
            else if(sel) pop_px(x + i, y + r, OS_WHITE);
        }
}

//--- Left-titled lists -------------------------------------------------------

static int pick_style;     /* the next pick: 0 as n asks, 1 full height, 2 short */

/* "Select Type:" and its kind: the list popup's frame with the title at the
   top left over a dotted rule (measured: the Tail list of Distribution has the
   same geometry). cur: the checked item or -1; sub: bit i set for a chevron. */
static int pick(char const *title, char const *const *items, int n, int cur,
                unsigned sub, int sel, void (*behind)(void))
{
    int top = 0, vis = n < 5 ? n : 5, ph = n == 4 ? 143 : 168;
    /* the tests' menus keep one height; a form field's few choices sit in a
       short panel from row 61 (dy: how far its rows are moved down) */
    int style = pick_style, dy = 0;
    pick_style = 0;
    if(style == 1) ph = 168;
    if(style == 2) { ph = 43 + 25 * n; dy = 26; }
    if(sel < 0 || sel >= n) sel = 0;
    bool under1 = true;
    key_wait_release();
    while(1) {
        if(sel < top) top = sel;
        if(sel >= top + vis) top = sel - vis + 1;
        popup_under(behind, &under1);
        popup_frame(35 + dy, ph);
        pop_text(43, 45 + dy, OSF_MENU, OS_BLACK, title);
        if(sel != top) popup_row(47 + dy, false, true, false);
        int dx = cur >= 0 || cur == -2 ? 18 : 0;
        for(int k = 0; k < vis; k++) {
            int i = top + k, y = 72 + dy + 25 * k;
            bool s = (i == sel);
            popup_row(y, s, i + 1 != sel && k < (style == 2 ? n - 1 : ph == 143 ? 3 : 4), false);
            if(i == cur) popup_row(y, false, false, true);
            if(i == cur && s) popup_row(y, true, false, true);
            badge_at(40 + dx, y - 2, i, s);
            pop_text(67 + dx, y, OSF_MENU, s ? OS_WHITE : OS_BLACK, items[i]);
            if(sub & (1u << i))
                pop_bits(333, y + 4, chevron, 10, 6, s ? OS_WHITE : OS_BLACK);
        }
        if(n > 5) {
            int track = 127, l = track * 5 / n, a = 68 + (track - 1) * top / n;
            for(int y = a; y < a + l; y++) pop_px(350, y, OS_BLACK);
            for(int y = a + 1; y < a + l - 1; y++) { pop_px(349, y, OS_BLACK); pop_px(351, y, OS_BLACK); }
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) break;
        static int const direct[15] = { K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0,
            K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE };
        bool hit = false;
        for(int i = 0; i < n && i < 15; i++) if(k == direct[i]) { sel = i; hit = true; }
        if(hit) break;
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_LEFT || k == K_AC || k == K_TOOLS || k == K_HOME) { sel = -1; break; }
    }
    key_wait_release();
    return sel;
}

static int menu(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void))
{
    popup_whole_frame = true;
    int r = popup_list(title, items, n, sel, behind);
    popup_whole_frame = false;
    return r;
}

static int menu_at;     /* the row a Tools menu opens on */

/* The VARIABLE key: the shared menu, with this app's way of dimming */
static void variables(cursor_t *c, void (*behind)(void))
{
    varmenu_whole_frame = true;
    varmenu_run(c, behind);
    varmenu_whole_frame = false;
}

static int labels_menu(char const *title, char const *const *l, int n, unsigned sub,
                       void (*behind)(void))
{
    popitem_t it[16];
    for(int i = 0; i < n && i < 16; i++) {
        it[i].label = l[i];
        it[i].value = NULL;
        it[i].flags = (sub & (1u << i)) ? POP_CHEVRON : 0;
    }
    int at = menu_at;
    menu_at = 0;
    return menu(title, it, n, at, behind);
}

//--- List Editor ---------------------------------------------------------------

static void cell_text(double v, char *out, int size) { fit_text(v, 8, out, size); }

static void draw_list_at(expr_t const *e, cursor_t const *c)
{
    if(lcol < lleft) lleft = lcol;
    if(lcol > lleft + 3) lleft = lcol - 3;
    if(lrow >= 1) {
        if(lrow < ltop) ltop = lrow;
        if(lrow > ltop + 3) ltop = lrow - 3;
    }
    else ltop = 1;
    if(ltop < 1) ltop = 1;
    blank();
    status_bar();
    /* Full Screen: the four columns and the four rows each take their share of
       the extra room; the entry line stays over the tab bar */
    int cw = 84 + FR_DR / 4, rh = 24 + FR_DB / 4, down = FR_DB / 8;
    for(int k = 0; k <= 4; k++) bar(37 + cw * k, 24, 37 + cw * k, at_bottom(167), OS_BLACK);
    bar(37, 46, at_right(373), 46, OS_BLACK);
    bar(37, 70, at_right(373), 70, OS_BLACK);
    put_text(0, 51, OSF_MENU, OS_BLACK, "SUB");
    for(int k = 0; k < 4; k++) {
        int l = lleft + k, x = 38 + cw * k;
        char t[24];
        bool on = (l == lcol);
        if(on && lrow == -1) bar(x, 24, x + cw - 2, 45, OS_BLACK);
        snprintf(t, sizeof t, "List %d", l + 1);
        put_text(x + (cw - 2) / 2 - os_text_width(OSF_MENU, t) / 2, 28, OSF_MENU,
                 on && lrow == -1 ? OS_WHITE : OS_BLACK, t);
        if(on && lrow == 0) bar(x, 47, x + cw - 2, 69, OS_BLACK);
        put_text(x + 6, 51, OSF_MENU, on && lrow == 0 ? OS_WHITE : OS_BLACK, vars_list_sub(l));
        for(int r = 0; r < 4; r++) {
            int i = ltop + r, y = 71 + rh * r;
            bool s = on && lrow == i;
            if(s) bar(x, y, x + cw - 2, y + rh, OS_BLACK);
            if(i <= vars_list_len(l)) {
                cell_text(vars_list_get(l, i - 1), t, sizeof t);
                put_text(x + cw - 4 - os_text_width(OSF_MENU, t), y + 4 + down, OSF_MENU,
                         s ? OS_WHITE : popup_colours[list_colour[l]], t);
            }
        }
    }
    for(int r = 0; r < 4; r++) {
        char t[12];
        snprintf(t, sizeof t, "%d", ltop + r);
        put_text(38 - os_text_width(OSF_MENU, t), 75 + down + rh * r, OSF_MENU, OS_BLACK, t);
    }
    if(e && c) field_line(e, c, 0, at_right(377), at_bottom(168), -1000, 1000);     /* PERF2: scrolls sideways */
    else if(e) m2_draw(e, 0, at_bottom(168), c);
    else if(lrow >= 1 && lrow <= vars_list_len(lcol)) {
        char t[32];
        fit_text(vars_list_get(lcol, lrow - 1), 20, t, sizeof t);
        put_text(at_right(OS_W - 6) - os_text_width(OSF_MATH, t), at_bottom(168), OSF_MATH, OS_BLACK,
                 t);
    }
    else if(lrow == 0) {
        char const *t = vars_list_sub(lcol);
        put_text(at_right(OS_W - 6) - os_text_width(OSF_MATH, t), at_bottom(168), OSF_MATH, OS_BLACK,
                 t);
    }
    tabs(TB_LIST);
}

static void draw_list(void) { draw_list_at(NULL, NULL); }

/* The List Editor behind a popup while a cell is being typed */
static expr_t const *edit_e;
static cursor_t const *edit_c;
static void draw_list_edit(void) { draw_list_at(edit_e, edit_c); }

static void error_box(char const *title, void (*behind)(void))
{
    static char const *const ok[1] = { "OK" };
    popup_ask(title, ok, 1, behind);
}

static bool types_something(int k)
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

#define FIRST_VARIABLE (-3)     /* enter_cell: the VARIABLE key on a cell */

/* Types into the cell under the cursor. first: a key, -1 the cell's value,
   -2 nothing, FIRST_VARIABLE the Variable menu's pick (measured: the popup is
   over the list, and picking starts the entry with the name) */
static void enter_cell(int first)
{
    if(lrow < 1) return;
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    if(first >= 0) keypad_type(&c, first);
    else if(first == FIRST_VARIABLE) {
        variables(&c, draw_list);
        if(m2_empty(e)) { m2_free(e); return; }
    }
    else if(first == -1) {
        char t[32];
        fit_text(vars_list_get(lcol, lrow - 1), 20, t, sizeof t);
        m2_insert_string(&c, t);
    }
    while(1) {
        draw_list_at(e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e)) break;
            char ascii[160];
            double v;
            m2_to_ascii(e, ascii, sizeof ascii);
            if(!ev_value(ascii, &v)) { error_box("Syntax ERROR", draw_list); continue; }
            if(!vars_list_set(lcol, lrow - 1, v)) { error_box("Memory ERROR", draw_list); continue; }
            if(lrow < LROWS) lrow++;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        if(k == K_VARIABLE) {
            edit_e = e;
            edit_c = &c;
            variables(&c, draw_list_edit);
            continue;
        }
        keypad_type(&c, k);
    }
    m2_free(e);
}

/* The SUB name: plain text, 8 characters at most (measured). EXE stores it and
   goes to row 1; a list with no elements gets one, 0 (measured). */
static void enter_sub(int first)
{
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    int k = first;
    while(1) {
        if(k >= 0) {
            char before[2 * VARS_SUB_MAX + 2], after[96];
            m2_to_linear(e, before, sizeof before);
            if(k == K_VARIABLE) {
                edit_e = e;
                edit_c = &c;
                variables(&c, draw_list_edit);
            }
            else keypad_type(&c, k);
            /* characters only, and no more than fit: else as it was */
            bool ok = c.e == e && e->n <= VARS_SUB_MAX;
            for(int i = 0; ok && i < e->n; i++) ok = e->it[i].kind == IT_CHAR;
            m2_to_linear(e, after, sizeof after);
            if(!ok || strlen(after) > 2 * VARS_SUB_MAX) {
                m2_clear(e);
                c.e = e;
                c.pos = 0;
                m2_insert_string(&c, before);
            }
        }
        draw_list_at(e, &c);
        dupdate();
        k = key_wait();
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e) && !vars_list_sub(lcol)[0]) break;
            char t[2 * VARS_SUB_MAX + 2];
            m2_to_linear(e, t, sizeof t);
            if(t[0] && !vars_list_len(lcol)) vars_list_resize(lcol, 1);
            vars_set_list_sub(lcol, t);
            lrow = 1;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; k = -1; }
    }
    m2_free(e);
}

static void list_delete_value(void)
{
    int n = vars_list_len(lcol);
    if(lrow < 1 || lrow > n) return;
    double *v = vars_list_data(lcol);
    memmove(v + lrow - 1, v + lrow, (n - lrow) * sizeof *v);
    vars_list_resize(lcol, n - 1);
    if(lrow == n && lrow > 1) lrow--;       /* INP2 (measured): the last value gone, the new last one is lit */
}

static void sort_list(bool down)
{
    int n = vars_list_len(lcol);
    double *v = vars_list_data(lcol);
    for(int i = 1; i < n; i++) {
        double t = v[i];
        int j = i;
        while(j > 0 && (down ? v[j - 1] < t : v[j - 1] > t)) {
            v[j] = v[j - 1];
            j--;
        }
        v[j] = t;
    }
    vars_touch();
}

/* A list goes with its SUB name (measured) */
static void delete_list(int l)
{
    vars_set_list_sub(l, "");
    vars_list_resize(l, 0);
}


static void colour_value(int i, int y, bool sel)
{
    if(i == 5) pop_swatch(296, y, popup_colours[list_colour[lcol]], sel ? OS_WHITE : OS_BLACK);
}

/* "Delete All Lists?": popup_ask's dialog with the whole frame, and the
   title 4 rows lower (measured) */
static int ask(char const *title, char const *const *items, int n, void (*behind)(void))
{
    int sel = 0;
    bool under1 = true;
    key_wait_release();
    while(1) {
        popup_under(behind, &under1);
        popup_frame(35, 132);
        pop_text(43, 49, OSF_MENU, OS_BLACK, title);
        for(int k = 0; k < n; k++) {
            int y = 111 + 25 * k;
            popup_row(y, k == sel, false, false);
            popup_badge(40, y - 2, k, k == sel);
            pop_text(67, y, OSF_MENU, k == sel ? OS_WHITE : OS_BLACK, items[k]);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        if(k == K_OK || k == K_EXE) break;
        if(k == K_1) { sel = 0; break; }
        if(k == K_2 && n >= 2) { sel = 1; break; }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_AC || k == K_HOME) { sel = -1; break; }
    }
    key_wait_release();
    return sel;
}

static bool ask_delete(char const *title)
{
    static char const *const yn[2] = { "OK", "Cancel" };
    return ask(title, yn, 2, draw_list) == 0;
}

/* Tools > Delete > All Lists, and the AC key on the List Editor (measured) */
static void delete_all_lists(void)
{
    if(!ask_delete("Delete All Lists?")) return;
    for(int l = 0; l < NLIST; l++) delete_list(l);
    lrow = 1;
    ltop = 1;
}

/* One run of the List Editor's Tools: the row picked, or -1; *again when its
   sub-list was left with BACK (the OS then shows Tools once more) */
static int list_tools_once(int at, bool *again)
{
    static char const *const top[8] = { "Sort/Jump", "Edit", "Delete", "Insert", "View Window",
        "Color", "CSV", "Sampling" };      /* CG100+ (STW1): Sampling, extras only */
    *again = false;
    popup_art = colour_value;
    int r;
    menu_at = at;
    if(lrow >= 1)
        r = labels_menu("Tools", top, 7 + os_extras, 1u | (1u << 2) | (1u << 5) | (1u << 6), draw_list);
    else {      /* measured: one row fewer with the cursor off the data */
        static char const *const t6[7] = { "Sort/Jump", "Edit", "Delete", "Insert",
            "View Window", "CSV", "Sampling" };
        popup_art = NULL;
        menu_at = at == 6 ? 5 : at;
        r = labels_menu("Tools", t6, 6 + os_extras, 1u | (1u << 2) | (1u << 5), draw_list);
        if(r == 5) r = 6;
        else if(r == 6) r = 7;
    }
    popup_art = NULL;
    if(r == 0) {
        static char const *const s[4] = { "Sort Ascending", "Sort Descending", "Jump to Top",
            "Jump to Bottom" };
        int q = labels_menu("Tools > Sort/Jump", s, 4, 0, draw_list);
        if(q < 0) *again = true;
        if(q == 0) sort_list(false);
        if(q == 1) sort_list(true);
        if(q == 2) lrow = 1;
        if(q == 3) lrow = vars_list_len(lcol) ? vars_list_len(lcol) : 1;
    }
    if(r == 1) enter_cell(-1);
    if(r == 2) {
        static char const *const d[3] = { "One Value", "One List", "All Lists" };
        int q = labels_menu("Tools > Delete", d, 3, 0, draw_list);
        if(q < 0) *again = true;
        if(q == 0) list_delete_value();
        if(q == 1 && ask_delete("Delete One List?")) {
            delete_list(lcol);
            if(lrow > 1) lrow = ltop = 1;
        }
        if(q == 2) delete_all_lists();
    }
    int n = vars_list_len(lcol);
    if(r == 3 && lrow >= 1 && lrow <= n && vars_list_resize(lcol, n + 1)) {
        double *v = vars_list_data(lcol);
        memmove(v + lrow, v + lrow - 1, (n + 1 - lrow) * sizeof *v);
        v[lrow - 1] = 0;
        vars_touch();
    }
    if(r == 5) {
        popitem_t o[7];
        for(int i = 0; i < 7; i++) {
            static char const *const labels[7] = { "\x03" "0Black", "\x03" "1Blue",
                "\x03" "2Red", "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan",
                "\x03" "6Yellow" };
            o[i].label = labels[i];
            o[i].value = NULL;
            o[i].flags = POP_CHECK_ANY | (i == list_colour[lcol] ? POP_CHECK : 0);
        }
        int q = menu("Tools > Color", o, 7, 0, draw_list);
        if(q < 0) *again = true;
        else list_colour[lcol] = q;
    }
    if(r == 6) {
        /* the lists are not written to or read from CSV files here */
        popitem_t const o[2] = { { "Load", NULL, POP_CHEVRON }, { "Save As", NULL, 0 } };
        if(menu("Tools > CSV", o, 2, 0, draw_list) < 0) *again = true;
    }
    if(r == 7) sn_sampling(lcol, draw_list);       /* CG100+ (STW1) */
    return r;
}

static void list_tools(void)
{
    int at = 0;
    bool again;
    do {
        int r = list_tools_once(at, &again);
        if(r >= 0) at = r;
    } while(again && !go_home);
}

//--- Setup -----------------------------------------------------------------------------

static char const *const type_names[4] = { "Calculate Statistics", "Draw Statistic Graph",
    "Hypothesis Test", "Confidence Interval" };

#define XB "\xc2"
#define MID "\xe6\xaa"
static char const *const calc_names[C_COUNT] = { "1-Variable", "2-Variable",
    "LinearReg(a\x90+b)", "LinearReg(a+b\x90)", "Med-Med", "QuadReg", "CubicReg", "QuartReg",
    "LogReg", "ExpReg(a" MID "e^b\x90)", "ExpReg(a" MID "b^\x90)", "PowerReg", "SinReg",
    "LogisticReg" };
static char const *const calc_list[C_COUNT] = { "1-Variable", "2-Variable",
    "Linear Regression(a\x90+b)", "Linear Regression(a+b\x90)", "Med-Med Regression",
    "Quadratic Regression", "Cubic Regression", "Quartic Regression", "Logarithm Regression",
    "Exp Regression(a" MID "e^b\x90)", "Exp Regression(a" MID "b^\x90)", "Power Regression",
    "Sinusoidal Regression", "Logistic Regression" };
static char const *const graph_short[G_COUNT] = { "None", "Scatter", "xyLine", "Box Plot",
    "Hist", "Broken", "Pie", "Bar", "NPPlot", "NormalDC", "Linear", "Med-Med", "Quad",
    "Cubic", "Quart", "Log", "a" MID "e^bx", "a" MID "b^x", "Power", "Sin", "Logistic" };
static char const *const graph_long[G_COUNT] = { "None", "Scatter Plot", "xy Line Graph",
    "Box Plot", "Histogram", "Broken Line Graph", "Pie Chart", "Bar Graph",
    "Normal Probability Plot", "Normal Density Curve", "Linear Regression Graph",
    "Med-Med Regression Graph", "Quadratic Regression Graph", "Cubic Regression Graph",
    "Quartic Regression Graph", "Logarithm Regression Graph",
    "Exp Regression Graph(a" MID "e^b\x90)", "Exp Regression Graph(a" MID "b^\x90)",
    "Power Regression Graph", "Sinusoidal Regression Graph", "Logistic Regression Graph" };

/* The lines of a form under its title */
enum { F_CTYPE, F_XL1, F_FR1, F_XL2, F_YL2, F_FR2, F_G1, F_G2, F_G3, F_GX, F_GY, F_GF,
       F_MARK, F_GCOL, F_TTYPE, F_MU, F_BX, F_BN, F_BP, F_LEVEL,
       F_OUTLIERS, F_BOXC, F_WHISK, F_OUTC, F_MEDC, F_PDATA, F_PDISP, F_PAREA, F_PBORDER,
       F_D1, F_D2, F_D3, F_STICK, F_A1, F_B1, F_A2, F_B2, F_A3, F_B3, F_AREA, F_BORDER, F_EXEC };

static bool graph_two(int t) { return t == G_SCATTER || t == G_XYLINE || t >= G_LINEAR; }

static int form_lines(int *k)
{
    int n = 0;
    if(screen == SC_SUB) {
        int t = graphs[gsel].type;
        if(t == G_BOX) {
            static int const l[7] = { F_GX, F_GF, F_OUTLIERS, F_BOXC, F_WHISK, F_OUTC, F_MEDC };
            for(int i = 0; i < 7; i++) k[n++] = l[i];
        }
        else if(t == G_PIE) {
            static int const l[4] = { F_PDATA, F_PDISP, F_PAREA, F_PBORDER };
            for(int i = 0; i < 4; i++) k[n++] = l[i];
        }
        else if(t == G_BAR) {
            static int const l[10] = { F_D1, F_D2, F_D3, F_STICK, F_A1, F_B1, F_A2, F_B2,
                F_A3, F_B3 };
            for(int i = 0; i < 10; i++) k[n++] = l[i];
        }
        else if(t != G_NONE) {
            k[n++] = F_GX;
            if(graph_two(t)) k[n++] = F_GY;
            if(t != G_NPP && t != G_SIN && t != G_LOGISTIC) k[n++] = F_GF;
            if(t == G_SCATTER || t == G_XYLINE || t == G_NPP) k[n++] = F_MARK;
            if(t == G_HIST) { k[n++] = F_AREA; k[n++] = F_BORDER; }
            else k[n++] = F_GCOL;
        }
    }
    else if(stype == ST_CALC) {
        k[n++] = F_CTYPE;
        if(ctype == C_1VAR) { k[n++] = F_XL1; k[n++] = F_FR1; }
        else {
            k[n++] = F_XL2; k[n++] = F_YL2;
            if(ctype != C_REG0 + REG_SIN && ctype != C_REG0 + REG_LOGISTIC) k[n++] = F_FR2;
        }
    }
    else if(stype == ST_GRAPH) { k[n++] = F_G1; k[n++] = F_G2; k[n++] = F_G3; }
    else if(stype == ST_TEST && st_test == SK_BINOM) {
        k[n++] = F_TTYPE; k[n++] = F_MU; k[n++] = F_BP; k[n++] = F_BX; k[n++] = F_BN; k[n++] = F_LEVEL;
    }
    else {
        n = st_lines(stype == ST_INTERVAL, k);
        if(os_extras && stype == ST_TEST) {     /* CG100+: for the conclusion line (UX6: on every test) */
            /* issue 3: above Casio's Color, so the cursor lands on it after the last number;
               under Color it was off screen and the last test's Level went unseen */
            if(k[n - 1] == ST_FIELD + 'C') { k[n] = k[n - 1]; k[n - 1] = F_LEVEL; n++; }
            else k[n++] = F_LEVEL;
        }
    }
    if(!(screen == SC_SUB && graphs[gsel].type == G_NONE)) k[n++] = F_EXEC;
    return n;
}

static double *form_value(int f)
{
    if(f >= ST_FIELD) return st_value(f);
    return f == F_BX ? &bin_x : f == F_BN ? &bin_n : f == F_BP ? &bin_p : f == F_LEVEL ? &tlevel : NULL;
}

static void mark_art(int x, int y, int mark, uint16_t c)
{
    if(mark == 0)
        for(int i = 0; i < 15; i++)
            for(int j = 0; j < 15; j++) {
                if(i < 2 || i > 12 || j < 2 || j > 12) px(x - 1 + i, y - 2 + j, c);
            }
    else if(mark == 1)
        for(int i = 0; i < 12; i++) {
            px(x + i, y + i, c); px(x + i + 1, y + i, c);
            px(x + 11 - i, y + i, c); px(x + 12 - i, y + i, c);
        }
    else
        for(int i = 0; i < 12; i++) { px(x + 5, y + i, c); px(x + 6, y + i, c);
                                      px(x + i, y + 5, c); px(x + i, y + 6, c); }
}

/* One line: the label, ':' and what follows it */
static void form_line(int f, int y, bool sel, cursor_t const *edit, expr_t const *e)
{
    uint16_t fg = sel && !edit ? OS_WHITE : OS_BLACK;
    int lx = 18, cx = 162;
    char const *label = "";
    char val[48] = "";
    int sw = -1;                /* a swatch: a colour, 10 + colour half-tone, 100 Auto */
    bool pen = form_value(f) != NULL, chev = !pen;
    if(sel && !edit) bar(0, y, at_right(377), y + 23, OS_BLACK);
    graph_t const *g = &graphs[gsel];
    switch(f) {
    case F_CTYPE: put_text(0, y, OSF_MATH, fg, calc_names[ctype]); break;
    case F_TTYPE: put_text(0, y, OSF_MATH, fg, "Binomial Test"); break;
    case F_BX: label = "x"; fit_text(bin_x, 10, val, sizeof val); break;
    case F_BN: label = "n"; fit_text(bin_n, 10, val, sizeof val); break;
    case F_BP: label = "p"; fit_text(bin_p, 10, val, sizeof val); break;     /* UX6: p, not p0 (H0's p) */
    case F_LEVEL: label = "Level"; fit_text(tlevel, 10, val, sizeof val); break;
    case F_XL1: label = "1Var XList"; cx = 216; list_name(c1x, val, sizeof val); break;
    case F_FR1: label = "1Var Freq"; cx = 216; list_name(c1f, val, sizeof val); break;
    case F_XL2: label = "2Var XList"; cx = 216; list_name(c2x, val, sizeof val); break;
    case F_YL2: label = "2Var YList"; cx = 216; list_name(c2y, val, sizeof val); break;
    case F_FR2: label = "2Var Freq"; cx = 216; list_name(c2f, val, sizeof val); break;
    case F_G1: case F_G2: case F_G3:
        lx = 0; cx = 198;
        label = f == F_G1 ? "Graph1" : f == F_G2 ? "Graph2" : "Graph3";
        snprintf(val, sizeof val, "%s", graph_short[graphs[f - F_G1].type]);
        break;
    case F_GX: lx = 0; cx = 216; label = "XList"; list_name(g->x, val, sizeof val); break;
    case F_GY: lx = 0; cx = 216; label = "YList"; list_name(g->y, val, sizeof val); break;
    case F_GF: lx = 0; cx = 216; label = "Frequency"; list_name(g->f, val, sizeof val); break;
    case F_MARK: lx = 0; cx = 216; label = "Mark Type"; break;
    case F_GCOL: lx = 0; cx = 216; label = "Color"; break;
    case F_MU: {                /* the binomial test's tail; UX6: "H1  :p>0.7", the p put in */
        char pv[24];
        fit_text(bin_p, 10, pv, sizeof pv);
        label = "H1";
        snprintf(val, sizeof val, "p%s%s", tdata_tail == 0 ? "\x11" : tdata_tail == 1 ? "<" : ">", pv);
        break;
    }
    case F_OUTLIERS: lx = 0; cx = 216; label = "Outliers"; snprintf(val, sizeof val, "Off"); break;
    case F_BOXC: lx = 0; cx = 216; label = "Box"; sw = 0; break;
    case F_WHISK: lx = 0; cx = 216; label = "Whisker"; sw = 0; break;
    case F_OUTC: lx = 0; cx = 216; label = "OutlierColor"; sw = 2; break;
    case F_MEDC: lx = 0; cx = 216; label = "MedianColor"; sw = 0; break;
    case F_PDATA: lx = 0; cx = 216; label = "Data"; list_name(g->x, val, sizeof val); break;
    case F_PDISP: lx = 0; cx = 216; label = "Display"; snprintf(val, sizeof val, "%%"); break;
    case F_PAREA: lx = 0; cx = 216; label = "Pie Area"; sw = 100; break;
    case F_PBORDER: lx = 0; cx = 216; label = "Pie Border"; sw = 0; break;
    case F_D1: lx = 0; cx = 216; label = "Data1"; list_name(g->x, val, sizeof val); break;
    case F_D2: lx = 0; cx = 216; label = "Data2"; snprintf(val, sizeof val, "None"); break;
    case F_D3: lx = 0; cx = 216; label = "Data3"; snprintf(val, sizeof val, "None"); break;
    case F_STICK: lx = 0; cx = 216; label = "Stick Style"; snprintf(val, sizeof val, "Length"); break;
    case F_A1: lx = 0; cx = 216; label = "D1 Area"; sw = 10 + g->colour; break;
    case F_B1: lx = 0; cx = 216; label = "D1 Border"; sw = 0; break;
    case F_A2: lx = 0; cx = 216; label = "D2 Area"; sw = 12; break;
    case F_B2: lx = 0; cx = 216; label = "D2 Border"; sw = 0; break;
    case F_A3: lx = 0; cx = 216; label = "D3 Area"; sw = 14; break;
    case F_B3: lx = 0; cx = 216; label = "D3 Border"; sw = 0; break;
    case F_AREA: lx = 0; cx = 216; label = "Area"; sw = 10 + g->colour; break;
    case F_BORDER: lx = 0; cx = 216; label = "Border"; sw = 0; break;
    }
    if(f == ST_FIELD + '=') put_text(0, y, OSF_MATH, fg, st_name(stype == ST_INTERVAL));
    else if(f >= ST_FIELD) st_field(f, stype == ST_INTERVAL, &label, val, sizeof val, &sw);
    if(*label) {
        put_text(lx, y, OSF_MATH, fg, label);
        put_text(cx, y, OSF_MATH, fg, ":");
        if(f == F_MARK) mark_art(cx + 21, y + 5, g->mark, fg);
        else if(sw == 100) bits(cx + 18, y + 3, auto_art, 17, 32, fg);
        else if(sw >= 10) {         /* a half-tone area */
            popup_swatch(cx + 18, y + 3, OS_WHITE, fg);
            for(int r = 1; r < 16; r++)
                for(int i = 1; i < 27; i++) {
                    bool corner = (r == 1 || r == 15) && (i == 1 || i == 26);
                    if(!corner && !((cx + 18 + i + y + 3 + r) & 1))
                        px(cx + 18 + i, y + 3 + r, popup_colours[sw - 10]);
                }
        }
        else if(sw >= 0) popup_swatch(cx + 18, y + 3, popup_colours[sw], fg);
        else if(f == F_GCOL)
            popup_swatch(cx + 18, y + 3, popup_colours[g->colour], fg);
        else if(edit && sel) {
            m2_clip_x(cx + 18, at_right(377));
            m2_draw(e, cx + 18, y, edit);
            m2_clip_x(-1000, 1000);         /* off again */
        }
        else put_text(cx + 18, y, OSF_MATH, fg, val);
    }
    if(sel && !edit) {
        if(pen) bits(at_right(362), y + 4, pencil, 15, 15, OS_WHITE);
        else if(chev) bits(at_right(366), y + 7, chevron, 10, 6, OS_WHITE);
    }
    else if(f == F_G1 || f == F_G2 || f == F_G3)
        bits(at_right(366), y + 7, chevron, 10, 6, OS_BLACK);
}

static void draw_form_at(cursor_t const *edit, expr_t const *e)
{
    int k[20], n = form_lines(k);
    if(row > n) row = n;
    blank();
    status_bar();
    /* the title is line 0 */
    bool tsel = (row == 0);
    if(tsel) bar(0, 24, at_right(377), 47, BLUE);
    uint16_t tc = tsel ? OS_WHITE : BLUE;
    if(screen == SC_SUB) {
        char t[16];
        snprintf(t, sizeof t, "Graph%d", gsel + 1);
        put_text(0, 24, OSF_MATH, tc, t);
        put_text(198, 24, OSF_MATH, tc, ":");
        put_text(216, 24, OSF_MATH, tc, graph_short[graphs[gsel].type]);
    }
    else put_text(0, 24, OSF_MATH, tc, type_names[stype]);
    bits(at_right(366), 31, chevron, 10, 6, tc);
    /* The tests keep their name line and scroll the five under it; the other
       forms scroll everything under the title */
    bool fixed = screen != SC_SUB && (stype == ST_TEST || stype == ST_INTERVAL);
    int first = fixed ? 1 : 0, vis = fixed ? 5 : 6, y0 = fixed ? 72 : 48;
    int sel = row - 1 - first;
    if(row == 0) rtop = 0;
    else if(sel >= 0) {
        if(sel < rtop) rtop = sel;
        if(sel >= rtop + vis) rtop = sel - vis + 1;
    }
    else rtop = 0;
    if(fixed) form_line(k[0], 48, row == 1, edit, e);
    for(int s = 0; s < vis && first + rtop + s < n; s++) {
        int i = first + rtop + s, y = y0 + 24 * s;
        if(k[i] == F_EXEC)
            dsubimage(FR_X + at_right(288), FR_Y + y, &img_dist_execute, 0, row == i + 1 ? 24 : 0, 92, 24,
                      DIMAGE_NONE);
        else form_line(k[i], y, row == i + 1, edit, e);
    }
    scrollbar(y0, n - first, vis, rtop);
    tabs(screen == SC_SUB || stype == ST_GRAPH ? TB_GRAPH_SETUP
         : stype == ST_TEST && st_form_graphs() ? TB_TEST_SETUP : TB_CALC_SETUP);
}

static void draw_form(void) { draw_form_at(NULL, NULL); }
void stat_draw_form(void) { draw_form(); }      /* UX6: behind stattests.c's matrix editor */

/* (the OS ignores VARIABLE on the setup forms and Select List No.: checked on
   the emulator) */
/* UX8: CG100+'s Binomial Test (Distribution > Binomial > TOOLS > Hypothesis Test too) types
   with the one field editor (catalog.h); Casio's own tests stay as the OS */
static bool cg_form(void) { return stype == ST_TEST && st_test == SK_BINOM; }
static expr_t *typing_e;
static cursor_t *typing_c;
static void draw_typing(void) { draw_form_at(typing_c, typing_e); }
static int edit_value(int f, int first)
{
    double *v = form_value(f);
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    typing_e = e;
    typing_c = &c;
    if(cg_form() && field_popup_key(first)) {
        field_type(&c, first, draw_typing);
        if(m2_empty(e)) { m2_free(e); return 0; }
    }
    else if(first >= 0) keypad_type(&c, first);
    else {
        char t[32];
        fit_text(*v, 10, t, sizeof t);
        m2_insert_string(&c, t);
    }
    int move = 0;
    while(1) {
        draw_form_at(&c, e);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK || k == K_DOWN || k == K_UP) {
            if(k != K_EXE && k != K_OK && keypad_type(&c, k)) continue;
            int step = k == K_UP ? -1 : 1;
            if(m2_empty(e)) { if(k == K_UP || k == K_DOWN) move = step; break; }
            char ascii[160];
            double r;
            m2_to_ascii(e, ascii, sizeof ascii);
            if(!ev_value(ascii, &r)) { error_box("Syntax ERROR", draw_form); continue; }
            *v = r;
            if(f >= ST_FIELD) st_value_set(f);
            move = step;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        if(cg_form()) field_type(&c, k, draw_typing);
        else keypad_type(&c, k);
    }
    m2_free(e);
    return move;
}

/* "Select List No." (measured, OS 02.20, on every list field): the Enter
   Value panel, rows 53-184, its title over a dotted rule at 108; the label at
   (48, 115); the number in the maths font from (288, 144) over a 2-row
   underline at rows 168-169, x 288-326. A whole number 1-26 is taken. */
static cursor_t lno;
static char const *lno_title;           /* NULL: "Select List No." over the form */
static void (*lno_behind)(void);
static void draw_list_no(void)
{
    if(lno_behind) lno_behind();
    else draw_form();
    popup_dim();
    popup_frame(53, 132);
    pop_text(48, 67, OSF_MENU, OS_BLACK, lno_title ? lno_title : "Select List No.");
    for(int x = 32; x <= 344; x += 2) pop_px(x, 108, OS_BLACK);
    pop_text(48, 115, OSF_MENU, OS_BLACK, "List[1~26]:");
    m2_draw(lno.e, at_mid_x(288), at_mid_y(144), &lno);
    pop_bar(288, 168, 326, 169, OS_BLACK);
}

static bool list_no(int *l, int first)
{
    expr_t *e = m2_new(NULL, 0, false);
    lno.e = e;
    lno.pos = 0;
    if(first >= 0) keypad_type(&lno, first);
    bool ok = false;
    key_wait_release();
    while(1) {
        draw_list_no();
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            char ascii[160];
            double r;
            m2_to_ascii(e, ascii, sizeof ascii);
            if(m2_empty(e)) break;
            if(!ev_value(ascii, &r)) { error_box("Syntax ERROR", draw_list_no); continue; }
            /* measured: 27 gives "Out of Domain" over the dimmed dialog */
            if(r != floor(r) || r < 1 || r > NLIST) {
                popup_message("Out of Domain", NULL, draw_list_no);
                continue;
            }
            *l = (int)r - 1;
            ok = true;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); lno.e = e; lno.pos = 0; continue; }
        keypad_type(&lno, k);
    }
    key_wait_release();
    m2_free(e);
    return ok;
}

/* A list for a field: "1" first when none is allowed */
static void pick_list(char const *title, int *l, bool one)
{
    if(!one) { list_no(l, -1); return; }
    static char const *const items[2] = { "1", "List" };
    int cur = *l >= 0;
    int r = pick(title, items, 2, cur, 0, cur, draw_form);
    if(r == 0) *l = -1;
    if(r == 1) list_no(l, -1);
}

static void colour_popup(int *colour)
{
    static char const *const names[POPUP_COLOURS] = { "\x03" "0Black", "\x03" "1Blue",
        "\x03" "2Red", "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };
    popitem_t it[POPUP_COLOURS];
    for(int i = 0; i < POPUP_COLOURS; i++) {
        it[i].label = names[i];
        it[i].value = NULL;
        it[i].flags = POP_CHECK_ANY | (i == *colour ? POP_CHECK : 0);
    }
    int r = menu("Color Select", it, POPUP_COLOURS, 0, draw_form);
    if(r >= 0) *colour = r;
}

static void select_type(void)
{
    static char const *const t[4] = { "Calculate Summary Statistics", "Draw Statistics Graph",
        "Hypothesis Test", "Confidence Interval" };
    int r = pick("Select Type:", t, 4, stype, 0, 0, draw_form);
    /* (measured: the form starts again, with 1-Variable) */
    if(r >= 0) { stype = r; row = 0; rtop = 0; ctype = C_1VAR; }
}

//--- Calculation results ---------------------------------------------------------

#define MAXLINES (SM_MAX + 16)
typedef struct { char name[10]; char val[40]; char sign; bool isnum; double num; } rline_t;
static rline_t *rl;         /* from the heap: 1-Variable can list hundreds of modes */
static int nrl, rlcap;
static char const *out_title;
static sm_reg_t reg;

static bool room(void)
{
    if(nrl >= MAXLINES) return false;
    if(nrl < rlcap) return true;
    rline_t *p = realloc(rl, (rlcap + 32) * sizeof *p);
    if(!p) return false;
    rl = p;
    rlcap += 32;
    return true;
}

static void add(char const *name, double v)
{
    if(!room()) return;
    snprintf(rl[nrl].name, sizeof rl[nrl].name, "%s", name);
    fit_text(v, 10, rl[nrl].val, sizeof rl[nrl].val);
    rl[nrl].sign = '=';
    rl[nrl].isnum = true;
    rl[nrl].num = v;
    nrl++;
}

/* a line written from x = 0: the regression's formula */
static void add_text(char const *t)
{
    if(!room()) return;
    rl[nrl].sign = 0;
    rl[nrl].isnum = false;
    snprintf(rl[nrl].val, sizeof rl[nrl].val, "%s", t);
    nrl++;
}

/* The rows a calculation or graph works on, from the heap on first use */
static double *gx, *gy, *gf;
static bool work_arrays(void)
{
    if(!gx && (gx = malloc(3 * SM_MAX * sizeof *gx))) {
        gy = gx + SM_MAX;
        gf = gy + SM_MAX;
        memset(gx, 0, 3 * SM_MAX * sizeof *gx);
    }
    return gx != NULL;
}

/* x, y and frequency from the lists; the rows, or 0 with *why set */
static int gather(int xl, int yl, int fl, double *x, double *y, double *f, char const **why)
{
    int n = vars_list_len(xl);
    if(!n) { *why = "No data"; return 0; }
    if((yl >= 0 && vars_list_len(yl) != n) || (fl >= 0 && vars_list_len(fl) != n)) {
        *why = "Dimension ERROR";
        return 0;
    }
    if(n > SM_MAX || !x) { *why = "Memory ERROR"; return 0; }
    for(int i = 0; i < n; i++) {
        x[i] = vars_list_get(xl, i);
        if(y) y[i] = yl >= 0 ? vars_list_get(yl, i) : 0;
        f[i] = fl >= 0 ? vars_list_get(fl, i) : 1;
        if(f[i] < 0) { *why = "Math ERROR"; return 0; }
    }
    return n;
}

static sm_one_t one, two;

#define Y_EQ "\xe6\xf0="
#define VX "\x90"
static char const *const formulas[REG_COUNT] = {
    Y_EQ "a" VX "+b", Y_EQ "a+b" VX, Y_EQ "a" VX "+b",
    Y_EQ "a" VX "\xe5\xc2+b" VX "+c",
    Y_EQ "a" VX "\xe5\xc3+b" VX "\xe5\xc2+c" VX "+d",
    Y_EQ "a" VX "\xe5\xc4+b" VX "\xe5\xc3+c" VX "\xe5\xc2+d" VX "+e",
    Y_EQ "a+b" MID "ln" VX, Y_EQ "a" MID "e^b" VX, Y_EQ "a" MID "b^" VX,
    Y_EQ "a" MID VX "^b", Y_EQ "a" MID "sin(b" VX "+c)+d",
    Y_EQ "c\xb9(1+a" MID "e^(\x87" "b" VX "))",
};

static char const *calculate(void)
{
    char const *why = NULL;
    nrl = 0;
    out_title = calc_names[ctype];
    if(ctype == C_1VAR) {
        int n = gather(c1x, -1, c1f, gx, NULL, gf, &why);
        if(!n) return why;
        if(!sm_one(gx, gf, n, &one)) return "Math ERROR";
        dist_set_one_var(one.mean, one.sd);          /* for Calculate's t( */
        st_note_one(one.mean, one.ssd, one.count);   /* the tests' x-bar, sx, n */
        stat_vars_one(&one);                         /* ST3: Calculate's x-bar, Q1 ... */
        add(XB, one.mean);
        add("\xe5\x51x", one.sum);
        add("\xe5\x51x\xe5\xc2", one.sum2);
        add("\xe6\x51x", one.sd);
        add("sx", one.ssd);
        add("n", one.count);
        add("minX", one.min);
        add("Q1", one.q1);
        add("Med", one.med);
        add("Q3", one.q3);
        add("maxX", one.max);
        for(int i = 0; i < one.nmode; i++) add("Mod", one.mode[i]);
        add("Mod:n", one.nmode);
        add("Mod:F", one.modef);
        return NULL;
    }
    bool nofreq = ctype == C_REG0 + REG_SIN || ctype == C_REG0 + REG_LOGISTIC;
    int n = gather(c2x, c2y, nofreq ? -1 : c2f, gx, gy, gf, &why);
    if(!n) return why;
    if(ctype == C_2VAR) {
        if(!sm_one(gx, gf, n, &one) || !sm_one(gy, gf, n, &two)) return "Math ERROR";
        double sxy = 0;
        for(int i = 0; i < n; i++) sxy += gf[i] * gx[i] * gy[i];
        stat_vars_two(&one, &two, sxy);              /* ST3 */
        add(XB, one.mean);
        add("\xe5\x51x", one.sum);
        add("\xe5\x51x\xe5\xc2", one.sum2);
        add("\xe6\x51x", one.sd);
        add("sx", one.ssd);
        add("n", one.count);
        add("\xc3", two.mean);
        add("\xe5\x51y", two.sum);
        add("\xe5\x51y\xe5\xc2", two.sum2);
        add("\xe6\x51y", two.sd);
        add("sy", two.ssd);
        add("\xe5\x51xy", sxy);
        add("minX", one.min);
        add("maxX", one.max);
        add("minY", two.min);
        add("maxY", two.max);
        return NULL;
    }
    int t = ctype - C_REG0;
    if(!sm_regress(t, n, gx, gy, gf, &reg)) return "Math ERROR";
    stat_vars_reg(&reg, t);                          /* ST3 */
    add("a", reg.a);
    add("b", reg.b);
    if(t == REG_QUAD || t == REG_CUBIC || t == REG_QUART || t == REG_SIN || t == REG_LOGISTIC)
        add("c", reg.c);
    if(t == REG_CUBIC || t == REG_QUART || t == REG_SIN) add("d", reg.d);
    if(t == REG_QUART) add("e", reg.e);
    if(t == REG_AXB || t == REG_ABX || t == REG_LOG || t == REG_EXPE || t == REG_EXPAB
       || t == REG_POWER) add("r", reg.r);
    if(t != REG_MEDMED && t != REG_SIN && t != REG_LOGISTIC) add("r\xe5\xc2", reg.r2);
    if(t != REG_MEDMED) add("MSe", reg.mse);
    add_text(formulas[t]);
    return NULL;
}

/* CG100+: the exact binomial test (STH01) with its conclusion (STH02) */
static char const *binom_run(void)
{
    nrl = 0;
    int n = (int)bin_n, x = (int)bin_x;
    if(bin_n != n || bin_x != x || n < 1 || n > BINOM_MAXN) return "Argument ERROR";
    double *w = malloc((n + 1) * sizeof *w);
    if(!w) return "Memory ERROR";
    binom_result_t b;
    int ok = binom_test(x, n, bin_p, tlevel, tdata_tail == 1 ? -1 : tdata_tail == 2 ? 1 : 2, &b, w);
    free(w);
    if(!ok) return "Argument ERROR";
    out_title = "Binomial Test";
    char t[40], pv[24], lv[24];
    char rc = tdata_tail == 0 ? '\x11' : tdata_tail == 1 ? '<' : '>';
    add("p", bin_p);
    if(nrl) rl[0].sign = rc;
    /* the tail probability of x, named: P(X\x12x) or P(X\x10x) (UX6; was "Prob") */
    bool upper = tdata_tail == 2 || (tdata_tail == 0 && !(x < n * bin_p));
    snprintf(t, sizeof t, "P(X%c%d)", upper ? '\x12' : '\x10', x);
    add(t, b.p);
    if(b.lo_c >= 0 && b.hi_c <= n) snprintf(t, sizeof t, "CR: X\x10%d or X\x12%d", b.lo_c, b.hi_c);
    else if(b.lo_c >= 0) snprintf(t, sizeof t, "CR: X\x10%d", b.lo_c);
    else if(b.hi_c <= n) snprintf(t, sizeof t, "CR: X\x12%d", b.hi_c);
    else snprintf(t, sizeof t, "CR: none");
    add_text(t);
    /* V4 (AQA Nov20 Q18(b)(i)): the CR's own boundary probability, then the first one past the level, in
       H1's tail(s), as the mark schemes write them ("P(X<=11)=0.0295 < 0.05, P(X<=12)=0.0568 > 0.05"; each
       its own A1) and binomtest()'s Working orders them. Was "Sig", the actual level, which no screen
       explained. An empty region in a tail keeps only the first one past it (P(X<=0), P(X>=n)): why it is
       empty. "P(X>=1999)=" and 10 characters is 21 cells */
    if(b.tail != 1) {
        if(b.lo_c >= 0) { snprintf(t, sizeof t, "P(X\x10%d)", b.lo_c); add(t, b.lo_sig); }
        if(b.lo_c < n) { snprintf(t, sizeof t, "P(X\x10%d)", b.lo_c + 1); add(t, b.lo_next); }
    }
    if(b.tail != -1) {          /* hi_c is n + 1 for no region */
        if(b.hi_c <= n) { snprintf(t, sizeof t, "P(X\x12%d)", b.hi_c); add(t, b.hi_sig); }
        if(b.hi_c > 0) { snprintf(t, sizeof t, "P(X\x12%d)", b.hi_c - 1); add(t, b.hi_next); }
    }
    /* G10: the comparison for the M1 ("0.169 > 0.10"), as the Z tests' "p=...<0.05": the P(X...)
       value above against the level, half of it for p not equal. Its label stays on that row:
       "P(X>=18)=" in front makes 22+ cells, past the 21 left of the scroll bar */
    fit_text(b.p, 10, pv, sizeof pv);
    fit_text(b.compare, 10, lv, sizeof lv);
    snprintf(t, sizeof t, "%s%c%s", pv, !b.reject ? '>' : b.p < b.compare ? '<' : '\x10', lv);
    add_text(t);
    add_text(b.reject ? "Reject H0" : "Do not reject H0");
    /* G9: in context, as the 1-Proportion test's (stattests.c conclusion()): 21 cells a line */
    char c[TC_MAX], ln[6][TC_W];
    test_conclusion(c, sizeof c, b.reject, TC_PROP, tdata_tail == 1 ? '<' : tdata_tail == 2 ? '>' : '\x11', tlevel);
    for(int i = 0, k = test_lines(c, 21, ln, 6); i < k; i++) add_text(ln[i]);
    add("x", x);
    add("n", n);
    /* G10: both hypotheses (the B1), last, as the Z/t tests write theirs (stattests.c hyp_lines) */
    ev_num_text(bin_p, 10, NEG, pv, sizeof pv);
    snprintf(t, sizeof t, "H\xe5\xd0:p=%s", pv);
    add_text(t);
    snprintf(t, sizeof t, "H\xe5\xd1:p%c%s", rc, pv);
    add_text(t);
    return NULL;
}

static void draw_text_results(void)
{
    blank();
    status_bar();
    put_text(0, 24, OSF_MATH, BLUE, out_title);
    if(otop > nrl - 6) otop = nrl - 6;
    if(otop < 0) otop = 0;
    for(int s = 0; s < 6 && otop + s < nrl; s++) {
        rline_t const *l = &rl[otop + s];
        int y = 48 + 24 * s;
        if(!l->sign) { put_text(0, y, OSF_MATH, OS_BLACK, l->val); continue; }
        char sg[2] = { l->sign, 0 };
        put_text(18, y, OSF_MATH, OS_BLACK, l->name);
        /* a name longer than the column (UX6: "P(X\x12 21)") pushes the sign and value right */
        int sx = 18 + os_text_width(OSF_MATH, l->name);
        if(sx < 108) sx = 108;
        put_text(sx, y, OSF_MATH, OS_BLACK, sg);
        put_text(sx + 18, y, OSF_MATH, OS_BLACK, l->val);
    }
    scrollbar(48, nrl, 6, otop);
    if(out_kind == O_GRESULT) {
        /* "Results | Graph" with the longer name written over its second tab */
        tabs(TB_GRESULT);
        bar(212, at_bottom(195), 336, at_bottom(214), OS_BLACK);
        put_text(274 - os_text_width(OSF_MENU, "Regression Graph") / 2, at_bottom(195), OSF_MENU,
                 OS_WHITE, "Regression Graph");
    }
    else tabs(out_kind == O_TEST && st_has_graph() ? TB_TEST_RESULTS : TB_RESULTS);
}

//--- Graphs ------------------------------------------------------------------------------

typedef struct {
    double xmin, xs;        /* column = 3 + (x - xmin) * xs */
    double y0, ys, row0;    /* row = row0 - (y - y0) * ys, cut off */
} gwin_t;
static gwin_t win;

/* ST3: after Trace, y-Cal, a pan or a zoom the tab bar goes and the plot runs
   to the bottom (measured: the grid to row 215); st3_vcustom: the window is
   st3_view (panned, zoomed or set in the View Window), not the data's */
static bool st3_full, st3_bare, st3_vcustom;
static gwin_t st3_view;
static double st3_xscl, st3_yscl;       /* the View Window's scales; 0: the OS's own */
static void st3_view_apply(void);
static void st3_reset(void), st3_trace(void), st3_ycal(void), st3_view_window(void), st3_zoom_item(int q),
    st3_graph_key(int k), st3_rgraph_tools(void), st3_rgraph_key(int k), st3_open_rgraph(void), st3_pick_calc(void),
    st3_save_function(void);
/* Graph&Table's helpers (gt.h's PX1 / PY1 are not this file's, so only these) */
void gt_pointer(int cx, int cy, uint16_t c);
void gt_readout(int x, int y, uint16_t c, char const *t);
void gt_full_marks(void);
void gt_full_peek(void);
bool gt_ask_number(char const *label, double *v, int first, void (*under)(void));
bool gt_view_window(void (*under)(void), bool with_draw);
extern double gt_xmin, gt_xmax, gt_xscl, gt_ymin, gt_ymax, gt_yscl;

static bool col_cut;     /* a histogram's columns are cut off, not rounded */

/* The plot: columns 3 to PX1, rows 27 to PY1. win maps as on the OS's 384 x
   216; with Full Screen the picture keeps its scale, stays centred sideways
   and keeps its height above the bottom edge (GDX, GDY), and the larger plot
   shows more of it on each side and above */
#define PX1 at_right(381)
#define PY1 at_bottom(st3_full ? 213 : 191)
#define GDX (FR_DR / 2)
#define GDY FR_DB

static int gcol(double x)
{
    double v = 3 + (x - win.xmin) * win.xs;
    return GDX + (v < -999 ? -999 : v > 999 ? 999 : (int)floor(v + (col_cut ? 0 : 0.5 + 1e-7)));
}

static int grow(double y)
{
    double v = win.row0 - (y - win.y0) * win.ys;
    return GDY + (v < -999 ? -999 : v > 999 ? 999 : (int)floor(v));
}

static void gpx(int x, int y, uint16_t c)
{
    if(x >= 3 && x <= PX1 && y >= 27 && y <= PY1) px(x, y, c);
}

static void line(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    if(-dy > dx) {      /* steep: one pixel a row; halfway goes left (measured) */
        for(int y = y0; ; y += sy) {
            int num = 2 * (y - y0) * (x1 - x0), den = 2 * (y1 - y0);
            if(den < 0) { num = -num; den = -den; }
            int t = num - den / 2, q = t / den;     /* ceil((num - den / 2) / den) */
            if(t % den > 0) q++;
            gpx(x0 + q, y, c);
            if(y == y1) break;
        }
        return;
    }
    int err = dx + dy;
    for(int n = 0; n < 4000; n++) {
        gpx(x0, y0, c);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}

static uint32_t const y_glyph[12] = {
    0x71800000, 0x79800000, 0x19800000, 0x3b800000, 0x33000000, 0x3f800000, 0x1f000000, 0x06000000, 0x06000000, 0xce000000, 0xfc000000, 0x78000000 };
static uint32_t const x_glyph[9] = { 0x63800000, 0xf7800000, 0xb6000000, 0x1e000000,
    0x1c000000, 0x3c000000, 0x36800000, 0xf7800000, 0xe3000000 };
/* the origin's O, its right edge 5 left of the y axis; cut off at column 3 */
static uint32_t const o_glyph[13] = { 0x7c000000, 0x7e000000, 0x47000000, 0x03000000,
    0x03000000, 0x03000000, 0x03000000, 0x03000000, 0x03000000, 0x03000000, 0x47000000,
    0x7e000000, 0x7c000000 };

/* An axis label with the OS's white shadow, one down and right of each of its
   pixels (the grid stays elsewhere) */
static void halo_art(int x, int y, uint32_t const *r, int h, int w)
{
    for(int pass = 0; pass < 2; pass++)
        for(int j = 0; j < h; j++)
            for(int i = 0; i < w; i++) {
                if(!((r[j] >> (31 - i)) & 1)) continue;
                if(pass) gpx(x + i, y + j, OS_BLACK);
                else gpx(x + i + 1, y + j + 1, OS_WHITE);
            }
}

/* the OS's axis digits, 6 x 9, cut from its normal curve screen (0 drawn
   to match) */
static void digit_art(int x, int y, int d)
{
    static uint8_t const art[10][9] = {
        { 120, 132, 132, 132, 132, 132, 132, 132, 120 },
        { 32, 96, 160, 32, 32, 32, 32, 32, 248 },
        { 120, 132, 4, 4, 8, 16, 32, 64, 252 },
        { 120, 132, 4, 4, 56, 4, 4, 132, 120 },
        { 24, 40, 40, 72, 72, 136, 252, 8, 8 },
        { 252, 128, 128, 184, 196, 4, 4, 132, 120 },
        { 120, 132, 128, 184, 196, 132, 132, 132, 120 },
        { 252, 4, 8, 8, 16, 16, 32, 32, 32 },
        { 120, 132, 132, 132, 120, 132, 132, 132, 120 },
        { 120, 132, 132, 132, 140, 116, 4, 132, 120 } };
    uint32_t r[9];
    for(int j = 0; j < 9; j++) r[j] = (uint32_t)art[d][j] << 24;
    halo_art(x, y, r, 9, 8);
}

/* a number centred at x + 3: 6 columns apart, a 1 sits one column in */
static void digits(int x, int y, int v)
{
    char t[12];
    snprintf(t, sizeof t, "%d", v);
    int n = (int)strlen(t);
    x -= 3 * (n - 1);
    for(int k = 0; k < n; k++) digit_art(x + 7 * k + (t[k] == '1'), y, t[k] - '0');
}

/* The axis names: x at column xx above the x axis, O below the origin */
static void axis_marks(int ax, int ay, int xx)
{
    halo_art(xx, ay - 13, x_glyph, 9, 9);
    for(int j = 0; j < 13; j++)
        for(int i = 0; i < 8; i++)
            if(((o_glyph[j] >> (31 - i)) & 1) && ax - 12 + i >= 3)
                gpx(ax - 12 + i, ay + 5 + j, OS_BLACK);
}

/* Grid, axes and their names. labels: numbers under the x axis */
/* The distance between gridlines, for scale pixels a unit: 1 as on every
   captured graph (x = 1..8), else the first of 1, 2, 5 x 10^k that keeps them
   15 pixels apart (the OS's rule for other data is not captured) */
static double tick_step(double scale)
{
    if(scale >= 12 && scale <= 200) return 1;
    double p = pow(10, floor(log10(15 / scale)));
    return p * scale >= 15 ? p : 2 * p * scale >= 15 ? 2 * p : 5 * p * scale >= 15 ? 5 * p
        : 10 * p;
}

/* The first and how many multiples of step lie in [lo, hi] */
static int tick_range(double lo, double hi, double step, double *first)
{
    *first = ceil(lo / step - 1e-9);
    double n = floor(hi / step + 1e-9) - *first + 1;
    return n > 0 && n < 400 ? (int)n : 0;
}

static void frame(bool grid, double ystep, bool labels, bool yname)
{
    st3_view_apply();       /* every graph's window is settled when its axes are drawn */
    int ax = gcol(0), ay = grow(0);
    double xstep = st3_xscl > 0 ? st3_xscl : tick_step(win.xs), x0, y0 = 0;
    if(ystep > 0) ystep = st3_yscl > 0 ? st3_yscl : tick_step(win.ys);
    int nx = tick_range(win.xmin - (1 + GDX) / win.xs,
                        win.xmin + (380 + FR_DR - GDX) / win.xs, xstep, &x0);
    int ny = ystep > 0 ? tick_range(win.y0 + (win.row0 - (st3_full ? 215 : 193)) / win.ys,
                                    win.y0 + (win.row0 - 25 + GDY) / win.ys, ystep, &y0) : 0;
    for(int i = 0; grid && i < nx; i++) {
        int c = gcol((x0 + i) * xstep);
        if(c >= 3 && c <= PX1)
            for(int y = 27; y <= PY1; y++) px(c, y, theme_grid_colour());
    }
    for(int i = 0; grid && i < ny; i++) {
        int r = grow((y0 + i) * ystep);
        if(r >= 27 && r <= PY1)
            for(int x = 3; x <= PX1; x++) px(x, r, theme_grid_colour());
    }
    int yax = ax < 3 ? 2 : ax;      /* ST3 (measured after a pan): off the left edge, its ticks and name stay at the edge */
    for(int y = 27; y <= PY1; y++) gpx(ax, y, OS_BLACK);
    for(int i = 0; grid && i < ny; i++) {
        int r = grow((y0 + i) * ystep);
        for(int x = 1; x <= 3; x++) gpx(yax + x, r, OS_BLACK);
    }
    if(ay >= 27 && ay <= PY1) {
        for(int x = 3; x <= PX1; x++) px(x, ay, OS_BLACK);
        if(labels || (grid && st3_full)) {     /* ST3: the ticks show once the axis is in view */
            int next = 0;       /* the first column free for a label */
            for(int i = 0; i < nx; i++) {
                double v = (x0 + i) * xstep;
                int c = gcol(v);
                if(v <= 0 || c < 3 || c > PX1) continue;
                for(int y = 1; y <= 3; y++) gpx(c, ay - y, OS_BLACK);
                if(!labels || xstep < 1 || v > 1e8) continue;      /* whole numbers only */
                int w = v < 10 ? 7 : 7 * (1 + (int)floor(log10(v + 0.5)));
                if(c - w / 2 < next) continue;
                /* Full Screen: a number at the right edge is moved in whole */
                int dc = c - 3;
                if(os_full_screen && dc + w / 2 + 6 > PX1) dc = PX1 - w / 2 - 6;
                digits(dc, ay + 3, (int)floor(v + 0.5));
                next = c + w / 2 + 4;
            }
        }
        axis_marks(ax, ay, at_right(373));
    }
    else if(st3_full && ay > PY1 && yname) {   /* ST3 (measured after +): below the plot, its ticks and name stay at the edge */
        int ayc = PY1 + 1;
        for(int i = 0; grid && i < nx; i++)
            for(int y = 1; y <= 3; y++) gpx(gcol((x0 + i) * xstep), ayc - y, OS_BLACK);
        halo_art(at_right(373), ayc - 13, x_glyph, 9, 9);
    }
    if(yname) {
        bits(yax + 5, 27, y_glyph, 12, 12, OS_BLACK);
        px(yax + 13, 32, OS_WHITE);      /* measured: the grid line breaks here */
        if(yax != ax) for(int r = 34; r <= 37; r++) gpx(yax + 12, r, OS_WHITE);     /* ST3 (measured) */
    }
}

static void mark(int x, int y, int kind, uint16_t c)
{
    if(st3_full && (x < 3 || x > PX1 || y < 27 || y > PY1)) return;    /* ST3 (measured after +): a point off the plot is not drawn */
    for(int i = -4; i <= 4; i++)
        for(int j = -4; j <= 4; j++) {
            bool on;
            if(kind == 0) on = abs(i) >= 3 || abs(j) >= 3;
            else if(kind == 1) on = abs(i) == abs(j) || i == j + 1 || -i == j + 1;
            else if(kind == 2) on = i == 0 || j == 0;
            else on = true;
            if(on) gpx(x + i, y + j, c);
        }
}

/* A filled box: every other pixel in the colour, a black outline */
static void box(int x0, int y0, int x1, int y1, uint16_t c)
{
    for(int y = y0; y <= y1; y++)
        for(int x = x0; x <= x1; x++) {
            if(x == x0 || x == x1 || y == y0 || y == y1) gpx(x, y, OS_BLACK);
            else if(!((x + y) & 1)) {   /* the grid stays on top */
                if(!(x >= 0 && x < FR_W && y >= 0 && y < FR_H
                     && gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] == theme_grid_colour()))
                    gpx(x, y, c);
            }
        }
}

static void x_window(double lo, double hi)
{
    double d = hi > lo ? hi - lo : 1;
    win.xmin = lo - d / 6;
    win.xs = 378 / (d * 4 / 3);
}

static void y_window(double lo, double hi)
{
    double d = hi > lo ? hi - lo : 1;
    win.y0 = lo;
    /* measured: the data's y range over 111.6 rows from 176.3 */
    win.row0 = 176.3;
    win.ys = 111.6 / d;
}

static void pie(int n)
{
    static uint16_t const col[6] = { BLUE, 0xf800, 0x07e0, 0xf81f, CYAN, 0xffe0 };
    double total = 0, at = 0;
    for(int i = 0; i < n; i++) total += gx[i];
    if(!(total > 0) || n > 26) return;
    double edge[27];
    for(int i = 0; i < n; i++) { edge[i] = at / total; at += gx[i]; }
    edge[n] = 1;
    /* measured: centre (291, 109); the rim is 5818 < d^2 <= 6123. It hangs on
       the right edge, half way down the plot */
    int cx = at_right(291), cy = at_mid_y(109);
    for(int y = cy - 78; y <= cy + 78; y++)
        for(int x = cx - 78; x <= cx + 78; x++) {
            int u = x - cx, v = y - cy, d = u * u + v * v;
            if(d > 6123) continue;
            double a = atan2(u, -v) / (2 * DM_PI);
            if(a < 0) a += 1;
            int i = 0;
            while(i + 1 < n && a >= edge[i + 1]) i++;
            /* (the OS's rim leaves out (+-71, +-28), though (7, 76), as far
               out, is on it) */
            if(d > 5818 && !(abs(u) == 71 && abs(v) == 28)) px(x, y, OS_BLACK);
            else if(!((x + y) & 1)) px(x, y, col[i % 6]);
            else px(x, y, OS_WHITE);
        }
    for(int i = 0; i < n; i++) {
        double a = 2 * DM_PI * edge[i];
        line(cx, cy, cx + (int)floor(78 * sin(a) + 0.5),
             cy - (int)floor(78 * cos(a) + 0.5), OS_BLACK);
    }
    for(int i = 0; i < n; i++) {
        /* a letter in each slice of 15 degrees or more, at the mean of the
           centre and the slice's start, middle and end on the rim: within a
           few pixels of the OS's places (its exact rule is not known). A
           white shadow one down and right. */
        double a0 = 2 * DM_PI * edge[i], a1 = 2 * DM_PI * edge[i + 1], am = (a0 + a1) / 2;
        char t[2] = { (char)('A' + i), 0 };
        if(edge[i + 1] - edge[i] >= 15.0 / 360) {
            double lx = cx + 78 * (sin(a0) + sin(am) + sin(a1)) / 4;
            double ly = cy - 78 * (cos(a0) + cos(am) + cos(a1)) / 4;
            int tx = (int)floor(lx - 4.5), ty = (int)floor(ly - 6.5);
            put_text(tx + 1, ty + 1, OSF_MENU, OS_WHITE, t);
            put_text(tx, ty, OSF_MENU, OS_BLACK, t);
        }
        if(i < 8) {
            int y = 29 + 21 * i;
            for(int v = 0; v <= 10; v++)        /* the other pixels from box()'s */
                for(int u = 3; u <= 13; u++)
                    px(u, y + v, u == 3 || u == 13 || !v || v == 10 ? OS_BLACK
                       : ((u - 3 + v) & 1) ? col[i % 6] : OS_WHITE);
            put_text(15, y - 2, OSF_MENU, OS_BLACK, t);
            char v[16];
            fit_text(100 * gx[i] / total, 6, v, sizeof v);
            int l = (int)strlen(v);
            snprintf(v + l, sizeof v - l, "%%");
            for(int j = 0; v[j]; j++) {
                char one_char[2] = { v[j], 0 };
                put_text(61 + 12 * j + 6 - os_text_width(OSF_MENU, one_char) / 2
                         + (v[j] == '%' ? 1 : 0), y - 2, OSF_MENU,
                         OS_BLACK, one_char);
            }
        }
    }
}

static void plot_graph(graph_t const *g, bool first)
{
    int t = g->type;
    uint16_t c = popup_colours[g->colour];
    char const *why = NULL;
    int n = gather(g->x, graph_two(t) ? g->y : -1, g->f, gx, gy, gf, &why);
    if(!n) return;
    double xlo = gx[0], xhi = gx[0], ylo = gy[0], yhi = gy[0];
    for(int i = 1; i < n; i++) {
        if(gx[i] < xlo) xlo = gx[i];
        if(gx[i] > xhi) xhi = gx[i];
        if(gy[i] < ylo) ylo = gy[i];
        if(gy[i] > yhi) yhi = gy[i];
    }
    if(first) x_window(xlo, xhi);
    if(graph_two(t)) {
        if(first) {
            y_window(ylo, yhi);
            frame(!grid_off, 1, false, true);
        }
        if(t == G_SCATTER || t == G_XYLINE) {
            if(t == G_XYLINE)
                for(int i = 1; i < n; i++)
                    line(gcol(gx[i - 1]), grow(gy[i - 1]), gcol(gx[i]), grow(gy[i]), c);
            for(int i = 0; i < n; i++) mark(gcol(gx[i]), grow(gy[i]), g->mark, c);
            return;
        }
        static int const kind[] = { REG_AXB, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
            REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC };
        sm_reg_t r;
        int ty = kind[t - G_LINEAR];
        if(!sm_regress(ty, n, gx, gy, gf, &r)) return;
        int last = 0;
        bool have = false;
        for(int col = 3; col <= PX1 + 1; col++) {   /* 382: its half of the last step */
            /* measured (a fit over the 11 curves, 2 pixels off in 4000): one
               sample a column, rows cut off, the data's y range over 111.6 rows
               from 176.3 */
            double v = sm_eval(ty, &r, win.xmin + (col - GDX - 3) / win.xs);
            if(!isfinite(v)) { have = false; continue; }
            double fy = win.row0 - (v - win.y0) * win.ys;
            int y = GDY + (fy < -999 ? -999 : fy > 999 ? 999 : (int)floor(fy));
            if(have) line(col - 1, last, col, y, c);
            else gpx(col, y, c);
            last = y;
            have = true;
        }
        return;
    }
    if(t == G_PIE) { pie(n); return; }
    if(!sm_one(gx, gf, n, &one)) return;
    if(t == G_BOX) {
        if(first) {
            y_window(1, 8);
            win.ys = 16;
            win.row0 = 192.49;      /* ST3: y = 0 on row 208 (seen in Trace); the grid is the same */
            frame(!grid_off, 1, false, false);
        }
        int a = gcol(one.min), q1 = gcol(one.q1), md = gcol(one.med), q3 = gcol(one.q3),
            b = gcol(one.max);
        line(a, 60 + GDY, a, 78 + GDY, OS_BLACK);
        line(b, 60 + GDY, b, 78 + GDY, OS_BLACK);
        line(a, 69 + GDY, q1, 69 + GDY, OS_BLACK);
        line(q3, 69 + GDY, b, 69 + GDY, OS_BLACK);
        box(q1, 51 + GDY, q3, 87 + GDY, c);
        line(md, 51 + GDY, md, 87 + GDY, OS_BLACK);
        return;
    }
    if(t == G_BAR) {
        if(n > 18) n = 18;
        double hi = 0;
        for(int i = 0; i < n; i++) if(gx[i] > hi) hi = gx[i];
        if(!(hi > 0)) return;
        double s = 101.6 / hi;
        for(int y = 27; y <= PY1; y++) px(6, y, OS_BLACK);
        static uint8_t const tick[13] = { 39, 52, 64, 77, 90, 102, 115, 128, 140, 153, 166,
            178, 191 };     /* measured */
        for(int i = 0; i < 13; i++) {
            int y = tick[i] + GDY;
            for(int x = 7; x <= 9; x++) gpx(x, y, OS_BLACK);
        }
        for(int i = 0; i < n; i++) {
            int x = 18 + 30 * i;
            box(x, GDY + (int)floor(166 - gx[i] * s + 0.35), x + 21, at_bottom(166), c);
            char num[8];
            snprintf(num, sizeof num, "%d", i + 1);
            put_text(x + 11 - os_text_width(OSF_MENU, num) / 2, at_bottom(174), OSF_MENU, OS_BLACK, num);
        }
        line(6, at_bottom(166), PX1, at_bottom(166), OS_BLACK);
        return;
    }
    if(t == G_NPP) {
        double *s = malloc(2 * n * sizeof *s), *z = s + n;
        if(!s) return;
        for(int i = 0; i < n; i++) {
            int j = i;
            while(j > 0 && s[j - 1] > gx[i]) { s[j] = s[j - 1]; j--; }
            s[j] = gx[i];
        }
        for(int i = 0; i < n; i++) z[i] = sm_invnorm((i + 0.5) / n);
        if(first) {
            y_window(z[0], z[n - 1] > z[0] ? z[n - 1] : z[0] + 1);
            frame(!grid_off, 1, true, false);
        }
        for(int i = 0; i < n; i++) mark(gcol(s[i]), grow(z[i]), g->mark, c);
        free(s);
        return;
    }
    if(t == G_NORMAL) {
        /* measured: the curve of the population's deviation, its peak 111.6
           rows above row 176.3 (all 379 columns) */
        if(!(one.sd > 0)) return;
        double peak = 1 / (one.sd * sqrt(2 * DM_PI));
        if(first) {
            win.y0 = 0;
            win.row0 = 176.3;
            win.ys = 111.6 / peak;
            frame(!grid_off, 0, true, false);
        }
        int last = 0;
        for(int col = 3; col <= PX1; col++) {
            double u = (win.xmin + (col - GDX - 3) / win.xs - one.mean) / one.sd;
            int y = grow(peak * exp(-u * u / 2));
            if(col > 3) line(col - 1, last, col, y, c);
            last = y;
        }
        return;
    }
    /* Histogram and broken line: classes of hist_width from hist_start */
    col_cut = true;
    static double cnt[64];
    int nc = 0;
    memset(cnt, 0, sizeof cnt);
    for(int i = 0; i < n; i++) {
        int k = (int)floor((gx[i] - hist_start) / hist_width + 1e-9);
        if(k < 0 || k >= 63) continue;
        cnt[k] += gf[i];
        if(k + 1 > nc) nc = k + 1;
    }
    double hi = 0;
    for(int i = 0; i < nc; i++) if(cnt[i] > hi) hi = cnt[i];
    if(!(hi > 0)) return;
    if(first) {
        /* fitted to the histogram's 10 edges and the broken line's 10 marks:
           the first edge at column 50.829, 28.3342 columns a class of 9 */
        win.xs = 255.008 / (nc * hist_width);
        win.xmin = hist_start - 47.829 / win.xs;
        win.y0 = 0;
        win.row0 = 176.49;
        win.ys = 112 / hi;
        frame(false, 0, false, false);
    }
    if(t == G_HIST) {
        for(int i = 0; i < nc; i++)
            if(cnt[i] > 0)
                box(gcol(hist_start + i * hist_width), grow(cnt[i]),
                    gcol(hist_start + (i + 1) * hist_width), grow(0), c);
    }
    else {
        int lx = 0, ly = 0;
        for(int i = 0; i <= nc; i++) {
            int x = gcol(hist_start + (i + 0.5) * hist_width), y = grow(i < nc ? cnt[i] : 0);
            if(i) line(lx, ly, x, y, c);
            lx = x;
            ly = y;
        }
        for(int i = 0; i <= nc; i++)
        {
            int x = gcol(hist_start + (i + 0.5) * hist_width), y = grow(i < nc ? cnt[i] : 0);
            for(int u = -5; u <= 4; u++)
                for(int v = -5; v <= 4; v++) gpx(x + u, y + v, c);
        }
    }
    col_cut = false;
}

static int graph_tabs(void)
{
    int t = graphs[drawn].type;
    if(t == G_PIE) return TB_PIE;
    return (t == G_SCATTER || t == G_XYLINE || t >= G_LINEAR) ? TB_GRAPH_MORE : TB_GRAPH;
}

static void draw_graph(void)
{
    blank();
    status_bar();
    bool first = true;
    for(int i = 0; i < 3; i++)
        if(graphs[i].type != G_NONE) {
            if(first) drawn = i;
            plot_graph(&graphs[i], first);
            first = false;
        }
    if(!st3_full) tabs(graph_tabs());
    else if(!st3_bare) gt_full_peek();
}

static void st3_draw_rgraph(void);
static void draw_out(void)
{
    if(out_kind == O_GRAPH) { draw_graph(); if(st3_full) gt_full_marks(); }
    else if(out_kind == O_RGRAPH) { st3_draw_rgraph(); if(st3_full) gt_full_marks(); }
    else if(out_kind == O_TGRAPH) st_graph_draw();
    else if((out_kind == O_TEST || out_kind == O_INTERVAL) && st_view == SV_TABLE) st_table_draw();
    else draw_text_results();
}

/* A greyed number badge: the rim stays, the disc inside it is every other
   pixel; on the selected row the same in reverse */
static void grey_badge(int x, int y, int k, bool sel)
{
    static bool on[22][24];
    pop_bar(x, y, x + 23, y + 21, OS_WHITE);
    popup_badge(x, y, k, false);
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++)
            on[r][i] = gint_vram[DWIDTH * (OS_Y + y + r) + OS_X + x + i] == OS_BLACK;
    int lo[22], hi[22];         /* the disc's span on each row */
    for(int r = 0; r < 22; r++) {
        lo[r] = 24;
        hi[r] = -1;
        for(int i = 0; i < 24; i++)
            if(on[r][i]) { if(i < lo[r]) lo[r] = i; hi[r] = i; }
    }
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool v = on[r][i];
            if(v) {
                bool rim = i == lo[r] || i == hi[r] || r == 0 || r == 21
                    || i < lo[r - 1] || i > hi[r - 1] || i < lo[r + 1] || i > hi[r + 1];
                bool half = !((x + i + y + r + (k == 2)) & 1);      /* measured */
                v = sel ? !rim && half : rim || half;
            }
            else v = sel;
            pop_px(x + i, y + r, v ? OS_BLACK : OS_WHITE);
        }
}

/* "Histogram Setting": Start, Width and Execute. True on Execute. */
static bool hist_setting(void)
{
    int n = 0;
    char const *why = NULL;
    graph_t const *g = &graphs[0];
    for(int i = 0; i < 3; i++)
        if(graphs[i].type == G_HIST || graphs[i].type == G_BROKEN) { g = &graphs[i]; break; }
    n = gather(g->x, -1, g->f, gx, NULL, gf, &why);
    if(!n) { popup_message(why, NULL, draw_form); return false; }
    double lo = gx[0], hi = gx[0];
    for(int i = 1; i < n; i++) { if(gx[i] < lo) lo = gx[i]; if(gx[i] > hi) hi = gx[i]; }
    hist_start = lo;
    hist_width = hi > lo ? floor((hi - lo) / 9 * 1000 + 0.5) / 1000 : 1;
    int sel = 0;
    while(1) {
        draw_form();
        popup_dim();
        popup_frame(35, 135);
        pop_text(43, 49, OSF_MENU, OS_BLACK, "Histogram Setting");
        if(sel != 0) popup_row(64, false, true, false);
        for(int i = 0; i < 3; i++) {
            int y = 89 + 25 * i;
            bool s = (i == sel && i < 2);
            popup_row(y, s, i < 2 && (i + 1 != sel || sel == 2), false);
            /* while a value is selected the number keys type, and the badges
               are greyed */
            if(sel < 2) grey_badge(40, y - 2, i, s);
            else popup_badge(40, y - 2, i, false);
            if(i < 2) {
                pop_text(67, y, OSF_MENU, s ? OS_WHITE : OS_BLACK, i ? "Width" : "Start");
                char t[24];
                fit_text(i ? hist_width : hist_start, 8, t, sizeof t);
                int w = os_text_width(OSF_MENU, t);
                pop_text(336 - w, y, OSF_MENU, s ? OS_WHITE : OS_BLACK, t);
                pop_bar(337 - w, y + 18, 334, y + 18, s ? OS_WHITE : OS_BLACK);
            }
            else
                dsubimage(OS_X + 257, OS_Y + 136, &img_dist_execute, 0, sel == 2 ? 24 : 0, 92,
                          23, DIMAGE_NONE);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + 2) % 3;
        if(k == K_DOWN) sel = (sel + 1) % 3;
        if(k == K_BACK) return false;
        if(k == K_HOME) { go_home = true; return false; }
        if(k == K_NEXTTAB || ((k == K_OK || k == K_EXE) && sel == 2)) break;
        if(k == K_1) sel = 0;
        if(k == K_2) sel = 1;
        if(k == K_3) break;
        double *v = sel == 0 ? &hist_start : &hist_width;
        if(sel < 2 && (k == K_OK || k == K_EXE || types_something(k))) {
            expr_t *e = m2_new(NULL, 0, false);
            if(popup_input(sel ? "Width:" : "Start:", e, draw_form,
                           types_something(k) ? k : -1) && !m2_empty(e)) {
                char ascii[160];
                double r;
                m2_to_ascii(e, ascii, sizeof ascii);
                if(ev_value(ascii, &r) && (sel == 0 || r > 0)) { *v = r; sel++; }
            }
            m2_free(e);
        }
    }
    if(!(hist_width > 0) || (hi - hist_start) / hist_width > 62) return false;
    return true;
}

static void execute(void)
{
    char const *why = NULL;
    otop = 0;
    st3_reset();
    if(screen == SC_SUB || stype == ST_GRAPH) {
        bool any = false, hist = false;
        for(int i = 0; i < 3; i++) {
            if(graphs[i].type != G_NONE) any = true;
            if(graphs[i].type == G_HIST || graphs[i].type == G_BROKEN) hist = true;
        }
        if(!any) { popup_message("No item is selected", NULL, draw_form); return; }
        for(int i = 0; i < 3; i++) {
            graph_t const *g = &graphs[i];
            if(g->type == G_NONE) continue;
            if(!gather(g->x, graph_two(g->type) ? g->y : -1, g->f, gx, gy, gf, &why)) {
                popup_message(why, NULL, draw_form);
                return;
            }
        }
        if(hist) {
            if(!hist_setting()) return;
            grid_off = true;
        }
        out_kind = O_GRAPH;
    }
    else {
        if(stype == ST_CALC) { why = calculate(); out_kind = O_CALC; }
        else {
            bool binom = stype == ST_TEST && st_test == SK_BINOM;
            why = st_run(stype == ST_INTERVAL);      /* (clears for the binomial too) */
            if(binom) why = binom_run();
            out_kind = stype == ST_TEST ? O_TEST : O_INTERVAL;
        }
        if(why) { popup_message(why, NULL, draw_form); return; }
    }
    screen = SC_OUT;
}

/* The Results tab beside a graph: the calculation the graph stands for */
static void graph_results(int c)
{
    graph_t const *g = &graphs[drawn];
    c2x = g->x;
    c2y = g->y;
    c2f = g->f;
    int old = ctype;
    ctype = c;
    char const *why = calculate();
    if(why) { ctype = old; popup_message(why, NULL, draw_graph); return; }
    otop = 0;
    out_kind = O_GRESULT;
}

static int graph_calc_type(void)
{
    static int const reg_of[] = { REG_AXB, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
        REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC };
    int t = graphs[drawn].type;
    return t >= G_LINEAR ? C_REG0 + reg_of[t - G_LINEAR] : C_2VAR;
}

/* "... > Calculate Summary Stats": the OS's three small dots stand for Tools
   (popup_list has no such title, so it is drawn with the rows) */
static void summary_title(int i, int y, bool sel)
{
    (void)i; (void)y; (void)sel;
    for(int k = 0; k < 3; k++) pop_bar(70 + 4 * k, 53, 71 + 4 * k, 54, OS_BLACK);
    static uint32_t const gt[10] = { 0xc0000000, 0xe0000000, 0x70000000, 0x38000000,
        0x1c000000, 0x1c000000, 0x38000000, 0x70000000, 0xe0000000, 0xc0000000 };
    pop_bits(88, 49, gt, 10, 6, OS_BLACK);
    pop_text(101, 45, OSF_MENU, OS_BLACK, "Calculate Summary Stats");
}

static void result_tools(void)
{
    static char const *const t[3] = { "Calculate Summary Stats", "Save Function",
        "Save Residuals in List" };
    while(1) {
        int r = labels_menu("Tools", t, ctype >= C_REG0 ? 3 : 1, 1u, draw_text_results);
        if(r == 1) { st3_save_function(); return; }     /* ST3 */
        if(r != 0) return;
        popitem_t it[13];
        for(int i = 0; i < 13; i++) {
            it[i].label = calc_list[i + 1];
            it[i].value = NULL;
            it[i].flags = POP_CHECK_ANY | (i + 1 == ctype ? POP_CHECK : 0);
        }
        popup_art = summary_title;
        int q = menu("", it, 13, 0, draw_text_results);
        popup_art = NULL;
        if(q >= 0) { graph_results(q + 1); return; }
    }
}

static void graph_tools(void)
{
    int ty = graphs[drawn].type;
    static char const *const zooms[9] = { "Zoom Box", "Zoom In", "Zoom Out", "Zoom Square",
        "Zoom Integer", "Zoom Round", "Zoom Original", "Zoom In/Out Factors", "Zoom Previous" };
    static char const *const sketches[8] = { "Clear Screen", "Plot", "Line", "Circle",
        "Vertical Line", "Horizontal Line", "Pen", "Text" };
    static char const *const solves[1] = { "y-Cal" };
    static char const *const a[6] = { "Draw Function", "Trace", "Zoom", "View Window", "Sketch",
        "Graph Solve" };
    static char const *const p[4] = { "%/Data", "Save % in List", "Trace", "Sketch" };
    bool pie_graph = ty == G_PIE;
    bool fn = ty == G_SCATTER || ty == G_XYLINE || ty >= G_LINEAR;
    int first = fn || pie_graph ? 0 : 1;        /* where the menu starts in a[] */
    int at = 0;
    while(!go_home) {
        menu_at = at;
        int r;
        if(pie_graph) r = labels_menu("Tools", p, 4, 1u << 3, draw_graph);
        else r = labels_menu("Tools", a + first, fn ? 6 : 4,
                             fn ? (1u << 2) | (1u << 4) | (1u << 5) : (1u << 1) | (1u << 3),
                             draw_graph);
        if(r < 0) return;
        at = r;
        int item = pie_graph ? (r == 3 ? 4 : -1) : r + first;
        if(item == 2) {
            int q = labels_menu("Tools > Zoom", zooms, 9, 0, draw_graph);
            if(q < 0) continue;
            st3_zoom_item(q);
        }
        else if(item == 1) st3_trace();
        else if(item == 3) st3_view_window();
        else if(item == 4) {
            if(labels_menu("Tools > Sketch", sketches, 8, 0, draw_graph) < 0) continue;
        }
        else if(item == 5) {
            if(labels_menu("Tools > Graph Solve", solves, 1, 0, draw_graph) < 0) continue;
            st3_ycal();
        }
        return;
    }
}

static void out_tools(void)
{
    if(out_kind == O_GRESULT) { result_tools(); return; }
    if(out_kind == O_RGRAPH) { st3_rgraph_tools(); return; }
    if(out_kind == O_CALC) {
        static char const *const t[2] = { "Save Function", "Save Residuals in List" };
        if(os_extras) {     /* CG100+ (STW1): Comment after Casio's rows */
            static char const *const tc[3] = { "Save Function", "Save Residuals in List", "Comment" };
            int f = ctype >= C_REG0 ? 0 : 2, r = labels_menu("Tools", tc + f, 3 - f, 0, draw_text_results);
            if(r >= 0 && r + f == 0) st3_save_function();
            if(r >= 0 && r + f == 2)
                sn_comment(ctype, ctype == C_1VAR ? c1x : c2x, c2y, ctype == C_1VAR ? c1f : c2f, draw_text_results);
            return;
        }
        if(ctype >= C_REG0 && labels_menu("Tools", t, 2, 0, draw_text_results) == 0) st3_save_function();   /* ST3 */
        return;
    }
    if(out_kind == O_TEST || out_kind == O_INTERVAL) { st_result_tools(); return; }
    graph_tools();
}

//--- Settings -------------------------------------------------------------------------

/* The Fraction Result and FORMAT Key pictures */
static uint32_t const frac_art[16] = { 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000,
    0x3ffe0000, 0x00000000, 0xffff8000, 0xffff8000, 0x00000000, 0x3ffe0000, 0x3ffe0000, 0x30060000,
    0x30060000, 0x3ffe0000, 0x3ffe0000 };
static uint32_t const mixed_art[16] = { 0x000fff80, 0x000fff80, 0x000c0180, 0x000c0180, 0x000fff80,
    0xff8fff80, 0xff800000, 0xffbfffe0, 0xffbfffe0, 0xff800000, 0xff8fff80, 0x000fff80, 0x000c0180,
    0x000c0180, 0x000fff80, 0x000fff80 };
/* Sketch Line: the stroke inside its box, at (4, 3) of the 28 x 17 box */
static uint32_t const stroke_art[5][11] = {
    { 0x00000, 0x00060, 0x000c0, 0x00180, 0x00300, 0x00600, 0x00c00, 0x01800, 0x03000, 0x06000, 0x00000 },
    { 0x00000, 0x00060, 0x000e0, 0x001c0, 0x00380, 0x00700, 0x00e00, 0x01c00, 0x03800, 0x03000, 0x00000 },
    { 0x00000, 0x00060, 0x00000, 0x00180, 0x00000, 0x00600, 0x00000, 0x01800, 0x00000, 0x06000, 0x00000 },
    { 0x00000, 0x00000, 0x000c0, 0x000c0, 0x00000, 0x00600, 0x00600, 0x00000, 0x03000, 0x03000, 0x00000 },
    { 0x00000, 0x00020, 0x00040, 0x00080, 0x00100, 0x00200, 0x00400, 0x00800, 0x01000, 0x02000, 0x00000 } };

static void stroke_box(int x, int y, int k, bool sel)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    pop_swatch(x, y, sel ? OS_BLACK : OS_WHITE, fg);
    for(int j = 0; j < 11; j++)
        for(int i = 0; i < 20; i++)
            if((stroke_art[k][j] >> (19 - i)) & 1) pop_px(x + 4 + i, y + 3 + j, fg);
}

static int set_view, set_q1q3, set_grid = 2, set_axes = 2, set_plot = 4,
           set_sketch, set_complex, set_back;
static bool set_subname = true, set_coord = true, set_label = true, set_showeq = true,
            set_eng, set_numbers = true;

/* Rows of the main list: badges past E, and the two pictured values */
static void settings_rows(int i, int y, bool sel)
{
    if(i >= 15) badge_at(40, y - 2, i, sel);
    if(i == 10) pop_swatch(296, y, popup_colours[set_plot], sel ? OS_WHITE : OS_BLACK);
    if(i == 11) stroke_box(296, y, set_sketch, sel);
}

static char const *const *sketch_names;
static void sketch_rows(int i, int y, bool sel)
{
    stroke_box(85, y, i, sel);
    pop_text(119, y, OSF_MENU, sel ? OS_WHITE : OS_BLACK, sketch_names[i]);
}

static void fraction_rows(int i, int y, bool sel)
{
    pop_bits(86, y + 1, i ? mixed_art : frac_art, 16, i ? 27 : 17, sel ? OS_WHITE : OS_BLACK);
}

static void format_rows(int i, int y, bool sel)
{
    if(i) return;
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    pop_bits(86, y + 1, frac_art, 16, 17, fg);
    pop_text(104, y, OSF_MENU, fg, "\xe6\x4f");     /* pi, root, <-> */
    pop_text(115, y, OSF_MENU, fg, "\x86");
    pop_text(130, y, OSF_MENU, fg, "\xe6\x94");
    pop_text(150, y, OSF_MENU, fg, "Decimal");
}

/* A Settings submenu: n choices, a check on cur. Returns the one picked. */
static int choose(char const *title, char const *const *labels, int n, int cur,
                  void (*behind)(void))
{
    popitem_t o[8];
    for(int i = 0; i < n && i < 8; i++) {
        o[i].label = labels[i];
        o[i].value = NULL;
        o[i].flags = POP_CHECK_ANY | (i == cur ? POP_CHECK : 0);
    }
    int r = menu(title, o, n, 0, behind);
    return r;
}

static char const *const colour_labels[7] = { "\x03" "0Black", "\x03" "1Blue", "\x03" "2Red",
    "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };

static void settings_menu(void (*behind)(void))
{
    static char const *const angles[3] = { "Degree", "Radian", "Gradian" };
    static char const *const views[2] = { "Auto", "Manual" };
    static char const *const q13[2] = { "Standard", "OnData" };
    static char const *const files[6] = { "File1", "File2", "File3", "File4", "File5", "File6" };
    static char const *const grids[3] = { "On", "Off", "Line" };
    static char const *const axes[3] = { "On", "Off", "Scale" };
    static char const *const cplx[3] = { "Real", "a+b\x7f\x50", "r\x7f\x54\xe6\x47" };
    static char const *const backs[2] = { "None", "Open" };
    int sel = 0;
    while(1) {
        int ai = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_GRA ? 2 : 1;
#define TOG(on) NULL, (on) ? POP_TOGGLE_ON : POP_TOGGLE_OFF
        popitem_t const items[19] = {
            { "Angle", angles[ai], POP_CHEVRON },
            { "View Window", views[set_view], POP_CHEVRON },
            { "Q1Q3 Type", q13[set_q1q3], POP_CHEVRON },
            { "Sub Name", TOG(set_subname) },
            { "List File", files[vars_list_file], POP_CHEVRON },
            { "Coord", TOG(set_coord) },
            { "Grid", grids[set_grid], POP_CHEVRON },
            { "Axes", axes[set_axes], POP_CHEVRON },
            { "Label", TOG(set_label) },
            { "Show Equation", TOG(set_showeq) },
            { "Plot/Line Color", NULL, POP_CHEVRON },
            { "Sketch Line", NULL, POP_CHEVRON },
            { "Complex Mode", cplx[set_complex], POP_CHEVRON },
            { "Display", "Norm1", POP_CHEVRON },
            { "Fraction Result", "\x01", POP_CHEVRON },
            { "Background", backs[set_back], POP_CHEVRON },
            { "\xa9" "10\xe6\xe9 Key", "\xe6\xf4\xe6\xf5\xe6\xe8", POP_CHEVRON },
            { "Show Option Numbers", TOG(set_numbers) },
            { "FORMAT Key", "Toggle", POP_CHEVRON },
        };
#undef TOG
        popup_art = settings_rows;
        sel = menu("Settings", items, 19, sel, behind);
        popup_art = NULL;
        if(sel < 0) return;
        int c = -1;
        switch(sel) {
        case 0: {
            static int const code[3] = { ANGLE_DEG, ANGLE_RAD, ANGLE_GRA };
            c = choose("Settings > Angle", angles, 3, ai, behind);
            if(c >= 0) ev_angle = code[c];
            break;
        }
        case 1:
            c = choose("Settings > View Window", views, 2, set_view, behind);
            if(c >= 0) set_view = c;
            break;
        case 2:
            c = choose("Settings > Q1Q3 Type", q13, 2, set_q1q3, behind);
            if(c >= 0) sm_ondata = (set_q1q3 = c) == 1;
            break;
        case 3: set_subname = !set_subname; break;
        case 4:
            c = choose("Settings > List File", files, 6, vars_list_file, behind);
            if(c >= 0 && c != vars_list_file) { vars_list_file = c; lrow = ltop = 1; }
            break;
        case 5: set_coord = !set_coord; break;
        case 6:
            c = choose("Settings > Grid", grids, 3, set_grid, behind);
            if(c >= 0) grid_off = (set_grid = c) == 1;
            break;
        case 7:
            c = choose("Settings > Axes", axes, 3, set_axes, behind);
            if(c >= 0) set_axes = c;
            break;
        case 8: set_label = !set_label; break;
        case 9: set_showeq = !set_showeq; break;
        case 10:
            c = choose("Settings > Plot/Line Color", colour_labels, 7, set_plot, behind);
            if(c >= 0) set_plot = c;
            break;
        case 11: {
            static char const *const names[5] = { "Normal", "Thick", "Broken", "Dot", "Thin" };
            popitem_t it[5];
            for(int i = 0; i < 5; i++) {
                it[i].label = "";
                it[i].value = NULL;
                it[i].flags = POP_CHECK_ANY | (i == set_sketch ? POP_CHECK : 0);
            }
            sketch_names = names;
            popup_art = sketch_rows;
            c = menu("Settings > Sketch Line", it, 5, 0, behind);
            popup_art = NULL;
            if(c >= 0) set_sketch = c;
            break;
        }
        case 12:
            c = choose("Settings > Complex Mode", cplx, 3, set_complex, behind);
            if(c >= 0) set_complex = c;
            break;
        case 13: {
            popitem_t const o[4] = {
                { "Fix", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Sci", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Norm", "Norm1", POP_CHEVRON | POP_CHECK_ANY | POP_CHECK },
                { "Engineer Symbol", NULL, set_eng ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
            };
            menu("Settings > Display", o, 4, 0, behind);
            break;
        }
        case 14: {
            popitem_t const o[2] = { { "", NULL, POP_CHECK_ANY | POP_CHECK },
                                     { "", NULL, POP_CHECK_ANY } };
            popup_art = fraction_rows;
            menu("Settings > Fraction Result", o, 2, 0, behind);
            popup_art = NULL;
            break;
        }
        case 15:
            c = choose("Settings > Background", backs, 2, set_back, behind);
            if(c >= 0) set_back = c;
            break;
        case 16: {
            static char const *const o[3] = { "\xa9" "10\xe6\xe8 (Power)",
                "\xe6\xfb\xb5 (Sci Notation)", "\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)" };
            choose("Settings > \xa9" "10\xe6\xe9 Key", o, 3, 2, behind);
            break;
        }
        case 17: set_numbers = !set_numbers; break;
        case 18: {
            static char const *const o[2] = { "", "Format Menu" };
            popup_art = format_rows;
            choose("Settings > FORMAT Key", o, 2, 0, behind);
            popup_art = NULL;
            break;
        }
        }
        if(go_home) return;
    }
}

/* CATALOG: the OS's first menu; its sub-lists are not opened from here */
static void arrow_list(char const *title, char const *const *l, int n)
{
    popitem_t it[16];
    for(int i = 0; i < n && i < 16; i++) {
        it[i].label = l[i];
        it[i].value = NULL;
        it[i].flags = POP_CHEVRON;
    }
    menu(title, it, n, 0, draw_list);
}

static void catalog_menu(void)
{
    static char const *const l[15] = { "History (Pin \xe6\xea)", "Function Analysis",
        "Probability", "Numeric Calc", "Vector", "Matrix", "Complex Number", "Hyperbolic Calc",
        "Variable Data", "Unit Conversions", "Angle/Coord/Sexa", "Distribution", "Statistics",
        "Engineer Symbol", "All" };
    arrow_list("Catalog", l, 15);
}

//--- What stattests.c uses --------------------------------------------------------

int stat_pick(char const *title, char const *const *items, int n, int cur, unsigned sub, int sel,
              bool small)
{
    pick_style = small ? 2 : 1;
    return pick(title, items, n, cur, sub, sel, draw_form);
}

bool stat_list_no(int *l, char const *title, void (*behind)(void))
{
    lno_title = title;
    lno_behind = behind;
    bool ok = list_no(l, -1);
    lno_title = NULL;
    lno_behind = NULL;
    return ok;
}

void stat_pick_list(char const *title, int *l, bool one) { pick_list(title, l, one); }
void stat_colour_popup(int *colour) { colour_popup(colour); }
void stat_list_name(int l, char *out, int size) { list_name(l, out, size); }
void stat_fit_text(double v, int n, char *out, int size) { fit_text(v, n, out, size); }

void stat_results_clear(char const *title)
{
    nrl = 0;
    otop = 0;
    out_title = title;
}

void stat_line(char const *name, char sign, char const *val)
{
    if(!room()) return;
    snprintf(rl[nrl].name, sizeof rl[nrl].name, "%s", name);
    snprintf(rl[nrl].val, sizeof rl[nrl].val, "%s", val);
    rl[nrl].sign = sign;
    rl[nrl].isnum = false;
    nrl++;
}

void stat_note_value(double v)
{
    if(nrl) { rl[nrl - 1].isnum = true; rl[nrl - 1].num = v; }
}

int stat_line_count(void) { return nrl; }

bool stat_line_value(int i, double *v)
{
    if(i < 0 || i >= nrl || !rl[i].isnum) return false;
    *v = rl[i].num;
    return true;
}

int stat_gather(int xl, int yl, int fl, double **x, double **y, double **f, char const **why)
{
    *x = gx;
    *y = gy;
    *f = gf;
    return gather(xl, yl, fl, gx, gy, gf, why);
}

void stat_draw_results(void) { draw_text_results(); }

void stat_draw_blank(void)
{
    blank();
    status_bar();
}

/* "Results | Graph" with Graph lit: the strip's "Setup | Graph" with the first
   name written over */
void stat_tabs_test(int kind)
{
    if(!kind) { tabs(TB_RESULTS); return; }
    tabs(TB_PIE);
    bar(48, at_bottom(195), 168, at_bottom(214), OS_BLACK);
    put_text(108 - os_text_width(OSF_MENU, "Results") / 2, at_bottom(195), OSF_MENU, OS_WHITE,
             "Results");
}

void stat_tabs_table(bool graph) { tabs(graph ? TB_TEST_RESULTS : TB_RESULTS); }

/* 11 x 10 (measured) */
void stat_arrow(int x, int y, bool left)
{
    static uint16_t const art[10] = { 0x030, 0x038, 0x01c, 0x00e, 0x7ff, 0x7ff, 0x00e, 0x01c,
        0x038, 0x030 };
    for(int j = 0; j < 10; j++)
        for(int i = 0; i < 11; i++)
            if((art[j] >> (10 - i)) & 1) px(x + (left ? 10 - i : i), y + j, BLUE);
}

void stat_graph_text(int x, int y, char const *s, int align_right, int bottom)
{
    /* the axis digits (digits()), with a point and a minus sign */
    int w = 0;
    for(char const *p = s; *p; p++) w += *p == '.' ? 5 : *p == '-' ? 6 : 7;
    x = align_right ? x - w + 1 : x - (w + 1) / 2 + 1;
    for(char const *p = s; *p; p++) {
        if(y + 9 > bottom + 1) return;
        /* a 1 sits one column in, but not when it leads a longer number (measured) */
        if(*p >= '0' && *p <= '9') digit_art(x + (*p == '1' && (p > s || !p[1])), y, *p - '0');
        else {
            uint32_t r[9] = { 0 };
            if(*p == '.') r[7] = r[8] = 0x60000000u;
            else r[4] = 0xf8000000u;
            halo_art(x, y, r, 9, 8);
        }
        x += *p == '.' ? 5 : *p == '-' ? 6 : 7;
    }
}

void stat_axis_marks(int ax, int ay, int xx) { axis_marks(ax, ay, xx); }

/* black over a white halo (measured) */
void stat_value_text(int x, int y, char const *s)
{
    for(int i = -1; i <= 1; i++)
        for(int j = -1; j <= 1; j++) put_text(x + i, y + j, OSF_MENU, OS_WHITE, s);
    put_text(x, y, OSF_MENU, OS_BLACK, s);
}

//--- Keys ------------------------------------------------------------------------------

static void to_setup(void)
{
    screen = SC_SETUP;
    row = rtop = 0;
}

/* SHIFT and ALPHA before the first key of an entry: keypad_type keeps the
   state; another key that types nothing uses it up */
static bool modifier(int k)
{
    if(k != K_SHIFT && k != K_ALPHA && (!keypad_mod() || types_something(k))) return false;
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    keypad_type(&c, k);
    m2_free(e);
    return k == K_SHIFT || k == K_ALPHA;
}

static void key_list(int k)
{
    if(modifier(k)) return;
    int n = vars_list_len(lcol);
    if(k == K_UP) {
        if(lrow > -1) lrow--;
        else lrow = n + 1 <= LROWS ? n + 1 : LROWS;
    }
    if(k == K_DOWN) {
        if(lrow < 0) lrow++;
        else if(lrow == 0) lrow = 1;
        else if(lrow <= n && lrow < LROWS) lrow++;
        else lrow = -1;
    }
    if(k == K_LEFT && lcol > 0) lcol--;
    if(k == K_RIGHT && lcol < NLIST - 1) lcol++;
    n = vars_list_len(lcol);
    if((k == K_LEFT || k == K_RIGHT) && lrow > n + 1) lrow = n + 1;
    if(k == K_PGUP && lrow > 1) lrow = lrow > 4 ? lrow - 4 : 1;
    if(k == K_PGDOWN && lrow >= 1) lrow = lrow + 4 <= n + 1 ? lrow + 4 : n + 1;
    if(lrow > LROWS) lrow = LROWS;
    if(k == K_NEXTTAB) to_setup();
    if(k == K_TOOLS) list_tools();
    if(k == K_VARIABLE) {
        if(lrow >= 1) enter_cell(FIRST_VARIABLE);
        else if(lrow == 0) enter_sub(k);
        else {              /* on a list's name there is nowhere to put it */
            expr_t *e = m2_new(NULL, 0, false);
            cursor_t c = { e, 0 };
            variables(&c, draw_list);
            m2_free(e);
        }
    }
    if(k == K_CATALOG) catalog_menu();
    if(k == K_DEL) list_delete_value();
    if(k == K_AC) delete_all_lists();
    if(k == K_EXE || k == K_OK) {
        if(lrow >= 1) enter_cell(lrow <= n ? -1 : -2);
        else if(lrow == 0) to_setup();          /* measured */
    }
    else if(types_something(k)) {
        if(lrow == 0) enter_sub(k);
        else enter_cell(k);
    }
}

static void key_form(int k)
{
    if(modifier(k)) return;
    int kind[20], n = form_lines(kind) + 1;     /* with the title */
    if(k == K_BACK) {
        if(screen == SC_SUB) { screen = SC_SETUP; row = gsel + 1; }
        else screen = SC_LIST;
        return;
    }
    if(k == K_PREVTAB) { screen = SC_LIST; return; }
    if(k == K_NEXTTAB) { execute(); return; }
    if(k == K_UP) row = (row + n - 1) % n;
    if(k == K_DOWN) row = (row + 1) % n;
    if(k == K_PGUP) row = row > 5 ? row - 5 : 0;
    if(k == K_PGDOWN) row = row + 5 < n ? row + 5 : n - 1;
    if(k == K_TOOLS) {
        if(screen == SC_SUB || stype == ST_GRAPH || stype == ST_INTERVAL) return;
        /* CG100+ (STW1): Which Test?; (UX6) Binomial Test: CG100+'s own test, here so it is not
           only row 6 of Casio's list, under ANOVA (Casio's rows keep their numbers) */
        static char const *const t[3] = { "Input Descriptions", "Which Test?", "Binomial Test" };
        if(os_extras && stype == ST_CALC) {
            /* HOMES4: Linearise a Model (x_eqx.c) */
            static char const *const tc[2] = { "Input Descriptions", "Linearise a Model" };
            if(labels_menu("Tools", tc, 2, 0, draw_form) == 1 && xq_linmodel(draw_form)) go_home = true;
            return;
        }
        int r = labels_menu("Tools", t, os_extras && stype == ST_TEST ? 3 : 1, 0, draw_form);
        if(r == 1) sn_which_test(draw_form);
        if(r == 2) { st_test = SK_BINOM; row = 2; rtop = 0; }
        return;
    }
    bool go = (k == K_OK || k == K_EXE || k == K_RIGHT);
    if(row == 0) {
        if(!go) return;
        if(screen == SC_SUB) {
            int r = pick(gsel == 0 ? "Graph1:" : gsel == 1 ? "Graph2:" : "Graph3:", graph_long,
                         G_COUNT, graphs[gsel].type, 0, 0, draw_form);
            if(r >= 0) graphs[gsel].type = r;
        }
        else select_type();
        return;
    }
    int f = kind[row - 1];
    if(form_value(f)) {
        if(go || types_something(k) || (cg_form() && field_starts(k))) {
            int move = edit_value(f, go ? -1 : k);
            if(move > 0 && row < n - 1) row++;
            if(move < 0 && row > 0) row--;
        }
        return;
    }
    if(!go) return;
    if(f >= ST_FIELD) {
        if(f == ST_FIELD + '=') st_choose(stype == ST_INTERVAL);
        else st_open(f, stype == ST_INTERVAL);
        return;
    }
    graph_t *g = &graphs[gsel];
    switch(f) {
    case F_CTYPE: {
        int r = pick("Select Type of Statistics:", calc_list, C_COUNT, ctype, 0, 0, draw_form);
        if(r >= 0) ctype = r;
        break;
    }
    case F_G1: case F_G2: case F_G3:
        gsel = f - F_G1;
        screen = SC_SUB;
        row = rtop = 0;
        break;
    case F_TTYPE: st_choose(false); break;
    case F_MU: {
        static char tb[3][40];      /* UX6: "p>0.7", with the form's p; named by the question's word */
        static char const *const said[3] = { "changed", "decreased", "increased" };
        char pv[24];
        fit_text(bin_p, 10, pv, sizeof pv);
        for(int i = 0; i < 3; i++) snprintf(tb[i], sizeof tb[i], "%s (p%s%s)", said[i], i == 0 ? "\x11" : i == 1 ? "<" : ">", pv);
        char const *const tp[3] = { tb[0], tb[1], tb[2] };
        int r = pick("H1:", tp, 3, tdata_tail, 0, tdata_tail, draw_form);
        if(r >= 0) tdata_tail = r;
        break;
    }
    case F_XL1: pick_list("1Var XList:", &c1x, false); break;
    case F_FR1: pick_list("1Var Freq:", &c1f, true); break;
    case F_XL2: pick_list("2Var XList:", &c2x, false); break;
    case F_YL2: pick_list("2Var YList:", &c2y, false); break;
    case F_FR2: pick_list("2Var Freq:", &c2f, true); break;
    case F_GX: pick_list("XList:", &g->x, false); break;
    case F_GY: pick_list("YList:", &g->y, false); break;
    case F_GF: pick_list("Frequency:", &g->f, true); break;
    case F_MARK: {
        static char const *const t[3] = { "Square", "Cross", "Plus" };
        int r = pick("Mark Type:", t, 3, g->mark, 0, g->mark, draw_form);
        if(r >= 0) g->mark = r;
        break;
    }
    case F_GCOL: case F_AREA: case F_A1: colour_popup(&g->colour); break;
    case F_PDATA: case F_D1: pick_list(f == F_D1 ? "Data1:" : "Data:", &g->x, false); break;
    case F_EXEC: if(k != K_RIGHT) execute(); break;
    }
}

static void key_out(int k)
{
    if(out_kind == O_TGRAPH) {
        if(!st_graph_key(k)) out_kind = O_TEST;
        return;
    }
    if(out_kind == O_TEST && k == K_NEXTTAB && st_has_graph()) {
        st_graph_open();
        out_kind = O_TGRAPH;
        return;
    }
    if((out_kind == O_TEST || out_kind == O_INTERVAL) && st_view == SV_TABLE
       && (k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT)) {
        st_table_key(k);
        return;
    }
    /* (measured: BACK leaves this tab as it is) */
    if(out_kind == O_RGRAPH) { st3_rgraph_key(k); return; }
    if(out_kind == O_GRESULT && k == K_NEXTTAB) { st3_open_rgraph(); return; }
    if(out_kind == O_GRESULT && (k == K_PREVTAB || k == K_NEXTTAB)) {
        out_kind = O_GRAPH;
        return;
    }
    if(out_kind == O_GRESULT && k == K_BACK) return;
    if(out_kind == O_GRAPH && k == K_NEXTTAB && graph_tabs() == TB_GRAPH_MORE) {
        graph_results(graph_calc_type());
        st3_pick_calc();        /* ST3: "Select Type of Statistics" over it (measured) */
        return;
    }
    if(k == K_BACK || k == K_PREVTAB) { screen = SC_SETUP; if(gsel >= 0) rtop = 0; return; }
    if(k == K_TOOLS) { out_tools(); return; }
    if(out_kind == O_GRAPH) { st3_graph_key(k); return; }
    if(k == K_UP && otop > 0) otop--;
    if(k == K_DOWN && otop + 6 < nrl) otop++;
    if(k == K_PGUP) otop = otop > 6 ? otop - 6 : 0;
    if(k == K_PGDOWN) otop = otop + 12 < nrl ? otop + 6 : nrl > 6 ? nrl - 6 : 0;
}

static void stat_pack(void), stat_unpack(void);     /* SAVE1: at the end of this file */

static bool stat_inited;

os_next_t stat_run(void)
{
    if(!stat_inited) { stat_inited = true; lrow = 1; ltop = 1; stat_unpack(); }
    vars_app_hook(stat_pack);
    work_arrays();      /* before any gather(gx, ...) */
    /* another app may have shortened the list under the cursor */
    if(lrow > vars_list_len(lcol) + 1) {
        lrow = vars_list_len(lcol) + 1;
        ltop = 1;
    }
    key_wait_release();
    while(1) {
        if(screen == SC_LIST) draw_list();
        else if(screen == SC_OUT) draw_out();
        else draw_form();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_SETTINGS)
            settings_menu(screen == SC_LIST ? draw_list : screen == SC_OUT ? draw_out : draw_form);
        else if(screen == SC_LIST) key_list(k);
        else if(screen == SC_OUT) key_out(k);
        else key_form(k);
        if(go_home) { go_home = false; return GO_HOME; }
    }
}

/* UX6: Distribution > Binomial > Tools > Hypothesis Test. This app's Binomial Test form
   with x, n and p put in and the H1 line lit; Execute, Results and Tools work as in
   Statistics, and BACK on the form comes back. tail: 0 p not equal, 1 p<, 2 p>, -1 as it
   was. Statistics' own screen is put back afterwards (a results tab as its form, the
   lines being the test's now). True when HOME was pressed. */
bool stat_binom_from(double x, double n, double p, int tail)
{
    if(!stat_inited) { stat_inited = true; lrow = 1; ltop = 1; stat_unpack(); }
    work_arrays();
    int s_screen = screen, s_stype = stype, s_test = st_test, s_row = row, s_rtop = rtop;
    stype = ST_TEST;
    st_test = SK_BINOM;
    bin_x = x; bin_n = n; bin_p = p;
    if(tail >= 0 && tail <= 2) tdata_tail = tail;
    screen = SC_SETUP;
    row = 2;                    /* the title, Binomial Test, then H1 */
    rtop = 0;
    bool home = false;
    key_wait_release();
    while(screen != SC_LIST) {
        if(screen == SC_OUT) draw_out();
        else draw_form();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { home = true; break; }
        if(k == K_SETTINGS) settings_menu(screen == SC_OUT ? draw_out : draw_form);
        else if(screen == SC_OUT) key_out(k);
        else key_form(k);
        if(go_home) { go_home = false; home = true; break; }
    }
    screen = s_screen == SC_OUT ? SC_SETUP : s_screen;
    stype = s_stype; st_test = s_test; row = s_row; rtop = s_rtop;
    return home;
}

//--- SAVE1: Statistics' state in CG100P.VAR ---------------------------------------------
/* The lists are shared variables (vars.c). Kept here: the List Editor's cell
   and colours, the setup forms (Calculate's lists, the three graphs, the
   histogram, CG100+'s binomial test and Level) and the tab; the test and
   interval forms are stattests.c's own record. A results screen comes back
   as its setup form. */
void stattests_pack(void);
void stattests_unpack(void);
#define STAT_STATE 1

static void stat_pack(void)
{
    vpack_t w;
    vp_begin(&w, STAT_STATE);
    for(int i = 0; i < NLIST; i++) vp_u8(&w, list_colour[i]);
    vp_u8(&w, screen == SC_OUT ? SC_SETUP : screen);
    vp_i32(&w, lcol); vp_i32(&w, lrow); vp_i32(&w, ltop); vp_i32(&w, lleft);
    vp_u8(&w, stype); vp_i32(&w, row); vp_i32(&w, rtop); vp_u8(&w, gsel);
    vp_i32(&w, ctype); vp_i32(&w, c1x); vp_i32(&w, c1f); vp_i32(&w, c2x); vp_i32(&w, c2y); vp_i32(&w, c2f);
    for(int g = 0; g < 3; g++) {
        graph_t const *x = &graphs[g];
        vp_i32(&w, x->type); vp_i32(&w, x->x); vp_i32(&w, x->y); vp_i32(&w, x->f); vp_i32(&w, x->mark); vp_i32(&w, x->colour);
    }
    vp_d(&w, hist_start); vp_d(&w, hist_width);
    vp_d(&w, bin_x); vp_d(&w, bin_n); vp_d(&w, bin_p); vp_d(&w, tlevel); vp_u8(&w, tdata_tail);
    vp_end(&w, VA_APP_STAT);
    stattests_pack();
    stat_vars_pack();       /* ST3 */
}

static bool in_range(int v, int lo, int hi) { return v >= lo && v <= hi; }

static void stat_unpack(void)
{
    stattests_unpack();
    vread_t r;
    if(!vr_begin(&r, VA_APP_STAT, STAT_STATE)) return;
    int lc[NLIST];
    bool ok = true;
    for(int i = 0; i < NLIST; i++) { lc[i] = vr_u8(&r); ok = ok && lc[i] < 16; }
    int sc = vr_u8(&r), a = vr_i32(&r), b = vr_i32(&r), c = vr_i32(&r), d = vr_i32(&r);
    int sty = vr_u8(&r), rw = vr_i32(&r), rt = vr_i32(&r), gs = vr_u8(&r);
    int ct = vr_i32(&r), x1 = vr_i32(&r), f1 = vr_i32(&r), x2 = vr_i32(&r), y2 = vr_i32(&r), f2 = vr_i32(&r);
    graph_t g[3];
    for(int i = 0; i < 3; i++) {
        g[i].type = vr_i32(&r); g[i].x = vr_i32(&r); g[i].y = vr_i32(&r); g[i].f = vr_i32(&r);
        g[i].mark = vr_i32(&r); g[i].colour = vr_i32(&r);
        ok = ok && in_range(g[i].type, 0, G_COUNT - 1) && in_range(g[i].x, 0, NLIST - 1) && in_range(g[i].y, 0, NLIST - 1)
                && in_range(g[i].f, -1, NLIST - 1) && in_range(g[i].mark, 0, 15) && in_range(g[i].colour, 0, 15);
    }
    double hs = vr_d(&r), hw = vr_d(&r), bx = vr_d(&r), bn = vr_d(&r), bp = vr_d(&r), tl = vr_d(&r);
    int tt = vr_u8(&r);
    ok = ok && vr_done(&r) && sc <= SC_SUB && in_range(a, 0, NLIST - 1) && in_range(b, -1, VARS_LIST_MAX + 1)
         && in_range(c, -1, VARS_LIST_MAX + 1) && in_range(d, 0, NLIST - 1) && sty <= ST_INTERVAL
         && in_range(rw, 0, 40) && in_range(rt, 0, rw) && gs < 3 && in_range(ct, 0, C_COUNT - 1)
         && in_range(x1, 0, NLIST - 1) && in_range(f1, -1, NLIST - 1) && in_range(x2, 0, NLIST - 1)
         && in_range(y2, 0, NLIST - 1) && in_range(f2, -1, NLIST - 1) && hw > 0 && tl > 0 && tl < 1 && tt <= 2;
    if(!ok) return;
    memcpy(list_colour, lc, sizeof list_colour);
    screen = sc; lcol = a; lrow = b; ltop = c; lleft = d;
    stype = sty; row = rw; rtop = rt; gsel = gs;
    ctype = ct; c1x = x1; c1f = f1; c2x = x2; c2y = y2; c2f = f2;
    memcpy(graphs, g, sizeof graphs);
    hist_start = hs; hist_width = hw;
    bin_x = bx; bin_n = bn; bin_p = bp; tlevel = tl; tdata_tail = tt;
}


//--- ST3: Trace, y-Cal, pan, zoom and the View Window on a statistics graph ------------
/* Measured on OS 02.20 (emulator, 2 Dec 2026; List1 = 1..8, List2 = 2 4 5 4 5 7
   8 9): Trace and y-Cal draw the graph without the tab bar, to the bottom;
   "StatGraph1" at (0, 24) in the graph's colour (black for a box plot or a
   histogram), the 19 x 19 magenta pointer (Graph&Table's) on the point,
   X= at (0, 198) and Y= at (192, 198). Scatter / xyLine: LEFT / RIGHT from
   point to point in list order, stopping at the ends; a regression curve:
   from the middle column (x = 4.5) in steps of 3 columns; a box plot: minX,
   Q1, Med, Q3, maxX on the box's middle row; a histogram: each class, X= its
   start and f= its frequency, the pointer on the middle of its top. UP / DOWN
   go to the next graph drawn. BACK leaves with the tab bar still away (the
   status bar's chevron and the corner mark, Graph&Table's). Cursor keys on
   the graph pan by 36 pixels; + and - zoom by 2 about the middle (column
   192, row 120). */
static uint16_t *st3_kept;      /* the graph's picture while Trace or y-Cal runs */
static gwin_t st3_prev;
static bool st3_prev_custom;
static double st3_vman[6] = { -6.3, 6.3, 1, -3.1, 3.1, 1 };    /* Settings > View Window: Manual */

static void st3_reset(void)
{
    st3_full = st3_vcustom = false;
    st3_xscl = st3_yscl = 0;
}

static void st3_view_apply(void)
{
    if(st3_vcustom) { win = st3_view; return; }
    if(set_view != 1) return;
    /* Manual: the View Window's own values (as Graph&Table maps them: x from
       column 3 over 378 columns, y over the plot's rows) */
    int bottom = st3_full ? 213 : 191;
    if(!(st3_vman[1] > st3_vman[0]) || !(st3_vman[4] > st3_vman[3])) return;
    win.xmin = st3_vman[0];
    win.xs = 378 / (st3_vman[1] - st3_vman[0]);
    win.y0 = st3_vman[3];
    win.row0 = bottom;
    win.ys = (bottom - 27) / (st3_vman[4] - st3_vman[3]);
    st3_xscl = st3_vman[2];
    st3_yscl = st3_vman[5];
}

/* the window as it is now drawn, to change */
static void st3_take(void)
{
    if(!st3_vcustom) { st3_view = win; st3_vcustom = true; }
}

static void st3_zoom_by(double f)
{
    st3_prev = st3_vcustom ? st3_view : win;
    st3_prev_custom = st3_vcustom;
    st3_take();
    gwin_t *w = &st3_view;
    double rc = st3_full ? 120.5 : 109;    /* measured: + about row 120.5 */
    double xc = w->xmin + 189 / w->xs, yc = w->y0 + (w->row0 - rc) / w->ys;
    w->xs *= f;
    w->ys *= f;
    w->xmin = xc - 189 / w->xs;
    w->y0 = yc - (w->row0 - rc) / w->ys;
    st3_full = true;
}

/* Tools > Zoom: Box, In, Out, Square, Integer, Round, Original, In/Out Factors, Previous */
static void st3_zoom_box(void), st3_zoom_center(bool in), st3_behind(void);
void gt_zoom_factors(void (*under)(void));
void gt_status_prompt(char const *text);
extern double gt_zfx, gt_zfy;
static void st3_zoom_item(int q)
{
    if(q == 1 || q == 2) st3_zoom_center(q == 1);      /* APPS1: a centre picked first (measured) */
    else if(q == 7) { popup_whole_frame = true; gt_zoom_factors(st3_behind); popup_whole_frame = false; }
    else if(q == 3 || q == 4 || q == 5) {
        st3_zoom_by(1);
        gwin_t *w = &st3_view;
        double xc = w->xmin + 189 / w->xs, rc = st3_full ? 120.5 : 109, yc = w->y0 + (w->row0 - rc) / w->ys;
        if(q == 3) w->ys = w->xs;                                   /* Square: a unit as tall as wide */
        if(q == 4) w->xs = w->ys = 1;                               /* Integer: a unit a dot */
        if(q == 5) {                                                /* Round: the dot value rounded */
            double d = 1 / w->xs, p = pow(10, floor(log10(d)));
            w->xs = 1 / (round(d / p) * p);
        }
        w->xmin = xc - 189 / w->xs;
        w->y0 = yc - (w->row0 - rc) / w->ys;
    }
    else if(q == 0) st3_zoom_box();
    else if(q == 6) { st3_prev = win; st3_prev_custom = st3_vcustom; st3_vcustom = false; }
    else if(q == 8) {
        gwin_t w = st3_vcustom ? st3_view : win;
        bool c = st3_vcustom;
        st3_view = st3_prev;
        st3_vcustom = st3_prev_custom;
        st3_prev = w;
        st3_prev_custom = c;
    }
}

/* the cursor keys and + / - on the drawn graph */
static void st3_graph_key(int k)
{
    if(graphs[drawn].type == G_PIE || graphs[drawn].type == G_BAR) return;
    if(k == K_PLUS) { st3_zoom_by(2); return; }
    if(k == K_MINUS) { st3_zoom_by(0.5); return; }
    if(k != K_LEFT && k != K_RIGHT && k != K_UP && k != K_DOWN) return;
    st3_take();
    if(k == K_RIGHT) st3_view.xmin += 36 / st3_view.xs;
    if(k == K_LEFT) st3_view.xmin -= 36 / st3_view.xs;
    if(k == K_UP) st3_view.y0 += 36 / st3_view.ys;
    if(k == K_DOWN) st3_view.y0 -= 36 / st3_view.ys;
    st3_full = true;
}

/* Tools > View Window: Graph&Table's form on this graph's window (Graph&Table's
   own window is put back after) */
static void st3_behind(void) { st3_bare = false; draw_graph(); }
static void st3_view_window(void)
{
    double keep[6] = { gt_xmin, gt_xmax, gt_xscl, gt_ymin, gt_ymax, gt_yscl };
    gwin_t w = win;
    int bottom = st3_full ? 213 : 191;
    gt_xmin = w.xmin;
    gt_xmax = w.xmin + 378 / w.xs;
    gt_xscl = st3_xscl > 0 ? st3_xscl : tick_step(w.xs);
    gt_ymax = w.y0 + (w.row0 - 27) / w.ys;
    gt_ymin = w.y0 + (w.row0 - bottom) / w.ys;
    gt_yscl = st3_yscl > 0 ? st3_yscl : tick_step(w.ys);
    double was[6] = { gt_xmin, gt_xmax, gt_xscl, gt_ymin, gt_ymax, gt_yscl };
    gt_view_window(st3_behind, false);
    double now[6] = { gt_xmin, gt_xmax, gt_xscl, gt_ymin, gt_ymax, gt_yscl };
    if(memcmp(was, now, sizeof was) && gt_xmax > gt_xmin && gt_ymax > gt_ymin) {
        st3_prev = w;
        st3_prev_custom = st3_vcustom;
        st3_view.xmin = gt_xmin;
        st3_view.xs = 378 / (gt_xmax - gt_xmin);
        st3_view.y0 = gt_ymin;
        st3_view.row0 = bottom;
        st3_view.ys = (bottom - 27) / (gt_ymax - gt_ymin);
        st3_vcustom = true;
        st3_xscl = gt_xscl;
        st3_yscl = gt_yscl;
        memcpy(st3_vman, now, sizeof now);
    }
    gt_xmin = keep[0]; gt_xmax = keep[1]; gt_xscl = keep[2];
    gt_ymin = keep[3]; gt_ymax = keep[4]; gt_yscl = keep[5];
}

/* What Trace stands on: graph g's data (gx, gy, gf), its fit and its classes */
static struct { int g, n, i, col, nc; sm_reg_t r; int ty; double cnt[64]; } st3t;
static bool st3_load(int g);

/* The picture under the pointer: drawn once, then copied back on each key */
static void st3_picture(void)
{
    if(st3_kept && !OS_SLOW) {
        memcpy(gint_vram, st3_kept, sizeof(uint16_t) * DWIDTH * DHEIGHT);
        COST_ADD(COST_COPY, DWIDTH * DHEIGHT);
        return;
    }
    st3_full = st3_bare = true;
    draw_graph();
    st3_bare = false;
    st3_load(st3t.g);       /* the plot used gx, gy, gf for every graph */
    if(OS_SLOW) return;
    if(!st3_kept) st3_kept = malloc(sizeof(uint16_t) * DWIDTH * DHEIGHT);
    if(!st3_kept) return;
    memcpy(st3_kept, gint_vram, sizeof(uint16_t) * DWIDTH * DHEIGHT);
    COST_ADD(COST_COPY, DWIDTH * DHEIGHT);
}
static void st3_drop_picture(void) { free(st3_kept); st3_kept = NULL; }

static bool st3_traceable(int t)
{
    return t == G_SCATTER || t == G_XYLINE || t == G_BOX || t == G_HIST || t == G_BROKEN || t >= G_LINEAR;
}

static bool st3_load(int g)
{
    graph_t const *p = &graphs[g];
    char const *why = NULL;
    int t = p->type;
    st3t.g = g;
    st3t.n = gather(p->x, graph_two(t) ? p->y : -1, p->f, gx, gy, gf, &why);
    if(!st3t.n) return false;
    if(t >= G_LINEAR) {
        static int const kind[] = { REG_AXB, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
            REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC };
        st3t.ty = kind[t - G_LINEAR];
        if(!sm_regress(st3t.ty, st3t.n, gx, gy, gf, &st3t.r)) return false;
    }
    if(t == G_BOX && !sm_one(gx, gf, st3t.n, &one)) return false;
    if(t == G_HIST || t == G_BROKEN) {
        st3t.nc = 0;
        memset(st3t.cnt, 0, sizeof st3t.cnt);
        for(int i = 0; i < st3t.n; i++) {
            int k = (int)floor((gx[i] - hist_start) / hist_width + 1e-9);
            if(k < 0 || k >= 63) continue;
            st3t.cnt[k] += gf[i];
            if(k + 1 > st3t.nc) st3t.nc = k + 1;
        }
        if(!st3t.nc) return false;
    }
    return true;
}

static double st3_curve_x(int col) { return win.xmin + (col - GDX - 3) / win.xs; }

static void st3_label(int g, uint16_t c)
{
    char t[16];
    snprintf(t, sizeof t, "StatGraph%d", g + 1);
    gt_readout(0, 24, c, t);
}

static void st3_xy(double x, double y, uint16_t c, char const *yname)
{
    char v[24], t[40];
    ev_num_text(x, 10, NEG, v, sizeof v);
    snprintf(t, sizeof t, "X=%s", v);
    gt_readout(0, at_bottom(198), c, t);
    ev_num_text(y, 10, NEG, v, sizeof v);
    snprintf(t, sizeof t, "%s=%s", yname, v);
    gt_readout(at_mid_x(192), at_bottom(198), c, t);
}

/* Graph&Table's pointer; inside it the OS paints 0xffdf, not white (measured) */
static void st3_point(int cx, int cy)
{
    if(!(cx >= 3 && cx <= PX1 && cy >= 27 && cy <= PY1)) return;
    uint16_t keep[19][19];
    for(int r = 0; r < 19; r++)
        for(int c = 0; c < 19; c++) {
            int x = cx - 9 + c, y = cy - 9 + r;
            if(x < 0 || x >= FR_W || y < 0 || y >= FR_H) continue;
            uint16_t *p = &gint_vram[DWIDTH * (FR_Y + y) + FR_X + x];
            keep[r][c] = *p;
            *p = 0x0001;
        }
    gt_pointer(cx, cy, 0xf81f);
    for(int r = 0; r < 19; r++)
        for(int c = 0; c < 19; c++) {
            int x = cx - 9 + c, y = cy - 9 + r;
            if(x < 0 || x >= FR_W || y < 0 || y >= FR_H) continue;
            uint16_t *p = &gint_vram[DWIDTH * (FR_Y + y) + FR_X + x];
            if(*p == 0x0001) *p = keep[r][c];
            else if(*p == OS_WHITE) *p = 0xffdf;
        }
}

static void st3_trace_screen(void)
{
    st3_picture();
    graph_t const *p = &graphs[st3t.g];
    int t = p->type;
    bool black = t == G_BOX || t == G_HIST || t == G_BROKEN;
    uint16_t c = black ? OS_BLACK : popup_colours[p->colour];
    st3_label(st3t.g, c);
    if(t == G_SCATTER || t == G_XYLINE) {
        int i = st3t.i;
        st3_point(gcol(gx[i]), grow(gy[i]));
        st3_xy(gx[i], gy[i], c, "Y");
    }
    else if(t >= G_LINEAR) {
        double x = st3_curve_x(st3t.col), y = sm_eval(st3t.ty, &st3t.r, x);
        if(fabs(x) < 1e-12 / win.xs) x = 0;
        if(isfinite(y)) {
            st3_point(st3t.col, grow(y));
            st3_xy(x, y, c, "Y");
        }
    }
    else if(t == G_BOX) {
        static char const *const names[5] = { "minX", "Q1", "Med", "Q3", "maxX" };
        double v[5] = { one.min, one.q1, one.med, one.q3, one.max };
        int i = st3t.i;
        st3_point(gcol(v[i]), 69 + GDY);
        char s[24], tx[32];
        ev_num_text(v[i], 10, NEG, s, sizeof s);
        gt_readout(0, at_bottom(198), c, names[i]);
        gt_readout(60, at_bottom(198), c, "=");     /* measured: "=" at 60, the value from 62 + its width */
        gt_readout(62 + os_text_width(OSF_MENU, "="), at_bottom(198), c, s);
        (void)tx;
    }
    else {
        int i = st3t.i;
        double x0 = hist_start + i * hist_width;
        st3_point(gcol(x0 + hist_width / 2), grow(st3t.cnt[i]));
        st3_xy(x0, st3t.cnt[i], c, "f");
    }
}

static int st3_last(void)
{
    int t = graphs[st3t.g].type;
    if(t == G_SCATTER || t == G_XYLINE) return st3t.n - 1;
    if(t == G_BOX) return 4;
    if(t == G_HIST || t == G_BROKEN) return st3t.nc - 1;
    return 0;
}

static bool st3_start(int g)
{
    if(!st3_traceable(graphs[g].type) || !st3_load(g)) return false;
    st3t.i = 0;
    st3t.col = 192 + GDX;
    return true;
}

static void st3_trace(void)
{
    st3_drop_picture();
    int g = drawn;
    while(g < 3 && !st3_start(g)) g++;
    if(g >= 3) return;
    key_wait_release();
    while(1) {
        st3_trace_screen();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_AC || k == K_EXE || k == K_HOME) break;
        int t = graphs[st3t.g].type;
        if(k == K_LEFT || k == K_RIGHT) {
            if(t >= G_LINEAR) {
                st3t.col += k == K_RIGHT ? 3 : -3;
                if(st3t.col < 3) st3t.col += 3;
                if(st3t.col > PX1) st3t.col -= 3;
            }
            else {
                st3t.i += k == K_RIGHT ? 1 : -1;
                if(st3t.i < 0) st3t.i = 0;
                if(st3t.i > st3_last()) st3t.i = st3_last();
            }
        }
        if(k == K_UP || k == K_DOWN) {
            int from = st3t.g;
            bool moved = false;
            for(int s = 1; s < 3 && !moved; s++) {
                int h = (from + (k == K_DOWN ? s : 3 - s)) % 3;
                moved = graphs[h].type != G_NONE && st3_start(h);
            }
            if(!moved) { int i = st3t.i, col = st3t.col; st3_start(from); st3t.i = i; st3t.col = col; }
        }
    }
    st3_drop_picture();
    st3_full = true;
}

/* APPS1: Tools > Zoom on a statistics graph (emulator, 9 Dec 2026), as Graph&Table's, over the
   whole plot: a prompt on the status line, the pointer from the middle (column 192, row 120;
   a value is read at the row's middle), 3 dots a key, X= and Y= in black, the zoom's word
   (BOX, IN, OUT) above them on the right. Box: "Select range start point", OK, "Select range
   end point" with the box drawn from the first corner (magenta, 3 dots thick), OK zooms to it,
   the grid keeping its spacing. In / Out: "Select center position", OK: the window centred
   there, scaled by the Zoom In/Out Factors (Graph&Table's, 2 and 2 at first). */
static bool st3_pick(char const *status, char const *what, bool box, int c0, int r0, int *pcol, int *prow,
                     double *px, double *py)
{
    int col = *pcol, row = *prow;
    key_wait_release();
    while(1) {
        st3_picture();
        double x = st3_curve_x(col), y = win.y0 + (win.row0 + GDY - row - 0.5) / win.ys;
        if(fabs(x) < 1e-12 / win.xs) x = 0;
        if(fabs(y) < 1e-12 / win.ys) y = 0;
        gt_status_prompt(status);
        if(box) {
            int xa = c0 < col ? c0 : col, xb = c0 < col ? col : c0, ya = r0 < row ? r0 : row, yb = r0 < row ? row : r0;
            for(int i = xa - 1; i <= xb + 1; i++) for(int d = -1; d <= 1; d++) { gpx(i, ya + d, 0xf81f); gpx(i, yb + d, 0xf81f); }
            for(int i = ya - 1; i <= yb + 1; i++) for(int d = -1; d <= 1; d++) { gpx(xa + d, i, 0xf81f); gpx(xb + d, i, 0xf81f); }
        }
        st3_point(col, row);
        st3_xy(x, y, OS_BLACK, "Y");
        gt_readout(at_right(379) - os_text_width(OSF_MENU, what), at_bottom(174), OS_BLACK, what);
        dupdate();
        int k = key_wait();
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_AC || k == K_HOME) return false;
        if(k == K_OK || k == K_EXE) { *pcol = col; *prow = row; *px = x; *py = y; return true; }
        if(k == K_RIGHT) col += 3;
        if(k == K_LEFT) col -= 3;
        if(k == K_UP) row -= 3;
        if(k == K_DOWN) row += 3;
        if(col < 3) col = 3;
        if(col > PX1) col = PX1;
        if(row < 27) row = 27;
        if(row > PY1) row = PY1;
    }
}

static void st3_zoom_box(void)
{
    st3_drop_picture();
    int col = 192 + GDX, row = 120 + GDY;
    double x0, y0, x, y;
    if(st3_pick("Select range start point", "BOX", false, 0, 0, &col, &row, &x0, &y0)) {
        int c0 = col, r0 = row;
        while(st3_pick("Select range end point", "BOX", true, c0, r0, &col, &row, &x, &y)) {
            if(x == x0 || y == y0) continue;
            st3_prev = st3_vcustom ? st3_view : win;
            st3_prev_custom = st3_vcustom;
            if(!(st3_xscl > 0)) st3_xscl = tick_step(win.xs);
            if(!(st3_yscl > 0)) st3_yscl = tick_step(win.ys);
            st3_view.xmin = x < x0 ? x : x0;
            st3_view.xs = 378 / fabs(x - x0);
            st3_view.y0 = y < y0 ? y : y0;
            st3_view.row0 = 213.5;      /* (so a row's middle reads as the OS's window does: measured) */
            st3_view.ys = (213 - 27) / fabs(y - y0);
            st3_vcustom = true;
            break;
        }
    }
    st3_drop_picture();
    st3_full = true;
}

static void st3_zoom_center(bool in)
{
    st3_drop_picture();
    int col = 192 + GDX, row = 120 + GDY;
    double x, y;
    if(st3_pick("Select center position", in ? "IN" : "OUT", false, 0, 0, &col, &row, &x, &y)) {
        st3_prev = st3_vcustom ? st3_view : win;
        st3_prev_custom = st3_vcustom;
        if(!(st3_xscl > 0)) st3_xscl = tick_step(win.xs);
        if(!(st3_yscl > 0)) st3_yscl = tick_step(win.ys);
        st3_view = win;
        st3_view.xs = in ? win.xs * gt_zfx : win.xs / gt_zfx;
        st3_view.ys = in ? win.ys * gt_zfy : win.ys / gt_zfy;
        st3_view.xmin = x - 189 / st3_view.xs;
        st3_view.y0 = y - (st3_view.row0 - 120 - 0.5) / st3_view.ys;
        st3_vcustom = true;
    }
    st3_drop_picture();
    st3_full = true;
}

/* Graph Solve > y-Cal on a regression graph (measured): "X:" over the graph
   (StatGraph1 at the top), then the pointer on the curve, X= and Y= in black;
   EXE asks again, BACK leaves */
static double st3_yx;
static bool st3_yshow;
static void st3_ycal_screen(void)
{
    st3_picture();
    st3_label(st3t.g, popup_colours[graphs[st3t.g].colour]);
    if(!st3_yshow) return;
    double y = sm_eval(st3t.ty, &st3t.r, st3_yx);
    if(!isfinite(y)) return;
    st3_point(gcol(st3_yx), grow(y));
    st3_xy(st3_yx, y, OS_BLACK, "Y");
}

static void st3_ycal(void)
{
    st3_drop_picture();
    int g = -1;
    for(int i = 0; i < 3 && g < 0; i++)
        if(graphs[i].type >= G_LINEAR && st3_load(i)) g = i;
    if(g < 0) return;
    st3_yshow = false;
    while(1) {
        double v;
        if(!gt_ask_number("X:", &v, 0, st3_ycal_screen)) break;
        st3_yx = v;
        st3_yshow = true;
        st3_ycal_screen();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) go_home = true;
        if(k != K_EXE && k != K_OK) break;
    }
    st3_drop_picture();
    st3_full = true;
}


//--- ST3: from a graph to its numbers ------------------------------------------------------
/* Measured on OS 02.20 (emulator, 2 Dec 2026), Graph1 Scatter: > on the Graph tab
   opens "Select Type of Statistics" (2-Variable ticked) over the Results tab;
   a pick shows that calculation. > on Results opens "Regression Graph": the
   scatter plot with the chosen regression drawn over it in the graph's colour.
   Its Tools: Draw Regression Graph (a list of the 11 regressions: another one
   drawn over it, the tab bar goes), Draw Function, Trace, Zoom, View Window,
   Sketch, Graph Solve. Results > Tools > Save Function: "Save Function" with
   y1: .. y20:. */
static int st3_rg_extra = -1;           /* Draw Regression Graph's choice (a REG_ type), or -1 */

static void st3_pick_calc(void)
{
    popitem_t it[13];
    for(int i = 0; i < 13; i++) {
        it[i].label = calc_list[i + 1];
        it[i].value = NULL;
        it[i].flags = POP_CHECK_ANY | (i + 1 == ctype ? POP_CHECK : 0);
    }
    int q = menu("Select Type of Statistics", it, 13, ctype - 1, draw_text_results);
    if(q >= 0) graph_results(q + 1);
}

/* the graph type that draws regression ty (a+bx: the same line as ax+b) */
static int st3_reg_graph(int ty)
{
    static int const kind[] = { REG_AXB, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
        REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC };
    if(ty == REG_ABX) return G_LINEAR;
    for(int i = 0; i < 11; i++) if(kind[i] == ty) return G_LINEAR + i;
    return G_NONE;
}

static void st3_overlay(int ty)
{
    graph_t g = graphs[drawn];
    g.type = st3_reg_graph(ty);
    if(g.type != G_NONE) plot_graph(&g, false);
}

static void st3_draw_rgraph(void)
{
    blank();
    status_bar();
    bool first = true;
    for(int i = 0; i < 3; i++)
        if(graphs[i].type != G_NONE) {
            if(first) drawn = i;
            plot_graph(&graphs[i], first);
            first = false;
        }
    if(ctype >= C_REG0) st3_overlay(ctype - C_REG0);
    if(st3_rg_extra >= 0) st3_overlay(st3_rg_extra);
    if(st3_full) { if(!st3_bare) gt_full_peek(); return; }
    /* "Results | Regression Graph", the second one chosen */
    stat_tabs_test(1);
    bar(212, at_bottom(195), 336, at_bottom(214), OS_WHITE);
    put_text(274 - os_text_width(OSF_MENU, "Regression Graph") / 2, at_bottom(195), OSF_MENU,
             OS_BLACK, "Regression Graph");
}

static void st3_open_rgraph(void)
{
    st3_rg_extra = -1;
    st3_full = false;
    st3_vcustom = false;
    out_kind = O_RGRAPH;
}

static void st3_rgraph_key(int k)
{
    if(k == K_PREVTAB) { out_kind = O_GRESULT; st3_full = false; st3_vcustom = false; return; }
    if(k == K_TOOLS) { st3_rgraph_tools(); return; }
    st3_graph_key(k);
}

static void st3_rgraph_tools(void)
{
    static char const *const a[7] = { "Draw Regression Graph", "Draw Function", "Trace", "Zoom",
        "View Window", "Sketch", "Graph Solve" };
    static char const *const zooms[9] = { "Zoom Box", "Zoom In", "Zoom Out", "Zoom Square",
        "Zoom Integer", "Zoom Round", "Zoom Original", "Zoom In/Out Factors", "Zoom Previous" };
    static int const kind[11] = { REG_AXB, REG_MEDMED, REG_QUAD, REG_CUBIC, REG_QUART, REG_LOG,
        REG_EXPE, REG_EXPAB, REG_POWER, REG_SIN, REG_LOGISTIC };
    char const *regs[11];
    for(int i = 0; i < 11; i++) regs[i] = calc_list[C_REG0 + kind[i]];
    int r = labels_menu("Tools", a, 7, (1u << 0) | (1u << 3) | (1u << 5) | (1u << 6), st3_draw_rgraph);
    if(r == 0) {
        int q = labels_menu("Tools > Draw Regression Graph", regs, 11, 0, st3_draw_rgraph);
        if(q >= 0) { st3_rg_extra = kind[q]; st3_full = true; }
    }
    else if(r == 2) st3_trace();
    else if(r == 3) {
        int q = labels_menu("Tools > Zoom", zooms, 9, 0, st3_draw_rgraph);
        if(q >= 0) st3_zoom_item(q);
    }
    else if(r == 4) st3_view_window();
    else if(r == 6) st3_ycal();
}

/* Results > Tools > Save Function, as OS 02.20 writes it (emulator, 9 Dec 2026, every
   regression read back in Graph&Table): each coefficient with 15 digits, the terms joined
   by "+" (a negative one keeps its own sign: +-0.36), x² x³ x⁴, ln(x), e^(bx) and x^b as
   powers, a×(b^x), a sin(bx+c)+d, and c over 1+a e^(-bx). LinearReg t Test saves bx+a. A
   memory that was empty gets its row's colour and is left unselected. */
static void sf_num(cursor_t *c, double v)
{
    char t[40];
    ev_num_text(v, 15, NEG, t, sizeof t);
    for(char const *s = t; *s; s++)        /* ev_num_text's E-5 is Casio's ᴇ(-)5 */
        m2_insert_char(c, *s == 'E' ? 0x0F : *s == '-' ? 0x87 : (uint8_t)*s);
}

static void sf_pow(cursor_t *c, char const *exp)    /* a power of x: exp in its box */
{
    m2_insert_char(c, 0x90);
    m2_insert_pow(c, exp);
}

static void sf_build(cursor_t *c, int t, double const *k)
{
    double a = k[0], b = k[1], cc = k[2], d = k[3];
    switch(t) {
    case REG_ABX: sf_num(c, a); m2_insert_char(c, '+'); sf_num(c, b); m2_insert_char(c, 0x90); break;
    case REG_QUAD:
        sf_num(c, a); sf_pow(c, "2"); m2_insert_char(c, '+');
        sf_num(c, b); m2_insert_char(c, 0x90); m2_insert_char(c, '+'); sf_num(c, cc); break;
    case REG_CUBIC:
    case REG_QUART: {
        int n = t == REG_CUBIC ? 3 : 4;
        for(int i = 0; i <= n; i++) {
            if(i) m2_insert_char(c, '+');
            sf_num(c, k[i]);
            if(n - i >= 2) { char e[2] = { (char)('0' + n - i), 0 }; sf_pow(c, e); }
            else if(n - i == 1) m2_insert_char(c, 0x90);
        }
        break;
    }
    case REG_LOG:
        sf_num(c, a); m2_insert_char(c, '+'); sf_num(c, b);
        m2_insert_char(c, TOK_LN); m2_insert_char(c, 0x90); m2_insert_char(c, ')'); break;
    case REG_EXPE:
        sf_num(c, a); m2_insert_char(c, 'e');
        m2_insert_template(c, IT_POW); sf_num(c, b); m2_insert_char(c, 0x90); m2_right(c); break;
    case REG_EXPAB:
        sf_num(c, a); m2_insert_string(c, CH_MUL); m2_insert_char(c, '(');
        sf_num(c, b); m2_insert_pow(c, "\x90"); m2_insert_char(c, ')'); break;
    case REG_POWER:
        sf_num(c, a); m2_insert_char(c, 0x90);
        m2_insert_template(c, IT_POW); sf_num(c, b); m2_right(c); break;
    case REG_SIN:
        sf_num(c, a); m2_insert_char(c, TOK_SIN); sf_num(c, b); m2_insert_char(c, 0x90);
        m2_insert_char(c, '+'); sf_num(c, cc); m2_insert_char(c, ')');
        m2_insert_char(c, '+'); sf_num(c, d); break;
    case REG_LOGISTIC:
        m2_insert_frac(c); sf_num(c, cc); m2_right(c);
        m2_insert_string(c, "1+"); sf_num(c, a); m2_insert_char(c, 'e');
        m2_insert_template(c, IT_POW); m2_insert_char(c, 0x87); sf_num(c, b); m2_insert_char(c, 0x90);
        m2_right(c); m2_right(c); break;
    default:                                /* ax+b, Med-Med */
        sf_num(c, a); m2_insert_char(c, 0x90); m2_insert_char(c, '+'); sf_num(c, b); break;
    }
}

static void sf_save(int t, double const *k, void (*behind)(void))
{
    /* each row "y1:" and the function on it, cut to the row with "..." (as VARIABLE > Function) */
    static char rows[20][100];
    popitem_t it[20];
    for(int i = 0; i < 20; i++) {
        int n = snprintf(rows[i], sizeof rows[i], "\xe6\xf1%d: ", i + 1);
        if(!vars_fn_empty(i)) vars_fn_text(i, 0, rows[i] + n, (int)sizeof rows[i] - n - 3);
        char *s = rows[i];
        if(os_text_width(OSF_MENU, s) > 269) {
            int at = strlen(s), room = 269 - os_text_width(OSF_MENU, "\xE5\x94");
            while(at > n && os_text_width(OSF_MENU, s) > room) {
                int k = 0, last = 0;
                while(k < at) {
                    last = k;
                    unsigned char ch = s[k];
                    k += (ch == 0x7F || (ch >= 0xE5 && ch <= 0xE7)) ? 2 : 1;
                }
                s[at = last] = 0;
            }
            strcat(s, "\xE5\x94");
        }
        it[i] = (popitem_t){ rows[i], NULL, 0 };
    }
    int q = menu("Save Function", it, 20, 0, behind);
    if(q < 0) return;
    expr_t *e = m2_new(NULL, 0, false);
    if(!e) return;
    cursor_t c = { e, 0 };
    sf_build(&c, t, k);
    vars_fnattr_t a = vars_fn_attr(q);
    if(vars_fn_empty(q)) a = (vars_fnattr_t){ 0, 0, 0, (uint8_t)("\1\2\4\3\0"[q % 5]), 0 };
    vars_set_fn(q, a, e, NULL);
    m2_free(e);
}

static void st3_save_function(void)
{
    double k[5] = { reg.a, reg.b, reg.c, reg.d, reg.e };
    sf_save(ctype - C_REG0, k, draw_text_results);
}

/* LinearReg t Test > Tools > Save Function (stattests.c): b x + a */
void stat_save_line(double a, double b, void (*behind)(void))
{
    double k[5] = { b, a, 0, 0, 0 };
    sf_save(REG_AXB, k, behind);
}
