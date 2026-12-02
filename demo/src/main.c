/* Base test: one screen per piece of the shared library (../../lib/cg.h).
   Run each screen once on the calculator after changing the library. */

#include "cg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern bopti_image_t img_ball;   /* assets/ball.png: 4 frames of 24 x 24 */

//--- Keys ---

static void screen_keys(void)
{
    int last = -1, presses = 0, repeats = 0;
    uint32_t back_since = 0;

    while(1) {
        keys_update();
        int k = key_any_pressed();
        if(k >= 0) {
            last = k;
            presses++;
        }
        if(last >= 0 && key_repeat(last) && !key_pressed(last))
            repeats++;

        /* BACK is a key to test too: hold it for a second to leave */
        if(key_pressed(K_BACK))
            back_since = cg_ms();
        if(key_down(K_BACK) && cg_ms() - back_since > 1000)
            break;

        ui_frame("Keys");
        text(12, 36, CG_FG, &font_m, "Press any key.");
        if(last >= 0) {
            text(12, 64, CG_FG, &font_l, "%s", key_name(last));
            text(12, 94, CG_DIM, &font_m, "code %02X    %s", last,
                 key_down(last) ? "held" : "released");
        }
        text(12, 124, CG_FG, &font_m, "presses %d    repeats %d", presses, repeats);

        /* Everything held right now */
        int x = 12;
        for(int row = 0; row < 10; row++)
            for(int col = 0; col < 8; col++) {
                int code = (row << 4) | (7 - col);
                if(key_down(code) && x < DWIDTH - 60)
                    x = text(x, 150, CG_ACCENT, &font_m, "%s  ", key_name(code));
            }
        ui_hint("Hold BACK for 1 s: leave");
        dupdate();
        cg_sleep_ms(10);
    }
}

//--- Sprites ---

typedef struct { int x, y, dx, dy, phase; } ball_t;

static void screen_sprites(void)
{
    enum { MAX = 200, SIZE = 24 };
    ball_t *balls = malloc(MAX * sizeof *balls);
    if(!balls) {
        ui_message("Sprites", "Out of memory.");
        return;
    }
    for(int i = 0; i < MAX; i++) {
        balls[i].x = (rand() % (DWIDTH - SIZE)) << 4;
        balls[i].y = (30 + rand() % (DHEIGHT - 50 - SIZE)) << 4;
        balls[i].dx = (rand() % 49) - 24;
        balls[i].dy = (rand() % 49) - 24;
        balls[i].phase = rand() % 4;
    }

    int count = 20, frames = 0, fps = 0, frame = 0;
    uint32_t mark = cg_ms();

    while(1) {
        keys_update();
        if(key_pressed(K_BACK))
            break;
        if(key_repeat(K_UP) && count < MAX)  count += 10;
        if(key_repeat(K_DOWN) && count > 10) count -= 10;

        for(int i = 0; i < count; i++) {
            ball_t *b = &balls[i];
            b->x += b->dx;
            b->y += b->dy;
            if(b->x < 0 || b->x > (DWIDTH - SIZE) << 4)          b->dx = -b->dx, b->x += b->dx;
            if(b->y < 28 << 4 || b->y > (DHEIGHT - 18 - SIZE) << 4) b->dy = -b->dy, b->y += b->dy;
        }

        ui_frame("Sprites");
        for(int i = 0; i < count; i++) {
            int f = ((frame >> 3) + balls[i].phase) & 3;
            dsubimage(balls[i].x >> 4, balls[i].y >> 4, &img_ball,
                      f * SIZE, 0, SIZE, SIZE, DIMAGE_NONE);
        }
        text_right(DWIDTH - 8, 4, C_WHITE, &font_m, "%d sprites   %d fps", count, fps);
        ui_hint("Up / down: more or fewer     BACK: leave");
        dupdate();

        frame++;
        frames++;
        if(cg_ms() - mark >= 1000) {
            fps = frames;
            frames = 0;
            mark = cg_ms();
        }
    }
    free(balls);
}

//--- Fonts ---

static void screen_fonts(void)
{
    ui_frame("Fonts");
    int y = 32;
    text(12, y, CG_FG, &font_s, "font_s  The quick brown fox, 0123456789");
    y += text_height(&font_s) + 4;
    text(12, y, CG_FG, &font_m, "font_m  The quick brown fox, 0123456789");
    y += text_height(&font_m) + 4;
    text(12, y, CG_FG, &font_l, "font_l  Quick fox 0123");
    y += text_height(&font_l) + 4;
    text(12, y, CG_FG, &font_mono, "font_mono  if(x[i] >= 0) { n += 1; }");
    y += text_height(&font_mono) + 8;
    text(12, y, CG_FG, &font_m, "x² + 3x − 4 ≤ 0    θ = π/3    √2 ≈ 1.414");
    y += text_height(&font_m) + 3;
    text(12, y, CG_FG, &font_m, "α β γ Δ Σ λ μ σ ω   ∫ ∑ ∞ ≠ ≥ → ± × ÷ °");
    y += text_height(&font_m) + 6;
    text_wrap(12, y, DWIDTH - 24, CG_DIM, &font_s,
        "Wrapped text: this sentence is longer than the screen is wide, so "
        "text_wrap() breaks it between words and carries on below.");
    ui_hint("OK: continue");
    dupdate();
    while(1) {
        int k = key_wait();
        if(k == K_OK || k == K_EXE || k == K_BACK)
            break;
    }
    key_wait_release();
}

//--- Save file ---

typedef struct { uint32_t count; uint32_t last_ms; } save_t;

static void screen_save(void)
{
    static char const name[] = "CGTEST.SAV";
    char status[96] = "Nothing done yet.";
    save_t s = { 0, 0 };
    bool loaded = false;

    if(!ui_confirm("Save file",
        "This test reads and writes CGTEST.SAV in the calculator's storage. "
        "It is the first time this add-in calls the OS.\n\nRun it?"))
        return;

    while(1) {
        if(!loaded) {
            int rc = save_read(name, &s, sizeof s);
            if(rc == (int)sizeof s)
                snprintf(status, sizeof status, "Loaded: count %u.", (unsigned)s.count);
            else if(rc == -1) {
                s.count = 0;
                snprintf(status, sizeof status, "No save yet (first run).");
            }
            else {
                s.count = 0;
                snprintf(status, sizeof status, "Load failed: error %d.", rc);
            }
            loaded = true;
        }

        cg_protect_t p = cg_protect_info();
        ui_frame("Save file");
        text(12, 36, CG_FG, &font_l, "Count: %u", (unsigned)s.count);
        text(12, 66, CG_FG, &font_m, "%s", status);
        text(12, 96, CG_DIM, &font_s, "OS calls %d    code pages %d, pinned %d%s",
             p.os_calls, p.pages, p.pinned, p.safe_start ? " (safe start)" : "");
        text(12, 111, CG_DIM, &font_s, "pages put back %d    reloaded on demand %d",
             p.repairs, p.misses);
        text_wrap(12, 134, DWIDTH - 24, CG_FG, &font_s,
            "OK adds 1 and saves. Leave the add-in, start it again: the count "
            "must still be there.");
        ui_hint("OK: add 1 and save     DEL: delete the file     BACK: leave");
        dupdate();

        int k = key_wait();
        if(k == K_BACK)
            break;
        if(k == K_OK || k == K_EXE) {
            s.count++;
            s.last_ms = cg_ms();
            int rc = save_write(name, &s, sizeof s);
            if(rc == 0) {
                save_t check = { 0, 0 };
                int rd = save_read(name, &check, sizeof check);
                if(rd == (int)sizeof check && check.count == s.count)
                    snprintf(status, sizeof status, "Saved and read back: count %u.",
                             (unsigned)s.count);
                else
                    snprintf(status, sizeof status, "Saved, but read back failed: %d.", rd);
            }
            else
                snprintf(status, sizeof status, "Save failed: error %d.", rc);
            key_wait_release();
        }
        if(k == K_DEL) {
            int rc = file_delete(name);
            snprintf(status, sizeof status, rc == 0 ? "File deleted." : "Delete failed: %d.", rc);
            s.count = 0;
            key_wait_release();
        }
    }
}

//--- Casio fonts (probe) ---

/* Asks the OS to draw its own fonts into its own screen buffer, which the
   laptop then reads with `cg100-remote osshot`. First step towards using
   Casio's fonts in our add-ins. OS 02.20 addresses, checked against the OS
   image (casiowin.yaml in ~/dev/mpm-0220). */
#include <gint/gint.h>

typedef void (*os_print_t)(int *x, int *y, char const *str, int mode, int xlimit,
    int zero1, int zero2, int fg, int bg, int writeflag, int zero3);
typedef void (*os_minimini_t)(int *x, int *y, char const *str, int mode1,
    int color3bit, int mode2);

static int os_font_probe(void)
{
    void (*allclr)(void) = (void *)0x8007b998;         /* Bdisp_AllClr_VRAM */
    os_print_t printmini = (void *)0x80078040;          /* PrintMini */
    os_print_t mmprint_ref = (void *)0x801e6d08;        /* MMPrintRef */
    os_minimini_t minimini = (void *)0x80077178;        /* PrintMiniMini */

    static char const *const rows[] = {
        " !\"#$%&'()*+,-./0123456789:;<=>?",
        "@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_",
        "`abcdefghijklmnopqrstuvwxyz{|}~",
    };
    allclr();
    int y0 = 2;
    for(int i = 0; i < 3; i++) {
        int x = 2, y = y0;
        printmini(&x, &y, rows[i], 0x42, -1, 0, 0, 0x0000, -1, 1, 0);
        y0 += 20;
    }
    for(int i = 0; i < 3; i++) {
        int x = 2, y = y0;
        mmprint_ref(&x, &y, rows[i], 0x42, -1, 0, 0, 0x0000, -1, 1, 0);
        y0 += 26;
    }
    for(int i = 0; i < 3; i++) {
        int x = 2, y = y0;
        minimini(&x, &y, rows[i], 0x40, 0, 0);
        y0 += 12;
    }
    return 0;
}

static void screen_casio_fonts(void)
{
    if(!ui_confirm("Casio fonts",
        "Asks the OS to draw its own fonts into its own screen buffer, for the "
        "laptop to read. Nothing changes on this screen. First try: it may "
        "restart the calculator.\n\nRun it?"))
        return;
    gint_world_switch(GINT_CALL(os_font_probe));
    ui_message("Casio fonts", "Drawn. Read it from the laptop with:\ncg100-remote osshot");
}

//--- System ---

static void screen_system(void)
{
    cg_protect_t p = cg_protect_info();
    ui_frame("System");
    int y = 36, step = text_height(&font_m) + 3;
    text(12, y, CG_FG, &font_m, "OS %s", cg_os_version());                      y += step;
    text(12, y, CG_FG, &font_m, "Free memory %u KiB", (unsigned)(cg_ram_free() >> 10)); y += step;
    text(12, y, CG_FG, &font_m, "Add-in size %u KiB", (unsigned)(cg_image_size() >> 10)); y += step;
    text(12, y, CG_FG, &font_m, "Code pages %d, pinned %d%s", p.pages, p.pinned,
         p.safe_start ? " (safe start)" : "");                                   y += step;
    text(12, y, CG_FG, &font_m, "Running for %u s", (unsigned)(cg_ms() / 1000)); y += step;
    text_wrap(12, y + 6, DWIDTH - 24, CG_DIM, &font_s,
        "Emergency exit from any add-in built on this base: hold SHIFT + 7 + 3 + AC for 2 seconds.");
    ui_hint("OK: continue");
    dupdate();
    while(1) {
        int k = key_wait();
        if(k == K_OK || k == K_EXE || k == K_BACK)
            break;
    }
    key_wait_release();
}

int main(void)
{
    cg_trace = true;
    if(!cg_init())
        return 1;

    static char const *const items[] = {
        "Keys", "Sprites", "Fonts", "Save file", "System", "Casio fonts", "Quit",
    };
    int pick = 0;
    while(1) {
        pick = ui_menu("Base test", items, 7, pick);
        if(pick < 0 || pick == 6)
            break;
        if(pick == 0) screen_keys();
        if(pick == 1) screen_sprites();
        if(pick == 2) screen_fonts();
        if(pick == 3) screen_save();
        if(pick == 4) screen_system();
        if(pick == 5) screen_casio_fonts();
    }

    cg_quit();
    return 0;
}
