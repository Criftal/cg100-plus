/* THEME1: the palette layer (theme.h). THEME2: icon colours per theme, the
   active tab, preview areas (the Theme picker), and the frame to the panel in
   one transfer as Light's (theme_present). */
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
   accent stays a blue in every theme.
   THEME2: ic1, ic2, ic3 are the theme's icon colours. Casio's icons are drawn
   in blues (navy lines, blue, light-blue fills), oranges/reds and a few
   yellows/greens; on the way to the display each picture colour keeps how
   much white and black it has (its HWB whiteness and blackness: a fill stays
   a light tint, a line a dark shade) and takes the theme's colour for its
   hue family: blues and purples -> ic1, reds and oranges -> ic2, yellows and
   greens -> ic3 (theme.c recolour). Each is >= 3:1 on the page (WCAG for
   shapes) and they are told apart (dE >= 20): tests/theme2test.py.
   ADD A THEME AT THE END ONLY (the saved setting is the index). The Theme
   picker lists a palette with extras (Femboy) last, so it stays at the
   bottom whatever is added after it. */
#define PAL(n, bg, ink, bar, bink, sel, sink, acc, mut, hi, dim, bez, r, g, m, c, y, i1, i2, i3, ex) \
    { n, C8(bg), C8(ink), C8(bar), C8(bink), C8(sel), C8(sink), C8(acc), C8(mut), C8(hi), C8(dim), \
      C8(bez), C8(r), C8(g), C8(m), C8(c), C8(y), C8(i1), C8(i2), C8(i3), ex }
#define PALX PAL
palette_t const palettes[] = {
    /*    name                bg        ink       bar       bar_ink   sel       sel_ink   accent    muted     hi        dim       bezel     red       green     magenta   cyan      yellow    ic1       ic2       ic3     extras */
    /* Light: Casio's own colours (never mapped: here for the tests, the list and the picker's card) */
    PAL("Light",           0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0x0000FF, 0x838183, 0x94CEFF, 0x000000, 0x000000, 0xFF0000, 0x00FF00, 0xFF00FF, 0x00FFFF, 0xFFFF00, 0x006CE8, 0xF05400, 0xF8A418, 0),
    PAL("Dark",            0x121418, 0xE8EAED, 0x262A33, 0xE8EAED, 0x1F5FD6, 0xFFFFFF, 0x7CB0FF, 0x9AA0A6, 0x1E3A5F, 0x000000, 0x000000, 0xFF6B6B, 0x4ADE80, 0xF07BE0, 0x3FD7F0, 0xFFD84D, 0x6FA8FF, 0xFF8A5C, 0xFFD166, 0),
    PAL("Casio Unlocked",  0x000000, 0xFFFFFF, 0x1A1A1A, 0xFFFFFF, 0xFF1A08, 0x000000, 0x6FA8FF, 0xA0A0A0, 0x4A0E08, 0x000000, 0x000000, 0xFF1A08, 0x3DDC5A, 0xFF4FD8, 0x2EE6F0, 0xFFE03A, 0x94B4E8, 0xFF2A18, 0xFF8A70, 0),
    PAL("High Contrast",   0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0x0000C8, 0x404040, 0xBFE3FF, 0x000000, 0x000000, 0xC00000, 0x006B00, 0xA0009A, 0x00707A, 0x8A6A00, 0x0000C8, 0xC00000, 0x8A5A00, 0),
    PAL("Midnight",        0x0B1330, 0xE4EAF8, 0x162350, 0xE4EAF8, 0x3557C8, 0xFFFFFF, 0x8DB8FF, 0x9AA6C4, 0x223A78, 0x000000, 0x000000, 0xFF7A7A, 0x5EE08A, 0xF08AE8, 0x52D8F2, 0xFFD95A, 0x7AA0F8, 0xFFC857, 0xC9D4F2, 0),
    PAL("Ocean",           0x0A2A33, 0xE0F4F6, 0x0F3D4A, 0xE0F4F6, 0x0E7C86, 0xFFFFFF, 0x7FC4FF, 0x93B8BF, 0x134E5C, 0x000000, 0x000000, 0xFF7F7F, 0x6EE39A, 0xF28CE6, 0x5BE7F0, 0xFFDD66, 0x4FD8E6, 0xFF9E80, 0xA8F0D0, 0),
    PAL("Forest",          0x10231A, 0xE4F0E6, 0x1B3A2B, 0xE4F0E6, 0x2E7D4F, 0xFFFFFF, 0x86BCFF, 0x9DB8A5, 0x24503A, 0x000000, 0x000000, 0xFF8070, 0x7EE89A, 0xF08CE0, 0x5ED8E8, 0xF2D65C, 0x7EE89A, 0xF2B544, 0xD8F0A0, 0),
    PAL("Sunset",          0xFFF4E8, 0x3A1F14, 0x8A3A1E, 0xFFF4E8, 0xC2410C, 0xFFFFFF, 0x1D4ED8, 0x7A5A4A, 0xFFD9B8, 0x3A1F14, 0x3A1F14, 0xD0201A, 0x1F7A33, 0xB0207A, 0x0F7C8A, 0x9A7400, 0xC2410C, 0xC8326E, 0xA87400, 0),
    PAL("Solarized Light", 0xFDF6E3, 0x073642, 0x073642, 0xFDF6E3, 0x2073B5, 0xFFFFFF, 0x1E6FB0, 0x586E75, 0xEEE8D5, 0x073642, 0x002B36, 0xDC322F, 0x6F8000, 0xD33682, 0x1D8F86, 0xA07800, 0x268BD2, 0xCB4B16, 0xA88000, 0),
    PAL("Solarized Dark",  0x002B36, 0xEEE8D5, 0x073642, 0xEEE8D5, 0x0E5A8A, 0xFDF6E3, 0x5FB0F0, 0x93A1A1, 0x0B4B5A, 0x000000, 0x000000, 0xF0605A, 0xA8C020, 0xF06AA8, 0x3ECFC0, 0xE0B020, 0x4CA3E0, 0xE8743C, 0xD8B030, 0),
    PAL("Mono",            0xF2F2EE, 0x1A1A1A, 0x1A1A1A, 0xF2F2EE, 0x3A3A3A, 0xF2F2EE, 0x2E4F7A, 0x5E5E5E, 0xC8CCD4, 0x1A1A1A, 0x000000, 0xA8473F, 0x4E7A45, 0x8E4F86, 0x3E7A82, 0x8A7430, 0x2E4F7A, 0x8A6A58, 0x4F7A48, 0),
    PAL("Mint",            0xEFFAF5, 0x10362A, 0x0F5A45, 0xEFFAF5, 0x15805F, 0xFFFFFF, 0x1F5FC4, 0x4F6E64, 0xC6EEDD, 0x10362A, 0x000000, 0xD0302A, 0x1E8A3C, 0xB02A90, 0x0E8090, 0x9A7A00, 0x12886A, 0xE0604E, 0x2A84B8, 0),
    /* FEMBOY (Sayer 7 Dec 17:47: public, at the very bottom of the list). Soft pink page, deep plum
       text, hot-pink lit rows, a rose-to-lavender gradient on the bars (bar = its middle; theme.c
       FB_G0/FB_G1), baby-blue fill. The graph colours keep their names: Red is a hot pink-red, Magenta
       a lavender-purple, Cyan a baby blue, Blue (the accent) a periwinkle blue. Icons: lavender lines,
       hot-pink accents, periwinkle. extras = 1 (theme.h) */
    PALX("Femboy",          0xFFF6FA, 0x3A1940, 0xA2489E, 0xFFFFFF, 0xC8317A, 0xFFFFFF, 0x3D5CD6, 0x7A5E78, 0xD4E8FF, 0x3A1940, 0x3A1940, 0xD81B67, 0x2A8550, 0x9A3CC8, 0x1A80B0, 0x9C7400, 0x8A4FD0, 0xE0408A, 0x5B8FE8, 1),
    /* THEME2 (Sayer 8 Dec 16:53: "need more themes"): nine more, each with its own icon colours */
    PAL("Arctic",          0x2E3440, 0xECEFF4, 0x3B4252, 0xECEFF4, 0x4C6A96, 0xFFFFFF, 0x8FB4F0, 0xAAB2C0, 0x3E4C66, 0x000000, 0x000000, 0xF08088, 0xA3D08C, 0xD0A0C8, 0x88D0E0, 0xEBCB8B, 0x88C8DC, 0xE0956E, 0xEBCB8B, 0),
    PAL("Grape",           0x1E1530, 0xF0E8FF, 0x2D2148, 0xF0E8FF, 0x7A3FC8, 0xFFFFFF, 0x8AA6FF, 0xAFA0CC, 0x3C2A64, 0x000000, 0x000000, 0xFF7A90, 0x6EE0A0, 0xF08CF0, 0x6ED8F0, 0xFFD870, 0xB48CFF, 0xFF7AC0, 0xFFD870, 0),
    PAL("Coffee",          0x2A1F1A, 0xF3E8DC, 0x3A2A22, 0xF3E8DC, 0x8A5A3A, 0xFFFFFF, 0x8CB4FF, 0xBCA890, 0x4A3628, 0x000000, 0x000000, 0xFF8070, 0x8CD890, 0xE89AD0, 0x70D0D8, 0xF0C860, 0xE0A868, 0xF07858, 0xF3D9A8, 0),
    PAL("Paper",           0xF7F1E3, 0x2B2620, 0x4A4036, 0xF7F1E3, 0x5A4E42, 0xFFFFFF, 0x2A4FA0, 0x6A6054, 0xE6DCC4, 0x2B2620, 0x2B2620, 0xB0342A, 0x3E7A3A, 0x96407E, 0x2A7480, 0x8A6A10, 0x3A5A8A, 0xA8502A, 0x7A6A30, 0),
    PAL("Neon",            0x07060D, 0xF2F2FF, 0x14121F, 0xF2F2FF, 0xD0109E, 0xFFFFFF, 0x6E9BFF, 0xA8A6C0, 0x2A1240, 0x000000, 0x000000, 0xFF4A6A, 0x3CFF8A, 0xFF5AF0, 0x30F0FF, 0xF4FF50, 0x30E8FF, 0xFF3AC8, 0xB8FF40, 0),
    PAL("Lavender",        0xF6F3FF, 0x241E40, 0x4A3A8C, 0xF6F3FF, 0x6A4FC8, 0xFFFFFF, 0x2850C8, 0x655C80, 0xE0D8FA, 0x241E40, 0x241E40, 0xC8304A, 0x2A7A48, 0xA03AA8, 0x1A7890, 0x8A7000, 0x6A48C8, 0xD2507E, 0x288C8C, 0),
    PAL("Amber",           0x140E04, 0xFFC266, 0x241A08, 0xFFC266, 0xA86A10, 0x000000, 0x8AAEFF, 0xC09A60, 0x3A2A08, 0x000000, 0x000000, 0xFF6A5A, 0x9CE070, 0xF08CD8, 0x6CD8E8, 0xFFF080, 0xFFB040, 0xFF7A3A, 0xFFE8A0, 0),
    PAL("Sky",             0xF2F8FF, 0x0E2A47, 0x1E5FA8, 0xF2F8FF, 0x1E6FD0, 0xFFFFFF, 0x1A4FC0, 0x4E6580, 0xC0DCFF, 0x0E2A47, 0x0E2A47, 0xD0283A, 0x1E7E3E, 0xA82A96, 0x0E7A96, 0x8E7200, 0x2A7AD8, 0xC86E00, 0x3A9A6A, 0),
    PAL("Slate",           0xEEF1F4, 0x1C2430, 0x2F3B4A, 0xEEF1F4, 0x3F5A7A, 0xFFFFFF, 0x2552B8, 0x56606E, 0xC6D4E4, 0x1C2430, 0x1C2430, 0xC0303A, 0x2A7A44, 0x9A3A92, 0x1A7484, 0x8A6E00, 0x3E6E9C, 0xC86A3A, 0x3A9488, 0),
};
int const theme_count = sizeof palettes / sizeof palettes[0];
int theme_cur;

//--- One colour ------------------------------------------------------------------

static int lum8(int r, int g, int b) { return (r * 54 + g * 183 + b * 19) >> 8; }
static void rgb8(uint16_t c, int *v)
{
    v[0] = (c >> 11) << 3; v[1] = ((c >> 5) & 63) << 2; v[2] = (c & 31) << 3;
    v[0] |= v[0] >> 5; v[1] |= v[1] >> 6; v[2] |= v[2] >> 5;
}
static uint16_t pack8(int r, int g, int b)
{
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
/* x / 255, rounded, for 0 <= x <= 255 * 255 */
static inline int div255(int x) { x += 128; return (x + (x >> 8)) >> 8; }

/* A colour on a bar (the status bar's icons): Casio's black is at one end of
   the scale and its white at the other; a dark palette turns its lightness
   over first (hue kept), so the battery's green stays a green */
static uint16_t scale(uint16_t c, uint16_t black, uint16_t white)
{
    int v[3], a[3], b[3];
    rgb8(c, v); rgb8(black, a); rgb8(white, b);
    int *lo = a, *hi = b;               /* 0 -> black's colour, 255 -> white's */
    if(lum8(a[0], a[1], a[2]) > lum8(b[0], b[1], b[2])) {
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
    return pack8(v[0], v[1], v[2]);
}

/* k/8 of a, the rest b */
static uint16_t mix(uint16_t a, uint16_t b, int k)
{
    int r = ((a >> 11) * k + (b >> 11) * (8 - k)) / 8;
    int g = (((a >> 5) & 63) * k + ((b >> 5) & 63) * (8 - k)) / 8;
    int bl = ((a & 31) * k + (b & 31) * (8 - k)) / 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

/* THEME2: a picture's colour (an icon) in the theme. Its whiteness w (the
   least channel), blackness k (255 - the most) and colour p = 255 - w - k are
   kept; the colour part takes the theme's icon colour of its hue family, the
   white part the surface (white), the black part its ink (black). A grey has
   no colour part: it lands between the two. On a dark page white is the dark
   page and black the light ink, so fills turn dark and lines light. */
/* HSV in integers: h 0..359, s and v 0..255 */
static void to_hsv(int const *v, int *h, int *s, int *val)
{
    int r = v[0], g = v[1], b = v[2];
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    int d = mx - mn;
    *val = mx;
    *s = mx ? 255 * d / mx : 0;
    if(!d) { *h = 0; return; }
    int H = mx == r ? 60 * (g - b) / d : mx == g ? 120 + 60 * (b - r) / d : 240 + 60 * (r - g) / d;
    *h = H < 0 ? H + 360 : H;
}
static void from_hsv(int h, int s, int v, int *o)
{
    h = ((h % 360) + 360) % 360;
    int i = h / 60, f = h % 60;
    int p = v * (255 - s) / 255, q = v * (255 - s * f / 60) / 255, t = v * (255 - s * (60 - f) / 60) / 255;
    int r, g, b;
    switch(i) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    o[0] = r; o[1] = g; o[2] = b;
}

/* THEME2: a picture's colour (an icon) in the theme. Its whiteness w (the
   least channel), blackness k (255 - the most) and colour p = 255 - w - k are
   kept; the colour part takes the theme's icon colour of its hue family, the
   white part the surface (white), the black part its ink (black). A grey has
   no colour part: it lands between the two. On a dark page white is the dark
   page and black the light ink, so fills turn dark and lines light. Inside a
   family the hue keeps its offset from the family's (up to 30 degrees: Casio's
   navy lines and its blue stay apart). When the ink is close to the icon
   colour, a colour's black part goes halfway to the page instead */
static inline int iabs(int x) { return x < 0 ? -x : x; }
static uint16_t recolour(uint16_t c, uint16_t white, uint16_t black, uint16_t const *ic)
{
    static int16_t const href[3] = { 215, 22, 40 };   /* Casio's blue, orange, yellow */
    int v[3], W[3], K[3], I[3];
    rgb8(c, v);
    int r = v[0], g = v[1], b = v[2];
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    int p = mx - mn, w = mn, k = 255 - mx;
    rgb8(white, W); rgb8(black, K);
    if(p < 24) {            /* a grey: no hue to speak of */
        w += p >> 1; k = 255 - w;
        p = 0;
        I[0] = I[1] = I[2] = 0;
    }
    else {
        /* the family, from the hue: reds/oranges (hue < 32 or >= 300),
           yellows/greens (32..150), blues/purples (150..300) */
        int f, H, S, V;
        to_hsv(v, &H, &S, &V);
        f = H >= 300 || H < 32 ? 1 : H < 150 ? 2 : 0;
        int d = H - href[f];
        if(d > 180) d -= 360;
        if(d < -180) d += 360;
        if(d > 30) d = 30;
        if(d < -30) d = -30;
        rgb8(ic[f], I);
        /* the black part goes to the ink, unless the ink is the icon colour
           itself (light ink, light icons): then halfway to the page, so a
           picture's dark shade stays apart from its bright one */
        if(iabs(K[0] - I[0]) + iabs(K[1] - I[1]) + iabs(K[2] - I[2]) < 110)
            for(int i = 0; i < 3; i++) K[i] = (I[i] + W[i]) >> 1;
        if(d) {
            int h2, s2, v2;
            to_hsv(I, &h2, &s2, &v2);
            from_hsv(h2 + d, s2, v2, I);
        }
    }
    int o[3];
    for(int i = 0; i < 3; i++) o[i] = div255(I[i] * p + W[i] * w + K[i] * k);
    return pack8(o[0], o[1], o[2]);
}

/* FEMBOY: the colours of the extras (theme.h) */
#define FB_G0     C8(0xC03A7C)     /* the bars' gradient: rose at the left ... */
#define FB_G1     C8(0x8456C0)     /* ... lavender at the right (white text >= 4.9 all along) */
#define FB_HEART  C8(0xFFC8E6)     /* the status bar's heart */
#define FB_CURSOR C8(0xD81B67)     /* the cursor: hot pink (4.5 on the page) */

/* THEME2: palette t's bar colour at column i of w (the Theme picker's cards):
   its bar, or Femboy's gradient */
uint16_t theme_card_bar(int t, int i, int w)
{
    palette_t const *p = &palettes[t];
    if(!p->extras || w < 2) return p->bar;
    int r0 = FB_G0 >> 11, g0 = (FB_G0 >> 5) & 63, b0 = FB_G0 & 31;
    int r1 = FB_G1 >> 11, g1 = (FB_G1 >> 5) & 63, b1 = FB_G1 & 31, d = w - 1;
    return (uint16_t)(((r0 + (r1 - r0) * i / d) << 11) | ((g0 + (g1 - g0) * i / d) << 5) | (b0 + (b1 - b0) * i / d));
}

/* the extras' state (below, FEMBOY) */
static bool fb_on(void);
static void fb_frame(int nsel);
static int fb_n, fb_seln;
static uint16_t fb_grad[DWIDTH];
static int16_t fb_cx, fb_cy, fb_cw, fb_ch;
static int fb_grad_w;

/* THEME2: worked out once per theme (theme_set) */
static uint16_t ic_page[3];             /* the icon colours on the page */
static uint16_t ic_sel[3];              /* ... on a lit row: pushed to its text colour until they show (3:1) */
static uint16_t tab_bg, tab_ink;        /* the active tab: the page's colours, or in a dark theme the lit row's */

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
        /* on a lit row: Casio's black is the row, its white the row's text. Casio's
           own blue, graph and grey colours (text, a swatch) keep theme1's mapping:
           onto the row's scale when the row is dark under light text, Casio's own
           on a light row (Casio Unlocked's red); an icon takes the icon colours */
        int s = lum8((p->sel >> 11) << 3, ((p->sel >> 5) & 63) << 2, (p->sel & 31) << 3);
        int k = lum8((p->sel_ink >> 11) << 3, ((p->sel_ink >> 5) & 63) << 2, (p->sel_ink & 31) << 3);
        switch(c) {
        case 0x001f: case 0xf800: case 0x07e0: case 0xf81f: case 0x07ff: case 0xffe0:
        case 0x8410: case 0x7412: case 0x967f:
            return s > k ? c : scale(c, p->sel, p->sel_ink);
        }
        return recolour(c, p->sel_ink, p->sel, ic_sel);
    }
    if(bar == TH_ON_TAB) {
        if(c == 0xffff) return tab_bg;
        if(c == 0x0000) return tab_ink;
        return recolour(c, tab_bg, tab_ink, ic_page);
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
    return recolour(c, p->bg, p->ink, ic_page);
}

uint16_t theme_untag(uint16_t c)
{
    if(c == TH_T_DIM || c == TH_T_SEL || c == TH_T_INK) return 0x0000;
    if(c == TH_T_SEL_INK) return 0xffff;
    if(c == TH_T_GRID) return 0x07ff;
    return c;
}

/* WCAG contrast a:b >= num/10, in integers (relative luminance from a table) */
static int lin_tab(int v8)
{
    /* (v/255)^2.2 * 10000, close enough to sRGB's curve for a 3:1 test */
    static uint16_t const t[17] = { 0, 23, 104, 254, 478, 781, 1166, 1636, 2195, 2845, 3587, 4423, 5356, 6388, 7519, 8751, 10000 };
    int i = v8 >> 4, f = v8 & 15;
    if(i >= 16) return 10000;
    return t[i] + (t[i + 1] - t[i]) * f / 16;
}
static int rlum(uint16_t c)
{
    int v[3];
    rgb8(c, v);
    return (2126 * lin_tab(v[0]) + 7152 * lin_tab(v[1]) + 722 * lin_tab(v[2])) / 10000;
}
static bool contrast_at_least(uint16_t a, uint16_t b, int num10)
{
    int x = rlum(a), y = rlum(b);
    if(x < y) { int t = x; x = y; y = t; }
    return (x + 500) * 10 >= (y + 500) * num10;
}

//--- Rows --------------------------------------------------------------------------

/* What each colour became: one cache for the page, the bars, the lit rows and
   the active tab (a miss works it out; a frame has a few dozen colours) */
#define CACHE 512
#define CACHES 4
static uint32_t cache[CACHES][CACHE];   /* (colour << 16) | mapped */
static bool cache_used[CACHES][CACHE];

/* THEME2: the frame as last sent (theme_present): each row's VRAM sum and what
   else its mapping depended on, so only the rows that changed are mapped again */
static uint32_t row_sum[DHEIGHT], row_ctx[DHEIGHT];
static bool row_ok[DHEIGHT];

void theme_dirty(int y0, int y1)
{
    if(y0 < 0) y0 = 0;
    if(y1 > DHEIGHT - 1) y1 = DHEIGHT - 1;
    for(int y = y0; y <= y1; y++) row_ok[y] = false;
}

void theme_set(int t)
{
    theme_cur = t >= 0 && t < theme_count ? t : 0;
    for(int k = 0; k < CACHES; k++)
        for(int i = 0; i < CACHE; i++) cache_used[k][i] = false;
    fb_n = fb_seln = 0;
    fb_cw = 0;
    fb_grad_w = 0;          /* FEMBOY: the gradient is worked out at the next frame (fb_frame) */
    theme_dirty(0, DHEIGHT - 1);
    palette_t const *p = &palettes[theme_cur];
    ic_page[0] = p->ic1; ic_page[1] = p->ic2; ic_page[2] = p->ic3;
    /* on a lit row an icon colour must show on the row (3:1): it is pushed
       towards the row's text colour until it does */
    for(int i = 0; i < 3; i++) {
        uint16_t c = ic_page[i];
        for(int k = 1; k <= 8 && !contrast_at_least(c, p->sel, 30); k++) c = mix(p->sel_ink, ic_page[i], k);
        ic_sel[i] = c;
    }
    /* the active tab is Casio's page-coloured one; in a dark theme the page is
       hardly apart from the bar, so the tab is lit (the lit row's colours) */
    bool dark = rlum(p->bg) < rlum(p->ink);
    tab_bg = dark ? p->sel : p->bg;
    tab_ink = dark ? p->sel_ink : p->ink;
}

static inline __attribute__((always_inline)) uint16_t lookup(uint16_t c, int bar)
{
    int h = (c ^ (c >> 9) ^ (c >> 4)) & (CACHE - 1);
    uint32_t e = cache[bar][h];
    if(cache_used[bar][h] && (e >> 16) == c) return (uint16_t)e;
    uint16_t v = theme_map(c, bar);
    cache[bar][h] = ((uint32_t)c << 16) | v;
    cache_used[bar][h] = true;
    return v;
}

/* the frame's rows (VRAM coordinates) drawn as bars this frame */
static int bar0_y1 = -1, bar1_y0 = 1 << 20, bar1_y1 = -1;
/* THEME2: the active tab of the tab bar (its white top row's columns), -1 none,
   and each tab bar row's part of it */
static int tab_x0 = -1, tab_x1 = -1;
#define TAB_ROWS 32
static int16_t tab_l[TAB_ROWS], tab_r[TAB_ROWS];

bool theme_tab_at(int x, int y)
{
    if(tab_x0 < 0 || y < bar1_y0 || y > bar1_y1 || y - bar1_y0 >= TAB_ROWS) return false;
    return x >= tab_l[y - bar1_y0] && x <= tab_r[y - bar1_y0];
}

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
/* THEME2: preview areas (the Theme picker's cards): drawn in their own colours, never mapped */
#define RAW_MAX 8
static int16_t rawr[RAW_MAX][4];
static int rawn;

void theme_sel_rect(int x0, int y0, int x1, int y1)
{
    if(!theme_cur || seln >= SEL_MAX) return;
    selr[seln][0] = x0 < 0 ? 0 : x0;
    selr[seln][1] = y0 < 0 ? 0 : y0;
    selr[seln][2] = x1 > DWIDTH - 1 ? DWIDTH - 1 : x1;
    selr[seln][3] = y1 > DHEIGHT - 1 ? DHEIGHT - 1 : y1;
    seln++;
}

void theme_raw_rect(int x0, int y0, int x1, int y1)
{
    if(rawn >= RAW_MAX) return;
    rawr[rawn][0] = x0 < 0 ? 0 : x0;
    rawr[rawn][1] = y0 < 0 ? 0 : y0;
    rawr[rawn][2] = x1 > DWIDTH - 1 ? DWIDTH - 1 : x1;
    rawr[rawn][3] = y1 > DHEIGHT - 1 ? DHEIGHT - 1 : y1;
    rawn++;
}

bool theme_raw_at(int x, int y)
{
    for(int i = 0; i < rawn; i++)
        if(x >= rawr[i][0] && x <= rawr[i][2] && y >= rawr[i][1] && y <= rawr[i][3]) return true;
    return false;
}

void theme_sel_drop(void)
{
    seln = 0;
    rawn = 0;
}

/* THEME2: a lit row or cell no screen told us about (theme_sel_rect): Casio draws
   every highlight as a black box (white text on it), so a black box on the page
   at least 48 columns wide and 12 rows tall is one; it is tagged as the lit rows
   are, and takes the selection colours (theme1 left these as ink bars: Num Ineq's
   degree, Solver's Eq:, Distribution's rows, list cells...). A row is looked at
   only if two of its pixels 24 columns apart are black (cheap: most rows have
   none), the box grows down while its two edge columns stay black and at least
   half of it is */
static inline bool dark_px(uint16_t c) { return c == 0x0000 || c == TH_T_SEL; }
/* half of row y's [x0, x1] dark, and both its ends */
static bool box_row(int y, int x0, int x1)
{
    uint16_t const *r = gint_vram + DWIDTH * y;
    if(!dark_px(r[x0]) || !dark_px(r[x1])) return false;
    int d = 0;
    for(int x = x0; x <= x1; x++) d += dark_px(r[x]);
    return 2 * d >= x1 - x0 + 1;
}
/* (only rows with dirty[y] set are looked at, NULL: all; a box found from one is
   followed up and down past them, so a box whose text alone changed is whole;
   tagged[y] is set for the rows tagged) */
static void find_lit(uint8_t const *dirty, uint8_t *tagged)
{
    int y0 = bar0_y1 >= 0 ? bar0_y1 + 1 : FR_Y, y1 = (bar1_y1 >= 0 ? bar1_y0 : FR_Y + FR_H) - 1;
    for(int y = y0; y <= y1; ) {
        if(dirty && !dirty[y]) { y++; continue; }
        uint16_t const *row = gint_vram + DWIDTH * y;
        bool cand = false;
        for(int x = FR_X + 4; x + 24 < FR_X + FR_W && !cand; x += 24) cand = dark_px(row[x]) && dark_px(row[x + 24]);
        if(!cand) { y++; continue; }
        int bx0 = -1, bx1 = -1;
        for(int x = FR_X; x < FR_X + FR_W; ) {
            if(!dark_px(row[x])) { x++; continue; }
            int e = x;
            while(e < FR_X + FR_W && dark_px(row[e])) e++;
            if(e - x > bx1 - bx0 + 1) { bx0 = x; bx1 = e - 1; }
            x = e;
        }
        if(bx1 - bx0 + 1 < 48) { y++; continue; }
        int top = y, h = 1;
        while(dirty && top > y0 && y - top < 52 && box_row(top - 1, bx0, bx1)) top--;
        h += y - top;
        while(top + h <= y1 && h < 52 && box_row(top + h, bx0, bx1)) h++;
        if(h < 12) { y++; continue; }
        for(int yy = top; yy < top + h; yy++) {
            uint16_t *r = gint_vram + DWIDTH * yy;
            bool any = false;
            for(int x = bx0; x <= bx1; x++) {
                if(r[x] == 0x0000) { r[x] = TH_T_SEL; any = true; }
                else if(r[x] == 0xffff) { r[x] = TH_T_SEL_INK; any = true; }
            }
            if(any && tagged) tagged[yy] = 1;
        }
        y = top + h;
    }
}

static void frame_bars(int *nsel);
void theme_frame(void)
{
    int nsel;
    frame_bars(&nsel);
    find_lit(NULL, NULL);
    if(fb_on()) fb_frame(nsel);
}

/* theme_frame without the lit boxes no screen told about, nor Femboy's extras */
static void frame_bars(int *nselp)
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
    tab_x0 = tab_x1 = -1;
    if(mostly_black(t0, t1)) {
        bar1_y0 = t0; bar1_y1 = t1;
        /* THEME2: the active tab is the white one; its top rows are white all across */
        uint16_t const *row = gint_vram + DWIDTH * (t0 + 2);
        int best = 0;
        for(int x = FR_X; x < FR_X + FR_W; ) {
            if(row[x] != 0xffff) { x++; continue; }
            int e = x;
            while(e < FR_X + FR_W && row[e] == 0xffff) e++;
            if(e - x > best) { best = e - x; tab_x0 = x; tab_x1 = e - 1; }
            x = e;
        }
        if(best < 40) tab_x0 = tab_x1 = -1;
        /* each row's part of it: between its first and last white columns about
           the tab's top (the slanted edge is a few columns wider) */
        for(int y = t0; y <= t1; y++) {
            int k = y - t0, l = tab_x0 - 6, r = tab_x1 + 14;
            tab_l[k] = tab_r[k] = -1;
            if(tab_x0 < 0) continue;
            if(l < FR_X) l = FR_X;
            if(r > FR_X + FR_W - 1) r = FR_X + FR_W - 1;
            uint16_t const *q = gint_vram + DWIDTH * y;
            for(int x = l; x <= r; x++) if(q[x] == 0xffff) { if(tab_l[k] < 0) tab_l[k] = x; tab_r[k] = x; }
        }
    }
    else { bar1_y0 = 1 << 20; bar1_y1 = -1; }
    *nselp = nsel;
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
    /* THEME2: only in the row's empty end: the last clear stretch of 44 columns
       (wider than a space between words in any font) after something on the bar,
       with at most a chevron (16 columns) after it, never between a name and its
       value ("Angle  Degree >" gets none); the heart 8 columns into it */
    int ty = y0 + (h - 6) / 2, run = 0, rs = -1, re = -1, last = -1;
    bool seen = false;
    /* a column is clear over the heart's rows and one more above and below (what
       the heart covers is always checked; a letter's tail beyond them is never covered) */
    if(ty - 1 < y0 || ty + 6 > y1) return;
    uint16_t const *top = gint_vram + DWIDTH * (ty - 1), *end = top + DWIDTH * 8;
    for(int x = x0 + 1; x < x1; x++) {
        bool clear = true;
        for(uint16_t const *q = top + x; q < end + x; q += DWIDTH)
            if(*q != TH_T_SEL) { clear = false; break; }
        if(!clear) {
            if(seen && run >= 44) { rs = x - run; re = x - 1; }
            seen = true; run = 0; last = x;
            continue;
        }
        run++;
    }
    if(seen && run >= 44) { rs = x1 - run; re = x1 - 1; }
    if(rs < 0 || last - re > 16) return;
    /* (pastel pink, not the row's text colour: it reads as a decoration, never as part of the row) */
    fb_add(rs + 8, ty, 7, 6, FB_HEART, fb_heart7);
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

/* after theme_row mapped the row (and the gradient on the bars): what goes over */
__attribute__((optimize("O2")))
static void fb_row(uint16_t *dst, uint16_t const *src, int x0, int y, int a, int b)
{
    (void)src;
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

/* THEME2: 32 bits at a time (two pixels), without breaking aliasing rules */
typedef uint32_t __attribute__((may_alias)) u32a;

/* One stretch of a row on one surface (bar: 0 the page, 1 a bar, TH_ON_TAB the
   active tab): each colour through the cache; two equal pixels in a row
   (most of a frame) are one 32-bit read and one write */
__attribute__((optimize("O2")))
static void map_span(uint16_t *dst, uint16_t const *src, int i, int e, int bar, bool wide)
{
    uint16_t last = (uint16_t)~src[i], val = 0;
    uint32_t last2 = ((uint32_t)last << 16) | last, val2 = 0;     /* (no pair is two of a colour not its first's) */
    int on = bar;
    while(i < e) {
        if(wide && !(i & 1) && i + 1 < e && *(u32a const *)(src + i) == last2) {
            /* a run of pairs: one compare and one write each */
            int e2 = e - 1;
            do { *(u32a *)(dst + i) = val2; i += 2; }
            while(i < e2 && *(u32a const *)(src + i) == last2);
            continue;
        }
        uint16_t c = src[i];
        if(c != last) {
            last = c;
            int m = on;
            if(c == TH_T_SEL || c == TH_T_SEL_INK) on = m = TH_ON_SEL;
            else if(c == 0x0000 || c == 0xffff) on = m = bar;
            else if(on == TH_ON_SEL) {
                /* ... and to its right: a lit tile's rounded corner (grey, next to the page) stays the page's */
                int j = i + 1;
                while(j < e && src[j] != 0x0000 && src[j] != 0xffff && src[j] != TH_T_SEL && src[j] != TH_T_SEL_INK) j++;
                if(j < e && src[j] != TH_T_SEL && src[j] != TH_T_SEL_INK) m = bar;
            }
            val = lookup(c, m);
            last2 = ((uint32_t)c << 16) | c;
            val2 = ((uint32_t)val << 16) | val;
        }
        dst[i++] = val;
    }
}

/* the stretches of a row: [x0, x1) with a surface; -1 = a preview area, copied as it is */
typedef struct { int16_t a, b; int8_t m; } seg_t;
#define SEG_MAX (2 * RAW_MAX + 6)
static int seg_paint(seg_t *s, int n, int a, int b, int m)
{
    if(a >= b) return n;
    seg_t out[SEG_MAX];
    int k = 0;
    bool in = false;
    for(int i = 0; i < n && k < SEG_MAX - 3; i++) {
        seg_t g = s[i];
        if(g.b <= a) { out[k++] = g; continue; }
        if(g.a >= b) {
            if(!in) { out[k++] = (seg_t){ (int16_t)a, (int16_t)b, (int8_t)m }; in = true; }
            out[k++] = g;
            continue;
        }
        if(g.a < a) out[k++] = (seg_t){ g.a, (int16_t)a, g.m };
        if(!in) { out[k++] = (seg_t){ (int16_t)a, (int16_t)b, (int8_t)m }; in = true; }
        if(g.b > b) out[k++] = (seg_t){ (int16_t)b, g.b, g.m };
    }
    if(!in && k < SEG_MAX) out[k++] = (seg_t){ (int16_t)a, (int16_t)b, (int8_t)m };
    for(int i = 0; i < k; i++) s[i] = out[i];
    return k;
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
    if(a >= b) return;
    int bar = y <= bar0_y1 || (y >= bar1_y0 && y <= bar1_y1);
    seg_t s[SEG_MAX];
    int ns = 1;
    s[0] = (seg_t){ (int16_t)a, (int16_t)b, (int8_t)bar };
    /* THEME2: the active tab: between this row's first and last white columns
       about the tab's top (its slanted edge is a few columns wider) */
    if(tab_x0 >= 0 && y >= bar1_y0 && y <= bar1_y1 && y - bar1_y0 < TAB_ROWS && tab_l[y - bar1_y0] >= 0)
        ns = seg_paint(s, ns, tab_l[y - bar1_y0] - x0, tab_r[y - bar1_y0] + 1 - x0, TH_ON_TAB);
    for(int k = 0; k < rawn; k++)
        if(y >= rawr[k][1] && y <= rawr[k][3])
            ns = seg_paint(s, ns, rawr[k][0] - x0, rawr[k][2] + 1 - x0, -1);
    bool wide = !(((uintptr_t)src | (uintptr_t)dst) & 3);
    for(int k = 0; k < ns; k++) {
        int i = s[k].a < a ? a : s[k].a, e = s[k].b > b ? b : s[k].b;
        if(i >= e) continue;
        if(s[k].m < 0) { for(; i < e; i++) dst[i] = src[i]; continue; }
        map_span(dst, src, i, e, s[k].m, wide);
        /* FEMBOY: the bars are a gradient (where they are black: their own colour) */
        if(s[k].m == 1 && p->extras)
            for(; i < e; i++) if(src[i] == 0x0000) dst[i] = fb_grad[x0 + i];
    }
    if(p->extras) fb_row(dst, src, x0, y, a, b);
}

/* THEME2: what else than its pixels a row's mapping depends on this frame */
static uint32_t row_context(int y)
{
    uint32_t h = 2166136261u;
#define MIXH(v) (h = (h ^ (uint32_t)(v)) * 16777619u)
    MIXH(FR_X); MIXH(FR_W); MIXH(theme_bar_row(y));
    if(tab_x0 >= 0 && y >= bar1_y0 && y <= bar1_y1 && y - bar1_y0 < TAB_ROWS) { MIXH(tab_l[y - bar1_y0]); MIXH(tab_r[y - bar1_y0]); }
    for(int k = 0; k < rawn; k++)
        if(y >= rawr[k][1] && y <= rawr[k][3]) { MIXH(rawr[k][0]); MIXH(rawr[k][2]); }
    if(fb_on()) {
        MIXH(theme_fb_plain);
        for(int k = 0; k < fb_n; k++)
            if(y >= fb_spr[k].y && y < fb_spr[k].y + fb_spr[k].h) {
                MIXH(fb_spr[k].x); MIXH(y - fb_spr[k].y); MIXH(fb_spr[k].w); MIXH(fb_spr[k].c);
                MIXH((uintptr_t)fb_spr[k].rows);
            }
        if(fb_cw && y >= fb_cy && y < fb_cy + fb_ch) { MIXH(fb_cx); MIXH(y - fb_cy); MIXH(fb_cw); }
    }
#undef MIXH
    return h;
}

/* a row's pixels, hashed (FNV-1a over 32-bit words: where a pixel is matters,
   so a mark moving along the row changes it; a rotate-and-xor sum did not see
   a pixel move by 64 columns) */
__attribute__((optimize("O2")))
static uint32_t sum_row(uint16_t const *row)
{
    u32a const *q = (u32a const *)row;
    uint32_t h = 2166136261u;
    for(int i = 0; i < DWIDTH / 2; i++) h = (h ^ q[i]) * 16777619u;
    return h;
}

/* The frame into fb, mapped (fb keeps the rows that did not change, mapped
   the last time): only the rows whose pixels or surroundings changed are
   mapped again. Returns how many. On the calculator, VRAM is read through
   the cache (it is drawn through the uncached alias): each line is dropped
   from the cache first (ocbi), so the read is always the memory's */
/* (on the calculator: a VRAM row read through the cache, P1, each line dropped
   from it first, so the read is the memory's; VRAM is drawn through P2) */
static uint16_t const *row_p1(int y)
{
    uint16_t const *row = gint_vram + DWIDTH * y;
#ifndef M2_HOST
    uint32_t ad = (uint32_t)row;
    if((ad >> 29) == 5) {
        ad -= 0x20000000;
        for(uint32_t l = ad & ~31u; l < ad + DWIDTH * 2; l += 32)
            __asm__ volatile("ocbi @%0" :: "r"(l) : "memory");
        row = (uint16_t const *)ad;
    }
#endif
    return row;
}

__attribute__((optimize("O2")))
int theme_present(uint16_t *fb)
{
    static uint8_t dirty[DHEIGHT], tagged[DHEIGHT];
    static uint32_t sm[DHEIGHT];
    int nsel, n = 0, any = 0;
    frame_bars(&nsel);
#ifndef M2_HOST
    (void)*(uint16_t volatile *)gint_vram;     /* (the writes before are in memory before the reads) */
#endif
    for(int y = 0; y < DHEIGHT; y++) {
        sm[y] = sum_row(row_p1(y));
        dirty[y] = !row_ok[y] || sm[y] != row_sum[y];
        tagged[y] = 0;
        any |= dirty[y];
    }
    /* the lit boxes no screen told about, in the rows that changed; the rows they
       tag are summed again (their tags are their pixels now) */
    if(any) {
        find_lit(dirty, tagged);
#ifndef M2_HOST
        (void)*(uint16_t volatile *)gint_vram;
#endif
        for(int y = 0; y < DHEIGHT; y++)
            if(tagged[y]) { sm[y] = sum_row(row_p1(y)); dirty[y] = !row_ok[y] || sm[y] != row_sum[y]; }
    }
    if(fb_on()) fb_frame(nsel);
    for(int y = 0; y < DHEIGHT; y++) {
        uint32_t cx = row_context(y);
        if(!dirty[y] && row_ctx[y] == cx) continue;
        theme_row(fb + DWIDTH * y, row_p1(y), 0, DWIDTH, y);
        row_sum[y] = sm[y]; row_ctx[y] = cx; row_ok[y] = true;
        n++;
    }
    return n;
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
static uint16_t rowbuf[DWIDTH] __attribute__((aligned(4)));     /* the CPU's row (cg_update_rect, no strips) */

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

/* THEME2: the whole frame, mapped, in one buffer, sent by one DMA as Light's
   dupdate sends VRAM: the panel gets the frame at Light's speed, all at once
   (theme1's 8-row strips, mapped while the DMA sent the strip before, made the
   panel change top to bottom slowly enough to see: Femboy's "sweep"). Only the
   rows that changed are mapped again (theme_present). From the loader's free
   RAM (_ld1) or the default arena, physical (the DMA reads it), uncached P2. */
static uint16_t *fbuf;
static int fbufs;                   /* 0 not tried, 1 there, -1 none */

static bool get_fbuf(void)
{
    if(fbufs) return fbufs > 0;
    fbufs = -1;
    char const *arena = kmalloc_get_arena("_ld1") ? "_ld1" : NULL;
    uint32_t r = (uint32_t)kmalloc(DWIDTH * DHEIGHT * 2 + 32, arena);
    if(!r && arena) r = (uint32_t)kmalloc(DWIDTH * DHEIGHT * 2 + 32, NULL);
    if(!r) return false;
    if(r < 0x80000000u || r >= 0xc0000000u) { kfree((void *)r); return false; }
    r = (((r + 31) & ~31u) & 0x1fffffff) | 0xa0000000;
    fbuf = (uint16_t *)r;
    fbufs = 1;
    theme_dirty(0, DHEIGHT - 1);
    return true;
}

__attribute__((optimize("O2")))
void __wrap_dupdate(void)
{
    batt_frame();               /* BAT2: the battery icon of the level last read */
    if(!theme_cur) { __real_dupdate(); return; }
    if(get_fbuf()) {
        theme_present(fbuf);
        r61524_display(fbuf, 0, DHEIGHT, R61524_DMA_WAIT);
        return;
    }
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
    /* THEME2: these rows on the panel are no longer the mapped frame's: mapped again next frame */
    theme_dirty(y0, y1);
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
