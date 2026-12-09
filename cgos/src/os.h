/* CGOS: shared definitions. The real OS draws 384 x 216; the panel is
   396 x 224, so everything is drawn at an offset with a black border. */
#ifndef CGOS_H
#define CGOS_H

#include "cg.h"

#define OS_W   384
#define OS_H   216
#define OS_X   ((DWIDTH - OS_W) / 2)
#define OS_Y   ((DHEIGHT - OS_H) / 2)

/* System > Display Settings > Full Screen (CG100+ option, off by default).

   Every app draws in the FRAME: the OS's 384 x 216 in the middle of the
   396 x 224 panel (black band around it), or with Full Screen the whole
   panel. Frame coordinates start at the frame's top left corner, so the
   OS's own coordinates hang on the real left and top edges unchanged. What
   the OS places from the right or the bottom edge goes through at_right()
   / at_bottom(), so it keeps the same indent from that edge; only the room
   in between grows. Nothing is stretched.

   What is centred on the screen (popups and dialogs; the middle of a plot)
   goes through at_mid_x() / at_mid_y(). popup.c draws straight at OS_X,
   OS_Y, which is the same thing: the middle of the panel in both modes.

   A screen not written for this (only OS_X, OS_Y, over a black clear) must
   run with os_full_screen false: m2_draw, popup_swatch and popup_toggle
   take frame coordinates. */
extern bool os_full_screen;
/* Backlight Level in CG100+: 0 = the OS setting, else fine level 1..34 (lib/backlight.h) */
extern int os_backlight;

#define FR_X   (os_full_screen ? 0 : OS_X)         /* the frame on the panel */
#define FR_Y   (os_full_screen ? 0 : OS_Y)
#define FR_W   (os_full_screen ? DWIDTH : OS_W)    /* its size */
#define FR_H   (os_full_screen ? DHEIGHT : OS_H)
#define FR_DR  (FR_W - OS_W)                       /* how much it grew: 0 or 12 */
#define FR_DB  (FR_H - OS_H)                       /* 0 or 8 */

/* x, y as measured in the OS's 384 x 216 -> frame coordinates */
static inline int at_right(int x)  { return x + FR_DR; }
static inline int at_bottom(int y) { return y + FR_DB; }
static inline int at_mid_x(int x)  { return x + FR_DR / 2; }
static inline int at_mid_y(int y)  { return y + FR_DB / 2; }

/* Keys on the calculator: key_wait_release() does not wait (keywait.c).
   OS_KEYS_WAIT 1: lib's own, which stops until the key is let go. */
#define OS_KEYS_WAIT 0
#if !defined(M2_HOST) && !OS_KEYS_WAIT
void os_keys_released(void);
int os_key_wait(void);
int os_key_wait_timeout(int ms);
#define key_wait_release() os_keys_released()
#define key_wait() os_key_wait()
#define key_wait_timeout(ms) os_key_wait_timeout(ms)
#endif

/* INP1 (keywait.c): SHIFT then AC = OFF from any screen. os_key_filter() takes
   every key (the simulator's too); os_cur_app is set by main.c's loop */
extern int os_cur_app;
int os_key_filter(int k);
/* KEYS1 (capture.c): SHIFT x10, Casio's screen capture (os_key_filter calls it) */
void os_capture(void);
/* KEYS1 (calc.c): the clipboard, shared by every input line. While CLIP (SHIFT 0) is on,
   os_key_filter tags each key but SHIFT, ALPHA and HOME with K_CLIPKEY, so that an
   editor that checks OK, AC or BACK itself hands it on to keypad_type / field_type,
   which take it; an editor that does not hand it on ends CLIP at the next key */
#define K_CLIPKEY 0x400
int keypad_clip_filter(int k);
bool keypad_clip(void);
/* the status bar's SHIFT / ALPHA / alpha-lock / CLIP icon at x, y (screen coordinates) */
void keypad_mod_icon(int x, int y);
int keypad_mod(void);
void keypad_mod_clear(void);
void os_mod_unpatch(uint16_t *frame);       /* keywait.c: the status-bar indicator taken out of a saved frame */
struct expr;
void clip_put(struct expr const *e);    /* a copy goes into the clipboard (NULL: empty it) */
struct expr const *clip_get(void);      /* what it holds (NULL: empty) */
/* BAT1 (keywait.c): the clock's tick in CG100+ (lib: cg_tick_ms), and while off */
#define OS_TICK_MS  16
#define OFF_TICK_MS 64
/* The OS's Power Properties: Backlight (dim after ms with no key; 0 = never)
   and Auto Power Off (ms) */
int os_dim_ms(void);
int os_off_ms(void);
/* ... and set (System > Power Properties): the OS's own RAM on the calculator */
void os_set_dim_ms(int ms);
void os_set_off_ms(int ms);
/* ms until the next idle step (the pause save, the dim, the off) is due; does it */
int os_idle_next(void);
void os_idle_step(void);
void os_power_off(void);
int os_resume_app(void);
/* BOOT1: the boot screen, fading into keep (NULL: from black); a key pressed
   during it is the next key the app gets (keywait.c) */
void os_boot(uint16_t const *keep);
/* BOOT2: CG100+'s boot and power-off pictures are on (the extras and System >
   Power Properties > Boot Screen) */
bool os_boot_screen(void);
void home_select(int app);

/* A new screen: black panel, white frame. Every screen starts with it. */
void os_clear(void);
/* A 384-wide bar image at row y, over the frame's width: columns before
   split stay by the left edge, the rest go to the right edge, and the gap
   repeats column split (split = OS_W: the last column) */
void os_strip(int y, bopti_image_t const *img, int split);
/* The same for one bar of a stack: rows top .. top + h - 1 of the image */
void os_strip_rows(int y, bopti_image_t const *img, int top, int h, int split);
void os_status(bopti_image_t const *img);    /* the status bar, nothing moves right */
void os_tabs(bopti_image_t const *img);      /* the tab bar, on the bottom edge */
#define OS_SPLIT 360        /* tab bars: the ->| arrow moves right */

#include "cost.h"

#define OS_WHITE 0xffff
#define OS_BLACK 0x0000

/* Speed, in a loop that unpacks a 2-bit panel (popup_panel.h, err_assets.h):
   when bit index i starts a byte of four white pixels they are stored at
   once (c: the loop's column, of w; x, y: where that pixel goes, in the
   popup's coordinates) and the loop goes on after them */
#define PANEL_WHITE4(bits, i, c, w, x, y) \
    if(!((i) & 3) && (c) + 3 < (w) && (bits)[(i) >> 2] == 0x55) { \
        uint16_t *p4_ = gint_vram + DWIDTH * (OS_Y + (y)) + OS_X + (x); \
        p4_[0] = p4_[1] = p4_[2] = p4_[3] = OS_WHITE; c += 3; continue; }

/* The 21 apps of the HOME screen, in the OS's order. */
#define APP_COUNT 21
extern char const *const app_names[APP_COUNT];

typedef enum { GO_HOME, GO_QUIT } os_next_t;
/* CG100+'s additions to Casio's menus are shown (always, on the calculator).
   Only the screen tests turn this off (SIM_VANILLA=1), so that every vanilla
   screen can still be compared pixel for pixel with the real OS's frame.
   It is NOT a user setting: there is no switch for it anywhere. */
extern bool os_extras;

/* What the HOME screen asks main() to do */
#define HOME_EXIT      -2      /* leave CG100+, back to the add-in list */
#define HOME_ADDIN     1000    /* + n: start add-in n of MPM's list */

/* HOME screen. Returns the index of the app to open. */
int home_run(void);
/* The OS's list popup over the screen that behind() draws (without dupdate).
   Returns the item picked, or -1 (BACK). */
int popup_menu(char const *title, char const *const *items, int n, void (*behind)(void));
/* The general list popup: values right-aligned, chevrons, checks, toggles;
   scrolls past 5 items. sel = item selected at first. */
enum { POP_CHEVRON = 1, POP_CHECK = 2, POP_CHECK_ANY = 4, POP_TOGGLE_ON = 8, POP_TOGGLE_OFF = 16,
       POP_VALUE = 32,         /* an editable value: underlined; badges grey on it */
       POP_PILL = 64 };        /* a button row: popup_art draws it, no bar */
typedef struct { char const *label; char const *value; uint8_t flags; } popitem_t;
int popup_list(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void));
int popup_list_top(char const *title, popitem_t const *items, int n, int sel, int *top, void (*behind)(void));
/* BAT1: Casio's compact choice popup (System > Power Properties), popup.c */
int popup_choose(char const *title, char const *const *items, int n, int checked, void (*behind)(void));
/* KEYS1: the same, title centred, no check column (SHIFT 0's Clipboard popup) */
int popup_plain(char const *title, char const *const *items, int n, void (*behind)(void));
void popup_dim(void);
/* behind() and popup_dim() on the first pass of a popup's key loop only
   (bool first = true before the loop): the panel drawn after it must cover
   everything the loop draws */
void popup_under(void (*behind)(void), bool *first);
/* set round popup_draw: only the panel is drawn (the dimmed screen is there) */
extern bool popup_keep_under;
/* set with a popup_art that draws outside its own row (a title): popup_list
   then draws the whole panel on every key */
extern bool popup_art_whole;
/* A message in the error panel, one or two lines (l2 may be NULL); any key closes it */
void popup_message(char const *l1, char const *l2, void (*behind)(void));
void popup_message3(char const *l1, char const *l2, char const *l3, void (*behind)(void));
struct expr;
/* The list popups' colour swatches: a label "\x03<n>Name" draws swatch n */
#define POPUP_COLOURS 7
extern uint16_t const popup_colours[POPUP_COLOURS];
/* The swatch and the settings switch are also used on app screens: x, y are
   frame coordinates. Everything else here that takes x, y (popup_frame,
   popup_row, popup_badge, popup_art) works in the popup's own, centred ones. */
void popup_swatch(int x, int y, uint16_t fill, uint16_t edge);   /* 28 x 17 */
void popup_toggle(int x, int y, bool on, uint16_t c);            /* 26 x 15 */
/* popup_list with the whole frame (its cut panel's bottom edge breaks over a
   white graph) and the rule under the title; set by Distribution, measured
   there. Off for the other apps, which draw as before. */
extern bool popup_whole_frame;
/* popup_list ended because a key was typed on a POP_VALUE row: the key, else -1 */
extern int popup_typed;
/* the row that was lit when popup_list's last key picked one (a badge key
   picks another row without lighting it first) */
extern int popup_from;
/* popup_ask's title row: 45; Graph&Table's "Delete All?" was measured at 49 */
extern int popup_ask_title_y;
extern bool popup_title_left;
/* the popup as popup_list draws it, without showing it (to put a dialog over it) */
void popup_draw(char const *title, popitem_t const *items, int n, int sel, void (*behind)(void));
/* When set, popup_list calls it after each row: pictures a label cannot hold */
extern void (*popup_art)(int i, int y, bool sel);
/* For popups with their own rows (Distribution's Tail list) */
void popup_frame(int y, int h);
void popup_row(int y, bool sel, bool dotted, bool checked);
void popup_badge(int x, int y, int k, bool sel);
/* "Enter Value": popup_input with the title at the top of a taller panel */
bool popup_value(char const *title, struct expr *e, void (*behind)(void), int first);
/* A question ("Delete All?" OK / Cancel) in the smaller dialog */
int popup_ask(char const *title, char const *const *items, int n, void (*behind)(void));
/* Number entry dialog; e is edited in place (first: a key already typed, or -1); true on EXE */
struct expr;
bool popup_input(char const *label, struct expr *e, void (*behind)(void), int first);
/* Calculate */
os_next_t calc_run(void);
/* CG100+: Calculate's search (SHIFT CATALOG) over the screen behind() draws, from HOME. True: the pick
   was typed in Calculate's line (open Calculate to show it); false: nothing typed (a screen opened and
   was left, a "say where" row, or BACK) */
bool calc_search(void (*behind)(void));
/* Settings saved by Calculate's Settings menu (CG100P.CFG): read at start-up */
void calc_load_settings(void);
/* System (System Manager + the CG100+ page) */
os_next_t sys_run(void);
/* Graph&Table */
os_next_t gt_run(void);
/* Equation */
os_next_t eq_run(void);
/* Distribution */
os_next_t dist_run(void);
/* Statistics */
os_next_t stat_run(void);
/* An app that is not built yet. */
os_next_t app_placeholder(int app);

#endif
