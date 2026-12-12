/* CG100+: the Settings menu every app shares, and the values it sets (one
   versioned record saved to CG100P.CFG). Items, options and defaults are
   Casio's (manual "Settings Menu Details", OS 02.20 frames).

   An app shows its own list:
       static uint8_t const items[] = { SI_ANGLE, SI_GRID, SI_AXES, ... };
       settings_run(items, sizeof items, draw_behind);
   and reads values with the getters below (set_get(SI_GRID) ...). The values
   are shared by every app, as on the real OS (Angle set in Calculate shows
   in Graph&Table). */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "os.h"

enum {
    /* General */
    SI_ANGLE,        /* 0 Degree, 1 Radian, 2 Gradian (ev_angle follows) */
    SI_COMPLEX,      /* 0 Real, 1 a+bi, 2 r∠θ (ev_complex follows) */
    SI_DISPLAY,      /* SD_FIX + n (n 0-9), SD_SCI + n (Sci n+1, n 0-9), SD_NORM1, SD_NORM2 */
    SI_FRAC,         /* Fraction Result: 0 improper (d/c), 1 mixed (a b/c) */
    SI_SIMPLIFY,     /* 0 Auto, 1 Manual */
    SI_PIRT,         /* √π Result: on/off */
    SI_X10,          /* ×10 Key: 0 ×10^ (Power), 1 ×10 (Sci), 2 ×10□ (Sci) */
    SI_OPTNUM,       /* Show Option Numbers */
    SI_FMTKEY,       /* FORMAT Key: 0 Toggle, 1 Menu */
    /* CG100+'s own (last in Calculate's list) */
    SI_BIGINT,       /* Unlimited Integers */
    SI_REASONS,      /* Error Reasons */
    SI_EXACTLOG,     /* Exact ln and e */
    /* Graph */
    SI_TABLEGRAPH, SI_VWIN, SI_INEQ, SI_DERIV, SI_COORD, SI_GRID, SI_AXES, SI_LABEL,
    SI_SHOWEQ, SI_SIMUL, SI_PLOTCOL, SI_SKETCH, SI_DRAWTYPE, SI_BACKGROUND,
    /* Statistics */
    SI_VIEWWIN, SI_Q1Q3, SI_SUBNAME, SI_LISTFILE,
    /* Recursion */
    SI_SIGMA,
    /* Spreadsheet */
    SI_AUTOCALC, SI_EDITBOX, SI_CURSOR,
    /* Financial */
    SI_PAYMENT, SI_DAYS, SI_INTEREST,
    /* Prob Sim */
    SI_MAXSCALE, SI_ANIM,
    /* Dyna Graph */
    SI_LOOP, SI_LOCUS, SI_SPEED,
    /* 3D Graph */
    SI_3DAXES, SI_BOX, SI_3DLABEL,
    /* Geometry (its own Angle, Grid and Axes: other defaults, no Gradian) */
    SI_GEO_ANGLE, SI_ANGLEUNIT, SI_LENUNIT, SI_GEO_GRID, SI_GRIDSPACE, SI_GEO_AXES,
    /* not a row: Display > Engineer Symbol */
    SI_ENG,
    /* THEME1: System > Display Settings > Theme (index into theme.c's palettes) */
    SI_THEME,
    /* BOOT1: System > Power Properties > Start in CG100+ (0 Off, 1 On): the
       loader starts CG100+ when the calculator is switched on (start flag file) */
    SI_BOOTSTART,
    /* CLK1: System > Battery Settings > Power Mode (0 Battery Saver, 1 Normal, 2 Fast:
       lib/clock.h's CG_CLOCK_* values). Normal, the default, never touches the clock */
    SI_POWERMODE,
    /* EZ3: Calculate's Settings &gt; Lowercase Letters (on): ALPHA letters drawn as a, b, c (math2d.c
       m2_lower). Last, so a CG100P.CFG from before it reads as before (and gets the default) */
    SI_LOWER,
    /* BOOT3: System > Power Properties > Power-off Animation (0 Off, 1 On, the
       default): CG100+'s power-off picture (boot.c). Off: the off at once, over
       black. BOOT2's Boot Screen in the same place (its Off turned the
       power-off picture off too: it reads as Power-off Animation Off). Appended
       after SI_LOWER: older CG100P.CFG files load */
    SI_OFFANIM,
    /* APPS1: System > CSV Format (Separator 0 Comma 1 Semi-Colon, Decimal Separator 0 Period
       1 Comma, Import Sub Name 0 Off 1 On) and System > Capture Format (0 Memory 1 Bitmap).
       System settings, as Theme: appended, so older CG100P.CFG files load */
    SI_CSVSEP, SI_CSVDEC, SI_CSVSUB, SI_CAPTURE,
    /* SET2: System > CG100+ > Level (0 Student, the default; 1 Advanced): which tube CG100+ is
       in (advanced.h, cg_advanced). Appended: older CG100P.CFG files load as Student */
    SI_LEVEL,
    SI_COUNT
};

/* SI_DISPLAY values */
#define SD_FIX   0
#define SD_SCI   10
#define SD_NORM1 20
#define SD_NORM2 21

/* Every value, indexed by SI_*. Grid Space is set_gridspace (hundredths). */
extern uint8_t set_v[SI_COUNT];
extern int32_t set_gridspace;
/* BOOT1: the start flag file (CUSTART.BIN) made to agree with Start in CG100+:
   written when it is On, deleted when Off. Nothing is written if it already agrees. */
void settings_start_sync(void);
/* CLK1: the CPU clock follows Power Mode (Normal whenever CG100+'s extras are off) */
void settings_power_apply(void);
/* APPS1: System > Reset > Settings: every app's Settings item and System's CSV Format back
   to the factory values (Display, Power, Battery, Capture Format and CG100+'s own stay), saved */
void settings_reset_setup(void);
static inline int set_get(int item) { return set_v[item]; }

/* Getters for the apps (graph apps: Grid 0 On 1 Off 2 Line; Axes 0 On 1 Off 2 Scale) */
#define set_grid()      set_v[SI_GRID]
#define set_axes()      set_v[SI_AXES]
#define set_label()     set_v[SI_LABEL]
#define set_coord()     set_v[SI_COORD]
#define set_deriv()     set_v[SI_DERIV]
#define set_showeq()    set_v[SI_SHOWEQ]
#define set_plotcol()   set_v[SI_PLOTCOL]     /* index into popup_colours */
#define set_sketch()    set_v[SI_SKETCH]      /* 0 Normal 1 Thick 2 Broken 3 Dot 4 Thin */
#define set_drawtype()  set_v[SI_DRAWTYPE]    /* 0 Connect 1 Plot */
#define set_optnum()    set_v[SI_OPTNUM]

/* Getters for the number formats (numfmt.c, Calculate) */
#define set_fracmixed() set_v[SI_FRAC]        /* Fraction Result: a b/c */
#define set_pirt()      set_v[SI_PIRT]
#define set_x10()       set_v[SI_X10]
#define set_simplify()  set_v[SI_SIMPLIFY]    /* 1 Manual */

/* The names Calculate uses (lvalues) */
#define set_reasons     set_v[SI_REASONS]
#define set_exactlog    set_v[SI_EXACTLOG]
#define set_bigint      set_v[SI_BIGINT]
#define set_format_menu set_v[SI_FMTKEY]
#define set_display     set_v[SI_DISPLAY]

/* The Settings popup with the items an app shows (Casio's order), over the
   screen draw_behind draws. Uses popup_whole_frame as the caller set it.
   Saves CG100P.CFG when it closes if anything changed. */
void settings_run(uint8_t const *items, int n, void (*draw_behind)(void));
/* Calculate's list (its SETTINGS key) */
void settings_menu(void (*draw_behind)(void));
/* Each app's list, Casio's order (n in *n) */
enum { SA_CALC, SA_EQUATION, SA_DIST, SA_STAT, SA_GT, SA_NUMINEQ, SA_RECUR, SA_CONIC,
       SA_3D, SA_DYNA, SA_SHEET, SA_FIN, SA_GEOM, SA_PROBSIM, SA_APPS };
uint8_t const *settings_items(int app, int *n);

/* The mode words (Fix3, a+bi ...) over Calculate's status bar pictures;
   os_status calls it */
void settings_status_art(bopti_image_t const *img);

void calc_save_settings(void);
void calc_load_settings(void);
void settings_angle_toggle(void);     /* GT5: SHIFT SETTINGS */
/* SET2: the values pushed to the parts that keep their own copy (ev_angle, ev_complex, m2_lower),
   after a value is set outside settings_run (System > CG100+) */
void settings_apply(void);
/* SET2: settings_run with row sel lit (a setting picked in search) */
void settings_run_at(uint8_t const *items, int n, int sel, void (*draw_behind)(void));

/* SET2: every setting by its name, for the search (catalog.c): Casio's in each app's Settings list
   and in System, and CG100+'s own (System > CG100+). The label ("Grid"), where it is
   ("Graph&Table Settings"), words a student may type for it; open goes straight to it (the
   app's Settings list with the row lit, or the System page with its row lit) and returns true
   when it was left with HOME */
enum { SP_BACKLIGHT, SP_POWER, SP_BATTERY, SP_CSV, SP_CAPTURE, SP_LANGUAGE, SP_COUNTRY, SP_USER, SP_RESET, SP_CG };
#define CG_FULL 254          /* System > CG100+'s Full Screen row (not in set_v: os_full_screen) */
int settings_search_count(void);
char const *settings_search_label(int i);
char const *settings_search_where(int i);
char const *settings_search_keys(int i);
bool settings_search_open(int i, void (*draw_behind)(void));
extern uint8_t settings_default_angle;     /* GT5: the angle with no saved settings: 0 Degree */
extern uint8_t settings_default_lower;     /* EZ3: Lowercase Letters with no saved value: 1 On (the suites' SIM_LOWER=0: Off) */
