/* CG100+: the Formula Solver (A-level mechanics), a CG100+ extra in the
   Equation app: TOOLS on its type screen. The engine (XF_HOST builds only
   that: tests/formtest.c) is one table of forms; a form is its fields and
   equations "= 0" in the fields' letters. */
#ifndef X_FORMULA_H
#define X_FORMULA_H

#include <stdbool.h>
#include <stdint.h>

#define XF_NFORMS 24
#define XF_PURE 13        /* forms 13..16: Pure */
#define XF_NMECH 11       /* forms 0..10: Mechanics; then Normal */
#define XF_NORMAL1 11     /* Normal: x, P(X<x), z, mu, sigma */
#define XF_NORMAL2 12     /* Normal: two statements, mu and sigma */
#define XF_MAXF 15          /* fields of a form */
#define XF_MORE 17          /* forms 17..23: Further Mechanics (PG09) */
#define XF_MAXE 16          /* equations of a form ("~...": worked out from the others, for the number search only) */
#define XF_SOLS 4           /* solution sets kept */

/* the range a field's roots are looked for in (a typed value must be in it) */
enum { XF_ANY, XF_GE0, XF_GT0, XF_ANGLE, XF_PROB, XF_UNIT, XF_ANG180, XF_RAD, XF_DIR, XF_IN };  /* NOV2FIX1: XF_IN: an input row only (the screens pass it to the solvers as a known 0) */  /* XF_DIR: a direction, 0..180 degrees, ends included */  /* XF_ANG180: 0..180 degrees; XF_RAD: 0..2pi */  /* XF_UNIT: 0 <= e <= 1 */  /* XF_ANGLE: 0..90, degrees; XF_PROB: 0 < p < 1,
                                                       solved as z = InvNorm(p) (the equations use z) */

/* what a field holds in a new form */
enum { XF_EMPTY, XF_ZERO, XF_NINE8 };

typedef struct {
    char sym;               /* its letter in the equations (A-Z) */
    uint8_t range, def;
    char const *name;       /* Casio codes, as shown */
    char const *unit;       /* Casio codes */
} xf_field_t;

typedef struct {
    char const *menu, *title;
    uint8_t nf, ne;
    xf_field_t const *f;
    char const *const *eq;
} xf_form_t;

extern xf_form_t const xf_forms[XF_NFORMS];

enum { XF_OK, XF_NOT_ENOUGH, XF_NO_SOLUTION, XF_RANGE, XF_NOTHING, XF_MEMORY };

/* known[i]: field i's value, NAN if unknown. XF_OK: *n sets (1..XF_SOLS) in
   sol, each with every field filled in. XF_RANGE: *n is the field whose value
   is outside its range. XF_NOTHING: no unknowns, and the values agree. */
/* true: a solve that stalls still returns what it found (the rest NAN / 0); the screens set it */
extern bool xf_partial;
int xf_solve(int form, double const *known, double sol[XF_SOLS][XF_MAXF], int *n);

/* UX5: why the last xf_solve found no solution: equation xf_why_eq of the form (-1: not known) does
   not hold, its terms adding to xf_why_lhs on one side and xf_why_rhs on the other; or (xf_why_field
   >= 0) it has no root for that field in its range, xf_why_val the root outside it (NAN: none).
   xf_why_uses: bit i, field i is in that equation */
extern int xf_why_eq, xf_why_field;
extern double xf_why_val, xf_why_lhs, xf_why_rhs;
extern uint32_t xf_why_uses;

/* xf_solve, and where that has not enough to go on, the exact search with an
   unknown carried as a letter (PG09: any field can be the unknown) */
int xf_solve_any(int form, double const *known, double sol[XF_SOLS][XF_MAXF], int *n);

/* Letters (PG01): text[i] is field i's typed line (calculator ASCII) when it
   holds letters, else NULL and known[i] as for xf_solve. XF_OK: *n sets in
   out (CAS expressions, field i of set k, valid until the next cas_reset;
   angles that are numbers in degrees). cas_slot_name[] names the fields. */
int xf_solve_sym(int form, double const *known, char const *const *text, uint16_t out[XF_SOLS][XF_MAXF], int *n);
/* a CAS expression has letters the user typed (A-Z, x, theta, r) */
bool xf_has_letters(uint16_t e);

/* The popup of forms over behind(), then the form picked, until it is left.
   True: HOME was pressed. */
bool x_formula_menu(void (*behind)(void));
/* One form, opened directly (Distribution > Normal > TOOLS). True: HOME */
bool x_formula_form(int which);

#endif
