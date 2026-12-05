/* UX9: the Working viewer's lines (calc.c), shared with the setup forms' Result tab (x_eqx.c) */
#ifndef WORKING_H
#define WORKING_H
#include "math2d.h"
#include <stdbool.h>
#include <stdint.h>

/* one screen line of a row: items i0..i1-1 of e, from x, up/down around its main line */
typedef struct { expr_t *e; int i0, i1, x, up, down; bool rule; } wvline_t;

/* e (already small, m2_set_small) cut into lines no wider than width (the first from x 0, the
   rest indented); appended to L from n; returns the new count */
int wv_wrap(expr_t *e, wvline_t *L, int n, int max, int width);
int wv_line_h(wvline_t const *l);                       /* its height, with the gap under it */
int wv_line_w(wvline_t const *l);                       /* its width */
/* line l with its left edge at x (frame), top at y, text and maths in fg; drawn only between y0 and y1 */
void wv_draw_at(wvline_t const *l, int x, int y, uint16_t fg, int y0, int y1);
/* Calculate's blue mark at x, main line L: a row goes on to the left (left) or right */
void wv_scroll_mark(int x, int L, bool left);

#endif
