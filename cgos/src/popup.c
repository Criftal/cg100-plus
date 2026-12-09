/* CG100+: the OS's list popup (Tools, Settings...), drawn like the real one.

   Geometry from the Calculate Tools popup on OS 02.20: the screen behind is
   dimmed with a checkerboard; the panel's outline, border and shadow are
   copied pixel for pixel (popup_assets.h); title in the menu font centred
   at y = 45; items in the menu font at x = 67, y = 72 + 25 k; the selected
   item has a black bar (x 31-346, y-4 .. y+21, corners cut) with white text;
   others have a dotted line (x 32-344, every other pixel) at y+21;
   the panel (popup_panel.h) is cut from the Tools popup over an empty screen; number badges at x 40, y-2. */
#include "os.h"
#include <stdio.h>
#include <string.h>
#include "math2d.h"
#include "osfont.h"
#include "popup_assets.h"
#include "popup_panel.h"
#include "badges.h"
#include "fmt_labels.h"
#include "err_assets.h"
#include "settings.h"
#include "theme.h"


#define ITEM0   72
#define PITCH   25
#define TEXT_X  67
#define BADGE_X 40

//--- The frame and its bars (declared in os.h) -----------------------------------

void os_clear(void)
{
    /* EZ2: each pixel written once: the panel white by gint's dclear (a DMA fill), then the
       black border round the frame (4 rows above and below it, 6 columns each side; none in
       Full Screen). It was the panel black, then the frame white over it (most pixels twice,
       the second time 2 at a time by the CPU into uncached VRAM): on every full redraw */
    theme_sel_drop();           /* THEME1: a lit row drawn before is gone */
    dclear(OS_WHITE);
    if(FR_Y > 0) {
        drect(0, 0, DWIDTH - 1, FR_Y - 1, OS_BLACK);
        drect(0, FR_Y + FR_H, DWIDTH - 1, DHEIGHT - 1, OS_BLACK);
    }
    if(FR_X > 0) {
        drect(0, FR_Y, FR_X - 1, FR_Y + FR_H - 1, OS_BLACK);
        drect(FR_X + FR_W, FR_Y, DWIDTH - 1, FR_Y + FR_H - 1, OS_BLACK);
    }
}

/* The image's columns left .. left + w - 1 (rows top .. top + h - 1) at frame x, y */
static void columns(int x, int y, bopti_image_t const *img, int left, int top, int w, int h)
{
    dsubimage(FR_X + x, FR_Y + y, img, left, top, w, h, DIMAGE_NONE);
}

void os_strip_rows(int y, bopti_image_t const *img, int top, int h, int split)
{
    int gap = split < OS_W ? split : OS_W - 1;
    columns(0, y, img, 0, top, split, h);
    for(int i = 0; i < FR_DR; i++) columns(split + i, y, img, gap, top, 1, h);
    if(split < OS_W) columns(at_right(split), y, img, split, top, OS_W - split, h);
}

void os_strip(int y, bopti_image_t const *img, int split)
{
    os_strip_rows(y, img, 0, img->height, split);
}

/* GT5: the status pictures cut with "Rad" in them (the same 25 columns from
   x 77 as Calculate's) get Calculate's Deg / Gra word over it */
extern int ev_angle;
extern bopti_image_t img_calc_status_deg, img_calc_status_gra, img_status_list, img_stat_status,
                     img_eq_status_abi, img_dist_status;
void os_status(bopti_image_t const *img)
{
    os_strip(0, img, OS_W);
    if(ev_angle != 0 /* ANGLE_RAD */ && (img == &img_status_list || img == &img_stat_status || img == &img_eq_status_abi
                         || img == &img_dist_status))
        columns(77, 0, ev_angle == 1 /* ANGLE_DEG */ ? &img_calc_status_deg : &img_calc_status_gra, 77, 0, 25, 23);
    settings_status_art(img);           /* Settings: the mode words */
}

void os_tabs(bopti_image_t const *img)
{
    os_strip(at_bottom(193), img, OS_SPLIT);
}

//--- Popups ----------------------------------------------------------------------

/* Popup coordinates: the OS's own, in the middle of the panel */
static void px(int x, int y, uint16_t c)
{
    if((unsigned)(OS_X + x) < DWIDTH && (unsigned)(OS_Y + y) < DHEIGHT)
        gint_vram[DWIDTH * (OS_Y + y) + OS_X + x] = c;
}

static void blit(int x, int y, uint16_t const *src, int w, int h)
{
    for(int r = 0; r < h; r++)
        for(int c = 0; c < w; c++)
            px(x + c, y + r, src[w * r + c]);
}

void popup_dim(void)
{
    m2_blink_drop();            /* INP2: nothing blinks behind a popup */
    theme_sel_drop();           /* THEME1: nor is a row behind it lit */
    uint16_t dot = theme_dim_colour();
    /* Content rows only: the status bar stays as it is. One checkerboard
       over the whole frame */
    for(int y = 24; y < FR_H; y++) {
        uint16_t *row = gint_vram + DWIDTH * (FR_Y + y) + FR_X;
        for(int x = y & 1; x < FR_W; x += 2)
            row[x] = dot;
    }
}

#define POP_ROWS 5

/* THEME1: a list row's bar (popup coordinates: x 31-346, rows y-4 .. y+21,
   corners cut) takes the theme's selection colours */
static void lit_row(int y)
{
    theme_sel_rect(OS_X + 31, OS_Y + y - 3, OS_X + 346, OS_Y + y + 20);
    theme_sel_rect(OS_X + 32, OS_Y + y - 4, OS_X + 345, OS_Y + y - 4);
    theme_sel_rect(OS_X + 32, OS_Y + y + 21, OS_X + 345, OS_Y + y + 21);
}

static void bits1(int x, int y, uint32_t const *rows, int h, int w, uint16_t c);
/* The settings switch (26 x 15), on or off */
static void toggle(int x, int y, bool on, uint16_t c)
{
    if(on) { bits1(x, y, toggle_on_bits, 15, 26, c); return; }
    uint32_t off[15];
    for(int r = 0; r < 15; r++) {
        uint32_t v = toggle_on_bits[r], o = 0;
        for(int b = 0; b < 26; b++) if((v >> (31 - b)) & 1) o |= 1u << (31 - (25 - b));
        off[r] = o;
    }
    bits1(x, y, off, 15, 26, c);
}

void popup_toggle(int x, int y, bool on, uint16_t c)
{
    toggle(x - FR_DR / 2, y - FR_DB / 2, on, c);
}

static void bits1(int x, int y, uint32_t const *rows, int h, int w, uint16_t c)
{
    for(int r = 0; r < h; r++)
        for(int i = 0; i < w; i++)
            if((rows[r] >> (31 - i)) & 1) px(x + i, y + r, c);
}

static void badge(int x, int y, int k, bool sel)
{
    if(k >= BADGES || !set_v[SI_OPTNUM]) return;
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool on = (badge_bits[k][3 * r + i / 8] >> (7 - i % 8)) & 1;
            if(sel) on = !on;
            if(on) px(x + i, y + r, OS_BLACK);
            else if(sel) px(x + i, y + r, OS_WHITE);
        }
}

uint16_t const popup_colours[POPUP_COLOURS] = { 0x0000, 0x001f, 0xf800, 0xf81f, 0x07e0, 0x07ff, 0xffe0 };

/* A 28 x 17 colour swatch with rounded corners, outlined in edge */
static void swatch(int x, int y, uint16_t fill, uint16_t edge)
{
    for(int r = 0; r < 17; r++)
        for(int c = 0; c < 28; c++) {
            int cx = c < 14 ? c : 27 - c, cy = r < 8 ? r : 16 - r;
            if(cx + cy == 0) continue;
            bool line = cx == 0 || cy == 0 || (cx == 1 && cy == 1);
            px(x + c, y + r, line ? edge : fill);
        }
}

void popup_swatch(int x, int y, uint16_t fill, uint16_t edge)
{
    swatch(x - FR_DR / 2, y - FR_DB / 2, fill, edge);
}

bool popup_whole_frame;
int popup_typed = -1;
int popup_from;
int popup_ask_title_y = 45;
bool popup_title_left;          /* APPS1: popup_choose's long lists: the title at the left */
static bool drawing_only;
void (*popup_art)(int i, int y, bool sel);

static uint32_t const toggle_off_bits[17] = { 0x07fffe00, 0x1c000380, 0x300000c0, 0x63e00060,
    0x47f00020, 0xcff80030, 0x9ffc0010, 0x9ffc0010, 0x9ffc0010, 0x9ffc0010, 0x9ffc0010,
    0xcff80030, 0x47f00020, 0x63e00060, 0x300000c0, 0x1c000380, 0x07fffe00 };

/* An "on" toggle on the selected row, drawn in white (measured: Distribution's
   Settings > Label) */
static uint32_t const toggle_sel_bits[17] = { 0x07fffe00, 0x1c000380, 0x300000c0, 0x60007c60,
    0x4000fe20, 0xc001ff30, 0x8003ff90, 0x8003ff90, 0x8003ff90, 0x8003ff90, 0x8003ff90,
    0xc001ff30, 0x4000fe20, 0x60007c60, 0x300000c0, 0x1c000380, 0x07fffe00 };

/* The greyed badge (measured, Graph&Table's value rows): the disc's outline
   stays solid and its inside is dithered, the digit in the other phase;
   on the selected row the same picture inverted */
static void badge_grey(int x, int y, int k, bool sel)
{
    if(k >= BADGES || !set_v[SI_OPTNUM]) return;
    uint32_t on[24] = { 0 }, disc[24] = { 0 };
    for(int r = 0; r < 22; r++) {
        int first = -1, last = -1;
        for(int i = 0; i < 24; i++)
            if((badge_bits[k][3 * r + i / 8] >> (7 - i % 8)) & 1) {
                on[r] |= 1u << i;
                if(first < 0) first = i;
                last = i;
            }
        for(int i = first; i >= 0 && i <= last; i++) disc[r] |= 1u << i;
    }
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool b = false;
            if((disc[r] >> i) & 1) {
                bool edge = r == 0 || r == 21 || i == 0 || i == 23 || !((disc[r - 1] >> i) & 1)
                    || !((disc[r + 1] >> i) & 1) || !((disc[r] >> (i - 1)) & 1) || !((disc[r] >> (i + 1)) & 1);
                bool in = (on[r] >> i) & 1;
                b = edge || (in && !((i + r) & 1));
            }
            if(sel) px(x + i, y + r, b ? OS_WHITE : OS_BLACK);
            else if(b) px(x + i, y + r, OS_BLACK);
        }
}

/* Speed: a popup's key loop draws the screen behind it once (popup_under), and
   popup_list then draws only the rows that a key changed: "rows" below is
   ROWS_ALL for the whole popup, ROWS_LIST for the list inside the panel that
   is already there (it scrolled), or the row that was lit before (it and the
   row lit now are drawn again, and the row above each for its dotted line).
   The panel is white inside, so a row is cleared with a white band. */
bool popup_keep_under, popup_art_whole;
#define ROWS_ALL  -1
#define ROWS_LIST -2
void popup_under(void (*behind)(void), bool *first)
{
    if(*first || OS_SLOW) { if(behind) behind(); popup_dim(); }
    *first = false;
}

/* The first n characters of s. (Not snprintf's "%.*s": the calculator's libc,
   fxlibc, has no '*' in printf. It skips the star and takes the count as the
   string's address, which printed whatever is in memory there.) */
static void head(char *out, int size, char const *s, int n)
{
    if(n > size - 1) n = size - 1;
    if(n < 0) n = 0;
    memcpy(out, s, n);
    out[n] = 0;
}

static void draw_rows(char const *title, popitem_t const *items, int n, int sel, int top,
                 void (*behind)(void), int rows)
{
    /* The screen behind the popup (drawn without dupdate), dimmed, then the panel */
    if(rows != ROWS_ALL) goto list;
    if(!popup_keep_under || OS_SLOW) {
        behind();
        popup_dim();
    }
    if(popup_whole_frame) {
        popup_frame(POP_Y, POP_H);
        if(sel != top) popup_row(ITEM0 - PITCH, false, true, false);   /* under the title */
    }
    else
        for(int r = 0; r < POP_H; r++)
            for(int c = 0; c < POP_W; c++) {
                int i = r * POP_W + c;
                PANEL_WHITE4(pop_panel, i, c, POP_W, POP_X + c, POP_Y + r)
                int v = (pop_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
                if(v) px(POP_X + c, POP_Y + r, v == 1 ? OS_WHITE : OS_BLACK);
            }

    char const *gt = popup_whole_frame ? strstr(title, " > ") : NULL;
    char const *gt2 = gt ? strstr(gt + 3, " > ") : NULL;
    if(gt2) {
        /* "Tools > Graph Solve > ∫dx": a chevron between each pair */
        char part[3][32];
        head(part[0], 32, title, (int)(gt - title));
        head(part[1], 32, gt + 3, (int)(gt2 - gt - 3));
        snprintf(part[2], 32, "%s", gt2 + 3);
        int w = 40;
        for(int i = 0; i < 3; i++) w += os_text_width(OSF_MENU, part[i]);
        int x = 191 - w / 2;
        for(int i = 0; i < 3; i++) {
            os_text(OS_X + x, OS_Y + 45, OSF_MENU, OS_BLACK, part[i]);
            x += os_text_width(OSF_MENU, part[i]);
            if(i < 2)
                for(int r = 0; r < 10; r++)
                    for(int b = 0; b < 6; b++)
                        if((chevron_bits[r] >> (7 - b)) & 1) px(x + 7 + b, 49 + r, OS_BLACK);
            x += 20;
        }
    }
    else if(gt) {
        /* "Settings > Angle": the OS draws the row chevron between the words,
           7 px after the first, the second 20 px after it (measured) */
        char first[32];
        head(first, sizeof first, title, (int)(gt - title));
        int w1 = os_text_width(OSF_MENU, first);
        int x = 191 - (w1 + 20 + os_text_width(OSF_MENU, gt + 3)) / 2;
        os_text(OS_X + x, OS_Y + 45, OSF_MENU, OS_BLACK, first);
        for(int r = 0; r < 10; r++)
            for(int b = 0; b < 6; b++)
                if((chevron_bits[r] >> (7 - b)) & 1) px(x + w1 + 7 + b, 49 + r, OS_BLACK);
        os_text(OS_X + x + w1 + 20, OS_Y + 45, OSF_MENU, OS_BLACK, gt + 3);
    }
    else {
        int tw = os_text_width(OSF_MENU, title);
        os_text(OS_X + (popup_title_left ? 43 : 191 - tw / 2), OS_Y + 45, OSF_MENU, OS_BLACK, title);
    }

list:;
    bool checks = false;
    for(int i = 0; i < n; i++) if(items[i].flags & POP_CHECK_ANY) checks = true;
    int dx = checks ? 18 : 0;
    int num = set_v[SI_OPTNUM] ? 0 : -24;       /* no badges: the text moves left */
    dx += num;

    for(int k = 0; k < POP_ROWS && top + k < n; k++) {
        int i = top + k, y = ITEM0 + PITCH * k;
        popitem_t const *it = &items[i];
        if(rows >= 0 && i != sel && i != rows) {
            /* the row above a row that changed: only its dotted line */
            if(i + 1 != sel && i + 1 != rows) continue;
            for(int x = 31; x <= 346; x++) px(x, y + 21, OS_WHITE);
            if((it->flags & POP_PILL) ? i < n - 1
               : (i + 1 != sel || (items[sel].flags & POP_PILL)) && k < POP_ROWS - 1)
                for(int x = 32; x <= 344; x += 2) px(x, y + 21, OS_BLACK);
            continue;
        }
        if(rows != ROWS_ALL) {
            for(int r = k ? y - 3 : y - 4; r <= y + 21; r++) {
                /* (the lit row's bar covers its band but for the cut corners) */
                if(i == sel && !(it->flags & POP_PILL) && r != y - 4 && r != y + 21) continue;
                uint16_t *p = gint_vram + DWIDTH * (OS_Y + r) + OS_X + 31;
                for(int x = 31; x <= 346; x++) *p++ = OS_WHITE;
            }
            if(k == 0 && popup_whole_frame && sel != top) popup_row(ITEM0 - PITCH, false, true, false);
        }
        bool s = (i == sel), lit = s;      /* lit: a pill row's button */
        uint16_t fg = s ? OS_WHITE : OS_BLACK;
        if(it->flags & POP_PILL) {
            s = false;                         /* the button itself lights up */
            fg = OS_BLACK;
            if(i < n - 1)
                for(int x = 32; x <= 344; x += 2) px(x, y + 21, OS_BLACK);
        }
        else if(s) {
            for(int r = y - 4; r <= y + 21; r++) {
                bool edge = (r == y - 4 || r == y + 21);
                uint16_t *row = gint_vram + DWIDTH * (OS_Y + r) + OS_X;    /* (speed: no check per pixel) */
                for(int x = edge ? 32 : 31; x <= (edge ? 345 : 346); x++)
                    row[x] = OS_BLACK;
            }
            lit_row(y);
        }
        else if((i + 1 != sel || (items[sel].flags & POP_PILL)) && k < POP_ROWS - 1) {
            for(int x = 32; x <= 344; x += 2)
                px(x, y + 21, OS_BLACK);
        }
        /* a list that scrolls also has the line above its first row */
        if(k == 0 && !s && n > POP_ROWS && !popup_whole_frame)
            for(int x = 32; x <= 344; x += 2)
                px(x, y - 4, OS_BLACK);
        /* (measured: a toggle's row is not indented for the check column) */
        int bx = popup_whole_frame && (it->flags & (POP_TOGGLE_ON | POP_TOGGLE_OFF)) ? num : dx;
        if(items[sel].flags & POP_VALUE) badge_grey(BADGE_X + bx, y - 2, i, s);
        else badge(BADGE_X + bx, y - 2, i, s);
        if(it->flags & POP_CHECK)
            for(int r = 0; r < 7; r++)
                for(int b = 0; b < 10; b++)
                    if((check_bits[r] >> (15 - b)) & 1) px(44 + b, y + 5 + r, s ? OS_WHITE : 0x001f);
        if(it->label[0] == '\x02') {           /* a label cut from the OS (icons) */
            uint8_t const *b = it->label[1] == '0' ? fmt_label0 : fmt_label1;
            int w = it->label[1] == '0' ? FMT_LABEL0_W : FMT_LABEL1_W, nb = (w + 7) / 8;
            for(int r = 0; r < 18; r++)
                for(int i = 0; i < w; i++)
                    if((b[r * nb + i / 8] >> (7 - i % 8)) & 1) px(TEXT_X + dx + i, y + r, fg);
        }
        else if(it->label[0] == '\x03') {      /* a colour swatch and its name */
            uint16_t fill = popup_colours[(it->label[1] - '0') % POPUP_COLOURS];
            swatch(TEXT_X + dx, y, s && fill == OS_BLACK ? theme_ink_colour() : fill, fg);
            os_text(OS_X + TEXT_X + dx + 34, OS_Y + y, OSF_MENU, fg, it->label + 2);
        }
        else os_text(OS_X + TEXT_X + bx, OS_Y + y, OSF_MENU, fg, it->label);
        if(popup_art) popup_art(i, y, (it->flags & POP_PILL) ? lit : s);
        if(it->value && it->value[0] == '\x01')          /* icon: Fraction Result */
            bits1(304, y + 1, frac_icon_bits, 16, 17, fg);
        else if(it->value && (it->flags & POP_VALUE)) {
            int vw = os_text_width(OSF_MENU, it->value);
            os_text(OS_X + 336 - vw, OS_Y + y, OSF_MENU, fg, it->value);
            for(int x = 337 - vw; x < 335; x++) px(x, y + 18, fg);
        }
        else if(it->value) {
            int vw = os_text_width(OSF_MENU, it->value);
            os_text(OS_X + 322 - vw, OS_Y + y, OSF_MENU, fg, it->value);
        }
        if(popup_whole_frame && s && (it->flags & POP_TOGGLE_ON))
            bits1(296, y, toggle_sel_bits, 17, 28, OS_WHITE);
        else if(popup_whole_frame && !s && (it->flags & POP_TOGGLE_OFF))
            bits1(296, y, toggle_off_bits, 17, 28, OS_BLACK);
        else if(it->flags & (POP_TOGGLE_ON | POP_TOGGLE_OFF))
            toggle(297, y + 1, it->flags & POP_TOGGLE_ON, fg);
        if(it->flags & POP_CHEVRON)
            for(int r = 0; r < 10; r++)
                for(int b = 0; b < 6; b++)
                    if((chevron_bits[r] >> (7 - b)) & 1) px(333 + b, y + 4 + r, fg);
    }

    if(n > POP_ROWS && rows < 0) {
        int t0 = 68, t1 = 194, track = t1 - t0 + 1;
        if(rows == ROWS_LIST)
            for(int y = t0; y <= t1; y++)
                for(int x = 349; x <= 351; x++) px(x, y, OS_WHITE);
        int len = track * POP_ROWS / n;
        /* measured over 10 rows in Distribution: 68, 80, 93, 105, 118, 131 */
        int y0 = popup_whole_frame ? t0 + (track - 1) * top / n : t0 + (track * top + n / 2) / n;
        int y1 = y0 + len - 1;
        if(popup_whole_frame) {
            /* both ends cut from the 126 rows, each rounded on its own (fits
               7 to 26 items, Graph&Table; Statistics' 19 Settings) */
            y0 = t0 + 126 * top / n;
            y1 = t0 + 126 * (top + POP_ROWS) / n - 1;
        }
        if(y1 > t1) { y1 = t1; y0 = t1 - len + 1; }
        for(int y = y0; y <= y1; y++) px(350, y, OS_BLACK);
        for(int y = y0 + 1; y < y1; y++) { px(349, y, OS_BLACK); px(351, y, OS_BLACK); }
    }
    if(!drawing_only) dupdate();
}

static void draw(char const *title, popitem_t const *items, int n, int sel, int top,
                 void (*behind)(void))
{
    draw_rows(title, items, n, sel, top, behind, ROWS_ALL);
}

void popup_draw(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void))
{
    int top = sel >= POP_ROWS ? sel - POP_ROWS + 1 : 0;
    bool was = drawing_only;
    drawing_only = true;
    draw(title, items, n, sel, top, behind);
    drawing_only = was;
}

/* Key that picks item i directly: 1-9, 0, then A-E (XTT, FRAC, SQRT, POW, x²) */
static int pick_key(int i)
{
    static int const keys[BADGES] = { K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0,
        K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE };
    return i < BADGES ? keys[i] : -1;
}

int popup_list(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void))
{
    int top = 0;
    return popup_list_top(title, items, n, sel, &top, behind);
}

/* EZ1: popup_list that opens scrolled as *top was (the row picked kept on the
   screen) and leaves the scroll there: the real OS's Settings list stays put
   when a toggle is switched or a sub-list closes (measured: Calculate, rows
   5-9 with π√ Result lit stay 5-9 after OK) */
int popup_list_top(char const *title, popitem_t const *items, int n, int sel, int *at, void (*behind)(void))
{
    int top = *at, was = ROWS_ALL, was_top = 0;
    if(sel < 0 || sel >= n) sel = 0;
    if(top < 0 || top > n - POP_ROWS) top = n > POP_ROWS ? n - POP_ROWS : 0;
    if(top < 0) top = 0;
    popup_typed = -1;
    key_wait_release();
    while(1) {
        if(sel < top) top = sel;
        if(sel >= top + POP_ROWS) top = sel - POP_ROWS + 1;
        if(was >= 0 && (top != was_top || ((items[sel].flags ^ items[was].flags) & POP_VALUE))) was = ROWS_LIST;
        /* (art that draws outside its own row: the whole panel again, not the screen behind) */
        if(popup_art_whole && was != ROWS_ALL) { was = ROWS_ALL; popup_keep_under = true; }
        draw_rows(title, items, n, sel, top, behind, OS_SLOW ? ROWS_ALL : was);
        popup_keep_under = false;
        was = sel; was_top = top;
        int k = key_wait();
        if(k == K_UP)   sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        popup_from = sel;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) break;
        if(items[sel].flags & POP_VALUE) {
            /* on a value the number keys type it (its badges are greyed) */
            if(k == K_0 || (k >= K_1 && k <= K_9) || k == K_MINUS || k == K_DOT) { popup_typed = k; break; }
        }
        else for(int i = 0; i < n && i < BADGES; i++)
            if(k == pick_key(i)) { sel = i; goto done; }
        if(k == K_BACK || k == K_TOOLS || k == K_LEFT || k == K_AC) { sel = -1; break; }
    }
done:
    *at = top;
    key_wait_release();
    return sel;
}

int popup_menu(char const *title, char const *const *labels, int n, void (*behind)(void))
{
    popitem_t items[16];
    if(n > 16) n = 16;
    for(int i = 0; i < n; i++) { items[i].label = labels[i]; items[i].value = NULL; items[i].flags = 0; }
    return popup_list(title, items, n, 0, behind);
}


/* A question (Delete All? OK / Cancel): the error panel's frame stretched to
   132 rows from y 35, the title at the top left (x 43, y 45), the options
   from y 111 (measured on Graph&Table's Delete All). */
#define ASK_Y   35
#define ASK_H   132
#define ASK_ITEM0 111

static void stretched_panel(int y0, int h, int from)
{
    for(int r = from; r < h; r++) {
        int sr = r < 14 ? r : r >= h - 14 ? ERR_H - (h - r) : 14;
        for(int c = 0; c < ERR_W; c++) {
            int i = sr * ERR_W + c;
            PANEL_WHITE4(err_panel, i, c, ERR_W, ERR_X + c, y0 + r)
            int v = (err_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            if(v == 3) v = 1;
            if(sr >= 20 && sr < ERR_H - 14 && v == 2 && c > 10 && c < ERR_W - 15) v = 1;
            if(v) px(ERR_X + c, y0 + r, v == 1 ? OS_WHITE : OS_BLACK);
        }
    }
}

int popup_ask(char const *title, char const *const *items, int n, void (*behind)(void))
{
    int sel = 0;
    bool first = true;
    key_wait_release();
    while(1) {
        popup_under(behind, &first);
        /* (Graph&Table's, measured with its title row, has the whole frame) */
        if(popup_ask_title_y != 45) popup_frame(ASK_Y, ASK_H);
        else stretched_panel(ASK_Y, ASK_H, 0);
        os_text(OS_X + 43, OS_Y + popup_ask_title_y, OSF_MENU, OS_BLACK, title);
        for(int k = 0; k < n; k++) {
            int y = ASK_ITEM0 + PITCH * k;
            bool s = (k == sel);
            if(s)
                for(int r = y - 4; r <= y + 21; r++) {
                    bool edge = (r == y - 4 || r == y + 21);
                    for(int x = edge ? 32 : 31; x <= (edge ? 345 : 346); x++) px(x, r, OS_BLACK);
                }
            badge(BADGE_X, y - 2, k, s);
            os_text(OS_X + TEXT_X, OS_Y + y, OSF_MENU, s ? OS_WHITE : OS_BLACK, items[k]);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        if(k == K_OK || k == K_EXE) break;
        if(k == K_1 && n >= 1) { sel = 0; break; }
        if(k == K_2 && n >= 2) { sel = 1; break; }
        if(k == K_BACK || k == K_AC) { sel = -1; break; }
    }
    key_wait_release();
    return sel;
}


/* BAT1: Casio's compact choice popup (System > Power Properties): the panel
   fits the rows, the title is left-aligned, the current choice is checked and
   the bar starts on the first row; rows apart are dotted. 1, 2, 3 pick at once.
   Returns the row picked, or -1 (BACK, AC). */
#define CH_Y      61
#define CH_TITLE  10
#define CH_ITEM0  37
#define CH_DX     18        /* the check column, as popup_list's */
#define CH_PLAIN_DX 0
/* KEYS1: plain: the title centred and no check column (the Clipboard popup of SHIFT 0,
   measured on OS 02.20: the same panel, rows and badges) */
static int choose(char const *title, char const *const *items, int n, int checked, void (*behind)(void), bool plain)
{
    /* APPS1: more than five choices (System > Language, measured): the list popup's
       panel from y 35, five rows that scroll with its scrollbar, the title at the left */
    if(n > 5 && n <= 16 && !plain) {
        popitem_t it[16];
        for(int k = 0; k < n; k++) it[k] = (popitem_t){ items[k], NULL, POP_CHECK_ANY | (k == checked ? POP_CHECK : 0) };
        bool wf = popup_whole_frame;
        popup_title_left = popup_whole_frame = true;
        int r = popup_list(title, it, n, 0, behind);
        popup_title_left = false;
        popup_whole_frame = wf;
        return r;
    }
    int sel = 0, dx = plain ? CH_PLAIN_DX : CH_DX;
    bool first = true;
    key_wait_release();
    while(1) {
        popup_under(behind, &first);
        popup_frame(CH_Y, CH_ITEM0 + 6 + PITCH * n);
        int tx = plain ? (OS_W - os_text_width(OSF_MENU, title)) / 2 : 43;
        os_text(OS_X + tx, OS_Y + CH_Y + CH_TITLE, OSF_MENU, OS_BLACK, title);
        /* BAT2: the rule under the title, when the bar is not on the first row
           (measured: bat2_ref/bat_popup_row2.png; as popup_list's) */
        if(sel != 0) popup_row(CH_Y + CH_ITEM0 - PITCH, false, true, false);
        for(int k = 0; k < n; k++) {
            int y = CH_Y + CH_ITEM0 + PITCH * k;
            popup_row(y, k == sel, k < n - 1, k == checked);
            badge(BADGE_X + dx, y - 2, k, k == sel);
            os_text(OS_X + TEXT_X + dx, OS_Y + y, OSF_MENU, k == sel ? OS_WHITE : OS_BLACK, items[k]);
        }
        dupdate();
        int k = key_wait();
        if(k == K_UP) sel = (sel + n - 1) % n;
        if(k == K_DOWN) sel = (sel + 1) % n;
        if(k == K_OK || k == K_EXE || k == K_RIGHT) break;
        if(k == K_1 && n >= 1) { sel = 0; break; }
        if(k == K_2 && n >= 2) { sel = 1; break; }
        if(k == K_3 && n >= 3) { sel = 2; break; }
        if(k == K_BACK || k == K_AC || k == K_LEFT) { sel = -1; break; }
    }
    key_wait_release();
    return sel;
}

int popup_choose(char const *title, char const *const *items, int n, int checked, void (*behind)(void))
{
    return choose(title, items, n, checked, behind, false);
}

int popup_plain(char const *title, char const *const *items, int n, void (*behind)(void))
{
    return choose(title, items, n, -1, behind, true);
}

/* Number entry (X:, Y:, x Minimum:...): the error popup's panel without the
   icon, the label at (48, 86) in the menu font, the expression in the maths
   font at (54, 120), a 2-row underline at rows 144-145 from x 54 to 326
   (measured: Graph&Table x-Cal "Y:"). Returns true on EXE. */
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);
bool popup_input(char const *label, expr_t *e, void (*behind)(void), int first)
{
    cursor_t c = { e, first == -2 ? 0 : e->n };   /* -2: cursor before the old value */
    if(first >= 0) keypad_type(&c, first);
    bool once = true, was_tall = false;
    int mod = -1;
    key_wait_release();
    while(1) {
        /* (the screen behind shows SHIFT and ALPHA in its status bar) */
        if(keypad_mod() != mod) { mod = keypad_mod(); once = true; }
        /* (an expression taller or wider than the line runs over the panel's edge) */
        { int w_, up_, down_;
          m2_measure(e, &w_, &up_, &down_);
          bool tall = up_ + down_ > 21 || w_ > 260;
          if(tall || was_tall) once = true;
          was_tall = tall; }
        popup_under(behind, &once);
        for(int r = 0; r < ERR_H; r++)
            for(int cc = 0; cc < ERR_W; cc++) {
                int i = r * ERR_W + cc;
                PANEL_WHITE4(err_panel, i, cc, ERR_W, ERR_X + cc, ERR_Y + r)
                int v = (err_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
                if(v == 3 || (v == 2 && r > 20 && r < ERR_H - 14 && cc > 10 && cc < ERR_W - 15)) v = 1;
                if(v) px(ERR_X + cc, ERR_Y + r, v == 1 ? OS_WHITE : OS_BLACK);
            }
        os_text(OS_X + 48, OS_Y + 86, OSF_MENU, OS_BLACK, label);
        if(popup_whole_frame && m2_empty(e))   /* measured: just the cursor */
            for(int y = 120; y < 142; y++) { px(54, y, OS_BLACK); px(55, y, OS_BLACK); px(56, y, OS_BLACK); }
        else m2_draw(e, at_mid_x(54), at_mid_y(120), &c);
        for(int x = 54; x <= 326; x++) { px(x, 144, OS_BLACK); px(x, 145, OS_BLACK); }
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) { key_wait_release(); return true; }
        if(k == K_BACK) { key_wait_release(); return false; }
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        keypad_type(&c, k);
    }
}

/* A message in the error panel (warning icon), one or two lines; any key
   closes it. Measured: Graph&Table Modify "Equation does not / have a
   parameter ." lines at y 86 and 104; one line sits at 104 (Calculate). */
void popup_message(char const *l1, char const *l2, void (*behind)(void))
{
    behind();
    popup_dim();
    for(int r = 0; r < ERR_H; r++)
        for(int c = 0; c < ERR_W; c++) {
            int i = r * ERR_W + c;
            PANEL_WHITE4(err_panel, i, c, ERR_W, ERR_X + c, ERR_Y + r)
            int v = (err_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            static uint16_t const col[4] = { 0, OS_WHITE, OS_BLACK, 0xf800 };
            if(v) px(ERR_X + c, ERR_Y + r, col[v]);
        }
    os_text(OS_X + 72, OS_Y + (l2 ? 86 : 104), OSF_MENU, OS_BLACK, l1);
    if(l2) os_text(OS_X + 72, OS_Y + 104, OSF_MENU, OS_BLACK, l2);
    dupdate();
    key_wait_release();
    key_wait();
    key_wait_release();
}

/* CG100+ (UX5): the same panel with three lines (the Formula Solver's reasons) */
void popup_message3(char const *l1, char const *l2, char const *l3, void (*behind)(void))
{
    behind();
    popup_dim();
    for(int r = 0; r < ERR_H; r++)
        for(int c = 0; c < ERR_W; c++) {
            int i = r * ERR_W + c;
            PANEL_WHITE4(err_panel, i, c, ERR_W, ERR_X + c, ERR_Y + r)
            int v = (err_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            static uint16_t const col[4] = { 0, OS_WHITE, OS_BLACK, 0xf800 };
            if(v) px(ERR_X + c, ERR_Y + r, col[v]);
        }
    os_text(OS_X + 72, OS_Y + 78, OSF_MENU, OS_BLACK, l1);
    os_text(OS_X + 72, OS_Y + 96, OSF_MENU, OS_BLACK, l2);
    os_text(OS_X + 72, OS_Y + 114, OSF_MENU, OS_BLACK, l3);
    dupdate();
    key_wait_release();
    key_wait();
    key_wait_release();
}

/* For popups with their own rows (Distribution's Tail list): the question
   dialog's frame at any height, and a list row's selection bar and badge. */
void popup_frame(int y, int h)
{
    /* measured: the list popup's top corners over the question dialog's
       sides and bottom */
    stretched_panel(y, h, 16);
    for(int r = 0; r < 16; r++)
        for(int c = 0; c < POP_W; c++) {
            int i = r * POP_W + c;
            PANEL_WHITE4(pop_panel, i, c, POP_W, POP_X + c, y + r)
            int v = (pop_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            if(v) px(POP_X + c, y + r, v == 1 ? OS_WHITE : OS_BLACK);
        }
    /* the cut edges' checks fall one row out at some heights: these pixels
       are black at every height */
    for(int r = 8; r < h - 8; r++) { px(POP_X, y + r, OS_BLACK); px(POP_X + POP_W - 1, y + r, OS_BLACK); }
    int b = y + h - 1;
    px(28, b - 7, OS_BLACK);
    for(int i = 0; i < 5; i++) px(356 - i, b - 5 + i, OS_BLACK);
}

void popup_row(int y, bool sel, bool dotted, bool checked)
{
    if(sel) {
        for(int r = y - 4; r <= y + 21; r++) {
            bool edge = (r == y - 4 || r == y + 21);
            for(int x = edge ? 32 : 31; x <= (edge ? 345 : 346); x++) px(x, r, OS_BLACK);
        }
        lit_row(y);
    }
    else if(dotted)
        for(int x = 32; x <= 344; x += 2) px(x, y + 21, OS_BLACK);
    if(checked)
        for(int r = 0; r < 7; r++)
            for(int b = 0; b < 10; b++)
                if((check_bits[r] >> (15 - b)) & 1) px(44 + b, y + 5 + r, sel ? OS_WHITE : 0x001f);
}

void popup_badge(int x, int y, int k, bool sel)
{
    badge(x, y, k, sel);
}

/* "Enter Value" (measured, Distribution): popup_input's expression and
   underline in a taller panel with the title at the top over a dotted rule */
bool popup_value(char const *title, expr_t *e, void (*behind)(void), int first)
{
    cursor_t c = { e, e->n };
    if(first >= 0) keypad_type(&c, first);
    bool once = true, was_tall = false;
    int mod = -1;
    key_wait_release();
    while(1) {
        if(keypad_mod() != mod) { mod = keypad_mod(); once = true; }
        /* (an expression taller or wider than the line runs over the panel's edge) */
        { int w_, up_, down_;
          m2_measure(e, &w_, &up_, &down_);
          bool tall = up_ + down_ > 21 || w_ > 260;
          if(tall || was_tall) once = true;
          was_tall = tall; }
        popup_under(behind, &once);
        popup_frame(53, 108);
        os_text(OS_X + 48, OS_Y + 67, OSF_MENU, OS_BLACK, title);
        for(int x = 32; x <= 344; x += 2) px(x, 108, OS_BLACK);
        m2_draw(e, at_mid_x(54), at_mid_y(120), &c);
        for(int x = 54; x <= 326; x++) { px(x, 144, OS_BLACK); px(x, 145, OS_BLACK); }
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) { key_wait_release(); return true; }
        if(k == K_BACK) { key_wait_release(); return false; }
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        keypad_type(&c, k);
    }
}
