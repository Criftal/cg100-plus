/* Host stand-in for gint/display.h (CG100+ simulator). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define DWIDTH 396
#define DHEIGHT 224
#define C_RGB(r, g, b) (((r) << 11) | ((g) << 6) | (b))
#define C_WHITE 0xffff
#define C_BLACK 0x0000
extern uint16_t gint_vram[DWIDTH * DHEIGHT];
typedef struct { int width, height; uint16_t const *px; } bopti_image_t;
typedef struct font font_t;
void dclear(uint16_t c);
void drect(int x1, int y1, int x2, int y2, uint16_t c);
void dpixel(int x, int y, uint16_t c);
void dimage(int x, int y, bopti_image_t const *img);
#define DIMAGE_NONE 0
void dsubimage(int x, int y, bopti_image_t const *img, int left, int top, int w, int h, int flags);
void dupdate(void);
