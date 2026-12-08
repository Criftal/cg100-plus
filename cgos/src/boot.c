/* BOOT1: CG100+'s boot screen (Sayer, 8 Dec: "a custom 3d cg100+ boot screen
   that looks super high quality and clean").

   About 1.5 s on black: the C of the Casio Unlocked mark, a solid extruded in
   3D, turns in from edge-on and settles face-on, lit from the upper left, a
   soft red glow coming up behind it and a sheen crossing its face; then the
   wordmark "CG100+" (white, the + red) comes in letter by letter beside it;
   then it fades into the screen that follows. Any key ends it at once.

   It shows only when the calculator is switched on: after an off from inside
   CG100+ (keywait.c, os_power_off) or when the loader starts CG100+ at power-on
   ("Start in CG100+", main.c). Never on a normal start from the Add-ins menu.

   Rendered live, every frame, in fixed point (no float, no libm, no picture:
   the shapes are about 3 KB of edges in boot_geom.h, tools/mkboot.py):
   - the C: its outline (98 points) at the front and the back, a side wall per
     edge; turned (yaw, pitch), moved, projected in perspective. Faces turned
     away are dropped; the rest are drawn back to front;
   - anti-aliasing: 16 samples a pixel (4 sub-rows, 4 samples each, every
     sample at its own x: 16 levels on every edge). A row's polygons are
     filled into four byte-per-sample rows as ids (even-odd spans), then each
     pixel is resolved: one id (most pixels) is one colour, else the 16 are
     added up. Shared edges leave no seams, since every sample has one owner;
   - shading: Lambert from one light for the walls, the front face per pixel
     (a slight top-to-bottom fall-off and the moving sheen), the glow a
     separable Gaussian;
   - output: an ordered 4x4 dither into RGB565, so the glow and the sheen have
     no bands.
   Only the rectangle the picture changes in is drawn each frame. The colours
   are the brand's (black, white, red #ff1a08) in every theme: the screen
   is sent past the theme's palette (gint's own dupdate, not theme.c's). */
#include <stdint.h>
#include <string.h>
#include "os.h"
#include "boot.h"
#include "boot_geom.h"
#ifdef M2_HOST
#include <stdio.h>
#include <stdlib.h>
#endif

#define W DWIDTH
#define H DHEIGHT

/* ---- layout (panel pixels) and timing (ms) */
#define MARK_CX   94            /* the C's centre at rest */
#define MARK_CY   112
#define DEPTH     760           /* extrusion, model units (the C is 2048 high) */
#define CAM_D     6400          /* camera to the C's centre at rest */
#define FOCAL     258           /* px: the C's front face ~86 px high at rest */
#define TEXT_X    162           /* wordmark's left end, px (C 104 px + 16 + text 192: centred) */
#define TEXT_BASE 125           /* and its baseline */
#define T_TURN    880           /* the turn-in */
#define T_TEXT    600           /* first letter starts */
#define T_LETTER  60            /* each next letter later by */
#define T_FADEL   300           /* a letter's fade */

/* brand colours */
#define RED_R 255
#define RED_G 26
#define RED_B 8

/* ---- fixed point helpers */
/* angle: 65536 a turn; result Q15 */
static int isin(int a)
{
    a &= 0xffff;
    int q = a >> 14, r = a & 0x3fff;        /* quadrant, 0..16383 inside it */
    if(q & 1) r = 0x4000 - r;
    int i = r >> 6, f = r & 63;
    int v = boot_sin[i] + (((boot_sin[i + (i < 256)] - boot_sin[i]) * f) >> 6);
    return q & 2 ? -v : v;
}
static int icos(int a) { return isin(a + 0x4000); }

/* 0..65536 progress of t through [t0, t0+len) */
static int prog(int t, int t0, int len)
{
    if(t <= t0) return 0;
    if(t >= t0 + len) return 65536;
    return (int)(((int64_t)(t - t0) << 16) / len);
}
/* ease out (cubic), Q16 */
static int ease(int u)
{
    int v = 65536 - u;
    int v3 = (int)(((int64_t)v * v >> 16) * v >> 16);
    return 65536 - v3;
}
/* smoothstep, Q16 */
static int smooth(int u)
{
    return (int)(((int64_t)u * u >> 16) * (3 * 65536 - 2 * u) >> 16);
}
static int lerp(int a, int b, int u) { return a + (int)(((int64_t)(b - a) * u) >> 16); }

/* ---- the frame's polygons */
typedef struct { int32_t x0, y0, h, slope; } edge_t;     /* y0 top, 1/64 px; h > 0; slope Q16 */
typedef struct {
    uint16_t e0, n;             /* edges eidx[e0 .. e0+n) */
    uint8_t id, big;            /* big: 1 + its active-edge list (A[]), 0 for a wall (4 edges) */
    uint8_t still;              /* as it was last frame: drawn only with its row's glow */
    int16_t py0, py1, px0, px1; /* pixel box, ends excluded */
    int32_t key;                /* depth: drawn far to near */
} poly_t;
/* a big outline (the C's faces, the letters): its edges sorted by top, and
   those that cross the current row (so a row tests a few, not all 98) */
#define MAXBIG 10
typedef struct { uint16_t next, nact; uint16_t act[40]; } aet_t;

#define MAXE  (3 * BOOT_MARK_N + BOOT_TEXT_PTS + 8)
#define MAXEI (6 * BOOT_MARK_N + BOOT_TEXT_PTS + 8)
#define MAXP  (BOOT_MARK_N + 2 + BOOT_TEXT_GLYPHS)
static edge_t E[MAXE];
static uint16_t eidx[MAXEI];
static poly_t P[MAXP];
static uint8_t order[MAXP];     /* the order they are drawn in */
static aet_t A[MAXBIG];
static int ne, nei, np, nbig;

/* ids: 0 the background, 1 the front face (shaded per pixel), 2.. flat colours */
#define ID_BG    0
#define ID_FRONT 1
#define ID_PAL   2
#define MAXID    (ID_PAL + MAXP + 2)
/* a flat id: colour premultiplied (r | b << 16, g | bgweight << 16),
   bgweight = 256 - alpha: what is left of the background under it */
static uint32_t pal_rb[MAXID], pal_gw[MAXID];
static uint16_t pal565[MAXID][16];      /* an opaque id's pixel, per dither step */
static int nid;

static uint8_t const bayer[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };

/* r, g, b: 16 x 8-bit (0..4080); d: the dither step */
static inline uint16_t out565(int r, int g, int b, int d)
{
    int r5 = (r + d * 8) >> 7, g6 = (g + d * 4) >> 6, b5 = (b + d * 8) >> 7;
    if(r5 > 31) r5 = 31;
    if(g6 > 63) g6 = 63;
    if(b5 > 31) b5 = 31;
    return (uint16_t)(r5 << 11 | g6 << 5 | b5);
}

static int add_edge(int32_t xa, int32_t ya, int32_t xb, int32_t yb)
{
    if(ya == yb || ne >= MAXE) return -1;
    if(ya > yb) { int32_t t = xa; xa = xb; xb = t; t = ya; ya = yb; yb = t; }
    edge_t *e = &E[ne];
    e->x0 = xa; e->y0 = ya; e->h = yb - ya;
    int32_t dx = xb - xa, dy = yb - ya;
    /* |dx| < 2^16 here: one 32-bit division */
    e->slope = dx >= -32767 && dx <= 32767 ? (dx * 65536) / dy : (int32_t)(((int64_t)dx << 16) / dy);
    return ne++;
}

static poly_t *poly_begin(int id, bool big)
{
    poly_t *p = &P[np];
    order[np] = np;
    np++;
    p->e0 = nei; p->n = 0; p->id = id; p->big = 0;
    if(big && nbig < MAXBIG) { p->big = ++nbig; A[nbig - 1].next = A[nbig - 1].nact = 0; }
    p->py0 = p->px0 = 0x7fff; p->py1 = p->px1 = -0x8000;
    p->key = 0;
    p->still = 0;
    return p;
}
static void poly_edge(poly_t *p, int e)
{
    if(e >= 0 && nei < MAXEI) { eidx[nei++] = e; p->n++; }
}
static void poly_pt(poly_t *p, int32_t x, int32_t y)
{
    int px = x >> 6, py = y >> 6;
    if(px < p->px0) p->px0 = px;
    if(px + 1 > p->px1) p->px1 = px + 1;
    if(py < p->py0) p->py0 = py;
    if(py + 1 > p->py1) p->py1 = py + 1;
}
/* a big outline's edges, by the row they start on (a counting sort: the
   active-edge lists only need them in row order) */
static void poly_end(poly_t *p)
{
    if(!p->big || p->n < 2) return;
    static uint16_t count[H + 2], tmp[MAXEI];
    uint16_t *s = &eidx[p->e0];
    int r0 = p->py0 < 0 ? 0 : p->py0, r1 = p->py1 > H ? H : p->py1;
    if(r1 <= r0) return;
    for(int r = r0; r <= r1 + 1; r++) count[r - r0] = 0;
    for(int i = 0; i < p->n; i++) {
        int r = E[s[i]].y0 >> 6;
        r = r < r0 ? 0 : r > r1 ? r1 - r0 + 1 : r - r0;
        count[r + 1]++;
    }
    for(int r = 1; r <= r1 - r0 + 1; r++) count[r] += count[r - 1];
    for(int i = 0; i < p->n; i++) {
        int r = E[s[i]].y0 >> 6;
        r = r < r0 ? 0 : r > r1 ? r1 - r0 + 1 : r - r0;
        tmp[count[r]++] = s[i];
    }
    memcpy(s, tmp, p->n * sizeof *s);
}

static int new_id(int r, int g, int b, int alpha)
{
    if(nid >= MAXID) return ID_BG;
    if(alpha > 256) alpha = 256;
    if(r > 255) r = 255;
    pal_rb[nid] = (uint32_t)((r * alpha) >> 8) | (uint32_t)((b * alpha) >> 8) << 16;
    pal_gw[nid] = (uint32_t)((g * alpha) >> 8) | (uint32_t)(256 - alpha) << 16;
    if(alpha == 256)
        for(int d = 0; d < 16; d++) pal565[nid][d] = out565(r << 4, g << 4, b << 4, d);
    return nid++;
}

/* ---- per frame state */
static int front_r, front_g, front_b;           /* the front face, lit */
static int sheen_pos, sheen_amp;                 /* the sheen: where (1/64 px along x + y/3) and how strong (Q8) */
static int stripe_amp, stripe_y;                 /* the scanlines (Q8) and how far down they have come */
static int glow_amp;                             /* Q8 */
static uint8_t gx[W], gy[H];                     /* the glow's two halves, Q8 */
static uint8_t frow[H][3];                       /* the front face's colour on each row (fall-off, scanlines) */
static uint16_t frow565[H][4];                   /* ... as pixels, per dither step of the row */
static int16_t sheen_x0[H], sheen_x1[H];         /* where the sheen is on each row */
static uint16_t sheen_k[50];                     /* its lift (Q8) across the band, from sheen_x0 */
/* the glow: 64 levels; its colour (8-bit) and, per dither step, its pixel */
static uint8_t bg8[64][3];
static uint16_t bglut[64][16];

/* ---- the 3D part: model -> camera -> panel */
static int32_t fx[BOOT_MARK_N], fy[BOOT_MARK_N], bx[BOOT_MARK_N], by[BOOT_MARK_N];
static int32_t fz[BOOT_MARK_N], bz[BOOT_MARK_N];   /* camera depth, model units */

static void project(int x, int y, int z, int cy, int sy, int cp, int sp, int dist, int32_t *ox, int32_t *oy, int32_t *oz)
{
    /* yaw about the vertical axis, then pitch about the horizontal one */
    int x1 = (x * cy + z * sy) >> 15;
    int z1 = (-x * sy + z * cy) >> 15;
    int y2 = (y * cp - z1 * sp) >> 15;
    int z2 = (y * sp + z1 * cp) >> 15;
    int Z = z2 + dist;
    if(Z < 256) Z = 256;
    int inv = (1 << 30) / Z;                     /* one division a point */
    *ox = MARK_CX * 64 + (int32_t)(((int64_t)x1 * (FOCAL * 64) * inv) >> 30);
    *oy = MARK_CY * 64 - (int32_t)(((int64_t)y2 * (FOCAL * 64) * inv) >> 30);
    *oz = Z;
}

/* light: towards the upper left, in front; Q14 */
#define LX (-6010)
#define LY 7345
#define LZ (-13355)
static int lit(int nx, int ny, int nz)          /* normal Q14 -> brightness Q8, 256 = as the front at rest */
{
    int d = (nx * LX + ny * LY + nz * LZ) >> 14;      /* Q14 */
    if(d < 0) d = 0;
    int b = 4096 + ((12288 * d) >> 14);               /* ambient 0.25 + diffuse 0.75 */
    return (b * 256) / (4096 + ((12288 * 13355) >> 14));
}

static void build_mark(int t)
{
    int u = ease(prog(t, 0, T_TURN));
    int yaw = lerp(-14200, 0, u);                /* -78 deg -> 0 */
    int pitch = lerp(3900, 0, u);                /* 21 deg -> 0 */
    int dist = lerp(CAM_D * 17 / 10, CAM_D, u);  /* from further away */
    int cy = icos(yaw), sy = isin(yaw), cp = icos(pitch), sp = isin(pitch);

    for(int k = 0; k < BOOT_MARK_N; k++) {
        project(boot_mark[k][0], boot_mark[k][1], -DEPTH / 2, cy, sy, cp, sp, dist, &fx[k], &fy[k], &fz[k]);
        project(boot_mark[k][0], boot_mark[k][1], DEPTH / 2, cy, sy, cp, sp, dist, &bx[k], &by[k], &bz[k]);
    }
    /* the front face's normal (0,0,-1), turned (Q15), and whether it faces us */
    int nfx = -sy, nfy = (int)(((int64_t)cy * sp) >> 15), nfz = -(int)(((int64_t)cy * cp) >> 15);
    int h = DEPTH / 2;
    int cfx = -(int)(((int64_t)h * sy) >> 15);
    int cfy = (int)(((int64_t)h * ((int64_t)cy * sp >> 15)) >> 15);
    int cfz = dist - (int)(((int64_t)h * ((int64_t)cy * cp >> 15)) >> 15);
    bool front = (int64_t)nfx * cfx + (int64_t)nfy * cfy + (int64_t)nfz * cfz < 0;

    /* edges: front ring, back ring (only the face that is seen), front-to-back joins */
    static int16_t fe[BOOT_MARK_N], be[BOOT_MARK_N], ce[BOOT_MARK_N];
    for(int k = 0; k < BOOT_MARK_N; k++) {
        int j = k + 1 < BOOT_MARK_N ? k + 1 : 0;
        fe[k] = add_edge(fx[k], fy[k], fx[j], fy[j]);
        be[k] = add_edge(bx[k], by[k], bx[j], by[j]);
        ce[k] = add_edge(fx[k], fy[k], bx[k], by[k]);
    }

    if(!front) {
        int l = lit(-nfx >> 1, -nfy >> 1, -nfz >> 1) * 6 / 10;
        poly_t *p = poly_begin(new_id(RED_R * l >> 8, RED_G * l >> 8, RED_B * l >> 8, 256), true);
        for(int k = 0; k < BOOT_MARK_N; k++) { poly_edge(p, be[k]); poly_pt(p, bx[k], by[k]); }
        poly_end(p);
    }
    int w0 = np;
    for(int k = 0; k < BOOT_MARK_N; k++) {
        int j = k + 1 < BOOT_MARK_N ? k + 1 : 0;
        /* the wall under edge k: its outward normal (the ring is anticlockwise, y up) */
        int ex = boot_mark[j][0] - boot_mark[k][0], ey = boot_mark[j][1] - boot_mark[k][1];
        int a = ex < 0 ? -ex : ex, b = ey < 0 ? -ey : ey;
        int len = a > b ? a + (b >> 1) - (b >> 3) : b + (a >> 1) - (a >> 3);   /* ~|e| */
        if(len < 1) continue;
        int nx = ey * 16384 / len, ny = -ex * 16384 / len;      /* Q14 */
        int tx = (nx * cy) >> 15, tz = (-nx * sy) >> 15;
        int ty = (ny * cp - tz * sp) >> 15, tz2 = (ny * sp + tz * cp) >> 15;
        /* faces us if the normal points against the line of sight to the wall */
        int mx = (boot_mark[k][0] + boot_mark[j][0]) / 2, my = (boot_mark[k][1] + boot_mark[j][1]) / 2;
        int x1 = (mx * cy) >> 15, z1 = (-mx * sy) >> 15;
        int y2 = (my * cp - z1 * sp) >> 15, z2 = (my * sp + z1 * cp) >> 15;
        if((int64_t)tx * x1 + (int64_t)ty * y2 + (int64_t)tz2 * (z2 + dist) >= 0) continue;
        /* the walls a little darker than the face, so the edge reads */
        int s = lit(tx, ty, tz2) * 78 / 100;
        poly_t *p = poly_begin(new_id(RED_R * s >> 8, RED_G * s >> 8, RED_B * s >> 8, 256), false);
        poly_edge(p, fe[k]); poly_edge(p, ce[j]); poly_edge(p, be[k]); poly_edge(p, ce[k]);
        poly_pt(p, fx[k], fy[k]); poly_pt(p, fx[j], fy[j]); poly_pt(p, bx[k], by[k]); poly_pt(p, bx[j], by[j]);
        p->key = fz[k] + fz[j] + bz[k] + bz[j];
        if(!p->n) np--;
    }
    /* walls: far first (insertion sort of the order; it hardly changes) */
    for(int i = w0 + 1; i < np; i++) {
        uint8_t v = order[i];
        int j = i - 1;
        while(j >= w0 && P[order[j]].key < P[v].key) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
    if(front) {
        poly_t *p = poly_begin(ID_FRONT, true);
        for(int k = 0; k < BOOT_MARK_N; k++) { poly_edge(p, fe[k]); poly_pt(p, fx[k], fy[k]); }
        poly_end(p);
        int l = lit(nfx >> 1, nfy >> 1, nfz >> 1);
        front_r = RED_R * l >> 8; front_g = RED_G * l >> 8; front_b = RED_B * l >> 8;
        if(front_r > 255) front_r = 255;
    }
}

static int text_last_t = -1;    /* the last frame's t (a letter in place then is still now) */
static void build_text(int t)
{
    for(int g = 0; g < BOOT_TEXT_GLYPHS; g++) {
        int u = prog(t, T_TEXT + T_LETTER * g, T_FADEL);
        if(u == 0) continue;
        int a = smooth(u) >> 8;                              /* alpha 0..256 */
        int dy = (int)(((int64_t)(65536 - ease(u)) * 6 * 64) >> 16);   /* rises 6 px into place */
        bool plus = g == BOOT_TEXT_GLYPHS - 1;
        poly_t *p = poly_begin(plus ? new_id(RED_R, RED_G, RED_B, a) : new_id(255, 255, 255, a), true);
        p->still = u == 65536 && prog(text_last_t, T_TEXT + T_LETTER * g, T_FADEL) == 65536;
        for(int r = boot_text_glyph[g][0]; r < boot_text_glyph[g][0] + boot_text_glyph[g][1]; r++) {
            int first = boot_text_ring[r][0], n = boot_text_ring[r][1];
            for(int k = 0; k < n; k++) {
                int i = first + k, j = first + (k + 1 < n ? k + 1 : 0);
                int32_t xa = TEXT_X * 64 + boot_text_pt[i][0] * 4, ya = TEXT_BASE * 64 + boot_text_pt[i][1] * 4 + dy;
                int32_t xb = TEXT_X * 64 + boot_text_pt[j][0] * 4, yb = TEXT_BASE * 64 + boot_text_pt[j][1] * 4 + dy;
                poly_edge(p, add_edge(xa, ya, xb, yb));
                poly_pt(p, xa, ya);
            }
        }
        poly_end(p);
        if(!p->n) np--;
    }
}

/* ---- rasterising: four sub-rows of 4 samples a pixel, an id a sample */
static uint8_t sb[4][W * 4 + 4] __attribute__((aligned(4)));

/* n bytes of v from p: the middle in words, 4 at a time */
static inline void fill(uint8_t *p, int v, int n)
{
    while(n > 0 && ((uintptr_t)p & 3)) { *p++ = v; n--; }
    uint32_t w = (uint32_t)v * 0x01010101u, *q = (uint32_t *)p;
    for(; n >= 16; n -= 16, q += 4) { q[0] = w; q[1] = w; q[2] = w; q[3] = w; }
    for(; n >= 4; n -= 4) *q++ = w;
    p = (uint8_t *)q;
    while(n-- > 0) *p++ = v;
}

static void spans(int id, int j, int32_t *xs, int n)
{
    int off = j * 4 + 2;
    for(int k = 0; k + 1 < n; k += 2) {
        int n0 = (xs[k] - off + 15) >> 4, n1 = (xs[k + 1] - off + 15) >> 4;
        if(n0 < 0) n0 = 0;
        if(n1 > W * 4) n1 = W * 4;
        if(n1 > n0) fill(&sb[j][n0], id, n1 - n0);
    }
}

/* the front face's inside on this row: pixels all 16 of whose samples it
   covers (the 4 sub-rows' spans, intersected); resolve() fills them at once */
static int16_t fin[8];
static int nfin;

static void inside(int j, int32_t const *xs, int n)
{
    int16_t v[8];
    int nv = 0;
    int off = j * 4 + 2;
    for(int k = 0; k + 1 < n && nv < 8; k += 2) {
        int n0 = (xs[k] - off + 15) >> 4, n1 = (xs[k + 1] - off + 15) >> 4;
        int a = (n0 + 3) >> 2, b = n1 >> 2;
        if(a < 0) a = 0;
        if(b > W) b = W;
        if(b > a) { v[nv++] = a; v[nv++] = b; }
    }
    if(j == 0) { memcpy(fin, v, nv * sizeof *v); nfin = nv; return; }
    int16_t o[8];
    int no = 0;
    for(int i = 0; i < nfin; i += 2)
        for(int k = 0; k < nv; k += 2) {
            int a = fin[i] > v[k] ? fin[i] : v[k], b = fin[i + 1] < v[k + 1] ? fin[i + 1] : v[k + 1];
            if(b > a && no < 8) { o[no++] = a; o[no++] = b; }
        }
    memcpy(fin, o, no * sizeof *o);
    nfin = no;
}

static void fill_row(poly_t *p, int py)
{
    int32_t xs[40];
    uint16_t const *el = &eidx[p->e0];
    int nel = p->n;
    if(p->big) {
        /* the edges that cross this row: drop those that ended, take those that start */
        aet_t *a = &A[p->big - 1];
        int32_t top = py * 64, bot = top + 64;
        int k = 0;
        for(int i = 0; i < a->nact; i++) {
            edge_t const *e = &E[a->act[i]];
            if(e->y0 + e->h > top) a->act[k++] = a->act[i];
        }
        a->nact = k;
        while(a->next < p->n && E[el[a->next]].y0 < bot) {
            edge_t const *e = &E[el[a->next]];
            if(e->y0 + e->h > top && a->nact < 40) a->act[a->nact++] = el[a->next];
            a->next++;
        }
        el = a->act;
        nel = a->nact;
    }
    for(int j = 0; j < 4; j++) {
        int32_t ys = py * 64 + j * 16 + 8;
        int n = 0;
        for(int i = 0; i < nel; i++) {
            edge_t const *e = &E[el[i]];
            uint32_t dy = (uint32_t)(ys - e->y0);
            if(dy >= (uint32_t)e->h) continue;
            int32_t x = e->x0 + (int32_t)(((int64_t)dy * e->slope) >> 16);
            if(n < 40) {
                int k = n++;
                while(k > 0 && xs[k - 1] > x) { xs[k] = xs[k - 1]; k--; }
                xs[k] = x;
            }
        }
        spans(p->id, j, xs, n);
        if(p->id == ID_FRONT) inside(j, xs, n);
    }
}


/* the front face at (x, y): 8-bit channels, times n samples */
static inline void front_at(int x, int y, int n, int *r, int *g, int *b)
{
    int fr = frow[y][0], fg = frow[y][1], fb = frow[y][2];
    unsigned o = (unsigned)x - sheen_x0[y];
    if(o < (unsigned)(sheen_x1[y] - sheen_x0[y])) {
        int k = sheen_k[o];
        fr += ((255 - fr) * k) >> 8; fg += ((255 - fg) * k) >> 9; fb += ((255 - fb) * k) >> 9;
    }
    *r = fr * n; *g = fg * n; *b = fb * n;
}

/* ---- the moments everything happens at */
#define T_GLOW0  200            /* the glow comes up */
#define T_GLOW   900
#define T_SHEEN0 520            /* the sheen crosses */
#define T_SHEEN  620
#define T_STRIPE 250            /* the scanlines come down, after the turn */
/* from here nothing moves until the fade: the last letter (the +) is in */
#define T_STILL  (T_TEXT + (BOOT_TEXT_GLYPHS - 1) * T_LETTER + T_FADEL)
_Static_assert(T_STILL >= T_GLOW0 + T_GLOW && T_STILL >= T_SHEEN0 + T_SHEEN && T_STILL >= T_TURN + T_STRIPE,
               "something still moves after T_STILL");
_Static_assert(T_STILL < BOOT_MS - BOOT_FADE_MS, "the picture must be still before the fade");
#define GLOW_MAX 70             /* the glow at its height: 0.27 */

static int16_t was_x0[H], was_x1[H];            /* each row's moving polygons, this frame */
static int16_t old_x0[H], old_x1[H];            /* ... and last frame */
#define was_x0_prev(y) old_x0[y]
#define was_x1_prev(y) old_x1[y]
static int16_t glow_hw[H];                       /* each row's glow: half its width (0: none) */
static uint8_t glow_row[H];                      /* the glow each row was last drawn with */
static int16_t shade[H];                         /* the front face's fall-off, Q8 */
static int16_t front_y0, front_y1;               /* the rows the front face is on */
static int last_glow, frame_no;
static int last_t;
static bool started;

void boot_reset(void)
{
    started = false;
    text_last_t = -1;
}

/* the glow: sigma 54 px across, 40 px down, about the C */
#define GLOW_SX 54
#define GLOW_SY 40

/* the background from a to b on a row: the glow (gx[] is one value for 4
   pixels: it is smooth, and the dither does the rest) or black */
static void __attribute__((noinline)) background(uint16_t *row, int a, int b, int gyv, uint8_t const *br)
{
    if(b <= a) return;
    if(!gyv) { memset(row + a, 0, (b - a) * 2); return; }
    int x = a;
    for(; x < b && (x & 3); x++) row[x] = bglut[(gx[x] * gyv) >> 10][br[x & 3]];
    int d0 = br[0], d1 = br[1], d2 = br[2], d3 = br[3];
    for(; x + 4 <= b; x += 4) {
        uint16_t const *l = bglut[(gx[x] * gyv) >> 10];
        row[x] = l[d0]; row[x + 1] = l[d1]; row[x + 2] = l[d2]; row[x + 3] = l[d3];
    }
    for(; x < b; x++) row[x] = bglut[(gx[x] * gyv) >> 10][br[x & 3]];
}

/* a pixel with more than one thing in it: its 16 samples added up (a sub-row
   with one id in all 4 counts at once). pal_rb / pal_gw hold the background as
   (0, 256 << 16) and the front face as (0, 0): it is counted in nf */
static uint16_t __attribute__((noinline)) mixed(int x, int y, int gyv, int d)
{
    uint32_t rb = 0, gw = 0;
    int nf = 0;
    for(int j = 0; j < 4; j++) {
        uint32_t v = ((uint32_t const *)sb[j])[x];
        int id = v & 0xff;
        if(v == (uint32_t)id * 0x01010101u) {
            rb += pal_rb[id] << 2; gw += pal_gw[id] << 2; nf += (id == ID_FRONT) << 2;
            continue;
        }
        uint8_t const *s = &sb[j][x * 4];
        for(int k = 0; k < 4; k++) {
            id = s[k];
            rb += pal_rb[id]; gw += pal_gw[id]; nf += id == ID_FRONT;
        }
    }
    int gi = (gx[x] * gyv) >> 10;
    int w = gw >> 16;                      /* the background's share, x 256 */
    int R = (rb & 0xffff) + ((bg8[gi][0] * w) >> 8);
    int G = (gw & 0xffff) + ((bg8[gi][1] * w) >> 8);
    int B = (rb >> 16) + ((bg8[gi][2] * w) >> 8);
    if(nf) {
        int fr, fg, fb;
        front_at(x, y, nf, &fr, &fg, &fb);
        R += fr; G += fg; B += fb;
    }
    return out565(R, G, B, d);
}

/* the front face, all of it, from a to b: its colour, dithered, but for the
   sheen's band */
static void __attribute__((noinline)) front_run(uint16_t *row, int a, int b, int y)
{
    uint16_t const *f565 = frow565[y];
    int s0 = sheen_x0[y], s1 = sheen_x1[y];
    if(s1 <= a || s0 >= b) s0 = s1 = b;
    if(s0 < a) s0 = a;
    if(s1 > b) s1 = b;
    for(int x = a; x < s0; x++) row[x] = f565[x & 3];
    if(s1 > s0) {
        uint8_t const *br = bayer[y & 3];
        int fr = frow[y][0], fg = frow[y][1], fb = frow[y][2];
        int dr = 255 - fr, dg = 255 - fg, db = 255 - fb;
        uint16_t const *k = &sheen_k[s0 - sheen_x0[y]];
        for(int x = s0; x < s1; x++, k++)
            row[x] = out565((fr + ((dr * *k) >> 8)) << 4, (fg + ((dg * *k) >> 9)) << 4, (fb + ((db * *k) >> 9)) << 4, br[x & 3]);
    }
    for(int x = s1; x < b; x++) row[x] = f565[x & 3];
}

/* a row's pixels from x0 to x1, from its samples: most hold one thing only */
static void __attribute__((noinline)) resolve_px(uint16_t *row, int x0, int x1, int y, int gyv)
{
    uint8_t const *br = bayer[y & 3];
    uint32_t const *w0 = (uint32_t const *)sb[0], *w1 = (uint32_t const *)sb[1];
    uint32_t const *w2 = (uint32_t const *)sb[2], *w3 = (uint32_t const *)sb[3];
    int x = x0;
    while(x < x1) {
        uint32_t a = w0[x];
        if(!(a | w1[x] | w2[x] | w3[x])) {
            /* a run of background */
            int s = x;
            for(x++; x < x1 && !(w0[x] | w1[x] | w2[x] | w3[x]); x++) {}
            background(row, s, x, gyv, br);
            continue;
        }
        if(a == w1[x] && a == w2[x] && a == w3[x]) {
            int id = a & 0xff;
            if(a == (uint32_t)id * 0x01010101u && id != ID_FRONT) {
                int w = pal_gw[id] >> 16;
                if(!w) { row[x] = pal565[id][br[x & 3]]; x++; continue; }
                int gi = (gx[x] * gyv) >> 10;
                row[x] = out565(((pal_rb[id] & 0xffff) + ((bg8[gi][0] * w) >> 8)) << 4,
                                ((pal_gw[id] & 0xffff) + ((bg8[gi][1] * w) >> 8)) << 4,
                                ((pal_rb[id] >> 16) + ((bg8[gi][2] * w) >> 8)) << 4, br[x & 3]);
                x++;
                continue;
            }
        }
        row[x] = mixed(x, y, gyv, br[x & 3]);
        x++;
    }
}

/* the row from x0 to x1: the front face's inside at once, the rest by pixel */
static void resolve(uint16_t *row, int x0, int x1, int y, int gyv)
{
    for(int i = 0; i < nfin; i += 2) {
        int a = fin[i] < x0 ? x0 : fin[i], b = fin[i + 1] > x1 ? x1 : fin[i + 1];
        if(b <= a) continue;
        resolve_px(row, x0, a, y, gyv);
        front_run(row, a, b, y);
        x0 = b;
    }
    resolve_px(row, x0, x1, y, gyv);
}

int boot_frame(int t, int rect[4])
{
    if(t < 0) t = 0;
    rect[0] = rect[1] = 0; rect[2] = rect[3] = -1;
    bool first = !started;
    if(first) {
        started = true;
        memset(gint_vram, 0, W * H * 2);
        last_glow = -1;
        frame_no = 0;
        for(int x = 0; x < W; x++) {
            /* one value for 4 pixels (background() draws them together) */
            int d = ((x & ~3) | 2) - MARK_CX; if(d < 0) d = -d;
            int i = d * 64 / GLOW_SX;
            gx[x] = i > 256 ? 0 : boot_gauss[i];
        }
        for(int y = 0; y < H; y++) {
            int d = y - MARK_CY; if(d < 0) d = -d;
            int i = d * 64 / GLOW_SY;
            gy[y] = i > 256 ? 0 : boot_gauss[i];
            int hw = 0;             /* how far the glow reaches on this row */
            if(gy[y]) while(MARK_CX + hw < W && (gx[MARK_CX + hw] || gx[MARK_CX - hw])) hw++;
            glow_hw[y] = hw;
            glow_row[y] = 0;
            was_x0[y] = old_x0[y] = W; was_x1[y] = old_x1[y] = 0;
            /* the front face: 6% lighter at the top of the C, 8% darker at its foot */
            int s = 256 + ((MARK_CY - y) * 22) / 43;
            shade[y] = s < 200 ? 200 : s > 300 ? 300 : s;
        }
    }
    else if(t >= T_STILL && last_t >= T_STILL && last_glow == GLOW_MAX) {
        bool done = true;
        for(int y = 0; y < H && done; y++) done = !gy[y] || glow_row[y] == GLOW_MAX;
        if(done) { last_t = t; return 0; }   /* nothing moves: nothing to draw */
    }
    last_t = t;
    frame_no++;

    ne = nei = np = nbig = 0;
    nid = ID_PAL;
    pal_rb[ID_BG] = 0; pal_gw[ID_BG] = 256u << 16;
    pal_rb[ID_FRONT] = 0; pal_gw[ID_FRONT] = 0;
    build_mark(t);
    build_text(t);
    text_last_t = t;

    /* light, glow, scanlines for this moment */
    glow_amp = (smooth(prog(t, T_GLOW0, T_GLOW)) * GLOW_MAX) >> 16;
    int su = prog(t, T_SHEEN0, T_SHEEN);
    sheen_amp = su > 0 && su < 65536 ? (isin(su >> 1) * 150) >> 15 : 0;   /* rises and falls */
    sheen_pos = lerp((MARK_CX - 90) * 64 + MARK_CY * 21, (MARK_CX + 110) * 64 + MARK_CY * 21, su);
    for(int o = 0; o < 50; o++) {
        /* the band's lift at o px from its left end (|v| < 24 px; rounded) */
        int v = o * 64 - 24 * 64 - 32;
        if(v < 0) v = -v;
        int k = v >= 24 * 64 ? 0 : 24 * 64 - v;
        k = (k * k) >> 13;
        sheen_k[o] = (k * sheen_amp) >> 8;
    }
    int st = prog(t, T_TURN, T_STRIPE);
    stripe_amp = (smooth(st) * 200) >> 16;
    stripe_y = MARK_CY - 50 + (int)(((int64_t)ease(st) * 110) >> 16);
    front_y0 = H; front_y1 = 0;
    for(int i = 0; i < np; i++)
        if(P[i].id == ID_FRONT) { front_y0 = P[i].py0 < 0 ? 0 : P[i].py0; front_y1 = P[i].py1 > H ? H : P[i].py1; }
    for(int y = front_y0; y < front_y1; y++) {
        /* the scanlines: 2 rows in 6, aligned on the C */
        int s = shade[y];
        if(stripe_amp && y < stripe_y && (y - MARK_CY + 300) % 6 >= 4) s = (s * (256 - stripe_amp)) >> 8;
        int r = (front_r * s) >> 8, g = (front_g * s) >> 8, b = (front_b * s) >> 8;
        frow[y][0] = r > 255 ? 255 : r; frow[y][1] = g > 255 ? 255 : g; frow[y][2] = b > 255 ? 255 : b;
        for(int k = 0; k < 4; k++) frow565[y][k] = out565(frow[y][0] << 4, frow[y][1] << 4, frow[y][2] << 4, bayer[y & 3][k]);
        /* the sheen's band on this row: |x * 64 + y * 21 - pos| < 24 px */
        if(sheen_amp) {
            sheen_x0[y] = (sheen_pos - y * 21 - 24 * 64) >> 6;
            sheen_x1[y] = sheen_x0[y] + 49;
        }
        else sheen_x0[y] = sheen_x1[y] = 0;
    }
    if(glow_amp != last_glow) {
        last_glow = glow_amp;
        for(int i = 0; i < 64; i++) {
            int v = i * glow_amp;                /* x 63 x 256 */
            int r = RED_R * v / (63 * 256), g = RED_G * v / (63 * 256), b = RED_B * v / (63 * 256);
            bg8[i][0] = r; bg8[i][1] = g; bg8[i][2] = b;
            for(int d = 0; d < 16; d++) bglut[i][d] = out565(r * 16, g * 16, b * 16, d);
        }
    }

    /* each row: where the polygons are now or were; the whole glow on a
       quarter of the rows a frame while it comes up (it moves by less than a
       step a frame: four frames late is not to be seen) */
    int y0 = H, y1 = 0;
    for(int i = 0; i < np; i++) {
        if(P[i].py0 < y0) y0 = P[i].py0;
        if(P[i].py1 > y1) y1 = P[i].py1;
    }
    memcpy(old_x0, was_x0, sizeof old_x0);
    memcpy(old_x1, was_x1, sizeof old_x1);
    int ry0 = H, ry1 = 0, rx0 = W, rx1 = 0;     /* what was drawn, for the display */
    for(int y = 0; y < H; y++) {
        uint16_t *row = gint_vram + y * W;
        uint8_t const *br = bayer[y & 3];
        int gyv = glow_amp ? gy[y] : 0;
        bool glow_due = gyv && glow_row[y] != glow_amp && (((y + frame_no) & 3) == 0 || first);
        /* the polygons on this row and their extent; one that is still (a
           letter in place) only when the glow is drawn under it */
        bool any_still = false;
        int cx0 = W, cx1 = 0;
        if(y >= y0 && y < y1)
            for(int i = 0; i < np; i++)
                if(y >= P[i].py0 && y < P[i].py1) {
                    if(P[i].still && !glow_due && !first) { any_still = true; continue; }
                    if(P[i].px0 < cx0) cx0 = P[i].px0;
                    if(P[i].px1 > cx1) cx1 = P[i].px1;
                }
        /* what the next frame must clean up: what moves on this row now */
        was_x0[y] = cx1 > cx0 ? cx0 : W; was_x1[y] = cx1 > cx0 ? cx1 : 0;
        int dx0 = cx0 < was_x0_prev(y) ? cx0 : was_x0_prev(y), dx1 = cx1 > was_x1_prev(y) ? cx1 : was_x1_prev(y);
        if(glow_due) {
            int g0 = MARK_CX - glow_hw[y], g1 = MARK_CX + glow_hw[y] + 1;
            if(g0 < dx0) dx0 = g0 < 0 ? 0 : g0;
            if(g1 > dx1) dx1 = g1 > W ? W : g1;
            glow_row[y] = glow_amp;
        }
        /* a still letter in the stretch being drawn is drawn too */
        for(int pass = 0; any_still && pass < 2; pass++)
            for(int i = 0; i < np; i++)
                if(P[i].still && y >= P[i].py0 && y < P[i].py1 && P[i].px1 > dx0 && P[i].px0 < dx1) {
                    if(P[i].px0 < cx0) cx0 = P[i].px0;
                    if(P[i].px1 > cx1) cx1 = P[i].px1;
                    if(cx0 < dx0) dx0 = cx0;
                    if(cx1 > dx1) dx1 = cx1;
                }
        if(cx0 < 0) cx0 = 0;
        if(cx1 > W) cx1 = W;
        if(dx0 < 0) dx0 = 0;
        if(dx1 > W) dx1 = W;
        if(first) { dx0 = 0; dx1 = W; }
        if(dx1 <= dx0) continue;
        if(y < ry0) ry0 = y;
        ry1 = y + 1;
        if(dx0 < rx0) rx0 = dx0;
        if(dx1 > rx1) rx1 = dx1;
        if(cx1 <= cx0) { background(row, dx0, dx1, gyv, br); continue; }

        for(int j = 0; j < 4; j++) fill(&sb[j][cx0 * 4], ID_BG, (cx1 - cx0) * 4);
        nfin = 0;
        int ax0 = W, ax1 = 0;               /* what is drawn over the front face */
        bool past = false;
        for(int i = 0; i < np; i++) {
            poly_t *p = &P[order[i]];
            if(y >= p->py0 && y < p->py1) {
                fill_row(p, y);
                if(past) { if(p->px0 < ax0) ax0 = p->px0; if(p->px1 > ax1) ax1 = p->px1; }
            }
            if(p->id == ID_FRONT) past = true;
        }
        if(ax1 > ax0 && nfin) {
            /* keep the inside only where nothing is drawn over it */
            int16_t o[8];
            int no = 0;
            for(int i = 0; i < nfin; i += 2) {
                if(fin[i] < ax0 && no < 8) { o[no++] = fin[i]; o[no++] = fin[i + 1] < ax0 ? fin[i + 1] : ax0; }
                if(fin[i + 1] > ax1 && no < 8) { o[no++] = fin[i] > ax1 ? fin[i] : ax1; o[no++] = fin[i + 1]; }
            }
            memcpy(fin, o, no * sizeof *o);
            nfin = no;
        }
        background(row, dx0, cx0, gyv, br);
        background(row, cx1, dx1, gyv, br);
        resolve(row, cx0, cx1, y, gyv);
    }
    if(ry1 <= ry0) return 0;
    rect[0] = rx0; rect[1] = ry0; rect[2] = rx1 - 1; rect[3] = ry1 - 1;
    return 1;
}

/* The cross-fade into the next screen (next(dst, y) gives its row y; NULL:
   black), in place: called with the share of it growing to 256. VRAM holds
   the last frame, and each step takes it the rest of the way in proportion,
   so the steps need not be even. */
void boot_fade(int share, int prev, boot_row_fn next)
{
    static uint16_t nrow[W];
    if(share <= prev) return;
    /* of what is left: (share - prev) / (256 - prev), in 32nds */
    int a = share >= 256 ? 32 : ((share - prev) * 32 + (256 - prev) / 2) / (256 - prev);
    if(a > 32) a = 32;
    if(!next) memset(nrow, 0, sizeof nrow);
    for(int y = 0; y < H; y++) {
        uint16_t *v = gint_vram + y * W;
        if(next) next(nrow, y);
        for(int x = 0; x < W; x++) {
            uint32_t c1 = v[x], c2 = nrow[x];
            if(c1 == c2) continue;
            if(a == 32) { v[x] = c2; continue; }
            c1 = (c1 | c1 << 16) & 0x07e0f81fu;
            c2 = (c2 | c2 << 16) & 0x07e0f81fu;
            uint32_t c = (c1 + (((c2 - c1) * a) >> 5)) & 0x07e0f81fu;
            v[x] = (uint16_t)(c | c >> 16);
        }
    }
}

/* ---- BOOT2: the power-off (boot.h) */
static boot_row_fn off_screen;
static int off_a;               /* the cross-fade: the mark's share, in 32nds */
static bool off_full;           /* the first frame drawn into gint_vram goes out whole */
static int off_prev;            /* the fade to black: its share at the last frame */

void boot_off_start(boot_row_fn screen)
{
    int r[4];
    off_screen = screen;
    off_a = 0;
    off_full = false;
    off_prev = 0;
    boot_reset();
    boot_frame(T_STILL, r);     /* the first frame: the whole picture, at rest */
}

void boot_off_row(uint16_t *dst, int y)
{
    uint16_t const *m = gint_vram + y * W;
    if(!off_screen) { memcpy(dst, m, W * sizeof *dst); return; }
    off_screen(dst, y);
    uint32_t a = (uint32_t)off_a;
    if(a == 0) return;
    for(int x = 0; x < W; x++) {
        uint32_t c1 = dst[x], c2 = m[x];
        if(c1 == c2) continue;
        if(a >= 32) { dst[x] = (uint16_t)c2; continue; }
        c1 = (c1 | c1 << 16) & 0x07e0f81fu;
        c2 = (c2 | c2 << 16) & 0x07e0f81fu;
        uint32_t c = (c1 + (((c2 - c1) * a) >> 5)) & 0x07e0f81fu;
        dst[x] = (uint16_t)(c | c >> 16);
    }
}

int boot_off_frame(int ms, int rect[4])
{
    if(ms < 0) ms = 0;
    if(ms > BOFF_MS) ms = BOFF_MS;
    rect[0] = rect[1] = 0; rect[2] = W - 1; rect[3] = H - 1;
    if(ms < BOFF_FADE_MS && off_screen) {
        off_a = (smooth(prog(ms, 0, BOFF_FADE_MS)) * 32 + 32768) >> 16;
        return 2;
    }
    int u = ms - BOFF_FADE_MS, f;
    if(u < 0) u = 0;
    if(u < BOFF_TURN_MS) {
        /* the boot from its still picture back to 0 */
        int t = T_STILL - (int)((int64_t)T_STILL * u / BOFF_TURN_MS);
        f = boot_frame(t, rect);
    }
    else {
        int share = (u - BOFF_TURN_MS) * 256 / BOFF_BLACK_MS;
        if(share > 256) share = 256;
        if(off_prev == 0) {     /* the last of the turn first: the C edge-on */
            int r[4];
            boot_frame(0, r);
        }
        if(share <= off_prev && off_prev) { rect[2] = rect[3] = -1; f = 0; }
        else {
            if(share == 0) share = 1;
            boot_fade(share, off_prev, NULL);
            off_prev = share;
            rect[0] = rect[1] = 0; rect[2] = W - 1; rect[3] = H - 1;
            f = 1;
        }
    }
    if(!off_full) {             /* the panel shows the cross-fade: send all of it */
        off_full = true;
        rect[0] = rect[1] = 0; rect[2] = W - 1; rect[3] = H - 1;
        return 1;
    }
    return f;
}

/* ---- playing it (BOOT_NO_PLAY: the renderer alone, for the test harnesses) */
#if defined(BOOT_NO_PLAY)
#elif defined(M2_HOST)
/* the simulator (sim.c): no clock to wait on, the keys are a script. The
   frames go every 16 ms of its own time (sim time does not move: what comes
   after is timed as before); a key next in the script skips it, and is left
   there for the screen after (as boot_play hands it on) */
bool sim_boot_key_next(void);
void sim_boot_shot(int t);
bool sim_off_key_next(void);
void sim_frame(char const *what, uint16_t const *fb);
int boot_play(boot_row_fn next)
{
    bool log = getenv("SIM_BOOTLOG") != NULL;
    int r[4], prev = 0;
    boot_reset();
    for(int t = 0; ; t += 16) {
        if(sim_boot_key_next()) {
            if(log) fprintf(stderr, "BOOT skipped at %d ms\n", t);
            return -1;
        }
        if(t < BOOT_MS - BOOT_FADE_MS) boot_frame(t, r);
        else {
            if(prev == 0) while(boot_frame(BOOT_MS - BOOT_FADE_MS, r)) {}
            int share = (t - (BOOT_MS - BOOT_FADE_MS)) * 256 / BOOT_FADE_MS;
            if(share > 256) share = 256;
            boot_fade(share, prev, next);
            prev = share;
        }
        sim_frame(prev ? "boot-fade" : "boot", gint_vram);     /* BOOT2: SIM_FRAMELOG */
        sim_boot_shot(t);
        if(prev >= 256) break;
    }
    if(log) fprintf(stderr, "BOOT played\n");
    return -1;
}

/* BOOT2: the power-off here: a frame every 16 ms (sim time does not move, as
   for the boot). cancel: a key written "!KEY" next in the script (one pressed
   while it plays) ends it and stays there for the screen after; a key without
   "!" comes after it (and after the off). Every frame goes to SIM_FRAMELOG. */
int boot_off_play(boot_row_fn screen, bool cancel)
{
    bool log = getenv("SIM_BOOTLOG") != NULL;
    static uint16_t panel[W * H];
    int r[4];
    boot_off_start(screen);
    for(int t = 0; ; t += 16) {
        if(t > BOFF_MS) t = BOFF_MS;
        if(cancel && sim_off_key_next()) {
            if(log) fprintf(stderr, "OFF cancelled at %d ms\n", t);
            return -2;
        }
        int f = boot_off_frame(t, r);
        if(f == 2) {
            for(int y = 0; y < H; y++) boot_off_row(panel + y * W, y);
            sim_frame("off-fade", panel);
        }
        else {
            /* the panel: what was there, with the box that changed */
            if(f == 1)
                for(int y = r[1]; y <= r[3]; y++)
                    memcpy(panel + y * W + r[0], gint_vram + y * W + r[0], (r[2] - r[0] + 1) * 2);
            sim_frame(t >= BOFF_FADE_MS + BOFF_TURN_MS ? "off-black" : "off", panel);
        }
        if(t >= BOFF_MS) break;
    }
    if(log) fprintf(stderr, "OFF played\n");
    return -1;
}
#else
#include <gint/drivers/r61524.h>
void __real_dupdate(void);
void __real_cg_update_rect(int x0, int y0, int x1, int y1);

/* what changed, to the display, in the brand's colours (past the theme's
   wrap): a wide box by DMA, whole rows (4 at a time), a narrow one by CPU */
static void show(int const r[4])
{
    if(r[2] - r[0] < 160) { __real_cg_update_rect(r[0], r[1], r[2], r[3]); return; }
    int y0 = r[1] & ~3, y1 = (r[3] | 3) + 1;
    if(y1 > H) y1 = H;
    r61524_display(gint_vram, y0, y1 - y0, R61524_DMA_WAIT);
}

int boot_play(boot_row_fn next)
{
    int r[4], prev = 0, last = -1;
    boot_reset();
    keys_update();                      /* what is held now (ON) is not a key */
    uint32_t t0 = cg_ms();
    while(1) {
        keys_update();
        int k = key_any_pressed();
        if(k >= 0) return k == K_ON ? -1 : k;
        int t = (int)(cg_ms() - t0);
        if(t == last) { cg_idle(); continue; }      /* the clock's tick: at most one frame each */
        last = t;
        if(t < BOOT_MS - BOOT_FADE_MS) {
            if(boot_frame(t, r)) show(r);
            continue;
        }
        if(prev == 0) while(boot_frame(BOOT_MS - BOOT_FADE_MS, r)) show(r);
        int share = (t - (BOOT_MS - BOOT_FADE_MS)) * 256 / BOOT_FADE_MS;
        if(share > 256) share = 256;
        boot_fade(share, prev, next);
        prev = share;
        __real_dupdate();
        if(prev >= 256) return -1;
    }
}

/* BOOT2: the power-off. The mark at rest is drawn first (about 20 ms, the
   screen still showing), then the clock starts. The cross-fade goes out row
   by row (theme.c's strips, past the theme), the rest as the boot's frames. */
void theme_send_rows(void (*row)(uint16_t *dst, int y));
int boot_off_play(boot_row_fn screen, bool cancel)
{
    int r[4], last = -1;
    boot_off_start(screen);
    keys_update();                      /* what is held now (AC) is not a key */
    uint32_t t0 = cg_ms();
    while(1) {
        if(cancel) {
            keys_update();
            int k = key_any_pressed();
            if(k >= 0) return k == K_ON ? -2 : k;
        }
        int t = (int)(cg_ms() - t0);
        if(t == last) { cg_idle(); continue; }
        last = t;
        if(t > BOFF_MS) t = BOFF_MS;
        int f = boot_off_frame(t, r);
        if(f == 2) theme_send_rows(boot_off_row);
        else if(f == 1) show(r);
        if(t >= BOFF_MS) return -1;      /* (both senders wait for their transfer) */
    }
}
#endif
