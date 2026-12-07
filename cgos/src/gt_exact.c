/* CG100+ extra (EZ2: what was left of gt_clear.c when Explore went): the exact
   coordinates of a Graph Solve result, and its Working.

   - gt_exact_point / gt_exact_one (UX2, PERF2): Root, Maximum, Minimum,
     Intersection, y-Intercept, x-Cal and y-Cal shown exactly, in blue, above
     Casio's decimals (gt_graph.c, gt_gsolve).
   - gt_point_working (EZ2): Graph Solve's TOOLS > Show Working on a Root,
     Maximum, Minimum, Intersection or y-Intercept: the lines a student writes
     (y=0 or dy/dx=0, factorised or b^2-4ac, x=, y=, and the second
     derivative's sign for a turning point). These were Explore's FORMAT
     Working; Explore itself is gone (REPORT-ez2.md: holding an arrow on the
     Graph tab now moves as fast). */
#include "gt.h"
#include "cas.h"

void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
extern char working_title[48];                                          /* calc.c: the viewer's title row */

static bool ex_trig;            /* the formulas have sin, cos or tan in them: x in the angle unit */
static bool has_trig(char const *t) { return strstr(t, "sin(") || strstr(t, "cos(") || strstr(t, "tan("); }

//--- exact coordinates (the CAS) --------------------------------------------------------

/* the letters' stored values, for the CAS to check a result in letters by number */
static double const *letters(void)
{
    static double v[S_COUNT];
    for(int i = 0; i < S_COUNT; i++) v[i] = i < 26 ? ev_vars[i].d : NAN;
    return v;
}

/* the CAS's linear text made short: (3)/(2) as 3/2, sqrt(2) as its sign and 2 */
static void tidy(char *t)
{
    char *o = t;
    for(char *s = t; *s; s++) {
        if((unsigned char)*s == 0xb9) { *o++ = '/'; continue; }
        if(*s == '(') {
            /* brackets round one term go, but not a function's or a root's own (unless it is of a number) */
            char *e = s + 1;
            bool digits = true, call = s > t && (((s[-1] | 32) >= 'a' && (s[-1] | 32) <= 'z') || (unsigned char)s[-1] == 0x86);
            while(*e && *e != ')' && *e != '(' && *e != '+' && *e != '-' && (unsigned char)*e != 0x87) {
                if(!((*e >= '0' && *e <= '9') || *e == '.')) digits = false;
                e++;
            }
            if(*e == ')' && e > s + 1 && (digits ? !(s > t && (s[-1] | 32) >= 'a' && (s[-1] | 32) <= 'z') : !call)) {
                while(++s < e) *o++ = *s;
                continue;
            }
        }
        *o++ = *s;
    }
    *o = 0;
}

static bool exact_text(cx a, double want, char *out, int size)
{
    if(!a || cas_error || c_has_float(a)) return false;
    double v = cas_eval(a, letters());
    if(isnan(v) || fabs(v - want) > 1e-7 * (1 + fabs(want))) return false;
    expr_t *e = m2_new(NULL, 0, false);
    if(!e) return false;
    cas_show(a, e);
    char lin[96];
    m2_to_linear(e, lin, sizeof lin);
    m2_free(e);
    tidy(lin);
    if(cas_error || (int)strlen(lin) >= size || strlen(lin) > 16) return false;
    for(char const *q = lin; *q; q++) {          /* of the two-byte characters only pi can be drawn small */
        unsigned char b = (unsigned char)*q;
        if(b == 0xe6 && (unsigned char)q[1] == 0x4f) { q++; continue; }
        if(b == 0xe5 || b == 0xe6 || b == 0xe7 || b == 0x7f) return false;
    }
    snprintf(out, size, "%s", lin);
    return true;
}

static void num_text(double v, int sig, char *out, int size)
{
    ev_num_text(v, sig, (char)0x87, out, size);
}

/* x inside a function and outside one too (x + sin x, x ln x): not for the CAS */
static void mixed_(cx a, bool in, bool *bare, bool *fn)
{
    int t = c_type(a);
    if(t == C_SYM) { if(c_kind(a) == S_X) { if(in) *fn = true; else *bare = true; } return; }
    if(t == C_NUM || t == C_FLT) return;
    for(int i = 0; i < c_n(a); i++) mixed_(c_arg(a, i), in || t == C_FN, bare, fn);
}

/* PERF2: gt_exact_points works out several points in one CAS session: each equation's
   solutions (per period for trig) are kept here while it runs (npc >= 0) */
enum { PC_MAX = 8 };
static struct { cx eq; int pass; int64_t n; cx sol; int err; } pc[PC_MAX];
static int npc = -1;
void (*gt_exact_slow)(void);        /* PERF2: called once before a slow solve (gt_graph.c puts the decimals on the screen) */

/* f at x = xe, simplified; in Degree (or Gradian) sin x means sin(x pi/180) (PERF2: it was
   simplified as radians, so no exact y was ever found for a trig graph in Degree) */
static cx value_at(cx f, cx xe)
{
    if(ex_trig && ev_angle != ANGLE_RAD) {
        int was = cas_angle_unit;
        cas_angle_unit = ev_angle == ANGLE_DEG ? 1 : 2;
        f = cas_trig_radians(f);
        cas_angle_unit = was;
    }
    return cas_simplify(cas_subst(f, S_X, xe));
}

/* the solution of eq (in x) that is the number x, or 0 */
static cx pick(cx eq, double x)
{
    bool bare = false, fn = false;
    /* a product is 0 where a factor is: each factor by itself (the CAS does not split one with letters in it) */
    cx whole = c_type(eq) == C_REL && c_is(c_arg(eq, 1), 0) ? c_arg(eq, 0) : 0;
    if(whole && c_type(whole) == C_MUL)
        for(int i = 0; i < c_n(whole); i++) {
            cx u = c_arg(whole, i);
            if(c_type(u) == C_POW) u = c_arg(u, 0);
            if(c_free_of(u, S_X)) continue;
            cx r = pick(c_rel(R_EQ, u, c_int(0)), x);
            if(r) return r;
        }
    if(whole && c_type(whole) == C_SYM && c_kind(whole) == S_X) return fabs(x) < 1e-9 ? c_int(0) : 0;
    mixed_(eq, false, &bare, &fn);
    if(bare && fn) return 0;
    for(int pass = 0; pass < 2; pass++) {
        cx sol = 0;
        int e0 = cas_error, w0 = cas_work_n();
        double half = ev_angle == ANGLE_DEG ? 180 : ev_angle == ANGLE_GRA ? 200 : M_PI;
        int64_t n = pass ? (int64_t)floor(x / (2 * half)) : 0;
        int hit = -1;
        for(int i = 0; i < npc && hit < 0; i++)
            if(pc[i].pass == pass && pc[i].n == n && !c_cmp(pc[i].eq, eq)) hit = i;
        if(hit >= 0) { sol = pc[hit].sol; cas_error = pc[hit].err; }
        else {
            if(pass == 0) sol = cas_solve_more(eq, S_X);
            else if(ex_trig) {
                if(gt_exact_slow) { void (*f)(void) = gt_exact_slow; gt_exact_slow = NULL; f(); }
                cx h = ev_angle == ANGLE_DEG ? c_int(180) : ev_angle == ANGLE_GRA ? c_int(200) : c_sym(S_PI);
                sol = cas_trigsolve(eq, S_X, c_mul(c_int(2 * n), h), c_mul(c_int(2 * n + 2), h), h);
            }
            if(npc >= 0 && npc < PC_MAX && (pass == 0 || ex_trig)) pc[npc++] = (typeof(pc[0])){ eq, pass, n, sol, cas_error };
        }
        if(sol && !cas_error && c_type(sol) == C_LIST)
            for(int i = 0; i < c_n(sol); i++) {
                cx s = c_arg(sol, i);
                if(c_type(s) == C_REL) s = c_arg(s, 1);
                double v = cas_eval(s, letters());
                if(!c_has_float(s) && fabs(v - x) <= 1e-7 * (1 + fabs(x))) return s;
            }
        cas_error = e0;
        cas_work_trim(w0);
    }
    return 0;
}

/* the method line for l = r: rearranged to 0 where it is not, then its factors or the formula's discriminant */
static void log_method(cx l, cx r)
{
    cx f = c_sub(l, r), c[4];
    int e0 = cas_error, d = cas_poly(f, S_X, c, 3);
    if(d >= 2 && !cas_error) {
        if(!c_is(r, 0)) cas_work("", c_rel(R_EQ, cas_expand(f), c_int(0)));
        cx fac = cas_factor(f);
        if(fac && !cas_error && (c_type(fac) == C_MUL || (c_type(fac) == C_POW && c_type(c_arg(fac, 1)) == C_NUM)))
            cas_work("Factorise:", c_rel(R_EQ, fac, c_int(0)));
        else if(d == 2) {
            cas_error = e0;
            cas_work("Quadratic formula", 0);
            cas_work("b\xe5\xc2" "-4ac=", cas_simplify(c_sub(c_mul(c[1], c[1]), c_mul(c_int(4), c_mul(c[2], c[0])))));
        }
    }
    cas_error = e0;
}

/* EZ2: Graph Solve's TOOLS > Show Working for result kind (gt_gsolve's: 0 root, 1 maximum,
   2 minimum, 3 intersection with graph fb, 5 y-intercept) at (x, y) on graph fi: Explore's
   Working, line for line. False when there is no exact working (the caller says so). */
bool gt_point_working(int kind, int fi, int fb, double x, double y)
{
    static char const *const titles[6] = { "Root", "Maximum", "Minimum", "Intersection", "", "y-Intercept" };
    if(kind < 0 || kind > 5 || kind == 4 || fi < 0 || fi >= gt_nfn) return false;
    char *txt = malloc(512);
    if(!txt) return false;
    m2_to_ascii(gt_fn[fi].e, txt, 256);
    txt[256] = 0;
    if(fb >= 0) m2_to_ascii(gt_fn[fb].e, txt + 256, 256);
    bool was = ex_trig, found = false;
    ex_trig = has_trig(txt) || has_trig(txt + 256);
    int keep_npc = npc;
    npc = -1;
    cas_work_reset();
    if(cas_init(0, 0, 0)) {
        cas_reset();
        cx f = cas_parse(txt), g = 0, xe = 0, ye = 0;
        if(f && !cas_error) {
            cas_work("y=", f);
            if(kind == 5) xe = c_int(0);
            else if(kind == 0) {
                cas_work("y=0:", c_rel(R_EQ, f, c_int(0)));
                log_method(f, c_int(0));
                xe = pick(c_rel(R_EQ, f, c_int(0)), x);
            }
            else if(kind == 3 && fb >= 0) {
                g = cas_parse(txt + 256);
                if(g && !cas_error) {
                    cas_work("Equal y:", c_rel(R_EQ, f, g));
                    log_method(f, g);
                    xe = pick(c_rel(R_EQ, f, g), x);
                }
            }
            else if(kind == 1 || kind == 2) {
                cx d = cas_diff(f, S_X);
                if(d && !cas_error) {
                    cas_work("dy/dx=", d);
                    cas_work("dy/dx=0:", c_rel(R_EQ, d, c_int(0)));
                    log_method(d, c_int(0));
                    xe = pick(c_rel(R_EQ, d, c_int(0)), x);
                }
            }
            char xs[24], ys[24];
            if(xe && !cas_error && exact_text(xe, x, xs, sizeof xs)) {
                found = true;
                cas_work("x=", xe);
                ye = kind == 0 ? c_int(0) : value_at(f, xe);
                double yv = kind == 0 ? 0 : y;
                bool ey = ye && !cas_error && exact_text(ye, yv, ys, sizeof ys);
                for(int alt = 0; alt < 2 && kind != 0 && !cas_error; alt++) {     /* a surd under a fraction, or the other curve's simpler y */
                    char as[24];
                    cx ya = alt ? (g ? value_at(g, xe) : 0) : cas_rationalise(ye);
                    if(ya && !cas_error && exact_text(ya, yv, as, sizeof as) && (!ey || strlen(as) < strlen(ys))) {
                        memcpy(ys, as, sizeof ys); ye = ya; ey = true;
                    }
                    cas_error = 0;
                }
                if(ey && kind != 0) cas_work("y=", ye);
                if(ey && (kind == 1 || kind == 2)) {
                    cx d2 = cas_simplify(cas_subst(cas_diff(cas_diff(f, S_X), S_X), S_X, xe));
                    double v2 = d2 && !cas_error ? cas_eval(d2, letters()) : 0;
                    if(v2 < 0 || v2 > 0) {
                        cas_work("d\xe5\xc2" "y/dx\xe5\xc2" "=", d2);
                        cas_work(v2 < 0 ? "d\xe5\xc2" "y/dx\xe5\xc2" "<0: maximum" : "d\xe5\xc2" "y/dx\xe5\xc2" ">0: minimum", 0);
                    }
                    else cas_error = 0;
                }
            }
        }
    }
    cas_error = 0;
    npc = keep_npc;
    ex_trig = was;
    free(txt);
    if(!found) { cas_work_reset(); return false; }
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    cas_render_work();
    bool shown = false;
    if(cas_work_rows) {
        snprintf(working_title, sizeof working_title, "Working: %s", titles[kind]);
        working_view(gt_fn[fi].e, cas_work_rows, cas_work_nrows);
        working_title[0] = 0;
        for(int i = 0; i < cas_work_nrows; i++) m2_free(cas_work_rows[i]);
        free(cas_work_rows);
        shown = true;
    }
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    return shown;
}

//--- UX2: Graph Solve's results as exact values (CG100+) ---------------------------------

/* v as a fraction with a small denominator (a typed 0.5, 1/3 ...), or 0 */
static cx nice_number(double v)
{
    if(!(fabs(v) < 1e9)) return 0;
    for(int q = 1; q <= 1000; q++) {
        double p = v * q;
        if(fabs(p - round(p)) < 1e-11 * (1 + fabs(p))) return c_rat((int64_t)round(p), q);
    }
    return 0;
}

/* The point Graph Solve found on graph fi (kind as gt_gsolve's: 0 root, 1 maximum,
   2 minimum, 3 intersection with graph fb, 5 y-intercept, 6 x-Cal, 7 y-Cal), worked
   out by the CAS: xs and ys get the exact text of each
   coordinate, or stay empty where there is none (or it is just the number shown). */
static bool ex_keep;
void gt_exact_point(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size)
{
    bool was = ex_trig;
    char *txt = malloc(512);
    xs[0] = ys[0] = 0;
    if(!txt) return;
    m2_to_ascii(gt_fn[fi].e, txt, 256);
    txt[256] = 0;
    if(fb >= 0) m2_to_ascii(gt_fn[fb].e, txt + 256, 256);
    ex_trig = has_trig(txt) || has_trig(txt + 256);
    cas_work_reset();
    if(cas_init(0, 0, 0)) {
        if(ex_keep) { cas_error = 0; cas_why = NULL; }      /* PERF2: the session of the points before (gt_exact_points) */
        else cas_reset();
        cx f = cas_parse(txt), g = 0, xe = 0, ye = 0;
        if(f && !cas_error) {
            if(kind == 0) xe = pick(c_rel(R_EQ, f, c_int(0)), x);
            else if(kind == 1 || kind == 2) {
                cx d = cas_diff(f, S_X);
                if(d && !cas_error) xe = pick(c_rel(R_EQ, d, c_int(0)), x);
            }
            else if(kind == 3 && fb >= 0) {
                g = cas_parse(txt + 256);
                if(g && !cas_error) xe = pick(c_rel(R_EQ, f, g), x);
            }
            else if(kind == 5) xe = c_int(0);
            else if(kind == 6) {
                ye = nice_number(y);
                if(ye) xe = pick(c_rel(R_EQ, f, ye), x);
            }
            else if(kind == 7) xe = nice_number(x);
            if(xe && !cas_error && exact_text(xe, x, xs, size)) {
                if(kind == 0) ye = c_int(0);
                else if(!ye) ye = value_at(f, xe);
                if(!(ye && !cas_error && exact_text(ye, y, ys, size))) ys[0] = 0;
                cas_error = 0;
                for(int alt = 0; alt < 2 && kind != 0 && ye; alt++) {      /* a surd under a fraction, or the other curve's simpler y */
                    char as[24];
                    cx ya = alt ? (g ? value_at(g, xe) : 0) : cas_rationalise(ye);
                    if(ya && !cas_error && exact_text(ya, y, as, sizeof as) && (int)strlen(as) < size
                       && (!ys[0] || strlen(as) < strlen(ys))) snprintf(ys, size, "%s", as);
                    cas_error = 0;
                }
            }
            else xs[0] = 0;
        }
    }
    cas_error = 0;
    cas_work_reset();
    ex_trig = was;
    free(txt);
    /* an exact value that is the number already shown says nothing new */
    char d[24];
    num_text(x, 10, d, sizeof d);
    bool samex = !xs[0] || !strcmp(d, xs);
    num_text(y, 10, d, sizeof d);
    bool samey = !ys[0] || !strcmp(d, ys);
    if(samex && samey) xs[0] = ys[0] = 0;
}

/* PERF2: gt_exact_point for the results of one Graph Solve, one at a time as each is shown,
   in one CAS session: each equation is solved once (once per period for trig), not once per
   point. The text is the same as gt_exact_point's alone: a point that ran out of room in the
   shared session is worked out again alone, and the session is only kept while nothing else
   has emptied the arena (cas_gen). */
static int kept_gen = -1, kept_npc;
void gt_exact_begin(void) { kept_gen = -1; }
void gt_exact_one(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size)
{
    ex_keep = kept_gen >= 0 && kept_gen == cas_gen;
    npc = ex_keep ? kept_npc : 0;
    cas_mem_hit = 0;
    gt_exact_point(kind, fi, fb, x, y, xs, ys, size);
    if(cas_mem_hit && ex_keep) {                    /* alone, in a fresh arena */
        npc = 0;
        ex_keep = false;
        gt_exact_point(kind, fi, fb, x, y, xs, ys, size);
    }
    kept_gen = cas_gen;
    kept_npc = npc;
    ex_keep = false;
    npc = -1;
}
