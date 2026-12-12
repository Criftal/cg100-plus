/* BOOT1/BOOT3 (boot1test.py): the mark at rest's renderer alone (src/boot.c,
   built with BOOT_NO_PLAY). BOOT3 took the boot screen out; the mark at rest
   is kept: it is the power-off's still.
   1. It is boot2's mark at rest exactly (the picture's FNV-1a hash).
   2. It draws every pixel of the panel.
   3. Drawn again over something else, it is the same.
   4. Its two boxes (the C, the wordmark) hold all of the mark: outside them
      every pixel is the glow's alone (the power-off's squash relies on it).
   5. The boxes are inside the panel and apart.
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

#define BOOT2_STILL 0xe61ff4a5u /* boot2's T_STILL frame (8 Dec), as drawn by its boot_frame */
static uint16_t first[W * H];

static uint32_t fnv(uint16_t const *p)
{
    uint32_t h = 2166136261u;
    for(int i = 0; i < W * H; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

int main(void)
{
    int bad = 0;
    memset(gint_vram, 0x55, sizeof gint_vram);
    boot_still();
    uint32_t h = fnv(gint_vram);
    printf("%s it is boot2's mark at rest exactly (hash %08x)\n", h == BOOT2_STILL ? "ok" : "FAIL", h);
    bad += h != BOOT2_STILL;
    int left = 0;
    for(int i = 0; i < W * H; i++) left += gint_vram[i] == 0x5555;
    printf("%s it draws every pixel of the panel (%d left as they were)\n", left ? "FAIL" : "ok", left);
    bad += left != 0;
    memcpy(first, gint_vram, sizeof first);
    for(int i = 0; i < W * H; i++) gint_vram[i] = (uint16_t)(i * 2654435761u >> 9);
    boot_still();
    bool same = !memcmp(first, gint_vram, sizeof first);
    printf("%s drawn again over another picture, it is the same\n", same ? "ok" : "FAIL");
    bad += !same;
    int outside = 0;
    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++) {
            bool in = false;
            for(int b = 0; b < 2; b++)
                in |= x >= mark_box[b][0] && x < mark_box[b][2] && y >= mark_box[b][1] && y < mark_box[b][3];
            if(!in && gint_vram[y * W + x] != bglut[(gx[x] * gy[y]) >> 10][bayer[y & 3][x & 3]]) outside++;
        }
    printf("%s its boxes hold all of the mark: outside them only the glow (%d pixels not)\n", outside ? "FAIL" : "ok", outside);
    bad += outside != 0;
    bool inpanel = true;
    for(int b = 0; b < 2; b++)
        inpanel &= mark_box[b][0] >= 0 && mark_box[b][1] >= 0 && mark_box[b][2] <= W && mark_box[b][3] <= H
                   && mark_box[b][0] < mark_box[b][2] && mark_box[b][1] < mark_box[b][3];
    bool apart = mark_box[0][2] <= mark_box[1][0];
    printf("%s the boxes are inside the panel and apart (the C %d,%d..%d,%d; the wordmark %d,%d..%d,%d)\n",
           inpanel && apart ? "ok" : "FAIL", mark_box[0][0], mark_box[0][1], mark_box[0][2], mark_box[0][3],
           mark_box[1][0], mark_box[1][1], mark_box[1][2], mark_box[1][3]);
    bad += !(inpanel && apart);
    return bad != 0;
}
