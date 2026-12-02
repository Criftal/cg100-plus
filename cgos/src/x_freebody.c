/* CG100+: Free Body (see x_freebody.h). The engine first; the screens are
   at the end (not in FB_HOST builds).

   Every force becomes its two components as exact CAS expressions, and
   beside them the text a student would write for each ("T sin 30", "5G").
   An equation is the sum of its terms: the exact sum is what is solved, and
   the terms' texts, the positive ones on the left and the negative ones on
   the right, are the Working line. Signs are read at sample values of the
   letters (all positive, angles acute). */
#include "x_freebody.h"
#include "cas.h"

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define MUL "\xa9"
#define DEG "\x9c"
#define ROOT "\x86"
#define SQ "\xe5\xc2"
#define MU "\xe6\x4b"
#define THETA "\xe6\x47"
#define RIGHT "\xe6\x91"
#define UP "\xe6\x92"
#define GE "\x12"
#define LE "\x10"

typedef char fb_mu_is_slot_0[FB_MU == S_F0 ? 1 : -1];

fb_model_t fb = { .g98 = true };
fb_row_t *fb_row;
int fb_nwork, fb_nrow;

static bool bad;                    /* a typed text did not parse, or names a point that is not there */
static double smp[S_COUNT];         /* the letters' sample values */
static uint64_t angmask;            /* the symbols used as angles */
static cx PX[FB_MAXP], PY[FB_MAXP];

#ifdef FB_HOST
static void numtxt(double v, char *t, int size) { snprintf(t, size, "%.5g", v); }
#else
#include "eval.h"
static void numtxt(double v, char *t, int size) { ev_num_text(v, 5, '-', t, size); }
#endif

//--- An expression as one line of text ----------------------------------------------------

static char *tp;
static int tn, tsize;
static void ts(char const *s) { while(*s && tn < tsize - 1) tp[tn++] = *s++; tp[tn] = 0; }
static void tint(int64_t v)
{
    char b[24];
    int n = 0;
    if(v < 0) { ts("-"); v = -v; }
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while(v && n < 22);
    while(n) { char c[2] = { b[--n], 0 }; ts(c); }
}
static void tshow(cx a, int in);

void fb_sym_name(int s, char *out)
{
    static char const *const names[S_F0 - 26] = {
        "\x90", THETA, "r", "\xE6\x4F", "e", "\x7F\x50", "\x7F\x53", "C", "A", "B", "D", "n" };
    if(s < 26) { out[0] = (char)('A' + s); out[1] = 0; }
    else { char const *n = s >= S_F0 ? s == FB_MU ? MU : "?" : names[s - 26]; strncpy(out, n, 3); out[3] = 0; }
}

static bool neg_lead(cx t)
{
    if(c_type(t) == C_MUL) t = c_arg(t, 0);
    return (c_type(t) == C_NUM || c_type(t) == C_FLT) && c_float(t) < 0;
}
static bool atom(cx a)
{
    int64_t n;
    return c_type(a) == C_SYM || (c_integer(a, &n) && n >= 0);
}
static void tbr(cx a, bool br) { if(br) ts("("); tshow(a, 0); if(br) ts(")"); }

/* one factor of a product */
static void tfactor(cx f)
{
    if(c_type(f) != C_POW) { tbr(f, c_type(f) == C_ADD || c_type(f) == C_MUL || neg_lead(f)); return; }
    cx b = c_arg(f, 0), e = c_arg(f, 1);
    int64_t p = 0, q = 1;
    bool rat = c_rational(e, &p, &q);
    if(rat && q == 2 && p == 1) { ts(ROOT); tbr(b, !atom(b)); return; }
    tbr(b, !atom(b));
    if(rat && q == 1 && p == 2) ts(SQ);
    else { ts("^"); tbr(e, !atom(e)); }
}
static bool is_den(cx f)
{
    return c_type(f) == C_POW && neg_lead(c_arg(f, 1));
}
static int rank(cx f)
{
    cx b = c_type(f) == C_POW ? c_arg(f, 0) : f;
    return c_type(b) == C_NUM || c_type(b) == C_FLT ? 0 : c_type(b) == C_SYM ? 1 : c_type(b) == C_FN ? 3 : 2;
}
static void tmul(cx a)
{
    int n = c_n(a), first = 0, nn = 0, nd = 0;
    int64_t p = 1, q = 1;
    if(c_type(c_arg(a, 0)) == C_NUM && c_rational(c_arg(a, 0), &p, &q)) first = 1;
    for(int i = first; i < n; i++) if(is_den(c_arg(a, i))) nd++; else nn++;
    if(p < 0) { ts("-"); p = -p; }
    if(p != 1 || !nn) tint(p);
    for(int r = 0; r < 4; r++)
        for(int i = first; i < n; i++) {
            cx f = c_arg(a, i);
            if(is_den(f) || rank(f) != r) continue;
            if(r == 3 && tn && tp[tn - 1] != '(' && tp[tn - 1] != '-') ts(" ");
            tfactor(f);
        }
    if(q == 1 && !nd) return;
    ts("/");
    bool br = (q != 1) + nd > 1;
    if(br) ts("(");
    if(q != 1) tint(q);
    for(int i = first; i < n; i++) {
        cx f = c_arg(a, i);
        if(is_den(f)) tfactor(c_pow(c_arg(f, 0), c_neg(c_arg(f, 1))));
    }
    if(br) ts(")");
}

/* in: 1 = it is a factor or follows a minus (a sum is bracketed) */
static void tshow(cx a, int in)
{
    static char const *const fn[F_COUNT] = { "sin", "cos", "tan", "asin", "acos", "atan", "sinh", "cosh",
        "tanh", "asinh", "acosh", "atanh", "ln", "abs" };
    static char const *const rel[6] = { "=", "<", ">", LE, GE, "\x11" };
    int64_t p, q;
    char t[24];
    switch(c_type(a)) {
    case C_NUM:
        if(!c_rational(a, &p, &q)) { numtxt(c_float(a), t, sizeof t); ts(t); break; }
        tint(p);
        if(q != 1) { ts("/"); tint(q); }
        break;
    case C_FLT: numtxt(c_float(a), t, sizeof t); ts(t); break;
    case C_SYM: fb_sym_name(c_kind(a), t); ts(t); break;
    case C_FN:
        ts(fn[c_kind(a)]);
        if(c_kind(a) <= F_TAN && c_rational(c_div(c_arg(a, 0), c_sym(S_PI)), &p, &q)) {
            /* a typed angle: in degrees again */
            numtxt(180.0 * (double)p / (double)q, t, sizeof t);
            ts(" "); ts(t); ts(DEG);
        }
        else if(atom(c_arg(a, 0))) { ts(" "); tshow(c_arg(a, 0), 0); }
        else tbr(c_arg(a, 0), true);
        break;
    case C_POW:
        if(is_den(a)) { ts("1/"); tfactor(c_pow(c_arg(a, 0), c_neg(c_arg(a, 1)))); }
        else tfactor(a);
        break;
    case C_MUL: tmul(a); break;
    case C_ADD:
        if(in) ts("(");
        for(int pass = 0, any = 0; pass < 2; pass++)
            for(int i = 0; i < c_n(a); i++) {
                cx term = c_arg(a, i);
                if(neg_lead(term) != pass) continue;
                if(pass) { ts("-"); tshow(c_neg(term), 1); }
                else { if(any) ts("+"); tshow(term, 0); }
                any = 1;
            }
        if(in) ts(")");
        break;
    case C_REL: tshow(c_arg(a, 0), 0); ts(rel[c_kind(a)]); tshow(c_arg(a, 1), 0); break;
    case C_LIST:
        for(int i = 0; i < c_n(a); i++) { if(i) ts(", "); tshow(c_arg(a, i), 0); }
        break;
    }
}

void fb_text(uint16_t e, char *out, int size)
{
    char *keep = tp;
    int kn = tn, ks = tsize;
    tp = out; tn = 0; tsize = size;
    out[0] = 0;
    if(e) tshow(e, 0);
    tp = keep; tn = kn; tsize = ks;
}
/* as a factor: a sum in brackets */
static void ftext(cx e, char *out, int size)
{
    if(c_type(e) == C_ADD && size > 2) { out[0] = '('; fb_text(e, out + 1, size - 2); strcat(out, ")"); }
    else fb_text(e, out, size);
}

//--- The model as expressions ----------------------------------------------------------------

static double ev(cx e) { return cas_eval(e, smp); }

static bool is_zero(cx e)
{
    if(c_is(e, 0)) return true;
    /* a product: one of its factors (a sum whose terms cancel) */
    if(c_type(e) == C_MUL) {
        for(int i = 0; i < c_n(e); i++) {
            cx f = c_arg(e, i);
            if(c_type(f) == C_ADD && is_zero(f)) return true;
        }
    }
    int n = c_type(e) == C_ADD ? c_n(e) : 1;
    double f = 0, m = 0;
    for(int i = 0; i < n; i++) { double t = ev(n > 1 ? c_arg(e, i) : e); f += t; m += fabs(t); }
    return isfinite(f) && fabs(f) <= 1e-9 * m + 1e-12;
}
static cx absv(cx a) { return ev(a) < 0 ? c_neg(a) : a; }

static cx simp(cx a)
{
    int err = cas_error;
    cx s = cas_simplify(a);
    if(!s || cas_error) { if(cas_error != CAS_MEMORY) cas_error = err; return a; }
    return s;
}

/* an angle as typed: its numbers are degrees, its letters are angles */
static cx deg(cx a)
{
    cx k = c_div(c_sym(S_PI), c_int(180));
    for(int s = 0; s < S_COUNT; s++)
        if(s != S_PI && !c_free_of(a, s)) { angmask |= 1ull << s; smp[s] = 0.45 + 0.06 * (s % 5); }
    if(c_type(a) == C_NUM || c_type(a) == C_FLT) return c_mul(a, k);
    if(c_type(a) == C_ADD) {
        cx s = c_int(0);
        for(int i = 0; i < c_n(a); i++) { cx t = c_arg(a, i); s = c_add(s, c_type(t) == C_NUM ? c_mul(t, k) : t); }
        return s;
    }
    return a;
}
/* sin, cos of a sum written out: cos(90+theta) is -sin(theta) */
static cx trig(int f, cx a)
{
    cx v = c_fn(f, a);
    if(c_type(a) == C_ADD) {
        int err = cas_error;
        cx w = cas_trigexpand(v);
        if(w && !cas_error) v = w;
        else if(cas_error != CAS_MEMORY) cas_error = err;
    }
    return v;
}
/* a typed expression: the numbers inside sin, cos, tan are degrees */
static cx degfix(cx a)
{
    int n = c_n(a), t = c_type(a);
    if(!n || n > 12 || t == C_NUM || t == C_FLT || t == C_SYM) return a;
    cx v[12];
    for(int i = 0; i < n; i++) v[i] = degfix(c_arg(a, i));
    switch(t) {
    case C_FN: return c_kind(a) <= F_TAN ? trig(c_kind(a), deg(v[0])) : c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    case C_REL: return c_rel(c_kind(a), v[0], v[1]);
    case C_LIST: return c_list(v, n);
    }
    return a;
}
static cx raw(char const *s)
{
    if(!*s) return c_int(0);
    if(cas_error == CAS_MEMORY) return c_int(0);
    cx a = cas_parse(s);
    if(!a || cas_error) { if(cas_error != CAS_MEMORY) { bad = true; cas_error = 0; } return c_int(0); }
    return a;
}
static cx P(char const *s) { return degfix(raw(s)); }
static cx AN(char const *s) { return deg(raw(s)); }

/* |cos| and |sin| of a typed angle as they are written: "cos 30", "sin
   theta"; "" = 1 (or 0: that term is never written). swap: from the vertical */
static void trig_text(char const *txt, bool swap, char *c, char *s, int size)
{
    cx a = raw(txt);
    char arg[40];
    bool one = false, br = false;
    if(c_type(a) == C_NUM || c_type(a) == C_FLT) {
        double v = fmod(fabs(c_float(a)), 180);
        if(v > 90) v = 180 - v;
        if(v == 0 || v == 90) one = true;
        numtxt(v, arg, sizeof arg - 2);
        strcat(arg, DEG);
    }
    else { fb_text(a, arg, sizeof arg); br = !atom(a); }
    if(one) c[0] = s[0] = 0;
    else {
        snprintf(c, size, br ? "cos(%s)" : "cos %s", arg);
        snprintf(s, size, br ? "sin(%s)" : "sin %s", arg);
    }
    if(swap) { char t[40]; snprintf(t, sizeof t, "%s", c); snprintf(c, size, "%s", s); snprintf(s, size, "%s", t); }
}

/* the positive root of a product of squares (letters are positive) */
static cx posroot(cx m)
{
    int64_t e;
    if(c_type(m) == C_MUL) {
        cx r = c_int(1);
        for(int i = 0; i < c_n(m); i++) r = c_mul(r, posroot(c_arg(m, i)));
        return r;
    }
    if(c_type(m) == C_POW && c_integer(c_arg(m, 1), &e) && e % 2 == 0) return c_powi(c_arg(m, 0), (int)(e / 2));
    return c_sqrt(m);
}
static cx length(cx dx, cx dy)
{
    if(is_zero(dx)) return absv(dy);
    if(is_zero(dy)) return absv(dx);
    return absv(posroot(simp(cas_expand(c_add(c_mul(dx, dx), c_mul(dy, dy))))));
}

static bool point_ok(int i) { return i >= 0 && i < fb.np; }
static void unit(int p, int q, cx *vx, cx *vy);

static void build_points(void)
{
    bool done[FB_MAXP] = { 0 };
    int left = fb.np;
    for(int pass = 0; pass < fb.np && left; pass++)
        for(int i = 0; i < fb.np; i++) {
            fb_point_t const *p = &fb.p[i];
            if(done[i]) continue;
            if(p->kind == FB_PT_XY) { PX[i] = P(p->x); PY[i] = P(p->y); }
            else {
                if(!point_ok(p->base) || !done[p->base]) continue;
                cx d = P(p->x), ux, uy;
                if(p->kind == FB_PT_POLAR) { cx a = AN(p->y); ux = trig(F_COS, a); uy = trig(F_SIN, a); }
                else {
                    if(!point_ok(p->to) || !done[p->to]) continue;
                    unit(p->base, p->to, &ux, &uy);
                }
                PX[i] = simp(c_add(PX[p->base], c_mul(d, ux)));
                PY[i] = simp(c_add(PY[p->base], c_mul(d, uy)));
            }
            done[i] = true;
            left--;
        }
    if(left) {
        bad = true;
        for(int i = 0; i < fb.np; i++) if(!done[i]) PX[i] = PY[i] = c_int(0);
    }
}

/* p and q on one rod: how far apart along it (either sign); 0 = not known */
static cx along(int p, int q)
{
    if(!point_ok(p) || !point_ok(q)) return 0;
    fb_point_t const *a = &fb.p[p], *b = &fb.p[q];
    if(a->kind != FB_PT_XY && a->base == q) return P(a->x);
    if(b->kind != FB_PT_XY && b->base == p) return P(b->x);
    if(a->kind != FB_PT_XY && a->kind == b->kind && a->base == b->base
       && (a->kind == FB_PT_ON ? a->to == b->to : !strcmp(a->y, b->y))) return c_sub(P(a->x), P(b->x));
    return 0;
}
/* the line pq's angle as it was typed, if a point was placed by it */
static bool line_angle(int p, int q, char *ang, int depth)
{
    if(depth > 3 || !point_ok(p) || !point_ok(q)) return false;
    fb_point_t const *a = &fb.p[p], *b = &fb.p[q];
    if(a->kind == FB_PT_POLAR && (a->base == q || (b->kind == FB_PT_POLAR && b->base == a->base && !strcmp(a->y, b->y)))) {
        strcpy(ang, a->y);
        return true;
    }
    if(b->kind == FB_PT_POLAR && b->base == p) { strcpy(ang, b->y); return true; }
    if(a->kind == FB_PT_ON && (q == a->base || q == a->to || (b->kind == FB_PT_ON && b->base == a->base && b->to == a->to)))
        return line_angle(a->base, a->to, ang, depth + 1);
    if(b->kind == FB_PT_ON && (p == b->base || p == b->to)) return line_angle(b->base, b->to, ang, depth + 1);
    return false;
}

static bool numeric(cx a)
{
    for(int s = 0; s < S_COUNT; s++) if(s != S_PI && s != S_E && !c_free_of(a, s)) return false;
    return true;
}
/* the unit vector from point p towards q: from the line's typed angle when
   it has one, else from the coordinates (decimals if those are surds) */
static void unit(int p, int q, cx *vx, cx *vy)
{
    cx dx = c_sub(PX[q], PX[p]), dy = c_sub(PY[q], PY[p]);
    char ang[FB_TXT];
    if(line_angle(p, q, ang, 0)) {
        cx a = AN(ang);
        *vx = trig(F_COS, a);
        *vy = trig(F_SIN, a);
        if(ev(dx) * ev(*vx) + ev(dy) * ev(*vy) < 0) { *vx = c_neg(*vx); *vy = c_neg(*vy); }
        return;
    }
    if(numeric(dx) && numeric(dy)) {
        double x = ev(dx), y = ev(dy), h = sqrt(x * x + y * y);
        cx L2 = c_add(c_mul(dx, dx), c_mul(dy, dy));
        int64_t a, b;
        if(h < 1e-12) { bad = true; h = 1; }
        if(!c_rational(L2, &a, &b) || !c_rational(c_sqrt(L2), &a, &b)) { *vx = c_flt(x / h); *vy = c_flt(y / h); return; }
    }
    cx L = length(dx, dy);
    if(is_zero(L)) { bad = true; L = c_int(1); }
    *vx = simp(c_div(dx, L));
    *vy = simp(c_div(dy, L));
}

/* A force as it acts in an equation: components, and their texts */
typedef struct {
    int at;
    cx fx, fy, mag;                 /* mag 0: given by components */
    bool couple, out;
    char mt[30], tx[32], ty[32];    /* the size; what multiplies it in fx and fy ("" = 1) */
} prim_t;

static void swap_text(char *a, char *b)
{
    char t[32];
    strcpy(t, a); strcpy(a, b); strcpy(b, t);
}

static void force_dir(fb_force_t const *f, cx *ux, cx *uy, char *tx, char *ty)
{
    tx[0] = ty[0] = 0;
    if(f->kind == FB_DIR) {
        cx a = c_mul(c_int(f->to & 3), c_div(c_sym(S_PI), c_int(2)));
        if(f->ang[0]) { cx al = AN(f->ang); a = f->flags & FB_CW ? c_sub(a, al) : c_add(a, al); }
        *ux = trig(F_COS, a);
        *uy = trig(F_SIN, a);
        trig_text(f->ang, f->to & 1, tx, ty, 32);
        return;
    }
    if(!point_ok(f->at) || !point_ok(f->to) || f->at == f->to) { bad = true; *ux = c_int(1); *uy = c_int(0); return; }
    cx vx, vy;
    unit(f->at, f->to, &vx, &vy);
    char ang[FB_TXT];
    if(line_angle(f->at, f->to, ang, 0)) trig_text(ang, false, tx, ty, 32);
    else {
        /* from the coordinates: T(3/5) */
        if(!is_zero(vx) && !is_zero(vy)) {
            cx ax = absv(vx), ay = absv(vy);
            if(c_type(ax) == C_FN && c_type(ay) == C_FN) { fb_text(ax, tx, 30); fb_text(ay, ty, 30); }
            else {
                tx[0] = ty[0] = '(';
                fb_text(ax, tx + 1, 29); strcat(tx, ")");
                fb_text(ay, ty + 1, 29); strcat(ty, ")");
            }
        }
    }
    if(f->kind == FB_PERP) {
        bool cw = f->flags & FB_CW;
        *ux = cw ? vy : c_neg(vy);
        *uy = cw ? c_neg(vx) : vx;
        swap_text(tx, ty);
    }
    else { *ux = vx; *uy = vy; }
}

/* Part k (0: the force, 1: its friction) of force i as it acts on body b
   (2: on the two together). False: it does not */
static bool prim(int i, int k, int b, prim_t *p)
{
    fb_force_t const *f = &fb.f[i];
    bool rev = false;
    p->at = f->at;
    p->couple = p->out = false;
    p->mag = 0;
    p->mt[0] = p->tx[0] = p->ty[0] = 0;
    if(f->body == 2) {
        if(b == 2) return false;
        if(b == 1) { rev = true; if(f->kind == FB_TOWARD) p->at = f->to; }
    }
    else if(b != 2 && f->body != b) return false;
    if(f->kind != FB_COUPLE && (!point_ok(f->at) || !point_ok(p->at))) { bad = true; return false; }
    if(k && (!f->fr[0] || f->kind == FB_COMP || f->kind >= FB_COUPLE)) return false;
    if(f->kind == FB_OUT) {
        p->out = true;
        p->mag = P(f->mag);
        ftext(absv(p->mag), p->mt, sizeof p->mt);
        if(rev != (f->to == 1)) p->mag = c_neg(p->mag);
        p->fx = p->fy = c_int(0);
        return true;
    }
    if(f->kind == FB_COUPLE) {
        p->couple = true;
        p->mag = P(f->mag);
        if(rev) p->mag = c_neg(p->mag);
        ftext(absv(p->mag), p->mt, sizeof p->mt);
        p->fx = p->fy = c_int(0);
        return true;
    }
    if(f->kind == FB_COMP) {
        p->fx = P(f->mag);
        p->fy = P(f->ang);
        if(rev) { p->fx = c_neg(p->fx); p->fy = c_neg(p->fy); }
        ftext(absv(p->fx), p->tx, sizeof p->tx);
        ftext(absv(p->fy), p->ty, sizeof p->ty);
        return true;
    }
    cx ux, uy, m = P(k ? f->fr : f->mag);
    force_dir(f, &ux, &uy, p->tx, p->ty);
    if(k) {
        cx t = ux;
        if(f->flags & FB_FR_CW) { ux = uy; uy = c_neg(t); }
        else { ux = c_neg(uy); uy = t; }
        swap_text(p->tx, p->ty);
    }
    if(rev) { ux = c_neg(ux); uy = c_neg(uy); }
    p->mag = m;
    ftext(absv(m), p->mt, sizeof p->mt);
    p->fx = c_mul(m, ux);
    p->fy = c_mul(m, uy);
    return true;
}

static void comp_text(prim_t const *p, bool y, char *out, int size)
{
    char const *t = y ? p->ty : p->tx;
    if(!p->mag) snprintf(out, size, "%s", t);
    else snprintf(out, size, "%s%s%s", p->mt, t[0] && t[0] != '(' ? " " : "", t);
}

//--- Equations -----------------------------------------------------------------------------

typedef struct { char L[FB_ROWLEN], R[FB_ROWLEN]; cx sum; } acc_t;

static void term(acc_t *a, cx v, char const *text)
{
    if(is_zero(v)) return;
    char *side = ev(v) >= 0 ? a->L : a->R;
    size_t n = strlen(side);
    snprintf(side + n, FB_ROWLEN - n, "%s%s", n ? "+" : "", text);
    a->sum = c_add(a->sum, v);
}

/* a sum whose terms share a sin or cos: (4A-X) sin theta */
static cx share(cx d)
{
    if(c_type(d) != C_ADD) return d;
    cx t0 = c_arg(d, 0);
    int n0 = c_type(t0) == C_MUL ? c_n(t0) : 1;
    for(int j = 0; j < n0; j++) {
        cx g = n0 > 1 ? c_arg(t0, j) : t0;
        if(c_type(g) != C_FN) continue;
        bool all = true;
        for(int i = 1; i < c_n(d) && all; i++) {
            cx t = c_arg(d, i);
            bool has = !c_cmp(t, g);
            if(c_type(t) == C_MUL) for(int m = 0; m < c_n(t); m++) if(!c_cmp(c_arg(t, m), g)) has = true;
            all = has;
        }
        if(!all) continue;
        int err = cas_error;
        cx q = cas_expand(c_div(d, g));
        if(!q || cas_error) { if(cas_error != CAS_MEMORY) cas_error = err; return d; }
        cx v[2] = { q, g };
        return c_raw(C_MUL, v, 2);
    }
    return d;
}

/* a distance as what a force is multiplied by: "x4", nothing for 1 */
static void arm_text(cx d, char *out, int size)
{
    d = share(absv(d));
    out[0] = 0;
    if(c_is(d, 1) || size < 8) return;
    strcpy(out, MUL);
    ftext(d, out + 1, size - 1);
}

/* the arm from point about to point at, across (y: up) the page: along a
   rod placed by its angle it is written "x2A cos theta" */
static void arm_xy(int at, int about, bool y, cx d, char *out, int size)
{
    char ang[FB_TXT], c[32], s[32], r[40];
    cx far = along(at, about);
    if(far && line_angle(at, about, ang, 0)) {
        trig_text(ang, false, c, s, 32);
        char const *t = y ? s : c;
        far = absv(far);
        ftext(far, r, sizeof r);
        if(c_is(far, 1) && t[0]) snprintf(out, size, MUL "%s", t);
        else snprintf(out, size, MUL "%s%s%s", r, t[0] ? " " : "", t);
        return;
    }
    arm_text(d, out, size);
}

static bool root_of_sum(cx r)
{
    if(c_type(r) == C_POW && c_type(c_arg(r, 0)) == C_ADD) return true;
    if(c_type(r) == C_MUL) for(int i = 0; i < c_n(r); i++) if(root_of_sum(c_arg(r, i))) return true;
    return false;
}

static void moment(acc_t *a, prim_t const *p, int about)
{
    if(p->out) return;
    if(p->couple) { term(a, p->mag, p->mt); return; }
    cx dx = c_sub(PX[p->at], PX[about]), dy = c_sub(PY[p->at], PY[about]);
    cx mx = c_mul(dx, p->fy), my = c_neg(c_mul(dy, p->fx)), m = simp(c_add(mx, my));
    if(is_zero(m)) return;
    char f[64], d[56], t[FB_ROWLEN];
    bool zx = is_zero(mx), zy = is_zero(my);
    if(p->mag && !zx && !zy && is_zero(c_add(c_mul(dx, p->fx), c_mul(dy, p->fy)))) {
        /* at right angles to the arm: force x distance */
        cx r = along(p->at, about);
        if(!r) r = length(dx, dy);
        if(!root_of_sum(r)) {
            arm_text(r, d, sizeof d);
            snprintf(t, sizeof t, "%s%s", p->mt, d);
            term(a, m, t);
            return;
        }
    }
    if(!zx) {
        comp_text(p, true, f, sizeof f);
        arm_xy(p->at, about, false, dx, d, sizeof d);
        snprintf(t, sizeof t, "%s%s", f, d);
        term(a, zy ? m : mx, t);
    }
    if(!zy) {
        comp_text(p, false, f, sizeof f);
        arm_xy(p->at, about, true, dy, d, sizeof d);
        snprintf(t, sizeof t, "%s%s", f, d);
        term(a, zx ? m : my, t);
    }
}

/* resolving along the unit vector (cb, sb), written bc and bs */
static void resolve(acc_t *a, prim_t const *p, int kind, cx cb, cx sb, char const *bc, char const *bs)
{
    char f[64], t[FB_ROWLEN];
    if(p->couple) return;
    if(p->out) { if(kind == FB_E_V) term(a, p->mag, p->mt); return; }
    if(kind == FB_E_H) { comp_text(p, false, f, sizeof f); term(a, p->fx, f); return; }
    if(kind == FB_E_V) { comp_text(p, true, f, sizeof f); term(a, p->fy, f); return; }
    cx vx = c_mul(p->fx, cb), vy = c_mul(p->fy, sb), v = simp(c_add(vx, vy));
    if(is_zero(v)) return;
    if(p->mag && is_zero(c_sub(c_mul(p->fx, sb), c_mul(p->fy, cb)))) { term(a, v, p->mt); return; }
    bool zx = is_zero(vx), zy = is_zero(vy);
    if(!zx) {
        comp_text(p, false, f, sizeof f);
        snprintf(t, sizeof t, "%s%s%s", f, bc[0] ? " " : "", bc);
        term(a, zy ? v : vx, t);
    }
    if(!zy) {
        comp_text(p, true, f, sizeof f);
        snprintf(t, sizeof t, "%s%s%s", f, bs[0] ? " " : "", bs);
        term(a, zx ? v : vy, t);
    }
}

static bool two_bodies(void)
{
    for(int i = 0; i < fb.nf; i++) if(fb.f[i].body) return true;
    return false;
}

/* the two parts of a contact or a hinge: its sizes along and across */
static void parts(int i, cx *a, cx *b)
{
    fb_force_t const *f = &fb.f[i];
    *a = P(f->mag);
    *b = f->kind == FB_COMP ? P(f->ang) : f->fr[0] ? P(f->fr) : c_int(0);
}
static cx mu_of(int i) { return fb.f[i].mu[0] ? P(fb.f[i].mu) : c_sym(FB_MU); }

/* Equation i: what is 0, and the line as written. 0: a question (text says
   which), or nothing to write */
static cx build_eq(int i, char *text, int size)
{
    fb_eq_t const *q = &fb.e[i];
    acc_t a;
    char pn = point_ok(q->ref) ? fb.p[q->ref].name : '?';
    char const *body = !two_bodies() || q->body > 1 ? "" : q->body ? "Body 2 " : "Body 1 ";
    int b = two_bodies() ? q->body : 2;
    a.L[0] = a.R[0] = 0;
    a.sum = c_int(0);
    text[0] = 0;
    switch(q->kind) {
    case FB_E_H: case FB_E_V: case FB_E_ALONG: case FB_E_PERP: case FB_E_MOM: case FB_E_MSUM: {
        cx cb = 0, sb = 0;
        char bc[32] = "", bs[32] = "";
        bool mom = q->kind == FB_E_MOM || q->kind == FB_E_MSUM;
        if(mom && !point_ok(q->ref)) { bad = true; return 0; }
        if(q->kind == FB_E_ALONG || q->kind == FB_E_PERP) {
            cx ang = AN(q->txt);
            cb = trig(F_COS, ang); sb = trig(F_SIN, ang);
            if(q->kind == FB_E_PERP) { cx t = cb; cb = c_neg(sb); sb = t; }
            trig_text(q->txt, q->kind == FB_E_PERP, bc, bs, 32);
        }
        for(int f = 0; f < fb.nf; f++)
            for(int k = 0; k < 2; k++) {
                prim_t p;
                if(!prim(f, k, b, &p)) continue;
                if(mom) moment(&a, &p, q->ref);
                else resolve(&a, &p, q->kind, cb, sb, bc, bs);
            }
        if(q->kind == FB_E_MSUM) {
            for(char *c = a.R; *c; c++) if(*c == '+') *c = '-';        /* each clockwise term taken away */
            snprintf(text, size, "%sM(%c)=%s%s%s", body, pn, a.L[0] ? a.L : a.R[0] ? "" : "0", a.R[0] ? "-" : "", a.R);
            if(q->txt[0]) {             /* its size given (anticlockwise): an equation */
                char v[30];
                cx val = P(q->txt);
                size_t n = strlen(text);
                fb_text(val, v, sizeof v);
                snprintf(text + n, size - n, "=%s", v);
                return c_sub(a.sum, val);
            }
            return a.sum;
        }
        static char const *const lab[4] = { "R(" RIGHT ")", "R(" UP ")", "R(along)", "R(perp)" };
        if(mom) snprintf(text, size, "%sM(%c): %s=%s", body, pn, a.L[0] ? a.L : "0", a.R[0] ? a.R : "0");
        else snprintf(text, size, "%s%s: %s=%s", body, lab[q->kind], a.L[0] ? a.L : "0", a.R[0] ? a.R : "0");
        if(!a.L[0] && !a.R[0]) return 0;
        return a.sum; }
    case FB_E_MOMX: case FB_E_MOMY: {
        if(!point_ok(q->ref)) { bad = true; return 0; }
        for(int f = 0; f < fb.nf; f++) {
            prim_t p;
            char d[56], t[FB_ROWLEN];
            if(!prim(f, 0, b, &p) || !p.out) continue;
            cx arm = q->kind == FB_E_MOMX ? c_sub(PY[p.at], PY[q->ref]) : c_sub(PX[p.at], PX[q->ref]);
            arm_text(arm, d, sizeof d);
            snprintf(t, sizeof t, "%s%s", p.mt, d);
            term(&a, c_mul(p.mag, arm), t);
        }
        snprintf(text, size, "%sM(%c%s): %s=%s", body, pn, q->kind == FB_E_MOMX ? "\x90" : "y", a.L[0] ? a.L : "0", a.R[0] ? a.R : "0");
        if(!a.L[0] && !a.R[0]) return 0;
        return a.sum; }
    case FB_E_FRIC: {
        if(q->ref >= fb.nf || !fb.f[q->ref].fr[0]) { bad = true; return 0; }
        cx R, F, mu = mu_of(q->ref);
        parts(q->ref, &R, &F);
        char l[30], r[60], rt[30];
        fb_text(F, l, sizeof l);
        fb_text(c_mul(mu, R), r, sizeof r);
        ftext(R, rt, sizeof rt);
        char mn[4];
        if(c_type(mu) == C_SYM) fb_sym_name(c_kind(mu), mn);
        if(c_type(mu) == C_SYM) snprintf(text, size, "%s=%s%s", l, mn, rt);
        else snprintf(text, size, "%s=%s", l, r);
        return c_sub(F, c_mul(mu, R)); }
    case FB_E_TYPED: case FB_E_SHOW: {
        cx r = P(q->txt);
        if(c_type(r) != C_REL || c_kind(r) != R_EQ) { bad = true; return 0; }
        fb_text(r, text, size);
        if(q->kind == FB_E_SHOW) { char l[FB_ROWLEN]; fb_text(r, l, sizeof l - 8); snprintf(text, size, "Show: %s", l); return 0; }
        return c_sub(c_arg(r, 0), c_arg(r, 1)); }
    case FB_E_TOTAL: {
        if(q->ref >= fb.nf) { bad = true; return 0; }
        char at = point_ok(fb.f[q->ref].at) ? fb.p[fb.f[q->ref].at].name : '?';
        if(!q->txt[0]) { snprintf(text, size, "Total force at %c", at); return 0; }
        cx x, y, v = P(q->txt);
        parts(q->ref, &x, &y);
        cx s = c_add(c_mul(x, x), c_mul(y, y));
        char l[30], l2[30], r[30];
        ftext(x, l, sizeof l);
        ftext(y, l2, sizeof l2);
        ftext(v, r, sizeof r);
        snprintf(text, size, "%s" SQ "+%s" SQ "=%s" SQ, l, l2, r);
        return c_sub(s, c_mul(v, v)); }
    case FB_E_COND: {
        char l[60];
        fb_text(P(q->txt), l, sizeof l);
        snprintf(text, size, "%s" GE "0", l);
        return 0; }
    case FB_E_SLIDE:
        snprintf(text, size, "Slide or topple?");
        return 0;
    }
    return 0;
}

static bool start(void)
{
    if(!cas_init(0, 0, 0)) return false;
    cas_reset();
    cas_slot_name[0] = MU;
    for(int i = 0; i < S_COUNT; i++) smp[i] = i < 26 ? 1.5 - 0.02 * i : 0.9 - 0.03 * (i - 26);
    smp[S_THETA] = 0.55;
    smp[FB_MU] = 0.4;
    if(fb.g98) smp[6] = 9.8;
    bad = false;
    angmask = 1ull << S_THETA;
    build_points();
    return true;
}

void fb_line(int i, char *out, int size)
{
    out[0] = 0;
    if(!start()) return;
    build_eq(i, out, size);
    if(bad && !out[0]) snprintf(out, size, "?");
}

int fb_symbols(uint8_t *out, int max)
{
    int n = 0;
    uint64_t seen = 0;
    char t[FB_ROWLEN];
    if(!start()) return 0;
    for(int i = 0; i < fb.ne; i++) {
        cx e = build_eq(i, t, sizeof t);
        if(!e) continue;
        for(int s = 0; s < S_COUNT; s++)
            if(s != S_PI && s != S_E && s != S_I && !c_free_of(e, s)) seen |= 1ull << s;
    }
    for(int s = 0; s < S_COUNT && n < max; s++) if(seen >> s & 1) out[n++] = (uint8_t)s;
    return n;
}

static int one_letter(char const *t)
{
    if(t[0] >= 'A' && t[0] <= 'Z' && !t[1]) return t[0] - 'A';
    return -1;
}

/* The unknowns when none are ticked: the forces named by one letter (not G,
   M, W) and the unknown mu; then, while there are more equations than
   unknowns: a letter typed as mu, the angles' letters, W or M as a force,
   the other letters (x first). Only letters that are in the equations. */
static int defaults(uint8_t *out, cx const *eq, int ne)
{
    int n = 0;
    uint64_t seen = 1ull << 6;
    for(int pass = 0; pass < 5; pass++) {
        int cap = pass ? ne : FB_MAXU;
        if(cap > FB_MAXU) cap = FB_MAXU;
        for(int i = 0; i < fb.nf && pass < 4 && pass != 2; i++) {
            fb_force_t const *f = &fb.f[i];
            bool rough = f->kind <= FB_PERP && f->fr[0];
            int s[3] = { one_letter(f->mag), f->kind == FB_COMP ? one_letter(f->ang) : -1, rough ? one_letter(f->fr) : -1 };
            if(pass == 1) { s[0] = rough ? one_letter(f->mu) : -1; s[1] = s[2] = -1; }
            for(int k = 0; k < 3; k++) {
                bool used = false, given = s[k] == 12 || s[k] == 22;        /* M, W */
                if(s[k] < 0 || (seen >> s[k] & 1) || n >= cap || (pass == 0 && given) || (pass == 3 && !given)) continue;
                for(int j = 0; j < ne; j++) if(eq[j] && !c_free_of(eq[j], s[k])) used = true;
                if(used) { seen |= 1ull << s[k]; out[n++] = (uint8_t)s[k]; }
            }
        }
        if(pass == 0)
            for(int i = 0; i < fb.ne; i++)
                if(fb.e[i].kind == FB_E_FRIC && fb.e[i].ref < fb.nf && !fb.f[fb.e[i].ref].mu[0] && !(seen >> FB_MU & 1) && n < cap) {
                    seen |= 1ull << FB_MU;
                    out[n++] = FB_MU;
                }
        /* 2: the angles; 4: any other letter, x first */
        for(int k = 0; k <= S_COUNT && (pass == 2 || pass == 4) && n < cap; k++) {
            int s = pass == 2 ? S_COUNT - 1 - k : k ? k - 1 : S_X;
            if(s < 0 || s >= S_COUNT || s == S_PI || s == S_E || s == S_I || (seen >> s & 1)) continue;
            if(pass == 2 ? !(angmask >> s & 1) : s > S_X) continue;
            for(int j = 0; j < ne; j++) if(eq[j] && !c_free_of(eq[j], s)) { seen |= 1ull << s; out[n++] = (uint8_t)s; break; }
        }
    }
    return n;
}

int fb_default_unknowns(uint8_t *out)
{
    cx eq[FB_MAXE];
    char t[FB_ROWLEN];
    int ne = 0;
    if(!start()) return 0;
    for(int i = 0; i < fb.ne; i++) if((eq[ne] = build_eq(i, t, sizeof t)) != 0 && (fb.e[i].kind != FB_E_MSUM || fb.e[i].txt[0])) ne++;
    return defaults(out, eq, ne);
}

//--- Solving -------------------------------------------------------------------------------

/* sin, cos or tan of a typed number of degrees inside: the natural display
   would show it in radians, so such a line is written as text */
static bool degrees_inside(cx a)
{
    int n = c_n(a), t = c_type(a);
    if(t == C_NUM || t == C_FLT || t == C_SYM) return false;
    if(t == C_FN && c_kind(a) <= F_TAN && numeric(c_arg(a, 0))) return true;
    for(int i = 0; i < n; i++) if(degrees_inside(c_arg(a, i))) return true;
    return false;
}
bool fb_as_text(uint16_t e) { return e && degrees_inside(e); }
static bool has_letters(cx v);
static double ev(cx e);

static void row(char const *t, cx e, char const *tail)
{
    if(!fb_row || fb_nrow >= FB_ROWS) return;
    fb_row_t *r = &fb_row[fb_nrow++];
    snprintf(r->t, sizeof r->t, "%s", t);
    if(e && degrees_inside(e) && !has_letters(e)) {
        /* a number with sin 25 in it: just its value */
        size_t n = strlen(r->t);
        numtxt(ev(e), r->t + n, (int)(sizeof r->t - n));
        r->e = 0;
        r->tail[0] = 0;
        return;
    }
    if(e && c_has_float(e)) {           /* decimals inside: as text, to 5 figures */
        size_t n = strlen(r->t);
        fb_text(e, r->t + n, (int)(sizeof r->t - n));
        e = 0;
    }
    r->e = e;
    snprintf(r->tail, sizeof r->tail, "%s", tail ? tail : "");
}

static cx cancel(cx v);
static int tlen(cx a)
{
    char t[240];
    fb_text(a, t, sizeof t);
    return (int)strlen(t);
}
/* the shorter of the simplified forms */
static cx tidy(cx v)
{
    int err = cas_error;
    cx a = cas_simplify(v);
    if(!a || cas_error) { if(cas_error == CAS_MEMORY) return v; cas_error = err; a = v; }
    cx b = cas_simplify(cas_expand(v));
    if(b && !cas_error && tlen(b) < tlen(a)) a = b;
    if(cas_error != CAS_MEMORY) cas_error = err;
    b = cancel(a);
    if(b && !cas_error && tlen(b) <= tlen(a) + 1) a = b;
    if(cas_error != CAS_MEMORY) cas_error = err;
    b = cas_rationalise(a);
    if(b && !cas_error && tlen(b) < tlen(a)) a = b;
    if(cas_error != CAS_MEMORY) cas_error = err;
    return a;
}
static int64_t gcd_(int64_t a, int64_t b) { if(a < 0) a = -a; if(b < 0) b = -b; while(b) { int64_t r = a % b; a = b; b = r; } return a; }
/* does term t have b as a factor (or a whole power of it) */
static bool has_factor(cx t, cx b)
{
    int n = c_type(t) == C_MUL ? c_n(t) : 1;
    for(int i = 0; i < n; i++) {
        cx f = n > 1 ? c_arg(t, i) : t;
        int64_t e;
        if(c_type(f) == C_POW && c_integer(c_arg(f, 1), &e) && e >= 1) f = c_arg(f, 0);
        if(!c_cmp(f, b)) return true;
    }
    return false;
}
/* what every term of a sum shares (a number, letters, sin or cos); *rest: the sum without it */
static cx content(cx s, cx *rest)
{
    int n = c_n(s);
    int64_t P = 0, Q = 1;
    cx g = c_int(1);
    *rest = s;
    for(int i = 0; i < n; i++) {
        cx t = c_arg(s, i), k = c_type(t) == C_MUL ? c_arg(t, 0) : t;
        int64_t p = 1, q = 1;
        if(c_type(k) == C_FLT) return g;
        if(c_type(k) == C_NUM && !c_rational(k, &p, &q)) return g;
        if(c_type(k) != C_NUM) p = q = 1;
        P = gcd_(P, p);
        if(Q / gcd_(Q, q) > 1000000 / q) return g;
        Q = Q / gcd_(Q, q) * q;
    }
    g = c_rat(P ? P : 1, Q);
    cx t0 = c_arg(s, 0);
    int n0 = c_type(t0) == C_MUL ? c_n(t0) : 1;
    for(int j = 0; j < n0; j++) {
        cx b = n0 > 1 ? c_arg(t0, j) : t0;
        int64_t e;
        if(c_type(b) == C_POW && c_integer(c_arg(b, 1), &e) && e >= 1) b = c_arg(b, 0);
        if(c_type(b) != C_SYM && c_type(b) != C_FN) continue;
        bool all = true;
        for(int i = 1; i < n && all; i++) all = has_factor(c_arg(s, i), b);
        if(all) g = c_mul(g, b);
    }
    if(c_is(g, 1)) return g;
    int err = cas_error;
    cx r = cas_expand(c_div(s, g));
    if(!r || cas_error) { if(cas_error != CAS_MEMORY) cas_error = err; return c_int(1); }
    *rest = r;
    return g;
}
static int signs(cx s)
{
    int d = 0;
    if(c_type(s) != C_ADD) return neg_lead(s) ? -1 : 1;
    for(int i = 0; i < c_n(s); i++) d += neg_lead(c_arg(s, i)) ? -1 : 1;
    return d;
}
/* a fraction of sums with what they share cancelled, and the fewest minus signs */
static cx cancel(cx v)
{
    int n = c_type(v) == C_MUL ? c_n(v) : 1, ns = 0;
    cx out = c_int(1), sum[6];
    int pw[6];
    if(c_type(v) != C_MUL && c_type(v) != C_ADD && c_type(v) != C_POW) return v;
    for(int i = 0; i < n; i++) {
        cx f = n > 1 ? c_arg(v, i) : v, base = f;
        int64_t e = 1;
        if(c_type(f) == C_POW) { if(c_integer(c_arg(f, 1), &e)) base = c_arg(f, 0); else e = 1; }
        if(c_type(base) == C_ADD && ns < 6 && e >= -3 && e <= 3) {
            cx rest, g = content(base, &rest);
            out = c_mul(out, c_powi(g, (int)e));
            if(c_type(rest) != C_ADD) { out = c_mul(out, c_powi(rest, (int)e)); continue; }
            sum[ns] = rest;
            pw[ns++] = (int)e;
        }
        else out = c_mul(out, f);
    }
    if(!ns) return v;
    for(int k = 0; k < ns; k++)
        if(signs(sum[k]) < 0) { sum[k] = c_neg(sum[k]); if(pw[k] & 1) out = c_neg(out); }
    if(neg_lead(out))
        for(int k = 0; k < ns; k++)
            if((pw[k] & 1) && signs(sum[k]) == 0) { sum[k] = c_neg(sum[k]); out = c_neg(out); break; }
    /* a whole number goes into the top: (95 sin + 40 cos)/(16 sin - 13 cos) */
    int64_t p, q;
    if(c_rational(out, &p, &q) && p != 1 && p != -1)
        for(int k = 0; k < ns; k++)
            if(pw[k] == 1) { sum[k] = cas_expand(c_mul(c_int(p), sum[k])); out = c_rat(1, q); break; }
    for(int k = 0; k < ns; k++) out = c_mul(out, c_powi(sum[k], pw[k]));
    return cas_error ? v : out;
}
/* sin/cos of one angle in a product as tan (the answers' form; not for solving on) */
static cx tanify(cx v)
{
    int n = c_n(v);
    if(c_type(v) == C_ADD && n <= 12) {
        cx t[12];
        for(int i = 0; i < n; i++) t[i] = tanify(c_arg(v, i));
        return c_sum(t, n);
    }
    if(c_type(v) != C_MUL || n > 12) return v;
    cx f[12];
    for(int i = 0; i < n; i++) f[i] = c_arg(v, i);
    for(int i = 0; i < n; i++) {
        if(c_type(f[i]) != C_FN || c_kind(f[i]) != F_SIN) continue;
        for(int j = 0; j < n; j++) {
            cx d = f[j];
            if(c_type(d) != C_POW || !c_is(c_arg(d, 1), -1)) continue;
            d = c_arg(d, 0);
            if(c_type(d) == C_FN && c_kind(d) == F_COS && !c_cmp(c_arg(d, 0), c_arg(f[i], 0))) {
                f[i] = c_fn(F_TAN, c_arg(d, 0));
                f[j] = c_int(1);
                break;
            }
        }
    }
    for(int i = 0; i < n; i++) {
        if(c_type(f[i]) != C_FN || c_kind(f[i]) != F_COS) continue;
        for(int j = 0; j < n; j++) {
            cx d = f[j];
            if(c_type(d) != C_POW || !c_is(c_arg(d, 1), -1)) continue;
            d = c_arg(d, 0);
            if(c_type(d) == C_FN && c_kind(d) == F_SIN && !c_cmp(c_arg(d, 0), c_arg(f[i], 0))) {
                f[i] = c_pow(c_fn(F_TAN, c_arg(d, 0)), c_int(-1));
                f[j] = c_int(1);
                break;
            }
        }
    }
    return c_prod(f, n);
}

/* the top of a fraction: the terms over the least common bottom (the bases
   the terms divide by, each at its highest power), then the CAS's own */
static cx numer(cx e)
{
    cx base[8];
    int64_t pw[8], x;
    int nb = 0, n = c_type(e) == C_ADD ? c_n(e) : 1;
    for(int i = 0; i < n; i++) {
        cx t = n > 1 ? c_arg(e, i) : e;
        int m = c_type(t) == C_MUL ? c_n(t) : 1;
        for(int k = 0; k < m; k++) {
            cx f = m > 1 ? c_arg(t, k) : t;
            if(c_type(f) != C_POW || !c_integer(c_arg(f, 1), &x) || x >= 0) continue;
            int j = 0;
            while(j < nb && c_cmp(base[j], c_arg(f, 0))) j++;
            if(j == 8) continue;
            if(j == nb) { base[nb] = c_arg(f, 0); pw[nb++] = 0; }
            if(-x > pw[j]) pw[j] = -x;
        }
    }
    if(nb) {
        cx L = c_int(1), sum = c_int(0);
        for(int j = 0; j < nb; j++) L = c_mul(L, c_powi(base[j], (int)pw[j]));
        for(int i = 0; i < n; i++) sum = c_add(sum, c_mul(n > 1 ? c_arg(e, i) : e, L));
        e = sum;
    }
    int err = cas_error;
    cx t = cas_together(e);
    if(!t || cas_error) { if(cas_error != CAS_MEMORY) cas_error = err; return e; }
    if(c_type(t) == C_POW && is_den(t)) return c_int(1);
    if(c_type(t) != C_MUL) return t;
    cx r = c_int(1);
    for(int i = 0; i < c_n(t); i++) if(!is_den(c_arg(t, i))) r = c_mul(r, c_arg(t, i));
    return r;
}

static bool has_letters(cx v)
{
    for(int s = 0; s < S_COUNT; s++) {
        if(s == S_PI || s == S_E || s == S_I || s == S_INF || (s == 6 && fb.g98)) continue;
        if(!c_free_of(v, s)) return true;
    }
    return false;
}
/* " =24.5" after an exact number that is not a whole one */
static void approx(cx v, char *tail, int size)
{
    int64_t n;
    tail[0] = 0;
    if(has_letters(v) || c_integer(v, &n) || c_type(v) == C_FLT) return;
    double d = ev(v);
    if(!isfinite(d)) return;
    tail[0] = ' '; tail[1] = '=';
    numtxt(d, tail + 2, size - 2);
}

/* An equation in one unknown that is not linear in it. An angle: a sin + b
   cos = 0 gives tan; else the CAS's roots, the first that is not negative */
static bool tan_row;
static cx solve_one(cx e, int s, int line)
{
    int err = cas_error;
    char name[4], lab[24];
    fb_sym_name(s, name);
    if(c_type(e) == C_ADD) content(e, &e);          /* the letters every term shares */
    if(angmask >> s & 1) {
        cx sy = c_sym(s);
        cx A = simp(cas_subst(e, s, c_div(c_sym(S_PI), c_int(2)))), B = simp(cas_subst(e, s, c_int(0)));
        cx rest = c_sub(e, c_add(c_mul(A, c_fn(F_SIN, sy)), c_mul(B, c_fn(F_COS, sy))));
        double keep = smp[s];
        bool lin = !cas_error && !is_zero(A) && is_zero(rest);
        smp[s] = 1.1;
        if(lin && !is_zero(rest)) lin = false;
        smp[s] = keep;
        cx t = 0;
        if(lin) t = tidy(c_neg(c_div(B, A)));
        else if(!cas_error) {
            /* a sin^2 + b sin cos + c cos^2 = 0: a quadratic in tan */
            cx M = simp(cas_subst(e, s, c_div(c_sym(S_PI), c_int(4))));
            cx b = c_sub(c_sub(c_mul(c_int(2), M), A), B), sn = c_fn(F_SIN, sy), cs = c_fn(F_COS, sy);
            rest = c_sub(e, c_add(c_add(c_mul(A, c_mul(sn, sn)), c_mul(b, c_mul(sn, cs))), c_mul(B, c_mul(cs, cs))));
            bool quad = !cas_error && is_zero(rest);
            smp[s] = 1.1;
            if(quad && !is_zero(rest)) quad = false;
            smp[s] = keep;
            if(quad) {
                cx k = c_sym(S_K1);
                cx l = cas_solve(c_add(c_add(c_mul(A, c_mul(k, k)), c_mul(b, k)), B), S_K1);
                if(l && !cas_error && c_type(l) == C_LIST)
                    for(int i = 0; i < c_n(l) && !t; i++) if(ev(c_arg(l, i)) > 1e-9) t = tidy(c_arg(l, i));
            }
        }
        if(t) {
            snprintf(lab, sizeof lab, "From %d: tan %s=", line, name);
            row(lab, tanify(t), "");
            tan_row = true;
            cx v = c_fn(F_ATAN, t);
            if(ev(v) < 0) v = c_add(v, c_sym(S_PI));
            return v;
        }
        cas_error = err;
        cx l = cas_trigsolve(c_rel(R_EQ, e, c_int(0)), s, c_int(0), c_div(c_sym(S_PI), c_int(2)), c_sym(S_PI));
        if(l && !cas_error && c_type(l) == C_LIST)
            for(int i = 0; i < c_n(l); i++) if(ev(c_arg(l, i)) > 1e-9) return c_arg(l, i);
        if(cas_error != CAS_MEMORY) cas_error = err;
        return 0;
    }
    cx l = cas_solve(e, s);
    if(!l || cas_error || c_type(l) != C_LIST || !c_n(l)) { if(cas_error != CAS_MEMORY) cas_error = err; return 0; }
    for(int i = 0; i < c_n(l); i++) {
        double d = ev(c_arg(l, i));
        if(isfinite(d) && d >= -1e-12 && c_free_of(c_arg(l, i), S_I)) return c_arg(l, i);
    }
    return c_free_of(c_arg(l, 0), S_I) ? c_arg(l, 0) : 0;
}

/* the parts with no letters as decimals (after an angle found as a decimal goes in) */
static cx fold(cx a)
{
    int n = c_n(a), t = c_type(a);
    if(t == C_NUM || t == C_FLT || t == C_SYM || !n || n > 12) return a;
    if(!has_letters(a) && c_free_of(a, 6)) return c_flt(cas_eval(a, NULL));
    cx v[12];
    for(int i = 0; i < n; i++) v[i] = fold(c_arg(a, i));
    switch(t) {
    case C_FN: return c_fn(c_kind(a), v[0]);
    case C_ADD: return c_sum(v, n);
    case C_MUL: return c_prod(v, n);
    case C_POW: return c_pow(v[0], v[1]);
    }
    return a;
}

static cx shown_eq[FB_MAXE];           /* the equations as chosen, for Show That */
static int shown_n;
static cx sol[FB_MAXU], sub[FB_MAXU];    /* sub: what goes in for it (a found angle as a decimal) */
static uint8_t unk[FB_MAXU];
static int nunk;

static cx with_solutions(cx e)
{
    for(int k = 0; k < 2; k++)
        for(int u = 0; u < nunk; u++) if(sol[u]) e = cas_subst(e, unk[u], sub[u]);
    return e;
}

/* a range for the one letter left in "e >= 0"; else what e says */
static void range_row(char const *lab, cx e)
{
    char spaced[FB_ROWLEN];
    snprintf(spaced, sizeof spaced, "%s ", lab);
    e = simp(e);
    if(!has_letters(e)) {
        char t[FB_ROWLEN];
        snprintf(t, sizeof t, "%s %s", lab, ev(e) >= -1e-9 ? "holds" : "does not hold");
        row(t, 0, "");
        return;
    }
    int s = -1, count = 0;
    for(int i = 0; i < S_COUNT; i++)
        if(i != S_PI && i != S_E && !(i == 6 && fb.g98) && !c_free_of(e, i)) { s = i; count++; }
    if(fb.g98) e = cas_subst(e, 6, c_rat(49, 5));
    cx rel = c_rel(R_GE, e, c_int(0));
    if(count == 1 && (angmask >> s & 1)) {
        /* an acute angle: where the sign changes between 0 and 90, and the
           exact tan there when top or bottom is a sin + b cos */
        double keep = smp[s], edge[4], f0 = 0;
        int ne = 0;
        bool first = true, pos0 = false;
        char name[4], t[FB_ROWLEN], n1[24], n2[24];
        fb_sym_name(s, name);
        for(int k = 1; k < 360 && ne < 4; k++) {
            smp[s] = k * M_PI / 720;
            double f = ev(e);
            if(!isfinite(f) || f == 0) continue;
            if(first) { pos0 = f > 0; first = false; }
            else if((f > 0) != (f0 > 0)) {
                double lo = (k - 1) * M_PI / 720, hi = smp[s];
                for(int it = 0; it < 50; it++) {
                    smp[s] = (lo + hi) / 2;
                    double m = ev(e);
                    if(isfinite(m) && (m > 0) == (f0 > 0)) lo = smp[s]; else hi = smp[s];
                }
                edge[ne++] = (lo + hi) / 2;
            }
            f0 = f;
        }
        smp[s] = keep;
        if(first) { row(spaced, rel, ""); return; }
        if(!ne) { snprintf(t, sizeof t, "%s %s", lab, pos0 ? "always" : "never"); row(t, 0, ""); return; }
        numtxt(edge[0] * 180 / M_PI, n1, sizeof n1);
        if(ne > 1) numtxt(edge[1] * 180 / M_PI, n2, sizeof n2);
        if(ne == 1) snprintf(t, sizeof t, "%s %s%s%s" DEG, lab, name, pos0 ? "<" : ">", n1);
        else if(pos0) snprintf(t, sizeof t, "%s %s<%s" DEG " or %s>%s" DEG, lab, name, n1, name, n2);
        else snprintf(t, sizeof t, "%s %s" DEG "<%s<%s" DEG, lab, n1, name, n2);
        row(t, 0, "");
        /* the exact tan at each edge */
        int err = cas_error;
        cx tg = cas_together(e), part[2] = { c_int(1), c_int(1) };
        if(tg && !cas_error) {
            int m = c_type(tg) == C_MUL ? c_n(tg) : 1;
            for(int i = 0; i < m; i++) {
                cx f = m > 1 ? c_arg(tg, i) : tg;
                if(is_den(f)) part[1] = c_mul(part[1], c_pow(c_arg(f, 0), c_neg(c_arg(f, 1))));
                else part[0] = c_mul(part[0], f);
            }
            for(int p = 0; p < 2; p++) {
                cx q = cas_expand(part[p]);
                cx A = simp(cas_subst(q, s, c_div(c_sym(S_PI), c_int(2)))), B = simp(cas_subst(q, s, c_int(0)));
                if(cas_error || is_zero(A) || has_letters(A) || has_letters(B)) continue;
                cx rest = c_sub(q, c_add(c_mul(A, c_fn(F_SIN, c_sym(s))), c_mul(B, c_fn(F_COS, c_sym(s)))));
                smp[s] = 0.37;
                bool lin = is_zero(rest);
                smp[s] = keep;
                double at = atan(-ev(B) / ev(A));
                for(int k = 0; k < ne && lin; k++)
                    if(fabs(at - edge[k]) < 1e-6) {
                        snprintf(t, sizeof t, "where tan %s=", name);
                        row(t, tidy(c_neg(c_div(B, A))), "");
                    }
            }
        }
        if(cas_error != CAS_MEMORY) cas_error = err;
        return;
    }
    if(count == 1) {
        int err = cas_error;
        bool all = false;
        cx r = cas_solve_ineq(rel, s, &all);
        if(r && !cas_error) {
            if(all) { char t[FB_ROWLEN]; snprintf(t, sizeof t, "%s always", lab); row(t, 0, ""); }
            else row(spaced, r, "");
            return;
        }
        if(cas_error != CAS_MEMORY) cas_error = err;
    }
    row(spaced, rel, "");
}

static void sense_row(char const *lab, cx m)
{
    char t[FB_ROWLEN], n[24];
    if(has_letters(m)) return;
    double d = ev(m);
    numtxt(fabs(d), n, sizeof n);
    if(fabs(d) < 1e-12) snprintf(t, sizeof t, "%s 0: no turning effect", lab);
    else snprintf(t, sizeof t, "%s %s %s", lab, n, d > 0 ? "anticlockwise" : "clockwise");
    row(t, 0, "");
}

/* After the unknowns: what each question and each rough contact says */
static void answers(void)
{
    char t[FB_ROWLEN], n1[24], n2[24];
    uint32_t limiting = 0, asked = 0;
    for(int i = 0; i < fb.ne; i++) {
        if(fb.e[i].ref >= fb.nf) continue;
        if(fb.e[i].kind == FB_E_FRIC) limiting |= 1u << fb.e[i].ref;
        if(fb.e[i].kind == FB_E_SLIDE) asked |= 1u << fb.e[i].ref;
    }
    for(int i = 0; i < fb.ne; i++) {
        fb_eq_t const *q = &fb.e[i];
        if(q->kind == FB_E_TOTAL && !q->txt[0] && q->ref < fb.nf) {
            cx x, y;
            parts(q->ref, &x, &y);
            x = with_solutions(x); y = with_solutions(y);
            cx m = tidy(posroot(simp(cas_expand(c_add(c_mul(x, x), c_mul(y, y))))));
            approx(m, n1, sizeof n1);
            row("Total force=", m, n1);
            if(!has_letters(x) && !has_letters(y) && ev(m) > 0) {
                double a = atan2(fabs(ev(y)), fabs(ev(x))) * 180 / M_PI;
                if(fb.f[q->ref].kind == FB_COMP) {
                    numtxt(a, n1, sizeof n1);
                    snprintf(t, sizeof t, "%s" DEG " to horizontal", n1);
                    row(t, 0, "");
                    snprintf(t, sizeof t, "%s%s", ev(y) < 0 ? "down" : "up",
                             ev(x) < -1e-12 ? " and to the left" : ev(x) > 1e-12 ? " and to the right" : "");
                }
                else {
                    numtxt(a, n1, sizeof n1);
                    snprintf(t, sizeof t, "%s" DEG " to the normal", n1);
                }
                row(t, 0, "");
            }
        }
        if(q->kind == FB_E_MSUM && !q->txt[0]) {
            cx m = tidy(with_solutions(build_eq(i, t, sizeof t)));
            snprintf(t, sizeof t, "M(%c)=", point_ok(q->ref) ? fb.p[q->ref].name : '?');
            row(t, m, "");
            sense_row("Couple:", m);
        }
        if(q->kind == FB_E_COND) {
            build_eq(i, t, sizeof t);
            strcat(t, ":");
            range_row(t, with_solutions(P(q->txt)));
        }
        if(q->kind == FB_E_SHOW) {
            cx r = P(q->txt);
            if(c_type(r) != C_REL) continue;
            cx d = with_solutions(c_sub(c_arg(r, 0), c_arg(r, 1)));
            double keep = smp[S_THETA];
            bool same = is_zero(simp(d));
            smp[S_THETA] = 0.83;
            if(same && !is_zero(d)) same = false;
            smp[S_THETA] = keep;
            /* or the printed equation is one of the chosen lines rearranged: the
               two sides differ by a constant factor wherever the letters are */
            cx whole = c_sub(c_arg(r, 0), c_arg(r, 1));
            if(fb.g98) whole = cas_subst(whole, 6, c_rat(49, 5));
            for(int j = 0; j < shown_n && !same; j++) {
                cx e = fb.g98 ? cas_subst(shown_eq[j], 6, c_rat(49, 5)) : shown_eq[j];
                double base[S_COUNT], ratio = 0;
                bool ok = true;
                memcpy(base, smp, sizeof base);
                for(int k = 0; k < 3 && ok; k++) {
                    for(int s = 0; s < S_COUNT; s++) smp[s] = base[s] * (1 + 0.11 * ((s * 7 + k * 3) % 5));
                    double a = ev(whole), b = ev(e);
                    if(!isfinite(a) || !isfinite(b) || fabs(b) < 1e-12 || fabs(a) < 1e-12) ok = false;
                    else if(k && fabs(a / b - ratio) > 1e-9 * fabs(ratio)) ok = false;
                    else ratio = a / b;
                }
                memcpy(smp, base, sizeof base);
                if(ok) { snprintf(t, sizeof t, "As printed (line %d): ", j + 1); row(t, r, ""); same = true; d = 0; }
            }
            if(same && d) row("As printed: ", r, "");
            else if(!same) row("Not the printed result: ", r, "");
        }
    }
    for(int i = 0; i < fb.nf; i++) {
        fb_force_t const *f = &fb.f[i];
        if(f->kind == FB_COUPLE && one_letter(f->mag) >= 0)
            for(int u = 0; u < nunk; u++) if(unk[u] == one_letter(f->mag) && sol[u]) sense_row("Couple:", sol[u]);
        if(!f->fr[0] || f->kind == FB_COMP || f->kind >= FB_COUPLE || (limiting >> i & 1)) continue;
        cx R, F, mu = with_solutions(mu_of(i));
        parts(i, &R, &F);
        R = with_solutions(R); F = with_solutions(F);
        bool open = false;
        for(int u = 0; u < nunk; u++) if(!sol[u] && (!c_free_of(R, unk[u]) || !c_free_of(F, unk[u]))) open = true;
        if(open) continue;
        F = absv(F);
        char fn[8], rn[30];
        snprintf(fn, sizeof fn, "%s", f->fr);
        fb_text(P(f->mag), rn, sizeof rn);
        bool topple = asked >> i & 1;
        if(!f->mu[0] && !c_free_of(mu, FB_MU)) {
            /* least mu */
            cx least = tanify(tidy(c_div(F, R)));
            approx(least, n1, sizeof n1);
            snprintf(t, sizeof t, "%s" LE MU "%s: " MU GE, fn, rn);
            row(t, least, n1);
            if(topple) row("It topples first if " MU ">", least, n1);
            continue;
        }
        cx lim = c_mul(mu, R);
        if(!has_letters(F) && !has_letters(lim)) {
            double a = ev(F), b = ev(lim);
            numtxt(a, n1, sizeof n1);
            numtxt(b, n2, sizeof n2);
            if(topple) {
                snprintf(t, sizeof t, "About to topple: %s=%s, " MU "%s=%s", fn, n1, rn, n2);
                row(t, 0, "");
                snprintf(t, sizeof t, "%s%s" MU "%s: %s first", fn, a <= b ? "<" : ">", rn, a <= b ? "topples" : "slides");
            }
            else {
                snprintf(t, sizeof t, "%s=%s, " MU "%s=%s", fn, n1, rn, n2);
                row(t, 0, "");
                snprintf(t, sizeof t, "%s%s" MU "%s: %s", fn, a <= b + 1e-9 ? LE : ">", rn, a <= b + 1e-9 ? "does not slide" : "it slides");
            }
            row(t, 0, "");
            continue;
        }
        snprintf(t, sizeof t, topple ? "It topples first if" : "%s" LE MU "%s:", fn, rn);
        range_row(t, c_sub(lim, F));
    }
}

int fb_solve(void)
{
    if(!fb_row) fb_row = malloc(FB_ROWS * sizeof *fb_row);
    fb_nwork = fb_nrow = 0;
    if(!fb_row || !start()) return FB_MEMORY;
    cx eq[FB_MAXE];
    int8_t no[FB_MAXE];
    int ne = 0, questions = 0;
    char t[FB_ROWLEN + 8], line[FB_ROWLEN];
    for(int i = 0; i < fb.ne; i++) {
        cx s = build_eq(i, line, sizeof line);
        if(fb.e[i].kind == FB_E_MSUM && !fb.e[i].txt[0]) { row(line, 0, ""); questions++; continue; }
        if(!s) { if(line[0]) questions++; continue; }
        snprintf(t, sizeof t, "%d. %s", ne + 1, line);
        row(t, 0, "");
        eq[ne] = s;
        no[ne] = (int8_t)(ne + 1);
        ne++;
    }
    if(cas_error == CAS_MEMORY) return FB_MEMORY;
    if(bad) return FB_BAD_TEXT;
    if(cas_error) return cas_error == CAS_MEMORY ? FB_MEMORY : FB_MATH;
    if(!ne && !questions) return FB_NO_EQ;
    nunk = fb.nunk;
    memcpy(unk, fb.unk, sizeof unk);
    if(!nunk) nunk = defaults(unk, eq, ne);
    /* an unknown that is in none of the equations is not looked for */
    int kept = 0;
    for(int u = 0; u < nunk; u++)
        for(int j = 0; j < ne; j++) if(!c_free_of(eq[j], unk[u])) { unk[kept++] = unk[u]; break; }
    nunk = kept;
    int nord = 0;
    cx orig[FB_MAXE];
    memcpy(orig, eq, sizeof orig);
    memcpy(shown_eq, eq, sizeof shown_eq);
    shown_n = ne;
    for(int u = 0; u < nunk; u++) sol[u] = 0;
    while(nord < nunk) {
        int best = -1, bu = -1, bc = 99, bd = 0;
        cx bv = 0;
        for(int j = 0; j < ne; j++) {
            if(!eq[j]) continue;
            int cnt = 0, one = -1;
            for(int u = 0; u < nunk; u++) if(!sol[u] && !c_free_of(eq[j], unk[u])) { cnt++; one = u; }
            if(!cnt || cnt >= bc) continue;
            cx num = cas_expand(numer(eq[j])), c[3];
            if(cas_error) return cas_error == CAS_MEMORY ? FB_MEMORY : FB_MATH;
            /* a force it is linear in; an angle only when it is the last one */
            for(int pass = 0; pass < 2 && cnt < bc; pass++)
                for(int u = 0; u < nunk; u++) {
                    if(sol[u] || c_free_of(num, unk[u]) || (int)(angmask >> unk[u] & 1) != pass) continue;
                    int err = cas_error;
                    int d = cas_poly(num, unk[u], c, 2);
                    if(cas_error != CAS_MEMORY) cas_error = err;
                    if(d == 1 && !is_zero(c[1])) { best = j; bu = u; bc = cnt; bd = 1; bv = c_neg(c_div(c[0], c[1])); break; }
                    if(cnt == 1) { best = j; bu = one; bc = cnt; bd = 2; bv = num; break; }
                }
        }
        if(best < 0) break;
        char name[4];
        fb_sym_name(unk[bu], name);
        tan_row = false;
        int err = cas_error;
        cx v = bd == 1 ? bv : solve_one(bv, unk[bu], no[best]);
        if(cas_error == CAS_MEMORY) return FB_MEMORY;
        cas_error = err;
        if(!v) { eq[best] = 0; row("No exact root found", 0, ""); continue; }
        v = tidy(v);
        snprintf(t, sizeof t, "From %d: %s=", no[best], name);
        if(!tan_row && (angmask >> unk[bu] & 1) && !has_letters(v)) {
            size_t n = strlen(t);
            numtxt(ev(v) * 180 / M_PI, t + n, (int)(sizeof t - n - 2));
            strcat(t, DEG);
            row(t, 0, "");
        }
        else if(!tan_row) row(t, tanify(v), "");
        /* the answers so far in what is still unknown; then each equation
           left, from its first form, as one fraction: its top */
        sub[bu] = (angmask >> unk[bu] & 1) && !has_letters(v) ? c_flt(ev(v)) : v;
        for(int a = 0; a < nunk; a++)
            if(sol[a] && !c_free_of(sol[a], unk[bu])) {
                cx w = cas_subst(sol[a], unk[bu], sub[bu]);
                sol[a] = sub[a] = tidy(c_type(sub[bu]) == C_FLT ? fold(w) : w);
            }
        sol[bu] = v;
        nord++;
        eq[best] = 0;
        for(int j = 0; j < ne; j++)
            if(eq[j] && !c_free_of(eq[j], unk[bu])) eq[j] = numer(with_solutions(orig[j]));
        if(cas_error) return cas_error == CAS_MEMORY ? FB_MEMORY : FB_MATH;
    }
    for(int j = 0; j < ne; j++) if(eq[j]) eq[j] = orig[j];
    if(cas_error) return cas_error == CAS_MEMORY ? FB_MEMORY : FB_MATH;
    bool wrong = false;
    for(int j = 0; j < ne; j++) {
        if(!eq[j]) continue;
        bool open = false;
        for(int u = 0; u < nunk; u++) if(!sol[u] && !c_free_of(eq[j], unk[u])) open = true;
        if(open || is_zero(simp(with_solutions(eq[j])))) continue;
        snprintf(t, sizeof t, "Line %d does not hold with these", no[j]);
        row(t, 0, "");
        wrong = true;
    }
    fb_nwork = fb_nrow;
    char missing[40] = "";
    for(int u = 0; u < nunk; u++) {
        char name[4], lab[12], tail[24];
        fb_sym_name(unk[u], name);
        if(!sol[u]) { if(strlen(missing) < 30) { if(missing[0]) strcat(missing, ", "); strcat(missing, name); } continue; }
        cx v = sol[u];
        if((angmask >> unk[u] & 1) && !has_letters(v)) {
            numtxt(ev(v) * 180 / M_PI, tail, sizeof tail);
            snprintf(t, sizeof t, "%s=%s" DEG, name, tail);
            row(t, 0, "");
            continue;
        }
        snprintf(lab, sizeof lab, "%s=", name);
        approx(v, tail, sizeof tail);
        row(lab, tanify(v), tail);
    }
    if(missing[0]) { snprintf(t, sizeof t, "Not found: %s (add an equation)", missing); row(t, 0, ""); }
    answers();
    if(cas_error == CAS_MEMORY) return FB_MEMORY;
    cas_error = 0;
    return wrong && fb_nrow == fb_nwork ? FB_NO_SOLUTION : FB_OK;
}

/* row i of the equations is one (it gets a number), not a question */
bool fb_is_equation(int i)
{
    int k = fb.e[i].kind;
    if(k == FB_E_TOTAL || k == FB_E_MSUM) return fb.e[i].txt[0] != 0;
    return k <= FB_E_TYPED || k == FB_E_MOMX || k == FB_E_MOMY;
}

/* a typed text as it is shown (Casio codes); false: it does not parse */
bool fb_show(char const *ascii, char *out, int size)
{
    out[0] = 0;
    if(!ascii[0]) return true;
    if(!cas_init(0, 0, 0)) return false;
    cas_reset();
    cas_slot_name[0] = MU;
    cx a = cas_parse(ascii);
    if(!a || cas_error) { cas_error = 0; return false; }
    fb_text(a, out, size);
    return true;
}

/* which way part k of force i points, in degrees from the x axis (at the
   letters' sample values); NAN if it has no direction */
static double angle_of(int i, int k)
{
    prim_t p;
    if(!prim(i, k, fb.f[i].body == 1 ? 1 : 0, &p) || p.couple || p.out) return NAN;
    double x = ev(p.fx), y = ev(p.fy);
    if(p.mag) { double m = ev(p.mag); if(m < 0) { x = -x; y = -y; } }
    if(!isfinite(x) || !isfinite(y) || (fabs(x) < 1e-12 && fabs(y) < 1e-12)) return NAN;
    return atan2(y, x) * 180 / M_PI;
}
double fb_force_angle(int i, int k)
{
    return start() ? angle_of(i, k) : NAN;
}
/* every force's at once: a[2i] the force, a[2i+1] its friction */
void fb_force_angles(double *a)
{
    bool ok = start();
    for(int i = 0; i < fb.nf; i++) for(int k = 0; k < 2; k++) a[2 * i + k] = ok ? angle_of(i, k) : NAN;
}
/* every equation as written, at once */
void fb_lines(char (*out)[FB_ROWLEN])
{
    bool ok = start();
    for(int i = 0; i < fb.ne; i++) {
        out[i][0] = 0;
        if(ok) build_eq(i, out[i], FB_ROWLEN);
        if(!out[i][0]) strcpy(out[i], "?");
    }
}

int fb_layout(double *x, double *y)
{
    if(!start() || bad) return 0;
    for(int i = 0; i < fb.np; i++) {
        x[i] = ev(PX[i]);
        y[i] = ev(PY[i]);
        if(!isfinite(x[i]) || !isfinite(y[i])) return 0;
    }
    return fb.np;
}

//--- Screens --------------------------------------------------------------------------------
#ifndef FB_HOST

#include "equation.h"
#include "eqapp.h"

extern bopti_image_t img_eq_execute;
bool keypad_type(cursor_t *c, int k);
void working_view(expr_t const *q, expr_t *const *work, int nwork);     /* calc.c */
extern char working_title[48];                                          /* calc.c: the viewer's title row */

#define VALUE_Y 48
#define VISIBLE 6                       /* 24-row lines */

enum { RW_POINT, RW_ADD_POINT, RW_FORCE, RW_ADD_FORCE, RW_EQ, RW_ADD_EQ, RW_EXEC };

static int lit, top, shift;             /* the list: row lit, first shown, the lit row slid left (characters) */
static bool two;                        /* two bodies: the lists ask which */
static char (*eqline)[FB_ROWLEN];       /* the equations as written */
static char (*rowtxt)[FB_ROWLEN];       /* every row of the list, made when the problem changes */
static double fang[2 * FB_MAXF];        /* which way each force points */
#define LIST_ROWS (FB_MAXP + FB_MAXF + FB_MAXE + 4)
static expr_t *res[FB_ROWS];            /* the last answer's rows, drawn */
static int nres, nwork_rows, res_top, res_x;
static bool res_more;

static int rows(void) { return fb.np + fb.nf + fb.ne + 4; }
static int row_kind(int r, int *i)
{
    *i = r;
    if(r < fb.np) return RW_POINT;
    if(r == fb.np) return RW_ADD_POINT;
    *i = r - fb.np - 1;
    if(*i < fb.nf) return RW_FORCE;
    if(*i == fb.nf) return RW_ADD_FORCE;
    *i -= fb.nf + 1;
    if(*i < fb.ne) return RW_EQ;
    return *i == fb.ne ? RW_ADD_EQ : RW_EXEC;
}

static void row_text(int r, char *out, int size);
static void refresh(void)
{
    if(!eqline) eqline = malloc(FB_MAXE * sizeof *eqline);
    if(!rowtxt) rowtxt = malloc(LIST_ROWS * sizeof *rowtxt);
    if(!eqline || !rowtxt) return;
    fb_lines(eqline);
    fb_force_angles(fang);
    for(int r = 0; r < fb.np + fb.nf + fb.ne + 4; r++) row_text(r, rowtxt[r], FB_ROWLEN);
}

static char const *dir_word(double a)
{
    static char const *const w[8] = { "\xe6\x91", "\xe6\x97", "\xe6\x92", "\xe6\x96", "\xe6\x90", "\xe6\x99",
        "\xe6\x93", "\xe6\x98" };
    if(isnan(a)) return "";
    if(a < 0) a += 360;
    int s = (int)floor(a / 90 + 0.5) % 4;
    if(fabs(a - 90 * floor(a / 90 + 0.5)) < 1) return w[2 * s];
    return w[2 * ((int)floor(a / 90) % 4) + 1];
}

static void row_text(int r, char *out, int size)
{
    int i, k = row_kind(r, &i);
    char a[40], b[40], c[40];
    static char const *const body[3] = { "1: ", "2: ", "1-2: " };
    out[0] = 0;
    if(k == RW_ADD_POINT) snprintf(out, size, "+ Point");
    if(k == RW_ADD_FORCE) snprintf(out, size, "+ Force");
    if(k == RW_ADD_EQ) snprintf(out, size, "+ Equation");
    if(k == RW_POINT) {
        fb_point_t const *p = &fb.p[i];
        fb_show(p->x, a, sizeof a);
        fb_show(p->y, b, sizeof b);
        char bn = p->base < fb.np ? fb.p[p->base].name : '?', tn = p->to < fb.np ? fb.p[p->to].name : '?';
        if(p->kind == FB_PT_XY) snprintf(out, size, "%c (%s, %s)", p->name, a[0] ? a : "0", b[0] ? b : "0");
        else if(p->kind == FB_PT_ON) snprintf(out, size, "%c on %c%c, %s from %c", p->name, bn, tn, a, bn);
        else snprintf(out, size, "%c %s from %c at %s%s", p->name, a, bn, b[0] ? b : "0", (unsigned char)b[0] > '9' ? "" : DEG);
    }
    if(k == RW_FORCE) {
        fb_force_t const *f = &fb.f[i];
        char at = f->at < fb.np ? fb.p[f->at].name : '?', to = f->to < fb.np ? fb.p[f->to].name : '?';
        char const *bd = two ? body[f->body % 3] : "";
        fb_show(f->mag, a, sizeof a);
        fb_show(f->ang, b, sizeof b);
        switch(f->kind) {
        case FB_COUPLE: snprintf(out, size, "%sCouple %s", bd, a); break;
        case FB_COMP: snprintf(out, size, "%s%s, %s at %c", bd, a, b, at); break;
        case FB_OUT: snprintf(out, size, "%s%s %s at %c (plan view)", bd, a, f->to == 1 ? "down" : "up", at); break;
        case FB_TOWARD: snprintf(out, size, "%s%s at %c towards %c", bd, a, at, to); break;
        default:
            snprintf(c, sizeof c, "%s", dir_word(fang[2 * i]));
            if(f->fr[0]) {
                char m[40] = "";
                if(f->mu[0]) { fb_show(f->mu, b, sizeof b); snprintf(m, sizeof m, ", " MU "=%s", b); }
                snprintf(out, size, "%s%s %s, %s %s at %c%s", bd, a, c, f->fr, dir_word(fang[2 * i + 1]), at, m);
            }
            else if(f->kind == FB_DIR && f->ang[0] && strcmp(f->ang, "0")) {
                static char const *const ax[4] = { "\xe6\x91", "\xe6\x92", "\xe6\x90", "\xe6\x93" };
                snprintf(out, size, "%s%s %s at %c (%s%s from %s)", bd, a, c, at, b, (unsigned char)b[0] > '9' ? "" : DEG, ax[f->to & 3]);
            }
            else snprintf(out, size, "%s%s %s at %c", bd, a, c, at);
        }
    }
    if(k == RW_EQ && eqline) snprintf(out, size, "%s", eqline[i]);
}

/* s from its skip-th character, cut to w pixels */
static void fit(char const *s, int skip, int w, char *out, int size)
{
    int n = 0;
    out[0] = 0;
    while(*s) {
        unsigned char ch = (unsigned char)*s;
        int len = (ch == 0x7f || ch == 0xe5 || ch == 0xe6 || ch == 0xe7 || ch == 0xf7 || ch == 0xf9) && s[1] ? 2 : 1;
        if(skip > 0) { skip--; s += len; continue; }
        if(n + len >= size) break;
        memcpy(out + n, s, len);
        out[n + len] = 0;
        if(os_text_width(OSF_MENU, out) > w) { out[n] = 0; break; }
        n += len;
        s += len;
    }
}

static void draw_list(void)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Free Body");
    int total = rows();
    if(lit >= total) lit = total - 1;
    if(lit < top) top = lit;
    if(lit >= top + VISIBLE) top = lit - VISIBLE + 1;
    for(int r = top; r < total && r < top + VISIBLE; r++) {
        int i, k = row_kind(r, &i), y = VALUE_Y + 24 * (r - top);
        bool on = r == lit;
        if(k == RW_EXEC) {
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, on ? 24 : 0, 90, 24, DIMAGE_NONE);
            continue;
        }
        bool add = k == RW_ADD_POINT || k == RW_ADD_FORCE || k == RW_ADD_EQ;
        char t[FB_ROWLEN + 8], cut[FB_ROWLEN + 8];
        if(on) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
        snprintf(t, sizeof t, "%s", rowtxt ? rowtxt[r] : "");
        if(k == RW_EQ && fb_is_equation(i)) {
            int n = 0;
            char num[8];
            for(int j = 0; j <= i; j++) n += fb_is_equation(j);
            snprintf(num, sizeof num, "%d.", n);
            eq_put(2, y + 3, OSF_MENU, on ? OS_WHITE : EQ_BLUE, num);
        }
        fit(t, on ? shift : 0, at_right(374) - 24, cut, sizeof cut);
        eq_put(24, y + 3, OSF_MENU, on ? OS_WHITE : add ? EQ_BLUE : OS_BLACK, cut);
    }
    if(total > VISIBLE) {
        int track = at_bottom(192) - VALUE_Y;
        int y0 = VALUE_Y + track * top / total, y1 = VALUE_Y + track * (top + VISIBLE) / total - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
    eq_tab_bar(TB_SETUP);
}

/* A typed value under label; an empty line keeps what is there. False: BACK */
static bool ask(char const *label, char *buf, int size)
{
    char lab[64], now[40], t[160];
    while(1) {
        fb_show(buf, now, sizeof now);
        if(now[0]) snprintf(lab, sizeof lab, "%s (%s):", label, now);
        else snprintf(lab, sizeof lab, "%s:", label);
        expr_t *e = m2_new(NULL, 0, false);
        bool ok = popup_input(lab, e, draw_list, -1);
        bool empty = m2_empty(e);
        m2_to_ascii(e, t, sizeof t);
        m2_free(e);
        if(!ok) return false;
        if(empty) return true;
        if((int)strlen(t) >= size) { eq_error("Too long", NULL, draw_list); continue; }
        if(!fb_show(t, now, sizeof now)) { eq_error("Syntax ERROR", NULL, draw_list); continue; }
        strcpy(buf, t);
        return true;
    }
}

static int pick_point(char const *title, int cur)
{
    static char names[FB_MAXP][2];
    popitem_t it[FB_MAXP];
    if(!fb.np) { eq_error("Add a point first", NULL, draw_list); return -1; }
    for(int i = 0; i < fb.np; i++) { names[i][0] = fb.p[i].name; names[i][1] = 0; it[i] = (popitem_t){ names[i], NULL, 0 }; }
    return popup_list(title, it, fb.np, cur < fb.np ? cur : 0, draw_list);
}

static int choose(char const *title, char const *const *names, int n, int cur)
{
    popitem_t it[16];
    for(int i = 0; i < n; i++) it[i] = (popitem_t){ names[i], NULL, 0 };
    return popup_list(title, it, n, cur < n ? cur : 0, draw_list);
}

static bool point_wizard(int at, bool fresh)
{
    static char const *const kinds[3] = { "Coordinates (x, y)", "On a Rod: Distance Along", "Distance and Angle" };
    fb_point_t q = fb.p[at];
    if(fresh) {
        memset(&q, 0, sizeof q);
        for(q.name = 'A'; q.name < 'Z'; q.name++) {
            bool used = false;
            for(int i = 0; i < fb.np; i++) if(fb.p[i].name == q.name) used = true;
            if(!used) break;
        }
    }
    int k = choose("Point", kinds, fb.np ? 3 : 1, q.kind);
    if(k < 0) return false;
    q.kind = (uint8_t)k;
    if(!fresh) {
        char n[4] = { q.name, 0 }, was = q.name;
        if(!ask("Name", n, 2)) return false;
        if(n[0] >= 'A' && n[0] <= 'Z') q.name = n[0];
        for(int i = 0; i < fb.np; i++) if(i != at && fb.p[i].name == q.name) q.name = was;
    }
    int b;
    if(k == FB_PT_XY) { if(!ask("x", q.x, FB_TXT) || !ask("y", q.y, FB_TXT)) return false; }
    else {
        if((b = pick_point(k == FB_PT_ON ? "Rod From" : "From", q.base)) < 0) return false;
        q.base = (uint8_t)b;
        if(k == FB_PT_ON) { if((b = pick_point("Rod To", q.to)) < 0) return false; q.to = (uint8_t)b; }
        if(!ask("Distance", q.x, FB_TXT)) return false;
        if(k == FB_PT_POLAR && !ask("Angle to Horizontal", q.y, FB_TXT)) return false;
        if(q.base == at || (k == FB_PT_ON && (q.to == at || q.to == q.base))) { eq_error("Not that point", NULL, draw_list); return false; }
    }
    fb.p[at] = q;
    return true;
}

static bool ask_body(uint8_t *body, bool both)
{
    static char const *const b3[3] = { "Body 1", "Body 2", "Joins 1 and 2 (Hinge, String)" };
    static char const *const e3[3] = { "Body 1", "Body 2", "Both Together" };
    if(!two) return true;
    int b = choose(both ? "For" : "Acts On", both ? e3 : b3, 3, *body);
    if(b < 0) return false;
    *body = (uint8_t)b;
    return true;
}

/* the first of the letters in list that no force uses yet */
static void free_letter(char const *list, char *out)
{
    for(; *list; list++) {
        bool used = false;
        for(int i = 0; i < fb.nf; i++)
            if((fb.f[i].mag[0] == *list && !fb.f[i].mag[1]) || fb.f[i].fr[0] == *list || (fb.f[i].ang[0] == *list && !fb.f[i].ang[1])) used = true;
        if(!used) break;
    }
    out[0] = *list ? *list : 'Z';
    out[1] = 0;
}

static bool force_wizard(int at, bool fresh)
{
    static char const *const kinds[8] = { "Weight", "Force", "Contact: Normal, Friction", "Towards a Point (String)",
        "At Right Angles to a Rod", "Components X, Y (Hinge)", "Couple", "Vertical (Plan View)" };
    static char const *const axes[4] = { "\xe6\x91 Right", "\xe6\x92 Up", "\xe6\x90 Left", "\xe6\x93 Down" };
    static char const *const turn[2] = { "Anticlockwise", "Clockwise" };
    fb_force_t keep = fb.f[at], *f = &fb.f[at];
    int was = keep.kind == FB_DIR ? keep.fr[0] ? 2 : keep.to == 3 && !keep.ang[0] ? 0 : 1 : keep.kind + 2;
    int k = choose("Force", kinds, 8, fresh ? 0 : was), b;
    if(k < 0) return false;
    if(fresh || k != was) {
        memset(f, 0, sizeof *f);
        f->body = keep.body < 3 && !fresh ? keep.body : 0;
        f->at = fresh ? 0 : keep.at;
    }
    bool ok = false;
    do {
        if(k != 6) { if((b = pick_point("Acts At", f->at)) < 0) break; f->at = (uint8_t)b; }
        switch(k) {
        case 0:
            f->kind = FB_DIR; f->to = 3;
            ok = ask("Weight", f->mag, FB_TXT) && f->mag[0];
            break;
        case 1:
            f->kind = FB_DIR;
            if(!ask("Size", f->mag, FB_TXT) || !f->mag[0]) break;
            if((b = choose("Direction", axes, 4, f->to)) < 0) break;
            f->to = (uint8_t)b;
            if(!ask("Angle From It (0: None)", f->ang, FB_TXT)) break;
            if(!strcmp(f->ang, "0")) f->ang[0] = 0;
            if(f->ang[0]) { if((b = choose("Turned", turn, 2, f->flags & FB_CW)) < 0) break; f->flags = (uint8_t)b; }
            ok = true;
            break;
        case 2: {
            static char const *const walls[5] = { "\xe6\x92 Up (Floor)", "\xe6\x91 Right (Wall on the Left)", "\xe6\x90 Left (Wall on the Right)",
                "\xe6\x93 Down", "Slope at an Angle" };
            static uint8_t const ax[5] = { 1, 0, 2, 3, 1 };
            f->kind = FB_DIR;
            if(!f->mag[0]) free_letter("RNSPQ", f->mag);
            if(!ask("Normal Reaction", f->mag, FB_TXT)) break;
            if((b = choose("Normal Points", walls, 5, f->ang[0] ? 4 : f->to == 1 ? 0 : f->to == 0 ? 1 : f->to)) < 0) break;
            f->to = ax[b];
            if(b == 4) {
                static char const *const rise[2] = { "Slope Rises to the Right", "Slope Rises to the Left" };
                if(!ask("Slope Angle", f->ang, FB_TXT) || !f->ang[0]) break;
                if((b = choose("Slope", rise, 2, f->flags & FB_CW)) < 0) break;
                f->flags = (uint8_t)((f->flags & ~FB_CW) | b);
            }
            else f->ang[0] = 0, f->flags &= ~FB_CW;
            /* friction: either way along the surface, by where it points */
            char l1[40], l2[40], had = f->fr[0];
            char const *fr3[3] = { "Smooth: No Friction", l1, l2 };
            f->fr[0] = 'F'; f->fr[1] = 0;
            f->flags &= ~FB_FR_CW;
            snprintf(l1, sizeof l1, "Friction %s", dir_word(fb_force_angle(at, 1)));
            f->flags |= FB_FR_CW;
            snprintf(l2, sizeof l2, "Friction %s", dir_word(fb_force_angle(at, 1)));
            f->flags = keep.flags & FB_FR_CW ? f->flags : f->flags & ~FB_FR_CW;
            f->fr[0] = had;
            if((b = choose("Friction", fr3, 3, !had ? 0 : f->flags & FB_FR_CW ? 2 : 1)) < 0) break;
            if(!b) { f->fr[0] = 0; ok = true; break; }
            f->flags = (uint8_t)((f->flags & ~FB_FR_CW) | (b == 2 ? FB_FR_CW : 0));
            if(!had) { f->fr[0] = 0; char l[2]; free_letter("FHJKL", l); f->fr[0] = l[0]; f->fr[1] = 0; }
            if(!ask("Friction", f->fr, 2)) break;
            ok = ask(MU " (Empty: Unknown)", f->mu, FB_TXT);
            break; }
        case 3: case 4:
            f->kind = k == 3 ? FB_TOWARD : FB_PERP;
            if(!f->mag[0]) free_letter(k == 3 ? "TSUV" : "NRSPQ", f->mag);
            if(!ask("Size", f->mag, FB_TXT)) break;
            if((b = pick_point(k == 3 ? "Towards" : "Rod Through", f->to)) < 0) break;
            f->to = (uint8_t)b;
            if(f->to == f->at) { eq_error("Not the same point", NULL, draw_list); break; }
            if(k == 4) {
                char l1[40], l2[40];
                char const *side[2] = { l1, l2 };
                f->flags &= ~FB_CW;
                snprintf(l1, sizeof l1, "Pointing %s", dir_word(fb_force_angle(at, 0)));
                f->flags |= FB_CW;
                snprintf(l2, sizeof l2, "Pointing %s", dir_word(fb_force_angle(at, 0)));
                if((b = choose("Direction", side, 2, keep.flags & FB_CW)) < 0) break;
                f->flags = (uint8_t)b;
            }
            ok = true;
            break;
        case 5:
            f->kind = FB_COMP;
            if(!f->mag[0]) { free_letter("XUP", f->mag); free_letter("YVQ", f->ang); }
            ok = ask("To the Right", f->mag, FB_TXT) && ask("Up", f->ang, FB_TXT);
            break;
        case 6:
            f->kind = FB_COUPLE;
            if(!f->mag[0]) free_letter("CKL", f->mag);
            ok = ask("Size (Anticlockwise)", f->mag, FB_TXT);
            break;
        case 7: {
            static char const *const ud[2] = { "Up", "Down" };
            f->kind = FB_OUT;
            if(!ask("Size", f->mag, FB_TXT) || !f->mag[0]) break;
            if((b = choose("Direction", ud, 2, f->to & 1)) < 0) break;
            f->to = (uint8_t)b;
            ok = true;
            break; }
        }
        if(ok) ok = ask_body(&f->body, false);
    } while(0);
    if(!ok) fb.f[at] = keep;
    return ok;
}

/* a force with two parts (a rough contact, or X and Y); only: rough ones. -1: none picked */
static int pick_contact(char const *title, bool rough_only, int cur)
{
    static char names[FB_MAXF][28];
    char const *list[FB_MAXF];
    uint8_t idx[FB_MAXF];
    int n = 0, sel = 0;
    for(int i = 0; i < fb.nf; i++) {
        fb_force_t const *f = &fb.f[i];
        bool rough = f->kind <= FB_PERP && f->fr[0];
        if(!rough && (rough_only || f->kind != FB_COMP)) continue;
        snprintf(names[n], sizeof names[n], "%.9s, %.9s at %c", f->mag, rough ? f->fr : f->ang, f->at < fb.np ? fb.p[f->at].name : '?');
        if(i == cur) sel = n;
        list[n] = names[n];
        idx[n++] = (uint8_t)i;
    }
    if(!n) { eq_error(rough_only ? "Add a rough contact first" : "Add a contact first", NULL, draw_list); return -1; }
    if(n == 1) return idx[0];
    int r = choose(title, list, n, sel);
    return r < 0 ? -1 : idx[r];
}

static bool eq_wizard(int at, bool fresh)
{
    static char const *const kinds[14] = { "Resolve Horizontally", "Resolve Vertically", "Moments About a Point",
        "F=" MU "R at a Contact", "Resolve Along a Slope", "Resolve at Right Angles to It", "Type an Equation",
        "Total Contact Force", "Total Moment (a Couple)", "Condition " GE "0 (a Range)", "Slide or Topple",
        "Show That (Printed Result)", "Moments About a Line Along x", "Moments About a Line Along y" };
    static uint8_t const kind_of[14] = { FB_E_H, FB_E_V, FB_E_MOM, FB_E_FRIC, FB_E_ALONG, FB_E_PERP, FB_E_TYPED,
        FB_E_TOTAL, FB_E_MSUM, FB_E_COND, FB_E_SLIDE, FB_E_SHOW, FB_E_MOMX, FB_E_MOMY };
    fb_eq_t q = fb.e[at];
    int cur = 0, b;
    if(fresh) memset(&q, 0, sizeof q), q.body = two ? 0 : 2;
    else for(int i = 0; i < 14; i++) if(kind_of[i] == q.kind) cur = i;
    int k = choose("Equation", kinds, 14, cur);
    if(k < 0) return false;
    if(kind_of[k] != q.kind) q.txt[0] = 0, q.ref = 0;
    q.kind = kind_of[k];
    switch(q.kind) {
    case FB_E_MOM: case FB_E_MSUM: case FB_E_MOMX: case FB_E_MOMY:
        if((b = pick_point(q.kind == FB_E_MOM || q.kind == FB_E_MSUM ? "About" : "Line Through", q.ref)) < 0) return false;
        q.ref = (uint8_t)b;
        if(q.kind == FB_E_MSUM && !ask("Size (Clockwise: Minus)", q.txt, FB_TXT)) return false;
        break;
    case FB_E_FRIC: case FB_E_SLIDE: case FB_E_TOTAL:
        if((b = pick_contact("At", q.kind != FB_E_TOTAL, q.ref)) < 0) return false;
        q.ref = (uint8_t)b;
        if(q.kind == FB_E_TOTAL && !ask("Its Size (Empty: Find It)", q.txt, FB_TXT)) return false;
        break;
    case FB_E_ALONG: case FB_E_PERP:
        if(!ask("Slope Angle", q.txt, FB_TXT) || !q.txt[0]) return false;
        break;
    case FB_E_TYPED: case FB_E_SHOW:
        if(!ask(q.kind == FB_E_SHOW ? "Printed Result (T=...)" : "Equation", q.txt, sizeof q.txt) || !strchr(q.txt, '=')) return false;
        break;
    case FB_E_COND:
        if(!ask("What Is " GE "0", q.txt, sizeof q.txt) || !q.txt[0]) return false;
        break;
    }
    if(q.kind != FB_E_FRIC && q.kind != FB_E_TYPED && q.kind != FB_E_SHOW && q.kind != FB_E_COND
       && q.kind != FB_E_SLIDE && q.kind != FB_E_TOTAL && !ask_body(&q.body, true)) return false;
    fb.e[at] = q;
    return true;
}

static void delete_row(int r)
{
    int i, k = row_kind(r, &i);
    if(k == RW_POINT) {
        bool used = false;
        for(int j = 0; j < fb.np; j++) if(j != i && fb.p[j].kind != FB_PT_XY && (fb.p[j].base == i || (fb.p[j].kind == FB_PT_ON && fb.p[j].to == i))) used = true;
        for(int j = 0; j < fb.nf; j++)
            if((fb.f[j].kind != FB_COUPLE && fb.f[j].at == i) || ((fb.f[j].kind == FB_TOWARD || fb.f[j].kind == FB_PERP) && fb.f[j].to == i)) used = true;
        for(int j = 0; j < fb.ne; j++) {
            int q = fb.e[j].kind;
            if((q == FB_E_MOM || q == FB_E_MSUM || q == FB_E_MOMX || q == FB_E_MOMY) && fb.e[j].ref == i) used = true;
        }
        if(used) { eq_error("That point is used", NULL, draw_list); return; }
        for(int j = 0; j < fb.np; j++) { if(fb.p[j].base > i) fb.p[j].base--; if(fb.p[j].to > i) fb.p[j].to--; }
        for(int j = 0; j < fb.nf; j++) {
            if(fb.f[j].at > i) fb.f[j].at--;
            if((fb.f[j].kind == FB_TOWARD || fb.f[j].kind == FB_PERP) && fb.f[j].to > i) fb.f[j].to--;
        }
        for(int j = 0; j < fb.ne; j++) {
            int q = fb.e[j].kind;
            if((q == FB_E_MOM || q == FB_E_MSUM || q == FB_E_MOMX || q == FB_E_MOMY) && fb.e[j].ref > i) fb.e[j].ref--;
        }
        memmove(&fb.p[i], &fb.p[i + 1], (fb.np - i - 1) * sizeof fb.p[0]);
        fb.np--;
    }
    if(k == RW_FORCE) {
        for(int j = fb.ne - 1; j >= 0; j--) {
            int q = fb.e[j].kind;
            if(q != FB_E_FRIC && q != FB_E_SLIDE && q != FB_E_TOTAL) continue;
            if(fb.e[j].ref > i) fb.e[j].ref--;
            else if(fb.e[j].ref == i) { memmove(&fb.e[j], &fb.e[j + 1], (fb.ne - j - 1) * sizeof fb.e[0]); fb.ne--; }
        }
        memmove(&fb.f[i], &fb.f[i + 1], (fb.nf - i - 1) * sizeof fb.f[0]);
        fb.nf--;
    }
    if(k == RW_EQ) { memmove(&fb.e[i], &fb.e[i + 1], (fb.ne - i - 1) * sizeof fb.e[0]); fb.ne--; }
    fb.nunk = 0;
}

static void solve_for(void)
{
    uint8_t sym[16], on[FB_MAXU];
    static char names[16][4];
    int n = fb_symbols(sym, 16), non = fb.nunk, sel = 0;
    if(!n) { eq_error("Add an equation first", NULL, draw_list); return; }
    memcpy(on, fb.unk, sizeof on);
    if(!non) non = fb_default_unknowns(on);
    while(1) {
        popitem_t it[16];
        for(int i = 0; i < n; i++) {
            bool tick = false;
            for(int u = 0; u < non; u++) if(on[u] == sym[i]) tick = true;
            fb_sym_name(sym[i], names[i]);
            it[i] = (popitem_t){ names[i], NULL, (uint8_t)(POP_CHECK_ANY | (tick ? POP_CHECK : 0)) };
        }
        int r = popup_list("Solve For", it, n, sel, draw_list);
        if(r < 0) break;
        sel = r;
        int u = 0;
        while(u < non && on[u] != sym[r]) u++;
        if(u < non) { memmove(&on[u], &on[u + 1], non - u - 1); non--; }
        else if(non < FB_MAXU) on[non++] = sym[r];
    }
    /* kept in the list's order; none ticked: the forces' own letters again */
    fb.nunk = 0;
    for(int i = 0; i < n; i++) for(int u = 0; u < non; u++) if(on[u] == sym[i]) fb.unk[fb.nunk++] = sym[i];
}

static void free_result(void)
{
    for(int i = 0; i < nres; i++) m2_free(res[i]);
    nres = 0;
}

static bool solve(void)
{
    static char const *const msg[] = { "", "Add an equation first", "Syntax ERROR", "Memory ERROR", "No Solution", "Math ERROR" };
    free_result();
    int rc = fb_solve();
    if(rc != FB_OK) { eq_error(msg[rc], rc == FB_BAD_TEXT ? "Check the points" : NULL, draw_list); return false; }
    nwork_rows = 0;
    for(int i = 0; i < fb_nrow && nres < FB_ROWS - 1; i++) {
        expr_t *e = m2_new(NULL, 0, false);
        int w, lw, up, down;
        if(i == fb_nwork) nwork_rows = nres;
        char whole[FB_ROWLEN + 80];
        bool text = !fb_row[i].e || fb_as_text(fb_row[i].e);
        if(fb_row[i].e && text) {
            size_t n = (size_t)snprintf(whole, sizeof whole, "%s", fb_row[i].t);
            fb_text(fb_row[i].e, whole + n, (int)(sizeof whole - n - 24));
            strcat(whole, fb_row[i].tail);
        }
        else snprintf(whole, sizeof whole, "%s", fb_row[i].t);
        if(!text) cas_show(fb_row[i].e, e);
        else {
            /* words only: wrapped at the spaces, the rest indented */
            char const *s = whole;
            char part[FB_ROWLEN + 80];
            bool numbered = whole[0] >= '0' && whole[0] <= '9';
            while(os_text_width(OSF_MATH, s) > at_right(372) - (s != whole ? 18 : 0) && nres < FB_ROWS - 2) {
                /* a numbered line's new row starts at an = or a +, or after "M(A):";
                   if none of those fits, and in a sentence, at a space */
                int cut = 0, skip = 0;
                for(int pass = numbered ? 0 : 1; pass < 2 && !cut; pass++)
                    for(int k = 1; s[k]; k++) {
                        bool good = s[k] == '=' || s[k] == '+' || (s[k] == ' ' && s[k - 1] == ':');
                        if(pass ? s[k] != ' ' : !good) continue;
                        memcpy(part, s, k);
                        part[k] = 0;
                        if(os_text_width(OSF_MATH, part) > at_right(372) - (s != whole ? 18 : 0)) break;
                        cut = k;
                        skip = s[k] == ' ';
                    }
                if(!cut) break;
                {   /* (no "%.*s": fxlibc has no '*') */
                    int lead = s != whole, len = cut;
                    if(len > (int)sizeof part - 1 - lead) len = sizeof part - 1 - lead;
                    part[0] = ' ';
                    memcpy(part + lead, s, len);
                    part[lead + len] = 0;
                }
                expr_t *l = m2_new(NULL, 0, false);
                cursor_t lc = { l, 0 };
                m2_insert_string(&lc, part);
                res[nres++] = l;
                s += cut + skip;
            }
            cursor_t lc = { e, 0 };
            if(s != whole) m2_insert_string(&lc, " ");
            lc.pos = e->n;
            m2_insert_string(&lc, s);
            res[nres++] = e;
            continue;
        }
        cursor_t c = { e, e->n };
        m2_insert_string(&c, fb_row[i].tail);
        m2_measure(e, &w, &up, &down);
        lw = os_text_width(OSF_MATH, fb_row[i].t);
        if(fb_row[i].e && fb_row[i].t[0] && w + lw > at_right(372) && lw > 80) {
            /* too wide for one row: the words, then the expression */
            expr_t *l = m2_new(NULL, 0, false);
            c = (cursor_t){ l, 0 };
            m2_insert_string(&c, fb_row[i].t);
            res[nres++] = l;
        }
        else {
            c = (cursor_t){ e, 0 };
            m2_insert_string(&c, fb_row[i].t);
        }
        res[nres++] = e;
    }
    if(fb_nwork >= fb_nrow) nwork_rows = nres;
    res_top = res_x = 0;
    return true;
}

static void draw_result(void)
{
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Free Body");
    int y = VALUE_Y, shown = 0, count = nres - nwork_rows, wide = 0;
    res_more = false;
    for(int i = nwork_rows + res_top; i < nres; i++) {
        int w, up, down;
        m2_measure(res[i], &w, &up, &down);
        if(down < 24) down = 24;
        if(y + up + down > VALUE_Y + 24 * VISIBLE && shown) { res_more = true; break; }
        m2_clip_x(0, at_right(377));
        m2_draw(res[i], 6 - res_x, y + up, NULL);
        m2_clip_x(-1000, 1000);
        if(w + 6 > wide) wide = w + 6;
        y += up + down;
        shown++;
    }
    if(res_x && wide - res_x < at_right(377) - 48) { res_x = wide > at_right(377) ? wide - at_right(377) + 24 : 0; }
    if((res_top || res_more) && count) {
        int track = at_bottom(192) - VALUE_Y;
        int y0 = VALUE_Y + track * res_top / count, y1 = VALUE_Y + track * (res_top + shown) / count - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
    eq_tab_bar(TB_SOLVED);
}

static void show_working(void)
{
    expr_t *q = m2_new(NULL, 0, false);
    cursor_t c = { q, 0 };
    m2_insert_string(&c, "Free Body");
    snprintf(working_title, sizeof working_title, "Working: Free Body");     /* UX4 */
    working_view(q, res, nres);
    m2_free(q);
}

/* The picture: the points to scale (letters at their sample values), the
   rods and strings the points were placed by, each force as an arrow */
static void seg(int x0, int y0, int x1, int y1, uint16_t c, bool dotted)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
    while(1) {
        if((!dotted || (n++ & 3) < 2) && y0 >= 44 && y0 < at_bottom(190) && x0 >= 0 && x0 < at_right(384)) eq_bar(x0, y0, x0, y0, c);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void arrow(int x, int y, double deg, char const *label, uint16_t c)
{
    double a = deg * M_PI / 180, ca = cos(a), sa = -sin(a);
    int x1 = x + (int)(24 * ca), y1 = y + (int)(24 * sa);
    seg(x, y, x1, y1, c, false);
    seg(x + (ca < 0 ? -1 : 1) * (fabs(sa) > 0.7), y + (fabs(ca) > 0.7), x1 + (ca < 0 ? -1 : 1) * (fabs(sa) > 0.7), y1 + (fabs(ca) > 0.7), c, false);
    for(int k = -1; k <= 1; k += 2) {
        double b = a + M_PI + k * 0.45;
        seg(x1, y1, x1 + (int)(8 * cos(b)), y1 - (int)(8 * sin(b)), c, false);
    }
    char t[24];
    fit(label, 0, 60, t, 9);
    int w = os_text_width(OSF_MENU, t), lx = x1 + (int)(12 * ca) - w / 2, ly = y1 + (int)(13 * sa) - 9;
    if(lx < 1) lx = 1;
    if(lx + w > at_right(382)) lx = at_right(382) - w;
    if(ly < 44) ly = 44;
    if(ly > at_bottom(172)) ly = at_bottom(172);
    eq_put(lx, ly, OSF_MENU, c, t);
}
static void draw_diagram(void)
{
    double x[FB_MAXP], y[FB_MAXP], lo[2] = { 1e30, 1e30 }, hi[2] = { -1e30, -1e30 };
    int sx[FB_MAXP], sy[FB_MAXP], n = fb_layout(x, y);
    eq_blank();
    eq_put(0, 24, OSF_MATH, EQ_BLUE, "Free Body");
    if(!n) { eq_put(24, 96, OSF_MENU, OS_BLACK, "Add a point first"); return; }
    for(int i = 0; i < n; i++) {
        if(x[i] < lo[0]) lo[0] = x[i];
        if(x[i] > hi[0]) hi[0] = x[i];
        if(y[i] < lo[1]) lo[1] = y[i];
        if(y[i] > hi[1]) hi[1] = y[i];
    }
    /* the points inside a margin wide enough for the arrows */
    double w = hi[0] - lo[0], h = hi[1] - lo[1], k = 1e30;
    int W_ = at_right(384) - 110, H_ = at_bottom(190) - 48 - 64;
    if(w > 1e-9) k = W_ / w;
    if(h > 1e-9 && H_ / h < k) k = H_ / h;
    if(k > 1e29) k = 1;
    bool line = true;
    for(int i = 0; i < n; i++) {
        sx[i] = 55 + (int)((W_ - w * k) / 2 + (x[i] - lo[0]) * k);
        sy[i] = 48 + 32 + (int)((H_ - h * k) / 2 + (hi[1] - y[i]) * k);
        if(i >= 2 && fabs((x[1] - x[0]) * (y[i] - y[0]) - (y[1] - y[0]) * (x[i] - x[0])) > 1e-9 * (w + h) * (w + h)) line = false;
    }
    if(line && n >= 2) {                /* all on one line: the rod */
        int a = 0, b = 0;
        for(int i = 1; i < n; i++) {
            if(x[i] < x[a] || (x[i] == x[a] && y[i] < y[a])) a = i;
            if(x[i] > x[b] || (x[i] == x[b] && y[i] > y[b])) b = i;
        }
        seg(sx[a], sy[a], sx[b], sy[b], OS_BLACK, false);
        seg(sx[a], sy[a] + 1, sx[b], sy[b] + 1, OS_BLACK, false);
    }
    for(int i = 0; i < n; i++) {
        fb_point_t const *p = &fb.p[i];
        int o = p->kind == FB_PT_ON ? p->to : i;
        if(p->kind != FB_PT_XY && p->base < n && o < n) {
            seg(sx[p->base], sy[p->base], sx[o], sy[o], OS_BLACK, false);
            seg(sx[p->base], sy[p->base] + 1, sx[o], sy[o] + 1, OS_BLACK, false);
        }
    }
    int couples = 0, nd = 0;
    uint8_t dat[2 * FB_MAXF];
    double dang[2 * FB_MAXF], dall[2 * FB_MAXF];
    fb_force_angles(dall);
    for(int i = 0; i < fb.nf; i++) {
        fb_force_t const *f = &fb.f[i];
        char t[40], t2[40];
        fb_show(f->mag, t, sizeof t);
        if(f->kind == FB_COUPLE) {
            snprintf(t2, sizeof t2, "Couple %s", t);
            eq_put(at_right(378) - os_text_width(OSF_MENU, t2), 46 + 18 * couples++, OSF_MENU, EQ_BLUE, t2);
            continue;
        }
        if(f->at >= n) continue;
        int px_ = sx[f->at], py_ = sy[f->at];
        if(f->kind == FB_TOWARD && f->to < n) seg(px_, py_, sx[f->to], sy[f->to], OS_BLACK, true);
        if(f->kind == FB_COMP) {
            /* each part its own arrow: a minus turns it round, 0 is left out */
            fb_show(f->ang, t2, sizeof t2);
            if(strcmp(t, "0")) arrow(px_, py_, t[0] == '-' ? 180 : 0, t + (t[0] == '-'), EQ_BLUE);
            if(strcmp(t2, "0")) arrow(px_, py_, t2[0] == '-' ? 270 : 90, t2 + (t2[0] == '-'), EQ_BLUE);
            continue;
        }
        if(f->kind == FB_OUT) {
            snprintf(t2, sizeof t2, "%s %s", t, f->to == 1 ? "æ" : "æ");
            eq_put(px_ + 6, py_ + 4, OSF_MENU, EQ_BLUE, t2);
            continue;
        }
        bool weight = f->kind == FB_DIR && f->to == 3 && !f->ang[0];
        for(int part = 0; part < 2; part++) {
            double a = dall[2 * i + part];
            if(isnan(a) || (part && !f->fr[0])) continue;
            /* beside an arrow already drawn the same way from this point */
            int same = 0;
            for(int j = 0; j < nd; j++) if(dat[j] == f->at && fabs(remainder(dang[j] - a, 360)) < 12) same++;
            if(nd < 2 * FB_MAXF) { dat[nd] = f->at; dang[nd++] = a; }
            double b = (a + 90) * M_PI / 180;
            arrow(px_ + (int)(9 * same * cos(b)), py_ - (int)(9 * same * sin(b)), a, part ? f->fr : t, weight ? OS_BLACK : EQ_BLUE);
        }
    }
    for(int i = 0; i < n; i++) {
        char nm[2] = { fb.p[i].name, 0 };
        eq_bar(sx[i] - 2, sy[i] - 2, sx[i] + 2, sy[i] + 2, OS_BLACK);
        /* the name beside the point: above it when a weight hangs below */
        bool down = false;
        for(int j = 0; j < fb.nf; j++) if(fb.f[j].at == i && fb.f[j].kind == FB_DIR && fb.f[j].to == 3 && !fb.f[j].ang[0]) down = true;
        eq_put(sx[i] - 15, down ? sy[i] - 19 : sy[i] + 3, OSF_MENU, OS_BLACK, nm);
    }
}

static void tools_menu(void)
{
    popitem_t it[5] = { { "Diagram", NULL, 0 }, { "Solve For", NULL, POP_CHEVRON }, { "g=9.8", NULL, fb.g98 ? POP_TOGGLE_ON : POP_TOGGLE_OFF },
        { "Two Bodies", NULL, two ? POP_TOGGLE_ON : POP_TOGGLE_OFF }, { "New Problem", NULL, 0 } };
    int r = popup_list("Tools", it, 5, 0, draw_list);
    if(r == 0) { draw_diagram(); eq_tab_bar(TB_SETUP); dupdate(); key_wait_release(); key_wait(); }
    if(r == 1) solve_for();
    if(r == 2) fb.g98 = !fb.g98;
    if(r == 3) two = !two;
    if(r == 4) { memset(&fb, 0, sizeof fb); fb.g98 = true; two = false; lit = top = 0; }
}

bool x_freebody(void)
{
    bool result = false;
    lit = top = shift = 0;
    for(int i = 0; i < fb.nf; i++) if(fb.f[i].body) two = true;
    refresh();
    key_wait_release();
    while(1) {
        if(result) draw_result();
        else draw_list();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); continue; }
        if(result) {
            if(k == K_BACK || k == K_PREVTAB) result = false;
            if(k == K_FORMAT || k == K_TOOLS || k == K_EXE || k == K_OK) show_working();
            if(k == K_UP && res_top) res_top--;
            if(k == K_DOWN && res_more) res_top++;
            if(k == K_LEFT) res_x = res_x > 48 ? res_x - 48 : 0;
            if(k == K_RIGHT) res_x += 48;
            continue;
        }
        int i, kind = row_kind(lit, &i), total = rows();
        if(k == K_BACK || k == K_PREVTAB) return false;
        if(k == K_UP) { lit = (lit + total - 1) % total; shift = 0; }
        else if(k == K_DOWN) { lit = (lit + 1) % total; shift = 0; }
        else if(k == K_LEFT) shift = shift > 6 ? shift - 6 : 0;
        else if(k == K_RIGHT) { char const *t = rowtxt ? rowtxt[lit] : ""; if(os_text_width(OSF_MENU, t) > at_right(374) - 24 && shift + 6 < (int)strlen(t)) shift += 6; }
        else if(k == K_TOOLS) { tools_menu(); refresh(); }
        else if(k == K_NEXTTAB) result = solve();
        else if(k == K_DEL || k == K_AC) { delete_row(lit); refresh(); }
        else if(k == K_EXE || k == K_OK) {
            switch(kind) {
            case RW_POINT: point_wizard(i, false); break;
            case RW_ADD_POINT:
                if(fb.np == FB_MAXP) eq_error("No more points", NULL, draw_list);
                else if(point_wizard(fb.np, true)) { fb.np++; lit++; }
                break;
            case RW_FORCE: force_wizard(i, false); break;
            case RW_ADD_FORCE:
                if(fb.nf == FB_MAXF) eq_error("No more forces", NULL, draw_list);
                else if(force_wizard(fb.nf, true)) { fb.nf++; lit++; }
                break;
            case RW_EQ: eq_wizard(i, false); break;
            case RW_ADD_EQ:
                if(fb.ne == FB_MAXE) eq_error("No more equations", NULL, draw_list);
                else if(eq_wizard(fb.ne, true)) { fb.ne++; lit++; }
                break;
            case RW_EXEC: result = solve(); break;
            }
            refresh();
        }
    }
}


//--- SAVE1: the problem typed in Free Body in CG100P.VAR (an extra: always kept) ---------
/* fb is made of single bytes only (chars, uint8_t, bool), so its bytes are the
   same on the calculator and in the simulator; its size is in the record and a
   record of another size is not used. Read the first time Free Body opens,
   written each time it is left. */
#include "vars.h"
#define FB_STATE 1
static bool fb_loaded;

void xfb_save(void)
{
    if(!fb_loaded) return;
    vpack_t w;
    vp_begin(&w, FB_STATE);
    vp_u16(&w, sizeof fb);
    vp_bytes(&w, &fb, sizeof fb);
    vp_end(&w, VA_APP_XFB);
}

static bool fb_text_ok(char *s, int size) { return memchr(s, 0, size) != NULL; }

void xfb_load(void)
{
    if(fb_loaded) return;
    fb_loaded = true;
    vread_t r;
    if(!vr_begin(&r, VA_APP_XFB, FB_STATE) || vr_u16(&r) != (int)sizeof fb) return;
    fb_model_t *m = malloc(sizeof *m);
    if(!m) return;
    bool ok = vr_bytes(&r, m, sizeof *m) && vr_done(&r) && m->np <= FB_MAXP && m->nf <= FB_MAXF && m->ne <= FB_MAXE
              && m->nunk <= FB_MAXU;
    for(int i = 0; ok && i < FB_MAXP; i++)
        ok = m->p[i].kind <= FB_PT_POLAR && fb_text_ok(m->p[i].x, FB_TXT) && fb_text_ok(m->p[i].y, FB_TXT)
             && m->p[i].base < FB_MAXP && m->p[i].to < FB_MAXP;
    for(int i = 0; ok && i < FB_MAXF; i++)
        ok = fb_text_ok(m->f[i].mag, FB_TXT) && fb_text_ok(m->f[i].ang, FB_TXT) && fb_text_ok(m->f[i].fr, 4)
             && fb_text_ok(m->f[i].mu, FB_TXT) && m->f[i].at < FB_MAXP && m->f[i].to < FB_MAXP && m->f[i].body < 3
             && m->f[i].kind <= FB_OUT;
    for(int i = 0; ok && i < FB_MAXU; i++) ok = m->unk[i] < S_COUNT;
    for(int i = 0; ok && i < FB_MAXE; i++)
        ok = m->e[i].kind < FB_E_KINDS && fb_text_ok(m->e[i].txt, sizeof m->e[i].txt) && m->e[i].body < 3
             && m->e[i].ref < (FB_MAXP > FB_MAXF ? FB_MAXP : FB_MAXF);
    if(ok) fb = *m;
    free(m);
}

#endif
