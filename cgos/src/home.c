/* CGOS: the HOME screen, pixel for pixel.

   Layout (from captures of the real OS: the calculator's own screen and Casio's emulator, which match pixel for pixel): a 23-row black status bar, then a grid
   of 92 x 64 cells, 4 columns, 3 rows visible, starting at y = 24. Every cell
   (icon, badge, name) is an image cut from the real OS, in an unselected and a
   selected version: assets/home_cells.png, 21 columns x 2 rows. The scrollbar
   is 4 pixels wide at x = 374.

   Behaviour, each case checked on the emulator:
   - left / right step through the apps and wrap from the last to the first;
   - up / down move one row and wrap; a column with no app in the last row
     lands on the last app;
   - the view scrolls by the least needed to keep the selection visible;
   - page up selects the first visible app, or if already there the page
     before; page down the same with the last visible app;
   - an app's badge key (1-9, A-L) opens it directly.
   CG100+ adds Calculate's search on CATALOG (+ on; calc_search, calc.c).
   CG100+ adds the other add-ins in storage as cells after E-CON5, the way
   Casio's HOME shows add-ins on models that have them: the add-in's own
   icon (its top 44 rows), its name below in the narrow font. Opening one
   hands it to the loader (exit code 0x40 + its place in the loader's list), which starts
   it and comes back to CG100+ when it ends. */
#include "os.h"
#include "theme.h"
#include "osfont.h"
#include <stdlib.h>
#include <string.h>

extern bopti_image_t img_home_u0, img_home_u1, img_home_u2, img_home_sel, img_statusbar_home;


#define COLS 4
#define ROWS 3
#define CELL_W 92
#define CELL_H 64
#define MAX_ADDINS 8
#define ICON_PX (92 * 64)
static int nadd;                          /* add-in cells after the apps */
static int add_index[MAX_ADDINS];         /* place in the loader's add-in list */
static char add_name[MAX_ADDINS][17];
static uint16_t *add_icon[MAX_ADDINS][2]; /* unselected, selected */


#define CELLS (APP_COUNT + nadd)
#define TOTAL_ROWS ((CELLS + COLS - 1) / COLS)
#define MAX_SCROLL (TOTAL_ROWS - ROWS)

/* THEME1: the lit tile (rows 5-42 of the cell, x 6-85, its corners rounded
   over 3 rows: measured) takes the theme's selection colours; its name under
   it stays on the page */
static void lit_tile(int x, int y)
{
    theme_sel_rect(x + 6, y + 8, x + 85, y + 39);
    for(int i = 0; i < 3; i++) {
        theme_sel_rect(x + 9 - i, y + 5 + i, x + 82 + i, y + 5 + i);
        theme_sel_rect(x + 9 - i, y + 42 - i, x + 82 + i, y + 42 - i);
    }
}

static void draw_addin(int k, int x, int y, bool selected)
{
    uint16_t const *src = add_icon[k][selected];
    for(int r = 0; r < 44; r++)
        memcpy(gint_vram + DWIDTH * (y + r) + x, src + 92 * r, 92 * 2);
    drect(x, y + 44, x + CELL_W - 1, y + CELL_H - 1, selected ? OS_BLACK : OS_WHITE);
    if(selected) lit_tile(x, y);
    int len = (int)strlen(add_name[k]);
    char t[17];
    memcpy(t, add_name[k], len + 1);
    while(len > 1 && os_text_width(OSF_NARROW, t) > CELL_W - 2) t[--len] = 0;
    int w = os_text_width(OSF_NARROW, t);
    os_text(x + (CELL_W - w) / 2, y + 45, OSF_NARROW, selected ? OS_WHITE : OS_BLACK, t);
}

/* HOME order with Country = United Kingdom (System > Country), the setting
   Sayer chose. Other countries order the apps differently (International,
   United States): the order comes from this setting, not the hardware. */
/* Badge keys: 1-9 then A-L (the letters printed above these keys). */
static int const badge_keys[APP_COUNT] = {
    K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9,
    K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE, K_EXP,
    K_COMMA, K_SIN, K_COS, K_TAN, K_LPAR, K_RPAR,
};

static int sel = 0, scroll = 0;

static void keep_visible(void)
{
    int row = sel / COLS;
    if(row < scroll) scroll = row;
    if(row >= scroll + ROWS) scroll = row - ROWS + 1;
}

/* The app icons in 8-bit palette images (an image holds at most 256
   colours): unselected cells 0-7, 8-15 and 16-21, and the selected row. */
static void draw_cell(int i, int x, int y, bool selected)
{
    if(selected) {
        dsubimage(x, y, &img_home_sel, CELL_W * i, 0, CELL_W, CELL_H, DIMAGE_NONE);
        lit_tile(x, y);
        return;
    }
    bopti_image_t const *img = i < 8 ? &img_home_u0 : i < 16 ? &img_home_u1 : &img_home_u2;
    int first = i < 8 ? 0 : i < 16 ? 8 : 16;
    dsubimage(x, y, img, CELL_W * (i - first), 0, CELL_W, CELL_H, DIMAGE_NONE);
}

static void draw_screen(void)
{
    os_clear();
    /* the title stays in the middle; the battery and "UK" stay left */
    os_status(&img_statusbar_home);
    if(os_full_screen)
        dsubimage(FR_X + at_mid_x(130), FR_Y, &img_statusbar_home, 130, 0, 124, 23, DIMAGE_NONE);

    for(int i = scroll * COLS; i < CELLS && i < (scroll + ROWS) * COLS; i++) {
        /* Full Screen: the cells keep their size; the room between the
           columns and the rows grows, so the outer ones keep their indent */
        int col = i % COLS, row = i / COLS - scroll;
        int x = FR_X + CELL_W * col + FR_DR * col / (COLS - 1);
        int y = FR_Y + 24 + CELL_H * row + FR_DB * row / (ROWS - 1);
        if(i >= APP_COUNT) { draw_addin(i - APP_COUNT, x, y, i == sel); continue; }
        draw_cell(i, x, y, i == sel);
    }

    /* Track 190 rows from y = 24; the thumb covers the visible share. */
    int track = at_bottom(190), bx = FR_X + at_right(374);
    int thumb = track * ROWS / TOTAL_ROWS;
    int top = FR_Y + 24 + track * scroll / TOTAL_ROWS;
    drect(bx, top, bx + 3, top + thumb - 1, OS_BLACK);
    /* The real thumb has its four corner pixels cut off */
    dpixel(bx, top, OS_WHITE);
    dpixel(bx + 3, top, OS_WHITE);
    dpixel(bx, top + thumb - 1, OS_WHITE);
    dpixel(bx + 3, top + thumb - 1, OS_WHITE);
}

static void draw(void)
{
    draw_screen();
    dupdate();
}

/* the cell that was lit and the one lit now (the view has not scrolled) */
static void cells(int was)
{
    for(int n = 0; n < 2; n++) {
        int i = n ? sel : was, col = i % COLS, row = i / COLS - scroll;
        int x = FR_X + CELL_W * col + FR_DR * col / (COLS - 1);
        int y = FR_Y + 24 + CELL_H * row + FR_DB * row / (ROWS - 1);
        if(i >= APP_COUNT) draw_addin(i - APP_COUNT, x, y, i == sel);
        else draw_cell(i, x, y, i == sel);
    }
    dupdate();
}

/* INP1: the app opened without HOME (a resume after SHIFT+AC): lit when HOME comes back */
void home_select(int app) { if(app >= 0 && app < APP_COUNT) sel = app; }

int home_run(void)
{
    /* speed: while the view does not scroll, a move draws two cells (each is
       a whole 92 x 64 picture), not the screen */
    int was = -1, was_scroll = -1;
    key_wait_release();
    keep_visible();
    while(1) {
        if(was >= 0 && was_scroll == scroll && !OS_SLOW) cells(was);
        else draw();
        was = sel; was_scroll = scroll;
        int k = key_wait();

        if(k == K_OK || k == K_EXE)
            return sel < APP_COUNT ? sel : HOME_ADDIN + add_index[sel - APP_COUNT];
        if(k == K_TOOLS) {
            /* a question sized like the OS's own (Delete All?), not a 5-row list for one item */
            static char const *const items[] = { "OK", "Cancel" };
            if(popup_ask("Exit CG100+?", items, 2, draw_screen) == 0)
                return HOME_EXIT;
            was = -1;
            continue;
        }
        if(k == K_CATALOG && os_extras) {
            /* G3 (CG100+): every question starts here, so the search does too. CATALOG and SHIFT
               (SHIFT CATALOG, as in Calculate) do nothing on the OS's HOME. A command picked is
               typed in Calculate's line and Calculate opens; anything else comes back here */
            if(calc_search(draw_screen)) {
                sel = 0;
                keep_visible();
                return 0;
            }
            was = -1;
            continue;
        }
        for(int i = 0; i < APP_COUNT; i++)
            if(k == badge_keys[i]) {
                int s0 = scroll;
                was = sel;
                sel = i;
                keep_visible();
                if(scroll == s0 && !OS_SLOW) cells(was);     /* PERF2: the two cells, as a move */
                else draw();
                return sel;
            }

        int row = sel / COLS, col = sel % COLS;
        if(k == K_RIGHT) sel = (sel + 1) % CELLS;
        if(k == K_LEFT)  sel = (sel + CELLS - 1) % CELLS;
        if(k == K_DOWN) {
            row = (row + 1) % TOTAL_ROWS;
            sel = row * COLS + col;
            if(sel >= CELLS) sel = CELLS - 1;
        }
        if(k == K_UP) {
            row = (row + TOTAL_ROWS - 1) % TOTAL_ROWS;
            sel = row * COLS + col;
            if(sel >= CELLS) sel = CELLS - 1;
        }
        if(k == K_PGUP) {
            int first = scroll * COLS;
            if(sel == first) {
                scroll = (scroll > ROWS) ? scroll - ROWS : 0;
                first = scroll * COLS;
            }
            sel = first;
        }
        if(k == K_PGDOWN) {
            int last = (scroll + ROWS) * COLS - 1;
            if(last >= CELLS) last = CELLS - 1;
            if(sel == last) {
                scroll = (scroll + ROWS < MAX_SCROLL) ? scroll + ROWS : MAX_SCROLL;
                last = (scroll + ROWS) * COLS - 1;
                if(last >= CELLS) last = CELLS - 1;
            }
            sel = last;
        }
        keep_visible();
    }
}
