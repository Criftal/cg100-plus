/* THEME1: the palette layer (theme.h). */
#include "os.h"
#include "theme.h"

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
      C8(bez), C8(r), C8(g), C8(m), C8(c), C8(y), grey }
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
    return scale(c, p->ink, p->bg);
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
    seln = 0;
    /* every OS screen has the status bar (rows 0-22, black); a tab bar is the
       last 23 rows (os_tabs, at_bottom(193)). Either counts when at least half
       its pixels are black, so a screen without one keeps its page colours */
    bar0_y1 = mostly_black(FR_Y, FR_Y + 22) ? FR_Y + 22 : -1;
    int t0 = FR_Y + at_bottom(193), t1 = FR_Y + FR_H - 1;
    if(mostly_black(t0, t1)) { bar1_y0 = t0; bar1_y1 = t1; }
    else { bar1_y0 = 1 << 20; bar1_y1 = -1; }
}

bool theme_bar_row(int y)
{
    return y <= bar0_y1 || (y >= bar1_y0 && y <= bar1_y1);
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

__attribute__((optimize("O2")))
void __wrap_cg_update_rect(int x0, int y0, int x1, int y1)
{
    if(!theme_cur) { __real_cg_update_rect(x0, y0, x1, y1); return; }
    if(x0 < 0) x0 = 0;
    if(y0 < 0) y0 = 0;
    if(x1 > DWIDTH - 1) x1 = DWIDTH - 1;
    if(y1 > DHEIGHT - 1) y1 = DHEIGHT - 1;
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
