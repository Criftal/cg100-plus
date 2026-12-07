/* CG100+: the Formula Solver (see x_formula.h). A CG100+ extra: the real OS
   has no such screen; it is drawn in the Solver's style (solver.c).

   Solving: while there is an equation with just one unknown, every real root
   of it in that field's range is found numerically (samples, then bisection;
   a root where the curve only touches 0 is found from its turning point) and
   each root is carried on as a solution set of its own. Every equation with
   nothing unknown left must then hold, which throws out the pairs that do not
   belong together. */
#include "x_formula.h"
#include "printed.h"
#include "catalog.h"
#include "x_freebody.h"
#include "cas.h"
#include "distmath.h"

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

//--- Forms ------------------------------------------------------------------------------

#define SQ "\xe5\xc2"                  /* superscript 2 */
#define DEG "\x9c"
#define SN "sin(T*pi/180)"
#define CS "sin((90-T)*pi/180)"         /* cos T, exactly 0 at 90 */
#define SB "sin(B*pi/180)"              /* UX5: the pull's angle alpha (B) above the slope or the motion */
#define CB "sin((90-B)*pi/180)"
#define ALF "\xe6\x40"
/* UX5: a weight given instead of the mass ("!K": used only when the field is not a 0 the form started with) */
#define WEIGHT_F { 'K', XF_GE0, XF_ZERO, "Weight", "N" }
#define WEIGHT_E "!KK-M*G"

static xf_field_t const suvat_f[] = {
    { 'S', XF_ANY, XF_EMPTY, "s", "m" },
    { 'U', XF_ANY, XF_EMPTY, "u", "m/s" },
    { 'V', XF_ANY, XF_EMPTY, "v", "m/s" },
    { 'A', XF_ANY, XF_EMPTY, "a", "m/s" SQ },
    { 'T', XF_GE0, XF_EMPTY, "t", "s" },
};
/* t's own equation first: its two roots come out earlier one first */
static char const *const suvat_e[] = {
    "V-U-A*T", "S-U*T-A*T^2/2", "S-V*T+A*T^2/2", "V^2-U^2-2*A*S", "S-U*T/2-V*T/2",
};

/* U, angle T, height A, g, time C, range R, greatest height H, landing speed V */
static xf_field_t const proj_f[] = {
    { 'U', XF_GE0, XF_EMPTY, "U", "m/s" },
    { 'T', XF_ANGLE, XF_EMPTY, "\xe6\x47", DEG },
    { 'A', XF_ANY, XF_ZERO, "h", "m" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'C', XF_GT0, XF_EMPTY, "t", "s" },
    { 'R', XF_GE0, XF_EMPTY, "R", "m" },
    { 'H', XF_ANY, XF_EMPTY, "H", "m" },
    { 'V', XF_GE0, XF_EMPTY, "V", "m/s" },
};
static char const *const proj_e[] = {
    "A+U*" SN "*C-G*C^2/2",                             /* vertical, at landing */
    "R-U*" CS "*C",                                     /* horizontal */
    "2*G*H-2*G*A-U^2*" SN "^2",                         /* greatest height */
    "V^2-U^2-2*G*A",                                    /* energy */
    /* with t, and with U, taken out: for when neither of the first two has
       just one unknown */
    "2*U^2*A*" CS "^2+2*U^2*R*" SN "*" CS "-G*R^2",
    "A*" CS "+R*" SN "-G*C^2*" CS "/2",
    /* U sin(angle) taken out of H and the vertical: R and H given. (Squared,
       so it has a false root too, which the vertical then throws out) */
    "G^2*C^4/4+G*A*C^2+A^2-2*G*H*C^2",
};

/* angle T, m, g, mu Q, push P, a, reaction R, friction F */
static xf_field_t const force_f[] = {
    { 'T', XF_ANGLE, XF_EMPTY, "\xe6\x47", DEG },
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'Q', XF_GE0, XF_EMPTY, "\xe6\x4b", "" },
    { 'P', XF_ANY, XF_EMPTY, "P", "N" },
    { 'A', XF_ANY, XF_EMPTY, "a", "m/s" SQ },
    { 'R', XF_GE0, XF_EMPTY, "R", "N" },
    { 'F', XF_GE0, XF_EMPTY, "F", "N" },
    { 'B', XF_ANGLE, XF_ZERO, ALF, DEG },       /* UX5: P at alpha above the slope */
    WEIGHT_F,
};
/* P and a are up the slope; moving up, friction acts down it */
static char const *const force_up_e[] = {
    "R-M*G*" CS "+P*" SB, "F-Q*R", "P*" CB "-M*G*" SN "-F-M*A",
    "P*" CB "-M*G*" SN "-Q*M*G*" CS "+Q*P*" SB "-M*A", WEIGHT_E,
};
static char const *const force_down_e[] = {
    "R-M*G*" CS "+P*" SB, "F-Q*R", "P*" CB "-M*G*" SN "+F-M*A",
    "P*" CB "-M*G*" SN "+Q*M*G*" CS "-Q*P*" SB "-M*A", WEIGHT_E,
};

/* beam L, W; support X at P from the left end, support Y at Q from the right end (UX5: as questions
   give them); loads M at D, N at E from the left end; reactions R at X, S at Y */
static xf_field_t const moment_f[] = {
    { 'L', XF_GT0, XF_EMPTY, "L", "m" },
    { 'W', XF_GE0, XF_EMPTY, "W", "N" },
    { 'P', XF_GE0, XF_EMPTY, "p", "m" },
    { 'Q', XF_GE0, XF_EMPTY, "q", "m" },
    { 'M', XF_GE0, XF_ZERO, "W\xe5\xd1", "N" },          /* UX9: an optional load starts as 0 (none), as W2 */
    { 'D', XF_GE0, XF_ZERO, "d\xe5\xd1", "m" },
    { 'N', XF_GE0, XF_ZERO, "W\xe5\xd2", "N" },
    { 'E', XF_GE0, XF_ZERO, "d\xe5\xd2", "m" },
    { 'R', XF_ANY, XF_EMPTY, "R\xe5\xd1", "N" },
    { 'S', XF_ANY, XF_EMPTY, "R\xe5\xd2", "N" },
};
static char const *const moment_e[] = {
    "R+S-W-M-N",
    "S*L-S*Q-S*P-W*L/2+W*P-M*D+M*P-N*E+N*P",           /* moments about X */
    "R*L-R*Q-R*P-W*L/2+W*Q-M*L+M*Q+M*D-N*L+N*Q+N*E",   /* about Y: R1 alone */
    /* about a load, which drops out: for two unknown weights */
    "R*P-R*D+S*L-S*Q-S*D-W*L/2+W*D-N*E+N*D",
    "R*P-R*E+S*L-S*Q-S*E-W*L/2+W*E-M*D+M*E",
};

/* Direct impact (FS09): A of mass m1 at u1 hits B (m2, u2); v1, v2 after,
   e, the impulse on B, the kinetic energy lost. The last two of the first
   four give v1 and v2 each on its own */
static xf_field_t const coll_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m\xe5\xd1", "kg" },
    { 'N', XF_GT0, XF_EMPTY, "m\xe5\xd2", "kg" },
    { 'U', XF_ANY, XF_EMPTY, "u\xe5\xd1", "m/s" },
    { 'W', XF_ANY, XF_EMPTY, "u\xe5\xd2", "m/s" },
    { 'V', XF_ANY, XF_EMPTY, "v\xe5\xd1", "m/s" },
    { 'X', XF_ANY, XF_EMPTY, "v\xe5\xd2", "m/s" },
    { 'E', XF_UNIT, XF_EMPTY, "e", "" },
    { 'I', XF_ANY, XF_EMPTY, "I", "Ns" },
    { 'K', XF_GE0, XF_EMPTY, "Loss", "J" },
    /* PG09: the loss as a percentage of the kinetic energy before; the speed of separation */
    { 'L', XF_GE0, XF_EMPTY, "Loss %", "" },
    { 'S', XF_ANY, XF_EMPTY, "v\xe5\xd2-v\xe5\xd1", "m/s" },
};
static char const *const coll_e[] = {
    "M*U+N*W-M*V-N*X", "X-V-E*U+E*W",
    "+M*V+N*V-M*U-N*W+N*E*U-N*E*W", "+M*X+N*X-M*U-N*W-M*E*U+M*E*W",
    "I-N*X+N*W", "2*K-M*U^2-N*W^2+M*V^2+N*X^2",
    "200*K-L*M*U^2-L*N*W^2", "S-X+V",
    /* with v1 and v2 taken out: a loss, an impulse or a separation speed given */
    "~S-E*U+E*W", "~2*K*(M+N)-M*N*(1-E^2)*(U-W)^2", "~I*(M+N)-M*N*(1+E)*(U-W)",
    "~L*(M*U^2+N*W^2)*(M+N)-100*M*N*(1-E^2)*(U-W)^2",
    /* u1, u2 each on its own from v1, v2 and e */
    "~M*E*U+N*E*U-E*M*V-E*N*X-N*X+N*V", "~M*E*W+N*E*W-E*M*V-E*N*X+M*X-M*V",
};

/* Work-energy between two states (FS12): KE + GPE change = work done by the
   driving force - work against a constant resistance */
static xf_field_t const energy_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'U', XF_GE0, XF_EMPTY, "u", "m/s" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'H', XF_ANY, XF_ZERO, "h", "m" },
    { 'W', XF_ANY, XF_ZERO, "W", "J" },
    { 'R', XF_GE0, XF_ZERO, "R", "N" },
    { 'S', XF_GE0, XF_ZERO, "d", "m" },
    { 'P', XF_ANY, XF_ZERO, "P", "N" },         /* UX5: a pull at alpha above the motion */
    { 'B', XF_ANGLE, XF_ZERO, ALF, DEG },
    WEIGHT_F,
};
static char const *const energy_e[] = { "M*V^2-M*U^2+2*M*G*H-2*W+2*R*S-2*P*S*" CB, WEIGHT_E };

/* Power (FS13): P = Fv; up a slope at angle T against resistance R */
static xf_field_t const power_f[] = {
    { 'P', XF_GE0, XF_EMPTY, "P", "W" },
    { 'F', XF_ANY, XF_EMPTY, "F", "N" },
    { 'V', XF_GT0, XF_EMPTY, "v", "m/s" },
    { 'R', XF_GE0, XF_ZERO, "R", "N" },
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'T', XF_ANGLE, XF_ZERO, "\xe6\x47", DEG },
    { 'A', XF_ANY, XF_EMPTY, "a", "m/s" SQ },
    WEIGHT_F,
};
static char const *const power_e[] = {
    "P-F*V", "F-R-M*G*" SN "-M*A", "P-R*V-M*G*" SN "*V-M*A*V", WEIGHT_E,
};

/* Uniform circular motion (FS15) */
static xf_field_t const circ_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'R', XF_GT0, XF_EMPTY, "r", "m" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'W', XF_GE0, XF_EMPTY, "\xe6\x58", "rad/s" },
    { 'A', XF_GE0, XF_EMPTY, "a", "m/s" SQ },
    { 'F', XF_GE0, XF_EMPTY, "F", "N" },
    { 'T', XF_GT0, XF_EMPTY, "T", "s" },
};
static char const *const circ_e[] = {
    "V-R*W", "A*R-V^2", "A-R*W^2", "F-M*A", "T*W-2*pi", "T*V-2*pi*R",
};

/* Hooke's law and elastic energy (FS14): modulus L, natural length N */
static xf_field_t const elastic_f[] = {
    { 'L', XF_GT0, XF_EMPTY, "\xe6\x4a", "N" },
    { 'N', XF_GT0, XF_EMPTY, "l", "m" },
    { 'X', XF_ANY, XF_EMPTY, "x", "m" },
    { 'T', XF_ANY, XF_EMPTY, "T", "N" },
    { 'E', XF_GE0, XF_EMPTY, "EPE", "J" },
    { 'K', XF_GT0, XF_EMPTY, "k", "N/m" },
};
static char const *const elastic_e[] = {
    "T*N-L*X", "2*E*N-L*X^2", "K*N-L", "T-K*X", "2*E-K*X^2",
};

/* Simple harmonic motion (FS18): x'' = -w^2 x, amplitude A */
static xf_field_t const shm_f[] = {
    { 'W', XF_GT0, XF_EMPTY, "\xe6\x58", "rad/s" },
    { 'T', XF_GT0, XF_EMPTY, "T", "s" },
    { 'A', XF_GT0, XF_EMPTY, "a", "m" },
    { 'X', XF_ANY, XF_EMPTY, "x", "m" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'M', XF_GE0, XF_EMPTY, "vmax", "m/s" },
    { 'B', XF_GE0, XF_EMPTY, "amax", "m/s" SQ },
};
static char const *const shm_e[] = {
    "T*W-2*pi", "V^2-W^2*A^2+W^2*X^2", "M-A*W", "B-A*W^2",
};

/* Pure (FS21, FS19, FS20). Arithmetic: a, d, n, nth term, sum */
/* NOV4FIX3: a Σ first, as Geometric has it (AQA 7357/1 Jun20 Q10b: Σ from r=10 to 100 of (br+c)): its term, where the
   counter starts and ends; the term's other letters are unknown constants */
static xf_field_t const ap_f[] = {
    { 'E', XF_IN, XF_EMPTY, "\xe5\x51 term", "" },
    { 'F', XF_IN, XF_EMPTY, "\xe5\x51 from", "" },
    { 'G', XF_IN, XF_EMPTY, "\xe5\x51 to", "" },
    { 'A', XF_ANY, XF_EMPTY, "a", "" },
    { 'D', XF_ANY, XF_EMPTY, "d", "" },
    { 'N', XF_GT0, XF_EMPTY, "n", "" },
    { 'U', XF_ANY, XF_EMPTY, "l", "" },         /* NOV0FIX2: l and S, as in S=n/2(a+l) */
    { 'S', XF_ANY, XF_EMPTY, "S", "" },
    { 'M', XF_IN, XF_EMPTY, "m", "" },          /* NOV3FIX1: the sum's own n; the 2nd series' a and d (Q6b: Tₙ = Sₙ) */
    { 'B', XF_IN, XF_EMPTY, "b", "" },
    { 'C', XF_IN, XF_EMPTY, "c", "" },
};
/* NOV0FIX2: S=n/2(a+l) first, used only when the last term was given (AQA 7357/1 Jun24 Q10a) */
static char const *const ap_e[] = { "=U2*S-N*A-N*U", "U-A-N*D+D", "2*S-2*N*A-N^2*D+N*D" };
/* NOV0FIX2: the rows' names in the question's words (the Working keeps the letters) */
/* NOV3FIX1: a fact for each n: the nth term and its n, the sum Sₙ and its n (AQA 7357/1 Jun21 Q6a); a 2nd series (Q6b) */
/* NOV4FIX3: "r from", "r to" (or n, k: the Σ term's counter) */
static char ap_from[8] = "r from", ap_to[8] = "r to";
#define AP_T 0
#define AP_FR 1
#define AP_TO 2
#define AP_A 3
#define AP_D 4
#define AP_N 5
#define AP_U 6
#define AP_S 7
#define AP_M 8
#define AP_B 9
#define AP_C 10
static char const *const ap_l[] = { "\xe5\x51 term", ap_from, ap_to, "First term a", "Difference d", "nth term: n", "nth term", "Sum S\xe5\xde", "Sum S\xe5\xde: n", "2nd series a", "2nd series d" };
/* NOV2FIX1: Geometric's first two rows take a printed sum as it is (AQA 7357/1 Jun22 Q12b: the sum of (cos θ)ⁿ from
   n=0): they fill a and r */
static char const *const gp_l[] = { "\xe5\x51 term", "n from", "First term a", "Ratio r", "Terms n", "Last term", "Sum", "Sum to infinity" };
#define GP_TERM 0
#define GP_FROM 1
#define GP_A 2
/* Geometric: a, r, n, nth term, sum, sum to infinity (|r| < 1) */
static xf_field_t const gp_f[] = {
    { 'E', XF_IN, XF_EMPTY, "\xe5\x51 term", "" },
    { 'F', XF_IN, XF_EMPTY, "n from", "" },
    { 'A', XF_ANY, XF_EMPTY, "a", "" },
    { 'R', XF_ANY, XF_EMPTY, "r", "" },
    { 'N', XF_GT0, XF_EMPTY, "n", "" },
    { 'U', XF_ANY, XF_EMPTY, "Term n", "" },
    { 'S', XF_ANY, XF_EMPTY, "Sum n", "" },
    { 'T', XF_ANY, XF_EMPTY, "S\x7f\x53", "" },
};
static char const *const gp_e[] = { "U-A*R^(N-1)", "S-S*R-A+A*R^N", "T-T*R-A" };
/* Triangle: sides a, b, c opposite angles A, B, C (degrees), area */
#define SIND(L) "sin(" L "*pi/180)"
#define COSD(L) "sin(pi/2-" L "*pi/180)"
static xf_field_t const tri_f[] = {
    { 'A', XF_GT0, XF_EMPTY, "a", "" },
    { 'B', XF_GT0, XF_EMPTY, "b", "" },
    { 'C', XF_GT0, XF_EMPTY, "c", "" },
    { 'P', XF_ANG180, XF_EMPTY, "A", DEG },
    { 'Q', XF_ANG180, XF_EMPTY, "B", DEG },
    { 'R', XF_ANG180, XF_EMPTY, "C", DEG },
    { 'S', XF_GT0, XF_EMPTY, "Area", "" },
};
static char const *const tri_e[] = {
    "P+Q+R-180",
    "A^2-B^2-C^2+2*B*C*" COSD("P"), "B^2-A^2-C^2+2*A*C*" COSD("Q"), "C^2-A^2-B^2+2*A*B*" COSD("R"),
    "A*" SIND("Q") "-B*" SIND("P"), "B*" SIND("R") "-C*" SIND("Q"),
    "2*S-A*B*" SIND("R"),
};
/* Arc and sector: r, angle in radians, arc, sector, segment, chord, perimeter */
static xf_field_t const arc_f[] = {
    { 'R', XF_GT0, XF_EMPTY, "r", "" },
    { 'T', XF_RAD, XF_EMPTY, "\xe6\x47", "rad" },
    { 'L', XF_GE0, XF_EMPTY, "Arc", "" },
    { 'A', XF_GE0, XF_EMPTY, "Sector", "" },
    { 'S', XF_GE0, XF_EMPTY, "Segment", "" },
    { 'C', XF_GE0, XF_EMPTY, "Chord", "" },
    { 'P', XF_GE0, XF_EMPTY, "Perimeter", "" },
};
static char const *const arc_e[] = { "L-R*T", "2*A-R^2*T", "2*S-R^2*T+R^2*sin(T)", "C-2*R*sin(T/2)", "P-2*R-L" };

/* Normal distribution (EXTRAS DIS07): a probability field holds P(X<x) and
   the engine works on its z (Phi(z) = p), so every equation is linear.
   Letters: x A B, p P Q, z C D, mu M, sigma S (Z is the engine's own) */
static xf_field_t const norm1_f[] = {
    { 'A', XF_ANY, XF_EMPTY, "x", "" },
    { 'P', XF_PROB, XF_EMPTY, "P(X<x)", "" },
    { 'C', XF_ANY, XF_EMPTY, "z", "" },
    { 'M', XF_ANY, XF_EMPTY, "\xe6\x4b", "" },
    { 'S', XF_GT0, XF_EMPTY, "\xe6\x51", "" },
};
static char const *const norm1_e[] = { "C-P", "A-M-S*C" };
static xf_field_t const norm2_f[] = {
    { 'A', XF_ANY, XF_EMPTY, "x\xe5\xd1", "" },
    { 'P', XF_PROB, XF_EMPTY, "P(X<x\xe5\xd1)", "" },
    { 'C', XF_ANY, XF_EMPTY, "z\xe5\xd1", "" },
    { 'B', XF_ANY, XF_EMPTY, "x\xe5\xd2", "" },
    { 'Q', XF_PROB, XF_EMPTY, "P(X<x\xe5\xd2)", "" },
    { 'D', XF_ANY, XF_EMPTY, "z\xe5\xd2", "" },
    { 'M', XF_ANY, XF_EMPTY, "\xe6\x4b", "" },
    { 'S', XF_GT0, XF_EMPTY, "\xe6\x51", "" },
};
static char const *const norm2_e[] = {
    "C-P", "D-Q", "A-M-S*C", "B-M-S*D",
    "A-B-S*C+S*D",                                      /* mu taken out: sigma alone */
    "A*D-B*C-M*D+M*C",                                  /* sigma taken out: mu alone */
};

//--- More mechanics (PG09) -----------------------------------------------------------------
#define SI(L) "sin(" L "*pi/180)"
#define CO(L) "sin((90-" L ")*pi/180)"
#define SUB1 "\xe5\xd1"
#define SUB2 "\xe5\xd2"
#define ALPHA_ "\xe6\x40"
#define BETA_ "\xe6\x41"

/* Oblique impact of two smooth spheres. Angles are from the line of centres
   (the direction A to B), 0..180; P, Q (w1, w2, as the mark schemes call
   them): the velocities along it after */
static xf_field_t const obl_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m" SUB1, "kg" },
    { 'N', XF_GT0, XF_EMPTY, "m" SUB2, "kg" },
    { 'E', XF_UNIT, XF_EMPTY, "e", "" },
    { 'U', XF_GE0, XF_EMPTY, "u" SUB1, "m/s" },
    { 'A', XF_DIR, XF_EMPTY, ALPHA_ SUB1, DEG },
    { 'W', XF_GE0, XF_EMPTY, "u" SUB2, "m/s" },
    { 'B', XF_DIR, XF_EMPTY, ALPHA_ SUB2, DEG },
    { 'P', XF_ANY, XF_EMPTY, "w" SUB1, "m/s" },
    { 'Q', XF_ANY, XF_EMPTY, "w" SUB2, "m/s" },
    { 'V', XF_GE0, XF_EMPTY, "v" SUB1, "m/s" },
    { 'C', XF_DIR, XF_EMPTY, BETA_ SUB1, DEG },
    { 'X', XF_GE0, XF_EMPTY, "v" SUB2, "m/s" },
    { 'D', XF_DIR, XF_EMPTY, BETA_ SUB2, DEG },
    { 'I', XF_ANY, XF_EMPTY, "I", "Ns" },
    { 'K', XF_GE0, XF_EMPTY, "Loss", "J" },
};
#define OA "U*" CO("A")
#define OB "W*" CO("B")
#define OP "((M-N*E)*" OA "+N*(1+E)*" OB ")"       /* (m1+m2) v1 along */
#define OQ "((N-M*E)*" OB "+M*(1+E)*" OA ")"
static char const *const obl_e[] = {
    "M*" OA "+N*" OB "-M*P-N*Q", "Q-P-E*" OA "+E*" OB,
    "+(M+N)*P-" OP, "+(M+N)*Q-" OQ,
    "V^2-P^2-U^2*" SI("A") "^2", "X^2-Q^2-W^2*" SI("B") "^2",
    "V*" CO("C") "-P", "X*" CO("D") "-Q",
    "P*" SI("C") "-U*" SI("A") "*" CO("C"), "Q*" SI("D") "-W*" SI("B") "*" CO("D"),
    "I-N*Q+N*" OB, "2*K-M*U^2-N*W^2+M*V^2+N*X^2",
    "~2*K*(M+N)-M*N*(1-E^2)*(" OA "-" OB ")^2", "~I*(M+N)-M*N*(1+E)*(" OA "-" OB ")",
    "~(M+N)^2*V^2-(M+N)^2*U^2*" SI("A") "^2-" OP "^2",
    "~(M+N)^2*X^2-(M+N)^2*W^2*" SI("B") "^2-" OQ "^2",
};

/* A smooth sphere and a smooth wall: P along the wall, Q into it; the angles
   A before and B after are between the path and the wall */
static xf_field_t const wall_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'P', XF_GE0, XF_EMPTY, "ux", "m/s" },
    { 'Q', XF_GE0, XF_EMPTY, "uy", "m/s" },
    { 'U', XF_GE0, XF_EMPTY, "u", "m/s" },
    { 'A', XF_ANGLE, XF_EMPTY, ALPHA_, DEG },
    { 'E', XF_UNIT, XF_EMPTY, "e", "" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'B', XF_ANGLE, XF_EMPTY, BETA_, DEG },
    { 'D', XF_DIR, XF_EMPTY, "Turn", DEG },
    { 'I', XF_GE0, XF_EMPTY, "I", "Ns" },
    { 'K', XF_GE0, XF_EMPTY, "Loss", "J" },
    { 'L', XF_GE0, XF_EMPTY, "Loss %", "" },
};
static char const *const wall_e[] = {
    "P-U*" CO("A"), "Q-U*" SI("A"), "U^2-P^2-Q^2",
    "V^2-P^2-E^2*Q^2", "V*" CO("B") "-P", "P*" SI("B") "-E*Q*" CO("B"),
    "D-A-B", "I-M*Q-M*E*Q", "2*K-M*U^2+M*V^2", "200*K-L*M*U^2",
    "~2*K-M*Q^2+M*E^2*Q^2", "~L*P^2+L*Q^2-100*Q^2+100*E^2*Q^2",
};

/* Work and energy on a slope: d along it sets the height h and the work
   against friction and a resistance R; P pulls along the motion */
static xf_field_t const slope_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'U', XF_GE0, XF_EMPTY, "u", "m/s" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'T', XF_ANGLE, XF_EMPTY, "\xe6\x47", DEG },
    { 'S', XF_GE0, XF_EMPTY, "d", "m" },
    { 'Q', XF_GE0, XF_ZERO, "\xe6\x4b", "" },
    { 'R', XF_GE0, XF_ZERO, "R", "N" },
    { 'P', XF_ANY, XF_ZERO, "P", "N" },
    { 'H', XF_GE0, XF_EMPTY, "h", "m" },
    { 'F', XF_GE0, XF_EMPTY, "F", "N" },
    { 'B', XF_ANGLE, XF_ZERO, ALF, DEG },       /* UX5: P at alpha above the slope */
    WEIGHT_F,
};
static char const *const slope_up_e[] = {
    "F-Q*M*G*" CS "+Q*P*" SB, "H-S*" SN, "M*V^2-M*U^2+2*M*G*H-2*P*S*" CB "+2*F*S+2*R*S",
    "~M*V^2-M*U^2+2*M*G*S*" SN "-2*P*S*" CB "+2*Q*(M*G*" CS "-P*" SB ")*S+2*R*S", WEIGHT_E,
};
static char const *const slope_down_e[] = {
    "F-Q*M*G*" CS "+Q*P*" SB, "H-S*" SN, "M*V^2-M*U^2-2*M*G*H-2*P*S*" CB "+2*F*S+2*R*S",
    "~M*V^2-M*U^2-2*M*G*S*" SN "-2*P*S*" CB "+2*Q*(M*G*" CS "-P*" SB ")*S+2*R*S", WEIGHT_E,
};

/* Vertical circle on a string (or inside a smooth bowl): u at the lowest
   point, the angle from the downward vertical; N the tension (or reaction) */
static xf_field_t const vcirc_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'R', XF_GT0, XF_EMPTY, "r", "m" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'U', XF_GE0, XF_EMPTY, "u", "m/s" },
    { 'T', XF_DIR, XF_EMPTY, "\xe6\x47", DEG },
    { 'H', XF_GE0, XF_EMPTY, "h", "m" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'N', XF_ANY, XF_EMPTY, "T", "N" },
    { 'S', XF_GT0, XF_EMPTY, "u min", "m/s" },
    WEIGHT_F,
};
static char const *const vcirc_e[] = {
    "H-R+R*" CS, "V^2-U^2+2*G*H", "N*R-M*G*R*" CS "-M*V^2", "S^2-5*G*R",
    "~N*R-M*U^2+2*M*G*R-3*M*G*R*" CS, "~V^2-U^2+2*G*R-2*G*R*" CS, WEIGHT_E,
};
/* On the outside of a smooth sphere: u at the top, the angle from the upward
   vertical; N the reaction (0: it leaves the surface) */
static xf_field_t const vout_f[] = {
    { 'M', XF_GT0, XF_EMPTY, "m", "kg" },
    { 'R', XF_GT0, XF_EMPTY, "r", "m" },
    { 'G', XF_GT0, XF_NINE8, "g", "m/s" SQ },
    { 'U', XF_GE0, XF_EMPTY, "u", "m/s" },
    { 'T', XF_ANGLE, XF_EMPTY, "\xe6\x47", DEG },
    { 'H', XF_GE0, XF_EMPTY, "h", "m" },
    { 'V', XF_GE0, XF_EMPTY, "v", "m/s" },
    { 'N', XF_GE0, XF_EMPTY, "R", "N" },
    WEIGHT_F,
};
static char const *const vout_e[] = {
    "H-R+R*" CS, "V^2-U^2-2*G*H", "N*R-M*G*R*" CS "+M*V^2",
    "~N*R-3*M*G*R*" CS "+2*M*G*R+M*U^2", "~V^2-U^2-2*G*R+2*G*R*" CS, WEIGHT_E,
};

/* Centre of mass of up to three parts (a part cut out: a negative mass) */
static xf_field_t const com_f[] = {
    { 'M', XF_ANY, XF_EMPTY, "m" SUB1, "" },
    { 'A', XF_ANY, XF_EMPTY, "x" SUB1, "" },
    { 'D', XF_ANY, XF_ZERO, "y" SUB1, "" },
    { 'N', XF_ANY, XF_EMPTY, "m" SUB2, "" },
    { 'B', XF_ANY, XF_EMPTY, "x" SUB2, "" },
    { 'E', XF_ANY, XF_ZERO, "y" SUB2, "" },
    { 'O', XF_ANY, XF_ZERO, "m\xe5\xd3", "" },
    { 'C', XF_ANY, XF_ZERO, "x\xe5\xd3", "" },
    { 'F', XF_ANY, XF_ZERO, "y\xe5\xd3", "" },
    { 'X', XF_ANY, XF_EMPTY, "\xc2", "" },
    { 'Y', XF_ANY, XF_EMPTY, "\xc3", "" },
};
static char const *const com_e[] = {
    "M*X+N*X+O*X-M*A-N*B-O*C", "M*Y+N*Y+O*Y-M*D-N*E-O*F",
};

#define FORM(m, t, fs, es) { m, t, sizeof fs / sizeof *fs, sizeof es / sizeof *es, fs, es }
xf_form_t const xf_forms[XF_NFORMS] = {
    FORM("Constant Acceleration", "Constant Acceleration", suvat_f, suvat_e),
    FORM("Projectile", "Projectile", proj_f, proj_e),
    FORM("Forces & Friction", "Forces & Friction", force_f, force_up_e),
    FORM("Forces & Friction (down)", "Friction (down)", force_f, force_down_e),
    FORM("Moments", "Moments", moment_f, moment_e),
    FORM("Collisions", "Collisions", coll_f, coll_e),
    FORM("Energy & Work", "Energy & Work", energy_f, energy_e),
    FORM("Power", "Power", power_f, power_e),
    FORM("Circular Motion", "Circular Motion", circ_f, circ_e),
    FORM("Elastic Strings", "Elastic Strings", elastic_f, elastic_e),
    FORM("Simple Harmonic", "Simple Harmonic", shm_f, shm_e),
    FORM("Find x, P, \xe6\x4b or \xe6\x51", "Normal", norm1_f, norm1_e),
    FORM("Find \xe6\x4b and \xe6\x51", "Normal: Two Values", norm2_f, norm2_e),
    FORM("Arithmetic Series", "Arithmetic Series", ap_f, ap_e),
    FORM("Geometric Series", "Geometric Series", gp_f, gp_e),
    FORM("Triangle", "Triangle", tri_f, tri_e),
    FORM("Arc & Sector", "Arc & Sector", arc_f, arc_e),
    FORM("Oblique Impact", "Oblique Impact", obl_f, obl_e),
    FORM("Impact with a Wall", "Impact with a Wall", wall_f, wall_e),
    FORM("Energy on a Slope", "Energy on a Slope", slope_f, slope_up_e),
    FORM("Energy on a Slope (down)", "Down a Slope", slope_f, slope_down_e),
    FORM("Vertical Circle", "Vertical Circle", vcirc_f, vcirc_e),
    FORM("Vertical Circle (outside)", "Circle (outside)", vout_f, vout_e),
    FORM("Centre of Mass", "Centre of Mass", com_f, com_e),
};

/* UX4: each equation as it is taught, written once: "name|equation". {X} is field X: its name, or its value in
   the line with the numbers put in. NULL: an equation a student does not write (it is shown worked out instead) */
static char const *const suvat_t[] = {
    "Constant acceleration|{V} = {U} + {A}{T}",
    "Constant acceleration|{S} = {U}{T} + \x01" "1\x02" "2\x03{A}{T}\x04" "2\x03",
    "Constant acceleration|{S} = {V}{T} - \x01" "1\x02" "2\x03{A}{T}\x04" "2\x03",
    "Constant acceleration|{V}\x04" "2\x03 = {U}\x04" "2\x03 + 2{A}{S}",
    "Constant acceleration|{S} = \x01" "1\x02" "2\x03({U} + {V}){T}",
};
static char const *const proj_t[] = {
    "Vertically, s = -h at landing|-{A} = {U} sin {T} \xa9 {C} - \x01" "1\x02" "2\x03{G}{C}\x04" "2\x03",
    "Horizontally|{R} = {U} cos {T} \xa9 {C}",
    "Vertically, v = 0 at the top|({U} sin {T})\x04" "2\x03 = 2{G}({H} - {A})",
    "Energy|{V}\x04" "2\x03 = {U}\x04" "2\x03 + 2{G}{A}",
    NULL,
    NULL,
    NULL,
};
/* UX5: "\x05" "X": field X, not shown, only for the dropping of the part it is in */
#define WEIGHT_T "Weight|{K} = {M}{G}"
static char const *const force_up_t[] = {
    "Resolve perpendicular to the slope|{R}\x0e" " + {P} sin {B}\x0f = {M}{G} cos {T}",
    "Friction (limiting)|{F} = {Q}{R}",
    "Newton II along the slope|{P}\x0e" " cos {B}\x0f - {F} - {M}{G} sin {T} = {M}{A}",
    "Newton II, with F = \xe6KR|{P}\x0e" " cos {B}\x0f - {Q}\x0e" "\x05" "B(\x0f{M}{G} cos {T}\x0e" " - {P} sin {B})\x0f - {M}{G} sin {T} = {M}{A}",
    WEIGHT_T,
};
static char const *const force_down_t[] = {
    "Resolve perpendicular to the slope|{R}\x0e" " + {P} sin {B}\x0f = {M}{G} cos {T}",
    "Friction (limiting)|{F} = {Q}{R}",
    "Newton II along the slope|{P}\x0e" " cos {B}\x0f + {F} - {M}{G} sin {T} = {M}{A}",
    "Newton II, with F = \xe6KR|{P}\x0e" " cos {B}\x0f + {Q}\x0e" "\x05" "B(\x0f{M}{G} cos {T}\x0e" " - {P} sin {B})\x0f - {M}{G} sin {T} = {M}{A}",
    WEIGHT_T,
};
static char const *const moment_t[] = {
    "Resolve vertically|{R} + {S} = {W} + {M}\x0e" " + {N}\x0f",
    "Moments about X|{S}({L} - {P} - {Q}) = {W}(\x01" "1\x02" "2\x03{L} - {P}) + {M}({D} - {P})\x0e" " + {N}({E} - {P})\x0f",
    "Moments about Y|{R}({L} - {P} - {Q}) = {W}(\x01" "1\x02" "2\x03{L} - {Q}) + {M}({L} - {Q} - {D})\x0e" " + {N}({L} - {Q} - {E})\x0f",
    "Moments about W\xe5\xd1|{R}({P} - {D}) + {S}({L} - {Q} - {D}) = {W}(\x01" "1\x02" "2\x03{L} - {D})\x0e" " + {N}({E} - {D})\x0f",
    "Moments about W\xe5\xd2|{R}({P} - {E}) + {S}({L} - {Q} - {E}) = {W}(\x01" "1\x02" "2\x03{L} - {E}) + {M}({D} - {E})",
};
static char const *const coll_t[] = {
    "Momentum|{M}{U} + {N}{W} = {M}{V} + {N}{X}",
    "Restitution|{X} - {V} = {E}({U} - {W})",
    "Momentum and restitution|({M} + {N}){V} = {M}{U} + {N}{W} - {N}{E}({U} - {W})",
    "Momentum and restitution|({M} + {N}){X} = {M}{U} + {N}{W} + {M}{E}({U} - {W})",
    "Impulse on B|{I} = {N}({X} - {W})",
    "Kinetic energy lost|{K} = \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03 + \x01" "1\x02" "2\x03{N}{W}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03 - \x01" "1\x02" "2\x03{N}{X}\x04" "2\x03",
    "Loss as a percentage|{L} = \x01" "100{K}\x02\x01" "1\x02" "2\x03{M}{U}\x04" "2\x03 + \x01" "1\x02" "2\x03{N}{W}\x04" "2\x03\x03",
    "Speed of separation|{S} = {X} - {V}",
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
};
#define PULL_T "\x0e" "{P}{S}\x0f\x0e" "\x05" "P\x05" "S cos {B}\x0f"     /* "Pd cos a", or "Pd", or nothing */
static char const *const energy_t[] = {
    "Work-energy|" PULL_T "\x0e" "\x05" "P\x05" "S\x05" "W + \x0f\x0e" "{W}\x0f\x0e" " - {R}{S}\x0f = \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03\x0e" " + {M}{G}{H}\x0f",
    WEIGHT_T,
};
static char const *const power_t[] = {
    "Power|{P} = {F}{V}",
    "Newton II along the slope|{F}\x0e" " - {R}\x0f\x0e" " - {M}{G} sin {T}\x0f = {M}{A}",
    "Newton II, with F = P \xb9 v|\x01{P}\x02{V}\x03\x0e" " - {R}\x0f\x0e" " - {M}{G} sin {T}\x0f = {M}{A}",
    WEIGHT_T,
};
static char const *const circ_t[] = {
    "Speed|{V} = {R}{W}",
    "Acceleration towards the centre|{A} = \x01{V}\x04" "2\x03\x02{R}\x03",
    "Acceleration towards the centre|{A} = {R}{W}\x04" "2\x03",
    "Newton II towards the centre|{F} = {M}{A}",
    "Period|{T} = \x01" "2\xe6O\x02{W}\x03",
    "Period|{T} = \x01" "2\xe6O{R}\x02{V}\x03",
};
static char const *const elastic_t[] = {
    "Hooke's law|{T} = \x01{L}{X}\x02{N}\x03",
    "Elastic energy|{E} = \x01{L}{X}\x04" "2\x03\x02" "2{N}\x03",
    "Stiffness|{K} = \x01{L}\x02{N}\x03",
    "Hooke's law|{T} = {K}{X}",
    "Elastic energy|{E} = \x01" "1\x02" "2\x03{K}{X}\x04" "2\x03",
};
static char const *const shm_t[] = {
    "Period|{T} = \x01" "2\xe6O\x02{W}\x03",
    "Speed|{V}\x04" "2\x03 = {W}\x04" "2\x03({A}\x04" "2\x03 - {X}\x04" "2\x03)",
    "Greatest speed|{M} = {A}{W}",
    "Greatest acceleration|{B} = {A}{W}\x04" "2\x03",
};
static char const *const ap_t[] = {
    "Sum of n terms|{S} = \x01{N}\x02" "2\x03({A} + {U})",
    "nth term|{U} = {A} + ({N} - 1){D}",
    "Sum of n terms|{S} = \x01{N}\x02" "2\x03(2{A} + ({N} - 1){D})",
};
static char const *const gp_t[] = {
    "nth term|{U} = {A}{R}\x04{N} - 1\x03",
    "Sum of n terms|{S} = \x01{A}(1 - {R}\x04{N}\x03)\x02" "1 - {R}\x03",
    "Sum to infinity|{T} = \x01{A}\x02" "1 - {R}\x03",
};
static char const *const tri_t[] = {
    "Angles of a triangle|{P} + {Q} + {R} = 180\x9c",
    "Cosine rule|{A}\x04" "2\x03 = {B}\x04" "2\x03 + {C}\x04" "2\x03 - 2{B}{C} cos {P}",
    "Cosine rule|{B}\x04" "2\x03 = {A}\x04" "2\x03 + {C}\x04" "2\x03 - 2{A}{C} cos {Q}",
    "Cosine rule|{C}\x04" "2\x03 = {A}\x04" "2\x03 + {B}\x04" "2\x03 - 2{A}{B} cos {R}",
    "Sine rule|\x01{A}\x02sin {P}\x03 = \x01{B}\x02sin {Q}\x03",
    "Sine rule|\x01{B}\x02sin {Q}\x03 = \x01{C}\x02sin {R}\x03",
    "Area|{S} = \x01" "1\x02" "2\x03{A}{B} sin {R}",
};
static char const *const arc_t[] = {
    "Arc length|{L} = {R}{T}",
    "Sector area|{A} = \x01" "1\x02" "2\x03{R}\x04" "2\x03{T}",
    "Segment area|{S} = \x01" "1\x02" "2\x03{R}\x04" "2\x03({T} - sin {T})",
    "Chord|{C} = 2{R} sin \x01{T}\x02" "2\x03",
    "Perimeter|{P} = 2{R} + {L}",
};
static char const *const obl_t[] = {
    "Momentum along the line of centres|{M}{U} cos {A} + {N}{W} cos {B} = {M}{P} + {N}{Q}",
    "Restitution|{Q} - {P} = {E}({U} cos {A} - {W} cos {B})",
    NULL,
    NULL,
    "Speed of A after|{V}\x04" "2\x03 = {P}\x04" "2\x03 + ({U} sin {A})\x04" "2\x03",
    "Speed of B after|{X}\x04" "2\x03 = {Q}\x04" "2\x03 + ({W} sin {B})\x04" "2\x03",
    "Along the line of centres|{V} cos {C} = {P}",
    "Along the line of centres|{X} cos {D} = {Q}",
    "Direction of A after|{P} sin {C} = {U} sin {A} cos {C}",
    "Direction of B after|{Q} sin {D} = {W} sin {B} cos {D}",
    "Impulse on B|{I} = {N}({Q} - {W} cos {B})",
    "Kinetic energy lost|{K} = \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03 + \x01" "1\x02" "2\x03{N}{W}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03 - \x01" "1\x02" "2\x03{N}{X}\x04" "2\x03",
    NULL,
    NULL,
    NULL,
    NULL,
};
static char const *const wall_t[] = {
    "Along the wall|{P} = {U} cos {A}",
    "Into the wall|{Q} = {U} sin {A}",
    "Speed before|{U}\x04" "2\x03 = {P}\x04" "2\x03 + {Q}\x04" "2\x03",
    "Speed after|{V}\x04" "2\x03 = {P}\x04" "2\x03 + ({E}{Q})\x04" "2\x03",
    "Along the wall after|{V} cos {B} = {P}",
    "Direction after|tan {B} = \x01{E}{Q}\x02{P}\x03",
    "Turn|{D} = {A} + {B}",
    "Impulse|{I} = {M}{Q} + {M}{E}{Q}",
    "Kinetic energy lost|{K} = \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03",
    "Loss as a percentage|{L} = \x01" "100{K}\x02\x01" "1\x02" "2\x03{M}{U}\x04" "2\x03\x03",
    NULL,
    NULL,
};
#define SLOPE_F_T "Friction (limiting)|{F} = {Q}\x0e" "\x05" "B(\x0f{M}{G} cos {T}\x0e" " - {P} sin {B})\x0f"
static char const *const slope_up_t[] = {
    SLOPE_F_T,
    "Height gained|{H} = {S} sin {T}",
    "Work-energy|" PULL_T "\x0e" "\x05" "P\x05" "S \x0f- {F}{S}\x0e" " - {R}{S}\x0f = \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03 + {M}{G}{H}",
    NULL,
    WEIGHT_T,
};
static char const *const slope_down_t[] = {
    SLOPE_F_T,
    "Height lost|{H} = {S} sin {T}",
    "Work-energy|" PULL_T "\x0e" "\x05" "P\x05" "S + \x0f{M}{G}{H} - {F}{S}\x0e" " - {R}{S}\x0f = \x01" "1\x02" "2\x03{M}{V}\x04" "2\x03 - \x01" "1\x02" "2\x03{M}{U}\x04" "2\x03",
    NULL,
    WEIGHT_T,
};
static char const *const vcirc_t[] = {
    "Height above the lowest point|{H} = {R} - {R} cos {T}",
    "Energy|{V}\x04" "2\x03 = {U}\x04" "2\x03 - 2{G}{H}",
    "Newton II towards the centre|{N} - {M}{G} cos {T} = \x01{M}{V}\x04" "2\x03\x02{R}\x03",
    "Least speed for complete circles|{S}\x04" "2\x03 = 5{G}{R}",
    NULL,
    NULL,
    WEIGHT_T,
};
static char const *const vout_t[] = {
    "Height below the top|{H} = {R} - {R} cos {T}",
    "Energy|{V}\x04" "2\x03 = {U}\x04" "2\x03 + 2{G}{H}",
    "Newton II towards the centre|{M}{G} cos {T} - {N} = \x01{M}{V}\x04" "2\x03\x02{R}\x03",
    NULL,
    NULL,
    WEIGHT_T,
};
static char const *const com_t[] = {
    "Moments about the y-axis|({M} + {N} + {O}){X} = {M}{A} + {N}{B} + {O}{C}",
    "Moments about the x-axis|({M} + {N} + {O}){Y} = {M}{D} + {N}{E} + {O}{F}",
};
#define TAUGHT(t) { t, sizeof t / sizeof *t }
static struct { char const *const *t; int n; } const taught[XF_NFORMS] = {
    TAUGHT(suvat_t),
    TAUGHT(proj_t),
    TAUGHT(force_up_t),
    TAUGHT(force_down_t),
    TAUGHT(moment_t),
    TAUGHT(coll_t),
    TAUGHT(energy_t),
    TAUGHT(power_t),
    TAUGHT(circ_t),
    TAUGHT(elastic_t),
    TAUGHT(shm_t),
    { NULL, 0 },
    { NULL, 0 },
    TAUGHT(ap_t),
    TAUGHT(gp_t),
    TAUGHT(tri_t),
    TAUGHT(arc_t),
    TAUGHT(obl_t),
    TAUGHT(wall_t),
    TAUGHT(slope_up_t),
    TAUGHT(slope_down_t),
    TAUGHT(vcirc_t),
    TAUGHT(vout_t),
    TAUGHT(com_t),
};

static double prob_to_z(double p)
{
    dist_t N = { D_NORMAL, 0, 1, 0 };
    double z;
    return dm_inverse(&N, TAIL_LE, p, &z) ? z : NAN;
}
static double z_to_prob(double z)
{
    double lo, hi;
    dm_norm_pq(z, &lo, &hi);
    return lo;
}

//--- Engine -----------------------------------------------------------------------------

#define MAXROOTS 4

static struct {
    xf_form_t const *form;
    cx eq[XF_MAXE];
    uint32_t uses[XF_MAXE];         /* bit i: field i is in the equation */
    double sv[26];                  /* by CAS symbol */
    double v[XF_MAXF];              /* NAN: unknown */
    double known[XF_MAXF];          /* as given */
    double (*sol)[XF_MAXF];
    int n;
    bool stalled;
} S;

/* The equation in hand: its one unknown */
static cx cur;
static int cur_sym;

/* The sum at x; *mag: the size of its terms, which says what counts as 0 */
static double value_at(double x, double *mag)
{
    S.sv[cur_sym] = x;
    int n = c_type(cur) == C_ADD ? c_n(cur) : 1;
    double f = 0, m = 0;
    for(int i = 0; i < n; i++) {
        double t = cas_eval(n > 1 ? c_arg(cur, i) : cur, S.sv);
        f += t;
        m += fabs(t);
    }
    *mag = m;
    return f;
}

typedef struct { double lo, hi; bool open; int n; double r[MAXROOTS]; } roots_t;

static void add_root(roots_t *rs, double x)
{
    if(x != 0 && fabs(x) < 1e-6) {      /* 0, but for rounding? */
        double mag, f = value_at(0, &mag);
        if(fabs(f) <= 1e-12 * mag) x = 0;
    }
    if(rs->open ? x <= rs->lo : x < rs->lo - 1e-7) return;
    if(x > rs->hi + 1e-7) return;
    if(x < rs->lo) x = rs->lo;
    if(x > rs->hi) x = rs->hi;
    int at = 0;
    for(int i = 0; i < rs->n; i++) {
        if(fabs(x - rs->r[i]) <= 1e-7 * (1 + fabs(x))) return;
        if(rs->r[i] < x) at = i + 1;
    }
    if(rs->n == MAXROOTS) return;
    for(int i = rs->n++; i > at; i--) rs->r[i] = rs->r[i - 1];
    rs->r[at] = x;
}

/* A change of sign between a and b: halve it down. A jump across a pole is
   not a root: the terms must really cancel there */
static void bisect(roots_t *rs, double a, double fa, double b)
{
    double m = a, fm = fa, mag;
    for(int i = 0; i < 90; i++) {
        m = (a + b) / 2;
        fm = value_at(m, &mag);
        if(fm == 0 || m == a || m == b) break;
        if((fm < 0) == (fa < 0)) { a = m; fa = fm; }
        else b = m;
        if(fabs(b - a) <= 4e-16 * fabs(m)) break;
    }
    fm = value_at(m, &mag);
    if(fabs(fm) <= 1e-7 * mag + 1e-10) add_root(rs, m);
}

/* No change of sign from a to b, but the curve comes towards 0 and goes away
   again (sign: its sign at the ends). Halve down on the turning point: past 0
   there are two roots, on 0 one that touches */
static void dip(roots_t *rs, double a, double b, double sign)
{
    double lo = a, hi = b, m = a, mag;
    for(int i = 0; i < 60; i++) {
        m = (lo + hi) / 2;
        double f = value_at(m, &mag);
        if(f * sign < -1e-12 * mag) {
            double fa = value_at(a, &mag);
            bisect(rs, a, fa, m);
            bisect(rs, m, f, b);
            return;
        }
        double h = 1e-4 * (fabs(m) > 1 ? fabs(m) : 1), m2;
        if((value_at(m + h, &m2) - value_at(m - h, &m2)) * sign > 0) hi = m;
        else lo = m;
    }
    double f = value_at(m, &mag);
    /* a touching root comes out to half the digits only: the round number beside it, if that is as good */
    if(m != 0) {
        double q = pow(10, 8 - floor(log10(fabs(m)))), r = floor(m * q + 0.5) / q, m2;
        double h = 1e-4 * (fabs(m) > 1 ? fabs(m) : 1);
        double gm = value_at(m + h, &m2) - value_at(m - h, &m2), gr = value_at(r + h, &m2) - value_at(r - h, &m2);
        if(fabs(gr) <= fabs(gm) + 1e-14 * mag) { m = r; f = value_at(m, &mag); }
    }
    if(fabs(f) <= 1e-9 * mag) add_root(rs, m);
}

/* The samples: an angle every degree; anything else 0 and, either side of
   it, 8 to a power of ten from 1e-6 to 1e10 */
#define DECADE8 1.333521432163324       /* 10^(1/8) */
#define HALF 129

/* Every root of cur in the range. False: it is 0 everywhere (it does not fix
   the unknown) */
static bool find_roots(int range, roots_t *rs)
{
    rs->n = 0;
    rs->lo = range == XF_ANY ? -1e12 : 0;
    rs->hi = range == XF_ANGLE ? 90 : range == XF_ANG180 || range == XF_DIR ? 180 : range == XF_RAD ? 2 * M_PI : range == XF_UNIT ? 1 : 1e12;
    bool lin = range == XF_ANGLE || range == XF_ANG180 || range == XF_RAD || range == XF_DIR;     /* even samples */
    rs->open = range == XF_GT0;
    int count = range == XF_ANGLE ? 91 : range == XF_ANG180 || range == XF_DIR ? 181 : range == XF_RAD ? 361 : 2 * HALF + 1;
    int first = range == XF_ANY || lin ? 0 : HALF;
    double x0 = 0, f0 = 0, x1 = 0, f1 = 0, scale = 1e-6;
    for(int i = 0; i < HALF - 1; i++) scale *= DECADE8;     /* 1e10 */
    int seen = 0, zeros = 0;
    for(int i = first; i < count; i++) {
        double x;
        if(lin) x = rs->hi * i / (count - 1);
        else if(i < HALF) {
            x = -scale;
            if(i < HALF - 1) scale /= DECADE8;
        }
        else if(i == HALF) { x = 0; scale = 1e-6; }
        else { x = scale; scale *= DECADE8; }
        double mag, f = value_at(x, &mag);
        if(!isfinite(f)) { seen = 0; continue; }
        if(fabs(f) <= 1e-13 * mag) {
            if(++zeros > 24) return false;
            add_root(rs, x);
            f = 0;
        }
        if(seen && f1 * f < 0) bisect(rs, x1, f1, x);
        if(f1 * f > 0 && seen) {
            /* the first or last pair may hide a turning point too */
            if(seen == 1 && fabs(f1) <= fabs(f)) dip(rs, x1, x, f1 < 0 ? -1 : 1);
            if(i == count - 1 && fabs(f) < fabs(f1)) dip(rs, x1, x, f < 0 ? -1 : 1);
        }
        if(seen >= 2 && f0 * f1 > 0 && f1 * f > 0 && fabs(f1) < fabs(f0) && fabs(f1) <= fabs(f))
            dip(rs, x0, x, f1 < 0 ? -1 : 1);
        x0 = x1; f0 = f1; x1 = x; f1 = f;
        seen++;
    }
    return true;
}

/* UX5: why a solve found nothing (see x_formula.h) */
int xf_why_eq = -1, xf_why_field = -1;
double xf_why_val, xf_why_lhs, xf_why_rhs;
uint32_t xf_why_uses;

static int field_of(xf_form_t const *F, char sym)
{
    for(int i = 0; i < F->nf; i++) if(F->f[i].sym == sym) return i;
    return -1;
}

/* UX5: a pull's angle left at its 0: put in, so that P sin(alpha) is no term in P */
static cx no_pull_angle(xf_form_t const *F, double const *known, char const *const *text, cx q)
{
    for(int i = 0; q && i < F->nf; i++)
        if(F->f[i].def == XF_ZERO && !strcmp(F->f[i].name, ALF) && !(text && text[i]) && known[i] == 0 && !c_free_of(q, F->f[i].sym - 'A'))
            q = cas_simplify(cas_subst(q, F->f[i].sym - 'A', c_int(0)));
    return q;
}

static void load_values(void)
{
    for(int i = 0; i < S.form->nf; i++) S.sv[S.form->f[i].sym - 'A'] = S.v[i];
}

/* The equations with nothing unknown left all hold */
static bool consistent(void)
{
    load_values();
    for(int e = 0; e < S.form->ne; e++) {
        bool all = true;
        for(int i = 0; i < S.form->nf; i++)
            if((S.uses[e] >> i & 1) && isnan(S.v[i])) all = false;
        if(!all) continue;
        cur = S.eq[e];
        cur_sym = 25;                       /* Z: in no form */
        double mag, f = value_at(0, &mag);
        if(!(fabs(f) <= 1e-7 * mag + 1e-9)) {
            if(xf_why_eq < 0) {             /* UX5: the first equation found not to hold, its two sides */
                xf_why_eq = e; xf_why_field = -1; xf_why_uses = S.uses[e];
                xf_why_lhs = (mag + f) / 2; xf_why_rhs = (mag - f) / 2;
            }
            return false;
        }
    }
    return true;
}

static void keep_set(void)
{
    for(int k = 0; k < S.n; k++) {
        bool same = true;
        for(int i = 0; i < S.form->nf; i++)
            if(fabs(S.sol[k][i] - S.v[i]) > 1e-6 * (1 + fabs(S.v[i]))) same = false;
        if(same) return;
    }
    if(S.n < XF_SOLS) memcpy(S.sol[S.n++], S.v, S.form->nf * sizeof(double));
}

static void search(void)
{
    if(S.n == XF_SOLS || !consistent()) return;
    bool any = false;
    for(int i = 0; i < S.form->nf; i++) if(isnan(S.v[i])) any = true;
    if(!any) { keep_set(); return; }
    for(int e = 0; e < S.form->ne; e++) {
        int unknown = -1, count = 0;
        for(int i = 0; i < S.form->nf; i++)
            if((S.uses[e] >> i & 1) && isnan(S.v[i])) { unknown = i; count++; }
        if(count != 1) continue;
        load_values();
        cur = S.eq[e];
        cur_sym = S.form->f[unknown].sym - 'A';
        roots_t rs;
        int rg = S.form->f[unknown].range;
        if(!find_roots(rg == XF_PROB ? XF_ANY : rg, &rs)) continue;
        if(!rs.n && xf_why_eq < 0) {        /* UX5: no root in range: the root there is, if any */
            xf_why_eq = e; xf_why_field = unknown; xf_why_uses = S.uses[e];
            roots_t all;
            xf_why_val = rg != XF_ANY && rg != XF_PROB && find_roots(XF_ANY, &all) && all.n ? all.r[0] : NAN;
        }
        for(int k = 0; k < rs.n; k++) {
            S.v[unknown] = rs.r[k];
            search();
        }
        S.v[unknown] = NAN;
        return;                             /* no root: this set has no solution */
    }
    S.stalled = true;
    /* the screens: what could be found, the rest left unknown */
    if(xf_partial) {
        bool more = false;
        for(int i = 0; i < S.form->nf; i++) if(!isnan(S.v[i]) && isnan(S.known[i])) more = true;
        if(more) keep_set();
    }
}

bool xf_partial;

int xf_solve(int form, double const *known_, double sol[XF_SOLS][XF_MAXF], int *n)
{
    xf_form_t const *F = &xf_forms[form];
    double known[XF_MAXF];              /* NOV2FIX1: an input row (XF_IN) is a known 0 here */
    for(int i = 0; i < F->nf; i++) known[i] = F->f[i].range == XF_IN ? 0 : known_[i];
    *n = 0;
    bool any = false;
    for(int i = 0; i < F->nf; i++) {
        double v = known[i];
        if(isnan(v)) { any = true; continue; }
        int r = F->f[i].range;
        if((r != XF_ANY && v < 0) || (r == XF_ANGLE && v > 90) || (r == XF_GT0 && v == 0) || (r == XF_UNIT && v > 1)
           || (r == XF_ANG180 && (v == 0 || v >= 180)) || (r == XF_RAD && (v == 0 || v > 2 * M_PI))
           || (r == XF_PROB && !(v > 0 && v < 1)) || (r == XF_DIR && v > 180)) {
            *n = i;
            return XF_RANGE;
        }
    }
    if(!cas_init(0, 0, 0)) return XF_MEMORY;
    cas_reset();
    S.form = F;
    S.sol = sol;
    S.n = 0;
    S.stalled = false;
    xf_why_eq = xf_why_field = -1;
    for(int e = 0; e < F->ne; e++) {
        char const *t = F->eq[e];
        if(t[0] == '!') {                   /* UX5: used only when field t[1] is not a known 0 */
            int f = field_of(F, t[1]);
            t += 2;
            if(f >= 0 && known[f] == 0) { S.eq[e] = c_int(0); S.uses[e] = 0; continue; }
        }
        if(t[0] == '=') {                   /* NOV0FIX2: used only when field t[1] was given */
            int f = field_of(F, t[1]);
            t += 2;
            if(f >= 0 && isnan(known[f])) { S.eq[e] = c_int(0); S.uses[e] = 0; continue; }
        }
        S.eq[e] = t[0] == '~' ? cas_expand(cas_parse(t + 1)) : cas_parse(t + (t[0] == '+'));    /* (expanded: a square alone has no size to compare with) */
        S.eq[e] = no_pull_angle(F, known, NULL, S.eq[e]);
        if(!S.eq[e]) return XF_MEMORY;
        S.uses[e] = 0;
        for(int i = 0; i < F->nf; i++)
            if(!c_free_of(S.eq[e], F->f[i].sym - 'A')) S.uses[e] |= 1u << i;
    }
    memset(S.sv, 0, sizeof S.sv);
    memcpy(S.v, known, F->nf * sizeof(double));
    memcpy(S.known, known, F->nf * sizeof(double));
    for(int i = 0; i < F->nf; i++)
        if(F->f[i].range == XF_PROB && !isnan(S.v[i])) S.v[i] = prob_to_z(S.v[i]);
    search();
    for(int k = 0; k < S.n; k++)
        for(int i = 0; i < F->nf; i++)
            if(F->f[i].range == XF_PROB) sol[k][i] = z_to_prob(sol[k][i]);
    if(!any) return S.n ? XF_NOTHING : XF_NO_SOLUTION;
    if(S.n) { *n = S.n; return XF_OK; }
    return S.stalled ? XF_NOT_ENOUGH : XF_NO_SOLUTION;
}

//--- Letters (PG01) ----------------------------------------------------------------------
/* The same search with CAS expressions: each field is a symbol S_F0 + i; an
   equation with one unknown field is solved exactly (cas_solve) and every
   root in range is carried on. Ranges and "holds" checks with letters are
   made at sample values of the letters (positive, as mechanics letters are). */

static struct {
    xf_form_t const *F;
    cx eq[XF_MAXE];
    uint32_t uses[XF_MAXE];
    cx v[XF_MAXF];                  /* 0: unknown */
    uint16_t (*out)[XF_MAXF];
    int n;
    bool stalled;
    double sample[S_COUNT];         /* the letters' sample values */
    uint32_t given;                 /* bit i: field i was given */
    int ne;                         /* equations used here (not the "~" ones) */
    uint32_t plus;                  /* bit e: equation e is the first two put together ("+...") */
    uint8_t src[XF_MAXE];           /* UX4: equation e's place in the form's list (its taught line) */
    double kn[XF_MAXF];             /* UX4: a field's value as typed (NAN: none, or typed in letters) */
    bool exact;                     /* UX4: a field was typed exactly (a root, pi, letters): answers stay exact */
    int form;
    bool numbers;                   /* no field was typed in letters */
} Y;

/* Reverse solving (PG09): field rev_p is carried as a letter until an
   equation with nothing else unknown fixes it (-1: none) */
static int rev_p = -1;
static int sym_last = -1;           /* the field the search has just found (-1: check every equation) */
static void rev_solve(int e, int depth);
static void reject_label(int i, cx root, char *lab, int size);
static cx plain_num(int i, cx v);
static void xf_work(char const *label, cx a);
static void work_value(int i, cx v);
static cx best_form(cx v);              /* NOV2FIX1 */

bool xf_has_letters(uint16_t e)
{
    for(int s = 0; s < 26; s++) if(!c_free_of(e, s)) return true;
    return !c_free_of(e, S_X) || !c_free_of(e, S_THETA) || !c_free_of(e, S_R);
}

/* a typed decimal as the fraction it is */
static cx exact_of(double v)
{
    double q = 1;
    /* (to 4 places: a longer decimal is carried as it is, not as a fraction of millions) */
    for(int k = 0; k <= 4; k++, q *= 10) {
        double p = v * q, r = floor(p + 0.5);
        if(fabs(r) < 9e15 && fabs(p - r) <= 1e-9 * fabs(p) + 1e-12) return c_rat((int64_t)r, (int64_t)q);
    }
    return c_flt(v);
}

static double at_sample(cx e, double *mag)
{
    double f = 0, m = 0;
    int n = c_type(e) == C_ADD ? c_n(e) : 1;
    for(int i = 0; i < n; i++) { double t = cas_eval(n > 1 ? c_arg(e, i) : e, Y.sample); f += t; m += fabs(t); }
    if(mag) *mag = m;
    return f;
}

static bool is_zero(cx e)
{
    /* (the numbers first: simplifying every equation at every step used the CAS's memory up) */
    double mag0, f0 = at_sample(e, &mag0);
    if(isfinite(f0) && isfinite(mag0)) return fabs(f0) <= 1e-9 * mag0 + 1e-12;
    e = cas_simplify(e);
    if(cas_error) return false;
    if(c_is(e, 0)) return true;
    double mag, f = at_sample(e, &mag);
    return isfinite(f) && fabs(f) <= 1e-9 * mag + 1e-12;
}

static bool in_range(int i, cx v)
{
    if(!c_free_of(v, S_I)) return false;
    double x = at_sample(v, NULL);
    if(!isfinite(x)) return false;
    switch(Y.F->f[i].range) {
    case XF_GE0: return x >= -1e-9;
    case XF_GT0: return x > 1e-12;
    case XF_ANGLE: return x >= -1e-9 && x <= M_PI / 2 + 1e-9;
    case XF_UNIT: return x >= -1e-9 && x <= 1 + 1e-9;
    case XF_ANG180: return x > 1e-12 && x < M_PI - 1e-12;
    case XF_RAD: return x > 1e-12 && x <= 2 * M_PI + 1e-9;
    case XF_DIR: return x >= -1e-9 && x <= M_PI + 1e-9;
    }
    return true;
}

/* Mechanics letters are positive: whole powers come out of roots,
   sqrt(U^2 sin(A)^2) = U sin(A) */
static cx pos_roots(cx a)
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = pos_roots(c_arg(a, i));
    switch(c_type(a)) {
    case C_POW: {
        int64_t p, q;
        if(c_rational(v[1], &p, &q) && q > 1 && xf_has_letters(v[0])) {
            cx b = v[0], out = c_int(1), rest = c_int(1);
            int nb = c_type(b) == C_MUL ? c_n(b) : 1;
            for(int i = 0; i < nb; i++) {
                cx f = nb > 1 ? c_arg(b, i) : b, base = f;
                int64_t k = 1;
                if(c_type(f) == C_POW && c_integer(c_arg(f, 1), &k)) base = c_arg(f, 0);
                else k = 1;
                if((k * p) % q == 0 && xf_has_letters(base)) out = c_mul(out, c_powi(base, (int)(k * p / q)));
                else rest = c_mul(rest, f);
            }
            if(!c_is(out, 1)) return c_mul(out, c_pow(rest, v[1]));
        }
        return c_pow(v[0], v[1]); }
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

/* an "= 0" equation without number denominators (for the Working lines) */
static cx whole_eq(cx e)
{
    e = cas_expand(e);
    int n = c_type(e) == C_ADD ? c_n(e) : 1;
    int64_t L = 1;
    for(int i = 0; i < n; i++) {
        cx t = n > 1 ? c_arg(e, i) : e, k = t;
        if(c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM) k = c_arg(t, 0);
        int64_t p, q;
        if(c_rational(k, &p, &q) && q > 1) {
            int64_t a = L, b = q;
            while(b) { int64_t r = a % b; a = b; b = r; }
            if(L / a > 1000000 / q) return e;
            L = L / a * q;
        }
    }
    return L > 1 ? cas_expand(c_mul(c_int(L), e)) : e;
}

/* a sum's common factor taken out: U/2 - EU/2 = U(1-E)/2 (also inside a product) */
static int64_t gcd64(int64_t a, int64_t b) { if(a < 0) a = -a; if(b < 0) b = -b; while(b) { int64_t r = a % b; a = b; b = r; } return a; }
static cx pull_common(cx s)
{
    if(c_type(s) == C_MUL) {
        int n = c_n(s);
        if(n > 16) return s;
        cx v[16];
        bool changed = false;
        for(int i = 0; i < n; i++) { v[i] = pull_common(c_arg(s, i)); if(v[i] != c_arg(s, i)) changed = true; }
        return changed ? c_raw(C_MUL, v, n) : s;
    }
    if(c_type(s) != C_ADD) return s;
    int n = c_n(s);
    int64_t P = 0, Q = 1;
    bool all_neg = true;
    cx common = c_int(1);
    for(int i = 0; i < n; i++) {
        cx t = c_arg(s, i), k = t;
        if(c_type(t) == C_MUL && c_type(c_arg(t, 0)) == C_NUM) k = c_arg(t, 0);
        int64_t p = 1, q = 1;
        if(c_type(k) == C_NUM && !c_rational(k, &p, &q)) return s;
        if(c_type(k) != C_NUM) { p = 1; q = 1; }
        if(p > 0) all_neg = false;
        P = gcd64(P, p);
        if(Q / gcd64(Q, q) > 1000000 / q) return s;
        Q = Q / gcd64(Q, q) * q;
    }
    /* symbolic factors of the first term found in every term, at the least power */
    cx t0 = c_arg(s, 0);
    int n0 = c_type(t0) == C_MUL ? c_n(t0) : 1;
    for(int j = 0; j < n0; j++) {
        cx g = n0 > 1 ? c_arg(t0, j) : t0, base = g;
        int64_t e = 1;
        if(c_type(g) == C_NUM) continue;
        if(c_type(g) == C_POW) { if(!c_integer(c_arg(g, 1), &e) || e < 1) continue; base = c_arg(g, 0); }
        int64_t least = e;
        for(int i = 1; i < n && least > 0; i++) {
            cx t = c_arg(s, i);
            int nt = c_type(t) == C_MUL ? c_n(t) : 1;
            int64_t here = 0;
            for(int m = 0; m < nt; m++) {
                cx h = nt > 1 ? c_arg(t, m) : t, hb = h;
                int64_t he = 1;
                if(c_type(h) == C_POW) { if(!c_integer(c_arg(h, 1), &he)) continue; hb = c_arg(h, 0); }
                if(!c_cmp(hb, base)) { here = he; break; }
            }
            if(here < least) least = here;
        }
        if(least > 0) common = c_mul(common, c_powi(base, (int)least));
    }
    cx num = c_rat(all_neg ? -P : P, Q);
    if(c_is(common, 1) && c_is(num, 1)) return s;
    cx rest = cas_expand(c_div(s, c_mul(num, common)));
    if(cas_error) return s;
    /* one flat product: number, the common letters, the bracket */
    cx v[18];
    int k = 0;
    if(!c_is(num, 1)) v[k++] = num;
    int nc = c_type(common) == C_MUL ? c_n(common) : !c_is(common, 1);
    if(nc > 16) return s;
    for(int i = 0; i < nc; i++) v[k++] = c_type(common) == C_MUL ? c_arg(common, i) : common;
    if(!c_is(rest, 1)) v[k++] = rest;
    return k == 1 ? v[0] : c_raw(C_MUL, v, k);
}

/* (M + LM)^-1 as M^-1 (1 + L)^-1, so that the M cancels with one on top */
static cx split_powers(cx a)
{
    int n = c_n(a);
    if(!n || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = split_powers(c_arg(a, i));
    switch(c_type(a)) {
    case C_POW: {
        int64_t k;
        if(c_type(v[0]) == C_ADD && c_integer(v[1], &k)) {
            cx f = pull_common(v[0]);
            if(f != v[0] && c_type(f) == C_MUL) {
                cx out = c_int(1);
                for(int j = 0; j < c_n(f); j++) out = c_mul(out, c_pow(c_arg(f, j), v[1]));
                return out;
            }
        }
        return c_pow(v[0], v[1]); }
    case C_ADD: return c_sum(v, n);
    case C_MUL: {
        /* one flat product, so that powers of the same letter meet */
        cx w[32];
        int m = 0;
        for(int i = 0; i < n; i++) {
            if(c_type(v[i]) == C_ADD) v[i] = pull_common(v[i]);     /* (and the letters every term of a bracket has) */
            int k = c_type(v[i]) == C_MUL ? c_n(v[i]) : 1;
            if(m + k > 32) return c_prod(v, n);
            for(int j = 0; j < k; j++) w[m++] = c_type(v[i]) == C_MUL ? c_arg(v[i], j) : v[i];
        }
        return c_prod(w, m); }
    case C_FN: return c_fn(c_kind(a), v[0]);
    }
    return a;
}

/* the shorter of two simplified forms ((V^2-U^2)/(2A), not (AV^2-AU^2)/(2A^2)) */
static cx tidy(cx v)
{
    v = pos_roots(v);
    cx a = cas_simplify(v), b = cas_simplify(cas_expand(v));
    if(cas_error) return v;
    char t[240];
    int la = cas_text(a, t, sizeof t), lb = cas_text(b, t, sizeof t);
    if(lb < la) { a = b; la = lb; }
    /* letters that cancel top and bottom (m and km: the m goes) */
    if(la > 24 && xf_has_letters(a)) {
        int e0 = cas_error;
        cx c = split_powers(a);
        if(!cas_error && c) { lb = cas_text(c, t, sizeof t); if(lb < la) { a = c; la = lb; } }
        cas_error = e0;
    }
    /* UX4: a surd bottom made rational: 15(1+sqrt(2))/32 */
    if(!xf_has_letters(a)) {
        int e1 = cas_error;
        cx s = cas_tidy_surd(a);
        if(!cas_error && s && s != a) return s;
        cas_error = e1;
    }
    /* a common factor out when that is shorter: U(1-E)/2, not U/2-EU/2 */
    int err = cas_error;
    cx f = pull_common(a);
    if(cas_error || !f) { cas_error = err; return a; }
    return cas_text(f, t, sizeof t) < la ? f : a;
}

static cx subst_known(cx e)
{
    for(int i = 0; i < Y.F->nf; i++) if(Y.v[i]) e = cas_subst(e, S_F0 + i, Y.v[i]);
    return e;
}

static void sym_keep(void)
{
    for(int k = 0; k < Y.n; k++) {
        bool same = true;
        for(int i = 0; i < Y.F->nf && same; i++) {
            cx a = Y.out[k][i], b = Y.v[i];
            if(!a || !b ? a != b : c_cmp(a, b) != 0) same = false;
        }
        if(same) return;
    }
    if(Y.n == XF_SOLS) return;
    for(int i = 0; i < Y.F->nf; i++) Y.out[Y.n][i] = Y.v[i];
    Y.n++;
}

static bool is_angle(int i);
static cx round_flt(cx a);

/* UX4: a field's value in a Working line: as typed, an angle in degrees */
static cx shown_value(int i)
{
    cx v = Y.v[i];
    if(!v) return 0;
    if((Y.given >> i & 1) && isfinite(Y.kn[i])) {
        double d = Y.kn[i];
        return d == floor(d) && fabs(d) < 1e9 ? c_int((int64_t)d) : c_flt(d);
    }
    bool number = !xf_has_letters(v);
    for(int s = S_F0; s < S_COUNT; s++) if(!c_free_of(v, s)) number = false;
    int err = cas_error;
    if(number && is_angle(i)) {
        cx d = c_type(v) == C_FLT ? c_flt(c_float(v) * 180 / M_PI) : cas_simplify(c_mul(v, c_div(c_int(180), c_sym(S_PI))));
        if(!cas_error) v = d;
    }
    if(number && !Y.exact && c_type(v) != C_FLT) {      /* typed in decimals: found in decimals */
        double x = cas_eval(v, NULL);
        if(isfinite(x) && x != floor(x)) v = c_flt(x);
    }
    cx r = round_flt(v);
    if(cas_error) r = v;
    cas_error = err;
    return r;
}

/* UX4: equation e as taught (subst: with the known values put in). false: it has no taught form */
static bool xf_taught(int e, bool subst)
{
    int f = Y.form, k = Y.src[e];
    if(!taught[f].t || k >= taught[f].n || !taught[f].t[k]) return false;
    char const *s = taught[f].t[k];
    char lab[60], out[100];
    cx ref[CAS_WORK_REFS];
    int n = 0, nr = 0, l = 0;
    while(*s && *s != '|' && l < (int)sizeof lab - 2) lab[l++] = *s++;
    lab[l++] = ':';
    lab[l] = 0;
    if(*s == '|') s++;
    bool value = false;                 /* the last thing put in was a value */
    unsigned char prev = 0;
    while(*s && n < (int)sizeof out - 16) {
        if(*s == 14) {                  /* a part dropped when a field in it is a 0 the form started with */
            char const *e2 = strchr(s, 15);
            bool drop = false;
            for(char const *p = s; e2 && p < e2; p++)
                if((*p == '{' && p[1] && p[2] == '}') || (*p == 5 && p[1]))
                    for(int i = 0; i < Y.F->nf; i++)
                        if(Y.F->f[i].sym == p[1] && Y.F->f[i].def == XF_ZERO && Y.kn[i] == 0) drop = true;
            s = drop && e2 ? e2 + 1 : s + 1;
            continue;
        }
        if(*s == 15) { s++; continue; }
        if(*s == 5 && s[1]) { s += 2; continue; }      /* UX5: a field that only decides a drop */
        if(*s == '{' && s[1] && s[2] == '}') {
            int i = 0;
            while(i < Y.F->nf && Y.F->f[i].sym != s[1]) i++;
            s += 3;
            if(i == Y.F->nf) continue;
            cx v = subst ? shown_value(i) : 0;
            if(v && nr < CAS_WORK_REFS) {
                /* a value after a value, a letter, a digit or a bracket: x */
                bool sym = c_type(v) == C_SYM;     /* (the unknown itself: 6d, not 6\xa9d; no degree sign) */
                if(n && !sym && (value || (prev >= '0' && prev <= '9') || (prev >= 'A' && prev <= 'Z') || (prev >= 'a' && prev <= 'z')
                         || prev == ')' || prev == 0x9c || prev == 3 || prev >= 0x40)) out[n++] = (char)0xa9;
                out[n++] = 6;
                out[n++] = (char)('0' + nr);
                ref[nr++] = v;
                if(is_angle(i) && !sym) out[n++] = (char)0x9c;
                value = true;
                prev = 0;
                continue;
            }
            char const *nm = Y.F->f[i].name;
            while(*nm && n < (int)sizeof out - 16) { prev = (unsigned char)*nm; out[n++] = *nm++; }
            value = false;
            continue;
        }
        prev = (unsigned char)*s;
        out[n++] = *s++;
        value = false;
    }
    out[n] = 0;
    /* a side that starts with a dropped part: "-Fd = ...", "= -Fd" */
    char *p = out;
    while(*p == ' ') p++;
    if(p[0] == '-' && p[1] == ' ') memmove(p + 1, p + 2, strlen(p + 2) + 1);
    for(char *q = strstr(p, "= - "); q; q = strstr(q + 1, "= - ")) memmove(q + 3, q + 4, strlen(q + 4) + 1);
    if(p[0] == '=' && p > out + 1) { *--p = ' '; *--p = '0'; }      /* UX5: every term of a side dropped */
    else if(p[0] == '=') { memmove(p + 2, p, strlen(p) + 1); p[0] = '0'; p[1] = ' '; }
    cas_work_text(subst ? "" : lab, p, ref, nr);
    return true;
}

/* UX4: an "= 0" equation with its negative terms taken to the other side */
static bool term_negative(cx t)
{
    int ty = c_type(t);
    if(ty == C_NUM || ty == C_FLT) return cas_eval(t, NULL) < 0;
    if(ty == C_MUL && c_n(t)) { cx a = c_arg(t, 0); if(c_type(a) == C_NUM || c_type(a) == C_FLT) return cas_eval(a, NULL) < 0; }
    return false;
}
static cx split_eq(cx g)
{
    if(c_type(g) != C_ADD || c_n(g) > 16) return c_rel(R_EQ, g, c_int(0));
    cx L[16], R[16];
    int nl = 0, nr = 0;
    for(int i = 0; i < c_n(g); i++) {
        cx t = c_arg(g, i);
        if(term_negative(t)) R[nr++] = c_neg(t);
        else L[nl++] = t;
    }
    if(!nl || !nr) return c_rel(R_EQ, g, c_int(0));
    return c_rel(R_EQ, c_sum(L, nl), c_sum(R, nr));
}
static void use_line(int e) { if(!xf_taught(e, false)) xf_work("Use:", split_eq(whole_eq(Y.eq[e]))); }

static void sym_search(int depth)
{
    if(Y.n == XF_SOLS || cas_error || depth > XF_MAXF) return;
    uint32_t unknown = 0;
    for(int i = 0; i < Y.F->nf; i++) if(!Y.v[i]) unknown |= 1u << i;
    int last = sym_last;
    for(int e = 0; e < Y.ne; e++)
        if(!(Y.uses[e] & unknown) && (last < 0 || (Y.uses[e] >> last & 1))) {     /* (those the last field found completes) */
            cx r = subst_known(Y.eq[e]);
            if(is_zero(r)) continue;
            /* it fixes the carried letter */
            if(rev_p >= 0 && !cas_error && !c_free_of(r, S_F0 + rev_p)) rev_solve(e, depth);
            return;
        }
    if(!unknown) { if(rev_p < 0) sym_keep(); return; }
    for(int e = 0; e < Y.ne; e++) {
        uint32_t u = Y.uses[e] & unknown;
        if(!u || (u & (u - 1))) continue;           /* not just one unknown */
        int i = 0;
        while(!(u >> i & 1)) i++;
        int err = cas_error;
        cx g = subst_known(Y.eq[e]);
        if(is_zero(g)) { cas_error = err; continue; }       /* 0 = 0: it does not fix the unknown */
        cx sol = cas_solve(g, S_F0 + i);
        if(cas_error || !sol || c_type(sol) != C_LIST) { cas_error = err; continue; }
        int nr = c_n(sol) < 8 ? c_n(sol) : 8;
        cx roots[8];
        for(int k = 0; k < nr; k++) roots[k] = plain_num(i, tidy(c_arg(sol, k)));
        /* Working: the equation in the fields' names, made the asked one's
           subject, then the values put in */
        char lab[64];
        /* "+": the first two equations solved together; each is shown as it is used */
        /* UX4: each equation as taught, then the same with the numbers put in */
        bool taught_e = false;
        if(Y.plus >> e & 1)
            for(int j = 0; j < 2; j++) {
                use_line(j);
                if(j == 0 && !xf_taught(j, true)) xf_work("Substitute:", split_eq(whole_eq(subst_known(Y.eq[j]))));
            }
        else { taught_e = xf_taught(e, false); if(!taught_e) use_line(e); }
        cx gen = taught_e || Y.numbers || (Y.plus >> e & 1) || rev_p >= 0 ? 0 : cas_solve(Y.eq[e], S_F0 + i);     /* (in numbers, or with a letter carried: the substituted line says it) */
        if(gen && !cas_error && c_type(gen) == C_LIST && c_n(gen) >= 1 && c_n(gen) <= 2) {
            snprintf(lab, sizeof lab, "Make %s the subject:", Y.F->f[i].name);
            cx gl[2];
            for(int k = 0; k < c_n(gen); k++) gl[k] = tidy(c_arg(gen, k));
            cas_work(lab, c_rel(R_EQ, c_sym(S_F0 + i), c_n(gen) == 1 ? gl[0] : c_list(gl, 2)));
        }
        cas_error = err;
        if(!xf_taught(Y.plus >> e & 1 ? 1 : e, true))
            xf_work("Substitute:", split_eq(whole_eq(Y.plus >> e & 1 ? subst_known(Y.eq[1]) : g)));
        snprintf(lab, sizeof lab, "%s=", Y.F->f[i].name);
        for(int k = 0; k < nr; k++) {
            if(cas_error) continue;
            work_value(i, roots[k]);
            if(rev_p >= 0 && !c_free_of(roots[k], S_F0 + rev_p)) ;      /* in the carried letter: checked once that is found */
            else if(!in_range(i, roots[k])) {
                reject_label(i, roots[k], lab, sizeof lab);
                cas_work(lab, 0);
                continue;
            }
            int kept = Y.n, w = cas_work_n();
            Y.v[i] = roots[k];
            sym_last = i;
            sym_search(depth + 1);
            Y.v[i] = 0;
            /* a root in the carried letter that led nowhere (the other sign of a square root) */
            if(rev_p >= 0 && Y.n == kept && !c_free_of(roots[k], S_F0 + rev_p)) cas_work_trim(w - 1);
        }
        return;
    }
    Y.stalled = true;
    if(xf_partial && rev_p < 0) {
        bool more = false;
        for(int i = 0; i < Y.F->nf; i++) if(Y.v[i] && !(Y.given >> i & 1)) more = true;
        if(more) sym_keep();
    }
}

static bool has_flt(cx a)
{
    if(c_type(a) == C_FLT) return true;
    for(int i = 0; i < c_n(a); i++) if(has_flt(c_arg(a, i))) return true;
    return false;
}

static bool is_angle(int i)
{
    int r = Y.F->f[i].range;
    return r == XF_ANGLE || r == XF_ANG180 || r == XF_DIR;
}

/* A number found: kept exact while that is short (7/5, 2 sqrt(3), 30
   degrees), else carried on as a decimal */
static cx plain_num(int i, cx v)
{
    if(cas_error || xf_has_letters(v) || !c_free_of(v, S_I)) return v;
    for(int s = S_F0; s < S_COUNT; s++) if(!c_free_of(v, s)) return v;
    char t[40];
    if(!has_flt(v) && cas_text(v, t, sizeof t) < (Y.exact ? 60 : 30)) {     /* (typed exactly: kept exact) */
        if(!is_angle(i)) return v;
        int64_t p, q;
        cx d = cas_simplify(c_mul(v, c_div(c_int(180), c_sym(S_PI))));
        if(!cas_error && c_rational(d, &p, &q)) return v;
        cas_error = 0;
    }
    double x = cas_eval(v, NULL);
    return isfinite(x) ? c_flt(x) : v;
}

static bool has_sym(cx a)
{
    if(c_type(a) == C_SYM) return c_kind(a) != S_PI && c_kind(a) != S_E;
    for(int i = 0; i < c_n(a); i++) if(has_sym(c_arg(a, i))) return true;
    return false;
}

/* decimals in a Working line: 5 figures; a part that is all numbers is
   worked out (3.4641 sqrt(3) is 6) */
static cx round_flt(cx a)
{
    if(!has_flt(a)) return a;
    if(!has_sym(a) && c_type(a) != C_REL && c_type(a) != C_LIST) {
        double x = cas_eval(a, NULL);
        if(!isfinite(x)) return a;
        if(x == 0) return c_int(0);
        double q = pow(10, 4 - floor(log10(fabs(x))));
        x = floor(x * q + 0.5) / q;
        return x == floor(x) && fabs(x) < 1e9 ? c_int((int64_t)x) : c_flt(x);
    }
    int n = c_n(a);
    if(!n || n > 16) return a;
    cx v[16];
    for(int i = 0; i < n; i++) v[i] = round_flt(c_arg(a, i));
    switch(c_type(a)) {
    case C_POW: return c_pow(v[0], v[1]);
    case C_ADD: {
        /* like terms put together: -2.4e-0.7e is -3.1e */
        cx rest[16];
        double co[16];
        int m = 0;
        for(int i = 0; i < n; i++) {
            cx t = v[i], f[16];
            int nt = c_type(t) == C_MUL ? c_n(t) : 1, k = 0;
            double c = 1;
            if(nt > 16) return c_sum(v, n);
            for(int j = 0; j < nt; j++) {
                cx g = nt > 1 || c_type(t) == C_MUL ? c_arg(t, j) : t;
                if(c_type(g) == C_FLT || c_type(g) == C_NUM) c *= cas_eval(g, NULL);
                else f[k++] = g;
            }
            cx r = k ? c_prod(f, k) : c_int(1);
            int at = 0;
            while(at < m && c_cmp(rest[at], r)) at++;
            if(at == m) { rest[m] = r; co[m++] = 0; }
            co[at] += c;
        }
        for(int i = 0; i < m; i++) {
            double x = co[i];
            if(x != 0) { double q = pow(10, 4 - floor(log10(fabs(x)))); x = floor(x * q + 0.5) / q; }
            cx num = x == floor(x) && fabs(x) < 1e9 ? c_int((int64_t)x) : c_flt(x);
            if(c_is(rest[i], 1) || x == 0 || x == 1) { v[i] = x == 1 ? rest[i] : x == 0 ? c_int(0) : num; continue; }
            cx w[17];
            int nr = c_type(rest[i]) == C_MUL ? c_n(rest[i]) : 1;
            if(nr > 16) { v[i] = c_mul(num, rest[i]); continue; }
            w[0] = num;
            for(int j = 0; j < nr; j++) w[j + 1] = nr > 1 ? c_arg(rest[i], j) : rest[i];
            v[i] = c_type(num) == C_FLT ? c_raw(C_MUL, w, nr + 1) : c_mul(num, rest[i]);
        }
        return c_sum(v, m); }
    case C_MUL: {
        /* the number first: 3.5d */
        cx p = c_prod(v, n);
        int m = c_type(p) == C_MUL ? c_n(p) : 0;
        if(m < 2 || m > 16) return p;
        cx w[16];
        int k = 0;
        for(int pass = 0; pass < 2; pass++)
            for(int i = 0; i < m; i++) if((c_type(c_arg(p, i)) == C_FLT) == (pass == 0)) w[k++] = c_arg(p, i);
        return c_raw(C_MUL, w, m); }
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}

static void xf_work(char const *label, cx a)
{
    int err = cas_error;
    cx r = a ? round_flt(a) : 0;
    cas_work(label, cas_error ? a : r);
    cas_error = err;
}

/* "name=" and the value (an angle that is a number: in degrees) */
static void work_value(int i, cx v)
{
    char lab[72];
    snprintf(lab, sizeof lab, "%s =", Y.F->f[i].name);
    bool number = !xf_has_letters(v);
    for(int s = S_F0; s < S_COUNT; s++) if(!c_free_of(v, s)) number = false;
    if(number && is_angle(i)) {
        int err = cas_error;
        cx d = c_type(v) == C_FLT ? c_flt(c_float(v) * 180 / M_PI) : cas_simplify(c_mul(v, c_div(c_int(180), c_sym(S_PI))));
        if(!cas_error) v = d;
        cas_error = err;
    }
    /* UX4: the answer with its unit; typed in decimals: in decimals */
    if(number && !Y.exact && c_type(v) != C_FLT) {
        double x = cas_eval(v, NULL);
        if(isfinite(x) && x != floor(x)) v = c_flt(x);
    }
    char const *u = Y.F->f[i].unit;
    if(number && u[0]) {
        int err = cas_error;
        cx r = round_flt(v);
        if(cas_error) r = v;
        cas_error = err;
        char t[24];
        snprintf(t, sizeof t, "\x06" "0%s%s", strcmp(u, DEG) ? " " : "", u);
        cas_work_text(lab, t, &r, 1);
        return;
    }
    xf_work(lab, v);
}

/* Why a root is thrown out, in the field's own name ("Rejected: e > 1") */
static void reject_label(int i, cx root, char *lab, int size)
{
    xf_field_t const *f = &Y.F->f[i];
    double x = c_free_of(root, S_I) ? at_sample(root, NULL) : NAN;
    char const *nm = !strcmp(f->unit, "m/s") && f->range != XF_ANY ? "speed" : f->name;
    if(!isfinite(x)) snprintf(lab, size, "Rejected: not real");
    else if(f->range == XF_ANGLE) snprintf(lab, size, "Rejected: not an acute angle");
    else if(f->range == XF_DIR || f->range == XF_ANG180 || f->range == XF_RAD) snprintf(lab, size, "Rejected: angle out of range");
    else if(f->range == XF_UNIT && x > 1) snprintf(lab, size, "Rejected: %s > 1", nm);
    else snprintf(lab, size, x == 0 ? "Rejected: %s = 0" : "Rejected: %s < 0", nm);
}

/* An "= 0" equation without the factors and denominators the unknown is not
   in (mechanics letters are positive: none of them is 0) */
static cx strip_free(cx g, int sym)
{
    int err = cas_error;
    cx t = cas_simplify(g);
    for(int pass = 0; pass < 2 && !cas_error && t; pass++) {
        if(c_type(t) == C_ADD) t = pull_common(t);
        if(c_type(t) != C_MUL) break;
        cx keep = c_int(1);
        for(int i = 0; i < c_n(t); i++) if(!c_free_of(c_arg(t, i), sym)) keep = c_mul(keep, c_arg(t, i));
        t = keep;
    }
    if(cas_error || !t || c_free_of(t, sym)) { cas_error = err; return g; }
    return t;
}

/* Equation e has only the carried letter left: every root of it, each put
   back into what was found in terms of it; a root that sends any field out
   of its range is rejected with the reason */
static void rev_solve(int e, int depth)
{
    int p = rev_p, err = cas_error;
    cx g = subst_known(Y.eq[e]);
    if(!Y.numbers) g = strip_free(g, S_F0 + p);
    cx sol = cas_solve(g, S_F0 + p);
    if(cas_error || !sol || c_type(sol) != C_LIST || !c_n(sol)) { cas_error = err; return; }
    /* ("+": the first two equations put together: those are what a student writes) */
    for(int j = Y.plus >> e & 1 ? 0 : e; j <= (Y.plus >> e & 1 ? 1 : e); j++) use_line(j);
    bool put = !(Y.plus >> e & 1) && xf_taught(e, true);
    if(!put) xf_work("Substitute:", split_eq(whole_eq(g)));
    char lab[72];
    cx keep[XF_MAXF];
    memcpy(keep, Y.v, sizeof keep);
    int nr = c_n(sol) < 8 ? c_n(sol) : 8;
    /* the rejected roots first, then each one that stands with what follows from it */
    for(int pass = 0; pass < 2; pass++)
    for(int k = 0; k < nr && !cas_error; k++) {
        cx root = plain_num(p, tidy(c_arg(sol, k)));
        int w = cas_work_n();
        work_value(p, root);
        int bad = in_range(p, root) ? -1 : p;
        Y.v[p] = root;
        for(int i = 0; i < Y.F->nf && bad < 0; i++) {
            if(!keep[i] || i == p || c_free_of(keep[i], S_F0 + p)) continue;
            Y.v[i] = plain_num(i, tidy(cas_subst(keep[i], S_F0 + p, root)));
            if(cas_error) break;
            work_value(i, Y.v[i]);
            if(!in_range(i, Y.v[i])) bad = i;
        }
        if((bad >= 0) != (pass == 0)) cas_work_trim(w);
        else if(bad >= 0) {
            reject_label(bad, Y.v[bad], lab, sizeof lab);
            cas_work(lab, 0);
        }
        else if(!cas_error) {
            rev_p = -1;
            sym_last = -1;
            sym_search(depth + 1);
            rev_p = p;
        }
        memcpy(Y.v, keep, sizeof keep);
    }
}

/* the equation's text with the angle in radians: sin(T), cos(T) */
static void sym_text_of(char const *s, char *t, int size)
{
    static char const *const from[2] = { SN, CS }, *const to[2] = { "sin(T)", "cos(T)" };
    int n = 0;
    while(*s && n < size - 8) {
        int k;
        if(!strncmp(s, "sin((90-", 8) && s[8] && !strncmp(s + 9, ")*pi/180)", 9)) {     /* CO(): any letter's cosine */
            n += snprintf(t + n, size - n, "cos(%c)", s[8]);
            s += 18;
            continue;
        }
        for(k = 0; k < 2; k++) if(!strncmp(s, from[k], strlen(from[k]))) break;
        if(k < 2) { strcpy(t + n, to[k]); n += 6; s += strlen(from[k]); }
        else if(!strncmp(s, "*pi/180", 7)) s += 7;             /* degrees: the angle is in radians here */
        else if(!strncmp(s, "-180", 4) && s[4] == 0) { memcpy(t + n, "-pi", 3); n += 3; s += 4; }
        else t[n++] = *s++;
    }
    t[n] = 0;
}

/* one search from scratch; p >= 0: with unknown field p carried as a letter */
static int sym_run(int form, double const *known, char const *const *text, uint16_t out[XF_SOLS][XF_MAXF], int *n, int p)
{
    xf_form_t const *F = &xf_forms[form];
    *n = 0;
    if(!cas_init(0, 0, 0)) return XF_MEMORY;
    cas_reset();
    Y.F = F; Y.out = out; Y.n = 0; Y.stalled = false; Y.form = form; Y.exact = false;
    for(int i = 0; i < S_COUNT; i++) Y.sample[i] = 1.3 + 0.37 * i;
    Y.given = 0;
    Y.plus = 0;
    Y.numbers = true;
    bool any = false;
    for(int i = 0; i < F->nf; i++) {
        cas_slot_name[i] = F->f[i].name;
        cx v = 0;
        int r = F->f[i].range;
        if(text && text[i]) {
            v = cas_parse(text[i]);
            if(!v || cas_error) { *n = i; return XF_RANGE; }
            if(xf_has_letters(v)) Y.numbers = false;
            if((r == XF_ANGLE || r == XF_ANG180 || r == XF_DIR) && !xf_has_letters(v)) v = c_mul(v, c_div(c_sym(S_PI), c_int(180)));
            /* a field given as one letter: its sample value inside the field's range */
            if(c_type(v) == C_SYM && (r == XF_UNIT || r == XF_ANGLE || r == XF_PROB))
                Y.sample[c_kind(v)] = r == XF_ANGLE ? 0.7 + 0.05 * i : 0.35 + 0.03 * i;
        }
        Y.kn[i] = NAN;
        if(text && text[i]) Y.exact = true;
        else if(!isnan(known[i])) {
            double d = known[i];
            Y.kn[i] = d;
            if((r != XF_ANY && d < 0) || (r == XF_ANGLE && d > 90) || (r == XF_GT0 && d == 0) || (r == XF_UNIT && d > 1)
               || (r == XF_ANG180 && (d == 0 || d >= 180)) || (r == XF_RAD && (d == 0 || d > 2 * M_PI))
               || (r == XF_PROB && !(d > 0 && d < 1)) || (r == XF_DIR && d > 180)) { *n = i; return XF_RANGE; }
            v = r == XF_PROB ? c_flt(prob_to_z(d)) : exact_of(d);
            if(r == XF_ANGLE || r == XF_ANG180 || r == XF_DIR) v = c_mul(v, c_div(c_sym(S_PI), c_int(180)));
        }
        else any = true;
        Y.v[i] = v;
        if(v) Y.given |= 1u << i;
    }
    Y.ne = 0;
    for(int k = 0; k < F->ne; k++) {
        char t[240];
        char const *s = F->eq[k];
        if(s[0] == '!') {                       /* UX5: used only when field s[1] is not a known 0 */
            int f = field_of(F, s[1]);
            s += 2;
            if(f >= 0 && !(text && text[f]) && known[f] == 0) continue;
        }
        if(s[0] == '=') {                       /* NOV0FIX2: used only when field s[1] was given */
            int f = field_of(F, s[1]);
            s += 2;
            if(f >= 0 && !(text && text[f]) && isnan(known[f])) continue;
        }
        if(s[0] == '~') continue;               /* Working uses the equations a student writes */
        int e = Y.ne++;
        Y.src[e] = (uint8_t)k;
        if(s[0] == '+') Y.plus |= 1u << e;
        sym_text_of(s + (s[0] == '+'), t, sizeof t);
        cx q = no_pull_angle(F, known, text, cas_parse(t));
        if(!q) return XF_MEMORY;
        for(int i = 0; i < F->nf; i++) q = cas_subst(q, F->f[i].sym - 'A', c_sym(S_F0 + i));
        Y.eq[e] = q;
        Y.uses[e] = 0;
        for(int i = 0; i < F->nf; i++) if(!c_free_of(q, S_F0 + i)) Y.uses[e] |= 1u << i;
    }
    if(cas_error) return XF_MEMORY;
    if(p >= 0) {
        int r = F->f[p].range;
        if(Y.v[p] || r == XF_PROB) return XF_NOT_ENOUGH;
        rev_p = p;
        Y.v[p] = c_sym(S_F0 + p);
        /* (no value a question would have as its answer) */
        Y.sample[S_F0 + p] = r == XF_UNIT ? 0.41371 : r == XF_ANY || r == XF_GE0 || r == XF_GT0 ? 1.73193 : 0.61737;
    }
    sym_last = -1;
    sym_search(0);
    rev_p = -1;
    for(int k = 0; k < Y.n; k++)
        for(int i = 0; i < F->nf; i++) {
            cx v = out[k][i];
            if(!v) continue;                /* left unknown (partial) */
            int r = F->f[i].range;
            if(is_angle(i) && c_type(v) == C_FLT) v = c_flt(c_float(v) * 180 / M_PI);
            else if((r == XF_ANGLE || r == XF_ANG180 || r == XF_DIR) && !xf_has_letters(v)) v = cas_simplify(c_mul(v, c_div(c_int(180), c_sym(S_PI))));
            if(r == XF_PROB && !xf_has_letters(v)) v = c_flt(z_to_prob(cas_eval(v, NULL)));
            if(!xf_has_letters(v) && (F->f == ap_f || F->f == gp_f) && !c_has_float(v)) v = best_form(v);    /* NOV2FIX1: r = -√2/2, not √2/(-2+√2)-1/(-2+√2) */
            out[k][i] = xf_has_letters(v) ? tidy(v) : v;
        }
    if(cas_error == CAS_MEMORY) return XF_MEMORY;
    if(!any) return Y.n ? XF_NOTHING : XF_NO_SOLUTION;
    if(Y.n) { *n = Y.n; return XF_OK; }
    return Y.stalled ? XF_NOT_ENOUGH : XF_NO_SOLUTION;
}

/* PG09: any field can be the unknown. The number search; where it stalls,
   the exact search (which can carry an unknown as a letter), its results as
   numbers; then, with xf_partial, whatever could be found */
int xf_solve_any(int form, double const *known, double sol[XF_SOLS][XF_MAXF], int *n)
{
    xf_form_t const *F = &xf_forms[form];
    bool part = xf_partial;
    xf_partial = false;
    int rc = xf_solve(form, known, sol, n);
    if(rc == XF_NOT_ENOUGH && form != XF_NORMAL1 && form != XF_NORMAL2) {
        uint16_t (*out)[XF_MAXF] = malloc(XF_SOLS * sizeof *out);
        int m = 0, w = cas_work_n();
        if(out && xf_solve_sym(form, known, NULL, out, &m) == XF_OK) {
            for(int k = 0; k < m; k++)
                for(int i = 0; i < F->nf; i++) {
                    sol[k][i] = out[k][i] ? cas_eval(out[k][i], NULL) : NAN;
                    if(!isfinite(sol[k][i])) m = 0;
                }
            if(m) { *n = m; rc = XF_OK; }
        }
        cas_work_trim(w);
        free(out);
    }
    xf_partial = part;
    if(rc == XF_NOT_ENOUGH && part) rc = xf_solve(form, known, sol, n);
    return rc;
}

/* The search; when it stalls, again with each unknown in turn carried as a
   letter (e first): v1 and v2 in terms of e, then the energy equation in e */
int xf_solve_sym(int form, double const *known_, char const *const *text_, uint16_t out[XF_SOLS][XF_MAXF], int *n)
{
    double known[XF_MAXF];              /* NOV2FIX1: an input row (XF_IN) is a known 0 here */
    char const *txt_[XF_MAXF];
    for(int i = 0; i < xf_forms[form].nf; i++) {
        bool in = xf_forms[form].f[i].range == XF_IN;
        known[i] = in ? 0 : known_[i];
        txt_[i] = in || !text_ ? NULL : text_[i];
    }
    char const *const *text = text_ ? txt_ : NULL;
    bool part = xf_partial;
    int w0 = cas_work_n();
    xf_partial = false;
    int rc = sym_run(form, known, text, out, n, -1);
    for(int pass = 0; pass < 2; pass++)
        for(int p = 0; p < xf_forms[form].nf && rc == XF_NOT_ENOUGH; p++) {
            if((xf_forms[form].f[p].range == XF_UNIT) != (pass == 0)) continue;
            cas_work_trim(w0);
            if(sym_run(form, known, text, out, n, p) == XF_OK) rc = XF_OK;
        }
    xf_partial = part;
    /* with xf_partial: what could be found, the carried letter fixed if it can be */
    for(int p = 0; p < xf_forms[form].nf && rc == XF_NOT_ENOUGH && part; p++) {
        cas_work_trim(w0);
        if(sym_run(form, known, text, out, n, p) == XF_OK) rc = XF_OK;
    }
    if(rc == XF_NOT_ENOUGH) {
        cas_work_trim(w0);
        rc = sym_run(form, known, text, out, n, -1);
    }
    return rc;
}

//--- Screens ----------------------------------------------------------------------------
/* NOV2FIX1: a number in Q(√k) read back as p + q√k: its value d and its conjugate's d' (√k made -√k)
   give p = (d+d')/2, q = (d-d')/(2√k), each a fraction with a small bottom */
static int64_t surd_k(cx a)
{
    int64_t p, q, k = 0;
    if(c_type(a) == C_POW && c_type(c_arg(a, 0)) == C_NUM && c_rational(c_arg(a, 1), &p, &q) && p == 1 && q == 2
       && c_rational(c_arg(a, 0), &p, &q) && q == 1 && p > 1) return p;
    if(c_type(a) == C_FLT) return -1;
    if(c_type(a) == C_SYM || c_type(a) == C_FN) return -1;
    for(int i = 0; i < c_n(a); i++) {
        int64_t s = surd_k(c_arg(a, i));
        if(s < 0 || (s && k && s != k)) return -1;
        if(s) k = s;
    }
    return k;
}
static cx conj_k(cx a, int64_t k)
{
    int64_t p, q;
    if(c_type(a) == C_POW && c_type(c_arg(a, 0)) == C_NUM && c_rational(c_arg(a, 1), &p, &q) && p == 1 && q == 2
       && c_rational(c_arg(a, 0), &p, &q) && q == 1 && p == k) return c_neg(a);
    if(c_type(a) == C_ADD || c_type(a) == C_MUL) {
        cx r = conj_k(c_arg(a, 0), k);
        for(int i = 1; i < c_n(a); i++) r = c_type(a) == C_ADD ? c_add(r, conj_k(c_arg(a, i), k)) : c_mul(r, conj_k(c_arg(a, i), k));
        return r;
    }
    if(c_type(a) == C_POW) return c_pow(conj_k(c_arg(a, 0), k), c_arg(a, 1));
    return a;
}
static bool small_frac(double x, int64_t *p, int64_t *q)
{
    for(int64_t d = 1; d <= 1000; d++) {
        double n = floor(x * d + 0.5);
        if(fabs(x * d - n) < 1e-9 * d && fabs(n) < 1e12) { *p = (int64_t)n; *q = d; return true; }
    }
    return false;
}
static cx surd_form(cx v)
{
    int64_t k = surd_k(v);
    if(k <= 1) return 0;
    double d = cas_eval(v, NULL), e = cas_eval(conj_k(v, k), NULL);
    if(!isfinite(d) || !isfinite(e) || cas_error) { cas_error = 0; return 0; }
    int64_t ap, aq, bp, bq;
    if(!small_frac((d + e) / 2, &ap, &aq) || !small_frac((d - e) / (2 * sqrt((double)k)), &bp, &bq)) return 0;
    cx r = cas_simplify(c_add(c_rat(ap, aq), c_mul(c_rat(bp, bq), c_pow(c_int(k), c_rat(1, 2)))));
    if(!r || cas_error) { cas_error = 0; return 0; }
    return r;
}

/* NOV2FIX1: the shortest of the CAS's simplified forms of a number with surds: -√2/2 for 1-1/(2-√2) */
static cx best_form(cx v)
{
    cx s = cas_simplify(v);
    if(!s || cas_error) { cas_error = 0; return v; }
    cx c[5] = { s, cas_tidy_surd(s), 0, 0, 0 };
    if(cas_error) { cas_error = 0; c[1] = 0; }
    c[2] = cas_simplify(cas_rationalise(s));
    if(cas_error) { cas_error = 0; c[2] = 0; }
    if(c[2]) { c[3] = cas_tidy_surd(c[2]); if(cas_error) { cas_error = 0; c[3] = 0; } }
    c[4] = cas_simplify(cas_expand(c[2] ? c[2] : s));
    if(cas_error) { cas_error = 0; c[4] = 0; }
    cx best = s;
    char t[240];
    int bl = cas_text(s, t, sizeof t);
    if(!xf_has_letters(s)) {
        cx f = surd_form(s);
        if(f) { int l = cas_text(f, t, sizeof t); if(l < bl) { bl = l; best = f; } }
    }
    for(int i = 1; i < 5; i++) {
        if(!c[i] || c_has_float(c[i])) continue;
        int l = cas_text(c[i], t, sizeof t);
        if(l < bl) { bl = l; best = c[i]; }
    }
    return best;
}

#ifndef XF_HOST

#include "equation.h"
#include "eqapp.h"
#include "working.h"
#include <stdio.h>

extern bopti_image_t img_eq_execute;
bool keypad_type(cursor_t *c, int k);

#define VALUE_Y 48
#define WINDOW 144                      /* six 24-row lines */

static double val[XF_NFORMS][XF_MAXF];  /* kept while CG100+ runs */
static expr_t *sym_e[XF_NFORMS][XF_MAXF];  /* a field typed with letters (its value is then NAN) */
static expr_t **cs;                     /* the form's */
static expr_t *res_e[XF_SOLS][XF_MAXF];   /* a result in letters, drawn */
static expr_t *res_d[XF_SOLS][XF_MAXF];   /* UX5: the same with its numbers as decimals (FORMAT); NULL: no different */
static bool sym_result;
static bool res_dec;                    /* UX4: FORMAT: an exact result shown in decimals */
/* TOOLS > Assumptions: the model's standard assumptions and comments (PG04),
   one string per form, sentences split by '|' */
static char const *const notes[XF_NFORMS] = {
    "Acceleration is constant.|Modelled as a particle: its size is ignored.|It moves in a straight line.|No air resistance (when falling freely).",
    "No air resistance.|Modelled as a particle (no spin).|g is constant: 9.8 m/s\xe5\xc2 near the Earth.|The ground is horizontal.|Air resistance would make the range and the greatest height smaller.",
    "Modelled as a particle.|Friction is limiting (F=\xe6\x4bR) while it slides or is about to.|If it does not slide, F\x10\xe6\x4bR.|\xe6\x4b is constant over the surface.|The force acts along the line of greatest slope.",
    "Modelled as a particle.|Friction is limiting (F=\xe6\x4bR) while it slides or is about to.|If it does not slide, F\x10\xe6\x4bR.|\xe6\x4b is constant over the surface.|The force acts along the line of greatest slope.",
    "The beam is uniform, so its weight acts at its midpoint.|The beam is rigid: it does not bend.|The loads are particles (point masses).|About to tip about a support: the reaction at the other support is 0.",
    "Momentum is conserved: no external impulse.|The spheres are smooth: the impulse acts along the line of centres.|Equal radii: a direct impact.|e<1: kinetic energy is lost (as heat and sound).|e=1: perfectly elastic, no kinetic energy lost.|e=0: they coalesce and move together.",
    "The resistance is constant.|Modelled as a particle.|Work done = force \xa9 distance moved in its direction.|No other forces do work.",
    "The resistance is constant (really it grows with speed).|Maximum speed when a=0: driving force = resistance.|P=Fv with F the driving force.",
    "The speed is constant.|The acceleration is towards the centre.|Modelled as a particle.|The string is light and inextensible.",
    "The string is light.|It obeys Hooke's law: not stretched past its elastic limit.|A string is slack when x<0: no tension.|A spring can also be compressed.",
    "Acceleration is proportional to the displacement and towards the centre.|Greatest speed at the centre, 0 at the ends.|No resistance (else the amplitude dies away).",
    "The data are continuous, symmetrical and bell-shaped.|About 68% lie within \xe6\x4b\xb1\xe6\x51, 95% within \xe6\x4b\xb1" "2\xe6\x51.|z=(x-\xe6\x4b)/\xe6\x51.",
    "The data are continuous, symmetrical and bell-shaped.|Two statements give two equations in \xe6\x4b and \xe6\x51.|z=(x-\xe6\x4b)/\xe6\x51.",
    "l=a+(n-1)d.|S=n(2a+(n-1)d)/2=n(a+l)/2.|n must be a whole number: round up for \"least n\".",
    "Term n=ar^(n-1).|Sum n=a(1-r^n)/(1-r).|S\x7f\x53=a/(1-r) only when |r|<1 (convergent).|n must be a whole number: round up for \"least n\".",
    "Sine rule: a/sin A=b/sin B=c/sin C.|Cosine rule: a\xe5\xc2=b\xe5\xc2+c\xe5\xc2-2bc cos A.|Area=(1/2)ab sin C.|Given two sides and a non-included angle there may be two triangles.",
    "\xe6\x47 is in radians.|Arc=r\xe6\x47, sector=(1/2)r\xe5\xc2\xe6\x47.|Segment=(1/2)r\xe5\xc2(\xe6\x47-sin \xe6\x47).",
    "The spheres are smooth: the impulse acts along the line of centres.|Angles are measured from the line of centres, in the direction from A to B (0 to 180).|w\xe5\xd1, w\xe5\xd2 are the velocities along the line of centres after.|Velocities perpendicular to the line of centres do not change.|Along it: momentum is conserved and Newton's law of restitution holds.|A sphere at rest after: w=0 (it has no direction then).",
    "The wall and the sphere are smooth: the impulse is perpendicular to the wall.|ux is the velocity along the wall: it does not change.|uy is the velocity into the wall: it comes back as e\xa9uy.|The angles are between the path and the wall.|Turn is the angle the direction of motion turns through.|Loss % is of the kinetic energy before.",
    "Work-energy: change in KE + change in PE = work done by P - work against friction and R.|d is measured along the slope: h=d sin \xe6\x47.|Friction is F=\xe6\x4bmg cos \xe6\x47 while it slides.|P acts along the slope in the direction of motion (P=0: no force pulls it).|R is a constant resistance.",
    "Work-energy: change in KE + change in PE = work done by P - work against friction and R.|d is measured along the slope: h=d sin \xe6\x47.|Friction is F=\xe6\x4bmg cos \xe6\x47 while it slides.|P acts along the slope in the direction of motion (P=0: no force pulls it).|R is a constant resistance.",
    "u is the speed at the lowest point; \xe6\x47 is measured from the downward vertical.|Energy is conserved: no air resistance.|T is the tension (or the reaction inside a smooth bowl).|A string goes slack when T=0.|Complete circles on a string: T\x12" "0 at the top, so u\xe5\xc2\x12" "5gr (u min).|On a rod: v\x12" "0 at the top, so u\xe5\xc2\x12" "4gr.",
    "u is the speed at the top; \xe6\x47 is measured from the upward vertical.|Energy is conserved: the surface is smooth.|R is the reaction of the surface.|It leaves the surface when R=0.",
    "Each part is a particle at its own centre of mass.|A uniform lamina: use areas for the masses.|A part cut out has a negative mass.|Moments about each axis: total mass \xa9 \xc2 = the sum of each mass \xa9 its x.",
};

static expr_t **work_rows;              /* Working of the last letters solve (FORMAT) */
static int work_n;
static expr_t *work_q;
void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
extern char working_title[48];                                          /* calc.c: the viewer's title row */
static int res_first;                   /* the result tab scrolled: first shown */
static bool res_more;                   /* a result is below the window */
static uint32_t filled;                  /* bit k: val[k] has its defaults */

static xf_form_t const *form;
static double *cv;                      /* its values */
static int line, off;                   /* the form: line lit, scroll */

static double sols[XF_SOLS][XF_MAXF];
static double asked[XF_MAXF];           /* the values it was solved from */
static int nsols, sol_at;

/* G1: bit i: probability row i says P(X>x) ("greater than", picked with OK on the row). The solver
   always works with P(X<x): such a value goes in as 1-p and its result comes out as 1-p */
static uint16_t gt[XF_NFORMS];
static bool is_gt(int i) { return form->f[i].range == XF_PROB && (gt[form - xf_forms] >> i & 1); }

/* field i's name as shown: a "greater than" row reads P(X>x) */
static char const *fname(int i)
{
    static char flip[XF_MAXF][16];
    char const *s = form->f[i].name;
    if(!is_gt(i) || strlen(s) >= sizeof flip[i]) return s;
    char *t = strcpy(flip[i], s), *lt = strchr(t, '<');
    if(lt) *lt = '>';
    return t;
}

/* "s=" at x; returns where the value goes */
/* NOV2FIX2: Arithmetic Series' optional top row "First terms=": the terms the question prints, commas between,
   letters allowed (2x+5, 5x+1, 6x+7). Equal differences give the letter; a and d are filled from the terms.
   Its lines lead the Working (and are the result when nothing else is asked). Row -1 of the form. */
static expr_t *ap_terms;
static expr_t **terms_rows;             /* its lines, drawn */
static int terms_n;
static bool terms_only;                 /* the result is the terms' lines alone */
static bool work_joined;
static int terms_count;                 /* how many terms were typed */
#define TOP_ROW (form->f == ap_f ? -1 : 0)

static void terms_free(void)
{
    for(int i = 0; i < terms_n; i++) m2_free(terms_rows[i]);
    free(terms_rows);
    terms_rows = NULL;
    terms_n = 0;
}

/* the line's top-level commas cut it into terms (at most max) */
static int split_terms(char *s, char **part, int max)
{
    int n = 0, depth = 0;
    part[n++] = s;
    for(; *s; s++) {
        if(*s == '(' || *s == '{' || *s == '[') depth++;
        else if(*s == ')' || *s == '}' || *s == ']') depth--;
        else if(*s == ',' && !depth) { *s = 0; if(n == max) return -1; part[n++] = s + 1; }
    }
    return n;
}

/* the terms' lines (cas_work); *a, *d the first term and the difference (NAN: none). NULL, or what is wrong */
static char const *terms_work(double *a, double *d)
{
    char buf[160], *p[6];
    m2_to_ascii(ap_terms, buf, sizeof buf);
    int m = split_terms(buf, p, 6);
    if(m < 0) return "Type up to 6 terms";
    terms_count = m;
    cx t[6], v[6];
    for(int k = 0; k < m; k++) {
        if(!*p[k]) return "Check the terms";
        t[k] = cas_parse(p[k]);
        if(!t[k] || cas_error) return "Check the terms";
    }
    cx all = c_sum(t, m);
    int sym = xf_has_letters(all) ? cas_main_symbol(all) : -1;
    if(m == 1) {                        /* one number: the first term a (nov0's keys: -7 here, then d) */
        if(sym >= 0) return "With a letter, type\n3 terms";
        *a = cas_eval(t[0], NULL);
        return isfinite(*a) ? NULL : "Check the terms";
    }
    if(sym >= 0) {
        if(m < 3) return "With a letter, type\n3 terms";
        cas_work_text("", "\x06" "1-(\x06" "0)=\x06" "2-(\x06" "1)", t, 3);
        cx L = cas_expand(c_sub(t[1], t[0])), R = cas_expand(c_sub(t[2], t[1]));
        cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ L, R }, 2);
        if(c_is(cas_expand(c_sub(L, R)), 0)) { cas_work_text("", "Equal for every value", NULL, 0); return "Equal differences\nfor every value"; }
        cx s = cas_solve(c_rel(R_EQ, L, R), sym);
        int ns = !s || cas_error ? 0 : c_type(s) == C_LIST ? c_n(s) : 1;
        if(!ns) { cas_work_text("", "No value makes them equal", NULL, 0); return "No value makes\nthe differences equal"; }
        if(ns > 1) {
            cx r[4];
            for(int k = 0; k < ns && k < 4; k++) r[k] = c_rel(R_EQ, c_sym(sym), c_arg(s, k));
            cas_work_text("", ns == 2 ? "\x06" "0 or \x06" "1" : "\x06" "0, \x06" "1, \x06" "2", r, ns < 3 ? ns : 3);
            return "More than one value:\nsee TOOLS > Show Working";
        }
        if(c_type(s) == C_LIST) s = c_arg(s, 0);
        cx r = c_rel(R_EQ, c_sym(sym), s);
        cas_work_text("", "\x06" "0 (the only solution)", &r, 1);
        for(int k = 0; k < m; k++) v[k] = cas_simplify(cas_subst(t[k], sym, s));
        char txt[64];
        int len = snprintf(txt, sizeof txt, "Terms: ");
        for(int k = 0; k < m; k++) len += snprintf(txt + len, sizeof txt - len, k ? ", \x06%c" : "\x06%c", '0' + k);
        cas_work_text("", txt, v, m);
    }
    else for(int k = 0; k < m; k++) v[k] = t[k];
    cx A = v[0], D = cas_simplify(c_sub(v[1], v[0]));
    for(int k = 2; k < m; k++)
        if(c_cmp(cas_simplify(c_sub(v[k], v[k - 1])), D)) {
            cas_work_text("", "\x06" "0-\x06" "1 is not \x06" "2-\x06" "3", (cx[]){ v[k], v[k - 1], v[1], v[0] }, 4);
            return "Not arithmetic: the\ndifferences are not equal";
        }
    if(sym < 0) cas_work_text("", "d=\x06" "0-\x06" "1=\x06" "2", (cx[]){ v[1], v[0], D }, 3);
    cas_work_text("", "a=\x06" "0, d=\x06" "1", (cx[]){ A, D }, 2);
    *a = cas_eval(A, NULL);
    *d = cas_eval(D, NULL);
    if(!isfinite(*a) || !isfinite(*d)) { *a = *d = NAN; return "Check the terms"; }
    return NULL;
}

/* the terms' lines made rows (terms_rows); a and d filled. NULL, or what is wrong */
static char const *terms_run(void)
{
    terms_free();
    if(!ap_terms || m2_empty(ap_terms) || !cas_init(0, 0, 0)) return NULL;
    cas_reset();
    cas_work_reset();
    double a = NAN, d = NAN;
    terms_count = 0;
    char const *why = terms_work(&a, &d);
    cas_show_lower = true;
    cas_render_work();
    cas_show_lower = false;
    terms_rows = cas_work_rows;
    terms_n = cas_work_nrows;
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    cas_work_reset();
    if(why) return why;
    for(int i = AP_A; i <= AP_D; i++) {
        double v = i == AP_D ? d : a;
        if(!isfinite(v)) continue;
        if(cs[i]) m2_free(cs[i]);
        cs[i] = NULL;
        cv[i] = v;
    }
    return NULL;
}

/* NOV4FIX3: the Σ term's counter (n, r or k: n first, as Geometric's), for the "from" and "to" rows' names */
static bool ap_has_char(expr_t const *e, uint16_t c)
{
    if(!e) return false;
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind == IT_CHAR && it->code == c) return true;
        if(ap_has_char(it->a, c) || ap_has_char(it->b, c) || ap_has_char(it->c, c) || ap_has_char(it->d, c)) return true;
    }
    return false;
}
static void ap_ctr_name(void)
{
    expr_t const *t = cs[AP_T];
    char c = ap_has_char(t, 'N') || ap_has_char(t, 'n') ? 'n' : ap_has_char(t, 'R') || ap_has_char(t, 'r') ? 'r' : ap_has_char(t, 'K') ? 'k' : 'r';
    ap_from[0] = ap_to[0] = c;
}

/* NOV2FIX2: n from a Sum that is no whole number: "S133=98553<100000<S134=100031, so N=133" (false: none) */
static double nw_val(int i);
static int sub_num(char *out, int size, int n)
{
    char dg[12];
    snprintf(dg, sizeof dg, "%d", n);
    int sl = 0;
    for(char const *p = dg; *p && sl < size - 3; p++) sl += snprintf(out + sl, size - sl, *p == '1' ? "\xe5\xd1" : "\xe7%c", *p);
    return sl;
}
static bool ap_n_line(char *t, int size)
{
    if(form->f != ap_f || !nsols || isnan(asked[AP_S]) || !isnan(asked[AP_N])) return false;
    double a = nw_val(AP_A), d = nw_val(AP_D), S = asked[AP_S], n = sols[sol_at][AP_N];
    if(!isfinite(a) || !isfinite(d) || !isfinite(n) || n < 1 || n > 1e9 || fabs(n - round(n)) < 1e-9) return false;
    int k = (int)floor(n);
    double s0 = k / 2.0 * (2 * a + (k - 1) * d), s1 = (k + 1) / 2.0 * (2 * a + k * d);
    bool up = s0 < S && S < s1, down = s0 > S && S > s1;
    if(!up && !down) return false;
    char v0[32], v1[32], vs[32];
    ev_num_text(s0, 10, '\x87', v0, sizeof v0);
    ev_num_text(s1, 10, '\x87', v1, sizeof v1);
    ev_num_text(S, 10, '\x87', vs, sizeof vs);
    char const *rel = up ? "<" : ">";
    int len = snprintf(t, size, "S");
    len += sub_num(t + len, size - len, k);
    len += snprintf(t + len, size - len, "=%s%s%s%sS", v0, rel, vs, rel);
    len += sub_num(t + len, size - len, k + 1);
    snprintf(t + len, size - len, "=%s, so N=%d", v1, k);
    return true;
}

static int put_name(int x, int y, uint16_t fg, int i)
{
    if(i < 0) return eq_put(x, y, OSF_MATH, fg, "First terms=");
    /* a narrow subscript (wherever it is in the name) takes 6 px less */
    char const *name = form->f == ap_f ? ap_l[i] : form->f == gp_f ? gp_l[i] : fname(i);     /* NOV0FIX2; G1: P(X>x) */
    char part[24];
    while(*name) {
        char const *s1 = strstr(name, "\xe5\xd1"), *s2 = strstr(name, "\xe5\xd2"), *s3 = strstr(name, "\xe5\xd3");
        char const *s = s1 && (!s2 || s1 < s2) ? s1 : s2;
        if(s3 && (!s || s3 < s)) s = s3;
        size_t n = s ? (size_t)(s - name) + 2 : strlen(name);
        if(n >= sizeof part) n = sizeof part - 1;
        memcpy(part, name, n);
        part[n] = 0;
        x = eq_put(x, y, OSF_MATH, fg, part);
        if(s) x -= 6;
        name += n;
    }
    return eq_put(x, y, OSF_MATH, fg, "=");
}

/* Field i's value v at x, in Norm1 with the OS's exponent (as the Solver
   writes its numbers), then its unit, unless the number reaches that far */
static void put_number(int x, int y, uint16_t fg, int i, double v)
{
    char t[64];
    expr_t *e = m2_new(NULL, 0, false);
    ev_show(eq_number(v), 2, e);
    m2_to_linear(e, t, sizeof t);
    m2_free(e);
    int end = eq_put(x, y, OSF_MATH, fg, t);
    char const *u = form->f[i].unit;
    int at = at_right(358) - os_text_width(OSF_MENU, u);
    if(end + 3 <= at) eq_put(at, y + 3, OSF_MENU, fg, u);
}

static void put_unit(int y, uint16_t fg, int i)
{
    char const *u = form->f[i].unit;
    eq_put(at_right(358) - os_text_width(OSF_MENU, u), y + 3, OSF_MENU, fg, u);
}

/* PERF2: the height of a row being typed in: 24, or as tall as a fraction (or another tall
   template) typed in it needs, so that the rows under it move down instead of being drawn over */
static int edit_h(expr_t const *e)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    return up > 6 || down > 24 ? up + (down > 24 ? down : 24) + 2 : 24;     /* (a power's few rows above fit, as before) */
}

/* The line being typed, in its row (top, rh: edit_h): it scrolls sideways to keep the cursor
   in view and draws nothing outside the row (PERF2: it was drawn on a white patch over the
   rows above and below, and ran off the right edge) */
static void draw_typed(expr_t const *e, cursor_t const *c, int x, int top, int rh)
{
    int w, up, down;
    m2_measure(e, &w, &up, &down);
    field_line(e, c, x, at_right(377), rh > 24 ? top + 1 + up : top, rh > 24 ? top : top - up, top + rh - 1);
}

static void pencil_at(int y)
{
    static uint16_t const rows[15] = { 0x0018, 0x003c, 0x001e, 0x00ce, 0x01e4, 0x03f0, 0x07f0,
        0x0fe0, 0x1fc0, 0x3f80, 0x7f00, 0xfe00, 0xfc00, 0xf800, 0xf000 };
    for(int j = 0; j < 15; j++)
        for(int i = 0; i < 15; i++)
            if((rows[j] >> (15 - i)) & 1) eq_bar(at_right(362 + i), y + 4 + j, at_right(362 + i), y + 4 + j, OS_WHITE);
}

/* UX4: a function (sin, ln, ...) anywhere in a: its value is a decimal */
static bool any_fn(cx a)
{
    if(c_type(a) == C_FN) return true;
    for(int i = 0; i < c_n(a); i++) if(any_fn(c_arg(a, i))) return true;
    return false;
}

/* UX4: a typed value on one line: its fractions as a/b (a root or a power stays as it is) */
static expr_t *flat_copy(expr_t const *e)
{
    expr_t *o = m2_new(NULL, 0, false);
    if(!o) return NULL;
    cursor_t c = { o, 0 };
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind == IT_FRAC && it->a && it->b) {
            bool bn = it->a->n > 1, bd = it->b->n > 1;
            if(bn) m2_insert_char(&c, '(');
            m2_insert_expr(&c, it->a);
            if(bn) m2_insert_char(&c, ')');
            m2_insert_char(&c, '/');
            if(bd) m2_insert_char(&c, '(');
            m2_insert_expr(&c, it->b);
            if(bd) m2_insert_char(&c, ')');
            continue;
        }
        expr_t one = *e;
        one.it = (item_t *)it; one.n = 1; one.cap = 1;
        m2_insert_expr(&c, &one);
    }
    return o;
}

/* edit != NULL: the lit line is being typed */
/* NOV2FIX1: the width of a number as put_number writes it */
static int number_w(double v)
{
    char t[64];
    expr_t *e = m2_new(NULL, 0, false);
    ev_show(eq_number(v), 2, e);
    m2_to_linear(e, t, sizeof t);
    m2_free(e);
    return os_text_width(OSF_MATH, t);
}

/* NOV2FIX1: the name in the small font (a long name with a value that would not fit after it) */
static int put_name_small(int x, int y, uint16_t fg, int i)
{
    char const *name = form->f == ap_f ? ap_l[i] : gp_l[i];
    x = eq_put(x, y + 3, OSF_MENU, fg, name);
    return eq_put(x, y + 3, OSF_MENU, fg, "=") + 2;
}
static int name_w(int i)
{
    char const *name = form->f == ap_f ? ap_l[i] : form->f == gp_f ? gp_l[i] : form->f[i].name;
    return os_text_width(OSF_MATH, name) + os_text_width(OSF_MATH, "=");
}

static void draw_form_with(expr_t const *edit, cursor_t const *cur_)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, form->title);
    if(form->f == ap_f) ap_ctr_name();          /* NOV4FIX3 */
    int top = TOP_ROW;                          /* NOV2FIX2: -1: the "First terms=" row first */
    int total = (form->nf + 1 - top) * 24;
    int edit_x = 0, edit_y = 0, extra = edit ? edit_h(edit) - 24 : 0;   /* PERF2: the typed row grows */
    /* the lit line and the one below it stay in view, as in the Solver */
    if((line - top) * 24 < off) off = (line - top) * 24;
    int next = (line < form->nf ? line + 2 : line + 1) * 24 - top * 24 + extra;
    if(next - off > WINDOW) off = next - WINDOW;
    for(int i = top; i <= form->nf; i++) {
        int y = VALUE_Y + 24 * (i - top) - off + (i > line ? extra : 0), h = i == line ? 24 + extra : 24;
        if(y < VALUE_Y || y + h > VALUE_Y + WINDOW) continue;
        if(i == line) y += extra / 2;               /* (its name in the middle of the row) */
        bool lit = i == line && !edit;
        if(i == form->nf) {
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, lit ? 24 : 0, 90, 24, DIMAGE_NONE);
            continue;
        }
        uint16_t fg = lit ? OS_WHITE : OS_BLACK;
        if(lit) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
        int vw = 0;                     /* NOV2FIX1: a series value too wide after its name: the name small */
        if((form->f == ap_f || form->f == gp_f) && !(edit && i == line)) {
            if(cs[i]) {
                int up, down;
                m2_measure(cs[i], &vw, &up, &down);
                if(up > 6 || down > 24) { expr_t *sm = flat_copy(cs[i]); if(sm) { m2_measure(sm, &vw, &up, &down); m2_free(sm); } }
            }
            else if(!isnan(cv[i])) vw = number_w(cv[i]);
        }
        int x = vw && 18 + name_w(i) + vw > at_right(358) ? put_name_small(18, y, fg, i) : put_name(18, y, fg, i);
        if(edit && i == line) { edit_x = x; edit_y = y; continue; }   /* last */
        expr_t *typed = i < 0 ? ap_terms : cs[i];
        if(i < 0 && !typed) { if(lit) pencil_at(y); continue; }
        if(typed) {
            int w, up, down;
            m2_measure(typed, &w, &up, &down);
            m2_clip_x(x, at_right(358));
            expr_t *sm = NULL;
            if(up > 6 || down > 24) {           /* UX4: taller than the row (a typed fraction): on one line, a/b */
                sm = flat_copy(typed);
                if(sm) m2_measure(sm, &w, &up, &down);
            }
            m2_draw_color(sm ? sm : typed, x, y, fg);
            if(sm) m2_free(sm);
            m2_clip_x(-1000, 1000);
        }
        else if(isnan(cv[i])) { eq_put(x, y, OSF_MATH, fg, "?"); put_unit(y, fg, i); }
        else put_number(x, y, fg, i, cv[i]);
        if(lit) pencil_at(y);
    }
    if(edit && edit_y) draw_typed(edit, cur_, edit_x, edit_y - extra / 2, 24 + extra);
    /* G1: a probability row lit: how to say the other way, in the question's words (DEL works as on any row) */
    if(!edit && line >= 0 && line < form->nf && form->f[line].range == XF_PROB) {
        /* "exceeds": AQA's word for this side ("the lifetime exceeded by 90%", Nov20 Q17(b)). It runs past
           the mode words, so the box grows to fit (the status bar is black there) */
        char const *h = is_gt(line) ? "[OK]: less than" : "[OK]: greater than, exceeds";
        int w = os_text_width(OSF_MENU, h);
        eq_bar(36, 1, 43 + w > 232 ? 43 + w : 232, 22, OS_WHITE);
        eq_put(40, 3, OSF_MENU, OS_BLACK, h);
    }
    /* UX5: a filled field lit: the status bar row says how to make it the unknown */
    else if(!edit && line >= 0 && line < form->nf && (cs[line] || !isnan(cv[line]))) {
        eq_bar(36, 1, 232, 22, OS_WHITE);
        eq_put(40, 3, OSF_MENU, OS_BLACK, "[DEL]: make unknown");
    }
    if(total > WINDOW) {                /* the Solver's scroll bar */
        int track = at_bottom(192) - VALUE_Y;
        int y0 = VALUE_Y + track * off / total, y1 = y0 + track * WINDOW / total - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
    eq_tab_bar(TB_SETUP);
}

static void draw_form(void) { draw_form_with(NULL, NULL); }

/* The unknowns that were asked for: four at most (a form has no more
   equations of its own), so they always fit */
/* NOV2FIX2: the grey row Calculate's answers have, under the results (on the title row when they fill the window) */
static bool can_work(void);
static void work_hint(int y)
{
    if(!can_work()) return;
    int w = os_text_width(OSF_MENU, "TOOLS: Working");
    int hy = y + 19 <= VALUE_Y + WINDOW ? y : 24;
    os_text(FR_X + at_right(377) - w, FR_Y + hy, OSF_MENU, 0x7bef, "TOOLS: Working");
}

/* NOV2FIX2: a Working row under the results, small and wrapped as the Solver's extra lines (never cut off); the next y */
static int small_row(expr_t const *row, int top)
{
    expr_t *s = m2_copy(row, NULL, 0);
    if(!s) return top;
    m2_set_small(s);
    wvline_t L[6];
    int n = wv_wrap(s, L, 0, 6, 360);
    for(int j = 0; j < n; j++) {
        int h = wv_line_h(&L[j]);
        if(top + h > VALUE_Y + WINDOW) { top = VALUE_Y + WINDOW; break; }
        wv_draw_at(&L[j], 0, top, OS_BLACK, VALUE_Y, VALUE_Y + WINDOW);
        top += h;
    }
    m2_free(s);
    return top;
}

static bool letter_res;
static int letter_ans;
static int letter_mid;                  /* NOV4FIX3: where the answer's own method starts (lines before it: an earlier part's) */
static void draw_letter_rows(void);
static bool ap_m_only;
static void draw_result(void)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, form->title);
    if(letter_res) { draw_letter_rows(); eq_tab_bar(TB_SOLVED); return; }
    bool series = form->f == ap_f || form->f == gp_f;   /* NOV2FIX1: a value too wide for its row goes under its name */
    int top = VALUE_Y;
    if(nsols > 1) {
        char s[24];
        snprintf(s, sizeof s, "Solution %d / %d", sol_at + 1, nsols);
        eq_put(0, top, OSF_MATH, EQ_BLUE, s);
        eq_put(at_right(340), top + 3, OSF_MENU, EQ_BLUE, "\xe6\x90");
        eq_put(at_right(362), top + 3, OSF_MENU, EQ_BLUE, "\xe6\x91");
        top += 24;
    }
    int shown = 0, count = 0;
    res_more = false;
    if(terms_only) {                    /* NOV2FIX2: the terms' lines are the result */
        for(int k = 0; k < terms_n; k++) top = small_row(terms_rows[k], top);
        work_hint(top);
        eq_tab_bar(TB_SOLVED);
        return;
    }
    for(int i = 0; i < form->nf; i++) {
        if(!isnan(asked[i])) continue;
        if(count++ < res_first) continue;
        if(top >= VALUE_Y + WINDOW) { res_more = true; continue; }
        if(sym_result && res_e[sol_at][i] && !(res_dec && isfinite(sols[sol_at][i]))) {
            /* in letters: the name on the expression's main line */
            int w, up, down;
            expr_t *shown_e = res_dec && res_d[sol_at][i] ? res_d[sol_at][i] : res_e[sol_at][i];
            m2_measure(shown_e, &w, &up, &down);
            if(shown && top + up + (down > 24 ? down : 24) > VALUE_Y + WINDOW) { res_more = true; top = VALUE_Y + WINDOW; continue; }
            shown++;
            int x = put_name(36, top + up, OS_BLACK, i);
            if(series && x + w > at_right(377)) {
                top += up + 24;
                if(top + up + (down > 24 ? down : 24) > VALUE_Y + WINDOW + 24) { res_more = true; top = VALUE_Y + WINDOW; continue; }
                x = w > at_right(377) - 18 ? 0 : at_right(377) - w;
            }
            m2_clip_x(x, at_right(377));
            m2_draw(shown_e, x, top + up, NULL);
            m2_clip_x(-1000, 1000);
            top += up + (down > 24 ? down : 24);
            continue;
        }
        if(isnan(sols[sol_at][i])) eq_put(put_name(36, top, OS_BLACK, i), top, OSF_MATH, OS_BLACK, "?");
        else {
            int x = put_name(36, top, OS_BLACK, i);
            int vw = number_w(sols[sol_at][i]);
            if(series && x + vw > at_right(377)) {
                top += 24;
                x = at_right(377) - vw;
            }
            put_number(x, top, OS_BLACK, i, sols[sol_at][i]);
        }
        top += 24;
        shown++;
    }
    /* NOV0FIX2: the line a student writes for the sum, under the results: S=n/2(a+l)=300/2(-7+32)=3750 */
    if(form->f == ap_f && !ap_m_only && !isnan(asked[AP_A]) && !isnan(asked[AP_N]) && !isnan(asked[AP_U]) && isnan(asked[AP_S]) && isfinite(sols[sol_at][AP_S])
       && top < VALUE_Y + WINDOW) {
        char t[80];
        snprintf(t, sizeof t, "S=n/2(a+l)=%.10g/2(%.10g%s%.10g)=%.10g", asked[AP_N], asked[AP_A], asked[AP_U] < 0 ? "" : "+", asked[AP_U], sols[sol_at][AP_S]);
        if(os_text_width(OSF_MATH, t) > 384) {      /* NOV2FIX1: wrapped at its last "=" */
            char *e = strrchr(t, '=');
            eq_put(18, top + 24, OSF_MATH, EQ_BLUE, e);
            *e = 0;
        }
        eq_put(0, top, OSF_MATH, EQ_BLUE, t);
        top += 24;
    }
    char nl[96];
    if(top < VALUE_Y + WINDOW && ap_n_line(nl, sizeof nl)) {        /* NOV2FIX2 */
        expr_t *r = m2_new(NULL, 0, false);
        cursor_t c = { r, 0 };
        m2_insert_string(&c, nl);
        top = small_row(r, top);
        m2_free(r);
    }
    if(res_first || res_more) {             /* the Solver's scroll bar, by results */
        int track = at_bottom(192) - VALUE_Y;
        int y0 = VALUE_Y + track * res_first / count, y1 = VALUE_Y + track * (res_first + shown) / count - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
    work_hint(top);
    eq_tab_bar(TB_SOLVED);
}


/* NOV2FIX1: the letter's lines as the result: the answer (smallest positive) first, then the method */
static void draw_letter_rows(void)
{
    int order[64], n = 0;
    int ans = letter_ans < work_n ? letter_ans : -1;
    int mid = ans >= 0 && letter_mid > 0 && letter_mid <= ans ? letter_mid : 0;
    if(ans >= 0) for(int i = ans; i < work_n && n < 64; i++) order[n++] = i;
    for(int i = mid; i < (ans >= 0 ? ans : work_n) && n < 64; i++) order[n++] = i;     /* NOV4FIX3: the answer's method, */
    for(int i = 0; i < mid && n < 64; i++) order[n++] = i;                              /* then the earlier part's lines */
    int top = VALUE_Y, shown = 0;
    res_more = false;
    for(int k = res_first; k < n; k++) {
        int w, up, down;
        m2_measure(work_rows[order[k]], &w, &up, &down);
        int h = up + (down > 24 ? down : 24);
        if(shown && top + h > VALUE_Y + WINDOW + 24) { res_more = true; break; }
        m2_clip_x(0, at_right(377));
        m2_draw_color(work_rows[order[k]], 6, top + up, ans >= 0 && order[k] >= ans ? EQ_BLUE : OS_BLACK);
        m2_clip_x(-1000, 1000);
        top += h;
        shown++;
    }
    if(res_first || res_more) {
        int track = at_bottom(192) - VALUE_Y;
        int y0 = VALUE_Y + track * res_first / n, y1 = VALUE_Y + track * (res_first + shown) / n - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
}

/* UX5: a number in it that is no whole number (a fraction, a root, pi): FORMAT has a decimal form to show */
static bool not_whole(cx a)
{
    int t = c_type(a);
    if(t == C_NUM) { int64_t p, q; return !c_rational(a, &p, &q) || q != 1; }
    if(t == C_FLT) return true;
    if(t == C_SYM) return c_kind(a) == S_PI || c_kind(a) == S_E;
    if(t == C_POW && c_n(a) == 2) { int64_t p, q; cx e = c_arg(a, 1); if(c_type(e) == C_NUM && c_rational(e, &p, &q) && q != 1) return true; }
    for(int i = 0; i < c_n(a); i++) if(not_whole(c_arg(a, i))) return true;
    return false;
}

/* True: solved, the result is to be shown */
static void free_results(void)
{
    for(int k = 0; k < XF_SOLS; k++)
        for(int i = 0; i < XF_MAXF; i++) {
            if(res_e[k][i]) m2_free(res_e[k][i]);
            if(res_d[k][i]) m2_free(res_d[k][i]);
            res_e[k][i] = res_d[k][i] = NULL;
        }
}

/* the sentences word-wrapped to the screen, shown in the Working viewer */
static void show_notes(void)
{
    char const *s = notes[form - xf_forms];
    expr_t *rows[40], *q = m2_new(NULL, 0, false);
    cursor_t qc = { q, 0 };
    m2_insert_string(&qc, form->title);
    int n = 0, num = 1;
    bool first = true;
    while(*s && n < 40) {
        char line[200];
        int len = 0, w, up, down;
        /* "1. " on a sentence's first row, the same indent after */
        len = snprintf(line, sizeof line, first ? "%d. " : "   ", num);
        expr_t *row = m2_new(NULL, 0, false);
        while(*s && *s != '|') {
            /* the next word, if it fits */
            char const *e = s;
            while(*e && *e != ' ' && *e != '|') e++;
            int wl = e - s + (*e == ' ');
            if(len + wl >= (int)sizeof line) break;
            memcpy(line + len, s, wl);
            line[len + wl] = 0;
            m2_clear(row);
            cursor_t c = { row, 0 };
            m2_insert_string(&c, line);
            m2_measure(row, &w, &up, &down);
            (void)w;                                 /* (UX4: the viewer carries a long sentence on itself) */
            len += wl;
            s += wl;
        }
        line[len] = 0;
        m2_clear(row);
        cursor_t c = { row, 0 };
        m2_insert_string(&c, line);
        rows[n++] = row;
        first = false;
        if(*s == '|') { s++; num++; first = true; }
        else if(len <= 3 && *s) s++;        /* a word wider than the screen */
    }
    snprintf(working_title, sizeof working_title, "Assumptions");     /* UX4: the viewer's title row */
    working_view(q, rows, n);
    for(int i = 0; i < n; i++) m2_free(rows[i]);
    m2_free(q);
}


//--- UX5: Input Descriptions ---------------------------------------------------------------

/* one plain line a field, in the form's order ('|' between fields): what it is, its unit, its direction */
#define G98 "9.8 unless the question gives another value"
#define WT "weight mg, when it is given instead of m"
static char const *const descs[XF_NFORMS] = {
    /* suvat */ "displacement from the start; take one direction as +|velocity at the start|velocity at the end|acceleration, constant; - if it slows down|time taken",
    /* proj */ "speed it is projected at|angle of projection above the horizontal|height it starts above the ground|" G98 "|time in the air, until it lands|range: horizontal distance to where it lands|greatest height above the ground|speed as it lands",
    /* forces up */ "angle of the slope; 0 on level ground|mass; or give Weight instead|" G98 "|coefficient of friction|pulling force, up the slope (forwards on level ground)|acceleration up the slope; - if down|normal reaction from the surface|friction, down the slope: it moves up the slope, or is about to|angle of P above the slope; 0: along the slope|" WT,
    /* forces down */ "angle of the slope; 0 on level ground|mass; or give Weight instead|" G98 "|coefficient of friction|pulling force, up the slope; - if it pulls down the slope|acceleration up the slope; - if down|normal reaction from the surface|friction, up the slope: it moves down the slope, or is about to|angle of P above the slope; 0: along the slope|" WT,
    /* moments */ "length of the beam PQ|weight of the beam, at its middle|distance of support X from end P|distance of support Y from end Q|a load on the beam; 0 if there is none|distance of W\xe5\xd1 from end P|a second load; 0 if there is none|distance of W\xe5\xd2 from end P|reaction at support X, upwards|reaction at support Y, upwards",
    /* collisions */ "mass of A|mass of B|velocity of A before; + is towards B|velocity of B before; + is the same way as for A|velocity of A after|velocity of B after|coefficient of restitution, 0 to 1|impulse on B, + in the + direction|kinetic energy lost|kinetic energy lost, as a % of the kinetic energy before|speed of separation after",
    /* energy */ "mass; or give Weight instead|" G98 "|speed at the start|speed at the end|height gained; - if it goes down|work done by a driving force, such as an engine|constant resistance or friction, against the motion|distance moved|pulling force|angle of P above the direction of motion; 0: along it|" WT,
    /* power */ "power of the engine|driving force of the engine|speed|resistance to the motion|mass; or give Weight instead|" G98 "|angle of the slope it goes up; 0 on a level road|acceleration; 0 at its greatest speed|" WT,
    /* circular */ "mass|radius of the circle|speed|angular speed|acceleration, towards the centre|resultant force, towards the centre|time for one revolution",
    /* elastic */ "modulus of elasticity|natural length|extension beyond the natural length|tension|elastic potential energy stored|stiffness \xe6\x4a/l",
    /* shm */ "acceleration = -\xe6\x58\xe5\xc2x|period: time for one oscillation|amplitude|displacement from the centre|speed at x|greatest speed, at the centre|greatest acceleration, at the ends",
    /* normal 1 */ "a value of X|probability that X is less than x ([OK]: greater than, exceeds)|standardised value of x, (x-\xe6\x4b)/\xe6\x51|mean|standard deviation",
    /* normal 2 */ "first value of X|probability that X is less than x\xe5\xd1 ([OK]: greater than, exceeds)|standardised value of x\xe5\xd1|second value of X|probability that X is less than x\xe5\xd2 ([OK]: greater than, exceeds)|standardised value of x\xe5\xd2|mean|standard deviation",
    /* ap */ "the term after the \xe5\x51, as printed (ALPHA 6 types r); its other letters are unknown constants|the number under the \xe5\x51 (empty: 1)|the number on top of the \xe5\x51|first term|common difference|the term's number (40 for the 40th term)|a number, or like 4u2 (4 \xa9 the 2nd term)|sum of the first n terms, or of the \xe5\x51|how many terms the sum has|first term of a second series (S\xe5\xde = T\xe5\xde)|common difference of the second series",
    /* gp */ "the sum's term in n, as printed after \xe5\x51 (ALPHA 8 types n); fills a and r|where n starts (empty: 1)|first term|common ratio|number of terms|the nth term|sum of the first n terms|sum to infinity; only when r is between -1 and 1",
    /* triangle */ "side opposite angle A|side opposite angle B|side opposite angle C|angle A, in degrees|angle B, in degrees|angle C, in degrees|area of the triangle",
    /* arc */ "radius|angle at the centre, in radians|arc length|area of the sector|area of the segment, between the chord and the arc|length of the chord|perimeter of the sector",
    /* oblique */ "mass of A|mass of B|coefficient of restitution, 0 to 1|speed of A before|angle of A's path to the line of centres (A to B)|speed of B before|angle of B's path to the line of centres|velocity of A along the line of centres after|velocity of B along the line of centres after|speed of A after|angle of A's path after, to the line of centres|speed of B after|angle of B's path after, to the line of centres|impulse on B, along the line of centres|kinetic energy lost",
    /* wall */ "mass|velocity along the wall: it does not change|velocity into the wall, before|speed before|angle between the path and the wall, before|coefficient of restitution, 0 to 1|speed after|angle between the path and the wall, after|angle the direction of motion turns through|impulse from the wall|kinetic energy lost|kinetic energy lost, as a % of the kinetic energy before",
    /* slope up */ "mass; or give Weight instead|" G98 "|speed at the start|speed after moving d up the slope|angle of the slope|distance moved up the slope|coefficient of friction; 0: smooth|any other constant resistance|pulling force; 0 if there is none|height gained|friction, down the slope|angle of P above the slope; 0: along the slope|" WT,
    /* slope down */ "mass; or give Weight instead|" G98 "|speed at the start|speed after moving d down the slope|angle of the slope|distance moved down the slope|coefficient of friction; 0: smooth|any other constant resistance|pulling force, down the slope; 0 if there is none|height lost|friction, up the slope|angle of P above the slope; 0: along the slope|" WT,
    /* vertical circle */ "mass|radius: the length of the string|" G98 "|speed at the lowest point|angle turned from the lowest point (from the downward vertical)|height above the lowest point|speed at that point|tension in the string (or the reaction inside a bowl)|least speed at the bottom for complete circles|" WT,
    /* outside */ "mass|radius of the sphere|" G98 "|speed at the top|angle from the upward vertical|height below the top|speed at that point|reaction of the surface; 0 as it leaves|" WT,
    /* centre of mass */ "mass (or area) of part 1|x of part 1's centre of mass|y of part 1's centre of mass|mass (or area) of part 2|x of part 2's centre of mass|y of part 2's centre of mass|mass of part 3; 0 if none, - if it is cut out|x of part 3's centre of mass|y of part 3's centre of mass|x of the whole shape's centre of mass|y of the whole shape's centre of mass",
};

#define DESC_ROWS 72
static char desc_text[DESC_ROWS][72];
static uint8_t desc_ind[DESC_ROWS];

/* "name: what it is", word-wrapped to the panel (a carried line indented) */
static int desc_add(int n, char const *name, char const *d, int len)
{
    char line[200];
    int l = snprintf(line, sizeof line, "%s: ", name);
    if(len > (int)sizeof line - l - 1) len = sizeof line - l - 1;
    memcpy(line + l, d, len);
    line[l + len] = 0;
    char const *s = line;
    bool first = true;
    while(*s && n < DESC_ROWS) {
        int maxw = first ? 302 : 290, best = 0;
        char buf[72];
        for(int k = 0; s[k] && k < 70; k++) {
            if(s[k] != ' ' && s[k + 1]) continue;
            int end = s[k] == ' ' ? k : k + 1;
            memcpy(buf, s, end);
            buf[end] = 0;
            if(best && os_text_width(OSF_MENU, buf) > maxw) break;
            best = end;
        }
        if(!best) best = strlen(s) < 70 ? (int)strlen(s) : 70;
        memcpy(desc_text[n], s, best);
        desc_text[n][best] = 0;
        desc_ind[n++] = !first;
        s += best;
        while(*s == ' ') s++;
        first = false;
    }
    return n;
}

/* Distribution's panel (Binomial > TOOLS > Input Descriptions): five lines over an OK row */
static void input_descriptions(void)
{
    char const *d = descs[form - xf_forms];
    int n = 0, top = 0;
    if(form->f == ap_f) ap_ctr_name();          /* NOV4FIX3 */
    for(int i = 0; i < form->nf && d && n < DESC_ROWS - 4; i++) {
        char const *e = strchr(d, '|');
        int len = e ? (int)(e - d) : (int)strlen(d);
        if(n) { desc_text[n][0] = 0; desc_ind[n++] = 0; }
        n = desc_add(n, form->f == ap_f ? ap_l[i] : form->f[i].name, d, len);     /* NOV4FIX3: the rows' names */
        d = e ? e + 1 : NULL;
    }
    key_wait_release();
    while(1) {
        draw_form();
        popup_dim();
        popup_frame(47, 144);
        for(int r = 0; r < 5 && top + r < n; r++)
            if(desc_text[top + r][0]) eq_put(at_mid_x(43 + 12 * desc_ind[top + r]), at_mid_y(61 + 18 * r), OSF_MENU, OS_BLACK, desc_text[top + r]);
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
        if(k == K_PGUP) top = top > 5 ? top - 5 : 0;
        if(k == K_PGDOWN) top = top + 10 <= n ? top + 5 : n > 5 ? n - 5 : 0;
        if(k == K_OK || k == K_EXE || k == K_1 || k == K_BACK || k == K_AC || k == K_HOME) break;
    }
    key_wait_release();
}

//--- UX5: Diagrams -------------------------------------------------------------------------
/* Small labelled pictures for the mechanics forms, drawn with lines and the OS's menu font; a
   field's letter is drawn in blue, as the form names it */

static void fd_px(int x, int y, uint16_t c) { if(x >= 0 && x < 384 && y >= 24 && y < 216) eq_bar(x, y, x, y, c); }
static void fd_ln(double fx0, double fy0, double fx1, double fy1, int dash)
{
    int x0 = (int)lround(fx0), y0 = (int)lround(fy0), x1 = (int)lround(fx1), y1 = (int)lround(fy1);
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for(int k = 0; ; k++) {
        if(!dash || (k / dash) % 2 == 0) fd_px(x0, y0, OS_BLACK);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}
/* an arrow, its head filled, 2 px wide */
static void fd_arrow(double x0, double y0, double x1, double y1)
{
    double L = hypot(x1 - x0, y1 - y0), ux = (x1 - x0) / L, uy = (y1 - y0) / L;
    fd_ln(x0, y0, x1 - 6 * ux, y1 - 6 * uy, 0);
    fd_ln(x0 + uy * 0.6, y0 - ux * 0.6, x1 - 6 * ux + uy * 0.6, y1 - 6 * uy - ux * 0.6, 0);
    for(int t = 0; t <= 9; t++) {
        double bx = x1 - t * ux, by = y1 - t * uy, w = t * 0.45;
        fd_ln(bx + w * uy, by - w * ux, bx - w * uy, by + w * ux, 0);
    }
}
static void fd_label(double x, double y, char const *s, bool field)
{
    eq_put((int)lround(x), (int)lround(y), OSF_MENU, field ? EQ_BLUE : OS_BLACK, s);
}
/* a field's name centred at (x, y) */
static void fd_name(double x, double y, int i)
{
    fd_label(x - os_text_width(OSF_MENU, fname(i)) / 2.0, y - 8, fname(i), true);
}
/* a measurement: a line with a tick at each end, the field's name over its middle */
static void fd_measure(double x0, double y0, double x1, double y1, int i)
{
    double L = hypot(x1 - x0, y1 - y0), ux = (x1 - x0) / L, uy = (y1 - y0) / L;
    double w = os_text_width(OSF_MENU, fname(i)) / 2.0 + 4, h = L / 2 - w;
    double mx = (x0 + x1) / 2, my = (y0 + y1) / 2;
    if(fabs(uy) > 0.7) w = 10, h = L / 2 - w;               /* upright: the gap need only clear a line of text */
    if(h > 2) { fd_ln(x0, y0, x0 + h * ux, y0 + h * uy, 0); fd_ln(x1, y1, x1 - h * ux, y1 - h * uy, 0); }
    fd_ln(x0 - 4 * uy, y0 + 4 * ux, x0 + 4 * uy, y0 - 4 * ux, 0);
    fd_ln(x1 - 4 * uy, y1 + 4 * ux, x1 + 4 * uy, y1 - 4 * ux, 0);
    fd_name(mx, my, i);
}
static void fd_arc(double cx, double cy, double r, double a0, double a1)        /* degrees, anticlockwise */
{
    for(double a = a0; a <= a1; a += 40 / r) fd_px((int)lround(cx + r * cos(a * M_PI / 180)), (int)lround(cy - r * sin(a * M_PI / 180)), OS_BLACK);
}
static void fd_circle(double cx, double cy, double r) { fd_arc(cx, cy, r, 0, 360); }
static void fd_disc(double cx, double cy, double r)
{
    for(int y = -(int)r; y <= (int)r; y++) { double w = sqrt(r * r - y * y); fd_ln(cx - w, cy + y, cx + w, cy + y, 0); }
}

/* a slope rising to the right at 25 degrees from A: its base, the far side and the slope itself */
#define SLX 20
#define SLY 200
#define SL_ANG 25.0
static double slu_x, slu_y, sln_x, sln_y;        /* up the slope; out of it */
static void slope_at(double s, double up, double *x, double *y)
{
    *x = SLX + s * slu_x + up * sln_x;
    *y = SLY + s * slu_y + up * sln_y;
}
static void draw_slope(int theta)
{
    double r = SL_ANG * M_PI / 180;
    slu_x = cos(r); slu_y = -sin(r); sln_x = -sin(r); sln_y = -cos(r);
    double top = SLY - 320 * tan(r);
    fd_ln(SLX, SLY, 340, SLY, 0);
    fd_ln(340, SLY, 340, top, 0);
    fd_ln(SLX, SLY, 340, top, 0);
    fd_arc(SLX, SLY, 40, 0, SL_ANG);
    fd_name(SLX + 52, SLY - 10, theta);
}
/* a block on the slope, its base's middle s along it; its centre in *x, *y */
static void slope_block(double s, double half, double *x, double *y)
{
    double ax, ay, bx, by, cx, cy, dx, dy;
    slope_at(s - half, 0, &ax, &ay); slope_at(s + half, 0, &bx, &by);
    slope_at(s + half, 2 * half, &cx, &cy); slope_at(s - half, 2 * half, &dx, &dy);
    fd_ln(ax, ay, bx, by, 0); fd_ln(bx, by, cx, cy, 0); fd_ln(cx, cy, dx, dy, 0); fd_ln(dx, dy, ax, ay, 0);
    slope_at(s, half, x, y);
}
/* P from (x, y) at alpha above the slope, up it (dir 1) or down it (-1), with its angle marked */
static void slope_pull(double x, double y, double r0, double r1, int dir, int P, int alpha)
{
    double base = dir > 0 ? SL_ANG : 180 + SL_ANG, a = base + dir * 25;   /* (drawn at 25 degrees to the slope) */
    double px = cos(a * M_PI / 180), py = -sin(a * M_PI / 180), bx = cos(base * M_PI / 180), by = -sin(base * M_PI / 180);
    fd_arrow(x + r0 * px, y + r0 * py, x + r1 * px, y + r1 * py);
    fd_name(x + (r1 + 9) * px, y + (r1 + 9) * py, P);
    fd_ln(x + r0 * bx, y + r0 * by, x + r1 * bx, y + r1 * by, 2);
    double m = (base + a) / 2;
    fd_arc(x, y, r1 - 12, dir > 0 ? base : a, dir > 0 ? a : base);
    fd_name(x + (r1 - 2) * cos(m * M_PI / 180) + 4, y - (r1 - 2) * sin(m * M_PI / 180), alpha);
}

static void diagram_moments(void)          /* L W p q W1 d1 W2 d2 R1 R2 */
{
    int P = 40, Q = 344, X = 100, Y = 284, mid = (P + Q) / 2;
    fd_measure(P, 58, Q, 58, 0);
    fd_measure(P, 82, 150, 82, 5);
    fd_arrow(150, 92, 150, 111);
    fd_name(162, 98, 4);
    eq_bar(P, 112, Q, 118, OS_BLACK);
    fd_label(P - 14, 107, "P", false);
    fd_label(Q + 6, 107, "Q", false);
    fd_arrow(mid, 119, mid, 150);
    fd_name(mid + 12, 140, 1);
    for(int k = 0; k < 2; k++) {
        int s = k ? Y : X;
        fd_ln(s, 119, s - 8, 133, 0); fd_ln(s, 119, s + 8, 133, 0); fd_ln(s - 8, 133, s + 8, 133, 0);
        fd_label(k ? s + 12 : s - 22, 118, k ? "Y" : "X", false);
        fd_arrow(s, 170, s, 137);
        fd_name(s + 16, 158, k ? 9 : 8);
    }
    fd_measure(P, 190, X, 190, 2);
    fd_measure(Y, 190, Q, 190, 3);
}

static void diagram_forces(bool down)       /* angle m g mu P a R F alpha Weight */
{
    draw_slope(0);
    double x, y, ux = slu_x, uy = slu_y, nx = sln_x, ny = sln_y;
    slope_block(165, 14, &x, &y);
    fd_arrow(x + 16 * nx, y + 16 * ny, x + 60 * nx, y + 60 * ny);                    /* R */
    fd_name(x + 70 * nx, y + 70 * ny, 6);
    fd_arrow(x, y + 16, x, y + 58);                                                  /* mg */
    fd_label(x + 6, y + 40, "mg", true);
    slope_pull(x, y, 16, 66, 1, 4, 8);
    int f = down ? 1 : -1;                                                         /* friction: on the surface, against the motion */
    double fx0, fy0, fx1, fy1;
    slope_at(165 + f * 16, 3, &fx0, &fy0);
    slope_at(165 + f * 52, 3, &fx1, &fy1);
    fd_arrow(fx0, fy0, fx1, fy1);
    slope_at(165 + f * 38, -12, &fx0, &fy0);
    fd_name(fx0, fy0, 7);
    double ax = x + 38 * nx - 62 * ux, ay = y + 38 * ny - 62 * uy;                 /* a, up the slope */
    fd_arrow(ax, ay, ax + 30 * ux, ay + 30 * uy);
    fd_name(ax + 4 * nx + 14 * ux - 8, ay + 14 * uy - 10, 5);
    fd_label(196, 178, down ? "moving down" : "moving up", false);
}

static void diagram_slope(bool down)        /* m g u v angle d mu R P h F alpha Weight */
{
    draw_slope(4);
    double s1 = 80, s2 = 245, x1, y1, x2, y2, ux = slu_x, uy = slu_y, nx = sln_x, ny = sln_y;
    slope_block(s1, 10, &x1, &y1);
    slope_block(s2, 10, &x2, &y2);
    /* speeds: u where it starts, v where it ends, along the motion */
    int m = down ? -1 : 1;
    double sx = down ? x2 : x1, sy = down ? y2 : y1, ex = down ? x1 : x2, ey = down ? y1 : y2;
    fd_arrow(sx + 18 * nx - m * 14 * ux, sy + 18 * ny - m * 14 * uy, sx + 18 * nx + m * 14 * ux, sy + 18 * ny + m * 14 * uy);
    fd_name(sx + 30 * nx, sy + 30 * ny, 2);
    fd_arrow(ex + 18 * nx - m * 14 * ux, ey + 18 * ny - m * 14 * uy, ex + 18 * nx + m * 14 * ux, ey + 18 * ny + m * 14 * uy);
    fd_name(ex + 30 * nx, ey + 30 * ny, 3);
    /* d along the slope, under it; h upright at the right */
    double ax, ay, bx, by;
    slope_at(s1, -14, &ax, &ay); slope_at(s2, -14, &bx, &by);
    fd_measure(ax, ay, bx, by, 5);
    slope_at(s1, 0, &ax, &ay); slope_at(s2, 0, &bx, &by);
    fd_ln(ax, ay, 358, ay, 3); fd_ln(bx, by, 358, by, 3);
    fd_measure(358, by, 358, ay, 9);
    /* P at alpha where it ends up (going down: where it starts), friction against the motion */
    double px = down ? x2 : x2, py = down ? y2 : y2;
    slope_pull(px, py, 12, 56, m, 8, 11);
    double fx = down ? x1 : x1, fy = down ? y1 : y1;
    fd_arrow(fx - m * 12 * ux, fy - m * 12 * uy, fx - m * 44 * ux, fy - m * 44 * uy);
    fd_name(fx - m * 34 * ux + 16 * nx, fy - m * 34 * uy + 16 * ny, 10);
}

static void diagram_projectile(void)       /* U angle h g t R H V */
{
    double k = 80.0 / (110 * 110), lx = 40, ly = 150, hx = 150, hy = 70, gx = 288;
    fd_ln(8, 196, 376, 196, 0);
    eq_bar(8, 150, 40, 196, 0xce59);
    fd_ln(8, 150, 40, 150, 0); fd_ln(40, 150, 40, 196, 0);
    double px = lx, py = ly;
    for(double x = lx; x <= gx; x += 2) { double y = hy + k * (x - hx) * (x - hx); fd_ln(px, py, x, y, 0); px = x; py = y; }
    double dx = 1, dy = 2 * k * (lx - hx), L = hypot(dx, dy);
    fd_arrow(lx, ly, lx + 54 * dx / L, ly + 54 * dy / L);
    fd_name(lx + 62 * dx / L + 8, ly + 62 * dy / L, 0);
    fd_ln(lx, ly, lx + 46, ly, 2);
    fd_arc(lx, ly, 26, 0, atan2(-dy, dx) * 180 / M_PI);
    fd_name(lx + 36, ly - 12, 1);
    fd_measure(24, 150, 24, 196, 2);
    fd_measure(hx, 196, hx, hy, 6);
    fd_measure(lx, 206, gx, 206, 5);
    double vx = 1, vy = 2 * k * (gx - hx), V = hypot(vx, vy);
    fd_arrow(306, 150, 306 + 40 * vx / V, 150 + 40 * vy / V);
    fd_name(336, 154, 7);
    fd_arrow(360, 66, 360, 104);
    fd_name(370, 84, 3);
}

static void diagram_circular(void)         /* m r v w a F T */
{
    double ox = 120, oy = 128, r = 64, a = 25 * M_PI / 180;
    fd_circle(ox, oy, r);
    fd_disc(ox, oy, 2);
    double ex = ox + r * cos(150 * M_PI / 180), ey = oy - r * sin(150 * M_PI / 180);
    fd_measure(ox, oy, ex, ey, 1);
    double px = ox + r * cos(a), py = oy - r * sin(a), tx = -sin(a), ty = -cos(a);
    fd_disc(px, py, 5);
    fd_arrow(px + 8 * tx, py + 8 * ty, px + 50 * tx, py + 50 * ty);
    fd_name(px + 50 * tx + 14, py + 50 * ty + 4, 2);
    fd_arrow(px - 8 * cos(a), py + 8 * sin(a), px - 38 * cos(a), py + 38 * sin(a));
    char fa[24];
    snprintf(fa, sizeof fa, "%s, %s", fname(5), fname(4));
    fd_label(px - 22 * cos(a) - 8, py + 22 * sin(a) + 6, fa, true);
    fd_arc(ox, oy, 20, 190, 330);
    fd_arrow(ox + 20 * cos(320 * M_PI / 180), oy - 20 * sin(320 * M_PI / 180), ox + 20 * cos(334 * M_PI / 180), oy - 20 * sin(334 * M_PI / 180));
    fd_name(ox, oy + 34, 3);
    fd_label(214, 70, "F and a: towards", false);
    fd_label(214, 88, "the centre", false);
    fd_name(222, 120, 6);
    fd_label(232, 112, ": one revolution", false);
}

static void diagram_collisions(void)       /* m1 m2 u1 u2 v1 v2 e ... */
{
    fd_arrow(250, 58, 330, 58);
    fd_label(166, 50, "positive", false);
    for(int k = 0; k < 2; k++) {
        int y = k ? 172 : 104;
        fd_label(8, y - 28, k ? "After" : "Before", false);
        for(int b = 0; b < 2; b++) {
            int x = b ? 230 : 80;
            fd_circle(x, y, 16);
            fd_label(x - 4, y - 8, b ? "B" : "A", false);
            if(!k) fd_name(x, y + 26, b);
            fd_arrow(x + 20, y, x + 70, y);
            fd_name(x + 45, y - 14, k ? 4 + b : 2 + b);
        }
    }
}

static bool has_diagram(void)
{
    int f = form - xf_forms;
    return f == 1 || f == 2 || f == 3 || f == 4 || f == 5 || f == 8 || f == 19 || f == 20;
}

static void diagram(void)
{
    key_wait_release();
    eq_blank();
    char t[48];
    snprintf(t, sizeof t, "Diagram: %s", form->title);
    eq_put(4, 26, OSF_MENU, EQ_BLUE, t);
    int f = form - xf_forms;
    if(f == 4) diagram_moments();
    else if(f == 2 || f == 3) diagram_forces(f == 3);
    else if(f == 19 || f == 20) diagram_slope(f == 20);
    else if(f == 1) diagram_projectile();
    else if(f == 8) diagram_circular();
    else if(f == 5) diagram_collisions();
    dupdate();
    key_wait();
    key_wait_release();
}

static bool can_work(void);
static void show_work(void);

static bool tools_menu(bool result)
{
    /* UX5: the Setup tab: Input Descriptions first (Casio's place), then Assumptions; the Result tab keeps
       Assumptions, Show Working (TOOLS 2); Diagram last on both */
    popitem_t it[4];
    int act[4], n = 0;
    if(!result) { it[n] = (popitem_t){ "Input Descriptions", NULL, 0 }; act[n++] = 0; }
    it[n] = (popitem_t){ "Assumptions", NULL, 0 }; act[n++] = 1;
    if(result && can_work()) { it[n] = (popitem_t){ "Show Working", NULL, 0 }; act[n++] = 2; }
    if(has_diagram()) { it[n] = (popitem_t){ "Diagram", NULL, 0 }; act[n++] = 3; }
    int sel = 0;                        /* NOV2FIX2: the result tab opens on Show Working, as Calculate's TOOLS does */
    for(int k = 0; k < n; k++) if(act[k] == 2) sel = k;
    int r = popup_list("Tools", it, n, sel, result ? draw_result : draw_form);
    if(r < 0) return false;
    if(act[r] == 0) input_descriptions();
    if(act[r] == 1) show_notes();
    if(act[r] == 2) show_work();
    if(act[r] == 3) diagram();
    return true;
}

/* the CAS's logged lines become the Working rows */
static void take_work(void)
{
    cas_show_lower = true;
    cas_render_work();
    cas_show_lower = false;
    work_rows = cas_work_rows;
    work_n = cas_work_nrows;
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    if(!work_q) {
        work_q = m2_new(NULL, 0, false);
        cursor_t qc = { work_q, 0 };
        m2_insert_string(&qc, "Formula Solver");
    }
}

/* Working for a result in numbers (PG09): made when it is asked for, by the
   exact search from the same values */
static bool can_work(void)
{
    if(terms_only) return terms_n > 0;
    return sym_result ? work_n > 0 : true;      /* (UX4: the Normal forms too) */
}


/* UX4: the Working's first row: what was given ("m=2, æG=30, ...") */
/* UX4: a letter in a value is shown as the Working shows it: G typed for g is g (as cas_show) */
static void lower_letters(expr_t *e)
{
    for(int i = 0; e && i < e->n; i++) {
        item_t *it = &e->it[i];
        if(it->kind == IT_CHAR) { if(it->code >= 'A' && it->code <= 'Z' && it->code != 'X') it->code += 'a' - 'A'; }
        else if(it->kind != IT_GRID) { lower_letters(it->a); lower_letters(it->b); lower_letters(it->c); lower_letters(it->d); }
    }
}

static void make_question(void)
{
    if(work_q) m2_free(work_q);
    work_q = m2_new(NULL, 0, false);
    if(!work_q) return;
    cursor_t c = { work_q, 0 };
    bool first = true;
    bool terms = form->f == ap_f && ap_terms && terms_n;    /* NOV2FIX2: the terms as given, not the a and d made from them */
    if(terms) {
        m2_insert_string(&c, "First terms: ");
        expr_t *v = m2_copy(ap_terms, NULL, 0);
        if(v) { lower_letters(v); m2_insert_expr(&c, v); m2_free(v); }
        first = false;
    }
    for(int i = 0; i < form->nf; i++) {
        if(terms && (i == AP_A || i == AP_D)) continue;
        if(!cs[i] && isnan(cv[i])) continue;
        if(!cs[i] && cv[i] == 0 && form->f[i].def == XF_ZERO) continue;     /* (a 0 the form starts with) */
        if(!first) m2_insert_string(&c, ", ");
        first = false;
        m2_insert_string(&c, fname(i));
        m2_insert_char(&c, '=');
        if(cs[i]) {
            expr_t *v = m2_copy(cs[i], NULL, 0);
            if(v) { lower_letters(v); m2_insert_expr(&c, v); m2_free(v); }
        }
        else {
            char t[32];
            ev_num_text(cv[i], 10, '\x87', t, sizeof t);
            m2_insert_string(&c, t);
        }
        if(!strcmp(form->f[i].unit, DEG)) m2_insert_string(&c, DEG);
    }
    if(first) m2_insert_string(&c, form->title);
}


/* UX4: the Normal forms (solved by numbers, z from tables): their Working as a student writes it.
   Fields: x P z mu sigma (form 1); x1 P1 z1 x2 P2 z2 mu sigma (form 2) */
static char nw_t[100];
static cx nw_ref[CAS_WORK_REFS];
static int nw_n, nw_r;
static double nw_val(int i) { return !isnan(asked[i]) ? asked[i] : sols[sol_at][i]; }
static void nw_s(char const *s) { while(*s && nw_n < (int)sizeof nw_t - 4) nw_t[nw_n++] = *s++; nw_t[nw_n] = 0; }
static void nw_v(double v)
{
    if(nw_r >= CAS_WORK_REFS || nw_n > (int)sizeof nw_t - 4) return;
    nw_t[nw_n++] = 6; nw_t[nw_n++] = (char)('0' + nw_r); nw_t[nw_n] = 0;
    int err = cas_error;
    cx r = round_flt(c_flt(v));
    cas_error = err;
    nw_ref[nw_r++] = r;
}
static void nw_f(int i, bool name)            /* a field: its value, or its name when it is found here */
{
    if(name || isnan(nw_val(i))) nw_s(form->f[i].name);
    else nw_v(nw_val(i));
}
static void nw_line(char const *label) { cas_work_text(label, nw_t, nw_ref, nw_r); nw_n = nw_r = 0; nw_t[0] = 0; }
static bool given(int i) { return !isnan(asked[i]); }

static void normal_work(int f)
{
    nw_n = nw_r = 0;
    int pairs = f == XF_NORMAL1 ? 1 : 2, X[2] = { 0, 3 }, P[2] = { 1, 4 }, Z[2] = { 2, 5 };
    int M = pairs == 1 ? 3 : 6, SG = M + 1;
    for(int k = 0; k < pairs; k++)                  /* z from a probability: the inverse normal */
        if(given(P[k]) && !given(Z[k])) {
            double p = nw_val(P[k]);
            if(is_gt(P[k])) {                       /* G1: "greater than": the table needs P(X<x) */
                nw_s("P(X > "); nw_f(X[k], !given(X[k])); nw_s(") = "); nw_v(p);
                nw_s(", so P(X < "); nw_f(X[k], !given(X[k])); nw_s(") = 1 - "); nw_v(p); nw_s(" = "); nw_v(1 - p);
                nw_line("");
                p = 1 - p;
            }
            nw_s("P(Z < "); nw_s(form->f[Z[k]].name); nw_s(") = "); nw_v(p);
            nw_s(", so "); nw_s(form->f[Z[k]].name); nw_s(" = "); nw_f(Z[k], false);
            nw_line("Inverse normal:");
        }
    if(pairs == 1) {
        nw_s(form->f[Z[0]].name); nw_s(" = \x01"); nw_s(form->f[X[0]].name); nw_s(" - "); nw_s(form->f[M].name);
        nw_s("\x02"); nw_s(form->f[SG].name); nw_s("\x03");
        nw_line("Standardise:");
        bool zfound = !given(Z[0]) && !given(P[0]);
        nw_f(Z[0], zfound); nw_s(" = \x01"); nw_f(X[0], !given(X[0])); nw_s(" - "); nw_f(M, !given(M));
        nw_s("\x02"); nw_f(SG, !given(SG)); nw_s("\x03");
        nw_line("");
        /* both unknown: times sigma, the "show that" line 346 - mu = 1.96 sigma (Nov21 Q18(b)(i) R1) */
        if(given(X[0]) && !given(M) && !given(SG) && !zfound) {
            nw_f(X[0], false); nw_s(" - "); nw_s(form->f[M].name); nw_s(" = "); nw_f(Z[0], false); nw_s(form->f[SG].name);
            nw_line("");
        }
        for(int i = 0; i < form->nf; i++)
            if(!given(i) && i != P[0] && (i != Z[0] || zfound)) { nw_s(form->f[i].name); nw_s(" = "); nw_v(nw_val(i)); nw_line(""); }
        if(!given(P[0])) {
            double p = nw_val(P[0]), lt = is_gt(P[0]) ? 1 - p : p;
            nw_s("P(X < "); nw_f(X[0], false); nw_s(") = P(Z < "); nw_f(Z[0], false); nw_s(") = "); nw_v(lt);
            nw_line("");
            if(is_gt(P[0])) { nw_s("P(X > "); nw_f(X[0], false); nw_s(") = 1 - "); nw_v(lt); nw_s(" = "); nw_v(p); nw_line(""); }
        }
        return;
    }
    nw_s(form->f[X[0]].name); nw_s(" = "); nw_s(form->f[M].name); nw_s(" + "); nw_s(form->f[SG].name); nw_s(form->f[Z[0]].name);
    nw_s(", "); nw_s(form->f[X[1]].name); nw_s(" = "); nw_s(form->f[M].name); nw_s(" + "); nw_s(form->f[SG].name); nw_s(form->f[Z[1]].name);
    nw_line("Standardise:");
    for(int k = 0; k < 2; k++) {
        nw_f(X[k], !given(X[k])); nw_s(" = "); nw_f(M, !given(M)); nw_s(" + ");
        nw_f(Z[k], false); nw_s(given(SG) ? "\xa9" : ""); nw_f(SG, !given(SG));
        nw_line("");
    }
    if(!given(M) && !given(SG)) {
        nw_f(X[1], false); nw_s(" - "); nw_f(X[0], false); nw_s(" = ("); nw_f(Z[1], false); nw_s(" - "); nw_f(Z[0], false);
        nw_s(")"); nw_s(form->f[SG].name);
        nw_line("Subtract:");
    }
    for(int j = 0; j < 2; j++) {                    /* sigma first: the subtraction gives it */
        int i = j ? M : SG;
        if(!given(i)) { nw_s(form->f[i].name); nw_s(" = "); nw_v(nw_val(i)); nw_line(""); }
    }
}

/* NOV2FIX2: the terms' lines before the solve's, the whole-N line after */
static void join_extra(void)
{
    if(work_joined || form->f != ap_f) return;
    work_joined = true;
    char nl[96];
    bool has_n = !terms_only && ap_n_line(nl, sizeof nl);
    int n = terms_n + work_n + has_n;
    if(n == work_n) return;
    expr_t **rows = malloc(n * sizeof *rows);
    if(!rows) return;
    int o = 0;
    for(int i = 0; i < terms_n; i++) rows[o++] = m2_copy(terms_rows[i], NULL, 0);
    for(int i = 0; i < work_n; i++) rows[o++] = work_rows[i];
    if(has_n) {
        expr_t *r = m2_new(NULL, 0, false);
        cursor_t c = { r, 0 };
        m2_insert_string(&c, nl);
        rows[o++] = r;
    }
    free(work_rows);
    work_rows = rows;
    work_n = o;
}

static void show_work(void)
{
    int fi = form - xf_forms;
    if(!sym_result && !work_n && (fi == XF_NORMAL1 || fi == XF_NORMAL2)) {
        cas_work_reset();
        if(cas_init(0, 0, 0)) { cas_reset(); normal_work(fi); take_work(); }
    }
    if(!sym_result && !work_n && !terms_only) {
        uint16_t (*out)[XF_MAXF] = malloc(XF_SOLS * sizeof *out);
        int n;
        cas_work_reset();
        if(out && xf_solve_sym(form - xf_forms, asked, NULL, out, &n) == XF_OK) take_work();
        free(out);
    }
    join_extra();
    if(work_n) {
        make_question();
        snprintf(working_title, sizeof working_title, "Working: %s", form->title);
        working_view(work_q, work_rows, work_n);
    }
    else eq_error("No Working", NULL, draw_result);
}

/* UX5: the names of the fields in bits (given: only those given, not 0 and not g's 9.8), as many as fit */
static void name_list(char *t, int size, char const *head, uint32_t bits, bool given, int maxw)
{
    int l = snprintf(t, size, "%s", head);
    bool first = true;
    for(int i = 0; i < form->nf; i++) {
        if(!(bits >> i & 1)) continue;
        if(given && (cs[i] ? false : isnan(cv[i]) || cv[i] == 0 || (form->f[i].def == XF_NINE8 && cv[i] == 9.8))) continue;
        int was = l;
        l += snprintf(t + l, size - l, "%s%s", first ? "" : ", ", fname(i));
        if(l >= size || os_text_width(OSF_MENU, t) > maxw) {
            if(was + 4 < size) { strcpy(t + was, first ? "" : ", ..."); }
            return;
        }
        first = false;
    }
}

static char const *const range_short[] = { "", "\x12" "0", ">0", " 0 to 90\x9c", " 0 to 1", " 0 to 1", " 0 to 180\x9c", " 0 to 2\xe6O", " 0 to 180\x9c" };
static char const *const range_words[] = { "", "must be 0 or more", "must be more than 0", "must be 0 to 90\x9c",
    "must be between 0 and 1", "must be 0 to 1", "must be between 0 and 180\x9c", "must be 0 to 2\xe6O", "must be 0 to 180\x9c" };

/* UX5: an error says which field or equation, with the numbers */
static void why_message(int rc, int n)
{
    char l2[96] = "", l3[96] = "";
    int f = form - xf_forms, maxw = 278;
    if(rc == XF_RANGE) {
        snprintf(l2, sizeof l2, "%s %s", fname(n), range_words[form->f[n].range]);
        eq_error("Range ERROR", l2, draw_form);
        return;
    }
    if(rc == XF_NOTHING) { eq_error("Nothing to solve", "[DEL] on a field: make it unknown", draw_form); return; }
    if(rc == XF_NOT_ENOUGH) {
        uint32_t bits = 0;
        for(int i = 0; i < form->nf; i++) if(!cs[i] && isnan(cv[i])) bits |= 1u << i;
        name_list(l2, sizeof l2, "Unknown: ", bits, false, maxw);
        eq_error("Not enough values", l2, draw_form);
        return;
    }
    if(rc != XF_NO_SOLUTION || xf_why_eq < 0) {
        static char const *const msg[] = { "", "Not enough values", "No Solution", "Range ERROR", "Nothing to solve", "Memory ERROR" };
        eq_error(msg[rc], rc == XF_NO_SOLUTION ? "No values fit every equation" : NULL, draw_form);
        return;
    }
    /* the equation's name as the Working writes it */
    char lab[60] = "The equations";
    if(taught[f].t && xf_why_eq < taught[f].n && taught[f].t[xf_why_eq]) {
        char const *s = taught[f].t[xf_why_eq];
        int l = 0;
        while(s[l] && s[l] != '|' && l < (int)sizeof lab - 1) { lab[l] = s[l]; l++; }
        lab[l] = 0;
    }
    else if(f == XF_NORMAL1 || f == XF_NORMAL2) strcpy(lab, "The statements");
    char num[40] = "", a[32], b[32];
    int u = xf_why_field;
    if(u >= 0 && isfinite(xf_why_val)) {
        ev_num_text(xf_why_val, 5, '\x87', a, sizeof a);
        snprintf(num, sizeof num, "%s=%s%s", fname(u), a, !strcmp(form->f[u].unit, DEG) ? "\x9c" : "");
    }
    else if(u >= 0) snprintf(num, sizeof num, "no %s fits", fname(u));
    else {
        ev_num_text(xf_why_lhs, 5, '\x87', a, sizeof a);
        ev_num_text(xf_why_rhs, 5, '\x87', b, sizeof b);
        snprintf(num, sizeof num, "%s \x11 %s", a, b);
    }
    snprintf(l2, sizeof l2, "%s: %s", lab, num);
    uint32_t bits = xf_why_uses & ~(u >= 0 ? 1u << u : 0);
    if(f == XF_NORMAL1 || f == XF_NORMAL2) {
        /* G1: a z comes from the probability row above it, and "less than" for "greater than" is the slip
           to look for: name the probability rows typed, not the x's */
        uint32_t pb = 0;
        for(int i = 0; i + 1 < form->nf; i++)
            if(form->f[i].range == XF_PROB && (bits >> (i + 1) & 1) && !isnan(cv[i])) pb |= 1u << i;
        if(pb) bits = pb;
    }
    if(os_text_width(OSF_MENU, l2) > maxw) {           /* the numbers on the next line */
        snprintf(l2, sizeof l2, "%s:", lab);
        char head[64];
        snprintf(head, sizeof head, "%s; check ", num);
        name_list(l3, sizeof l3, head, bits, true, maxw);
    }
    else if(u >= 0 && isfinite(xf_why_val) && form->f[u].range != XF_ANY) {
        char head[80];
        snprintf(head, sizeof head, "Needs %s%s: check ", fname(u), range_short[form->f[u].range]);
        name_list(l3, sizeof l3, head, bits, true, maxw);
        /* crif1: the rows cut short ("check P(X<x1), ...") say less than the whole list without the head */
        if(os_text_width(OSF_MENU, l3) > maxw || strstr(l3, ", ...")) name_list(l3, sizeof l3, "Check ", bits, true, maxw);
    }
    else name_list(l3, sizeof l3, "Check ", bits, true, maxw);
    popup_message3("No Solution", l2, l3, draw_form);
}


//--- NOV2FIX1: Geometric Series with a letter (AQA 7357/1 Jun22 Q12b) ------------------------------
/* The sum of (cos θ)ⁿ from n=0 is 2-√2: the Σ term fills a and r ("n=0: a=(cos θ)⁰=1", "r = term(n+1)/term(n)
   = cos θ"); a letter inside a or r is then solved for ("1/(1-cos θ) = 2-√2", "cos θ = 1-1/(2-√2) = -√2/2",
   every θ in one turn, the smallest positive in degrees and radians). The lines are the result (letter_res)
   and its Working. */
static bool letter_res;                 /* the result tab shows work_rows (the letter's lines) */
static int letter_ans;                  /* the first of the answer's lines (shown first), -1: none (set by gp_letter) */


static int free_letter(cx a)
{
    if(c_type(a) == C_SYM) return c_kind(a) < S_PI ? c_kind(a) : -1;
    for(int i = 0; i < c_n(a); i++) { int k = free_letter(c_arg(a, i)); if(k >= 0) return k; }
    return -1;
}

/* the letter's name as Casio writes it */
static char const *letter_name(int s, char *buf)
{
    if(s == S_THETA) return "\xe6\x47";
    if(s == S_X) return "x";
    if(s == S_R) return "r";
    buf[0] = (char)('a' + s);       /* (the Formula Solver shows letters lowercase) */
    buf[1] = 0;
    return buf;
}

/* (cos θ)ⁿ at n=0 written as (cos θ)⁰, not worked out */
static cx shown_subst(cx a, int s, cx v)
{
    int t = c_type(a);
    if((t == C_POW || t == C_MUL) && c_n(a) <= 8) {
        cx p[8];
        for(int i = 0; i < c_n(a); i++) p[i] = shown_subst(c_arg(a, i), s, v);
        return c_raw(t, p, c_n(a));
    }
    return cas_subst(a, s, v);
}

/* a field's value as the CAS reads it (0: empty) */
static cx field_cx(int i)
{
    if(cs[i]) {
        char t[160];
        m2_to_ascii(cs[i], t, sizeof t);
        cx v = cas_parse(t);
        return v && !cas_error ? v : 0;
    }
    return isnan(cv[i]) ? 0 : exact_of(cv[i]);
}

/* a CAS value into field i (as if typed) */
static void field_put(int i, cx v)
{
    if(cs[i]) m2_free(cs[i]);
    cs[i] = m2_new(NULL, 0, false);
    cas_show_lower = true;
    cas_show(v, cs[i]);
    cas_show_lower = false;
    cv[i] = xf_has_letters(v) ? NAN : cas_eval(v, NULL);
}

static cx sig_a;                        /* NOV2FIX1: a from the Σ term, and its n (for the first line, as typed) */
static int sig_n0 = -1;
static void sub_char(expr_t *e, uint16_t from, uint16_t to)
{
    if(!e) return;
    for(int i = 0; i < e->n; i++) {
        item_t *it = &e->it[i];
        if(it->kind == IT_CHAR && it->code == from) it->code = to;
        sub_char(it->a, from, to); sub_char(it->b, from, to); sub_char(it->c, from, to); sub_char(it->d, from, to);
    }
}
/* the first Working row "n=0: a=(cos θ)⁰=1" with the term as typed (n put in) */
static void sigma_row(void)
{
    if(sig_n0 < 0 || !work_n || !sig_a) return;
    expr_t *t = m2_copy(cs[GP_TERM], NULL, 0), *v = m2_new(NULL, 0, false), *row = m2_new(NULL, 0, false);
    if(!t || !v || !row) return;
    sub_char(t, 'N', '0' + sig_n0);
    cas_show_lower = true;
    cas_show(sig_a, v);
    cas_show_lower = false;
    cursor_t c = { row, 0 };
    char h[16];
    snprintf(h, sizeof h, "n=%d: a=", sig_n0);
    m2_insert_string(&c, h);
    m2_insert_expr(&c, t);
    m2_insert_string(&c, "=");
    m2_insert_expr(&c, v);
    m2_free(t); m2_free(v);
    m2_free(work_rows[0]);
    work_rows[0] = row;
}

/* 1: the Σ term filled a and r (lines logged); 0: no Σ term; -1: an error was shown */
static int gp_sigma(void)
{
    sig_n0 = -1;
    sig_a = 0;
    if(!cs[GP_TERM]) return 0;
    cx t = field_cx(GP_TERM);
    if(!t) { eq_error("Syntax ERROR", "Check the \xe5\x51 term", draw_form); return -1; }
    int ns = !c_free_of(t, 'N' - 'A') ? 'N' - 'A' : !c_free_of(t, S_N) ? S_N : !c_free_of(t, 'K' - 'A') ? 'K' - 'A' : -1;
    if(ns < 0) { eq_error("No n in the \xe5\x51 term", "Type n with ALPHA 8", draw_form); return -1; }
    double f = isnan(cv[GP_FROM]) ? 1 : cv[GP_FROM];
    if(f != floor(f) || fabs(f) > 1000) { eq_error("Range ERROR", "n from: a whole number", draw_form); return -1; }
    cx n0 = c_int((int64_t)f);
    cx a = cas_simplify(cas_subst(t, ns, n0));
    cx r = cas_simplify(c_div(cas_subst(t, ns, c_add(c_sym(ns), c_int(1))), t));
    if(!a || !r || cas_error) { cas_error = 0; eq_error("Math ERROR", "Check the \xe5\x51 term", draw_form); return -1; }
    if(!c_free_of(r, ns)) { eq_error("Not geometric", "term(n+1)/term(n) has n in it", draw_form); return -1; }
    cas_work_text("", "n=\x06" "0: a=\x06" "1=\x06" "2", (cx[]){ n0, shown_subst(t, ns, n0), a }, 3);
    cas_work_text("", "r=\x01" "term(n+1)\x02" "term(n)\x03" "=\x06" "0", (cx[]){ r }, 1);
    field_put(GP_A, a);
    field_put(GP_A + 1, r);
    if(f >= 0 && f <= 9 && !c_free_of(t, 'N' - 'A')) { sig_n0 = (int)f; sig_a = a; }
    return 1;
}

/* 1: solved for a letter inside a field (lines logged); 0: nothing for it to do */
static int gp_letter(void)
{
    enum { A = GP_A, R, N, U, S, T };
    letter_ans = -1;
    cx v[8] = { 0 };
    int L = -1;
    for(int i = A; i <= T; i++) {
        v[i] = field_cx(i);
        int k = v[i] ? free_letter(v[i]) : -1;
        if(k < 0) continue;
        if(L >= 0 && k != L) return 0;          /* two letters: the usual search */
        L = k;
        for(int s = 0; s < S_PI; s++) if(s != L && !c_free_of(v[i], s)) return 0;
    }
    if(L < 0) return 0;
    cx one = c_int(1), lhs = 0, rhs = 0, sum_inf = 0;
    if(v[A] && v[R] && v[T] && (free_letter(v[A]) >= 0 || free_letter(v[R]) >= 0 || free_letter(v[T]) >= 0)) {
        lhs = c_div(v[A], c_sub(one, v[R])); rhs = v[T]; sum_inf = v[T];
        cas_work_text("", "\x01\x06" "0\x02" "1 - \x06" "1\x03 = \x06" "2", (cx[]){ v[A], v[R], v[T] }, 3);
    }
    else if(v[A] && v[R] && v[N] && v[S]) {
        lhs = c_div(c_mul(v[A], c_sub(one, c_pow(v[R], v[N]))), c_sub(one, v[R])); rhs = v[S];
        cas_work_text("", "\x01\x06" "0(1 - \x06" "1\x04\x06" "2\x03)\x02" "1 - \x06" "1\x03 = \x06" "3", (cx[]){ v[A], v[R], v[N], v[S] }, 4);
    }
    else if(v[A] && v[R] && v[N] && v[U]) {
        lhs = c_mul(v[A], c_pow(v[R], c_sub(v[N], one))); rhs = v[U];
        cas_work_text("", "\x06" "0\x06" "1\x04\x06" "2 - 1\x03 = \x06" "3", (cx[]){ v[A], v[R], v[N], v[U] }, 4);
    }
    else return 0;
    char nb[2];
    char const *ln = letter_name(L, nb);
    char t[96];
    /* the field with the letter, worked out first: cos θ = 1 - 1/(2-√2) = -√2/2 */
    cx g = 0, val = 0;
    if(sum_inf && free_letter(v[R]) >= 0 && free_letter(v[A]) < 0 && free_letter(v[T]) < 0) {
        g = v[R];
        cx mid = c_sub(one, c_div(v[A], v[T]));
        val = best_form(mid);
        if(!val || cas_error) return 0;
        cas_work_text("", "\x06" "0 = 1 - \x01\x06" "1\x02\x06" "2\x03", (cx[]){ g, v[A], v[T] }, 3);
        cas_work_text("", "= \x06" "0", (cx[]){ val }, 1);       /* (on its own row: a long line would be cut off) */
        double d = cas_eval(val, NULL);
        if(!(fabs(d) < 1)) {
            letter_ans = cas_work_n();
            snprintf(t, sizeof t, "No %s fits:", ln);      /* (rows short enough for the big font) */
            cas_work(t, 0);
            cas_work("a sum to infinity", 0);
            cas_work("needs -1<r<1", 0);
            return 1;
        }
    }
    else if(sum_inf && free_letter(v[A]) >= 0 && free_letter(v[R]) < 0 && free_letter(v[T]) < 0) {
        g = v[A];
        val = best_form(c_mul(v[T], c_sub(one, v[R])));
        if(!val || cas_error) return 0;
        cas_work_text("", "\x06" "0 = \x06" "1(1 - \x06" "2) = \x06" "3", (cx[]){ g, v[T], v[R], val }, 4);
        if(!(fabs(cas_eval(v[R], NULL)) < 1)) { letter_ans = cas_work_n(); cas_work("No value fits:", 0); cas_work("a sum to infinity", 0); cas_work("needs -1<r<1", 0); return 1; }
    }
    else { g = c_sub(lhs, rhs); val = c_int(0); }
    cx eq = c_rel(R_EQ, g, val);
    bool trig = cas_has_trig(g, L);
    bool deg = ev_angle == ANGLE_DEG;
    cx roots;
    int logged = cas_work_n();          /* (the solvers' own Working lines are left out: these are the lines) */
    if(trig) {
        cx half = deg ? c_int(180) : c_sym(S_PI);
        roots = cas_trigsolve(eq, L, c_int(0), c_mul(c_int(2), half), half);
        snprintf(t, sizeof t, "Every %s in 0\x10%s\x10%s:", ln, ln, deg ? "360\x9c" : "2\xe6\x4f");
    }
    else {
        roots = cas_solve(eq, L);
        snprintf(t, sizeof t, "Every %s:", ln);
    }
    cas_work_trim(logged);
    if(!roots || cas_error) { cas_error = 0; letter_ans = cas_work_n(); cas_work("Can't solve this for", 0); snprintf(t, sizeof t, "%s exactly", ln); cas_work(t, 0); return 1; }
    int nr = c_type(roots) == C_LIST ? c_n(roots) : 1;
    if(!nr) {
        letter_ans = cas_work_n();
        snprintf(t, sizeof t, "No %s fits:", ln);
        cas_work(t, 0);
        if(trig) { cas_work("sin and cos are", 0); cas_work("between -1 and 1", 0); }
        return 1;
    }
    cas_work(t, 0);
    cx best = 0;
    double bv = INFINITY;
    for(int i = 0; i < nr && i < 8; i++) {
        cx x = c_type(roots) == C_LIST ? c_arg(roots, i) : roots;
        if(c_type(x) == C_REL) x = c_arg(x, 1);
        if(c_has_float(x)) { cx q = exact_of(cas_eval(x, NULL)); if(q && !c_has_float(q)) x = q; }     /* 135, not 135.0: 3π/4 */
        snprintf(t, sizeof t, "%s=\x06" "0%s", ln, trig && deg ? "\x9c" : "");
        cas_work_text("", t, (cx[]){ x }, 1);
        double d = cas_eval(x, NULL);
        if(d > 1e-12 && d < bv) { bv = d; best = x; }
    }
    if(trig && best) {
        letter_ans = cas_work_n();
        cas_work("Smallest positive:", 0);
        cx other = cas_simplify(deg ? c_mul(best, c_div(c_sym(S_PI), c_int(180))) : c_mul(best, c_div(c_int(180), c_sym(S_PI))));
        snprintf(t, sizeof t, deg ? "%s=\x06" "0\x9c (\x06" "1 rad)" : "%s=\x06" "0 (\x06" "1\x9c)", ln);
        cas_work_text("", t, (cx[]){ best, other }, 2);
    }
    return 1;
}

/* NOV3FIX1: Arithmetic Series with a fact for each n (AQA 7357/1 Jun21 Q6a: "the ninth term is 3 ... S₂₁ = 42"):
   "nth term: n" and "nth term" are one fact, "Sum Sₙ" and "Sum Sₙ: n" the other. Different n: a and d from
   both, exactly ("u₉ = a + 8d = 3", "S₂₁ = 21/2(2a + 20d) = 42", "a + 10d = 2", "2d = -1", "d = -1/2",
   "a = 7"). A sum is never taken at the term's n unless its own n says so. The 2nd series rows (Q6b: "Tₙ = Sₙ")
   then give the n where the two sums are equal. The lines are the result (letter_res), as gp_letter's. */
#define SUBN "\xe5\xde"
static bool ap_given(int i) { return cs[i] || !isnan(cv[i]); }
static bool ap_whole(int i) { return !cs[i] && cv[i] >= 1 && cv[i] <= 1e6 && cv[i] == floor(cv[i]); }
static void ap_err(char const *l1, char const *l2, int at) { eq_error(l1, l2, draw_form); if(at >= 0) line = at; }
/* "a", "a + d", "a + 8d" (k times d) */
static int ap_lin(char *t, int size, int ca, long k)
{
    int len = snprintf(t, size, ca == 2 ? "2a" : "a");
    if(k == 1) len += snprintf(t + len, size - len, "+d");
    else if(k) len += snprintf(t + len, size - len, "+%ldd", k);
    return len;
}
/* 0.5 for 1/2 (a decimal that ends, as the mark scheme writes it), else as it is */
static cx ap_dec(cx v)
{
    int64_t p, q;
    if(!c_rational(v, &p, &q) || q == 1) return v;
    int64_t r = q < 0 ? -q : q;
    while(r % 2 == 0) r /= 2;
    while(r % 5 == 0) r /= 5;
    return r == 1 ? c_flt((double)p / (double)q) : v;
}
static bool ap_same(cx x, cx y)
{
    double a = cas_eval(x, NULL), b = cas_eval(y, NULL);
    return isfinite(a) && isfinite(b) && fabs(a - b) <= 1e-9 * (1 + fabs(a));
}
/* "Sₙ = n/2(14 - 0.5(n - 1))" for the series a, d */
static void ap_sum_line(char L, cx a, cx d)
{
    char t[64];
    bool neg = cas_eval(d, NULL) < 0;
    cx m = neg ? cas_simplify(c_mul(c_int(-1), d)) : d;
    bool one = ap_same(m, c_int(1));     /* (n-1), not 1(n-1) */
    if(one) snprintf(t, sizeof t, "%c" SUBN "=\x01n\x02" "2\x03(\x06" "0%c(n-1))", L, neg ? '-' : '+');
    else snprintf(t, sizeof t, "%c" SUBN "=\x01n\x02" "2\x03(\x06" "0%c\x06" "1(n-1))", L, neg ? '-' : '+');
    cas_work_text("", t, (cx[]){ cas_simplify(c_mul(c_int(2), a)), ap_dec(m) }, 2);
}

/* 1: solved (lines logged, the result); 0: on to the Formula Solver; -1: an error was shown */
static int ap_two(void)
{
    bool gA = ap_given(AP_A), gD = ap_given(AP_D), gN = ap_given(AP_N), gU = ap_given(AP_U), gS = ap_given(AP_S);
    bool gM = ap_given(AP_M), gB = ap_given(AP_B), gC = ap_given(AP_C);
    if(gS && !gM && gN && gU) { ap_err("Missing Value", "Sum S" SUBN ": n", AP_M); return -1; }    /* (never the term's n) */
    bool two = gM && ((gN && cv[AP_N] != cv[AP_M]) || (!gN && gU));
    if(!two && !gB && !gC) return 0;
    if(gB != gC) { ap_err("Missing Value", gB ? "2nd series d" : "2nd series a", gB ? AP_C : AP_B); return -1; }
    if(two && !gN) { ap_err("Missing Value", "nth term: n", AP_N); return -1; }
    if(gN && !ap_whole(AP_N)) { ap_err("Range ERROR", "nth term: n: a whole number", AP_N); return -1; }
    if(gM && !ap_whole(AP_M)) { ap_err("Range ERROR", "Sum S" SUBN ": n: a whole number", AP_M); return -1; }
    if(!cas_init(0, 0, 0)) { ap_err("Memory ERROR", NULL, -1); return -1; }
    cas_reset();
    cas_work_reset();
    letter_ans = -1;
    cx a = gA ? field_cx(AP_A) : 0, d = gD ? field_cx(AP_D) : 0;
    if((gA && !a) || (gD && !d)) { ap_err("Syntax ERROR", "Check a and d", -1); return -1; }
    if(c_has_float(a ? a : c_int(0)) || c_has_float(d ? d : c_int(0))) { /* (a decimal typed: kept as typed) */ }
    char t[100];
    long p = gN ? (long)cv[AP_N] : 0, q = gM ? (long)cv[AP_M] : 0;
    bool solved_ad = false;
    if(two) {
        cx u = gU ? field_cx(AP_U) : 0, S = gS ? field_cx(AP_S) : 0;
        if((gU && !u) || (gS && !S)) { ap_err("Syntax ERROR", "Check each field", -1); return -1; }
        if(gU && gS) {
            /* the term: a + (p-1)d = u; the sum: q/2(2a + (q-1)d) = S */
            int len = snprintf(t, sizeof t, "u");
            len += sub_num(t + len, sizeof t - len, (int)p);
            len += snprintf(t + len, sizeof t - len, "=");
            len += ap_lin(t + len, sizeof t - len, 1, p - 1);
            snprintf(t + len, sizeof t - len, "=\x06" "0");
            cas_work_text("", t, &u, 1);
            len = snprintf(t, sizeof t, "S");
            len += sub_num(t + len, sizeof t - len, (int)q);
            if(q == 1) snprintf(t + len, sizeof t - len, "=a=\x06" "0");
            else {
                len += snprintf(t + len, sizeof t - len, "=\x01%ld\x02" "2\x03(", q);
                len += ap_lin(t + len, sizeof t - len, 2, q - 1);
                snprintf(t + len, sizeof t - len, ")=\x06" "0");
            }
            cas_work_text("", t, &S, 1);
            int ca = q % 2 ? 1 : 2;             /* odd q: a + (q-1)/2 d = S/q; even: 2a + (q-1)d = 2S/q */
            long cd = ca == 1 ? (q - 1) / 2 : q - 1;
            cx r2 = cas_simplify(c_div(c_mul(c_int(ca), S), c_int(q)));
            if(q > 1) { ap_lin(t, sizeof t, ca, cd); strcat(t, "=\x06" "0"); cas_work_text("", t, &r2, 1); }
            cx r1 = u;
            if(ca == 2) {
                r1 = cas_simplify(c_mul(c_int(2), u));
                ap_lin(t, sizeof t, 2, 2 * (p - 1)); strcat(t, "=\x06" "0"); cas_work_text("", t, &r1, 1);
            }
            long c = cd - ca * (p - 1);
            cx rhs = cas_simplify(c_sub(r2, r1));
            if(!rhs || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check each field", -1); return -1; }
            if(c == 0) {
                if(ap_same(rhs, c_int(0))) ap_err("Not enough values", "The term and the sum give\nthe same equation", -1);
                else ap_err("No Solution", "The term and the sum\ndon't fit together", -1);
                return -1;
            }
            if(c != 1) {
                if(c == -1) snprintf(t, sizeof t, "-d=\x06" "0");
                else snprintf(t, sizeof t, "%ldd=\x06" "0", c);
                cas_work_text("", t, &rhs, 1);
            }
            cx d2 = cas_simplify(c_div(rhs, c_int(c)));
            cx a2 = cas_simplify(c_sub(u, c_mul(c_int(p - 1), d2)));
            cas_work_text("", "d=\x06" "0", &d2, 1);
            cas_work_text("", "a=\x06" "0", &a2, 1);
            if((a && !ap_same(a, a2)) || (d && !ap_same(d, d2))) {
                ap_err("No Solution", a && !ap_same(a, a2) ? "First term a doesn't fit\nthe term and the sum" : "Difference d doesn't fit\nthe term and the sum", -1);
                return -1;
            }
            a = a2; d = d2;
            solved_ad = true;
        }
        else if(a && d) {
            /* a and d known: the term and the sum at their own n */
            letter_ans = cas_work_n();
            int len = snprintf(t, sizeof t, "u");
            len += sub_num(t + len, sizeof t - len, (int)p);
            len += snprintf(t + len, sizeof t - len, "=");
            len += ap_lin(t + len, sizeof t - len, 1, p - 1);
            snprintf(t + len, sizeof t - len, "=\x06" "0");
            cx uv = cas_simplify(c_add(a, c_mul(c_int(p - 1), d)));
            cas_work_text("", t, &uv, 1);
            len = snprintf(t, sizeof t, "S");
            len += sub_num(t + len, sizeof t - len, (int)q);
            len += snprintf(t + len, sizeof t - len, "=\x01%ld\x02" "2\x03(", q);
            len += ap_lin(t + len, sizeof t - len, 2, q - 1);
            snprintf(t + len, sizeof t - len, ")=\x06" "0");
            cx sv = cas_simplify(c_mul(c_rat(q, 2), c_add(c_mul(c_int(2), a), c_mul(c_int(q - 1), d))));
            cas_work_text("", t, &sv, 1);
            if((gU && !ap_same(field_cx(AP_U), uv)) || (gS && !ap_same(field_cx(AP_S), sv))) {
                ap_err("No Solution", gU && !ap_same(field_cx(AP_U), uv) ? "nth term doesn't fit\na and d" : "Sum S" SUBN " doesn't fit\na and d", -1);
                return -1;
            }
            if(!gB) goto done;
        }
        else {
            ap_err("Not enough values", !gU && !gS ? "Fill in nth term=\nand Sum S" SUBN "=" : !gU ? "Fill in nth term=" : "Fill in Sum S" SUBN "=", !gU ? AP_U : AP_S);
            return -1;
        }
    }
    if(gB) {
        if(!a || !d) {
            ap_err("Missing Value", !a && !d ? "First term a and\nDifference d" : !a ? "First term a" : "Difference d", !a ? AP_A : AP_D);
            return -1;
        }
        cx b = field_cx(AP_B), c = field_cx(AP_C);
        if(!b || !c) { ap_err("Syntax ERROR", "Check the 2nd series", -1); return -1; }
        letter_mid = cas_work_n();      /* NOV4FIX3: this part's method under its answer, the a and d lines after */
        ap_sum_line('S', a, d);
        ap_sum_line('T', b, c);
        if(ap_same(d, c)) {
            letter_ans = cas_work_n();
            if(ap_same(a, b)) cas_work("S" SUBN "=T" SUBN " for every n", 0);
            else { cas_work("S" SUBN "=T" SUBN " only at n=0:", 0); cas_work("no n>0 makes them equal", 0); }
            goto done;
        }
        /* n/2(2a + (n-1)d) = n/2(2b + (n-1)c): n = 0, or n = 1 + 2(b - a)/(d - c) */
        cx n = cas_simplify(c_add(c_int(1), c_div(c_mul(c_int(2), c_sub(b, a)), c_sub(d, c))));
        if(!n || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check the 2nd series", -1); return -1; }
        double nv = cas_eval(n, NULL);
        bool whole = isfinite(nv) && fabs(nv - round(nv)) < 1e-9;
        if(whole) n = c_int((int64_t)round(nv));
        else n = ap_dec(n);
        if(whole && round(nv) == 0) cas_work("S" SUBN "=T" SUBN ": n=0", 0);
        else cas_work_text("", "S" SUBN "=T" SUBN ": n=0 or n=\x06" "0", &n, 1);
        cas_work("n=0 rejected", 0);    /* NOV4FIX3: on two rows (one was cut off at the right edge) */
        cas_work("(no terms)", 0);
        if(whole && nv >= 1) { letter_ans = cas_work_n(); cas_work_text("", "n=\x06" "0", &n, 1); }
        else {
            if(whole && nv < 0) { cas_work_text("", "n=\x06" "0 rejected", &n, 1); cas_work("(no terms)", 0); }
            letter_ans = cas_work_n();
            if(whole) cas_work("No n>0 makes", 0);
            else { cas_work("n is no whole number:", 0); cas_work("no n makes", 0); }
            cas_work("S" SUBN "=T" SUBN, 0);
        }
        goto done;
    }
    if(solved_ad) {
        letter_ans = cas_work_n();
        cas_work_text("", "First term a=\x06" "0", &a, 1);
        cas_work_text("", "Difference d=\x06" "0", &d, 1);
    }
done:
    take_work();
    letter_res = sym_result = true;
    for(int i = 0; i < form->nf; i++) asked[i] = 0;
    res_first = 0;
    nsols = 1;
    sol_at = 0;
    return 1;
}

/* NOV4FIX3: Arithmetic Series with a Σ and letters (AQA 7357/1 Jun20 Q10b: the sum from r=10 to 100 of (br+c) is
   7735; "the 40th term is 4 times the 2nd term"): the Σ term's other letters are unknown constants. a, d and n from
   the Σ ("a=10b+c, d=b", "n=100-10+1=91"), the sum ("S=91/2(2(10b+c)+90b)=7735", "91(55b+c)=7735", "55b+c=85"),
   the term ("u₄₀=a+39d=49b+c", "u₂=a+d=11b+c", "49b+c=4(11b+c)", "5b-3c=0"), then "b=3/2, c=5/2". "nth term"
   also takes another term as the question says it: 4u2 (4 ALPHA 1 2, shown 4u₂); without a Σ, a and d are the
   unknowns. One fact short: the lines so far and which rows to fill. The lines are the result, as ap_two's. */
/* a digit's value + 1 (0: none): plain, or a subscript */
static int ap_digit(uint16_t c)
{
    if(c >= '0' && c <= '9') return c - '0' + 1;
    if(c == 0xE5D1) return 2;
    if((c >> 8) == 0xE7 && (c & 0xFF) >= '0' && (c & 0xFF) <= '9') return (c & 0xFF) - '0' + 1;
    return 0;
}
/* the field holds k u_q (4u2, 4u₂, u12): *k, *q; mark: written as u and subscript digits */
static bool ap_uk(expr_t *e, bool mark, double *k, int *q)
{
    if(!e) return false;
    int i = 0, n = e->n, nl = 0;
    char num[16];
    while(i < n && nl < 15 && e->it[i].kind == IT_CHAR && ((e->it[i].code >= '0' && e->it[i].code <= '9') || e->it[i].code == '.')) num[nl++] = (char)e->it[i++].code;
    num[nl] = 0;
    if(nl && i < n && e->it[i].kind == IT_CHAR && e->it[i].code == 0xA9) i++;
    if(i >= n || e->it[i].kind != IT_CHAR || (e->it[i].code != 'U' && e->it[i].code != 'u')) return false;
    int at = i++, v = 0, nd = 0;
    for(; i < n; i++) {
        int g = e->it[i].kind == IT_CHAR ? ap_digit(e->it[i].code) : 0;
        if(!g || nd >= 6) return false;
        v = v * 10 + g - 1;
        nd++;
    }
    if(!nd || v < 1) return false;
    if(k) *k = nl ? atof(num) : 1;
    if(q) *q = v;
    if(mark) {
        e->it[at].code = 'u';
        for(int j = at + 1; j < n; j++) { int g = ap_digit(e->it[j].code) - 1; e->it[j].code = g == 1 ? 0xE5D1 : (uint16_t)(0xE700 | ('0' + g)); }
    }
    return true;
}
/* a leading minus (-3c, -2): written as "- 3c" */
static bool ap_neg(cx v)
{
    int64_t p, q;
    if(!v) return false;
    if(c_type(v) == C_MUL && c_n(v)) return ap_neg(c_arg(v, 0));
    if(c_rational(v, &p, &q)) return p < 0;
    if(c_type(v) == C_FLT) return c_float(v) < 0;
    return false;
}
static int64_t ap_gcd(int64_t a, int64_t b) { if(a < 0) a = -a; if(b < 0) b = -b; while(b) { int64_t t = a % b; a = b; b = t; } return a; }
/* e (= 0) as co[0] s0 + co[1] s1 + k0 in numbers; false: not that */
static bool ap_coef(cx e, int const *unk, int nu, cx *co, cx *k0)
{
    cx z = e;
    for(int j = 0; j < nu; j++) z = cas_subst(z, unk[j], c_int(0));
    *k0 = cas_simplify(z);
    if(!*k0 || cas_error || !isfinite(cas_eval(*k0, NULL))) return false;
    cx back = *k0;
    for(int i = 0; i < nu; i++) {
        cx y = e;
        for(int j = 0; j < nu; j++) y = cas_subst(y, unk[j], c_int(i == j));
        co[i] = cas_simplify(c_sub(y, *k0));
        if(!co[i] || cas_error || !isfinite(cas_eval(co[i], NULL))) return false;
        back = c_add(back, c_mul(co[i], c_sym(unk[i])));
    }
    cx r = cas_simplify(c_sub(e, back));
    return r && !cas_error && ap_same(r, c_int(0));
}
/* "5b-3c=0": whole numbers, the first one positive (the equation to solve is the same) */
static void ap_eq_line(cx e, int const *unk, int nu)
{
    cx co[2], k0;
    if(!ap_coef(e, unk, nu, co, &k0)) { cas_work_text("", "\x06" "0=0", &e, 1); return; }
    int64_t L = 1, G = 0, p, q;
    bool rat = true;
    for(int i = 0; i <= nu && rat; i++) {
        cx v = i < nu ? co[i] : k0;
        if(!c_rational(v, &p, &q)) { rat = false; break; }
        if(q < 0) q = -q;
        if(q > 1 && L < 1000000) L = L / ap_gcd(L, q) * q;
    }
    cx sc = c_int(1);
    if(rat) {
        for(int i = 0; i <= nu; i++) { c_rational(i < nu ? co[i] : k0, &p, &q); G = ap_gcd(G, p * (L / (q < 0 ? -q : q))); }
        if(G) sc = c_rat(L, G);
    }
    int first = 0;
    while(first < nu - 1 && ap_same(co[first], c_int(0))) first++;
    if(cas_eval(co[first], NULL) < 0) sc = c_neg(sc);
    cx lhs = c_int(0);
    for(int i = 0; i < nu; i++) lhs = c_add(lhs, c_mul(cas_simplify(c_mul(co[i], sc)), c_sym(unk[i])));
    cx rhs = cas_simplify(c_neg(c_mul(k0, sc)));
    cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ cas_simplify(lhs), rhs }, 2);
}
/* "u₄₀=a+39d" (and "=49b+c" when show) */
static void ap_u_text(char *t, int size, long p)
{
    int len = snprintf(t, size, "u");
    len += sub_num(t + len, size - len, (int)p);
    len += snprintf(t + len, size - len, "=");
    ap_lin(t + len, size - len, 1, p - 1);
}

/* 1: solved (lines logged, the result); 0: no Σ and no 4u2: on to ap_two; -1: an error was shown */
static int ap_sigma(void)
{
    bool gT = cs[AP_T] != NULL, uk = ap_uk(cs[AP_U], false, NULL, NULL);
    if(!gT && !uk) return 0;
    bool gA = ap_given(AP_A), gD = ap_given(AP_D), gN = ap_given(AP_N), gU = ap_given(AP_U), gS = ap_given(AP_S), gM = ap_given(AP_M);
    if(ap_given(AP_B) || ap_given(AP_C)) { ap_err("Not available", gT ? "A \xe5\x51 with a 2nd series" : "4u2 with a 2nd series", AP_B); return -1; }
    if(gT && (gA || gD)) { ap_err("Too many values", "The \xe5\x51 gives a and d:\nclear them", gA ? AP_A : AP_D); return -1; }
    if(gU && !gN) { ap_err("Missing Value", "nth term: n", AP_N); return -1; }
    if(gN && !ap_whole(AP_N)) { ap_err("Range ERROR", "nth term: n: a whole number", AP_N); return -1; }
    if(gM && !ap_whole(AP_M)) { ap_err("Range ERROR", "Sum S" SUBN ": n: a whole number", AP_M); return -1; }
    if(!cas_init(0, 0, 0)) { ap_err("Memory ERROR", NULL, -1); return -1; }
    cas_reset();
    cas_work_reset();
    letter_ans = -1;
    char t[120], nb[2][2];
    cx a, d;
    int unk[2], nu = 0;
    long m = gM ? (long)cv[AP_M] : 0;
    if(gT) {
        ap_ctr_name();
        cx tt = field_cx(AP_T);
        if(!tt) { ap_err("Syntax ERROR", "Check the \xe5\x51 term", AP_T); return -1; }
        static int const pref[] = { 'N' - 'A', S_N, 'R' - 'A', S_R, 'K' - 'A' };
        int ns = -1;
        for(int i = 0; i < 5 && ns < 0; i++) if(!c_free_of(tt, pref[i])) ns = pref[i];
        if(ns < 0) { ap_err("No r in the \xe5\x51 term", "Type r with ALPHA 6", AP_T); return -1; }
        if(!ap_given(AP_TO)) { ap_err("Missing Value", ap_l[AP_TO], AP_TO); return -1; }
        double f = ap_given(AP_FR) ? cv[AP_FR] : 1, g = cv[AP_TO];
        if(!(f == floor(f) && g == floor(g) && fabs(f) <= 1e6 && fabs(g) <= 1e6)) {
            snprintf(t, sizeof t, "%s, %s:\nwhole numbers", ap_l[AP_FR], ap_l[AP_TO]);
            ap_err("Range ERROR", t, isnan(f) || f != floor(f) ? AP_FR : AP_TO);
            return -1;
        }
        if(g < f) { snprintf(t, sizeof t, "%s is less than\n%s", ap_l[AP_TO], ap_l[AP_FR]); ap_err("Range ERROR", t, AP_TO); return -1; }
        long n = (long)(g - f) + 1;
        if(gM && m != n) { ap_err("No Solution", "Sum S" SUBN ": n is not\nthe number of terms", AP_M); return -1; }
        m = n;
        a = cas_simplify(cas_subst(tt, ns, c_int((int64_t)f)));
        d = cas_simplify(c_sub(cas_subst(tt, ns, c_add(c_sym(ns), c_int(1))), tt));
        if(!a || !d || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check the \xe5\x51 term", AP_T); return -1; }
        if(!c_free_of(d, ns)) { snprintf(t, sizeof t, "term(%c+1)-term(%c)\nhas %c in it", ap_from[0], ap_from[0], ap_from[0]); ap_err("Not arithmetic", t, AP_T); return -1; }
        for(int s = 0; s < S_PI; s++)
            if(s != ns && !c_free_of(tt, s)) {
                if(nu == 2) { ap_err("Too many letters", "Two unknown constants\nat most", AP_T); return -1; }
                unk[nu++] = s;
            }
        cas_work_text("", "a=\x06" "0, d=\x06" "1", (cx[]){ a, d }, 2);
        if(f == 1) snprintf(t, sizeof t, "n=%ld", n);
        else snprintf(t, sizeof t, f < 0 ? "n=%ld-(%ld)+1=%ld" : "n=%ld-%ld+1=%ld", (long)g, (long)f, n);
        cas_work(t, 0);
    }
    else {
        cx A = gA ? field_cx(AP_A) : 0, D = gD ? field_cx(AP_D) : 0;
        if((gA && !A) || (gD && !D)) { ap_err("Syntax ERROR", "Check a and d", -1); return -1; }
        a = A ? A : c_sym('A' - 'A');
        d = D ? D : c_sym('D' - 'A');
        if(!A) unk[nu++] = 'A' - 'A';
        if(!D) unk[nu++] = 'D' - 'A';
    }
    bool show = gT || nu < 2;           /* (a and d both unknown: u₄₀=a+39d is all there is) */
    cx eq[2];
    int ne = 0;
    if(gS && !m) { ap_err("Missing Value", "Sum S" SUBN ": n", AP_M); return -1; }
    if(gS || (m && !nu)) {
        /* S=91/2(2(10b+c)+90b)=7735 */
        cx S = gS ? field_cx(AP_S) : 0;
        if(gS && !S) { ap_err("Syntax ERROR", "Check Sum S" SUBN, AP_S); return -1; }
        cx two_a = c_type(a) == C_ADD ? a : cas_simplify(c_mul(c_int(2), a));
        cx md = cas_simplify(c_mul(c_int(m - 1), d));
        bool neg = ap_neg(md);
        if(neg) md = cas_simplify(c_neg(md));
        cx sum = cas_simplify(c_mul(c_rat(m, 2), c_add(c_mul(c_int(2), a), c_mul(c_int(m - 1), d))));
        if(!sum || !md || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check each field", -1); return -1; }
        int len = snprintf(t, sizeof t, "S");
        if(!gT) len += sub_num(t + len, sizeof t - len, (int)m);
        if(m == 1) snprintf(t + len, sizeof t - len, "=a=\x06" "2");
        else snprintf(t + len, sizeof t - len, gT ? "=\x01%ld\x02" "2\x03(%s%c\x06" "1)" : "=\x01%ld\x02" "2\x03(%s%c\x06" "1)=\x06" "2", m, c_type(a) == C_ADD ? "2(\x06" "0)" : "\x06" "0", neg ? '-' : '+');
        bool wrap = gT && m != 1;       /* (with a Σ the line is too wide for one row: its value on the next) */
        if(!nu) {
            if(gS && !ap_same(sum, S)) { ap_err("No Solution", "Sum S" SUBN " doesn't fit\nthe series", AP_S); return -1; }
            if(!gS && !gN) letter_ans = cas_work_n();
            cas_work_text("", t, (cx[]){ two_a, md, gS ? S : sum }, 3);
            if(wrap) cas_work_text("", "=\x06" "0", gS ? &S : &sum, 1);
        }
        else {
            cas_work_text("", t, (cx[]){ two_a, md, S }, 3);
            if(wrap) cas_work_text("", "=\x06" "0", &S, 1);
            long fct = m % 2 ? m : m / 2;       /* 91(55b+c)=7735, 55b+c=85 */
            cx inner = m % 2 ? cas_simplify(c_add(a, c_mul(c_rat(m - 1, 2), d))) : cas_simplify(c_add(c_mul(c_int(2), a), c_mul(c_int(m - 1), d)));
            cx rr = cas_simplify(c_div(S, c_int(fct)));
            if(!inner || !rr || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check each field", -1); return -1; }
            if(fct != 1) { snprintf(t, sizeof t, "%ld(\x06" "0)=\x06" "1", fct); cas_work_text("", t, (cx[]){ inner, S }, 2); }
            cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ inner, rr }, 2);
            eq[ne++] = c_sub(inner, rr);
        }
    }
    if(gN) {
        long p = (long)cv[AP_N];
        cx up = cas_simplify(c_add(a, c_mul(c_int(p - 1), d)));
        if(!up || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check each field", -1); return -1; }
        ap_u_text(t, sizeof t, p);
        if(show) strcat(t, "=\x06" "0");
        if(uk) {
            double kd;
            int q;
            ap_uk(cs[AP_U], false, &kd, &q);
            cx k = exact_of(kd);
            cx uq = cas_simplify(c_add(a, c_mul(c_int(q - 1), d)));
            if(!k || !uq || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check nth term", AP_U); return -1; }
            cas_work_text("", t, &up, 1);
            ap_u_text(t, sizeof t, q);
            if(show) strcat(t, "=\x06" "0");
            cas_work_text("", t, &uq, 1);
            bool one = ap_same(k, c_int(1));
            if(one) cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ up, uq }, 2);
            else if(c_type(uq) == C_ADD) cas_work_text("", "\x06" "0=\x06" "1(\x06" "2)", (cx[]){ up, k, uq }, 3);
            else cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ up, cas_simplify(c_mul(k, uq)) }, 2);
            cx e = c_sub(up, c_mul(k, uq));
            if(nu) { ap_eq_line(e, unk, nu); eq[ne++] = e; }
            else if(!ap_same(cas_simplify(e), c_int(0))) { ap_err("No Solution", "nth term doesn't fit\nthe series", AP_U); return -1; }
        }
        else if(gU) {
            cx u = field_cx(AP_U);
            if(!u) { ap_err("Syntax ERROR", "Check nth term", AP_U); return -1; }
            if(!nu) {
                if(!ap_same(up, u)) { ap_err("No Solution", "nth term doesn't fit\nthe series", AP_U); return -1; }
                cas_work_text("", t, &up, 1);
            }
            else if(show) { cas_work_text("", t, &up, 1); cas_work_text("", "\x06" "0=\x06" "1", (cx[]){ up, u }, 2); eq[ne++] = c_sub(up, u); }
            else { strcat(t, "=\x06" "0"); cas_work_text("", t, &u, 1); eq[ne++] = c_sub(up, u); }
        }
        else {
            if(!nu) letter_ans = cas_work_n();      /* the term asked for */
            cas_work_text("", t, &up, 1);
        }
    }
    if(nu) {
        char const *n0 = letter_name(unk[0], nb[0]), *n1 = nu > 1 ? letter_name(unk[1], nb[1]) : "";
        if(ne < nu) {
            snprintf(t, sizeof t, "To find %s%s%s:", n0, nu > 1 ? " and " : "", n1);
            cas_work(t, 0);
            if(!gS) cas_work(gN ? "fill in Sum S" SUBN : "fill in Sum S" SUBN " or", 0);
            if(!gN) { cas_work(gS ? "fill in nth term: n" : "nth term: n", 0); cas_work("and nth term", 0); }
            else if(!gU) cas_work("fill in nth term", 0);
            goto done;
        }
        cx M[2][2], R[2], x[2];
        for(int i = 0; i < ne; i++) {
            cx k0;
            if(!ap_coef(eq[i], unk, nu, M[i], &k0)) { ap_err("Can't Solve", "The facts are not\nlinear in the letters", -1); return -1; }
            R[i] = cas_simplify(c_neg(k0));
        }
        if(nu == 1) {
            int i = ap_same(M[0][0], c_int(0)) && ne > 1 ? 1 : 0;
            if(ap_same(M[i][0], c_int(0))) { ap_err("Not enough values", "The facts don't give\nthe letter", -1); return -1; }
            x[0] = cas_simplify(c_div(R[i], M[i][0]));
            if(ne > 1 && !ap_same(cas_simplify(c_mul(M[1 - i][0], x[0])), R[1 - i])) { ap_err("No Solution", "The facts don't fit\ntogether", -1); return -1; }
        }
        else {
            cx det = cas_simplify(c_sub(c_mul(M[0][0], M[1][1]), c_mul(M[0][1], M[1][0])));
            if(!det || ap_same(det, c_int(0))) {
                bool same = ap_same(cas_simplify(c_sub(c_mul(M[0][0], R[1]), c_mul(M[1][0], R[0]))), c_int(0))
                         && ap_same(cas_simplify(c_sub(c_mul(M[0][1], R[1]), c_mul(M[1][1], R[0]))), c_int(0));
                if(same) ap_err("Not enough values", "The two facts give\nthe same equation", -1);
                else ap_err("No Solution", "The facts don't fit\ntogether", -1);
                return -1;
            }
            x[0] = cas_simplify(c_div(c_sub(c_mul(R[0], M[1][1]), c_mul(R[1], M[0][1])), det));
            x[1] = cas_simplify(c_div(c_sub(c_mul(M[0][0], R[1]), c_mul(M[1][0], R[0])), det));
        }
        if(!x[0] || (nu > 1 && !x[1]) || cas_error) { cas_error = 0; ap_err("Math ERROR", "Check each field", -1); return -1; }
        letter_ans = cas_work_n();
        if(gT) {
            snprintf(t, sizeof t, nu > 1 ? "%s=\x06" "0, %s=\x06" "1" : "%s=\x06" "0", n0, n1);
            cas_work_text("", t, x, nu);
        }
        else
            for(int i = 0; i < nu; i++)
                cas_work_text("", unk[i] == 'A' - 'A' ? "First term a=\x06" "0" : "Difference d=\x06" "0", &x[i], 1);
    }
done:
    take_work();
    letter_res = sym_result = true;
    for(int i = 0; i < form->nf; i++) asked[i] = 0;
    res_first = 0;
    nsols = 1;
    sol_at = 0;
    return 1;
}

/* NOV3FIX1: ap_m_only: the sum's n given alone: no nth term, no S=n/2(a+l) line */
static bool execute(void)
{
    int n, rc;
    xf_why_eq = -1;
    xf_partial = true;
    bool letters = false;
    letter_res = false;
    letter_mid = 0;
    free_results();
    for(int i = 0; i < work_n; i++) m2_free(work_rows[i]);
    free(work_rows);
    work_rows = NULL;
    work_n = 0;
    work_joined = false;
    terms_only = false;
    if(form->f == ap_f) {               /* NOV2FIX2: the terms fill a and d first */
        char const *why = terms_run();
        if(why) { eq_error(why, NULL, draw_form); return false; }
        int r = ap_sigma();              /* NOV4FIX3: a Σ, letters, a term as another term (4u2) */
        if(r == 0) r = ap_two();         /* NOV3FIX1: a fact for each n, the 2nd series */
        if(r < 0) return false;
        if(r > 0) return true;
    }
    if(form->f == gp_f) {               /* NOV2FIX1: the Σ term, then a letter inside a or r */
        if(!cas_init(0, 0, 0)) { eq_error("Memory ERROR", NULL, draw_form); return false; }
        cas_reset();
        cas_work_reset();
        if(gp_sigma() < 0) return false;
        if(gp_letter()) {
            take_work();
            sigma_row();
            letter_res = sym_result = true;
            for(int i = 0; i < form->nf; i++) asked[i] = 0;
            res_first = 0;
            nsols = 1;
            sol_at = 0;
            return true;
        }
        cas_work_reset();
    }
    double kv[XF_MAXF];                 /* NOV2FIX1: the input rows (XF_IN) as known 0s */
    for(int i = 0; i < form->nf; i++) kv[i] = form->f[i].range == XF_IN ? 0 : cv[i];
    /* NOV3FIX1: the sum's n given alone (no term): the n of the Solver's sum */
    bool m_only = ap_m_only = form->f == ap_f && !isnan(cv[AP_M]) && isnan(cv[AP_N]) && !cs[AP_N] && isnan(cv[AP_U]) && !cs[AP_U];
    if(m_only) kv[AP_N] = cv[AP_M];
    for(int i = 0; i < form->nf; i++) if(cs[i] && form->f[i].range != XF_IN) letters = true;
    sym_result = letters;
    /* G1: the solver works with P(X<x): a "greater than" value goes in as 1-p (and comes out so, below) */
    double kn[XF_MAXF];
    memcpy(kn, kv, sizeof kn[0] * form->nf);
    for(int i = 0; i < form->nf; i++) if(is_gt(i) && !isnan(kn[i])) kn[i] = 1 - kn[i];
    if(letters) {
        /* PG01: letters in a field: solved exactly, results drawn now
           (the CAS's trees live until its next reset) */
        static char buf[XF_MAXF][160];
        char const *txt[XF_MAXF] = { 0 };
        for(int i = 0; i < form->nf; i++) if(cs[i] && form->f[i].range != XF_IN) {
            int g = is_gt(i);               /* G1: 1-(p) */
            m2_to_ascii(cs[i], buf[i] + 3 * g, sizeof buf[i] - 4 * g);
            if(g) { memcpy(buf[i], "1-(", 3); strcat(buf[i], ")"); }
            txt[i] = buf[i];
        }
        uint16_t out[XF_SOLS][XF_MAXF];
        cas_work_reset();
        rc = xf_solve_sym(form - xf_forms, kn, txt, out, &n);
        bool only_exact = true;             /* UX4: exact values, no letters: the number search if this fails */
        for(int i = 0; i < form->nf; i++) if(cs[i] && isnan(kv[i])) only_exact = false;
        if(rc != XF_OK && only_exact) {
            sym_result = false;
            rc = xf_solve_any(form - xf_forms, kn, sols, &n);
            goto solved;
        }
        if(rc == XF_OK) take_work();
        if(rc == XF_OK)
            for(int k = 0; k < n; k++)
                for(int i = 0; i < form->nf; i++) {
                    if((cs[i] && form->f[i].range != XF_IN) || !isnan(kv[i])) continue;
                    if(!out[k][i]) { sols[k][i] = NAN; continue; }
                    if(is_gt(i)) { sols[k][i] = 1 - cas_eval(out[k][i], NULL); continue; }     /* G1: as a number */
                    res_e[k][i] = m2_new(NULL, 0, false);
                    cas_show_lower = true;
                    cas_show(out[k][i], res_e[k][i]);
                    cas_show_lower = false;
                    sols[k][i] = cas_eval(out[k][i], NULL);
                    if(!isfinite(sols[k][i]) && !any_fn(out[k][i]) && not_whole(out[k][i])) {     /* UX5: 48g/5 -> 9.6g on FORMAT (not with sin, cos: no help) */
                        cx d = cas_to_decimal(out[k][i]);
                        if(d && !cas_error) {
                            res_d[k][i] = m2_new(NULL, 0, false);
                            cas_show_lower = true;
                            cas_show(d, res_d[k][i]);
                            cas_show_lower = false;
                        }
                        cas_error = 0;
                    }
                }
    }
    else rc = xf_solve_any(form - xf_forms, kn, sols, &n);
solved:
    res_dec = false;
    if(rc == XF_OK) {
        for(int k = 0; k < n && !sym_result; k++)
            for(int i = 0; i < form->nf; i++) if(is_gt(i) && !isnan(sols[k][i])) sols[k][i] = 1 - sols[k][i];
        memcpy(asked, kv, sizeof asked[0] * form->nf);
        for(int i = 0; i < form->nf; i++) if(cs[i]) asked[i] = 0;     /* given, in letters */
        if(m_only) asked[AP_U] = 0;        /* NOV3FIX1: no nth term shown without its n */
        res_first = 0;
        nsols = n;
        sol_at = 0;
        return true;
    }
    /* NOV2FIX2: the terms given and nothing else to find from: their lines are the result */
    bool more = false;
    for(int i = AP_N; i < form->nf; i++) if(cs[i] || !isnan(cv[i])) more = true;
    if(form->f == ap_f && terms_n && !more) {
        memcpy(asked, cv, sizeof asked[0] * form->nf);
        for(int i = 0; i < XF_MAXF; i++) sols[0][i] = NAN;
        terms_only = true;
        sym_result = false;
        res_first = 0;
        nsols = 1;
        sol_at = 0;
        return true;
    }
    why_message(rc, n);
    return false;
}

/* Type on the lit line; first: the key pressed, or -1 to edit what is there.
   An empty line makes the field unknown. True: HOME */
static expr_t const *typing_e;          /* UX8: behind the field editor's popups */
static cursor_t const *typing_c;
static void draw_typing(void) { draw_form_with(typing_e, typing_c); }
static bool enter(int first)
{
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    char before[96] = "";
    typing_e = e;
    typing_c = &c;
    field_printed = true;               /* NOV0FIX1: printed notation (printed.c) */
    if(first >= 0) {
        field_type(&c, first, draw_typing);       /* UX8: the one field editor (catalog.h) */
        if(field_popup_key(first) && m2_empty(e)) { m2_free(e); field_printed = false; return false; }
    }
    else if(line < 0) {                 /* NOV2FIX2: the terms row */
        if(ap_terms) { m2_free(e); e = m2_copy(ap_terms, NULL, 0); c.e = e; c.pos = e->n; }
    }
    else if(cs[line]) {
        m2_free(e);
        e = m2_copy(cs[line], NULL, 0);
        c.e = e;
        c.pos = e->n;
    }
    else if(!isnan(cv[line])) {
        char t[32];
        ev_num_text(cv[line], 10, '\x87', t, sizeof t);
        if(!strchr(t, 'E')) {
            m2_insert_string(&c, t);
            m2_to_ascii(e, before, sizeof before);
        }
    }
    bool home = false;
    while(1) {
        draw_form_with(e, &c);
        dupdate();
        int k = key_wait();
        if((k == K_EXE || k == K_OK) && line < 0) {      /* NOV2FIX2: the terms: a and d filled from them */
            if(ap_terms) m2_free(ap_terms);
            ap_terms = NULL;
            terms_free();
            if(!m2_empty(e)) {
                pn_close(e);
                ap_terms = m2_copy(e, NULL, 0);
                char const *why = terms_run();
                if(why) { eq_error(why, NULL, draw_form); continue; }
                line = AP_A - 1;                /* NOV4FIX3: past the Σ rows, on a */
                if(terms_count == 1) line++;    /* one term: it was a; on to d */
            }
            line++;
            break;
        }
        if((k == K_EXE || k == K_OK) && form->f == ap_f && line == AP_U && ap_uk(e, true, NULL, NULL)) {
            if(cs[line]) m2_free(cs[line]);      /* NOV4FIX3: 4u2 shown 4u₂: another term */
            cs[line] = m2_copy(e, NULL, 0);
            cv[line] = NAN;
            line++;
            break;
        }
        if(k == K_EXE || k == K_OK) {
            if(m2_empty(e)) { cv[line] = NAN; if(cs[line]) m2_free(cs[line]); cs[line] = NULL; }
            else {
                char ascii[160];
                pn_close(e);            /* NOV0FIX1: printed notation, brackets closed */
                m2_to_ascii(e, ascii, sizeof ascii);
                /* letters (A-Z, x, theta, r) are symbols here, not variables */
                bool letters = false, exact = false;
                if(cas_init(0, 0, 0)) {
                    cas_reset();
                    cx p = cas_parse(ascii);
                    letters = p && !cas_error && xf_has_letters(p);
                    /* UX4: a value typed exactly (a root, pi, a fraction that is no short decimal) is kept as typed */
                    if(p && !cas_error && !letters && !c_has_float(p)) {
                        int64_t pn, qd;
                        if(!c_rational(p, &pn, &qd)) exact = c_type(p) != C_FLT && !any_fn(p);    /* (10 sin 15: a decimal) */
                        else {                  /* a fraction typed (3/4), or one that is no short decimal (1/3); 0.00015 is a decimal */
                            int64_t r = qd;
                            while(r % 2 == 0) r /= 2;
                            while(r % 5 == 0) r /= 5;
                            exact = qd > 1 && (r > 1 || strchr(ascii, '/'));
                        }
                    }
                }
                if(letters) {
                    if(cs[line]) m2_free(cs[line]);
                    cs[line] = m2_copy(e, NULL, 0);
                    cv[line] = NAN;
                    line++;
                    break;
                }
                if(exact) {
                    value_t keep = ev_ans;
                    expr_t *res = m2_new(NULL, 0, false);
                    int rc = ev_line(ascii, res);
                    m2_free(res);
                    double v = ev_ans.d;
                    if(rc == EV_OK && (ev_ans.im || ev_ans.kind)) rc = ev_ans.im ? EV_NONREAL : EV_SYNTAX;
                    ev_ans = keep;
                    if(rc == EV_OK && !isfinite(v)) rc = EV_MATH;
                    if(rc != EV_OK) { eq_error(ev_message(rc), NULL, draw_form); continue; }
                    if(cs[line]) m2_free(cs[line]);
                    cs[line] = m2_copy(e, NULL, 0);
                    cv[line] = v;               /* (the number search's value; the exact search reads cs) */
                    line++;
                    break;
                }
                if(cs[line]) { m2_free(cs[line]); cs[line] = NULL; before[0] = 0; }
                if(!before[0] || strcmp(ascii, before)) {   /* unchanged: kept exactly */
                    value_t keep = ev_ans;
                    double v;
                    expr_t *res = m2_new(NULL, 0, false);
                    int rc = ev_line(ascii, res);
                    m2_free(res);
                    if(rc == EV_OK && (ev_ans.im || ev_ans.kind)) rc = ev_ans.im ? EV_NONREAL : EV_SYNTAX;
                    v = ev_ans.d;
                    ev_ans = keep;
                    if(rc == EV_OK && !isfinite(v)) rc = EV_MATH;
                    if(rc != EV_OK) { eq_error(ev_message(rc), NULL, draw_form); continue; }
                    cv[line] = v;
                }
            }
            line++;
            break;
        }
        if(k == K_HOME) home = true;
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_AC) { m2_clear(e); c.e = e; c.pos = 0; continue; }
        typing_e = e;
        typing_c = &c;
        field_type(&c, k, draw_typing);
    }
    field_printed = false;
    m2_free(e);
    return home;
}

/* G1: OK on a probability row: "less than" or "greater than", picked from a list as on Distribution's
   Tail row (the value typed stays) */
static void pick_side(int i)
{
    char lt[32], gr[40];
    snprintf(lt, sizeof lt, "%s: less than", form->f[i].name);
    snprintf(gr, sizeof gr, "%s: greater than, exceeds", form->f[i].name);     /* "exceeds": AQA's word (Nov20 Q17(b)) */
    char *c = strchr(gr, '<');
    if(c) *c = '>';
    bool g = is_gt(i);
    popitem_t it[2] = { { lt, NULL, g ? 0 : POP_CHECK }, { gr, NULL, g ? POP_CHECK : 0 } };
    int r = popup_list("Probability", it, 2, g, draw_form);
    if(r < 0) return;
    int f = form - xf_forms;
    gt[f] = r ? gt[f] | 1u << i : gt[f] & ~(1u << i);
}

/* One form until it is left. True: HOME */
void xform_load(void), xform_save(void), xfb_load(void), xfb_save(void);     /* SAVE1: at the ends of this file and x_freebody.c */

static bool run_form(int which)
{
    form = &xf_forms[which];
    cv = val[which];
    cs = sym_e[which];
    if(!(filled >> which & 1)) {
        filled |= 1 << which;
        gt[which] = 0;
        for(int i = 0; i < form->nf; i++) {
            int d = form->f[i].def;
            cv[i] = d == XF_ZERO ? 0 : d == XF_NINE8 ? 9.8 : NAN;
        }
    }
    line = TOP_ROW;                     /* NOV2FIX2: Arithmetic Series opens on "First terms=" */
    off = 0;
    bool result = false;
    key_wait_release();
    while(1) {
        if(result) draw_result();
        else draw_form();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); continue; }
        if(result) {
            if(k == K_BACK || k == K_PREVTAB) result = false;
            if(k == K_FORMAT) {
                /* UX4: an exact result: exact <-> decimal; else (numbers, letters) its Working */
                bool any = false;
                for(int i = 0; i < form->nf; i++)
                    if(isnan(asked[i]) && res_e[sol_at][i] && (isfinite(sols[sol_at][i]) || res_d[sol_at][i])) any = true;
                if(sym_result && any) res_dec = !res_dec;
                else if(can_work()) show_work();
                continue;
            }
            if(k == K_TOOLS) { tools_menu(true); continue; }
            if(k == K_UP && res_first) res_first--;
            if(k == K_DOWN && res_more) res_first++;
            if(k == K_LEFT) sol_at = (sol_at + nsols - 1) % nsols;
            if(k == K_RIGHT) sol_at = (sol_at + 1) % nsols;
            continue;
        }
        if(k == K_BACK || k == K_PREVTAB) return false;
        if(k == K_TOOLS) { tools_menu(false); continue; }
        int top = TOP_ROW;
        if(k == K_UP) line = line == top ? form->nf : line - 1;
        else if(k == K_DOWN) line = line == form->nf ? top : line + 1;
        else if(k == K_NEXTTAB) result = execute();
        else if(line == form->nf) {
            if(k == K_EXE || k == K_OK) result = execute();
        }
        else if(k == K_EXE) line++;            /* UX8: one EXE flow: EXE moves down (the last field to Execute) */
        else if((k == K_DEL || k == K_AC) && line < 0) { if(ap_terms) m2_free(ap_terms); ap_terms = NULL; terms_free(); }
        else if(k == K_DEL || k == K_AC) { cv[line] = NAN; if(cs[line]) m2_free(cs[line]); cs[line] = NULL; }
        else if(k == K_OK && line >= 0 && form->f[line].range == XF_PROB) pick_side(line);     /* G1 (RIGHT still edits) */
        else if(k == K_OK || k == K_RIGHT) { if(enter(-1)) return true; }
        else if(eq_types_something(k) || field_starts(k)) { if(enter(k)) return true; }
    }
}

bool x_formula_form(int which)
{
    xform_load();                   /* SAVE1 */
    bool home = run_form(which);
    xform_save();
    return home;
}

bool x_formula_menu(void (*behind)(void))
{
    /* two lists: Mechanics, Normal Distribution; BACK in one returns to them */
    /* (PG09's forms are a list of their own: the earlier lists and their keys stay as they were) */
    static popitem_t const cats[4] = { { "Mechanics", NULL, POP_CHEVRON },
        { "Normal Distribution", NULL, POP_CHEVRON }, { "Pure", NULL, POP_CHEVRON }, { "Further Mechanics", NULL, POP_CHEVRON } };
    static int const first_of[4] = { 0, XF_NMECH, XF_PURE, XF_MORE }, count_of[4] = { XF_NMECH, XF_PURE - XF_NMECH, XF_MORE - XF_PURE, XF_NFORMS - XF_MORE };
    static char const *const title_of[4] = { "Formula Solver > Mechanics", "Formula Solver > Normal", "Formula Solver > Pure", "Formula Solver > Further" };
    static int last_cat, last[4];
    bool home = false;
    popup_whole_frame = true;
    while(1) {
        int c = popup_list("Formula Solver", cats, 4, last_cat, behind);
        if(c < 0) break;
        last_cat = c;
        int first = first_of[c], n = count_of[c];
        popitem_t it[XF_NFORMS + 1];
        for(int i = 0; i < n; i++) it[i] = (popitem_t){ xf_forms[first + i].menu, NULL, 0 };
        if(c == 0) it[n] = (popitem_t){ "Free Body", NULL, 0 };       /* PG03: x_freebody.c */
        int r = popup_list(title_of[c], it, n + (c == 0), last[c], behind);
        if(r < 0) continue;
        last[c] = r;
        popup_whole_frame = false;
        if(c == 0 && r == n) { xfb_load(); home = x_freebody(); xfb_save(); return home; }     /* SAVE1 */
        xform_load();
        home = run_form(first + r);
        xform_save();
        return home;
    }
    popup_whole_frame = false;
    return home;
}


//--- SAVE1: the forms' values in CG100P.VAR (an extra: always kept) ---------------------
/* Every form's typed values (a number, or the letters typed: then NAN and the
   expression) and which forms have been filled with their defaults. Read the
   first time a form opens, written each time one is left. */
#include "vars.h"
#define XF_STATE 4         /* NOV2FIX1: 2: Geometric has two more rows; NOV4FIX3: 3: Arithmetic has three Σ rows first;
                              G1: 4 adds the probability rows' "greater than" bits */
static bool xf_loaded;

void xform_save(void)
{
    if(!xf_loaded) return;
    vpack_t w;
    vp_begin(&w, XF_STATE);
    vp_u8(&w, XF_NFORMS); vp_u8(&w, XF_MAXF);
    vp_i32(&w, (int32_t)filled);
    for(int f = 0; f < XF_NFORMS; f++)
        for(int i = 0; i < XF_MAXF; i++) { vp_d(&w, val[f][i]); vp_expr(&w, sym_e[f][i]); }
    for(int f = 0; f < XF_NFORMS; f++) vp_u16(&w, gt[f]);
    vp_end(&w, VA_APP_XFORM);
}

void xform_load(void)
{
    if(xf_loaded) return;
    xf_loaded = true;
    vread_t r;
    int ver = XF_STATE;
    if(!vr_begin(&r, VA_APP_XFORM, ver) && !vr_begin(&r, VA_APP_XFORM, ver = 3) && !vr_begin(&r, VA_APP_XFORM, ver = 2)) return;
    if(vr_u8(&r) != XF_NFORMS || vr_u8(&r) != XF_MAXF) return;
    uint32_t fl = (uint32_t)vr_i32(&r);
    double *v = malloc(sizeof val);
    expr_t **e = calloc(XF_NFORMS * XF_MAXF, sizeof *e);
    if(!v || !e) { free(v); free(e); return; }
    for(int k = 0; k < XF_NFORMS * XF_MAXF && !r.bad; k++) { v[k] = vr_d(&r); e[k] = vr_expr(&r); }
    uint16_t g[XF_NFORMS] = { 0 };
    for(int f = 0; ver >= 4 && f < XF_NFORMS; f++) g[f] = vr_u16(&r);
    if(!vr_done(&r)) {
        for(int k = 0; k < XF_NFORMS * XF_MAXF; k++) if(e[k]) m2_free(e[k]);
        free(v); free(e);
        return;
    }
    filled = fl;
    for(int f = 0; ver == 2 && f < XF_NFORMS; f++)        /* NOV4FIX3: Arithmetic's rows moved down 3 */
        if(xf_forms[f].f == ap_f)
            for(int i = XF_MAXF - 1; i >= 0; i--) {
                v[f * XF_MAXF + i] = i >= 3 ? v[f * XF_MAXF + i - 3] : NAN;
                if(i >= XF_MAXF - 3 && e[f * XF_MAXF + i]) m2_free(e[f * XF_MAXF + i]);
                e[f * XF_MAXF + i] = i >= 3 ? e[f * XF_MAXF + i - 3] : NULL;
            }
    memcpy(gt, g, sizeof gt);
    for(int f = 0; f < XF_NFORMS; f++)
        for(int i = 0; i < XF_MAXF; i++) {
            val[f][i] = v[f * XF_MAXF + i];
            if(sym_e[f][i]) m2_free(sym_e[f][i]);
            sym_e[f][i] = e[f * XF_MAXF + i];
        }
    free(v); free(e);
}

#endif
