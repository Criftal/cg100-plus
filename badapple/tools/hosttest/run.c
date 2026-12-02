/* Runs the add-in's real main.c, stream.c and codec.c on the host with a
   simulated screen, keyboard, clocks and file. As on the calculator,
   cg_ms() stands still during a file read and the RTC does not. After every
   dupdate() the video area is compared with the reference frame the player
   says it is showing, and during plain playback that frame is compared with
   the frame that real time calls for. Run with ./run.sh. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blit.h"

static void timed_decode(ba_decoder_t *d);
static void timed_blit(ba_decoder_t const *d, uint16_t *out);

#define main app_main
#define ba_decode_frame timed_decode
#define ba_blit timed_blit
#include "../../src/main.c"
#undef ba_blit
#undef ba_decode_frame
#undef main

#define ROW_BYTES ((BA_W + 7) / 8)

static uint8_t *g_file, *g_ref;
static long g_file_len;
static uint32_t g_ref_frames;

/* options */
static int o_read_ms = 40, o_push_ms = 11, o_fail_after = -1;
static int o_decode_ms = 0, o_blit_ms = 0;
/* the screen transfer in progress: when it ends, and VRAM as it started */
static uint64_t g_dma_end;
static bool g_dma_busy;
static uint16_t g_dma_copy[DWIDTH * DHEIGHT];
typedef struct { int at_ms, code, hold_ms; } press_t;
static press_t const *o_keys;
static int o_nkeys;

/* simulated time in microseconds: real, and what cg_ms() has counted */
static uint64_t g_real, g_counted;
static uint16_t g_screen_mem[DWIDTH * DHEIGHT + 2] __attribute__((aligned(32)));
uint16_t *gint_vram = g_screen_mem;
font_t font_s, font_m;
bool cg_remote = true;

static int g_pushes, g_bad_pixels, g_max_lag, g_late_pushes, g_file_reads;
static bool g_panel, g_message;
static char g_said[200];
static bool g_check_sync;
static uint64_t g_first_push;
static uint8_t g_now_keys[256], g_prev_keys[256];

static void die(char const *why)
{
    printf("  FAIL: %s (at %llu ms)\n", why, (unsigned long long)g_real / 1000);
    exit(1);
}

static void pass_time(uint64_t us, bool counted)
{
    g_real += us;
    if(counted)
        g_counted += us;
    if(g_real > 900ull * 1000000)
        die("ran for 15 minutes without quitting");
}

/* VRAM must be as it was until the program has waited for the transfer */
void dma_transfer_wait(int channel)
{
    (void)channel;
    if(!g_dma_busy)
        return;
    if(memcmp(g_dma_copy, gint_vram, sizeof g_dma_copy))
        die("VRAM written while the screen transfer was running");
    if(g_dma_end > g_real)
        pass_time(g_dma_end - g_real, true);
    g_dma_busy = false;
}
static void timed_decode(ba_decoder_t *d)
{
    ba_decode_frame(d);
    pass_time((uint64_t)o_decode_ms * 1000, true);
}
static void timed_blit(ba_decoder_t const *d, uint16_t *out)
{
    if(g_dma_busy)
        die("blit while the screen transfer was running");
    ba_blit(d, out);
    pass_time((uint64_t)o_blit_ms * 1000, true);
}

bool cg_init(void) { if(cg_remote) die("remote link left on"); return true; }
void cg_quit(void) { if(g_dma_busy) die("quit during a screen transfer"); }
uint32_t cg_ms(void) { return (uint32_t)(g_counted / 4000) * 4; }
/* starts just before a whole minute, to exercise the carry */
uint32_t rtc_ticks(void) { return (uint32_t)((g_real + 3599500000ull) * 128 / 1000000); }
void cg_sleep_ms(int ms) { pass_time((uint64_t)ms * 1000, true); }

void keys_update(void)
{
    pass_time(20, true);
    memcpy(g_prev_keys, g_now_keys, sizeof g_now_keys);
    memset(g_now_keys, 0, sizeof g_now_keys);
    for(int i = 0; i < o_nkeys; i++) {
        uint64_t from = (uint64_t)o_keys[i].at_ms * 1000;
        if(g_real >= from && g_real < from + (uint64_t)o_keys[i].hold_ms * 1000)
            g_now_keys[o_keys[i].code] = 1;
    }
}
bool key_pressed(int c) { return g_now_keys[c] && !g_prev_keys[c]; }
bool key_repeat(int c) { return key_pressed(c); }

int file_size(char const *name)
{
    (void)name;
    return g_file ? (int)g_file_len : -1;
}
int file_read_part(char const *name, int offset, void *buf, int size)
{
    (void)name;
    if(g_dma_busy)
        die("file read while the screen transfer was running");
    pass_time((uint64_t)o_read_ms * 1000, false);
    g_file_reads++;
    if(o_fail_after >= 0 && g_file_reads > o_fail_after)
        return -1;
    long n = g_file_len - offset;
    if(n > size) n = size;
    if(n < 0) n = 0;
    memcpy(buf, g_file + offset, n);
    return (int)n;
}

void dclear(uint16_t color)
{
    for(int i = 0; i < DWIDTH * DHEIGHT; i++)
        gint_vram[i] = color;
    g_panel = g_message = false;
}
void drect(int x1, int y1, int x2, int y2, int color) { (void)x1; (void)y1; (void)x2; (void)y2; (void)color; }
void drect_border(int x1, int y1, int x2, int y2, int fill, int width, int border)
{
    (void)x1; (void)y1; (void)x2; (void)y2; (void)fill; (void)width; (void)border;
    g_panel = true;
}
void ui_frame(char const *title) { (void)title; dclear(C_WHITE); g_message = true; g_said[0] = 0; }
void ui_hint(char const *h) { (void)h; }
static void say(char const *fmt, va_list ap)
{
    size_t n = strlen(g_said);
    vsnprintf(g_said + n, sizeof g_said - n, fmt, ap);
    strncat(g_said, " / ", sizeof g_said - strlen(g_said) - 1);
}
static char g_panel_text[400];
void text_center(int x, int y, int color, font_t const *font, char const *fmt, ...)
{
    (void)x; (void)color; (void)font;
    va_list ap;
    va_start(ap, fmt);
    if(g_message)
        say(fmt, ap);
    else {
        if(y == 173) g_panel_text[0] = 0;
        size_t n = strlen(g_panel_text);
        vsnprintf(g_panel_text + n, sizeof g_panel_text - n, fmt, ap);
        strncat(g_panel_text, " | ", sizeof g_panel_text - strlen(g_panel_text) - 1);
    }
    va_end(ap);
}

/* A screen transfer starts: check what it is sending. */
static void check_screen(void)
{
    g_pushes++;
    if(!g_first_push)
        g_first_push = g_real;
    uint32_t f = g_on_screen;
    if(f >= g_ref_frames)
        die("frame number out of range");
    uint8_t const *ref = g_ref + (size_t)f * ROW_BYTES * BA_H;
    for(int y = 0; y < DHEIGHT; y++)
        for(int x = 0; x < DWIDTH; x++) {
            int vx = x - VIDEO_X, vy = y - VIDEO_Y;
            uint16_t want = C_BLACK;
            if(vx >= 0 && vx < 2 * BA_W && vy >= 0 && vy < 2 * BA_H
                && (ref[(vy / 2) * ROW_BYTES + vx / 16] >> (7 - (vx / 2) % 8) & 1))
                want = C_WHITE;
            if(gint_vram[y * DWIDTH + x] != want)
                g_bad_pixels++;
        }
    if(g_panel)
        g_panel = false;
    else if(g_check_sync) {
        int due = (int)((g_real - g_first_push) * 30 / 1000000);
        if(due > (int)g_ref_frames - 1)
            due = g_ref_frames - 1;
        int lag = abs(due - (int)f);
        if(lag > g_max_lag) g_max_lag = lag;
        if(lag > 2) g_late_pushes++;
    }
}

void dupdate(void)
{
    if(g_dma_busy)
        die("dupdate during a screen transfer");
    pass_time((uint64_t)o_push_ms * 1000, true);
}

void r61524_display(uint16_t *vram, int start, int height, int method)
{
    if(vram != gint_vram || start != 0 || height != DHEIGHT || method != R61524_DMA)
        die("unexpected screen transfer");
    dma_transfer_wait(0);
    check_screen();
    memcpy(g_dma_copy, gint_vram, sizeof g_dma_copy);
    g_dma_busy = true;
    g_dma_end = g_real + (uint64_t)o_push_ms * 1000;
}

static uint8_t *slurp(char const *path, long *len)
{
    FILE *f = fopen(path, "rb");
    if(!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    rewind(f);
    uint8_t *p = malloc(*len);
    if(!p || fread(p, 1, *len, f) != (size_t)*len) exit(2);
    fclose(f);
    return p;
}

#define KEY(t, c) { t, c, 100 }

int main(int argc, char **argv)
{
    if(argc != 4) return 2;
    char const *scenario = argv[3];
    long ref_len;
    g_file = slurp(argv[1], &g_file_len);
    g_ref = slurp(argv[2], &ref_len);
    g_ref_frames = ref_len / (ROW_BYTES * BA_H);

    static press_t const quit_late[] = { KEY(235000, K_BACK) };
    static press_t const controls[] = {
        KEY(5000, K_EXE),            /* pause */
        KEY(9000, K_OK),             /* resume */
        KEY(12000, K_RIGHT), KEY(12300, K_RIGHT), KEY(12600, K_RIGHT),
        KEY(15000, K_LEFT),
        KEY(17000, K_EXE),           /* pause, then seek while paused */
        KEY(18000, K_RIGHT), KEY(19000, K_LEFT), KEY(20000, K_LEFT),
        KEY(21000, K_LEFT), KEY(21300, K_LEFT), KEY(21600, K_LEFT),
        KEY(21900, K_LEFT), KEY(22200, K_LEFT), KEY(22500, K_LEFT),
        KEY(23000, K_EXE),
#define R(i) KEY(26000 + 200 * i, K_RIGHT)
        R(0), R(1), R(2), R(3), R(4), R(5), R(6), R(7), R(8), R(9), R(10),
        R(11), R(12), R(13), R(14), R(15), R(16), R(17), R(18), R(19), R(20),
        R(21), R(22), R(23), R(24), R(25), R(26), R(27), R(28), R(29), R(30),
        R(31), R(32), R(33), R(34), R(35), R(36), R(37), R(38), R(39), R(40),
        R(41), R(42), R(43), R(44), R(45),
        KEY(50000, K_EXE),           /* at the end: again */
        KEY(55000, K_HOME),
    };

    g_check_sync = true;
    int max_late = -1, max_skipped = -1;     /* -1: not checked */
    if(!strcmp(scenario, "play")) {
        o_keys = quit_late; o_nkeys = 1;
        max_late = 0;
        max_skipped = 0;
    }
    else if(!strcmp(scenario, "heavy")) {
        /* slower than expected, but each side of the overlap fits a frame:
           max(26, 25) + 6 < 33.3 ms. Only the file reads may cost frames. */
        o_decode_ms = 26; o_blit_ms = 6; o_push_ms = 25;
        o_keys = quit_late; o_nkeys = 1;
        max_late = 0;
        max_skipped = 14;
    }
    else if(!strcmp(scenario, "slowread")) { /* must get back in step */
        o_read_ms = 400; o_decode_ms = 14; o_blit_ms = 5; o_push_ms = 12;
        o_keys = quit_late; o_nkeys = 1;
        max_late = 6 * 14;                   /* a few screens after each read */
        max_skipped = 14 * 14;
    }
    else if(!strcmp(scenario, "overload")) {
        /* decoding slower than 30 fps: sync is lost, nothing else may be */
        o_decode_ms = 40; o_blit_ms = 8; o_push_ms = 30;
        o_keys = quit_late; o_nkeys = 1;
        g_check_sync = false;
    }
    else if(!strcmp(scenario, "controls")) {
        o_keys = controls; o_nkeys = sizeof controls / sizeof *controls;
        g_check_sync = false;
    }
    else if(!strcmp(scenario, "missing")) {
        free(g_file); g_file = NULL;
        static press_t const k[] = { KEY(1000, K_BACK) };
        o_keys = k; o_nkeys = 1;
    }
    else if(!strcmp(scenario, "truncated")) {
        g_file_len /= 2;
        static press_t const k[] = { KEY(1000, K_HOME) };
        o_keys = k; o_nkeys = 1;
    }
    else if(!strcmp(scenario, "readerror")) {
        o_fail_after = 5;
        static press_t const k[] = { KEY(100000, K_BACK) };
        o_keys = k; o_nkeys = 1;
    }
    else return 2;

    app_main();

    printf("  quit at %.1f s; %d screens, %d wrong pixels, %d file reads\n",
        g_real / 1e6, g_pushes, g_bad_pixels, g_file_reads);
    if(g_check_sync && g_pushes)
        printf("  furthest from real time: %d frames; screens more than 2 off: %d\n",
            g_max_lag, g_late_pushes);
    if(g_panel_text[0]) printf("  last panel: %s\n", g_panel_text);
    if(g_said[0]) printf("  message: %s\n", g_said);
    free(g_file);
    free(g_ref);
    if(max_late >= 0 && g_late_pushes > max_late)
        die("too far from real time");
    if(max_skipped >= 0 && (int)g_ref_frames + 1 - g_pushes > max_skipped)
        die("too many frames skipped");
    return g_bad_pixels != 0;
}
