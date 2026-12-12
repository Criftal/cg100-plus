/* BOOT1/BOOT3: the mark at rest, and CG100+'s power-off (boot.c) */
#pragma once
#include <stdint.h>
#include <stdbool.h>

/* the mark at rest (the C, the wordmark, the glow, on black), drawn whole into
   gint_vram, in the brand's colours */
void boot_still(void);

/* BOOT3: the power-off (Sayer, 9 Dec: "the still image, and then a crt close,
   like the power off on old tvs, but red"): the screen cuts to the mark at
   rest, it is held, then it squashes to a line, the line shrinks to a dot,
   the dot fades, black. */
#define OFF_FRAME_MS  16        /* a frame a tick (OS_TICK_MS): 62.5 a second */
#define OFF_HOLD_MS   300       /* the still */
#define OFF_SQUASH_MS 140       /* the picture to a line */
#define OFF_BEAT_MS   48        /* the line */
#define OFF_SHRINK_MS 144       /* the line to a dot */
#define OFF_DOT_MS    320       /* the dot lingers and fades */
#define OFF_MS (OFF_HOLD_MS + OFF_SQUASH_MS + OFF_BEAT_MS + OFF_SHRINK_MS + OFF_DOT_MS)

/* off_begin(still): the still (as boot_still drew it) is read from there.
   Then off_frame(ms, out, rows) for ms = 0 .. OFF_MS, rising: draws that
   moment into out (a whole panel, 396 x 224), only the rows that change from
   the frame before; returns 1 and those rows [rows[0], rows[1]) (4 at a
   time), or 0 when nothing changes. The first call is the still, whole (all
   rows: the panel showed the screen); at OFF_MS out is black, every pixel.
   off_begin takes 87 KB for its tables (false: none to be had), off_end
   gives them back. */
bool off_begin(uint16_t const *still);
void off_end(void);
int off_frame(int ms, uint16_t *out, int rows[2]);

/* Plays it on the panel (past the theme). Returns -1 when it ran to the end
   (the panel black). cancel (Auto Power Off): a key ends it at once and is
   returned (the caller hands it on; -2 for ON, or in the simulator, where the
   key stays in the script); the panel is then partway, and the caller puts
   its screen back. Without cancel (SHIFT AC) keys are not looked at: off
   means off. */
int boot_off_play(bool cancel);
