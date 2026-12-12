/* CG100+: the System app. "System Manager" is drawn like OS 02.20's (status
   bar; title in the maths font, blue, at y 24; rows of 24 px from y 48 with
   an icon at x 0, the name at x 36 and a chevron at x 360; the selected row
   is a black bar to x 378 with white text; 9 rows, so it scrolls, with a
   scrollbar at x 380-382). CG100+'s Full Screen sits in Display Settings. */
#include "os.h"
#include "osfont.h"
#include "sys_assets.h"
#include "theme.h"
#include "settings.h"
#include "batt.h"
#include "batlog.h"
#include "badges.h"
#include "vars.h"
#include "advanced.h"
#include <string.h>

#define BATT_ASK_H 159          /* measured (bat2_ref/bat_confirm.png) */

extern bopti_image_t img_sys_status;
void calc_save_settings(void);

/* APPS1: OS 02.20 has ten rows (Capture Format between CSV Format and User
   Name; emulator, tests/apps1_ref/sys_manager_*.png); the list keeps its place
   when the app is left and opened again (measured), until CG100+ restarts. */
/* SET2: with CG100+'s extras an eleventh row, CG100+ (its own settings, grouped: cg_page), after
   Casio's ten, so theirs keep their places */
#define ROWS_ALL 11
#define ROWS (os_extras ? 11 : 10)
#define VIS  7
static char const *const names[ROWS_ALL] = { "Reset", "Version", "Language", "Country",
    "Display Settings", "Power Properties", "Battery Settings", "CSV Format", "Capture Format", "User Name", "CG100+" };
/* which icon each row uses (sys_icons: 0-6 the OS's first seven, 7 CG100+'s, 8-10 cut in APPS1) */
static int const icon_of[ROWS_ALL] = { 0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 7 };
static int sel, top;

static void px(int x, int y, uint16_t c) { gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c; }

static void icon(int k, int y, bool hl)
{
    for(int r = 0; r < 24; r++)
        for(int c = 0; c < 32; c++) {
            uint16_t v = sys_icons[k][r][c];
            if(v == 0xffff) continue;
            if(hl) {
                int R = (v >> 11) << 3, G = ((v >> 5) & 63) << 2, B = (v & 31) << 3;
                int gr = R - G < 24 && G - R < 24 && G - B < 24 && B - G < 24;
                /* black and greys invert; BAT2: but the battery's black charge (measured:
                   bat2_ref/sysmenu_battery.png) */
                if(k == 6 && v == 0 && r >= 10 && r <= 17 && c >= 15 && c <= 21) ;
                else if(gr) v = 0xffff - v;
                else if((R > G ? R : G) < 140) v = 0xffff;       /* navy goes white */
            }
            px(c, y + r, v);
        }
}

/* APPS1: a lit icon as cut from the OS (the bar's black left out) */
static void icon_lit(int k, int y)
{
    for(int r = 0; r < 24; r++)
        for(int c = 0; c < 32; c++)
            if(sys_icons[k][r][c] != 0) px(c, y + r, sys_icons[k][r][c]);
}

static void chevron(int y, uint16_t c)
{
    for(int r = 0; r < 24; r++)
        for(int b = 0; b < 18; b++)
            if((sys_chevron[r] >> (17 - b)) & 1) px(at_right(360) + b, y + r, c);
}

/* 3 px scrollbar at x 380-382 over the rows (as Calculate's), hung on the
   right edge; its track ends the same distance above the bottom */
static void scrollbar(int n, int vis, int first)
{
    if(n <= vis) return;
    /* thumb length measured on the real screen (116 px for 7 of 9 rows);
       BOOT2: other lists in proportion (Power Properties: 3 of 4, 112 px) */
    int len = 116 * vis * 9 / (n * 7), t = 48 + (at_bottom(167) - len) * first / (n - vis), x = FR_X + at_right(381);
    drect(x, FR_Y + t, x, FR_Y + t + len - 1, OS_BLACK);
    drect(x - 1, FR_Y + t + 1, x - 1, FR_Y + t + len - 2, OS_BLACK);
    drect(x + 1, FR_Y + t + 1, x + 1, FR_Y + t + len - 2, OS_BLACK);
}

static void title(char const *t)
{
    os_clear();
    os_status(&img_sys_status);
    os_text(FR_X, FR_Y + 24, OSF_MATH, 0x001f, t);
}

/* APPS1: the System Manager's own scrollbar (measured on the real 10-row list:
   rows 48-163 for the first 7, 98-214 for the last): a 167-row track, the
   thumb from the share of rows above the view to the share up to its end; the
   middle column whole, the outer two a row shorter at each end */
static void mgr_scrollbar(int n, int vis, int first)
{
    int t = 48 + 167 * first / n, b = 48 + 167 * (first + vis) / n - 1, x = FR_X + at_right(381);
    b += FR_DB * (first + vis) / n;
    drect(x, FR_Y + t, x, FR_Y + b, OS_BLACK);
    drect(x - 1, FR_Y + t + 1, x - 1, FR_Y + b - 1, OS_BLACK);
    drect(x + 1, FR_Y + t + 1, x + 1, FR_Y + b - 1, OS_BLACK);
}

static void draw_manager(void)
{
    title("System Manager");
    for(int i = top; i < top + VIS && i < ROWS; i++) {
        int y = 48 + 24 * (i - top);
        bool hl = i == sel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
        }
        /* (APPS1's three icons have their lit pictures too: 11-13, as cut; and
           Language's, 14: the rule below is 15 pixels off for it, measured) */
        if(icon_of[i] >= 8 && hl) icon_lit(icon_of[i] + 3, y);
        else if(icon_of[i] == 2 && hl) icon_lit(14, y);
        else if(icon_of[i] >= 0) icon(icon_of[i], y, hl);
        os_text(FR_X + 36, FR_Y + y, OSF_MATH, fg, names[i]);
        chevron(y, fg);
    }
    mgr_scrollbar(ROWS, VIS, top);
}

/* System Manager > Display Settings: the OS has one item, Backlight Level. SET2: CG100+'s
   Full Screen and Theme, which followed it, are in System > CG100+ (cg_page): the page is Casio's */
#define PROWS 1
static int psel;
static char const *const pnames[PROWS] = { "Backlight Level" };

void popup_toggle(int x, int y, bool on, uint16_t c);

#ifndef M2_HOST
#include "backlight.h"
#else
#define BACKLIGHT_MAX 34
static int sim_bl = 29;
static bool backlight_init(void) { return true; }
static int backlight_get(void) { return sim_bl; }
static void backlight_set(int l) { sim_bl = l; }
static int backlight_from_os_level(int l) { int t[6] = {0, 20, 24, 29, 31, 34}; return t[l]; }
#endif

/* Backlight Level: Casio's own page (cut from the real OS through Screen
   Receiver: bl_a = the page at level 1, bl_z = the slider band at level 5;
   any dot position rebuilds the real frames exactly). CG100+ has 34 steps
   where the OS has 5; the dot moves in finer steps along the same track. */
extern bopti_image_t img_bl_a, img_bl_z;

static void draw_backlight(int level)
{
    /* the page is frame-anchored: status bar and body grow with Full Screen */
    os_clear();
    drect(FR_X, FR_Y, FR_X + FR_W - 1, FR_Y + 22, OS_BLACK);
    dimage(FR_X, FR_Y, &img_bl_a);
    int left = 66 + (level - 1) * 240 / (BACKLIGHT_MAX - 1);   /* dot's left column: 66 .. 306 */
    if(left - 3 > 0) dsubimage(FR_X, FR_Y + 96, &img_bl_z, 0, 0, left - 3, 24, DIMAGE_NONE);
    drect(FR_X + left - 3, FR_Y + 96, FR_X + left + 14, FR_Y + 119, OS_WHITE);
    dsubimage(FR_X + left, FR_Y + 96, &img_bl_a, 66, 96, 12, 24, DIMAGE_NONE);
}

static os_next_t backlight_page(void)
{
    if(!backlight_init()) return GO_QUIT;
    int level = os_backlight > 0 ? os_backlight : backlight_get();
    if(level < 1) level = backlight_from_os_level(3);
    int start = level;
    os_next_t next = GO_QUIT;
    while(1) {
        draw_backlight(level);
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { next = GO_HOME; break; }
        if(k == K_BACK || k == K_OK || k == K_EXE) break;
        if(k == K_LEFT && level > 1) backlight_set(--level);
        if(k == K_RIGHT && level < BACKLIGHT_MAX) backlight_set(++level);
    }
    if(level != start) { os_backlight = level; calc_save_settings(); }
    return next;
}

static void draw_display(void)
{
    title("Display Settings");
    for(int i = 0; i < PROWS; i++) {
        int y = 48 + 24 * i;
        bool hl = i == psel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(382), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(382), FR_Y + y + 23);
        }
        os_text(FR_X + 8, FR_Y + y, OSF_MATH, fg, pnames[i]);
        chevron(y, fg);
    }
}

/* THEME2: Display Settings > Theme: a full-screen picker (Sayer 8 Dec: "a proper
   selector rather than the drop down"). Each theme is a card, a small HOME in
   that theme's own colours (status bar, a lit tile, icons in its icon colours,
   labels in its ink), with its name under it; three cards a row, two rows in
   view, scrolling (a scrollbar as System's lists). The arrows move, OK or EXE
   applies the theme (at once, saved), BACK leaves it as it was; the theme in
   use has Casio's check before its name, the card in focus a frame and its
   name on a lit bar. The cards are never mapped by the theme in use
   (theme_raw_rect). A palette with extras (Femboy) is listed after every
   other (Sayer: "at the very bottom of the themes"), so a theme added later
   (its index after Femboy's: the saved value never changes) goes above it. */
#define TP_COLS 3
#define TP_VIS  2
#define TP_CW   128             /* a cell: the card and its name */
#define TP_CH   84
#define TP_W    112             /* a card */
#define TP_H    60
#define TP_MAX  48

/* a card's colour: never one of the theme layer's tags (theme.h) */
static uint16_t tp_c(uint16_t c)
{
    return c == TH_T_DIM || c == TH_T_SEL || c == TH_T_SEL_INK || c == TH_T_INK || c == TH_T_GRID ? c ^ 0x0020 : c;
}
static void tp_rect(int x0, int y0, int x1, int y1, uint16_t c)
{
    drect(FR_X + x0, FR_Y + y0, FR_X + x1, FR_Y + y1, tp_c(c));
}
static void tp_px(int x, int y, uint16_t c) { px(x, y, tp_c(c)); }

/* A small HOME in theme t's colours, its top-left corner at x, y (frame) */
static void theme_card(int t, int x, int y)
{
    palette_t const *p = &palettes[t];
    tp_rect(x, y, x + TP_W - 1, y + TP_H - 1, p->bg);
    /* the status bar: a battery, the UK badge, the title */
    for(int i = 0; i < TP_W; i++) tp_rect(x + i, y, x + i, y + 8, theme_card_bar(t, i, TP_W));
    tp_rect(x + 3, y + 2, x + 6, y + 6, p->bar_ink);
    tp_rect(x + 4, y + 1, x + 5, y + 1, p->bar_ink);
    tp_rect(x + 10, y + 2, x + 19, y + 6, p->bar_ink);
    tp_rect(x + 12, y + 3, x + 17, y + 5, theme_card_bar(t, 14, TP_W));
    tp_rect(x + 46, y + 3, x + 65, y + 5, p->bar_ink);
    /* six tiles, the first lit; each an icon over its label */
    for(int k = 0; k < 6; k++) {
        int tx = x + 3 + 36 * (k % 3), ty = y + 11 + 24 * (k / 3);
        bool lit = k == 0;
        uint16_t lab = lit ? p->sel_ink : p->ink;
        if(lit) {
            tp_rect(tx, ty, tx + 33, ty + 22, p->sel);
            tp_px(tx, ty, p->bg); tp_px(tx + 33, ty, p->bg);
            tp_px(tx, ty + 22, p->bg); tp_px(tx + 33, ty + 22, p->bg);
        }
        int ix = tx + 11, iy = ty + 3;      /* the icon: 12 x 12 */
        switch(k) {
        case 0:         /* Calculate: x and + in the row's text colour, - in the orange's */
            for(int d = 0; d < 4; d++) { tp_px(ix + d, iy + d, lab); tp_px(ix + 3 - d, iy + d, lab); }
            tp_rect(ix + 7, iy + 1, ix + 10, iy + 2, lab);
            tp_rect(ix + 1, iy + 8, ix + 1, iy + 11, lab);
            tp_rect(ix, iy + 9, ix + 3, iy + 10, lab);
            tp_rect(ix + 7, iy + 9, ix + 10, iy + 10, p->ic2);
            break;
        case 1:         /* Equation: a curve over a filled part */
            for(int c = 0; c < 12; c++) {
                int h = c < 6 ? c * 2 : (11 - c) * 2;
                tp_px(ix + c, iy + 11 - h, p->ic1);
                if(c >= 6 && c < 9) tp_rect(ix + c, iy + 12 - h, ix + c, iy + 11, p->ic2);
            }
            break;
        case 2:         /* Statistics: bars */
            tp_rect(ix, iy + 7, ix + 2, iy + 11, p->ic1);
            tp_rect(ix + 4, iy + 3, ix + 6, iy + 11, p->ic2);
            tp_rect(ix + 8, iy, ix + 10, iy + 11, p->ic1);
            break;
        case 3:         /* Graph: axes and a curve */
            tp_rect(ix, iy + 6, ix + 11, iy + 6, p->ink);
            tp_rect(ix + 5, iy, ix + 5, iy + 11, p->ink);
            for(int c = 0; c < 12; c++) tp_px(ix + c, iy + 1 + (c - 6) * (c - 6) / 4, p->ic1);
            break;
        case 4:         /* Num Ineq: a < x < b */
            tp_rect(ix, iy + 4, ix + 2, iy + 7, p->ic2);
            tp_rect(ix + 4, iy + 4, ix + 6, iy + 7, p->ic1);
            tp_rect(ix + 8, iy + 2, ix + 10, iy + 7, p->ic3);
            break;
        default:        /* Spreadsheet: cells, one lit in the yellow's colour */
            for(int r = 0; r < 3; r++)
                for(int c = 0; c < 3; c++)
                    tp_rect(ix + 4 * c, iy + 1 + 4 * r, ix + 4 * c + 2, iy + 3 + 4 * r, r == 1 && c == 1 ? p->ic3 : p->ic1);
            break;
        }
        tp_rect(tx + 9, ty + 18, tx + 24, ty + 19, lab);
    }
}

/* the picker: draws the page (the focus k, the list scrolled to row top) */
static void draw_themes(int const *order, int n, int k, int top)
{
    title("Theme");
    for(int s = 0; s < TP_COLS * TP_VIS; s++) {
        int i = top * TP_COLS + s;
        if(i >= n) break;
        int t = order[i];
        int cx = (s % TP_COLS) * TP_CW, cy = 48 + (s / TP_COLS) * TP_CH;
        int x = cx + 8, y = cy + 2;
        bool f = i == k;
        /* the frame round the card: 2 px in the ink for the focus, else a grey rule */
        uint16_t fc = f ? OS_BLACK : 0x8410;
        int b = f ? 2 : 1;
        drect(FR_X + x - b, FR_Y + y - b, FR_X + x + TP_W - 1 + b, FR_Y + y + TP_H - 1 + b, fc);
        theme_card(t, x, y);
        theme_raw_rect(FR_X + x, FR_Y + y, FR_X + x + TP_W - 1, FR_Y + y + TP_H - 1);
        /* the name, on a lit bar for the focus; the theme in use checked */
        char const *nm = palettes[t].name;
        int ck = t == theme_cur ? 14 : 0;
        /* (a long name in the condensed font, so it stays under its card) */
        osfont_t nf = OSF_MENU;
        if(os_text_width(nf, nm) + ck > TP_W + 4) nf = OSF_NARROW;
        if(os_text_width(nf, nm) + ck > TP_W + 4) nf = OSF_SMALL;
        int ny = y + TP_H + 3, w = os_text_width(nf, nm);
        uint16_t fg = f ? OS_WHITE : OS_BLACK;
        if(f) {
            drect(FR_X + x - 2, FR_Y + ny - 1, FR_X + x + TP_W + 1, FR_Y + ny + 18, OS_BLACK);
            theme_sel_rect(FR_X + x - 2, FR_Y + ny - 1, FR_X + x + TP_W + 1, FR_Y + ny + 18);
        }
        int tx = x + (TP_W - w - ck) / 2;
        if(ck)
            for(int r = 0; r < 7; r++)
                for(int c = 0; c < 10; c++)
                    if((check_bits[r] >> (15 - c)) & 1) px(tx + c, ny + 5 + r, f ? OS_WHITE : 0x001f);
        os_text(FR_X + tx + ck, FR_Y + ny + (nf == OSF_MENU ? 0 : nf == OSF_NARROW ? 1 : 4), nf, fg, nm);
    }
    int rows = (n + TP_COLS - 1) / TP_COLS;
    scrollbar(rows, TP_VIS, top);
}

/* Returns 1: back to Display Settings, 0: HOME */
static int theme_page(void)
{
    int order[TP_MAX], n = 0, k = 0;
    for(int pass = 0; pass < 2; pass++)
        for(int i = 0; i < theme_count && n < TP_MAX; i++)
            if(!palettes[i].extras == !pass) order[n++] = i;
    for(int i = 0; i < n; i++) if(order[i] == theme_cur) k = i;
    int rows = (n + TP_COLS - 1) / TP_COLS, top = k / TP_COLS - (k / TP_COLS >= TP_VIS ? TP_VIS - 1 : 0);
    if(top > rows - TP_VIS) top = rows - TP_VIS;
    if(top < 0) top = 0;
    key_wait_release();
    while(1) {
        draw_themes(order, n, k, top);
        dupdate();
        int key = key_wait();
        if(key == K_HOME) return 0;
        if(key == K_BACK) return 1;
        if(key == K_OK || key == K_EXE) {
            int t = order[k];
            if(t != theme_cur) {
                set_v[SI_THEME] = t;
                theme_set(t);
                calc_save_settings();
            }
            return 1;
        }
        if(key == K_LEFT && k > 0) k--;
        if(key == K_RIGHT && k < n - 1) k++;
        if(key == K_UP && k >= TP_COLS) k -= TP_COLS;
        if(key == K_DOWN && k / TP_COLS < rows - 1) k = k + TP_COLS < n ? k + TP_COLS : n - 1;
        if(k / TP_COLS < top) top = k / TP_COLS;
        if(k / TP_COLS >= top + TP_VIS) top = k / TP_COLS - TP_VIS + 1;
    }
}

static os_next_t display_page(void)
{
    psel = 0;
    while(1) {
        draw_display();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;      /* back to the manager */
        if(k == K_OK || k == K_EXE || k == K_RIGHT)
            if(backlight_page() == GO_HOME) return GO_HOME;
    }
}

/* BAT1: System Manager > Power Properties, as OS 02.20's (tests/bat1_ref/):
   two rows of two lines, the name and under it the value, right-aligned; the
   selected row is a black bar with a chevron after the value. OK opens the
   choices in Casio's list popup (the current one checked, the bar on the first).
   The settings are the OS's own (keywait.c reads and writes them), so they
   are the same in and out of CG100+.
   BOOT1: a third row, CG100+'s own (only with its extras, as Display
   Settings' Full Screen and Theme): Start in CG100+, Off or On (settings.c,
   settings_start_sync: the loader's start flag).
   BOOT2: a fourth, Boot Screen, Off or On (On for a fresh CG100+): CG100+'s
   boot and power-off pictures (keywait.c). Four rows of 48 px do not fit, so
   with the extras the page shows three and scrolls a row at a time, with the
   scrollbar of the System Manager's list. */
#define WVIS 3
static int wsel, wtop;
static char const *const wnames[2] = { "Auto Power Off:", "Backlight:" };
static int wrows(void) { return 2; }       /* SET2: Start in CG100+ and Boot Screen are in System > CG100+ */
static char const *const off_names[2] = { "10 Min.", "60 Min." };
static int const off_ms[2] = { 600000, 3600000 };
static char const *const dim_names[3] = { "30 Sec.", "1 Min.", "3 Min." };
static int const dim_ms[3] = { 30000, 60000, 180000 };

static int choice(int ms, int const *table, int n)
{
    for(int i = 0; i < n; i++) if(table[i] == ms) return i;
    return 0;
}

static void draw_power(void)
{
    title("Power Properties");
    for(int i = wtop; i < wrows() && i < wtop + WVIS; i++) {
        int y = 48 + 48 * (i - wtop);
        bool hl = i == wsel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        char const *v = i == 0 ? off_names[choice(os_off_ms(), off_ms, 2)] : dim_names[choice(os_dim_ms(), dim_ms, 3)];
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 47, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 47);
        }
        os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, wnames[i]);
        os_text(FR_X + at_right(360) - os_text_width(OSF_MATH, v), FR_Y + y + 24, OSF_MATH, fg, v);
        if(hl) chevron(y + 24, fg);
    }
    scrollbar(wrows(), WVIS, wtop);
}

static os_next_t power_page(int row)
{
    wsel = row; wtop = 0;
    while(1) {
        draw_power();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;      /* back to the manager */
        if(k == K_UP) wsel = (wsel + wrows() - 1) % wrows();
        if(k == K_DOWN) wsel = (wsel + 1) % wrows();
        if(wsel < wtop) wtop = wsel;
        if(wsel >= wtop + WVIS) wtop = wsel - WVIS + 1;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) {
            int n = wsel == 0 ? 2 : 3, cur = wsel == 0 ? choice(os_off_ms(), off_ms, 2) : choice(os_dim_ms(), dim_ms, 3);
            int p = popup_choose(wnames[wsel], wsel == 0 ? off_names : dim_names, n, cur, draw_power);
            if(p >= 0 && wsel == 0) os_set_off_ms(off_ms[p]);
            if(p >= 0 && wsel == 1) os_set_dim_ms(dim_ms[p]);
        }
    }
}

/* BAT2: System Manager > Battery Settings, as OS 02.20's (tests/bat2_ref/, its
   code at 0x8039E150): one row, the battery type, selected, with a chevron.
   OK opens Casio's list popup (the current type checked, the bar on the first
   row); the pick, even the same type, is asked again in the OS's Warning
   (strings 0x7FA, 0x7FB: "Battery capacity detection / depends on battery
   type. OK?", OK or Cancel); OK sets it as the OS's setter does (batt.c). The
   type is the OS's own: the same in and out of CG100+, and the thresholds of
   the battery icon follow it. */
static char const *const batt_names[2] = { "Alkaline batteries", "Ni-MH" };
/* CLK1: a second row, CG100+'s own (only with its extras, as Power Properties'
   Start in CG100+): Power Mode, the CPU clock (settings.c, lib/clock.h).
   Battery Saver: a slower CPU; Normal (the default): the OS's own clock, never
   touched; Fast: a faster CPU while CG100+ works, the OS's clock while it waits. */
static char const *const pm_names[3] = { "Battery Saver", "Normal", "Fast" };
static int bsel;
static int brows(void) { return os_extras ? 2 : 1; }   /* SET2: Power Mode is in System > CG100+; BATLOG1: Battery Log with the extras */

static void draw_battery(void)
{
    title("Battery Settings");
    for(int i = 0; i < brows(); i++) {
        int y = 48 + 24 * i;
        bool hl = i == bsel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        char const *pm = "Battery Log";       /* BATLOG1: row 1 with the extras */
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
        }
        os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, i == 0 ? batt_names[os_batt_type() == 2] : pm);
        if(hl) chevron(y, fg);
    }
}

/* the warning sign (gt_graph.c's, the same picture) */
static int8_t const warn_sign[19][3] = {
    {3,-1,-1}, {5,2,-1}, {7,4,-1}, {7,6,-1}, {8,6,0}, {8,7,1}, {9,7,1}, {9,8,1}, {9,8,1}, {9,8,1},
    {9,8,0}, {9,8,-1}, {9,7,0}, {8,7,1}, {8,6,0}, {7,6,-1}, {7,4,-1}, {5,2,-1}, {3,-1,-1},
};

/* the OS's question: true for OK */
static bool battery_ask(void)
{
    static char const *const labels[2] = { "OK", "Cancel" };
    int sel = 0;
    bool first = true;
    key_wait_release();
    while(1) {
        popup_under(draw_battery, &first);
        popup_frame(35, BATT_ASK_H);
        for(int r = 0; r < 19; r++)
            for(int k = -9; k <= 9; k++) {
                int d = k < 0 ? -k : k;
                if(d > warn_sign[r][0]) continue;
                gint_vram[DWIDTH * (OS_Y + 43 + r) + OS_X + 141 + k] =
                    d > warn_sign[r][1] || d <= warn_sign[r][2] ? OS_BLACK : 0xffe0;
            }
        os_text(OS_X + 157, OS_Y + 45, OSF_MENU, OS_BLACK, "Warning");
        for(int x = 32; x <= 344; x += 2) gint_vram[DWIDTH * (OS_Y + 71) + OS_X + x] = OS_BLACK;
        os_text(OS_X + 43, OS_Y + 76, OSF_MENU, OS_BLACK, "Battery capacity detection");
        os_text(OS_X + 43, OS_Y + 94, OSF_MENU, OS_BLACK, "depends on battery type. OK?");
        if(sel != 0) popup_row(138 - 25, false, true, false);     /* the rule over OK (measured) */
        for(int i = 0; i < 2; i++) {
            int y = 138 + 25 * i;
            popup_row(y, i == sel, false, false);
            popup_badge(40, y - 2, i, i == sel);
            os_text(OS_X + 67, OS_Y + y, OSF_MENU, i == sel ? OS_WHITE : OS_BLACK, labels[i]);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP || k == K_DOWN) sel ^= 1;
        if(k == K_1 || k == K_2) { sel = k == K_2; break; }
        if(k == K_OK || k == K_EXE) break;
        if(k == K_BACK || k == K_AC || k == K_LEFT) { sel = 1; break; }
    }
    key_wait_release();
    return sel == 0;
}

static os_next_t battery_page(void)
{
    bsel = 0;
    while(1) {
        draw_battery();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;      /* back to the manager */
        if(k == K_UP) bsel = (bsel + brows() - 1) % brows();
        if(k == K_DOWN) bsel = (bsel + 1) % brows();
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && bsel == 1) {
            if(batlog_page(title)) return GO_HOME;
        }
        else if(k == K_OK || k == K_EXE || k == K_RIGHT) {
            int p = popup_choose("Battery Settings:", batt_names, 2, os_batt_type() == 2, draw_battery);
            if(p >= 0 && battery_ask()) os_batt_set_type(p + 1);
        }
    }
}

//--- APPS1: Reset, Version, Language, Country, CSV Format, Capture Format, User Name -------------
/* Each page as OS 02.20 draws it (emulator frames, tests/apps1_ref/sys_*.png). CG100+
   runs in English for the United Kingdom only: picking another language or country,
   or a Reset of storage, says so plainly instead of pretending. */
void calc_reset_memory(void);
extern bopti_image_t img_sys_lang_art, img_sys_country_art, img_sys_country_art2, img_mod_alock;

/* the page's one row: its value, lit, with the chevron (as Battery Settings) */
/* System's Tools popups have the whole frame (measured: its bottom edge; as Distribution's) */
static int sys_list(char const *title, popitem_t const *it, int n, void (*behind)(void))
{
    popup_whole_frame = true;
    int r = popup_list(title, it, n, 0, behind);
    popup_whole_frame = false;
    return r;
}

static void value_row(int y, char const *v, bool hl)
{
    uint16_t fg = hl ? OS_WHITE : OS_BLACK;
    if(hl) {
        drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
        theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
    }
    os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, v);
    if(hl) chevron(y, fg);
}

/* a page of one value: OK (or EXE, RIGHT) opens the choices; returns GO_HOME or GO_QUIT */
static os_next_t one_value_page(void (*draw)(void), char const *ask, char const *const *opts, int n,
    int (*cur)(void), void (*pick)(int))
{
    while(1) {
        draw();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) {
            int p = popup_choose(ask, opts, n, cur(), draw);
            if(p >= 0) pick(p);
        }
    }
}

/* Version: the OS's (CG100+ runs on OS 02.20); TOOLS has OS Update, which an add-in cannot do */
static void draw_version(void)
{
    title("Version");
    os_text(FR_X + 18, FR_Y + 66, OSF_MENU, OS_BLACK, "OS");
    os_text(FR_X + 18, FR_Y + 96, OSF_MATH, OS_BLACK, "02.20.0202");
    os_text(FR_X + 18, FR_Y + at_bottom(183), OSF_MENU, OS_BLACK, "(C) 2024 CASIO COMPUTER CO., LTD.");
}

static os_next_t version_page(void)
{
    while(1) {
        draw_version();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;
        if(k == K_TOOLS) {
            static popitem_t const t[1] = { { "OS Update", NULL, 0 } };
            if(sys_list("Tools", t, 1, draw_version) == 0)
                popup_message("OS Update: leave CG100+", "and use the OS's System app", draw_version);
        }
    }
}

/* Language and Country: the value, and Casio's picture under it */
static char const *const lang_names[6] = { "English", "Espa\xe6\x12ol", "Fran\xe6\x08" "ais", "Italiano",
    "Portugu\xe6\x0b" "s", "Nederlands" };
static char const *const country_names[4] = { "International", "Portugal", "United Kingdom", "United States" };
static void draw_language(void)
{
    title("Language");
    value_row(48, lang_names[0], true);
    dimage(FR_X + at_mid_x(83), FR_Y + at_mid_y(107), &img_sys_lang_art);
}
static void draw_country(void)
{
    title("Country");
    value_row(48, country_names[2], true);
    /* (in two halves: the globe has more colours than one picture holds) */
    dimage(FR_X + at_mid_x(79), FR_Y + at_mid_y(104), &img_sys_country_art);
    dimage(FR_X + at_mid_x(178), FR_Y + at_mid_y(104), &img_sys_country_art2);
}
static int cur_english(void) { return 0; }
static int cur_uk(void) { return 2; }
static void pick_language(int p)
{
    if(p != 0) popup_message("CG100+ is in English only", NULL, draw_language);
}
static void pick_country(int p)
{
    if(p != 2) popup_message("CG100+ is set up for the UK only", NULL, draw_country);
}

/* CSV Format: three rows of two lines (as Power Properties), saved with the settings */
static int csel;
static char const *const sep_names[2] = { "Comma", "Semi-Colon" };
static char const *const dec_names[2] = { "Period", "Comma" };
static char const *const sub_names[2] = { "On", "Off" };
static char const *const csv_labels[3] = { "Separator:", "Decimal Separator:", "Import Sub Name:" };
static char const *csv_value(int i)
{
    return i == 0 ? sep_names[set_v[SI_CSVSEP] & 1] : i == 1 ? dec_names[set_v[SI_CSVDEC] & 1]
         : sub_names[set_v[SI_CSVSUB] == 1 ? 0 : 1];
}
static void draw_csv(void)
{
    title("CSV Format");
    for(int i = 0; i < 3; i++) {
        int y = 48 + 48 * i;
        bool hl = i == csel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        char const *v = csv_value(i);
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 47, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 47);
        }
        os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, csv_labels[i]);
        os_text(FR_X + at_right(360) - os_text_width(OSF_MATH, v), FR_Y + y + 24, OSF_MATH, fg, v);
        if(hl) chevron(y + 24, fg);
    }
}
static os_next_t csv_page(int row)
{
    csel = row;
    while(1) {
        draw_csv();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;
        if(k == K_UP) csel = (csel + 2) % 3;
        if(k == K_DOWN) csel = (csel + 1) % 3;
        if(k != K_OK && k != K_EXE && k != K_RIGHT) continue;
        char t[24];
        strcpy(t, csv_labels[csel]);
        int p;
        if(csel == 0) {
            p = popup_choose(t, sep_names, 2, set_v[SI_CSVSEP] & 1, draw_csv);
            if(p < 0) continue;
            set_v[SI_CSVSEP] = (uint8_t)p;
            if(p == 0) set_v[SI_CSVDEC] = 0;    /* a comma between values: the decimal point is a period */
        }
        else if(csel == 1) {
            p = popup_choose(t, dec_names, 2, set_v[SI_CSVDEC] & 1, draw_csv);
            if(p < 0) continue;
            /* the manual: with Comma as the separator, Comma cannot be chosen here */
            if(p == 1 && set_v[SI_CSVSEP] == 0) continue;
            set_v[SI_CSVDEC] = (uint8_t)p;
        }
        else {
            p = popup_choose(t, sub_names, 2, set_v[SI_CSVSUB] == 1 ? 0 : 1, draw_csv);
            if(p < 0) continue;
            set_v[SI_CSVSUB] = p == 0;
        }
        calc_save_settings();
    }
}

/* Capture Format: Memory (.g4p) or Bitmap (.bmp). CG100+'s capture (capture.c)
   can only write .bmp; the setting is kept as the OS shows it */
static char const *const capture_names[2] = { "Memory", "Bitmap" };
static void draw_capture(void)
{
    title("Capture Format");
    value_row(48, capture_names[set_v[SI_CAPTURE] & 1], true);
}
static int cur_capture(void) { return set_v[SI_CAPTURE] & 1; }
static void pick_capture(int p)
{
    if(p == set_v[SI_CAPTURE]) return;
    set_v[SI_CAPTURE] = (uint8_t)p;
    calc_save_settings();
}

/* User Name: two lines of up to 19 characters (CG100P.USR), typed with the
   alpha lock on as the page opens (its icon in the status bar); ALPHA turns it
   off for digits. The lit line has Casio's pencil at its end. "ID" is the
   calculator's number: CG100+ cannot read it, so it shows the emulator's zeros */
#define UN_MAX 19
#define USER_FILE "CG100P.USR"
static char uname[2][UN_MAX + 1];
static bool uloaded;
static int usel;
static bool ualock;
static uint16_t const pencil[15] = { 0x0018,0x003c,0x001e,0x00ce,0x01e4,0x03f0,0x07f0,0x0fe0,0x1fc0,0x3f80,
    0x7f00,0xfe00,0xfc00,0xf800,0xf000 };

static void user_load(void)
{
    if(uloaded) return;
    uloaded = true;
    char b[2 * (UN_MAX + 1)];
    if(file_read(USER_FILE, b, sizeof b) != (int)sizeof b) return;
    for(int i = 0; i < 2; i++) {
        memcpy(uname[i], b + i * (UN_MAX + 1), UN_MAX);
        uname[i][UN_MAX] = 0;
    }
}
static void user_save(void)
{
    char b[2 * (UN_MAX + 1)];
    memset(b, 0, sizeof b);
    for(int i = 0; i < 2; i++) memcpy(b + i * (UN_MAX + 1), uname[i], strlen(uname[i]));
    file_write(USER_FILE, b, sizeof b);
}

static void draw_user(void)
{
    title("User Name");
    if(ualock) dsubimage(FR_X + 16, FR_Y, &img_mod_alock, 0, 0, 23, 23, DIMAGE_NONE);
    for(int i = 0; i < 2; i++) {
        int y = 48 + 72 * i;
        bool hl = i == usel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
            for(int r = 0; r < 15; r++)
                for(int c = 0; c < 16; c++)
                    if((pencil[r] >> (15 - c)) & 1) px(at_right(362) + c, y + 4 + r, fg);
        }
        os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, uname[i]);
        drect(FR_X + 18, FR_Y + y + 26, FR_X + at_right(359), FR_Y + y + 26, OS_BLACK);
    }
    os_text(FR_X, FR_Y + 96, OSF_MATH, 0x001f, "Organization");
    os_text(FR_X + 24, FR_Y + at_bottom(183), OSF_MENU, OS_BLACK, "ID: 00000000");
}

/* the letter each key types with ALPHA (the orange legends) */
static char alpha_char(int k)
{
    static int const keys[27] = { K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE, K_EXP, K_COMMA, K_SIN, K_COS,
        K_TAN, K_LPAR, K_RPAR, K_7, K_8, K_9, K_4, K_5, K_6, K_MUL, K_DIV, K_1, K_2, K_3, K_PLUS, K_MINUS,
        K_0, K_DOT };
    for(int i = 0; i < 27; i++) if(keys[i] == k) return i < 26 ? (char)('A' + i) : ' ';
    return 0;
}
static char digit_char(int k)
{
    static int const keys[11] = { K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_DOT };
    for(int i = 0; i < 11; i++) if(keys[i] == k) return "0123456789."[i];
    return 0;
}

static os_next_t user_page(void)
{
    user_load();
    usel = 0;
    ualock = true;
    os_next_t next = GO_QUIT;
    while(1) {
        draw_user();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { next = GO_HOME; break; }
        if(k == K_BACK) break;
        if(k == K_UP || k == K_DOWN) { usel ^= 1; continue; }
        if(k == K_ALPHA) { ualock = !ualock; continue; }
        if(k == K_TOOLS) {
            static popitem_t const t[1] = { { "Delete All", NULL, 0 } };
            if(sys_list("Tools", t, 1, draw_user) == 0) uname[0][0] = uname[1][0] = 0;
            continue;
        }
        char *s = uname[usel];
        int n = (int)strlen(s);
        if(k == K_DEL && n) s[n - 1] = 0;
        else if(k == K_AC) s[0] = 0;
        else if(k == K_OK || k == K_EXE) usel ^= 1;
        else {
            char c = ualock ? alpha_char(k) : digit_char(k);
            if(c && n < UN_MAX) { s[n] = c; s[n + 1] = 0; }
        }
    }
    user_save();
    return next;
}

/* Reset: the OS's five kinds. Settings and Main Memory are CG100+'s own (its
   settings, and its variables, lists, matrices, functions and history); the
   storage ones would wipe the calculator's files, CG100+ included, so they
   are left to the OS's own System app, and the page says so. */
static int rsel;
static char const *const reset_names[5] = { "Settings", "Main Memory", "Storage Memory", "Main&Storage",
    "Initialize All" };
static void draw_reset(void)
{
    title("Reset");
    for(int i = 0; i < 5; i++) {
        int y = 48 + 24 * i;
        bool hl = i == rsel;
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
        }
        os_text(FR_X + 18, FR_Y + y, OSF_MATH, hl ? OS_WHITE : OS_BLACK, reset_names[i]);
    }
}
static os_next_t reset_page(void)
{
    rsel = 0;
    while(1) {
        draw_reset();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;
        if(k == K_UP) rsel = (rsel + 4) % 5;
        if(k == K_DOWN) rsel = (rsel + 1) % 5;
        if(k != K_OK && k != K_EXE) continue;
        if(rsel >= 2) {
            popup_message("Storage is reset by", "the OS's own System app", draw_reset);
            continue;
        }
        static char const *const yn[2] = { "OK", "Cancel" };
        if(popup_ask("Reset OK?", yn, 2, draw_reset) != 0) continue;
        if(rsel == 0) settings_reset_setup();
        else { vars_reset_all(); calc_reset_memory(); }
        popup_message("Reset!", NULL, draw_reset);
    }
}

/* SET2: System Manager > CG100+: CG100+'s own settings in one list, grouped plainly under
   blue headings (as Casio's User Name page heads "Organization"): Level first (the tube:
   advanced.h), then Look, Power, Input and Maths. Rows of 24 px as the System Manager's,
   seven in view, the list scrolling with its scrollbar; a heading is never lit (UP and DOWN
   step over it, and it scrolls into view with the row under it). A switch is Casio's toggle
   (OK flips it, as Full Screen's was in Display Settings); a choice shows its value before the
   chevron and OK opens Casio's list popup (Theme: the picker). These were in Display Settings
   (Full Screen, Theme), Power Properties (Start in CG100+, Power-off Animation), Battery Settings
   (Power Mode) and Calculate's Settings (Lowercase Letters, Unlimited Integers, Error Reasons,
   Exact ln and e): the same values (set_v, os_full_screen), so a CG100P.CFG keeps them. */
enum { CK_HEAD, CK_LINE, CK_TOG, CK_LIST, CK_THEME, CK_FULL };
typedef struct { char const *name; uint8_t kind, item; } cgrow_t;
static cgrow_t const cg_all[] = {
    { "Level", CK_LIST, SI_LEVEL },
    { NULL, CK_LINE, 0 },               /* what Advanced adds (advanced.c): only when it adds something */
    { "Look", CK_HEAD, 0 },
    { "Theme", CK_THEME, SI_THEME },
    { "Full Screen", CK_FULL, CG_FULL },
    { "Power-off Animation", CK_TOG, SI_OFFANIM },
    { "Power", CK_HEAD, 0 },
    { "Power Mode", CK_LIST, SI_POWERMODE },
    { "Start in CG100+", CK_TOG, SI_BOOTSTART },
    { "Input", CK_HEAD, 0 },
    { "Lowercase Letters", CK_TOG, SI_LOWER },
    { "Maths", CK_HEAD, 0 },
    { "Unlimited Integers", CK_TOG, SI_BIGINT },
    { "Error Reasons", CK_TOG, SI_REASONS },
    { "Exact ln and e", CK_TOG, SI_EXACTLOG },
};
#define CG_ALL (int)(sizeof cg_all / sizeof *cg_all)
static char const *const level_names[2] = { "Student", "Advanced" };
static cgrow_t const *cg_rows[CG_ALL];
static int cg_n, cg_sel, cg_top;

static bool cg_lit(int i) { return cg_rows[i]->kind != CK_HEAD && cg_rows[i]->kind != CK_LINE; }

static char const *cg_value(cgrow_t const *r)
{
    if(r->kind == CK_THEME) return palettes[theme_cur].name;
    if(r->item == SI_LEVEL) return level_names[set_v[SI_LEVEL] & 1];
    if(r->item == SI_POWERMODE) return pm_names[set_v[SI_POWERMODE] % 3];
    return NULL;
}

static void draw_cg(void)
{
    title("CG100+");
    for(int i = cg_top; i < cg_top + VIS && i < cg_n; i++) {
        cgrow_t const *r = cg_rows[i];
        int y = 48 + 24 * (i - cg_top);
        bool hl = i == cg_sel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        if(r->kind == CK_HEAD) { os_text(FR_X, FR_Y + y, OSF_MATH, 0x001f, r->name); continue; }
        if(r->kind == CK_LINE) { os_text(FR_X + 8, FR_Y + y + 3, OSF_MENU, OS_BLACK, adv_summary()); continue; }
        if(hl) {
            drect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(378), FR_Y + y + 23);
        }
        os_text(FR_X + 8, FR_Y + y, OSF_MATH, fg, r->name);     /* (x 8: Display Settings' rows) */
        if(r->kind == CK_TOG || r->kind == CK_FULL) {
            popup_toggle(at_right(344), y + 4, r->kind == CK_FULL ? os_full_screen : set_v[r->item] == 1, fg);
            continue;
        }
        /* the value before the chevron (a long theme name in the menu font, as it was in Display Settings) */
        char const *v = cg_value(r);
        int vw = os_text_width(OSF_MATH, v);
        if(FR_X + at_right(352) - vw < FR_X + 8 + os_text_width(OSF_MATH, r->name) + 18)
            os_text(FR_X + at_right(352) - os_text_width(OSF_MENU, v), FR_Y + y + 3, OSF_MENU, fg, v);
        else os_text(FR_X + at_right(352) - vw, FR_Y + y, OSF_MATH, fg, v);
        chevron(y, fg);
    }
    mgr_scrollbar(cg_n, VIS, cg_top);
}

/* the lit row in view, with the headings (and Level's line) just above it */
static void cg_scroll(void)
{
    int want = cg_sel;
    while(want > 0 && !cg_lit(want - 1)) want--;
    if(want < cg_top) cg_top = want;
    if(cg_sel >= cg_top + VIS) cg_top = cg_sel - VIS + 1;
    if(cg_top > cg_n - VIS) cg_top = cg_n > VIS ? cg_n - VIS : 0;
    if(cg_top < 0) cg_top = 0;
    if(cg_sel < cg_top) cg_top = cg_sel;
}

/* item: the setting to light first (SI_*, CG_FULL; anything else: Level) */
static os_next_t cg_page(int item)
{
    cg_n = 0;
    for(int i = 0; i < CG_ALL; i++)
        if(cg_all[i].kind != CK_LINE || adv_summary()) cg_rows[cg_n++] = &cg_all[i];
    cg_sel = 0;
    for(int i = 0; i < cg_n; i++) if(cg_lit(i) && cg_rows[i]->item == item) cg_sel = i;
    cg_top = 0;
    cg_scroll();
    key_wait_release();
    while(1) {
        draw_cg();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        if(k == K_BACK || k == K_LEFT) return GO_QUIT;      /* back to the manager */
        if(k == K_UP || k == K_DOWN) {
            do cg_sel = (cg_sel + (k == K_UP ? cg_n - 1 : 1)) % cg_n; while(!cg_lit(cg_sel));
            cg_scroll();
            continue;
        }
        if(k != K_OK && k != K_EXE && k != K_RIGHT) continue;
        cgrow_t const *r = cg_rows[cg_sel];
        if(r->kind == CK_THEME) { if(!theme_page()) return GO_HOME; continue; }
        if(r->kind == CK_FULL || r->kind == CK_TOG) {
            if(k == K_RIGHT) continue;                       /* (a switch: OK, as Full Screen's was) */
            if(r->kind == CK_FULL) os_full_screen = !os_full_screen;
            else set_v[r->item] = set_v[r->item] != 1;
            calc_save_settings();
            if(r->item == SI_BOOTSTART) settings_start_sync();
            if(r->item == SI_LOWER) settings_apply();
            continue;
        }
        bool level = r->item == SI_LEVEL;
        int cur = level ? set_v[SI_LEVEL] & 1 : set_v[SI_POWERMODE] % 3;
        int p = popup_choose(level ? "Level:" : "Power Mode:", level ? level_names : pm_names, level ? 2 : 3, cur, draw_cg);
        if(p >= 0 && p != cur) {
            set_v[r->item] = (uint8_t)p;
            calc_save_settings();
            if(!level) settings_power_apply();
        }
    }
}

/* SET2: a page opened straight from search (settings.c, settings_search_open); BACK goes back
   to where the search was */
os_next_t sys_open(int page, int row)
{
    key_wait_release();
    switch(page) {
    case SP_BACKLIGHT: return backlight_page();
    case SP_POWER:     return power_page(row);
    case SP_BATTERY:   return battery_page();
    case SP_CSV:       return csv_page(row);
    case SP_CAPTURE:   return one_value_page(draw_capture, "Capture Format:", capture_names, 2, cur_capture, pick_capture);
    case SP_LANGUAGE:  return one_value_page(draw_language, "Language:", lang_names, 6, cur_english, pick_language);
    case SP_COUNTRY:   return one_value_page(draw_country, "Country:", country_names, 4, cur_uk, pick_country);
    case SP_USER:      return user_page();
    case SP_RESET:     return reset_page();
    case SP_CG:        return cg_page(row);
    }
    return GO_QUIT;
}

os_next_t sys_run(void)
{
    key_wait_release();
    /* APPS1: the list keeps its place (sel, top) from the last time */
    while(1) {
        if(sel < top) top = sel;
        if(sel >= top + VIS) top = sel - VIS + 1;
        draw_manager();
        dupdate();
        int k = key_wait();
        if(k == K_HOME || k == K_BACK) return GO_HOME;
        if(k == K_UP) sel = (sel + ROWS - 1) % ROWS;
        if(k == K_DOWN) sel = (sel + 1) % ROWS;
        if(k != K_OK && k != K_EXE && k != K_RIGHT) continue;
        os_next_t r = GO_QUIT;
        switch(sel) {
        case 0: r = reset_page(); break;
        case 1: r = version_page(); break;
        case 2: r = one_value_page(draw_language, "Language:", lang_names, 6, cur_english, pick_language); break;
        case 3: r = one_value_page(draw_country, "Country:", country_names, 4, cur_uk, pick_country); break;
        case 4: r = display_page(); break;
        case 5: r = power_page(0); break;
        case 6: r = battery_page(); break;
        case 7: r = csv_page(0); break;
        case 8: r = one_value_page(draw_capture, "Capture Format:", capture_names, 2, cur_capture, pick_capture); break;
        case 9: r = user_page(); break;
        case 10: r = cg_page(-1); break;
        }
        if(r == GO_HOME) return GO_HOME;
    }
}
