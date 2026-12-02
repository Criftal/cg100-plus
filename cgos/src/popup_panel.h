/* List popup panel (Tools, Settings...): border and shadow cut from the real
   OS 02.20 Calculate Tools popup over an empty screen, contents removed.
   2 bits per pixel, MSB first: 0 = leave (dimmed screen), 1 = white, 2 = black. */
#pragma once
#include <stdint.h>
#define POP_X 27
#define POP_Y 35
#define POP_W 331
#define POP_H 168
/* The data: assets/raw/pop_panel.bin, LZ-packed into rawpack.c (tools/mkraw.py), unpacked at start */
extern uint8_t const *pop_panel;
