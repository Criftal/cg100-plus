/* KEYS1: SHIFT x10 (the camera printed over the x10 key) is Casio's screen capture,
   from any screen (Software User's Guide v2.10 p.14, "Using the Screen Capture
   Function"; measured on Casio's emulator of OS 02.20, 8 Dec 2026):
   - the screen as it is shown goes to storage as CaptNN, NN the first free of 01..20,
     in the folder "Capt";
   - a black box with a camera and "CaptNN" comes up in the middle (about 0.18 s after
     the key on the emulator, which is its save) and stays 1.94 s, over whatever was
     there (a popup too). A key pressed meanwhile acts once it has gone; the screen
     comes back as it was;
   - when it cannot be saved (all 20 names used, storage full) the OS shows its own
     "cannot capture" box instead; CG100+ shows the same box with "Not Capt" (the OS's
     picture of it was not captured).
   The OS saves Casio's .g4p by default (System > Capture Format); CG100+ cannot write
   that format, so it saves the other choice the OS has, .bmp: 384 x 216, 16 bits a
   pixel (RGB565, the screen's own colours, as the theme shows them). */
#include "os.h"
#include "osfont.h"
#include "theme.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

extern bopti_image_t img_capt_box;
void os_capture_hold(int ms);           /* keywait.c: the wait, a key pressed in it kept for later */

#define CAPT_MS     1940
#define CAPT_X      150                 /* the box (OS 02.20, measured) */
#define CAPT_Y      77
#define CAPT_TEXT_Y 123                 /* "CaptNN", white */

int capt_last = -1;                     /* tests: the number used last (0: none could be) */

static void put16(uint8_t *p, int v) { p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xffff); put16(p + 2, v >> 16); }

#define BMP_HEAD  66                    /* file header, info header, the three colour masks */
#define BMP_W     384
#define BMP_H     216
#define BMP_ROWS  24                    /* rows a part (the file goes in parts: lib/files.c) */

static bool capt_used(char const *name)
{
    uint8_t b[2];
    return file_read_part(name, 0, b, 2) > 0;
}

static bool save_bmp(char const *name, uint16_t const *shot)
{
    int total = BMP_HEAD + BMP_W * BMP_H * 2;
    uint8_t *buf = malloc(BMP_W * 2 * BMP_ROWS);
    if(!buf) return false;
    uint8_t h[BMP_HEAD];
    memset(h, 0, sizeof h);
    h[0] = 'B'; h[1] = 'M';
    put32(h + 2, total);
    put32(h + 10, BMP_HEAD);
    put32(h + 14, 40);
    put32(h + 18, BMP_W);
    put32(h + 22, BMP_H);               /* bottom row first */
    put16(h + 26, 1);
    put16(h + 28, 16);
    put32(h + 30, 3);                   /* BI_BITFIELDS */
    put32(h + 34, BMP_W * BMP_H * 2);
    put32(h + 38, 2835);
    put32(h + 42, 2835);
    put32(h + 54, 0xF800);
    put32(h + 58, 0x07E0);
    put32(h + 62, 0x001F);
    bool ok = file_write_part(name, 0, h, BMP_HEAD, total) >= 0;
    for(int r0 = 0; ok && r0 < BMP_H; r0 += BMP_ROWS) {
        for(int r = 0; r < BMP_ROWS; r++) {
            uint16_t const *row = shot + (BMP_H - 1 - (r0 + r)) * BMP_W;
            for(int x = 0; x < BMP_W; x++) put16(buf + (r * BMP_W + x) * 2, row[x]);
        }
        ok = file_write_part(name, BMP_HEAD + r0 * BMP_W * 2, buf, BMP_W * 2 * BMP_ROWS, total) >= 0;
    }
    free(buf);
    return ok;
}

void os_capture(void)
{
    size_t n = (size_t)DWIDTH * DHEIGHT;
    uint16_t *keep = malloc(n * sizeof *keep);
    uint16_t *shot = malloc(BMP_W * BMP_H * sizeof *shot);
    int num = 0;
    if(keep && shot) {
        memcpy(keep, gint_vram, n * sizeof *keep);
        /* as the panel shows it: the frame's 384 x 216, through the theme */
        uint16_t *line = malloc(DWIDTH * sizeof *line);
        if(theme_cur) theme_frame();
        for(int y = 0; y < BMP_H; y++) {
            uint16_t const *src = gint_vram + (FR_Y + y) * DWIDTH;
            if(theme_cur && line) {
                theme_row(line, src, 0, DWIDTH, FR_Y + y);
                memcpy(shot + y * BMP_W, line + FR_X, BMP_W * sizeof *shot);
            }
            else memcpy(shot + y * BMP_W, src + FR_X, BMP_W * sizeof *shot);
        }
        free(line);
        file_mkdir("Capt");
        char name[24];
        for(int i = 1; i <= 20 && !num; i++) {
            snprintf(name, sizeof name, "Capt\\Capt%02d.bmp", i);
            if(!capt_used(name)) num = save_bmp(name, shot) ? i : -1;
        }
        if(num < 0) num = 0;
    }
    free(shot);
    capt_last = num;
    /* the box */
    dimage(FR_X + CAPT_X, FR_Y + CAPT_Y, &img_capt_box);
    char t[12];
    if(num) snprintf(t, sizeof t, "Capt%02d", num);
    else strcpy(t, "Not Capt");
    int w = os_text_width(OSF_MENU, t);
    os_text(FR_X + CAPT_X + (img_capt_box.width - w) / 2, FR_Y + CAPT_TEXT_Y, OSF_MENU, OS_WHITE, t);
    dupdate();
    os_capture_hold(CAPT_MS);
    if(keep) {
        memcpy(gint_vram, keep, n * sizeof *keep);
        free(keep);
        dupdate();
    }
}
