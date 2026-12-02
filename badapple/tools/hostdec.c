/* Host test for the decoder: the add-in's own codec.c, compiled with gcc.

     hostdec BADAPPLE.BIN frames.bits    every frame, 1 bit a pixel, rows
                                         padded to bytes, first pixel high

   Each group is decoded from its own bytes only (so this also checks that
   seeking works), and the decode is timed. tools/verify.py runs this. */
#include "codec.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define ROW_BYTES ((BA_W + 7) / 8)
#define FRAME_BYTES (ROW_BYTES * BA_H)

static void no_more(ba_source_t *s)
{
    static uint8_t const zeros[64];
    s->failed = true;
    s->p = zeros;
    s->end = zeros + sizeof zeros;
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    if(argc != 3) {
        fprintf(stderr, "usage: hostdec BADAPPLE.BIN frames.bits\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if(!f) { perror(argv[1]); return 1; }
    static uint8_t data[16 << 20];
    long size = (long)fread(data, 1, sizeof data, f);
    fclose(f);

    ba_info_t info;
    if(!ba_parse_header(data, (int)size, &info) || info.file_size != (uint32_t)size) {
        fprintf(stderr, "bad header\n");
        return 1;
    }
    ba_decoder_t *d = malloc(sizeof *d);
    uint8_t *frames = calloc(info.frames, FRAME_BYTES);
    if(!d || !frames)
        return 1;

    double total = 0, worst = 0;
    uint32_t n = 0;
    for(int g = info.groups - 1; g >= 0; g--) {   /* backwards on purpose */
        uint32_t from = ba_group_offset(data, g), to = ba_group_offset(data, g + 1);
        ba_source_t src = { data + from, data + to, no_more, false };
        ba_start_group(d, data, &src);
        uint32_t first = (uint32_t)g * info.gop;
        for(uint32_t i = first; i < first + info.gop && i < info.frames; i++) {
            double t0 = now();
            ba_decode_frame(d);
            double t = now() - t0;
            total += t;
            if(t > worst) worst = t;
            for(int y = 0; y < BA_H; y++)
                for(int x = 0; x < BA_W; x++)
                    frames[(size_t)i * FRAME_BYTES + y * ROW_BYTES + x / 8]
                        |= ba_row(d, y)[x] << (7 - x % 8);
            n++;
        }
        if(src.failed) {
            fprintf(stderr, "group %d: ran past its data\n", g);
            return 1;
        }
    }

    f = fopen(argv[2], "wb");
    if(!f || fwrite(frames, FRAME_BYTES, info.frames, f) != info.frames) {
        perror(argv[2]);
        return 1;
    }
    fclose(f);
    printf("decoded %u frames; host decode %.1f us/frame mean, %.1f us worst\n",
        n, total / n * 1e6, worst * 1e6);
    printf("decoder state %zu bytes\n", sizeof *d);
    free(frames);
    free(d);
    return n == info.frames ? 0 : 1;
}
