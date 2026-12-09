/* THEME1: CG100+'s themes. A theme is one palette table (theme.c, palettes[]).

   How it works: every screen is still drawn in Casio's own colours (white
   page, black text, Casio's blue, the graph colours...), so VRAM, the screen
   tests and the Light theme are exactly as before. The palette is applied on
   the way to the display: dupdate() and cg_update_rect() are wrapped (link
   option --wrap in CMakeLists.txt) and send each row through theme_row(),
   which gives every Casio colour its palette colour:
     white -> bg, black -> ink, Casio's blue -> accent, the graph colours ->
     red/green/..., Casio's greys -> muted, its light-blue fill -> hi;
     the status bar's rows and a tab bar's rows -> bar / bar_ink;
     a lit list row (theme_sel_rect) -> sel / sel_ink;
     the dots that dim the screen under a popup (theme_dim_colour) -> dim;
     round the 384 x 216 frame -> bezel;
     every other colour (icons, pictures) is put on the palette's scale from
     ink to bg, its lightness turned over when the palette is dark.
   With Light nothing is mapped (dupdate is gint's own), so it costs nothing.

   A new theme = one more entry at the END of palettes[] in theme.c (the
   saved setting is its index: never reorder). tests/themetest.py checks
   every palette's text pairs (WCAG >= 4.5) and every screen it draws. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    char const *name;
    uint16_t bg, ink;          /* the page and its text (Casio: white, black) */
    uint16_t bar, bar_ink;     /* status bar and tab bar (Casio: black, white) */
    uint16_t sel, sel_ink;     /* the lit row of a list (Casio: black, white) */
    uint16_t accent;           /* Casio's blue: titles, brackets, checks, the Blue graph colour */
    uint16_t muted;            /* Casio's grey text and rules */
    uint16_t hi;               /* Casio's light-blue fill (black text on it) */
    uint16_t dim;              /* the dots that dim the screen behind a popup */
    uint16_t bezel;            /* round the frame (not in Full Screen) */
    uint16_t red, green, magenta, cyan, yellow;   /* the graph colours (Plot/Line Color) */
    uint16_t ic1, ic2, ic3;    /* THEME2: icon colours: Casio's blues, its reds/oranges, its yellows/greens (theme.c recolour) */
    uint8_t extras;            /* FEMBOY: 1 = the palette's own extras (theme.c: gradient bars, hearts,
                                  sparkles, the heart cursor, pastel icons, the splash line) */
} palette_t;

extern palette_t const palettes[];
extern int const theme_count;
/* the active theme: 0 = Light (Casio's own colours, nothing mapped) */
extern int theme_cur;
void theme_set(int t);

/* What a Casio colour becomes in the active theme, on the page (0), in a
   status/tab bar row (1) or on a lit row (TH_ON_SEL: colours of an icon) */
#define TH_ON_SEL 2
#define TH_ON_TAB 3            /* THEME2: the active tab of a tab bar */
uint16_t theme_map(uint16_t c, int bar);
/* n pixels of VRAM row y from column x0, mapped into dst (the display's copy) */
void theme_row(uint16_t *dst, uint16_t const *src, int x0, int n, int y);
/* Once per frame, before theme_row: tags the lit rows, finds the status bar and a tab bar */
void theme_frame(void);
/* ... and whether VRAM row y was found to be a bar's (tests) */
bool theme_bar_row(int y);
/* THEME2: ... and whether (x, y) is on the active tab (tests) */
bool theme_tab_at(int x, int y);
/* THEME2: the frame into fb (DWIDTH x DHEIGHT), as the panel shows it: theme_frame,
   then only the rows that changed since the last call are mapped (the others are
   fb's already). Returns how many were. The calculator sends fb by one DMA. */
int theme_present(uint16_t *fb);
/* ... rows y0..y1 mapped again at the next theme_present (sent another way) */
void theme_dirty(int y0, int y1);

/* Drawing (all do nothing in Light):
   - the dots of popup_dim();
   - a lit row's box (VRAM coordinates, ends included): when the frame is
     shown (theme_frame), the black and white in it become sel and sel_ink,
     so whatever is drawn on the bar after it (text, badges, checks) follows.
     os_clear() and popup_dim() forget boxes not shown yet (what is under a
     popup is not lit);
   - black that stays the ink inside a lit row (the Black swatch) */
uint16_t theme_dim_colour(void);
void theme_sel_rect(int x0, int y0, int x1, int y1);
/* THEME2: a box drawn in its own colours, never mapped (the Theme picker's
   preview cards); forgotten with the lit rows (theme_sel_drop: os_clear) */
void theme_raw_rect(int x0, int y0, int x1, int y1);
bool theme_raw_at(int x, int y);
/* ... palette t's status bar colour at column i of w (Femboy: its gradient) */
uint16_t theme_card_bar(int t, int i, int w);
void theme_sel_drop(void);
uint16_t theme_ink_colour(void);
/* the graph grid (Casio's cyan lines and dots): in a theme, a quiet mix of
   the palette's cyan and page, so a Cyan graph still stands out from it */
uint16_t theme_grid_colour(void);
/* A tagged pixel's Casio colour (tests: frames in a theme compare with Light's) */
uint16_t theme_untag(uint16_t c);

/* FEMBOY: the extras of a palette with .extras set (only Femboy). They are drawn
   on the way to the display too, so VRAM, every screen and every key are as in
   any other theme; each one goes only where the frame is empty (the bar's, the
   lit row's or the page's own colour all round it), so nothing is covered and
   nothing moves:
   - the status bar and tab bar: a rose-to-lavender gradient, a heart at the
     right end of the status bar;
   - a lit list row: a pastel heart in the bar's empty space after its name;
     the lit HOME tile: two sparkles in its empty corners;
   - the cursor: hot pink, a heart on its top (5 px wide: the bar's 3 and one
     each side, only over the page), blinking as the normal one;
   - pictures and icons on the page: a pastel tint;
   - theme_splash() (main.c, at the start, before HOME): a line in HOME's status
     bar until the first key (theme_key, from math2d.c's m2_blink_key: every key). */
void theme_splash(void);
void theme_key(void);
/* (tests) the splash line's text; theme_fb_plain: the extras that go over the
   frame (hearts, sparkles, the splash, the cursor's colour) left out, so a test
   finds them as the difference */
extern char const theme_splash_text[];
extern bool theme_fb_plain;

/* The tags: colours no Casio screen or picture uses (themetest checks) */
#define TH_T_DIM     0x0040
#define TH_T_SEL     0x0060
#define TH_T_SEL_INK 0xff9f
#define TH_T_INK     0x0080
#define TH_T_GRID    0x00a0
