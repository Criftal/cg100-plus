/* BOOT2 (boot2test.py): the power-off animation's renderer alone (src/boot.c,
   built with BOOT_NO_PLAY: no clock, no keys, no display).
   1. The cross-fade: its first frame is the screen exactly, its last the mark
      at rest exactly, and every row in between lies between the two.
   2. The boot backwards: drawn only where it changed, frame after frame, it
      is the picture drawn whole at that moment (within a few colour steps:
      the glow follows a quarter of the rows a frame), at 16 and 37 ms steps.
   3. The end: gint_vram black, every pixel, whatever the steps.
   4. Without a screen (no memory for it): it starts on the mark, and ends black.
   Prints one line per check, "ok" or "FAIL". */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define DWIDTH 396
#define DHEIGHT 224
uint16_t gint_vram[DWIDTH * DHEIGHT];
#define CGOS_H
#include "../src/boot.c"

static uint16_t inc[DWIDTH * DHEIGHT], mark[DWIDTH * DHEIGHT], scr[DWIDTH * DHEIGHT], row[DWIDTH];
static int chdiff(uint16_t a, uint16_t b)
{
    int d1 = abs((a >> 11) - (b >> 11)), d2 = abs(((a >> 5) & 63) - ((b >> 5) & 63)), d3 = abs((a & 31) - (b & 31));
    int m = d1 > d2 ? d1 : d2;
    return m > d3 ? m : d3;
}
static void scr_row(uint16_t *dst, int y) { memcpy(dst, scr + y * DWIDTH, DWIDTH * 2); }
static bool all_black(void)
{
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) if(gint_vram[i]) return false;
    return true;
}

int main(void)
{
    int r[4], bad = 0;
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) scr[i] = (uint16_t)(i * 2654435761u >> 9) | 0x8410;
    boot_reset();
    boot_frame(T_STILL, r);
    memcpy(mark, gint_vram, sizeof mark);

    /* 1. cross-fade */
    memset(gint_vram, 0x55, sizeof gint_vram);
    boot_off_start(scr_row);
    bool kept = !memcmp(gint_vram, mark, sizeof mark), first = true, last = true, between = true;
    int k0 = boot_off_frame(0, r);
    for(int y = 0; y < DHEIGHT; y++) { boot_off_row(row, y); first &= !memcmp(row, scr + y * DWIDTH, sizeof row); }
    int kmid = boot_off_frame(BOFF_FADE_MS / 2, r);
    for(int y = 0; y < DHEIGHT; y++) {
        boot_off_row(row, y);
        for(int x = 0; x < DWIDTH; x++) {
            uint16_t a = scr[y * DWIDTH + x], b = mark[y * DWIDTH + x], c = row[x];
            for(int sh = 0; sh < 16; sh += 5) {
                int w = sh == 5 ? 63 : 31, ca = (a >> sh) & w, cb = (b >> sh) & w, cc = (c >> sh) & w;
                int lo = ca < cb ? ca : cb, hi = ca < cb ? cb : ca;
                if(cc < lo || cc > hi) between = false;
                if(sh == 5) sh++;
            }
        }
    }
    boot_off_frame(BOFF_FADE_MS - 1, r);
    for(int y = 0; y < DHEIGHT; y++) { boot_off_row(row, y); last &= chdiff(row[0], mark[y * DWIDTH]) <= 1; }
    int k1 = boot_off_frame(BOFF_FADE_MS, r);
    bool whole = k1 == 1 && r[0] == 0 && r[1] == 0 && r[2] == DWIDTH - 1 && r[3] == DHEIGHT - 1;
    bool ok = kept && k0 == 2 && kmid == 2 && first && between && last && whole;
    printf("%s cross-fade: the mark at rest drawn first, the screen at 0 ms exactly, in between, then the mark, sent whole"
           " (%d %d %d %d %d %d %d)\n", ok ? "ok" : "FAIL", kept, k0, first, between, last, whole, k1);
    bad += !ok;

    /* 2. backwards */
    for(int step = 16; step <= 37; step += 21) {
        int n = 0, worst = 0, badf = 0;
        for(int ms = 0; ms < BOFF_FADE_MS + BOFF_TURN_MS; ms += step) {
            if(ms < BOFF_FADE_MS) continue;     /* (frames on the step's own times, as the player's) */
            boot_off_start(scr_row);
            for(int s = 0; s <= ms; s += step) boot_off_frame(s, r);
            memcpy(inc, gint_vram, sizeof inc);
            int t = T_STILL - (int)((int64_t)T_STILL * (ms - BOFF_FADE_MS) / BOFF_TURN_MS);
            memset(gint_vram, 0x55, sizeof gint_vram);
            boot_reset();
            boot_frame(t, r);
            int m = 0;
            for(int i = 0; i < DWIDTH * DHEIGHT; i++) { int c = chdiff(inc[i], gint_vram[i]); if(c > m) m = c; }
            if(m > worst) worst = m;
            if(m > 3) badf++;
            n++;
        }
        printf("%s backwards, frames every %d ms: drawn by changes = drawn whole within 3 steps (%d of %d; worst %d)\n",
               badf ? "FAIL" : "ok", step, n - badf, n, worst);
        bad += badf != 0;
    }

    /* 3. the end */
    int steps[] = { 16, 23, 37, 61, 200 };
    for(int i = 0; i < 5; i++) {
        boot_off_start(scr_row);
        int s;
        for(s = 0; s < BOFF_MS; s += steps[i]) boot_off_frame(s, r);
        boot_off_frame(BOFF_MS, r);
        bool b = all_black();
        printf("%s the end, frames every %d ms: every pixel black\n", b ? "ok" : "FAIL", steps[i]);
        bad += !b;
    }
    /* the end within the fade: the last frame before BOFF_MS is not black yet, BOFF_MS is */
    boot_off_start(scr_row);
    for(int s = 0; s <= BOFF_MS - 30; s += 16) boot_off_frame(s, r);
    bool notyet = !all_black();
    boot_off_frame(BOFF_MS, r);
    ok = notyet && all_black() && r[2] == DWIDTH - 1;
    printf("%s the fade to black: not black 30 ms before the end, black at the end, sent whole\n", ok ? "ok" : "FAIL");
    bad += !ok;

    /* 4. no screen */
    memset(gint_vram, 0x55, sizeof gint_vram);
    boot_off_start(NULL);
    int f = boot_off_frame(0, r);
    ok = f == 1 && r[2] == DWIDTH - 1 && !memcmp(gint_vram, mark, sizeof mark);
    for(int s = 16; s <= BOFF_MS; s += 16) boot_off_frame(s, r);
    boot_off_frame(BOFF_MS, r);
    ok &= all_black();
    printf("%s no screen: it starts on the mark (sent whole) and ends black\n", ok ? "ok" : "FAIL");
    bad += !ok;
    return bad != 0;
}
