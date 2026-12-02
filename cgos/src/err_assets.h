/* Error popup panel (border, shadow, red warning icon), cut from the real
   OS 02.20 "Math ERROR" screen with the text removed. 2 bits per pixel,
   MSB first: 0 = leave (dimmed screen), 1 = white, 2 = black, 3 = red. */
#pragma once
#include <stdint.h>
#define ERR_X 27
#define ERR_Y 72
#define ERR_W 331
#define ERR_H 84
/* The data: assets/raw/err_panel.bin, LZ-packed into rawpack.c (tools/mkraw.py), unpacked at start */
extern uint8_t const *err_panel;
