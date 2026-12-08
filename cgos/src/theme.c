/* THEME1: the palette layer (theme.h). */
#include "os.h"
#include "theme.h"
#include "batt.h"
#include "math2d.h"
#include "osfont.h"

/* 0xRRGGBB -> the display's RGB565 */
#define C8(h) (uint16_t)(((((h) >> 19) & 0x1f) << 11) | ((((h) >> 10) & 0x3f) << 5) | (((h) >> 3) & 0x1f))

/* The palettes. Every one passes tests/themetest.py: each text colour on its
   background has a WCAG contrast of at least 4.5 (High Contrast: 7), the
   graph colours at least 3 on the page and are told apart from each other.
   The graph colours keep their names (Plot/Line Color lists them: Red,
   Magenta, Green, Cyan, Yellow, and Casio's blue is the Blue one), so the
   accent stays a blue in every theme. ADD A THEME AT THE END ONLY. */
#define PAL(n, bg, ink, bar, bink, sel, sink, acc, mut, hi, dim, bez, r, g, m, c, y, grey) \
    { n, C8(bg), C8(ink), C8(bar), C8(bink), C8(sel), C8(sink), C8(acc), C8(mut), C8(hi), C8(dim), \
      C8(bez), C8(r), C8(g), C8(m), C8(c), C8(y), grey, 0 }
#define PALX(n, bg, ink, bar, bink, sel, sink, acc, mut, hi, dim, bez, r, g, m, c, y, grey, ex) \
    { n, C8(bg), C8(ink), C8(bar), C8(bink), C8(sel), C8(sink), C8(acc), C8(mut), C8(hi), C8(dim), \
      C8(bez), C8(r), C8(g), C8(m), C8(c), C8(y), grey, ex }
palette_t const palettes[] = {
    /*   name               bg        ink       bar       bar_ink   sel       sel_ink   accent    muted     hi        dim       bezel     red       green     magenta   cyan      yellow    grey */
    /* Light: Casio's own colours (never mapped: here for the tests and the list) */
    PAL("Light",           0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0x0000FF, 0x838183, 0x94CEFF, 0x000000, 0x000000, 0xFF0000, 0x00FF00, 0xFF00FF, 0x00FFFF, 0xFFFF00, 0),
    PAL("Dark",            0x121418, 0xE8EAED, 0x262A33, 0xE8EAED, 0x1F5FD6, 0xFFFFFF, 0x7CB0FF, 0x9AA0A6, 0x1E3A5F, 0x000000, 0x000000, 0xFF6B6B, 0x4ADE80, 0xF07BE0, 0x3FD7F0, 0xFFD84D, 0),
    PAL("Casio Unlocked",  0x000000, 0xFFFFFF, 0x1A1A1A, 0xFFFFFF, 0xFF1A08, 0x000000, 0x6FA8FF, 0xA0A0A0, 0x4A0E08, 0x000000, 0x000000, 0xFF1A08, 0x3DDC5A, 0xFF4FD8, 0x2EE6F0, 0xFFE03A, 0),
    PAL("High Contrast",   0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0x0000C8, 0x404040, 0xBFE3FF, 0x000000, 0x000000, 0xC00000, 0x006B00, 0xA0009A, 0x00707A, 0x8A6A00, 0),
    PAL("Midnight",        0x0B1330, 0xE4EAF8, 0x162350, 0xE4EAF8, 0x3557C8, 0xFFFFFF, 0x8DB8FF, 0x9AA6C4, 0x223A78, 0x000000, 0x000000, 0xFF7A7A, 0x5EE08A, 0xF08AE8, 0x52D8F2, 0xFFD95A, 0),
    PAL("Ocean",           0x0A2A33, 0xE0F4F6, 0x0F3D4A, 0xE0F4F6, 0x0E7C86, 0xFFFFFF, 0x7FC4FF, 0x93B8BF, 0x134E5C, 0x000000, 0x000000, 0xFF7F7F, 0x6EE39A, 0xF28CE6, 0x5BE7F0, 0xFFDD66, 0),
    PAL("Forest",          0x10231A, 0xE4F0E6, 0x1B3A2B, 0xE4F0E6, 0x2E7D4F, 0xFFFFFF, 0x86BCFF, 0x9DB8A5, 0x24503A, 0x000000, 0x000000, 0xFF8070, 0x7EE89A, 0xF08CE0, 0x5ED8E8, 0xF2D65C, 0),
    PAL("Sunset",          0xFFF4E8, 0x3A1F14, 0x8A3A1E, 0xFFF4E8, 0xC2410C, 0xFFFFFF, 0x1D4ED8, 0x7A5A4A, 0xFFD9B8, 0x3A1F14, 0x3A1F14, 0xD0201A, 0x1F7A33, 0xB0207A, 0x0F7C8A, 0x9A7400, 0),
    PAL("Solarized Light", 0xFDF6E3, 0x073642, 0x073642, 0xFDF6E3, 0x2073B5, 0xFFFFFF, 0x1E6FB0, 0x586E75, 0xEEE8D5, 0x073642, 0x002B36, 0xDC322F, 0x6F8000, 0xD33682, 0x1D8F86, 0xA07800, 0),
    PAL("Solarized Dark",  0x002B36, 0xEEE8D5, 0x073642, 0xEEE8D5, 0x0E5A8A, 0xFDF6E3, 0x5FB0F0, 0x93A1A1, 0x0B4B5A, 0x000000, 0x000000, 0xF0605A, 0xA8C020, 0xF06AA8, 0x3ECFC0, 0xE0B020, 0),
    PAL("Mono",            0xF2F2EE, 0x1A1A1A, 0x1A1A1A, 0xF2F2EE, 0x3A3A3A, 0xF2F2EE, 0x2E4F7A, 0x5E5E5E, 0xD6D6D2, 0x1A1A1A, 0x000000, 0xA8473F, 0x4E7A45, 0x8E4F86, 0x3E7A82, 0x8A7430, 1),
    PAL("Mint",            0xEFFAF5, 0x10362A, 0x0F5A45, 0xEFFAF5, 0x15805F, 0xFFFFFF, 0x1F5FC4, 0x4F6E64, 0xC6EEDD, 0x10362A, 0x000000, 0xD0302A, 0x1E8A3C, 0xB02A90, 0x0E8090, 0x9A7A00, 0),
    /* FEMBOY (Sayer 7 Dec 17:47: public, at the very bottom of the list). Soft pink page, deep plum
       text, hot-pink lit rows, a rose-to-lavender gradient on the bars (bar = its middle; theme.c
       FB_G0/FB_G1), baby-blue fill. The graph colours keep their names: Red is a hot pink-red, Magenta
       a lavender-purple, Cyan a baby blue, Blue (the accent) a periwinkle blue. extras = 1 (theme.h) */
    PALX("Femboy",         0xFFF6FA, 0x3A1940, 0xA2489E, 0xFFFFFF, 0xC8317A, 0xFFFFFF, 0x3D5CD6, 0x7A5E78, 0xD4E8FF, 0x3A1940, 0x3A1940, 0xD81B67, 0x2A8550, 0x9A3CC8, 0x1A80B0, 0x9C7400, 0, 1),
};
int const theme_count = sizeof palettes / sizeof palettes[0];
int theme_cur;

//--- One colour ------------------------------------------------------------------

static int lum8(int r, int g, int b) { return (r * 54 + g * 183 + b * 19) >> 8; }

/* Any other colour (icons, pictures, a dotted grey): Casio's black is at one
   end of the scale and its white at the other; a dark palette turns its
   lightness over first (hue kept), so a dark blue icon line stays a blue line
   that shows on the dark page */
static uint16_t scale(uint16_t c, uint16_t black, uint16_t white)
{
    int v[3] = { (c >> 11) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3 };
    v[0] |= v[0] >> 5; v[1] |= v[1] >> 6; v[2] |= v[2] >> 5;
    if(palettes[theme_cur].grey)        /* pictures in greys (Mono) */
        v[0] = v[1] = v[2] = lum8(v[0], v[1], v[2]);
    int a[3] = { (black >> 11) << 3, ((black >> 5) & 63) << 2, (black & 31) << 3 };
    int b[3] = { (white >> 11) << 3, ((white >> 5) & 63) << 2, (white & 31) << 3 };
    int *lo = a, *hi = b;               /* 0 -> black's colour, 255 -> white's */
    if(lum8(a[0], a[1], a[2]) > lum8(b[0], b[1], b[2])) {
        /* dark palette: lightness turned over (HSL L -> 1 - L, same hue), so
           Casio's black (now 255) lands on the light ink, its white on the page */
        int mx = v[0] > v[1] ? (v[0] > v[2] ? v[0] : v[2]) : (v[1] > v[2] ? v[1] : v[2]);
        int mn = v[0] < v[1] ? (v[0] < v[2] ? v[0] : v[2]) : (v[1] < v[2] ? v[1] : v[2]);
        int s = 255 - mx - mn;
        for(int i = 0; i < 3; i++) v[i] += s;
        lo = b; hi = a;
    }
    for(int i = 0; i < 3; i++) {
        if(v[i] < 0) v[i] = 0;
        if(v[i] > 255) v[i] = 255;
        v[i] = lo[i] + (hi[i] - lo[i]) * v[i] / 255;
    }
    return (uint16_t)(((v[0] >> 3) << 11) | ((v[1] >> 2) << 5) | (v[2] >> 3));
}

/* k/8 of a, the rest b */
static uint16_t mix(uint16_t a, uint16_t b, int k)
{
    int r = ((a >> 11) * k + (b >> 11) * (8 - k)) / 8;
    int g = (((a >> 5) & 63) * k + ((b >> 5) & 63) * (8 - k)) / 8;
    int bl = ((a & 31) * k + (b & 31) * (8 - k)) / 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

/* FEMBOY: the colours of the extras (theme.h) */
#define FB_G0     C8(0xC03A7C)     /* the bars' gradient: rose at the left ... */
#define FB_G1     C8(0x8456C0)     /* ... lavender at the right (white text >= 4.9 all along) */
#define FB_HEART  C8(0xFFC8E6)     /* the status bar's heart */
#define FB_CURSOR C8(0xD81B67)     /* the cursor: hot pink (4.5 on the page) */
#define FB_TINT   C8(0xF4B6DA)     /* the pastel the light parts of a picture lean to */

/* the extras' state (below, FEMBOY) */
static bool fb_on(void);
static void fb_frame(int nsel);
static int fb_n, fb_seln;
static uint16_t fb_grad[DWIDTH];
static int16_t fb_cx, fb_cy, fb_cw, fb_ch;
static int fb_grad_w;

/* a picture's light colours (its fills) lean 3/8 to pastel pink, its middle ones
   1/8; its dark lines stay, so an icon keeps its drawing */
static uint16_t fb_tint(uint16_t v)
{
    int l = lum8((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3);
    return l >= 112 ? mix(FB_TINT, v, 3) : l >= 48 ? mix(FB_TINT, v, 1) : v;
}

uint16_t theme_map(uint16_t c, int bar)
{
    palette_t const *p = &palettes[theme_cur];
    switch(c) {
    case TH_T_DIM:     return p->dim;
    case TH_T_SEL:     return p->sel;
    case TH_T_SEL_INK: return p->sel_ink;
    case TH_T_INK:     return p->ink;
    case TH_T_GRID:    return mix(p->cyan, p->bg, 3);
    }
    if(bar == TH_ON_SEL) {
        /* a colour on a lit row (an icon): onto the row's scale when the row is
           dark under light text; on a light row under dark text (Casio
           Unlocked's red) that scale is too narrow to keep an icon's colours
           apart, so they stay Casio's own, made for its black lit rows */
        int s = lum8((p->sel >> 11) << 3, ((p->sel >> 5) & 63) << 2, (p->sel & 31) << 3);
        int k = lum8((p->sel_ink >> 11) << 3, ((p->sel_ink >> 5) & 63) << 2, (p->sel_ink & 31) << 3);
        return s > k ? c : scale(c, p->sel, p->sel_ink);
    }
    if(bar) {
        if(c == 0x0000) return p->bar;
        if(c == 0xffff) return p->bar_ink;
        return scale(c, p->bar, p->bar_ink);
    }
    switch(c) {
    case 0xffff: return p->bg;
    case 0x0000: return p->ink;
    case 0x001f: return p->accent;
    case 0xf800: return p->red;
    case 0x07e0: return p->green;
    case 0xf81f: return p->magenta;
    case 0x07ff: return p->cyan;
    case 0xffe0: return p->yellow;
    case 0x8410: case 0x7412: return p->muted;
    case 0x967f: return p->hi;
    }
    uint16_t v = scale(c, p->ink, p->bg);
    if(p->extras) v = fb_tint(v);
    return v;
}

uint16_t theme_untag(uint16_t c)
{
    if(c == TH_T_DIM || c == TH_T_SEL || c == TH_T_INK) return 0x0000;
    if(c == TH_T_SEL_INK) return 0xffff;
    if(c == TH_T_GRID) return 0x07ff;
    return c;
}

//--- Rows --------------------------------------------------------------------------

/* What each colour became: one small cache for the page, one for the bars
   (a miss works it out; a frame has a few dozen colours) */
#define CACHE 256
static uint32_t cache[3][CACHE];       /* (colour << 16) | mapped */
static bool cache_used[3][CACHE];

void theme_set(int t)
{
    theme_cur = t >= 0 && t < theme_count ? t : 0;
    for(int k = 0; k < 3; k++)
        for(int i = 0; i < CACHE; i++) cache_used[k][i] = false;
    fb_n = fb_seln = 0;
    fb_cw = 0;
    fb_grad_w = 0;          /* FEMBOY: the gradient is worked out at the next frame (fb_frame) */
}

static inline uint16_t lookup(uint16_t c, int bar)
{
    int h = (c ^ (c >> 8) ^ (c >> 5)) & (CACHE - 1);
    uint32_t e = cache[bar][h];
    if(cache_used[bar][h] && (e >> 16) == c) return (uint16_t)e;
    uint16_t v = theme_map(c, bar);
    cache[bar][h] = ((uint32_t)c << 16) | v;
    cache_used[bar][h] = true;
    return v;
}

/* the frame's rows (VRAM coordinates) drawn as bars this frame */
static int bar0_y1 = -1, bar1_y0 = 1 << 20, bar1_y1 = -1;

static bool mostly_black(int y0, int y1)
{
    int black = 0, all = 0;
    for(int y = y0; y <= y1; y += 2) {
        uint16_t const *row = gint_vram + DWIDTH * y + FR_X;
        for(int x = 0; x < FR_W; x += 4, all++)
            black += row[x] == 0x0000 || row[x] == TH_T_DIM;
    }
    return 2 * black >= all;
}

#define SEL_MAX 16
static int16_t selr[SEL_MAX][4];
static int seln;

void theme_sel_rect(int x0, int y0, int x1, int y1)
{
    if(!theme_cur || seln >= SEL_MAX) return;
    selr[seln][0] = x0 < 0 ? 0 : x0;
    selr[seln][1] = y0 < 0 ? 0 : y0;
    selr[seln][2] = x1 > DWIDTH - 1 ? DWIDTH - 1 : x1;
    selr[seln][3] = y1 > DHEIGHT - 1 ? DHEIGHT - 1 : y1;
    seln++;
}

void theme_sel_drop(void)
{
    seln = 0;
}

void theme_frame(void)
{
    for(int i = 0; i < seln; i++)
        for(int y = selr[i][1]; y <= selr[i][3]; y++) {
            uint16_t *row = gint_vram + DWIDTH * y;
            for(int x = selr[i][0]; x <= selr[i][2]; x++) {
                if(row[x] == 0x0000) row[x] = TH_T_SEL;
                else if(row[x] == 0xffff) row[x] = TH_T_SEL_INK;
            }
        }
    int nsel = seln;
    seln = 0;
    /* every OS screen has the status bar (rows 0-22, black); a tab bar is the
       last 23 rows (os_tabs, at_bottom(193)). Either counts when at least half
       its pixels are black, so a screen without one keeps its page colours */
    bar0_y1 = mostly_black(FR_Y, FR_Y + 22) ? FR_Y + 22 : -1;
    int t0 = FR_Y + at_bottom(193), t1 = FR_Y + FR_H - 1;
    if(mostly_black(t0, t1)) { bar1_y0 = t0; bar1_y1 = t1; }
    else { bar1_y0 = 1 << 20; bar1_y1 = -1; }
    if(fb_on()) fb_frame(nsel);
}

bool theme_bar_row(int y)
{
    return y <= bar0_y1 || (y >= bar1_y0 && y <= bar1_y1);
}

//--- FEMBOY: the extras (theme.h) ------------------------------------------------------

/* Bitmaps: rows of up to 16 pixels, the leftmost in bit 15 */
static uint16_t const fb_heart9[8] = {     /* the status bar's heart, 9 x 8 */
    0x6300, 0xF780, 0xFF80, 0xFF80, 0x7F00, 0x3E00, 0x1C00, 0x0800 };
static uint16_t const fb_heart7[6] = {     /* a lit row's heart, 7 x 6 */
    0x6C00, 0xFE00, 0xFE00, 0x7C00, 0x3800, 0x1000 };
static uint16_t const fb_spark7[7] = {     /* the HOME tile's sparkles, 7 x 7 and 5 x 5 */
    0x1000, 0x1000, 0x3800, 0xFE00, 0x3800, 0x1000, 0x1000 };
static uint16_t const fb_spark5[5] = {
    0x2000, 0x2000, 0xF800, 0x2000, 0x2000 };

/* the splash line, as a mask (theme_splash): 1 bit a pixel, FB_SPW wide */
#define FB_SPW 192
#define FB_SPH 12
char const theme_splash_text[] = "you've got this, cutie";
static uint8_t fb_splash_mask[FB_SPH][FB_SPW / 8];
static int fb_splash_w;                 /* its width; 0: not shown (or the first key came) */

/* What goes over this frame: a bitmap in one colour at x, y (screen) */
typedef struct {
    int16_t x, y;
    uint8_t w, h;
    uint16_t c;
    uint16_t const *rows;               /* NULL: the splash mask */
} fb_spr_t;
#define FB_MAX 12
static fb_spr_t fb_spr[FB_MAX];         /* (fb_n of them) */
static int16_t fb_sel[SEL_MAX][4];      /* the lit boxes last shown (fb_seln: a frame shown again keeps them) */
/* fb_grad: the bars' colour at each x; fb_cx..fb_ch: the cursor's box (math2d.c's
   blink box while its bar is drawn), 0 wide = none */

static bool fb_on(void) { return palettes[theme_cur].extras; }
bool theme_fb_plain;

static void fb_add(int x, int y, int w, int h, uint16_t c, uint16_t const *rows)
{
    if(fb_n >= FB_MAX) return;
    fb_spr[fb_n++] = (fb_spr_t){ x, y, w, h, c, rows };
}

/* every pixel of the box (screen, ends included) is the colour c in VRAM */
static bool fb_empty(int x0, int y0, int x1, int y1, uint16_t c)
{
    if(x0 < FR_X || y0 < FR_Y || x1 >= FR_X + FR_W || y1 >= FR_Y + FR_H || x0 > x1 || y0 > y1) return false;
    for(int y = y0; y <= y1; y++) {
        uint16_t const *row = gint_vram + DWIDTH * y;
        for(int x = x0; x <= x1; x++)
            if(row[x] != c) return false;
    }
    return true;
}

/* A lit list row: a heart in the bar's empty space nearest its right end, 3
   columns clear of anything on the bar. A lit HOME tile (a tall box): a sparkle
   in its empty top-left corner and a small one in the bottom-right. */
static void fb_lit(int x0, int y0, int x1, int y1)
{
    int w = x1 - x0 + 1, h = y1 - y0 + 1;
    if(h >= 28 && w >= 40) {
        if(fb_empty(x0 + 2, y0 + 1, x0 + 11, y0 + 10, TH_T_SEL)) fb_add(x0 + 4, y0 + 3, 7, 7, palettes[theme_cur].sel_ink, fb_spark7);
        if(fb_empty(x1 - 9, y1 - 8, x1 - 1, y1 - 1, TH_T_SEL)) fb_add(x1 - 7, y1 - 6, 5, 5, palettes[theme_cur].sel_ink, fb_spark5);
        return;
    }
    if(h < 10 || h > 27 || w < 120) return;
    /* after the row's name: the first clear stretch of 44 columns (wider than a
       space between words in any font) after something on the bar; the heart 8
       columns into it */
    int ty = y0 + (h - 6) / 2, run = 0;
    bool seen = false;
    /* a column is clear over the heart's rows and one more above and below (what
       the heart covers is always checked; a letter's tail beyond them is never covered) */
    if(ty - 1 < y0 || ty + 6 > y1) return;
    uint16_t const *top = gint_vram + DWIDTH * (ty - 1), *end = top + DWIDTH * 8;
    for(int x = x0 + 1; x < x1; x++) {
        bool clear = true;
        for(uint16_t const *q = top + x; q < end + x; q += DWIDTH)
            if(*q != TH_T_SEL) { clear = false; break; }
        if(!clear) { seen = true; run = 0; continue; }
        /* (pastel pink, not the row's text colour: it reads as a decoration, never as part of the row) */
        if(seen && ++run == 44) { fb_add(x - 43 + 8, ty, 7, 6, FB_HEART, fb_heart7); return; }
    }
}

/* the cursor: math2d.c's blink box while its bar is on the screen (all black),
   a normal (3 px) or small (2 px) one; INS's arrow is left as it is */
static void fb_cursor(void)
{
    extern m2_blink_t m2_blink __attribute__((weak));
    fb_cw = 0;
    if(!&m2_blink) return;
    m2_blink_t const *b = &m2_blink;
    if(!b->w || b->w > 3 || b->h < 6) return;
    if(!fb_empty(b->x0, b->y0, b->x0 + b->w - 1, b->y0 + b->h - 1, 0x0000)) return;
    fb_cx = b->x0; fb_cy = b->y0; fb_cw = b->w; fb_ch = b->h;
}

/* the bars' gradient over the frame's width (again when Full Screen changes it) */
static void fb_gradient(void)
{
    if(fb_grad_w == FR_W) return;
    fb_grad_w = FR_W;
    int r0 = FB_G0 >> 11, g0 = (FB_G0 >> 5) & 63, b0 = FB_G0 & 31;
    int r1 = FB_G1 >> 11, g1 = (FB_G1 >> 5) & 63, b1 = FB_G1 & 31;
    int d = FR_W - 1;
    for(int x = 0; x < DWIDTH; x++) {
        int k = x - FR_X;
        k = k < 0 ? 0 : k > d ? d : k;
        fb_grad[x] = (uint16_t)(((r0 + (r1 - r0) * k / d) << 11) | ((g0 + (g1 - g0) * k / d) << 5) | (b0 + (b1 - b0) * k / d));
    }
}

/* once a frame (theme_frame), after the lit rows are tagged and the bars found */
static void fb_frame(int nsel)
{
    palette_t const *p = &palettes[theme_cur];
    fb_gradient();
    if(nsel) {
        for(int i = 0; i < nsel; i++)
            for(int k = 0; k < 4; k++) fb_sel[i][k] = selr[i][k];
        fb_seln = nsel;
    }
    fb_n = 0;
    if(bar0_y1 >= 0) {
        /* the heart: 8 columns in from the bar's right end, if nothing is there */
        int hx = FR_X + FR_W - 17, hy = FR_Y + 7;
        bool heart = fb_empty(hx - 3, hy - 2, hx + 11, hy + 9, 0x0000);
        if(heart) fb_add(hx, hy, 9, 8, FB_HEART, fb_heart9);
        /* the splash line, ending 8 columns left of the heart (on HOME: right of its title) */
        if(fb_splash_w) {
            int sx = hx - 8 - fb_splash_w, sy = FR_Y + 6;
            if(fb_empty(sx - 4, sy - 2, sx + fb_splash_w + 3, sy + FB_SPH + 1, 0x0000))
                fb_add(sx, sy, fb_splash_w, FB_SPH, p->bar_ink, NULL);
        }
    }
    /* the lit boxes still lit (a frame shown again without drawing keeps its tags) */
    for(int i = 0; i < fb_seln; i++) fb_lit(fb_sel[i][0], fb_sel[i][1], fb_sel[i][2], fb_sel[i][3]);
    fb_cursor();
}

/* after theme_row mapped the row: the gradient on the bars, then what goes over */
__attribute__((optimize("O2")))
static void fb_row(uint16_t *dst, uint16_t const *src, int x0, int y, int a, int b)
{
    if(y <= bar0_y1 || (y >= bar1_y0 && y <= bar1_y1))
        for(int i = a; i < b; i++)
            if(src[i] == 0x0000) dst[i] = fb_grad[x0 + i];
    if(theme_fb_plain) return;
    for(int s = 0; s < fb_n; s++) {
        fb_spr_t const *sp = &fb_spr[s];
        int r = y - sp->y;
        if(r < 0 || r >= sp->h) continue;
        for(int k = 0; k < sp->w; k++) {
            int i = sp->x + k - x0;
            if(i < a || i >= b) continue;
            bool on = sp->rows ? (sp->rows[r] >> (15 - k)) & 1 : (fb_splash_mask[r][k >> 3] >> (7 - (k & 7))) & 1;
            if(on) dst[i] = sp->c;
        }
    }
    /* the cursor: hot pink; the normal one has a heart on its top, 7 wide (two
       columns more on each side, drawn only where the page is), whose point
       runs into the bar:  .XX.XX. / XXXXXXX / XXXXXXX / .XXXXX. / ..XXX.. */
    int r = y - fb_cy;
    if(fb_cw && r >= 0 && r < fb_ch) {
        static uint8_t const top[4] = { 0x36, 0x7f, 0x7f, 0x3e };   /* bit 6 = column -2 */
        for(int k = -2; k <= fb_cw + 1; k++) {
            int i = fb_cx + k - x0;
            if(i < a || i >= b) continue;
            bool side = k < 0 || k >= fb_cw;
            bool on = fb_cw == 3 && r < 4 ? (top[r] >> (4 - k)) & 1 : !side;
            if(!on && !side && r == 0) { dst[i] = palettes[theme_cur].bg; continue; }   /* the notch */
            if(!on || (side && src[i] != 0xffff)) continue;
            dst[i] = FB_CURSOR;
        }
    }
}

/* At the start (main.c, before HOME): the splash line is drawn once in the OS
   font into VRAM (HOME then draws its whole screen over it) and kept as a mask */
void theme_splash(void)
{
    fb_splash_w = 0;
    if(!fb_on()) return;
    int w = os_text_width(OSF_SMALL, theme_splash_text);
    if(w <= 0 || w > FB_SPW) return;
    drect(0, 0, FB_SPW + 1, FB_SPH + 1, OS_WHITE);
    os_text(0, 0, OSF_SMALL, OS_BLACK, theme_splash_text);
    for(int y = 0; y < FB_SPH; y++)
        for(int x = 0; x < FB_SPW; x++) {
            bool on = x < w && gint_vram[DWIDTH * y + x] != OS_WHITE;
            if(on) fb_splash_mask[y][x >> 3] |= 0x80 >> (x & 7);
            else fb_splash_mask[y][x >> 3] &= ~(0x80 >> (x & 7));
        }
    drect(0, 0, FB_SPW + 1, FB_SPH + 1, OS_WHITE);
    fb_splash_w = w;
}

/* the first key: the splash line goes (keywait.c) */
void theme_key(void)
{
    fb_splash_w = 0;
}

__attribute__((optimize("O2")))
void theme_row(uint16_t *dst, uint16_t const *src, int x0, int n, int y)
{
    palette_t const *p = &palettes[theme_cur];
    /* round the frame: the bezel */
    int a = FR_X - x0, b = FR_X + FR_W - x0;
    if(y < FR_Y || y >= FR_Y + FR_H) a = b = n;
    if(a < 0) a = 0;
    if(b > n) b = n;
    if(a > b) a = b;
    for(int i = 0; i < a; i++) dst[i] = p->bezel;
    for(int i = b; i < n; i++) dst[i] = p->bezel;
    int bar = y <= bar0_y1 || (y >= bar1_y0 && y <= bar1_y1);
    /* the surface a colour other than black and white sits on: the black,
       white or lit pixels on its left and right (an icon on a lit row maps
       onto the row's colours, one on the page onto the page's) */
    int on = bar;
    uint16_t last, val;
    if(a >= b) return;
    last = (uint16_t)~src[a];
    val = 0;
    for(int i = a; i < b; i++) {
        uint16_t c = src[i];
        if(c != last) {
            last = c;
            int m = on;
            if(c == TH_T_SEL || c == TH_T_SEL_INK) on = m = TH_ON_SEL;
            else if(c == 0x0000 || c == 0xffff) on = m = bar;
            else if(on == TH_ON_SEL) {
                /* ... and to its right: a lit tile's rounded corner (grey, next to the page) stays the page's */
                int j = i + 1;
                while(j < b && src[j] != 0x0000 && src[j] != 0xffff && src[j] != TH_T_SEL && src[j] != TH_T_SEL_INK) j++;
                if(j < b && src[j] != TH_T_SEL && src[j] != TH_T_SEL_INK) m = bar;
            }
            val = lookup(c, m);
        }
        dst[i] = val;
    }
    if(palettes[theme_cur].extras) fb_row(dst, src, x0, y, a, b);
}

//--- Drawing ---------------------------------------------------------------------

uint16_t theme_dim_colour(void)
{
    return theme_cur ? TH_T_DIM : OS_BLACK;
}

uint16_t theme_ink_colour(void)
{
    return theme_cur ? TH_T_INK : OS_BLACK;
}

uint16_t theme_grid_colour(void)
{
    return theme_cur ? TH_T_GRID : 0x07ff;
}

//--- The display (calculator only: the simulator maps in its dump) ----------------

#ifndef M2_HOST
#include <gint/drivers/r61524.h>
#include <gint/dma.h>
#include <gint/kmalloc.h>

void __real_dupdate(void);
void __real_cg_update_rect(int x0, int y0, int x1, int y1);

/* The frame goes out 8 rows at a time: one strip is mapped while the DMA
   sends the other. The DMA reads physical RAM, so the strips come from the
   arena gint takes its VRAM from (_ostk) and are used through the uncached
   P2 alias, as gint uses its VRAM (a static buffer is in the add-in's
   TLB-mapped RAM, which the DMA cannot read). No room there: the pixels go
   to the display by the CPU, a row at a time. */
#define STRIP 8
static uint16_t *strip[2];
static int strips;                  /* 0 not tried, 1 there, -1 none */
static uint16_t rowbuf[DWIDTH];     /* the CPU's row (cg_update_rect, no strips) */

static bool get_strips(void)
{
    if(strips) return strips > 0;
    strips = -1;
    char const *arena = kmalloc_get_arena("_ostk") ? "_ostk" : NULL;
    uint32_t r = (uint32_t)kmalloc(2 * DWIDTH * STRIP * 2 + 32, arena);
    if(!r) return false;
    if(r < 0x80000000u || r >= 0xc0000000u) { kfree((void *)r); return false; }
    r = (((r + 31) & ~31u) & 0x1fffffff) | 0xa0000000;
    strip[0] = (uint16_t *)r;
    strip[1] = strip[0] + DWIDTH * STRIP;
    strips = 1;
    return true;
}

__attribute__((optimize("O2")))
void __wrap_dupdate(void)
{
    batt_frame();               /* BAT2: the battery icon of the level last read */
    if(!theme_cur) { __real_dupdate(); return; }
    theme_frame();
    if(get_strips()) {
        for(int y = 0, k = 0; y < DHEIGHT; y += STRIP, k ^= 1) {
            uint16_t *s = strip[k];
            for(int r = 0; r < STRIP; r++)
                theme_row(s + DWIDTH * r, gint_vram + DWIDTH * (y + r), 0, DWIDTH, y + r);
            /* r61524_display reads from vram + y rows (that is the strip); it waits
               for the strip before, so this one is mapped while that one is sent */
            r61524_display(s - DWIDTH * y, y, STRIP, R61524_DMA);
        }
        dma_transfer_wait(0);
        return;
    }
    dma_transfer_wait(0);
    r61524_start_frame(0, DWIDTH - 1, 0, DHEIGHT - 1);
    volatile uint16_t *lcd = (void *)0xb4000000;
    for(int y = 0; y < DHEIGHT; y++) {
        theme_row(rowbuf, gint_vram + DWIDTH * y, 0, DWIDTH, y);
        for(int x = 0; x < DWIDTH; x++) *lcd = rowbuf[x];
    }
}

/* BOOT2: a whole frame made row by row (row(dst, y)), to the display as it
   is, past the palette (boot.c's power-off cross-fade: the screen as shown and
   the mark mixed) */
__attribute__((optimize("O2")))
void theme_send_rows(void (*row)(uint16_t *dst, int y))
{
    if(get_strips()) {
        for(int y = 0, k = 0; y < DHEIGHT; y += STRIP, k ^= 1) {
            uint16_t *s = strip[k];
            for(int r = 0; r < STRIP; r++) row(s + DWIDTH * r, y + r);
            r61524_display(s - DWIDTH * y, y, STRIP, R61524_DMA);
        }
        dma_transfer_wait(0);
        return;
    }
    dma_transfer_wait(0);
    r61524_start_frame(0, DWIDTH - 1, 0, DHEIGHT - 1);
    volatile uint16_t *lcd = (void *)0xb4000000;
    for(int y = 0; y < DHEIGHT; y++) {
        row(rowbuf, y);
        for(int x = 0; x < DWIDTH; x++) *lcd = rowbuf[x];
    }
}

__attribute__((optimize("O2")))
void __wrap_cg_update_rect(int x0, int y0, int x1, int y1)
{
    batt_frame();               /* BAT2: as dupdate (a status bar sent on its own) */
    if(!theme_cur) { __real_cg_update_rect(x0, y0, x1, y1); return; }
    if(x0 < 0) x0 = 0;
    if(y0 < 0) y0 = 0;
    if(x1 > DWIDTH - 1) x1 = DWIDTH - 1;
    if(y1 > DHEIGHT - 1) y1 = DHEIGHT - 1;
    /* FEMBOY: the cursor's heart is two columns wider on each side than its box */
    if(fb_on()) {
        fb_cursor();
        x0 -= 2;
        x1 += 2;
        if(x0 < 0) x0 = 0;
        if(x1 > DWIDTH - 1) x1 = DWIDTH - 1;
    }
    if(x1 < x0 || y1 < y0) return;
    /* (the bars found by the last dupdate stay) */
    dma_transfer_wait(0);
    r61524_start_frame(x0, x1, y0, y1);
    volatile uint16_t *lcd = (void *)0xb4000000;
    for(int y = y0; y <= y1; y++) {
        theme_row(rowbuf, gint_vram + DWIDTH * y + x0, x0, x1 - x0 + 1, y);
        for(int x = 0; x <= x1 - x0; x++) *lcd = rowbuf[x];
    }
}
#endif
