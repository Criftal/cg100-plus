/* BAT2: the battery, as the OS shows it.

   The status bar of every Casio screen (and so of every CG100+ screen: the
   bars are pictures scraped from the OS) has the OS's battery icon at (2, 1),
   13 x 19. CG100+ drew it full, always. Now it shows the OS's own state
   (lib/battery.c: the OS's UpdateBatteryState, its thresholds for the battery
   type in System > Battery Settings):

       3, 2, 1    full, half, low: the OS's three icons (white, white, yellow bars)
       17, 18     low batteries: the empty icon with the red outline

   The OS reads the level each time it draws its status bar, and in its key
   loop every 0.5 s. CG100+ reads it at start, after ON, and every BATT_MS in
   the key waits (keywait.c's idle steps): one world switch and two ADC
   readings each time, never on a key. Each frame (theme.c's dupdate, the
   simulator's) puts the icon of the level last read in place of any of the
   OS's four icons at that place, so every screen shows it without being
   redrawn; when the level changes, only the icon's box is sent to the panel.

   18 (dead): the OS's key loop then turns the calculator off at once, with no
   message (PowerOff(0)); CG100+ saves first, then does the same (keywait.c).
   The OS's warning, "Low Batteries!" / "Please Replace", is its BatteryCheck:
   3 s, no key taken, then the screen as it was. The OS shows it only when a
   data link, a Reset or a storage action is asked for (and refuses it): CG100+
   has none of those screens (batt_check() is there for when it does). With
   CG100+'s extras on, it also shows it once when the batteries first read low
   (17 or 18) since start or ON, so a student knows before the calculator goes
   off; with them off (SIM_VANILLA) there is none, as on the OS. */
#include "os.h"
#include "batt.h"
#include "theme.h"
#include "osfont.h"
#include "batlog.h"
#include <stdlib.h>
#include <string.h>

#define BATT_MS 10000

int batt_level;                 /* the state last read; 0 before (the pictures' full icon stays) */
static bool started, warned;
static uint32_t read_at;

/* the OS's icons (OS 02.20 0x80717EB8 + 133 n: 4-bit, its palette 0x803EC120) */
static char const icon_rows[4][19][14] = {
    {   /* 3 (0x80717EB8) */
        "...WWWWWWW...",
        "...W.....W...",
        "WWWW.....WWWW",
        "W....WWW....W",
        "W....WWW....W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W...........W",
        "W...........W",
        "WWWWWWWWWWWWW",
    },
    {   /* 2 (0x80717F3D) */
        "...WWWWWWW...",
        "...W.....W...",
        "WWWW.....WWWW",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W..WWWWWWW..W",
        "W...........W",
        "W...........W",
        "WWWWWWWWWWWWW",
    },
    {   /* 1 (0x80717FC2) */
        "...WWWWWWW...",
        "...W.....W...",
        "WWWW.....WWWW",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W...........W",
        "W..YYYYYYY..W",
        "W..YYYYYYY..W",
        "W..YYYYYYY..W",
        "W..YYYYYYY..W",
        "W...........W",
        "W...........W",
        "WWWWWWWWWWWWW",
    },
    {   /* 17, 18: low batteries (0x80718047) */
        "...WWWWWWW...",
        "...WRRRRRW...",
        "WWWWR...RWWWW",
        "WRRRR...RRRRW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WR.........RW",
        "WRRRRRRRRRRRW",
        "WWWWWWWWWWWWW",
    },
};

static uint16_t colour(char c)
{
    return c == 'W' ? 0xFFFF : c == 'Y' ? 0xFFE0 : c == 'R' ? 0xF800 : 0x0000;
}

static int icon_of(int level)
{
    return level == 3 ? 0 : level == 2 ? 1 : level == 1 ? 2 : level == 17 || level == 18 ? 3 : -1;
}

static uint16_t *box(void)
{
    return gint_vram + DWIDTH * (FR_Y + BATT_Y) + FR_X + BATT_X;
}

static bool is_icon(uint16_t const *p, int i)
{
    for(int r = 0; r < BATT_H; r++)
        for(int c = 0; c < BATT_W; c++)
            if(p[DWIDTH * r + c] != colour(icon_rows[i][r][c])) return false;
    return true;
}

bool batt_frame(void)
{
    int want = icon_of(batt_level);
    if(want < 0) return false;
    uint16_t *p = box();
    for(int i = 0; i < 4; i++) {
        if(!is_icon(p, i)) continue;
        if(i == want) return false;
        for(int r = 0; r < BATT_H; r++)
            for(int c = 0; c < BATT_W; c++)
                p[DWIDTH * r + c] = colour(icon_rows[want][r][c]);
        return true;
    }
    return false;
}

void batt_icon(int x, int y, int level)
{
    int i = icon_of(level);
    if(i < 0) return;
    for(int r = 0; r < BATT_H; r++)
        for(int c = 0; c < BATT_W; c++)
            gint_vram[DWIDTH * (y + r) + x + c] = colour(icon_rows[i][r][c]);
}

static void take(int level)
{
    read_at = cg_ms();
    if(!level) return;                  /* not readable now: the last one stays */
    batt_level = level;
}

void batt_start(void)
{
    started = true;
    take(os_batt_known() ? os_batt_read() : 0);
    batlog_start();             /* BATLOG1: the battery log's first entry (batlog.c) */
}

int batt_next(void)
{
    if(!started || !os_batt_known()) return -1;
    int left = BATT_MS - (int)(cg_ms() - read_at);
    return left > 0 ? left : 0;
}

/* the warning sign (gt_graph.c's and fn_dist.c's, the same picture) */
static int8_t const sign[19][3] = {
    {3,-1,-1}, {5,2,-1}, {7,4,-1}, {7,6,-1}, {8,6,0}, {8,7,1}, {9,7,1}, {9,8,1}, {9,8,1}, {9,8,1},
    {9,8,0}, {9,8,-1}, {9,7,0}, {8,7,1}, {8,6,0}, {7,6,-1}, {7,4,-1}, {5,2,-1}, {3,-1,-1},
};

/* the OS's dialog (0x802B5198): its Warning box with string 0x118 and 0x119,
   held 3 s (3000 x its 1 ms delay), no key taken, the key buffer emptied,
   then the screen it saved */
void batt_warning(void)
{
    size_t n = (size_t)DWIDTH * DHEIGHT * sizeof *gint_vram;
    uint16_t *keep = malloc(n);
    if(keep) memcpy(keep, gint_vram, n);
    uint16_t dot = theme_dim_colour();
    for(int y = 24; y < FR_H; y++) {
        uint16_t *row = gint_vram + DWIDTH * (FR_Y + y) + FR_X;
        for(int x = y & 1; x < FR_W; x += 2) row[x] = dot;
    }
    popup_frame(35, BATT_WARN_H);
    for(int r = 0; r < 19; r++)
        for(int k = -9; k <= 9; k++) {
            int d = k < 0 ? -k : k;
            if(d > sign[r][0]) continue;
            gint_vram[DWIDTH * (OS_Y + 43 + r) + OS_X + 141 + k] =
                d > sign[r][1] || d <= sign[r][2] ? OS_BLACK : 0xffe0;
        }
    os_text(OS_X + 157, OS_Y + 45, OSF_MENU, OS_BLACK, "Warning");
    for(int x = 32; x <= 344; x += 2) gint_vram[DWIDTH * (OS_Y + 71) + OS_X + x] = OS_BLACK;
    os_text(OS_X + 43, OS_Y + 76, OSF_MENU, OS_BLACK, "Low Batteries!");
    os_text(OS_X + 43, OS_Y + 94, OSF_MENU, OS_BLACK, "Please Replace");
    dupdate();
    os_batt_hold(3000);
    if(keep) { memcpy(gint_vram, keep, n); free(keep); }
    dupdate();
}

bool batt_check(void)
{
    if(batt_level != 17 && batt_level != 18) return false;
    batt_warning();
    return !os_batt_external();
}

void batt_step(void)
{
    if(batt_next() != 0) return;
    int was = batt_level;
    take(os_batt_read());
    if(batt_level == was) return;
    if(batt_frame())
        cg_update_rect(FR_X + BATT_X, FR_Y + BATT_Y, FR_X + BATT_X + BATT_W - 1, FR_Y + BATT_Y + BATT_H - 1);
    bool low = batt_level == 17 || batt_level == 18;
    if(low && !warned && os_extras) { warned = true; batt_warning(); }
    if(batt_level == 18) os_power_off_dead();
}

void batt_after_on(void)
{
    /* the OS's PowerOff set its state back to full: read it again at the
       next key wait (not here: a dead battery would turn it off again from
       inside the off) */
    warned = false;
    read_at = cg_ms() - BATT_MS;
    if(batt_level) batt_level = 3;      /* as the OS's state (PowerOff sets it to 3) */
}

#ifndef M2_HOST
#include "battery.h"
#include "backlight.h"
bool os_batt_known(void) { return cg_battery_known(); }
int os_batt_read(void) { return cg_battery_level(); }
int os_batt_type(void) { return cg_battery_type(); }
bool os_batt_set_type(int t) { return cg_battery_set_type(t); }
/* the OS's BatteryCheck refuses nothing on external power: port 0xA4050162 bit 1
   (0x8029434C, read only) */
bool os_batt_external(void) { return (*(volatile uint8_t const *)0xA4050162 & 2) != 0; }
void os_batt_hold(int ms)
{
    cg_sleep_ms(ms);
    keys_update();              /* what was pressed meanwhile is taken in and dropped */
    key_wait_release();
}
#endif
