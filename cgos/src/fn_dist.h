/* What the Distribution commands (fn_dist.c) leave for the rest of the OS */
#ifndef FN_DIST_H
#define FN_DIST_H

#include <stdbool.h>

/* The result variables (Catalog > Variable Data > Distribution) */
enum { DV_P, DV_XINV, DV_X1INVN, DV_X2INVN, DV_ZLOW, DV_ZUP, DV_TLOW, DV_TUP,
       DV_XINV2,        /* *xInv */
       DV_COUNT };
extern double dist_vars[DV_COUNT];

/* A discrete inverse whose answer changes when p is one unit of its last
   digit smaller. Clear before a line, show after it if pending. */
typedef struct { bool pending; double area, unit, x, x2;
                 char const *text;      /* LST1: a plain message instead of the four values (SolveN) */
} dist_warn_t;
extern dist_warn_t dist_warn;

/* The OS's own text for a command's error ("Out of Domain"; may hold one
   line break) given ev_reason, or NULL: ev_message() applies then */
char const *dist_error_name(char const *reason);

/* Shows the pending warning over what behind() draws, until it is closed */
void dist_warning_show(void (*behind)(void));

/* The Catalog's P( Q( R( or a result variable's name ("xInv") as the
   evaluator's ASCII ("stdP(", "(@xInv())"), else NULL */
char const *dist_token_ascii(char const *casio);

/* Statistics, after a 1-Variable calculation: what t( works with */
void dist_set_one_var(double mean, double sd);

#endif
