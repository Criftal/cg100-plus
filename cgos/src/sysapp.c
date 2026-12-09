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
#include "badges.h"
#include <string.h>

#define BATT_ASK_H 159          /* measured (bat2_ref/bat_confirm.png) */

extern bopti_image_t img_sys_status;
void calc_save_settings(void);

#define ROWS 9
#define VIS  7
static char const *const names[ROWS] = { "Reset", "Version", "Language", "Country",
    "Display Settings", "Power Properties", "Battery Settings", "CSV Format", "User Name" };
/* which icon each row uses (the last two stock icons are not cut yet: none) */
static int const icon_of[ROWS] = { 0, 1, 2, 3, 4, 5, 6, -1, -1 };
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
        if(icon_of[i] >= 0) icon(icon_of[i], y, hl);
        os_text(FR_X + 36, FR_Y + y, OSF_MATH, fg, names[i]);
        chevron(y, fg);
    }
    scrollbar(ROWS, VIS, top);
}

/* System Manager > Display Settings: the OS has one item, Backlight Level;
   CG100+ adds Full Screen under it, and Theme (THEME1: shown with CG100+'s
   additions, so the vanilla page is as before) */
#define PROWS_ALL 3
#define PROWS (os_extras ? 3 : 2)
static int psel;
static char const *const pnames[PROWS_ALL] = { "Backlight Level", "Full Screen", "Theme" };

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
        if(i == 0) chevron(y, fg);
        else if(i == 1) popup_toggle(at_right(344), y + 4, os_full_screen, fg);
        else {
            /* the theme's name before the chevron, as Power Properties' values end;
               THEME2: a long name ("Casio Unlocked") would run into "Theme": the menu font */
            char const *v = palettes[theme_cur].name;
            int vw = os_text_width(OSF_MATH, v);
            if(FR_X + at_right(352) - vw < FR_X + 8 + os_text_width(OSF_MATH, pnames[i]) + 18)
                os_text(FR_X + at_right(352) - os_text_width(OSF_MENU, v), FR_Y + y + 3, OSF_MENU, fg, v);
            else os_text(FR_X + at_right(352) - vw, FR_Y + y, OSF_MATH, fg, v);
            chevron(y, fg);
        }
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
        if(k == K_UP) psel = (psel + PROWS - 1) % PROWS;
        if(k == K_DOWN) psel = (psel + 1) % PROWS;
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && psel == 0)
            if(backlight_page() == GO_HOME) return GO_HOME;
        if((k == K_OK || k == K_EXE) && psel == 1) {
            os_full_screen = !os_full_screen;
            calc_save_settings();
        }
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && psel == 2)
            if(!theme_page()) return GO_HOME;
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
#define WROWS 4
#define WVIS 3
static int wsel, wtop;
static char const *const wnames[WROWS] = { "Auto Power Off:", "Backlight:", "Start in CG100+:", "Boot Screen:" };
static uint8_t const wset[WROWS] = { 0, 0, SI_BOOTSTART, SI_BOOTSCREEN };     /* CG100+'s rows: their setting */
static char const *const start_names[2] = { "Off", "On" };
static int wrows(void) { return os_extras ? WROWS : 2; }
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
        char const *v = i == 0 ? off_names[choice(os_off_ms(), off_ms, 2)]
                      : i == 1 ? dim_names[choice(os_dim_ms(), dim_ms, 3)] : start_names[set_v[wset[i]] == 1];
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

static os_next_t power_page(void)
{
    wsel = wtop = 0;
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
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && wsel >= 2) {
            int s = wset[wsel];
            int p = popup_choose(wnames[wsel], start_names, 2, set_v[s] == 1, draw_power);
            if(p >= 0 && p != set_v[s]) {
                set_v[s] = (uint8_t)p;
                calc_save_settings();
                if(s == SI_BOOTSTART) settings_start_sync();
            }
        }
        else if(k == K_OK || k == K_EXE || k == K_RIGHT) {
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
static int brows(void) { return os_extras ? 2 : 1; }

static void draw_battery(void)
{
    title("Battery Settings");
    for(int i = 0; i < brows(); i++) {
        int y = 48 + 24 * i;
        bool hl = i == bsel;
        uint16_t fg = hl ? OS_WHITE : OS_BLACK;
        char pm[40];
        if(i == 1) { strcpy(pm, "Power Mode: "); strcat(pm, pm_names[set_v[SI_POWERMODE] % 3]); }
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
            int cur = set_v[SI_POWERMODE] % 3;
            int p = popup_choose("Power Mode:", pm_names, 3, cur, draw_battery);
            if(p >= 0 && p != cur) {
                set_v[SI_POWERMODE] = (uint8_t)p;
                calc_save_settings();
                settings_power_apply();
            }
        }
        else if(k == K_OK || k == K_EXE || k == K_RIGHT) {
            int p = popup_choose("Battery Settings:", batt_names, 2, os_batt_type() == 2, draw_battery);
            if(p >= 0 && battery_ask()) os_batt_set_type(p + 1);
        }
    }
}

os_next_t sys_run(void)
{
    key_wait_release();
    sel = top = 0;
    while(1) {
        if(sel < top) top = sel;
        if(sel >= top + VIS) top = sel - VIS + 1;
        draw_manager();
        dupdate();
        int k = key_wait();
        if(k == K_HOME || k == K_BACK) return GO_HOME;
        if(k == K_UP) sel = (sel + ROWS - 1) % ROWS;
        if(k == K_DOWN) sel = (sel + 1) % ROWS;
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && sel == 4)
            if(display_page() == GO_HOME) return GO_HOME;
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && sel == 5)
            if(power_page() == GO_HOME) return GO_HOME;
        if((k == K_OK || k == K_EXE || k == K_RIGHT) && sel == 6)
            if(battery_page() == GO_HOME) return GO_HOME;
    }
}
