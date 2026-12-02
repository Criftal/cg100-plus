/* CG100+: Free Body (PG03), a CG100+ extra in the Formula Solver's Mechanics
   list. The student lists points, forces and the equations a mark scheme
   would write (Resolve, Moments, F = mu R); each equation is one numbered
   Working line as it would be written, and the CAS solves them with letters
   left as letters. The engine (FB_HOST builds only that: tests/fbtest.c)
   works on the model below, all of it text as typed (calculator ASCII). */
#ifndef X_FREEBODY_H
#define X_FREEBODY_H

#include <stdbool.h>
#include <stdint.h>

#define FB_TXT 28
#define FB_MAXP 10
#define FB_MAXF 12
#define FB_MAXE 10
#define FB_MAXU 6           /* unknowns solved for */
#define FB_ROWS 48
#define FB_ROWLEN 112

/* A point: coordinates (x, y); or on the rod base->to at distance x from
   base; or at distance x from base, at angle y (degrees from the x axis) */
enum { FB_PT_XY, FB_PT_ON, FB_PT_POLAR };
typedef struct { char name; uint8_t kind, base, to; char x[FB_TXT], y[FB_TXT]; } fb_point_t;

/* A force at point at. FB_DIR: mag at angle ang from axis to (0 right, 1 up,
   2 left, 3 down), anticlockwise (FB_CW: clockwise); no angle: along the axis.
   FB_TOWARD: towards point to. FB_PERP: at right angles to the line at->to,
   a quarter turn anticlockwise from it (FB_CW: clockwise). FB_COMP: mag i +
   ang j. FB_COUPLE: mag, anticlockwise. FB_OUT: the points are a plan view and
   the force is vertical, mag up (to 1: down).
   fr: friction's letter at a contact (mag is the normal reaction), a quarter
   turn anticlockwise from the normal (FB_FR_CW: clockwise); mu: its
   coefficient, empty = the unknown mu.
   body: 0 or 1; 2 = joins them: on body 0 as given, the opposite on body 1
   (for FB_TOWARD at the other end: a string between the two). */
enum { FB_DIR, FB_TOWARD, FB_PERP, FB_COMP, FB_COUPLE, FB_OUT };
enum { FB_CW = 1, FB_FR_CW = 2 };
typedef struct { uint8_t kind, at, to, body, flags; char mag[FB_TXT], ang[FB_TXT], fr[4], mu[FB_TXT]; } fb_force_t;

/* An equation or a question. H, V: resolve; ALONG, PERP: resolve along / at
   right angles to the direction at angle txt; MOM: moments about point ref;
   FRIC: F = mu R at force ref; TYPED: txt is the equation; TOTAL: the
   contact force at force ref (txt: its size if given, else it is found);
   MSUM: the forces' total moment about point ref (a couple's size and
   sense); COND: txt >= 0 gives a range; SLIDE: slide or topple at force ref;
   SHOW: txt is the printed result to confirm. MOMX, MOMY: moments of the
   vertical forces (FB_OUT) about the line through point ref along x / y.
   body: 0, 1, 2 = both */
enum { FB_E_H, FB_E_V, FB_E_ALONG, FB_E_PERP, FB_E_MOM, FB_E_FRIC, FB_E_TYPED, FB_E_TOTAL,
       FB_E_MSUM, FB_E_COND, FB_E_SLIDE, FB_E_SHOW, FB_E_MOMX, FB_E_MOMY, FB_E_KINDS };
typedef struct { uint8_t kind, ref, body; char txt[72]; } fb_eq_t;

typedef struct {
    uint8_t np, nf, ne, nunk;
    bool g98;                   /* g = 9.8 in the answers (the lines keep G) */
    uint8_t unk[FB_MAXU];       /* CAS symbols to solve for; nunk 0: the forces' own letters */
    fb_point_t p[FB_MAXP];
    fb_force_t f[FB_MAXF];
    fb_eq_t e[FB_MAXE];
} fb_model_t;
extern fb_model_t fb;

#define FB_MU 38                /* the unknown mu's CAS symbol (S_F0) */

/* A line: Casio-coded text, then a CAS expression (or 0), then tail */
typedef struct { char t[FB_ROWLEN]; uint16_t e; char tail[20]; } fb_row_t;
extern fb_row_t *fb_row;        /* Working lines 0..fb_nwork-1, then the results up to fb_nrow */
extern int fb_nwork, fb_nrow;

enum { FB_OK, FB_NO_EQ, FB_BAD_TEXT, FB_MEMORY, FB_NO_SOLUTION, FB_MATH };
/* Solves the model. The rows' expressions live until the next cas_reset. */
int fb_solve(void);
/* Equation i as it would be written (no number), for the list */
void fb_line(int i, char *out, int size);
/* The letters in the equations (CAS symbols), for Solve For; returns how many */
int fb_symbols(uint8_t *out, int max);
/* the unknowns fb_solve takes when fb.nunk is 0 */
int fb_default_unknowns(uint8_t *out);
void fb_sym_name(int s, char *out);         /* Casio codes, at most 3 bytes and the 0 */
/* an expression as one line of text (Casio codes) */
void fb_text(uint16_t e, char *out, int size);

/* row i of the equations is one (it gets a number), not a question */
bool fb_is_equation(int i);
/* a row's expression is better written as text (fb_text): it has sin 25 in it */
bool fb_as_text(uint16_t e);
/* a typed text as it is shown (Casio codes); false: it does not parse */
bool fb_show(char const *ascii, char *out, int size);
/* which way part k (0, 1: its friction) of force i points: degrees from the x axis, NAN if none */
double fb_force_angle(int i, int k);

/* the same for every force at once: a[2i] the force, a[2i+1] its friction */
void fb_force_angles(double *a);
/* every equation as written, at once */
void fb_lines(char (*out)[FB_ROWLEN]);
/* for the picture: every point at the letters' sample values; how many (0: a text is wrong) */
int fb_layout(double *x, double *y);

/* The screens. True: HOME was pressed */
bool x_freebody(void);

#endif
