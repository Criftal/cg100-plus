/* BOOT3 (boot2test.py): the power-off's renderer alone (src/boot.c, built
   with BOOT_NO_PLAY: no clock, no keys, no display). The still, held, the
   squash to a line, the line to a dot, the dot out, black.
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
static bool no_memory;                  /* (check 13: no room for the tables) */
static void *test_malloc(size_t n) { return no_memory ? NULL : malloc(n); }
#define malloc test_malloc
#include "../src/boot.c"
#undef malloc

#define N (W * H)
static uint16_t still[N], panel[N], fresh[N], buf[2][N];
#define NF 80
static uint16_t *hist[NF];
static int hist_t[NF], nf;
static int bad;

static void report(bool ok, char const *what)
{
    printf("%s %s\n", ok ? "ok" : "FAIL", what);
    bad += !ok;
}
static int r5(uint16_t c) { return c >> 11; }
static int g6(uint16_t c) { return (c >> 5) & 63; }
static bool rows_black(uint16_t const *p, int y0, int y1)
{
    for(int i = y0 * W; i < y1 * W; i++) if(p[i]) return false;
    return true;
}

/* plays it at these moments into the panel (only the rows each frame says),
   drawing into one buffer or two in turn (the calculator's), each filled with
   rubbish first; keeps every panel. Returns false if a frame breaks a rule:
   rows not 4-aligned, rows lit outside those sent, ... */
static bool play(int const *ts, int nts, int bufs, bool *ended_black, bool *black_outside)
{
    int r[2];
    for(int b = 0; b < 2; b++) memset(buf[b], 0x55, sizeof buf[b]);
    memset(panel, 0x33, sizeof panel);
    off_begin(still);
    bool ok = true;
    *black_outside = true;
    nf = 0;
    for(int i = 0; i < nts; i++) {
        uint16_t *o = buf[bufs == 2 ? i & 1 : 0];
        int f = off_frame(ts[i], o, r);
        if(f) {
            if(r[0] < 0 || r[1] > H || r[0] >= r[1] || (r[0] & 3) || ((r[1] & 3) && r[1] != H)) ok = false;
            memcpy(panel + r[0] * W, o + r[0] * W, (r[1] - r[0]) * W * 2);
        }
        else if(ts[i] == 0 || ts[i] >= OFF_MS) ok = false;
        /* the rows lit now are [lit0, lit1): all else black */
        if(ts[i] >= T_SQUASH && (!rows_black(panel, 0, lit0 < lit1 ? lit0 : H) || !rows_black(panel, lit0 < lit1 ? lit1 : H, H)))
            *black_outside = false;
        if(nf < NF) {
            if(!hist[nf]) hist[nf] = malloc(sizeof panel);
            memcpy(hist[nf], panel, sizeof panel);
            hist_t[nf++] = ts[i];
        }
    }
    *ended_black = rows_black(panel, 0, H);
    return ok;
}

/* every kept panel is the frame drawn whole at its moment */
static int whole_mismatches(void)
{
    int bad_frames = 0, r[2];
    for(int i = 0; i < nf; i++) {
        off_begin(still);
        memset(fresh, 0x77, sizeof fresh);
        off_frame(0, fresh, r);
        if(hist_t[i]) off_frame(hist_t[i], fresh, r);
        bad_frames += memcmp(fresh, hist[i], sizeof fresh) != 0;
    }
    return bad_frames;
}

static int seq(int *ts, int step)
{
    int n = 0;
    for(int t = 0; ; t += step) { ts[n++] = t < OFF_MS ? t : OFF_MS; if(t >= OFF_MS) break; }
    return n;
}

static void light(int t, long *sr, long *sg, long *lit, int box[4])
{
    int r[2];
    off_begin(still);
    off_frame(0, fresh, r);
    off_frame(t, fresh, r);
    *sr = *sg = *lit = 0;
    box[0] = W; box[1] = H; box[2] = -1; box[3] = -1;
    for(int y = 0; y < H; y++) for(int x = 0; x < W; x++) {
        uint16_t c = fresh[y * W + x];
        if(!c) continue;
        *sr += r5(c); *sg += g6(c); (*lit)++;
        if(x < box[0]) box[0] = x;
        if(y < box[1]) box[1] = y;
        if(x > box[2]) box[2] = x;
        if(y > box[3]) box[3] = y;
    }
}

int main(void)
{
    char msg[200];
    int r[2];
    boot_still();
    memcpy(still, gint_vram, sizeof still);

    /* 1. the cut */
    memset(buf[0], 0x55, sizeof buf[0]);
    bool begun = off_begin(still);
    int f = off_frame(0, buf[0], r);
    report(begun && f == 1 && r[0] == 0 && r[1] == H && !memcmp(buf[0], still, sizeof still),
           "the first frame is the still, whole (all 224 rows sent)");

    /* 2. held */
    int drawn = 0;
    memset(buf[1], 0x55, sizeof buf[1]);
    for(int t = OFF_FRAME_MS; t < T_SQUASH; t += OFF_FRAME_MS) drawn += off_frame(t, buf[1], r);
    bool untouched = true;
    for(int i = 0; i < N; i++) untouched &= buf[1][i] == 0x5555;
    sprintf(msg, "it is held %d ms: nothing drawn, nothing sent (%d frames drew)", T_SQUASH, drawn);
    report(!drawn && untouched, msg);

    /* 3-6. drawn by changes = drawn whole; black at the end; black stays black */
    static int ts[200];
    struct { int step, bufs; } runs[] = { { 16, 1 }, { 16, 2 }, { 37, 2 } };
    bool all_black_end = true, all_outside = true;
    for(int k = 0; k < 3; k++) {
        int n = seq(ts, runs[k].step);
        bool end, outside;
        bool rules = play(ts, n, runs[k].bufs, &end, &outside);
        int mm = whole_mismatches();
        sprintf(msg, "every %d ms, %s: each frame sends 4-row-aligned rows, and the panel is the frame drawn whole (%d of %d frames differ)",
                runs[k].step, runs[k].bufs == 2 ? "two buffers in turn (the calculator's)" : "one buffer", mm, nf);
        report(rules && !mm, msg);
        all_black_end &= end;
        all_outside &= outside;
    }
    /* late frames (a slow frame skips ahead): 0, 16, 32, 80, ... */
    {
        int n = 0;
        for(int t = 0; t < OFF_MS; t += (n % 5 == 3) ? 48 : 16) ts[n++] = t;
        ts[n++] = OFF_MS;
        bool end, outside;
        bool rules = play(ts, n, 2, &end, &outside);
        int mm = whole_mismatches();
        sprintf(msg, "late frames (some 48 ms apart), two buffers: the panel is the frame drawn whole (%d of %d differ)", mm, nf);
        report(rules && !mm, msg);
        all_black_end &= end;
        all_outside &= outside;
    }
    report(all_black_end, "at the end the panel is black, every pixel (each run)");
    report(all_outside, "black stays black: from the squash on, every row outside those lit is black");

    /* 7. brighter and redder as it squashes; the band narrows */
    long sr0, sg0, l0, sr1, sg1, l1;
    int b0[4], b1[4];
    light(T_SQUASH + 16, &sr0, &sg0, &l0, b0);
    light(T_SQUASH + 84, &sr1, &sg1, &l1, b1);          /* (before the line's beam comes in) */
    double red0 = (double)sr0 / l0, red1 = (double)sr1 / l1, gr0 = (double)sg0 / (2.0 * sr0), gr1 = (double)sg1 / (2.0 * sr1);
    double row0 = (double)sr0 / (b0[3] - b0[1] + 1), row1 = (double)sr1 / (b1[3] - b1[1] + 1);
    sprintf(msg, "the squash: narrower (rows %d-%d to %d-%d), brighter (red %.1f to %.1f a lit pixel, %.0f to %.0f a row), redder (green/red %.2f to %.2f)",
            b0[1], b0[3], b1[1], b1[3], red0, red1, row0, row1, gr0, gr1);
    report((b1[3] - b1[1]) * 10 < (b0[3] - b0[1]) * 7 && red1 > red0 + 0.5 && row1 > row0 * 1.15 && gr1 < gr0 * 0.8, msg);

    /* 8. the line: one across the panel, a red-white core */
    long sr, sg, l;
    int bx[4];
    light(T_BEAT + 16, &sr, &sg, &l, bx);
    uint16_t c = fresh[(H / 2) * W + W / 2], e = fresh[(H / 2 - 6) * W + W / 2];
    sprintf(msg, "the line: rows %d-%d, columns %d-%d; core %04x (red-white), 6 rows off it %04x (red glow)",
            bx[1], bx[3], bx[0], bx[2], c, e);
    report(bx[3] - bx[1] <= 24 && bx[0] == 0 && bx[2] == W - 1 && r5(c) == 31 && g6(c) > 40 && r5(e) > 3 * g6(e) / 2 + 2 && r5(e) < 31, msg);

    /* 9. the dot */
    light(T_DOT + 16, &sr, &sg, &l, bx);
    c = fresh[(H / 2) * W + W / 2];
    sprintf(msg, "the dot: in %d-%d x %d-%d (the panel's middle), core %04x (red-white)", bx[0], bx[2], bx[1], bx[3], c);
    report(bx[2] - bx[0] <= 72 && bx[3] - bx[1] <= 72 && abs((bx[0] + bx[2]) / 2 - W / 2) <= 1
           && abs((bx[1] + bx[3]) / 2 - H / 2) <= 1 && r5(c) == 31 && g6(c) > 40, msg);

    /* 10. it fades: never brighter, frame after frame, once the dot is held */
    long prev = -1;
    bool falls = true;
    int frames = 0;
    for(int t = T_DOT + DOT_HOLD; t < OFF_MS; t += 16) {
        light(t, &sr, &sg, &l, bx);
        long s = sr * 2 + sg;
        if(prev >= 0 && s > prev) falls = false;
        prev = s;
        frames++;
    }
    sprintf(msg, "the dot fades: dimmer every frame (%d frames), not black before the end", frames);
    report(falls && prev > 0, msg);

    /* 11. no bands: the glow steps by one at most between neighbours */
    light(T_DOT + 16, &sr, &sg, &l, bx);
    int worst = 0;
    for(int y = H / 2 - 20; y <= H / 2 + 20; y++)
        for(int x = W / 2 + 14; x < W / 2 + 34; x++) {
            int d = abs(r5(fresh[y * W + x]) - r5(fresh[y * W + x + 1]));
            if(d > worst) worst = d;
        }
    sprintf(msg, "no bands: past the dot's core its glow's red steps by %d at most between neighbours (dithered)", worst);
    report(worst <= 1, msg);

    /* 12. the rows it sends: a frame with the line or the dot sends few */
    off_begin(still);
    int most = 0;
    for(int t = 0; t <= OFF_MS; t += 16) {
        int sent = off_frame(t < OFF_MS ? t : OFF_MS, buf[0], r) ? r[1] - r[0] : 0;
        if(t >= T_BEAT + 16 && sent > most) most = sent;
    }
    sprintf(msg, "from the line on, at most %d rows a frame go to the panel", most);
    report(most <= 80, msg);

    /* 13. no room for its tables */
    off_end();
    no_memory = true;
    bool nb = off_begin(still);
    no_memory = false;
    off_end();
    bool again = off_begin(still);
    report(!nb && again, "no room for its tables: off_begin says so (the player shows the still, then black); with room again it works");
    off_end();
    return bad != 0;
}
