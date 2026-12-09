/* CG100+: Graph&Table's menus: SETTINGS (the 21-row Setup list and its
   lists) and the Function tab's Tools (Select, Change Symbol, Line Style,
   Line Color, Built-In Function, Linear Equation (templates), Delete).

   Measured on OS 02.20 (scrape: Graph&Table/survey, survey2: tab0 settings and tools):
   the same 21 rows on all three tabs; every list opens on its first row
   with a check on the current choice; BACK goes back to the list it came
   from. */
#include "gt.h"
#include "x_eqx.h"

gt_setup_t gt_set = { .grid = 2, .axes = 2, .coord = true, .label = true, .showeq = true,
                      .plot = 4, .numbers = true };

//--- drawing on a popup (x, y in the popup's coordinates) -----------------------------

static void pop_px(int x, int y, uint16_t c)
{
    x = at_mid_x(x); y = at_mid_y(y);
    if(x >= 0 && x < FR_W && y >= 0 && y < FR_H) gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

static void pop_bits(int x, int y, uint32_t const *r, int h, int w, uint16_t c)
{
    for(int j = 0; j < h; j++)
        for(int i = 0; i < w; i++)
            if((r[j] >> (31 - i)) & 1) pop_px(x + i, y + j, c);
}

static void pop_swatch(int x, int y, uint16_t fill, uint16_t edge)
{
    popup_swatch(at_mid_x(x), at_mid_y(y), fill, edge);
}

static void pop_text(int x, int y, uint16_t c, char const *s)
{
    os_text(FR_X + at_mid_x(x), FR_Y + at_mid_y(y), OSF_MENU, c, s);
}

/* Badges F-K (rows 16-21), cut from the OS */
static uint32_t const badge_fk[6][22] = {
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x0700e0, 0x0700e0, 0x0f3ff0, 0x0f3ff0, 0x1f3ff8, 0x1f01f8, 0x1f01f8, 0x1f3ff8, 0x0f3ff0, 0x0f3ff0, 0x073fe0, 0x073fe0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x07c1e0, 0x0780e0, 0x0f1cf0, 0x0f3ff0, 0x1f3ff8, 0x1f30f8, 0x1f30f8, 0x1f3cf8, 0x0f3cf0, 0x0f1cf0, 0x0780e0, 0x07c1e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x073ce0, 0x073ce0, 0x0f3cf0, 0x0f3cf0, 0x1f3cf8, 0x1f00f8, 0x1f00f8, 0x1f3cf8, 0x0f3cf0, 0x0f3cf0, 0x073ce0, 0x073ce0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x0781e0, 0x0781e0, 0x0fe7f0, 0x0fe7f0, 0x1fe7f8, 0x1fe7f8, 0x1fe7f8, 0x1fe7f8, 0x0fe7f0, 0x0fe7f0, 0x0781e0, 0x0781e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x07f9e0, 0x07f9e0, 0x0ff9f0, 0x0ff9f0, 0x1ff9f8, 0x1ff9f8, 0x1ff9f8, 0x1ff9f8, 0x0ff9f0, 0x0f31f0, 0x0703e0, 0x0787e0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 },
    { 0x000000, 0x000000, 0x003c00, 0x00ff00, 0x03ffc0, 0x073ce0, 0x0738e0, 0x0f39f0, 0x0f31f0, 0x1f23f8, 0x1f07f8, 0x1f03f8, 0x1f11f8, 0x0f39f0, 0x0f38f0, 0x073ce0, 0x073ce0, 0x03ffc0, 0x00ff00, 0x003c00, 0x000000, 0x000000 } };

static void badge_at(int x, int y, int k, bool sel)
{
    if(k < 15 || k >= 21) return;
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool on = (badge_fk[k - 15][r] >> (23 - i)) & 1;
            if(sel) on = !on;
            if(on) pop_px(x + i, y + r, OS_BLACK);
            else if(sel) pop_px(x + i, y + r, OS_WHITE);
        }
}

/* The line pictures (Line Style, Sketch Line): the stroke inside a 28 x 17
   box, at (4, 3). 0 Normal, 1 Thick, 2 Broken, 3 Dot, 4 Thin. */
static uint32_t const stroke_art[5][11] = {
    { 0x00000, 0x00060, 0x000c0, 0x00180, 0x00300, 0x00600, 0x00c00, 0x01800, 0x03000, 0x06000, 0x00000 },
    { 0x00000, 0x00060, 0x000e0, 0x001c0, 0x00380, 0x00700, 0x00e00, 0x01c00, 0x03800, 0x03000, 0x00000 },
    { 0x00000, 0x00060, 0x00000, 0x00180, 0x00000, 0x00600, 0x00000, 0x01800, 0x00000, 0x06000, 0x00000 },
    { 0x00000, 0x00000, 0x000c0, 0x000c0, 0x00000, 0x00600, 0x00600, 0x00000, 0x03000, 0x03000, 0x00000 },
    { 0x00000, 0x00020, 0x00040, 0x00080, 0x00100, 0x00200, 0x00400, 0x00800, 0x01000, 0x02000, 0x00000 } };

static void stroke_box(int x, int y, int k, bool sel)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    pop_swatch(x, y, sel ? OS_BLACK : OS_WHITE, fg);
    for(int j = 0; j < 11; j++)
        for(int i = 0; i < 20; i++)
            if((stroke_art[k][j] >> (19 - i)) & 1) pop_px(x + 4 + i, y + 3 + j, fg);
}

static uint32_t const frac_art[16] = { 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000, 0x3ffe0000,
    0x3ffe0000, 0x00000000, 0xffff8000, 0xffff8000, 0x00000000, 0x3ffe0000, 0x3ffe0000, 0x30060000,
    0x30060000, 0x3ffe0000, 0x3ffe0000 };
static uint32_t const mixed_art[16] = { 0x000fff80, 0x000fff80, 0x000c0180, 0x000c0180, 0x000fff80,
    0xff8fff80, 0xff800000, 0xffbfffe0, 0xffbfffe0, 0xff800000, 0xff8fff80, 0x000fff80, 0x000c0180,
    0x000c0180, 0x000fff80, 0x000fff80 };

//--- the lists -------------------------------------------------------------------------

/* What popup_art draws on the rows of the list on show */
static char const *const *art_syms;     /* Change Symbol's signs */
static uint8_t const *art_strokes;      /* a stroke picture per row (Line Style, Sketch Line) */
static char const *const *art_names;
static int art_kind;                    /* 0 none, 1 Settings, 2 strokes, 3 fractions, 4 FORMAT, 5 Tools */
static int tools_fn;

static void rows_art(int i, int y, bool sel)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    switch(art_kind) {
    case 1:
        badge_at(40, y - 2, i, sel);
        if(i == 11) pop_swatch(296, y, popup_colours[gt_set.plot], fg);
        if(i == 12) stroke_box(296, y, gt_set.sketch, sel);
        break;
    case 2:
        stroke_box(85, y, art_strokes[i], sel);
        pop_text(119, y, fg, art_names[i]);
        break;
    case 3:
        pop_bits(86, y + 1, i ? mixed_art : frac_art, 16, i ? 27 : 17, fg);
        break;
    case 4:
        if(i) break;
        pop_bits(86, y + 1, frac_art, 16, 17, fg);
        pop_text(104, y, fg, "\xe6\x4f");     /* pi, root, <-> */
        pop_text(115, y, fg, "\x86");
        pop_text(130, y, fg, "\xe6\x94");
        pop_text(150, y, fg, "Decimal");
        break;
    case 6:             /* (measured: the signs 4 px right of a label's place) */
        pop_text(89, y, fg, art_syms[i]);
        break;
    case 5:
        if(i == 1) {      /* (measured: 4 px left of the other values' edge) */
            char const *t = gt_rel_text[gt_fn[tools_fn].rel];
            pop_text(318 - os_text_width(OSF_MENU, t), y, fg, t);
        }
        if(i == 2) stroke_box(296, y, gt_fn[tools_fn].style, sel);
        if(i == 3) pop_swatch(296, y, popup_colours[gt_fn[tools_fn].colour], fg);
        break;
    }
}

static int menu(int kind, char const *title, popitem_t const *it, int n, int sel, void (*under)(void))
{
    art_kind = kind;
    popup_art = kind ? rows_art : NULL;
    int r = popup_list(title, it, n, sel, under);
    popup_art = NULL;
    return r;
}

/* A list of n choices with a check on cur; opens on its first row. */
static int choose(char const *title, char const *const *labels, int n, int cur, void (*under)(void))
{
    popitem_t o[8];
    for(int i = 0; i < n; i++)
        o[i] = (popitem_t){ labels[i], NULL, POP_CHECK_ANY | (i == cur ? POP_CHECK : 0) };
    return menu(0, title, o, n, 0, under);
}

/* The same with a stroke picture before each name */
static int choose_stroke(char const *title, uint8_t const *strokes, char const *const *names, int cur,
                         void (*under)(void))
{
    popitem_t o[5];
    for(int i = 0; i < 5; i++) o[i] = (popitem_t){ "", NULL, POP_CHECK_ANY | (i == cur ? POP_CHECK : 0) };
    art_strokes = strokes;
    art_names = names;
    return menu(2, title, o, 5, 0, under);
}

/* (Recursion's Tools: the same line pictures) */
void gt_stroke_box(int x, int y, int k, bool sel) { stroke_box(x, y, k, sel); }
int gt_stroke_list(char const *t, uint8_t const *st, char const *const *names, int cur, void (*u)(void)) { return choose_stroke(t, st, names, cur, u); }

static char const *const colour_labels[7] = { "\x03" "0Black", "\x03" "1Blue", "\x03" "2Red",
    "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };

/* SETTINGS: the Setup list (Angle .. FORMAT Key). Angle, Show V-Win
   Settings, Ineq Region Type, Derivative and the list choices are kept; the
   number-format rows show their lists. */
void gt_setup_menu(void (*under)(void))
{
    static char const *const angles[3] = { "Degree", "Radian", "Gradian" };
    static char const *const regions[2] = { "Intersection", "Union" };
    static char const *const grids[3] = { "On", "Off", "Line" };
    static char const *const axes[3] = { "On", "Off", "Scale" };
    static char const *const draws[2] = { "Connect", "Plot" };
    static char const *const cplx[3] = { "Real", "a+b\x7f\x50", "r\x7f\x54\xe6\x47" };
    static char const *const backs[2] = { "None", "Open" };
    static int const angle_code[3] = { ANGLE_DEG, ANGLE_RAD, ANGLE_GRA };
    gt_setup_t *s = &gt_set;
    int sel = 0;
    while(1) {
        int ai = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_GRA ? 2 : 1;
#define TOG(on) NULL, (on) ? POP_TOGGLE_ON : POP_TOGGLE_OFF
        popitem_t const items[21] = {
            { "Angle", angles[ai], POP_CHEVRON },
            { "Table with Graph", TOG(s->with_table) },
            { "Show V-Win Settings", TOG(gt_show_vwin) },
            { "Ineq Region Type", regions[!s->intersect], POP_CHEVRON },
            { "Derivative", TOG(gt_derivative) },
            { "Coord", TOG(s->coord) },
            { "Grid", grids[s->grid], POP_CHEVRON },
            { "Axes", axes[s->axes], POP_CHEVRON },
            { "Label", TOG(s->label) },
            { "Show Equation", TOG(s->showeq) },
            { "Graph Simultaneously", TOG(s->simul) },
            { "Plot/Line Color", NULL, POP_CHEVRON },
            { "Sketch Line", NULL, POP_CHEVRON },
            { "Draw Type", draws[s->plot_type], POP_CHEVRON },
            { "Complex Mode", cplx[s->complex], POP_CHEVRON },
            { "Display", "Norm1", POP_CHEVRON },
            { "Fraction Result", "\x01", POP_CHEVRON },
            { "Background", backs[s->back], POP_CHEVRON },
            { "\xa9" "10\xe6\xe9 Key", "\xe6\xf4\xe6\xf5\xe6\xe8", POP_CHEVRON },
            { "Show Option Numbers", TOG(s->numbers) },
            { "FORMAT Key", "Toggle", POP_CHEVRON },
        };
#undef TOG
        sel = menu(1, "Settings", items, 21, sel, under);
        if(sel < 0) return;
        int c;
        switch(sel) {
        case 0:
            c = choose("Settings > Angle", angles, 3, ai, under);
            if(c >= 0) ev_angle = angle_code[c];
            break;
        case 1: s->with_table = !s->with_table; break;
        case 2: gt_show_vwin = !gt_show_vwin; break;
        case 3:
            c = choose("Settings > Ineq Region Type", regions, 2, !s->intersect, under);
            if(c >= 0) s->intersect = c == 0;
            break;
        case 4: gt_derivative = !gt_derivative; break;
        case 5: s->coord = !s->coord; break;
        case 6:
            c = choose("Settings > Grid", grids, 3, s->grid, under);
            if(c >= 0) s->grid = c;
            break;
        case 7:
            c = choose("Settings > Axes", axes, 3, s->axes, under);
            if(c >= 0) s->axes = c;
            break;
        case 8: s->label = !s->label; break;
        case 9: s->showeq = !s->showeq; break;
        case 10: s->simul = !s->simul; break;
        case 11:
            c = choose("Settings > Plot/Line Color", colour_labels, 7, s->plot, under);
            if(c >= 0) s->plot = c;
            break;
        case 12: {
            static uint8_t const st[5] = { 0, 1, 2, 3, 4 };
            static char const *const names[5] = { "Normal", "Thick", "Broken", "Dot", "Thin" };
            c = choose_stroke("Settings > Sketch Line", st, names, s->sketch, under);
            if(c >= 0) s->sketch = c;
            break;
        }
        case 13:
            c = choose("Settings > Draw Type", draws, 2, s->plot_type, under);
            if(c >= 0) s->plot_type = c;
            break;
        case 14:
            c = choose("Settings > Complex Mode", cplx, 3, s->complex, under);
            if(c >= 0) s->complex = c;
            break;
        case 15: {
            popitem_t const o[4] = {
                { "Fix", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Sci", NULL, POP_CHEVRON | POP_CHECK_ANY },
                { "Norm", "Norm1", POP_CHEVRON | POP_CHECK_ANY | POP_CHECK },
                { "Engineer Symbol", NULL, s->eng ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
            };
            c = menu(0, "Settings > Display", o, 4, 0, under);
            if(c == 3) s->eng = !s->eng;
            break;
        }
        case 16: {
            popitem_t o[2] = { { "", NULL, POP_CHECK_ANY | POP_CHECK }, { "", NULL, POP_CHECK_ANY } };
            menu(3, "Settings > Fraction Result", o, 2, 0, under);
            break;
        }
        case 17:
            c = choose("Settings > Background", backs, 2, s->back, under);
            if(c >= 0) s->back = c;
            break;
        case 18: {
            static char const *const o[3] = { "\xa9" "10\xe6\xe8 (Power)",
                "\xe6\xfb\xb5 (Sci Notation)", "\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)" };
            choose("Settings > \xa9" "10\xe6\xe9 Key", o, 3, 2, under);
            break;
        }
        case 19: s->numbers = !s->numbers; break;
        case 20: {
            static char const *const o[2] = { "", "Format Menu" };
            art_kind = 4;
            popitem_t it[2] = { { o[0], NULL, POP_CHECK_ANY | POP_CHECK }, { o[1], NULL, POP_CHECK_ANY } };
            menu(4, "Settings > FORMAT Key", it, 2, 0, under);
            break;
        }
        }
    }
}

//--- the Function tab's Tools ---------------------------------------------------------

/* The relation signs, as Change Symbol lists them */
char const *const gt_rel_text[5] = { "=", ">", "<", "\x12", "\x10" };

/* The Built-In Functions (Tools > Built-In Function) */
#define Y_ "\xE6\xF0="
static char const *const builtins[7] = { Y_ "A\x90+B", Y_ "A(\x90-B)^2+C", Y_ "A\x90^2+B\x90+C",
    Y_ "A\x90^3+B\x90^2+C\x90+D", Y_ "Asin(B\x90+C)", Y_ "Acos(B\x90+C)", Y_ "Atan(B\x90+C)" };

/* Tools on the Function tab. f: the row the cursor is on (a defined function
   when f < gt_nfn). Returns what to do: 0 nothing, 1 Delete Formula, 2
   Delete All, 10 + n Built-In Function n, 20 Linear Equation (templates). */
static int func_tools(int f, void (*under)(void));
/* APPS1: while the Tools popup is open the list behind it keeps the look it had (measured: Select
   flips the switch, the row's box changes when the popup closes) */
int gt_select_held = -1;
bool gt_select_was;
int gt_func_tools(int f, void (*under)(void))
{
    gt_select_held = f >= 0 && f < gt_nfn ? f : -1;
    if(gt_select_held >= 0) gt_select_was = gt_fn[f].on;
    int r = func_tools(f, under);
    gt_select_held = -1;
    return r;
}

static int func_tools(int f, void (*under)(void))
{
    static popitem_t const dl[2] = { { "Delete Formula", NULL, 0 }, { "Delete All", NULL, 0 } };
    bool on_fn = f >= 0 && f < gt_nfn;
    int sel = 0;
    while(1) {
        int t;
        if(on_fn) {
            func_t *g = &gt_fn[f];
            tools_fn = f;
            popitem_t tl[10] = { { "Select", NULL, g->on ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
                { "Change Symbol", NULL, POP_CHEVRON }, { "Line Style", NULL, POP_CHEVRON },
                { "Line Color", NULL, POP_CHEVRON }, { "Built-In Function", NULL, POP_CHEVRON },
                { "Linear Equation (templates)", NULL, 0 }, { "Delete", NULL, POP_CHEVRON },
                { "Solve", NULL, 0 } };          /* CG100+: on an Equation row */
            /* HOMES4 (CG100+ extras): Transformation on a y= row, Cartesian / Area / dy/dx on a Param row */
            int n = os_extras && g->type == GT_EQ ? 8 : 7;
            if(os_extras && g->type == GT_Y) {
                tl[n++] = (popitem_t){ "Transformation", NULL, 0 };
                tl[n++] = (popitem_t){ "Inverse", NULL, 0 };         /* PFIX2 */
                tl[n++] = (popitem_t){ "Composite", NULL, 0 };
            }
            if(os_extras && g->type == GT_PARAM) {
                tl[n++] = (popitem_t){ "Cartesian", NULL, 0 };
                tl[n++] = (popitem_t){ "Area", NULL, 0 };
                tl[n++] = (popitem_t){ "dy/dx", NULL, 0 };
            }
            t = sel = menu(5, "Tools", tl, n, sel, under);
            if(t == 7 && g->type == GT_EQ) { gt_eq_solve(f, under); return 0; }
            if(t >= 7 && g->type == GT_Y) { xq_home = xq_gt(t == 7 ? 0 : t == 8 ? 5 : 6, f, under); return 0; }
            if(t >= 7 && g->type == GT_PARAM) { xq_home = xq_gt(2 + t - 7, f, under); return 0; }
        }
        else {
            static popitem_t const tl[3] = { { "Built-In Function", NULL, POP_CHEVRON },
                { "Linear Equation (templates)", NULL, 0 }, { "Delete", NULL, POP_CHEVRON } };
            t = sel = menu(0, "Tools", tl, 3, sel, under);
            if(t >= 0) t += 4;
        }
        if(t < 0) return 0;
        func_t *g = &gt_fn[on_fn ? f : 0];
        int c;
        switch(t) {
        case 0: g->on = !g->on; continue;      /* APPS1: the popup stays, its switch flipped (measured) */
        case 1:
            {
                popitem_t o[5];
                for(int i = 0; i < 5; i++) o[i] = (popitem_t){ "", NULL, POP_CHECK_ANY | (i == g->rel ? POP_CHECK : 0) };
                art_syms = gt_rel_text;
                c = menu(6, "Tools > Change Symbol", o, 5, 0, under);
            }
            if(c < 0) continue;
            g->rel = c;
            continue;
        case 2: {
            static uint8_t const st[5] = { 0, 1, 2, 4, 3 };
            static char const *const names[5] = { "Normal", "Thick", "Broken", "Thin", "Dot" };
            int cur = 0;
            for(int i = 0; i < 5; i++) if(st[i] == g->style) cur = i;
            c = choose_stroke("Tools > Line Style", st, names, cur, under);
            if(c < 0) continue;
            g->style = st[c];
            continue;
        }
        case 3:
            c = choose("Tools > Line Color", colour_labels, 7, g->colour, under);
            if(c < 0) continue;
            g->colour = c;
            continue;
        case 4: {
            popitem_t o[7];
            for(int i = 0; i < 7; i++) o[i] = (popitem_t){ builtins[i], NULL, 0 };
            c = menu(0, "Tools > Built-In Function", o, 7, 0, under);
            if(c < 0) continue;
            return 10 + c;
        }
        case 5: return 20;
        case 6:
            c = menu(0, "Tools > Delete", dl, 2, 0, under);
            if(c < 0) continue;
            return 1 + c;
        }
    }
}
