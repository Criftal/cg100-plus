/* CG100+ extra: Graph tab > Tools > Explore. The graph on the whole frame,
   with a light numbered grid, smooth (anti-aliased) curves, the points of
   interest found by themselves, and quick moving about. Not Casio's: it is
   only reached with os_extras.

   Keys. Moving (at first): arrows pan, + and - zoom (x and / up and down only), OK goes to the points,
   the x key to Trace, BACK leaves (the View Window is the one ended on).
   Points: LEFT/RIGHT the next point of the curve, UP/DOWN the curve, OK
   keeps the label, FORMAT its Working, BACK to moving. Trace: LEFT/RIGHT
   slide along the curve, UP/DOWN the curve, OK keeps the label.

   How it is cheap (tests/cleartest.py, SIM_COST):
   - the picture (grid, axes, curves) is kept; a key copies it and draws the
     numbers, dots and labels over it;
   - each curve's values are kept per column (every third column, every one
     where it bends or breaks). A pan shifts the picture and the values and
     plots only the new strip; a zoom shows the old picture scaled, then
     plots;
   - a key pressed while it plots stops the plot (key_poll) and is acted on.
   Everything is placed on whole pixels counted from one fixed point (ax, ay,
   ox, oy), so a strip drawn after a pan is the same, pixel for pixel, as
   the whole picture drawn again (SIM_SLOW=1 does that; cleartest --check). */
#include "gt.h"
#include "cas.h"

void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
extern char working_title[48];                                          /* calc.c: the viewer's title row */

#ifdef M2_HOST
int sim_key_poll(void);            /* sim.c: a key written "!KEY" comes during the plot */
#define key_poll() sim_key_poll()
#else
/* a key that went down (or repeats) since the last look, or -1 */
static int key_poll(void)
{
    static uint8_t const rep[6] = { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_PLUS, K_MINUS };
    keys_update();
    int k = key_any_pressed();
    for(int i = 0; k < 0 && i < 6; i++) if(key_repeat(rep[i])) k = rep[i];
    return k;
}
#endif

#define CW FR_W
#define CH FR_H
#define CM 9                        /* columns of values kept past each edge */
#define NC (DWIDTH + 2 * CM)
#define NPOI 128
#define NPIN 8
#define PAN 36
/* a kept sample: none, a value, no value, or the curve's end (then ST_NOJOIN: the curve is on its
   right, and the top 4 bits how far the end is from it). On a value: ST_NOJOIN the curve jumps
   before the next column; ST_JT, ST_JUMP: that was tested (jumps()), and what it said */
enum { ST_NONE, ST_VAL, ST_BAD, ST_END, ST_MASK = 3, ST_JK = 4, ST_NOJOIN = 8, ST_JT = 16, ST_JUMP = 32 };
enum { P_ROOT, P_YINT, P_MAX, P_MIN, P_CROSS };
enum { M_MOVE, M_POINTS, M_TRACE };
#define C_MINOR 0xe73c
#define C_MAJOR 0xbdf7
#define C_AXIS  0x4a49
#define C_DOT   0x8410
#define C_TEXT  0x2965

typedef struct { double x, y; uint8_t a, b, kind, exact; char t[40]; } poi_t;
typedef struct {
    double ax, ay, ux, uy;          /* column c is x = ax + (c + ox) ux; row r is y = ay - (r + oy) uy */
    int ox, oy;
    int nf;                         /* curves; fi[k] = its row in gt_fn */
    uint8_t fi[NFUNC];
    uint16_t *base;                 /* the kept picture, CW x CH */
    float *sy;                      /* values, nf x NC */
    uint8_t *st;
    uint8_t *ring;                  /* 16 columns of coverage while a curve is drawn */
    int16_t rlo[16], rhi[16];
    int rnext, k0, k1, q0, q1;      /* the clip of the drawing: columns k0..k1, rows q0..q1 */
    char *txt;                      /* the formulas, 256 each */
    poi_t *poi, *pin;
    int npoi, npin, sel, cur, mode, tcol;
    double gx, gy;                  /* the fine grid's steps; every gxd-th, gyd-th line is numbered */
    int gxd, gyd, pn, pd;           /* pn/pd: x in steps of pn pi/pd (0: plain) */
    bool trig, stale, poi_old, aborted, can_abort, changed, zoomed, hint, kept;
    poi_t keep;                     /* the point that was picked when the points were dropped */
    int pending, tick;
    value_t x_was;
    uint8_t dirty[NC];              /* columns whose kept samples changed since the picture was painted */
} clear_t;
static clear_t *V;

#define SY(k) (V->sy + (k) * NC + CM)
#define STT(k) (V->st + (k) * NC + CM)

static double col_x(int c) { return V->ax + (double)(c + V->ox) * V->ux; }
static double row_y(int r) { return V->ay - (double)(r + V->oy) * V->uy; }
/* where a value is, in 16ths of a pixel from the top of row 0 (kept in reach) */
static int y16(double y)
{
    double g = (V->ay - y) / V->uy;
    if(!(g > -3e7)) g = -3e7;
    if(g > 3e7) g = 3e7;
    int r = (int)floor(g * 16 + 8) - 16 * V->oy;
    return r < -9600 ? -9600 : r > 16 * CH + 9600 ? 16 * CH + 9600 : r;
}
static int x_col(double x) { double g = (x - V->ax) / V->ux; return !(g > -3e7) ? -30000 : g > 3e7 ? 30000 : (int)floor(g + 0.5) - V->ox; }
static int y_row(double y) { return (y16(y) - 8) >> 4; }

static bool fev(int k, double x, double *y)
{
    if(V->can_abort && !(++V->tick & 15) && V->pending < 0) {
        int p = key_poll();
        if(p >= 0) { V->pending = p; V->aborted = true; }
    }
    ev_vars[26].d = x; ev_vars[26].exact = false; ev_vars[26].n = 0; ev_vars[26].im = 0;
    double r = 0;
    bool ok = ev_value(V->txt + 256 * k, &r) && !isnan(r) && fabs(r) < 1e30;
    *y = r;
    return ok;
}

//--- the values of a curve ------------------------------------------------------------

/* the samples of columns a..b changed: the picture there is to be painted again */
static void touch(int a, int b)
{
    for(int c = a < -CM ? -CM : a; c <= b && c < CW + CM; c++) V->dirty[c + CM] = 1;
}

static bool lattice(int c) { return ((c + V->ox) % 3 + 3) % 3 == 0; }

static void samp(int k, int c)
{
    double y;
    if(fev(k, col_x(c), &y)) { SY(k)[c] = (float)y; STT(k)[c] = ST_VAL; }
    else STT(k)[c] = ST_BAD;
}

/* does the curve need every column between c and c + 3? */
static bool wants(int k, int c)
{
    float const *s = SY(k);
    uint8_t const *t = STT(k);
    bool vb = (t[c] & ST_MASK) == ST_VAL, vc = (t[c + 3] & ST_MASK) == ST_VAL;
    if(!vb && !vc) return false;
    int rb = vb ? y16(s[c]) : 0, rc = vc ? y16(s[c + 3]) : 0;
    if(vb != vc) { int r = vb ? rb : rc; return r > -640 && r < 16 * CH + 640; }
    if(abs(rc - rb) > 384) return true;          /* (off the screen too: it may come back through it) */
    if((rb < -128 && rc < -128) || (rb > 16 * CH + 128 && rc > 16 * CH + 128)) return false;
    if(c - 3 >= -CM && (t[c - 3] & ST_MASK)) {
        if((t[c - 3] & ST_MASK) != ST_VAL || abs(y16(s[c - 3]) - 2 * rb + rc) > 16) return true;
    }
    if(c + 6 < CW + CM && (t[c + 6] & ST_MASK)) {
        if((t[c + 6] & ST_MASK) != ST_VAL || abs(rb - 2 * rc + y16(s[c + 6])) > 16) return true;
    }
    return false;
}

/* v has a value and b, the next column, has none: where the curve ends
   between them goes in b's place (a 16th of a column, the value there) */
static void find_end(int k, int v, int b)
{
    double xl = col_x(v), xh = col_x(b), yl = SY(k)[v], y;
    int f = 0;
    for(int i = 0; i < 6; i++) {
        double m = (xl + xh) / 2;
        f <<= 1;
        if(fev(k, m, &y)) { xl = m; yl = y; f |= 1; } else xh = m;
    }
    SY(k)[b] = (float)yl;
    STT(k)[b] = ST_END | (b < v ? ST_NOJOIN : 0) | ((f >> 2) << 4);
}

/* Asymptotes are not joined: does the curve jump between columns p and
   p + 1? (as the Graph tab's own test: a continuous one's step shrinks as it
   is halved) */
static bool jumps(int k, int p)
{
    double a = col_x(p), b = col_x(p + 1), ya = SY(k)[p], yb = SY(k)[p + 1], whole = fabs(yb - ya), ym;
    for(int n = 0; n < 8; n++) {
        double m = (a + b) / 2;
        if(!fev(k, m, &ym)) return true;
        if(fabs(ym - ya) > fabs(yb - ym)) { b = m; yb = ym; } else { a = m; ya = ym; }
    }
    return fabs(yb - ya) > whole / 4;
}

static void prepare(int k)
{
    float *s = SY(k);
    uint8_t *t = STT(k);
    int lo = -CM, hi = CW - 1 + CM, c0 = lo;
    while(!lattice(c0)) c0++;
    for(int c = c0; c <= hi && !V->aborted; c += 3) if(!(t[c] & ST_MASK)) { samp(k, c); touch(c - 5, c + 5); }
    /* (the columns between two kept ones are only kept where both are in reach) */
    for(int c = lo; c <= hi; c++)
        if(!lattice(c) && (c < c0 || c + 3 - ((c - c0) % 3) > hi) && (t[c] & ST_MASK)) t[c] = ST_NONE;
    for(int c = c0; c + 3 <= hi && !V->aborted; c += 3) {
        bool want = wants(k, c), h1 = t[c + 1] & ST_MASK, h2 = t[c + 2] & ST_MASK;
        if(want && h1 && h2) continue;
        if(!want && !h1 && !h2) continue;
        touch(c - 5, c + 8);
        if(!want) {
            t[c + 1] = t[c + 2] = ST_NONE;
            if((t[c] & ST_MASK) == ST_END && (t[c] & ST_NOJOIN)) t[c] = ST_BAD;
            if((t[c + 3] & ST_MASK) == ST_END && !(t[c + 3] & ST_NOJOIN)) t[c + 3] = ST_BAD;
            if((t[c] & ST_MASK) == ST_VAL) t[c] = ST_VAL;
            continue;
        }
        if(!h1) samp(k, c + 1);
        if(!h2) samp(k, c + 2);
        if((t[c] & ST_MASK) == ST_VAL) t[c] = ST_VAL;
        for(int i = c; i < c + 3 && !V->aborted; i++) {
            int a = t[i] & ST_MASK, b = t[i + 1] & ST_MASK;
            if(a == ST_VAL && b == ST_BAD) find_end(k, i, i + 1);
            else if(a == ST_BAD && b == ST_VAL) find_end(k, i + 1, i);
        }
    }
    /* jumps: a steep step between two columns that does not go the way of
       the steps beside it */
    /* (by the values alone, not where the screen is: what is kept stays true after a pan) */
    for(int c = lo + 1; c + 2 <= hi && !V->aborted; c++) {
        if((t[c] & ST_MASK) != ST_VAL) continue;
        uint8_t was = t[c] & ST_NOJOIN;
        t[c] &= ~(ST_JK | ST_NOJOIN);
        if(was) touch(c - 5, c + 6);            /* (set again below: painted twice at worst) */
        if((t[c + 1] & ST_MASK) != ST_VAL) continue;
        double d = (double)s[c + 1] - s[c];
        if(!(fabs(d) > 16 * V->uy)) continue;
        bool odd = (t[c - 1] & ST_MASK) != ST_VAL || (t[c + 2] & ST_MASK) != ST_VAL;
        if(!odd) odd = ((s[c - 1] < s[c]) != (d > 0)) || ((s[c + 2] > s[c + 1]) != (d > 0));
        if(!odd) continue;
        /* (the test's answer is kept; whether it is asked depends on the columns beside, so that is looked at each time) */
        if(!(t[c] & ST_JT)) t[c] |= ST_JT | (jumps(k, c) ? ST_JUMP : 0);
        if(t[c] & ST_JUMP) { t[c] |= ST_NOJOIN; if(!was) touch(c - 5, c + 6); }
    }
}

//--- drawing a curve ------------------------------------------------------------------

static int isqrt32(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while(b > v) b >>= 2;
    for(; b; b >>= 2) {
        if(v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
    }
    return (int)r;
}

static uint16_t mix(uint16_t b, uint16_t f, int a)      /* a of 16 */
{
    uint32_t B = (b | ((uint32_t)b << 16)) & 0x07e0f81f, F = (f | ((uint32_t)f << 16)) & 0x07e0f81f;
    B = (B + (((F - B) * (uint32_t)(2 * a)) >> 5)) & 0x07e0f81f;
    return (uint16_t)(B | (B >> 16));
}

static uint16_t ccol;
static void flush_to(int cx)
{
    int end = cx < V->rnext + 16 ? cx : V->rnext + 16;
    for(int c = V->rnext; c < end; c++) {
        int i = c & 15;
        if(V->rlo[i] > V->rhi[i]) continue;
        uint8_t *cov = V->ring + i * DHEIGHT;
        for(int r = V->rlo[i]; r <= V->rhi[i]; r++) {
            if(!cov[r]) continue;
            uint16_t *p = V->base + r * CW + c;
            *p = cov[r] >= 16 ? ccol : mix(*p, ccol, cov[r]);
            cov[r] = 0;
        }
        V->rlo[i] = 32767; V->rhi[i] = -1;
    }
    V->rnext = cx;
}

/* a line hw 16ths of a pixel to each side, from (x0, y0) to (x1, y1) in
   16ths: each pixel's cover (of 16) by its distance from the line */
static void seg(int x0, int y0, int x1, int y1, int hw)
{
    int e = hw + 8;
    int ca = ((x0 < x1 ? x0 : x1) - e) >> 4, cb = ((x0 > x1 ? x0 : x1) + e) >> 4;
    int ra = ((y0 < y1 ? y0 : y1) - e) >> 4, rb = ((y0 > y1 ? y0 : y1) + e) >> 4;
    if(ca < V->k0) ca = V->k0;
    if(ca < V->rnext) ca = V->rnext;
    if(cb > V->k1) cb = V->k1;
    if(ra < V->q0) ra = V->q0;
    if(rb > V->q1) rb = V->q1;
    if(ca > cb || ra > rb || cb - ca > 15) return;
    flush_to(ca);
    int dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, len = isqrt32((uint32_t)l2);
    for(int c = ca; c <= cb; c++) {
        int i = c & 15, vx = 16 * c + 8 - x0, wx = 16 * c + 8 - x1;
        uint8_t *cov = V->ring + i * DHEIGHT;
        for(int r = ra; r <= rb; r++) {
            int vy = 16 * r + 8 - y0, t = vx * dx + vy * dy, d;
            if(t <= 0 || !len) d = abs(vx) > 48 || abs(vy) > 48 ? 99 : isqrt32((uint32_t)(vx * vx + vy * vy));
            else if(t >= l2) { int wy = 16 * r + 8 - y1; d = abs(wx) > 48 || abs(wy) > 48 ? 99 : isqrt32((uint32_t)(wx * wx + wy * wy)); }
            else d = abs(vx * dy - vy * dx) / len;
            int a = e - d;
            if(a <= 0) continue;
            if(a > 16) a = 16;
            if(a > cov[r]) cov[r] = (uint8_t)a;
            if(r < V->rlo[i]) V->rlo[i] = (int16_t)r;
            if(r > V->rhi[i]) V->rhi[i] = (int16_t)r;
        }
    }
}

/* sample c of a curve as a point; false: nothing there */
static bool point(int k, int c, int *x, int *y)
{
    uint8_t t = STT(k)[c];
    if((t & ST_MASK) == ST_VAL) { *x = 16 * c + 8; *y = y16(SY(k)[c]); return true; }
    if((t & ST_MASK) != ST_END) return false;
    *x = t & ST_NOJOIN ? 16 * (c + 1) + 8 - (t >> 4) : 16 * (c - 1) + 8 + (t >> 4);
    *y = y16(SY(k)[c]);
    return true;
}

static void curve(int k)
{
    func_t const *f = &gt_fn[V->fi[k]];
    uint8_t const *t = STT(k);
    int hw = f->style == GT_THICK ? 22 : f->style == GT_THIN ? 6 : 14;
    int far0 = -9600, far1 = 16 * CH + 9600;
    ccol = gt_fcol(V->fi[k]);
    V->rnext = V->k0 - 8;
    int lo = V->k0 - 6 < -CM ? -CM : V->k0 - 6, hi = V->k1 + 6 > CW - 1 + CM ? CW - 1 + CM : V->k1 + 6;
    for(int p = lo; p < hi; p++) {
        int x0, y0, x1, y1, q = p + 1;
        if(!(t[p] & ST_MASK)) continue;
        while(q <= hi && q <= p + 3 && !(t[q] & ST_MASK)) q++;
        if(q > hi || q > p + 3 || !point(k, p, &x0, &y0) || !point(k, q, &x1, &y1)) continue;
        int a = t[p] & ST_MASK, b = t[q] & ST_MASK;
        bool off = (y0 < -64 && y1 < -64) || (y0 > 16 * CH + 64 && y1 > 16 * CH + 64);
        if(a == ST_END && !(t[p] & ST_NOJOIN)) continue;       /* it ends the curve on its left */
        if(b == ST_END && (t[q] & ST_NOJOIN)) continue;
        if(a == ST_END || b == ST_END) {
            if(q != p + 1) continue;
            if(a == ST_END && y0 > -64 && y0 < 16 * CH + 64) seg(x0, y0, x0, y0, 40);     /* the end's dot */
            if(!off) seg(x0, y0, x1, y1, hw);
            if(b == ST_END && y1 > -64 && y1 < 16 * CH + 64) seg(x1, y1, x1, y1, 40);
            continue;
        }
        if(!(t[p] & ST_NOJOIN)) { if(!off) seg(x0, y0, x1, y1, hw); continue; }
        /* a jump: each side runs off the way it was going, if it was */
        int yo, xo;
        if(p - 1 >= -CM && (t[p - 1] & ST_MASK) == ST_VAL && point(k, p - 1, &xo, &yo) && abs(y0 - yo) > 128)
            seg(x0, y0, x0 + 8, y0 > yo ? far1 : far0, hw);
        if(q + 1 <= hi && (t[q + 1] & ST_MASK) == ST_VAL && point(k, q + 1, &xo, &yo) && abs(y1 - yo) > 128)
            seg(x1 - 8, y1 > yo ? far1 : far0, x1, y1, hw);
    }
    flush_to(V->k1 + 20);
    flush_to(V->k1 + 40);
}

//--- the grid -------------------------------------------------------------------------

static double nice(double raw, int *div)
{
    double p = pow(10, floor(log10(raw))), m = raw / p;
    if(m <= 1) { *div = 5; return p; }
    if(m <= 2) { *div = 4; return 2 * p; }
    if(m <= 5) { *div = 5; return 5 * p; }
    *div = 5;
    return 10 * p;
}

static void grid_setup(void)
{
    static uint8_t const pis[10][3] = { {1,12,2}, {1,6,2}, {1,4,3}, {1,2,3}, {1,1,4}, {2,1,4}, {5,1,5},
                                        {10,1,5}, {20,1,4}, {50,1,5} };
    static uint16_t const deg[9][2] = { {15,3}, {30,3}, {45,3}, {90,3}, {180,4}, {360,4}, {720,4}, {1800,5}, {3600,4} };
    double want = 56 * V->ux, major;
    V->pn = V->pd = 0;
    major = nice(want, &V->gxd);
    if(V->trig && ev_angle == ANGLE_RAD && want > M_PI / 24 && want <= 50 * M_PI)
        for(int i = 0; i < 10; i++)
            if(M_PI * pis[i][0] / pis[i][1] >= want) {
                V->pn = pis[i][0]; V->pd = pis[i][1]; V->gxd = pis[i][2];
                major = M_PI * V->pn / V->pd;
                break;
            }
    if(V->trig && ev_angle == ANGLE_DEG && want > 7.5 && want <= 3600)
        for(int i = 0; i < 9; i++)
            if(deg[i][0] >= want) { major = deg[i][0]; V->gxd = deg[i][1]; break; }
    V->gx = major / V->gxd;
    V->gy = nice(56 * V->uy, &V->gyd) / V->gyd;
}

static void vline(int c, uint16_t col)
{
    if(c < V->k0 || c > V->k1) return;
    for(int r = V->q0; r <= V->q1; r++) V->base[r * CW + c] = col;
}
static void hline(int r, uint16_t col)
{
    if(r < V->q0 || r > V->q1) return;
    for(int c = V->k0; c <= V->k1; c++) V->base[r * CW + c] = col;
}

/* the picture's columns c0..c1 and rows r0..r1, from the kept values */
static void paint(int c0, int c1, int r0, int r1)
{
    if(c0 < 0) c0 = 0;
    if(r0 < 0) r0 = 0;
    if(c1 > CW - 1) c1 = CW - 1;
    if(r1 > CH - 1) r1 = CH - 1;
    if(c0 > c1 || r0 > r1) return;
    V->k0 = c0; V->k1 = c1; V->q0 = r0; V->q1 = r1;
    for(int r = r0; r <= r1; r++)
        for(int c = c0; c <= c1; c++) V->base[r * CW + c] = OS_WHITE;
    for(int pass = 0; pass < 2; pass++) {
        double ka = floor(col_x(c0) / V->gx) - 1, kb = ceil(col_x(c1) / V->gx) + 1;
        for(double k = ka; k <= kb && kb - ka < 200; k++) {
            bool major = fmod(k, V->gxd) == 0;
            if(major == (pass == 1)) vline(x_col(k * V->gx), major ? C_MAJOR : C_MINOR);
        }
        ka = floor(row_y(r1) / V->gy) - 1; kb = ceil(row_y(r0) / V->gy) + 1;
        for(double k = ka; k <= kb && kb - ka < 200; k++) {
            bool major = fmod(k, V->gyd) == 0;
            if(major == (pass == 1)) hline(y_row(k * V->gy), major ? C_MAJOR : C_MINOR);
        }
    }
    vline(x_col(0), C_AXIS);
    hline(y_row(0), C_AXIS);
    for(int k = 0; k < V->nf; k++) curve(k);
    COST_ADD(COST_COPY, (c1 - c0 + 1) * (r1 - r0 + 1));
}

//--- points of interest ---------------------------------------------------------------

static int z_a, z_b, z_d;
static double z_h;
static double zf(double x, bool *ok)
{
    double v, w;
    if(z_d) { *ok = fev(z_a, x + z_h, &v) && fev(z_a, x - z_h, &w); return v - w; }
    *ok = fev(z_a, x, &v);
    if(z_b >= 0) { *ok = *ok && fev(z_b, x, &w); v -= w; }
    return v;
}

/* the zero of zf between a and b (its signs differ there): false position,
   halving the stuck end */
static bool zero(double a, double b, double *out)
{
    bool ok;
    double fa = zf(a, &ok), fb, big, c = a, fc = 0;
    if(!ok) return false;
    fb = zf(b, &ok);
    if(!ok) return false;
    if(fa == 0) { *out = a; return true; }
    if(fb == 0) { *out = b; return true; }
    if((fa < 0) == (fb < 0)) return false;
    big = fabs(fa) > fabs(fb) ? fabs(fa) : fabs(fb);
    int side = 0;
    for(int i = 0; i < 60; i++) {
        c = (fa * b - fb * a) / (fa - fb);
        if(!(c > (a < b ? a : b) && c < (a < b ? b : a))) c = (a + b) / 2;
        fc = zf(c, &ok);
        if(!ok) return false;
        if(fc == 0) break;
        if((fc < 0) == (fa < 0)) { a = c; fa = fc; if(side == -1) fb /= 2; side = -1; }
        else { b = c; fb = fc; if(side == 1) fa /= 2; side = 1; }
        if(fabs(b - a) <= 4e-16 * (fabs(a) + fabs(b)) + 1e-300) break;
    }
    if(fabs(fc) > 1e-6 * big) return false;       /* a pole, not a zero */
    *out = c;
    return true;
}

static void poi_add(int a, int b, int kind, double x, double y)
{
    double tol = V->ux * 1e-4;
    if(fabs(x) < tol * 1e-4) x = 0;
    if(fabs(y) < V->uy * 1e-8) y = 0;
    for(int i = 0; i < V->npoi; i++) {
        poi_t *p = &V->poi[i];
        if(fabs(p->x - x) > tol) continue;
        if(kind == P_CROSS ? (p->kind == P_CROSS && p->a == a && p->b == b) : (p->kind != P_CROSS && p->a == a)) return;
    }
    if(V->npoi >= NPOI) return;
    poi_t *p = &V->poi[V->npoi++];
    memset(p, 0, sizeof *p);
    p->x = x; p->y = y; p->a = (uint8_t)a; p->b = (uint8_t)b; p->kind = (uint8_t)kind;
}

/* the next kept sample right of column p (within 3), or -1; it must have a
   value and be joined to p */
static int next_val(int k, int p)
{
    uint8_t const *t = STT(k);
    if((t[p] & ST_MASK) != ST_VAL || (t[p] & ST_NOJOIN)) return -1;
    for(int q = p + 1; q <= p + 3 && q < CW + CM; q++)
        if(t[q] & ST_MASK) return (t[q] & ST_MASK) == ST_VAL ? q : -1;
    return -1;
}

/* the points whose columns are in c0+1..c1 */
static void poi_scan(int c0, int c1)
{
    double y;
    for(int k = 0; k < V->nf && !V->aborted; k++) {
        float const *s = SY(k);
        uint8_t const *t = STT(k);
        z_a = k; z_b = -1;
        z_h = V->ux * 1e-3;
        if(col_x(c0) < 0 && col_x(c1) >= 0 && fev(k, 0, &y)) poi_add(k, 0, P_YINT, 0, y);
        for(int q = c0 + 1; q <= c1 && !V->aborted; q++) {
            if((t[q] & ST_MASK) != ST_VAL) continue;
            int p = q - 1, r = next_val(k, q);
            double x;
            while(p >= -CM && p >= q - 3 && !(t[p] & ST_MASK)) p--;
            if(p < -CM || p < q - 3 || next_val(k, p) != q) p = -1000;
            z_d = 0;
            if(s[q] == 0) poi_add(k, 0, P_ROOT, col_x(q), 0);
            else if(p > -1000 && s[p] != 0 && (s[p] < 0) != (s[q] < 0) && zero(col_x(p), col_x(q), &x))
                poi_add(k, 0, P_ROOT, x, 0);
            if(p > -1000 && r >= 0 && ((s[q] > s[p] && s[q] >= s[r]) || (s[q] < s[p] && s[q] <= s[r]))) {
                z_d = 1;
                if(zero(col_x(p), col_x(r), &x) && fev(k, x, &y)) poi_add(k, 0, s[q] > s[p] ? P_MAX : P_MIN, x, y);
            }
        }
        /* where it meets the curves after it: on the columns both have */
        for(int l = k + 1; l < V->nf && !V->aborted; l++) {
            float const *s2 = SY(l);
            uint8_t const *t2 = STT(l);
            z_d = 0; z_b = l;
            for(int q = c0 + 1; q <= c1; q++) {
                double x;
                if(!lattice(q) || q - 3 < -CM) continue;
                if((t[q] & ST_MASK) != ST_VAL || (t2[q] & ST_MASK) != ST_VAL) continue;
                float d1 = s[q] - s2[q];
                if(d1 == 0) { poi_add(k, l, P_CROSS, col_x(q), s[q]); continue; }
                if((t[q - 3] & ST_MASK) != ST_VAL || (t2[q - 3] & ST_MASK) != ST_VAL) continue;
                float d0 = s[q - 3] - s2[q - 3];
                bool broken = false;
                for(int i = q - 3; i < q; i++) if((t[i] | t2[i]) & ST_NOJOIN) broken = true;
                if(d0 == 0 || (d0 < 0) == (d1 < 0) || broken) continue;
                if(zero(col_x(q - 3), col_x(q), &x) && fev(k, x, &y)) poi_add(k, l, P_CROSS, x, y);
            }
            z_b = -1;
        }
    }
}

/* p is on the screen (k >= 0: and on curve k); poi_in: its column is, it may be above or below */
static bool poi_in(poi_t const *p, int k)
{
    int c = x_col(p->x);
    if(c < 0 || c >= CW) return false;
    return k < 0 || p->a == k || (p->kind == P_CROSS && p->b == k);
}
static bool poi_on(poi_t const *p, int k)
{
    int r = y_row(p->y);
    return r >= 0 && r < CH && poi_in(p, k);
}

//--- exact coordinates (the CAS) --------------------------------------------------------

/* the letters' stored values, for the CAS to check a result in letters by number */
static double const *letters(void)
{
    static double v[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) v[i] = i < 26 ? ev_vars[i].d : NAN;
    return v;
}

/* the CAS's linear text made short: (3)/(2) as 3/2, sqrt(2) as its sign and 2 */
static void tidy(char *t)
{
    char *o = t;
    for(char *s = t; *s; s++) {
        if((unsigned char)*s == 0xb9) { *o++ = '/'; continue; }
        if(*s == '(') {
            /* brackets round one term go, but not a function's or a root's own (unless it is of a number) */
            char *e = s + 1;
            bool digits = true, call = s > t && (((s[-1] | 32) >= 'a' && (s[-1] | 32) <= 'z') || (unsigned char)s[-1] == 0x86);
            while(*e && *e != ')' && *e != '(' && *e != '+' && *e != '-' && (unsigned char)*e != 0x87) {
                if(!((*e >= '0' && *e <= '9') || *e == '.')) digits = false;
                e++;
            }
            if(*e == ')' && e > s + 1 && (digits ? !(s > t && (s[-1] | 32) >= 'a' && (s[-1] | 32) <= 'z') : !call)) {
                while(++s < e) *o++ = *s;
                continue;
            }
        }
        *o++ = *s;
    }
    *o = 0;
}

static bool exact_text(cx a, double want, char *out, int size)
{
    if(!a || cas_error || c_has_float(a)) return false;
    double v = cas_eval(a, letters());
    if(isnan(v) || fabs(v - want) > 1e-7 * (1 + fabs(want))) return false;
    expr_t *e = m2_new(NULL, 0, false);
    if(!e) return false;
    cas_show(a, e);
    char lin[96];
    m2_to_linear(e, lin, sizeof lin);
    m2_free(e);
    tidy(lin);
    if(cas_error || (int)strlen(lin) >= size || strlen(lin) > 16) return false;
    for(char const *q = lin; *q; q++) {          /* of the two-byte characters only pi can be drawn small */
        unsigned char b = (unsigned char)*q;
        if(b == 0xe6 && (unsigned char)q[1] == 0x4f) { q++; continue; }
        if(b == 0xe5 || b == 0xe6 || b == 0xe7 || b == 0x7f) return false;
    }
    snprintf(out, size, "%s", lin);
    return true;
}

static void num_text(double v, int sig, char *out, int size)
{
    ev_num_text(v, sig, (char)0x87, out, size);
}

/* x inside a function and outside one too (x + sin x, x ln x): not for the CAS */
static void mixed_(cx a, bool in, bool *bare, bool *fn)
{
    int t = c_type(a);
    if(t == C_SYM) { if(c_kind(a) == S_X) { if(in) *fn = true; else *bare = true; } return; }
    if(t == C_NUM || t == C_FLT) return;
    for(int i = 0; i < c_n(a); i++) mixed_(c_arg(a, i), in || t == C_FN, bare, fn);
}

/* PERF2: gt_exact_points works out several points in one CAS session: each equation's
   solutions (per period for trig) are kept here while it runs (npc >= 0) */
enum { PC_MAX = 8 };
static struct { cx eq; int pass; int64_t n; cx sol; int err; } pc[PC_MAX];
static int npc = -1;
void (*gt_exact_slow)(void);        /* PERF2: called once before a slow solve (gt_graph.c puts the decimals on the screen) */

/* f at x = xe, simplified; in Degree (or Gradian) sin x means sin(x pi/180) (PERF2: it was
   simplified as radians, so no exact y was ever found for a trig graph in Degree) */
static cx value_at(cx f, cx xe)
{
    if(V->trig && ev_angle != ANGLE_RAD) {
        int was = cas_angle_unit;
        cas_angle_unit = ev_angle == ANGLE_DEG ? 1 : 2;
        f = cas_trig_radians(f);
        cas_angle_unit = was;
    }
    return cas_simplify(cas_subst(f, S_X, xe));
}

/* the solution of eq (in x) that is the number x, or 0 */
static cx pick(cx eq, double x)
{
    bool bare = false, fn = false;
    /* a product is 0 where a factor is: each factor by itself (the CAS does not split one with letters in it) */
    cx whole = c_type(eq) == C_REL && c_is(c_arg(eq, 1), 0) ? c_arg(eq, 0) : 0;
    if(whole && c_type(whole) == C_MUL)
        for(int i = 0; i < c_n(whole); i++) {
            cx u = c_arg(whole, i);
            if(c_type(u) == C_POW) u = c_arg(u, 0);
            if(c_free_of(u, S_X)) continue;
            cx r = pick(c_rel(R_EQ, u, c_int(0)), x);
            if(r) return r;
        }
    if(whole && c_type(whole) == C_SYM && c_kind(whole) == S_X) return fabs(x) < 1e-9 ? c_int(0) : 0;
    mixed_(eq, false, &bare, &fn);
    if(bare && fn) return 0;
    for(int pass = 0; pass < 2; pass++) {
        cx sol = 0;
        int e0 = cas_error, w0 = cas_work_n();
        double half = ev_angle == ANGLE_DEG ? 180 : ev_angle == ANGLE_GRA ? 200 : M_PI;
        int64_t n = pass ? (int64_t)floor(x / (2 * half)) : 0;
        int hit = -1;
        for(int i = 0; i < npc && hit < 0; i++)
            if(pc[i].pass == pass && pc[i].n == n && !c_cmp(pc[i].eq, eq)) hit = i;
        if(hit >= 0) { sol = pc[hit].sol; cas_error = pc[hit].err; }
        else {
            if(pass == 0) sol = cas_solve_more(eq, S_X);
            else if(V->trig) {
                if(gt_exact_slow) { void (*f)(void) = gt_exact_slow; gt_exact_slow = NULL; f(); }
                cx h = ev_angle == ANGLE_DEG ? c_int(180) : ev_angle == ANGLE_GRA ? c_int(200) : c_sym(S_PI);
                sol = cas_trigsolve(eq, S_X, c_mul(c_int(2 * n), h), c_mul(c_int(2 * n + 2), h), h);
            }
            if(npc >= 0 && npc < PC_MAX && (pass == 0 || V->trig)) pc[npc++] = (typeof(pc[0])){ eq, pass, n, sol, cas_error };
        }
        if(sol && !cas_error && c_type(sol) == C_LIST)
            for(int i = 0; i < c_n(sol); i++) {
                cx s = c_arg(sol, i);
                if(c_type(s) == C_REL) s = c_arg(s, 1);
                double v = cas_eval(s, letters());
                if(!c_has_float(s) && fabs(v - x) <= 1e-7 * (1 + fabs(x))) return s;
            }
        cas_error = e0;
        cas_work_trim(w0);
    }
    return 0;
}

static void poi_dec(poi_t *p)
{
    char xs[24], ys[24];
    num_text(p->x, 5, xs, sizeof xs);
    num_text(p->y, 5, ys, sizeof ys);
    snprintf(p->t, sizeof p->t, "(%s, %s)", xs, ys);
}

/* the method line for l = r: rearranged to 0 where it is not, then its factors or the formula's discriminant */
static void log_method(cx l, cx r)
{
    cx f = c_sub(l, r), c[4];
    int e0 = cas_error, d = cas_poly(f, S_X, c, 3);
    if(d >= 2 && !cas_error) {
        if(!c_is(r, 0)) cas_work("", c_rel(R_EQ, cas_expand(f), c_int(0)));
        cx fac = cas_factor(f);
        if(fac && !cas_error && (c_type(fac) == C_MUL || (c_type(fac) == C_POW && c_type(c_arg(fac, 1)) == C_NUM)))
            cas_work("Factorise:", c_rel(R_EQ, fac, c_int(0)));
        else if(d == 2) {
            cas_error = e0;
            cas_work("Quadratic formula", 0);
            cas_work("b\xe5\xc2" "-4ac=", cas_simplify(c_sub(c_mul(c[1], c[1]), c_mul(c_int(4), c_mul(c[2], c[0])))));
        }
    }
    cas_error = e0;
}

/* p's label: exact where the CAS finds the point, else decimals. The
   Working lines are logged on the way (cas_work). */
static void poi_text(poi_t *p)
{
    char xs[24], ys[24];
    bool ex = false, ey = false;
    cas_work_reset();
    if(cas_init(0, 0, 0)) {
        cas_reset();
        cx f = cas_parse(V->txt + 256 * p->a), g = 0, xe = 0, ye = 0, X = c_sym(S_X);
        if(f && !cas_error) {
            cas_work("y=", f);
            if(p->kind == P_YINT) xe = c_int(0);
            else if(p->kind == P_ROOT) {
                cas_work("y=0:", c_rel(R_EQ, f, c_int(0)));
                log_method(f, c_int(0));
                xe = pick(c_rel(R_EQ, f, c_int(0)), p->x);
            }
            else if(p->kind == P_CROSS) {
                g = cas_parse(V->txt + 256 * p->b);
                if(g && !cas_error) {
                    cas_work("Equal y:", c_rel(R_EQ, f, g));
                    log_method(f, g);
                    xe = pick(c_rel(R_EQ, f, g), p->x);
                }
            }
            else {
                cx d = cas_diff(f, S_X);
                if(d && !cas_error) {
                    cas_work("dy/dx=", d);
                    cas_work("dy/dx=0:", c_rel(R_EQ, d, c_int(0)));
                    log_method(d, c_int(0));
                    xe = pick(c_rel(R_EQ, d, c_int(0)), p->x);
                }
            }
            if(xe && !cas_error) {
                ex = exact_text(xe, p->x, xs, sizeof xs);
                if(ex) {
                    cas_work("x=", xe);
                    ye = p->kind == P_ROOT ? c_int(0) : value_at(f, xe);
                    ey = exact_text(ye, p->y, ys, sizeof ys);
                    /* a surd under a fraction, or the other curve's simpler y */
                    for(int alt = 0; alt < 2 && p->kind != P_ROOT && !cas_error; alt++) {
                        char as[24];
                        cx ya = alt ? (g ? value_at(g, xe) : 0) : cas_rationalise(ye);
                        if(ya && !cas_error && exact_text(ya, p->y, as, sizeof as) && (!ey || strlen(as) < strlen(ys))) {
                            memcpy(ys, as, sizeof ys); ye = ya; ey = true;
                        }
                        cas_error = 0;
                    }
                    if(ey && p->kind != P_ROOT) cas_work("y=", ye);
                    if(ey && (p->kind == P_MAX || p->kind == P_MIN)) {
                        cx d2 = cas_simplify(cas_subst(cas_diff(cas_diff(f, S_X), S_X), S_X, xe));
                        double v2 = d2 && !cas_error ? cas_eval(d2, letters()) : 0;
                        if(v2 < 0 || v2 > 0) {
                            cas_work("d\xe5\xc2" "y/dx\xe5\xc2" "=", d2);
                            cas_work(v2 < 0 ? "d\xe5\xc2" "y/dx\xe5\xc2" "<0: maximum" : "d\xe5\xc2" "y/dx\xe5\xc2" ">0: minimum", 0);
                        }
                        else cas_error = 0;
                    }
                }
            }
        }
        (void)X;
    }
    if(!ex) num_text(p->x, 5, xs, sizeof xs);
    if(!ey) num_text(p->y, 5, ys, sizeof ys);
    snprintf(p->t, sizeof p->t, "(%s, %s)", xs, ys);
    p->exact = 1 + (ex && ey);
}

//--- the screen -------------------------------------------------------------------------

static void put(int x, int y, uint16_t c)
{
    if(x >= 0 && x < CW && y >= 0 && y < CH) gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

static void box(int x, int y, int w, int h, uint16_t c)
{
    drect(FR_X + x, FR_Y + y, FR_X + x + w - 1, FR_Y + y + h - 1, c);
}

/* The small font has no pi: text with Casio's pi (E6 4F) in it, the pi drawn here */
static int stext(int x, int y, uint16_t col, char const *t, bool draw)
{
    static uint8_t const pi[6] = { 0x7e, 0x24, 0x24, 0x24, 0x24, 0x46 };
    char run[48];
    int x0 = x;
    while(*t) {
        int n = 0;
        while(t[n] && !((unsigned char)t[n] == 0xe6 && (unsigned char)t[n + 1] == 0x4f) && n < 47) { run[n] = t[n]; n++; }
        run[n] = 0;
        if(n) { if(draw) os_text(FR_X + x, FR_Y + y, OSF_SMALL, col, run); x += os_text_width(OSF_SMALL, run); }
        t += n;
        if((unsigned char)*t == 0xe6 && (unsigned char)t[1] == 0x4f) {
            for(int r = 0; draw && r < 6; r++)
                for(int b = 0; b < 8; b++)
                    if((pi[r] >> (7 - b)) & 1) put(x + b, y + 3 + r, col);
            x += 8;
            t += 2;
        }
    }
    return x - x0;
}
#define swidth(t) stext(0, 0, 0, t, false)

static void dot(int cx, int cy, uint16_t c, bool big)
{
    static uint8_t const d5[5] = { 0x0e, 0x1f, 0x1f, 0x1f, 0x0e }, d9[9] = { 0x1c, 0x3e, 0x7f, 0x7f, 0x7f, 0x3e, 0x1c };
    int n = big ? 7 : 5;
    for(int r = 0; r < n; r++)
        for(int b = 0; b < n; b++)
            if(((big ? d9[r] : d5[r]) >> b) & 1) put(cx - n / 2 + b, cy - n / 2 + r, c);
}

/* labels placed in this frame: a new one goes where it covers none of them */
static int16_t placed[NPIN + 2][4];
static int nplaced;
static void label(int cx, int cy, char const *t, uint16_t edge)
{
    int w = swidth(t) + 7, h = 14, x = 0, y = 0;
    for(int tryn = 0; tryn < 6; tryn++) {
        x = tryn & 1 ? cx - 6 - w : cx + 6;
        y = tryn < 2 ? cy - 18 : tryn < 4 ? cy + 5 : cy - 34;
        bool bad = x < 1 || x + w > CW - 1 || y < 1 || y + h > CH - 1;
        for(int i = 0; !bad && i < nplaced; i++)
            bad = x < placed[i][0] + placed[i][2] && placed[i][0] < x + w && y < placed[i][1] + h && placed[i][1] < y + h;
        if(!bad) break;
        if(tryn == 5) {          /* nowhere free: by the point, on the screen */
            x = cx + 6 + w > CW - 1 ? cx - 6 - w : cx + 6;
            y = cy - 18 < 1 ? cy + 5 : cy - 18;
            if(x < 1) x = 1;
            if(y + h > CH - 1) y = CH - 1 - h;
        }
    }
    if(nplaced < NPIN + 2) { placed[nplaced][0] = (int16_t)x; placed[nplaced][1] = (int16_t)y; placed[nplaced++][2] = (int16_t)w; }
    box(x, y, w, h, edge);
    box(x + 1, y + 1, w - 2, h - 2, OS_WHITE);
    stext(x + 4, y + 2, OS_BLACK, t, true);
}

static int gcd_(int a, int b) { a = abs(a); while(b) { int t = a % b; a = b; b = t; } return a ? a : 1; }

/* digits for line k's number: enough to tell it from the next (far from 0, zoomed in) */
static int sig_for(double k)
{
    int n = 3;
    for(double a = fabs(k); a >= 10 && n < 10; a /= 10) n++;
    return n;
}

static void numbers(void)
{
    char t[32];
    int ar = y_row(0), ac = x_col(0);
    int ly = ar + 3 < 1 ? 1 : ar + 3 > CH - 11 ? CH - 11 : ar + 3, last = -1000;
    double step = V->gx * V->gxd, ka = ceil(col_x(0) / step - 1e-9), kb = floor(col_x(CW - 1) / step + 1e-9);
    for(double k = ka; k <= kb && kb - ka < 40; k++) {
        if(k == 0) continue;
        if(V->pn) {
            int n = (int)k * V->pn, g = gcd_(n, V->pd), d = V->pd / g, o = 0;
            n /= g;
            if(n < 0) t[o++] = (char)0x87;
            if(abs(n) != 1) o += snprintf(t + o, sizeof t - o, "%d", abs(n));
            o += snprintf(t + o, sizeof t - o, "\xe6\x4f");
            if(d != 1) snprintf(t + o, sizeof t - o, "/%d", d);
        }
        else num_text(k * step, sig_for(k), t, sizeof t);
        int w = swidth(t), x = x_col(k * step) - w / 2;
        if(x < 1 || x + w > CW - 1 || x < last + 5) continue;
        box(x - 1, ly, w + 2, 10, OS_WHITE);
        stext(x, ly, C_TEXT, t, true);
        last = x + w;
    }
    step = V->gy * V->gyd; ka = ceil(row_y(CH - 1) / step - 1e-9); kb = floor(row_y(0) / step + 1e-9);
    for(double k = ka; k <= kb && kb - ka < 40; k++) {
        if(k == 0) continue;
        num_text(k * step, sig_for(k), t, sizeof t);
        int w = os_text_width(OSF_SMALL, t), y = y_row(k * step) - 5, x = ac - 3 - w;
        if(y < 1 || y > CH - 11) continue;
        if(ly != ar + 3 && y + 10 > ly - 1 && y < ly + 11) continue;     /* the x numbers are on that edge */
        if(x < 1) x = ac < 0 ? 2 : ac + 4;
        if(x + w > CW - 2) x = CW - 2 - w;
        box(x - 1, y, w + 2, 10, OS_WHITE);
        os_text(FR_X + x, FR_Y + y, OSF_SMALL, C_TEXT, t);
    }
}

static void trace_text(char *t, int size)
{
    char xs[24], ys[24];
    double y;
    if(!fev(V->cur, col_x(V->tcol), &y)) { num_text(col_x(V->tcol), 4, xs, sizeof xs); snprintf(t, size, "(%s, -)", xs); return; }
    num_text(col_x(V->tcol), 4, xs, sizeof xs);
    num_text(y, 4, ys, sizeof ys);
    snprintf(t, size, "(%s, %s)", xs, ys);
}

/* the kept picture, and over it the numbers, the points and the labels */
static void present(void)
{
    for(int r = 0; r < CH; r++)
        memcpy(gint_vram + DWIDTH * (FR_Y + r) + FR_X, V->base + r * CW, sizeof(uint16_t) * CW);
    COST_ADD(COST_COPY, CW * CH);
    nplaced = 0;
    numbers();
    int shown = 0;                  /* (too many to tell apart: no dots, they can still be stepped through) */
    for(int i = 0; i < V->npoi; i++) shown += poi_on(&V->poi[i], -1);
    for(int i = 0; i < V->npoi && shown <= 40; i++)
        if(poi_on(&V->poi[i], -1)) dot(x_col(V->poi[i].x), y_row(V->poi[i].y), C_DOT, false);
    int16_t pinned_at[NPIN][2];
    for(int i = 0; i < V->npin; i++) {
        poi_t const *p = &V->pin[i];
        int c = x_col(p->x), r = y_row(p->y);
        pinned_at[i][0] = -1;
        if(c < 0 || c >= CW || r < 0 || r >= CH) continue;
        dot(c, r, gt_fcol(V->fi[p->a]), true);
        label(c, r, p->t, C_DOT);
        pinned_at[i][0] = (int16_t)c; pinned_at[i][1] = (int16_t)r;
    }
    if(V->mode != M_MOVE && V->nf) {
        char t[8];
        snprintf(t, sizeof t, "y%d", V->fi[V->cur] + 1);
        int w = os_text_width(OSF_SMALL, t);
        box(2, 2, w + 6, 13, OS_WHITE);
        os_text(FR_X + 5, FR_Y + 3, OSF_SMALL, gt_fcol(V->fi[V->cur]), t);
    }
    if(V->mode == M_POINTS && ((V->sel >= 0 && V->sel < V->npoi) || V->kept)) {
        poi_t const *p = V->sel >= 0 && V->sel < V->npoi ? &V->poi[V->sel] : &V->keep;
        int c = x_col(p->x), r = y_row(p->y);
        if(r < 0) r = 0;
        if(r > CH - 1) r = CH - 1;
        bool there = false;         /* its label is kept already */
        for(int i = 0; i < V->npin; i++) if(pinned_at[i][0] == c && pinned_at[i][1] == r && !strcmp(V->pin[i].t, p->t)) there = true;
        dot(c, r, gt_fcol(V->fi[V->cur]), true);
        if(p->t[0] && !there) label(c, r, p->t, OS_BLACK);
    }
    if(V->mode == M_TRACE && V->nf) {
        char t[48];
        double y;
        trace_text(t, sizeof t);
        int r = fev(V->cur, col_x(V->tcol), &y) ? y_row(y) : -100;
        if(r < 0) r = 0;
        if(r > CH - 1) r = CH - 1;
        dot(V->tcol, r, gt_fcol(V->fi[V->cur]), true);
        label(V->tcol, r, t, OS_BLACK);
    }
    if(V->hint) {
        char const *h = "OK: points   x: trace   +/-: zoom";
        int w = os_text_width(OSF_SMALL, h);
        box(2, CH - 14, w + 6, 12, OS_WHITE);
        os_text(FR_X + 5, FR_Y + CH - 13, OSF_SMALL, C_TEXT, h);
    }
    dupdate();
}

static void window_out(void)
{
    if(!V->changed) return;
    gt_xmin = col_x(GX0); gt_xmax = gt_xmin + (GX1 - GX0) * V->ux;
    gt_ymax = row_y(GY0); gt_ymin = gt_ymax - (GY1 - GY0) * V->uy;
    if(V->zoomed) {         /* the scales: the numbered lines (plain numbers for x) */
        int d;
        gt_xscl = V->pn ? nice(56 * V->ux, &d) : V->gx * V->gxd;
        gt_yscl = V->gy * V->gyd;
    }
}

/* everything plotted and found again where it is not up to date; false: a
   key came first (it is in V->pending) */
static bool settle(bool may_stop)
{
    V->aborted = false;
    V->can_abort = may_stop;
    if(V->stale) {
        for(int k = 0; k < V->nf && !V->aborted; k++) prepare(k);
        if(!V->aborted) { paint(0, CW - 1, 0, CH - 1); V->stale = false; memset(V->dirty, 0, sizeof V->dirty); }
    }
    if(!V->stale && V->poi_old) {
        /* (the points are places on the plane: they stay true until they are found again) */
        if(V->sel >= 0 && V->sel < V->npoi) { V->keep = V->poi[V->sel]; V->kept = true; }
        V->sel = -1;
        V->npoi = 0;
        poi_scan(-4, CW + 2);
        if(!V->aborted) V->poi_old = false;
    }
    V->can_abort = false;
    return !V->aborted;
}

/* the point of the curve to go to: the next one left or right of x (dir),
   or the one nearest x (dir 0); -1 none on the screen */
static int poi_next(double x, int dir)
{
    int best = -1;
    for(int i = 0; i < V->npoi; i++) {
        poi_t const *p = &V->poi[i];
        if(!poi_in(p, V->cur)) continue;
        if(dir > 0 && !(p->x > x)) continue;
        if(dir < 0 && !(p->x < x)) continue;
        if(best < 0 || fabs(p->x - x) < fabs(V->poi[best].x - x)) best = i;
    }
    return best;
}

/* the point that was picked is picked again in the new list; in Points one always is */
static void resel(void)
{
    for(int i = 0; V->kept && i < V->npoi; i++) {
        poi_t *p = &V->poi[i];
        if(p->kind == V->keep.kind && p->a == V->keep.a && p->b == V->keep.b && fabs(p->x - V->keep.x) < V->ux * 1e-3
           && poi_in(p, -1)) {
            V->sel = i;
            if(!p->exact) { memcpy(p->t, V->keep.t, sizeof p->t); p->exact = V->keep.exact; }
        }
    }
    V->kept = false;
    if(V->mode == M_POINTS && (V->sel < 0 || V->sel >= V->npoi)) {
        V->sel = poi_next(col_x(CW / 2), 0);
        if(V->sel >= 0 && !poi_on(&V->poi[V->sel], -1)) {         /* the nearest is off the screen: one on it, if any */
            int best = -1;
            for(int i = 0; i < V->npoi; i++)
                if(poi_on(&V->poi[i], V->cur) && (best < 0 || fabs(V->poi[i].x - col_x(CW / 2)) < fabs(V->poi[best].x - col_x(CW / 2)))) best = i;
            if(best >= 0) V->sel = best;
        }
    }
}

static void forget(void)
{
    memset(V->st, 0, (size_t)V->nf * NC);
    V->stale = V->poi_old = true;
}

static void pan(int dx, int dy)
{
    V->ox += dx; V->oy += dy;
    V->changed = true;
    if(OS_SLOW || abs(dx) >= CW || abs(dy) >= CH) { forget(); return; }
    /* the picture and the values move; what comes in is plotted */
    if(dx) {
        int n = abs(dx);
        for(int r = 0; r < CH; r++) {
            uint16_t *row = V->base + r * CW;
            if(dx > 0) memmove(row, row + n, sizeof *row * (CW - n));
            else memmove(row + n, row, sizeof *row * (CW - n));
        }
        for(int k = 0; k < V->nf; k++) {
            float *s = V->sy + k * NC;
            uint8_t *t = V->st + k * NC;
            if(dx > 0) { memmove(s, s + n, sizeof *s * (NC - n)); memmove(t, t + n, NC - n); memset(t + NC - n, 0, n); }
            else { memmove(s + n, s, sizeof *s * (NC - n)); memmove(t + n, t, NC - n); memset(t, 0, n); }
        }
    }
    if(dy) {
        int n = abs(dy);
        if(dy > 0) memmove(V->base, V->base + n * CW, sizeof(uint16_t) * CW * (CH - n));
        else memmove(V->base + n * CW, V->base, sizeof(uint16_t) * CW * (CH - n));
    }
    COST_ADD(COST_COPY, CW * CH);
    int c0 = dx > 0 ? CW - dx : 0, c1 = dx > 0 ? CW - 1 : -dx - 1;
    int r0 = dy > 0 ? CH - dy : 0, r1 = dy > 0 ? CH - 1 : -dy - 1;
    if(V->stale) {         /* no plot yet: white comes in */
        V->k0 = 0; V->k1 = CW - 1; V->q0 = 0; V->q1 = CH - 1;
        for(int c = c0; dx && c <= c1; c++) vline(c, OS_WHITE);
        for(int r = r0; dy && r <= r1; r++) hline(r, OS_WHITE);
        V->poi_old = true;
        return;
    }
    memset(V->dirty, 0, sizeof V->dirty);
    for(int k = 0; k < V->nf; k++) prepare(k);
    if(dx) paint(c0, c1, 0, CH - 1);
    if(dy) paint(0, CW - 1, r0, r1);
    /* and the columns where a kept sample changed (a bend that came on to the screen, a jump seen now) */
    for(int c = 0; c < CW; c++) {
        int e = c;
        if(!V->dirty[c + CM] || (dx && c >= c0 && c <= c1)) continue;
        while(e + 1 < CW && V->dirty[e + 1 + CM] && !(dx && e + 1 >= c0 && e + 1 <= c1)) e++;
        paint(c, e, 0, CH - 1);
        c = e;
    }
    memset(V->dirty, 0, sizeof V->dirty);
    if(dx && !V->poi_old) {
        /* the points that went out leave; the strip is searched */
        poi_t sel;
        bool had = V->sel >= 0 && V->sel < V->npoi;
        if(had) sel = V->poi[V->sel];
        int n = 0;
        for(int i = 0; i < V->npoi; i++) {
            int c = x_col(V->poi[i].x);
            if(c >= -7 && c <= CW + 6) V->poi[n++] = V->poi[i];
        }
        V->npoi = n;
        /* (a whole plot searches columns -3..CW+2: a point just off an edge is known on both ways here) */
        if(dx > 0) poi_scan(CW + 2 - dx, CW + 2); else poi_scan(-4, -4 - dx);
        V->sel = -1;
        for(int i = 0; had && i < V->npoi; i++)
            if(V->poi[i].x == sel.x && V->poi[i].kind == sel.kind && V->poi[i].a == sel.a && V->poi[i].b == sel.b) V->sel = i;
    }
}

/* in or out about pixel (px, py), both ways or (xtoo false) up and down
   only: the old picture scaled at once, the plot after it */
static void zoom(bool in, int px, int py, bool xtoo)
{
    double nux = !xtoo ? V->ux : in ? V->ux / 2 : V->ux * 2, nuy = in ? V->uy / 2 : V->uy * 2;
    if(nux < 1e-9 || nux > 1e7 || nuy < 1e-9 || nuy > 1e7) return;
    double wx = col_x(px), wy = row_y(py);
    /* (the screen is the room to scale from: the picture goes there first) */
    for(int r = 0; r < CH; r++)
        memcpy(gint_vram + DWIDTH * (FR_Y + r) + FR_X, V->base + r * CW, sizeof(uint16_t) * CW);
    for(int r = 0; r < CH; r++) {
        int sr = in ? py + ((r - py) >> 1) : py + (r - py) * 2;
        uint16_t const *src = gint_vram + DWIDTH * (FR_Y + sr) + FR_X;
        uint16_t *dst = V->base + r * CW;
        for(int c = 0; c < CW; c++) {
            int sc = !xtoo ? c : in ? px + ((c - px) >> 1) : px + (c - px) * 2;
            dst[c] = sr >= 0 && sr < CH && sc >= 0 && sc < CW ? src[sc] : OS_WHITE;
        }
    }
    COST_ADD(COST_COPY, 2 * CW * CH);
    V->ux = nux; V->uy = nuy;
    V->ox = V->oy = 0;
    V->ax = wx - px * nux;
    V->ay = wy + py * nuy;
    V->changed = V->zoomed = true;
    grid_setup();
    forget();
    present();
}

/* a point above or below the screen: the picture moves up or down to it */
static void follow(double y)
{
    double g = (V->ay - y) / V->uy - V->oy;
    if(!(g > -1e6 && g < 1e6)) return;
    int r = (int)floor(g), dy = 0;
    if(r < 12) dy = -((CH / 2 - r + PAN - 1) / PAN) * PAN;
    if(r > CH - 13) dy = ((r - CH / 2 + PAN - 1) / PAN) * PAN;
    if(dy) pan(0, dy);
}

static void pin_add(poi_t const *p)
{
    for(int i = 0; i < V->npin; i++)
        if(V->pin[i].x == p->x && V->pin[i].a == p->a && !strcmp(V->pin[i].t, p->t)) {     /* again: let go */
            memmove(V->pin + i, V->pin + i + 1, sizeof *p * (V->npin - i - 1));
            V->npin--;
            return;
        }
    if(V->npin == NPIN) { memmove(V->pin, V->pin + 1, sizeof *p * (NPIN - 1)); V->npin--; }
    V->pin[V->npin++] = *p;
}

static void show_working(void)
{
    if(V->sel < 0 || V->sel >= V->npoi) return;
    poi_text(&V->poi[V->sel]);
#ifdef M2_HOST
    if(getenv("SIM_POI"))
        for(int i = 0; i < cas_work_n(); i++) {
            char t[200] = "";
            if(cas_work_expr(i)) cas_text(cas_work_expr(i), t, sizeof t);
            fprintf(stderr, "WORK %s %s\n", cas_work_label(i), t);
        }
#endif
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    cas_render_work();
    if(cas_work_rows) {
        snprintf(working_title, sizeof working_title, "Working: Explore");     /* UX4 */
        working_view(gt_fn[V->fi[V->cur]].e, cas_work_rows, cas_work_nrows);
        for(int i = 0; i < cas_work_nrows; i++) m2_free(cas_work_rows[i]);
        free(cas_work_rows);
    }
    cas_work_rows = NULL;
    cas_work_nrows = 0;
}

#ifdef M2_HOST
/* SIM_POI=1: the points found, on stderr, for tests/cleartest.py:
   POI kind curve other x y text */
static void sim_poi_dump(void)
{
    if(!getenv("SIM_POI")) return;
    if(getenv("SIM_ST"))
        for(int k = 0; k < V->nf; k++)
            for(int c = -CM; c < CW + CM; c++)
                fprintf(stderr, "ST %d %d %02x %.9g\n", k, c, STT(k)[c], (STT(k)[c] & ST_MASK) == ST_VAL || (STT(k)[c] & ST_MASK) == ST_END ? SY(k)[c] : 0.0);
    fprintf(stderr, "POIS %d\n", V->npoi);
    for(int i = 0; i < V->npoi; i++) {
        poi_t *p = &V->poi[i];
        if(!p->exact) poi_text(p);
        fprintf(stderr, "POI %d %d %d %.15g %.15g %d ", p->kind, V->fi[p->a], p->kind == P_CROSS ? V->fi[p->b] : -1, p->x, p->y, p->exact);
        for(char const *q = p->t; *q; q++) fprintf(stderr, "%02x", (unsigned char)*q);
        fprintf(stderr, "\n");
    }
}
#endif

static int next_key(void)
{
    if(V->pending >= 0) { int k = V->pending; V->pending = -1; return k; }
    return key_wait();
}

void gt_explore(void)
{
    clear_t *v = calloc(1, sizeof *v);
    if(!v) return;
    V = v;
    for(int i = 0; i < gt_nfn; i++) if(gt_yfn(i)) v->fi[v->nf++] = (uint8_t)i;
    gt_graph_keep(false);
    v->base = malloc(sizeof(uint16_t) * DWIDTH * DHEIGHT);
    v->sy = malloc((sizeof(float) + 1) * NC * (v->nf ? v->nf : 1));
    v->ring = calloc(16, DHEIGHT);
    v->txt = malloc(256 * (v->nf ? v->nf : 1));
    v->poi = malloc(sizeof(poi_t) * (NPOI + NPIN));
    if(!v->base || !v->sy || !v->ring || !v->txt || !v->poi) goto out;
    v->st = (uint8_t *)(v->sy + NC * (v->nf ? v->nf : 1));
    v->pin = v->poi + NPOI;
    for(int i = 0; i < 16; i++) { v->rlo[i] = 32767; v->rhi[i] = -1; }
    for(int k = 0; k < v->nf; k++) {
        m2_to_ascii(gt_fn[v->fi[k]].e, v->txt + 256 * k, 256);
        if(strstr(v->txt + 256 * k, "sin(") || strstr(v->txt + 256 * k, "cos(") || strstr(v->txt + 256 * k, "tan(")) v->trig = true;
    }
    v->x_was = ev_vars[26];
    v->ux = (gt_xmax - gt_xmin) / (GX1 - GX0);
    v->uy = (gt_ymax - gt_ymin) / (GY1 - GY0);
    v->ax = gt_xmin - GX0 * v->ux;
    v->ay = gt_ymax + GY0 * v->uy;
    v->pending = -1;
    v->sel = -1;
    v->hint = true;
    grid_setup();
    forget();
    key_wait_release();
    while(1) {
        if(OS_SLOW) forget();
        if(settle(true)) {
            resel();
            if(v->mode == M_POINTS && v->sel >= 0) {
                follow(v->poi[v->sel].y);
                if(v->stale) continue;          /* it went far: plotted first */
            }
            if(v->mode == M_POINTS && v->sel >= 0 && !v->poi[v->sel].t[0]) poi_dec(&v->poi[v->sel]);
#ifdef M2_HOST
            sim_poi_dump();
#endif
            present();
            /* the exact form comes after the decimals are on the screen */
            if(v->mode == M_POINTS && v->sel >= 0 && !v->poi[v->sel].exact && v->pending < 0
               && (v->pending = key_poll()) < 0) {
                char was[40];
                memcpy(was, v->poi[v->sel].t, sizeof was);
                poi_text(&v->poi[v->sel]);
                if(strcmp(was, v->poi[v->sel].t)) present();
            }
        }
        int k = next_key();
        v->hint = false;
        int px = CW / 2, py = CH / 2;
        /* a Points key is about the points: they are found first */
        if(v->mode == M_POINTS && (v->stale || v->poi_old) && (k == K_LEFT || k == K_RIGHT || k == K_UP || k == K_DOWN
           || k == K_OK || k == K_EXE || k == K_FORMAT)) { settle(false); resel(); }
        bool have = v->sel >= 0 && v->sel < v->npoi;
        poi_t const *at = have ? &v->poi[v->sel] : v->kept ? &v->keep : NULL;
        if(v->mode == M_POINTS && at) { px = x_col(at->x); py = y_row(at->y); }
        if(v->mode == M_TRACE && v->nf) {
            double y;
            px = v->tcol;
            if(fev(v->cur, col_x(px), &y) && y_row(y) >= 0 && y_row(y) < CH) py = y_row(y);
        }
        if(k == K_HOME || k == K_AC) break;
        if(k == K_BACK) {
            if(v->mode == M_MOVE) break;
            v->mode = M_MOVE;
        }
        else if(k == K_PLUS || k == K_MINUS) zoom(k == K_PLUS, px, py, true);
        else if(k == K_MUL || k == K_DIV) zoom(k == K_MUL, px, py, false);      /* taller, flatter */
        else if(k == K_XTT && v->nf) {
            if(v->mode != M_TRACE) v->tcol = v->mode == M_POINTS ? px : CW / 2;
            v->mode = v->mode == M_TRACE ? M_MOVE : M_TRACE;
        }
        else if(v->mode == M_MOVE) {
            if(k == K_RIGHT) pan(PAN, 0);
            if(k == K_LEFT) pan(-PAN, 0);
            if(k == K_UP) pan(0, -PAN);
            if(k == K_DOWN) pan(0, PAN);
            if((k == K_OK || k == K_EXE) && v->nf) { v->mode = M_POINTS; v->sel = -1; v->kept = false; }
        }
        else if(v->mode == M_POINTS) {
            if(k == K_LEFT || k == K_RIGHT) {
                int d = k == K_RIGHT ? 1 : -1;
                int n = poi_next(at ? at->x : col_x(CW / 2), d);
                if(n >= 0) { v->sel = n; v->kept = false; follow(v->poi[n].y); }
                else {
                    /* none that way on the screen: it moves on, and keeps to this point or takes the first that comes in */
                    pan(d * PAN, 0);
                    if(!v->stale && !v->poi_old && (v->sel < 0 || !poi_in(&v->poi[v->sel], v->cur))) {
                        v->sel = poi_next(col_x(d > 0 ? CW - PAN - 1 : PAN), d);
                        if(v->sel >= 0) follow(v->poi[v->sel].y);
                    }
                }
            }
            if(k == K_UP || k == K_DOWN) {
                double x = at ? at->x : col_x(CW / 2);
                v->cur = (v->cur + (k == K_DOWN ? 1 : v->nf - 1)) % v->nf;
                v->sel = poi_next(x, 0);
                v->kept = false;
                if(v->sel >= 0) follow(v->poi[v->sel].y);
            }
            if((k == K_OK || k == K_EXE) && have) {
                if(!v->poi[v->sel].exact) poi_text(&v->poi[v->sel]);
                pin_add(&v->poi[v->sel]);
            }
            if(k == K_FORMAT && have) show_working();
        }
        else {
            if(k == K_LEFT || k == K_RIGHT) {
                v->tcol += k == K_RIGHT ? 2 : -2;
                if(v->tcol < 0) { pan(-PAN, 0); v->tcol += PAN; }
                if(v->tcol > CW - 1) { pan(PAN, 0); v->tcol -= PAN; }
            }
            if(k == K_UP || k == K_DOWN) v->cur = (v->cur + (k == K_DOWN ? 1 : v->nf - 1)) % v->nf;
            if(k == K_LEFT || k == K_RIGHT || k == K_UP || k == K_DOWN) {
                double y;
                if(fev(v->cur, col_x(v->tcol), &y)) follow(y);
            }
            if(k == K_OK || k == K_EXE) {
                poi_t p;
                memset(&p, 0, sizeof p);
                p.x = col_x(v->tcol);
                p.a = (uint8_t)v->cur;
                if(fev(v->cur, p.x, &p.y)) { trace_text(p.t, sizeof p.t); pin_add(&p); }
            }
        }
    }
    window_out();
    ev_vars[26] = v->x_was;
    if(v->changed) { gt_sketch_clear(); gt_nmark = 0; }
out:
    free(v->base); free(v->sy); free(v->ring); free(v->txt); free(v->poi);
    free(v);
    V = NULL;
}


//--- UX2: Graph Solve's results as exact values (CG100+) ---------------------------------

/* v as a fraction with a small denominator (a typed 0.5, 1/3 ...), or 0 */
static cx nice_number(double v)
{
    if(!(fabs(v) < 1e9)) return 0;
    for(int q = 1; q <= 1000; q++) {
        double p = v * q;
        if(fabs(p - round(p)) < 1e-11 * (1 + fabs(p))) return c_rat((int64_t)round(p), q);
    }
    return 0;
}

/* The point Graph Solve found on graph fi (kind as gt_gsolve's: 0 root, 1 maximum,
   2 minimum, 3 intersection with graph fb, 5 y-intercept, 6 x-Cal, 7 y-Cal), worked
   out by the CAS as Explore's labels are: xs and ys get the exact text of each
   coordinate, or stay empty where there is none (or it is just the number shown). */
static bool ex_keep;
void gt_exact_point(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size)
{
    static clear_t view;                /* pick() reads the angle rule from the view */
    clear_t *was = V;
    char *txt = malloc(512);
    xs[0] = ys[0] = 0;
    if(!txt) return;
    m2_to_ascii(gt_fn[fi].e, txt, 256);
    txt[256] = 0;
    if(fb >= 0) m2_to_ascii(gt_fn[fb].e, txt + 256, 256);
    memset(&view, 0, sizeof view);
    view.trig = strstr(txt, "sin(") || strstr(txt, "cos(") || strstr(txt, "tan(")
             || strstr(txt + 256, "sin(") || strstr(txt + 256, "cos(") || strstr(txt + 256, "tan(");
    V = &view;
    cas_work_reset();
    if(cas_init(0, 0, 0)) {
        if(ex_keep) { cas_error = 0; cas_why = NULL; }      /* PERF2: the session of the points before (gt_exact_points) */
        else cas_reset();
        cx f = cas_parse(txt), g = 0, xe = 0, ye = 0;
        if(f && !cas_error) {
            if(kind == 0) xe = pick(c_rel(R_EQ, f, c_int(0)), x);
            else if(kind == 1 || kind == 2) {
                cx d = cas_diff(f, S_X);
                if(d && !cas_error) xe = pick(c_rel(R_EQ, d, c_int(0)), x);
            }
            else if(kind == 3 && fb >= 0) {
                g = cas_parse(txt + 256);
                if(g && !cas_error) xe = pick(c_rel(R_EQ, f, g), x);
            }
            else if(kind == 5) xe = c_int(0);
            else if(kind == 6) {
                ye = nice_number(y);
                if(ye) xe = pick(c_rel(R_EQ, f, ye), x);
            }
            else if(kind == 7) xe = nice_number(x);
            if(xe && !cas_error && exact_text(xe, x, xs, size)) {
                if(kind == 0) ye = c_int(0);
                else if(!ye) ye = value_at(f, xe);
                if(!(ye && !cas_error && exact_text(ye, y, ys, size))) ys[0] = 0;
                cas_error = 0;
                for(int alt = 0; alt < 2 && kind != 0 && ye; alt++) {      /* a surd under a fraction, or the other curve's simpler y */
                    char as[24];
                    cx ya = alt ? (g ? value_at(g, xe) : 0) : cas_rationalise(ye);
                    if(ya && !cas_error && exact_text(ya, y, as, sizeof as) && (int)strlen(as) < size
                       && (!ys[0] || strlen(as) < strlen(ys))) snprintf(ys, size, "%s", as);
                    cas_error = 0;
                }
            }
            else xs[0] = 0;
        }
    }
    cas_error = 0;
    cas_work_reset();
    V = was;
    free(txt);
    /* an exact value that is the number already shown says nothing new */
    char d[24];
    num_text(x, 10, d, sizeof d);
    bool samex = !xs[0] || !strcmp(d, xs);
    num_text(y, 10, d, sizeof d);
    bool samey = !ys[0] || !strcmp(d, ys);
    if(samex && samey) xs[0] = ys[0] = 0;
}

/* PERF2: gt_exact_point for the results of one Graph Solve, one at a time as each is shown,
   in one CAS session: each equation is solved once (once per period for trig), not once per
   point. The text is the same as gt_exact_point's alone: a point that ran out of room in the
   shared session is worked out again alone, and the session is only kept while nothing else
   has emptied the arena (cas_gen). */
static int kept_gen = -1, kept_npc;
void gt_exact_begin(void) { kept_gen = -1; }
void gt_exact_one(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size)
{
    ex_keep = kept_gen >= 0 && kept_gen == cas_gen;
    npc = ex_keep ? kept_npc : 0;
    cas_mem_hit = 0;
    gt_exact_point(kind, fi, fb, x, y, xs, ys, size);
    if(cas_mem_hit && ex_keep) {                    /* alone, in a fresh arena */
        npc = 0;
        ex_keep = false;
        gt_exact_point(kind, fi, fb, x, y, xs, ys, size);
    }
    kept_gen = cas_gen;
    kept_npc = npc;
    ex_keep = false;
    npc = -1;
}
