/* CG100+: a clone of the fx-CG100's OS as an add-in, started by the loader when you
   press TOOLS on the real HOME screen. Its "Add-ins" app returns 2, which
   tells the loader to show the add-in list (with "Casio OS" to leave). */
#include "os.h"
#include "apps.h"
#include "vars.h"
#include "backlight.h"
#include "theme.h"
#include "settings.h"
#include "batt.h"

bool os_full_screen;
int os_backlight;

int assets_unpack(void);
void rawpack_init(void);

int main(void)
{
    if(!cg_init())
        return 1;
    cg_tick_ms(OS_TICK_MS);   /* BAT1: 62.5 wake-ups a second instead of 250 (os.h) */
    int rc = 0;
    calc_load_settings();
    os_power_on_black();      /* BOOT3: started at power-on: black over the OS's white at once */
    settings_start_sync();    /* BOOT1: the loader's start flag agrees with the setting */
    settings_power_apply();   /* CLK1: Power Mode (Normal: the OS's clock, never touched) */
    assets_unpack();          /* big images, LZ-packed in packed_assets.c */
    rawpack_init();           /* popup panels and System icons (rawpack.c) */
    if(backlight_init() && os_backlight > 0) backlight_set(os_backlight);
    batt_start();             /* BAT2: the battery level, before the first screen (batt.c) */
    vars_save_if_dirty();       /* shared variables: loaded here at start */
    int resume = os_resume_app();   /* INP1: turned off (SHIFT+AC) in an app: open it again */
    if(resume < 0) theme_splash();  /* FEMBOY: its line on HOME's status bar until a key (theme.c) */
    while(1) {
        /* PERF2: no save here: HOME is on the screen at once, and what the app left is written by
           the pause save (keywait.c: 1.5 s with no key, on HOME or in the next app), or below
           when CG100+ is left. (Saving here wrote the whole file before HOME was drawn.) */
        int app = resume >= 0 ? resume : home_run();
        if(resume >= 0) { home_select(resume); resume = -1; }
        if(app == HOME_EXIT)
            break;                  /* back to the loader's add-in list */
        if(app >= HOME_ADDIN) {
            rc = 0x40 + (app - HOME_ADDIN);   /* the loader starts it, then CG100+ again */
            break;
        }
        os_cur_app = app;
        os_next_t next = apps[app].run();
        os_cur_app = -1;
        vars_app_leave();       /* SAVE1: the app's state record (written at the top of the loop) */
        if(next == GO_QUIT)
            break;
    }
    vars_save_log();          /* SAVE1: System's GO_QUIT and the exit popup leave here; BATLOG1: and the
                                 battery log, if the file does not have all of it (RAM is lost now) */
    backlight_restore();      /* the OS's own level again */
    cg_quit();
    return rc;
}
