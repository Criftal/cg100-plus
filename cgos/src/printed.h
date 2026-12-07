/* NOV0FIX1: printed notation in CG+ setup fields (printed.c) */
#ifndef PRINTED_H
#define PRINTED_H
#include <stdbool.h>
#include "math2d.h"

/* set by a CG+ form while its field is typed (x_eqx.c, x_formula.c): SIN x² is sin²( */
extern bool field_printed;
/* A function's bracket left open closes before the next +, -, =, function, or the end;
   a plain one at the end. In place (the field is drawn as read). */
void pn_close(expr_t *e);
/* NOV1FIX3: the same on Calculate's line when it is a CG+ command (integrate(x sin 4x, x, 0, π/2)) */
/* SIN then x² (square) or ^: sin²( ... True: the key was used */
bool pn_power_key(cursor_t *c, bool square);
/* m2_to_ascii: sin^(2)(A) -> (sin(A))^(2) */
void pn_ascii_powers(char *s, int size);
#endif
