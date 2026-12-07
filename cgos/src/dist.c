/* CG100+: the Distribution app.

   Measured on OS 02.20 (scrape: Distribution/wf1..wf4):
   Select: title in the maths font, blue, at (0, 24); three 48-row items from
   row 48 (menu font at x 18, row + 16; icons cut from the OS at x 304); the
   selected one is a black bar x 0-378.
   Setup: the distribution's name as the title; 24-row lines from row 48 in
   the maths font (Tail at x 0, the others at 18, ':' at 162, values at 180),
   six in view, then the Execute button as one more line. Scroll bars (both
   screens): x 380-382 over rows 48-191, as long as the share in view.
   Results: P(...) on row 25 in the menu font, with x in a 72-px field and
   the probability in a 156-px one, both right-aligned (10 significant
   digits, then cut to the field); parameters on row 48; the graph below row
   72 on columns 3-381. OK hides the tab bar and numbers the x axis.
   Graphs: row = floor(190.25 - value x scale). Discrete: window
   [-N/8, N + N/8], the highest bar's scale 104.633 / peak; bars 3 px, chosen
   ones in the colour, the rest black on every other pixel. Continuous: one
   sample per column, joined, with a 3 x 3 pen; the chosen area is every
   other pixel in the colour. Gridlines are cyan.
   Inverse: LEFT/RIGHT move the highlight; typing on the probability finds x.
   Full Screen: the frame is the whole panel (os.h). Rows reach both sides
   and what the OS places from the right hangs on the right edge. The graph
   keeps its scales: it stays centred sideways, its x axis keeps its height
   above the bottom edge, and it goes on to the sides, up to row 72 and down
   to the tab bar (or the bottom edge), showing more of the plane. */
#include "os.h"
#include "theme.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"
#include "distmath.h"
#include "vars.h"
#include "x_formula.h"
#include "x_statnotes.h"
#include "x_eqx.h"
bool stat_binom_from(double x, double n, double p, int tail);     /* stat.c (UX6) */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern bopti_image_t img_dist_status, img_dist_status_res, img_dist_status_full;
extern bopti_image_t img_dist_tabs_select, img_dist_tabs_setup, img_dist_tabs_results;
extern bopti_image_t img_dist_corner, img_dist_icons, img_dist_tail, img_dist_poptail, img_dist_execute;
extern bopti_image_t img_calc_status_deg, img_calc_status_gra;
bool keypad_type(cursor_t *c, int k);

#define BLUE  0x001f
#define NEG   ((char)0x87)

//--- The distributions -------------------------------------------------------

typedef struct {
    char const *name;           /* list and title (the same codes in both fonts) */
    int ntails, nparam;
    char const *label[3];
    double def[3];
} info_t;

static info_t const info[D_COUNT] = {
    [D_BINOMIAL]  = { "Binomial", 4, 2, { "Numtrial", "p" }, { 1, 0 } },
    [D_NORMAL]    = { "Normal", 3, 2, { "\xE6\x4B", "\xE6\x51" }, { 0, 1 } },
    [D_POISSON]   = { "Poisson", 4, 1, { "\xE6\x4A" }, { 1 } },
    [D_GEOMETRIC] = { "Geometric", 4, 1, { "p" }, { 1 } },
    [D_HYPER]     = { "Hypergeometric", 4, 3, { "n", "M", "N" }, { 1, 0, 1 } },
    [D_STUDENT]   = { "Student-t", 3, 1, { "df" }, { 1 } },
    [D_CHI2]      = { "\xE6\x56\xE5\xC2", 3, 1, { "df" }, { 1 } },
    [D_F]         = { "F", 3, 2, { "n:df", "d:df" }, { 1, 1 } },
};

typedef struct {
    int tail, colour;
    double x, lo, hi, p[3];
    bool dz;                    /* Normal: DisplayZ */
    bool list;                  /* Data: List */
    uint8_t li, llo, lhi;       /* List, L.List, U.List (0 = List1) */
} setup_t;

static setup_t st[D_COUNT];
static bool inited;
static int dsel;                /* the distribution picked */
static int screen;              /* 0 Select, 1 Setup, 2 Results */
static int ltop;                /* Select: first item in view */
static int row, rtop;           /* Setup: selected line, first line in view */
static bool axis_names = true;  /* Settings > Label */
static bool go_home;            /* HOME pressed inside an entry or the Tail list */
static int grid_mode = 2;       /* Settings > Grid: On (dots), Off, Line */
static int axes_mode = 2;       /* Settings > Axes: On, Off, Scale */

static void init_all(void)
{
    if(inited) return;
    inited = true;
    for(int d = 0; d < D_COUNT; d++) {
        memset(&st[d], 0, sizeof st[d]);
        st[d].colour = 1;
        st[d].lhi = 1;
        for(int i = 0; i < 3; i++) st[d].p[i] = info[d].def[i];
    }
}

/* DisplayZ: the results work on Z-scores, as the standard normal (measured:
   P(Z<=x), mu=0, sigma=1, lists and typed values shown as Z-scores) */
static bool zmode(void) { return dsel == D_NORMAL && st[dsel].dz; }

static dist_t raw_params(void)
{
    dist_t D = { dsel, st[dsel].p[0], st[dsel].p[1], st[dsel].p[2] };
    return D;
}

static dist_t params(void)
{
    dist_t D = raw_params();
    if(zmode()) { D.a = 0; D.b = 1; }
    return D;
}

/* a data value as the results show it, and back */
static double vx(double v) { return zmode() ? (v - st[dsel].p[0]) / st[dsel].p[1] : v; }
static double rawx(double v) { return zmode() ? st[dsel].p[0] + st[dsel].p[1] * v : v; }

//--- The lists: the shared store (vars.c), only through these two ----------------

static int list_read(int l, double const **v)
{
    *v = vars_list_data(l);
    return *v ? vars_list_len(l) : 0;
}

static bool list_write(int l, double const *v, int n) { return vars_list_store(l, v, n); }

/* Strings the OS has already: read from its ROM (02.20) rather than copied */
#ifdef M2_HOST
extern uint8_t const *m2_os;      /* simulator: the OS image */
static char const *os_str(uint32_t a) { return (char const *)m2_os + (os_rom(a) - 0x80000000u); }
#else
static char const *os_str(uint32_t a) { return (char const *)os_rom(a); }   /* 02.00: osfont.h */
#endif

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

static void image(int x, int y, bopti_image_t const *img)
{
    dimage(FR_X + x, FR_Y + y, img);
}

static void part(int x, int y, bopti_image_t const *img, int left, int top, int w, int h)
{
    dsubimage(FR_X + x, FR_Y + y, img, left, top, w, h, DIMAGE_NONE);
}

static void blank(void)
{
    os_clear();
}

/* The plain status bar; its angle word is Calculate's when it is not Rad */
static void status_bar(void)
{
    os_status(&img_dist_status);
    if(ev_angle != ANGLE_RAD)
        part(77, 0, ev_angle == ANGLE_DEG ? &img_calc_status_deg : &img_calc_status_gra,
             77, 0, 25, 23);
}

/* HOMES3: the screens x_eqx.c draws for Distribution */
void dist_blank(void) { blank(); status_bar(); }

static void scrollbar(int slots, int vis, int top)
{
    if(slots <= vis) return;
    int track = at_bottom(144);
    int len = track * vis / slots, y0 = 48 + track * top / slots, y1 = y0 + len - 1;
    int x = at_right(381);
    for(int y = y0; y <= y1; y++) px(x, y, OS_BLACK);
    for(int y = y0 + 1; y < y1; y++) { px(x - 1, y, OS_BLACK); px(x + 1, y, OS_BLACK); }
}

static void bits(int x, int y, uint32_t const *r, int h, int w, uint16_t c)
{
    for(int j = 0; j < h; j++)
        for(int i = 0; i < w; i++)
            if((r[j] >> (31 - i)) & 1) px(x + i, y + j, c);
}

static uint32_t const chevron[10] = { 0xc0000000, 0xe0000000, 0x70000000, 0x38000000, 0x1c000000,
    0x1c000000, 0x38000000, 0x70000000, 0xe0000000, 0xc0000000 };
static uint32_t const pencil[15] = { 0x00180000, 0x003c0000, 0x001e0000, 0x00ce0000, 0x01e40000,
    0x03f00000, 0x07f00000, 0x0fe00000, 0x1fc00000, 0x3f800000, 0x7f000000, 0xfe000000,
    0xfc000000, 0xf8000000, 0xf0000000 };

//--- Numbers as text -------------------------------------------------------------

/* v with 10 significant digits, then cut to fit len characters (measured:
   t's 0.08864924349|498 shows as 0.0886492434). Below 0.01: Norm 1's
   exponent form. */
static void field_text(double v, int len, char *out, int size)
{
    char t[48];
    double a = fabs(v);
    if(a > 0 && a < 0.01) {
        int e = (int)floor(log10(a));
        double m = v / pow(10, e);
        ev_num_text(m, 10, NEG, t, sizeof t);
        if(fabs(m) >= 9.9999999995) { e++; ev_num_text(v < 0 ? -1.0 : 1.0, 10, NEG, t, sizeof t); }
        char ex[12];
        /* (\x0f: the OS's small capital E, measured on lists' results) */
        snprintf(ex, sizeof ex, "\x0f%s%02d", e < 0 ? "\x87" : "+", e < 0 ? -e : e);
        /* (the long field holds one more: the E is narrow; measured
           1.7764821E-33, and 8.3997960|64 shown without its 0) */
        int room = len - (int)strlen(ex) + (len == 12);
        if(room < 1) room = 1;
        if((int)strlen(t) > room) t[room] = 0;
        int n = (int)strlen(t);
        if(strchr(t, '.'))
            while(t[n - 1] == '0') t[--n] = 0;
        if(n && t[n - 1] == '.') t[n - 1] = 0;
        snprintf(out, size, "%s%s", t, ex);
        return;
    }
    ev_num_text(v, 10, NEG, t, sizeof t);
    if((int)strlen(t) > len) {
        char *dot = strchr(t, '.');
        if(dot && !strchr(t, 'E') && dot - t <= len) {
            t[len] = 0;
            if(t[len - 1] == '.') t[len - 1] = 0;
        }
        else
            for(int sig = 9; sig >= 1 && (int)strlen(t) > len; sig--)
                ev_num_text(v, sig, NEG, t, sizeof t);
    }
    snprintf(out, size, "%s", t);
}

static void num(double v, char *out, int size)
{
    ev_num_text(v, 10, NEG, out, size);
}

/* A setting's value, on Setup and in View Window: cut (not rounded) to 10
   characters (measured: 47.3020409|99, and 6.2831853|0|7 without its 0) */
static void cut10(double v, char *out, int size)
{
    char t[48];
    ev_num_text(v, 15, NEG, t, sizeof t);
    char *dot = strchr(t, '.');
    if(strlen(t) > 10 && dot && dot - t <= 10 && !strchr(t, 'E')) {
        int n = 10;
        t[n] = 0;
        while(t[n - 1] == '0') t[--n] = 0;
        if(t[n - 1] == '.') t[--n] = 0;
        snprintf(out, size, "%s", t);
    }
    else num(v, out, size);
}

//--- Select -------------------------------------------------------------------------

/* CG100+ (HOMES3): Discrete (Table) and Continuous pdf after Casio's types (x_eqx.c);
   xsel: the one lit (-1: one of Casio's, dsel) */
static int xsel = -1;
static int nselect(void) { return D_COUNT + (os_extras ? XQ_NDIST : 0); }

static void draw_select(void)
{
    if(!os_extras) xsel = -1;
    int cur = xsel >= 0 ? D_COUNT + xsel : dsel;
    if(cur < ltop) ltop = cur;
    if(cur > ltop + 2) ltop = cur - 2;
    blank();
    status_bar();
    put_text(0, 24, OSF_MATH, BLUE, "Select Distribution");
    for(int k = 0; k < 3; k++) {
        int i = ltop + k, y = 48 + 48 * k;
        bool s = (i == cur);
        if(s) { bar(0, y, at_right(378), y + 47, OS_BLACK); theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 47); }
        if(i >= D_COUNT) {
            put_text(18, y + 15, OSF_MENU, s ? OS_WHITE : OS_BLACK, xq_dist_name(i - D_COUNT));
            xq_dist_icon(i - D_COUNT, at_right(304), y, s);
            continue;
        }
        put_text(18, y + 15, OSF_MENU, s ? OS_WHITE : OS_BLACK, info[i].name);
        part(at_right(304), y, &img_dist_icons, 0, 48 * (i + (s ? D_COUNT : 0)), 72, 48);
    }
    scrollbar(nselect(), 3, ltop);
    os_tabs(&img_dist_tabs_select);
}

//--- Setup -----------------------------------------------------------------------------

enum { R_TAIL, R_DATA, R_DZ, R_X, R_LOWER, R_UPPER, R_P0, R_P1, R_P2, R_COLOUR, R_EXEC,
       R_LIST, R_LLIST, R_ULIST };

static int lines(int *kind)
{
    setup_t const *s = &st[dsel];
    int n = 0;
    kind[n++] = R_TAIL;
    kind[n++] = R_DATA;
    if(dsel == D_NORMAL) kind[n++] = R_DZ;
    if(s->tail == TAIL_RANGE) {
        kind[n++] = s->list ? R_LLIST : R_LOWER;
        kind[n++] = s->list ? R_ULIST : R_UPPER;
    }
    else kind[n++] = s->list ? R_LIST : R_X;
    for(int i = 0; i < info[dsel].nparam; i++) kind[n++] = R_P0 + i;
    if(!s->list) kind[n++] = R_COLOUR;      /* (no graph with a list) */
    kind[n++] = R_EXEC;
    return n;
}

static double *value_of(int kind)
{
    setup_t *s = &st[dsel];
    if(kind == R_X) return &s->x;
    if(kind == R_LOWER) return &s->lo;
    if(kind == R_UPPER) return &s->hi;
    if(kind >= R_P0 && kind <= R_P2) return &s->p[kind - R_P0];
    return NULL;
}

static uint8_t *list_of(int kind)
{
    setup_t *s = &st[dsel];
    if(kind == R_LIST) return &s->li;
    if(kind == R_LLIST) return &s->llo;
    if(kind == R_ULIST) return &s->lhi;
    return NULL;
}

static char const *line_label(int kind)
{
    switch(kind) {
    case R_TAIL: return "Tail";
    case R_DATA: return "Data";
    case R_DZ: return "DisplayZ";
    case R_X: return "x";
    case R_LOWER: return "Lower";
    case R_UPPER: return "Upper";
    case R_COLOUR: return "Color";
    case R_LIST: return "List";
    case R_LLIST: return "L.List";
    case R_ULIST: return "U.List";
    default: return info[dsel].label[kind - R_P0];
    }
}

/* CG100+ (G2): Binomial's list goes on with the strict tails in words, as
   questions say them ("more than 12" is X>12, X>=13), on Casio's pictures of
   (X<=) and (X>=) */
static char const *const tail_text[6] = { "(X\x10)", "(\x10X\x10)", "(X\x12)", "(X=)",
    "(X<) fewer than", "(X>) more than" };
static int tail_pic(int t) { return t == TAIL_LT ? TAIL_LE : t == TAIL_GT ? TAIL_GE : t; }
static int ntails(int d) { return info[d].ntails + (os_extras && d == D_BINOMIAL ? 2 : 0); }

/* edit: the line being typed on and its cursor (NULL: none) */
static void draw_setup(cursor_t const *edit, expr_t const *e)
{
    int kind[12], n = lines(kind);
    if(row >= n) row = n - 1;
    if(row < rtop) rtop = row;
    if(row > rtop + 5) rtop = row - 5;
    if(rtop > n - 6) rtop = n > 6 ? n - 6 : 0;
    blank();
    status_bar();
    put_text(0, 24, OSF_MATH, BLUE, info[dsel].name);
    for(int slot = 0; slot < 6 && rtop + slot < n; slot++) {
        int i = rtop + slot, y = 48 + 24 * slot, k = kind[i];
        bool sel = (i == row), editing = sel && edit;
        if(k == R_EXEC) {
            part(at_right(288), y, &img_dist_execute, 0, sel ? 24 : 0, 92, 24);
            continue;
        }
        bool inv = sel && !editing;
        uint16_t fg = inv ? OS_WHITE : OS_BLACK;
        if(inv) bar(0, y, at_right(377), y + 23, OS_BLACK);
        put_text(k == R_TAIL ? 0 : 18, y, OSF_MATH, fg, line_label(k));
        put_text(162, y, OSF_MATH, fg, ":");
        if(k == R_TAIL) {
            part(180, y, &img_dist_tail, inv ? 36 : 0, 24 * tail_pic(st[dsel].tail), 36, 24);
            put_text(216, y, OSF_MATH, fg, tail_text[st[dsel].tail]);
        }
        else if(k == R_DATA) put_text(180, y, OSF_MATH, fg, st[dsel].list ? "List" : "Variable");
        else if(k >= R_LIST) {
            char t[12];
            snprintf(t, sizeof t, "List%d", *list_of(k) + 1);
            put_text(180, y, OSF_MATH, fg, t);
        }
        else if(k == R_DZ) put_text(180, y, OSF_MATH, fg, st[dsel].dz ? "On" : "Off");
        else if(k == R_COLOUR)
            popup_swatch(180, y + 3, popup_colours[st[dsel].colour], fg);
        else if(editing) {
            m2_clip_x(180, at_right(377));
            m2_draw(e, 180, y, edit);
            m2_clip_x(0, FR_W - 1);
        }
        else {
            char t[48];
            cut10(*value_of(k), t, sizeof t);
            put_text(180, y, OSF_MATH, fg, t);
        }
        if(inv) {
            if(k == R_TAIL || k == R_DATA || k == R_DZ || k == R_COLOUR || k >= R_LIST)
                bits(at_right(366), y + 7, chevron, 10, 6, OS_WHITE);
            else
                bits(at_right(362), y + 4, pencil, 15, 15, OS_WHITE);
        }
    }
    scrollbar(n, 6, rtop);
    os_tabs(&img_dist_tabs_setup);
}

static void behind_setup(void) { draw_setup(NULL, NULL); }

/* The OS's list popup as measured here (see popup_whole_frame) */
static int menu(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void))
{
    popup_whole_frame = true;
    int r = popup_list(title, items, n, sel, behind);
    popup_whole_frame = false;
    return r;
}

static void error_box(char const *title)
{
    popup_message(title, NULL, behind_setup);
}

static void draw_results(void);
static void list_field(int kind);
static void descriptions(void);
static void save_probabilities(void);
static void view_window(void);

/* Type on a value line; first: the key already pressed, or -1 to edit the
   present value. Returns how far the selection moves: 1 after EXE, OK or
   DOWN, -1 after UP, 0 when the entry was dropped. */
static int edit_line(int kind, int first)
{
    double *v = value_of(kind);
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    if(first >= 0) keypad_type(&c, first);
    else {
        char t[32];
        num(*v, t, sizeof t);
        m2_insert_string(&c, t);
    }
    int move = 0;
    while(1) {
        draw_setup(&c, e);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK || k == K_DOWN || k == K_UP) {
            if(k != K_EXE && k != K_OK && keypad_type(&c, k)) continue;
            char ascii[160];
            m2_to_ascii(e, ascii, sizeof ascii);
            double r;
            int step = k == K_UP ? -1 : 1;
            if(m2_empty(e)) { if(k == K_UP || k == K_DOWN) move = step; break; }
            if(!ev_value(ascii, &r)) { error_box("Syntax ERROR"); continue; }
            *v = r;
            move = step;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        keypad_type(&c, k);
    }
    m2_free(e);
    return move;
}

/* A Tail row's picture and text (popup coordinates: centred) */
static void tail_rows(int i, int y, bool sel)
{
    part(at_mid_x(83), at_mid_y(y - 2), &img_dist_poptail, sel ? 40 : 0, 22 * tail_pic(i), 40, 22);
    put_text(at_mid_x(127), at_mid_y(y), OSF_MENU, sel ? OS_WHITE : OS_BLACK, tail_text[i]);
}

/* The OS's small dialog with its title at the left: the Tail list's pictures,
   or labels (Data:, DisplayZ:, List:). Measured: 4 items from row 72, 2 and 3
   from row 98; the panel starts 37 rows above the first; it opens on the
   first row. (6: Binomial's Tail list with the extras, the panel just under
   the status bar.) checked: the row with the tick, -1 none (then not indented).
   Returns the row picked, or -1. */
static int small_popup(char const *title, char const *const *labels, int n, int checked, int sel,
                       void (*behind)(void))
{
    int y0 = n > 4 ? 61 : n == 4 ? 72 : 98, py = y0 - 37, ph = 25 * (n - 1) + 68;
    bool under1 = true;
    key_wait_release();
    while(1) {
        popup_under(behind, &under1);
        popup_frame(py, ph);
        put_text(at_mid_x(43), at_mid_y(y0 - 27), OSF_MENU, OS_BLACK, title);
        if(sel != 0) popup_row(y0 - 25, false, true, false);    /* the rule under the title */
        for(int i = 0; i < n; i++) {
            int y = y0 + 25 * i;
            bool s = (i == sel);
            popup_row(y, s, i + 1 != sel && i < n - 1, i == checked);
            popup_badge(checked < 0 ? 40 : 58, y - 2, i, s);
            if(!labels) tail_rows(i, y, s);
            else put_text(at_mid_x(checked < 0 ? 67 : 85), at_mid_y(y), OSF_MENU,
                          s ? OS_WHITE : OS_BLACK, labels[i]);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) break;
        if(k == K_1) { sel = 0; break; }
        if(k == K_2) { sel = 1; break; }
        if(k == K_3 && n >= 3) { sel = 2; break; }
        if(k == K_4 && n >= 4) { sel = 3; break; }
        if(k == K_5 && n >= 5) { sel = 4; break; }
        if(k == K_6 && n >= 6) { sel = 5; break; }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_LEFT || k == K_AC || k == K_TOOLS || k == K_HOME) { sel = -1; break; }
    }
    key_wait_release();
    return sel;
}

static int tail_popup(void (*behind)(void))
{
    return small_popup("Tail:", NULL, ntails(dsel), st[dsel].tail, 0, behind);
}

static void colour_popup(void)
{
    static char const *const names[POPUP_COLOURS] = { "\x03" "0Black", "\x03" "1Blue", "\x03" "2Red",
        "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };
    popitem_t it[POPUP_COLOURS];
    for(int i = 0; i < POPUP_COLOURS; i++) {
        it[i].label = names[i];
        it[i].value = NULL;
        it[i].flags = POP_CHECK_ANY | (i == st[dsel].colour ? POP_CHECK : 0);
    }
    /* measured: the list opens on its first item, not the colour in use */
    int r = menu("Color Select", it, POPUP_COLOURS, 0, behind_setup);
    if(r >= 0) st[dsel].colour = r;
}

//--- Results -----------------------------------------------------------------------------

static int focus;               /* 0 x or Lower, 1 Upper, last: the probability */
static bool full;               /* the tab bar hidden, x axis numbered */
static double prob;             /* the probability shown */

static int nfields(void) { return st[dsel].tail == TAIL_RANGE ? 3 : 2; }

static double prob_of(double a, double b)   /* a: x or Lower, as stored */
{
    dist_t D = params();
    return dm_prob(&D, st[dsel].tail, vx(a), vx(b));
}

static void compute(void)
{
    setup_t const *s = &st[dsel];
    prob = prob_of(s->tail == TAIL_RANGE ? s->lo : s->x, s->hi);
}

static char const *const E_DOMAIN = "Out of Domain";
static char const *const E_INTEGER = "Input value must be integer";
static char const *const E_ARGUMENT = "Argument ERROR";

static char const *check_params(void)
{
    dist_t D = raw_params();
    int r = dm_domain(&D);
    return r == DM_INTEGER ? E_INTEGER : r ? E_DOMAIN : NULL;
}

/* a data value (or a Lower and Upper pair): NULL, or why not */
static char const *check_data(double a, double b)
{
    bool range = st[dsel].tail == TAIL_RANGE;
    if(!(fabs(a) <= 1e99) || (range && !(fabs(b) <= 1e99))) return E_ARGUMENT;
    if(dm_discrete(dsel) && (!dm_is_int(a) || (range && !dm_is_int(b)))) return E_INTEGER;
    if(range && a > b) return E_ARGUMENT;
    return NULL;
}

/* NULL, or why the values cannot be used */
static char const *check(void)
{
    setup_t const *s = &st[dsel];
    char const *why = check_params();
    return why ? why : check_data(s->tail == TAIL_RANGE ? s->lo : s->x, s->hi);
}

//--- Data: List ------------------------------------------------------------------

static double *lres;            /* the probabilities, one per row */
static int ln, lsel, lcol, ltop;

/* Works the whole list out: NULL, or why it cannot be done (lres is kept
   as it was then) */
static char const *compute_list(void)
{
    setup_t const *s = &st[dsel];
    bool range = s->tail == TAIL_RANGE;
    char const *why = check_params();
    if(why) return why;
    double const *a, *b = NULL;
    int n = list_read(range ? s->llo : s->li, &a);
    if(range && list_read(s->lhi, &b) != n) return "Dimension ERROR";
    if(!n) return "Dimension ERROR";
    for(int i = 0; i < n; i++)
        if((why = check_data(a[i], range ? b[i] : 0))) return why;
    double *p = malloc(n * sizeof *p);
    if(!p) return "Memory ERROR";
    for(int i = 0; i < n; i++) p[i] = prob_of(a[i], range ? b[i] : 0);
    free(lres);
    lres = p;
    ln = n;
    lsel = lcol = ltop = 0;
    return NULL;
}

static int ncols(void) { return st[dsel].tail == TAIL_RANGE ? 3 : 2; }

/* the table's value in row i, column c (the last: the probability) */
static double cell(int i, int c)
{
    setup_t const *s = &st[dsel];
    if(c == ncols() - 1) return lres[i];
    double const *v;
    int n = list_read(s->tail != TAIL_RANGE ? s->li : c ? s->lhi : s->llo, &v);
    return i < n ? vx(v[i]) : 0;
}

//--- The graph ---

typedef struct {
    double xmin, xmax, scale;       /* columns 3..381; rows per unit of y */
    double xstep, ystep;
    int bottom;                     /* last row of the graph */
    /* a curve's samples: x at column 3 and at 381, and rows = base - y x
       scale (the gridlines' own, except chi-squared with 1 df) */
    double cmin, cmax, cscale, cbase;
    double peak;                    /* the highest bar or point (View Window) */
} win_t;

/* The x axis's row, the same height above the bottom edge in both modes;
   the window's first column (xmin; xmax is 378 further), centred; and the
   columns drawn: the window's, or with Full Screen the panel's */
#define AXIS at_bottom(190)
#define WX0  at_mid_x(3)
#define DX0  (os_full_screen ? 0 : 3)
#define DX1  (os_full_screen ? FR_W - 1 : 381)

static double ladder(double v)      /* the next of 1, 2, 5 x 10^k from v */
{
    double b = pow(10, floor(log10(v)));
    return v <= b * 1.000001 ? b : v <= 2 * b ? 2 * b : v <= 5 * b ? 5 * b : 10 * b;
}

static win_t window(void)
{
    dist_t D = params();
    /* down to the white row above the tab bar; without it, to row 213, or
       with Full Screen to the edge */
    int bottom = !full ? at_bottom(191) : os_full_screen ? FR_H - 1 : 213;
    win_t w = { -1, 1, 1, 1, 0.1, bottom, -1, 1, 1, AXIS + 0.25, 1 };
    if(dm_discrete(dsel)) {
        double lo = 0, N = 1, mean = 0, sd = 0;
        if(dsel == D_BINOMIAL) { N = D.a; mean = D.a * D.b; sd = sqrt(mean * (1 - D.b)); }
        if(dsel == D_HYPER) {
            N = D.a;
            mean = D.a * D.b / D.c;
            sd = sqrt(mean * (1 - D.b / D.c));
        }
        /* measured: lambda 3.5 gives 13.745, p 0.2 gives 25.473 */
        if(dsel == D_POISSON) { N = D.a + 5.476 * sqrt(D.a); mean = D.a; sd = sqrt(D.a); }
        if(dsel == D_GEOMETRIC) {
            mean = 1 / D.a; sd = sqrt(1 - D.a) / D.a;
            /* the first x with P(X<=x) >= 0.99, and one deviation (measured:
               p 0.2 gives 25.472135.., the View Window's -3.1840169) */
            N = D.a < 1 ? ceil(log(0.01) / dm_log1p(-D.a)) + sd : 1;
        }
        if(N > 60 && dsel != D_GEOMETRIC) {
            /* many trials: the window follows the bulk of the distribution */
            double a = floor(mean - 5 * sd) - 1, b = ceil(mean + 5 * sd) + 1;
            if(a > 0) lo = a;
            if(b < N) N = b;
        }
        if(N - lo < 1) N = lo + 1;
        double span = N - lo;
        w.xmin = lo - span / 8;
        w.xmax = N + span / 8;
        /* the peak: at the mode */
        double mode = 1;
        if(dsel == D_BINOMIAL) mode = floor((D.a + 1) * D.b);
        if(dsel == D_POISSON) mode = floor(D.a);
        if(dsel == D_HYPER) mode = floor((D.a + 1) * (D.b + 1) / (D.c + 2));
        double s0, s1;
        dm_support(&D, &s0, &s1);
        if(mode < s0) mode = s0;
        if(mode > s1) mode = s1;
        double peak = dm_pdf(&D, mode);
        if(!(peak > 0)) peak = 1;
        w.scale = 104.633 / peak;
        w.peak = peak;
        w.xstep = floor((w.xmax - w.xmin) / 10);
        if(w.xstep < 1) w.xstep = 1;
        if(w.xstep > 5) w.xstep = ladder(w.xstep);
    }
    else if(dsel == D_NORMAL) {
        w.xmin = D.a - 4.4 * D.b;
        w.xmax = D.a + 4.4 * D.b;
        double peak = dm_pdf(&D, D.a);
        w.scale = 116.263 / peak;
        w.peak = peak;
        w.xstep = D.b;
        w.ystep = pow(10, floor(log10(peak * 1.2)));
        w.cmin = w.xmin; w.cmax = w.xmax; w.cscale = w.scale;
        return w;
    }
    else if(dsel == D_STUDENT) {
        w.xmin = -3.2; w.xmax = 3.2;
        w.scale = 286.1;
        w.peak = 0.40625;
    }
    else if(dsel == D_CHI2) {
        double N = D.a == 1 ? 10 : D.a + 6.4 * sqrt(2 * D.a);
        w.xmin = -0.15 * N; w.xmax = 1.15 * N;
        w.peak = D.a < 2 ? 0.46875 : dm_pdf(&D, D.a - 2);
        w.scale = D.a < 2 ? 247.6 : 116.2656 / w.peak;
        w.xstep = floor((w.xmax - w.xmin) / 6);
        if(w.xstep < 1) w.xstep = 1;
        if(w.xstep > 2) w.xstep = ladder(w.xstep);
    }
    else {
        double hi = 6;
        if(D.b > 4) {
            double m = D.b / (D.b - 2);
            double sd = sqrt(2 * D.b * D.b * (D.a + D.b - 2) / (D.a * (D.b - 2) * (D.b - 2) * (D.b - 4)));
            hi = ceil(m + 4 * sd);
        }
        w.xmin = -hi / 12; w.xmax = hi;
        double mode = D.a > 2 ? (D.a - 2) / D.a * D.b / (D.b + 2) : D.a == 2 ? 0 : 0.2;
        w.peak = dm_pdf(&D, mode);
        w.scale = 116.243 / w.peak;
        w.xstep = floor((w.xmax - w.xmin) / 6);
        if(w.xstep < 1) w.xstep = 1;
        if(w.xstep > 2) w.xstep = ladder(w.xstep);
    }
    /* y gridlines: 0.1 apart when the top of the window is 0.2 to 0.5 */
    double top = (190 - 72) / w.scale;
    w.ystep = (top >= 0.2 && top <= 0.5) ? 0.1 : ladder(top / 4.4);
    w.cmin = w.xmin; w.cmax = w.xmax; w.cscale = w.scale;
    if(dsel == D_CHI2 && D.a == 1) {
        /* measured: the curve's scale is a little above the grid's */
        w.cmin = -1.49875; w.cmax = 11.50057; w.cscale = 248.324; w.cbase = AXIS + 0.252;
    }
    return w;
}

/* the x at a drawn edge: the window's own end, or Full Screen's beyond it */
static double edge_x(win_t const *w, int right)
{
    if(!os_full_screen) return right ? w->xmax : w->xmin;
    return w->xmin + ((right ? DX1 : DX0) - WX0) * (w->xmax - w->xmin) / 378;
}

static int gcol(win_t const *w, double x)
{
    double c = WX0 + (x - w->xmin) * 378 / (w->xmax - w->xmin);
    if(!(c >= -1000)) return -1000;     /* also a window of no width (NaN) */
    if(c > 1400) return 1400;
    return (int)floor(c + 0.5);
}

static int grow(win_t const *w, double v)
{
    double r = AXIS + 0.25 - v * w->scale;
    if(r < -2000) return -2000;
    return (int)floor(r);
}

static void gpx(win_t const *w, int x, int y, uint16_t c)
{
    if(x >= DX0 && x <= DX1 && y >= 72 && y <= w->bottom) px(x, y, c);
}

static void pen(win_t const *w, int x, int y, uint16_t c)
{
    for(int dx = -1; dx <= 1; dx++)
        for(int dy = -1; dy <= 1; dy++) gpx(w, x + dx, y + dy, c);
}

/* Neighbouring samples are joined by their rows between: those up to half
   way belong to the older column (measured; t and Normal match it exactly) */
static void join(win_t const *w, int c, int y0, int y1, uint16_t col)
{
    int n = abs(y1 - y0), s = y1 > y0 ? 1 : -1;
    if(n > 400) n = 400;
    for(int k = 1; k < n; k++)
        pen(w, 2 * k <= n ? c - 1 : c, y0 + s * k, col);
    pen(w, c, y1, col);
}

/* Is the bar at k part of the probability asked for? */
static bool chosen(double k)
{
    setup_t const *s = &st[dsel];
    switch(s->tail) {
    case TAIL_LE: return k <= s->x;
    case TAIL_GE: return k >= s->x;
    case TAIL_EQ: return k == s->x;
    case TAIL_LT: return k < s->x;
    case TAIL_GT: return k > s->x;
    default:      return k >= s->lo && k <= s->hi;
    }
}

static void draw_bar(win_t const *w, int c, int top, bool on, uint16_t colour)
{
    if(top >= AXIS) return;
    if(top < 72) top = 72;
    for(int x = c - 1; x <= c + 1; x++) {
        if(x < DX0 || x > DX1) continue;
        if(on)
            for(int y = top; y <= AXIS; y++) gpx(w, x, y, colour);
        else
            for(int y = top; y < AXIS; y++)
                if(!((x + y) & 1)) gpx(w, x, y, OS_BLACK);
    }
}

/* Axis numbers: the OS draws them over a white copy one pixel down and to
   the right (it shows where a gridline runs behind them). Nothing is drawn
   above row clip. */
static void axis_label(int x, int y, osfont_t f, char const *t, int clip)
{
    static uint16_t keep[18 * 64];
    int tw = os_text_width(f, t) + 1, h = clip - y;
    if(tw > 64) tw = 64;
    if(h > 18) h = 18;
    if(x < 0) return;
    for(int j = 0; j < h; j++)              /* keep what is above the clip row */
        for(int i = 0; i < tw; i++)
            keep[j * 64 + i] = gint_vram[DWIDTH * (FR_Y + y + j) + FR_X + x + i];
    put_text(x + 1, y + 1, f, OS_WHITE, t);
    put_text(x, y, f, OS_BLACK, t);
    for(int j = 0; j < h; j++)
        for(int i = 0; i < tw; i++) px(x + i, y + j, keep[j * 64 + i]);
}

static void draw_graph(void)
{
    dist_t D = params();
    win_t w = window();
    setup_t const *s = &st[dsel];
    uint16_t colour = popup_colours[s->colour];
    int axis = gcol(&w, 0);
    double gx0 = edge_x(&w, 0), gx1 = edge_x(&w, 1);
    bool yaxis = gx0 < 0 && gx1 > 0;
    bool disc = dm_discrete(dsel);
    int cl = DX0, cr = DX1;

    /* the samples of a curve, and the area under it */
    static int ys[DWIDTH];
    if(!disc) {
        for(int c = cl; c <= cr; c++) {
            double x = w.cmin + (c - WX0) * (w.cmax - w.cmin) / 378;
            if(fabs(x) < 1e-9 * (w.xmax - w.xmin)) x = 0;
            double v = dm_pdf(&D, x);
            if((dsel == D_CHI2 || dsel == D_F) && x <= 0) v = 0;
            if(!(v >= 0)) v = 0;
            double yr = w.cbase - v * w.cscale;
            ys[c] = yr < -2000 ? -2000 : (int)floor(yr);
        }
        /* (an open end runs off the graph; Full Screen: off the panel) */
        double a = s->tail == TAIL_RANGE ? vx(s->lo) : s->tail == TAIL_GE ? vx(s->x)
                 : os_full_screen ? -1e300 : w.xmin - 1;
        double b = s->tail == TAIL_RANGE ? vx(s->hi) : s->tail == TAIL_LE ? vx(s->x)
                 : os_full_screen ? 1e300 : w.xmax + 1;
        int c0 = gcol(&w, a), c1 = gcol(&w, b);
        if(c0 < cl) c0 = cl;
        if(c1 > cr) c1 = cr;
        for(int c = c0; c <= c1 && b >= a; c++)
            for(int y = ys[c] < 72 ? 72 : ys[c]; y < AXIS; y++)
                if((c + y) & 1) gpx(&w, c, y, colour);
    }

    /* gridlines */
    double first = ceil(gx0 / w.xstep);
    for(int i = 0; i < 200 && grid_mode == 2; i++) {
        double g = (first + i) * w.xstep;
        if(g > gx1 + w.xstep) break;
        int c = gcol(&w, g);
        if(c < cl || c > cr) continue;
        for(int y = 72; y <= w.bottom; y++) gpx(&w, c, y, theme_grid_colour());
    }
    for(int i = 1; i < 60 && grid_mode != 1; i++) {
        int r = grow(&w, i * w.ystep);
        if(r < 72) break;
        if(grid_mode == 2)
            for(int x = cl; x <= cr; x++) gpx(&w, x, r, theme_grid_colour());
        else                    /* On: dots where the lines would cross */
            for(int j = 0; j < 200; j++) {
                double g = (first + j) * w.xstep;
                if(g > gx1 + w.xstep) break;
                gpx(&w, gcol(&w, g), r, OS_BLACK);
            }
    }

    /* axes and ticks */
    for(int x = cl; x <= cr && axes_mode != 1; x++) gpx(&w, x, AXIS, OS_BLACK);
    for(int i = 0; i < 200 && axes_mode != 1; i++) {
        double g = (first + i) * w.xstep;
        if(g > gx1 + w.xstep) break;
        int c = gcol(&w, g);
        if(c < cl || c > cr) continue;
        for(int y = AXIS - 3; y < AXIS; y++) gpx(&w, c, y, OS_BLACK);
    }
    int tick = yaxis || gx0 <= 0 ? axis : cl - 1;
    for(int i = 1; i < 60 && axes_mode != 1; i++) {
        int r = grow(&w, i * w.ystep);
        if(r < 72) break;
        for(int x = 1; x <= 3; x++) gpx(&w, tick + x, r, OS_BLACK);
    }
    if(yaxis && axes_mode != 1) {
        for(int y = 72; y <= w.bottom; y++) gpx(&w, axis, y, OS_BLACK);
        /* y labels: they end 1 px left of the axis; rows above 72 are cut */
        for(int i = 1; i < 60 && axes_mode == 2; i++) {
            int r = grow(&w, i * w.ystep);
            if(r < 72) break;
            char t[24];
            num(i * w.ystep, t, sizeof t);
            axis_label(axis - 1 - os_text_width(OSF_SMALL, t), r - 4, OSF_SMALL, t, 72);
        }
    }

    /* "x" at the right end of the axis, with the labels' white shadow */
    static uint16_t const xl[9] = {0x6380,0xf780,0xb600,0x1e00,0x1c00,0x3c00,0x3680,0xf780,0xe300};
    for(int shadow = 1; shadow >= 0 && axis_names && !zmode(); shadow--)      /* (nor on Z) */
        for(int r = 0; r < 9; r++)
            for(int b = 0; b < 16; b++)
                if((xl[r] >> (15 - b)) & 1)
                    gpx(&w, at_right(373) + b + shadow, AXIS - 13 + r + shadow,
                        shadow ? OS_WHITE : OS_BLACK);

    /* the curve or the bars */
    if(disc) {
        double s0, s1;
        dm_support(&D, &s0, &s1);
        double k0 = ceil(w.xmin), k1 = floor(w.xmax);
        if(k0 < s0) k0 = s0;
        if(k1 > s1) k1 = s1;
        double step = k1 - k0 > 1000 ? floor((k1 - k0) / 500) : 1;
        if(os_full_screen) {
            /* the same bars, and on in their steps to the edges */
            double lo = ceil(gx0), hi = floor(gx1);
            if(lo < s0) lo = s0;
            k0 -= floor((k0 - lo) / step) * step;
            k1 = hi > s1 ? s1 : hi;
        }
        for(double k = k0; k <= k1; k += step)
            draw_bar(&w, gcol(&w, k), grow(&w, dm_pdf(&D, k)), chosen(k), colour);
    }
    else {
        pen(&w, cl, ys[cl], colour);
        for(int c = cl + 1; c <= cr; c++) join(&w, c, ys[c - 1], ys[c], colour);
    }

    if(full && axes_mode == 2) {
        if(yaxis) axis_label(axis - 14, AXIS + 4, OSF_MENU, "O", 0);
        int last = -1000;
        for(int i = 0; i < 200; i++) {
            double g = (first + i) * w.xstep;
            if(g > gx1 + w.xstep) break;
            if(fabs(g) < w.xstep * 1e-6) continue;
            int c = gcol(&w, g);
            char t[24];
            ev_num_text(g, 6, NEG, t, sizeof t);
            int tw = os_text_width(OSF_SMALL, t), x0 = c - tw / 2;
            if(x0 < 0 || x0 + tw > FR_W || x0 < last + 2) continue;
            axis_label(x0, AXIS + 3, OSF_SMALL, t, 0);
            last = x0 + tw;
        }
    }
}

/* One P(...) field: right-aligned in w pixels, white on black if focused */
static void field(int x, int w, double v, int len, bool on)
{
    char t[48];
    field_text(v, len, t, sizeof t);
    if(on) bar(x, 24, x + w - 1, 42, OS_BLACK);
    put_text(x + w - os_text_width(OSF_MENU, t), 25, OSF_MENU, on ? OS_WHITE : OS_BLACK, t);
}

/* "name=value" on row 48; returns where the next one starts */
static int item(int x, char const *name, double v)
{
    char t[32];
    ev_num_text(v, 10, NEG, t, sizeof t);
    x = put_text(x, 48, OSF_MENU, OS_BLACK, name);
    x = put_text(x, 48, OSF_MENU, OS_BLACK, "=");
    int w = put_text(x, 48, OSF_MENU, OS_BLACK, t) - x;
    return x + (w + 4 > 76 ? w + 4 : 76);
}

/* Rows 25 and 48: P(...)=p and the parameters. a, b: x or Lower and Upper as
   shown; on: the highlighted field (0.., -1 none) */
static void header(double a, double b, double p, int on)
{
    int tail = st[dsel].tail, x;
    char z = zmode() ? 'Z' : 'X', t[8];
    if(tail == TAIL_RANGE) {
        x = put_text(0, 25, OSF_MENU, OS_BLACK, "P(");
        field(x, 72, a, 6, on == 0);
        snprintf(t, sizeof t, "\x10%c\x10", z);
        x = put_text(x + 72, 25, OSF_MENU, OS_BLACK, t);
        field(x, 72, b, 6, on == 1);
        x += 72;
    }
    else {
        static char const sym[6] = { '\x10', 0, '\x12', '=', '<', '>' };
        snprintf(t, sizeof t, "P(%c%c", z, sym[tail]);
        x = put_text(0, 25, OSF_MENU, OS_BLACK, t);
        field(x, 72, a, 6, on == 0);
        x += 72;
    }
    x = put_text(x, 25, OSF_MENU, OS_BLACK, ")=");
    if(tail >= TAIL_LT) {
        /* CG100+ (G2): the whole-number step, the method line: P(X>12)=P(X>=13)= */
        char m[40], v[24];
        ev_num_text(tail == TAIL_GT ? a + 1 : a - 1, 10, NEG, v, sizeof v);
        snprintf(m, sizeof m, "P(%c%c%s)=", z, tail == TAIL_GT ? '\x12' : '\x10', v);
        x = put_text(x, 25, OSF_MENU, OS_BLACK, m);
    }
    field(x, 156, p, 12, on == nfields() - 1);

    dist_t D = params();
    double const v[3] = { D.a, D.b, D.c };
    int n = 0;
    for(int i = 0; i < info[dsel].nparam; i++)
        n = item(n, info[dsel].label[i], v[i]);
}

/* The big value under the table: 10 digits in the maths font, an exponent
   as x10 with it raised (measured: 8.399796064x10^-35) */
static void big_value(double v)
{
    char t[64];
    double a = fabs(v);
    num(v, t, sizeof t);
    char *ex = strchr(t, 'E');
    if(!ex && a > 0 && a < 0.01) {
        int e = (int)floor(log10(a));
        double m = v / pow(10, e);
        if(fabs(m) >= 9.9999999995) { e++; m = v < 0 ? -1 : 1; }
        num(m, t, sizeof t);
        ex = t + strlen(t);
        snprintf(ex, 8, "E%d", e);
    }
    if(ex) {
        int e = atoi(ex + 1 + (ex[1] == NEG));
        bool neg = ex[1] == NEG || e < 0;
        char d[8], *p = ex;
        snprintf(d, sizeof d, "%d", e < 0 ? -e : e);
        p += sprintf(p, "\xe6\xfc\xe6%c", neg ? 0xfe : 0xfd);
        for(char *q = d; *q; q++) p += sprintf(p, "\xe5%c", 0xc0 + *q - '0');
    }
    put_text(at_right(OS_W - 6) - os_text_width(OSF_MATH, t), at_bottom(168), OSF_MATH, OS_BLACK, t);
}

/* Data: List. The table: a row number, then x (or Lower and Upper) and the
   probability in 72-px cells 84 apart from x 48, four rows of 24 from 75,
   between two rules that turn in at the list's first and last rows */
static void draw_list_results(void)
{
    int nc = ncols(), vis = ln - ltop < 4 ? ln - ltop : 4;
    if(lsel < ltop) ltop = lsel;
    if(lsel > ltop + 3) ltop = lsel - 3;
    blank();
    status_bar();
    header(cell(lsel, 0), nc == 3 ? cell(lsel, 1) : 0, lres[lsel], -1);
    int right = 45 + 84 * nc, top = ltop ? 72 : 78, end = 71 + 24 * vis;
    if(ltop + vis >= ln) end -= 5;
    bar(36, top, 36, end, OS_BLACK);
    bar(right, top, right, end, OS_BLACK);
    if(!ltop) { bar(36, 78, 42, 78, OS_BLACK); bar(right - 6, 78, right, 78, OS_BLACK); }
    if(ltop + vis >= ln) { bar(36, end, 42, end, OS_BLACK); bar(right - 6, end, right, end, OS_BLACK); }
    for(int r = 0; r < vis; r++) {
        int i = ltop + r, y = 75 + 24 * r;
        char t[48];
        snprintf(t, sizeof t, "%d", i + 1);
        put_text(36 - os_text_width(OSF_MENU, t), y + 3, OSF_MENU, OS_BLACK, t);
        for(int c = 0; c < nc; c++) {
            bool on = (i == lsel && c == lcol);
            if(on) bar(48 + 84 * c, y, 119 + 84 * c, y + 20, OS_BLACK);
            field_text(cell(i, c), 6, t, sizeof t);
            put_text(120 + 84 * c - os_text_width(OSF_MENU, t), y + 3, OSF_MENU,
                     on ? OS_WHITE : OS_BLACK, t);
        }
    }
    big_value(cell(lsel, lcol));
    os_tabs(&img_dist_tabs_results);
}

static bool types_something(int k)
{
    switch(k) {
    case K_UP: case K_DOWN: case K_LEFT: case K_RIGHT: case K_OK: case K_EXE: case K_BACK:
    case K_HOME: case K_ON: case K_TOOLS: case K_SETTINGS: case K_CATALOG: case K_VARIABLE:
    case K_FORMAT: case K_PGUP: case K_PGDOWN: case K_PREVTAB: case K_NEXTTAB: case K_AC:
    case K_DEL:
        return false;
    default:
        return true;
    }
}

//--- Select List, List Editor ------------------------------------------------

/* "Select List No." and "Save Probabilities in List" (measured): the Enter
   Value panel, rows 53-184; "List[1~26]:" and the number over a 2-row
   underline. A whole number 1-26 is taken, else "Out of Domain". */
static cursor_t lno;
static char const *lno_title;
static void (*lno_behind)(void);

static void draw_list_no(void)
{
    lno_behind();
    popup_dim();
    popup_frame(53, 132);
    put_text(at_mid_x(48), at_mid_y(67), OSF_MENU, OS_BLACK, lno_title);
    for(int x = 32; x <= 344; x += 2) px(at_mid_x(x), at_mid_y(108), OS_BLACK);
    put_text(at_mid_x(48), at_mid_y(115), OSF_MENU, OS_BLACK, "List[1~26]:");
    /* (empty: the OS shows only the cursor, no placeholder box) */
    if(m2_empty(lno.e)) bar(at_mid_x(288), at_mid_y(144), at_mid_x(290), at_mid_y(165), OS_BLACK);
    else m2_draw(lno.e, at_mid_x(288), at_mid_y(144), &lno);
    bar(at_mid_x(288), at_mid_y(168), at_mid_x(326), at_mid_y(169), OS_BLACK);
}

static int list_no(char const *title, void (*behind)(void))
{
    expr_t *e = m2_new(NULL, 0, false);
    lno.e = e;
    lno.pos = 0;
    lno_title = title;
    lno_behind = behind;
    int got = -1;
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
            if(!ev_value(ascii, &r)) { popup_message("Syntax ERROR", NULL, draw_list_no); continue; }
            if(r != floor(r) || r < 1 || r > VARS_LISTS) {
                popup_message(E_DOMAIN, NULL, draw_list_no);
                continue;
            }
            got = (int)r - 1;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); lno.e = e; lno.pos = 0; continue; }
        if(k == K_VARIABLE || k == K_CATALOG) continue;
        keypad_type(&lno, k);
    }
    key_wait_release();
    m2_free(e);
    return got;
}

/* The List Editor, the part of Statistics' that entering data needs: lines
   on columns 37..373 over rows 24-167, four lists of four rows, the value
   under them. */
static int ecol, erow, eleft, etop;
static expr_t const *ed_e;
static cursor_t const *ed_c;

static void draw_editor(void)
{
    if(ecol < eleft) eleft = ecol;
    if(ecol > eleft + 3) eleft = ecol - 3;
    if(erow < etop) etop = erow;
    if(erow > etop + 3) etop = erow - 3;
    blank();
    status_bar();
    int cw = 84 + FR_DR / 4, rh = 24 + FR_DB / 4, down = FR_DB / 8;
    for(int k = 0; k <= 4; k++) bar(37 + cw * k, 24, 37 + cw * k, at_bottom(167), OS_BLACK);
    bar(37, 46, at_right(373), 46, OS_BLACK);
    bar(37, 70, at_right(373), 70, OS_BLACK);
    put_text(0, 51, OSF_MENU, OS_BLACK, "SUB");
    char t[32];
    for(int k = 0; k < 4; k++) {
        int l = eleft + k, x = 38 + cw * k;
        double const *v;
        int n = list_read(l, &v);
        snprintf(t, sizeof t, "List %d", l + 1);
        put_text(x + (cw - 2) / 2 - os_text_width(OSF_MENU, t) / 2, 28, OSF_MENU, OS_BLACK, t);
        put_text(x + 6, 51, OSF_MENU, OS_BLACK, vars_list_sub(l));
        for(int r = 0; r < 4; r++) {
            int i = etop + r, y = 71 + rh * r;
            bool s = l == ecol && i == erow;
            if(s) bar(x, y, x + cw - 2, y + rh, OS_BLACK);
            if(i < n) {
                field_text(v[i], 8, t, sizeof t);
                put_text(x + cw - 4 - os_text_width(OSF_MENU, t), y + 4 + down, OSF_MENU,
                         s ? OS_WHITE : OS_BLACK, t);
            }
        }
    }
    for(int r = 0; r < 4; r++) {
        snprintf(t, sizeof t, "%d", etop + r + 1);
        put_text(38 - os_text_width(OSF_MENU, t), 75 + down + rh * r, OSF_MENU, OS_BLACK, t);
    }
    double const *v;
    if(ed_e) m2_draw(ed_e, 0, at_bottom(168), ed_c);
    else if(erow < list_read(ecol, &v)) big_value(v[erow]);
    os_tabs(&img_dist_tabs_setup);
}

/* Types into the cell; first: a key, or -1 to edit its value */
static void editor_enter(int first)
{
    double const *v;
    int n = list_read(ecol, &v);
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    ed_e = NULL;
    if(first == K_VARIABLE) {
        varmenu_whole_frame = true;
        varmenu_run(&c, draw_editor);
        varmenu_whole_frame = false;
        if(m2_empty(e)) { m2_free(e); return; }
    }
    else if(first >= 0) keypad_type(&c, first);
    else if(erow < n) {
        char t[32];
        num(v[erow], t, sizeof t);
        m2_insert_string(&c, t);
    }
    while(1) {
        ed_e = e;
        ed_c = &c;
        draw_editor();
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e)) break;
            char ascii[160];
            double r;
            m2_to_ascii(e, ascii, sizeof ascii);
            ed_e = NULL;
            if(!ev_value(ascii, &r)) { popup_message("Syntax ERROR", NULL, draw_editor); continue; }
            if(!vars_list_set(ecol, erow, r)) popup_message("Memory ERROR", NULL, draw_editor);
            else if(erow < VARS_LIST_MAX - 1) erow++;
            break;
        }
        if(k == K_HOME) go_home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        if(k == K_VARIABLE) {
            varmenu_whole_frame = true;
            varmenu_run(&c, draw_editor);
            varmenu_whole_frame = false;
            continue;
        }
        keypad_type(&c, k);
    }
    ed_e = NULL;
    m2_free(e);
}

static void list_editor(int l)
{
    ecol = l;
    erow = etop = 0;
    while(!go_home) {
        draw_editor();
        dupdate();
        int k = key_wait();
        double const *v;
        int n = list_read(ecol, &v);
        if(erow > n) erow = n;
        if(k == K_BACK || k == K_PREVTAB) break;
        if(k == K_HOME) go_home = true;
        else if(k == K_UP && erow > 0) erow--;
        else if(k == K_DOWN && erow < n && erow < VARS_LIST_MAX - 1) erow++;
        else if((k == K_LEFT && ecol > 0) || (k == K_RIGHT && ecol < VARS_LISTS - 1)) {
            ecol += k == K_LEFT ? -1 : 1;
            int m = list_read(ecol, &v);
            if(erow > m) erow = m;
        }
        else if(k == K_DEL && erow < n) {
            double *d = vars_list_data(ecol);
            memmove(d + erow, d + erow + 1, (n - erow - 1) * sizeof *d);
            vars_list_resize(ecol, n - 1);
        }
        else if(k == K_OK || k == K_EXE) editor_enter(-1);
        else if(k == K_VARIABLE || types_something(k)) editor_enter(k);
    }
}

/* OK on a List, L.List or U.List line */
static void list_field(int kind)
{
    static char const *const how[2] = { "Select List", "List Editor" };
    char title[12];
    snprintf(title, sizeof title, "%s:", line_label(kind));
    int r = small_popup(title, how, 2, -1, 0, behind_setup);
    if(r == 0) {
        int l = list_no("Select List No.", behind_setup);
        if(l >= 0) *list_of(kind) = l;
    }
    if(r == 1) list_editor(*list_of(kind));
}

//--- Input Descriptions -------------------------------------------------------

/* The OS's own lines, as offsets from 0x801a4800; the second 0: one line */
#define OSD(o) os_str(0x801a4800u + (o))
static uint16_t const desc_data[7][2] = {   /* DisplayZ x Lower Upper List L.List U.List */
    { 0x2f8, 0 }, { 0xcf, 0 }, { 0x11d, 0 }, { 0x134, 0 }, { 0x315, 0 }, { 0x328, 0 }, { 0x345, 0 } };
static uint16_t const desc_param[D_COUNT][3][2] = {
    [D_BINOMIAL]  = { { 0x20d, 0 }, { 0x22f, 0x249 } },
    [D_NORMAL]    = { { 0x108, 0 }, { 0xde, 0xf6 } },
    [D_POISSON]   = { { 0x259, 0 } },
    [D_GEOMETRIC] = { { 0x22f, 0x251 } },
    [D_HYPER]     = { { 0x269, 0x282 }, { 0x29d, 0x2b4 }, { 0x2d2, 0x2e5 } },
    [D_STUDENT]   = { { 0x14b, 0 } },
    [D_CHI2]      = { { 0x16a, 0x181 } },
    [D_F]         = { { 0x195, 0x1b1 }, { 0x1d0, 0x1ec } },
};

/* TOOLS > Input Descriptions: what each line of this Setup is, in a panel of
   five lines over an OK row (measured: rows 47-190, lines 18 apart from 61,
   UP and DOWN move one line) */
static void descriptions(void)
{
    int kind[12], nk = lines(kind), n = 0, top = 0;
    uint16_t text[24];
    for(int i = 0; i < nk; i++) {
        int k = kind[i];
        uint16_t const *d = k == R_DZ ? desc_data[0]
            : k == R_X ? desc_data[1] : k == R_LOWER ? desc_data[2] : k == R_UPPER ? desc_data[3]
            : k >= R_LIST ? desc_data[4 + k - R_LIST]
            : k >= R_P0 && k <= R_P2 ? desc_param[dsel][k - R_P0] : NULL;
        if(!d) continue;
        if(n) text[n++] = 0;
        text[n++] = d[0];
        if(d[1]) text[n++] = d[1];
    }
    key_wait_release();
    while(1) {
        behind_setup();
        popup_dim();
        popup_frame(47, 144);
        /* the OS's text panel's straight right side is 1 px further out */
        for(int y = 54; y <= 181; y++) {
            uint16_t *line = gint_vram + DWIDTH * (FR_Y + at_mid_y(y)) + FR_X + at_mid_x(0);
            memmove(line + 341, line + 340, 17 * sizeof *line);
        }
        bar(at_mid_x(353), at_mid_y(182), at_mid_x(354), at_mid_y(183), OS_WHITE);
        for(int r = 0; r < 5 && top + r < n; r++)
            if(text[top + r])
                put_text(at_mid_x(43), at_mid_y(61 + 18 * r), OSF_MENU, OS_BLACK, OSD(text[top + r]));
        if(n > 5) {
            int y0 = 61 + 89 * top / n, y1 = 61 + 89 * (top + 5) / n - 1, x = at_mid_x(351);
            for(int y = y0; y <= y1; y++) px(x, at_mid_y(y), OS_BLACK);
            for(int y = y0 + 1; y < y1; y++) {
                px(x - 1, at_mid_y(y), OS_BLACK);
                px(x + 1, at_mid_y(y), OS_BLACK);
            }
        }
        popup_row(160, true, false, false);
        popup_badge(40, 158, 0, true);
        put_text(at_mid_x(67), at_mid_y(160), OSF_MENU, OS_WHITE, "OK");
        dupdate();
        int k = key_wait();
        if(k == K_UP && top > 0) top--;
        if(k == K_DOWN && top + 5 < n) top++;
        if(k == K_HOME) go_home = true;
        if(k == K_OK || k == K_EXE || k == K_1 || k == K_BACK || k == K_AC || k == K_HOME) break;
    }
    key_wait_release();
}

static void draw_results(void)
{
    setup_t const *s = &st[dsel];
    if(s->list) { draw_list_results(); return; }
    blank();
    draw_graph();
    /* (the mark at the right of the full graph's bar hangs on the right) */
    if(full) os_strip(0, &img_dist_status_full, 300);
    else os_status(&img_dist_status_res);

    if(s->tail == TAIL_RANGE) header(vx(s->lo), vx(s->hi), prob, focus);
    else header(vx(s->x), 0, prob, focus);

    if(full) image(at_right(325), at_bottom(213), &img_dist_corner);
    else os_tabs(&img_dist_tabs_results);
}

/* Behind "Enter Value" the status bar is the plain one again */
static void behind_value(void)
{
    draw_results();
    status_bar();
}

/* Type a new value into the highlighted field. On the probability this is
   the inverse calculation. */
static void edit_result(int first)
{
    setup_t *s = &st[dsel];
    bool on_p = focus == nfields() - 1;
    /* the inverse: not for X= (nor CG100+'s X<, X>), and for a range only Normal's central one */
    if(on_p && (s->tail == TAIL_EQ || s->tail >= TAIL_LT || (s->tail == TAIL_RANGE && dsel != D_NORMAL))) return;
    expr_t *e = m2_new(NULL, 0, false);
    if(popup_value("Enter Value", e, behind_value, first) && !m2_empty(e)) {
        char ascii[160];
        m2_to_ascii(e, ascii, sizeof ascii);
        double v;
        static char const *const ok[1] = { "OK" };
        if(!ev_value(ascii, &v))
            popup_ask("Syntax ERROR", ok, 1, draw_results);
        else if(on_p) {
            dist_t D = params();
            double r;
            if(s->tail == TAIL_RANGE) {
                if(dm_central(&D, v, &r)) {
                    s->lo = rawx(D.a - r);
                    s->hi = rawx(D.a + r);
                    prob = v;
                }
                else popup_ask("Argument ERROR", ok, 1, draw_results);
            }
            else if(dm_inverse(&D, s->tail, v, &r)) { s->x = rawx(r); prob = v; }
            else popup_ask("Argument ERROR", ok, 1, draw_results);
        }
        else {
            double *dst = s->tail == TAIL_RANGE ? (focus ? &s->hi : &s->lo) : &s->x;
            double old = *dst;
            *dst = rawx(v);
            char const *why = check();
            if(why) { *dst = old; popup_message(why, NULL, draw_results); }
            else compute();
        }
    }
    m2_free(e);
}

static void execute(void)
{
    char const *why = st[dsel].list ? compute_list() : check();
    if(why) { error_box(why); return; }
    if(!st[dsel].list) compute();
    focus = 0;
    full = false;
    screen = 2;
}

static void save_probabilities(void)
{
    int l = list_no("Save Probabilities in List", draw_results);
    if(l >= 0 && !list_write(l, lres, ln)) popup_message("Memory ERROR", NULL, draw_results);
}

/* TOOLS > View Window: the automatic window's settings, to look at (the OS
   takes typed values and then does not use them). y runs from -2/9 to 14/9 of
   the highest bar, and for a curve from -0.2 to 1.4 of its peak. */
static void view_window(void)
{
    win_t w = window();
    bool disc = dm_discrete(dsel);
    double turn = ev_angle == ANGLE_DEG ? 360 : ev_angle == ANGLE_GRA ? 400 : 2 * DM_PI;
    double const v[10] = { w.xmin, w.xmax, w.xstep, (w.xmax - w.xmin) / 378,
        w.peak * (disc ? -2.0 / 9 : -0.2), w.peak * (disc ? 14.0 / 9 : 1.4), w.ystep,
        0, turn, turn / 100 };
    /* "Pre-set Windows", x and y Minimum.. and T,theta ..: the OS's strings */
    static uint16_t const name[11] = { 0xb8, 0x104, 0x10e, 0x118, 0x120, 0x12c, 0x137, 0x142,
                                       0x14b, 0x158, 0x165 };
    popitem_t it[11];
    char t[10][24];
    for(int i = 0; i < 11; i++) {
        it[i].label = os_str(0x801a1e00u + name[i]);
        it[i].value = NULL;
        it[i].flags = i ? POP_VALUE : POP_CHEVRON;
        if(i) {
            if(v[i - 1] != 0 && fabs(v[i - 1]) < 0.01) field_text(v[i - 1], 10, t[i - 1], sizeof t[0]);
            else cut10(v[i - 1], t[i - 1], sizeof t[0]);
            it[i].value = t[i - 1];
        }
    }
    int sel = 0;
    full = true;            /* measured: the graph behind has no tab bar */
    while(1) {
        int r = menu("View Window", it, 11, sel, behind_value);
        if(r < 0 && popup_typed < 0) return;
        sel = r < 0 ? popup_from : r;
    }
}

//--- Menus -----------------------------------------------------------------------------

/* The two fraction pictures of the Fraction Result and FORMAT Key lists */
static uint32_t const frac_art[16] = { 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000,
    0x3ffe0000, 0x00000000, 0xffff8000, 0xffff8000, 0x00000000, 0x3ffe0000, 0x3ffe0000, 0x30060000,
    0x30060000, 0x3ffe0000, 0x3ffe0000 };
static uint32_t const mixed_art[16] = { 0x000fff80, 0x000fff80, 0x000c0180, 0x000c0180, 0x000fff80,
    0xff8fff80, 0xff800000, 0xffbfffe0, 0xffbfffe0, 0xff800000, 0xff8fff80, 0x000fff80, 0x000c0180,
    0x000c0180, 0x000fff80, 0x000fff80 };

/* (popup_art gets popup coordinates: at_mid_x/y make them the frame's) */
static void fraction_rows(int i, int y, bool sel)
{
    bits(at_mid_x(86), at_mid_y(y + 1), i ? mixed_art : frac_art, 16, i ? 27 : 17, sel ? OS_WHITE : OS_BLACK);
}

static void format_rows(int i, int y, bool sel)
{
    if(i) return;
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    int x = at_mid_x(0);
    y = at_mid_y(y);
    bits(x + 86, y + 1, frac_art, 16, 17, fg);
    put_text(x + 104, y, OSF_MENU, fg, "\xe6\x4f");     /* pi, root, <-> (placed as measured) */
    put_text(x + 115, y, OSF_MENU, fg, "\x86");
    put_text(x + 130, y, OSF_MENU, fg, "\xe6\x94");
    put_text(x + 150, y, OSF_MENU, fg, "Decimal");
}

/* A Settings submenu: n choices, a check on cur. Returns the one picked. */
static int choose(char const *title, char const *const *labels, int n, int cur, void (*behind)(void))
{
    popitem_t o[3];
    for(int i = 0; i < n; i++) {
        o[i].label = labels[i]; o[i].value = NULL;
        o[i].flags = POP_CHECK_ANY | (i == cur ? POP_CHECK : 0);
    }
    return menu(title, o, n, 0, behind);
}

/* SETTINGS (measured: the same ten rows on all three screens, and their
   lists). Angle, Grid, Axes and Label work. The number formats, background
   and key options show their lists but stay as they are. */
static void settings_menu(void (*behind)(void))
{
    static char const *const angles[3] = { "Degree", "Radian", "Gradian" };
    static char const *const grids[3] = { "On", "Off", "Line" };
    static char const *const axes[3] = { "On", "Off", "Scale" };
    int sel = 0;
    while(1) {
        int ai = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_GRA ? 2 : 1;
        popitem_t const items[10] = {
            { "Angle", angles[ai], POP_CHEVRON },
            { "Grid", grids[grid_mode], POP_CHEVRON },
            { "Axes", axes[axes_mode], POP_CHEVRON },
            { "Label", NULL, axis_names ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
            { "Display", "Norm1", POP_CHEVRON },
            { "Fraction Result", "\x01", POP_CHEVRON },
            { "Background", "None", POP_CHEVRON },
            { "\xa9" "10\xe6\xe9 Key", "\xe6\xf4\xe6\xf5\xe6\xe8", POP_CHEVRON },
            { "Show Option Numbers", NULL, POP_TOGGLE_ON },
            { "FORMAT Key", "Toggle", POP_CHEVRON },
        };
        sel = menu("Settings", items, 10, sel, behind);
        if(sel < 0) return;
        if(sel == 0) {
            static int const code[3] = { ANGLE_DEG, ANGLE_RAD, ANGLE_GRA };
            int c = choose("Settings > Angle", angles, 3, ai, behind);
            if(c >= 0) ev_angle = code[c];
        }
        if(sel == 1) {
            int c = choose("Settings > Grid", grids, 3, grid_mode, behind);
            if(c >= 0) grid_mode = c;
        }
        if(sel == 2) {
            int c = choose("Settings > Axes", axes, 3, axes_mode, behind);
            if(c >= 0) axes_mode = c;
        }
        if(sel == 3) axis_names = !axis_names;
        if(sel == 4) {
            static popitem_t const o[4] = {
                { "Fix", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Sci", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Norm", "Norm1", POP_CHEVRON | POP_CHECK_ANY | POP_CHECK },
                { "Engineer Symbol", NULL, POP_TOGGLE_OFF },
            };
            menu("Settings > Display", o, 4, 0, behind);
        }
        if(sel == 5) {
            static char const *const none[2] = { "", "" };
            popup_art = fraction_rows;
            popitem_t o[2] = { { none[0], NULL, POP_CHECK_ANY | POP_CHECK },
                               { none[1], NULL, POP_CHECK_ANY } };
            menu("Settings > Fraction Result", o, 2, 0, behind);
            popup_art = NULL;
        }
        if(sel == 6) {
            static char const *const o[2] = { "None", "Open" };
            choose("Settings > Background", o, 2, 0, behind);
        }
        if(sel == 7) {
            static char const *const o[3] = { "\xa9" "10\xe6\xe8 (Power)",
                "\xe6\xfb\xb5 (Sci Notation)", "\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)" };
            choose("Settings > \xa9" "10\xe6\xe9 Key", o, 3, 2, behind);
        }
        if(sel == 9) {
            static char const *const o[2] = { "", "Format Menu" };
            popup_art = format_rows;
            choose("Settings > FORMAT Key", o, 2, 0, behind);
            popup_art = NULL;
        }
    }
}

/* TOOLS on the results (measured menus): they lie over the graph with the
   plain status bar. With a list: Tail and Save Probabilities in List. */
static void results_tools(void)
{
    static popitem_t const tools[3] = { { "Edit/View Value", NULL, 0 }, { "Tail", NULL, POP_CHEVRON },
        { "View Window", NULL, 0 } };
    static popitem_t const ltools[2] = { { "Tail", NULL, POP_CHEVRON },
        { "Save Probabilities in List", NULL, 0 } };
    bool list = st[dsel].list;
    /* CG100+ (STW1): Conditions after Casio's rows (Binomial, Normal, Poisson, Geometric) */
    popitem_t lt[3] = { ltools[0], ltools[1], { "Conditions", NULL, 0 } };
    popitem_t vt[4] = { tools[0], tools[1], tools[2], { "Conditions", NULL, 0 } };
    bool ce = os_extras && dsel <= D_GEOMETRIC;
    int r = list ? menu("Tools", lt, 2 + ce, 0, draw_results)
                 : menu("Tools", vt, 3 + ce, 0, behind_value);
    if(ce && r == (list ? 2 : 3)) {
        sn_dist_conditions(dsel, st[dsel].p, st[dsel].lo, st[dsel].hi, st[dsel].tail == TAIL_RANGE && !list);
        return;
    }
    if(list && r >= 0) r++;
    if(list && r == 2) save_probabilities();
    else if(r == 2) view_window();
    if(!list && r == 0) edit_result(-1);
    if(r == 1) {
        /* here the tails are an ordinary list (measured: Tools > Tail) */
        popitem_t it[6];
        for(int i = 0; i < ntails(dsel); i++) {
            it[i].label = ""; it[i].value = NULL;
            it[i].flags = POP_CHECK_ANY | (i == st[dsel].tail ? POP_CHECK : 0);
        }
        popup_art = tail_rows;
        int old = st[dsel].tail;
        int t = menu("Tools > Tail", it, ntails(dsel), 0, list ? draw_results : behind_value);
        popup_art = NULL;
        if(t < 0) return;
        st[dsel].tail = t;
        char const *why = list ? compute_list() : check();
        if(why) {
            st[dsel].tail = old;
            popup_message(why, NULL, draw_results);
        }
        else if(!list) { focus = 0; compute(); }
    }
}

//--- Keys ------------------------------------------------------------------------------

static void enter_setup(void)
{
    screen = 1;
    row = rtop = 0;
}

static void key_select(int k)
{
    int n = nselect(), cur = xsel >= 0 ? D_COUNT + xsel : dsel;
    if(k == K_UP) cur = (cur + n - 1) % n;
    if(k == K_DOWN) cur = (cur + 1) % n;
    if(k == K_PGUP) cur = cur > 3 ? cur - 3 : 0;
    if(k == K_PGDOWN) cur = cur + 3 < n ? cur + 3 : n - 1;
    if(cur >= D_COUNT) xsel = cur - D_COUNT; else { xsel = -1; dsel = cur; }
    if(k >= 0 && (k == K_OK || k == K_EXE || k == K_RIGHT || k == K_NEXTTAB)) {
        if(xsel >= 0) { if(xq_dist(xsel, draw_select)) go_home = true; key_wait_release(); }
        else enter_setup();
    }
}

static void key_setup(int k)
{
    int kind[12], n = lines(kind);
    int kd = kind[row];
    if(k == K_BACK || k == K_PREVTAB) { screen = 0; return; }
    if(k == K_NEXTTAB) { execute(); return; }
    if(k == K_UP) row = (row + n - 1) % n;
    if(k == K_DOWN) row = (row + 1) % n;
    if(k == K_PGUP) row = row > 5 ? row - 5 : 0;
    if(k == K_PGDOWN) row = row + 5 < n ? row + 5 : n - 1;
    if(k == K_TOOLS) {
        /* CG100+ (Normal): the Formula Solver's two Normal forms, after Casio's item */
        static popitem_t const tools[3] = { { "Input Descriptions", NULL, 0 },
            { "Find x, P, \xe6\x4b or \xe6\x51", NULL, 0 }, { "Find \xe6\x4b and \xe6\x51", NULL, 0 } };
        popitem_t tl[8] = { tools[0], tools[1], tools[2], { "Conditions", NULL, 0 } };     /* CG100+ (STW1) */
        int nt = os_extras && dsel == D_NORMAL ? 3 : 1, ic = -1, ih = -1;
        if(os_extras && dsel <= D_GEOMETRIC) { tl[nt] = tl[3]; ic = nt++; }
        /* CG100+ (UX6): the binomial test from these numbers (Statistics' form, filled in) */
        if(os_extras && dsel == D_BINOMIAL && !st[dsel].list) { tl[nt] = (popitem_t){ "Hypothesis Test", NULL, 0 }; ih = nt++; }
        /* CG100+ (HOMES3): least n for P(at least one), the r-th success on trial n (x_eqx.c), after ux6's */
        int il = -1;
        if(os_extras && (dsel == D_BINOMIAL || dsel == D_GEOMETRIC)) {
            tl[nt] = (popitem_t){ "Least n", NULL, 0 }; il = nt++;
            tl[nt++] = (popitem_t){ "r-th Success", NULL, 0 };
        }
        int r = menu("Tools", tl, nt, 0, behind_setup);
        if(il >= 0 && (r == il || r == il + 1)) {
            if(xq_dist_tool(r - il, st[dsel].p[dsel == D_BINOMIAL ? 1 : 0], behind_setup)) go_home = true;
            return;
        }
        if(r >= 0 && r == ih) {
            setup_t const *s = &st[dsel];
            /* H1 is the question's ("changed", "increased"), not the Tail row's: it starts at p not equal */
            if(stat_binom_from(s->tail == TAIL_RANGE ? s->lo : s->x, s->p[0], s->p[1], 0)) go_home = true;
            return;
        }
        if(r >= 0 && r == ic) {
            sn_dist_conditions(dsel, st[dsel].p, st[dsel].lo, st[dsel].hi, st[dsel].tail == TAIL_RANGE && !st[dsel].list);
            return;
        }
        if(r == 0) descriptions();
        if(r == 1 && x_formula_form(XF_NORMAL1)) go_home = true;
        if(r == 2 && x_formula_form(XF_NORMAL2)) go_home = true;
        return;
    }
    bool go = (k == K_OK || k == K_EXE || k == K_RIGHT);
    if(kd == R_TAIL && go) {
        int t = tail_popup(behind_setup);
        if(t >= 0) st[dsel].tail = t;
    }
    else if(kd == R_DZ && go) {
        static char const *const on[2] = { "On", "Off" };
        int r = small_popup("DisplayZ:", on, 2, !st[dsel].dz, 0, behind_setup);
        if(r >= 0) st[dsel].dz = !r;
    }
    else if(kd == R_DATA && go) {
        static char const *const data[2] = { "List", "Variable" };
        int r = small_popup("Data:", data, 2, !st[dsel].list, 0, behind_setup);
        if(r >= 0) st[dsel].list = !r;
    }
    else if(list_of(kd) && go) list_field(kd);
    else if(kd == R_COLOUR && go) colour_popup();
    else if(kd == R_EXEC && (k == K_OK || k == K_EXE)) execute();
    else if(value_of(kd) && (go || types_something(k))) {
        int move = edit_line(kd, go ? -1 : k);
        if(move > 0 && row < n - 1) row++;
        if(move < 0 && row > 0) row--;
    }
}

static void key_list_results(int k)
{
    if(k == K_UP) lsel = (lsel + ln - 1) % ln;
    if(k == K_DOWN) lsel = (lsel + 1) % ln;
    if(k == K_PGUP) lsel = lsel > ltop ? ltop : lsel > 4 ? lsel - 4 : 0;
    if(k == K_PGDOWN) {
        int last = ltop + 3 < ln ? ltop + 3 : ln - 1;
        lsel = lsel < last ? last : lsel + 4 < ln ? lsel + 4 : ln - 1;
    }
    /* (measured: RIGHT past the last column goes on to the next row) */
    if(k == K_LEFT) {
        if(lcol > 0) lcol--;
        else if(lsel > 0) { lsel--; lcol = ncols() - 1; }
    }
    if(k == K_RIGHT) {
        if(lcol < ncols() - 1) lcol++;
        else if(lsel < ln - 1) { lsel++; lcol = 0; }
    }
    if(k == K_TOOLS) results_tools();
}

static void key_results(int k)
{
    if(k == K_BACK || k == K_PREVTAB) { screen = 1; return; }
    if(st[dsel].list) { key_list_results(k); return; }
    /* (measured: moving the highlight also puts the tab bar away) */
    if(k == K_LEFT && focus > 0) { focus--; full = true; }
    if(k == K_RIGHT && focus < nfields() - 1) { focus++; full = true; }
    if(k == K_OK) full = !full;
    else if(k == K_NEXTTAB) full = true;
    else if(k == K_TOOLS) results_tools();
    else if(k == K_EXE) edit_result(-1);
    else if(types_something(k)) edit_result(k);
}

static void dist_pack(void), dist_unpack(void);     /* SAVE1: at the end of this file */

os_next_t dist_run(void)
{
    if(!inited) { init_all(); dist_unpack(); }
    vars_app_hook(dist_pack);
    key_wait_release();
    while(1) {
        if(screen == 0) draw_select();
        else if(screen == 1) draw_setup(NULL, NULL);
        else draw_results();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_SETTINGS && screen == 2 && !st[dsel].list)
            full = true;                                    /* measured: the tab bar goes */
        if(k == K_SETTINGS)
            settings_menu(screen == 0 ? draw_select : screen == 1 ? behind_setup : behind_value);
        else if(screen == 0) key_select(k);
        else if(screen == 1) key_setup(k);
        else key_results(k);
        if(go_home) { go_home = false; return GO_HOME; }
    }
}

//--- SAVE1: Distribution's state in CG100P.VAR ------------------------------------------
/* The real OS keeps the distribution picked, every field and the lit line when
   Distribution is left (emulator, 2 Dec 2026). Results on show are worked out
   again from the same fields (no message if that now fails: Setup instead). */
#define DI_STATE 1

static void dist_pack(void)
{
    vpack_t w;
    vp_begin(&w, DI_STATE);
    for(int d = 0; d < D_COUNT; d++) {
        setup_t const *s = &st[d];
        vp_u8(&w, s->tail); vp_u8(&w, s->colour);
        vp_d(&w, s->x); vp_d(&w, s->lo); vp_d(&w, s->hi);
        for(int i = 0; i < 3; i++) vp_d(&w, s->p[i]);
        vp_u8(&w, s->dz); vp_u8(&w, s->list); vp_u8(&w, s->li); vp_u8(&w, s->llo); vp_u8(&w, s->lhi);
    }
    vp_u8(&w, dsel); vp_u8(&w, screen); vp_u8(&w, ltop); vp_u8(&w, row); vp_u8(&w, rtop);
    vp_u8(&w, axis_names); vp_u8(&w, grid_mode); vp_u8(&w, axes_mode);
    vp_end(&w, VA_APP_DIST);
}

static void dist_unpack(void)
{
    vread_t r;
    if(!vr_begin(&r, VA_APP_DIST, DI_STATE)) return;
    setup_t s2[D_COUNT];
    bool ok = true;
    for(int d = 0; d < D_COUNT; d++) {
        setup_t *s = &s2[d];
        memset(s, 0, sizeof *s);
        s->tail = vr_u8(&r); s->colour = vr_u8(&r);
        s->x = vr_d(&r); s->lo = vr_d(&r); s->hi = vr_d(&r);
        for(int i = 0; i < 3; i++) s->p[i] = vr_d(&r);
        s->dz = vr_u8(&r) != 0; s->list = vr_u8(&r) != 0;
        s->li = vr_u8(&r); s->llo = vr_u8(&r); s->lhi = vr_u8(&r);
        ok = ok && s->tail < ntails(d) && s->colour < 16 && s->li < VARS_LISTS && s->llo < VARS_LISTS
                && s->lhi < VARS_LISTS;
    }
    int ds = vr_u8(&r), sc = vr_u8(&r), lt = vr_u8(&r), rw = vr_u8(&r), rt = vr_u8(&r);
    int an = vr_u8(&r), gm = vr_u8(&r), am = vr_u8(&r);
    if(!ok || !vr_done(&r) || ds >= D_COUNT || sc > 2 || lt >= D_COUNT || rw > 12 || rt > rw || gm > 2 || am > 2)
        return;
    memcpy(st, s2, sizeof st);
    dsel = ds; ltop = lt; row = rw; rtop = rt;
    axis_names = an != 0; grid_mode = gm; axes_mode = am;
    screen = sc < 2 ? sc : 1;
    if(sc == 2 && !(st[dsel].list ? compute_list() : check())) {
        if(!st[dsel].list) compute();
        focus = 0;
        full = false;
        screen = 2;
    }
}
