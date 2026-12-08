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
