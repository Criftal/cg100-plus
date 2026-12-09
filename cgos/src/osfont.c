/* CGOS: Casio's fonts, read from the OS image in flash (OS 02.20).

   Proportional fonts: a glyph block and an index of 256 entries
   (offset16, width16), big-endian; (0, 0) = no glyph. A glyph is `rows`
   rows of 1 byte (width <= 8) or 2 bytes (wider), leftmost pixel in the
   MSB. The width is also the advance.

   OSF_MATH: fixed cells of 24 rows x 3 bytes (72 bytes) at 0x8049b184 + 72 n,
   drawn with column 0 at the pen and row 0 at the top of the 24 px line;
   advance 18 px. The cell for a Casio code comes from the OS's own lookup
   (0x80076558): one-byte codes 0x00-0xD8 are cells 0-216; two-byte codes
   are first cell + second byte, with E7 -> 218, E6 -> 394, E5 -> 649,
   7F -> 903 (found and checked by the glyph survey, osdata/glyphs/REPORT.md).

   Offsets found in the OS image and checked pixel for pixel against the
   emulator: see ~/dev/cg100/CG100-KNOWLEDGE.md (laptop). */
#include "osfont.h"
#include "cost.h"
#include <gint/display.h>
#include <stddef.h>
#include <string.h>

typedef struct { uint32_t data, index; uint8_t rows; } propfont_t;

static propfont_t const fonts[] = {
    [OSF_MENU]   = { 0x804b4e1c, 0x804b6040, 18 },
    [OSF_BOLD]   = { 0x804baac8, 0x804bb2f0, 18 },
    [OSF_SMALL]  = { 0x804bb718, 0x804bbbb2, 11 },
    [OSF_SERIF]  = { 0x804bccc6, 0x804bd2c0, 11 },
    [OSF_NARROW] = { 0x804bd75c, 0x804bde7c, 16 },
};

/* Two-byte codes in the menu font: lead byte -> the page's own font */
static propfont_t const pages[] = {
    { 0x804b6956, 0x804b8606, 18 },   /* E5 */
    { 0x804b8a06, 0x804ba6c8, 18 },   /* E6 */
    { 0x804baac8, 0x804bb2f0, 18 },   /* E7 */
    { 0x804b6440, 0x804b6506, 18 },   /* 7F */
};

static propfont_t const *page_of(unsigned char lead)
{
    switch(lead) {
    case 0xE5: return &pages[0];
    case 0xE6: return &pages[1];
    case 0xE7: return &pages[2];
    case 0x7F: return &pages[3];
    default:   return NULL;
    }
}

#define MATH_BASE  0x8049b184u
#define MATH_ADV   18

#ifdef M2_HOST
extern uint8_t const *m2_os;      /* simulator: the OS image, file offset = address - 0x80000000 */
#define OS_AT(a) (m2_os + ((a) - 0x80000000u))
#else
#define OS_AT(a) ((uint8_t const *)(a))
#endif

/* OS 02.00 (model 875; Critor's Graph Math+, 6 Dec: big text was garbage).
   Checked byte for byte against os-2.00-cu-875.bin: the font block
   0x8049b184-0x804be000 (math cells, math2d's small cells, the proportional
   fonts) is 472056 bytes lower, the string block 0x801a1e00-0x801a6000
   (catalog.c, dist.c) 366584 lower. Any other version: as 02.20. */
static int rom_ver = -1;          /* 0: 02.20 addresses, 1: 02.00 */
uint32_t os_rom(uint32_t a)
{
    if(rom_ver < 0) rom_ver = !memcmp(OS_AT(0x80020020u), "02.00.0000", 10);
    if(!rom_ver) return a;
    if(a >= 0x8049b184u && a < 0x804be000u) return a - 472056u;
    if(a >= 0x801a1e00u && a < 0x801a6000u) return a - 366584u;
    return a;
}

static inline uint8_t rd8(uint32_t a) { return *OS_AT(os_rom(a)); }

static void plot(int x, int y, uint16_t color)
{
    if((unsigned)x < DWIDTH && (unsigned)y < DHEIGHT)
        gint_vram[DWIDTH * y + x] = color;
}

static int prop_char(int x, int y, propfont_t const *f, unsigned c, uint16_t color, int draw)
{
    COST(draw ? COST_GLYPH : COST_MEASURE);
    uint32_t e = f->index + 4 * (c & 0xff);
    int off = (rd8(e) << 8) | rd8(e + 1);
    int w = (rd8(e + 2) << 8) | rd8(e + 3);
    if(!w)
        return 0;
    if(draw) {
        /* OPT1: the glyph's bytes found once (one block of the font: os_rom), each row walked only up
           to its last set bit (bits past the width are never drawn, as before) */
        int bpr = (w <= 8) ? 1 : 2;
        uint8_t const *g = OS_AT(os_rom(f->data + off));
        unsigned top = 1u << (8 * bpr - 1), keep = (1u << (8 * bpr)) - 1;
        unsigned mask = w >= 8 * bpr ? keep : keep & ~((1u << (8 * bpr - w)) - 1);
        for(int r = 0; r < f->rows; r++, g += bpr) {
            unsigned bits = bpr == 2 ? (g[0] << 8) | g[1] : g[0];
            bits &= mask;
            for(int i = 0; bits; i++, bits = (bits << 1) & keep)
                if(bits & top)
                    plot(x + i, y + r, color);
        }
    }
    return w;
}

/* Cell of a Casio character at s; *len gets its byte length. -1 if none. */
int math_cell(unsigned char const *s, int *len)
{
    static struct { uint8_t lead; uint8_t last; int16_t first; } const pages[] = {
        { 0xE7, 0xAF, 218 }, { 0xE6, 0xFE, 394 }, { 0xE5, 0xFD, 649 }, { 0x7F, 0xC7, 903 },
    };
    for(unsigned i = 0; i < sizeof pages / sizeof *pages; i++)
        if(s[0] == pages[i].lead) {
            *len = 2;
            return (s[1] <= pages[i].last) ? pages[i].first + s[1] : -1;
        }
    *len = 1;
    return (s[0] <= 0xD8) ? s[0] : -1;
}

static void math_char(int x, int y, int cell, uint16_t color)
{
    COST(COST_GLYPH);
    if(cell < 0)
        return;
    uint8_t const *g = OS_AT(os_rom(MATH_BASE + 72 * cell));      /* OPT1: as prop_char */
    for(int r = 0; r < 24; r++, g += 3) {
        uint32_t bits = (g[0] << 16) | (g[1] << 8) | g[2];
        for(int i = 0; bits; i++, bits = (bits << 1) & 0xffffff)
            if(bits & 0x800000)
                plot(x + i, y + r, color);
    }
}

static int run(int x, int y, osfont_t font, uint16_t color, char const *s, int draw)
{
    if(font == OSF_MATH) {
        while(*s) {
            int len, cell = math_cell((unsigned char const *)s, &len);
            if(draw)
                math_char(x, y, cell, color);
            x += MATH_ADV;
            s += len;
        }
        return x;
    }
    propfont_t const *f = &fonts[font];
    for(; *s; s++) {
        propfont_t const *pg = (font == OSF_MENU) ? page_of((unsigned char)*s) : NULL;
        if(pg == &pages[3] && (unsigned char)s[1] == 0x53) {
            /* PFIX2: infinity (7F 53): the menu font's 7F page stops before it; drawn here */
            static uint16_t const inf[6] = { 0x306, 0x489, 0x451, 0x451, 0x489, 0x306 };
            for(int r = 0; draw && r < 6; r++) for(int i = 0; i < 11; i++)
                if((inf[r] >> (10 - i)) & 1) plot(x + i, y + 7 + r, color);
            x += 13;
            s++;
            continue;
        }
        if(pg && s[1]) { s++; x += prop_char(x, y, pg, (unsigned char)*s, color, draw); }
        else x += prop_char(x, y, f, (unsigned char)*s, color, draw);
    }
    return x;
}

int os_text(int x, int y, osfont_t font, uint16_t color, char const *str)
{
    return run(x, y, font, color, str, 1);
}

int os_text_width(osfont_t font, char const *str)
{
    return run(0, 0, font, 0, str, 0);
}

int os_text_height(osfont_t font)
{
    return (font == OSF_MATH) ? 24 : fonts[font].rows;
}
