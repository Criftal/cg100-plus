/* BOOT1/BOOT3: the mark at rest, and CG100+'s power-off.

   The mark (Sayer, 8 Dec: "a custom 3d cg100+ boot screen that looks super
   high quality and clean"): the C of the Casio Unlocked mark, a solid
   extruded in 3D, face-on, lit from the upper left, a soft red glow behind it,
   scanlines on its face; the wordmark "CG100+" (white, the + red) beside it.
   BOOT1 turned it in as a boot screen; BOOT3 (Sayer, 9 Dec: "remove our power
   on screen and only have a power off one") keeps only the picture at rest,
   which the power-off starts from. Drawn live, once, in fixed point (no float,
   no libm, no picture: the shapes are about 3 KB of edges in boot_geom.h,
   tools/mkboot.py):
   - the C: its outline (98 points) at the front and the back, a side wall per
     edge, projected in perspective (the walls the C's place off the middle
     shows). Walls turned away are dropped; the rest are drawn back to front;
   - anti-aliasing: 16 samples a pixel (4 sub-rows, 4 samples each, every
     sample at its own x: 16 levels on every edge). A row's polygons are
     filled into four byte-per-sample rows as ids (even-odd spans), then each
     pixel is resolved: one id (most pixels) is one colour, else the 16 are
     added up. Shared edges leave no seams, since every sample has one owner;
   - shading: Lambert from one light for the walls, the front face per row (a
     slight top-to-bottom fall-off and the scanlines), the glow a separable
     Gaussian;
   - output: an ordered 4x4 dither into RGB565, so the glow has no bands.
   The colours are the brand's (black, white, red #ff1a08) in every theme: the
   picture goes to the panel past the theme's palette.

   The power-off (BOOT3, below boot_still): that picture, held, then an old
   TV's switch-off in red. */
#include <stdint.h>
#include <string.h>
#include "os.h"
#include "boot.h"
#include "boot_geom.h"
#include <stdlib.h>
#ifdef M2_HOST
#include <stdio.h>
#endif

#define W DWIDTH
#define H DHEIGHT

/* ---- layout (panel pixels) */
#define MARK_CX   94            /* the C's centre at rest */
#define MARK_CY   112
#define DEPTH     760           /* extrusion, model units (the C is 2048 high) */
#define CAM_D     6400          /* camera to the C's centre at rest */
#define FOCAL     258           /* px: the C's front face ~86 px high at rest */
#define TEXT_X    162           /* wordmark's left end, px (C 104 px + 16 + text 192: centred) */
#define TEXT_BASE 125           /* and its baseline */

/* brand colours */
#define RED_R 255
#define RED_G 26
#define RED_B 8

/* ---- the frame's polygons */
typedef struct { int32_t x0, y0, h, slope; } edge_t;     /* y0 top, 1/64 px; h > 0; slope Q16 */
typedef struct {
    uint16_t e0, n;             /* edges eidx[e0 .. e0+n) */
    uint8_t id, big;            /* big: 1 + its active-edge list (A[]), 0 for a wall (4 edges) */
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

/* ---- the picture's state */
static int front_r, front_g, front_b;           /* the front face, lit */
static uint8_t gx[W], gy[H];                     /* the glow's two halves, Q8 */
static uint8_t frow[H][3];                       /* the front face's colour on each row (fall-off, scanlines) */
static uint16_t frow565[H][4];                   /* ... as pixels, per dither step of the row */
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

/* the C at rest: face-on (no yaw, no pitch: cos 32767, sin 0, Q15) */
static void build_mark(void)
{
    int const dist = CAM_D;
    int const cy = 32767, sy = 0, cp = 32767, sp = 0;

    for(int k = 0; k < BOOT_MARK_N; k++) {
        project(boot_mark[k][0], boot_mark[k][1], -DEPTH / 2, cy, sy, cp, sp, dist, &fx[k], &fy[k], &fz[k]);
        project(boot_mark[k][0], boot_mark[k][1], DEPTH / 2, cy, sy, cp, sp, dist, &bx[k], &by[k], &bz[k]);
    }
    /* the front face's normal (0,0,-1) (it faces us) */
    int nfx = -sy, nfy = (int)(((int64_t)cy * sp) >> 15), nfz = -(int)(((int64_t)cy * cp) >> 15);

    /* edges: front ring, back ring, front-to-back joins */
    static int16_t fe[BOOT_MARK_N], be[BOOT_MARK_N], ce[BOOT_MARK_N];
    for(int k = 0; k < BOOT_MARK_N; k++) {
        int j = k + 1 < BOOT_MARK_N ? k + 1 : 0;
        fe[k] = add_edge(fx[k], fy[k], fx[j], fy[j]);
        be[k] = add_edge(bx[k], by[k], bx[j], by[j]);
        ce[k] = add_edge(fx[k], fy[k], bx[k], by[k]);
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
    /* walls: far first (insertion sort of the order) */
    for(int i = w0 + 1; i < np; i++) {
        uint8_t v = order[i];
        int j = i - 1;
        while(j >= w0 && P[order[j]].key < P[v].key) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
    poly_t *p = poly_begin(ID_FRONT, true);
    for(int k = 0; k < BOOT_MARK_N; k++) { poly_edge(p, fe[k]); poly_pt(p, fx[k], fy[k]); }
    poly_end(p);
    int l = lit(nfx >> 1, nfy >> 1, nfz >> 1);
    front_r = RED_R * l >> 8; front_g = RED_G * l >> 8; front_b = RED_B * l >> 8;
    if(front_r > 255) front_r = 255;
}

/* the wordmark: white, the + red */
static void build_text(void)
{
    int const dy = 0;
    for(int g = 0; g < BOOT_TEXT_GLYPHS; g++) {
        bool plus = g == BOOT_TEXT_GLYPHS - 1;
        poly_t *p = poly_begin(plus ? new_id(RED_R, RED_G, RED_B, 256) : new_id(255, 255, 255, 256), true);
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


/* the front face on row y: 8-bit channels, times n samples */
static inline void front_at(int y, int n, int *r, int *g, int *b)
{
    *r = frow[y][0] * n; *g = frow[y][1] * n; *b = frow[y][2] * n;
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
        front_at(y, nf, &fr, &fg, &fb);
        R += fr; G += fg; B += fb;
    }
    return out565(R, G, B, d);
}

/* the front face, all of it, from a to b: its colour, dithered */
static void __attribute__((noinline)) front_run(uint16_t *row, int a, int b, int y)
{
    uint16_t const *f565 = frow565[y];
    for(int x = a; x < b; x++) row[x] = f565[x & 3];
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


/* ---- the picture at rest */
static int mark_box[2][4];      /* the C's and the wordmark's boxes, x0 y0 x1 y1 (ends excluded) */
#define GLOW_AMP   70           /* the glow at the C: 0.27 */
#define STRIPE_AMP 200          /* the scanlines: 2 rows in 6 darker by this (Q8) ... */
#define STRIPE_Y   (MARK_CY + 60)   /* ... above this row */

void boot_still(void)
{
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
    }
    ne = nei = np = nbig = 0;
    nid = ID_PAL;
    pal_rb[ID_BG] = 0; pal_gw[ID_BG] = 256u << 16;
    pal_rb[ID_FRONT] = 0; pal_gw[ID_FRONT] = 0;
    build_mark();
    int nmark = np;
    build_text();
    /* the boxes the C and the wordmark are in (BOOT3: outside them the
       picture is the glow alone) */
    for(int b = 0; b < 2; b++) {
        int *r = mark_box[b];
        r[0] = W; r[1] = H; r[2] = 0; r[3] = 0;
        for(int i = b ? nmark : 0; i < (b ? np : nmark); i++) {
            if(P[i].px0 < r[0]) r[0] = P[i].px0;
            if(P[i].py0 < r[1]) r[1] = P[i].py0;
            if(P[i].px1 > r[2]) r[2] = P[i].px1;
            if(P[i].py1 > r[3]) r[3] = P[i].py1;
        }
        if(r[0] < 0) r[0] = 0;
        if(r[1] < 0) r[1] = 0;
        if(r[2] > W) r[2] = W;
        if(r[3] > H) r[3] = H;
    }

    int front_y0 = H, front_y1 = 0;
    for(int i = 0; i < np; i++)
        if(P[i].id == ID_FRONT) { front_y0 = P[i].py0 < 0 ? 0 : P[i].py0; front_y1 = P[i].py1 > H ? H : P[i].py1; }
    for(int y = front_y0; y < front_y1; y++) {
        /* 6% lighter at the top of the C, 8% darker at its foot; the
           scanlines: 2 rows in 6, aligned on the C */
        int s = 256 + ((MARK_CY - y) * 22) / 43;
        s = s < 200 ? 200 : s > 300 ? 300 : s;
        if(y < STRIPE_Y && (y - MARK_CY + 300) % 6 >= 4) s = (s * (256 - STRIPE_AMP)) >> 8;
        int r = (front_r * s) >> 8, g = (front_g * s) >> 8, b = (front_b * s) >> 8;
        frow[y][0] = r > 255 ? 255 : r; frow[y][1] = g > 255 ? 255 : g; frow[y][2] = b > 255 ? 255 : b;
        for(int k = 0; k < 4; k++) frow565[y][k] = out565(frow[y][0] << 4, frow[y][1] << 4, frow[y][2] << 4, bayer[y & 3][k]);
    }
    for(int i = 0; i < 64; i++) {
        int v = i * GLOW_AMP;                    /* x 63 x 256 */
        int r = RED_R * v / (63 * 256), g = RED_G * v / (63 * 256), b = RED_B * v / (63 * 256);
        bg8[i][0] = r; bg8[i][1] = g; bg8[i][2] = b;
        for(int d = 0; d < 16; d++) bglut[i][d] = out565(r * 16, g * 16, b * 16, d);
    }

    int y0 = H, y1 = 0;
    for(int i = 0; i < np; i++) {
        if(P[i].py0 < y0) y0 = P[i].py0;
        if(P[i].py1 > y1) y1 = P[i].py1;
    }
    for(int y = 0; y < H; y++) {
        uint16_t *row = gint_vram + y * W;
        uint8_t const *br = bayer[y & 3];
        int gyv = gy[y];
        /* the polygons on this row and their extent */
        int cx0 = W, cx1 = 0;
        if(y >= y0 && y < y1)
            for(int i = 0; i < np; i++)
                if(y >= P[i].py0 && y < P[i].py1) {
                    if(P[i].px0 < cx0) cx0 = P[i].px0;
                    if(P[i].px1 > cx1) cx1 = P[i].px1;
                }
        if(cx0 < 0) cx0 = 0;
        if(cx1 > W) cx1 = W;
        if(cx1 <= cx0) { background(row, 0, W, gyv, br); continue; }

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
        background(row, 0, cx0, gyv, br);
        background(row, cx1, W, gyv, br);
        resolve(row, cx0, cx1, y, gyv);
    }
}

/* ==== BOOT3: the power-off (Sayer, 9 Dec: "our power off screen js be the
   still image, and then a crt close, like the power off on old tvs, but red";
   "people are gonna be seeing this every day")

   The screen cuts to the mark at rest (boot_still), held; then an old TV's
   switch-off in red:
   - the squash: the picture closes to a line about the middle row, fast and
     faster (the field's collapse). Each row of it is its rows of the picture
     added up (area-weighted: no row is skipped, so the scanlines never beat),
     so it gets brighter as it narrows, and redder (green and blue fall away,
     red that overflows turns white-hot). Black stays black. In its last rows
     the beam itself comes in: a hot line the width of the panel;
   - a beat on the line;
   - the line shrinks to the middle, faster and faster, its core thickening
     into a dot at the very end;
   - the dot lingers, then fades with its glow, and the panel is black, every
     pixel.
   The beam is a capsule: a segment (half length hl) about the panel's middle,
   with a hot core (radius rc, red-white), a red rim, and a red glow (two
   Gaussians, by distance squared: tables). The line is a long capsule, the
   dot one of length 0, so one becomes the other with nothing jumping.
   Light is added in 16 x 8-bit per channel and dithered (4x4 ordered) into
   RGB565: the glow has no bands.

   Cheap enough for every frame (62.5 a second on the calculator): outside the
   C's and the wordmark's boxes the picture is its glow alone, a separable
   Gaussian (boot_still's gx x gy): a row of the squash is then gx times its
   rows' gy added up, one table look-up a pixel (glut: the glow's light to a
   pixel, per dither step). Only inside the boxes are the picture's own
   pixels added up (kept in markpx: the still itself is drawn over by the
   player's second buffer). Each frame draws only the rows lit now or lit in
   the frame before (those go black), and says which: the player sends just
   those, in one transfer. */
#define CX (W / 2)              /* the line and the dot: the panel's middle */
#define CY (H / 2)
#define T_SQUASH OFF_HOLD_MS
#define T_BEAT   (T_SQUASH + OFF_SQUASH_MS)
#define T_SHRINK (T_BEAT + OFF_BEAT_MS)
#define T_DOT    (T_SHRINK + OFF_SHRINK_MS)
#define DOT_HOLD 60             /* the dot at full, before it fades */

/* the look */
#define LINE_HH  256            /* the squash ends at this half height, Q8 px (2 rows) */
#define BEAM_HH  (24 * 256)     /* the beam comes in from this half height down */
#define GAIN     200            /* brighter as it narrows: 1 + (rows per row - 1) x this, Q8 */
#define REDDEN_G 225            /* green and blue fall away (Q8, at the end of the squash) */
#define REDDEN_B 240
#define SPILL    110            /* red past full turns white by this (Q8) */
#define HL0      ((W / 2 + 12) * 16)    /* the line's half length, Q4 px: its glow ends off the panel */
#define LINE_R   16             /* the hot core's radius, Q4 px: on the line (rows 111, 112) ... */
#define DOT_R    36             /* ... and as a dot (2.25 px) ... */
#define END_R    18             /* ... as it goes out */
#define RIM_W    16             /* the red rim outside the core, Q4 px */
#define G1_LINE  170            /* the glow (sigma 4.5 px): on the line ... */
#define G1_DOT   230            /* ... at the dot */
#define G2_DOT   80             /* the halo (sigma 14 px), at the dot only */
static uint8_t const HOT[3] = { 255, 232, 218 };    /* red-white */
static uint8_t const RIM[3] = { 255, 44, 24 };
static uint8_t const GLOW[3] = { 255, 22, 6 };

/* the beam's tables: the glows by distance squared (Q2 px^2), the root (Q4
   px) of i / 16 px^2 for the core */
#define G1_REACH 11             /* px: past this the glows are 0 (boot_gauss: 2.45 sigma) */
#define G2_REACH 34
#define G1_N (G1_REACH * G1_REACH * 4 + 1)
#define G2_N (G2_REACH * G2_REACH * 4 + 1)
#define CORE_N (7 * 7 * 16)     /* up to 7 px */

/* the squash's picture: the boxes' pixels (the C's, then the wordmark's),
   each as R | G << 11 | B << 22 (so that two rows' worth add up in one
   word), and on each of their rows where they are more than the glow; the
   glow's light (8-bit red, 0..GLUT_N-1) as a pixel per dither step (its red
   past full turning white) */
#define MARK_PX 16384
#define GLUT_N  512
static int box[2][4], box_at[2];
static int glow_x1;             /* the glow's columns: [0, glow_x1) */

static uint16_t const *off_src;  /* the still (for the first frame) */
static int lit0, lit1;           /* the rows that may be lit on the panel now [lit0, lit1) */
static bool off_shown;           /* the first frame (the still, whole) has gone out */

/* the tables and rows above, 87 KB: only while it plays (off_begin to
   off_end), not standing in RAM */
typedef struct {
    uint32_t markpx[MARK_PX];
    uint16_t glut[4][GLUT_N][4];        /* [row & 3][light][column & 3] */
    uint16_t mspan[2][H][2];
    int32_t lr[W], lg[W], lb[W];        /* a row's light, 16 x 8-bit per channel */
    uint32_t acc[W], trb[W], tg[W];     /* a box's sums: packed (32 rows' shares at most), then red | blue << 16 and green */
    uint8_t glow1[G1_N], glow2[G2_N], sq4[CORE_N];
} crt_t;
static crt_t *crt;
#define markpx (crt->markpx)
#define glut   (crt->glut)
#define mspan  (crt->mspan)
#define lr     (crt->lr)
#define lg     (crt->lg)
#define lb     (crt->lb)
#define acc    (crt->acc)
#define trb    (crt->trb)
#define tg     (crt->tg)
#define glow1  (crt->glow1)
#define glow2  (crt->glow2)
#define sq4    (crt->sq4)

static int isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while(b > v) b >>= 2;
    while(b) {
        if(v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return (int)r;
}

/* Q16 */
static int smooth16(int u) { return (int)(((int64_t)u * u >> 16) * (3 * 65536 - 2 * u) >> 16); }
static int sq16(int u) { return (int)(((int64_t)u * u) >> 16); }
static int prog16(int t, int t0, int len)
{
    if(t <= t0) return 0;
    if(t >= t0 + len) return 65536;
    return (int)(((int64_t)(t - t0) << 16) / len);
}

/* light (16 x 8-bit) to a pixel: red past full turns white by spill */
static inline uint16_t emit(int R, int G, int B, int spill, int d)
{
    if(R > 4080 && spill) { int s = ((R - 4080) * spill) >> 8; G += s; B += (s * 3) >> 2; }
    return out565(R, G, B, d);
}

#if defined(M2_HOST) || defined(BOOT_NO_PLAY)
static void *crt_alloc(void) { return malloc(sizeof(crt_t)); }
static void crt_free(void *p) { free(p); }
#else
#include <gint/kmalloc.h>
/* from the loader's free RAM (_ld1) if it has room, else the default arena */
static void *crt_alloc(void)
{
    void *p = kmalloc_get_arena("_ld1") ? kmalloc(sizeof(crt_t), "_ld1") : NULL;
    return p ? p : kmalloc(sizeof(crt_t), NULL);
}
static void crt_free(void *p) { kfree(p); }
#endif

void off_end(void)
{
    if(crt) crt_free(crt);
    crt = NULL;
}

bool off_begin(uint16_t const *still)
{
    if(!crt) crt = crt_alloc();
    if(!crt) return false;
    off_src = still;
    off_shown = false;
    lit0 = 0; lit1 = H;
    /* the boxes' pixels (boot_still drew the still: its boxes and glow are
       this picture's) */
    int at = 0;
    for(int b = 0; b < 2; b++) {
        memcpy(box[b], mark_box[b], sizeof box[b]);
        int w = box[b][2] - box[b][0], h = box[b][3] - box[b][1];
        if(w <= 0 || h <= 0 || at + w * h > MARK_PX) { box[b][2] = box[b][0]; box[b][3] = box[b][1]; continue; }
        box_at[b] = at;
        for(int y = 0; y < h; y++) {
            int r = box[b][1] + y, m0 = w, m1 = 0;
            for(int x = 0; x < w; x++) {
                uint32_t c = still[r * W + box[b][0] + x];
                markpx[at + y * w + x] = (c >> 11) | (c & 0x7e0) << 6 | (c & 31) << 22;
                /* (the glow there is the glow's own: the rows' glow draws it) */
                if(c != bglut[(gx[box[b][0] + x] * gy[r]) >> 10][bayer[r & 3][(box[b][0] + x) & 3]]) {
                    if(x < m0) m0 = x;
                    m1 = x + 1;
                }
            }
            mspan[b][y][0] = box[b][0] + (m1 > m0 ? m0 : 0);
            mspan[b][y][1] = box[b][0] + (m1 > m0 ? m1 : 0);
        }
        at += w * h;
    }
    glow_x1 = W;
    while(glow_x1 > 0 && !gx[glow_x1 - 1]) glow_x1--;
    glow_x1 = (glow_x1 + 3) & ~3;       /* (gx is one value for 4 columns) */
    for(int p = 0; p < 4; p++)
        for(int i = 0; i < GLUT_N; i++)
            for(int j = 0; j < 4; j++)
                glut[p][i][j] = emit(i * 16, i * 16 * RED_G / RED_R, i * 16 * RED_B / RED_R, SPILL, bayer[p][j]);
    /* sigma 4.5 px and 14 px: boot_gauss's index is distance x 64 / sigma */
    for(int j = 0; j < G1_N; j++) { int i = isqrt((uint32_t)j << 8) * 4 / 9; glow1[j] = i > 256 ? 0 : boot_gauss[i]; }
    for(int j = 0; j < G2_N; j++) { int i = isqrt((uint32_t)j << 8) * 2 / 14; glow2[j] = i > 256 ? 0 : boot_gauss[i]; }
    for(int i = 0; i < CORE_N; i++) sq4[i] = isqrt((uint32_t)i << 4);
    return true;
}

typedef struct {
    int hh;                     /* the picture's half height, Q8 px (0: none) */
    int kq, g;                  /* its rows per row and its gain, Q8 */
    int mr, mg, mb, spill;      /* its sums to light (Q8), its spill */
    int hl, rc;                 /* the beam: half length, core radius (Q4 px) */
    int ci, g1, g2;             /* core, glow, halo (Q8; all 0: no beam) */
} look_t;

static void look_at(int ms, look_t *k)
{
    memset(k, 0, sizeof *k);
    if(ms >= OFF_MS) return;
    if(ms < T_BEAT) {
        int u = prog16(ms, T_SQUASH, OFF_SQUASH_MS);
        int hh = (int)(((int64_t)(H / 2 * 256) * (65536 - sq16(u))) >> 16);  /* faster and faster */
        if(hh < LINE_HH) hh = LINE_HH;
        k->hh = hh;
        int kq = (H * 256 * 128) / hh;
        int g = 256 + (((kq - 256) * GAIN) >> 8);
        int m = smooth16(u) >> 8;
        k->kq = kq; k->g = g;
        int64_t base = (int64_t)4080 * 256 * g;
        k->mr = (int)(base / (31 * 16 * (int64_t)kq));
        k->mg = (int)(base / (63 * 16 * (int64_t)kq) * (256 - ((REDDEN_G * m) >> 8)) >> 8);
        k->mb = (int)(base / (31 * 16 * (int64_t)kq) * (256 - ((REDDEN_B * m) >> 8)) >> 8);
        k->spill = (SPILL * m) >> 8;
        int b = prog16(BEAM_HH - hh, 0, BEAM_HH - LINE_HH);
        k->ci = smooth16(b) >> 8;
        k->hl = HL0;
        k->rc = LINE_R;
        k->g1 = (G1_LINE * k->ci) >> 8;
        return;
    }
    k->ci = 256;
    k->spill = SPILL;
    if(ms < T_SHRINK) {
        k->hl = HL0; k->rc = LINE_R; k->g1 = G1_LINE;
        return;
    }
    if(ms < T_DOT) {
        int u = prog16(ms, T_SHRINK, OFF_SHRINK_MS);
        int left = 65536 - sq16(u);                         /* faster and faster */
        k->hl = (int)(((int64_t)HL0 * left) >> 16);
        int c = 65536 - left;                               /* how far it has closed */
        int c2 = sq16(c), c4 = sq16(c2), c6 = (int)(((int64_t)c4 * c2) >> 16);
        k->rc = LINE_R + (((DOT_R - LINE_R) * c6) >> 16);   /* thicker only at the very end */
        k->g1 = G1_LINE + (((G1_DOT - G1_LINE) * c2) >> 16);
        k->g2 = (G2_DOT * (int)(((int64_t)c2 * c) >> 16)) >> 16;      /* the halo as it closes */
        return;
    }
    /* the dot: held, then out (the core first; the glow lingers) */
    int v = prog16(ms, T_DOT + DOT_HOLD, OFF_DOT_MS - DOT_HOLD);
    int a = 65536 - v, a2 = sq16(a);
    k->hl = 0;
    k->rc = DOT_R - (((DOT_R - END_R) * v) >> 16);
    k->ci = a2 >> 8;
    k->g1 = (G1_DOT * ((a2 + a) >> 1)) >> 16;
    k->g2 = (G2_DOT * a) >> 16;
    k->spill = (SPILL * a) >> 16;
}

static bool beam_on(look_t const *k) { return k->ci || k->g1 || k->g2; }

/* how far the beam's light reaches from its segment, Q4 px */
static int beam_reach(look_t const *k)
{
    int reach = (k->g2 ? G2_REACH : G1_REACH) * 16, cr = k->rc + RIM_W + 16;
    return cr > reach ? cr : reach;
}

/* the squash on output row y: false if it is black there. light: its light
   into lr/lg/lb over [*e0, *e1) (the beam is added after); else its pixels
   straight into o, all of the row */
__attribute__((optimize("O2")))
static bool squash_row(look_t const *k, int y, uint16_t *o, bool light, int *e0, int *e1)
{
    int top = CY * 256 - k->hh, bot = CY * 256 + k->hh;
    int v0 = y * 256 > top ? y * 256 : top, v1 = (y + 1) * 256 < bot ? (y + 1) * 256 : bot;
    if(v1 <= v0) return false;
    /* the rows of the picture under it, Q8, and their shares (Q4) */
    int64_t span = 2 * (int64_t)k->hh;
    int s0 = (int)(((int64_t)(v0 - top) * (H * 256)) / span), s1 = (int)(((int64_t)(v1 - top) * (H * 256)) / span);
    if(s1 > H * 256) s1 = H * 256;
    int r0 = s0 >> 8, r1 = (s1 - 1) >> 8;
    if(r1 - r0 > 255) r1 = r0 + 255;
    uint8_t w[256];
    int gs = 0;
    for(int r = r0; r <= r1; r++) {
        int lo = s0 > r * 256 ? s0 : r * 256, hi = s1 < (r + 1) * 256 ? s1 : (r + 1) * 256;
        w[r - r0] = (hi - lo + 8) >> 4;
        gs += w[r - r0] * gy[r];
    }
    /* the glow: gx times this (the light, 8-bit red, is gx x crow >> 16) */
    int crow = gs ? (int)(((int64_t)1142400 * k->g * gs) / ((int64_t)16128 * 16 * k->kq)) : 0;
    bool inb[2];
    int a = crow ? 0 : W, z = crow ? glow_x1 : 0;
    for(int b = 0; b < 2; b++) {
        inb[b] = r1 >= box[b][1] && r0 < box[b][3] && box[b][2] > box[b][0];
        if(inb[b]) { if(box[b][0] < a) a = box[b][0]; if(box[b][2] > z) z = box[b][2]; }
    }
    if(z <= a) return false;
    uint8_t const *br = bayer[y & 3];
    if(light) {
        *e0 = a; *e1 = z;
        for(int x = a; x < z; x++) {
            int i = (gx[x] * crow) >> 16;
            lr[x] = i << 4; lg[x] = (i * 16 * RED_G) / RED_R; lb[x] = (i * 16 * RED_B) / RED_R;
        }
    }
    else {
        /* 4 columns at a time (one gx; the 4 pixels of a row's dither) */
        a &= ~3;
        z = (z + 3) & ~3;
        memset(o, 0, a * 2);
        memset(o + z, 0, (W - z) * 2);
        uint16_t const (*g)[4] = glut[y & 3];
        int gz = crow ? (z < glow_x1 ? z : glow_x1) : a;
        for(int x = a; x < gz; x += 4) {
            int i = (gx[x] * crow) >> 16;
            uint32_t const *s = (uint32_t const *)g[i < GLUT_N ? i : GLUT_N - 1];
            uint32_t *d = (uint32_t *)(o + x);
            d[0] = s[0]; d[1] = s[1];
        }
        if(gz < z) memset(o + gz, 0, (z - gz) * 2);
    }
    /* the boxes: the picture's own pixels added up (and the glow's where a
       row of it is outside the box), over the glow; only the columns where
       it is more than the glow on one of the rows (the glow drew the rest) */
    for(int b = 0; b < 2; b++) {
        if(!inb[b]) continue;
        int x0 = box[b][0], bw = box[b][2] - x0, m0 = W, m1 = 0;
        for(int r = r0 > box[b][1] ? r0 : box[b][1]; r <= r1 && r < box[b][3]; r++) {
            uint16_t const *s = mspan[b][r - box[b][1]];
            if(!w[r - r0] || s[1] <= s[0]) continue;
            if(s[0] < m0) m0 = s[0];
            if(s[1] > m1) m1 = s[1];
        }
        if(m1 <= m0) continue;
        /* shares of 32 at most in the packed word, then into trb/tg */
        int cw = 0, nfl = 0;
        for(int x = m0; x < m1; x++) acc[x] = 0;
        for(int r = r0; r <= r1; r++) {
            uint32_t wr = w[r - r0];
            if(!wr) continue;
            if(cw + (int)wr > 32) {
                for(int x = m0; x < m1; x++) {
                    uint32_t c = acc[x];
                    uint32_t rb = (c & 2047) | (c >> 22) << 16, g = (c >> 11) & 2047;
                    if(nfl) { trb[x] += rb; tg[x] += g; } else { trb[x] = rb; tg[x] = g; }
                    acc[x] = 0;
                }
                nfl++; cw = 0;
            }
            cw += wr;
            if(r >= box[b][1] && r < box[b][3]) {
                uint32_t const *p = markpx + box_at[b] + (r - box[b][1]) * bw - x0;
                for(int x = m0; x < m1; x++) acc[x] += wr * p[x];
            }
            else if(gy[r]) {
                uint8_t const *d = bayer[r & 3];
                for(int x = m0; x < m1; x++) {
                    uint32_t c = bglut[(gx[x] * gy[r]) >> 10][d[x & 3]];
                    acc[x] += wr * ((c >> 11) | (c & 0x7e0) << 6 | (c & 31) << 22);
                }
            }
        }
        if(nfl) {
            for(int x = m0; x < m1; x++) {
                uint32_t c = acc[x];
                trb[x] += (c & 2047) | (c >> 22) << 16; tg[x] += (c >> 11) & 2047;
            }
        }
        if(light) {
            for(int x = m0; x < m1; x++) {
                uint32_t c = acc[x];
                int sr = c & 2047, sg = (c >> 11) & 2047, sb = c >> 22;
                if(nfl) { sr = trb[x] & 0xffff; sb = trb[x] >> 16; sg = tg[x]; }
                lr[x] = (sr * k->mr) >> 8; lg[x] = (sg * k->mg) >> 8; lb[x] = (sb * k->mb) >> 8;
            }
            continue;
        }
        /* out565 and emit with the sums' scaling in one step:
           ((s x m >> 8) + d x 8) >> 7 is (s x m + d x 2048) >> 15 */
        int const mr = k->mr, mg = k->mg, mb = k->mb, spill = k->spill;
        int const rmax = spill ? 4080 * 256 + 255 : 0x7fffffff;     /* past it, red spills (emit) */
        if(nfl) {               /* (sums of more than 32 shares: fewer rows) */
            for(int x = m0; x < m1; x++)
                o[x] = emit(((int)(trb[x] & 0xffff) * mr) >> 8, ((int)tg[x] * mg) >> 8, ((int)(trb[x] >> 16) * mb) >> 8, spill, br[x & 3]);
            continue;
        }
#define SUMS_PIX(X, D) do { \
            uint32_t c = acc[X]; \
            int sr = c & 2047, sg = (c >> 11) & 2047, sb = c >> 22; \
            int vr = sr * mr; \
            if(vr > rmax) { o[X] = emit(vr >> 8, (sg * mg) >> 8, (sb * mb) >> 8, spill, (D)); break; } \
            int r5 = (vr + (D) * 2048) >> 15, g6 = (sg * mg + (D) * 1024) >> 14, b5 = (sb * mb + (D) * 2048) >> 15; \
            if(r5 > 31) r5 = 31; \
            if(g6 > 63) g6 = 63; \
            if(b5 > 31) b5 = 31; \
            o[X] = (uint16_t)(r5 << 11 | g6 << 5 | b5); \
        } while(0)
        int x = m0;
        for(; x < m1 && (x & 3); x++) SUMS_PIX(x, br[x & 3]);
        int const d0 = br[0], d1 = br[1], d2 = br[2], d3 = br[3];
        for(; x + 4 <= m1; x += 4) { SUMS_PIX(x, d0); SUMS_PIX(x + 1, d1); SUMS_PIX(x + 2, d2); SUMS_PIX(x + 3, d3); }
        for(; x < m1; x++) SUMS_PIX(x, br[x & 3]);
#undef SUMS_PIX
    }
    return true;
}

/* the beam's light at a pixel dx, dy (Q4 px) from its segment */
static inline void beam_at(look_t const *k, int dx, int dy2, int c3[6], int *R, int *G, int *Bl)
{
    int d2 = dx * dx + dy2;                                     /* Q8 px^2 */
    int r = 0, g = 0, b = 0;
    int j = d2 >> 6;
    int gl = (j < G1_N ? k->g1 * glow1[j] : 0) + (j < G2_N ? k->g2 * glow2[j] : 0);   /* Q16 */
    if(gl) { gl >>= 8; r = GLOW[0] * gl; g = GLOW[1] * gl; b = GLOW[2] * gl; }
    int i = d2 >> 4;
    if(k->ci && i < CORE_N) {
        int d = sq4[i];
        int c = (k->rc - d + 8) * 16, cr = (k->rc + RIM_W - d + 8) * 16;
        c = c < 0 ? 0 : c > 256 ? 256 : c;
        cr = cr < 0 ? 0 : cr > 256 ? 256 : cr;
        r += c3[0] * c + c3[3] * (cr - c); g += c3[1] * c + c3[4] * (cr - c); b += c3[2] * c + c3[5] * (cr - c);
    }
    *R = r >> 4; *G = g >> 4; *Bl = b >> 4;
}

/* the beam on row y. light: added to lr/lg/lb, widening [*e0, *e1) (the
   new part dark first); else its pixels straight into o, all of the row.
   Along the segment the light is the same on the whole row: worked out
   once; only the two ends pixel by pixel */
__attribute__((optimize("O2")))
static void beam_row(look_t const *k, int y, uint16_t *o, bool light, int *e0, int *e1)
{
    int dy = y * 16 + 8 - CY * 16; if(dy < 0) dy = -dy;        /* Q4 px */
    int reach = beam_reach(k);
    int a = 0, b = 0;
    if(dy < reach) {
        int rx = isqrt((uint32_t)(reach * reach - dy * dy)) + 16;   /* Q4 px beyond the segment */
        a = (CX * 16 - k->hl - rx) >> 4; b = ((CX * 16 + k->hl + rx) >> 4) + 1;
        if(a < 0) a = 0;
        if(b > W) b = W;
    }
    if(b <= a) { if(!light) memset(o, 0, W * 2); return; }
    /* the segment: |x * 16 + 8 - CX * 16| <= hl */
    int ia = (CX * 16 - k->hl - 8 + 15 + 4096) / 16 - 256, ib = (CX * 16 + k->hl - 8 + 4096) / 16 - 256 + 1;
    if(ia < a) ia = a;
    if(ib > b) ib = b;
    if(ib < ia) ib = ia;
    int c3[6] = { (HOT[0] * k->ci) >> 8, (HOT[1] * k->ci) >> 8, (HOT[2] * k->ci) >> 8,
                  (RIM[0] * k->ci) >> 8, (RIM[1] * k->ci) >> 8, (RIM[2] * k->ci) >> 8 };
    int dy2 = dy * dy, R, G, Bl;
    if(light) {
        if(*e1 <= *e0) *e0 = *e1 = a;
        for(int x = a; x < *e0; x++) lr[x] = lg[x] = lb[x] = 0;
        for(int x = *e1; x < b; x++) lr[x] = lg[x] = lb[x] = 0;
        if(a < *e0) *e0 = a;
        if(b > *e1) *e1 = b;
        for(int x = a; x < b; x++) {
            if(x == ia && ib > ia) {
                beam_at(k, 0, dy2, c3, &R, &G, &Bl);
                for(; x < ib; x++) { lr[x] += R; lg[x] += G; lb[x] += Bl; }
                if(x >= b) break;
            }
            int dx = x * 16 + 8 - CX * 16; if(dx < 0) dx = -dx;
            dx -= k->hl; if(dx < 0) dx = 0;
            beam_at(k, dx, dy2, c3, &R, &G, &Bl);
            lr[x] += R; lg[x] += G; lb[x] += Bl;
        }
        return;
    }
    uint8_t const *br = bayer[y & 3];
    memset(o, 0, a * 2);
    memset(o + b, 0, (W - b) * 2);
    for(int x = a; x < b; x++) {
        if(x == ia && ib > ia) {
            beam_at(k, 0, dy2, c3, &R, &G, &Bl);
            uint16_t v[4];
            for(int j = 0; j < 4; j++) v[j] = emit(R, G, Bl, k->spill, br[j]);
            for(; x < ib; x++) o[x] = v[x & 3];
            if(x >= b) break;
        }
        int dx = x * 16 + 8 - CX * 16; if(dx < 0) dx = -dx;
        dx -= k->hl; if(dx < 0) dx = 0;
        beam_at(k, dx, dy2, c3, &R, &G, &Bl);
        o[x] = emit(R, G, Bl, k->spill, br[x & 3]);
    }
}

__attribute__((optimize("O2")))
int off_frame(int ms, uint16_t *out, int rows[2])
{
    rows[0] = rows[1] = 0;
    if(!off_shown) {
        /* the cut: the still, all of the panel */
        off_shown = true;
        if(out != off_src) memcpy(out, off_src, W * H * 2);
        lit0 = 0; lit1 = H;
        rows[1] = H;
        return 1;
    }
    if(ms < T_SQUASH) return 0;                 /* held */
    look_t k;
    look_at(ms, &k);
    /* the rows lit now: the picture's band and the beam's */
    int n0 = H, n1 = 0, b0 = H, b1 = 0;
    if(k.hh) { n0 = (CY * 256 - k.hh) >> 8; n1 = (CY * 256 + k.hh + 255) >> 8; }
    if(beam_on(&k)) {
        int r = (beam_reach(&k) + 15) / 16;
        b0 = CY - r; b1 = CY + r;
        if(b0 < n0) n0 = b0;
        if(b1 > n1) n1 = b1;
    }
    if(n0 < 0) n0 = 0;
    if(n1 > H) n1 = H;
    if(n1 <= n0) n0 = n1 = 0;
    /* to send: those and the ones lit before (4 at a time: the transfer's unit) */
    int s0 = H, s1 = 0;
    if(lit1 > lit0) { s0 = lit0; s1 = lit1; }
    if(n1 > n0) { if(n0 < s0) s0 = n0; if(n1 > s1) s1 = n1; }
    if(s1 <= s0) { lit0 = lit1 = 0; return 0; }
    s0 &= ~3; s1 = (s1 + 3) & ~3;
    if(s1 > H) s1 = H;
    for(int y = s0; y < s1; y++) {
        uint16_t *o = out + y * W;
        if(y < n0 || y >= n1) { memset(o, 0, W * 2); continue; }
        bool beam = y >= b0 && y < b1;
        if(!beam) {
            if(!k.hh || !squash_row(&k, y, o, false, NULL, NULL)) memset(o, 0, W * 2);
            continue;
        }
        int e0 = W, e1 = 0;
        if(!k.hh || !squash_row(&k, y, o, true, &e0, &e1)) {
            beam_row(&k, y, o, false, NULL, NULL);          /* the beam alone */
            continue;
        }
        beam_row(&k, y, o, true, &e0, &e1);
        memset(o, 0, e0 * 2);
        memset(o + e1, 0, (W - e1) * 2);
        uint8_t const *br = bayer[y & 3];
        for(int x = e0; x < e1; x++) o[x] = emit(lr[x], lg[x], lb[x], k.spill, br[x & 3]);
    }
    lit0 = n0; lit1 = n1;
    rows[0] = s0; rows[1] = s1;
    return 1;
}

/* ---- playing it (BOOT_NO_PLAY: the renderer alone, for the test harnesses) */
#if defined(BOOT_NO_PLAY)
#elif defined(M2_HOST)
/* the simulator (sim.c): no clock to wait on, the keys are a script. A frame
   every OFF_FRAME_MS of its own time (sim time does not move: what comes
   after is timed as before). cancel: a key written "!KEY" next in the script
   (one pressed while it plays) ends it and stays there for the screen after;
   a key without "!" comes after it (and after the off). Every frame goes to
   SIM_FRAMELOG / SIM_FRAMEDIR; SIM_PANELCOST=1: a line per frame,
   "OFFCOST <ms> <instructions> <rows sent>" (this PC's instructions in off_frame). */
bool sim_off_key_next(void);
void sim_frame(char const *what, uint16_t const *fb);
long long sim_instructions(void);
int boot_off_play(bool cancel)
{
    bool log = getenv("SIM_BOOTLOG") != NULL, cost = getenv("SIM_PANELCOST") != NULL;
    static uint16_t panel[W * H];
    boot_still();
    if(!off_begin(gint_vram)) {        /* (no room: the still, then black) */
        sim_frame("off-still", gint_vram);
        memset(panel, 0, sizeof panel);
        sim_frame("off-black", panel);
        return -1;
    }
    for(int t = 0; ; t += OFF_FRAME_MS) {
        if(t > OFF_MS) t = OFF_MS;
        if(cancel && sim_off_key_next()) {
            if(log) fprintf(stderr, "OFF cancelled at %d ms\n", t);
            off_end();
            return -2;
        }
        int r[2];
        long long i0 = cost ? sim_instructions() : 0;
        int f = off_frame(t, panel, r);
        long long i1 = cost ? sim_instructions() : 0;
        if(cost) fprintf(stderr, "OFFCOST %d %lld %d\n", t, i1 - i0, f ? r[1] - r[0] : 0);
        sim_frame(t < OFF_HOLD_MS ? "off-still" : t >= OFF_MS ? "off-black" : "off-crt", panel);
        if(t >= OFF_MS) break;
    }
    off_end();
    if(log) fprintf(stderr, "OFF played\n");
    return -1;
}
#else
#include <gint/drivers/r61524.h>
#include <gint/dma.h>
void __real_dupdate(void);
uint16_t *theme_dma_frame(void);
void theme_dma_frame_done(void);

/* Two buffers, both the DMA's (physical RAM): gint_vram and theme.c's frame
   buffer. A frame is drawn into one while the other goes to the panel: drawn
   ahead, then sent on its tick (a frame a tick, 62.5 a second; one late is
   sent at once, and the next is the one after the time it is then). A frame
   is drawn through the cache (P1: the buffers are used uncached, and a write
   there costs about 14 cycles), then its rows are written back and dropped
   from the cache (ocbp) and go to the panel in one DMA, past the theme. The
   still is read from gint_vram the same way, each line dropped from the
   cache first (ocbi: the read is the memory's, as theme.c's row_p1); its
   boxes are copied out (off_begin) before gint_vram is drawn over. */
static inline void *p1(void const *p)
{
    return (void *)(((uint32_t)p & 0x1fffffff) | 0x80000000);
}
static void cache_drop(void const *a, uint32_t n)
{
    for(uint32_t l = (uint32_t)a & ~31u; l < (uint32_t)a + n; l += 32)
        __asm__ volatile("ocbi @%0" :: "r"(l) : "memory");
}
static void cache_flush(void const *a, uint32_t n)
{
    for(uint32_t l = (uint32_t)a & ~31u; l < (uint32_t)a + n; l += 32)
        __asm__ volatile("ocbp @%0" :: "r"(l) : "memory");
}

int boot_off_play(bool cancel)
{
    boot_still();                       /* (about 21 ms: the screen still shows) */
    /* the cut: the still to the panel at once (its tables are made while it
       is held) */
    r61524_display(gint_vram, 0, H, R61524_DMA);
    uint32_t t0 = cg_ms();
    uint16_t *fb = theme_dma_frame();
    uint16_t *buf[2] = { gint_vram, fb };
    uint16_t const *src = p1(gint_vram);
    (void)*(uint16_t volatile *)gint_vram;      /* the still is in memory before it is read */
    cache_drop(src, W * H * 2);
    if(fb && !off_begin(src)) {         /* (no room for its tables: the still, then black) */
        theme_dma_frame_done();
        fb = NULL;
    }
    keys_update();                      /* what is held now (AC) is not a key */
    int k = 0, t = 0, nb = 1, ret = -1, r[2];
    if(fb) off_frame(0, p1(buf[0]), r);         /* (the cut: sent) */
    bool pending = false;
    while(1) {
        /* wait for this frame's moment (keys: Auto Power Off's) */
        while(1) {
            if(cancel) {
                keys_update();
                int key = key_any_pressed();
                if(key >= 0) { ret = key == K_ON ? -2 : key; goto out; }
            }
            if((int)(cg_ms() - t0) >= t) break;
            cg_idle();
        }
        if(pending) {
            if(fb) {
                cache_flush(p1(buf[nb]) + r[0] * W, (r[1] - r[0]) * W * 2);
                r61524_display(buf[nb], r[0], r[1] - r[0], R61524_DMA);    /* (it waits for the one before) */
                nb ^= 1;
            }
            else {                      /* no second buffer: the still, then black */
                if(t >= OFF_MS) memset(gint_vram, 0, W * H * 2);
                __real_dupdate();
            }
        }
        if(t >= OFF_MS) break;
        /* the next frame, drawn now, while this one goes out */
        int now = (int)(cg_ms() - t0);
        k = now >= (k + 1) * OFF_FRAME_MS ? now / OFF_FRAME_MS + 1 : k + 1;
        t = k * OFF_FRAME_MS < OFF_MS ? k * OFF_FRAME_MS : OFF_MS;
        pending = fb ? off_frame(t, p1(buf[nb]), r) : t >= OFF_MS;
    }
out:
    dma_transfer_wait(0);
    cache_drop(src, W * H * 2);
    off_end();
    if(fb) theme_dma_frame_done();
    return ret;
}
#endif
