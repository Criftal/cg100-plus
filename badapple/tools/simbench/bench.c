/* Decode cost on the SH4, in the GDB SH simulator (./run.sh). Decodes every
   frame of BADAPPLE.BIN with the add-in's codec.c and blits it with blit.h,
   counting instructions and simulator cycles. The simulator has no caches,
   no dual issue and no slow VRAM. Also prints a hash of the decoded frames,
   which run.sh compares with the same hash of a host (gcc) decode. */
#include "blit.h"
#include "codec.h"
#include "sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FRAMES 8000

static void no_more(ba_source_t *s)
{
    static uint8_t const zeros[64];
    s->failed = true;
    s->p = zeros;
    s->end = zeros + sizeof zeros;
}

static uint32_t g_insts[MAX_FRAMES], g_cycles[MAX_FRAMES];
static uint16_t g_screen[BA_SCREEN_W * 224] __attribute__((aligned(32)));

static int ascending(void const *a, void const *b)
{
    uint32_t x = *(uint32_t const *)a, y = *(uint32_t const *)b;
    return (x > y) - (x < y);
}

static void report(char const *what, uint32_t *v, uint32_t n)
{
    uint64_t sum = 0;
    for(uint32_t i = 0; i < n; i++)
        sum += v[i];
    /* the worst second: the largest mean over 30 frames in a row */
    uint64_t run = 0, worst_run = 0;
    for(uint32_t i = 0; i < n; i++) {
        run += v[i];
        if(i >= 30) run -= v[i - 30];
        if(i >= 29 && run > worst_run) worst_run = run;
    }
    qsort(v, n, sizeof *v, ascending);
    printf("%s per frame: mean %u, median %u, worst second %u, 99th %u, worst %u\n",
        what, (unsigned)(sum / n), (unsigned)v[n / 2], (unsigned)(worst_run / 30),
        (unsigned)v[n * 99 / 100], (unsigned)v[n - 1]);
}

int main(int argc, char **argv)
{
    if(argc != 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if(!f) { puts("cannot open the file"); return 1; }
    static uint8_t data[1 << 20];
    int size = (int)fread(data, 1, sizeof data, f);
    fclose(f);

    ba_info_t info;
    if(!ba_parse_header(data, size, &info) || info.file_size != (uint32_t)size
        || info.frames > MAX_FRAMES) {
        puts("bad header");
        return 1;
    }
    ba_decoder_t *d = malloc(sizeof *d);
    uint32_t hash = 2166136261u, n = 0;
    uint64_t blit_insts = 0, blit_cycles = 0;

    for(int g = 0; g < info.groups; g++) {
        ba_source_t src = { data + ba_group_offset(data, g),
            data + ba_group_offset(data, g + 1), no_more, false };
        ba_start_group(d, data, &src);
        for(int i = 0; i < info.gop && n < info.frames; i++, n++) {
            struct sim_counters a, b, c;
            if(sim_counters(&a)) { puts("needs sh-elf-run64"); return 1; }
            ba_decode_frame(d);
            sim_counters(&b);
            ba_blit(d, g_screen + BA_SCREEN_W + 50);
            sim_counters(&c);
            g_insts[n] = (uint32_t)(b.insts - a.insts);
            g_cycles[n] = (uint32_t)(b.cycles - a.cycles);
            blit_insts += c.insts - b.insts;
            blit_cycles += c.cycles - b.cycles;
            for(int y = 0; y < BA_H; y++)
                for(int x = 0; x < BA_W; x++)
                    hash = (hash ^ ba_row(d, y)[x]) * 16777619u;
        }
        if(src.failed) { puts("ran past the data"); return 1; }
    }
    printf("frames %u\nhash %08x\n", (unsigned)n, (unsigned)hash);
    report("decode instructions", g_insts, n);
    report("decode sim cycles", g_cycles, n);
    printf("blit per frame: %u instructions, %u sim cycles\n",
        (unsigned)(blit_insts / n), (unsigned)(blit_cycles / n));
    return 0;
}
