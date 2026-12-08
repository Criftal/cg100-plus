/* BOOT1 (boot1test.py): the boot screen's renderer alone (src/boot.c, built
   with BOOT_NO_PLAY: no clock, no keys, no display).
   1. Drawn only where it changed, frame after frame, it is the picture drawn
      whole at that moment: exactly once it stands still (T_STILL), within one
      colour step before (the glow comes up a quarter of the rows a frame).
   2. It stands still: boot_frame returns 0 after T_STILL, and draws nothing.
   3. The fade ends on the next screen exactly, in uneven steps too.
   Prints one line per check, "ok" or "FAIL". */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define DWIDTH 396
#define DHEIGHT 224
uint16_t gint_vram[DWIDTH * DHEIGHT];
#define CGOS_H                  /* (os.h left out: the renderer needs none of it) */
#include "../src/boot.c"

static uint16_t inc[DWIDTH * DHEIGHT];
static int chdiff(uint16_t a, uint16_t b)
{
    int d1 = abs((a >> 11) - (b >> 11)), d2 = abs(((a >> 5) & 63) - ((b >> 5) & 63)), d3 = abs((a & 31) - (b & 31));
    int m = d1 > d2 ? d1 : d2;
    return m > d3 ? m : d3;
}
static uint16_t const *nextpic;
static void next_row(uint16_t *dst, int y) { memcpy(dst, nextpic + y * DWIDTH, DWIDTH * 2); }

int main(void)
{
    int rect[4], bad = 0;
    for(int step = 16; step <= 37; step += 21) {
        int n = 0, worst = 0, badf = 0;
        for(int t = 0; t < BOOT_MS - BOOT_FADE_MS; t += step) {
            boot_reset();
            for(int s = 0; s <= t; s += step) boot_frame(s, rect);
            if(t >= T_STILL) for(int k = 0; k < 8; k++) boot_frame(t, rect);
            memcpy(inc, gint_vram, sizeof inc);
            memset(gint_vram, 0x55, sizeof gint_vram);
            boot_reset();
            boot_frame(t, rect);
            int d = 0, m = 0;
            for(int i = 0; i < DWIDTH * DHEIGHT; i++)
                if(inc[i] != gint_vram[i]) { d++; int c = chdiff(inc[i], gint_vram[i]); if(c > m) m = c; }
            if(m > worst) worst = m;
            if((t >= T_STILL && d) || m > 1) badf++;
            n++;
        }
        printf("%s frames every %d ms: drawn by changes = drawn whole (%d of %d; still frames exact, others within %d step)\n",
               badf ? "FAIL" : "ok", step, n - badf, n, worst);
        bad += badf != 0;
    }
    /* 2. still */
    boot_reset();
    int last = 1, drawn = 0;
    for(int t = 0; t <= BOOT_MS - BOOT_FADE_MS; t += 16) last = boot_frame(t, rect);
    memcpy(inc, gint_vram, sizeof inc);
    for(int k = 0; k < 4; k++) drawn += boot_frame(BOOT_MS - BOOT_FADE_MS, rect);
    bool same = !memcmp(inc, gint_vram, sizeof inc);
    printf("%s it stands still before the fade (last frame %d, %d more drawn, picture %s)\n",
           !last && !drawn && same ? "ok" : "FAIL", last, drawn, same ? "the same" : "changed");
    bad += !(!last && !drawn && same);
    /* 3. fades */
    static uint16_t pic[DWIDTH * DHEIGHT];
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) pic[i] = (uint16_t)(i * 2654435761u >> 7);
    nextpic = pic;
    int shares[] = { 7, 40, 41, 130, 200, 256 }, prev = 0;
    for(int i = 0; i < 6; i++) { boot_fade(shares[i], prev, next_row); prev = shares[i]; }
    bool f1 = !memcmp(gint_vram, pic, sizeof pic);
    boot_reset();
    for(int t = 0; t <= BOOT_MS - BOOT_FADE_MS; t += 16) boot_frame(t, rect);
    boot_fade(128, 0, NULL);
    boot_fade(256, 128, NULL);
    bool f2 = true;
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) f2 &= gint_vram[i] == 0;
    printf("%s the fade ends on the next screen exactly (a picture: %s; black: %s)\n", f1 && f2 ? "ok" : "FAIL",
           f1 ? "yes" : "no", f2 ? "yes" : "no");
    bad += !(f1 && f2);
    return bad != 0;
}
