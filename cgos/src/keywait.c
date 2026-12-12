/* CG100+: no waiting for a key to be let go (calculator only; the simulator's
   keys are a script).

   lib's key_wait_release() stops everything until no key is down, then 30 ms
   more. Every popup calls it before it draws and again before it returns, so
   a menu did not appear, and a choice was not acted on, until the finger was
   off the key: a tenth of a second or two on every menu, whatever the
   drawing costs. A key pressed before the last one was let go was lost too.

   Here (os.h turns the three calls into these) "release" only notes that
   whatever is held now must not count again: until the next fresh press,
   key_wait() drops the held key's auto-repeat. Nothing waits.

   OS_KEYS_WAIT 1 in os.h brings lib's waiting back. */
#include "os.h"
#include "vars.h"
#include "apps.h"
#include "math2d.h"
#include "boot.h"
#include "theme.h"
#include "batt.h"
#include "settings.h"
#include "batlog.h"
#include <stdlib.h>
#include <string.h>
#ifndef M2_HOST
#include "backlight.h"
#include "power.h"
#endif

/* INP1: SHIFT then AC (OFF) turns the calculator off from any screen, as on the
   OS. Every key CG100+ takes goes through here (the simulator's key_wait too).
   SHIFT reaches the app as usual (its indicator shows); AC after it does not:
   the state is saved, the calculator goes off until ON, then the same screen
   comes back and the app is handed a second SHIFT, which takes its SHIFT off
   again (as the OS has it after ON).

   PWR1: off is the OS's own power-off (lib/power.c: PowerOff, the function the
   OS's SHIFT+AC and Auto Power Off call, found in OS 02.20 and 02.00 and run
   through a world switch as the file calls are). Before, CG100+ only turned
   the backlight off, blacked the panel and kept scanning keys: the CPU and the
   panel stayed on and an "off" calculator drained its batteries in hours. The
   old dark loop is kept for an OS that PowerOff is not known on (os_hw_off).
   The save also records the open app (vars_resume), so if CG100+ is started
   again after a reset (or after the OS restarted on ON) it opens that app, in
   the state it was saved with. */
int os_cur_app = -1;            /* main.c: the app running, -1 on HOME */
static bool shift_on;
/* BOOT1: a key handed on: the next key the app gets (BOOT3: the key that
   stopped the power-off picture; KEYS1: one pressed during a capture's box) */
static int boot_key = -1;

void os_hw_off(void);           /* below; the simulator has its own (sim.c) */
void (*os_hw_wake)(void);       /* BOOT2: run the moment the OS's off returns (lib: cg_power_wake) */
void os_hw_dim(bool dim);       /* BAT1: likewise */

/* BAT1: what happens while nobody presses a key, as on the OS:
   - after IDLE_MS the pause save (SAVE1, INP1);
   - after the OS's Backlight time (System > Power Properties: 30 s, 1 min or
     3 min) the backlight dims (backlight_dim(): the OS's own dimmed state).
     Any key brings it back and also does what it does;
   - after the OS's Auto Power Off time (10 or 60 min) CG100+ turns off the
     way SHIFT+AC does (os_power_off: save, the OS's power-off, ON brings
     it back).
   The idle time counts from the last key, or from the end of a long step
   (a solve that took 40 s does not dim the screen the moment it shows).
   Nothing here runs while the program works: only from the key waits
   (os_key_wait below; the simulator's PAUSE=, sim.c). */
/* SAVE1: after a burst of keys, a pause of IDLE_MS saves what changed
   (vars_idle: the open app's state, then the file if its checksum moved) */
/* INP1: 5 s (was 1.5 s). On the calculator the save is a flash write through the
   OS (remove, create, write: a world switch). Started 1.5 s into any pause it
   came just as a student began the next key, and that key waited for it: the
   "random lag". 5 s is a real stop (reading the paper, writing). Leaving
   CG100+, SHIFT+AC and a load still save at once. */
#define IDLE_MS 5000
static bool since;              /* keys since the last save check */
static uint32_t last;           /* when the last key came */
static uint32_t key_at;         /* BAT1: the idle time counts from here */
static bool dimmed;
/* BATLOG1: how long the backlight has been dimmed, for the battery log */
static uint32_t dim_at, dim_total;
bool os_dimmed(void) { return dimmed; }
uint32_t os_dim_total_ms(void) { return dim_total + (dimmed ? cg_ms() - dim_at : 0); }
static void undim_count(void)
{
    if(dimmed) dim_total += cg_ms() - dim_at;
    dim_at = cg_ms();
}

static void activity(void)
{
    uint32_t now = cg_ms();
    since = true;
    last = key_at = now;
    if(dimmed) { undim_count(); dimmed = false; os_hw_dim(false); }
}

/* BAT2: the off for dead batteries (batt.c): the OS's own, without its off message */
static bool off_quiet;
bool os_off_quiet(void) { return off_quiet; }

/* BOOT3: with CG100+'s extras the off is CG100+'s own, then the OS's real off
   without its message, over black (Sayer, 9 Dec: "remove our power on screen
   and only have a power off one"):
   - System > Power Properties > Power-off Animation On (the default):
     boot_off_play (boot.c): the screen cuts to the mark at rest, then a red
     CRT close, to black. SHIFT AC: keys do not stop it (off means off). Auto
     Power Off: any key stops it, the screen comes back and the key does what
     it does, as if the OS's Auto Power Off had not come yet. Off ("power-off
     can also be disabled ... just instant"): the panel black at once;
   - then the save (it takes a moment, over black);
   - the off is PowerOff(0), the OS's off without its message (BAT2's off for
     dead batteries): its message (PowerOff(1)) clears the OS's screen to white
     and shows its picture for about a second;
   - gint_vram black, so the OS's screen that lib/power.c fills from it is
     black (PowerOff(0) puts it on the panel as it wakes);
   - os_wake_screen: the moment PowerOff returns (lib's cg_power_wake), the
     screen is put back, before anything else: that is CG100+'s first frame.
     On ON the OS's own wake paints its area white and lights the backlight
     before it returns (02.20 0x80073FB0(1): it is the OS's code, the colour a
     constant; REPORT-boot2.md), then puts its black screen up; the screen
     comes straight after. BOOT1/BOOT2 played a boot screen here: none now.
   With the extras off (Casio's own screens) the off is exactly the OS's:
   PowerOff(1) over a copy of the screen, nothing at ON. */
#ifdef M2_HOST
void sim_frame(char const *what, uint16_t const *fb);
void sim_frame_shown(char const *what);
#else
void __real_dupdate(void);
#endif

/* gint_vram, black, to the panel past the theme (black is black) */
static void show_black(char const *what)
{
    memset(gint_vram, 0, (size_t)DWIDTH * DHEIGHT * sizeof *gint_vram);
#ifdef M2_HOST
    sim_frame(what, gint_vram);
#else
    (void)what;
    __real_dupdate();
#endif
}

/* BOOT3: started by the loader at power-on ("Start in CG100+"): the OS's wake
   has just painted its area white (as at ON): black at once, before the
   settings' files, the pictures and the rest of the start (main.c) */
void os_power_on_black(void)
{
    if(os_extras && cg_power_on_start()) show_black("cg-start");
}

static uint16_t const *wake_keep;
static bool wake_shown;
static void os_wake_screen(void)
{
    if(wake_keep) memcpy(gint_vram, wake_keep, (size_t)DWIDTH * DHEIGHT * sizeof *gint_vram);
#ifdef M2_HOST
    sim_frame_shown("cg-wake");
#else
    dupdate();                  /* (the theme's) */
#endif
    wake_shown = true;
}

static bool power_off_quiet;    /* PowerOff without its message (BAT2, BOOT2) */
bool os_power_off_message(void) { return !power_off_quiet; }

/* BOOT3: System > Power Properties > Power-off Animation (with the extras) */
bool os_off_anim(void) { return os_extras && set_v[SI_OFFANIM] == 1; }

static void power_off(bool autooff)
{
    shift_on = false;
    size_t n = (size_t)DWIDTH * DHEIGHT * sizeof *gint_vram;
    uint16_t *keep = malloc(n);
    if(keep) memcpy(keep, gint_vram, n);
    bool own = os_extras && !off_quiet, anim = own && os_off_anim();
    if(anim) {
        int k = boot_off_play(autooff);
        if(k != -1) {           /* Auto Power Off, stopped by a key */
            if(keep) { memcpy(gint_vram, keep, n); free(keep); }
            dupdate();
            if(k >= 0) boot_key = k;
            activity();         /* (the idle time starts again; the backlight back) */
            return;
        }
    }
    batlog_off();               /* BATLOG1: the reading just before the off (in the file if it is written now) */
    undim_count();              /* (the off is not dimmed time) */
    if(own && !anim) show_black("off-black");   /* the animation off: black at once */
    else if(os_extras) memset(gint_vram, 0, n);
    vars_resume = os_cur_app;
    vars_idle();                /* the open app's state, then the file if it changed */
    if(off_quiet) vars_save_log();      /* BATLOG1: dead batteries: the log too, before the RAM may go */
    since = false;
    power_off_quiet = os_extras || off_quiet;
    wake_keep = keep;
    wake_shown = false;
    os_hw_wake = os_extras ? os_wake_screen : NULL;
    os_hw_off();                /* PWR1: off until ON (the screen while off is its business) */
    os_hw_wake = NULL;
    wake_keep = NULL;
    power_off_quiet = false;
    batt_after_on();            /* BAT2: the level again at the next key wait */
    if(keep) { memcpy(gint_vram, keep, n); free(keep); }
    if(!wake_shown) dupdate();
    vars_resume = -1;           /* written with the next save: a normal start opens HOME */
    key_wait_release();         /* ON is held now: it must not count as a key */
    dimmed = false;             /* os_hw_off put the backlight back */
    key_at = cg_ms();
    dim_at = key_at;
    batlog_on();                /* BATLOG1: the reading just after ON, and the minutes off */
}

void os_power_off(void) { power_off(false); }

void os_power_off_dead(void)
{
    off_quiet = true;
    power_off(false);
    off_quiet = false;
}

/* KEYS1: a capture asked for, taken when the app next waits for a key */
static bool capt_due;
/* KEYS1: SHIFT's, ALPHA's and CLIP's indicator in the status bar on every
   screen, as on the OS (measured: HOME, Catalog, Settings, Tools, the View
   Window, Graph&Table's list and tabs). An editor's line keeps its own
   (keypad_mod_icon); here it is drawn when a key wait starts, over whatever
   the screen drew, and taken off again if the screen is not drawn again. */
static bool alpha_on;           /* ALPHA was the last key */
static bool alpha_lock_key;     /* ... after SHIFT (A-LOCK) */
static int mod_before;          /* keypad_mod() when SHIFT or ALPHA came */
static bool mod_shown;
static int mod_x, mod_y;
static uint16_t mod_under[23 * 23], mod_drawn[23 * 23];
extern bopti_image_t img_mod_shift, img_mod_alpha, img_mod_alock, img_mod_clip;

static void mod_patch(uint16_t *buf, bool get)
{
    for(int r = 0; r < 23; r++)
        for(int c = 0; c < 23; c++) {
            uint16_t *p = &gint_vram[DWIDTH * (mod_y + r) + mod_x + c];
            if(get) buf[23 * r + c] = *p;
            else *p = buf[23 * r + c];
        }
}

static void mod_indicator(void)
{
    bool changed = false;
    if(mod_shown) {
        mod_shown = false;
        uint16_t now[23 * 23];
        mod_patch(now, true);
        if(!memcmp(now, mod_drawn, sizeof now)) { mod_patch(mod_under, false); changed = true; }
    }
    int m = keypad_mod();               /* 1 SHIFT, 2 ALPHA, 3 A-LOCK, 4 A-LOCK + SHIFT */
    bool keypad = m != mod_before;      /* an editor's line took the key */
    bopti_image_t const *img = NULL;
    if(shift_on) img = !keypad || m == 1 || m == 4 ? &img_mod_shift : NULL;
    else if(keypad_clip()) img = &img_mod_clip;
    else if(alpha_on) {
        if(keypad) img = m == 2 ? &img_mod_alpha : m == 3 ? &img_mod_alock : NULL;
        else img = alpha_lock_key ? &img_mod_alock : &img_mod_alpha;
    }
    if(img) {
        mod_x = FR_X + 16;
        mod_y = FR_Y;
        mod_patch(mod_under, true);
        dsubimage(mod_x, mod_y, img, 0, 0, 23, 23, DIMAGE_NONE);     /* (23 columns: see keypad_mod_icon) */
        mod_patch(mod_drawn, true);
        mod_shown = changed = true;
    }
    if(changed) dupdate();
}

void os_mod_unpatch(uint16_t *frame)
{
    if(!mod_shown) return;
    for(int r = 0; r < 23; r++)
        memcpy(&frame[DWIDTH * (mod_y + r) + mod_x], &mod_under[23 * r], 23 * sizeof *mod_under);
}

void os_wait_begin(void)
{
    if(capt_due) {
        capt_due = false;
        os_capture();
    }
    mod_indicator();
}

int os_key_filter(int k)
{
    key_del_repeats = os_extras;        /* KEYS1: held DEL repeats with CG100+'s extras (lib/keys.c) */
    if(k < 0) return k;
    activity();
    if(k == K_AC && shift_on) {
        os_power_off();
        return K_SHIFT;
    }
    if(k == K_EXP10 && shift_on) {
        /* KEYS1: SHIFT x10 (the camera printed over the key): the screen capture, from
           any screen, as on the OS (capture.c). The app gets a second SHIFT, as after OFF,
           and the capture is taken at its next key wait: the screen without SHIFT's
           indicator, as the OS's box shows it */
        shift_on = false;
        capt_due = true;
        return K_SHIFT;
    }
    k = keypad_clip_filter(k);          /* KEYS1: CLIP is on (calc.c) */
    if(k == K_SHIFT || k == K_ALPHA) mod_before = keypad_mod();
    alpha_lock_key = k == K_ALPHA && shift_on;
    alpha_on = k == K_ALPHA ? (alpha_lock_key || !alpha_on) : false;
    shift_on = k == K_SHIFT ? !shift_on : false;
    cg_clock_work();            /* CLK1: a key starts work: Fast raises the clock (lib/clock.c) */
    return k;
}

int os_idle_next(void)
{
    uint32_t now = cg_ms();
    int idle = (int)(now - key_at), dim = os_dim_ms(), off = os_off_ms(), left;
    if(!dimmed && dim > 0 && dim < off) left = dim - idle;
    else left = off - idle;
    if(since) {
        int s = IDLE_MS - (int)(now - last);
        if(s < left) left = s;
    }
    int b = batt_next();        /* BAT2: the battery's next reading */
    if(b >= 0 && b < left) left = b;
    b = batlog_next();          /* BATLOG1: the log's next entry */
    if(b >= 0 && b < left) left = b;
    return left > 0 ? left : 0;
}

void os_idle_step(void)
{
    batt_step();                /* BAT2: (it may turn the calculator off: dead batteries) */
    batlog_step();              /* BATLOG1: every 5 minutes */
    if(since && (int)(cg_ms() - last) >= IDLE_MS) { since = false; vars_idle(); }
    int idle = (int)(cg_ms() - key_at), dim = os_dim_ms(), off = os_off_ms();
    if(idle >= off) { power_off(true); return; }
    if(!dimmed && dim > 0 && dim < off && idle >= dim) { dimmed = true; dim_at = cg_ms(); os_hw_dim(true); }
}

/* the app to open at start instead of HOME (after an off), or -1 */
int os_resume_app(void)
{
    vars_init();
    int a = vars_resume;
    vars_resume = -1;
    return a >= 0 && a < APP_COUNT ? a : -1;
}

#ifndef M2_HOST
/* BAT1: the OS's own settings, from its RAM (OS 02.20; found from the Power
   Properties screen's code at 0x803A02E4): Auto Power Off is the u32 at
   0xFD8017BC in half-seconds (1200 = 10 min, 7200 = 60 min; the screen writes
   it), Backlight the u8 at 0x8C0B11BC in 30 s steps (1, 2, 6 = 30 s, 1 min,
   3 min; the OS's key loop dims at 60 half-seconds per step). Anything else:
   the OS's defaults (10 min, 30 s). */
static bool os_ram_ok(void)
{
    return !memcmp((void const *)0x80020020, "02.20.0000", 10);
}

int os_dim_ms(void)
{
    int v = os_ram_ok() ? *(volatile uint8_t const *)0x8C0B11BC : 1;
    if(v > 6) v = 1;
    return v * 30000;           /* 0: the OS does not dim */
}

int os_off_ms(void)
{
    uint32_t v = os_ram_ok() ? *(volatile uint32_t const *)0xFD8017BC : 1200;
    if(v < 1200 || v > 7200) v = 1200;
    return (int)v * 500;
}

void os_set_dim_ms(int ms)
{
    /* the OS's setter (0x8029CD54) keeps 30 s x value within Auto Power Off */
    if(os_ram_ok()) *(volatile uint8_t *)0x8C0B11BC = (uint8_t)(ms / 30000);
}

void os_set_off_ms(int ms)
{
    if(os_ram_ok()) *(volatile uint32_t *)0xFD8017BC = (uint32_t)(ms / 500);  /* as the OS's screen writes it */
}

void os_hw_dim(bool dim)
{
    if(dim) backlight_dim();
    else backlight_on();
}

/* PWR1: the OS's PowerOff (lib/power.c). It comes back with the OS's backlight
   level on, as at start: CG100+'s own on top (main.c). No key was scanned while
   the OS had the calculator: one scan now takes in ON (still held, or not), so
   lib's keys are as the old loop below left them (ON's press already seen). */
void os_hw_off(void)
{
    cg_power_wake = os_hw_wake;
    bool ok = cg_power_off_with(os_power_off_message());
    cg_power_wake = NULL;
    if(ok) {
        keys_update();
        if(backlight_init() && os_backlight > 0) backlight_set(os_backlight);
        return;
    }
    /* Any other OS: INP1/BAT1's off, a dark screen with the backlight off and
       the CPU asleep between key scans (not a real off: it still drains) */
    dclear(0x0000);
    dupdate();
    backlight_off();
    /* BAT1: ON only; a scan every OFF_TICK_MS, asleep in between (cg_idle
       also closes the cable link if no cable is in) */
    cg_tick_ms(OFF_TICK_MS);
    keys_update();
    while(1) {
        cg_idle();
        keys_update();
        if(key_pressed(K_ON)) break;
    }
    cg_tick_ms(OS_TICK_MS);
    if(os_hw_wake) os_hw_wake();
    backlight_on();
}
#endif

#if !defined(M2_HOST) && !OS_KEYS_WAIT
#undef key_wait
#undef key_wait_timeout
#undef key_wait_release

static bool held;       /* a release was asked for: no repeats until a fresh press */

void os_keys_released(void) { held = true; }

/* k as key_wait gave it: itself, or -2 for the repeat of a key held since
   before the release */
static int taken(int k)
{
    if(k < 0 || !held) return k;
    if(!key_pressed(k)) return -2;
    held = false;
    return k;
}

/* BAT1: a key wait that starts more than BUSY_MS after the last one ended
   follows a long step: the idle time starts again from now */
#define BUSY_MS 1000
static uint32_t wait_end;
static void wait_start(void)
{
    key_del_repeats = os_extras;        /* KEYS1 (lib/keys.c) */
    os_wait_begin();
    uint32_t now = cg_ms();
    if((int)(now - wait_end) > BUSY_MS) key_at = now;
}
static int wait_done(int k)
{
    wait_end = cg_ms();
    if(k >= 0) m2_blink_key();          /* INP2: the cursor is shown again */
    return os_key_filter(k);
}

/* INP2: the cursor of any input line blinks here (math2d.h, m2_blink), 0.5 s
   off, 0.5 s on, as on the OS; with no cursor drawn since the last key
   (a list, a popup, a result) there is no timer at all */
#define BLINK_MS 500
int os_key_wait(void)
{
    wait_start();
    uint32_t bt = cg_ms();
    while(1) {
        if(boot_key >= 0) { int b = boot_key; boot_key = -1; return wait_done(b); }
        int next = os_idle_next(), t = next;
        bool blink = m2_blink_live();
        int left = BLINK_MS - (int)(cg_ms() - bt);
        if(left < 0) left = 0;
        if(blink && left < next) t = left;
        else blink = false;
        int k = taken(key_wait_timeout(t));
        if(k == -1 && blink) {
            m2_blink_set(!m2_blink.off);
            bt = cg_ms();
            continue;
        }
        if(k == -1) { os_idle_step(); continue; }
        if(k == -2) continue;
        return wait_done(k);
    }
}

int os_key_wait_timeout(int ms)
{
    wait_start();
    uint32_t t0 = cg_ms();
    while(1) {
        if(boot_key >= 0) { int b = boot_key; boot_key = -1; return wait_done(b); }
        int left = ms - (int)(cg_ms() - t0), next = os_idle_next();
        if(left < 0) left = 0;
        int k = taken(key_wait_timeout(next < left ? next : left));
        if(k == -2) continue;
        if(k == -1) {
            if(os_idle_next() == 0) os_idle_step();
            if((int)(cg_ms() - t0) < ms) continue;
        }
        return wait_done(k);
    }
}

/* KEYS1: the capture box's time (capture.c): the first key pressed in it is the next
   key the app gets, as the OS has it */
void os_capture_hold(int ms)
{
    uint32_t t0 = cg_ms();
    int left;
    while((left = ms - (int)(cg_ms() - t0)) > 0) {
        int k = taken(key_wait_timeout(left));
        if(k >= 0 && boot_key < 0) boot_key = k;
    }
}
#elif defined(M2_HOST)
/* KEYS1: the simulator: a key next in the script ends it (the keys come at once there),
   a PAUSE= lets its time pass, the end of the script shows the box */
bool sim_boot_key_next(void);
void os_capture_hold(int ms)
{
    if(sim_boot_key_next()) return;
    key_wait_timeout(ms);
}
#else
void os_capture_hold(int ms) { key_wait_timeout(ms); }      /* (lib's waits: OS_KEYS_WAIT) */
#endif
