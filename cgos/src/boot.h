/* BOOT1: the boot screen (boot.c) */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define BOOT_MS 1500            /* how long it runs, the fade included */
#define BOOT_FADE_MS 150        /* the fade into the next screen, at the end */

/* the next screen's row y, as it is shown (theme and all), into dst */
typedef void (*boot_row_fn)(uint16_t *dst, int y);

/* boot_reset(), then boot_frame(t, rect) for t = 0 .. BOOT_MS - BOOT_FADE_MS:
   draws the boot screen as it is t ms in, into gint_vram (the whole panel),
   only where it changed since the last call. rect: that box, x0 y0 x1 y1, ends
   included; returns 0 when nothing changed (the picture stands still). */
void boot_reset(void);
int boot_frame(int t, int rect[4]);
/* the fade: share of the next screen (0..256) now and at the last call;
   next NULL: black */
void boot_fade(int share, int prev, boot_row_fn next);

/* Plays it on the panel (calculator: gint's own drawing, past the theme) and
   returns the key that cut it short, or -1. That key is not used up: the
   caller hands it on (keywait.c), so nothing typed is lost. ON only skips. */
int boot_play(boot_row_fn next);

/* BOOT2: the power-off, in the same style (Sayer, 8 Dec: "the poweroff is
   still the vanilla one"): the boot backwards, under a second. The screen
   fades into the mark at rest, the letters go and the C turns away (the boot
   from its still picture back to 0, twice as fast), the rest fades to black. */
#define BOFF_FADE_MS  220       /* the screen into the mark */
#define BOFF_TURN_MS  600       /* the boot backwards: T_STILL ms of it */
#define BOFF_BLACK_MS 120       /* what is left, to black */
#define BOFF_MS (BOFF_FADE_MS + BOFF_TURN_MS + BOFF_BLACK_MS)

/* boot_off_start(screen): the mark at rest drawn whole into gint_vram (the
   screen's rows are read from screen(dst, y) as shown; NULL: none, it starts
   on the mark). Then boot_off_frame(ms, rect) for ms = 0 .. BOFF_MS:
   - 2: the cross-fade; the frame is boot_off_row(dst, y) for every row
     (gint_vram keeps the mark);
   - 1: drawn into gint_vram, rect the box that changed (the first such frame:
     the whole panel);
   - 0: nothing changed.
   At BOFF_MS gint_vram is black, every pixel. */
void boot_off_start(boot_row_fn screen);
int boot_off_frame(int ms, int rect[4]);
void boot_off_row(uint16_t *dst, int y);

/* Plays it on the panel (as boot_play: past the theme). Returns -1 when it ran
   to the end (gint_vram and the panel black). cancel (Auto Power Off): a key
   ends it at once and is returned (the caller hands it on; -2 for ON, or in
   the simulator, where the key stays in the script); the panel is then
   partway, and the caller puts its screen back. Without cancel (SHIFT AC)
   keys are not looked at: off means off. */
int boot_off_play(boot_row_fn screen, bool cancel);
