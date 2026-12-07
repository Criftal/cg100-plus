/* CG100+ (NOV2FIX3): Equation > Lines and Points. Coordinate geometry from what the question gives:
   Point A, Point B (typed (x,y)), Line 1, Line 2 (typed as printed: 5x+3y=15, y=2x-1, x=3), any of
   them empty. From what is filled:
     A and B          midpoint, gradient, length, the line AB, the perpendicular bisector
     a line alone     its gradient, where it meets the y-axis and the x-axis
     two lines        parallel (and the distance between them) or where they meet
     a point, a line  the closest point on the line (the foot of the perpendicular), the distance
   Each with the lines a student writes (the Working), exact: fractions and surds.
   (AQA 7357/1 Jun22 Q8a, Jun23 Q9a; critique nov2.) */

#include "cas.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#define ZERO c_int(0)
#define ONE c_int(1)
#define SY 24                           /* y: the letter Y, as ALPHA MINUS types it */

char const *cas_lines_why;
static cas_ans_t *ans;
static int nans, maxans;

static cx S(cx a) { return cas_simplify(a); }
static bool is0(cx a) { return c_is(a, 0); }
static bool neg(cx a) { return cas_eval(a, NULL) < 0; }

static void put(char const *lab, cx v, int work)
{
    if(nans >= maxans) return;
    snprintf(ans[nans].lab, sizeof ans[nans].lab, "%s", lab);
    ans[nans].v = v;
    ans[nans].work = work;
    nans++;
}
static cx pt(cx x, cx y) { return c_list((cx[]){ x, y }, 2); }

/* a Working line: Casio text with values (cas_work_text's marks) */
static char T[240];
static cx RF[CAS_WORK_REFS];
static int NR;
static void t0(void) { T[0] = 0; NR = 0; }
static void ts(char const *s) { size_t n = strlen(T); snprintf(T + n, sizeof T - n, "%s", s); }
static void tv(cx v) { if(NR >= CAS_WORK_REFS) return; char k[3] = { 6, (char)('0' + NR), 0 }; RF[NR++] = v; ts(k); }
static int tw(char const *lab) { cas_work_text(lab, T, RF, NR); t0(); return cas_work_n() - 1; }
/* " + v", or " - |v|" */
static void tplus(cx v) { if(neg(v)) { ts(" - "); tv(S(c_neg(v))); } else { ts(" + "); tv(v); } }
/* " - v" (a negative v in brackets: 12 - (-6)) */
static void tminus(cx v) { ts(" - "); tv(v); }
/* k then the letter: 1 and -1 not written */
static void tcoef(cx k, char const *v) { if(c_is(k, -1)) ts("-"); else if(!c_is(k, 1)) tv(k); ts(v); }
static void tpoint(cx x, cx y) { ts("("); tv(x); ts(", "); tv(y); ts(")"); }

//--- A line as a x + b y = c ------------------------------------------------------------------

typedef struct { cx a, b, c; } ln_t;

static int64_t gcd(int64_t a, int64_t b) { if(a < 0) a = -a; if(b < 0) b = -b; while(b) { int64_t t = a % b; a = b; b = t; } return a; }

/* whole numbers with no common factor, a > 0 (or a = 0 and b > 0) */
static void norm(ln_t *L)
{
    cx v[3] = { S(L->a), S(L->b), S(L->c) };
    int64_t p, q, den = 1, g = 0;
    bool rat = true;
    for(int i = 0; i < 3 && rat; i++) {
        if(!c_rational(v[i], &p, &q)) { rat = false; break; }
        if(den > 1000000 || q > 1000000) { rat = false; break; }
        den = den / gcd(den, q) * q;
    }
    if(rat) {
        for(int i = 0; i < 3; i++) { c_rational(v[i], &p, &q); g = gcd(g, p * (den / q)); }
        if(g) for(int i = 0; i < 3; i++) v[i] = S(c_mul(v[i], c_rat(den, g)));
    }
    if(neg(v[0]) || (is0(v[0]) && neg(v[1]))) for(int i = 0; i < 3; i++) v[i] = S(c_neg(v[i]));
    L->a = v[0]; L->b = v[1]; L->c = v[2];
}

/* the typed line (an equation in x and y), or false */
static bool line_of(cx rel, ln_t *L)
{
    if(!rel || c_type(rel) != C_REL || c_kind(rel) != R_EQ) return false;
    cx F = cas_subst(c_sub(c_arg(rel, 0), c_arg(rel, 1)), 23, c_sym(S_X));        /* X typed for x */
    F = cas_expand(F);
    if(cas_error || !F) return false;
    cx a = S(cas_diff(F, S_X)), b = S(cas_diff(F, SY));
    if(cas_error || cas_has_letter(a) || cas_has_letter(b)) return false;
    cx k = S(cas_subst(cas_subst(F, S_X, ZERO), SY, ZERO));
    if(cas_error || cas_has_letter(k)) return false;
    cx rest = S(c_sub(F, c_add(c_add(c_mul(a, c_sym(S_X)), c_mul(b, c_sym(SY))), k)));
    if(cas_error || !is0(rest) || (is0(a) && is0(b))) return false;
    L->a = a; L->b = b; L->c = S(c_neg(k));
    norm(L);
    return true;
}

/* "ax+by=c" (no spaces: it is also an answer, in the large font) */
static void tline(ln_t const *L)
{
    bool any = false;
    if(!is0(L->a)) { tcoef(L->a, "x"); any = true; }
    if(!is0(L->b)) {
        if(any) { ts(neg(L->b) ? "-" : "+"); tcoef(S(neg(L->b) ? c_neg(L->b) : L->b), "y"); }
        else tcoef(L->b, "y");
    }
    ts("=");
    tv(L->c);
}
/* "y = mx + k" */
static void tymx(cx m, cx k)
{
    ts("y = ");
    if(is0(m)) { tv(k); return; }
    tcoef(m, "x");
    if(!is0(k)) tplus(k);
}
/* "y - y1 = m(x - x1)" */
static void tslope(cx m, cx x1, cx y1)
{
    ts("y");
    if(!is0(y1)) tplus(S(c_neg(y1)));
    ts(" = ");
    if(is0(x1)) { if(is0(m)) ts("0"); else tcoef(m, "x"); return; }
    if(c_is(m, -1)) ts("-");
    else if(!c_is(m, 1)) tv(m);
    ts("(x");
    tplus(S(c_neg(x1)));
    ts(")");
}
/* the line through (x1, y1) with gradient m */
static ln_t through(cx m, cx x1, cx y1)
{
    ln_t L = { S(c_neg(m)), ONE, S(c_sub(y1, c_mul(m, x1))) };
    norm(&L);
    return L;
}
/* where two lines meet (D = 0: parallel) */
static bool meet(ln_t const *P, ln_t const *Q, cx *x, cx *y)
{
    cx D = S(c_sub(c_mul(P->a, Q->b), c_mul(Q->a, P->b)));
    if(is0(D)) return false;
    *x = S(c_div(c_sub(c_mul(P->c, Q->b), c_mul(Q->c, P->b)), D));
    *y = S(c_div(c_sub(c_mul(P->a, Q->c), c_mul(Q->a, P->c)), D));
    return true;
}
/* "Distance = sqrt((x2 - x1)^2 + (y2 - y1)^2) = sqrt(d2) = d": d */
static cx distance(char const *lab, char const *name, cx x1, cx y1, cx x2, cx y2, bool diffs)
{
    cx dx = S(c_sub(x2, x1)), dy = S(c_sub(y2, y1)), d2 = S(c_add(c_mul(dx, dx), c_mul(dy, dy))), d = S(c_sqrt(d2));
    t0();
    ts(name);
    ts(" = \x05");
    if(diffs) {
        /* the points put in, as the mark scheme writes them */
        ts("("); tv(x2); tminus(x1); ts(")\x04" "2\x03 + ("); tv(y2); tminus(y1); ts(")\x04" "2\x03\x03");
    }
    else { tv(dx); ts("\x04" "2\x03 + "); tv(dy); ts("\x04" "2\x03\x03"); }
    int64_t p, q;
    if(!c_rational(d, &p, &q)) { ts(" = \x05"); tv(d2); ts("\x03"); }
    ts(" = ");
    tv(d);
    tw(lab);
    return d;
}

//--- The four parts ----------------------------------------------------------------------

/* A and B: midpoint, gradient, length, the line, the perpendicular bisector */
static void two_points(cx const *A, cx const *B)
{
    cx x1 = A[0], y1 = A[1], x2 = B[0], y2 = B[1];
    cx mx = S(c_div(c_add(x1, x2), c_int(2))), my = S(c_div(c_add(y1, y2), c_int(2)));
    t0();
    ts("(\x01"); tv(x1); tplus(x2); ts("\x02" "2\x03, \x01"); tv(y1); tplus(y2); ts("\x02" "2\x03) = "); tpoint(mx, my);
    tw("Midpoint of AB:");
    put("Midpoint=", pt(mx, my), -1);
    cx dx = S(c_sub(x2, x1)), dy = S(c_sub(y2, y1)), m = 0;
    if(is0(dx)) {
        t0(); ts("x = "); tv(x1);
        put("Line AB:", 0, tw("A and B have the same x: AB is vertical, no gradient"));
    }
    else {
        m = S(c_div(dy, dx));
        t0(); ts("m = \x01"); tv(y2); tminus(y1); ts("\x02"); tv(x2); tminus(x1); ts("\x03 = "); tv(m);
        tw("Gradient of AB:");
        put("Gradient AB=", m, -1);
    }
    put("Length AB=", distance("Length of AB:", "AB", x1, y1, x2, y2, false), -1);
    if(m) {
        t0(); tslope(m, x1, y1); tw("Line AB (through A):");
        ln_t L = through(m, x1, y1);
        t0(); tline(&L);
        put("Line AB:", 0, tw(""));
        if(!is0(m)) { t0(); tymx(m, S(c_sub(y1, c_mul(m, x1)))); tw(""); }
    }
    /* the perpendicular bisector: through the midpoint, at right angles to AB */
    if(is0(dx)) {
        t0(); ts("y = "); tv(my);
        put("Perpendicular bisector:", 0, tw("AB is vertical: the perpendicular bisector is horizontal"));
    }
    else if(is0(m)) {
        t0(); ts("x = "); tv(mx);
        put("Perpendicular bisector:", 0, tw("AB is horizontal: the perpendicular bisector is vertical"));
    }
    else {
        cx mp = S(c_div(c_int(-1), m));
        t0(); ts("m = -1 \xb9 "); tv(m); ts(" = "); tv(mp); tw("Perpendicular gradient:");
        t0(); tslope(mp, mx, my); tw("Through the midpoint:");
        ln_t L = through(mp, mx, my);
        t0(); tline(&L);
        put("Perpendicular bisector:", 0, tw(""));
    }
}

/* "Line 1 gradient=", or "Gradient=" (one line: no name) */
static char *lab_of(char *out, int size, char const *name, char const *s)
{
    if(name) snprintf(out, size, "%s %s", name, s);
    else { snprintf(out, size, "%s", s); if(out[0] >= 'a' && out[0] <= 'z') out[0] -= 32; }
    return out;
}

/* a line alone: gradient, where it meets the axes */
static void one_line(ln_t const *L, char const *name, bool named)
{
    char lab[48];
    #define LAB(s) lab_of(lab, sizeof lab, named ? name : NULL, s)
    if(named) {
        snprintf(lab, sizeof lab, "%s: ", name);
        t0(); tline(L); put(lab, 0, tw(lab));
    }
    if(is0(L->b)) {
        t0(); ts("x = "); tv(S(c_div(L->c, L->a)));
        tw("Vertical line: no gradient");
        put(LAB("is vertical: no gradient"), 0, -1);
    }
    else {
        cx m = S(c_neg(c_div(L->a, L->b))), k = S(c_div(L->c, L->b));
        t0(); tymx(m, k); tw("Rearrange as y = mx + c:");
        t0(); ts("Gradient = "); tv(m); tw("");
        put(LAB("gradient="), m, -1);
    }
    /* the y-axis: x = 0 */
    if(is0(L->b)) put(is0(L->c) ? LAB("is the y-axis") : LAB("never meets the y-axis"), 0, -1);
    else {
        cx y = S(c_div(L->c, L->b));
        t0(); ts("x = 0: ");
        if(!c_is(L->b, 1)) { tcoef(L->b, "y"); ts(" = "); tv(L->c); ts(", "); }
        ts("y = "); tv(y); ts(": "); tpoint(ZERO, y);
        tw("Meets the y-axis where x = 0:");
        put(LAB("meets the y-axis at"), pt(ZERO, y), -1);
    }
    if(is0(L->a)) put(is0(L->c) ? LAB("is the x-axis") : LAB("never meets the x-axis"), 0, -1);
    else {
        cx x = S(c_div(L->c, L->a));
        t0(); ts("y = 0: ");
        if(!c_is(L->a, 1)) { tcoef(L->a, "x"); ts(" = "); tv(L->c); ts(", "); }
        ts("x = "); tv(x); ts(": "); tpoint(x, ZERO);
        tw("Meets the x-axis where y = 0:");
        put(LAB("meets the x-axis at"), pt(x, ZERO), -1);
    }
    #undef LAB
}

/* the point (px, py) and a line: the closest point on it (the foot of the perpendicular), the distance */
static void point_line(cx px, cx py, char const *pn, ln_t const *L, char const *ln, bool named, bool quiet)
{
    char lab[48];
    if(is0(S(c_sub(c_add(c_mul(L->a, px), c_mul(L->b, py)), L->c)))) {
        snprintf(lab, sizeof lab, "%s is on %s", pn, ln);
        t0(); tline(L); ts(" at "); tpoint(px, py); ts(": true");
        put(lab, 0, -1);
        tw(lab);
        return;
    }
    cx fx, fy;
    if(is0(L->b)) {
        fx = S(c_div(L->c, L->a)); fy = py;
        t0(); ts("y = "); tv(py); tw("The line is vertical, the perpendicular horizontal:");
    }
    else if(is0(L->a)) {
        fx = px; fy = S(c_div(L->c, L->b));
        t0(); ts("x = "); tv(px); tw("The line is horizontal, the perpendicular vertical:");
    }
    else {
        cx m = S(c_neg(c_div(L->a, L->b))), mp = S(c_div(c_int(-1), m));
        snprintf(lab, sizeof lab, "Gradient of %s:", ln);
        t0(); tymx(m, S(c_div(L->c, L->b))); ts(", m = "); tv(m); tw(lab);
        t0(); ts("m = -1 \xb9 "); tv(m); ts(" = "); tv(mp); tw("Perpendicular gradient:");
        snprintf(lab, sizeof lab, "The perpendicular through %s:", pn);
        t0(); tslope(mp, px, py); tw(lab);
        ln_t P = through(mp, px, py);
        t0(); tline(&P); tw("");
        meet(&P, L, &fx, &fy);
        snprintf(lab, sizeof lab, "Solve with %s:", ln);
        t0(); tline(L); tw(lab);
        t0(); ts("x = "); tv(fx); ts(", y = "); tv(fy); tw("");
    }
    if(!quiet) {
        if(named) snprintf(lab, sizeof lab, "Closest point to %s on %s:", pn, ln);
        else snprintf(lab, sizeof lab, "Closest point on the line:");
        t0(); tpoint(fx, fy); tw(lab);
        if(named) snprintf(lab, sizeof lab, "Closest to %s on %s=", pn, ln);
        else snprintf(lab, sizeof lab, "Closest point=");
        put(lab, pt(fx, fy), -1);
    }
    if(named) snprintf(lab, sizeof lab, "Distance %s to %s=", pn, ln);
    else snprintf(lab, sizeof lab, "Distance=");
    char wl[48];
    snprintf(wl, sizeof wl, "Distance from %s to the closest point:", pn);
    put(lab, distance(wl, "d", px, py, fx, fy, true), -1);
}

/* two lines: parallel (and the distance between) or where they meet */
static void two_lines(ln_t const *P, ln_t const *Q)
{
    cx x, y;
    if(meet(P, Q, &x, &y)) {
        t0(); tline(P); tw("Solve Line 1 and Line 2 together:");
        t0(); tline(Q); tw("");
        t0(); ts("x = "); tv(x); ts(", y = "); tv(y); tw("");
        put("The lines meet at", pt(x, y), -1);
        return;
    }
    bool same = is0(S(c_sub(c_mul(P->a, Q->c), c_mul(Q->a, P->c)))) && is0(S(c_sub(c_mul(P->b, Q->c), c_mul(Q->b, P->c))));
    if(same) { t0(); tline(P); put("Line 1 and Line 2 are the same line", 0, tw("The same line:")); return; }
    if(is0(P->b)) { t0(); ts("Both are vertical"); tw("Parallel:"); }
    else { t0(); ts("Gradient of both = "); tv(S(c_neg(c_div(P->a, P->b)))); tw("Parallel (the same gradient):"); }
    put("The lines are parallel", 0, -1);
    /* the distance between them: from a point on Line 1 (on an axis) to the closest point on Line 2 */
    cx px = ZERO, py = ZERO;
    if(!is0(P->b)) py = S(c_div(P->c, P->b)); else px = S(c_div(P->c, P->a));
    t0(); ts("P = "); tpoint(px, py); tw(is0(P->b) ? "A point on Line 1 (y = 0):" : "A point on Line 1 (x = 0):");
    int n0 = nans;
    point_line(px, py, "P", Q, "Line 2", false, true);
    if(nans > n0) snprintf(ans[nans - 1].lab, sizeof ans[nans - 1].lab, "Distance between them=");
}

static bool point_of(cx v, cx *o)
{
    if(!v || c_type(v) != C_LIST || c_n(v) != 2) return false;
    o[0] = S(c_arg(v, 0)); o[1] = S(c_arg(v, 1));
    return !cas_error && !cas_has_letter(o[0]) && !cas_has_letter(o[1]);
}

int cas_lines(cx const *p, cx const *l, cas_ans_t *out, int max, int *bad)
{
    ans = out; maxans = max; nans = 0;
    cas_lines_why = NULL;
    cx P[2][2];
    ln_t L[2];
    bool hp[2], hl[2];
    for(int i = 0; i < 2; i++) {
        hp[i] = p[i] != 0;
        hl[i] = l[i] != 0;
        if(hp[i] && !point_of(p[i], P[i])) { *bad = i; cas_lines_why = i ? "Point B: typed (x,y), e.g. (12,19)" : "Point A: typed (x,y), e.g. (-6,15)"; return -1; }
        if(hl[i] && !line_of(l[i], &L[i])) { *bad = 2 + i; cas_lines_why = "A straight line in x and y, e.g. 5x+3y=15"; return -1; }
    }
    int np = hp[0] + hp[1], nl = hl[0] + hl[1];
    if(!np && !nl) { *bad = 0; cas_lines_why = "Fill in a point or a line"; return -1; }
    if(np == 1 && !nl) { *bad = hp[0] ? 1 : 0; cas_lines_why = "Fill in a second point or a line"; return -1; }
    if(np == 2 && !is0(S(c_sub(P[0][0], P[1][0]))) + !is0(S(c_sub(P[0][1], P[1][1]))) == 0) { *bad = 1; cas_lines_why = "A and B are the same point"; return -1; }
    if(np == 2) two_points(P[0], P[1]);
    if(nl == 2) two_lines(&L[0], &L[1]);         /* first: what the question asks of two lines */
    if(!np) for(int i = 0; i < 2; i++) if(hl[i]) one_line(&L[i], i ? "Line 2" : "Line 1", nl == 2);
    bool many = np * nl > 1;
    for(int i = 0; i < 2; i++)
        for(int j = 0; j < 2; j++)
            if(hp[i] && hl[j]) point_line(P[i][0], P[i][1], i ? "B" : "A", &L[j], j ? "Line 2" : "Line 1", many, false);
    return cas_error ? -1 : nans;
}
