/* CG100+ (TPL1): extra types in the Equation app's Type list (CG100+ extras
   only), below Casio's Simultaneous / Polynomial / Solver:

     Trig Solve               Eq:, From=, To= (in the angle unit)
     Simultaneous (Curves)    Eq1:, Eq2:, Eq3: (any equations, exact)
     Circle                   Through 3 Points (x1..y3) / From its Equation
     Numerical Methods        Sign Change, Newton-Raphson, Fixed-Point
                              Iteration, Trapezium Rule

   Each is a Setup screen of labelled fields in the Formula Solver's look
   (blue title, black lit row, Execute, Setup / Result tabs), then a Result
   tab of labelled rows. FORMAT turns the results exact or decimal; TOOLS has
   Input Descriptions (Setup, as Distribution's) and Show Working (Result).
   The maths is the Calculate commands' own (cas_line on trigsolve( etc.),
   so the answers, the roots rejected where the equation is undefined and the
   Working are the same as there; Calculate's Ans is not changed.
   HOMES3: Differential Equation (First Order, Second Order, Two Equations,
   TOOLS > Form a DE, Solve It), Distribution's Discrete (Table) and
   Continuous pdf, Binomial / Geometric > TOOLS > Least n, r-th Success. */

#include "os.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"
#include "cas.h"
#include "equation.h"
#include "eqapp.h"
#include "settings.h"
#include "x_eqx.h"
#include "vars.h"
#include "matrix.h"
#include "gt.h"
#include "catalog.h"
#include "printed.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

extern bopti_image_t img_eq_execute;
bool keypad_type(cursor_t *c, int k);
void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
#include "working.h"
extern char working_title[48];

#define VALUE_Y 48
#define WINDOW 144                      /* six 24-row lines */
#define DEG "\x9c"
#define PI "\xe6\x4f"
#define THETA "\xe6\x47"
#define SQ "\xe5\xc2"
#define S0 "\xe7" "0"         /* PFIX3 */
#define S1 "\xe5\xd1"
#define S2 "\xe5\xd2"
#define S3 "\xe5\xd3"
#define MAXF 16
#define MAXR 64                       /* NOV2FIX3: 64 (Lines and Points: answers and their lines) */
#define AL "\xe6\x40"                  /* alpha, beta, gamma, delta */
#define BE "\xe6\x41"
#define GA "\xe6\x42"
#define DE "\xe6\x43"

enum { F_EQ, F_EXPR, F_NUM, F_ANGLE, F_WHOLE,
       F_HEAD,                  /* HOMES2: a heading over the rows after it (a point, a vector): not a field */
       F_GIVEN,                 /* HOMES2: what was typed elsewhere (the Polynomial editor's f(x)): shown, not edited */
       F_CHOICE };              /* HOMES3: one of the options in tag ('|' between them), picked from a list */
enum { D_NONE, D_FROM, D_TO, D_STEPS, D_STRIPS, D_TERMS, D_POWER, D_ONE, D_ALLX, D_ORDS };       /* its value while it is empty */

typedef struct {
    char const *name;           /* Casio codes, as shown */
    uint8_t kind, def, optional;
    char const *desc;           /* Input Descriptions: one or two lines ('\n'); NULL: none */
    char const *tag;            /* F_HEAD: the point's or vector's letter, for the Working's first row */
} field_t;

typedef struct {
    char const *menu, *title;
    uint8_t nf;
    field_t f[MAXF];
} form_t;

enum { X_TRIG, X_SIMULT, X_CIRCLE3, X_CIRCLE, X_SIGN, X_NEWTON, X_FIXED, X_TRAP,
       /* HOMES2: Calculate > Vector tab > TOOLS > Lines & Planes */
       X_VANGLE, X_VMEET, X_VPLANE, X_VDIST, X_VTRI,
       X_VMAG, X_VAB, X_VDIV, X_VPAR, X_VPGRAM,          /* WK1: the AS vector questions, with their Working */
       /* HOMES2: Equation > Polynomial > TOOLS (the editor's coefficients) */
       X_DIVA, X_DIVL, X_DIVQ, X_FACTOR, X_RPK, X_RPPLUS, X_RPINV, X_RPSQ,
       /* HOMES2: Calculate > Matrix > TOOLS > With Letters (the result only) */
       X_MDET, X_MINV,
       /* HOMES3: Equation > Differential Equation, and TOOLS > Form a DE */
       X_DE1, X_DE2, X_DESYS, X_DE1F, X_FPROP, X_FTANK, X_FFORCE, X_FRATES,
       /* HOMES3: Distribution's extra types, and Binomial / Geometric > TOOLS */
       X_DTABLE, X_CPDF, X_LEASTN, X_RTH,
       /* HOMES4: Calculate > TOOLS: Integration Methods, Expansions, R Form, Show That */
       X_ISUB, X_IPARTS, X_IFORM, X_IMEAN, X_IRMS, X_BINOM, X_BTERM, X_MACL, X_SMALL, X_KNOWN, X_RFORM, X_SHOW, X_VERIFY,
       /* HOMES4: Calculate (a+bi) > TOOLS > Complex Series; Recursion, Statistics and Graph&Table TOOLS */
       X_CIS, X_CISBIN, X_SUMS, X_INDUCT, X_LINMOD, X_TRANSF, X_RANGE, X_PCART, X_PAREA, X_PDIFF,
       /* PFIX2: Graph&Table > Function tab > TOOLS: Inverse, Composite */
       X_INVERSE, X_COMPOSE,
       /* NOV2FIX3: Equation > Lines and Points */
       X_LINES,
       /* NOV3FIX3: Equation > Area */
       X_AREA,
       X_COUNT };

/* a point or vector: a heading, then x=, y=, z= (z empty: 2D) */
#define VEC(head, tag, d1) { head, F_HEAD, D_NONE, 0, d1, tag }, { "x=", F_NUM, D_NONE, 0, NULL, NULL }, \
    { "y=", F_NUM, D_NONE, 0, NULL, NULL }, { "z=", F_NUM, D_NONE, 1, NULL, NULL }
/* HOMES4: limits for an integral, both or neither */
#define LIMITS { "Limits (empty: none)", F_HEAD, D_NONE, 0, NULL, NULL }, \
    { "From=", F_NUM, D_NONE, 1, "From, To: the limits, in x\n(both empty: no limits, +c)", NULL }, \
    { "To=", F_NUM, D_NONE, 1, NULL, NULL }
#define PXY { "x=", F_EXPR, D_NONE, 0, "x, y: in T, as on the\nFunction tab", NULL }, \
    { "y=", F_EXPR, D_NONE, 0, NULL, NULL }
#define FX { "f(x)=", F_GIVEN, D_NONE, 0, "f(x): the polynomial typed in\nthe Polynomial editor", NULL }

static form_t const forms[X_COUNT] = {
    /* NOV2FIX3: coordinate geometry, fields as the question names them; any may be empty */
    [X_LINES] = { "Lines and Points", "Lines and Points", 4, {
        { "Point A=", F_EXPR, D_NONE, 1, "Point A: typed (x,y),\ne.g. (-6,15)" },
        { "Point B=", F_EXPR, D_NONE, 1, "Point B: a second point\n(empty: none)" },
        { "Line 1=", F_EQ, D_NONE, 1, "Line 1: typed as printed,\ne.g. 5x+3y=15 (y: ALPHA -)" },
        { "Line 2=", F_EQ, D_NONE, 1, "Line 2: a second line\n(empty: none)" } } },
    /* NOV3FIX3: the region between a curve and a line (AQA 7357/1 Jun21 Q10b, Jun22 Q14b), rows in the
       question's words; Line y= is a row only when Line: is y= (aform) */
    [X_AREA] = { "Area", "Area", 5, {
        { "Curve y=", F_EXPR, D_NONE, 0, "Curve: as printed, e.g. tan" SQ "x\n(TAN x" SQ ")" },
        { "From=", F_NUM, D_NONE, 0, "From, To: the x values at the\nends of the region" },
        { "To=", F_NUM, D_NONE, 0, NULL },
        { "Line:", F_CHOICE, D_NONE, 0, "Line: the region's other edge;\nThrough curve: the horizontal\nline meeting it at From and To", "x-axis|y=|Through curve at From and To" },
        { "Line y=", F_EXPR, D_NONE, 1, "Line y=: the line typed,\ne.g. 2x+1" } } },
    [X_TRIG] = { "Trig Solve", "Trig Solve", 3, {
        { "Eq:", F_EQ, D_NONE, 0, "Eq: the equation, in x or " THETA ",\ne.g. sin 2x=cos x" },
        { "From=", F_ANGLE, D_FROM, 0, "From: where the range starts" },
        { "To=", F_ANGLE, D_TO, 0, "To: where the range ends\n(" DEG " in Degree, rad in Radian)" } } },
    [X_SIMULT] = { "Simultaneous (Curves)", "Simultaneous Curves", 3, {
        { "Eq1:", F_EQ, D_NONE, 0, "Eq1: an equation in x and Y,\ne.g. Y=2x+1" },
        { "Eq2:", F_EQ, D_NONE, 0, "Eq2: the other one,\ne.g. x" SQ "+Y" SQ "=25" },
        { "Eq3:", F_EQ, D_NONE, 1, "Eq3: only for three letters;\nelse leave it empty" } } },
    [X_CIRCLE3] = { "Through 3 Points", "Circle: 3 Points", 6, {
        { "x" S1 "=", F_NUM, D_NONE, 0, "x" S1 ", y" S1 ": the first point" },
        { "y" S1 "=", F_NUM, D_NONE, 0, NULL },
        { "x" S2 "=", F_NUM, D_NONE, 0, "x" S2 ", y" S2 ": the second point" },
        { "y" S2 "=", F_NUM, D_NONE, 0, NULL },
        { "x" S3 "=", F_NUM, D_NONE, 0, "x" S3 ", y" S3 ": the third point" },
        { "y" S3 "=", F_NUM, D_NONE, 0, NULL } } },
    [X_CIRCLE] = { "From its Equation", "Circle: Equation", 1, {
        { "Eq:", F_EQ, D_NONE, 0, "Eq: the circle, in x and Y,\ne.g. x" SQ "+Y" SQ "-6x+4Y-12=0" } } },
    [X_SIGN] = { "Sign Change", "Sign Change", 3, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): a root is where f(x)=0,\ne.g. x" "\xe5\xc3" "-2x-5" },
        { "a=", F_NUM, D_NONE, 0, "a: one end of the interval" },
        { "b=", F_NUM, D_NONE, 0, "b: the other end" } } },
    /* PFIX3: Start as x0 or x1, as the question names the first value (AQA 7357/1 Jun25 Q15c starts at x0:
       its x3 is the third new value); the start's row and the Result rows are named from it.
       NOV1FIX2: Start as comes right after f(x), and EXE opens its list, so the start's row is named before the
       value is typed (AQA 7357/1 Jun23 Q13c: x0=0, find x3; the row "x1=" gave x3=0.7504, a wrong answer) */
    [X_NEWTON] = { "Newton-Raphson", "Newton-Raphson", 4, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): solves f(x)=0,\ne.g. x" "\xe5\xc3" "-2x-5" },
        { "Start as:", F_CHOICE, D_NONE, 0, "Start as: what the question\ncalls the first value, x" S0 " or x" S1, "x" S0 "|x" S1 },
        { "x" S0 "=", F_NUM, D_NONE, 0, "The first value (named as\nStart as says)" },
        { "Steps=", F_WHOLE, D_STEPS, 0, "Steps: how many new values\nafter the first, 1 to 20" } } },
    [X_FIXED] = { "Fixed-Point Iteration", "Fixed-Point", 4, {
        { "g(x)=", F_EXPR, D_NONE, 0, "g(x): the equation as x=g(x),\ne.g. the cube root of (2x+5)" },
        { "Start as:", F_CHOICE, D_NONE, 0, "Start as: what the question\ncalls the first value, x" S0 " or x" S1, "x" S0 "|x" S1 },
        { "x" S0 "=", F_NUM, D_NONE, 0, "The first value (named as\nStart as says)" },
        { "Steps=", F_WHOLE, D_STEPS, 0, "Steps: how many new values\nafter the first, 1 to 20" } } },
    /* NOV0FIX2: or the table's y values in place of f(x) (AQA 7357/1 Jun24 Q16); From, To as the question says */
    /* NOV2FIX1: Ordinates (AQA's word: "with 5 ordinates") and Strips, each kept one more / one fewer than the other */
    [X_TRAP] = { "Trapezium Rule", "Trapezium Rule", 6, {
        { "f(x)=", F_EXPR, D_NONE, 1, "f(x): the curve y=f(x)\n(empty: the y values below)" },
        { "y values=", F_EXPR, D_NONE, 1, "y values: a table's y row,\ne.g. -3,-2.943,-2.752,0" },
        { "From=", F_NUM, D_NONE, 0, "From: the first x (lower limit)" },
        { "To=", F_NUM, D_NONE, 0, "To: the last x (upper limit)" },
        { "Ordinates=", F_WHOLE, D_ORDS, 0, "Ordinates: how many x values\n(y values), 2 to 51" },
        { "Strips=", F_WHOLE, D_STRIPS, 0, "Strips: how many strips (n),\none fewer than the ordinates" } } },
    [X_VANGLE] = { "Angle Between Vectors", "Angle Between Vectors", 8, {
        VEC("Vector a", "a", "a: the first vector, its x, y, z\n(z empty: a 2D vector)"),
        VEC("Vector b", "b", "b: the second vector\nVARIABLE: a vector stored in\nthe Vector tab") } },
    [X_VMEET] = { "Lines Meet?", "Lines Meet?", 16, {
        VEC("Line 1: point a", "a", "Line 1 is r=a+" "\xe6\x4a" "b:\na: a point on it"),
        VEC("Line 1: direction b", "b", "b: its direction"),
        VEC("Line 2: point c", "c", "Line 2 is r=c+" "\xe6\x4b" "d:\nc: a point on it"),
        VEC("Line 2: direction d", "d", "d: its direction\nVARIABLE: a vector stored in\nthe Vector tab") } },
    [X_VPLANE] = { "Plane Through 3 Points", "Plane: 3 Points", 12, {
        VEC("Point P", "P", "P, Q, R: three points on the\nplane, each x, y, z\n(z empty: 0)"),
        VEC("Point Q", "Q", NULL),
        VEC("Point R", "R", "VARIABLE: a vector stored in\nthe Vector tab") } },
    [X_VDIST] = { "Point to Line Distance", "Distance to a Line", 12, {
        VEC("Point P", "P", "P: the point, its x, y, z\n(z empty: in 2D)"),
        VEC("Line: point A", "A", "The line is r=a+" "\xe6\x4a" "d:\nA: a point on it"),
        VEC("Line: direction d", "d", "d: its direction\nVARIABLE: a vector stored in\nthe Vector tab") } },
    [X_VTRI] = { "Triangle From Vectors", "Triangle From Vectors", 12, {
        VEC("Point A", "A", "A, B, C: the corners, each\nx, y, z (z empty: in 2D)"),
        VEC("Point B", "B", NULL),
        VEC("Point C", "C", "VARIABLE: a vector stored in\nthe Vector tab") } },
    /* WK1 */
    [X_VMAG] = { "Magnitude, Unit Vector", "Magnitude, Unit Vector", 5, {
        VEC("Vector a", "a", "a: the vector, its x, y, z\n(z empty: a 2D vector)"),
        { "Length=", F_NUM, D_NONE, 1, "Length: empty for |a| and the\nunit vector; a number for the\nvector that long along a", NULL } } },
    [X_VAB] = { "Distance AB", "Distance AB", 8, {
        VEC("Point A", "A", "A, B: the two points, each\nx, y, z (z empty: in 2D)"),
        VEC("Point B", "B", "VARIABLE: a vector stored in\nthe Vector tab") } },
    [X_VDIV] = { "Divide AB in m:n", "Divide AB in m:n", 10, {
        VEC("Point A", "A", "A, B: the ends of the line,\neach x, y, z (z empty: in 2D)"),
        VEC("Point B", "B", NULL),
        { "m=", F_NUM, D_NONE, 0, "m, n: P divides AB with\nAP:PB = m:n", NULL },
        { "n=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_VPAR] = { "Parallel Vectors: Find k", "Parallel: Find k", 8, {
        VEC("Vector u (with a letter)", "u", "u: its parts with a letter,\ne.g. x=2, y=K (ALPHA K)"),
        VEC("Vector v", "v", "v: the vector u is parallel to") } },
    [X_VPGRAM] = { "Parallelogram: 4th Corner", "Parallelogram ABCD", 12, {
        VEC("Point A", "A", "A, B, C: three corners of\nABCD, in order (z empty: 2D)"),
        VEC("Point B", "B", NULL),
        VEC("Point C", "C", "D is found") } },
    [X_DIVA] = { "By x-a", "Divide by (x-a)", 2, { FX,
        { "a=", F_NUM, D_NONE, 0, "a: divides by (x-a), e.g. 2\nfor (x-2), -3 for (x+3)", NULL } } },
    [X_DIVL] = { "By px+q", "Divide by (px+q)", 3, { FX,
        { "p=", F_NUM, D_NONE, 0, "p, q: divides by (px+q),\ne.g. p=2, q=-1 for (2x-1)", NULL },
        { "q=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_DIVQ] = { "By px" SQ "+qx+r", "Divide by (px" SQ "+qx+r)", 4, { FX,
        { "p=", F_NUM, D_NONE, 0, "p, q, r: divides by px" SQ "+qx+r,\ne.g. p=1, q=0, r=-1 for x" SQ "-1", NULL },
        { "q=", F_NUM, D_NONE, 0, NULL, NULL },
        { "r=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_FACTOR] = { "Factor Theorem", "Factor Theorem", 2, { FX,
        { "a=", F_NUM, D_NONE, 0, "a: is (x-a) a factor? e.g. 2\nfor (x-2), 1/2 for (2x-1)", NULL } } },
    [X_RPK] = { "k" AL, "New Roots k" AL, 2, { FX,
        { "k=", F_NUM, D_NONE, 0, "k: each new root is k times\nan old one: k" AL ", k" BE ", ...", NULL } } },
    [X_RPPLUS] = { AL "+k", "New Roots " AL "+k", 2, { FX,
        { "k=", F_NUM, D_NONE, 0, "k: each new root is an old\none plus k: " AL "+k, " BE "+k, ...", NULL } } },
    [X_RPINV] = { "1/" AL, "New Roots 1/" AL, 1, { FX } },
    [X_RPSQ] = { AL SQ, "New Roots " AL SQ, 1, { FX } },
    [X_MDET] = { "Determinant", "Determinant", 0, { { 0 } } },
    [X_MINV] = { "Inverse", "Inverse", 0, { { 0 } } },
    [X_DE1] = { "First Order", "First Order DE", 4, {
        { "dy/dx=", F_EXPR, D_NONE, 0, "dy/dx: what it equals, in x\nand Y, e.g. xY or x+Y", NULL },
        { "Starts at (empty: general)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "x=", F_NUM, D_NONE, 1, "x, y: a point the curve goes\nthrough, e.g. x=0, y=2", NULL },
        { "y=", F_NUM, D_NONE, 1, "Both empty: the general\nsolution, with a constant", NULL } } },
    [X_DE2] = { "Second Order", "Second Order DE", 8, {
        { "ay''+by'+cy=f(x)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "a=", F_NUM, D_NONE, 0, "a: the number in front of y''", NULL },
        { "b=", F_NUM, D_NONE, 0, "b: the number in front of y'", NULL },
        { "c=", F_NUM, D_NONE, 0, "c: the number in front of y", NULL },
        { "f(x)=", F_EXPR, D_NONE, 1, "f(x): the right-hand side,\ne.g. x or sin x; empty: 0", NULL },
        { "When x=0 (empty: general)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "y=", F_NUM, D_NONE, 1, "y, y': their values at x=0,\nboth or neither", NULL },
        { "y'=", F_NUM, D_NONE, 1, "Both empty: the general\nsolution, with A and B", NULL } } },
    [X_DESYS] = { "Two Equations", "Two Equations", 5, {
        { "dx/dT=", F_EXPR, D_NONE, 0, "dx/dT: in x and Y, e.g. x+2Y\n(T is the time)", NULL },
        { "dy/dT=", F_EXPR, D_NONE, 0, "dy/dT: in x and Y, e.g. 3x+2Y", NULL },
        { "When T=0 (empty: general)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "x=", F_NUM, D_NONE, 1, "x, y: their values at T=0,\nboth or neither", NULL },
        { "y=", F_NUM, D_NONE, 1, "Both empty: the general\nsolution, with A and B", NULL } } },
    [X_FPROP] = { "Proportional", "DE: Proportional", 7, {
        { "Amount:", F_EXPR, D_NONE, 0, "Amount: the letter for what\nchanges with time T, e.g. N", NULL },
        { "Rate:", F_CHOICE, D_NONE, 0, "Rate: proportional or\ninversely proportional to ...", "Proportional|Inversely proportional" },
        { "To:", F_EXPR, D_NONE, 0, "To: what the rate is\nproportional to, e.g. N", NULL },
        { "Amount is", F_CHOICE, D_NONE, 0, "Amount is: increasing or\ndecreasing with time", "Increasing|Decreasing" },
        { "To find K (empty: leave K)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "Amount=", F_NUM, D_NONE, 1, "Amount, Rate: an amount and\nhow fast it changes then", NULL },
        { "Rate=", F_NUM, D_NONE, 1, "(both empty: K stays a letter)", NULL } } },
    [X_FTANK] = { "Tank", "DE: Tank", 4, {
        { "Volume at start=", F_EXPR, D_NONE, 0, "Volume at start: the liquid\nin the tank when T=0", NULL },
        { "Flow in=", F_EXPR, D_NONE, 0, "Flow in, Flow out: liquid in\nand out per unit of time T", NULL },
        { "Flow out=", F_EXPR, D_NONE, 0, NULL, NULL },
        { "Salt in=", F_EXPR, D_NONE, 0, "Salt in: salt in per unit of\ntime (x: the salt in the tank)", NULL } } },
    [X_FFORCE] = { "Forces F=ma", "DE: Forces F=ma", 3, {
        { "Mass=", F_EXPR, D_NONE, 0, "Mass: in kg, e.g. 2", NULL },
        { "Forces:", F_EXPR, D_NONE, 0, "Forces: along the motion, added\n(against it: minus), e.g. 10-2V\nV: the velocity, x: the distance", NULL },
        { "Write as", F_CHOICE, D_NONE, 0, "Write as: the acceleration as", "dV/dT|V dV/dx|d" SQ "x/dT" SQ "|d(V" SQ ")/dx" } } },
    [X_FRATES] = { "Linked Rates", "DE: Linked Rates", 4, {
        { "Formula:", F_EQ, D_NONE, 0, "Formula: one quantity from\nanother, e.g. V=" PI "H" SQ " (letters)", NULL },
        { "Rate known for:", F_EXPR, D_NONE, 0, "Rate known for: the letter\nwhose rate is given, e.g. V", NULL },
        { "Its rate=", F_EXPR, D_NONE, 0, "Its rate: how fast it changes\nwith time T, e.g. 5", NULL },
        { "When:", F_EQ, D_NONE, 1, "When: a value, e.g. H=3\n(empty: in general)", NULL } } },
    [X_DTABLE] = { "Discrete (Table)", "Discrete (Table)", 5, {
        { "x", F_HEAD, D_NONE, 0, "x: each value X can take", NULL },
        { "P", F_HEAD, D_NONE, 0, "P(X=x): its probability (one\nletter such as K is found)\nTOOLS: fill from two Lists", NULL },
        /* G7: under the table: a probability in the question's own shape, P(1<=N<5) */
        { "Find:", F_CHOICE, D_NONE, 0, "Find: the probability, with <\nwhere the question has <", "P(From\x10X\x10To)|P(From\x10X<To)|P(From<X\x10To)|P(From<X<To)" },
        { "From=", F_NUM, D_NONE, 1, "From, To: its ends (empty: no\nend; both empty: none found)", NULL },
        { "To=", F_NUM, D_NONE, 1, NULL, NULL } } },
    [X_CPDF] = { "Continuous pdf", "Continuous pdf", 3, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): the pdf, e.g. Kx" SQ "\n(a letter such as K is found)", NULL },
        { "From=", F_NUM, D_NONE, 0, "From, To: the interval where\nf(x) is not 0", NULL },
        { "To=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_LEASTN] = { "Least n", "Least n", 2, {
        { "p=", F_NUM, D_NONE, 0, "p: the chance of a success\nin one trial", NULL },
        { "Target=", F_NUM, D_NONE, 0, "Target: P(at least one success)\nmust be more than this, e.g. 0.95", NULL } } },
    [X_RTH] = { "r-th Success", "r-th Success", 3, {
        { "r=", F_WHOLE, D_NONE, 0, "r: which success, e.g. 3 for\nthe 3rd", NULL },
        { "n=", F_WHOLE, D_NONE, 0, "n: the trial it happens on", NULL },
        { "p=", F_NUM, D_NONE, 0, "p: the chance of a success\nin one trial", NULL } } },
    /* HOMES4: Calculate > TOOLS */
    [X_ISUB] = { "By Substitution", "By Substitution", 5, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): what to integrate,\ne.g. 2x(x" SQ "+1)" "\xe5\xc3", NULL },
        { "u=", F_EXPR, D_NONE, 0, "u: the substitution, in x,\ne.g. x" SQ "+1", NULL },
        LIMITS } },
    [X_IPARTS] = { "By Parts", "By Parts", 5, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): what to integrate,\ne.g. x sin x or x ln x", NULL },
        { "u=", F_EXPR, D_NONE, 1, "u: the part to differentiate\n(empty: chosen for you)", NULL },
        LIMITS } },
    [X_IFORM] = { "Match a Form", "Match a Form", 4, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): what to integrate", NULL },
        { "From=", F_NUM, D_NONE, 0, "From, To: the limits", NULL },
        { "To=", F_NUM, D_NONE, 0, NULL, NULL },
        { "Form:", F_EXPR, D_NONE, 1, "Form: the answer's shape, with\nletters, e.g. K ln A or A+B" "\x86" "2\n(empty: the exact value)", NULL } } },
    [X_IMEAN] = { "Mean Value", "Mean Value", 4, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): the function", NULL },
        { "From=", F_NUM, D_NONE, 0, "From, To: the interval", NULL },
        { "To=", F_NUM, D_NONE, 0, NULL, NULL },
        { "Show it is=", F_NUM, D_NONE, 1, "Show it is: the answer the\nquestion gives (empty: none)", NULL } } },
    [X_IRMS] = { "RMS Value", "RMS Value", 4, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): the function", NULL },
        { "From=", F_NUM, D_NONE, 0, "From, To: the interval", NULL },
        { "To=", F_NUM, D_NONE, 0, NULL, NULL },
        { "Show it is=", F_NUM, D_NONE, 1, "Show it is: the answer the\nquestion gives (empty: none)", NULL } } },
    /* NOV1FIX2: the bracket as printed, any order and letters ((2x-3)^7, (2x+3/x)^6: AQA 7357/1 Jun23 Q1 made the
       novice turn (2x-3)^7 into a+bx), and one term with its coefficient (binterm's job, merged) */
    [X_BINOM] = { "Binomial", "Binomial Expansion", 4, {
        { "Bracket=", F_EXPR, D_NONE, 0, "Bracket: as printed, with its\npower, e.g. (2x-3)" "\xe5\xc7", NULL },
        { "Terms=", F_WHOLE, D_TERMS, 0, "Terms: how many terms, 1 to 12", NULL },
        { "One term (empty: none)", F_HEAD, D_NONE, 0, NULL, NULL },
        { "Power of x=", F_NUM, D_NONE, 1, "Power of x: one term and its\ncoefficient, e.g. 7 for the x" "\xe5\xc7" "\nterm (empty: the expansion)", NULL } } },
    [X_BTERM] = { "One Term", "One Term", 2, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): a bracket to a power,\ne.g. (2x+1/x)" "\xe5\xc3", NULL },
        { "Power of x=", F_NUM, D_NONE, 0, "Power of x: the term wanted,\ne.g. 2 for the x" SQ " term", NULL } } },
    [X_MACL] = { "Maclaurin", "Maclaurin Series", 2, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): the function,\ne.g. sin 3x or ln(1+x)", NULL },
        { "Up to power=", F_WHOLE, D_POWER, 0, "Up to power: the last power\nof x kept, 1 to 12", NULL } } },
    [X_KNOWN] = { "From Known Results", "From Known Results", 3, {
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): built from known series,\ne.g. ln(1+2x) or 1/(1-2x)", NULL },
        { "Up to power=", F_WHOLE, D_POWER, 0, "Up to power: the last power\nof x kept, 1 to 8", NULL },
        { "Estimate at x=", F_NUM, D_NONE, 1, "Estimate at x: a small x to put\nin, e.g. 0.02 (empty: none)", NULL } } },
    [X_SMALL] = { "Small Angles", "Small Angles", 1, {          /* PFIX1 */
        { "f(x)=", F_EXPR, D_NONE, 0, "f(x): with sin, cos, tan of kx,\ne.g. (4+sin 5x-3cos 2x)/(1+2tan x)\n(x small, in radians)", NULL } } },
    [X_RFORM] = { "R Form", "R Form", 4, {
        { "a sin x+b cos x", F_HEAD, D_NONE, 0, NULL, NULL },
        { "a=", F_NUM, D_NONE, 0, "a, b: the numbers in\na sin x+b cos x", NULL },
        { "b=", F_NUM, D_NONE, 0, NULL, NULL },
        { "Form:", F_CHOICE, D_NONE, 0, "Form: the one the question\nasks for (Best fit: " AL " acute)", "Best fit|R sin(x+" AL ")|R sin(x-" AL ")|R cos(x+" AL ")|R cos(x-" AL ")" } } },
    [X_SHOW] = { "Show That", "Show That", 2, {
        { "Start:", F_EXPR, D_NONE, 0, "Start: what to begin with,\ne.g. sin 2x/(1+cos 2x)", NULL },
        { "Target:", F_EXPR, D_NONE, 0, "Target: what to show it\nequals, e.g. tan x", NULL } } },
    [X_VERIFY] = { "Identity Check", "Identity Check", 2, {
        { "Left side:", F_EXPR, D_NONE, 0, "Left side, Right side: is one\nequal to the other for every x?", NULL },
        { "Right side:", F_EXPR, D_NONE, 0, "e.g. sin" SQ "x+cos" SQ "x and 1", NULL } } },
    [X_CIS] = { "Geometric", "Complex Series", 3, {
        { "Term=", F_EXPR, D_NONE, 0, "Term: the k-th term of C or S,\nin K and x: a number to the\npower K times cos Kx or sin Kx", NULL },
        { "From k=", F_NUM, D_FROM, 0, "From k: the first k (empty: 0)", NULL },
        { "To k=", F_NUM, D_NONE, 1, "To k: the last k, e.g. N\n(empty: it goes on for ever)", NULL } } },
    [X_CISBIN] = { "With nCr", "Complex Series: nCr", 2, {
        { "Term=", F_EXPR, D_NONE, 0, "Term: what each nCk multiplies,\nin K and x, e.g. cos Kx", NULL },
        { "n=", F_NUM, D_NONE, 0, "n: k goes from 0 to n,\ne.g. 5 or N", NULL } } },
    [X_SUMS] = { "Series Sum", "Series Sum", 3, {
        { "Term=", F_EXPR, D_NONE, 0, "Term: the r-th term, in R,\ne.g. R" SQ " or 2R-1", NULL },
        { "From r=", F_NUM, D_ONE, 0, "From r: the first r (empty: 1)", NULL },
        { "To r=", F_NUM, D_NONE, 0, "To r: the last r, e.g. 20 or N", NULL } } },
    [X_INDUCT] = { "Induction", "Proof by Induction", 2, {
        { "Term=", F_EXPR, D_NONE, 0, "Term: the r-th term, in R,\ne.g. R" SQ, NULL },
        { "Sum to n=", F_EXPR, D_NONE, 0, "Sum to n: the formula to prove,\nin N, e.g. N(N+1)(2N+1)/6", NULL } } },
    [X_LINMOD] = { "Linearise a Model", "Linearise a Model", 5, {
        { "Model:", F_CHOICE, D_NONE, 0, "Model: power, y=a times x to\nthe n, or exponential, y=a times\nb to the x", "Power, log y on log x|Exponential, log y on x" },
        { "x" S1 "=", F_NUM, D_NONE, 0, "x" S1 ", y" S1 ": one point of the data", NULL },
        { "y" S1 "=", F_NUM, D_NONE, 0, NULL, NULL },
        { "x" S2 "=", F_NUM, D_NONE, 0, "x" S2 ", y" S2 ": another point", NULL },
        { "y" S2 "=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_TRANSF] = { "Transformation", "Transformation", 2, {
        { "From:", F_CHOICE, D_NONE, 0, "From: the first graph, y=f(x)", NULL },
        { "To:", F_CHOICE, D_NONE, 0, "To: the graph it becomes,\ny=g(x)", NULL } } },
    [X_RANGE] = { "Range", "Range", 3, {
        { "Graph:", F_CHOICE, D_NONE, 0, "Graph: which function", NULL },
        { "From=", F_NUM, D_ALLX, 1, "From, To: the values of x\n(empty: all real x that way)", NULL },
        { "To=", F_NUM, D_ALLX, 1, NULL, NULL } } },
    [X_PCART] = { "Cartesian", "Parametric: Cartesian", 4, { PXY,         /* PFIX4: the T range decides a root's sign */
        { "For T from=", F_NUM, D_NONE, 1, "For T from, to: the range of T\nthe question gives (empty: none)", NULL },
        { "to=", F_NUM, D_NONE, 1, NULL, NULL } } },
    [X_PAREA] = { "Area", "Parametric: Area", 4, { PXY,
        { "From T=", F_NUM, D_NONE, 0, "From T, To T: the values of T\nat the ends", NULL },
        { "To T=", F_NUM, D_NONE, 0, NULL, NULL } } },
    [X_PDIFF] = { "dy/dx", "Parametric: dy/dx", 3, { PXY,
        { "At T=", F_NUM, D_NONE, 1, "At T: a value of T for the\ngradient and the point (empty: none)", NULL } } },
    [X_INVERSE] = { "Inverse", "Inverse Function", 1, {           /* PFIX2 */
        { "Graph:", F_CHOICE, D_NONE, 0, "Graph: the function f whose\ninverse is wanted", NULL } } },
    [X_COMPOSE] = { "Composite", "Composite Function", 2, {       /* PFIX2 */
        { "Outer (g):", F_CHOICE, D_NONE, 0, "Outer, g: the one done second.\ngf(x) means g(f(x))", NULL },
        { "Inner (f):", F_CHOICE, D_NONE, 0, "Inner, f: the one done first,\nput in place of x in g", NULL } } },
};
static form_t aform;                    /* NOV3FIX3: Area, with Line y= only when Line: is y= */
static void area_rows(void);
static form_t tform;                    /* HOMES4: Transformation and Range, with the graphs as the options */
static char transf_rev[620], transf_note[64];     /* UX7: Transformation the other way round */
static bool transf_reversed, transf_trig;
/* UX7: "(60, 4)" -> "(60°, 4)": a degree sign after a vector's first entry */
static void deg_first(expr_t *e)
{
    if(!e) return;
    int depth = 0;
    for(int k = 0; k < e->n; k++) {
        if(e->it[k].kind != IT_CHAR) continue;
        if(e->it[k].code == '(') depth++;
        else if(e->it[k].code == ')') depth--;
        else if(e->it[k].code == ',' && depth == 1) { cursor_t c = { e, k }; m2_insert_string(&c, "\x9c"); return; }
    }
}
static char ttag[640];
static int tmap[20];                    /* option -> Graph&Table row */

static char const *const type_name[XQ_NTYPES] = { "Trig Solve", "Simultaneous (Curves)", "Circle", "Numerical Methods",
    "Lines and Points", "Area", "Differential Equation" };     /* NOV3FIX3: Area */     /* NOV2FIX3: Lines and Points before DE (DE stays last: UP from Simultaneous) */

char const *xq_type_name(int k) { return type_name[k]; }

/* Pictures in the style of Casio's (black, the constants blue), drawn as text */
void xq_type_icon(int k, int x, int y, bool lit)
{
    uint16_t fg = lit ? OS_WHITE : OS_BLACK, bl = lit ? 0x7bff : EQ_BLUE;
    if(k == 0) {
        int e = eq_put(x + 8, y + 15, OSF_MENU, fg, "sin x=");
        eq_put(e, y + 15, OSF_MENU, bl, "a");
    }
    else if(k == 1) {
        int e = eq_put(x + 10, y + 6, OSF_MENU, fg, "y=");
        e = eq_put(e, y + 6, OSF_MENU, bl, "a");
        eq_put(e, y + 6, OSF_MENU, fg, "x");
        e = eq_put(x + 10, y + 25, OSF_MENU, fg, "xy=");
        eq_put(e, y + 25, OSF_MENU, bl, "b");
    }
    else if(k == 2) {
        /* a circle of radius 15 and its centre */
        int cx = x + 42, cy = y + 24, r = 15;
        for(int i = -r; i <= r; i++) {
            int j = (int)lround(sqrt((double)(r * r - i * i)));
            eq_bar(cx + i, cy - j, cx + i, cy - j, fg);
            eq_bar(cx + i, cy + j, cx + i, cy + j, fg);
            eq_bar(cx - j, cy + i, cx - j, cy + i, fg);
            eq_bar(cx + j, cy + i, cx + j, cy + i, fg);
        }
        eq_bar(cx - 1, cy - 1, cx + 1, cy + 1, bl);
    }
    else if(k == 6) {
        /* dy over dx, then =f(x) */
        eq_put(x + 8, y + 4, OSF_MENU, fg, "dy");
        eq_bar(x + 6, y + 23, x + 30, y + 23, fg);
        eq_put(x + 8, y + 26, OSF_MENU, fg, "dx");
        int e = eq_put(x + 34, y + 15, OSF_MENU, fg, "=");
        eq_put(e, y + 15, OSF_MENU, bl, "f");
    }
    else if(k == 5) {
        /* NOV3FIX3: a curve over a line, the region between them shaded */
        for(int i = 0; i <= 44; i++) {
            int yc = y + 12 + (i - 22) * (i - 22) / 22;
            if(i >= 8 && i <= 36) eq_bar(x + 20 + i, yc + 1, x + 20 + i, y + 34, bl);
            eq_bar(x + 20 + i, yc, x + 20 + i, yc, fg);
        }
        eq_bar(x + 18, y + 35, x + 66, y + 35, fg);
    }
    else if(k == 4) {
        /* NOV2FIX3: a line through two points */
        for(int i = 0; i <= 40; i++) eq_bar(x + 22 + i, y + 36 - i * 3 / 5, x + 22 + i, y + 36 - i * 3 / 5, fg);
        eq_bar(x + 29, y + 30, x + 32, y + 33, bl);
        eq_bar(x + 51, y + 17, x + 54, y + 20, bl);
    }
    else {
        int e = eq_put(x + 4, y + 15, OSF_MENU, fg, "x=g(");
        e = eq_put(e, y + 15, OSF_MENU, fg, "x");
        eq_put(e, y + 15, OSF_MENU, fg, ")");
    }
}

//--- State ------------------------------------------------------------------------------

static expr_t *fx[X_COUNT][MAXF];       /* the typed fields (NULL: empty), kept while CG100+ runs */
static form_t const *form;
static expr_t **fv;                     /* its fields */
static int which, line, off;
static expr_t *given;                   /* HOMES2: F_GIVEN's f(x), as shown */
static char given_ascii[400];           /* ... and as the commands read it */
static char given_name[2];              /* HOMES2: the matrix's letter (With Letters) */
static expr_t *given_grid;              /* ... and its cells, for the Working's first row */
static char a[MAXF][200];               /* the fields as the commands read them */
static uint8_t ch[X_COUNT][MAXF];       /* HOMES3: F_CHOICE's option (NOV1FIX2: Start as x0 at first; EXE opens its list) */
static void area_rows(void) { aform = forms[X_AREA]; aform.nf = ch[X_AREA][3] == 1 ? 5 : 4; }
/* PFIX3: a field's name; the iterations' start row is named from Start as (x0= or x1=) */
static char const *fname(field_t const *f)
{
    if((which == X_NEWTON || which == X_FIXED) && form == &forms[which] && f == &form->f[2]) return ch[which][1] ? "x" S1 "=" : "x" S0 "=";
    return f->name;
}
static bool in_dist;                    /* HOMES3: opened from Distribution (its tabs) */
static bool force_lower;                /* HOMES3: one row's letters in lower case (m in the auxiliary equation) */
/* HOMES3: Form a DE's equation for First Order (X_DE1F): its letters, and f in them */
static form_t fform;
static char f_lab[3][16];
static int f_dep, f_ind;
static expr_t *f_rhs;
static bool f_ok, want_solve;
/* HOMES3: Discrete (Table): x and P(X=x) in two columns */
#define TMAX 20
static expr_t *tcell[TMAX][2];
static int tcol;

/* HOMES3: the DE types keep their letters as typed (A, B, K are constants; y is Y) */
static bool caps(void) { return which >= X_DE1 && which <= X_FRATES; }
static bool is_de(void) { return which >= X_DE1 && which <= X_DE1F; }
static bool is_formed(void) { return which >= X_FPROP && which <= X_FRATES; }
/* HOMES4: opened from Calculate > TOOLS (OK on the Result puts the answer in the line) */
static bool calcx(void) { return which >= X_ISUB && which <= X_CISBIN; }
static expr_t *paste_x, *paste_d;       /* what OK puts in the Calculate line (NULL: the first row) */
static expr_t *pasted;                  /* set by OK: for xq_calc's caller */
static bool show_asc;                   /* a series: rising powers, 1+3x+3x² (as Calculate) */

/* F_CHOICE: option k of tag */
static void choice_text(field_t const *f, int k, char *out, int size)
{
    char const *s = f->tag;
    while(k-- > 0 && strchr(s, '|')) s = strchr(s, '|') + 1;
    char const *e = strchr(s, '|');
    int n = e ? (int)(e - s) : (int)strlen(s);
    if(n >= size) n = size - 1;
    memcpy(out, s, n);
    out[n] = 0;
}
static int choice_count(field_t const *f)
{
    int n = 1;
    for(char const *s = f->tag; *s; s++) n += *s == '|';
    return n;
}

typedef struct {
    char lab[64];               /* Casio codes */
    expr_t *x, *d;              /* exact, decimal (NULL: the same); both NULL: a line of text */
    bool blue;
    char const *unit;           /* after the value ("" none) */
    bool wrap;                  /* UX9: a headline sentence: wrapped in the Working's font, never scrolled */
} row_t;
static row_t rows[MAXR];
static int nrows, res_first, res_shown;
static int res_head = -1, res_hx;
#define RES_X 18                        /* UX9: the Result tab's left edge and width */
#define RES_W (at_right(374) - RES_X)      /* UX9: the headline's rows (-1: up to the first note), LEFT/RIGHT's offset */
static bool res_more, res_dec, any_dec;
static char const *res_unit = "";
static expr_t **work_rows;
static int work_n;
static expr_t *work_q;

static void free_results(void)
{
    for(int i = 0; i < nrows; i++) { m2_free(rows[i].x); m2_free(rows[i].d); rows[i].wrap = false; }
    nrows = 0;
    res_head = -1;
    res_hx = 0;
    for(int i = 0; i < work_n; i++) m2_free(work_rows[i]);
    free(work_rows);
    work_rows = NULL;
    work_n = 0;
    m2_free(work_q);
    work_q = NULL;
    m2_free(paste_x); m2_free(paste_d);
    paste_x = paste_d = NULL;
}

/* NOV2FIX1: Trapezium: Ordinates typed sets Strips (one fewer), and the other way; emptied: both back to 5 and 4 */
static int trap_strips;                 /* the strips of the last Execute (the result's "Ordinates: 5, Strips: 4") */
static void trap_sync(int i)
{
    int o = i == 4 ? 5 : 4;
    m2_free(fv[o]);
    fv[o] = NULL;
    if(!fv[i]) return;
    char t[24];
    m2_to_ascii(fv[i], t, sizeof t);
    char *end;
    long n = strtol(t, &end, 10);
    if(*end || end == t) return;        /* (not a whole number: Execute says so) */
    n += i == 4 ? -1 : 1;
    fv[o] = m2_new(NULL, 0, false);
    cursor_t c = { fv[o], 0 };
    snprintf(t, sizeof t, "%ld", n);
    m2_insert_string(&c, t);
}

/* NOV3FIX1: Trig Solve with an end typed in π (AQA 7357/1 Jun21 Q8b: 0 < θ < 2π): radians for this solve,
   whatever the angle unit (2π was read as 2π degrees: "No Solution") */
static bool trig_pi(void)
{
    if(which != X_TRIG || !fv || !os_extras) return false;     /* (+ off: the plain OS's way, as before) */
    for(int i = 1; i <= 2; i++) {
        if(!fv[i]) continue;
        char t[80];
        m2_to_ascii(fv[i], t, sizeof t);
        if(strstr(t, "pi")) return true;
    }
    return false;
}

/* an empty field's value, as shown and as given to the command */
static char const *default_shown(field_t const *f)
{
    if(f->def == D_TO && trig_pi()) return "2" PI;
    if(f->def == D_FROM) return "0";
    if(f->def == D_TO) return ev_angle == ANGLE_DEG ? "360" : ev_angle == ANGLE_GRA ? "400" : "2" PI;
    if(f->def == D_STEPS) return "4";
    if(f->def == D_STRIPS) return "4";
    if(f->def == D_ORDS) return "5";
    if(f->def == D_TERMS) return "4";
    if(f->def == D_POWER) return "3";
    if(f->def == D_ONE) return "1";
    return NULL;
}
static char const *default_ascii(field_t const *f)
{
    if(f->def == D_TO && trig_pi()) return "2pi";
    if(f->def == D_TO) return ev_angle == ANGLE_DEG ? "360" : ev_angle == ANGLE_GRA ? "400" : "2pi";
    return default_shown(f);
}
static char const *unit_of(field_t const *f)
{
    if(f->kind != F_ANGLE) return "";
    if(trig_pi()) return "rad";
    return ev_angle == ANGLE_DEG ? DEG : ev_angle == ANGLE_GRA ? "gra" : "rad";
}

static int put_label(int x, int y, char const *s, uint16_t fg);

//--- Setup ------------------------------------------------------------------------------

static void put_unit(int y, uint16_t fg, char const *u)
{
    if(u[0]) eq_put(at_right(358) - os_text_width(OSF_MENU, u), y + 3, OSF_MENU, fg, u);
}

/* PERF2: the height of a row being typed in: 24, or as tall as a fraction (or another tall
   template) typed in it needs, so that the rows under it move down instead of being drawn over */
static int edit_h(expr_t const *e)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    return up > 6 || down > 24 ? up + (down > 24 ? down : 24) + 2 : 24;     /* (a power's few rows above fit, as before) */
}

/* The line being typed, in its row (top, rh: edit_h) between x and x1: it scrolls sideways
   to keep the cursor in view and draws nothing outside the row (PERF2: it was drawn on a
   white patch over the rows above and below, and ran off the right edge) */
static void draw_typed(expr_t const *e, cursor_t const *c, int x, int top, int rh, int x1)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    field_line(e, c, x, x1, rh > 24 ? top + 1 + up : top, rh > 24 ? top : top - up, top + rh - 1);
}

static void pencil_at(int y)
{
    static uint16_t const pr[15] = { 0x0018, 0x003c, 0x001e, 0x00ce, 0x01e4, 0x03f0, 0x07f0,
        0x0fe0, 0x1fc0, 0x3f80, 0x7f00, 0xfe00, 0xfc00, 0xf800, 0xf000 };
    for(int j = 0; j < 15; j++)
        for(int i = 0; i < 15; i++)
            if((pr[j] >> (15 - i)) & 1) eq_bar(at_right(362 + i), y + 4 + j, at_right(362 + i), y + 4 + j, OS_WHITE);
}

static void scroll_bar(int first, int shown, int total)
{
    int track = at_bottom(192) - VALUE_Y;
    int y0 = VALUE_Y + track * first / total, y1 = VALUE_Y + track * (first + shown) / total - 1;
    eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
    eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
}

extern bopti_image_t img_dist_tabs_setup, img_dist_tabs_results;
/* the Equation app's tabs, or Distribution's (HOMES3) */
static void tabs(bool result)
{
    if(in_dist) os_tabs(result ? &img_dist_tabs_results : &img_dist_tabs_setup);
    else eq_tab_bar(result ? TB_SOLVED : TB_SETUP);
}

static void draw_table(expr_t const *edit, cursor_t const *cur);
static bool pick_choice(int fi);
void dist_blank(void);                  /* dist.c: white, with Distribution's status bar */
static void xblank(void) { if(in_dist) dist_blank(); else eq_blank(); }

/* UX9: a row with a fraction in it (n=1/2) is as tall as the fraction in the small font needs,
   so that it no longer runs into the rows above and below; every other row 24 */
static expr_t *small_field(int i)
{
    if(i >= form->nf || !fv[i]) return NULL;
    int w, up, down;
    m2_measure(fv[i], &w, &up, &down);
    if(!(up > 0 || down > 24)) return NULL;
    if(which < X_DE1 && !(up > 6 || down > 24)) return NULL;     /* PERF2: a fraction in every form (a power as before) */
    expr_t *sm = m2_copy(fv[i], NULL, 0);
    if(sm) m2_set_small(sm);
    return sm;
}
static expr_t const *row_edit;      /* PERF2: the line being typed (row_h of the lit line) */
static int row_h(int i)
{
    if(row_edit && i == line) return edit_h(row_edit);
    expr_t *sm = small_field(i);
    if(!sm) return 24;
    int w, up, down;
    m2_small_mid = true;
    m2_measure(sm, &w, &up, &down);
    m2_small_mid = false;
    m2_free(sm);
    return up + down > 24 ? up + down + 2 : 24;      /* x cubed fits its 24 rows as before; 1/2 does not */
}
static int row_y(int i)
{
    int y = 0;
    for(int j = 0; j < i; j++) y += row_h(j);
    return y;
}
/* UX9: a model line with a power, "(a+bx)^n", in the small maths font (blue), as the heading's text */
static void head_maths(char const *s, int x, int y)
{
    expr_t *e = m2_new(NULL, 0, false);
    if(!e) return;
    cursor_t c = { e, 0 };
    char t[40];
    char const *p = strchr(s, '^');
    int n = p ? (int)(p - s) : (int)strlen(s);
    if(n >= (int)sizeof t) n = sizeof t - 1;
    memcpy(t, s, n);
    t[n] = 0;
    m2_insert_string(&c, t);
    if(p) { m2_insert_pow(&c, NULL); m2_insert_string(&c, p + 1); }
    m2_set_small(e);
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    m2_draw_color(e, x, y + (24 - up - down) / 2 + up, EQ_BLUE);
    m2_free(e);
}

static void draw_setup_with(expr_t const *edit, cursor_t const *cur)
{
    if(which == X_DTABLE) { draw_table(edit, cur); return; }
    xblank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, form->title);
    row_edit = edit;
    int nf = form->nf, edit_x = 0, edit_y = 0, edit_top = 0, edit_rh = 24;
    if(row_y(line) < off) off = row_y(line);
    int next = row_y(line < nf ? line + 2 : line + 1);
    if(next - off > WINDOW) off = next - WINDOW;
    for(int i = 0; i <= nf; i++) {
        int y = VALUE_Y + row_y(i) - off, rh = row_h(i);
        if(y < VALUE_Y || y + rh > VALUE_Y + WINDOW) continue;
        y += (rh - 24) / 2;             /* UX9: a row as tall as its fraction: its label in the middle */
        bool lit = i == line && !edit;
        if(i == nf) {
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, lit ? 24 : 0, 90, 24, DIMAGE_NONE);
            continue;
        }
        field_t const *f = &form->f[i];
        if(f->kind == F_HEAD) { if(strchr(f->name, '^')) head_maths(f->name, 6, y); else eq_put(6, y + 3, OSF_MENU, EQ_BLUE, f->name); continue; }
        if(f->kind == F_GIVEN) {
            int gx = put_label(18, y, f->name, OS_BLACK);
            if(given) {
                m2_clip_x(gx, at_right(377));
                m2_draw_color(given, gx, y, OS_BLACK);
                m2_clip_x(-1000, 1000);
            }
            continue;
        }
        uint16_t fg = lit ? OS_WHITE : OS_BLACK;
        if(lit) eq_bar(0, y - (rh - 24) / 2, at_right(378), y - (rh - 24) / 2 + rh - 1, OS_BLACK);
        int x = put_label(18, y, fname(f), fg);
        if(f->kind == F_EQ || f->kind == F_EXPR) x += 6;
        if(edit && i == line) { edit_x = x; edit_y = y; edit_top = y - (rh - 24) / 2; edit_rh = rh; continue; }
        if(f->kind == F_CHOICE) {
            char t[40];
            choice_text(f, ch[which][i], t, sizeof t);
            eq_put(x + 6, y + 3, OSF_MENU, fg, t);
            if(lit) pencil_at(y);
            continue;
        }
        if(fv[i]) {
            m2_clip_x(x, at_right(f->kind == F_ANGLE ? 340 : 358));
            int w, up, down;
            m2_measure(fv[i], &w, &up, &down);
            expr_t *sm = (which >= X_DE1 ? up > 0 || down > 24 : up > 6 || down > 24) ? m2_copy(fv[i], NULL, 0) : NULL;
            if(sm) {
                /* HOMES3: a fraction in a field in the small font, so that it fits its row */
                m2_set_small(sm);
                m2_small_mid = true;            /* NOV0FIX1 */
                m2_measure(sm, &w, &up, &down);
                m2_draw_color(sm, x, y + (24 - up - down) / 2 + up, fg);
                m2_small_mid = false;
                m2_free(sm);
            }
            else m2_draw_color(fv[i], x, y, fg);
            m2_clip_x(-1000, 1000);
        }
        else if(default_shown(f)) eq_put(x, y, OSF_MATH, fg, default_shown(f));
        else if(f->def == D_ALLX) os_text(x, y + 4, OSF_MENU, lit ? fg : 0x8410, "(empty: all real x)");      /* PFIX2 */
        else if(which == X_AREA && ch[X_AREA][3] == 1 && (i == 1 || i == 2)) os_text(x, y + 4, OSF_MENU, lit ? fg : 0x8410, "(empty: where they meet)");     /* NOV4FIX1 */
        else if(!f->optional) eq_put(x, y, OSF_MATH, fg, "?");
        put_unit(y, fg, unit_of(f));
        if(lit) pencil_at(y);
    }
    if(edit && edit_y) draw_typed(edit, cur, edit_x, edit_top, edit_rh, at_right(377));
    if(row_y(nf + 1) > WINDOW) scroll_bar(off, WINDOW, row_y(nf + 1));     /* (in rows of 24 as before when every row is) */
    row_edit = NULL;
    tabs(false);
}

static void draw_setup(void) { draw_setup_with(NULL, NULL); }

/* HOMES2: a row the lit bar can stop on (headings and f(x) are not fields) */
static bool selectable(int i) { return i >= form->nf || (form->f[i].kind != F_HEAD && form->f[i].kind != F_GIVEN); }
static void move_line(int d)
{
    int lines = form->nf + 1;
    do line = (line + lines + d) % lines; while(!selectable(line));
}
static bool is_vector_form(void) { return which >= X_VANGLE && which <= X_VPGRAM; }

/* HOMES2: VARIABLE on a point's rows: a vector stored in the Vector tab fills its x, y, z */
static void pick_vector(void)
{
    int head = line;
    while(head >= 0 && (head >= form->nf || form->f[head].kind != F_HEAD)) head--;
    if(head < 0) return;
    popitem_t it[26];
    char names[26][6];
    int slot[26], n = 0;
    vars_init();
    for(int i = 0; i < 26; i++) {
        int rw, cl;
        if(!mat_var_dim(MAT_SLOT(true, i), &rw, &cl) || rw * cl < 2 || rw * cl > 3 || (rw != 1 && cl != 1)) continue;
        snprintf(names[n], sizeof names[n], "Vct%c", 'A' + i);
        it[n] = (popitem_t){ names[n], NULL, 0 };
        slot[n++] = i;
    }
    if(!n) { eq_error("No Vector Stored", "Store one in the Vector tab", draw_setup); return; }
    int r = popup_list("Vector", it, n, 0, draw_setup);
    if(r < 0) return;
    int rw, cl;
    mat_var_dim(MAT_SLOT(true, slot[r]), &rw, &cl);
    for(int k = 0; k < 3; k++) {
        expr_t **f = &fv[head + 1 + k];
        m2_free(*f);
        *f = NULL;
        if(k >= rw * cl) continue;
        value_t v = mat_var_get(MAT_SLOT(true, slot[r]), rw == 1 ? 0 : k, rw == 1 ? k : 0);
        *f = m2_new(NULL, 0, false);
        if(*f) ev_show(v, v.exact ? 1 : 2, *f);
    }
}

/* UX8: forms whose number fields only take numbers (no letter n or K in them): a stored
   variable there means its value */
static bool numeric_form(void)
{
    return which == X_TRIG || which == X_CIRCLE3 || (which >= X_SIGN && which <= X_TRAP)
        || (which >= X_VANGLE && which <= X_VPGRAM && which != X_VPAR) || (which >= X_ISUB && which <= X_IRMS) || which == X_LINMOD;
}

//--- UX8: one f(x) for a family of screens ---------------------------------------------------
/* Numerical Methods' f(x) screens (Sign Change, Newton-Raphson, Trapezium Rule) share one f(x),
   and Integration Methods' five screens theirs: each starts from the last one typed in any of
   them (shown filled; AC or DEL clears). Fixed-Point's g(x) is another function (x=g(x)), so
   it keeps its own. Saved with the app state (SAVE1's records). */
static expr_t *shared_fx[2];
static bool shared_loaded;
#define XQ_STATE 1
static int family(int w)
{
    if(w == X_SIGN || w == X_NEWTON || w == X_TRAP) return 0;
    if(w >= X_ISUB && w <= X_IRMS) return 1;
    return -1;
}
static void shared_save(void)
{
    vpack_t w;
    vp_begin(&w, XQ_STATE);
    vp_expr(&w, shared_fx[0]);
    vp_expr(&w, shared_fx[1]);
    vp_end(&w, VA_APP_XEQX);
}
static void shared_load(void)
{
    if(shared_loaded) return;
    shared_loaded = true;
    vread_t r;
    if(!vr_begin(&r, VA_APP_XEQX, XQ_STATE)) return;
    expr_t *a = vr_expr(&r), *b = vr_expr(&r);
    if(!vr_done(&r)) { if(a) m2_free(a); if(b) m2_free(b); return; }
    shared_fx[0] = a;
    shared_fx[1] = b;
}
/* field i of the open form was typed or cleared: the family's f(x) follows it */
static void shared_put(int i)
{
    int fam = family(which);
    if(fam < 0 || i != 0 || form != &forms[which]) return;
    m2_free(shared_fx[fam]);
    shared_fx[fam] = fv[0] ? m2_copy(fv[0], NULL, 0) : NULL;
    shared_save();
}

/* The line being typed, behind the field editor's popups (Catalog, Variable) */
static expr_t const *typing_e;
static cursor_t const *typing_c;
static void draw_typing(void) { draw_setup_with(typing_e, typing_c); }

/* Type on the lit line; first: the key pressed, or -1 to edit what is there (UX8: the value
   shown, a default too, with the cursor at the end). An empty line empties the field.
   Keys: field_type (catalog.h), the one field editor. True: HOME */
static bool enter(int first)
{
    field_t const *f = line < form->nf ? &form->f[line] : NULL;
    expr_t *e = fv[line] && first < 0 ? m2_copy(fv[line], NULL, 0) : m2_new(NULL, 0, false);
    if(!e) return false;
    cursor_t c = { e, first < 0 ? e->n : 0 };
    char before[64] = "";
    if(first < 0 && !fv[line] && f && default_shown(f)) {
        m2_insert_string(&c, default_shown(f));
        m2_to_ascii(e, before, sizeof before);
    }
    typing_e = e;
    typing_c = &c;
    field_printed = true;               /* NOV0FIX1: printed notation (printed.c) */
    if(first >= 0) {
        field_type(&c, first, draw_typing);
        if(field_popup_key(first) && m2_empty(e)) { m2_free(e); field_printed = false; return false; }   /* nothing picked */
    }
    bool home = false;
    while(1) {
        draw_setup_with(e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            pn_close(e);                /* NOV0FIX1: drawn with the brackets it was read with */
            char now[64] = "";
            if(before[0]) m2_to_ascii(e, now, sizeof now);
            m2_free(fv[line]);
            /* a default left as it was stays the default (To= follows the angle unit) */
            fv[line] = m2_empty(e) || (before[0] && !strcmp(now, before)) ? NULL : m2_copy(e, NULL, 0);
            shared_put(line);
            if(which == X_TRAP && (line == 4 || line == 5)) trap_sync(line);
            if(which == X_TRAP && line == 4) line = 5;      /* (Strips follows it: EXE goes on to Execute) */
            if(line < form->nf) do line++; while(!selectable(line));
            break;
        }
        if(k == K_HOME) home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        field_type(&c, k, draw_typing);
    }
    field_printed = false;
    m2_free(e);
    return home;
}

//--- Input Descriptions -------------------------------------------------------------------

/* Distribution's panel: five lines over an OK row; UP and DOWN move a line */
static void descriptions(void)
{
    static char text[24][48];
    int n = 0, top = 0;
    for(int i = 0; i < form->nf && n < 20; i++) {
        char const *d = form->f[i].desc;
        if(!d) continue;
        if(n) text[n++][0] = 0;
        while(*d && n < 24) {
            char const *nl = strchr(d, '\n');
            size_t len = nl ? (size_t)(nl - d) : strlen(d);
            if(len > 47) len = 47;
            memcpy(text[n], d, len);
            text[n++][len] = 0;
            d += len + (nl ? 1 : 0);
            if(!nl) break;
        }
    }
    key_wait_release();
    while(1) {
        draw_setup();
        popup_dim();
        popup_frame(47, 144);
        for(int r = 0; r < 5 && top + r < n; r++)
            if(text[top + r][0]) eq_put(at_mid_x(43), at_mid_y(61 + 18 * r), OSF_MENU, OS_BLACK, text[top + r]);
        if(n > 5) {
            int y0 = 61 + 89 * top / n, y1 = 61 + 89 * (top + 5) / n - 1, x = at_mid_x(351);
            eq_bar(x, at_mid_y(y0), x, at_mid_y(y1), OS_BLACK);
            eq_bar(x - 1, at_mid_y(y0 + 1), x + 1, at_mid_y(y1 - 1), OS_BLACK);
        }
        popup_row(160, true, false, false);
        popup_badge(40, 158, 0, true);
        eq_put(at_mid_x(67), at_mid_y(160), OSF_MENU, OS_WHITE, "OK");
        dupdate();
        int k = key_wait();
        if(k == K_UP && top > 0) top--;
        if(k == K_DOWN && top + 5 < n) top++;
        if(k == K_OK || k == K_EXE || k == K_1 || k == K_BACK || k == K_AC || k == K_HOME) break;
    }
    key_wait_release();
}

//--- Execute -------------------------------------------------------------------------------

static int show_taught = -1;                     /* NOV0FIX3: show() draws Working row show_taught's taught line */
static expr_t *show(cx a)
{
    expr_t *e = m2_new(NULL, 0, false);
    if(!e) return NULL;
    cas_show_lower = force_lower || (!caps() && which != X_IFORM);
    extern bool cas_show_fsign;
    cas_show_fsign = caps() || which >= X_ISUB;      /* HOMES4 too: 1-0.5x, not 1+-0.5x */
    cas_show_ascending = show_asc || which == X_SMALL;     /* NOV2FIX2: Small Angles in rising powers, A+Bx+Cx² */
    extern bool cas_show_paren;
    bool was_paren = cas_show_paren;
    if(which >= X_ISUB) cas_show_paren = true;     /* HOMES4: (2, 3), not braces */
    cas_show_posfirst = which == X_SHOW || which == X_AREA;     /* NOV3FIX3: Area=π-2 */
    bool was_asis = cas_show_asis;
    if(which == X_AREA) cas_show_asis = true;      /* NOV3FIX3: 32ln 2-33/2, as the Working ends (not over one denominator) */           /* PFIX1: Show That's lines lead with a positive term: 21-θ, 60/(r-r²) */
    cas_show_work = which == X_SHOW || which == X_VERIFY || which == X_INDUCT || which == X_TRANSF;
    extern bool cas_show_tidy;
    cas_show_tidy = true;                          /* UX9 */
    if(show_taught >= 0) cas_work_row_expr(show_taught, e);
    else cas_show(a, e);
    cas_show_posfirst = cas_show_work = cas_show_tidy = false;
    cas_show_asis = was_asis;
    cas_show_paren = was_paren;
    cas_show_ascending = false;
    cas_show_fsign = false;
    cas_show_lower = false;
    return e;
}

/* a row "lab" with a (exact) and its decimal form when that differs */
static void add_row(char const *lab, cx a)
{
    if(nrows >= MAXR) return;
    row_t *r = &rows[nrows++];
    snprintf(r->lab, sizeof r->lab, "%s", lab);
    r->x = show(a);
    r->d = NULL;
    r->blue = false;
    r->unit = res_unit;
    cx d;
    if(caps()) {
        /* HOMES3: a DE's answer keeps e (its numbers as decimals): e^x, not 2.718^x */
        d = cas_to_decimal(cas_subst(a, S_E, c_sym(S_K3)));
        if(d && !cas_error) d = cas_subst(d, S_K3, c_sym(S_E));
    }
    else if(show_asc && c_type(a) == C_ADD) {
        /* HOMES4: a series term by term: whole coefficients stay (1-x+1.5xåÂ, not 1-1x+1.5xåÂ) */
        d = 0;
        for(int i = 0; i < c_n(a) && !cas_error; i++) {
            cx t = c_arg(a, i), co = cas_simplify(cas_subst(t, S_X, c_int(1)));
            int64_t n;
            cx td = co && !cas_error && c_integer(co, &n) ? t : cas_to_decimal(t);
            d = d ? c_add(d, td) : td;
        }
    }
    else d = cas_to_decimal(a);
    if(d && !cas_error && c_cmp(d, a)) { r->d = show(d); any_dec = true; }
}

static void add_text(char const *t, bool blue)
{
    if(nrows >= MAXR) return;
    row_t *r = &rows[nrows++];
    snprintf(r->lab, sizeof r->lab, "%s", t);
    r->x = r->d = NULL;
    r->blue = blue;
    r->unit = "";
}

/* one Working line as text: its label, then its line or expression */
static void work_line_text(int i, char *out, int size)
{
    char const *l = cas_work_label(i);
    char t[64] = "";
    if(cas_work_txt(i)[0]) cas_work_row_text(i, t, sizeof t);
    else if(cas_work_expr(i)) {
        expr_t *e = show(cas_work_expr(i));
        if(e) { m2_to_linear(e, t, sizeof t); m2_free(e); }
    }
    snprintf(out, size, "%s%s%s", l ? l : "", l && l[0] && t[0] ? " " : "", t);
}

/* "(a, b)" or "(a, b, c)" */
static cx point_row(char const *lab, cx p)
{
    if(nrows >= MAXR || c_type(p) != C_LIST || c_n(p) < 2 || c_n(p) > 3) return 0;
    row_t *r = &rows[nrows++];
    snprintf(r->lab, sizeof r->lab, "%s", lab);
    r->blue = false;
    r->unit = "";
    r->x = r->d = NULL;
    int n = c_n(p);
    for(int pass = 0; pass < 2; pass++) {
        cx v[3];
        bool same = true;
        for(int i = 0; i < n; i++) {
            v[i] = pass ? cas_to_decimal(c_arg(p, i)) : c_arg(p, i);
            if(c_cmp(v[i], c_arg(p, i))) same = false;
        }
        if(pass) { if(same) break; any_dec = true; }
        expr_t *e = m2_new(NULL, 0, false);
        if(!e) break;
        cursor_t c = { e, 0 };
        m2_insert_char(&c, '(');
        for(int i = 0; i < n; i++) {
            expr_t *ei = show(v[i]);
            if(!ei) continue;
            if(i) m2_insert_string(&c, ", ");
            m2_insert_expr(&c, ei);
            m2_free(ei);
        }
        m2_insert_char(&c, ')');
        if(pass) r->d = e; else r->x = e;
    }
    return p;
}

/* HOMES2: a matrix {{..},{..}} as the 2D template (dec: its numbers as decimals) */
static expr_t *grid_of(cx m, bool dec)
{
    int rws = c_n(m), cls = c_type(c_arg(m, 0)) == C_LIST ? c_n(c_arg(m, 0)) : 0;
    expr_t *e = m2_new(NULL, 0, false);
    if(!e || !rws || !cls) return e;
    cursor_t c = { e, 0 };
    m2_insert_grid(&c, rws, cls);
    for(int i = 0; i < e->n; i++) {
        if(e->it[i].kind != IT_GRID) continue;
        for(int k = 0; k < rws * cls; k++) {
            cx v = c_arg(c_arg(m, k / cls), k % cls);
            if(dec) v = cas_to_decimal(v);
            expr_t *ev = show(v), *cell = m2_grid_cell(&e->it[i], k);
            if(ev && cell) { cursor_t cc = { cell, 0 }; m2_insert_expr(&cc, ev); }
            m2_free(ev);
        }
        break;
    }
    return e;
}

/* HOMES2: the Working's expression on the first row whose label starts with lab, or 0 */
static cx work_find(char const *lab)
{
    for(int i = 0; i < cas_work_n(); i++) {
        char const *l = cas_work_label(i);
        if(l && !strncmp(l, lab, strlen(lab)) && cas_work_expr(i)) return cas_work_expr(i);
    }
    return 0;
}
/* HOMES3: a Working row is labelled with something starting lab */
static bool work_has(char const *lab)
{
    for(int i = 0; i < cas_work_n(); i++) {
        char const *l = cas_work_label(i);
        if(l && !strncmp(l, lab, strlen(lab))) return true;
    }
    return false;
}
/* HOMES3: a row put before the Working's own (lab, then a; lower: its letters in lower case) */
static void work_prepend(char const *lab, cx a, bool lower)
{
    expr_t *e = m2_new(NULL, 0, false), **w = realloc(work_rows, (work_n + 1) * sizeof *w);
    if(!e || !w) { m2_free(e); if(w) work_rows = w; return; }
    work_rows = w;
    cursor_t c = { e, 0 };
    m2_insert_string(&c, lab);
    if(a) {
        force_lower = lower;
        expr_t *x = show(a);
        force_lower = false;
        if(x) { m2_insert_expr(&c, x); m2_free(x); }
    }
    memmove(work_rows + 1, work_rows, work_n * sizeof *work_rows);
    work_rows[0] = e;
    work_n++;
}
/* HOMES3: a tree as the commands read it (letters as typed) */
static bool to_ascii(cx v, char *out, int size)
{
    expr_t *e = show(v);
    if(!e) return false;
    m2_to_ascii(e, out, size);
    m2_free(e);
    return true;
}
static bool has_letter(char const *s)
{
    cas_reset();
    cx p = cas_parse(s);
    bool r = false;
    for(int q = 0; p && !cas_error && q < 26; q++) if(!c_free_of(p, q)) r = true;
    cas_reset();
    return r;
}
static char const *ordinal(int n)
{
    if(n % 100 >= 11 && n % 100 <= 13) return "th";
    return n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th";
}
/* "A, B: any constants" for the constants in s, as a blue line */
static void constants_note(cx s)
{
    static int const k[4] = { 0, 1, 2, 10 };
    char t[48] = "";
    int n = 0;
    for(int i = 0; i < 4; i++) {
        if(c_free_of(s, k[i])) continue;
        size_t l = strlen(t);
        snprintf(t + l, sizeof t - l, "%s%c", n ? ", " : "", 'A' + k[i]);
        n++;
    }
    if(!n) return;
    size_t l = strlen(t);
    snprintf(t + l, sizeof t - l, n > 1 ? ": any constants" : ": any constant");
    add_text(t, true);
}
static int table_rows(void)
{
    int n = 0;
    for(int i = 0; i < TMAX; i++) if(tcell[i][0] || tcell[i][1]) n = i + 1;
    return n;
}
/* G7: the editor's lines: the table's rows and an empty one to add to, then the fields
   Find:, From=, To= (2 to 4), then Execute */
#define DT_NF 3
static int t_lines(void) { int nr = table_rows(); return nr < TMAX ? nr + 1 : nr; }
static int t_field(int i) { int nt = t_lines(); return i >= nt && i < nt + DT_NF ? 2 + i - nt : -1; }

static void work_notes(char const *const *words, int n)
{
    for(int i = 0; i < cas_work_n(); i++) {
        char const *l = cas_work_label(i);
        for(int j = 0; l && j < n; j++) if(strstr(l, words[j])) { add_text(l, true); break; }
    }
}

/* HOMES2: Casio text of a short expression */
static void linear(expr_t const *e, char *out, int size)
{
    out[0] = 0;
    if(e) m2_to_linear(e, out, size);
}

/* "x" with subscript n (the OS's subscript 1 is on another page) */
static void sub_name(char *out, int size, char const *letter, int n)
{
    char d[8];
    snprintf(d, sizeof d, "%d", n);
    int len = snprintf(out, size, "%s", letter);
    for(char const *p = d; *p && len < size - 3; p++)
        len += snprintf(out + len, size - len, *p == '1' ? S1 : "\xe7%c", *p);
    snprintf(out + len, size - len, "=");
}

/* (x-a)^2+(y-b)^2=r^2 from {centre, radius} */
static cx circle_eq(cx cr)
{
    if(c_type(cr) != C_LIST || c_n(cr) != 2) return 0;
    cx p = c_arg(cr, 0), r = c_arg(cr, 1);
    if(c_type(p) != C_LIST || c_n(p) != 2) return 0;
    cx X = c_sym(S_X), Y = c_sym('Y' - 'A');
    cx l = c_add(c_pow(c_sub(X, c_arg(p, 0)), c_int(2)), c_pow(c_sub(Y, c_arg(p, 1)), c_int(2)));
    return c_rel(R_EQ, l, cas_simplify(c_pow(r, c_int(2))));
}

/* x typed with the x key becomes X (the circle tools work in X and Y) */
static void x_to_X(char *s)
{
    for(char *p = s; *p; p++) {
        bool before = p > s && ((p[-1] >= 'a' && p[-1] <= 'z') || (p[-1] >= 'A' && p[-1] <= 'Z'));
        bool after = (p[1] >= 'a' && p[1] <= 'z') || (p[1] >= 'A' && p[1] <= 'Z');
        if(*p == 'x' && !before && !after) *p = 'X';
    }
}

/* UX9: Transformation's answer as one sentence for the headline: "Stretch parallel to the y-axis, scale
   factor 2√3, then translation by the vector (60°, 4)" (the Working's lines that name a transformation) */
static bool transf_move(char const *l)
{
    return l && (!strncmp(l, "Stretch", 7) || !strncmp(l, "Translation", 11) || !strncmp(l, "then ", 5) || !strncmp(l, "Reflection", 10));
}
static expr_t *show(cx a);
static void transf_headline(row_t *r)
{
    expr_t *h = m2_new(NULL, 0, false);
    if(!h) return;
    cursor_t c = { h, 0 };
    int k = 0;
    for(int i = 0; i < cas_work_n(); i++) {
        char const *l = cas_work_label(i);
        if(!transf_move(l)) continue;
        if(k++) m2_insert_string(&c, ", ");
        m2_insert_string(&c, l);
        cx e = cas_work_expr(i);
        expr_t *s = e ? show(e) : NULL;
        if(s) {
            if(transf_trig && ev_angle == ANGLE_DEG && strstr(l, "vector")) deg_first(s);
            m2_insert_char(&c, ' ');
            m2_insert_expr(&c, s);
            m2_free(s);
        }
    }
    if(!k) { m2_free(h); return; }
    m2_free(r->x);
    r->x = h;
    r->wrap = true;
}
/* UX9: decimals to sf significant figures (an angle in a headline that would not fit: 75.96) */
static cx round_sf(cx a, int sf)
{
    int t = c_type(a), n = c_n(a);
    if(t == C_FLT) {
        double d = c_float(a);
        if(d == 0 || !isfinite(d)) return a;
        double p = pow(10, sf - 1 - (int)floor(log10(fabs(d))));
        return c_flt(round(d * p) / p);
    }
    if(t == C_NUM || t == C_SYM || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = round_sf(c_arg(a, i), sf);
    switch(t) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_POW: return c_pow(v[0], v[1]);
    case C_MUL: return c_prod(v, n);
    case C_ADD: return c_sum(v, n);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

static void (*err_behind)(void);        /* HOMES2: the screen under an error (NULL: the Setup) */
static void error(char const *l1, char const *l2) { eq_error(l1, l2, err_behind ? err_behind : draw_setup); }
static bool run_cmd(char const *cmd);

static bool execute(void)
{
    static char cmd[2600];
    free_results();
    cas_area_wanted = false;            /* NOV1FIX3: a form's integral is its value */
    res_first = 0;
    res_dec = any_dec = false;
    res_unit = "";
    char const *head = NULL;
    for(int i = 0; i < form->nf; i++) {
        field_t const *f = &form->f[i];
        if(f->kind == F_HEAD) head = strchr(f->name, '^') ? NULL : f->name;     /* UX9: not "(a+bx)^n" in a message */
        if(f->kind == F_HEAD || f->kind == F_GIVEN) { a[i][0] = 0; continue; }
        if(f->kind == F_CHOICE) { snprintf(a[i], sizeof a[i], "%d", ch[which][i]); continue; }
        if(fv[i]) {
            pn_close(fv[i]);                    /* NOV0FIX1: printed notation, brackets closed */
            m2_to_ascii(fv[i], a[i], sizeof a[i]);
            /* UX8: a number field with a stored variable in it (VARIABLE > Alpha > A): its value,
               as the CAS would take A as a letter (Ans it knows) */
            bool var = false;
            for(char const *p = a[i]; *p; p++) if(*p >= 'A' && *p <= 'Z' && strncmp(p, "Ans", 3)) var = true; else if(!strncmp(p, "Ans", 3)) p += 2;
            double v;
            if(var && numeric_form() && (f->kind == F_NUM || f->kind == F_ANGLE || f->kind == F_WHOLE) && ev_value(a[i], &v))
                snprintf(a[i], sizeof a[i], "(%.15g)", v);
        }
        else if(default_ascii(f)) snprintf(a[i], sizeof a[i], "%s", default_ascii(f));
        else if(f->optional) a[i][0] = 0;
        else if(which == X_AREA && ch[X_AREA][3] == 1 && (i == 1 || i == 2)) a[i][0] = 0;    /* NOV4FIX1: where the curve meets the line */
        else {
            char t[64];
            if(head) snprintf(t, sizeof t, "Fill in %s (%s)", fname(f), head);
            else snprintf(t, sizeof t, "Fill in %s", fname(f));
            line = i;
            error("Missing Value", t);
            return false;
        }
    }
    char const *letter = strstr(a[0], "theta") ? "theta" : "x";
    char const *P = given_ascii;
    switch(which) {
    case X_VANGLE: case X_VMEET: case X_VPLANE: case X_VDIST: case X_VTRI:
    case X_VMAG: case X_VAB: case X_VDIV: case X_VPAR: case X_VPGRAM: {
        /* (x,y,z) for each heading; 2D when every z is empty (a plane: z empty is 0) */
        bool three = which == X_VPLANE;
        for(int i = 0; i < form->nf; i++) if(form->f[i].name[0] == 'z' && a[i][0]) three = true;
        static char const *const name[10] = { "vangle(", "vmeet(", "vplane(", "vdist(", "vtri(",
                                              "vmag(", "vmag(", "vratio(", "vpar(", "vpgram(" };
        int len = snprintf(cmd, sizeof cmd, "%s", name[which - X_VANGLE]);
        for(int i = 0; i < form->nf; i++) {
            if(form->f[i].kind != F_HEAD) {
                /* WK1: a field after the points (Length, m, n): appended when filled */
                bool coord = i >= 1 && (form->f[i - 1].kind == F_HEAD || (i >= 2 && form->f[i - 2].kind == F_HEAD)
                                        || (i >= 3 && form->f[i - 3].kind == F_HEAD));
                if(!coord && a[i][0]) len += snprintf(cmd + len, sizeof cmd - len, ",%s", a[i]);
                continue;
            }
            len += snprintf(cmd + len, sizeof cmd - len, "%s(%s,%s", i ? "," : "", a[i + 1], a[i + 2]);
            if(three) len += snprintf(cmd + len, sizeof cmd - len, ",%s", a[i + 3][0] ? a[i + 3] : "0");
            len += snprintf(cmd + len, sizeof cmd - len, ")");
        }
        snprintf(cmd + len, sizeof cmd - len, ")");
        break; }
    case X_DIVA: snprintf(cmd, sizeof cmd, "polydiv(%s,x-(%s))", P, a[1]); break;
    case X_DIVL: snprintf(cmd, sizeof cmd, "polydiv(%s,(%s)x+(%s))", P, a[1], a[2]); break;
    case X_DIVQ: snprintf(cmd, sizeof cmd, "polydiv(%s,(%s)x^(2)+(%s)x+(%s))", P, a[1], a[2], a[3]); break;
    case X_FACTOR: snprintf(cmd, sizeof cmd, "factorthm(%s,%s)", P, a[1]); break;
    case X_RPK: case X_RPPLUS: snprintf(cmd, sizeof cmd, "rootmap(%s,%d,%s)", P, which == X_RPK ? 1 : 2, a[1]); break;
    case X_RPINV: case X_RPSQ: snprintf(cmd, sizeof cmd, "rootmap(%s,%d,0)", P, which == X_RPINV ? 3 : 4); break;
    case X_DE1: case X_DE1F: {
        if(!a[2][0] != !a[3][0]) {
            line = a[2][0] ? 3 : 2;
            error("Missing Value", which == X_DE1F ? "Fill in both values, or neither" : "Fill in both x and y, or neither");
            return false;
        }
        char f[400];
        snprintf(f, sizeof f, "%s", a[0]);
        if(which == X_DE1F) {
            /* Form a DE's letters: Y for the amount, x for the time (as dsolve after deprop in Calculate) */
            cas_reset();
            cx e = cas_parse(a[0]);
            bool ok = e && !cas_error;
            if(ok) {
                e = cas_subst(cas_subst(e, f_dep, c_sym(S_K1)), f_ind, c_sym(S_K2));
                ok = to_ascii(cas_subst(cas_subst(e, S_K1, c_sym(24)), S_K2, c_sym(S_X)), f, sizeof f);
            }
            cas_reset();
            if(!ok) { line = 0; error("Syntax ERROR", "Check each field"); return false; }
        }
        if(a[2][0]) snprintf(cmd, sizeof cmd, "dsolve(%s,%s,%s)", f, a[2], a[3]);
        else snprintf(cmd, sizeof cmd, "dsolve(%s)", f);
        break; }
    case X_DE2: {
        if(!a[6][0] != !a[7][0]) { line = a[6][0] ? 7 : 6; error("Missing Value", "Fill in both y and y', or neither"); return false; }
        char const *f = a[4][0] ? a[4] : "0";
        if(!a[6][0]) snprintf(cmd, sizeof cmd, "dsolve2(%s,%s,%s,%s)", a[1], a[2], a[3], f);
        else if(has_letter(a[1]) || has_letter(a[2]) || has_letter(a[3]))
            snprintf(cmd, sizeof cmd, "dsolvec(%s,%s,%s,%s,Y=%s,D=%s)", a[1], a[2], a[3], f, a[6], a[7]);
        else snprintf(cmd, sizeof cmd, "dsolve2(%s,%s,%s,%s,%s,%s)", a[1], a[2], a[3], f, a[6], a[7]);
        break; }
    case X_DESYS: {
        if(!a[3][0] != !a[4][0]) { line = a[3][0] ? 4 : 3; error("Missing Value", "Fill in both x and y, or neither"); return false; }
        /* the numbers in front of x and Y in each */
        char co[4][80];
        cas_reset();
        bool ok = true;
        cx X = c_sym(S_X), Y = c_sym(24);
        for(int i = 0; i < 2 && ok; i++) {
            cx e = cas_parse(a[i]);
            if(!e || cas_error) { ok = false; break; }
            cx p = cas_simplify(cas_diff(e, S_X)), q = cas_simplify(cas_diff(e, 24));
            cx rest = p && q && !cas_error ? cas_simplify(cas_expand(c_sub(e, c_add(c_mul(p, X), c_mul(q, Y))))) : 0;
            ok = rest && !cas_error && c_is(rest, 0) && c_free_of(p, S_X) && c_free_of(p, 24) && c_free_of(q, S_X) && c_free_of(q, 24)
                 && to_ascii(p, co[2 * i], sizeof co[0]) && to_ascii(q, co[2 * i + 1], sizeof co[0]);
        }
        cas_reset();
        if(!ok) { error("Math ERROR", "Each must be like 2x+3Y"); return false; }
        if(a[3][0]) snprintf(cmd, sizeof cmd, "dsolvesys(%s,%s,%s,%s,%s,%s)", co[0], co[1], co[2], co[3], a[3], a[4]);
        else snprintf(cmd, sizeof cmd, "dsolvesys(%s,%s,%s,%s)", co[0], co[1], co[2], co[3]);
        break; }
    case X_FPROP: {
        if(!(a[0][0] >= 'A' && a[0][0] <= 'Z' && !a[0][1])) { line = 0; error("Syntax ERROR", "Amount: one letter, e.g. N"); return false; }
        if(!a[5][0] != !a[6][0]) { line = a[5][0] ? 6 : 5; error("Missing Value", "Fill in both, or neither"); return false; }
        int kind = (ch[which][1] ? 2 : 1) * (ch[which][3] ? -1 : 1);
        if(a[5][0]) snprintf(cmd, sizeof cmd, "deprop(%s,%s,%d,%s=%s,%s)", a[0], a[2], kind, a[0], a[5], a[6]);
        else snprintf(cmd, sizeof cmd, "deprop(%s,%s,%d)", a[0], a[2], kind);
        break; }
    case X_FTANK: snprintf(cmd, sizeof cmd, "detank(%s,%s,%s,%s)", a[0], a[1], a[2], a[3]); break;
    case X_FFORCE: snprintf(cmd, sizeof cmd, "deforce(%s,%s,%d)", a[0], a[1], ch[which][2] + 1); break;
    case X_FRATES:
        if(a[3][0]) snprintf(cmd, sizeof cmd, "derates(%s,%s,%s,%s)", a[0], a[1], a[2], a[3]);
        else snprintf(cmd, sizeof cmd, "derates(%s,%s,%s)", a[0], a[1], a[2]);
        break;
    case X_DTABLE: {
        int nr = table_rows(), len = snprintf(cmd, sizeof cmd, "dtable((");
        if(!nr) { error("Missing Value", "Fill in the table"); return false; }
        for(int c = 0; c < 2; c++) {
            for(int i = 0; i < nr; i++) {
                char t[100], m[32];
                if(!tcell[i][c]) {
                    snprintf(m, sizeof m, "Fill in row %d", i + 1);
                    line = i; tcol = c;
                    error("Missing Value", m);
                    return false;
                }
                m2_to_ascii(tcell[i][c], t, sizeof t);
                len += snprintf(cmd + len, sizeof cmd - len, "%s%s", i ? "," : "", t);
            }
            len += snprintf(cmd + len, sizeof cmd - len, c ? "))" : "),(");
        }
        /* G7: Find's ends (empty: none) and which of them are < */
        double end[2] = { NAN, NAN };
        for(int e = 0; e < 2; e++) {
            if(a[3 + e][0] && !ev_value(a[3 + e], &end[e])) {
                line = t_lines() + 1 + e;
                error("Syntax ERROR", e ? "To: a number" : "From: a number");
                return false;
            }
        }
        cas_dt_from = end[0];
        cas_dt_to = end[1];
        cas_dt_strict = (ch[which][2] & 2 ? 1 : 0) | (ch[which][2] & 1 ? 2 : 0);
        break; }
    case X_CPDF: snprintf(cmd, sizeof cmd, "cpdf(%s,%s,%s)", a[0], a[1], a[2]); break;
    case X_LEASTN: snprintf(cmd, sizeof cmd, "leastn(%s,%s)", a[0], a[1]); break;
    case X_RTH: snprintf(cmd, sizeof cmd, "rth(%s,%s,%s)", a[0], a[1], a[2]); break;
    case X_ISUB: case X_IPARTS: {
        /* HOMES4: f, u, then the limits (both or neither) */
        if(!a[3][0] != !a[4][0]) { line = a[3][0] ? 4 : 3; error("Missing Value", "Fill in both limits, or neither"); return false; }
        char u[300] = "";
        if(a[1][0]) snprintf(u, sizeof u, strchr(a[1], '=') ? ",%s" : which == X_ISUB ? ",U=(%s)" : ",%s", a[1]);
        if(a[3][0]) snprintf(cmd, sizeof cmd, "%s(%s%s,%s,%s)", which == X_ISUB ? "intsub" : "intparts", a[0], u, a[3], a[4]);
        else snprintf(cmd, sizeof cmd, "%s(%s%s)", which == X_ISUB ? "intsub" : "intparts", a[0], u);
        break; }
    case X_IFORM: case X_IMEAN: case X_IRMS: {
        static char const *const nm[3] = { "intform", "meanval", "rmsval" };
        if(a[3][0]) snprintf(cmd, sizeof cmd, "%s(%s,%s,%s,%s)", nm[which - X_IFORM], a[0], a[1], a[2], a[3]);
        else snprintf(cmd, sizeof cmd, "%s(%s,%s,%s)", nm[which - X_IFORM], a[0], a[1], a[2]);
        break; }
    case X_BINOM:       /* NOV1FIX2: Term in x^k: binterm's term */
        if(a[3][0]) snprintf(cmd, sizeof cmd, "binterm(%s,%s)", a[0], a[3]);
        else snprintf(cmd, sizeof cmd, "binomial(%s,x,%s)", a[0], a[1]);
        break;
    case X_BTERM: snprintf(cmd, sizeof cmd, "binterm(%s,%s)", a[0], a[1]); break;
    case X_MACL: snprintf(cmd, sizeof cmd, "series(%s,x,%s)", a[0], a[1]); break;
    case X_SMALL: snprintf(cmd, sizeof cmd, "smallangle(%s)", a[0]); break;     /* NOV0FIX1: in its own letter (θ) */
    case X_KNOWN:
        if(a[2][0]) snprintf(cmd, sizeof cmd, "seriesx(%s,%s,%s)", a[0], a[1], a[2]);
        else snprintf(cmd, sizeof cmd, "seriesx(%s,%s)", a[0], a[1]);
        break;
    case X_RFORM:           /* UX7: Form 0 is Best fit (the form with alpha acute for these signs) */
        if(!ch[which][3]) snprintf(cmd, sizeof cmd, "rform((%s)sin(x)+(%s)cos(x),x)", a[1], a[2]);
        else snprintf(cmd, sizeof cmd, "rform((%s)sin(x)+(%s)cos(x),x,%d)", a[1], a[2], ch[which][3]);
        break;
    case X_SHOW: snprintf(cmd, sizeof cmd, "showthat(%s,%s)", a[0], a[1]); break;
    case X_CIS:
        if(a[2][0]) snprintf(cmd, sizeof cmd, "cis(%s,K,%s,%s)", a[0], a[1], a[2]);
        else snprintf(cmd, sizeof cmd, "cis(%s,K,%s)", a[0], a[1]);
        break;
    case X_CISBIN: snprintf(cmd, sizeof cmd, "cisbin(%s,K,%s)", a[0], a[1]); break;
    case X_SUMS: snprintf(cmd, sizeof cmd, "sumseries(%s,R,%s,%s)", a[0], a[1], a[2]); break;
    case X_INDUCT: snprintf(cmd, sizeof cmd, "induct(%s,%s)", a[0], a[1]); break;
    case X_LINMOD: snprintf(cmd, sizeof cmd, "linmodel(%d,(%s,%s),(%s,%s))", ch[which][0] + 1, a[1], a[2], a[3], a[4]); break;
    case X_TRANSF: case X_RANGE: case X_INVERSE: case X_COMPOSE: {
        char f[2][300];
        for(int i = 0; i < (which == X_TRANSF || which == X_COMPOSE ? 2 : 1); i++) {
            expr_t const *e = gt_fn[tmap[ch[which][i]]].e;
            if(m2_empty(e)) { line = i; error("Missing Value", "That graph is empty"); return false; }
            m2_to_ascii(e, f[i], sizeof f[i]);
        }
        if(which == X_TRANSF) {
            snprintf(cmd, sizeof cmd, "transf(%s,%s)", f[0], f[1]);
            /* UX7: the other way round, tried when this way is not found */
            snprintf(transf_rev, sizeof transf_rev, "transf(%s,%s)", f[1], f[0]);
            int y0 = tmap[ch[which][0]] + 1, y1 = tmap[ch[which][1]] + 1;
            snprintf(transf_note, sizeof transf_note, "y%d to y%d: Not Found. The other way, y%d to y%d:", y0, y1, y1, y0);
            transf_trig = false;
            for(int i = 0; i < 2; i++) transf_trig |= strstr(f[i], "sin(") || strstr(f[i], "cos(") || strstr(f[i], "tan(");
        }
        else if(which == X_INVERSE) snprintf(cmd, sizeof cmd, "inverse(%s)", f[0]);        /* PFIX2 */
        else if(which == X_COMPOSE) snprintf(cmd, sizeof cmd, "compose(%s,%s)", f[0], f[1]);
        else if(!a[1][0] && !a[2][0]) snprintf(cmd, sizeof cmd, "fnrange(%s)", f[0]);     /* PFIX2: empty: all real x that way */
        else snprintf(cmd, sizeof cmd, "fnrange(%s,%s,%s)", f[0], a[1][0] ? a[1] : "-oo", a[2][0] ? a[2] : "oo");
        break; }
    case X_PCART:
        if(!a[2][0] != !a[3][0]) { line = a[2][0] ? 3 : 2; error("Missing Value", "Fill in both ends of T, or neither"); return false; }
        if(a[2][0]) snprintf(cmd, sizeof cmd, "pcart(%s,%s,%s,%s)", a[0], a[1], a[2], a[3]);      /* PFIX4 */
        else snprintf(cmd, sizeof cmd, "pcart(%s,%s)", a[0], a[1]);
        break;
    case X_PAREA: snprintf(cmd, sizeof cmd, "parea(%s,%s,%s,%s)", a[0], a[1], a[2], a[3]); break;
    case X_PDIFF: snprintf(cmd, sizeof cmd, "paramdiff(%s,%s)", a[0], a[1]); break;
    case X_VERIFY: snprintf(cmd, sizeof cmd, "verify(%s,%s)", a[0], a[1]); break;
    case X_LINES: cmd[0] = 0; break;             /* NOV2FIX3: no typed command (lines_line) */
    case X_AREA: cmd[0] = 0; break;              /* NOV3FIX3: no typed command (area_line) */
    case X_TRIG: snprintf(cmd, sizeof cmd, "trigsolve(%s,%s,%s,%s)", a[0], letter, a[1], a[2]); break;
    case X_SIMULT:
        if(a[2][0]) snprintf(cmd, sizeof cmd, "simult(%s,%s,%s)", a[0], a[1], a[2]);
        else snprintf(cmd, sizeof cmd, "simult(%s,%s)", a[0], a[1]);
        break;
    case X_CIRCLE3: snprintf(cmd, sizeof cmd, "circle3((%s,%s),(%s,%s),(%s,%s))", a[0], a[1], a[2], a[3], a[4], a[5]); break;
    case X_CIRCLE: x_to_X(a[0]); snprintf(cmd, sizeof cmd, "circle(%s)", a[0]); break;
    case X_SIGN: snprintf(cmd, sizeof cmd, "signchange(%s,%s,%s)", a[0], a[1], a[2]); break;
    case X_NEWTON: snprintf(cmd, sizeof cmd, "newton(%s,%s,%s)", a[0], a[2], a[3]); break;     /* PFIX3: a[1], Start as: cas_iter_first */
    case X_FIXED: snprintf(cmd, sizeof cmd, "fixedpt(%s,%s,%s)", a[0], a[2], a[3]); break;
    case X_TRAP:
        if(a[1][0]) {           /* NOV0FIX2: the strips: one fewer than the y values */
            int n = 0, d = 0;
            for(char const *p = a[1]; *p; p++) { d += (*p == '(' || *p == '{') - (*p == ')' || *p == '}'); n += *p == ',' && d <= (a[1][0] == '{'); }
            snprintf(cmd, sizeof cmd, a[1][0] == '{' ? "trap(%s,%s,%s,%d)" : "trap({%s},%s,%s,%d)", a[1], a[2], a[3], n);
            trap_strips = n;
        }
        else if(!a[0][0]) { line = 0; error("Missing Value", "Fill in f(x) or y values"); return false; }
        else { snprintf(cmd, sizeof cmd, "trap(%s,%s,%s,%s)", a[0], a[2], a[3], a[5]); trap_strips = atoi(a[5]); }
        break;
    }
    if(which == X_NEWTON || which == X_FIXED || (which == X_TRAP && !a[1][0])) {
        double n = atof(a[which == X_TRAP ? 5 : 3]);
        int max = which == X_TRAP ? 50 : 20;
        if(!(n >= 1 && n <= max && n == floor(n))) {
            error("Range ERROR", which == X_TRAP ? "Strips: a whole number 1 to 50" : "Steps: a whole number 1 to 20");
            return false;
        }
    }
    if(which == X_BINOM || which == X_MACL || which == X_KNOWN) {
        /* HOMES4: Terms 1 to 12, Up to power 1 to 12 (1 to 8 from known results) */
        int i = 1, max = which == X_KNOWN ? 8 : 12;
        double n = atof(a[i]);
        if(!(n >= 1 && n <= max && n == floor(n))) {
            line = i;
            error("Range ERROR", which == X_BINOM ? "Terms: a whole number 1 to 12" : max == 8 ? "Up to power: a whole number 1 to 8" : "Up to power: a whole number 1 to 12");
            return false;
        }
    }
    cas_iter_first = which == X_NEWTON || which == X_FIXED ? ch[which][1] : 1;     /* PFIX3 */
    int ang = ev_angle;                 /* NOV3FIX1: an end in π: radians */
    if(trig_pi()) ev_angle = ANGLE_RAD;
    bool ran = run_cmd(cmd);
    ev_angle = ang;
    cas_iter_first = 1;
    cas_dt_from = cas_dt_to = NAN;          /* G7: only for this form */
    return ran;
}

/* The command built from the fields (or the matrix's cells): the Result's rows */
static int expr_width(cx a);
/* HOMES4: "lab" and a value on one row, or the label above when that is too wide */
static int label_w(char const *s);
/* NOV2FIX1: label and value on one headline row when they fit (measured), else the label above */
static void add_fit(char const *lab, cx v)
{
    expr_t *e = show(v);
    int w = 0, up, down;
    if(e) { m2_measure(e, &w, &up, &down); m2_free(e); }
    if(RES_X + label_w(lab) + w > at_right(379)) { add_text(lab, false); lab = ""; }
    add_row(lab, v);
}
static void add_value(char const *lab, cx v)
{
    if(expr_width(v) + 16 * (int)strlen(lab) + 30 > 360) { add_text(lab, false); lab = ""; }
    add_row(lab, v);
}
/* HOMES4: a line of text, wrapped once at a space when it is wider than the screen */
static void add_wrapped(char const *t, bool blue)
{
    size_t n = strlen(t);
    if(n <= 40) { add_text(t, blue); return; }
    int cut = 40;
    while(cut > 10 && t[cut] != ' ') cut--;
    int skip = 1;
    if(cut <= 10) {                     /* NOV2FIX1: no space: before a + or -, never inside a number (2.90|88) */
        for(cut = 40; cut > 10 && t[cut] != '+' && t[cut] != '-' && (uint8_t)t[cut] != 0x87; cut--) {}
        skip = 0;
        if(cut <= 10) cut = 40;
    }
    char a[64];
    memcpy(a, t, cut);
    a[cut] = 0;
    add_text(a, blue);
    add_text(t + cut + skip, blue);
}
/* HOMES4: what OK puts in the Calculate line (exact, and its decimal for FORMAT) */
static void set_paste(cx a)
{
    m2_free(paste_x); m2_free(paste_d);
    paste_x = show(a);
    cx d = cas_to_decimal(a);
    paste_d = d && !cas_error && c_cmp(d, a) ? show(d) : NULL;
}
/* HOMES4: lhs (as typed) and '=' in front of a row's exact and decimal forms */
static void prefix(row_t *r, expr_t const *lhs, char ch)
{
    for(int k = 0; k < 2; k++) {
        expr_t *e = k ? r->d : r->x;
        if(!e) continue;
        cursor_t c = { e, 0 };
        if(lhs) m2_insert_expr(&c, lhs);
        if(ch) m2_insert_char(&c, ch);
    }
}
static int expr_width(cx a)
{
    expr_t *e = show(a);
    int w = 0, up, down;
    if(e) { m2_measure(e, &w, &up, &down); m2_free(e); }
    return w;
}
/* HOMES4: a series in rising powers: "lhs=series" on one row when it fits, else lhs= over the
   series, a few terms a row (the next row starts with its sign) */
#define SERIES_W 330
/* "+..." after the last row (a series goes on) */
static void dots(void)
{
    if(!nrows) return;
    for(int k = 0; k < 2; k++) {
        expr_t *e = k ? rows[nrows - 1].d : rows[nrows - 1].x;
        if(e) { cursor_t c = { e, e->n }; m2_insert_string(&c, "+..."); }
    }
}
static void eq_rows(expr_t const *lhs, cx s, bool more)
{
    show_asc = true;
    set_paste(s);
    int lw = 0, up, down;
    if(lhs) m2_measure(lhs, &lw, &up, &down);
    if(lw + expr_width(s) + 12 <= SERIES_W || c_type(s) != C_ADD) {
        int n0 = nrows;
        add_row("", s);
        if(nrows > n0 && lhs) prefix(&rows[n0], lhs, '=');
        show_asc = false;
        if(more) dots();
        return;
    }
    if(lhs && nrows < MAXR) {
        row_t *r = &rows[nrows++];
        r->lab[0] = 0; r->d = NULL; r->blue = false; r->unit = "";
        r->x = m2_copy(lhs, NULL, 0);
        if(r->x) { cursor_t c = { r->x, r->x->n }; m2_insert_char(&c, '='); }
    }
    /* the terms by rising power */
    int n = c_n(s) < 24 ? c_n(s) : 24, deg[24];
    cx t[24];
    for(int i = 0; i < n; i++) {
        cx co[13];
        t[i] = c_arg(s, i);
        deg[i] = c_free_of(t[i], S_X) ? -1 : cas_poly(t[i], S_X, co, 12);
    }
    for(int i = 1; i < n; i++)
        for(int j = i; j > 0 && deg[j] < deg[j - 1]; j--) { cx q = t[j]; t[j] = t[j - 1]; t[j - 1] = q; int d = deg[j]; deg[j] = deg[j - 1]; deg[j - 1] = d; }
    for(int i = 0; i < n; ) {
        cx acc = t[i];
        int j = i + 1;
        while(j < n && expr_width(c_add(acc, t[j])) + 16 <= SERIES_W) acc = c_add(acc, t[j++]);
        int n0 = nrows;
        add_row("", acc);
        if(nrows > n0 && i && rows[n0].x) {
            char l[300] = "";          /* NOV1FIX2: the whole row (8 bytes gave "": "+-15120x^3") */
            m2_to_linear(rows[n0].x, l, sizeof l);
            if(l[0] != '-' && (uint8_t)l[0] != 0x87) prefix(&rows[n0], NULL, '+');
        }
        i = j;
    }
    show_asc = false;
    if(more) dots();
}

/* PFIX2: the Working's lines from cas_range_first on, as Result rows: notes in blue */
static void add_row(char const *lab, cx v);
static void add_wrapped(char const *t, bool blue);
static void work_result_lines(void)
{
    static char const *const note[] = { "As x", "Undefined", "No ", "So ", "The ", "Least", "Greatest", "f is " };
    for(int i = cas_range_first; i >= 0 && i < cas_work_n() && nrows < MAXR - 1; i++) {
        char t[64];
        work_line_text(i, t, sizeof t);
        /* (1)/(2) as 1/2 */
        for(char *p = t; (p = strchr(p, '\xb9')); p++) {
            char *l = p - 1, *r = p + 1, *q;
            if(l <= t || *l != ')' || *r != '(') continue;
            char *lo = l - 1;
            while(lo > t && *lo != '(' && *lo != ')' && *lo != ' ') lo--;
            if(*lo != '(' || !(q = strchr(r + 1, ')')) || memchr(r + 1, '(', q - r - 1) || memchr(r + 1, ' ', q - r - 1)) continue;
            /* "(A)" "÷" "(B)" -> "A/B" */
            char tail[64];
            snprintf(tail, sizeof tail, "%s", q + 1);
            size_t la = l - lo - 1, lb = q - r - 1;
            memmove(lo, lo + 1, la);
            lo[la] = '/';
            memmove(lo + la + 1, r + 1, lb);
            snprintf(lo + la + 1 + lb, sizeof t - (lo + la + 1 + lb - t), "%s", tail);
            p = lo;
        }
        bool blue = false;
        for(unsigned k = 0; k < sizeof note / sizeof *note; k++) blue |= !strncmp(t, note[k], strlen(note[k]));
        add_wrapped(t, blue);
    }
}
/* PFIX2: what Draw puts in a y= row: the function and its domain (lo, hi: NAN for none) */
static expr_t *draw_x;
static double draw_lo, draw_hi;
expr_t *xq_draw_e;
static void set_draw(void)
{
    m2_free(draw_x);
    draw_x = cas_draw_fn ? show(cas_draw_fn) : NULL;
    draw_lo = cas_draw_lo ? cas_eval(cas_draw_lo, NULL) : NAN;
    draw_hi = cas_draw_hi ? cas_eval(cas_draw_hi, NULL) : NAN;
}
static void make_draw(void)
{
    if(!draw_x) return;
    xq_draw_e = m2_copy(draw_x, NULL, 0);
    if(isnan(draw_lo) && isnan(draw_hi)) return;
    /* no end that way: far past the View Window */
    double w = fmax(fabs(gt_xmin), fabs(gt_xmax)), big = 10;
    while(big < 100 * w && big < 1e9) big *= 10;
    char t[64], l[24], h[24];
    snprintf(l, sizeof l, "%.10g", isnan(draw_lo) ? -big : draw_lo);
    snprintf(h, sizeof h, "%.10g", isnan(draw_hi) ? big : draw_hi);
    for(char *p = l; *p; p++) if(*p == '-') *p = '\x87';
    for(char *p = h; *p; p++) if(*p == '-') *p = '\x87';
    snprintf(t, sizeof t, ",[%s,%s]", l, h);
    cursor_t c = { xq_draw_e, xq_draw_e->n };
    m2_insert_string(&c, t);
}

/* NOV2FIX3: Lines and Points: the fields straight to cas_lines (no typed command, so no Catalog item) */
static cas_ans_t lines_ans[MAXR];
static int lines_n, lines_bad;
static cx lines_point(char const *s)
{
    /* (x,y): the two parts */
    size_t n = strlen(s);
    char t[200];
    if(n < 5 || s[0] != '(' || s[n - 1] != ')' || n >= sizeof t) return 0;
    memcpy(t, s + 1, n - 2);
    t[n - 2] = 0;
    int d = 0;
    for(char *p = t; *p; p++) {
        d += (*p == '(' || *p == '{') - (*p == ')' || *p == '}');
        if(*p == ',' && !d) {
            *p = 0;
            cx x = cas_parse(t), y = cas_parse(p + 1);
            return x && y && !cas_error ? c_list((cx[]){ x, y }, 2) : 0;
        }
    }
    return 0;
}
/* NOV3FIX3: Area's maths (cas_area_region) on the fields: the Working is its lines */
static int area_bad;
static bool area_line(int *code)
{
    cas_note[0] = 0;
    cas_area_note[0] = cas_area_note_dec[0] = 0;
    cas_last = 0;
    cas_work_reset();
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    area_bad = 0;
    if(!cas_init(0, 0, 0)) { *code = EV_MATH; ev_reason = "Not enough memory"; return true; }
    cas_reset();
    int mode = ch[X_AREA][3];
    if(mode == 1 && !a[4][0]) { area_bad = 4; *code = EV_SYNTAX; ev_reason = "Fill in Line y="; return true; }
    cx v[5] = { 0 };
    for(int i = 0; i < 5; i++) {
        if(i == 3 || (i == 4 && mode != 1) || ((i == 1 || i == 2) && !a[i][0])) continue;     /* NOV4FIX1: an empty end (Line y=) */
        v[i] = cas_parse(a[i]);
        int lnn = 0, used = 0;
        if((i == 1 || i == 2) && v[i] && sscanf(a[i], "ln(%d)%n", &lnn, &used) == 1 && !a[i][used] && lnn > 1)
            v[i] = c_fn_raw(F_LN, c_int(lnn));          /* NOV4FIX1: ln 4 kept as typed (not 2ln 2): the answer 6ln 4 - 5 */
        if(!v[i] || cas_error) {
            area_bad = i;
            *code = EV_SYNTAX;
            ev_reason = i == 0 ? "Type the curve as printed" : i == 4 ? "Type the line as printed" : "Check each field";
            return true;
        }
    }
    int s = cas_main_symbol(v[0]) >= 0 ? cas_main_symbol(v[0]) : S_X;
    cx r = cas_area_region(v[0], s, v[1], v[2], mode, v[4]);
    if(!r || cas_error) {
        *code = EV_MATH;
        ev_reason = cas_area_why ? cas_area_why : "No exact integral found";
        area_bad = cas_area_why && cas_area_why[0] == 'F' ? (a[1][0] ? 2 : 1) : cas_area_why && cas_area_why[0] == 'T' && cas_area_why[1] == 'o' ? 2 : 0;
        if(cas_area_why && cas_area_why[0] == 'T' && cas_area_why[1] == 'h') area_bad = a[2][0] ? 1 : 2;      /* NOV4FIX1: They never meet */
        return true;
    }
    cas_render_work();
    cas_last = r;
    *code = EV_OK;
    return true;
}
static bool lines_line(int *code)
{
    cas_note[0] = 0;
    cas_area_note[0] = cas_area_note_dec[0] = 0;
    cas_last = 0;
    cas_work_reset();
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    lines_n = 0;
    if(!cas_init(0, 0, 0)) { *code = EV_MATH; ev_reason = "Not enough memory"; lines_bad = 0; return true; }
    cas_reset();
    cx p[2] = { 0, 0 }, l[2] = { 0, 0 };
    for(int i = 0; i < 4; i++) {
        if(!a[i][0]) continue;
        cx v = i < 2 ? lines_point(a[i]) : cas_parse(a[i]);
        if(!v || cas_error) {
            lines_bad = i;
            *code = EV_SYNTAX;
            ev_reason = i < 2 ? "Type the point as (x,y)" : "Type the line as printed";
            return true;
        }
        if(i < 2) p[i] = v; else l[i - 2] = v;
    }
    lines_n = cas_lines(p, l, lines_ans, MAXR / 2, &lines_bad);
    if(lines_n < 0) {
        lines_n = 0;
        *code = EV_MATH;
        ev_reason = cas_lines_why ? cas_lines_why : "Check each field";
        return true;
    }
    cas_render_work();
    cas_last = c_int(1);
    *code = EV_OK;
    return true;
}
/* NOV2FIX3: a Working line (a taught one) as a Result row: lab on its row when it fits, else above it */
static void add_taught(char const *lab, int w)
{
    if(nrows >= MAXR - 1) return;
    show_taught = w;
    expr_t *e = show(0);
    show_taught = -1;
    if(!e) return;
    int ew, up, down;
    m2_measure(e, &ew, &up, &down);
    if(lab[0] && RES_X + os_text_width(OSF_MATH, lab) + 8 + ew > at_right(377)) { add_text(lab, false); lab = ""; }
    row_t *r = &rows[nrows++];
    snprintf(r->lab, sizeof r->lab, "%s", lab);
    r->x = e; r->d = NULL; r->blue = false; r->unit = "";
}

/* NOV3FIX1: a Trig Solve root with the other unit too, as Geometric's (θ=135° (3π/4 rad)): "θ=63.43° (1.11 rad)",
   "θ=1.11 rad (63.43°)"; a decimal root to 2 dp (the Working keeps every digit) */
static char trig_unit[MAXR][40];
static char trig_digits[120];           /* "θ=1.107148718, ...": the roots shown to 2 dp whose exact form has no digits */
/* the unit, and the other unit "(1.11 rad)" in the small font (a row never cut off) */
static int unit_w(char const *u, bool bare)
{
    char const *p = strstr(u, " (");
    if(p && bare) { char m[16]; int n = p - u < 15 ? (int)(p - u) : 15; memcpy(m, u, n); m[n] = 0; return n ? os_text_width(OSF_MATH, m) : 0; }
    if(!p) return os_text_width(OSF_MATH, u);
    char m[16];
    int n = p - u < 15 ? (int)(p - u) : 15;
    memcpy(m, u, n);
    m[n] = 0;
    return (n ? os_text_width(OSF_MATH, m) : 0) + 6 + os_text_width(OSF_MENU, p + 1);
}
static void unit_put(int x, int y, char const *u, bool bare)      /* bare: FORMAT shows an exact root's decimal: no "(30°)" */
{
    char const *p = strstr(u, " (");
    if(!p) { eq_put(x, y, OSF_MATH, OS_BLACK, u); return; }
    char m[16];
    int n = p - u < 15 ? (int)(p - u) : 15;
    memcpy(m, u, n);
    m[n] = 0;
    if(n) x = eq_put(x, y, OSF_MATH, OS_BLACK, m);
    if(!bare) eq_put(x + 6, y + 4, OSF_MENU, OS_BLACK, p + 1);
}
static void pi_text(int64_t p, int64_t q, char *t, int size)
{
    if(!p) { snprintf(t, size, "0"); return; }
    int len = snprintf(t, size, p < 0 ? "\x87" : "");
    int64_t a = p < 0 ? -p : p;
    if(a != 1) len += snprintf(t + len, size - len, "%lld", (long long)a);
    len += snprintf(t + len, size - len, PI);
    if(q != 1) snprintf(t + len, size - len, "/%lld", (long long)q);
}
static void dp2_text(double v, char *t, int size)
{
    v = round(v * 100) / 100;
    if(v == 0) v = 0;
    char b[32];
    snprintf(b, sizeof b, "%.2f", fabs(v));
    int n = (int)strlen(b);
    while(n > 0 && b[n - 1] == '0') b[--n] = 0;     /* 63.40 as 63.4, 90.00 as 90 */
    if(n > 0 && b[n - 1] == '.') b[--n] = 0;
    snprintf(t, size, "%s%s", v < 0 ? "\x87" : "", b);
}
static void trig_row(char const *lab, cx x)
{
    bool deg = ev_angle == ANGLE_DEG;
    double v = cas_eval(x, NULL);
    if(!os_extras || (!deg && ev_angle != ANGLE_RAD) || !isfinite(v) || nrows >= MAXR) { add_row(lab, x); return; }
    bool dec = c_type(x) == C_FLT || c_has_float(x);
    char o[24] = "";
    int64_t p, q;
    cx k = dec ? 0 : cas_simplify(deg ? c_div(x, c_int(180)) : c_div(x, c_sym(S_PI)));
    if(k && !cas_error && !(c_rational(k, &p, &q) && llabs(q) <= 1000)) dec = true;    /* (π-sin⁻¹(4/5))/2: 1.11 */
    if(!dec && k && !cas_error) {
        if(deg) pi_text(p, q, o, sizeof o);
        else if(q == 1 || 180 % q == 0) snprintf(o, sizeof o, "%s%lld", p * 180 / q < 0 ? "\x87" : "", llabs(p * 180 / q));
        else dp2_text(v * 180 / M_PI, o, sizeof o);
    }
    else { cas_error = 0; dp2_text(deg ? v * M_PI / 180 : v * 180 / M_PI, o, sizeof o); }
    if(dec && !(c_type(x) == C_FLT || c_has_float(x))) {
        char t[24];
        size_t len = strlen(trig_digits);
        ev_num_text(v, 10, '', t, sizeof t);
        if(len + strlen(t) + 3 < sizeof trig_digits) snprintf(trig_digits + len, sizeof trig_digits - len, "%s%s", len ? ", " : "", t);
    }
    char *u = trig_unit[nrows];
    snprintf(u, sizeof trig_unit[0], deg ? DEG " (%s rad)" : " rad (%s" DEG ")", o);
    char const *keep = res_unit;
    res_unit = u;
    add_row(lab, dec ? c_flt(round(v * 100) / 100) : x);
    res_unit = keep;
}

/* G7: "lab" and the values of Working line wi added: 37/100+9/125 (FORMAT: 0.37+0.072) */
static void terms_row(char const *lab, int wi)
{
    if(nrows >= MAXR) return;
    row_t *r = &rows[nrows++];
    snprintf(r->lab, sizeof r->lab, "%s", lab);
    r->x = r->d = NULL;
    r->blue = false;
    r->unit = "";
    int n = 0;
    for(char const *t = cas_work_txt(wi); *t; t++) n += *t == '\x06';
    for(int pass = 0; pass < 2; pass++) {
        expr_t *e = m2_new(NULL, 0, false);
        if(!e) return;
        cursor_t c = { e, 0 };
        bool same = true;
        for(int k = 0; k < n; k++) {
            cx v = cas_work_ref(wi, k), d = pass ? cas_to_decimal(v) : v;
            same = same && !c_cmp(d, v);
            expr_t *s = d ? show(d) : NULL;
            if(k) m2_insert_char(&c, '+');
            if(s) { m2_insert_expr(&c, s); m2_free(s); }
        }
        if(pass && same) { m2_free(e); return; }
        if(pass) { r->d = e; any_dec = true; }
        else r->x = e;
    }
}
/* G7: Find's probability as it is written: P(1<=X<5)=P(1<=X<=4), =the values added, =the total */
static void dt_rows(cx el)
{
    bool step = cas_dt_step >= 0 && cas_dt_step < cas_work_n(), sum = cas_dt_sum >= 0 && cas_dt_sum < cas_work_n();
    add_text(step ? cas_work_label(cas_dt_step) : cas_slot_name[3], false);
    if(sum) terms_row("=", cas_dt_sum);
    add_row("=", c_arg(el, 1));
}

static bool run_cmd(char const *cmd)
{

    free_results();
    res_first = 0;
    res_dec = any_dec = false;
    res_unit = "";
    char const *letter = strstr(a[0], "theta") ? "theta" : "x";
    expr_t *out = m2_new(NULL, 0, false);
    if(!out) return false;
    int code = EV_SYNTAX;
    cas_keep_ans = true;
    cas_show_paren = which >= X_VANGLE;     /* HOMES2: (1, 2, 3), not braces, in the Working */
    cas_show_lower = which >= X_DIVA && !caps() && which != X_IFORM;    /* ... and its letters as on the Result (w, k; the lines' L, M stay) */
    bool ok = which == X_LINES ? lines_line(&code) : which == X_AREA ? area_line(&code) : cas_line(cmd, out, &code);
    transf_reversed = false;
    if(ok && code == EV_OK && which == X_TRANSF) {
        /* UX7: not found this way: try the other way and say so */
        char t[24];
        m2_to_linear(out, t, sizeof t);
        expr_t *o2 = strcmp(t, "Not Found") ? NULL : m2_new(NULL, 0, false);
        int c2 = EV_SYNTAX;
        if(o2 && cas_line(transf_rev, o2, &c2) && c2 == EV_OK && (m2_to_linear(o2, t, sizeof t), strcmp(t, "Not Found"))) {
            m2_free(out);
            out = o2;
            transf_reversed = true;
        }
        else if(o2) { m2_free(o2); m2_clear(out); ok = cas_line(cmd, out, &code); }     /* the first way's Working back */
    }
    cas_show_paren = cas_show_lower = false;
    cas_keep_ans = false;
    if(!ok || code != EV_OK) {
        m2_free(out);
        char const *why = ok ? ev_reason : NULL;
        /* a reason that names the typed command's arguments says nothing here */
        if(which == X_LINES) line = lines_bad;          /* NOV2FIX3: its own reasons, on the field */
        else if(which == X_AREA) line = area_bad;       /* NOV3FIX3 */
        else if(why && strncmp(why, "Can't solve: ", 13) && (strchr(why, '(') || strchr(why, ':') || strstr(why, "Check the brackets")))
            why = which >= X_MDET && !calcx() ? "Check each entry" : which == X_BTERM ? "f(x): a bracket to a power" : which == X_BINOM ? "Bracket: a bracket to a power" : "Check each field";
        if(ok && code == EV_MATH && which == X_MINV) why = "det=0: no inverse";
        error((which == X_LINES || which == X_AREA) && why && !strncmp(why, "Fill in", 7) ? "Missing Value" : ev_message(ok ? code : EV_SYNTAX), why);
        return false;
    }
    work_rows = cas_work_rows;
    work_n = cas_work_nrows;
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    /* HOMES3: Form a DE's "To solve it: dsolve(Ans)" is Calculate's route; here it is TOOLS > Solve It */
    for(int i = work_n - 1; i >= 0 && is_formed(); i--) {
        char t[200] = "";
        m2_to_linear(work_rows[i], t, sizeof t);
        if(!strstr(t, "dsolve")) continue;
        m2_free(work_rows[i]);
        memmove(work_rows + i, work_rows + i + 1, (work_n - i - 1) * sizeof *work_rows);
        work_n--;
    }
    cx v = cas_last;
    char lab[40];
    if(!v) {
        /* a word for an answer: No Solution, Sign Change ... */
        if(which == X_SIGN) {
            cx f = cas_parse(a[0]), lo = cas_parse(a[1]), hi = cas_parse(a[2]);
            double fa, fb;
            bool jump = false;
            if(f && !cas_error && c_type(f) == C_REL && c_kind(f) == R_EQ) {
                /* NOV0FIX1: the equation as printed (x³=e^(6-2x)): f(x) = left - right, the M1 line */
                f = c_sub(c_arg(f, 0), c_arg(f, 1));
                add_row("f(x)=", f);
                if(nrows) { m2_free(rows[nrows - 1].d); rows[nrows - 1].d = NULL; }
            }
            int sym = f ? cas_main_symbol(f) : -1;
            int k = f && lo && hi && !cas_error ? cas_signchange(f, sym >= 0 ? sym : S_X, lo, hi, &fa, &fb, &jump) : -1;
            if(k >= 0) {
                char xa[24], xb[24], na[24], nb[24];
                ev_num_text(cas_eval(lo, NULL), 10, '-', xa, sizeof xa);
                ev_num_text(cas_eval(hi, NULL), 10, '-', xb, sizeof xb);
                ev_num_text(fa, 10, '\x87', na, sizeof na);
                ev_num_text(fb, 10, '\x87', nb, sizeof nb);
                snprintf(lab, sizeof lab, "f(%s)=%s", xa, na); add_text(lab, false);
                snprintf(lab, sizeof lab, "f(%s)=%s", xb, nb); add_text(lab, false);
                if(jump) { add_text("f is not continuous between", true); add_text("them: no conclusion", true); }
                else if(k) {
                    /* NOV2FIX1: the ends as typed and f's own letter: "a root lies in π/5 < θ < 2π/5" (AQA 7357/1 Jun22
                       Q10b: R1 needs π/5 and 2π/5 in the conclusion), never cut off */
                    add_text("Sign change and f continuous,", true);
                    /* NOV3FIX1: a decimal end stays a decimal (1.5<x<1.6 as typed, never 3/2<x<8/5) */
                    cx dlo = strchr(a[1], '.') ? c_flt(cas_eval(lo, NULL)) : lo;
                    cx dhi = strchr(a[2], '.') ? c_flt(cas_eval(hi, NULL)) : hi;
                    cx in = c_rel(R_LT, c_rel(R_LT, dlo, c_sym(sym >= 0 ? sym : S_X)), dhi);
                    add_row("so a root lies in ", in);
                    if(nrows) { m2_free(rows[nrows - 1].d); rows[nrows - 1].d = NULL; }
                }
                else { add_text("Same sign: no root shown", true); add_text("(there may be an even number)", true); }
            }
        }
        if(which == X_VMEET) {
            char t[40];
            linear(out, t, sizeof t);
            add_text(strncmp(t, "Parallel", 8) ? "Skew" : "Parallel", false);
            add_text("The lines do not meet", true);
        }
        if(which == X_FACTOR) {
            /* f(a), then the factor theorem's conclusion in words */
            cx p = cas_parse(given_ascii), at = cas_parse(a[1]);
            if(p && at && !cas_error) {
                cx fa = cas_simplify(cas_subst(p, S_X, at));
                int64_t P, Q;
                cx X1 = c_sym(S_X), fac = c_rational(at, &P, &Q) ? c_sub(c_mul(c_int(Q), X1), c_int(P)) : c_sub(X1, at);
                char av[24], ft[40], lab[64];
                linear(fv[1], av, sizeof av);
                expr_t *fe = show(cas_simplify(fac));
                linear(fe, ft, sizeof ft);
                m2_free(fe);
                snprintf(lab, sizeof lab, "f(%s)=", av);
                if(!cas_error) add_row(lab, fa);
                if(c_is(fa, 0)) snprintf(lab, sizeof lab, "f(%s)=0: (%s) is a factor", av, ft);
                else snprintf(lab, sizeof lab, "Not 0: (%s) is not a factor", ft);
                add_text(lab, true);
                if(!c_is(fa, 0)) add_row("Remainder=", fa);
            }
        }
        if(which == X_SHOW || which == X_VERIFY || which == X_INDUCT || which == X_TRANSF) {
            /* HOMES4: the word, then each step (the Working's own rows: what it says in blue, then the line) */
            /* UX9: the word is the headline, the steps below it in the Working's font */
            res_head = 1;
            row_t *r = &rows[nrows++];
            r->lab[0] = 0; r->x = out; out = NULL; r->d = NULL; r->blue = false; r->unit = "";
            if(which == X_TRANSF) transf_headline(r);
            if(which == X_TRANSF && transf_reversed) add_wrapped(transf_note, true);      /* UX7 */
            for(int i = 0; i < cas_work_n() && nrows < MAXR - 1; i++) {
                char const *l = cas_work_label(i);
                cx e = cas_work_expr(i);
                if(which == X_TRANSF && r->wrap && transf_move(l)) continue;     /* UX9: in the headline */
                /* a short label on the row (n=1: left side=1), a long one above it */
                /* UX7: Transformation of a trig graph in Degree: its shifts and alpha are angles (60°, (60°, 4)) */
                bool ang = which == X_TRANSF && transf_trig && ev_angle == ANGLE_DEG && e && l
                           && (strstr(l, "c=") || !strcmp(l, AL "=") || !strncmp(l, "Max", 3) || !strncmp(l, "Min", 3));
                bool vec = which == X_TRANSF && transf_trig && ev_angle == ANGLE_DEG && e && l && strstr(l, "vector");
                int n0 = nrows;
                if(ang) res_unit = DEG;
                if(e && l && l[0] && strlen(l) <= 18 && expr_width(e) + 16 * (int)strlen(l) + 30 <= 360) add_row(l, e);
                else if(e) { if(l && l[0]) add_wrapped(l, true); add_row("", e); }
                else if(cas_work_txt(i)[0] && (strchr(cas_work_txt(i), 1) || (which == X_SHOW && cas_work_asis(i))) && nrows < MAXR - 1) {
                    /* NOV1FIX3: and Show That's lines with values in them (F(pi/2)-F(0)=(...)-(...)) */
                    /* NOV0FIX3: a taught line (Multiply top and bottom by (1-√2√n)/(1-√2√n)) in maths, as the others */
                    if(l && l[0]) add_wrapped(l, true);
                    row_t *t = &rows[nrows++];
                    t->lab[0] = 0; t->d = NULL; t->blue = false; t->unit = "";
                    show_taught = i;
                    t->x = show(0);
                    show_taught = -1;
                }
                else { char t[64]; work_line_text(i, t, sizeof t); add_wrapped(t, true); }
                res_unit = "";
                if(vec && nrows > n0) { deg_first(rows[nrows - 1].x); deg_first(rows[nrows - 1].d); }
                /* NOV0FIX1: the Start as typed when it has cosec, sec or cot (the CAS reads them as 1/sin ...) */
                if(which == X_SHOW && l && !strcmp(l, "Start:") && nrows > n0 && fv[0] && (strstr(a[0], "sec(") || strstr(a[0], "cot("))) {
                    row_t *st = &rows[nrows - 1];
                    m2_free(st->x); m2_free(st->d);
                    st->x = m2_copy(fv[0], NULL, 0);
                    st->d = NULL;
                }
            }
        }
        if(which == X_VERIFY && nrows == 1 && !cas_work_n() && rows[0].x) {
            char t[24];
            linear(rows[0].x, t, sizeof t);
            if(!strcmp(t, "Identity")) add_text("The two sides agree for every x", true);
        }
        if(!nrows && nrows < MAXR) {
            row_t *r = &rows[nrows++];
            r->lab[0] = 0;
            r->x = out;
            out = NULL;
            r->d = NULL;
            r->blue = false;
            r->unit = "";
        }
        m2_free(out);
        goto done;
    }
    m2_free(out);
    switch(which) {
    case X_DE1: case X_DE1F: case X_DE2: {
        /* y=..., labelled; with letters in a, b, c the list has N=... after it */
        bool many = c_type(v) == C_LIST && c_n(v);
        cx sol = many ? c_arg(v, 0) : v;
        int dep = 24;
        if(which == X_DE1F) { sol = cas_de_back(sol, f_dep, f_ind); dep = f_dep; }
        cx ex = 0;
        if(c_type(sol) == C_REL && c_type(c_arg(sol, 0)) == C_SYM && c_kind(c_arg(sol, 0)) == dep && expr_width(c_arg(sol, 1)) + 40 > RES_W) {
            /* UX9: an answer wider than the screen (y=(e^-x(60sin x+55cos x)+10sin 2x-5cos 2x)/25: 21 RIGHTs) is
               expanded and set out a few terms a row, each row starting with its sign, as a series is */
            ex = cas_expand(c_arg(sol, 1));
            if(!ex || cas_error || c_type(ex) != C_ADD || c_n(ex) > 24) { cas_error = 0; ex = 0; }
        }
        if(ex) {
            char lt[8];
            snprintf(lt, sizeof lt, "%s", which == X_DE1F ? f_lab[2] : "y=");
            lt[strlen(lt) - 1] = 0;                 /* y (eq_rows puts the =) */
            expr_t *lhs = m2_new(NULL, 0, false);
            if(lhs) { cursor_t c = { lhs, 0 }; m2_insert_string(&c, lt); }
            eq_rows(lhs, ex, false);
            m2_free(lhs);
            m2_free(paste_x); m2_free(paste_d);
            paste_x = paste_d = NULL;
        }
        else if(c_type(sol) == C_REL && c_type(c_arg(sol, 0)) == C_SYM && c_kind(c_arg(sol, 0)) == dep)
            add_row(which == X_DE1F ? f_lab[2] : "y=", c_arg(sol, 1));
        else if(c_type(sol) == C_REL) {
            /* an implicit answer: each side on its own row */
            add_row("", c_arg(sol, 0));
            add_row("=", c_arg(sol, 1));
        }
        else add_row("", sol);
        for(int i = 1; many && i < c_n(v); i++) add_row("", c_arg(v, i));
        if(which == X_DE2) {
            /* the auxiliary equation am^2+bm+c=0, as taught (in the Working too) */
            cx co[3];
            bool ok = true;
            for(int i = 0; i < 3 && ok; i++) { co[i] = cas_parse(a[i + 1]); ok = co[i] && !cas_error; }
            if(ok) {
                cx m = c_sym('M' - 'A');
                cx aux = c_rel(R_EQ, cas_expand(c_add(c_add(c_mul(co[0], c_pow(m, c_int(2))), c_mul(co[1], m)), co[2])), c_int(0));
                if(!cas_error) {
                    /* m as taught (M with letters in a, b, c, as the answer's K); no decimals */
                    bool low = true, ad = any_dec;
                    for(int i = 0; i < 3; i++) for(int q = 0; q < 26; q++) if(!c_free_of(co[i], q)) low = false;
                    add_text("Auxiliary equation:", true);
                    force_lower = low;
                    add_row("", aux);
                    force_lower = false;
                    m2_free(rows[nrows - 1].d);
                    rows[nrows - 1].d = NULL;
                    any_dec = ad;
                    work_prepend("Auxiliary equation: ", aux, low);
                }
            }
            cas_error = 0;
            /* UX9: then the complementary function and the particular integral (the Working's rows) */
            for(int i = 0; i < cas_work_n() && nrows < MAXR - 2; i++) {
                char const *l = cas_work_label(i);
                cx e = cas_work_expr(i);
                if(l && e && (!strncmp(l, "CF", 2) || !strncmp(l, "PI", 2))) { add_row(l, e); m2_free(rows[nrows - 1].d); rows[nrows - 1].d = NULL; }
            }
        }
        else if(work_has("Separate")) add_text("Separate the variables", true);
        else if(work_has("Linear")) {
            cx I = work_find("Integrating factor");
            add_text(I ? "Linear: the integrating factor is" : "Linear: use an integrating factor", true);
            if(I) add_row("", I);
        }
        else if(work_has("Integrate")) add_text("Integrate both sides", true);
        if(which == X_DE1F && (f_dep != 24 || f_ind != S_X)) {
            char t[48];
            snprintf(t, sizeof t, "Solve with Y for %c, x for %c", f_dep == S_X ? 'x' : 'A' + f_dep, f_ind == S_X ? 'x' : 'A' + f_ind);
            work_prepend(t, 0, false);
        }
        constants_note(sol);
        break; }
    case X_DESYS:
        if(c_type(v) == C_LIST) for(int i = 0; i < c_n(v); i++) add_row("", c_arg(v, i));
        else add_row("", v);
        constants_note(v);
        break;
    case X_FPROP: case X_FTANK: case X_FFORCE: case X_FRATES: {
        add_row("", v);
        /* the equation as First Order takes it (dN/dT=f; V dV/dx=g: dV/dx=g/V), its letters kept */
        f_ok = false;
        int dep = -1, ind = -1;
        cx t = c_type(v) == C_REL ? cas_de_take(c_rel(R_EQ, c_arg(v, 0), c_int(1)), &dep, &ind) : 0;
        if(!t && which == X_FPROP && c_type(v) == C_REL) {
            /* K still a letter: Calculate's dsolve(Ans) refuses it; the amount and T are known here */
            cas_error = 0;
            dep = a[0][0] - 'A';
            ind = dep == 'T' - 'A' ? S_X : 'T' - 'A';
            t = c_int(1);
        }
        bool letter_ok = (dep == S_X || (dep >= 0 && dep < 26)) && (ind == S_X || (ind >= 0 && ind < 26)) && dep != ind;
        if(t && !cas_error && letter_ok) {
            cx f = cas_simplify(c_mul(c_arg(v, 1), t == c_int(1) || c_is(t, 1) ? c_int(1) : cas_de_back(t, dep, ind)));
            m2_free(f_rhs);
            f_rhs = f && !cas_error ? show(f) : NULL;
            f_dep = dep;
            f_ind = ind;
            f_ok = f_rhs != NULL;
        }
        cas_error = 0;
        if(f_ok) add_text("To solve it: TOOLS, Solve It", true);
        else if(which == X_FFORCE && ch[which][2] == 2) add_text("Second order: use Second Order", true);
        break; }
    case X_ISUB: case X_IPARTS: case X_IFORM: case X_IMEAN: case X_IRMS:
        /* HOMES4: the value (K=1, A=4/3 for a form with letters), then the check against the answer given */
        if(c_type(v) == C_LIST) for(int i = 0; i < c_n(v); i++) add_row("", c_arg(v, i));
        else {
            set_paste(v);
            add_value(which == X_IMEAN ? "Mean value=" : which == X_IRMS ? "RMS value=" : "Integral=", v);
            /* no limits: +c, as written (not pasted) */
            row_t *r = &rows[nrows - 1];
            for(int k = 0; k < 2 && (which == X_ISUB || which == X_IPARTS) && !a[3][0]; k++) {
                expr_t *e = k ? r->d : r->x;
                if(e) { cursor_t c = { e, e->n }; m2_insert_string(&c, "+c"); }
            }
        }
        for(int i = 0; i < cas_work_n(); i++) {
            char const *l = cas_work_label(i);
            if(l && (strstr(l, "printed") || strstr(l, "Not equal"))) {
                /* "the printed form" is the answer the question gives */
                char t[64], u[80], *p;
                work_line_text(i, t, sizeof t);
                if((p = strstr(t, "the printed form"))) { *p = 0; snprintf(u, sizeof u, "%sthe answer given%s", t, p + 16); }
                else snprintf(u, sizeof u, "%s", t);
                add_text(u, true);
            }
        }
        break;
    case X_SMALL: add_row("y" "\xe6\xb1", v); break;        /* PFIX1: y ~ 3x+1 */
    case X_BINOM: case X_MACL: case X_KNOWN: {
        /* (2+3x)^5=32+240x+..., then where it is valid and the estimate */
        bool many = c_type(v) == C_LIST && c_n(v);
        /* the left side as typed: f(x), or (a+bx) to the n */
        if(which == X_BINOM && a[3][0]) {       /* NOV1FIX2: One term: Power of x */
            set_paste(v);
            add_row("Term=", v);
            cx co = cas_simplify(cas_subst(v, S_X, c_int(1)));
            if(co && !cas_error) add_row("Coefficient=", co);
            cas_error = 0;
            break;
        }
        expr_t *lhs = fv[0] ? m2_copy(fv[0], NULL, 0) : NULL;
        cx s = many ? c_arg(v, 0) : v;
        bool more = which != X_BINOM;
        if(which == X_BINOM && c_type(s) == C_ADD) {
            /* a whole power n: the CAS gives every term; keep the first Terms (rising powers) */
            int keep = atoi(a[1]);
            cx acc = 0, co[13];
            for(int i = 0; i < c_n(s); i++) {
                cx t = c_arg(s, i);
                int d = c_free_of(t, S_X) ? 0 : cas_poly(t, S_X, co, 12);
                if(d < 0 || d >= keep) { more = true; continue; }
                acc = acc ? c_add(acc, t) : t;
            }
            if(acc) s = acc;
        }
        eq_rows(lhs, s, more);
        m2_free(lhs);
        /* where it is valid (|x|<1/2, or x>-1/2 and x<=1/2), then the estimate */
        for(int i = 1, nv = 0; many && i < c_n(v); i++) {
            if(c_type(c_arg(v, i)) == C_REL) add_row(nv++ ? "and " : "Valid for ", c_arg(v, i));
            else add_row("Estimate=", c_arg(v, i));
        }
        break; }
    case X_CIS: case X_CISBIN: case X_SUMS: case X_PAREA: case X_PDIFF:
        if(which <= X_CISBIN) set_paste(v);
        add_value(which == X_PAREA ? "Area=" : which == X_PDIFF ? "dy/dx=" : "Sum=", v);
        if(which == X_PDIFF && a[2][0]) {
            /* UX7: At T=: the gradient there and the point (x, y) */
            cx T = cas_parse(a[2]), xt = cas_parse(a[0]), yt = cas_parse(a[1]);
            int ts = xt && cas_main_symbol(xt) >= 0 ? cas_main_symbol(xt) : 19;
            if(T && xt && yt && !cas_error) {
                char tl[24];
                linear(fv[2], tl, sizeof tl);
                snprintf(lab, sizeof lab, "At T=%s", tl);
                add_text(lab, true);
                cx dv = cas_simplify(cas_subst(v, ts, T));
                bool dv_ok = dv && !cas_error && c_free_of(dv, ts);     /* PFIX4: else dx/dt = 0 there (upright) */
                if(dv && !cas_error) add_row("dy/dx=", dv);
                else add_text("dx/dt=0 there: no gradient", true);
                cas_error = 0;
                cx px = cas_simplify(cas_subst(xt, ts, T)), py = cas_simplify(cas_subst(yt, ts, T));
                if(px && py && !cas_error) point_row("Point ", c_list((cx[]){ px, py }, 2));
                if(px && py && !cas_error) {
                    /* PFIX4: the tangent and normal there, as the mark scheme writes them */
                    cx ln[4];
                    int nl = cas_tangent_lines(dv_ok ? dv : 0, px, py, ln);
                    for(int i = 0; i < nl && !cas_error; i++) {
                        if(i == 0) add_text("Tangent:", true);
                        if(i == (nl == 4 ? 2 : 1)) add_text("Normal:", true);
                        add_row("", ln[i]);
                    }
                }
            }
            cas_error = 0;
        }
        break;
    case X_RANGE:
        /* PFIX2: the range as inequalities (one row each: "or" between), then the summary lines */
        add_text(fv[1] || fv[2] ? "For these x, the range is" : "For all real x, the range is", true);
        if(c_type(v) == C_LIST) for(int i = 0; i < c_n(v); i++) { if(i) add_text("or", true); add_row("", c_arg(v, i)); }
        else add_row("", v);
        work_result_lines();
        break;
    case X_INVERSE: case X_COMPOSE:
        /* PFIX2: the lines from the Working's answer on; Draw graphs the answer with its domain */
        set_draw();
        if(cas_range_first < 0) add_row(which == X_INVERSE ? "f\xe5\xca(x)=" : "gf(x)=", c_type(v) == C_LIST ? c_arg(v, 0) : v);
        work_result_lines();
        break;
    case X_LINMOD: case X_PCART:
        add_row("", cas_subst(v, 'X' - 'A', c_sym(S_X)));     /* y=3xåÂ: X as the x key types it */
        if(which == X_PCART && cas_pcart_u) {      /* PFIX4: which root, and why (the T range) */
            add_row("", cas_subst(c_rel(R_EQ, cas_pcart_u, cas_pcart_w), 'X' - 'A', c_sym(S_X)));
            char u[40] = "", lo[24] = "", hi[24] = "", t[120];
            expr_t *e = show(cas_pcart_u);
            if(e) { m2_to_linear(e, u, sizeof u); m2_free(e); }
            if(fv[2]) linear(fv[2], lo, sizeof lo);
            if(fv[3]) linear(fv[3], hi, sizeof hi);
            if(cas_pcart_sign == 2) snprintf(t, sizeof t, "Positive root taken: the range of T decides (For T from, to)");
            else if(cas_pcart_sign) snprintf(t, sizeof t, "%s root, since %s%s0 for %s\x10T\x10%s", cas_pcart_sign > 0 ? "Positive" : "Negative",
                                            u, cas_pcart_sign > 0 ? "\x12" : "\x10", lo, hi);
            else snprintf(t, sizeof t, "Both roots: %s changes sign for %s\x10T\x10%s", u, lo, hi);
            add_wrapped(t, true);
        }
        break;
    case X_BTERM: {
        set_paste(v);
        add_row("Term=", v);
        cx co = cas_simplify(cas_subst(v, S_X, c_int(1)));
        if(co && !cas_error) add_row("Coefficient=", co);
        cas_error = 0;
        break; }
    case X_RFORM: {
        /* 5sin(x+tan-1(4/3)), R=, alpha= (FORMAT: in decimals), where the max and min are */
        set_paste(v);
        {   /* UX9: an angle to 4 s.f. in a headline that would not fit (the full value is the alpha row) */
            cx hv = c_has_float(v) && expr_width(v) > RES_W ? round_sf(v, 4) : v;
            if(!hv || cas_error) { cas_error = 0; hv = v; }
            add_row("", hv);
        }
        {   /* UX7: Best fit names the form; a picked form with no acute alpha says which form fits */
            static char const *const fname[5] = { "", "R sin(x+" AL ")", "R sin(x-" AL ")", "R cos(x+" AL ")", "R cos(x-" AL ")" };
            if(!ch[which][3] && cas_rform_used >= 1 && cas_rform_used <= 4) {
                snprintf(lab, sizeof lab, "Best fit: %s%s", cas_rform_neg ? "-" : "", fname[cas_rform_used]);
                add_text(lab, true);
            }
            if(cas_rform_why) add_text(cas_rform_why, true);
        }
        cx R = work_find("R="), al = work_find(AL "=");
        if(R) add_row("R=", R);
        if(al) { res_unit = ev_angle == ANGLE_DEG ? DEG : ""; add_row(AL "=", al); res_unit = ""; }
        for(int i = 0; i < cas_work_n(); i++) {
            char const *l = cas_work_label(i);
            if(l && (!strncmp(l, "Max", 3) || !strncmp(l, "Min", 3)) && cas_work_expr(i)) {
                snprintf(lab, sizeof lab, "%s at ", l[1] == 'a' ? "Max" : "Min");
                res_unit = ev_angle == ANGLE_DEG ? DEG : "";
                add_row(lab, cas_work_expr(i));
                res_unit = "";
            }
        }
        break; }
    case X_DTABLE: case X_CPDF:
        /* E(X)=, Var(X)=, then SD= (and a letter's value first, the median last; G7: Find's probability after the letter) */
        for(int i = 0; c_type(v) == C_LIST && i < c_n(v); i++) {
            cx el = c_arg(v, i);
            if(which == X_DTABLE && c_type(el) == C_REL && c_type(c_arg(el, 0)) == C_SYM && c_kind(c_arg(el, 0)) == S_F0 + 3) {
                dt_rows(el);
                continue;
            }
            add_row("", el);
            if(c_type(el) == C_REL && c_type(c_arg(el, 0)) == C_SYM && c_kind(c_arg(el, 0)) == S_F0 + 2) {
                cx sd = cas_simplify(c_sqrt(c_arg(el, 1)));
                if(sd && !cas_error) add_row("SD=", sd);
                cas_error = 0;
            }
        }
        break;
    case X_LEASTN: {
        char t[24];
        linear(fv[1], t, sizeof t);
        snprintf(lab, sizeof lab, "P(at least one)>%s when", t);
        add_text(lab, true);
        add_row("n=", v);
        break; }
    case X_RTH: {
        int r = atoi(a[0]), n = atoi(a[1]);
        snprintf(lab, sizeof lab, "%d%s success on trial %d:", r, ordinal(r), n);
        add_text(lab, true);
        add_row("P=", v);
        break; }
    case X_TRIG: {
        res_unit = ev_angle == ANGLE_DEG ? DEG : "";
        snprintf(lab, sizeof lab, "%s=", letter[0] == 't' ? THETA : "x");
        {   /* "Every root in 0<=x<=360:" first, in blue */
            char ends[2][24], head[64];
            for(int e = 0; e < 2; e++) {
                if(fv[e + 1]) m2_to_linear(fv[e + 1], ends[e], sizeof ends[e]);
                else snprintf(ends[e], sizeof ends[e], "%s", default_shown(&form->f[e + 1]));
            }
            snprintf(head, sizeof head, "Every root in %s\x10%s\x10%s%s:", ends[0], letter[0] == 't' ? THETA : "x", ends[1], res_unit);
            add_text(head, true);
        }
        trig_digits[0] = 0;
        if(c_type(v) == C_LIST) for(int i = 0; i < c_n(v); i++) trig_row(lab, c_arg(v, i));
        else trig_row(lab, v);
        if(trig_digits[0] && os_extras) {     /* NOV3FIX1: the Working's last row: every digit of the roots shown to 2 dp */
            expr_t **w = realloc(work_rows, (work_n + 1) * sizeof *w);
            expr_t *e = w ? m2_new(NULL, 0, false) : NULL;
            if(w) work_rows = w;
            if(e) {
                cursor_t c = { e, 0 };
                char t[160];
                snprintf(t, sizeof t, "%s=%s", letter[0] == 't' ? THETA : "x", trig_digits);
                m2_insert_string(&c, t);
                work_rows[work_n++] = e;
            }
        }
        /* the roots left out where the equation is undefined, with the reason (the Working's own rows, small, in blue) */
        for(int i = 0; i < cas_work_n(); i++) {
            char const *l = cas_work_label(i);
            if(!l || strncmp(l, "Rejected", 8)) continue;
            for(int j = i; j <= i + 1 && j < cas_work_n() && nrows < MAXR; j++) {
                char const *lj = cas_work_label(j);
                if(j > i && (!lj || !strstr(lj, "there"))) break;
                char t[64];
                work_line_text(j, t, sizeof t);
                add_text(t, true);
            }
        }
        break; }
    case X_SIMULT: {
        /* one set {x=.., Y=..}, or a list of them */
        bool many = c_type(v) == C_LIST && c_n(v) && c_type(c_arg(v, 0)) == C_LIST;
        int ns = many ? c_n(v) : 1;
        for(int s = 0; s < ns; s++) {
            cx set = many ? c_arg(v, s) : v;
            if(ns > 1) { snprintf(lab, sizeof lab, "Solution %d", s + 1); add_text(lab, true); }
            int n = c_type(set) == C_LIST ? c_n(set) : 1;
            cx el[8];
            for(int i = 0; i < n && i < 8; i++) el[i] = n == 1 && c_type(set) != C_LIST ? set : c_arg(set, i);
            if(n > 8) n = 8;
            /* x before y before z, as written */
            for(int i = 1; i < n; i++)
                for(int j = i; j > 0; j--) {
                    cx p = el[j - 1], q = el[j];
                    int sp = c_type(p) == C_REL && c_type(c_arg(p, 0)) == C_SYM ? c_kind(c_arg(p, 0)) : 99;
                    int sq = c_type(q) == C_REL && c_type(c_arg(q, 0)) == C_SYM ? c_kind(c_arg(q, 0)) : 99;
                    if(sp == S_X) sp = 'X' - 'A';           /* x with X */
                    if(sq == S_X) sq = 'X' - 'A';
                    if(sq < sp) { el[j - 1] = q; el[j] = p; }
                }
            for(int i = 0; i < n; i++) add_row("", el[i]);
        }
        res_head = nrows;           /* UX9: every solution is the answer (Solution 2 in the big font too) */
        {   /* PFIX4: each surd the other way, 2 sqrt 2 = sqrt 8 (a question asking for x = +-sqrt n reads it off) */
            int64_t done[4];
            int nd = 0;
            for(int s = 0; s < ns && nd < 4; s++) {
                cx set = many ? c_arg(v, s) : v;
                for(int i = 0; i < (c_type(set) == C_LIST ? c_n(set) : 0) && nd < 4; i++) {
                    cx e = c_arg(set, i);
                    if(c_type(e) != C_REL) continue;
                    cx val = c_arg(e, 1);
                    int64_t w = cas_surd_whole(val);
                    if(w < 0) { w = -w; val = c_neg(val); }
                    bool seen = !w;
                    for(int k = 0; k < nd; k++) if(done[k] == w) seen = true;
                    if(seen) continue;
                    if(!nd) add_text("Other form:", true);
                    done[nd++] = w;
                    add_row("", c_rel(R_EQ, val, c_raw(C_POW, (cx[]){ c_int(w), c_rat(1, 2) }, 2)));
                    if(nrows) rows[nrows - 1].d = rows[nrows - 1].x;   /* exact under FORMAT too: 2.83=2.83 says nothing */
                }
            }
        }
        break; }
    case X_AREA: add_value("Area=", v); break;    /* NOV3FIX3: the Working under it */
    case X_LINES: {
        /* NOV2FIX3: the answers (a line as its Working line), then every method line under them */
        for(int i = 0; i < lines_n; i++) {
            cas_ans_t const *q = &lines_ans[i];
            if(q->work >= 0) add_taught(q->lab, q->work);
            else if(!q->v) add_text(q->lab, false);
            else if(c_type(q->v) == C_LIST) {
                int n0 = nrows;
                point_row(q->lab, q->v);
                if(nrows > n0 && rows[n0].x) {
                    int w, up, down;
                    m2_measure(rows[n0].x, &w, &up, &down);
                    if(RES_X + os_text_width(OSF_MATH, q->lab) + 8 + w > at_right(377)) {
                        /* the label above the point when both do not fit */
                        row_t t = rows[n0];
                        nrows = n0;
                        add_text(q->lab, false);
                        rows[nrows] = t;
                        rows[nrows].lab[0] = 0;
                        nrows++;
                    }
                }
            }
            else add_value(q->lab, q->v);
        }
        res_head = nrows;
        for(int i = 0; i < cas_work_n() && nrows < MAXR - 2; i++) {
            char const *l = cas_work_label(i);
            if(l && l[0]) add_wrapped(l, true);
            if(cas_work_txt(i)[0]) add_taught("", i);
        }
        break; }
    case X_CIRCLE3: case X_CIRCLE: {
        cx cr = which == X_CIRCLE ? v : cas_circle(v);
        if(cr && !cas_error && c_type(cr) == C_LIST && c_n(cr) == 2) {
            point_row("Centre=", c_arg(cr, 0));
            add_row("Radius=", c_arg(cr, 1));
            cx e = circle_eq(cr);
            if(e && !cas_error) add_row("", e);
        }
        if(which == X_CIRCLE3) add_row("", cas_subst(v, 'X' - 'A', c_sym(S_X)));      /* x as the x key types it */
        break; }
    case X_NEWTON: case X_FIXED: {
        int n = c_type(v) == C_LIST ? c_n(v) : 0;
        if(which == X_NEWTON && work_has("f(x)=")) {          /* NOV0FIX1: the equation as printed: f(x) = left - right first */
            add_row("f(x)=", work_find("f(x)="));
            if(nrows) { m2_free(rows[nrows - 1].d); rows[nrows - 1].d = NULL; }
        }
        for(int i = 0; i < n; i++) { sub_name(lab, sizeof lab, "x", i + ch[which][1]); add_row(lab, c_arg(v, i)); }     /* PFIX3: from x0 or x1 */
        break; }
    case X_TRAP: {
        /* NOV0FIX2: h, the rule with the values put in, the estimate; below the x-axis the area is its size */
        /* NOV2FIX1: the answer first, in the big font, never cut off (the label above a value too wide for one
           row); then the method: the ordinates as the question counts them, h, the rule with the values put in */
        cx h = work_find("h=");
        add_fit("Estimate=", v);
        if((c_type(v) == C_NUM || c_type(v) == C_FLT) && c_float(v) < 0) {
            add_text("Below the x-axis: Area=|Estimate|", true);
            add_fit("Area=", c_flt(-c_float(v)));
        }
        res_head = nrows;
        if(trap_strips > 0) {
            snprintf(lab, sizeof lab, "Ordinates: %d, Strips: %d", trap_strips + 1, trap_strips);
            add_text(lab, false);
        }
        if(h) add_row("h=", h);
        for(int i = 0; i + 1 < cas_work_n(); i++)
            if(!strncmp(cas_work_label(i), "h/2 (", 5) && !cas_work_expr(i + 1) && cas_work_label(i + 1)[0] != 'C') add_wrapped(cas_work_label(i + 1), false);
        break; }
    case X_VANGLE: {
        cx c = work_find("cos");
        res_unit = DEG;
        add_row("Angle=", v);
        res_unit = "";
        if(c) add_row("cos(Angle)=", c);
        static char const *const w[1] = { "perpendicular" };
        work_notes(w, 1);
        break; }
    case X_VMEET:
        point_row("Meet at ", v);
        break;
    case X_VPLANE: {
        cx n = work_find("n=");
        add_row("Plane: ", v);
        if(n) point_row("Normal n=", n);
        break; }
    case X_VDIST:
        add_row("Distance=", v);
        break;
    case X_VMAG:                                    /* WK1 */
        if(c_type(v) == C_LIST) point_row("Vector=", v);
        else add_row("|a|=", v);
        break;
    case X_VAB:
        add_row("|AB|=", v);
        break;
    case X_VDIV:
        point_row("P=", v);
        break;
    case X_VPAR:
        add_row("", v);
        break;
    case X_VPGRAM:
        point_row("D=", v);
        break;
    case X_VTRI: {
        add_row("Area=", v);
        static char const *const side[3] = { "|AB|=", "|AC|=", "|BC|=" };
        for(int i = 0; i < 3; i++) { cx s = work_find(side[i]); if(s) add_row(side[i], s); }
        static char const *const w[3] = { "right angle", "isosceles", "equilateral" };
        work_notes(w, 3);
        break; }
    case X_DIVA: case X_DIVL: case X_DIVQ:
        if(c_type(v) == C_LIST && c_n(v) == 2) {
            add_row("Quotient=", c_arg(v, 0));
            add_row("Remainder=", c_arg(v, 1));
            if(c_is(c_arg(v, 1), 0)) add_text("Remainder 0: it is a factor", true);
        }
        break;
    case X_RPK: case X_RPPLUS: case X_RPINV: case X_RPSQ: {
        /* "New roots: 2a, 2b, 2c" (alpha, beta ...), then the equation */
        static char const *const gr[4] = { AL, BE, GA, DE };
        char k[24] = "", t[64] = "New roots: ";
        linear(fv[1], k, sizeof k);
        int deg = 0;
        cx cf[9];
        cx p = cas_parse(given_ascii);
        if(p && !cas_error) deg = cas_poly(cas_expand(p), S_X, cf, 8);
        for(int i = 0; i < deg && i < 4; i++) {
            size_t l = strlen(t);
            char const *g = gr[i];
            if(which == X_RPK) snprintf(t + l, sizeof t - l, "%s%s%s", i ? ", " : "", k, g);
            else if(which == X_RPPLUS) snprintf(t + l, sizeof t - l, "%s%s%s%s", i ? ", " : "", g, k[0] == '-' || k[0] == '\x87' ? "" : "+", k);
            else if(which == X_RPINV) snprintf(t + l, sizeof t - l, "%s1/%s", i ? ", " : "", g);
            else snprintf(t + l, sizeof t - l, "%s%s" SQ, i ? ", " : "", g);
        }
        if(deg > 4) { size_t l = strlen(t); snprintf(t + l, sizeof t - l, ", ..."); }
        add_text(t, true);
        add_row("", v);
        break; }
    case X_MDET: {
        char lab[16];
        snprintf(lab, sizeof lab, "det %s=", given_name);
        add_row(lab, v);
        cx s = work_find("Singular");
        int u = -1;
        for(int q = 0; q < S_PI && u < 0; q++) if(!c_free_of(v, q)) u = q;
        if(s && u >= 0) {
            /* "No inverse when x=3/2" */
            char nm[16] = "", lab[24];
            expr_t *ne = show(c_sym(u));
            linear(ne, nm, sizeof nm);
            m2_free(ne);
            snprintf(lab, sizeof lab, "%s=", nm);
            add_text("No inverse (singular) when", true);
            if(c_type(s) == C_LIST) for(int i = 0; i < c_n(s); i++) add_row(lab, c_arg(s, i));
            else add_row(lab, s);
        }
        else {
            static char const *const w[2] = { "singular", "has an inverse" };
            work_notes(w, 2);
        }
        break; }
    case X_MINV: {
        /* A^-1 = 1/det x the adjugate, as written */
        cx det = work_find("det=");
        if(!det || c_is(det, 0) || nrows >= MAXR) break;
        int n = c_n(v);
        cx adj[3];
        for(int i = 0; i < n && i < 3; i++) {
            cx rw[3];
            for(int j = 0; j < n && j < 3; j++) rw[j] = cas_simplify(c_mul(c_arg(c_arg(v, i), j), det));
            adj[i] = c_list(rw, n);
        }
        cx am = c_list(adj, n);
        row_t *r = &rows[nrows++];
        r->lab[0] = 0;
        r->blue = false;
        r->unit = "";
        r->x = r->d = NULL;
        for(int pass = 0; pass < 2; pass++) {
            /* FORMAT: the inverse's own entries as decimals */
            if(pass) { cx dv = cas_to_decimal(v); if(!dv || cas_error || !c_cmp(dv, v)) break; any_dec = true; }
            expr_t *e = m2_new(NULL, 0, false), *de = show(det), *ge = grid_of(pass ? v : am, pass);
            if(e && de && ge) {
                cursor_t c = { e, 0 };
                m2_insert_string(&c, given_name);
                m2_insert_pow(&c, "\x87" "1");
                m2_insert_char(&c, '=');
                if(pass) {
                    m2_insert_expr(&c, ge);
                    int ww, up, down;
                    m2_measure(e, &ww, &up, &down);
                    if(ww > 340) {
                        /* too wide for 10-figure decimals */
                        m2_clear(e);
                        c = (cursor_t){ e, 0 };
                        /* (1/det to 3 figures) x the adjugate */
                        double f = 1 / cas_eval(det, NULL);
                        char t[24];
                        snprintf(t, sizeof t, "%.3g", f);
                        expr_t *ae = grid_of(am, false), *fe = isfinite(f) ? show(c_flt(atof(t))) : NULL;
                        m2_insert_string(&c, given_name);
                        m2_insert_pow(&c, "\x87" "1");
                        m2_insert_char(&c, '=');
                        if(fe) { m2_insert_expr(&c, fe); m2_insert_char(&c, 0xa9); }
                        if(ae) m2_insert_expr(&c, ae);
                        m2_free(ae);
                        m2_free(fe);
                    }
                    m2_free(de); m2_free(ge); r->d = e; continue;
                }
                m2_insert_frac(&c);
                m2_insert_char(&c, '1');
                m2_down(&c);
                m2_insert_expr(&c, de);
                m2_right(&c);
                m2_insert_expr(&c, ge);
            }
            m2_free(de);
            m2_free(ge);
            if(pass) r->d = e; else r->x = e;
        }
        break; }
    }
    /* what the Working concludes, under the numbers (trapezium: over- or underestimate; iteration: converges, staircase or cobweb) */
    /* NOV3FIX2: Fixed-Point's interval of width 0.001 first, under the values (AQA 7357/1 Jun21 Q7d) */
    for(int i = 0; i < cas_work_n() && which == X_FIXED; i++) {
        char const *l = cas_work_label(i);
        if(l && strstr(l, ": root in ")) add_text(l, true);
    }
    for(int i = 0; i < cas_work_n() && (which == X_TRAP || which == X_FIXED || which == X_NEWTON); i++) {
        char const *l = cas_work_label(i);
        if(l && (strstr(l, "estimate") || strstr(l, "onverge") || strstr(l, "diagram"))) add_text(l, true);
    }
    /* NOV0FIX3: no "OK: put it in the Calculate line" (nov0: nobody needs it); Small Angles without
       "Calculus: x in radians" (its approximations are radian ones by nature) */
    if(!strcmp(cas_note, EV_CALC_NOTE) && which != X_SMALL) add_text(EV_CALC_NOTE, true);      /* UX7: radian calculus under Deg / Gra */
    if(cas_area_note[0]) add_text(cas_area_note, false);                  /* PFIX3: the curve crosses the x-axis: the area */
done:
    /* the Working's first row: what was given */
    work_q = m2_new(NULL, 0, false);
    if(work_q) {
        cursor_t c = { work_q, 0 };
        if(which >= X_MDET && given_grid) {
            m2_insert_string(&c, given_name);
            m2_insert_char(&c, '=');
            m2_insert_expr(&c, given_grid);
        }
        if(which == X_DTABLE) {
            /* x=(1, 2, 3), P=(0.2, 0.5, 0.3) */
            int nr = table_rows();
            for(int col = 0; col < 2; col++) {
                m2_insert_string(&c, col ? ", P=(" : "x=(");
                for(int i = 0; i < nr; i++) {
                    if(i) m2_insert_string(&c, ", ");
                    if(tcell[i][col]) m2_insert_expr(&c, tcell[i][col]);
                }
                m2_insert_char(&c, ')');
            }
        }
        for(int i = 0; i < form->nf && which != X_DTABLE; i++) {
            field_t const *f = &form->f[i];
            if(f->kind == F_HEAD && !f->tag) continue;
            if(f->kind == F_CHOICE) {
                char t[40];
                choice_text(f, ch[which][i], t, sizeof t);
                if(c.pos) m2_insert_string(&c, ", ");
                m2_insert_string(&c, f->name);
                m2_insert_char(&c, ' ');
                m2_insert_string(&c, t);
                continue;
            }
            if(f->kind == F_GIVEN && given) {
                m2_insert_string(&c, f->name);
                m2_insert_expr(&c, given);
                continue;
            }
            if(f->kind == F_HEAD) {
                /* a=(1, 2, 3) */
                if(c.pos) m2_insert_string(&c, ", ");
                m2_insert_string(&c, f->tag);
                m2_insert_string(&c, "=(");
                for(int k = 1; k <= 3; k++) {
                    if(k == 3 && !fv[i + 3]) break;
                    if(k > 1) m2_insert_string(&c, ", ");
                    if(fv[i + k]) m2_insert_expr(&c, fv[i + k]);
                }
                m2_insert_char(&c, ')');
                i += 3;
                continue;
            }
            if(!fv[i] && !default_shown(f)) continue;
            if(c.pos) m2_insert_string(&c, ", ");
            m2_insert_string(&c, fname(f));
            if(fv[i]) m2_insert_expr(&c, fv[i]);
            else m2_insert_string(&c, default_shown(f));
            if(f->kind == F_ANGLE && ev_angle == ANGLE_DEG && !trig_pi()) m2_insert_string(&c, DEG);
        }
    }
    return true;
}

//--- Result -------------------------------------------------------------------------------

/* a label in the maths font; a subscript digit is 6 px narrower than its cell (as the Formula Solver's names) */
static int put_label(int x, int y, char const *s, uint16_t fg)
{
    char part[40];
    while(*s) {
        int n = 0, sub = 0;
        while(s[n]) {
            if((uint8_t)s[n] == 0xe5 && (uint8_t)s[n + 1] >= 0xd1 && (uint8_t)s[n + 1] <= 0xd3) { sub = 2; break; }
            if((uint8_t)s[n] == 0xe7 && s[n + 1] >= '0' && s[n + 1] <= '9') { sub = 2; break; }
            n++;
        }
        n += sub;
        if(n >= (int)sizeof part) n = sizeof part - 1;
        memcpy(part, s, n);
        part[n] = 0;
        x = eq_put(x, y, OSF_MATH, fg, part);
        if(sub) x -= 6;
        s += n;
    }
    return x;
}

/* UX9: the Result tab's layout, one function for every setup form (mech1 and proof1 build on it):
   - the headline first: rows 0 to head-1 (res_head, or any blue caption and then the rows up to the next
     blue note), the answer, in the
     big maths font as before; a row wider than the screen is never cut silently: LEFT/RIGHT scroll it
     24 px at a time with Calculate's blue marks; a sentence (wrap, or text too wide) is wrapped in the
     Working viewer's font instead; a dotted rule in the headline's last pixel row when more follows
   - then everything else (explanation, steps, the other values) as the Working viewer draws it: menu
     font text, small maths, wrapped at spaces and before + - =, notes in blue, about twice the lines
   - UP/DOWN move one screen line; the scrollbar counts screen lines */
#define RES_END at_right(359)                   /* a scrolled row is cut here, its mark after it (as Calculate) */
#define RL_MAX 120
typedef struct { int row, kind, h, up, w; wvline_t l; uint16_t fg; } rline_t;   /* kind 0 big value, 1 big text, 2 small line, 3 big scrolled */
static rline_t rl[RL_MAX];
static int rl_n, rl_npool, res_hmax;
static expr_t *rl_pool[MAXR];
#define WL_MAX 48
static expr_t *wl_pool[WL_MAX];                 /* NOV0FIX3: the Working's rows under the answer (small copies) */
static int wl_npool;

static int head_rows(void)
{
    if(res_head >= 0) return res_head < nrows ? res_head : nrows;
    /* a blue caption first (Every root in 0<=x<=2pi:) stays with the headline: the first answers after it */
    int h = 0;
    while(h < nrows && rows[h].blue) h++;
    while(h < nrows && !rows[h].blue) h++;
    return h;
}

static int label_w(char const *s)
{
    int w = 0;
    char part[40];
    while(*s) {
        int n = 0, sub = 0;
        while(s[n]) {
            if((uint8_t)s[n] == 0xe5 && (uint8_t)s[n + 1] >= 0xd1 && (uint8_t)s[n + 1] <= 0xd3) { sub = 2; break; }
            if((uint8_t)s[n] == 0xe7 && s[n + 1] >= '0' && s[n + 1] <= '9') { sub = 2; break; }
            n++;
        }
        n += sub;
        if(n >= (int)sizeof part) n = sizeof part - 1;
        memcpy(part, s, n);
        part[n] = 0;
        w += os_text_width(OSF_MATH, part) - (sub ? 6 : 0);
        s += n;
    }
    return w;
}

/* row r (exact or decimal as FORMAT shows it) as one expression: its label, the value, its unit */
static expr_t *row_expr(row_t const *r, expr_t const *e)
{
    expr_t *s = m2_new(NULL, 0, false);
    if(!s) return NULL;
    cursor_t c = { s, 0 };
    if(r->lab[0]) m2_insert_string(&c, r->lab);
    size_t n = strlen(r->lab);
    char z = n ? r->lab[n - 1] : 0;
    if(e && ((z >= 'a' && z <= 'z') || (z >= 'A' && z <= 'Z'))) m2_insert_char(&c, ' ');     /* "when x=150", not "whenx" */
    if(e) m2_insert_expr(&c, e);
    if(e && r->unit[0] && !r->blue) m2_insert_string(&c, r->unit);
    return s;
}

/* NOV0FIX3: a Working row under the answer writes a list as (3, -2), not {3,-2} (no programmer notation on a Result) */
static void round_braces(expr_t *e)
{
    for(int i = 0; e && i < e->n; i++) {
        item_t *t = &e->it[i];
        if(t->kind == IT_CHAR && t->code == '{') t->code = '(';
        if(t->kind == IT_CHAR && t->code == '}') t->code = ')';
        round_braces(t->a); round_braces(t->b); round_braces(t->c); round_braces(t->d);
    }
}

static void result_layout(void)
{
    for(int i = 0; i < rl_npool; i++) m2_free(rl_pool[i]);
    for(int i = 0; i < wl_npool; i++) m2_free(wl_pool[i]);
    rl_n = rl_npool = res_hmax = wl_npool = 0;
    int head = head_rows();
    for(int i = 0; i < nrows && rl_n < RL_MAX; i++) {
        row_t const *r = &rows[i];
        expr_t const *e = res_dec && r->d ? r->d : r->x;
        uint16_t fg = r->blue ? EQ_BLUE : OS_BLACK;
        if(i < head && !r->wrap) {
            if(!e && os_text_width(OSF_MENU, r->lab) <= RES_W) { rl[rl_n++] = (rline_t){ i, 1, 24, 0, 0, { 0 }, fg }; continue; }
            if(e) {
                int w, up, down;
                m2_measure(e, &w, &up, &down);
                if(up < 0) up = 0;
                int h = up + (down > 24 ? down : r->blue ? down + 4 : 24);
                int uw = r->unit[0] && !r->blue ? unit_w(r->unit, res_dec && r->d) : 0, tw = label_w(r->lab) + w + uw;
                if(RES_X + tw <= at_right(r->unit[0] ? 364 : 379)) {      /* (a glyph's last 2 columns are its gap: Integral=18.23333333 fits) */ rl[rl_n++] = (rline_t){ i, 0, h, up, w, { 0 }, fg }; continue; }
                /* wider than the screen: label, value and unit as one row that LEFT/RIGHT scroll */
                expr_t *s = rl_npool < MAXR ? row_expr(r, e) : NULL;
                if(s) {
                    rl_pool[rl_npool++] = s;
                    m2_measure(s, &w, &up, &down);
                    if(up < 0) up = 0;
                    int over = RES_X + w - RES_END;
                    over = (over + 23) / 24 * 24;
                    if(over > res_hmax) res_hmax = over;
                    rl[rl_n++] = (rline_t){ i, 3, up + (down > 24 ? down : 24), up, w, { s, 0, 0, 0, 0, 0, false }, fg };
                    continue;
                }
            }
        }
        /* the Working's lines: menu font, small maths, wrapped */
        expr_t *s = rl_npool < MAXR ? row_expr(r, e) : NULL;
        if(!s) continue;
        rl_pool[rl_npool++] = s;
        m2_set_small(s);
        wvline_t L[12];
        int n = wv_wrap(s, L, 0, 12, RES_W);
        for(int k = 0; k < n && rl_n < RL_MAX; k++) rl[rl_n++] = (rline_t){ i, 2, wv_line_h(&L[k]), 0, 0, L[k], i < head ? OS_BLACK : fg };
    }
    /* NOV0FIX3: the Working under the answer, as Show That's lines are (no TOOLS step); a row the
       Result already shows is not shown twice. Show That, Verify, Induction, Transformations show
       their Working as their rows already. */
    bool own = which == X_SHOW || which == X_VERIFY || which == X_INDUCT || which == X_TRANSF || which == X_LINES
               || which == X_SIGN;          /* Sign Change: its rows (f(a), f(b), the conclusion) are its Working */
    for(int i = 0; i < work_n && os_extras && !own && wl_npool < WL_MAX && rl_n < RL_MAX; i++) {
        char t[200], u[200];
        m2_to_linear(work_rows[i], t, sizeof t);
        bool dup = false;
        for(int j = 0; j < nrows && !dup; j++) {
            expr_t *s = row_expr(&rows[j], res_dec && rows[j].d ? rows[j].d : rows[j].x);
            if(!s) continue;
            m2_to_linear(s, u, sizeof u);
            m2_free(s);
            /* the same row, or the same left side (f(0)=-403.429 under f(0)=-403.4287935) */
            char const *te = strchr(t, '='), *ue = strchr(u, '=');
            dup = !strcmp(t, u) || (te && ue && te - t >= 2 && te - t == ue - u && !strncmp(t, u, te - t));
        }
        if(dup) continue;
        expr_t *s = m2_copy(work_rows[i], NULL, 0);
        if(!s) break;
        wl_pool[wl_npool++] = s;
        round_braces(s);
        m2_set_small(s);
        wvline_t L[12];
        int n = wv_wrap(s, L, 0, 12, RES_W);
        for(int k = 0; k < n && rl_n < RL_MAX; k++) rl[rl_n++] = (rline_t){ nrows, 2, wv_line_h(&L[k]), 0, 0, L[k], OS_BLACK };
    }
    if(res_hx > res_hmax) res_hx = res_hmax;
}

static void draw_result(void)
{
    xblank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, form->title);
    result_layout();
    int top = VALUE_Y, bottom = VALUE_Y + WINDOW, head = head_rows();
    if(res_first >= rl_n) res_first = rl_n ? rl_n - 1 : 0;
    res_more = false;
    res_shown = 0;
    for(int i = res_first; i < rl_n; i++) {
        rline_t const *l = &rl[i];
        row_t const *r = &rows[l->row];
        if(res_shown && top + l->h > bottom) { res_more = true; break; }
        if(l->kind == 1) eq_put(RES_X, top + 3, OSF_MENU, l->fg, r->lab);
        else if(l->kind == 2) wv_draw_at(&l->l, RES_X, top, l->fg, VALUE_Y, bottom);
        else if(l->kind == 3) {
            int s = res_hx, L = top + l->up;
            m2_clip_x(RES_X - 2, RES_END);
            m2_whole_chars = true;
            if(r->blue) m2_draw_color(l->l.e, RES_X - s, L, EQ_BLUE);
            else m2_draw(l->l.e, RES_X - s, L, NULL);
            m2_whole_chars = false;
            m2_clip_x(-1000, 1000);
            if(s > 0) wv_scroll_mark(2, L, true);
            if(RES_X + l->w - s > RES_END) wv_scroll_mark(at_right(361), L, false);
        }
        else {
            expr_t const *e = res_dec && r->d ? r->d : r->x;
            int x = put_label(RES_X, top + l->up, r->lab, OS_BLACK);
            m2_clip_x(x, at_right(r->unit[0] ? 362 : 377));
            if(r->blue) m2_draw_color(e, x, top + l->up, EQ_BLUE);
            else m2_draw(e, x, top + l->up, NULL);
            m2_clip_x(-1000, 1000);
            if(r->unit[0] && !r->blue) unit_put(x + l->w, top + l->up, r->unit, res_dec && r->d);      /* x=30 then the degree sign, as written */
        }
        if(i + 1 < rl_n && l->row < head && rl[i + 1].row >= head)          /* the rule under the headline */
            for(int x = RES_X; x < at_right(372); x += 2) eq_bar(x, top + l->h - 1, x, top + l->h - 1, OS_BLACK);     /* (its last row of pixels: no height added) */
        top += l->h;
        res_shown++;
    }
    if(res_first || res_more) scroll_bar(res_first, res_shown, rl_n);
    tabs(true);
}

static void show_work(void)
{
    if(!work_n) { eq_error("No Working", NULL, draw_result); return; }
    snprintf(working_title, sizeof working_title, "Working: %s", form->title);
    working_view(work_q, work_rows, work_n);
}

//--- HOMES3: Discrete (Table): a small two-column editor --------------------------------

#define COL1 194
static int t_top;

static void draw_table(expr_t const *edit, cursor_t const *cur)
{
    xblank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, form->title);
    eq_put(18, VALUE_Y + 3, OSF_MENU, EQ_BLUE, "x");
    eq_put(COL1 + 12, VALUE_Y + 3, OSF_MENU, EQ_BLUE, "P(X=x)");
    eq_bar(0, VALUE_Y + 23, at_right(378), VALUE_Y + 23, OS_BLACK);
    int nt = t_lines(), nl = nt + DT_NF + 1, vis = WINDOW / 24 - 1;
    int extra = edit ? edit_h(edit) - 24 : 0;       /* PERF2: the row being typed in grows; the rows under it move down */
    if(line < t_top) t_top = line;
    if(line >= t_top + vis) t_top = line - vis + 1;
    while(extra && t_top < line && 24 * (line - t_top + 1) + extra > 24 * vis) t_top++;
    int ex = 0, ey = 0, ex1 = 0;
    for(int i = t_top; i < nl && i < t_top + vis; i++) {
        int y = VALUE_Y + 24 + 24 * (i - t_top) + (i > line ? extra : 0), h = i == line ? 24 + extra : 24;
        if(y + h > VALUE_Y + 24 + 24 * vis) break;
        if(i == nl - 1) {
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, i == line && !edit ? 24 : 0, 90, 24, DIMAGE_NONE);
            continue;
        }
        if(i >= nt) {
            /* G7: Find:, From=, To= across the screen, as the other forms' rows */
            int fi = t_field(i);
            field_t const *f = &form->f[fi];
            bool lit = i == line && !edit;
            uint16_t fg = lit ? OS_WHITE : OS_BLACK;
            if(lit) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
            int x = put_label(18, y, f->name, fg);
            if(edit && i == line) { ex = x; ey = y; ex1 = at_right(377); continue; }
            if(f->kind == F_CHOICE) {
                char t[40];
                choice_text(f, ch[which][fi], t, sizeof t);
                eq_put(x + 6, y + 3, OSF_MENU, fg, t);
            }
            else if(fv[fi]) {
                m2_clip_x(x, at_right(358));
                m2_draw_color(fv[fi], x, y, fg);
                m2_clip_x(-1000, 1000);
            }
            if(lit) pencil_at(y);
            continue;
        }
        for(int c = 0; c < 2; c++) {
            int x0 = c ? COL1 : 0, x1 = c ? at_right(378) : COL1 - 3;
            bool lit = i == line && c == tcol && !edit;
            uint16_t fg = lit ? OS_WHITE : OS_BLACK;
            if(lit) eq_bar(x0, y, x1, y + 23, OS_BLACK);
            if(edit && i == line && c == tcol) { ex = x0 + 12; ey = y; ex1 = x1 - 2; continue; }
            if(tcell[i][c]) {
                m2_clip_x(x0 + 12, x1 - 2);
                m2_draw_color(tcell[i][c], x0 + 12, y, fg);
                m2_clip_x(-1000, 1000);
            }
        }
    }
    int rows = nt - t_top < vis ? nt - t_top : vis;        /* (the column line stops under the table) */
    if(rows < 0) rows = 0;
    int bot = 24 * rows + (line - t_top < rows ? extra : 0);
    if(bot > 24 * vis) bot = 24 * vis;
    eq_bar(COL1 - 2, VALUE_Y, COL1 - 2, VALUE_Y + 24 + bot - 1, OS_BLACK);
    if(edit && ey) draw_typed(edit, cur, ex, ey, 24 + extra, ex1);
    if(nl > vis) scroll_bar(t_top, vis, nl);
    tabs(false);
}

/* type in the lit cell (first: the key, or -1 to edit it); EXE moves on to the next cell. True: HOME */
static bool table_enter(int first)
{
    int fi = t_field(line);
    expr_t **cell = fi >= 0 ? &fv[fi] : &tcell[line][tcol];
    expr_t *e = *cell && first < 0 ? m2_copy(*cell, NULL, 0) : m2_new(NULL, 0, false);
    if(!e) return false;
    cursor_t c = { e, first < 0 ? e->n : 0 };
    typing_e = e;
    typing_c = &c;
    if(first >= 0) {
        field_type(&c, first, draw_typing);
        if(field_popup_key(first) && m2_empty(e)) { m2_free(e); return false; }
    }
    bool home = false;
    while(1) {
        draw_table(e, &c);
        dupdate();
        int k = key_wait();
        if(k == K_EXE || k == K_OK) {
            m2_free(*cell);
            *cell = m2_empty(e) ? NULL : m2_copy(e, NULL, 0);
            if(fi >= 0) line++;
            else if(tcol == 0) tcol = 1;
            else if(line < TMAX - 1) { tcol = 0; line++; }
            break;
        }
        if(k == K_HOME) home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        field_type(&c, k, draw_typing);
    }
    m2_free(e);
    return home;
}

/* a key on the table: 1 Execute, 2 HOME, else 0 */
static int table_key(int k)
{
    int nl = t_lines() + DT_NF + 1, fi = t_field(line);
    if(k == K_UP) line = (line + nl - 1) % nl;
    else if(k == K_DOWN) line = (line + 1) % nl;
    else if(k == K_LEFT && fi < 0) tcol = 0;
    else if(k == K_RIGHT && fi < 0) { if(line < nl - 1) tcol = 1; }
    else if(line == nl - 1) return k == K_EXE || k == K_OK;
    else if(fi >= 0) {
        /* G7: Find:, From=, To= take keys as the other forms' fields */
        if(k == K_EXE) line++;
        else if(form->f[fi].kind == F_CHOICE) { if(k == K_OK || k == K_RIGHT) pick_choice(fi); }
        else if(k == K_DEL || k == K_AC) { m2_free(fv[fi]); fv[fi] = NULL; }
        else if(k == K_OK || k == K_RIGHT) return table_enter(-1) ? 2 : 0;
        else if(eq_types_something(k) || field_starts(k)) return table_enter(k) ? 2 : 0;
    }
    else if(k == K_DEL || k == K_AC) {
        m2_free(tcell[line][tcol]);
        tcell[line][tcol] = NULL;
        if(!tcell[line][0] && !tcell[line][1]) {
            /* an empty row goes, the rows under it move up */
            for(int i = line; i < TMAX - 1; i++) { tcell[i][0] = tcell[i + 1][0]; tcell[i][1] = tcell[i + 1][1]; }
            tcell[TMAX - 1][0] = tcell[TMAX - 1][1] = NULL;
        }
    }
    else if(k == K_EXE) {                   /* UX8: EXE moves on, as after typing a cell */
        if(tcol == 0) tcol = 1;
        else { tcol = 0; line++; }
    }
    else if(k == K_OK) return table_enter(-1) ? 2 : 0;
    else if(eq_types_something(k) || field_starts(k)) return table_enter(k) ? 2 : 0;
    return 0;
}

static expr_t *num_expr(double d)
{
    char t[32];
    ev_num_text(d, 10, '\x87', t, sizeof t);
    expr_t *e = m2_new(NULL, 0, false);
    if(e) { cursor_t c = { e, 0 }; m2_insert_string(&c, t); }
    return e;
}

/* TOOLS > Fill From Lists: x from one List, P(X=x) from another */
static void fill_from_lists(void)
{
    popitem_t it[VARS_LISTS];
    char names[VARS_LISTS][10];
    int slot[VARS_LISTS], n = 0;
    vars_init();
    for(int i = 0; i < VARS_LISTS; i++) {
        if(!vars_list_len(i)) continue;
        snprintf(names[n], sizeof names[n], "List %d", i + 1);
        it[n] = (popitem_t){ names[n], NULL, 0 };
        slot[n++] = i;
    }
    if(!n) { eq_error("No List Stored", "Store one in Statistics", draw_setup); return; }
    int rx = popup_list("x values", it, n, 0, draw_setup);
    if(rx < 0) return;
    int rp = popup_list("Probabilities", it, n, rx + 1 < n ? rx + 1 : 0, draw_setup);
    if(rp < 0) return;
    int lx = slot[rx], lp = slot[rp], len = vars_list_len(lx);
    if(vars_list_len(lp) != len) { eq_error("Dimension ERROR", "The Lists are not the same length", draw_setup); return; }
    for(int i = 0; i < TMAX; i++) for(int c = 0; c < 2; c++) { m2_free(tcell[i][c]); tcell[i][c] = NULL; }
    for(int i = 0; i < len && i < TMAX; i++) {
        tcell[i][0] = num_expr(vars_list_get(lx, i));
        tcell[i][1] = num_expr(vars_list_get(lp, i));
    }
    line = tcol = 0;
}

//--- Keys ----------------------------------------------------------------------------------

/* The Result tab until BACK (false) or HOME (true) */
static bool result_screen(void)
{
    while(1) {
        draw_result();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); continue; }
        if(k == K_BACK || k == K_PREVTAB) return false;
        else if(k == K_FORMAT) { if(any_dec) res_dec = !res_dec; }
        else if(k == K_OK && calcx() && paste_x) {
            /* HOMES4: the answer into the Calculate line (as shown: exact or decimal) */
            pasted = m2_copy(res_dec && paste_d ? paste_d : paste_x, NULL, 0);
            return false;
        }
        else if(k == K_TOOLS) {
            /* HOMES3: Form a DE's equation goes on to First Order */
            static popitem_t const it[2] = { { "Show Working", NULL, 0 }, { "Solve It", NULL, 0 } };
            static popitem_t const itd[2] = { { "Show Working", NULL, 0 }, { "Draw", NULL, 0 } };      /* PFIX2 */
            bool drw = (which == X_INVERSE || which == X_COMPOSE) && draw_x;
            int r = popup_list("Tools", drw ? itd : it, drw || (is_formed() && f_ok) ? 2 : 1, 0, draw_result);
            if(r == 0) show_work();
            if(r == 1 && drw) { make_draw(); return false; }
            if(r == 1) { want_solve = true; return false; }
        }
        else if(k == K_UP && res_first) res_first--;
        else if(k == K_DOWN && res_more) res_first++;
        else if(k == K_LEFT && res_hx > 0) res_hx -= 24;           /* UX9: a headline wider than the screen */
        else if(k == K_RIGHT && res_hx < res_hmax) res_hx += 24;
    }
}

static void enter_form(int w)
{
    which = w;
    if(w == X_AREA) area_rows();
    form = w == X_AREA ? &aform : w == X_DE1F ? &fform : w == X_TRANSF || w == X_RANGE || w == X_INVERSE || w == X_COMPOSE ? &tform : &forms[w];
    fv = fx[w];
    shared_load();                          /* UX8 */
    int fam = family(w);
    if(fam >= 0) { m2_free(fv[0]); fv[0] = shared_fx[fam] ? m2_copy(shared_fx[fam], NULL, 0) : NULL; }
    line = off = 0;
    err_behind = NULL;
    while(!selectable(line)) line++;
    if(w == X_DTABLE) line = tcol = t_top = 0;
}

/* HOMES3: F_CHOICE: its options in a list */
static bool pick_choice(int fi)
{
    field_t const *f = &form->f[fi];
    popitem_t it[20];
    char t[20][40], title[40];
    int n = choice_count(f);
    if(n > 20) n = 20;
    for(int i = 0; i < n; i++) { choice_text(f, i, t[i], sizeof t[i]); it[i] = (popitem_t){ t[i], NULL, 0 }; }
    snprintf(title, sizeof title, "%s", f->name);
    size_t l = strlen(title);
    if(l && title[l - 1] == ':') title[l - 1] = 0;
    int r = popup_list(title, it, n, ch[which][fi], draw_setup);
    if(r >= 0) ch[which][fi] = r;
    if(which == X_AREA) area_rows();            /* NOV3FIX3: Line y= comes and goes with y= */
    return r >= 0;
}

/* HOMES3: First Order with Form a DE's equation in it, in its own letters */
static void open_formed(void)
{
    char d = f_dep == S_X ? 'x' : 'A' + f_dep, i = f_ind == S_X ? 'x' : 'A' + f_ind;
    snprintf(f_lab[0], sizeof f_lab[0], "d%c/d%c=", d, i);
    snprintf(f_lab[1], sizeof f_lab[1], "%c=", i);
    snprintf(f_lab[2], sizeof f_lab[2], "%c=", d);
    fform = forms[X_DE1];
    fform.f[0].name = f_lab[0];
    fform.f[0].desc = "The equation from Form a DE\n(you may change it)";
    fform.f[2].name = f_lab[1];
    fform.f[2].desc = "A starting point: the time (or\ndistance) and the amount then";
    fform.f[3].name = f_lab[2];
    for(int k = 0; k < MAXF; k++) { m2_free(fx[X_DE1F][k]); fx[X_DE1F][k] = NULL; }
    fx[X_DE1F][0] = m2_copy(f_rhs, NULL, 0);
    enter_form(X_DE1F);
}

static bool run_form(int w);

/* HOMES3: TOOLS > Form a DE on a Differential Equation's Setup. True: HOME */
static bool form_a_de(void)
{
    static int last;
    static popitem_t const it[4] = { { "Proportional", NULL, 0 }, { "Tank", NULL, 0 },
        { "Forces F=ma", NULL, 0 }, { "Linked Rates", NULL, 0 } };
    int r = popup_list("Form a DE", it, 4, last, draw_setup);
    if(r < 0) return false;
    last = r;
    int w0 = which, l0 = line, o0 = off, d0 = f_dep, i0 = f_ind;
    bool home = run_form(X_FPROP + r);
    enter_form(w0);
    line = l0;
    off = o0;
    if(home) return true;
    if(want_solve) { want_solve = false; open_formed(); }
    else { f_dep = d0; f_ind = i0; }
    return false;
}

/* One form until it is left. True: HOME */
static bool run_form(int w)
{
    enter_form(w);
    bool result = false;
    key_wait_release();
    while(1) {
        if(result) {
            if(result_screen()) return true;
            result = false;
            if(want_solve || pasted || xq_draw_e) return false;
        }
        draw_setup();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); continue; }
        if(k == K_BACK || k == K_PREVTAB) return false;
        if(k == K_SETTINGS) { settings_menu(draw_setup); continue; }
        if(k == K_TOOLS) {
            popitem_t it[2] = { { "Input Descriptions", NULL, 0 } };
            int n = 1;
            if(is_de()) it[n++] = (popitem_t){ "Form a DE", NULL, 0 };
            if(which == X_DTABLE) it[n++] = (popitem_t){ "Fill From Lists", NULL, 0 };
            if(which == X_TRANSF) it[n++] = (popitem_t){ "Swap From/To", NULL, 0 };    /* UX7 */
            int r = popup_list("Tools", it, n, 0, draw_setup);
            if(r == 0) descriptions();
            else if(r == 1 && which == X_TRANSF) { uint8_t t = ch[which][0]; ch[which][0] = ch[which][1]; ch[which][1] = t; }
            else if(r == 1 && is_de()) { if(form_a_de()) return true; }
            else if(r == 1) fill_from_lists();
            continue;
        }
        if(which == X_DTABLE && k != K_NEXTTAB) {
            int t = table_key(k);
            if(t == 2) return true;
            if(t == 1) result = execute();
            continue;
        }
        if(k == K_UP) move_line(-1);
        else if(k == K_DOWN) move_line(1);
        else if(k == K_VARIABLE && is_vector_form()) pick_vector();
        else if(k == K_NEXTTAB) result = execute();
        else if(line == form->nf) { if(k == K_EXE || k == K_OK) result = execute(); }
        /* UX8: one EXE flow: EXE confirms what the lit field shows and moves down (the last
           field to Execute, where EXE runs); OK or RIGHT opens the field with its value */
        /* NOV1FIX2: Start as: EXE opens its list (as Casio's selection rows), a pick moves on to the value */
        else if(k == K_EXE && (which == X_NEWTON || which == X_FIXED || which == X_AREA) && form->f[line].kind == F_CHOICE) { if(pick_choice(line)) do line++; while(!selectable(line)); }
        else if(k == K_EXE) { if(which == X_TRAP && line == 4) line = 5; do line++; while(!selectable(line)); }    /* NOV2FIX1: Ordinates, then Execute */
        else if(form->f[line].kind == F_CHOICE) { if(k == K_OK || k == K_RIGHT) pick_choice(line); }
        else if(k == K_DEL || k == K_AC) { m2_free(fv[line]); fv[line] = NULL; shared_put(line); }
        else if(k == K_OK || k == K_RIGHT) { if(enter(-1)) return true; }
        else if(eq_types_something(k) || field_starts(k)) { if(enter(k)) return true; }
    }
}

bool xq_run(int k, void (*behind)(void))
{
    static int last_c, last_n, last_d;
    if(k == 0) return run_form(X_TRIG);
    if(k == 4) return run_form(X_LINES);           /* NOV2FIX3 */
    if(k == 5) return run_form(X_AREA);            /* NOV3FIX3 */
    if(k == 1) return run_form(X_SIMULT);
    if(k == 2) {
        static popitem_t const it[2] = { { "Through 3 Points", NULL, 0 }, { "From its Equation", NULL, 0 } };
        int r = popup_list("Circle", it, 2, last_c, behind);
        if(r < 0) return false;
        last_c = r;
        return run_form(X_CIRCLE3 + r);
    }
    if(k == 6) {
        /* HOMES3 */
        static popitem_t const it[3] = { { "First Order", NULL, 0 }, { "Second Order", NULL, 0 }, { "Two Equations", NULL, 0 } };
        int r = popup_list("Differential Equation", it, 3, last_d, behind);
        if(r < 0) return false;
        last_d = r;
        return run_form(X_DE1 + r);
    }
    static popitem_t const it[4] = { { "Sign Change", NULL, 0 }, { "Newton-Raphson", NULL, 0 },
        { "Fixed-Point Iteration", NULL, 0 }, { "Trapezium Rule", NULL, 0 } };
    int r = popup_list("Numerical Methods", it, 4, last_n, behind);
    if(r < 0) return false;
    last_n = r;
    return run_form(X_SIGN + r);
}

//--- HOMES3: Distribution's extra types and Binomial / Geometric tools ---------------------

char const *xq_dist_name(int k) { return k ? "Continuous pdf" : "Discrete (Table)"; }

void xq_dist_icon(int k, int x, int y, bool lit)
{
    uint16_t fg = lit ? OS_WHITE : OS_BLACK, bl = lit ? 0x7bff : EQ_BLUE;
    if(k == 0) {
        /* a little table: x over P */
        eq_put(x + 6, y + 4, OSF_MENU, fg, "x");
        eq_put(x + 26, y + 4, OSF_MENU, bl, "1 2 3");
        eq_bar(x + 4, y + 23, x + 66, y + 23, fg);
        eq_put(x + 6, y + 26, OSF_MENU, fg, "P");
        eq_put(x + 26, y + 26, OSF_MENU, bl, ". . .");
    }
    else {
        /* a hump over an axis */
        for(int i = 0; i <= 50; i++) {
            int h = (int)lround(26 * sin(3.14159265 * i / 50));
            eq_bar(x + 10 + i, y + 38 - h, x + 10 + i, y + 39 - h, bl);
        }
        eq_bar(x + 6, y + 40, x + 66, y + 40, fg);
    }
}

bool xq_dist(int k, void (*behind)(void))
{
    (void)behind;
    in_dist = true;
    bool home = run_form(k ? X_CPDF : X_DTABLE);
    in_dist = false;
    return home;
}

bool xq_dist_tool(int k, double p, void (*behind)(void))
{
    (void)behind;
    int w = k ? X_RTH : X_LEASTN, i = k ? 2 : 0;
    if(p >= 1e-4 && p <= 1) { m2_free(fx[w][i]); fx[w][i] = num_expr(p); }      /* the Setup's p */
    in_dist = true;
    bool home = run_form(w);
    in_dist = false;
    return home;
}

//--- HOMES2: Calculate's Vector and Matrix tabs, Equation's Polynomial ---------------------------

bool xq_vectors(void (*behind)(void))
{
    static int last;
    static popitem_t const it[10] = { { "Angle Between Vectors", NULL, 0 }, { "Lines Meet?", NULL, 0 },
        { "Plane Through 3 Points", NULL, 0 }, { "Point to Line Distance", NULL, 0 }, { "Triangle From Vectors", NULL, 0 },
        { "Magnitude, Unit Vector", NULL, 0 }, { "Distance AB", NULL, 0 }, { "Divide AB in m:n", NULL, 0 },    /* WK1 */
        { "Parallel Vectors: Find k", NULL, 0 }, { "Parallelogram: 4th Corner", NULL, 0 } };
    int r = popup_list("Lines & Planes", it, 10, last, behind);
    if(r < 0) return false;
    last = r;
    return run_form(X_VANGLE + r);
}

bool xq_poly(int tool, value_t const *c, int deg, void (*behind)(void))
{
    static int last_d, last_r;
    if(deg < 1 || deg > 8) return false;
    if(c[0].d == 0) { eq_error("Math ERROR", "The first coefficient is 0", behind); return false; }
    /* f(x) from the editor's coefficients, highest power first */
    int len = 0;
    for(int i = 0; i <= deg; i++) {
        expr_t *e = m2_new(NULL, 0, false);
        char t[80] = "0";
        if(e) { ev_show(c[i], c[i].exact ? 1 : 2, e); m2_to_ascii(e, t, sizeof t); m2_free(e); }
        int p = deg - i;
        if(p > 1) len += snprintf(given_ascii + len, sizeof given_ascii - len, "%s(%s)x^(%d)", i ? "+" : "", t, p);
        else if(p == 1) len += snprintf(given_ascii + len, sizeof given_ascii - len, "+(%s)x", t);
        else len += snprintf(given_ascii + len, sizeof given_ascii - len, "+(%s)", t);
    }
    m2_free(given);
    given = NULL;
    cas_reset();
    cx p = cas_parse(given_ascii);
    if(p && !cas_error) given = show(cas_expand(p));
    cas_reset();
    int w;
    if(tool == 0) {
        static popitem_t const it[3] = { { "By x-a", NULL, 0 }, { "By px+q", NULL, 0 }, { "By px" SQ "+qx+r", NULL, 0 } };
        int r = popup_list("Divide", it, 3, last_d, behind);
        if(r < 0) return false;
        w = X_DIVA + (last_d = r);
    }
    else if(tool == 1) w = X_FACTOR;
    else {
        static popitem_t const it[4] = { { "k" AL, NULL, 0 }, { AL "+k", NULL, 0 }, { "1/" AL, NULL, 0 }, { AL SQ, NULL, 0 } };
        int r = popup_list("New Roots", it, 4, last_r, behind);
        if(r < 0) return false;
        w = X_RPK + (last_r = r);
    }
    return run_form(w);
}

bool xq_matrix(bool inverse, char name, char const *cells, expr_t const *grid, void (*behind)(void))
{
    err_behind = behind;
    static char cmd[1200];
    which = inverse ? X_MINV : X_MDET;
    form = &forms[which];
    fv = fx[which];
    given_name[0] = name;
    given_name[1] = 0;
    m2_free(given_grid);
    given_grid = grid ? m2_copy(grid, NULL, 0) : NULL;
    snprintf(cmd, sizeof cmd, "%s(%s)", inverse ? "minv" : "mdet", cells);
    a[0][0] = 0;
    key_wait_release();
    if(!run_cmd(cmd)) return false;
    return result_screen();
}

//--- HOMES4: Calculate > TOOLS: Integration Methods, Expansions, R Form, Show That ---------------

/* PFIX4: one of Calculate's TOOLS forms opened directly (SHIFT CATALOG search by topic): tool as xq_calc, item its row */
bool xq_calc_form(int tool, int item, expr_t **paste)
{
    *paste = NULL;
    int w = tool == 2 ? X_SHOW + item : (tool == 0 ? X_ISUB : X_BINOM) + item;
    pasted = NULL;
    bool home = run_form(w);
    *paste = pasted;
    pasted = NULL;
    return home;
}

/* NOV0FIX2: one of Equation > Numerical Methods' screens opened directly (search by topic): r as in its list */
bool xq_lines_form(void)                /* NOV2FIX3: from search (closest, midpoint, y axis ...) */
{
    pasted = NULL;
    bool home = run_form(X_LINES);
    pasted = NULL;
    return home;
}

bool xq_area_form(void)                 /* NOV3FIX3: from search (area, shaded, region, enclosed) */
{
    pasted = NULL;
    bool home = run_form(X_AREA);
    pasted = NULL;
    return home;
}

bool xq_trig_form(void)                 /* NOV3FIX1: from search (solve, trig, interval, sin ...) */
{
    pasted = NULL;
    bool home = run_form(X_TRIG);
    pasted = NULL;
    return home;
}

bool xq_num_form(int r)
{
    pasted = NULL;
    bool home = run_form(X_SIGN + r);
    pasted = NULL;
    return home;
}

bool xq_calc(int tool, expr_t **paste, void (*behind)(void))
{
    static int last[4];
    static popitem_t const im[5] = { { "By Substitution", NULL, 0 }, { "By Parts", NULL, 0 }, { "Match a Form", NULL, 0 },
        { "Mean Value", NULL, 0 }, { "RMS Value", NULL, 0 } };
    /* NOV1FIX2: no One Term: Binomial's Term in x^k does it */
    static popitem_t const ex[4] = { { "Binomial", NULL, 0 }, { "Maclaurin", NULL, 0 },
        { "Small Angles", NULL, 0 }, { "From Known Results", NULL, 0 } };
    static popitem_t const sh[2] = { { "Show That", NULL, 0 }, { "Identity Check", NULL, 0 } };
    *paste = NULL;
    int w = X_RFORM;
    if(tool != 2) {
        popitem_t const *it = tool == 0 ? im : tool == 1 ? ex : sh;
        int r = popup_list(tool == 0 ? "Integration Methods" : tool == 1 ? "Expansions" : "Show That", it,
                           tool == 0 ? 5 : tool == 1 ? 4 : 2, last[tool], behind);
        if(r < 0) return false;
        last[tool] = r;
        w = (tool == 0 ? X_ISUB : tool == 1 ? X_BINOM : X_SHOW) + r + (tool == 1 && r > 0);    /* (One Term's place) */
    }
    pasted = NULL;
    bool home = run_form(w);
    *paste = pasted;
    pasted = NULL;
    return home;
}


//--- HOMES4: Complex Series, Recursion, Statistics, Graph&Table -------------------------------------

bool xq_home;

bool xq_cplx(expr_t **paste, void (*behind)(void))
{
    static int last;
    static popitem_t const it[2] = { { "Geometric", NULL, 0 }, { "With nCr", NULL, 0 } };
    *paste = NULL;
    int r = popup_list("Complex Series", it, 2, last, behind);
    if(r < 0) return false;
    last = r;
    pasted = NULL;
    bool home = run_form(X_CIS + r);
    *paste = pasted;
    pasted = NULL;
    return home;
}

bool xq_recur(int k, void (*behind)(void))
{
    (void)behind;
    return run_form(k ? X_INDUCT : X_SUMS);
}

bool xq_linmodel(void (*behind)(void))
{
    (void)behind;
    return run_form(X_LINMOD);
}

/* the graphs as a choice field's options (y= rows with something typed) */
static int graph_options(int f)
{
    int n = 0, len = 0, at = 0;
    ttag[0] = 0;
    for(int i = 0; i < gt_nfn && n < 20; i++) {
        if(gt_fn[i].type != GT_Y || m2_empty(gt_fn[i].e)) continue;
        char t[40];
        m2_to_linear(gt_fn[i].e, t, sizeof t);
        if(strlen(t) > 28) memcpy(t + 26, "...", 4);
        len += snprintf(ttag + len, sizeof ttag - len, "%sy%d=%s", n ? "|" : "", i + 1, t);
        if(i == f) at = n;
        tmap[n++] = i;
    }
    return n ? at : -1;
}

bool xq_gt(int tool, int f, void (*behind)(void))
{
    (void)behind;
    int w = X_TRANSF + tool;
    if(tool <= 1 || w == X_INVERSE || w == X_COMPOSE) {
        int at = graph_options(f);
        if(at < 0) { eq_error("No Graph", "Type a y= function first", behind); return false; }
        tform = forms[w];
        for(int i = 0; i < (w == X_TRANSF || w == X_COMPOSE ? 2 : 1); i++) tform.f[i].tag = ttag;
        int n = choice_count(&tform.f[0]);
        ch[w][0] = at;
        if(w == X_COMPOSE) { ch[w][0] = n > 1 ? 1 : 0; ch[w][1] = 0; }     /* PFIX2: gf = y2 of y1, as "gf" is written */
        if(!tool) {
            /* UX7: From is the first graph that is not the cursor row (y1), To the cursor row (the new graph) */
            ch[w][0] = n > 1 && at == 0 ? 1 : 0;
            ch[w][1] = at;
        }
    }
    else {
        /* x and y from the Param row, each time */
        for(int i = 0; i < 2; i++) {
            expr_t const *e = i ? gt_fn[f].e2 : gt_fn[f].e;
            m2_free(fx[w][i]);
            fx[w][i] = e && !m2_empty(e) ? m2_copy(e, NULL, 0) : NULL;
        }
    }
    return run_form(w);
}

