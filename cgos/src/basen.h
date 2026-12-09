/* CG100+: the Base-N app (basen.c) and its Computer Science tools (x_basen.c, CG100+ only) */
#pragma once
#include "os.h"
#include "math2d.h"
#include <stdint.h>
#include <stdbool.h>

enum { BN_OK, BN_SYNTAX, BN_MATH, BN_DOMAIN, BN_RANGE };
/* Base-N's maths on a typed line (numbers in radix unless prefixed): BN_OK and *out, or the
   error and *at, the item the cursor goes to */
int bn_eval(expr_t const *e, int radix, int32_t *out, int *at);
extern int bn_base;             /* 0 Decimal, 1 Hexadecimal, 2 Binary, 3 Octal */
extern int32_t bn_ans;
/* text in the small maths font, 10 px a character (frame coordinates, cells' top left) */
void bn_small_text(int x, int y, char const *s, uint16_t c);
void bn_small_value(int x, int y, char const *s, uint16_t c);    /* ... A-F bold, '-' the negative sign */

/* x_basen.c: Base-N > TOOLS (CG100+ only), behind: the Base-N screen. True: HOME */
bool bn_tools(void (*behind)(void));
