/* CG100+: the Settings popup every app shares, and the saved settings
   (CG100P.CFG). Items, options, defaults and order are Casio's (manual
   "Settings Menu Details"; each app's list read off the OS 02.20 frames).

   One table holds every item; an app passes the items it shows. Values are
   one array (set_v), shared by the apps as on the real OS. */
#include "os.h"
#include "eval.h"
#include "settings.h"
#include "numfmt.h"
#include "osfont.h"
#include "badges.h"
#include "theme.h"
#include <stddef.h>
#include <string.h>
#ifdef M2_HOST
#include <stdlib.h>
#include <stdio.h>
#endif

/* The factory settings: every value not named here is 0 */
#define FACTORY { [SI_ANGLE] = 0, [SI_DISPLAY] = SD_NORM1, [SI_PIRT] = 1, [SI_X10] = 2, [SI_OPTNUM] = 1, \
    [SI_VWIN] = 1, [SI_INEQ] = 1, [SI_COORD] = 1, [SI_GRID] = 2, [SI_AXES] = 2, [SI_LABEL] = 1, \
    [SI_SHOWEQ] = 1, [SI_PLOTCOL] = 4, [SI_SUBNAME] = 1, [SI_AUTOCALC] = 1, [SI_PAYMENT] = 1, \
    [SI_ANIM] = 1, [SI_SPEED] = 1, [SI_3DAXES] = 1, [SI_BOX] = 1, [SI_3DLABEL] = 1, \
    [SI_ANGLEUNIT] = 1, [SI_LENUNIT] = 8, [SI_GEO_GRID] = 1, [SI_GEO_AXES] = 1, [SI_POWERMODE] = 1, [SI_LOWER] = 1, \
    [SI_OFFANIM] = 1 }
uint8_t set_v[SI_COUNT] = FACTORY;
static uint8_t const factory[SI_COUNT] = FACTORY;
int32_t set_gridspace = 100;

//--- The items -----------------------------------------------------------------------

enum { T_TOG, T_LIST, T_DISP, T_FRAC, T_X10, T_FMT, T_COL, T_SKETCH, T_VALUE, T_THEME };
/* opts: the options, '\n' between them; "Long=Short" when the main list
   shows a shorter name */
typedef struct { char const *label; char const *opts; uint8_t type; } sdef_t;

#define X10_LABEL "\xa9" "10\xe6\xe9 Key"
static sdef_t const defs[SI_COUNT] = {
    [SI_ANGLE]      = { "Angle", "Degree\nRadian\nGradian", T_LIST },
    [SI_COMPLEX]    = { "Complex Mode", "Real\na+b\x7f\x50\nr\x7f\x54\xe6\x47", T_LIST },
    [SI_DISPLAY]    = { "Display", NULL, T_DISP },
    [SI_FRAC]       = { "Fraction Result", NULL, T_FRAC },
    [SI_SIMPLIFY]   = { "Simplify", "Auto\nManual", T_LIST },
    [SI_PIRT]       = { "\x86 \xe6\x4f Result", NULL, T_TOG },
    [SI_X10]        = { X10_LABEL, NULL, T_X10 },
    [SI_OPTNUM]     = { "Show Option Numbers", NULL, T_TOG },
    [SI_FMTKEY]     = { "FORMAT Key", NULL, T_FMT },
    [SI_BIGINT]     = { "Unlimited Integers", NULL, T_TOG },
    [SI_REASONS]    = { "Error Reasons", NULL, T_TOG },
    [SI_EXACTLOG]   = { "Exact ln and e", NULL, T_TOG },
    [SI_TABLEGRAPH] = { "Table with Graph", NULL, T_TOG },
    [SI_VWIN]       = { "Show V-Win Settings", NULL, T_TOG },
    [SI_INEQ]       = { "Ineq Region Type", "Intersection\nUnion", T_LIST },
    [SI_DERIV]      = { "Derivative", NULL, T_TOG },
    [SI_COORD]      = { "Coord", NULL, T_TOG },
    [SI_GRID]       = { "Grid", "On\nOff\nLine", T_LIST },
    [SI_AXES]       = { "Axes", "On\nOff\nScale", T_LIST },
    [SI_LABEL]      = { "Label", NULL, T_TOG },
    [SI_SHOWEQ]     = { "Show Equation", NULL, T_TOG },
    [SI_SIMUL]      = { "Graph Simultaneously", NULL, T_TOG },
    [SI_PLOTCOL]    = { "Plot/Line Color", NULL, T_COL },
    [SI_SKETCH]     = { "Sketch Line", NULL, T_SKETCH },
    [SI_DRAWTYPE]   = { "Draw Type", "Connect\nPlot", T_LIST },
    [SI_BACKGROUND] = { "Background", "None\nOpen", T_LIST },
    [SI_VIEWWIN]    = { "View Window", "Auto\nManual", T_LIST },
    [SI_Q1Q3]       = { "Q1Q3 Type", "Standard\nOnData", T_LIST },
    [SI_SUBNAME]    = { "Sub Name", NULL, T_TOG },
    [SI_LISTFILE]   = { "List File", "File1\nFile2\nFile3\nFile4\nFile5\nFile6", T_LIST },
    [SI_SIGMA]      = { "\xe5\x51" "Display", NULL, T_TOG },
    [SI_AUTOCALC]   = { "Auto Recalculation", NULL, T_TOG },
    [SI_EDITBOX]    = { "Edit Box Shows", "Formula\nValue", T_LIST },
    [SI_CURSOR]     = { "Cursor Moves", "Down\nRight", T_LIST },
    [SI_PAYMENT]    = { "Payment Point", "Beginning\nEnd", T_LIST },
    [SI_DAYS]       = { "Number of Days/Year", "365\n360", T_LIST },
    [SI_INTEREST]   = { "Interest Paid", "Annually=Annual\nSemi-annually=Semi", T_LIST },
    [SI_MAXSCALE]   = { "Maximum Scale", NULL, T_TOG },
    [SI_ANIM]       = { "Animation", NULL, T_TOG },
    [SI_LOOP]       = { "Looping", NULL, T_TOG },
    [SI_LOCUS]      = { "Locus", NULL, T_TOG },
    [SI_SPEED]      = { "Processing Speed", "High\nNormal=Norm", T_LIST },
    [SI_3DAXES]     = { "3D Axes", NULL, T_TOG },
    [SI_BOX]        = { "Box", NULL, T_TOG },
    [SI_3DLABEL]    = { "3D Label", NULL, T_TOG },
    [SI_GEO_ANGLE]  = { "Angle", "Degree\nRadian", T_LIST },
    [SI_ANGLEUNIT]  = { "Angle Unit", NULL, T_TOG },
    [SI_LENUNIT]    = { "Length Unit", "mm\ncm\nm\nkm\nin\nft\nyd\nmile\nOff", T_LIST },
    [SI_GEO_GRID]   = { "Grid", "On\nOff\nLine", T_LIST },
    [SI_GRIDSPACE]  = { "Grid Space", NULL, T_VALUE },
    [SI_GEO_AXES]   = { "Axes", "On\nOff\nScale", T_LIST },
    [SI_ENG]        = { "Engineer Symbol", NULL, T_TOG },
    [SI_THEME]      = { "Theme", NULL, T_THEME },
    [SI_BOOTSTART]  = { "Start in CG100+", NULL, T_TOG },
    [SI_POWERMODE]  = { "Power Mode", "Battery Saver\nNormal\nFast", T_LIST },
    [SI_LOWER]      = { "Lowercase Letters", NULL, T_TOG },
    [SI_OFFANIM]    = { "Power-off Animation", NULL, T_TOG },
    [SI_CSVSEP]     = { "Separator", "Comma\nSemi-Colon", T_LIST },
    [SI_CSVDEC]     = { "Decimal Separator", "Period\nComma", T_LIST },
    [SI_CSVSUB]     = { "Import Sub Name", NULL, T_TOG },
    [SI_CAPTURE]    = { "Capture Format", "Memory\nBitmap", T_LIST },
    [SI_LEVEL]      = { "Level", "Student\nAdvanced", T_LIST },
};

/* Each app's list, Casio's order (OS 02.20 frames) */
#define G_TAIL SI_COMPLEX, SI_DISPLAY, SI_FRAC, SI_BACKGROUND, SI_X10, SI_OPTNUM, SI_FMTKEY
/* SET2: Calculate's list is Casio's own; CG100+'s rows that followed it (Lowercase Letters, Unlimited
   Integers, Error Reasons, Exact ln and e) are in System > CG100+ with the rest of CG100+'s settings */
static uint8_t const l_calc[] = { SI_ANGLE, SI_COMPLEX, SI_DISPLAY, SI_FRAC, SI_SIMPLIFY, SI_PIRT,
    SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_eq[] = { SI_ANGLE, SI_COMPLEX, SI_DISPLAY, SI_FRAC, SI_PIRT, SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_dist[] = { SI_ANGLE, SI_GRID, SI_AXES, SI_LABEL, SI_DISPLAY, SI_FRAC, SI_BACKGROUND,
    SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_stat[] = { SI_ANGLE, SI_VIEWWIN, SI_Q1Q3, SI_SUBNAME, SI_LISTFILE, SI_COORD, SI_GRID,
    SI_AXES, SI_LABEL, SI_SHOWEQ, SI_PLOTCOL, SI_SKETCH, G_TAIL };
static uint8_t const l_gt[] = { SI_ANGLE, SI_TABLEGRAPH, SI_VWIN, SI_INEQ, SI_DERIV, SI_COORD, SI_GRID, SI_AXES,
    SI_LABEL, SI_SHOWEQ, SI_SIMUL, SI_PLOTCOL, SI_SKETCH, SI_DRAWTYPE, G_TAIL };
static uint8_t const l_numineq[] = { SI_ANGLE, SI_DISPLAY, SI_FRAC, SI_PIRT, SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_recur[] = { SI_SIGMA, SI_ANGLE, SI_TABLEGRAPH, SI_VWIN, SI_COORD, SI_GRID, SI_AXES,
    SI_SHOWEQ, SI_SIMUL, SI_PLOTCOL, SI_SKETCH, SI_DRAWTYPE, G_TAIL };
static uint8_t const l_conic[] = { SI_ANGLE, SI_VWIN, SI_DERIV, SI_COORD, SI_GRID, SI_AXES, SI_LABEL, SI_SHOWEQ,
    SI_PLOTCOL, SI_SKETCH, SI_DRAWTYPE, SI_COMPLEX, SI_DISPLAY, SI_BACKGROUND, SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_3d[] = { SI_ANGLE, SI_VWIN, SI_3DAXES, SI_BOX, SI_3DLABEL, SI_PLOTCOL, SI_COMPLEX,
    SI_DISPLAY, SI_FRAC, SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_dyna[] = { SI_LOOP, SI_LOCUS, SI_SPEED, SI_ANGLE, SI_VWIN, SI_GRID, SI_AXES, SI_LABEL,
    SI_SHOWEQ, SI_PLOTCOL, SI_DRAWTYPE, SI_COMPLEX, SI_BACKGROUND, SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_sheet[] = { SI_AUTOCALC, SI_EDITBOX, SI_CURSOR, SI_ANGLE, SI_VIEWWIN, SI_Q1Q3, SI_COORD,
    SI_GRID, SI_AXES, SI_LABEL, SI_SHOWEQ, SI_PLOTCOL, SI_SKETCH, G_TAIL };
static uint8_t const l_fin[] = { SI_PAYMENT, SI_DAYS, SI_INTEREST, SI_LABEL, SI_DISPLAY, SI_BACKGROUND,
    SI_X10, SI_OPTNUM, SI_FMTKEY };
static uint8_t const l_geom[] = { SI_GEO_ANGLE, SI_ANGLEUNIT, SI_LENUNIT, SI_GEO_GRID, SI_GRIDSPACE,
    SI_GEO_AXES, SI_X10, SI_OPTNUM };
static uint8_t const l_probsim[] = { SI_MAXSCALE, SI_ANIM, SI_OPTNUM, SI_FMTKEY };

static struct { uint8_t const *items; uint8_t n; } const lists[SA_APPS] = {
#define L(a) { a, sizeof a }
    L(l_calc), L(l_eq), L(l_dist), L(l_stat), L(l_gt), L(l_numineq), L(l_recur), L(l_conic),
    L(l_3d), L(l_dyna), L(l_sheet), L(l_fin), L(l_geom), L(l_probsim),
#undef L
};

uint8_t const *settings_items(int app, int *n)
{
    *n = lists[app].n;
    return lists[app].items;
}

/* Option k of an option string: its long name (popup) or short (value) */
static int option(char const *opts, int k, bool shrt, char *out, int size)
{
    int i = 0;
    char const *s = opts;
    while(i < k && *s) { if(*s++ == '\n') i++; }
    char const *e = s;
    while(*e && *e != '\n') e++;
    char const *eq = memchr(s, '=', e - s);
    if(eq) { if(shrt) s = eq + 1; else e = eq; }
    int len = (int)(e - s) < size - 1 ? (int)(e - s) : size - 1;
    memcpy(out, s, len);
    out[len] = 0;
    return len;
}

static int count_opts(int item)
{
    switch(defs[item].type) {
    case T_TOG:    return 2;
    case T_DISP:   return SD_NORM2 + 1;
    case T_FRAC:   return 2;
    case T_X10:    return 3;
    case T_FMT:    return 2;
    case T_COL:    return POPUP_COLOURS;
    case T_SKETCH: return 5;
    case T_VALUE:  return 256;
    case T_THEME:  return theme_count;
    }
    int n = 1;
    for(char const *s = defs[item].opts; *s; s++) n += *s == '\n';
    return n;
}

//--- Values and CG100P.CFG --------------------------------------------------------

/* ev_angle / ev_complex are the evaluator's: keep them and the array the same */
static void pull(void)
{
    set_v[SI_ANGLE] = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_GRA ? 2 : 1;
    set_v[SI_COMPLEX] = ev_complex <= 2 ? ev_complex : 0;
}

static void push(void)
{
    static uint8_t const code[3] = { ANGLE_DEG, ANGLE_RAD, ANGLE_GRA };
    ev_angle = code[set_v[SI_ANGLE] % 3];
    ev_complex = set_v[SI_COMPLEX];
    m2_lower = set_v[SI_LOWER] == 1;    /* EZ3 */
}

/* Settings survive restarts. Version 1 (magic "CG13"): count says how many
   values the file has, so items added at the end of SI_* keep old files good.
   Version 0 ("CG12", 12 bytes) is still read. A damaged file is ignored. */
#define CFG_VALUES 80
_Static_assert(SI_COUNT <= CFG_VALUES, "CG100P.CFG is full");
typedef struct { uint32_t magic; uint8_t angle, bigint, format_menu, complex, full, reasons, backlight, exactlog; } cfg0_t;
typedef struct {
    uint32_t magic;
    uint8_t version, count, full, backlight;
    int32_t gridspace;
    uint8_t v[CFG_VALUES];
    uint32_t sum;
} cfg_t;
#define CFG0_MAGIC 0x43473132u      /* "CG12" */
#define CFG_MAGIC  0x43473133u      /* "CG13" */
#define CFG_VERSION 1

static uint32_t checksum(cfg_t const *c)
{
    uint32_t s = 0x5a;
    uint8_t const *b = (uint8_t const *)c;
    for(unsigned i = 0; i < offsetof(cfg_t, sum); i++) s = s * 31 + b[i];
    return s;
}

void calc_save_settings(void)
{
    pull();
    cfg_t c;
    memset(&c, 0, sizeof c);
    c.magic = CFG_MAGIC;
    c.version = CFG_VERSION;
    c.count = SI_COUNT;
    c.full = os_full_screen;
    c.backlight = (uint8_t)os_backlight;
    c.gridspace = set_gridspace;
    memcpy(c.v, set_v, SI_COUNT);
    c.sum = checksum(&c);
    /* the OS call drops a USB link that is open; open it again after */
    bool usb = cg_remote_connected();
    if(usb) cg_remote_stop();
    file_write("CG100P.CFG", &c, sizeof c);
    if(usb) cg_remote_start();
}

/* BOOT1: "Start in CG100+" (System > Power Properties). The loader (cu-loader)
   cannot read CG100P.CFG's format, so the setting is also a small file of its
   own in the storage root: present = On. 32 bytes: "CUSTART1", then the
   add-in's file name (NUL-padded), which the loader starts at power-on unless
   the calculator is in Exam Mode. Any doubt there (no file, a bad magic, a
   name it cannot find) is a normal start: Casio's HOME. */
#define START_FILE "CUSTART.BIN"
void settings_start_sync(void)
{
    static char const flag[32] = "CUSTART1" "CGOS.g3a";
    bool on = set_v[SI_BOOTSTART] == 1 && os_extras;
    char got[33];
    int n = file_read(START_FILE, got, sizeof got);
    if(on == (n == 32 && !memcmp(got, flag, 32))) return;
    bool usb = cg_remote_connected();
    if(usb) cg_remote_stop();
    if(on) file_write(START_FILE, flag, sizeof flag);
    else file_delete(START_FILE);
    if(usb) cg_remote_start();
}

/* CLK1: Power Mode (System > Battery Settings) sets lib's clock (clock.h). With
   CG100+'s extras off it is the plain OS: Normal, the clock never touched. */
void settings_power_apply(void)
{
    cg_clock_mode(os_extras ? set_v[SI_POWERMODE] : CG_CLOCK_NORMAL);
}

/* GT5 (CG100+): SHIFT SETTINGS in Calculate and Graph&Table swaps Degree and
   Radian (Gradian goes to Degree) and keeps it, as the Settings menu does */
void settings_angle_toggle(void)
{
    ev_angle = ev_angle == ANGLE_DEG ? ANGLE_RAD : ANGLE_DEG;
    calc_save_settings();
}

extern uint8_t settings_default_angle, settings_default_lower;
void settings_reset_setup(void)
{
    for(int a = 0; a < SA_APPS; a++)
        for(int i = 0; i < lists[a].n; i++) {
            int it = lists[a].items[i];
            set_v[it] = factory[it];
        }
    set_v[SI_ANGLE] = settings_default_angle;
    set_v[SI_LOWER] = settings_default_lower;
    /* SET2: these were Calculate's rows, so Reset > Settings resets them as before */
    set_v[SI_BIGINT] = factory[SI_BIGINT];
    set_v[SI_REASONS] = factory[SI_REASONS];
    set_v[SI_EXACTLOG] = factory[SI_EXACTLOG];
    set_v[SI_FMTKEY] = factory[SI_FMTKEY];
    set_v[SI_ENG] = factory[SI_ENG];
    set_v[SI_CSVSEP] = set_v[SI_CSVDEC] = set_v[SI_CSVSUB] = 0;
    set_gridspace = 100;
    push();
    calc_save_settings();
}

uint8_t settings_default_angle = 0;    /* GT5: Degree for a fresh CG100+ (the simulator's SIM_RAD: Radian) */
uint8_t settings_default_lower = 1;    /* EZ3: Lowercase Letters On for a fresh CG100+ (the simulator's SIM_LOWER=0: Off) */

void calc_load_settings(void)
{
    memcpy(set_v, factory, SI_COUNT);
    set_v[SI_ANGLE] = settings_default_angle;
    set_v[SI_LOWER] = settings_default_lower;
    set_gridspace = 100;
    push();
    union { cfg0_t old; cfg_t c; } u;
    int got = file_read("CG100P.CFG", &u, sizeof u);
    if(got == (int)sizeof(cfg0_t) && u.old.magic == CFG0_MAGIC) {
        cfg0_t c = u.old;
        ev_angle = c.angle <= ANGLE_GRA ? c.angle : ANGLE_RAD;
        set_bigint = c.bigint == 1;
        set_reasons = c.reasons == 1;
        set_format_menu = c.format_menu == 1;
        ev_complex = c.complex <= 2 ? c.complex : 0;
        os_full_screen = c.full == 1;
        os_backlight = c.backlight <= 34 ? c.backlight : 0;
        set_exactlog = c.exactlog == 1;
        pull();
        theme_set(0);
        return;
    }
    cfg_t *c = &u.c;
    theme_set(0);                   /* THEME1: Light until a file says otherwise */
    if(got != (int)sizeof(cfg_t) || c->magic != CFG_MAGIC || c->version != CFG_VERSION
       || c->count > SI_COUNT || c->sum != checksum(c) || c->full > 1 || c->backlight > 34
       || c->gridspace < 1 || c->gridspace > 100000)
        return;                     /* corrupt or foreign: factory settings */
    for(int i = 0; i < c->count; i++)
        if(c->v[i] >= count_opts(i)) return;
    memcpy(set_v, c->v, c->count);
    set_gridspace = c->gridspace;
    os_full_screen = c->full;
    os_backlight = c->backlight;
    push();
    theme_set(set_v[SI_THEME]);     /* THEME1: a file from before themes has no value: Light */
}

//--- Drawing ----------------------------------------------------------------------

/* popup coordinates (the OS's, centred on the panel) */
static void ppx(int x, int y, uint16_t c)
{
    if((unsigned)(OS_X + x) < DWIDTH && (unsigned)(OS_Y + y) < DHEIGHT)
        gint_vram[DWIDTH * (OS_Y + y) + OS_X + x] = c;
}
static void pbits(int x, int y, uint32_t const *rows, int h, int w, uint16_t c)
{
    for(int r = 0; r < h; r++)
        for(int i = 0; i < w; i++)
            if((rows[r] >> (31 - i)) & 1) ppx(x + i, y + r, c);
}
static void ptext(int x, int y, uint16_t c, char const *s)
{
    os_text(OS_X + x, OS_Y + y, OSF_MENU, c, s);
}

/* Fraction Result pictures: d/c and a b/c */
/* Sketch Line: the stroke inside its box, at (4, 3) of the 28 x 17 box */
/* Badges F to K (past popup.c's 1-9, 0, A-E), as Statistics measured them */

static void stroke_box(int x, int y, int k, bool sel)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    popup_swatch(x + FR_DR / 2, y + FR_DB / 2, sel ? OS_BLACK : OS_WHITE, fg);
    for(int j = 0; j < 11; j++)
        for(int i = 0; i < 20; i++)
            if((stroke_art[k][j] >> (19 - i)) & 1) ppx(x + 4 + i, y + 3 + j, fg);
}

static void badge_fk_at(int x, int y, int k, bool sel)
{
    if(k < 15 || k >= 21) return;
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool on = (badge_fk[k - 15][r] >> (23 - i)) & 1;
            if(sel) on = !on;
            if(on) ppx(x + i, y + r, OS_BLACK);
            else if(sel) ppx(x + i, y + r, OS_WHITE);
        }
}

/* What popup_art draws: the pictures a label cannot hold */
static uint8_t const *art_items;     /* main list: the item on each row */
static int art_sub = -1;             /* a sub list: its item */

static void art(int i, int y, bool sel)
{
    uint16_t fg = sel ? OS_WHITE : OS_BLACK;
    if(i >= 15) badge_fk_at(40, y - 2, i, sel);
    if(art_items) {
        int it = art_items[i];
        if(it == SI_PLOTCOL) popup_swatch(296 + FR_DR / 2, y + FR_DB / 2, popup_colours[set_v[it] % POPUP_COLOURS], fg);
        if(it == SI_SKETCH) stroke_box(296, y, set_v[it] % 5, sel);
        if(it == SI_FRAC && set_v[it]) pbits(294, y + 1, mixed_art, 16, 27, fg);
        return;
    }
    switch(art_sub) {
    case SI_FRAC:
        pbits(86, y + 1, i ? mixed_art : frac_icon_bits, 16, i ? 27 : 17, fg);
        break;
    case SI_FMTKEY:
        if(i) break;
        pbits(86, y + 1, frac_icon_bits, 16, 17, fg);
        ptext(104, y, fg, "\xe6\x4f");     /* pi, root, <-> */
        ptext(115, y, fg, "\x86");
        ptext(130, y, fg, "\xe6\x94");
        ptext(150, y, fg, "Decimal");
        break;
    case SI_SKETCH: {
        static char const *const names[5] = { "Normal", "Thick", "Broken", "Dot", "Thin" };
        stroke_box(85, y, i, sel);
        ptext(119, y, fg, names[i]);
        break;
    }
    }
}

/* popup_list with our art; the title drawn by art() on the cut panel. top
   (EZ1): the list's scroll, kept from one showing to the next (NULL: from the top) */
static int list(char const *title, popitem_t const *items, int n, int sel, int *top, void (*behind)(void))
{
    void (*saved)(int, int, bool) = popup_art;
    popup_art = art;
    int t0 = 0;
    int r = popup_list_top(title, items, n, sel, top ? top : &t0, behind);
    popup_art = saved;
    return r;
}

static char const *const colour_labels[POPUP_COLOURS] = { "\x03" "0Black", "\x03" "1Blue", "\x03" "2Red",
    "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };
static char const *const x10_opts[3] = { "\xa9" "10\xe6\xe8 (Power)", "\xe6\xfb\xb5 (Sci Notation)",
    "\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)" };
static char const *const x10_vals[3] = { "\xa9" "10\xe6\xe8", "\xe6\xfb\xb5", "\xe6\xf4\xe6\xf5\xe6\xe8" };

/* A choice list for item it: a check on the value; opens on the first row.
   Returns the option picked or -1 */
static int choose(int it, void (*behind)(void))
{
    char title[48], names[10][24];
    popitem_t o[10];
    int n = count_opts(it), cur = set_v[it];
    if(n > 10) n = 10;
    for(int k = 0; k < n; k++) {
        o[k].value = NULL;
        o[k].flags = POP_CHECK_ANY | (k == cur ? POP_CHECK : 0);
        switch(defs[it].type) {
        case T_LIST: option(defs[it].opts, k, false, names[k], 24); o[k].label = names[k]; break;
        case T_X10:  o[k].label = x10_opts[k]; break;
        case T_FMT:  o[k].label = k ? "Format Menu" : ""; break;
        case T_COL:  o[k].label = colour_labels[k]; break;
        default:     o[k].label = ""; break;
        }
    }
    strcpy(title, "Settings > ");
    strcat(title, defs[it].label);
    art_items = NULL;
    art_sub = it;
    int r = list(title, o, n, 0, NULL, behind);
    art_sub = -1;
    return r;
}

/* "Norm1", "Fix3", "Norm1/E" with Engineer Symbol */
static void display_name(char *out)
{
    nf_mode_name(set_display, out);
    if(set_v[SI_ENG]) strcat(out, "/E");
}

/* Settings > Display: Fix, Sci, Norm (each a list of its own) and Engineer Symbol */
static void display_menu(void (*behind)(void))
{
#define E1 "\xa9" "10\xe5\xca"
    static char const *const fix[10] = { "Fix0: 0.", "Fix1: 0.1", "Fix2: 0.12", "Fix3: 0.123",
        "Fix4: 0.1234", "Fix5: 0.12345", "Fix6: 0.123456", "Fix7: 0.1234567",
        "Fix8: 0.12345678", "Fix9: 0.123456789" };
    static char const *const sci[10] = { "Sci1: 1" E1, "Sci2: 1.2" E1, "Sci3: 1.23" E1,
        "Sci4: 1.234" E1, "Sci5: 1.2345" E1, "Sci6: 1.23456" E1, "Sci7: 1.234567" E1,
        "Sci8: 1.2345678" E1, "Sci9: 1.23456789" E1, "Sci10: 1.234567890" E1 };
#undef E1
    static char const *const norm[2] = { "Norm1: 1.23\xa9" "10\xe5\xcc\xe5\xc3", "Norm2: 0.00123" };
    static char const *const titles[3] = { "Settings > Display > Fix", "Settings > Display > Sci",
        "Settings > Display > Norm" };
    int sel = 0;
    while(1) {
        int d = set_v[SI_DISPLAY], kind = d < SD_SCI ? 0 : d < SD_NORM1 ? 1 : 2;
        char name[12];
        display_name(name);
        popitem_t o[4] = {
            { "Fix", NULL, POP_CHEVRON | POP_CHECK_ANY },
            { "Sci", NULL, POP_CHEVRON | POP_CHECK_ANY },
            { "Norm", NULL, POP_CHEVRON | POP_CHECK_ANY },
            { "Engineer Symbol", NULL, set_v[SI_ENG] ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
        };
        o[kind].flags |= POP_CHECK;
        o[kind].value = name;
        art_items = NULL;
        sel = list("Settings > Display", o, 4, sel, NULL, behind);
        if(sel < 0) return;
        if(sel == 3) { set_v[SI_ENG] = !set_v[SI_ENG]; continue; }
        int n = sel == 2 ? 2 : 10, base = sel == 0 ? SD_FIX : sel == 1 ? SD_SCI : SD_NORM1;
        char const *const *labels = sel == 0 ? fix : sel == 1 ? sci : norm;
        popitem_t f[10];
        for(int i = 0; i < n; i++) {
            f[i].label = labels[i];
            f[i].value = NULL;
            f[i].flags = POP_CHECK_ANY | (d == base + i ? POP_CHECK : 0);
        }
        int c = list(titles[sel], f, n, 0, NULL, behind);
        if(c >= 0) set_v[SI_DISPLAY] = (uint8_t)(base + c);
    }
}

void settings_apply(void) { push(); }

void settings_run(uint8_t const *items, int n, void (*behind)(void))
{
    settings_run_at(items, n, 0, behind);
}

void settings_run_at(uint8_t const *items, int n, int sel0, void (*behind)(void))
{
    pull();
    uint8_t before[SI_COUNT];
    memcpy(before, set_v, SI_COUNT);
    int32_t gs = set_gridspace;
    char vals[24][12];
    popitem_t row[24];
    uint8_t shown[24];
    /* (SET2: no app's list has CG100+'s rows now: they are in System > CG100+) */
    if(n > 24) n = 24;
    memcpy(shown, items, n);
    items = shown;
    bool whole = popup_whole_frame;
    popup_whole_frame = true;     /* measured: every Settings popup has the whole frame */
    int sel = sel0 >= 0 && sel0 < n ? sel0 : 0, top = 0;   /* EZ1: the rows stay where they are while values change */
    while(1) {
        for(int i = 0; i < n; i++) {
            int it = items[i], v = set_v[it];
            row[i].label = defs[it].label;
            row[i].value = NULL;
            row[i].flags = POP_CHEVRON;
            switch(defs[it].type) {
            case T_TOG:  row[i].flags = v ? POP_TOGGLE_ON : POP_TOGGLE_OFF; break;
            case T_LIST: option(defs[it].opts, v, true, vals[i], 12); row[i].value = vals[i]; break;
            case T_DISP: display_name(vals[i]); row[i].value = vals[i]; break;
            case T_FRAC: row[i].value = v ? NULL : "\x01"; break;
            case T_X10:  row[i].value = x10_vals[v % 3]; break;
            case T_FMT:  row[i].value = v ? "Menu" : "Toggle"; break;
            case T_VALUE: {
                /* Grid Space, in hundredths: "1", "0.5", "12.25" */
                char *p = vals[i];
                int32_t g = set_gridspace, w = g / 100, f = g % 100;
                char tmp[12]; int k = 0;
                do { tmp[k++] = (char)('0' + w % 10); w /= 10; } while(w);
                while(k) *p++ = tmp[--k];
                if(f) { *p++ = '.'; *p++ = (char)('0' + f / 10); if(f % 10) *p++ = (char)('0' + f % 10); }
                *p = 0;
                row[i].value = vals[i];
                row[i].flags = POP_VALUE;
                break;
            }
            default: break;
            }
        }
        art_items = items;
        art_sub = -1;
        sel = list("Settings", row, n, sel, &top, behind);
        art_items = NULL;
        if(sel < 0) break;
        int it = items[sel], t = defs[it].type;
        if(t == T_TOG) { set_v[it] = !set_v[it]; push(); continue; }    /* EZ3: push: the screen behind shows it at once */
        if(t == T_VALUE) continue;           /* Grid Space: typing it is not done yet */
        if(t == T_DISP) { display_menu(behind); continue; }
        int c = choose(it, behind);
        if(c >= 0) set_v[it] = (uint8_t)c;
        push();
    }
    push();
    popup_whole_frame = whole;
    if(memcmp(before, set_v, SI_COUNT) || gs != set_gridspace) calc_save_settings();
}

void settings_menu(void (*draw_behind)(void))
{
#ifdef M2_HOST
    /* tests/settingstest.py: any app's list (SA_*) from Calculate */
    char const *a = getenv("SIM_SETTINGS");
    if(a) {
        int n, app = atoi(a);
        uint8_t const *items = settings_items(app >= 0 && app < SA_APPS ? app : 0, &n);
        settings_run(items, n, draw_behind);
        return;
    }
#endif
    settings_run(l_calc, sizeof l_calc, draw_behind);
}

//--- SET2: every setting by name, for the search ------------------------------------

os_next_t sys_open(int page, int row);       /* sysapp.c */

/* the app whose list a setting is opened in: Calculate first (the values are shared), then
   the graph apps, then the rest; and what search says it is in. Only the apps CG100+ has built:
   a setting of Spreadsheet, Financial, Geometry ... would change nothing, so search leaves it out */
static uint8_t const app_order[] = { SA_CALC, SA_GT, SA_STAT, SA_RECUR, SA_DIST, SA_EQUATION, SA_NUMINEQ };
static char const *const app_where[SA_APPS] = { "Calculate Settings", "Equation Settings", "Distribution Settings",
    "Statistics Settings", "Graph&Table Settings", "Num Ineq Settings", "Recursion Settings", "Conic Graphs Settings",
    "3D Graph Settings", "Dyna Graph Settings", "Spreadsheet Settings", "Financial Settings", "Geometry Settings",
    "Prob Sim Settings" };
/* the words a student may type for a setting besides its name */
static struct { uint8_t item; char const *keys; } const app_keys[] = {
    { SI_ANGLE, "degree degrees radian radians gradian gradians deg rad unit units" },
    { SI_GEO_ANGLE, "degree degrees radian radians deg rad" },
    { SI_COMPLEX, "complex imaginary polar" },
    { SI_DISPLAY, "fix sci norm decimal places significant figures sf dp digits rounding round" },
    { SI_FRAC, "mixed improper fraction fractions" },
    { SI_SIMPLIFY, "cancel fraction fractions" },
    { SI_PIRT, "pi root roots surd surds" },
    { SI_X10, "ten times exponent standard form" },
    { SI_OPTNUM, "option numbers badges" },
    { SI_FMTKEY, "format" },
    { SI_COORD, "coordinates" },
    { SI_DERIV, "gradient dydx" },
    { SI_SHOWEQ, "equation" },
    { SI_PLOTCOL, "colour color colours colors" },
    { SI_SKETCH, "line thickness thick thin" },
    { SI_VWIN, "view window" },
    { SI_DRAWTYPE, "connect plot dots" },
    { SI_SIGMA, "sigma sum" },
    { SI_LENUNIT, "units length" },
};

/* System's rows (Casio's) and CG100+'s */
enum { W_APP, W_SYS, W_CG };
typedef struct { char const *label, *where, *keys; uint8_t kind, a, b; } srow_t;
static srow_t const sys_rows[] = {
    { "Backlight Level", "Display Settings", "brightness bright brighter dim dimmer screen", W_SYS, SP_BACKLIGHT, 0 },
    { "Auto Power Off", "Power Properties", "sleep turn switch off minutes timeout", W_SYS, SP_POWER, 0 },
    { "Backlight", "Power Properties", "dims dim dimming timeout seconds", W_SYS, SP_POWER, 1 },
    { "Battery Settings", "System", "battery batteries alkaline nimh rechargeable type", W_SYS, SP_BATTERY, 0 },
    { "Separator", "CSV Format", "csv comma semicolon", W_SYS, SP_CSV, 0 },
    { "Decimal Separator", "CSV Format", "csv comma period point", W_SYS, SP_CSV, 1 },
    { "Import Sub Name", "CSV Format", "csv", W_SYS, SP_CSV, 2 },
    { "Capture Format", "System", "screenshot screen capture bitmap bmp", W_SYS, SP_CAPTURE, 0 },
    { "Language", "System", "english", W_SYS, SP_LANGUAGE, 0 },
    { "Country", "System", "uk region", W_SYS, SP_COUNTRY, 0 },
    { "User Name", "System", "name owner organization", W_SYS, SP_USER, 0 },
    { "Reset", "System", "factory default defaults clear restore", W_SYS, SP_RESET, 0 },
    /* CG100+'s own: System > CG100+ (sysapp.c) */
    { "CG100+", "System", "cg plus", W_CG, SP_CG, SI_COUNT },
    { "Level", "System > CG100+", "student advanced university research tube", W_CG, SP_CG, SI_LEVEL },
    { "Theme", "System > CG100+", "themes colour colours color colors dark light look appearance", W_CG, SP_CG, SI_THEME },
    { "Full Screen", "System > CG100+", "fullscreen border bigger frame", W_CG, SP_CG, CG_FULL },
    { "Power-off Animation", "System > CG100+", "power off poweroff animation crt screen shutdown boot", W_CG, SP_CG, SI_OFFANIM },
    { "Power Mode", "System > CG100+", "speed fast faster slow slower battery saver clock performance", W_CG, SP_CG, SI_POWERMODE },
    { "Start in CG100+", "System > CG100+", "startup autostart launch boot", W_CG, SP_CG, SI_BOOTSTART },
    { "Lowercase Letters", "System > CG100+", "small capital capitals uppercase case alpha", W_CG, SP_CG, SI_LOWER },
    { "Exact ln and e", "System > CG100+", "log logs logarithm logarithms", W_CG, SP_CG, SI_EXACTLOG },
    { "Unlimited Integers", "System > CG100+", "big large integer digits long whole numbers", W_CG, SP_CG, SI_BIGINT },
    { "Error Reasons", "System > CG100+", "error errors reason why math", W_CG, SP_CG, SI_REASONS },
};
#define NSYS (int)(sizeof sys_rows / sizeof *sys_rows)
#define NAPP_MAX 72
static struct { uint8_t item, app, row; } app_rows[NAPP_MAX];
static int napp = -1;

static void search_rows(void)
{
    if(napp >= 0) return;
    napp = 0;
    bool seen[SI_COUNT] = { false };
    for(unsigned o = 0; o < sizeof app_order; o++) {
        int a = app_order[o];
        for(int i = 0; i < lists[a].n && napp < NAPP_MAX; i++) {
            int it = lists[a].items[i];
            if(seen[it]) continue;
            seen[it] = true;
            app_rows[napp].item = (uint8_t)it;
            app_rows[napp].app = (uint8_t)a;
            app_rows[napp].row = (uint8_t)i;
            napp++;
        }
    }
}

int settings_search_count(void)
{
    search_rows();
#ifdef M2_HOST
    {   /* tests/set2test.py: SIM_SETLIST=1: every setting search can list, once (its index, name, where) */
        static bool listed;
        if(getenv("SIM_SETLIST") && !listed) {
            listed = true;
            for(int i = 0; i < napp + NSYS; i++)
                fprintf(stderr, "SETROW %d|%s|%s|%d\n", i, i < napp ? defs[app_rows[i].item].label : sys_rows[i - napp].label,
                    i < napp ? app_where[app_rows[i].app] : sys_rows[i - napp].where, i < napp ? app_rows[i].row : -1);
        }
    }
#endif
    return os_extras ? napp + NSYS : 0;     /* (the plain OS has no search) */
}
char const *settings_search_label(int i)
{
    search_rows();
    return i < napp ? defs[app_rows[i].item].label : sys_rows[i - napp].label;
}
char const *settings_search_where(int i)
{
    search_rows();
    return i < napp ? app_where[app_rows[i].app] : sys_rows[i - napp].where;
}
char const *settings_search_keys(int i)
{
    search_rows();
    if(i >= napp) return sys_rows[i - napp].keys;
    for(unsigned k = 0; k < sizeof app_keys / sizeof *app_keys; k++)
        if(app_keys[k].item == app_rows[i].item) return app_keys[k].keys;
    return "";
}
bool settings_search_open(int i, void (*behind)(void))
{
    search_rows();
    if(i < napp) {
        int a = app_rows[i].app;
        settings_run_at(lists[a].items, lists[a].n, app_rows[i].row, behind);
        return false;
    }
    srow_t const *r = &sys_rows[i - napp];
    return sys_open(r->a, r->b) == GO_HOME;
}

//--- The status bar ---------------------------------------------------------------

/* Calculate's status bar pictures say "Rad Norm1", the d/c icon and "Real"
   (angle: three pictures). The other modes are written over them; os_status
   calls this after each status bar it draws. (Equation uses the same
   pictures and gets the same words.) */
extern bopti_image_t img_calc_status, img_calc_status_deg, img_calc_status_gra;

/* Fraction Result a b/c: the icon's rows 4-16, from x 166 (measured) */
static uint32_t const status_mixed[13] = { 0x0007ff00, 0x00040100, 0x00040100, 0x00040100, 0xff87ff00,
    0xff800000, 0xffbfffe0, 0xff800000, 0xff87ff00, 0x00040100, 0x00040100, 0x00040100, 0x0007ff00 };

static void status_clear(int x0, int x1)
{
    drect(FR_X + x0, FR_Y + 2, FR_X + x1, FR_Y + 20, OS_BLACK);
}

/* The status bar's lettering (12 rows from y 5), cut from OS 02.20 screens:
   I is the italic i, < the angle sign, T t the two parts of theta */
static char const sf_chars[] = "0123456789NormFixSc/Ea+bI<Tt";
static uint8_t const sf_width[] = { 7, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 5, 8, 7, 4, 6, 7, 6, 5, 7, 6, 6, 6, 6, 7, 8, 1 };
static uint8_t const sf_rows[][12] = {
    { 0x38, 0x7c, 0xee, 0xc6, 0xc6, 0xc6, 0xc6, 0xc6, 0xc6, 0xee, 0x7c, 0x38 },
    { 0x30, 0xf0, 0xf0, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0xfc, 0xfc },
    { 0x38, 0x7c, 0xee, 0xc6, 0xc6, 0x0e, 0x0c, 0x1c, 0x38, 0x70, 0xfe, 0xfe },
    { 0x38, 0x7c, 0xee, 0xc6, 0x0e, 0x3c, 0x3c, 0x0e, 0xc6, 0xee, 0x7c, 0x38 },
    { 0x0c, 0x1c, 0x1c, 0x3c, 0x3c, 0x6c, 0x6c, 0xcc, 0xfe, 0xfe, 0x0c, 0x0c },
    { 0xfe, 0xfe, 0xc0, 0xc0, 0xf8, 0xfc, 0xce, 0x06, 0xc6, 0xee, 0x7c, 0x38 },
    { 0x3c, 0x7e, 0xe6, 0xc0, 0xf8, 0xfc, 0xee, 0xc6, 0xc6, 0xee, 0x7c, 0x38 },
    { 0xfe, 0xfe, 0xc6, 0x0e, 0x0c, 0x0c, 0x1c, 0x18, 0x18, 0x38, 0x30, 0x30 },
    { 0x38, 0x7c, 0xee, 0xc6, 0xee, 0x7c, 0x7c, 0xee, 0xc6, 0xee, 0x7c, 0x38 },
    { 0x38, 0x7c, 0xee, 0xc6, 0xc6, 0xee, 0x7e, 0x3e, 0x06, 0xce, 0xfc, 0x78 },
    { 0xc6, 0xc6, 0xe6, 0xe6, 0xf6, 0xf6, 0xde, 0xde, 0xce, 0xce, 0xc6, 0xc6 },
    { 0x00, 0x00, 0x00, 0x00, 0x78, 0xfc, 0xcc, 0xcc, 0xcc, 0xcc, 0xfc, 0x78 },
    { 0x00, 0x00, 0x00, 0x00, 0xd8, 0xf8, 0xe0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0 },
    { 0x00, 0x00, 0x00, 0x00, 0xee, 0xff, 0xdb, 0xdb, 0xdb, 0xdb, 0xdb, 0xdb },
    { 0xfe, 0xfe, 0xc0, 0xc0, 0xc0, 0xfc, 0xfc, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0 },
    { 0x60, 0x60, 0x60, 0x00, 0xe0, 0xe0, 0x60, 0x60, 0x60, 0x60, 0xf0, 0xf0 },
    { 0x00, 0x00, 0x00, 0x00, 0xcc, 0xfc, 0x78, 0x30, 0x30, 0x78, 0xfc, 0xcc },
    { 0x38, 0x7c, 0xee, 0xc6, 0xe0, 0x78, 0x3c, 0x0e, 0xc6, 0xee, 0x7c, 0x38 },
    { 0x00, 0x00, 0x00, 0x00, 0x38, 0x7c, 0xec, 0xc0, 0xc0, 0xec, 0x7c, 0x38 },
    { 0x18, 0x18, 0x18, 0x30, 0x30, 0x30, 0x60, 0x60, 0x60, 0xc0, 0xc0, 0xc0 },
    { 0xfe, 0xfe, 0xc0, 0xc0, 0xc0, 0xfc, 0xfc, 0xc0, 0xc0, 0xc0, 0xfe, 0xfe },
    { 0x00, 0x00, 0x00, 0x00, 0x78, 0x7c, 0x0c, 0x7c, 0xfc, 0xcc, 0xfc, 0x7c },
    { 0x00, 0x00, 0x30, 0x30, 0x30, 0xfc, 0xfc, 0x30, 0x30, 0x30, 0x00, 0x00 },
    { 0xc0, 0xc0, 0xc0, 0xc0, 0xf0, 0xf8, 0xdc, 0xcc, 0xcc, 0xdc, 0xf8, 0xf0 },
    { 0x18, 0x18, 0x00, 0x78, 0x38, 0x30, 0x70, 0x70, 0xe0, 0xec, 0xfc, 0x70 },
    { 0x06, 0x06, 0x0c, 0x0c, 0x98, 0x98, 0x30, 0x30, 0x60, 0x60, 0xfe, 0xfe },
    { 0x0e, 0x1f, 0x3b, 0x71, 0x61, 0xff, 0xff, 0xc3, 0xc7, 0x6e, 0x7c, 0x38 },
    { 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00 },
};

static void status_text(int x, char const *s)
{
    for(; *s; s++) {
        char const *c = strchr(sf_chars, *s);
        if(!c) continue;
        int g = (int)(c - sf_chars), at = x + (*s == '1');    /* "1" sits 1 px right */
        for(int r = 0; r < 12; r++)
            for(int i = 0; i < sf_width[g]; i++)
                if((sf_rows[g][r] >> (7 - i)) & 1) dpixel(FR_X + at + i, FR_Y + 5 + r, OS_WHITE);
        x = at + sf_width[g] + !(s[1] == '<' || s[1] == 't');
    }
}

void settings_status_art(bopti_image_t const *img)
{
    if(img != &img_calc_status && img != &img_calc_status_deg && img != &img_calc_status_gra) return;
    if(!set_pirt()) status_clear(37, 75);               /* the √π box goes */
    if(set_display != SD_NORM1 || set_v[SI_ENG]) {
        char name[12];
        display_name(name);
        status_clear(105, 160);
        status_text(108, name);
    }
    if(set_fracmixed()) {
        status_clear(163, 194);
        for(int r = 0; r < 13; r++)
            for(int i = 0; i < 27; i++)
                if((status_mixed[r] >> (31 - i)) & 1) dpixel(FR_X + 166 + i, FR_Y + 4 + r, OS_WHITE);
    }
    if(ev_complex) {
        status_clear(196, 232);
        status_text(ev_complex == 1 ? 198 : 201, ev_complex == 1 ? "a+bI" : "r<Tt");
    }
}
