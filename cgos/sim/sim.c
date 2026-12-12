/* CG100+ simulator: runs the add-in's own source on the PC with the OS image
   as "flash" (fonts are read from it).
     sim KEY KEY ... > out.ppm
   Key names as cg100-remote's. When the keys run out, the screen is written as
   a PPM and the program exits.
     SIM_APP=<name>   start in that app (names: the first column of apps[] in
                      src/apps.c; default calc). A leading HOME and the app's
                      own HOME badge key are skipped (the scrape's key lists
                      start with them); "sys" skips nothing.
     SIM_FULL=1       Full Screen on.   SIM_PANEL=1  write the whole 396x224
                      panel instead of the OS's 384x216 area (SIM_FULL implies it).
     SIM_X=<number>   variable x before the app starts (Equation's Solver).
     SIM_TEXTLOG=1    the strings drawn, on stderr (see __wrap_os_text below).
     SIM_THEME=<n|name>  a theme (theme.c), as if chosen in Display Settings;
                      SIM_FBPLAIN=1: Femboy's extras over the frame left out (tests);
                      SIM_THEMECHECK=1 SIM_THEMELOG=<file>: frames in Casio's
                      colours, the themed frame checked (theme_check)
     RESTART (a key)  leave to a fresh start of the app from anywhere.
     SIM_EXAM=1|on    the calculator is in CASIO's Exam Mode: cg_init() refuses, the
                      sim exits 1 at once with nothing drawn (EXAMLOCK; also "off" =
                      entered and left, "unknown" = a state the OS never writes,
                      "full" = no free slot). Unset or 0: never in Exam Mode. */
#define FXPRINTF_IMPL
#include "fxprintf.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <math.h>
static jmp_buf restart;
#define OS_PRESENT_IMPL
#include "cg.h"
#include "os.h"
#include "apps.h"
#include "math2d.h"
#include "osfont.h"
#include "eval.h"
#include "fn_prep.h"
#include "fn_fnmem.h"
#include "cas.h"
#include "vars.h"
#include "settings.h"
#include "theme.h"

uint16_t gint_vram[DWIDTH * DHEIGHT];

/* printf as the calculator's libc has it (fxprintf.h): no '*' */
static int fx_star(char const *f)
{
    for(; *f; f++) {
        if(*f != '%') continue;
        if(*++f == '%') continue;
        for(; *f && strchr("-+ #0123456789.*hlzjtL", *f); f++)
            if(*f == '*') return 1;
        if(!*f) break;
    }
    return 0;
}
static int fx_rubbish(char *out, size_t size, char const *fmt)
{
    fprintf(stderr, "SIM: '*' in a printf format, which the calculator's libc does not have: \"%s\"\n", fmt);
    return snprintf(out, size, "%s", SIM_STAR_RUBBISH);
}
int sim_snprintf(char *out, size_t size, char const *fmt, ...)
{
    va_list a;
    if(fx_star(fmt)) return fx_rubbish(out, size, fmt);
    va_start(a, fmt);
    int n = vsnprintf(out, size, fmt, a);
    va_end(a);
    return n;
}
int sim_sprintf(char *out, char const *fmt, ...)
{
    va_list a;
    if(fx_star(fmt)) return fx_rubbish(out, sizeof SIM_STAR_RUBBISH, fmt);
    va_start(a, fmt);
    int n = vsprintf(out, fmt, a);
    va_end(a);
    return n;
}

/* SIM_TEXTLOG=1: every string drawn with os_text from another file, on stderr
   as "TEXT x y string" (x, y in the OS's 384x216 area; bytes outside ASCII as
   \xNN), and "KEY name" when a key is taken: tests/titletest.py reads what a
   popup's title row says. (os_text is wrapped by the linker: build.sh.) */
static int textlog;
#ifdef SIM_WRAP_TEXT      /* (build.sh; the harnesses that compile sim.c themselves leave it out) */
int __real_os_text(int x, int y, osfont_t font, uint16_t color, char const *str);
int __wrap_os_text(int x, int y, osfont_t font, uint16_t color, char const *str)
{
    if(textlog) {
        fprintf(stderr, "TEXT %d %d ", x - OS_X, y - OS_Y);
        for(unsigned char const *p = (unsigned char const *)str; *p; p++)
            fprintf(stderr, *p >= 0x20 && *p < 0x7f && *p != '\\' ? "%c" : "\\x%02x", *p);
        fputc('\n', stderr);
        static int tw = -1;          /* NOV1FIX2: SIM_TEXTW=1: and where it ends, "TEXTW x y right" */
        if(tw < 0) tw = getenv("SIM_TEXTW") != NULL;
        if(tw) fprintf(stderr, "TEXTW %d %d %d\n", x - OS_X, y - OS_Y, x - OS_X + os_text_width(font, str));
    }
    return __real_os_text(x, y, font, color, str);
}
/* AS2: SIM_MATHLOG=1: every expression drawn from another file (results, inputs, Working rows), on
   stderr as "MATH x y linear text" (math2d.c's own nested draws are not wrapped) */
/* NOV2FIX1: with SIM_TEXTW=1, where a logged expression ends, "MATHW x y right" (cut off past 384) */
static void mathw(expr_t const *e, int x, int L)
{
    static int tw = -1;
    if(tw < 0) tw = getenv("SIM_TEXTW") != NULL;
    if(!tw) return;
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    fprintf(stderr, "MATHW %d %d %d\n", x - OS_X, L - OS_Y, x - OS_X + w);
}
void __real_m2_draw(expr_t const *e, int x, int L, cursor_t const *c);
void __wrap_m2_draw(expr_t const *e, int x, int L, cursor_t const *c)
{
    static int on = -1;
    if(on < 0) on = getenv("SIM_MATHLOG") != NULL;
    if(on && e) {
        char lin[600];
        m2_to_linear((expr_t *)e, lin, sizeof lin);
        fprintf(stderr, "MATH %d %d ", x - OS_X, L - OS_Y);
        for(unsigned char const *p = (unsigned char const *)lin; *p; p++)
            fprintf(stderr, *p >= 0x20 && *p < 0x7f && *p != '\\' ? "%c" : "\\x%02x", *p);
        fputc('\n', stderr);
        /* EZ3: Lowercase Letters on: the same, as drawn ("SHOWN x y 2a+b"), when it differs */
        char shown[600];
        m2_to_shown(e, shown, sizeof shown);
        if(strcmp(shown, lin)) {
            fprintf(stderr, "SHOWN %d %d ", x - OS_X, L - OS_Y);
            for(unsigned char const *p = (unsigned char const *)shown; *p; p++)
                fprintf(stderr, *p >= 0x20 && *p < 0x7f && *p != '\\' ? "%c" : "\\x%02x", *p);
            fputc('\n', stderr);
        }
        mathw(e, x, L);
    }
    __real_m2_draw(e, x, L, c);
}
/* NOV0FIX1: SIM_FIELDLOG=1: every expression drawn in a colour (setup fields, labels), as "FIELD x y linear text" */
void __real_m2_draw_color(expr_t const *e, int x, int L, uint16_t color);
void __wrap_m2_draw_color(expr_t const *e, int x, int L, uint16_t color)
{
    static int on = -1;
    if(on < 0) on = getenv("SIM_FIELDLOG") != NULL;
    if(on && e) {
        char lin[600];
        m2_to_linear((expr_t *)e, lin, sizeof lin);
        fprintf(stderr, "FIELD %d %d ", x - OS_X, L - OS_Y);
        for(unsigned char const *p = (unsigned char const *)lin; *p; p++)
            fprintf(stderr, *p >= 0x20 && *p < 0x7f && *p != '\\' ? "%c" : "\\x%02x", *p);
        fputc('\n', stderr);
        mathw(e, x, L);
    }
    __real_m2_draw_color(e, x, L, color);
}
#endif
uint8_t const *m2_os;
static char **keys;
static int nkeys, ki;

/* Cost counter (SIM_COST=1): one line on stderr per key press, with what the
   program did between taking that key and asking for the next one:
     COST <key> <instructions> <pixels written through dclear/drect/dpixel/
          dimage/dsubimage> <pixels that changed on the screen> <glyphs drawn>
          <glyphs and expressions measured> <lines evaluated> <images drawn>
          <frames pushed (dupdate)> <pixels copied back from a kept picture>
          <bytes written to storage files (PERF2)>
   The first line, key "(open)", is the app's first screen. Instructions are
   this PC's (perf counter, user mode): the calculator's count differs, but a
   key that takes 20 times fewer here takes far fewer there too. Direct writes
   to gint_vram are not in the pixel count; they are in the instructions.
   tests/costtest.py replays a fixed list of key sequences with this. */
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <linux/perf_event.h>
long sim_cost[COST_N];
_Bool sim_slow;
static int sim_argc;            /* (the keys, for the logs) */
static char **sim_argv;
static long cost_px, cost_img, cost_frames, cost_write;   /* (cost_write: bytes written to storage files) */
static int cost_on, cost_fd = -1;
static char const *cost_key = "(open)";
static uint16_t cost_prev[DWIDTH * DHEIGHT];
static void cost_start(void)
{
    struct perf_event_attr a;
    sim_slow = getenv("SIM_SLOW") != NULL;
    cost_on = getenv("SIM_COST") != NULL;
    if(!cost_on) return;
    memset(&a, 0, sizeof a);
    a.type = PERF_TYPE_HARDWARE; a.size = sizeof a; a.config = PERF_COUNT_HW_INSTRUCTIONS;
    a.exclude_kernel = 1; a.exclude_hv = 1;
    cost_fd = syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    memcpy(cost_prev, gint_vram, sizeof cost_prev);
}
static void cost_report(void)
{
    long long ins = 0;
    long changed = 0;
    if(!cost_on) return;
    if(cost_fd >= 0 && read(cost_fd, &ins, sizeof ins) != sizeof ins) ins = 0;
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) changed += gint_vram[i] != cost_prev[i];
    memcpy(cost_prev, gint_vram, sizeof cost_prev);
    /* OPT1: a 12th number, the screen as the key left it (FNV-1a of the VRAM): tests/perfbench.py
       checks that an optimised build leaves every screen the same */
    uint32_t h = 2166136261u;
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) h = (h ^ gint_vram[i]) * 16777619u;
    fprintf(stderr, "COST %s %lld %ld %ld %ld %ld %ld %ld %ld %ld %ld %08x\n", cost_key, ins, cost_px, changed,
        sim_cost[COST_GLYPH], sim_cost[COST_MEASURE], sim_cost[COST_EVAL], cost_img, cost_frames,
        sim_cost[COST_COPY], cost_write, h);
    memset(sim_cost, 0, sizeof sim_cost);
    cost_px = cost_img = cost_frames = cost_write = 0;
    if(cost_fd >= 0) ioctl(cost_fd, PERF_EVENT_IOC_RESET, 0);
}

void dclear(uint16_t c) { cost_px += DWIDTH * DHEIGHT; for(int i = 0; i < DWIDTH * DHEIGHT; i++) gint_vram[i] = c; }
void dpixel(int x, int y, uint16_t c) { cost_px++; if((unsigned)x < DWIDTH && (unsigned)y < DHEIGHT) gint_vram[y * DWIDTH + x] = c; }
void drect(int x1, int y1, int x2, int y2, uint16_t c)
{
    /* a clipped fill, as gint's (one store per pixel, no call) */
    if(x1 < 0) x1 = 0;
    if(y1 < 0) y1 = 0;
    if(x2 >= DWIDTH) x2 = DWIDTH - 1;
    if(y2 >= DHEIGHT) y2 = DHEIGHT - 1;
    for(int y = y1; y <= y2; y++) {
        uint16_t *row = gint_vram + y * DWIDTH;
        for(int x = x1; x <= x2; x++) row[x] = c;
        if(x2 >= x1) cost_px += x2 - x1 + 1;
    }
}
void dsubimage(int x, int y, bopti_image_t const *img, int left, int top, int w, int h, int flags)
{
    (void)flags;
    cost_img++; cost_px += (long)w * h;
    for(int r = 0; r < h; r++)
        for(int c = 0; c < w; c++) {
            int X = x + c, Y = y + r, sx = left + c, sy = top + r;
            if(X < 0 || Y < 0 || X >= DWIDTH || Y >= DHEIGHT || sx < 0 || sy < 0 || sx >= img->width || sy >= img->height) continue;
            gint_vram[DWIDTH * Y + X] = img->px[img->width * sy + sx];
        }
}
void dimage(int x, int y, bopti_image_t const *img)
{
    cost_img++;
    for(int r = 0; r < img->height; r++)
        for(int c = 0; c < img->width; c++) dpixel(x + c, y + r, img->px[r * img->width + c]);
}
/* BAT1: PAUSE=<ms> in a key script: nothing is pressed for that long. The clock
   (cg_ms) moves on, the app's own timers fire (key_wait_timeout returns -1) and
   the idle steps (keywait.c: the pause save, the dim, the off) come at their
   times. SIM_PAUSELOG=1: a line on stderr per pause,
     PAUSE <ms> wakes <app timer wake-ups> frames <dupdate> rects <cg_update_rect>
           rectpx <pixels in them> instr <instructions, with SIM_COST>
   and DIM / UNDIM / POWER OFF / POWER ON at <ms> lines. SIM_DIM_S, SIM_OFF_S: the
   Backlight and Auto Power Off times (the OS's defaults: 30, 600). */
static uint32_t sim_now;
static uint32_t sim_slept;      /* BATLOG1: ms asleep (PAUSE=, the warning's hold) */
static long pause_left, pause_ms, pause_tok;
static long pz_wakes, pz_frames, pz_rects, pz_rectpx;
static long long pz_ins0;
static bool pauselog;
#define SIM_PAUSE (-100)
extern bool batt_frame(void) __attribute__((weak));
/* THEME2: the panel's frame, as the calculator's (theme.c __wrap_dupdate: theme_present into
   one buffer, sent by one DMA). SIM_PANELCOST=1: a line per frame on stderr,
   "PANEL <instructions> <rows mapped>" (this PC's instructions in theme_present: what a
   theme adds to a frame; Light adds none). SIM_PANELCHECK=<file>: each frame is also
   mapped whole, afresh; a line in the file for each frame where the two differ. */
static uint16_t sim_panel[DWIDTH * DHEIGHT];
static void panel_frame(void)
{
    static int fd = -2;
    if(fd == -2) {
        fd = -1;
        if(getenv("SIM_PANELCOST")) {
            struct perf_event_attr a;
            memset(&a, 0, sizeof a);
            a.type = PERF_TYPE_HARDWARE; a.size = sizeof a; a.config = PERF_COUNT_HW_INSTRUCTIONS;
            a.exclude_kernel = 1; a.exclude_hv = 1;
            fd = syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
        }
    }
    long long i0 = 0, i1 = 0;
    if(fd >= 0 && read(fd, &i0, sizeof i0) != sizeof i0) i0 = 0;
    /* (not in a key's cost: SIM_COST counts the app's work, the same in every theme) */
    if(cost_fd >= 0) ioctl(cost_fd, PERF_EVENT_IOC_DISABLE, 0);
    int n = theme_present(sim_panel);
    if(cost_fd >= 0 && !getenv("SIM_PANELCHECK") && !getenv("SIM_LITLOG")) ioctl(cost_fd, PERF_EVENT_IOC_ENABLE, 0);
    if(fd >= 0) {
        if(read(fd, &i1, sizeof i1) != sizeof i1) i1 = 0;
        fprintf(stderr, "PANEL %lld %d\n", i1 - i0, n);
    }
    else if(getenv("SIM_PANELCOST")) fprintf(stderr, "PANEL 0 %d\n", n);
    /* THEME2 (audit): SIM_LITLOG=<file>: a black bar (>= 120 columns, >= 12 rows) on the page
       that is not a registered lit row (theme_sel_rect) is logged: it shows as an ink bar */
    char const *ll = getenv("SIM_LITLOG");
    if(ll) {
        int run = 0, y0 = -1;
        for(int y = FR_Y + 23; y < FR_Y + FR_H - 23; y++) {
            uint16_t const *r = gint_vram + DWIDTH * y;
            int best = 0, cur = 0;
            for(int x = FR_X; x < FR_X + FR_W; x++) { cur = r[x] == 0x0000 ? cur + 1 : 0; if(cur > best) best = cur; }
            if(best >= 40) { if(!run) y0 = y; run++; }
            else {
                if(run >= 12) {
                    FILE *f = fopen(ll, "a");
                    if(f) { fprintf(f, "LIT y=%d..%d key=%s |", y0 - FR_Y, y - 1 - FR_Y, cost_key);
                            for(int i = 1; i < sim_argc; i++) fprintf(f, " %s", sim_argv[i]);
                            fprintf(f, " | %s\n", getenv("SIM_APP") ? getenv("SIM_APP") : ""); fclose(f); }
                }
                run = 0;
            }
        }
    }
    char const *chk = getenv("SIM_PANELCHECK");
    if(chk) {
        static uint16_t fresh[DWIDTH * DHEIGHT];
        theme_frame();
        for(int y = 0; y < DHEIGHT; y++) theme_row(fresh + DWIDTH * y, gint_vram + DWIDTH * y, 0, DWIDTH, y);
        int bad = 0, first = -1;
        for(int y = 0; y < DHEIGHT; y++)
            if(memcmp(fresh + DWIDTH * y, sim_panel + DWIDTH * y, DWIDTH * 2)) { bad++; if(first < 0) first = y; }
        if(bad) {
            FILE *f = fopen(chk, "a");
            if(f) {
                int fx = 0;
                while(fx < DWIDTH && fresh[DWIDTH * first + fx] == sim_panel[DWIDTH * first + fx]) fx++;
                fprintf(f, "%s rows=%d first=%d x=%d raw=%04x panel=%04x fresh=%04x key=%s |", palettes[theme_cur].name, bad, first, fx,
                        gint_vram[DWIDTH * first + fx], sim_panel[DWIDTH * first + fx], fresh[DWIDTH * first + fx], cost_key);
                for(int i = 1; i < sim_argc; i++) fprintf(f, " %s", sim_argv[i]);
                fprintf(f, "\n");
                fclose(f);
            }
        }
    }
    if(cost_fd >= 0 && (getenv("SIM_PANELCHECK") || getenv("SIM_LITLOG"))) ioctl(cost_fd, PERF_EVENT_IOC_ENABLE, 0);
}
void dupdate(void) { if(batt_frame) batt_frame(); /* BAT2: as theme.c's */ cost_frames++; pz_frames++; if(theme_cur) panel_frame(); /* THEME1/THEME2: as the calculator's (theme.c) */ }
void cg_update_rect(int x0, int y0, int x1, int y1) { if(batt_frame) batt_frame(); pz_rects++; pz_rectpx += (long)(x1 - x0 + 1) * (y1 - y0 + 1); if(theme_cur) theme_dirty(y0, y1); }
void cg_tick_ms(int ms) { (void)ms; }
/* CLK1: the real lib/clock.c, with its own register file instead of the CPG (here, so
   that every harness that builds sim.c has it too) */
#define CG_CLOCK_HOST
#include "../../lib/clock.c"
void cg_idle(void) { cg_clock_wait(); }     /* CLK1: as lib/sys.c's */
/* CLK1: lib/clock.c (CG_CLOCK_HOST) reports each clock write: SIM_CLOCKLOG=1 prints
   "CLOCK high|os|low <FRQCR> at <ms>"; the file calls below log "FILE WRITE|DELETE <name> at <ms>" */
static bool clocklog_on(void) { return getenv("SIM_CLOCKLOG") != NULL; }
void cg_clock_trace(char const *what, uint32_t frqcr)
{
    if(clocklog_on()) fprintf(stderr, "CLOCK %s %08x at %u\n", what, frqcr, sim_now);
}
static int sim_dim = -1, sim_off = -1;      /* set in System > Power Properties */
int os_dim_ms(void) { return sim_dim >= 0 ? sim_dim : (getenv("SIM_DIM_S") ? atoi(getenv("SIM_DIM_S")) : 30) * 1000; }
int os_off_ms(void) { return sim_off >= 0 ? sim_off : (getenv("SIM_OFF_S") ? atoi(getenv("SIM_OFF_S")) : 600) * 1000; }
void os_set_dim_ms(int ms) { sim_dim = ms; }
void os_set_off_ms(int ms) { sim_off = ms; }
void os_hw_dim(bool dim) { if(pauselog) fprintf(stderr, "%s at %u\n", dim ? "DIM" : "UNDIM", sim_now); }
bool os_full_screen;
int os_backlight;
void os_present(void) { dupdate(); }
void key_wait_release(void) {}
bool cg_remote_connected(void) { return false; }
bool cg_remote_open(void) { return false; }     /* CLK1 (lib/remote.c): no USB link in the simulator */
bool cg_remote_start(void) { return true; }
void cg_remote_stop(void) {}
uint32_t cg_ms(void) { return sim_now; }
void cg_sleep_ms(int ms) { (void)ms; }

/* Storage: nothing by default (every run starts from factory state). With
   SIM_STORE=<folder> files are really read and written there, for save and
   reload tests. */
static FILE *store_open(char const *n, char const *mode)
{
    char path[512];
    if(!getenv("SIM_STORE")) return NULL;
    snprintf(path, sizeof path, "%s/%s", getenv("SIM_STORE"), n);
    for(char *p = path; *p; p++) if(*p == '\\') *p = '/';     /* KEYS1: "Capt\\Capt01.bmp" */
    return fopen(path, mode);
}
/* KEYS1: a folder in storage (SIM_STORE: a real one; SIM_FILELOG=1: a line per write) */
#include <sys/stat.h>
int file_mkdir(char const *n)
{
    char path[512];
    if(getenv("SIM_FILELOG")) fprintf(stderr, "FILE MKDIR %s\n", n);
    if(!getenv("SIM_STORE")) return 0;
    snprintf(path, sizeof path, "%s/%s", getenv("SIM_STORE"), n);
    mkdir(path, 0777);
    return 0;
}
int file_read(char const *n, void *b, int m)
{
    FILE *f = store_open(n, "rb");
    if(!f) return -1;
    int got = fread(b, 1, m, f);
    fclose(f);
    return got;
}
int file_write(char const *n, void const *d, int s)
{
    cg_clock_os();          /* CLK1: as lib/files.c's os_call */
    if(clocklog_on()) fprintf(stderr, "FILE WRITE %s at %u\n", n, sim_now);
    cost_write += s;
    FILE *f = store_open(n, "wb");
    if(!f) return s;
    fwrite(d, 1, s, f);
    fclose(f);
    return s;
}

int file_delete(char const *n)
{
    char path[512];
    cg_clock_os();          /* CLK1: as lib/files.c's os_call */
    if(clocklog_on()) fprintf(stderr, "FILE DELETE %s at %u\n", n, sim_now);
    if(!getenv("SIM_STORE")) return -1;
    snprintf(path, sizeof path, "%s/%s", getenv("SIM_STORE"), n);
    return remove(path) ? -1 : 0;
}

int file_read_part(char const *n, int offset, void *b, int size)
{
    FILE *f = store_open(n, "rb");
    if(!f) return -1;
    int got = fseek(f, offset, SEEK_SET) ? -1 : (int)fread(b, 1, size, f);
    fclose(f);
    return got;
}
int file_write_part(char const *n, int offset, void const *d, int size, int total)
{
    (void)total;
    cg_clock_os();          /* CLK1: as lib/files.c's os_call */
    if(clocklog_on()) fprintf(stderr, "FILE WRITE %s at %u\n", n, sim_now);
    cost_write += size;
    FILE *f = store_open(n, offset ? "r+b" : "wb");
    if(!f) return size;
    fseek(f, offset, SEEK_SET);
    fwrite(d, 1, size, f);
    fclose(f);
    return size;
}

/* THEME1: SIM_THEMECHECK. Two neighbouring pixels that differ in Casio's colours are
   checked in the theme when they are on the same surface (the page, a bar's rows, a lit
   row; dimmed dots and the grid are not checked, nor the edge between two surfaces):
   - text on its surface (the page's white or light-blue fill with ink, blue, grey or a
     graph colour; a bar's or lit row's black with white or a colour): WCAG contrast at
     least Casio's own or 4.5, whichever is less;
   - anything else (strokes that touch, icons, pictures): when Casio's two colours are
     clearly apart (CIE76 dE >= 20), the theme's must be apart too: dE >= 10 for two
     colours with a meaning (ink, grey, blue, graph colours), 3 inside a picture (an
     icon's two shades may come closer, as long as they still show: a just-noticeable
     difference is about 2.3; Mono's greys bring an orange and a brown of the same
     lightness to 3.2).
   A frame that breaks this gets a line in SIM_THEMELOG: how many pairs, the worst. */
static double th_lin(int v) { double x = v / 255.0; return x <= 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4); }
static void th_rgb(uint16_t c, double *o)
{
    int r = c >> 11, g = (c >> 5) & 63, b = c & 31;
    o[0] = th_lin(r << 3 | r >> 2); o[1] = th_lin(g << 2 | g >> 4); o[2] = th_lin(b << 3 | b >> 2);
}
static double th_lum(uint16_t c) { double v[3]; th_rgb(c, v); return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]; }
static double th_cr(uint16_t a, uint16_t b)
{
    double x = th_lum(a), y = th_lum(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}
static double th_f(double t) { return t > 0.008856 ? cbrt(t) : 7.787 * t + 16.0 / 116; }
static double th_de(uint16_t a, uint16_t b)
{
    double p[3], q[3], L[2][3];
    th_rgb(a, p); th_rgb(b, q);
    for(int k = 0; k < 2; k++) {
        double *v = k ? q : p;
        double X = th_f((0.4124 * v[0] + 0.3576 * v[1] + 0.1805 * v[2]) / 0.95047);
        double Y = th_f(0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]);
        double Z = th_f((0.0193 * v[0] + 0.1192 * v[1] + 0.9505 * v[2]) / 1.08883);
        L[k][0] = 116 * Y - 16; L[k][1] = 500 * (X - Y); L[k][2] = 200 * (Y - Z);
    }
    return sqrt((L[0][0] - L[1][0]) * (L[0][0] - L[1][0]) + (L[0][1] - L[1][1]) * (L[0][1] - L[1][1])
                + (L[0][2] - L[1][2]) * (L[0][2] - L[1][2]));
}
static bool th_role(uint16_t c)
{
    static uint16_t const r[] = { 0xffff, 0x0000, 0x001f, 0xf800, 0x07e0, 0xf81f, 0x07ff, 0xffe0, 0x8410, 0x7412, 0x967f };
    for(unsigned i = 0; i < sizeof r / sizeof r[0]; i++) if(r[i] == c) return true;
    return false;
}
/* 0 the page, 1 a lit row, 2 a bar's rows, 3 dimmed, 4 the grid, 5 the active tab (THEME2) */
static int th_class(uint16_t raw, int x, int y)
{
    if(raw == TH_T_DIM) return 3;
    if(raw == TH_T_GRID) return 4;
    if(raw == TH_T_SEL || raw == TH_T_SEL_INK) return 1;
    if(theme_tab_at(x, y)) return 5;
    return theme_bar_row(y) ? 2 : 0;
}
static bool th_surface(uint16_t c, int cls) { return cls == 5 ? c == 0xffff : cls ? c == 0x0000 : (c == 0xffff || c == 0x967f); }
static void theme_check(uint16_t const *raw, uint16_t const *shown)
{
    char const *log = getenv("SIM_THEMELOG");
    long bad = 0;
    double worst = 99;
    uint16_t wa = 0, wb = 0, wA = 0, wB = 0;
    int wx = 0, wy = 0, wt = 0;
    for(int y = FR_Y; y < FR_Y + FR_H; y++)
        for(int x = FR_X; x < FR_X + FR_W; x++)
            for(int d = 0; d < 2; d++) {
                int X = x + (d == 0), Y = y + (d == 1);
                if(X >= FR_X + FR_W || Y >= FR_Y + FR_H) continue;
                uint16_t ra = raw[DWIDTH * y + x], rb = raw[DWIDTH * Y + X];
                uint16_t a = theme_untag(ra), b = theme_untag(rb);
                if(a == b) continue;
                int ca = th_class(ra, x, y), cb = th_class(rb, X, Y);
                if(ca != cb || ca >= 3) continue;
                if(theme_raw_at(x, y) || theme_raw_at(X, Y)) continue;     /* THEME2: a preview card: another theme's colours */
                uint16_t A = shown[DWIDTH * y + x], B = shown[DWIDTH * Y + X];
                bool sa = th_surface(a, ca), sb = th_surface(b, cb);
                if(sa && sb) continue;
                double got, need;
                int text = 0;
                if((sa || sb) && th_role(sa ? b : a)) {
                    double cl = th_cr(a, b);
                    need = cl < 4.5 ? cl : 4.5;
                    got = th_cr(A, B);
                    text = 1;
                }
                else {
                    if(th_de(a, b) < 20) continue;
                    need = th_role(a) && th_role(b) ? 10 : 3;    /* two meanings / a picture's shades */
                    got = th_de(A, B);
                }
                if(got + 1e-9 >= need) continue;
                bad++;
                if(got / need < worst) { worst = got / need; wa = a; wb = b; wA = A; wB = B; wx = x - FR_X; wy = y - FR_Y; wt = text; }
            }
    if(!bad || !log) return;
    FILE *f = fopen(log, "a");
    if(!f) return;
    if(wt) fprintf(f, "%s pairs=%ld worst text %04x/%04x -> %04x/%04x contrast %.2f -> %.2f at %d,%d |", palettes[theme_cur].name,
                   bad, wa, wb, wA, wB, th_cr(wa, wb), th_cr(wA, wB), wx, wy);
    else fprintf(f, "%s pairs=%ld worst edge %04x/%04x -> %04x/%04x dE %.1f -> %.1f at %d,%d |", palettes[theme_cur].name,
                 bad, wa, wb, wA, wB, th_de(wa, wb), th_de(wA, wB), wx, wy);
    fprintf(f, " %s", getenv("SIM_APP") ? getenv("SIM_APP") : "");
    for(int i = 1; i < sim_argc; i++) fprintf(f, " %s", sim_argv[i]);
    fprintf(f, "\n");
    fclose(f);
}

static void dump(void)
{
    /* SIM_HASHLOG=<file>: a line per run, the keys and a number made from the
       frame (tests/costtest.py --suites compares two runs of every suite) */
    if(getenv("SIM_HASHLOG")) {
        FILE *f = fopen(getenv("SIM_HASHLOG"), "a");
        uint32_t h = 2166136261u;
        for(int i = 0; i < DWIDTH * DHEIGHT; i++) h = (h ^ gint_vram[i]) * 16777619u;
        if(f) {
            char line[8192];
            int n = snprintf(line, sizeof line, "%s|%s|%s|%s", getenv("SIM_APP") ? getenv("SIM_APP") : "",
                getenv("SIM_FULL") ? "F" : "", getenv("SIM_VANILLA") ? "V" : "", getenv("SIM_STORE") ? "S" : "");
            for(int i = 1; i < sim_argc && n < 8000; i++) n += snprintf(line + n, sizeof line - n, " %s", sim_argv[i]);
            fprintf(f, "%s %08x\n", line, h);
            fclose(f);
        }
    }
    bool panel = getenv("SIM_PANEL") || getenv("SIM_FULL");
    int w = panel ? DWIDTH : OS_W, h = panel ? DHEIGHT : OS_H, x0 = panel ? 0 : OS_X, y0 = panel ? 0 : OS_Y;
    /* THEME1: the display gets the palette's colours (theme.c, as the calculator's
       dupdate); SIM_THEMECHECK=1: the frame is written in Casio's colours (tags
       undone), so a suite run in a theme still compares with the real OS, and
       the themed frame is checked (theme_check) */
    static uint16_t shown[DWIDTH * DHEIGHT];
    uint16_t const *fb = gint_vram;
    if(theme_cur) {
        theme_frame();
        for(int y = 0; y < DHEIGHT; y++) theme_row(shown + DWIDTH * y, gint_vram + DWIDTH * y, 0, DWIDTH, y);
        if(getenv("SIM_THEMECHECK")) {
            /* FEMBOY: the extras over the frame (hearts, the cursor's heart) are not the
               screen's colours and are checked by tests/femboytest.py (they cover only
               empty page or bar): the frame is checked without them */
            if(palettes[theme_cur].extras && !theme_fb_plain) {
                theme_fb_plain = true;
                for(int y = 0; y < DHEIGHT; y++) theme_row(shown + DWIDTH * y, gint_vram + DWIDTH * y, 0, DWIDTH, y);
                theme_fb_plain = false;
            }
            theme_check(gint_vram, shown);
            for(int i = 0; i < DWIDTH * DHEIGHT; i++) gint_vram[i] = theme_untag(gint_vram[i]);
        }
        else fb = shown;
    }
    printf("P6\n%d %d\n255\n", w, h);
    for(int y = 0; y < h; y++)
        for(int x = 0; x < w; x++) {
            uint16_t c = fb[(y0 + y) * DWIDTH + x0 + x];
            putchar((c >> 11) << 3); putchar(((c >> 5) & 63) << 2); putchar((c & 31) << 3);
        }
    exit(0);
}

static struct { char const *name; int code; } const names[] = {
    {"ON",K_ON},{"HOME",K_HOME},{"PREVTAB",K_PREVTAB},{"UP",K_UP},{"NEXTTAB",K_NEXTTAB},{"PGUP",K_PGUP},
    {"SETTINGS",K_SETTINGS},{"BACK",K_BACK},{"LEFT",K_LEFT},{"OK",K_OK},{"RIGHT",K_RIGHT},{"PGDOWN",K_PGDOWN},
    {"SHIFT",K_SHIFT},{"ALPHA",K_ALPHA},{"VARIABLE",K_VARIABLE},{"DOWN",K_DOWN},{"CATALOG",K_CATALOG},{"TOOLS",K_TOOLS},
    {"XTT",K_XTT},{"FRAC",K_FRAC},{"SQRT",K_SQRT},{"POW",K_POW},{"SQUARE",K_SQUARE},{"EXP",K_EXP},
    {"COMMA",K_COMMA},{"SIN",K_SIN},{"COS",K_COS},{"TAN",K_TAN},{"LPAR",K_LPAR},{"RPAR",K_RPAR},
    {"7",K_7},{"8",K_8},{"9",K_9},{"DEL",K_DEL},{"4",K_4},{"5",K_5},{"6",K_6},{"MUL",K_MUL},{"DIV",K_DIV},
    {"1",K_1},{"2",K_2},{"3",K_3},{"PLUS",K_PLUS},{"MINUS",K_MINUS},
    {"0",K_0},{"DOT",K_DOT},{"EXP10",K_EXP10},{"FORMAT",K_FORMAT},{"EXE",K_EXE},{"AC",K_AC},
};
/* HOME badge keys, in HOME order: 1-9, then the keys under A-L */
static char const *const badge[APP_COUNT] = {
    "1","2","3","4","5","6","7","8","9","XTT","FRAC","SQRT","POW","SQUARE","EXP","COMMA","SIN","COS","TAN","LPAR","RPAR",
};

extern int os_idle_next(void) __attribute__((weak));
extern void os_idle_step(void) __attribute__((weak));
static long long ins_now(void)
{
    long long v = 0;
    if(cost_fd >= 0 && read(cost_fd, &v, sizeof v) != sizeof v) v = 0;
    return v;
}
static void pause_start(long ms)
{
    pause_left = pause_ms = ms;
    pz_wakes = pz_frames = pz_rects = pz_rectpx = 0;
    pz_ins0 = ins_now();
}
static void pause_end(void)
{
    if(pauselog) fprintf(stderr, "PAUSE %ld wakes %ld frames %ld rects %ld rectpx %ld instr %lld\n",
        pause_ms, pz_wakes, pz_frames, pz_rects, pz_rectpx, ins_now() - pz_ins0);
    pause_ms = pause_left = 0;
}
/* ms of the pause pass, with the idle steps due on the way */
static void sim_pass(long ms)
{
    pause_left -= ms;
    for(int guard = 0; ms > 0 && guard < 1000; guard++) {
        int n = os_idle_next ? os_idle_next() : -1;
        if(n < 0 || n > ms) break;
        sim_now += n; ms -= n;
        sim_slept += n;     /* BATLOG1: the key wait sleeps */
        cg_clock_wait();    /* CLK1: the key wait's cg_idle, as the time passes */
        os_idle_step();
    }
    sim_now += ms;
    sim_slept += ms;
    cg_clock_wait();
}
/* EZ2: a key held down, written "NAME:ms" (RIGHT:1500 is RIGHT held 1.5 s): the press,
   then, for the cursor keys only (lib/keys.c's key_repeats), a repeat at
   KEY_REPEAT_FIRST_MS and every KEY_REPEAT_NEXT_MS after while it is held, the clock
   (cg_ms) moving with them; key_held_ms() says how long it has been held at each
   repeat. When it is let go, the next key_wait_timeout(ms) times out once (nothing
   is pressed), as on the calculator, then the script goes on. "RIGHT:1500+" at the end of a
   script: still held there, the picture is the last repeat's. */
static int hold_code = -1, held_ms;
static bool hold_on;            /* "RIGHT:600+": still held when the script ends (the last quick frame is the picture) */
static uint32_t hold_t0, hold_end, hold_next;
int key_held_ms(void) { return held_ms; }
bool key_del_repeats;            /* KEYS1: as lib/keys.c (set by keywait.c: CG100+'s extras on) */
static bool sim_repeats(int k) { return k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT || (k == K_DEL && key_del_repeats); }
/* ARR1: the key "BLINK" is the cursor's blink timer firing (its off phase) instead of a key */
int key_wait_timeout(int ms)
{
    if(hold_code >= 0) {
        /* held: the next repeat if it comes within ms, else nothing; let go: one time-out */
        bool more = sim_repeats(hold_code) && hold_next <= hold_end;
        uint32_t due = more ? hold_next : hold_end;
        if(due > sim_now + (uint32_t)(ms > 0 ? ms : 0)) { sim_now += ms > 0 ? ms : 0; return -1; }
        if(!more && hold_on && ki >= nkeys) dump();
        if(!more) {
            sim_now = hold_end;
            hold_code = -1;
            held_ms = 0;
            if(textlog) fprintf(stderr, "KEY (let go)\n");
            return -1;
        }
    }
    if(!pause_left && ki < nkeys && !strcmp(keys[ki], "BLINK")) { ki++; return -1; }
    if(!pause_left && ki < nkeys && !strncmp(keys[ki], "PAUSE=", 6)) {
        if(textlog) fprintf(stderr, "KEY %s\n", keys[ki]);
        pause_start(atol(keys[ki++] + 6));
    }
    if(pause_left > 0 && ms > 0) {
        if(pause_left >= ms) {
            sim_pass(ms);
            pz_wakes++;
            if(!pause_left) pause_end();
            return -1;
        }
        sim_pass(pause_left);
        pause_end();
    }
    return key_wait();
}
/* A key written "!KEY" is one pressed while the program is still working on
   the key before it (gt_clear.c asks while it plots): -1 if the next is not */
int sim_key_poll(void)
{
    if(ki >= nkeys || keys[ki][0] != '!') return -1;
    return key_wait();
}
/* INP1: every key goes through keywait.c's os_key_filter (SHIFT then AC = OFF), as on
   the calculator. Weak: the harnesses build without keywait.c. */
extern int os_key_filter(int k) __attribute__((weak));
extern int os_cur_app __attribute__((weak));
extern int os_resume_app(void) __attribute__((weak));
extern void home_select(int app) __attribute__((weak));
extern void os_power_on_black(void) __attribute__((weak));
static int sim_key(void);
extern void os_wait_begin(void) __attribute__((weak));
int key_wait(void)
{
    if(os_wait_begin) os_wait_begin();      /* KEYS1: a capture asked for (keywait.c) */
    while(1) {
        /* INP2: time passing blinks a cursor as keywait.c's os_key_wait does */
        while(pause_left > 0 && m2_blink_live()) {
            long step = pause_left < 500 ? pause_left : 500;
            sim_pass(step);
            pz_wakes++;
            if(step == 500) m2_blink_set(!m2_blink.off);
            if(!pause_left) pause_end();
        }
        if(pause_left > 0) { sim_pass(pause_left); pause_end(); }
        cg_clock_wait();    /* CLK1: waiting for the key (lib/sys.c's cg_idle) */
        int k = sim_key();
        if(k == SIM_PAUSE) { pause_start(pause_tok); continue; }
        return os_key_filter ? os_key_filter(k) : k;
    }
}
/* BAT2: the battery (batt.c). SIM_BATT=3 (or 2, 1, 17, 18): the OS's state at
   every reading; SIM_BATT=3,2,17: one per reading (at start, then every 10 s in
   the key waits, after ON), the last one kept. Unset: no battery (no readings,
   the pictures' full icon, as before). SIM_BATT_TYPE: System > Battery Settings'
   byte (0 not set, 1 Alkaline, 2 Ni-MH); SIM_BATT_EXT=1: on external power. */
static char const *batt_next_val;
bool os_batt_known(void) { return getenv("SIM_BATT") && *getenv("SIM_BATT"); }
int os_batt_read(void)
{
    static int last;
    if(!batt_next_val) batt_next_val = getenv("SIM_BATT");
    if(batt_next_val && *batt_next_val) {
        last = atoi(batt_next_val);
        char const *c = strchr(batt_next_val, ',');
        if(c) batt_next_val = c + 1;
        else batt_next_val = "";
    }
    if(pauselog) fprintf(stderr, "BATT %d at %u\n", last, sim_now);
    return last;
}
static int sim_batt_type = -2;
int os_batt_type(void)
{
    if(sim_batt_type == -2) sim_batt_type = getenv("SIM_BATT_TYPE") ? atoi(getenv("SIM_BATT_TYPE")) : 0;
    return sim_batt_type;
}
bool os_batt_set_type(int t)
{
    sim_batt_type = t == 1 || t == 2 ? t : 0;
    if(textlog) fprintf(stderr, "BATTERY TYPE %d\n", sim_batt_type);
    return true;
}
bool os_batt_external(void) { return getenv("SIM_BATT_EXT") && atoi(getenv("SIM_BATT_EXT")) == 1; }
/* BATLOG1: the battery log (batlog.c). SIM_BATT_ADC=470,468,...: the raw reading at
   each log entry, one per entry, the last one kept (unset: not read). SIM_RTC: the
   calculator's clock at start, seconds since 1 Jan 2000 (default 9 Dec 2026 08:00);
   it moves with the simulator's clock, through PAUSE= while off too. SIM_USB=1: the
   cable link is open. SIM_LIGHT: the backlight level (default CG100+'s setting, or 29:
   the OS's level 3). The time slept is the PAUSE= time (and the warning's hold).
   SIM_BATLOGLOG=1: a line per entry on stderr; SIM_BATLOGOUT=<file>: at the end, the
   packed log, as the cable's "batlog" message sends it. */
static char const *adc_next;
int os_batlog_adc(void)
{
    static int last = -1;
    if(!adc_next) adc_next = getenv("SIM_BATT_ADC");
    if(adc_next && *adc_next) {
        last = atoi(adc_next);
        char const *c = strchr(adc_next, ',');
        adc_next = c ? c + 1 : "";
    }
    return last;
}
uint32_t os_rtc_s(void)
{
    uint32_t base = getenv("SIM_RTC") ? (uint32_t)strtoul(getenv("SIM_RTC"), NULL, 10) : 850118400u;
    return base + sim_now / 1000;
}
bool os_usb_on(void) { return getenv("SIM_USB") && atoi(getenv("SIM_USB")) == 1; }
uint32_t os_slept_ms(void) { return sim_slept; }
int os_light(void) { return getenv("SIM_LIGHT") ? atoi(getenv("SIM_LIGHT")) : os_backlight > 0 ? os_backlight : 29; }
#include "batlog.h"
void sim_batlog(batlog_t const *e)
{
    static int on = -1;
    if(on < 0) on = getenv("SIM_BATLOGLOG") != NULL;
    if(on) fprintf(stderr, "BATLOG %d t %u adc %u awake %u asleep %u x %u light %u flags %u level %u at %u\n",
        e->kind, e->t, e->adc, e->awake_s, e->asleep_s, e->x, e->light, e->flags, e->level, sim_now);
}
static void batlog_out(void)
{
    extern int batlog_pack(uint8_t *out, int max) __attribute__((weak));
    char const *p = getenv("SIM_BATLOGOUT");
    if(!p || !batlog_pack) return;
    static uint8_t b[BATLOG_MAX];
    int n = batlog_pack(b, sizeof b);
    FILE *f = fopen(p, "wb");
    if(f) { if(n > 0) fwrite(b, 1, n, f); fclose(f); }
}
/* the warning's 3 s: the clock moves, no key is taken */
void os_batt_hold(int ms)
{
    if(textlog) fprintf(stderr, "HOLD %d\n", ms);
    if(pauselog) fprintf(stderr, "HOLD %d at %u\n", ms, sim_now);
    if(getenv("SIM_HOLDSHOT")) { dump(); exit(0); }     /* the picture held (the warning) */
    sim_now += ms;
    sim_slept += ms;            /* BATLOG1: (cg_sleep_ms on the calculator) */
}

/* Off (keywait.c's os_power_off has saved and kept the picture). PWR1: on the
   calculator this is the OS's PowerOff (lib/power.c), which the simulator cannot
   run; here the panel goes dark as it does then (and as the old off did), the keys
   until ON are ignored, as on the OS; a script that ends here shows the dark screen */
extern bool os_off_quiet(void) __attribute__((weak));
extern bool os_power_off_message(void) __attribute__((weak));
extern void (*os_hw_wake)(void) __attribute__((weak));

/* BOOT2: what the panel shows, frame by frame, from the off to the screen
   after ON. SIM_FRAMELOG=1: a line per frame on stderr,
     FRAME <n> <what> black <px> white <px> other <px>
   (what: off-still, off-crt, off-black: boot.c's power-off, BOOT3; off-black
   also the black at once with it off; os-message, os-off, os-wake,
   os-putdisp: the OS's PowerOff as modelled below; cg-wake: CG100+ the moment
   it returns; cg-start: the black at a power-on start), and
   SIM_FRAMEDIR=<dir>: each frame as <dir>/<n>-<what>.ppm (396 x 224). */
void sim_frame(char const *what, uint16_t const *fb)
{
    static int n;
    if(!getenv("SIM_FRAMELOG") && !getenv("SIM_FRAMEDIR")) return;
    long black = 0, white = 0, other = 0;
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) {
        if(fb[i] == 0x0000) black++;
        else if(fb[i] == 0xffff) white++;
        else other++;
    }
    if(getenv("SIM_FRAMELOG"))
        fprintf(stderr, "FRAME %d %s black %ld white %ld other %ld\n", n, what, black, white, other);
    char const *dir = getenv("SIM_FRAMEDIR");
    if(dir) {
        char path[512];
        snprintf(path, sizeof path, "%s/%03d-%s.ppm", dir, n, what);
        FILE *f = fopen(path, "wb");
        if(f) {
            fprintf(f, "P6\n%d %d\n255\n", DWIDTH, DHEIGHT);
            for(int i = 0; i < DWIDTH * DHEIGHT; i++) {
                uint16_t c = fb[i];
                fputc((c >> 11) << 3, f); fputc(((c >> 5) & 63) << 2, f); fputc((c & 31) << 3, f);
            }
            fclose(f);
        }
    }
    n++;
}
/* ... the screen as the panel shows it (the theme's colours) */
void sim_frame_shown(char const *what)
{
    static uint16_t shown[DWIDTH * DHEIGHT];
    if(!getenv("SIM_FRAMELOG") && !getenv("SIM_FRAMEDIR")) return;
    if(theme_cur) {
        theme_frame();
        for(int y = 0; y < DHEIGHT; y++) theme_row(shown + DWIDTH * y, gint_vram + DWIDTH * y, 0, DWIDTH, y);
        sim_frame(what, shown);
    }
    else sim_frame(what, gint_vram);
}
/* BOOT2: a key written "!KEY" next in the script: pressed while the power-off plays */
bool sim_off_key_next(void)
{
    for(int i = ki; i < nkeys; i++) {
        if(!strncmp(keys[i], "wait=", 5)) continue;
        return keys[i][0] == '!';
    }
    return false;
}

/* Off (keywait.c's os_power_off has saved and kept the picture). PWR1: on the
   calculator this is the OS's PowerOff (lib/power.c), which the simulator cannot
   run; here the panel goes dark as it does then (and as the old off did), the keys
   until ON are ignored, as on the OS; a script that ends here shows the dark screen.
   BOOT2: the frames the OS's PowerOff puts on the panel, as read from its code
   (OS 02.20; REPORT-boot2.md), go to SIM_FRAMELOG:
   - r4 = 1 only: its off message (0x8030753E): its screen cleared to white
     (Bdisp_AllClr_VRAM) and a picture, put on the panel, for about a second;
   - the panel off (duty 0, Display OFF, Sleep In) until ON;
   - on ON (0x80307420): LCD init with 1 (0x80073FB0): the whole panel black,
     then 6..389 x 0..215 white (0x8007BA80(-1, 3)), the frame, Display ON;
     the backlight at its level;
   - r4 = 0 only: Bdisp_PutDisp_DD (0x8007B4DE) at the end: its screen, which
     lib/power.c filled from gint_vram's middle 384 x 216.
   Then it returns: os_hw_wake (lib's cg_power_wake). */
void os_hw_off(void)
{
    static uint16_t pic[DWIDTH * DHEIGHT], osv[384 * 216];
    for(int y = 0; y < 216; y++)        /* lib/power.c: the OS's screen from ours */
        memcpy(osv + 384 * y, gint_vram + DWIDTH * (y + (DHEIGHT - 216) / 2) + (DWIDTH - 384) / 2, 384 * 2);
    bool quiet = os_off_quiet && os_off_quiet();     /* BAT2: dead batteries (PowerOff(0)) */
    bool message = os_power_off_message ? os_power_off_message() : !quiet;
    if(getenv("SIM_FRAMELOG")) {
        long lit = 0;
        for(int i = 0; i < 384 * 216; i++) lit += osv[i] != 0;
        fprintf(stderr, "OS PowerOff(%d): its screen %ld of %d pixels not black\n", message, lit, 384 * 216);
    }
    if(message) {
        for(int i = 0; i < DWIDTH * DHEIGHT; i++) pic[i] = 0;
        for(int y = 0; y < 216; y++) for(int x = 6; x < 390; x++) pic[y * DWIDTH + x] = 0xffff;
        sim_frame("os-message", pic);
    }
    cg_clock_os();          /* CLK1: as lib/power.c, before the OS's power-off */
    if(clocklog_on()) fprintf(stderr, "POWER OFF at %u\n", sim_now);
    static uint16_t ours[DWIDTH * DHEIGHT];     /* (the OS never touches gint's VRAM) */
    memcpy(ours, gint_vram, sizeof ours);
    dclear(0x0000);
    dupdate();
    sim_frame("os-off", gint_vram);
    if(textlog) fprintf(stderr, "POWER OFF%s\n", quiet ? " (batteries)" : "");
    if(pauselog) fprintf(stderr, "POWER OFF%s at %u\n", quiet ? " (batteries)" : "", sim_now);
    while(1) {
        int k = sim_key();
        if(k == SIM_PAUSE) { sim_now += pause_tok; continue; }      /* time passes while off */
        if(k == K_ON) break;
    }
    memcpy(gint_vram, ours, sizeof ours);
    for(int i = 0; i < DWIDTH * DHEIGHT; i++) pic[i] = 0;
    for(int y = 0; y < 216; y++) for(int x = 6; x < 390; x++) pic[y * DWIDTH + x] = 0xffff;
    sim_frame("os-wake", pic);
    if(!message) {
        for(int y = 0; y < 216; y++) memcpy(pic + y * DWIDTH + 6, osv + 384 * y, 384 * 2);
        sim_frame("os-putdisp", pic);
    }
    if(&os_hw_wake && os_hw_wake) os_hw_wake();
    if(textlog) fprintf(stderr, "POWER ON\n");
    if(pauselog) fprintf(stderr, "POWER ON at %u\n", sim_now);
}
/* KEYS1 (keywait.c's os_capture_hold): a key next in the script (not a
   pause) ends the capture's box and stays there for the screen after.
   SIM_POWERON=1: the loader started CG100+ at power-on. */
bool sim_boot_key_next(void)
{
    for(int i = ki; i < nkeys; i++) {
        if(!strncmp(keys[i], "wait=", 5)) continue;
        return strncmp(keys[i], "PAUSE=", 6) && strcmp(keys[i], "IDLE") && strcmp(keys[i], "BLINK");
    }
    return false;
}
/* BOOT3: instructions so far (this PC's, user mode), for boot.c's SIM_PANELCOST */
long long sim_instructions(void)
{
    static int fd = -2;
    if(fd == -2) {
        struct perf_event_attr a;
        memset(&a, 0, sizeof a);
        a.type = PERF_TYPE_HARDWARE; a.size = sizeof a; a.config = PERF_COUNT_HW_INSTRUCTIONS;
        a.exclude_kernel = 1; a.exclude_hv = 1;
        fd = syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    }
    long long v = 0;
    if(fd < 0 || read(fd, &v, sizeof v) != sizeof v) v = 0;
    return v;
}
bool cg_power_on_start(void) { return getenv("SIM_POWERON") && atoi(getenv("SIM_POWERON")) == 1; }

static int sim_key(void)
{
    cost_report();
    if(hold_code >= 0) {
        if(sim_repeats(hold_code) && hold_next <= hold_end) {
            sim_now = hold_next;
            held_ms = (int)(hold_next - hold_t0);
            hold_next += KEY_REPEAT_NEXT_MS;
            if(textlog) fprintf(stderr, "KEY (repeat %d ms)\n", held_ms);
            m2_blink_key();
            return hold_code;
        }
        if(sim_now < hold_end) sim_now = hold_end;
        if(hold_on && ki >= nkeys) dump();
        hold_code = -1;
    }
    held_ms = 0;
    while(ki < nkeys) {
        char const *k = keys[ki++];
        if(!strncmp(k, "wait=", 5)) continue;
        cost_key = k;
        if(textlog) fprintf(stderr, "KEY %s\n", k);
        if(*k == '!') k++;
        if(!strcmp(k, "IDLE")) { vars_idle(); continue; }     /* SAVE1: a pause in the keys (keywait.c) */
        if(!strncmp(k, "PAUSE=", 6)) { pause_tok = atol(k + 6); return SIM_PAUSE; }   /* BAT1 */
        if(!strcmp(k, "BLINK")) {               /* INP2: the shared blink (math2d.h); nothing blinks: nothing happens */
            if(m2_blink_live()) m2_blink_set(!m2_blink.off);
            continue;
        }
        if(!strcmp(k, "RESTART")) { popup_whole_frame = false; popup_art = NULL; longjmp(restart, 1); }
        char const *colon = strchr(k, ':');
        int nlen = colon ? (int)(colon - k) : (int)strlen(k);
        for(unsigned i = 0; i < sizeof names / sizeof *names; i++)
            if((int)strlen(names[i].name) == nlen && !strncmp(k, names[i].name, nlen)) {
                m2_blink_key();
                if(colon) {             /* EZ2: held */
                    hold_code = names[i].code;
                    hold_t0 = sim_now;
                    hold_end = sim_now + (uint32_t)atol(colon + 1);
                    hold_next = sim_now + KEY_REPEAT_FIRST_MS;
                    hold_on = colon[strlen(colon) - 1] == '+';
                }
                return names[i].code;
            }
        fprintf(stderr, "unknown key %s\n", k);
        exit(2);
    }
    dump();
    return 0;
}

/* EXAMLOCK: lib/sys.c's cg_init() asks lib/exam.c first; the sim fakes the OS's
   Exam Mode log in flash (SIM_EXAM, see the top) and asks the same code. */
#include "../../lib/exam.c"
static uint8_t sim_exam_log[CG_EXAM_SLOTS * CG_EXAM_SLOT];
static void sim_exam_record(int slot, unsigned state)
{
    uint8_t *s = sim_exam_log + slot * CG_EXAM_SLOT;
    s[0] = 0x0f; s[1] = 0xff;               /* committed */
    s[2] = state >> 8; s[3] = state & 0xff;
    s[4] = 0; s[5] = 2;                     /* kind 2 */
}
bool cg_init(void)
{
    char const *e = getenv("SIM_EXAM");
    if(e && !*e) e = NULL;
    memset(sim_exam_log, 0xff, sizeof sim_exam_log);
    if(e && (!strcmp(e, "1") || !strcmp(e, "on")))
        sim_exam_record(0, 0x95ff);
    else if(e && !strcmp(e, "off"))
        sim_exam_record(0, 0x95ff), sim_exam_record(1, 0x9505);
    else if(e && !strcmp(e, "unknown"))
        sim_exam_record(0, 0x1234);
    else if(e && !strcmp(e, "full"))
        for(int i = 0; i < CG_EXAM_SLOTS; i++) sim_exam_record(i, 0x9505);
    else if(e && strcmp(e, "0"))
        { fprintf(stderr, "SIM_EXAM: 1, on, off, unknown, full or 0\n"); exit(2); }
    return cg_exam_allowed((char const *)m2_os + 0x20020, sim_exam_log);
}

int main(int argc, char **argv)
{
    static uint8_t os[12 << 20];
    char const *img = getenv("CG100_OS") ? getenv("CG100_OS") : "os-2.20.bin";
    FILE *f = fopen(img, "rb");
    if(!f) { perror(img); return 1; }
    fread(os, 1, sizeof os, f); fclose(f);
    m2_os = os;
    if(!cg_init()) {                /* EXAMLOCK: as on the calculator, before anything */
        /* EZ3: the calculator's cg_exam_say draws these two lines with gint's font and waits
           for a key; the sim logs them (exam.c's own text) and still draws nothing else */
        extern char const cg_app_name[];
        char line[48];
        cg_exam_text((char const *)m2_os + 0x20020, cg_app_name, line, sizeof line);
        fprintf(stderr, "EXAMSAY %s\nEXAMSAY %s\n", line, CG_EXAM_PRESS);
        fprintf(stderr, "cg_init: refused (Exam Mode, or an OS without a proved check)\n");
        return 1;
    }
    /* GT5: a fresh CG100+ starts in Degree; the suites' frames were scraped
       from the real OS in Radian, so tests/run.sh sets SIM_RAD (only the
       default: saved settings still win) */
    if(getenv("SIM_RAD")) settings_default_angle = 1;
    /* EZ3: Lowercase Letters is On for a fresh CG100+; the suites' frames have capitals, so
       tests/run.sh sets SIM_LOWER=0 (only the default: saved settings still win) */
    { char const *lw = getenv("SIM_LOWER"); if(lw) settings_default_lower = lw[0] != '0'; }
    calc_load_settings();
    { void rawpack_init(void); rawpack_init(); }
    textlog = getenv("SIM_TEXTLOG") != NULL;
    pauselog = getenv("SIM_PAUSELOG") != NULL;
    if(getenv("SIM_FULL")) os_full_screen = true;
    if(getenv("SIM_VANILLA")) os_extras = false;
    cg_clock_init();            /* CLK1: as lib's cg_init (the fake registers: the OS's clock) */
    settings_power_apply();     /* ... and main.c's Power Mode */
    if(getenv("SIM_THEME")) {
        /* THEME1: SIM_THEME=<number or name> ("dark", "solarized-light"): as if chosen in
           System > Display Settings > Theme */
        char const *t = getenv("SIM_THEME");
        int n = atoi(t);
        for(int i = 0; i < theme_count; i++) {
            char a[32], b[32]; int la = 0, lb = 0;
            for(char const *p = palettes[i].name; *p && la < 31; p++) if(*p != ' ') a[la++] = *p | 0x20;
            for(char const *p = t; *p && lb < 31; p++) if(*p != ' ' && *p != '-' && *p != '_') b[lb++] = *p | 0x20;
            a[la] = b[lb] = 0;
            if(!strcmp(a, b)) n = i;
        }
        set_v[SI_THEME] = n;
        theme_set(n);
    }
    if(getenv("SIM_FBPLAIN")) theme_fb_plain = true;    /* FEMBOY: the extras over the frame left out (tests) */
    /* the angle unit, for tests (cleartest.py); set_v too: a Settings menu writes it back */
    if(getenv("SIM_DEG")) { ev_angle = ANGLE_DEG; set_v[SI_ANGLE] = 0; }
    if(getenv("SIM_ADVANCED")) set_v[SI_LEVEL] = 1;     /* GIAC1: the Advanced tube (giac1test.py) */
    for(char const *sv = getenv("SIM_VARS"); sv && sv[0] >= 'A' && sv[0] <= 'Z' && sv[1] == '='; ) {     /* SIM_VARS=A=2,B=0.5 */
        char *end;
        ev_vars[sv[0] - 'A'].d = strtod(sv + 2, &end);
        ev_vars[sv[0] - 'A'].exact = false;
        sv = *end == ',' ? end + 1 : NULL;
    }
    if(getenv("SIM_X")) { ev_vars[26].d = atof(getenv("SIM_X")); ev_vars[26].exact = false; }
    if(getenv("SIM_ANS")) ev_ans = ev_real(atof(getenv("SIM_ANS")));       /* UX8: Ans before the app starts */
    if(getenv("SIM_ABI")) ev_complex = 1;          /* UX3: Complex Mode a+bi (sim --cas) */
    if(argc > 1 && !strcmp(argv[1], "--palettes")) {
        /* THEME1: the palettes and the settings record's layout, for tests/themetest.py */
        printf("SI_COUNT %d SI_THEME %d THEMES %d\n", SI_COUNT, SI_THEME, theme_count);
        for(int i = 0; i < theme_count; i++) {
            palette_t const *p = &palettes[i];
            printf("PAL %d|%s|bg=%04x ink=%04x bar=%04x bar_ink=%04x sel=%04x sel_ink=%04x accent=%04x muted=%04x hi=%04x "
                   "dim=%04x bezel=%04x red=%04x green=%04x magenta=%04x cyan=%04x yellow=%04x ic1=%04x ic2=%04x ic3=%04x ex=%x\n", i, p->name,
                   p->bg, p->ink, p->bar, p->bar_ink, p->sel, p->sel_ink, p->accent, p->muted, p->hi, p->dim, p->bezel,
                   p->red, p->green, p->magenta, p->cyan, p->yellow, p->ic1, p->ic2, p->ic3, p->extras);
        }
        printf("TAGS %04x %04x %04x %04x %04x\n", TH_T_DIM, TH_T_SEL, TH_T_SEL_INK, TH_T_INK, TH_T_GRID);
        theme_set(1);
        for(int i = 1; i < theme_count; i++) { theme_set(i); printf("GRID %d %04x\n", i, theme_map(TH_T_GRID, false)); }
        theme_set(0);
        return 0;
    }
    if(argc > 1 && !strcmp(argv[1], "--width")) {
        /* NOV1FIX2: each stdin line's width in the menu font (Casio codes as bytes): tests/nov1fix2test.py checks
           that every Math ERROR reason fits its box */
        char in[512];
        while(fgets(in, sizeof in, stdin)) {
            in[strcspn(in, "\r\n")] = 0;
            printf("%d\n", os_text_width(OSF_MENU, in));
        }
        return 0;
    }
    if(argc > 1 && !strcmp(argv[1], "--value")) {
        /* OPT1: ev_value() as graphs call it: each line of stdin worked out for x = each of the values
           below (Radian, then Degree), one line out per value: ok, the bits of the result, the reason.
           tests/opt1test.py compares this with SIM_NOEVCACHE=1 (the line cache off) */
        static double const xs[] = { 0, 1, -1, 2, -2, 0.5, -0.5, 3, 1e-9, -1e-9, 1e8, -1e8, 0.1, 1.5707963267948966,
            3.141592653589793, -3.141592653589793, 45, 90, 180, 270, 360, 30, 60, 1e-300, 7.25, -7.25, 0.3333333333333333,
            2.718281828459045, 1e15, 123456789, 0.999999999, 1.000000001, 4, 9, 16, -8, -27, 0.25, 100, 1e-5 };
        char line[300];
        while(fgets(line, sizeof line, stdin)) {
            line[strcspn(line, "\n")] = 0;
            for(int ang = 0; ang < 2; ang++) {
                ev_angle = ang ? ANGLE_DEG : ANGLE_RAD;
                for(unsigned i = 0; i < sizeof xs / sizeof *xs; i++) {
                    ev_vars[26].d = xs[i]; ev_vars[26].exact = false; ev_vars[26].n = 0; ev_vars[26].im = 0;
                    ev_vars[0].d = xs[i] / 2; ev_vars[0].exact = false; ev_vars[0].n = 0; ev_vars[0].im = 0;
                    double r = 0;
                    extern char const *ev_reason;
                    ev_reason = NULL;
                    bool ok = ev_value(line, &r);
                    uint64_t b; memcpy(&b, &r, 8);
                    printf("%d %016llx %s\n", ok, (unsigned long long)b, ev_reason ? ev_reason : "-");
                }
            }
        }
        return 0;
    }
    if(argc > 1 && !strcmp(argv[1], "--eval")) {
        /* Evaluator harness: one ASCII line per input line; "@deg" "@rad" "@gra"
           "@real" "@abi" set modes, "@A=expr" a variable. Prints
           "OK <result as linear text> | <value, 17 digits>" or "ERR <code>". */
        char in[1024], lin[512];
        while(fgets(in, sizeof in, stdin)) {
            in[strcspn(in, "\r\n")] = 0;
            if(!strcmp(in, "@deg")) { ev_angle = ANGLE_DEG; continue; }
            if(!strcmp(in, "@rad")) { ev_angle = ANGLE_RAD; continue; }
            if(!strcmp(in, "@gra")) { ev_angle = ANGLE_GRA; continue; }
            if(!strcmp(in, "@real")) { ev_complex = 0; continue; }
            if(!strcmp(in, "@abi")) { ev_complex = 1; continue; }
            if(!strcmp(in, "@polar")) { ev_complex = 2; continue; }       /* CX1 */
            if(in[0] == '@' && strchr("yrXt", in[1]) && in[2] >= '1' && in[2] <= '9') {    /* GT4: "@y1=expr" a function memory (r, X, t: r=, X=, Param) */
                char *q = in + 2;
                int f = (int)strtol(q, &q, 10);
                if(*q == '=' && f >= 1 && f <= VARS_FUNCS) {
                    int ty = in[1] == 'y' ? VF_Y : in[1] == 'r' ? VF_R : in[1] == 'X' ? VF_X : VF_PARAM;
                    expr_t *e = m2_new(NULL, 0, false);
                    cursor_t c = { e, 0 };
                    m2_insert_string(&c, q + 1);
                    vars_set_fn(f - 1, (vars_fnattr_t){ ty, 0, 0, 0, 1 }, e, NULL);
                    m2_free(e);
                }
                continue;
            }
            expr_t *out = m2_new(NULL, 0, false);
            fnmem_prep(in, sizeof in);   /* GT4: `y1(2) (fn_fnmem.h) */
            fn_prep(in, sizeof in);      /* as m2_to_ascii does (fn_prep.h) */
            int rc = ev_line(in, out);
            if(rc) printf("ERR %d\n", rc);
            else {
                m2_to_linear(out, lin, sizeof lin);
                printf("OK %s | %.17g | %.17g\n", lin, ev_ans.d, ev_ans.im);
                if(ev_calc_note && getenv("SIM_NOTE")) printf("NOTE %s\n", EV_CALC_NOTE);   /* UX7 (tests/ux7test.py) */
            }
            m2_free(out);
        }
        return 0;
    }
    if(argc > 1 && !strcmp(argv[1], "--cas")) {
        /* Symbolic commands, drawn: sim --cas "expand((x+1)^(3))" ... > out.ppm
           (one result per line, as Calculate would show them; errors as text) */
        dclear(0xffff);
        int y = OS_Y + 30;
        cas_area_wanted = true;         /* NOV1FIX3: the engine's every line; Calculate asks only after an "area" search */
        for(int i = 2; i < argc; i++) {
            expr_t *out = m2_new(NULL, 0, false);
            int code = 0, w, up, down;
            if(!cas_line(argv[i], out, &code)) { fprintf(stderr, "not a command: %s\n", argv[i]); continue; }
            if(code) { cursor_t c = { out, 0 }; m2_insert_string(&c, ev_message(code)); }
            m2_measure(out, &w, &up, &down);
            m2_draw(out, OS_X + 4, y + up, NULL);
            char lin[512];
            m2_to_linear(out, lin, sizeof lin);
            fprintf(stderr, "%s\n", lin);
            if(code && ev_reason && getenv("SIM_REASON")) fprintf(stderr, "    %s\n", ev_reason);      /* why (tests/uxtest.py) */
            if(!code && cas_note[0]) fprintf(stderr, "    note: %s\n", cas_note);           /* UX3: the line under the result */
            if(!code && cas_area_note[0] && getenv("SIM_WORK")) fprintf(stderr, "    area: %s\n", cas_area_note);     /* PFIX3: and the area's line (with the Working) */
            if(getenv("SIM_CASTEXT") && !code && cas_ans_symbolic()) {      /* CQ1: the answer in SymPy syntax (tests/cqsweep.py, cqtest.py) */
                static char ct[4096];
                cx av = cas_parse("Ans");
                if(av && cas_text(av, ct, sizeof ct) > 0) fprintf(stderr, "    = %s\n", ct);
            }
            if(getenv("SIM_WORK"))              /* the Working lines too */
                for(int w = 0; w < cas_work_n(); w++) {
                    char t[300] = "";
                    if(cas_work_expr(w)) cas_text(cas_work_expr(w), t, sizeof t);
                    if(cas_work_txt(w)[0]) cas_work_row_text(w, t, sizeof t);
                    fprintf(stderr, "    %s %s\n", cas_work_label(w), t);
                }
            y += up + down + 8;
            m2_free(out);
        }
        dump();
    }
    keys = argv + 1; nkeys = argc - 1;
    sim_argc = argc; sim_argv = argv;

    atexit(batlog_out);         /* BATLOG1 */
    { extern void batt_start(void) __attribute__((weak)); if(batt_start) batt_start(); }   /* BAT2: as main.c */
    char const *want = getenv("SIM_APP") ? getenv("SIM_APP") : "calc";
    int app = -1;
    extern int home_run(void) __attribute__((weak));    /* (the harnesses build without home.c) */
    if(!strcmp(want, "home") && home_run) {     /* the HOME screen itself (an app picked: HOME again) */
        cost_start();
        setjmp(restart);
        while(1) home_run();
    }
    if(!strcmp(want, "os") && home_run) {       /* PERF2: main.c's loop: HOME, the app picked, HOME again */
        cost_start();
        setjmp(restart);
        vars_save_if_dirty();
        int resume = os_resume_app ? os_resume_app() : -1;      /* INP1: as main.c */
        if(os_power_on_black) os_power_on_black();           /* BOOT3: as main.c */
        if(resume < 0) {            /* FEMBOY: as main.c (its line is drawn and kept, not a screen's text) */
            int tl = textlog;
            textlog = 0;
            theme_splash();
            textlog = tl;
        }
        while(1) {
            int a = resume >= 0 ? resume : home_run();
            if(resume >= 0) { home_select(resume); resume = -1; }
            if(a >= 0 && a < APP_COUNT) { if(&os_cur_app) os_cur_app = a; apps[a].run(); if(&os_cur_app) os_cur_app = -1; vars_app_leave(); }
        }
    }
    for(int i = 0; i < APP_COUNT; i++)
        if(!strcmp(want, apps[i].sim)) app = i;
    if(app < 0) { fprintf(stderr, "unknown SIM_APP %s\n", want); return 2; }

    if(ki < nkeys && !strcmp(keys[ki], "HOME")) ki++;
    while(ki < nkeys && !strncmp(keys[ki], "wait=", 5)) ki++;
    /* Calculate's "1" is only skipped when SIM_APP is unset, as the Calculate
       suite always ran */
    bool skip = strcmp(want, "sys") && (app != 0 || !getenv("SIM_APP"));
    if(skip && ki < nkeys && !strcmp(keys[ki], badge[app])) ki++;
    cost_start();
    setjmp(restart);
    if(&os_cur_app) os_cur_app = app;            /* INP1: SHIFT+AC records it */
    while(1) { vars_save_if_dirty(); apps[app].run(); vars_app_leave(); }     /* as main.c's loop (SIM_STORE) */
}
