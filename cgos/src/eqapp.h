/* CG100+: what equation.c shares with the Solver (solver.c). */
#ifndef EQAPP_H
#define EQAPP_H

#include "os.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"

#define EQ_BLUE 0x001f

/* Tab bars cut from the OS, in eq_tabs.png's order */
enum { TB_TYPE, TB_UNKNOWNS, TB_EDITOR, TB_RESULT, TB_DEGREE, TB_SETUP, TB_SOLVED };

void eq_blank(void);                    /* white, with the status bar */
void eq_tab_bar(int which);
void eq_bar(int x0, int y0, int x1, int y1, uint16_t c);
int eq_put(int x, int y, osfont_t f, uint16_t c, char const *s);
bool eq_types_something(int k);
/* An error panel over behind(); any key closes it */
void eq_error(char const *l1, char const *l2, void (*behind)(void));

/* The Solver's two screens (Setup, Result) */
enum { SV_STAY, SV_TO_TYPE, SV_HOME };
void solver_draw_setup(void);
void solver_draw_result(void);
bool solver_on_result(void);
/* One key on the Solver; SETTINGS and HOME are handled by the caller */
int solver_key(int k);
/* to the Setup tab */
void solver_open(void);

#endif
