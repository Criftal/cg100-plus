/* Host stand-in (see ../../run.c). */
#pragma once
#include <stdint.h>
enum { R61524_DMA = 1 };
void r61524_display(uint16_t *vram, int start, int height, int method);
