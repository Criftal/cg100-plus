/* CG100+: the screens of the Vector and Matrix tabs (matrix_ui.h): the
   input window of a variable, the list's Tools menu, the dimension and row
   operation dialogs, the m x n template and the Ans window.

   The input window's geometry is measured on OS 02.20 (the manual's screen
   pictures): the name at (0, 24) in the maths font; columns 72 wide, 84
   apart from x 48, headed by their number over a rule at y 45; rows 24
   apart, their text from y 54; thin brackets at 10 outside the columns, from
   y 54; the lit entry's bar from y 51, 21 rows. */
#include "os.h"
#include "theme.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"
#include "vars.h"
#include "matrix.h"
#include "matrix_ui.h"
#include "err_assets.h"
#include "x_eqx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern bopti_image_t img_status_list, img_mod_shift, img_mod_alpha, img_mod_alock;
extern bopti_image_t img_tabs_vec, img_tabs_mat, img_calc_tabs;
extern bopti_image_t img_calc_status, img_calc_status_deg, img_calc_status_gra;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);
void popup_dim(void);

#define COL_X(j)  (48 + 84 * (j))
#define COL_W     72
#define ROW_Y(r)  (54 + 24 * (r))
#define VIS_COLS  ((at_right(OS_W) - 36) / 84)      /* 4 on the OS's screen */
#define VIS_ROWS  ((at_bottom(171) - 51) / 24)      /* 5 */
#define ENTRY_Y   at_bottom(168)
#define CH_FRAC_LINE 0xBB       /* the linear fraction mark that FRAC types here */

/* The window: a variable (slot >= 0) or an answer (read only) */
typedef struct {
    int slot;
    value_t const *ans;
    int r, c, top, left;
    expr_t *entry;          /* being typed, or NULL */
    cursor_t cur;
    expr_t **sym;           /* HOMES2: With Letters: the cells as typed, row by row (NULL: the numbers) */
} win_t;

static win_t *shown;        /* the window behind a popup */

static bool dims(win_t const *w, int *rows, int *cols)
{
    if(w->slot >= 0) return mat_var_dim(w->slot, rows, cols);
    if(!w->ans || !w->ans->obj) return false;
    *rows = mat_of(*w->ans)->rows;
    *cols = mat_of(*w->ans)->cols;
    return true;
}

static value_t entry_at(win_t const *w, int r, int c)
{
    if(w->slot >= 0) return mat_var_get(w->slot, r, c);
    ev_mat_t const *m = mat_of(*w->ans);
    return m->v[r * m->cols + c];
}

static void bar(int x0, int y0, int x1, int y1) { drect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1, OS_BLACK); }

static void centred(int mid, int y, uint16_t fg, char const *t)
{
    os_text(FR_X + mid - os_text_width(OSF_MENU, t) / 2, FR_Y + y, OSF_MENU, fg, t);
}

/* "more columns" arrows beside the first or last number: 11 x 10, blue */
static void arrow(int x, bool left)
{
    static uint16_t const bits[10] = { 0x060, 0x0e0, 0x1c0, 0x380, 0x7ff, 0x7ff, 0x380, 0x1c0, 0x0e0, 0x060 };
    for(int r = 0; r < 10; r++)
        for(int i = 0; i < 11; i++)
            if(bits[r] >> (10 - (left ? i : 10 - i)) & 1)
                gint_vram[DWIDTH * (FR_Y + 30 + r) + FR_X + x + i] = 0x001f;
}

static void window_draw(win_t *w)
{
    int rows = 0, cols = 0;
    dims(w, &rows, &cols);
    os_clear();
    /* an answer's window keeps Calculation's status bar (the square root and pi) */
    os_status(w->slot >= 0 ? &img_status_list : ev_angle == ANGLE_DEG ? &img_calc_status_deg
              : ev_angle == ANGLE_GRA ? &img_calc_status_gra : &img_calc_status);
    int mod = keypad_mod();
    if(mod == 1 || mod == 4) dimage(FR_X + 16, FR_Y, &img_mod_shift);
    else if(mod == 2) dimage(FR_X + 16, FR_Y, &img_mod_alpha);
    else if(mod == 3) dimage(FR_X + 16, FR_Y, &img_mod_alock);

    if(w->slot >= 0 && w->slot % 27 != VARS_ANS) {
        char name[2] = { 'A' + w->slot % 27, 0 };
        os_text(FR_X, FR_Y + 24, OSF_MATH, OS_BLACK, name);
    }
    else os_text(FR_X + 0, FR_Y + 30, OSF_MENU, OS_BLACK, "Ans");

    int vc = VIS_COLS, vr = VIS_ROWS;
    if(w->c < w->left) w->left = w->c;
    if(w->c >= w->left + vc) w->left = w->c - vc + 1;
    if(w->r < w->top) w->top = w->r;
    if(w->r >= w->top + vr) w->top = w->r - vr + 1;
    int nc = cols - w->left < vc ? cols - w->left : vc;
    int nr = rows - w->top < vr ? rows - w->top : vr;

    for(int j = 0; j < nc; j++) {
        char t[12];
        snprintf(t, sizeof t, "%d", w->left + j + 1);
        centred(COL_X(j) + COL_W / 2, 27, OS_BLACK, t);
        bar(COL_X(j), 45, COL_X(j) + COL_W - 1, 45);
    }
    if(w->left > 0) arrow(37, true);
    if(w->left + nc < cols) arrow(COL_X(nc - 1) + 60, false);
    /* the brackets: their ends only where the first or last row is on screen;
       the right one only beside the last column */
    bool at_top = w->top == 0, at_end = w->top + nr == rows;
    int y0 = at_top ? 54 : 48, y1 = at_end ? 54 + 24 * nr - 12 : 48 + 24 * nr - 1;
    for(int side = 0; side < 2; side++) {
        if(side && w->left + nc < cols) break;
        int x = side ? COL_X(nc - 1) + COL_W + 9 : 38, x2 = side ? x - 6 : x;
        bar(x, y0, x, y1);
        if(at_top) bar(x2, y0, x2 + 6, y0);
        if(at_end) bar(x2, y1, x2 + 6, y1);
    }

    for(int i = 0; i < nr; i++) {
        char t[16];
        snprintf(t, sizeof t, "%d", w->top + i + 1);
        os_text(FR_X + 36 - os_text_width(OSF_MENU, t), FR_Y + ROW_Y(i), OSF_MENU, OS_BLACK, t);
        for(int j = 0; j < nc; j++) {
            int r = w->top + i, c = w->left + j;
            bool lit = r == w->r && c == w->c;
            if(lit) {
                bar(COL_X(j), ROW_Y(i) - 3, COL_X(j) + COL_W - 1, ROW_Y(i) + 17);
                theme_sel_rect(FR_X + COL_X(j), FR_Y + ROW_Y(i) - 3, FR_X + COL_X(j) + COL_W - 1, FR_Y + ROW_Y(i) + 17);
            }
            if(w->sym) {
                /* HOMES2: the cell as typed, cut to its column */
                char lt[48] = "";
                expr_t const *ce = w->sym[r * cols + c];
                if(ce && !m2_empty(ce)) m2_to_linear(ce, lt, sizeof lt);
                else strcpy(lt, "0");
                while(strlen(lt) > 1 && os_text_width(OSF_MENU, lt) > COL_W - 2) {
                    size_t l = strlen(lt) - 1;
                    lt[l] = 0;
                    uint8_t lead = l ? (uint8_t)lt[l - 1] : 0;
                    if(lead == 0x7f || lead == 0xe5 || lead == 0xe6 || lead == 0xe7 || lead == 0xf7 || lead == 0xf9) lt[l - 1] = 0;
                }
                os_text(FR_X + COL_X(j) + COL_W - os_text_width(OSF_MENU, lt), FR_Y + ROW_Y(i), OSF_MENU,
                        lit ? OS_WHITE : OS_BLACK, lt);
                continue;
            }
            value_t v = entry_at(w, r, c);
            vars_element_text(v.d, t, sizeof t);
            os_text(FR_X + COL_X(j) + COL_W - os_text_width(OSF_MENU, t), FR_Y + ROW_Y(i), OSF_MENU,
                    lit ? OS_WHITE : OS_BLACK, t);
        }
    }
    /* the line under the entries: what is being typed, or the lit entry in full */
    if(w->entry) m2_draw(w->entry, 0, ENTRY_Y, &w->cur);
    else if(rows && w->sym) {
        os_text(FR_X, FR_Y + ENTRY_Y + 3, OSF_MENU, 0x001f, "With Letters");
        expr_t const *ce = w->sym[w->r * cols + w->c];
        if(ce && !m2_empty(ce)) {
            int ew, up, down;
            m2_measure(ce, &ew, &up, &down);
            m2_draw(ce, at_right(378) - ew, down > 21 ? at_bottom(191) - down : ENTRY_Y, NULL);
        }
    }
    else if(rows) {
        expr_t *e = m2_new(NULL, 0, false);
        value_t v = entry_at(w, w->r, w->c);
        ev_show(v, v.exact ? 1 : 2, e);
        int ew, up, down;
        m2_measure(e, &ew, &up, &down);
        /* a stacked fraction stands higher */
        m2_draw(e, at_right(378) - ew, down > 21 ? at_bottom(191) - down : ENTRY_Y, NULL);
        m2_free(e);
    }
    os_tabs(w->slot < 0 ? &img_calc_tabs : w->slot >= 27 ? &img_tabs_vec : &img_tabs_mat);
}

static void window_behind(void) { window_draw(shown); }

//--- Dialogs ----------------------------------------------------------------------

static int menu(char const *title, char const *const *labels, int n, unsigned subs, void (*behind)(void))
{
    popitem_t it[5];
    for(int i = 0; i < n; i++) it[i] = (popitem_t){ labels[i], NULL, (subs >> i & 1) ? POP_CHEVRON : 0 };
    bool whole = popup_whole_frame;
    popup_whole_frame = true;           /* (it draws the line under the title) */
    int r = popup_list(title, it, n, 0, behind);
    popup_whole_frame = whole;
    return r;
}

static bool confirm(char const *title, void (*behind)(void))
{
    static char const *const ok[2] = { "OK", "Cancel" };
    popup_ask_title_y = 49;
    int r = popup_ask(title, ok, 2, behind);
    popup_ask_title_y = 45;
    return r == 0;
}

/* A line typed into e: its value, without touching Ans. 0 or the error code */
static int typed_value(expr_t const *e, value_t *out)
{
    char ascii[200];
    m2_to_ascii(e, ascii, sizeof ascii);
    value_t keep = ev_ans, other;
    expr_t *res = m2_new(NULL, 0, false);
    int rc = ev_line(ascii, res);
    if(!rc && mat_take_result(&other)) { mat_drop(&other); rc = EV_SYNTAX; }
    if(!rc) *out = ev_ans;
    ev_ans = keep;
    m2_free(res);
    return rc;
}

/* A badge greyed as the OS does on a row that takes typed numbers: the
   disc's outline stays solid and its inside is dithered. popup.c draws the
   solid badge; this reads it back. */
static void grey_badge(int y, int k, bool sel)
{
    uint16_t *at = gint_vram + DWIDTH * (OS_Y + y - 2) + OS_X + 40;
    uint16_t ink = sel ? OS_WHITE : OS_BLACK;
    uint32_t on[22] = { 0 }, disc[24] = { 0 };
    popup_badge(40, y - 2, k, sel);
    for(int r = 0; r < 22; r++) {
        int first = -1, last = -1;
        for(int i = 0; i < 24; i++)
            if(at[DWIDTH * r + i] == ink) {
                on[r] |= 1u << i;
                if(first < 0) first = i;
                last = i;
            }
        for(int i = first; i >= 0 && i <= last; i++) disc[r + 1] |= 1u << i;
    }
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            if(!(disc[r + 1] >> i & 1)) continue;
            bool edge = r == 0 || r == 21 || i == 0 || i == 23 || !(disc[r] >> i & 1) || !(disc[r + 2] >> i & 1)
                || !(disc[r + 1] >> (i - 1) & 1) || !(disc[r + 1] >> (i + 1) & 1);
            bool b = edge || ((on[r] >> i & 1) && !((i + r) & 1));
            at[DWIDTH * r + i] = b == !sel ? OS_BLACK : OS_WHITE;
        }
}

/* The "Confirm" button at x 259, 88 x 23: each row's left edge (its first and
   last pixel), mirrored on the right; lit, it is filled */
static void button(int y, bool lit)
{
    static uint8_t const edge[23][2] = { {8,43}, {6,7}, {4,5}, {3,4}, {2,3}, {2,2}, {1,1}, {1,1}, {0,0}, {0,0},
        {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {1,1}, {1,1}, {2,2}, {2,3}, {3,4}, {4,5}, {6,7}, {8,43} };
    for(int r = 0; r < 23; r++) {
        int a = edge[r][0], z = lit ? 43 : edge[r][1];
        drect(OS_X + 259 + a, OS_Y + y - 3 + r, OS_X + 259 + z, OS_Y + y - 3 + r, OS_BLACK);
        drect(OS_X + 346 - z, OS_Y + y - 3 + r, OS_X + 346 - a, OS_Y + y - 3 + r, OS_BLACK);
    }
    os_text(OS_X + 269, OS_Y + y + 1, OSF_MENU, lit ? OS_WHITE : OS_BLACK, "Confirm");
}

/* The OS's number form: a title at the top left, rows of values and Confirm,
   standing on the panel's foot */
typedef struct {
    char const *title;
    char const *const *labels;
    int n, sel;
    value_t *v;
    bool underline;                 /* the row operations' values have a line */
    void (*behind)(void);
} form_t;
static form_t const *formed;

static bool form_fresh = true;
static void form_draw(void)
{
    form_t const *f = formed;
    int y0 = f->n == 3 ? 94 : 116;
    /* (speed: the screen behind is drawn when the form opens and after a
       dialog over it, not on a highlight move) */
    if(form_fresh || OS_SLOW) {
    f->behind();
    popup_dim();
    }
    form_fresh = false;
    popup_frame(35, f->n == 3 ? 165 : 162);
    os_text(OS_X + 43, OS_Y + 45, OSF_MENU, OS_BLACK, f->title);
    for(int i = 0; i <= f->n; i++) {
        int y = y0 + 25 * i;
        bool s = i == f->sel;
        popup_row(y, s && i < f->n, i < f->n && !s && (i + 1 != f->sel || f->sel == f->n), false);
        if(i == 0 && !s) popup_row(y - 25, false, true, false);
        if(f->sel < f->n) grey_badge(y, i, s && i < f->n);
        else popup_badge(40, y - 2, i, false);
        if(i == f->n) { button(y, s); break; }
        uint16_t fg = s ? OS_WHITE : OS_BLACK;
        char t[24];
        vars_value_text(f->v[i].d, t, sizeof t);
        os_text(OS_X + 67, OS_Y + y, OSF_MENU, fg, f->labels[i]);
        int vw = os_text_width(OSF_MENU, t);
        os_text(OS_X + 336 - vw, OS_Y + y, OSF_MENU, fg, t);
        if(f->underline) drect(OS_X + 337 - vw, OS_Y + y + 18, OS_X + 334, OS_Y + y + 18, fg);
    }
}

/* Typing one of the form's values, in the error panel's frame over the form:
   "m:" and the field on the right. True on EXE. */
static bool form_value(char const *label, expr_t *e, int first)
{
    cursor_t c = { e, 0 };
    if(first >= 0) keypad_type(&c, first);
    char name[12];
    snprintf(name, sizeof name, "%s:", label);
    bool once = true, was_tall = false;
    int mod = -1;
    int keypad_mod(void);
    key_wait_release();
    while(1) {
        /* (speed: the form behind is drawn once; again when SHIFT or ALPHA
           changes in its status bar, or the number outgrows the panel) */
        int w_, up_, down_;
        m2_measure(e, &w_, &up_, &down_);
        bool tall = up_ + down_ > 21 || w_ > 260;
        if(keypad_mod() != mod || tall || was_tall || OS_SLOW) once = true;
        mod = keypad_mod(); was_tall = tall;
        if(once) {
        form_fresh = true;
        form_draw();
        popup_dim();
        form_fresh = true;      /* (and the form draws it all again after this dialog) */
        }
        once = false;
        for(int r = 0; r < ERR_H; r++)
            for(int x = 0; x < ERR_W; x++) {
                int i = r * ERR_W + x;
                PANEL_WHITE4(err_panel, i, x, ERR_W, ERR_X + x, ERR_Y + r)
                int p = (err_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
                if(p == 3 || (p == 2 && r > 20 && r < ERR_H - 14 && x > 10 && x < ERR_W - 15)) p = 1;
                if(p) gint_vram[DWIDTH * (OS_Y + ERR_Y + r) + OS_X + ERR_X + x] = p == 1 ? OS_WHITE : OS_BLACK;
            }
        os_text(OS_X + 48, OS_Y + 86, OSF_MENU, OS_BLACK, label[0] ? name : "");
        int w, up, down;
        m2_measure(e, &w, &up, &down);
        m2_draw(e, at_mid_x(w > 54 ? 324 - w : 270), at_mid_y(120), &c);
        drect(OS_X + 270, OS_Y + 144, OS_X + 326, OS_Y + 145, OS_BLACK);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) { key_wait_release(); return true; }
        if(k == K_BACK) { key_wait_release(); return false; }
        if(k == K_AC) { m2_clear(e); c = (cursor_t){ e, 0 }; continue; }
        keypad_type(&c, k);
    }
}

/* Up to three values: a number key (or EXE) types into the lit row, EXE there
   moves on, and EXE or OK on Confirm accepts. whole says which values must be
   whole numbers from 1. BACK or AC: false. */
static bool form(char const *title, char const *const *labels, int n, value_t *v, unsigned whole,
                 bool underline, bool vector, void (*behind)(void))
{
    form_t f = { title, labels, n, 0, v, underline, behind };
    form_fresh = true;
    key_wait_release();
    while(1) {
        formed = &f;
        form_draw();
        dupdate();
        int k = key_wait();
        if(k != K_UP && k != K_DOWN) form_fresh = true;
        bool digit = k == K_0 || k == K_1 || k == K_2 || k == K_3 || k == K_4 || k == K_5 || k == K_6
                     || k == K_7 || k == K_8 || k == K_9;
        if(f.sel == n) {                    /* on Confirm the badges pick rows */
            int pick = k == K_1 ? 0 : k == K_2 ? 1 : k == K_3 ? 2 : k == K_4 ? 3 : -1;
            if(pick == n || k == K_OK || k == K_EXE) {
                bool ok = true;
                for(int i = 0; i < n; i++) {
                    int64_t w;
                    if((whole >> i & 1) && (!ev_whole(v[i], &w) || w < 1 || w > VARS_MAT_MAX)) ok = false;
                }
                if(ok) { key_wait_release(); return true; }
                popup_message("Argument ERROR", NULL, behind);
                continue;
            }
            if(pick >= 0 && pick < n) { f.sel = pick; continue; }
        }
        if(k == K_UP) f.sel = (f.sel + n) % (n + 1);
        else if(k == K_DOWN) f.sel = (f.sel + 1) % (n + 1);
        else if(k == K_BACK || k == K_AC || k == K_TOOLS) break;
        else if(f.sel < n && (digit || k == K_EXE || k == K_OK || k == K_SHIFT || k == K_MINUS || k == K_DOT)) {
            expr_t *e = m2_new(NULL, 0, false);
            if(k == K_SHIFT) keypad_type(&(cursor_t){ e, 0 }, k);
            if(form_value(labels[f.sel], e, k == K_EXE || k == K_OK || k == K_SHIFT ? -1 : k) && !m2_empty(e)) {
                int rc = typed_value(e, &v[f.sel]);
                formed = &f;
                if(rc) popup_message(ev_message(rc), NULL, behind);
                else {
                    /* a vector keeps one row or one column: the other goes back to 1 */
                    if(vector && v[f.sel].d > 1) v[!f.sel] = ev_frac(1, 1);
                    f.sel++;
                }
            }
            m2_free(e);
        }
    }
    key_wait_release();
    return false;
}

/* "Dimension m×n": false if cancelled */
static bool ask_dim(int *rows, int *cols, int max, bool vector, void (*behind)(void))
{
    static char const *const l[2] = { "m", "n" };
    value_t v[2] = { ev_frac(*rows ? *rows : 1, 1), ev_frac(*cols ? *cols : 1, 1) };
    while(form("Dimension m" CH_MUL "n", l, 2, v, 3, false, vector, behind)) {
        *rows = (int)v[0].d;
        *cols = (int)v[1].d;
        if(*rows <= max && *cols <= max) return true;
        popup_message("Argument ERROR", NULL, behind);
    }
    return false;
}

/* [Dimension] on a variable: false if cancelled or not possible */
static bool set_dimension(int slot, void (*behind)(void))
{
    int r = 0, c = 0;
    mat_var_dim(slot, &r, &c);
    if(!ask_dim(&r, &c, VARS_MAT_MAX, slot >= 27, behind)) return false;
    if(slot >= 27 && r != 1 && c != 1) { popup_message("Dimension ERROR", NULL, behind); return false; }
    if(!mat_var_dimension(slot, r, c)) { popup_message("Memory ERROR", NULL, behind); return false; }
    return true;
}

//--- Row and column operations ----------------------------------------------------

/* The variable with row (or column) at inserted (add true) or deleted */
static void change_lines(win_t *w, bool row, int at, bool add)
{
    int rows, cols;
    if(!dims(w, &rows, &cols)) return;
    if(!add && (row ? rows : cols) == 1) return;
    int nr = rows + (row ? (add ? 1 : -1) : 0), nc = cols + (row ? 0 : (add ? 1 : -1));
    if(w->slot >= 27 && nr != 1 && nc != 1) { popup_message("Dimension ERROR", NULL, window_behind); return; }
    mat_begin();
    ev_mat_t *m = mat_new(nr, nc);
    if(!m) { popup_message("Memory ERROR", NULL, window_behind); return; }
    for(int i = 0; i < nr; i++)
        for(int j = 0; j < nc; j++) {
            int k = row ? i : j;
            if(add && k == at) continue;                       /* the new line: zeros */
            if(k >= at) k += add ? -1 : 1;
            m->v[i * nc + j] = mat_var_get(w->slot, row ? k : i, row ? j : k);
        }
    if(!mat_var_store(w->slot, m)) popup_message("Memory ERROR", NULL, window_behind);
    mat_begin();
    if(w->r >= nr) w->r = nr - 1;
    if(w->c >= nc) w->c = nc - 1;
}

/* Swap, *Row, *Row+, Row+ (rows counted from 1 in the dialogs) */
static void row_operation(win_t *w, int op)
{
    static char const *const l[4][3] = { { "m", "n", NULL }, { "k", "m", NULL }, { "k", "m", "n" }, { "m", "n", NULL } };
    static uint8_t const count[4] = { 2, 2, 3, 2 }, whole[4] = { 3, 2, 6, 3 };
    static char const *const titles[4] = {
        "Swap Row m\xE6\x94Row n", "k" CH_MUL "Row m\xE6\x91Row m",
        "k" CH_MUL "Row m+Row n\xE6\x91Row n", "Row m+Row n\xE6\x91Row n" };
    value_t v[3] = { ev_frac(1, 1), ev_frac(1, 1), ev_frac(1, 1) };
    if(!form(titles[op], l[op], count[op], v, whole[op], true, false, window_behind)) return;
    int rows, cols;
    if(!dims(w, &rows, &cols)) return;
    value_t k = ev_frac(1, 1);
    int m, n;
    if(op == 0 || op == 3) { m = (int)v[0].d; n = (int)v[1].d; }
    else if(op == 1) { k = v[0]; m = n = (int)v[1].d; }
    else { k = v[0]; m = (int)v[1].d; n = (int)v[2].d; }
    if(m > rows || n > rows) { popup_message("Argument ERROR", NULL, window_behind); return; }
    m--; n--;
    for(int j = 0; j < cols; j++) {
        value_t a = mat_var_get(w->slot, m, j), b = mat_var_get(w->slot, n, j);
        if(op == 0) { mat_var_put(w->slot, m, j, b); mat_var_put(w->slot, n, j, a); }
        else if(op == 1) mat_var_put(w->slot, m, j, ev_mul(k, a));
        else mat_var_put(w->slot, n, j, ev_add(b, ev_mul(k, a)));
    }
}

//--- The input window -------------------------------------------------------------

static void start_entry(win_t *w, bool with_value)
{
    w->entry = m2_new(NULL, 0, false);
    w->cur = (cursor_t){ w->entry, 0 };
    if(with_value) {
        value_t v = entry_at(w, w->r, w->c);
        ev_show(v, v.exact ? 1 : 2, w->entry);
        w->cur.pos = w->entry->n;
    }
}

static void end_entry(win_t *w)
{
    m2_free(w->entry);
    w->entry = NULL;
}

/* A key typed into the entry; the window types linearly, FRAC as a mark */
static bool type(win_t *w, int k)
{
    if(k == K_FRAC && keypad_mod() == 0) { m2_insert_char(&w->cur, CH_FRAC_LINE); return true; }
    return keypad_type(&w->cur, k);
}

/* EXE on a typed entry: stores it and moves along the row, then down */
static void commit(win_t *w)
{
    value_t v;
    if(!m2_empty(w->entry)) {
        int rc = typed_value(w->entry, &v);
        if(!rc && v.im) rc = EV_NONREAL;
        if(rc) { popup_message(ev_message(rc), NULL, window_behind); return; }
        mat_var_put(w->slot, w->r, w->c, v);
    }
    end_entry(w);
    int rows, cols;
    if(!dims(w, &rows, &cols)) return;
    if(w->c + 1 < cols) w->c++;
    else if(w->r + 1 < rows) { w->r++; w->c = 0; }
}

static bool letters_run(int slot);

/* True: HOME */
static bool tools(win_t *w)
{
    static char const *const mat_items[5] = { "Row Operation", "Row", "Column", "Edit", "With Letters" };
    static char const *const ops[4] = { "Swap", "*Row", "*Row+", "Row+" };
    static char const *const lines[3] = { "Delete", "Insert", "Add" };
    bool vct = w->slot >= 27;
    int first = vct ? 1 : 0;
    int s = menu("Tools", mat_items + first, (!vct && os_extras ? 5 : 4) - first, 7 >> first, window_behind);
    if(s < 0) return false;
    s += first;
    if(s == 4) return letters_run(w->slot);          /* HOMES2 (CG100+ extras only) */
    if(s == 3) start_entry(w, true);
    else if(s == 0) {
        int op = menu("Tools > Row Operation", ops, 4, 0, window_behind);
        if(op >= 0) row_operation(w, op);
    }
    else {
        bool row = s == 1;
        int a = menu(row ? "Tools > Row" : "Tools > Column", lines, 3, 0, window_behind);
        if(a >= 0) change_lines(w, row, (row ? w->r : w->c) + (a == 2), a != 0);
    }
    return false;
}

//--- HOMES2: With Letters -----------------------------------------------------------
/* The matrix's own window, its cells typed as letters (k, x, 2a...) and kept as typed;
   TOOLS: Determinant, Inverse (x_eqx.c's Result tab: 2D, FORMAT, Show Working).
   A cell not typed here follows the matrix's number. Kept while CG100+ runs. */
static expr_t *let_cell[26][16];
static bool let_typed[26][16];
static int let_size[26];

static void letters_cells(expr_t **cell, int n, char *out, int size, expr_t *grid)
{
    int len = snprintf(out, size, "(");
    for(int r = 0; r < n; r++) {
        len += snprintf(out + len, size - len, "%s(", r ? "," : "");
        for(int c = 0; c < n; c++) {
            char t[120] = "0";
            if(cell[r * n + c] && !m2_empty(cell[r * n + c])) m2_to_ascii(cell[r * n + c], t, sizeof t);
            len += snprintf(out + len, size - len, "%s%s", c ? "," : "", t);
        }
        len += snprintf(out + len, size - len, ")");
    }
    snprintf(out + len, size - len, ")");
    cursor_t gc = { grid, 0 };
    m2_insert_grid(&gc, n, n);
    for(int i = 0; i < grid->n; i++) {
        if(grid->it[i].kind != IT_GRID) continue;
        for(int k = 0; k < n * n; k++) {
            expr_t *g = m2_grid_cell(&grid->it[i], k);
            cursor_t cc = { g, 0 };
            if(g && cell[k] && !m2_empty(cell[k])) m2_insert_expr(&cc, cell[k]);
            else if(g) m2_insert_char(&cc, '0');
        }
        break;
    }
}

static bool letters_run(int slot)
{
    int rows, cols;
    if(!mat_var_dim(slot, &rows, &cols)) return false;
    if(rows != cols || rows < 2 || rows > 4) {
        popup_message("Dimension ERROR", "A square matrix, 2x2 to 4x4", window_behind);
        return false;
    }
    int s = slot % 27, n = rows;
    if(let_size[s] != n) for(int i = 0; i < 16; i++) let_typed[s][i] = false;
    let_size[s] = n;
    for(int i = 0; i < n * n; i++) {
        if(let_typed[s][i] && let_cell[s][i]) continue;
        m2_free(let_cell[s][i]);
        let_cell[s][i] = m2_new(NULL, 0, false);
        value_t v = mat_var_get(slot, i / n, i % n);
        if(let_cell[s][i]) ev_show(v, v.exact ? 1 : 2, let_cell[s][i]);
    }
    win_t w = { .slot = slot, .sym = let_cell[s] };
    win_t *was = shown;
    shown = &w;
    bool home = false;
    key_wait_release();
    while(1) {
        window_draw(&w);
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { home = true; break; }
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&w.cur, k); continue; }
        int at = w.r * n + w.c;
        if(w.entry) {
            if(k == K_EXE || k == K_OK) {
                m2_free(w.sym[at]);
                w.sym[at] = m2_copy(w.entry, NULL, 0);
                let_typed[s][at] = true;
                end_entry(&w);
                if(w.c + 1 < n) w.c++;
                else if(w.r + 1 < n) { w.r++; w.c = 0; }
            }
            else if(k == K_BACK) end_entry(&w);
            else if(k == K_AC) { m2_clear(w.entry); w.cur = (cursor_t){ w.entry, 0 }; }
            else keypad_type(&w.cur, k);
            continue;
        }
        if(k == K_BACK) break;
        if(k == K_UP) w.r = (w.r + n - 1) % n;
        else if(k == K_DOWN) w.r = (w.r + 1) % n;
        else if(k == K_LEFT || k == K_RIGHT) {
            at = (at + (k == K_RIGHT ? 1 : n * n - 1)) % (n * n);
            w.r = at / n;
            w.c = at % n;
        }
        else if(k == K_TOOLS) {
            static char const *const it[3] = { "Determinant", "Inverse", "Edit" };
            int c = menu("Tools", it, 3, 0, window_behind);
            if(c == 2 || c < 0) { if(c == 2) { w.entry = m2_copy(w.sym[at], NULL, 0); w.cur = (cursor_t){ w.entry, w.entry->n }; } continue; }
            if(c == 1 && n > 3) { popup_message("Dimension ERROR", "Inverse: 2x2 or 3x3", window_behind); continue; }
            static char cells[1100];
            expr_t *grid = m2_new(NULL, 0, false);
            if(!grid) continue;
            letters_cells(w.sym, n, cells, sizeof cells, grid);
            bool h = xq_matrix(c == 1, 'A' + s, cells, grid, window_behind);
            m2_free(grid);
            key_wait_release();
            if(h) { home = true; break; }
        }
        else if(k == K_EXE || k == K_OK) { w.entry = m2_copy(w.sym[at], NULL, 0); w.cur = (cursor_t){ w.entry, w.entry->n }; }
        else if(k == K_DEL || k == K_AC) { m2_clear(w.sym[at]); let_typed[s][at] = true; }
        else if(k != K_FORMAT && k != K_SETTINGS && k != K_VARIABLE && k != K_CATALOG) {
            w.entry = m2_new(NULL, 0, false);
            w.cur = (cursor_t){ w.entry, 0 };
            if(!keypad_type(&w.cur, k) || m2_empty(w.entry)) end_entry(&w);
        }
    }
    if(w.entry) end_entry(&w);
    shown = was;
    key_wait_release();
    return home;
}

/* Runs the window until BACK or OK; true if HOME was pressed */
static bool window_run(int slot, value_t const *ans)
{
    win_t w = { .slot = slot, .ans = ans };
    shown = &w;
    bool home = false;
    key_wait_release();
    while(1) {
        window_draw(&w);
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { home = true; break; }
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&w.cur, k); continue; }
        if(w.entry) {
            if(k == K_EXE || k == K_OK) { commit(&w); continue; }
            if(k == K_BACK) { end_entry(&w); continue; }
            if(k == K_AC) { m2_clear(w.entry); w.cur = (cursor_t){ w.entry, 0 }; continue; }
            type(&w, k);
            continue;
        }
        int rows, cols;
        if(!dims(&w, &rows, &cols)) break;
        if(k == K_BACK || k == K_OK) break;
        if(k == K_UP) w.r = (w.r + rows - 1) % rows;
        else if(k == K_DOWN) w.r = (w.r + 1) % rows;
        else if(k == K_LEFT || k == K_RIGHT) {         /* on to the next row */
            int n = rows * cols, at = w.r * cols + w.c;
            at = (at + (k == K_RIGHT ? 1 : n - 1)) % n;
            w.r = at / cols;
            w.c = at % cols;
        }
        else if(slot < 0) continue;
        else if(k == K_TOOLS) { if(tools(&w)) { home = true; break; } }
        else if(k != K_EXE && k != K_AC && k != K_DEL && k != K_FORMAT && k != K_SETTINGS
                && k != K_VARIABLE && k != K_CATALOG) {
            start_entry(&w, false);
            if(!type(&w, k) || m2_empty(w.entry)) end_entry(&w);
        }
    }
    if(w.entry) end_entry(&w);
    shown = NULL;
    key_wait_release();
    return home;
}

//--- Calculate's calls ------------------------------------------------------------

bool mat_ui_list_key(bool vct, int i, int key, void (*behind)(void))
{
    if(key != K_OK && key != K_EXE && key != K_RIGHT && key != K_TOOLS) return false;
    vars_init();
    int slot = MAT_SLOT(vct, i), rows, cols;
    bool have = mat_var_dim(slot, &rows, &cols);
    if(key == K_TOOLS) {
        static char const *const items[4] = { "Dimension", "CSV", "Delete", "Delete All" };
        static char const *const vitems[4] = { "Dimension", "Delete", "Delete All", "Lines & Planes" };
        static char const *const csv[2] = { "Load", "Save As" };
        int s = vct ? menu("Tools", vitems, os_extras ? 4 : 3, 0, behind) : menu("Tools", items, 4, 2, behind);
        if(vct && s == 3) return xq_vectors(behind);        /* HOMES2 (CG100+ extras only) */
        if(!vct && s > 0) {
            /* CSV files are not read or written yet */
            if(s == 1) menu("Tools > CSV", csv, 2, 0, behind);
            s--;
            if(s == 0) return false;
        }
        if(s == 0 && set_dimension(slot, behind)) return window_run(slot, NULL);
        if(s == 1 && have && confirm(vct ? "Delete Vector?" : "Delete Matrix?", behind)) mat_var_store(slot, NULL);
        if(s == 2 && confirm(vct ? "Delete All Vectors?" : "Delete All Matrices?", behind))
            for(int k = 0; k <= VARS_ANS; k++) mat_var_store(MAT_SLOT(vct, k), NULL);
        return false;
    }
    if(!have && !set_dimension(slot, behind)) return false;
    return window_run(slot, NULL);
}

void mat_ui_window(value_t const *v) { window_run(-1, v); }

void mat_ui_template(cursor_t *c, void (*behind)(void))
{
    int rows = 0, cols = 0;
    if(ask_dim(&rows, &cols, 6, false, behind)) m2_insert_grid(c, rows, cols);
}
