/* GIAC1: giac behind CG100+'s own CAS (NORTH-STAR.md, "GIAC IN BOTH TUBES").
   In Student, giac only answers where CG100+'s engine gives up, behind the same screens, and
   only with an answer CG100+ has checked itself (an antiderivative is differentiated back, at
   least symbolically or at several points). An answer that can't be checked is not shown: the
   screen says what it said before. Nothing here changes a screen, a menu or a word.

   giac is in the build only with CG_GIAC (lib/cg100.cmake, khicas-cg100's `make core`); such a
   CG100+ is GPL-3.0-or-later as a whole. Without it giac_on() is false and every giac_*() that
   asks giac returns 0 at once, so the simulator and the tests run as before. */
#pragma once
#include "cas.h"
#include <stdbool.h>

bool giac_on(void);                       /* giac is in this build */

/* an antiderivative of f in the letter v (no +C) from giac, checked by CG100+; 0 if none */
cx giac_integrate(cx f, int v);
/* the integral of f from lo to hi (numbers) from giac, checked against a numerical integral; 0 if none */
cx giac_defint(cx f, int v, cx lo, cx hi);
/* the real roots of a polynomial equation (number coefficients, degree 3 or more) from giac: each makes the
   polynomial 0, all different, as many as Sturm's sequence counts; a list in increasing order (empty: no
   real roots), or 0 */
cx giac_solve_poly(cx eq, int v);
int giac_sturm_count(double const *c, int n);
/* the limit of f as v goes to at (a number or +-infinity) from giac: finite, exact, and f's values close to
   the point (10^-1 .. 10^-10 away on each side where f is defined; out to 10^10 for infinity) agree with
   it to 1e-5, two in a row; 0 if not */
cx giac_limit(cx f, int v, cx at);
bool giac_limit_ok(cx f, int v, double a, double L);
/* simplify(a) where CG100+'s answer r is untidy: giac's form if it has at most 2/3 of r's nodes (and 2 fewer),
   no decimal or i a hasn't, and equals a at 8 points; never for sin(number) outside Radian; 0 if not */
cx giac_simplify(cx a, cx r);
int giac_size(cx a);                      /* the number of nodes of a tree */   /* distinct real roots of c[0..n]; -1: doubles can't tell */
/* F(hi) - F(lo) = val (in numbers): F has no jump between, so the Working's F(b)-F(a) line is true */
bool giac_ends_ok(cx F, int v, cx lo, cx hi, cx val);
/* why the last of those gave 0 (COUNT: Sturm couldn't count, or giac's roots are not as many): giac's code (GIAC_WHY_GIAC + giac_cg.h's), its text not CG100+'s,
   a decimal or i where the question has none, no derivative, or the check failed; giac_why_text(): giac's text */
enum { GIAC_WHY_NONE, GIAC_WHY_PARSE, GIAC_WHY_KIND, GIAC_WHY_DIFF, GIAC_WHY_CHECK, GIAC_WHY_COUNT, GIAC_WHY_GIAC = 10 };
extern int giac_why;
char const *giac_why_text(void);

/* the conversions (tests: tests/giac1test.py through the simulator) */
int giac_text(cx a, char *out, int size); /* a in giac's syntax; -1 if it doesn't fit */
cx giac_parse(char const *s);             /* giac's printed answer as a tree; 0 if any part isn't CG100+'s */
bool giac_same(cx g, cx f, int v);        /* g = f: at 4 or more points and nowhere not; symbolically when too few points tell */
/* val is the integral of f from lo to hi (numbers): a numerical integral agrees */
bool giac_value_ok(cx f, int v, cx lo, cx hi, cx val);

/* the Advanced tube's giac(...) (cas_cmd.c): s is the line after "giac(" in CG100+'s ASCII form
   (m2_to_ascii). Capital letters just before a bracket are giac's command (IFACTOR( is ifactor();
   giac's names are small letters); other capitals are CG100+'s letters, multiplied as in CG100+
   (AB is A times B). The answer goes in out as giac prints it (or giac's message). */
enum { GIAC_LINE_OK, GIAC_LINE_SYNTAX, GIAC_LINE_MATH, GIAC_LINE_BREAK };
int giac_line(char const *s, char *out, int size);
int giac_line_text(char const *s, char *out, int size);   /* s for giac (-1: too long) */
