/* CG100+: Graph&Table, the Function tab, Settings and the app's key loop.
   (The app is gt_func.c, gt_graph.c, gt_table.c; gt.h has what they share.)

   Measured on OS 02.20 (scrape: Graph&Table/wf1/...):
   Function tab: status bar as the list tabs, a header image (rows 23-47),
   rows 24 px apart from L = 54: a colour box (x 4-33), "y" (E6F1) at x 40,
   the number at 58, "=" (or ":" when empty) at 76, the expression at 94;
   the list shows the defined functions and one empty row; the selected row
   is a black bar (x 0-378) with a "•••" button; the Draw Graph / Display
   Table buttons follow the last row. */
#include "gt.h"
#include "theme.h"
#include "x_eqx.h"
#include "cas.h"
#include "vars.h"
#include "catalog.h"
#include "fn_fnmem.h"

func_t gt_fn[NFUNC];
int gt_nfn;                 /* rows in use (defined functions) */
static int fsel, ftop;
int gt_tab;                 /* 0 Function, 1 Graph, 2 Table */
int gt_points_mode;           /* Graph tab showing the table: 1 points, 2 joined */
bool gt_show_vwin = true;     /* Settings > Show V-Win Settings */
bool gt_derivative;           /* Settings > Derivative */
static bopti_image_t const *const styles[3] = { &img_gt_style_blue, &img_gt_style_red, &img_gt_style_green };

static uint32_t const more_icon[24] = {0,0,0,0x000f8000,0x003fe000,0x00fff800,0x00fff800,0x01fffc00,
    0x01fffc00,0x03fffe00,0x0318c600,0x0318c600,0x0318c600,0x03fffe00,0x01fffc00,0x01fffc00,
    0x00fff800,0x00fff800,0x003fe000,0x000f8000,0,0,0,0};

//--- Function tab ---------------------------------------------------------------

/* The type chosen in the Setup menu: new rows get it (manual: "It does not
   affect any function that has already been entered") */
static uint8_t new_type, new_rel;

/* "y1=", "r1=", "X1=", "Xt1=" / "Yt1=" (part 1 of a Param row), "y1>" ...
   in the maths font from x 40, one 18 px cell each; returns the expression's x */
static int row_label(int i, int part, int L, uint16_t col, bool filled)
{
    static char const *const names[5] = { "\xE6\xF1", "r", "Xt", "X", "Eq" };
    char t[12];
    func_t const *f = &gt_fn[i];
    int type = i < gt_nfn ? f->type : new_type, rel = i < gt_nfn ? f->rel : new_rel;
    snprintf(t, sizeof t, "%s%d", type == GT_PARAM && part ? "Yt" : names[type], i + 1);
    int x = os_text(FR_X + 40, FR_Y + L, OSF_MATH, col, t) - FR_X;
    char const *sign = !filled || type == GT_EQ ? ":" : rel ? gt_rel_text[rel] : "=";
    os_text(FR_X + x, FR_Y + L, OSF_MATH, col, sign);
    return x + 18;
}

/* A row's colour box shows its Line Style: the picture's own stroke is
   painted out and this one drawn (measured). Each entry: the box's line (0 =
   the second row of colour), the first column of the 32, the width. */
static void style_mark(int style, int L, int bot, uint16_t colour)
{
    static uint8_t const marks[4][9][3] = {
        { { 2, 19, 2 }, { 3, 18, 3 }, { 4, 17, 3 }, { 5, 16, 3 }, { 6, 15, 3 }, { 7, 14, 3 }, { 8, 13, 3 },
          { 9, 12, 3 }, { 10, 12, 2 } },                                                       /* Thick */
        { { 2, 19, 2 }, { 4, 17, 2 }, { 6, 15, 2 }, { 8, 13, 2 }, { 10, 11, 2 } },             /* Broken */
        { { 3, 18, 2 }, { 4, 18, 2 }, { 6, 15, 2 }, { 7, 15, 2 }, { 9, 12, 2 }, { 10, 12, 2 } },  /* Dot */
        { { 2, 20, 1 }, { 3, 19, 1 }, { 4, 18, 1 }, { 5, 17, 1 }, { 6, 16, 1 }, { 7, 15, 1 }, { 8, 14, 1 },
          { 9, 13, 1 }, { 10, 12, 1 } } };                                                     /* Thin */
    int top = L + 1;
    while(top < L + 12 && top < bot && gint_vram[DWIDTH * (FR_Y + top) + FR_X + 10] != colour) top++;
    if(colour == OS_BLACK || top >= L + 12) return;
    for(int k = 0; k < 13 && top + 1 + k <= bot; k++) {
        if(top + 1 + k < 48) continue;
        uint16_t *row = &gint_vram[DWIDTH * (FR_Y + top + 1 + k) + FR_X + 4];
        for(int x = 4; x < 28; x++)
            if(row[x] != OS_BLACK) row[x] = colour;
        for(int m = 0; m < 9; m++)
            if(marks[style - 1][m][2] && marks[style - 1][m][0] == k)
                for(int w = 0; w < marks[style - 1][m][2]; w++) row[marks[style - 1][m][1] + w] = OS_WHITE;
    }
}

/* Focus on the Function tab: -1 = the header (Viewing Setup), 0..rows-1 =
   the rows, rows = Draw Graph, rows + 1 = Display Table (DOWN goes round:
   measured order rows -> Draw Graph -> Display Table -> header -> y1). */
static bool editing_new;       /* typing a new row: no empty row after it yet */
static int frows(void) { return editing_new ? gt_nfn : (gt_nfn + 1 < NFUNC ? gt_nfn + 1 : NFUNC); }

static void lin_row(int i, int L, bool s);      /* GT4 (below) */
void gt_draw_functions(cursor_t const *edit, int editing)
{
    os_clear();
    int rows = frows();
    int bot = at_bottom(192);               /* the row above the tab bar */
    /* lay out: rows stack like Calculate's lines from top 48, then the buttons */
    int tops[NFUNC + 1], Ls[NFUNC], downs[NFUNC], L2[NFUNC];
    int top = 48, w, up, down;
    for(int i = 0; i < rows; i++) {
        bool filled = i < gt_nfn && (!m2_empty(gt_fn[i].e) || i == editing);
        up = 0; down = 21;
        if(filled) m2_measure(gt_fn[i].e, &w, &up, &down);
        if(filled && gt_lin_kind(i, NULL)) { up = 0; down = 69; }     /* GT4: "1:Line" and its values (measured: 72 rows) */
        tops[i] = top; Ls[i] = top + up; downs[i] = down;
        top = Ls[i] + down + 3;
        if(i < gt_nfn && gt_fn[i].type == GT_PARAM && gt_fn[i].e2) {     /* the Yt line */
            up = 0; down = 21;
            if(filled) m2_measure(gt_fn[i].e2, &w, &up, &down);
            L2[i] = top + up;
            downs[i] = L2[i] + down - Ls[i];
            top = L2[i] + down + 3;
        }
        else L2[i] = -1;
    }
    tops[rows] = top;                       /* the buttons block (47 rows) */
    /* scroll so the focused item is visible (rows 48..bot) */
    int fy0 = 48, fy1 = 71;
    if(editing >= 0) { fy0 = tops[editing]; fy1 = Ls[editing] + downs[editing] + 2; }
    else if(fsel >= 0 && fsel < rows) { fy0 = tops[fsel]; fy1 = Ls[fsel] + downs[fsel] + 2; }
    else if(fsel == rows) { fy0 = tops[rows]; fy1 = tops[rows] + 23; }
    else if(fsel == rows + 1) { fy0 = tops[rows] + 24; fy1 = tops[rows] + 48; }   /* measured: block bottom at 190 */
    static int scroll;
    if(fsel == -1 && editing < 0) scroll = 0;
    if(fy1 - scroll > bot) scroll = fy1 - bot;
    if(fy0 - scroll < 48) scroll = fy0 - 48;
    if(scroll < 0) scroll = 0;

    m2_clip(48, bot);
    for(int i = 0; i < rows; i++) {
        int L = Ls[i] - scroll, t0 = tops[i] - scroll;
        if(L > bot || L + downs[i] < 48) continue;
        bool s = (editing < 0 && i == fsel), filled = i < gt_nfn && (!m2_empty(gt_fn[i].e) || i == editing);
        if(s) {
            int y0 = t0 < 48 ? 48 : t0, y1 = L + downs[i] + 2 > bot ? bot : L + downs[i] + 2;
            drect(FR_X, FR_Y + y0, FR_X + at_right(378), FR_Y + y1, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y0, FR_X + at_right(378), FR_Y + y1);
        }
        int l2 = L2[i] < 0 ? -1 : L2[i] - scroll;
        if(i == editing) {
            int ex = row_label(i, 0, L, gt_fcol(i), true);
            /* EZ1: the cursor may be inside a template (a power's exponent...): its row is its top */
            expr_t const *top = edit ? edit->e : NULL;
            while(top && top->parent) top = top->parent;
            m2_draw(gt_fn[i].e, ex, L, top == gt_fn[i].e ? edit : NULL);
            if(l2 >= 0) {
                ex = row_label(i, 1, l2, gt_fcol(i), true);
                m2_draw(gt_fn[i].e2, ex, l2, top && top == gt_fn[i].e2 ? edit : NULL);
            }
            continue;
        }
        if(filled && !(i == gt_select_held ? gt_select_was : gt_fn[i].on)) {
            /* APPS1: a function not selected (Tools > Select, Statistics' Save Function): the
               same box with its outline and stroke in the colour, white inside, and on the
               black bar black around it (measured, OS 02.20) */
            dimage(FR_X + 4, FR_Y + L + 1, styles[0]);
            uint16_t col = gt_fcol(i);
            for(int r = L + 1; r < L + 22 && r <= bot; r++) {
                if(r < 48) continue;
                uint16_t *row = &gint_vram[DWIDTH * (FR_Y + r) + FR_X];
                int a = 4, z = 33;
                while(a <= 33 && row[a] != OS_BLACK) a++;
                while(z >= a && row[z] != OS_BLACK) z--;
                for(int x = 4; x <= 33; x++)
                    if(x < a || x > z) { if(s) row[x] = OS_BLACK; }
                    else row[x] = row[x] == 0x001f ? OS_WHITE : col;
            }
        }
        else if(filled) {
            /* blue, red and green boxes are cut from the OS; another colour
               is the blue one recoloured (measured on magenta) */
            int ci = gt_fn[i].colour, k = ci == 2 ? 1 : ci == 4 ? 2 : 0;
            dimage(FR_X + 4, FR_Y + L + 1, styles[k]);
            if(k == 0 && ci != 1)
                for(int r = L + 1; r < L + 23 && r < FR_H; r++)
                    for(int x = 4; x < 36; x++)
                        if(r >= 48 && gint_vram[DWIDTH * (FR_Y + r) + FR_X + x] == 0x001f)
                            gint_vram[DWIDTH * (FR_Y + r) + FR_X + x] = gt_fcol(i);
            if(s)      /* on the black bar the outline is white (measured) */
                for(int r = L + 1; r < L + 22 && r <= bot; r++) {
                    if(r < 48) continue;
                    uint16_t *row = &gint_vram[DWIDTH * (FR_Y + r) + FR_X];
                    int a = 4, z = 33;
                    while(a <= 33 && row[a] != OS_BLACK) a++;
                    while(z >= a && row[z] != OS_BLACK) z--;
                    for(int x = 4; x <= 33; x++)
                        if(x < a || x > z) row[x] = OS_BLACK;
                        else if(row[x] == OS_BLACK) row[x] = OS_WHITE;
                }
        }
        if(filled && gt_fn[i].style) style_mark(gt_fn[i].style, L, bot, gt_fcol(i));
        for(int part = 0; part < 2; part++) {
            int y = part ? l2 : L;
            if(y < 0) break;
            if(filled && i != editing && gt_lin_kind(i, NULL)) { lin_row(i, L, s); break; }     /* GT4 */
            expr_t *e = part ? gt_fn[i].e2 : i < gt_nfn ? gt_fn[i].e : NULL;
            int ex = row_label(i, part, y, s ? OS_WHITE : OS_BLACK, filled);
            if(filled) {
                /* APPS1: a row too long for the screen is cut at x 357 before the "..." disc of
                   the selected row, at 360 on the others, which end in a blue arrow (measured) */
                int cy0, cy1, cx0, cx1, w, up, dn;
                m2_clip_get(&cy0, &cy1, &cx0, &cx1);
                m2_measure(e, &w, &up, &dn);
                bool over = ex + w > at_right(360);
                m2_clip_x(cx0, at_right(s ? 357 : 360));
                if(s) m2_draw_color(e, ex, y, OS_WHITE);
                else m2_draw(e, ex, y, NULL);
                m2_clip_x(cx0, cx1);
                if(over && !s) {
                    static uint16_t const arrow[15] = { 0x6000, 0x7800, 0x7e00, 0x6f80, 0x63e0, 0x60f8,
                        0x603e, 0x600f, 0x603e, 0x60f8, 0x63e0, 0x6f80, 0x7e00, 0x7800, 0x6000 };
                    for(int r = 0; r < 15; r++) {
                        int yy = y + 3 + r;
                        if(yy < 48 || yy > bot) continue;
                        for(int b = 0; b < 16; b++)       /* (its white is drawn too: it covers x 360) */
                            gint_vram[DWIDTH * (FR_Y + yy) + FR_X + at_right(360) + b] =
                                (arrow[r] >> (15 - b)) & 1 ? 0x001f : OS_WHITE;
                    }
                }
            }
        }
        if(s)
            for(int r = 0; r < 24; r++)
                for(int b = 0; b < 25; b++)
                    if((more_icon[r] >> (31 - b)) & 1)
                        gint_vram[DWIDTH * (FR_Y + L + r) + FR_X + at_right(354) + b] = OS_WHITE;
    }
    m2_clip(0, FR_H - 1);
    int by = tops[rows] - scroll;
    if(by <= bot) {
        bopti_image_t const *bi = (editing < 0 && fsel == rows) ? &img_gt_buttons_draw
            : (editing < 0 && fsel == rows + 1) ? &img_gt_buttons_table : &img_gt_buttons;
        dimage(FR_X + at_right(240), FR_Y + by, bi);
    }
    os_status(&img_status_list);
    keypad_mod_icon(FR_X + 16, FR_Y);      /* KEYS1: SHIFT, ALPHA, alpha lock or CLIP (measured) */
    os_strip(23, (editing < 0 && fsel == -1) ? &img_gt_header_sel : &img_gt_header, OS_SPLIT);
    /* the list is clipped at row 191: row 192 stays white above the tabs */
    drect(FR_X, FR_Y + bot, FR_X + FR_W - 1, FR_Y + bot, OS_WHITE);
    os_tabs(&img_gt_tabs_func);
}

/* The header's Setup menu (emulator, OS 02.20): Type (the type for new
   rows: a list of 12 with a check, opening on it), View Window, Set Table
   Domain; BACK from a list goes back to Setup */
static void setup(void)
{
    static char const *const types[13] = { "\xE6\xF1=", "r=", "Param", "X=", "\xE6\xF1>", "\xE6\xF1<", "\xE6\xF1\x12", "\xE6\xF1\x10",
        "X>", "X<", "X\x12", "X\x10", "Equation" };         /* the 13th is CG100+'s */
    int ntypes = os_extras ? 13 : 12;
    int cur = new_type == GT_EQ ? 12 : new_rel ? (new_type == GT_X ? 7 : 3) + new_rel : new_type, sel = 0;
    while(1) {
        popitem_t const it[3] = { { "Type", types[cur], POP_CHEVRON }, { "View Window", NULL, 0 },
                                  { "Set Table Domain", NULL, 0 } };
        sel = popup_list("Setup", it, 3, sel, gt_behind_func);
        if(sel < 0) return;
        if(sel == 1) { if(gt_view_window(gt_behind_func, true)) { gt_tab = 1; gt_points_mode = 0; } return; }
        if(sel == 2) { gt_table_range(); return; }
        popitem_t o[13];
        for(int i = 0; i < 13; i++) o[i] = (popitem_t){ types[i], NULL, POP_CHECK_ANY | (i == cur ? POP_CHECK : 0) };
        int c = popup_list("Setup > Type", o, ntypes, cur, gt_behind_func);
        if(c < 0) continue;
        cur = c;
        new_type = c == 12 ? GT_EQ : c < 4 ? c : c < 8 ? GT_Y : GT_X;
        new_rel = c < 4 || c == 12 ? 0 : (c - 4) % 4 + 1;
        return;
    }
}

/* Take row i out (DEL, Tools > Delete > Delete Formula) */
static void fn_delete(int i)
{
    m2_free(gt_fn[i].e);
    if(gt_fn[i].e2) m2_free(gt_fn[i].e2);
    memmove(gt_fn + i, gt_fn + i + 1, sizeof *gt_fn * (gt_nfn - i - 1));
    gt_nfn--;
}

static bool confirm(char const *question)
{
    static char const *const yn[2] = { "OK", "Cancel" };
    popup_ask_title_y = 49;
    bool ok = popup_ask(question, yn, 2, gt_behind_func) == 0;
    popup_ask_title_y = 45;
    return ok;
}

static void delete_all(void)
{
    if(!gt_nfn || !confirm("Delete All?")) return;
    while(gt_nfn) fn_delete(gt_nfn - 1);
    fsel = ftop = 0;
}

//--- the function memories (vars.h): gt_fn is the copy the app works on --------

static void fn_load(void)
{
    while(gt_nfn) {
        func_t *f = &gt_fn[--gt_nfn];
        m2_free(f->e);
        if(f->e2) m2_free(f->e2);
    }
    int n = NFUNC;
    while(n && vars_fn_empty(n - 1)) n--;
    for(int i = 0; i < n; i++) {
        vars_fnattr_t a = vars_fn_attr(i);
        if(vars_fn_empty(i)) a = (vars_fnattr_t){ GT_Y, 0, 0, GT_CYCLE[i % NCOL], 1 };
        func_t *f = &gt_fn[i];
        f->type = a.type;
        f->rel = a.rel < 5 ? a.rel : 0;
        f->style = a.style < 5 ? a.style : 0;
        f->colour = a.colour % POPUP_COLOURS;
        f->on = a.on;
        f->e = vars_fn_expr(i, 0);
        if(!f->e) f->e = m2_new(NULL, 0, false);
        f->e2 = vars_fn_expr(i, 1);
        if(!f->e2 && a.type == GT_PARAM) f->e2 = m2_new(NULL, 0, false);
    }
    gt_nfn = n;
}

static void fn_save(void)
{
    for(int i = 0; i < NFUNC; i++) {
        func_t const *f = &gt_fn[i];
        if(i < gt_nfn)
            vars_set_fn(i, (vars_fnattr_t){ f->type, f->rel, f->style, f->colour, f->on }, f->e,
                        f->e2);
        else vars_clear_fn(i);
    }
}

/* The VARIABLE key: the shared menu over this app (its frames dim the whole
   frame). Its Function list reads the memories: fn_save() comes first, before
   a row is half typed. */
static void variables(cursor_t *c, void (*behind)(void))
{
    varmenu_whole_frame = true;
    varmenu_run(c, behind);
    varmenu_whole_frame = false;
}

static void (*catalog_under)(void);
static void catalog_screen(void)
{
    catalog_under();
    /* the whole-frame popups (popup.c) cover one more pixel of the tab's
       lettering than the Catalog's cut panel does (measured) */
    dpixel(FR_X + at_mid_x(290), FR_Y + at_mid_y(199), OS_BLACK);
}
static void catalog(cursor_t *c, void (*behind)(void))
{
    catalog_under = behind;
    catalog_behind = catalog_screen;
    popup_whole_frame = false;
    catalog_run(c, 4);
    popup_whole_frame = true;
}

/* The row being typed, behind the popup */
static cursor_t const *row_cursor;
static int row_editing;
static void behind_row(void) { gt_draw_functions(row_cursor, row_editing); }

/* a new, empty row of the type chosen in Setup, at the end */
static int new_row(void)
{
    gt_fn[gt_nfn] = (func_t){ .e = m2_new(NULL, 0, false),
        .e2 = new_type == GT_PARAM ? m2_new(NULL, 0, false) : NULL,
        .on = true, .type = new_type, .rel = new_rel, .colour = GT_CYCLE[gt_nfn % NCOL] };
    return gt_nfn++;
}

/* first: the key that starts the row afresh, or -1. K_VARIABLE: the menu
   opens over the list, and a pick starts the row with that name (measured);
   nothing picked, nothing happens. */
static void edit_row(int i, int first)
{
    char picked[48] = "";
    uint16_t pick_code[48];                 /* a pick made of characters and tokens only: kept as it is */
    int pick_n = -1, pick_at = 0;
    fn_save();
    if(first == K_VARIABLE || first == K_CATALOG) {
        expr_t *e = m2_new(NULL, 0, false);
        cursor_t c = { e, 0 };
        if(first == K_CATALOG) catalog(&c, gt_behind_func);
        else variables(&c, gt_behind_func);
        m2_to_linear(e, picked, sizeof picked);
        /* a function's name stays one token (sin(, GCD(, expand( ...), the cursor where the Catalog left it */
        if(first == K_CATALOG && c.e == e && e->n <= 48) {
            pick_n = e->n;
            pick_at = c.pos;
            for(int k = 0; k < e->n; k++) {
                if(e->it[k].kind != IT_CHAR) { pick_n = -1; break; }
                pick_code[k] = e->it[k].code;
            }
        }
        m2_free(e);
        if(!picked[0]) return;
    }
    if(i >= gt_nfn) {
        if(gt_nfn >= NFUNC) return;
        i = new_row();
        editing_new = true;
    }
    /* BACK cancels: the row goes back to what it was (manual, "To edit a function") */
    bool cancelled = false;
    for(int part = 0; part < 2 && !cancelled; part++) {
        expr_t **ep = part ? &gt_fn[i].e2 : &gt_fn[i].e;
        if(!*ep) break;
        cursor_t c = { *ep, first == -2 && part == 0 ? 0 : (*ep)->n };     /* INP2: -2 (RIGHT, OK, EXE): at the start (measured) */
        expr_t *saved = m2_copy(*ep, NULL, 0);
        if(first >= 0 && part == 0) {
            /* typing on a row starts it afresh with that key */
            m2_clear(*ep);
            c.pos = 0;
            if(pick_n >= 0) {
                for(int k = 0; k < pick_n; k++) m2_insert_char(&c, pick_code[k]);
                c.pos = pick_at;
            }
            else if(picked[0]) m2_insert_string(&c, picked);
            else if(first == K_XTT && !keypad_mod()) m2_insert_string(&c, (char const *[]){ "\x90", "\xE6\x47", "T", "Y", "\x90" }[gt_fn[i].type]);
            else keypad_type(&c, first);
        }
        while(1) {
            gt_draw_functions(&c, i);
            dupdate();
            int k = key_wait();
            if(k == K_EXE || k == K_OK) break;
            if(k == K_AC) { m2_clear(*ep); c.e = *ep; c.pos = 0; continue; }
            if(k == K_BACK || k == K_HOME) { cancelled = true; break; }
            /* the variable key types the row type's variable: x, theta, T or Y */
            if(k == K_XTT && !keypad_mod()) { m2_insert_string(&c, (char const *[]){ "\x90", "\xE6\x47", "T", "Y", "\x90" }[gt_fn[i].type]); continue; }
            if(k == K_VARIABLE || k == K_CATALOG) {
                row_cursor = &c;
                row_editing = i;
                if(k == K_CATALOG) catalog(&c, behind_row);
                else variables(&c, behind_row);
                continue;
            }
            keypad_type(&c, k);
        }
        if(cancelled && saved) { m2_free(*ep); *ep = saved; saved = NULL; }
        if(saved) m2_free(saved);
    }
    editing_new = false;
    if(m2_empty(gt_fn[i].e) && i == gt_nfn - 1) fn_delete(i);
    else if(!cancelled && fsel < NFUNC - 1) fsel = i + 1;
}



/* The Graph tab's Tools. BACK in a submenu goes back to the Tools list
   with its row still lit (measured). */
static void graph_tools(void)
{
    /* EZ2: CG100+'s Explore (an 8th row) is gone: holding an arrow pans as fast (gt_graph_key),
       Graph Solve has the exact points and their Working (TOOLS on a result) */
    static popitem_t const tools[7] = { { "View Window", NULL, 0 },
        { "Graph Solve", NULL, POP_CHEVRON }, { "Trace", NULL, 0 }, { "Modify", NULL, 0 },
        { "Zoom", NULL, POP_CHEVRON }, { "Sketch", NULL, POP_CHEVRON }, { "Pan", NULL, 0 } };
    static popitem_t const gs[9] = { { "Root", NULL, 0 }, { "Maximum Value", NULL, 0 },
        { "Minimum Value", NULL, 0 }, { "Intersection", NULL, 0 }, { "\xe6\xbb" "d\x90", NULL, POP_CHEVRON },
        { "y-Intercept", NULL, 0 }, { "x-Cal", NULL, 0 }, { "y-Cal", NULL, 0 },
        { "Range", NULL, 0 } };         /* HOMES4 (CG100+ extras): x_eqx.c */
    static popitem_t const sl[11] = { { "Clear Screen", NULL, 0 }, { "Tangent Line", NULL, 0 },
        { "Normal Line", NULL, 0 }, { "Inverse", NULL, 0 }, { "Plot", NULL, 0 }, { "Line", NULL, 0 },
        { "Circle", NULL, 0 }, { "Vertical Line", NULL, 0 }, { "Horizontal Line", NULL, 0 },
        { "Pen", NULL, 0 }, { "Text", NULL, 0 } };
    int t = 0;
    while((t = popup_list("Tools", tools, 7, t, gt_behind_graph)) >= 0) {
        gt_hold_graph();
        if(t == 0) {
            gt_vw_preset = false;
            gt_view_window(gt_behind_tool, false);
            gt_graph_full = true;
            if(gt_vw_preset) gt_tab = 0;     /* a preset drops the graph (measured) */
        }
        if(t == 1) {
            int s = popup_list("Tools > Graph Solve", gs, os_extras ? 9 : 8, 0, gt_behind_graph);
            if(s < 0) continue;
            if(s == 8) { xq_home = xq_gt(1, gt_first_graph(), gt_behind_graph); gt_graph_full = true; return; }
            gt_gsolve(s);
            gt_graph_full = true;
        }
        if(t == 2) gt_trace();
        if(t == 3 && !gt_modify_run()) {
            popup_message("Equation does not", "have a parameter.", gt_behind_modify);
            gt_tab = 0;              /* (measured: OK lands on the empty row) */
            fsel = gt_nfn;
        }
        if(t == 3 && gt_tab == 1) gt_graph_full = true;
        if(t == 4) {
            if(!gt_zoom_menu(gt_behind_graph)) continue;
            gt_graph_full = true;
        }
        if(t == 5) {
            int s = popup_list("Tools > Sketch", sl, 11, 0, gt_behind_graph);
            if(s < 0) continue;
            gt_sketch(s);
            gt_graph_full = true;
            if(s == 0) gt_nmark = 0;
        }
        if(t == 6) { gt_pan(); gt_graph_full = true; }
        return;
    }
}


/* Tools > Built-In Function n goes into row i (measured: the cursor moves on
   to the next row). Each is typed as its keys would type it; A-D are the keys
   that carry those letters under ALPHA. */
static void built_in(int i, int n)
{
#define LET(k) K_ALPHA, k
#define A_ LET(K_XTT)
#define B_ LET(K_FRAC)
#define C_ LET(K_SQRT)
#define D_ LET(K_POW)
    static uint8_t const typed[7][24] = {
        { A_, K_XTT, K_PLUS, B_ },
        { A_, K_LPAR, K_XTT, K_MINUS, B_, K_RPAR, K_SQUARE, K_PLUS, C_ },
        { A_, K_XTT, K_SQUARE, K_PLUS, B_, K_XTT, K_PLUS, C_ },
        { A_, K_XTT, K_POW, K_3, K_RIGHT, K_PLUS, B_, K_XTT, K_SQUARE, K_PLUS, C_, K_XTT, K_PLUS, D_ },
        { A_, K_SIN, B_, K_XTT, K_PLUS, C_, K_RPAR },
        { A_, K_COS, B_, K_XTT, K_PLUS, C_, K_RPAR },
        { A_, K_TAN, B_, K_XTT, K_PLUS, C_, K_RPAR },
    };
#undef LET
#undef A_
#undef B_
#undef C_
#undef D_
    if(i < 0 || i >= frows()) return;
    if(i >= gt_nfn) {
        if(gt_nfn >= NFUNC) return;
        i = new_row();
    }
    expr_t *e = gt_fn[i].e;
    m2_clear(e);
    cursor_t c = { e, 0 };
    for(int k = 0; k < 24 && typed[n][k]; k++) {
        if(typed[n][k] == K_XTT && !keypad_mod()) m2_insert_string(&c, "\x90");
        else keypad_type(&c, typed[n][k]);
    }
    if(i < NFUNC - 1) fsel = i + 1;
}

/* Modify > Tools > Copy: graph from's formula into memory to */
void gt_fn_copy(int from, int to)
{
    while(gt_nfn <= to) new_row();
    m2_free(gt_fn[to].e);
    gt_fn[to].e = m2_copy(gt_fn[from].e, NULL, 0);
}

/* GT4: y1 in a row reads the rows as they are being edited (fn_fnmem.h) */
static expr_t const *gt_rows(int f, int part, int *type)
{
    if(f >= gt_nfn) return NULL;
    *type = gt_fn[f].type;
    return part ? gt_fn[f].e2 : gt_fn[f].e;
}

//--- GT4: Tools > Linear Equation (templates) -------------------------------------
/* Measured (emulator, 1 Dec): a full-screen pick of two templates, ax+by+c=0
   and y-y1=m(x-x1), then their coefficients (a, b, c / m, x1, y1, each 0 at
   first: typing replaces the value, EXE goes on to the next, then Execute).
   The row shows "1:Line" over the template with the values on lines. b=0 is
   an X= row (manual). The row keeps its formula in e (so y1 in Calculate
   works on it) and "template,v1,v2,v3" in e2, which the shared store saves. */
extern bopti_image_t img_gt_lin_pick1, img_gt_lin_pick1s, img_gt_lin_pick2, img_gt_lin_pick2s,
    img_gt_lin_icon1, img_gt_lin_icon2, img_gt_lin_text1, img_gt_lin_text2, img_calc_status, img_eq_execute, img_dist_execute,
    img_gt_lin_lab_m, img_gt_lin_lab_x1, img_gt_lin_lab_y1;
static uint32_t const lin_pencil[15] = { 0x00180000, 0x003c0000, 0x001e0000, 0x00ce0000, 0x01e40000,
    0x03f00000, 0x07f00000, 0x0fe00000, 0x1fc00000, 0x3f800000, 0x7f000000, 0xfe000000,
    0xfc000000, 0xf8000000, 0xf0000000 };      /* (dist.c's) */

/* black and white swapped in a box (text cut from the OS, on a black bar) */
static void lin_swap(int x, int y, int w, int h)
{
    for(int r = y; r < y + h; r++)
        for(int c = x; c < x + w; c++) {
            uint16_t *p = &gint_vram[DWIDTH * (FR_Y + r) + FR_X + c];
            *p = *p == OS_BLACK ? OS_WHITE : OS_BLACK;
        }
}

/* row i's template (1 or 2) and its three values; 0: not a template row */
int gt_lin_kind(int i, double *v)
{
    if(i < 0 || i >= gt_nfn || !gt_fn[i].e2 || m2_empty(gt_fn[i].e2)) return 0;
    if(gt_fn[i].type != GT_Y && gt_fn[i].type != GT_X) return 0;
    char a[128];
    m2_to_ascii(gt_fn[i].e2, a, sizeof a);
    int k = a[0] - '0';
    if((k != 1 && k != 2) || a[1] != ',') return 0;
    char *p = a + 2;
    for(int j = 0; j < 3; j++) {
        char *q = strchr(p, ',');
        if(q) *q = 0;
        double d = 0;
        if(v) v[j] = ev_value(p, &d) ? d : 0;
        if(!q && j < 2) return 0;
        p = q ? q + 1 : p;
    }
    return k;
}

static void lin_num(double v, char *out, int size) { ev_num_text(v, 10, (char)0x87, out, size); }

/* the row on the Function tab: "1:Line" and the values on their lines */
static void lin_row(int i, int L, bool s)
{
    double v[3];
    int k = gt_lin_kind(i, v);
    uint16_t fg = s ? OS_WHITE : OS_BLACK;
    char t[24];
    snprintf(t, sizeof t, "%d:Line", i + 1);
    os_text(FR_X + 58, FR_Y + L, OSF_MATH, fg, t);
    static short const ul1[3] = { 43, 135, 227 }, ul2[3] = { 67, 151, 255 };
    short const *ul = k == 1 ? ul1 : ul2;
    int ty = L + 33;
    for(int j = 0; j < 3; j++) {
        drect(FR_X + ul[j], FR_Y + L + 51, FR_X + ul[j] + 71, FR_Y + L + 51, fg);
        /* (template 2 shows y1, m, x1 in that order) */
        lin_num(v[k == 1 ? j : (j == 0 ? 2 : j == 1 ? 0 : 1)], t, sizeof t);
        int w = os_text_width(OSF_MENU, t);
        os_text(FR_X + ul[j] + 36 - w / 2, FR_Y + ty, OSF_MENU, fg, t);
    }
    if(k == 1) {
        os_text(FR_X + 116, FR_Y + ty, OSF_MENU, fg, "x+");
        os_text(FR_X + 208, FR_Y + ty, OSF_MENU, fg, "y+");
        os_text(FR_X + 299, FR_Y + ty, OSF_MENU, fg, "=0");
    }
    else {
        os_text(FR_X + 44, FR_Y + ty, OSF_MENU, fg, "y-");
        os_text(FR_X + 139, FR_Y + ty, OSF_MENU, fg, "=");
        os_text(FR_X + 223, FR_Y + ty, OSF_MENU, fg, "(x-");
        os_text(FR_X + 327, FR_Y + ty, OSF_MENU, fg, ")");
    }
}

static int lin_pick(void)
{
    int sel = 0;
    key_wait_release();
    while(1) {
        os_clear();
        for(int r = 0; r < 2; r++) {
            int top = 48 + 48 * r;
            bool s = r == sel;
            if(s) { drect(FR_X, FR_Y + top, FR_X + 378, FR_Y + top + 47, OS_BLACK);
                    theme_sel_rect(FR_X, FR_Y + top, FR_X + 378, FR_Y + top + 47); }
            bopti_image_t const *t = r ? &img_gt_lin_text2 : &img_gt_lin_text1;
            dimage(FR_X + 19, FR_Y + top + 16, t);
            if(s) lin_swap(19, top + 16, t->width, t->height);
            dimage(FR_X + 305, FR_Y + top + 4, r ? (s ? &img_gt_lin_pick2s : &img_gt_lin_pick2) : (s ? &img_gt_lin_pick1s : &img_gt_lin_pick1));
        }
        os_text(FR_X + 0, FR_Y + 25, OSF_MATH, 0x001f, "Linear Equation");
        os_status(&img_calc_status);
        os_tabs(&img_gt_tabs_func);
        dupdate();
        int k = key_wait();
        if(k == K_UP || k == K_DOWN) sel ^= 1;
        if(k == K_OK || k == K_EXE) return sel + 1;
        if(k == K_BACK || k == K_AC) return 0;
    }
}

/* the coefficients: rows 0-2, 3 = Execute; true: Execute */
static bool lin_entry(int tpl, double *v, int colour)
{
    static char const *const n1[3] = { "a", "b", "c" };
    static bopti_image_t const *const n2[3] = { &img_gt_lin_lab_m, &img_gt_lin_lab_x1, &img_gt_lin_lab_y1 };
    int sel = 0, ed = -1;
    expr_t *e = NULL;
    cursor_t c = { NULL, 0 };
    key_wait_release();
    while(1) {
        os_clear();
        /* the header: the row's colour box, the template, its picture */
        int ci = colour, kb = ci == 2 ? 1 : ci == 4 ? 2 : 0;
        dimage(FR_X + 4, FR_Y + 37, styles[kb]);
        bopti_image_t const *t = tpl == 1 ? &img_gt_lin_text1 : &img_gt_lin_text2;
        dimage(FR_X + 41, FR_Y + 40, t);
        dimage(FR_X + 306, FR_Y + 26, tpl == 1 ? &img_gt_lin_icon1 : &img_gt_lin_icon2);
        for(int j = 0; j < 3; j++) {
            int y = 72 + 24 * j;
            bool s = j == sel && ed < 0;
            uint16_t fg = s ? OS_WHITE : OS_BLACK;
            if(s) { drect(FR_X, FR_Y + y, FR_X + at_right(383), FR_Y + y + 23, OS_BLACK);
                    theme_sel_rect(FR_X, FR_Y + y, FR_X + at_right(383), FR_Y + y + 23); }
            int x = 72;
            if(tpl == 1) {
                char l[16];
                snprintf(l, sizeof l, "%s=", n1[j]);
                x = os_text(FR_X + 18, FR_Y + y, OSF_MATH, fg, l) - FR_X;
            }
            else {          /* "x1 =": the maths font's subscript, cut from the OS */
                dimage(FR_X + 18, FR_Y + y, n2[j]);
                if(s) lin_swap(18, y, n2[j]->width, n2[j]->height);
            }
            if(j == ed) m2_draw(e, x, y, &c);
            else {
                char num[24];
                lin_num(v[j], num, sizeof num);
                os_text(FR_X + x, FR_Y + y, OSF_MATH, fg, num);
            }
            if(s) for(int r = 0; r < 15; r++)
                for(int b = 0; b < 15; b++)
                    if((lin_pencil[r] >> (31 - b)) & 1) gint_vram[DWIDTH * (FR_Y + y + 4 + r) + FR_X + at_right(362) + b] = OS_WHITE;
        }
        if(sel == 3 && ed < 0) dsubimage(FR_X + at_right(289), FR_Y + 144, &img_dist_execute, 0, 24, 92, 24, DIMAGE_NONE);
        else dsubimage(FR_X + at_right(289), FR_Y + 144, &img_eq_execute, 0, 0, 90, 24, DIMAGE_NONE);
        os_status(&img_calc_status);
        os_tabs(&img_gt_tabs_func);
        dupdate();
        int k = key_wait();
        if(ed >= 0) {
            if(k == K_EXE || k == K_OK) {
                char a[128];
                double d;
                m2_to_ascii(e, a, sizeof a);
                if(!m2_empty(e) && !ev_value(a, &d)) { popup_message("Syntax ERROR", NULL, NULL); continue; }
                if(!m2_empty(e)) v[ed] = d;
                m2_free(e); e = NULL; ed = -1;
                sel++;
                continue;
            }
            if(k == K_BACK) { m2_free(e); e = NULL; ed = -1; continue; }
            if(k == K_AC) { m2_free(e); e = m2_new(NULL, 0, false); c = (cursor_t){ e, 0 }; continue; }
            if(k == K_LEFT) m2_left(&c);
            else if(k == K_RIGHT) m2_right(&c);
            else if(k == K_DEL) m2_delete(&c);
            else keypad_type(&c, k);
            continue;
        }
        if(k == K_UP) sel = (sel + 3) % 4;
        if(k == K_DOWN) sel = (sel + 1) % 4;
        if(k == K_BACK || k == K_HOME) return false;
        if(sel == 3 && (k == K_OK || k == K_EXE)) return true;
        if(sel < 3) {
            if(k == K_OK) { e = m2_new(NULL, 0, false); c = (cursor_t){ e, 0 }; ed = sel; continue; }
            if(k == K_EXE) { sel++; continue; }
            expr_t *ne = m2_new(NULL, 0, false);
            cursor_t nc = { ne, 0 };
            if(keypad_type(&nc, k)) { e = ne; c = nc; ed = sel; }
            else m2_free(ne);
        }
    }
}

/* Tools > Linear Equation (templates) on row f (a new row when f is the empty one) */
static void linear_equation(int f)
{
    double v[3] = { 0, 0, 0 };
    int tpl = gt_lin_kind(f, v);
    if(!tpl) {
        tpl = lin_pick();
        if(!tpl) return;
        v[0] = v[1] = v[2] = 0;
    }
    if(f < 0 || f >= NFUNC) return;
    int colour = f < gt_nfn ? gt_fn[f].colour : (uint8_t)GT_CYCLE[f % NCOL];
    if(!lin_entry(tpl, v, colour)) return;
    char form[160], co[128], a[3][32];
    for(int j = 0; j < 3; j++) snprintf(a[j], sizeof a[j], "%.12g", v[j]);
    snprintf(co, sizeof co, "%d,%s,%s,%s", tpl, a[0], a[1], a[2]);
    int type = GT_Y;
    if(tpl == 1 && v[1] != 0) snprintf(form, sizeof form, "(-(%s)x-(%s))/(%s)", a[0], a[2], a[1]);
    else if(tpl == 1) { type = GT_X; snprintf(form, sizeof form, "-(%s)/(%s)", a[2], a[0]); }
    else snprintf(form, sizeof form, "(%s)(x-(%s))+(%s)", a[0], a[1], a[2]);
    while(gt_nfn <= f) {             /* the row is new */
        func_t *n = &gt_fn[gt_nfn];
        *n = (func_t){ m2_new(NULL, 0, false), NULL, true, 0, 0, (uint8_t)GT_CYCLE[gt_nfn % NCOL], GT_Y };
        gt_nfn++;
    }
    func_t *g = &gt_fn[f];
    m2_free(g->e);
    if(g->e2) m2_free(g->e2);
    g->e = m2_new(NULL, 0, false);
    cursor_t c1 = { g->e, 0 };
    m2_insert_string(&c1, form);
    g->e2 = m2_new(NULL, 0, false);
    cursor_t c2 = { g->e2, 0 };
    m2_insert_string(&c2, co);
    g->type = type;
    g->rel = 0;
    g->on = true;
    fn_save();
}

static bool gt_shift;          /* GT5: SHIFT pressed where it types nothing */
os_next_t gt_run(void)
{
    popup_whole_frame = true;
    key_wait_release();
    fn_load();
    fnmem_rows = gt_rows;                   /* GT4 */
    gt_table_reload();
    if(fsel > frows() + 1) fsel = 0;
    while(1) {
        fnmem_forget();                     /* GT4: a row may have changed */
        fnmem_stack_hit = false;
        gt_dim_hit = false;
        gt_graph_keep(gt_tab == 1);
        if(gt_tab == 0) gt_draw_functions(NULL, -1);
        else if(gt_tab == 1) gt_graph_screen();
        else gt_draw_table();
        if(gt_tab == 1 && fnmem_stack_hit) {         /* GT4: y1 inside itself: the OS's popup over what was drawn, then the Function tab (measured) */
            fnmem_stack_hit = false;
            popup_message("Stack ERROR", NULL, gt_draw_bare);
            gt_graph_keep(false);
            gt_tab = 0;
            fsel = ftop = 0;
            continue;
        }
        if(gt_tab == 1 && gt_dim_hit) {     /* APPS1: {1,2,3}x+{1,2}: the same, the cursor where it was (measured) */
            gt_dim_hit = false;
            popup_message("Dimension ERROR", NULL, gt_draw_bare);
            gt_graph_keep(false);
            gt_tab = 0;
            continue;
        }
        dupdate();
        int k;
        if(gt_pan_quick) {
            /* EZ2: a held arrow's quick frame: nothing within GT_QUIET_MS (the repeats come
               every 50 ms) means it was let go, and the exact frame is drawn */
            k = key_wait_timeout(GT_QUIET_MS);
            gt_pan_quick = false;
            if(k < 0) continue;
        }
        else k = key_wait();
        if(k == K_HOME) { gt_paste_clear(); gt_graph_keep(false); fn_save(); fnmem_rows = NULL; return GO_HOME; }
        /* GT5 (CG100+): SHIFT SETTINGS swaps Degree and Radian on every tab: the
           status bar at once, the graph redrawn (a Trig window becomes the new
           unit's), the table worked out again. (SHIFT on a row starts typing
           there: the row's own line handles it, see keypad_type) */
        bool shift_was = gt_shift;          /* KEYS1: SHIFT . on the Graph tab */
        {
            bool was = gt_shift;
            gt_shift = k == K_SHIFT && !was && !(gt_tab == 0 && fsel >= 0 && fsel < frows());
            if(k == K_SETTINGS && os_extras && (was || keypad_mod() == 1 /* MOD_SHIFT */)) {
                if(keypad_mod() == 1) keypad_type(NULL, K_SHIFT);     /* (a table line's SHIFT is used up) */
                gt_shift = false;
                gt_angle_toggle();
                if(gt_tab == 2) gt_table_ready();
                continue;
            }
        }
        if(k == K_NEXTTAB || k == K_PREVTAB || k == K_BACK) gt_paste_clear();     /* KEYS1: the tab is left */
        if(k == K_NEXTTAB || k == K_PREVTAB) {
            int from_tab = gt_tab;
            gt_tab = (gt_tab + (k == K_NEXTTAB ? 1 : 2)) % 3;
            gt_points_mode = 0;
            bool was_full = gt_graph_full;      /* GT4: the graph behind Invalid Graph Type */
            gt_graph_full = false;
            gt_nmark = 0;
            gt_sketch_clear();
            /* INP2 (measured): BACK on the View Window goes back to the tab it came from */
            if(gt_tab == 1 && gt_show_vwin) {
                /* (measured: over the tab it came from) */
                if(!gt_view_window(from_tab == 2 ? gt_draw_table : gt_behind_func, true)) { gt_tab = from_tab; continue; }
            }
            else if(gt_tab == 1 && k == K_NEXTTAB) gt_range_check();
            if(gt_tab == 2 && gt_table_invalid()) {       /* GT4 (measured: over the tab it came from, then the Function tab) */
                gt_graph_full = was_full;
                popup_message("Invalid Graph Type", gt_table_invalid_why(), k == K_NEXTTAB ? gt_graph_screen : gt_behind_func);
                gt_graph_full = false;
                gt_tab = 0;
                continue;
            }
            if(gt_tab == 2) gt_table_ready();
            gt_split_pts = 0; gt_split_graph_on = false;       /* GT4: nothing drawn in the half window at first (measured) */
            continue;
        }
        if(gt_tab == 2 && gt_set.with_table && gt_split_graph_on) {     /* GT4: the graph window is active */
            if(k == K_TOOLS) gt_split_tools();
            continue;
        }
        if(gt_tab == 2) {
            if(k == K_TOOLS) gt_tab = gt_table_tools();
            else if(k == K_SETTINGS) gt_setup_menu(gt_draw_table);
            else if(k == K_BACK) gt_tab = 0;
            else gt_table_key(k);
            continue;
        }
        if(gt_tab == 0 && k == K_TOOLS) {
            int r = gt_func_tools(fsel, gt_behind_func);
            if(r == 1 && fsel >= 0 && fsel < gt_nfn) fn_delete(fsel);
            if(r == 2) delete_all();
            if(r >= 10 && r < 17) built_in(fsel, r - 10);
            if(r == 20 && fsel >= 0 && fsel < frows()) linear_equation(fsel);      /* GT4 */
            if(xq_home) { m2_free(xq_draw_e); xq_draw_e = NULL; xq_home = false; gt_graph_keep(false); fn_save(); fnmem_rows = NULL; return GO_HOME; }     /* HOMES4 */
            if(xq_draw_e) {
                /* PFIX2: Inverse / Composite > Draw: the answer in a new y= row, then the graph */
                if(gt_nfn < NFUNC) {
                    int i = gt_nfn++;
                    gt_fn[i] = (func_t){ .e = xq_draw_e, .e2 = NULL, .on = true, .type = GT_Y, .rel = 0, .colour = GT_CYCLE[i % NCOL] };
                    fsel = i;
                    fn_save();
                    gt_tab = 1; gt_points_mode = 0; gt_graph_full = false; gt_nmark = 0; gt_sketch_clear();
                    if(!gt_show_vwin) gt_range_check();
                }
                else m2_free(xq_draw_e);
                xq_draw_e = NULL;
            }
            continue;
        }
        /* DEL and AC on the list ask first (measured) */
        if(gt_tab == 0 && k != K_SHIFT && k != K_ALPHA
           && (k == K_UP || k == K_DOWN || k == K_OK || k == K_EXE || k == K_LEFT || k == K_RIGHT
               || k == K_TOOLS || k == K_BACK || k == K_SETTINGS || k == K_VARIABLE || k == K_CATALOG
               || k == K_FORMAT || k == K_PGUP || k == K_PGDOWN || k == K_DEL || k == K_AC
               || fsel < 0 || fsel >= frows()))
            keypad_mod_clear();             /* KEYS1: a key that types nothing takes SHIFT/ALPHA off */
        if(gt_tab == 0 && k == K_DEL) {
            if(fsel >= 0 && fsel < gt_nfn && confirm("Delete Formula?")) fn_delete(fsel);
            continue;
        }
        if(gt_tab == 0 && k == K_AC) { delete_all(); continue; }
        if(gt_tab == 0 && k == K_VARIABLE) {
            if(fsel >= 0 && fsel < frows()) edit_row(fsel, K_VARIABLE);
            else {          /* the header and the buttons: nowhere to put it */
                fn_save();
                expr_t *e = m2_new(NULL, 0, false);
                cursor_t c = { e, 0 };
                variables(&c, gt_behind_func);
                m2_free(e);
            }
            continue;
        }
        if(gt_tab == 0 && k == K_CATALOG) {
            if(fsel >= 0 && fsel < frows()) edit_row(fsel, K_CATALOG);
            else {
                expr_t *e = m2_new(NULL, 0, false);
                cursor_t c = { e, 0 };
                catalog(&c, gt_behind_func);
                m2_free(e);
            }
            continue;
        }
        if(gt_tab == 0 && k == K_SETTINGS) { gt_setup_menu(gt_behind_func); continue; }
        if(gt_tab == 0) {
            int rows = frows();
            if(k == K_DOWN) fsel = fsel >= rows + 1 ? -1 : fsel + 1;
            if(k == K_UP) fsel = fsel <= -1 ? rows + 1 : fsel - 1;
            if(fsel == rows && (k == K_OK || k == K_EXE)) { gt_tab = 1; gt_points_mode = 0; gt_graph_full = false; gt_nmark = 0; gt_sketch_clear(); if(!gt_show_vwin) gt_range_check(); continue; }
            if(fsel == rows + 1 && (k == K_OK || k == K_EXE) && gt_table_invalid()) { popup_message("Invalid Graph Type", gt_table_invalid_why(), gt_behind_func); continue; }   /* GT4 */
            if(fsel == rows + 1 && (k == K_OK || k == K_EXE)) { gt_tab = 2; gt_table_ready(); gt_trow = gt_ttop = gt_tcol = 0; continue; }
            if(fsel == -1 && (k == K_OK || k == K_EXE)) { setup(); continue; }
            if(fsel < 0 || fsel >= rows) continue;
            /* KEYS1 (measured): SHIFT or ALPHA on a row shows its indicator and the row stays
               selected; the next key starts the row with its shifted function */
            if(k == K_SHIFT || k == K_ALPHA) { keypad_type(NULL, k); continue; }
            if((k == K_OK || k == K_EXE) && gt_lin_kind(fsel, NULL)) { linear_equation(fsel); continue; }    /* GT4 (measured: OK opens the values) */
            if(k == K_OK || k == K_EXE || k == K_RIGHT || k == K_LEFT) edit_row(fsel, k == K_LEFT ? -1 : -2);   /* manual: l, r or E; INP2 (measured): LEFT at the end, RIGHT and OK at the start */
            else if(k != K_UP && k != K_DOWN && k != K_TOOLS && k != K_BACK
                    && k != K_SETTINGS && k != K_VARIABLE && k != K_CATALOG && k != K_FORMAT
                    && k != K_PGUP && k != K_PGDOWN)
                edit_row(fsel, k);
        }
        else if(k == K_BACK) { gt_tab = gt_points_mode ? 2 : 0; gt_points_mode = 0; }
        else if(k == K_TOOLS) {
            graph_tools();
            gt_graph_full = true;
            if(xq_home) { xq_home = false; gt_graph_keep(false); fn_save(); fnmem_rows = NULL; return GO_HOME; }     /* HOMES4 */
        }
        else if(k == K_SETTINGS) {
            gt_setup_t was = gt_set;
            int angle = ev_angle;
            bool der = gt_derivative, vwin = gt_show_vwin;
            gt_setup_menu(gt_behind_graph);
            gt_graph_full = true;
            /* a setting changed: the graph is dropped (measured) */
            if(memcmp(&was, &gt_set, sizeof was) || angle != ev_angle || der != gt_derivative
               || vwin != gt_show_vwin) gt_tab = 0;
        }
        else if(k == K_DOT && shift_was) {     /* KEYS1: PASTE: the clipboard's function drawn too */
            gt_paste_graph(clip_get());
            gt_graph_full = true;
        }
        else if(k != K_SHIFT && k != K_ALPHA) gt_graph_key(k);
    }
}



//--- UX2 (CG100+): an Equation row's exact solutions ------------------------------------

void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */

/* Tools > Solve on an Equation row: in x alone, its solutions (solve(, then
   trigsolve( over one turn); with Y in it, Y made the subject. The answer and
   the method lines are shown in the Working viewer under the equation. */
void gt_eq_solve(int f, void (*under)(void))
{
    char *a = malloc(600);
    if(!a) return;
    char *cmd = a + 256;
    m2_to_ascii(gt_fn[f].e, a, 256);
    bool has_y = strchr(a, 'Y') != NULL;
    expr_t *res = m2_new(NULL, 0, false);
    int code = EV_SYNTAX;
    snprintf(cmd, 340, has_y ? "solve(%s,Y)" : "solve(%s)", a);
    bool ok = cas_line(cmd, res, &code) && !code;
    if(!ok && !has_y) {
        m2_clear(res);
        snprintf(cmd, 340, "trigsolve(%s)", a);
        code = EV_SYNTAX;
        ok = cas_line(cmd, res, &code) && !code;
    }
    free(a);
    if(!ok) {
        m2_free(res);
        popup_message("Cannot solve this", "equation exactly.", under);
        return;
    }
    cursor_t c = { res, 0 };
    m2_insert_string(&c, has_y ? "Y=" : "\x90=");
    int n = cas_work_nrows;
    expr_t **rows = malloc((n + 1) * sizeof *rows);
    if(rows) {
        rows[0] = res;
        for(int i = 0; i < n; i++) rows[i + 1] = cas_work_rows[i];
        working_view(gt_fn[f].e, rows, n + 1);
        free(rows);
    }
    for(int i = 0; i < n; i++) m2_free(cas_work_rows[i]);
    free(cas_work_rows);
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    m2_free(res);
}
