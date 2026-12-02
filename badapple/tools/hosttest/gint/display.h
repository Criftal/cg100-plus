/* Host stand-in for the parts of gint the player uses (see ../run.c). */
#pragma once
#include <stdint.h>
#define DWIDTH 396
#define DHEIGHT 224
#define C_WHITE 0xffff
#define C_BLACK 0x0000
#define C_NONE (-1)
#define C_RGB(r, g, b) (((r) << 11) | ((g) << 6) | (b))
typedef struct { int unused; } font_t;
extern uint16_t *gint_vram;
void dclear(uint16_t color);
void drect(int x1, int y1, int x2, int y2, int color);
void drect_border(int x1, int y1, int x2, int y2, int fill, int width, int border);
void dupdate(void);
