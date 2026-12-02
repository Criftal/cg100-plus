/* The newest frame, doubled, into a 396-wide RGB565 buffer. VRAM is not
   cached: each source pixel is two 32-bit writes (two screen pixels in two
   rows). Here so that tools/simbench measures the same code. */
#ifndef BA_BLIT_H
#define BA_BLIT_H

#include "codec.h"

#define BA_SCREEN_W 396

typedef uint32_t __attribute__((may_alias)) ba_pixel_pair_t;

/* out: the top left pixel of the 296 x 222 video, 4-byte aligned */
static inline void ba_blit(ba_decoder_t const *d, uint16_t *out)
{
    ba_pixel_pair_t *line = (ba_pixel_pair_t *)out;
    for(int y = 0; y < BA_H; y++) {
        uint8_t const *row = ba_row(d, y);
        ba_pixel_pair_t *below = line + BA_SCREEN_W / 2;
        for(int x = 0; x < BA_W; x++) {
            uint32_t colour = -(uint32_t)row[x];     /* black or all ones */
            line[x] = colour;
            below[x] = colour;
        }
        line += BA_SCREEN_W;
    }
}

#endif
