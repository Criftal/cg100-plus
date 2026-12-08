/* CG100+: Graph&Table's Tools > Sketch and Modify (measured on OS 02.20 in
   the emulator: tests/gtref/). What is sketched is drawn over the graphs and
   kept until Clear Screen or the graph is drawn again. */
#include "gt.h"
#include "vars.h"
#include "cas.h"

/* Settings > Plot/Line Color (green to begin with) and Sketch Line */
#define SKETCH_COL popup_colours[gt_set.plot]

//--- what has been sketched -----------------------------------------------------

enum { SK_LINE,        /* through (x, y), slope a */
       SK_VERT, SK_HORIZ,
       SK_SEG,         /* (x, y) to (a, b) */
       SK_DOT, SK_CIRCLE,  /* centre (x, y), radius a */
       SK_INVERSE,     /* of graph fn */
       SK_TEXT };      /* from the point (x, y) */
typedef struct {
    uint8_t kind, fn, colour, style;      /* as set when it was drawn */
    double x, y;
    union { struct { double a, b; }; char text[16]; };
} sketch_t;
#define NSK 96
static sketch_t sk[NSK];
static int nsk;

void gt_sketch_clear(void) { nsk = 0; }

static bool add(int kind, double x, double y, double a, double b)
{
    if(nsk >= NSK) return false;
    sk[nsk] = (sketch_t){ .kind = kind, .colour = gt_set.plot, .style = gt_set.sketch, .x = x, .y = y };
    sk[nsk].a = a;
    sk[nsk].b = b;
    nsk++;
    return true;
}

static void line_through(double x0, double y0, double m, uint16_t c, int style)
{
    int px = 0, py = 0;
    for(int x = CX0; x <= CX1; x += 3) {
        double v = y0 + m * (gt_col_x(x) - x0);
        int y = gt_sy(v);
        if(y < -400) y = -400;
        if(y > 600) y = 600;
        if(x > CX0) gt_step((x - CX0) / 3, px, py, x, y, c, style);
        px = x; py = y;
    }
}

/* x = f(y): the graph's own samples with the two axes' values changed over */
static void inverse(int fi, uint16_t c, int style)
{
    int px = 0, py = 0;
    bool have = false;
    for(int y = PY1; y >= PY0; y -= 3) {
        bool ok;
        double v = gt_fval(fi, gt_row_y(y), &ok);
        if(!ok || fabs(v) > 1e9) { have = false; continue; }
        int x = gt_sx(v);
        if(have) gt_step((PY1 - y) / 3, px, py, x, y, c, style);
        px = x; py = y; have = true;
    }
}

/* a circle in the plane (an ellipse on unequal dots) */
#define CIRCLE_STEPS 60
static void circle(double cx, double cy, double r, uint16_t c, int style)
{
    int px = 0, py = 0;
    for(int i = 0; i <= CIRCLE_STEPS; i++) {
        double a = 2 * M_PI * i / CIRCLE_STEPS;
        int x = gt_sx(cx + r * cos(a)), y = gt_sy(cy + r * sin(a));
        if(i) gt_step(i, px, py, x, y, c, style);
        px = x; py = y;
    }
}

/* a vertical or horizontal line, in steps of 3 dots from the bottom or the
   left (measured: the Broken pattern) */
static void upright(int at, bool vertical, uint16_t c, int style)
{
    int from = vertical ? PY1 : PX0, to = vertical ? PY0 : PX1, d = vertical ? -3 : 3;
    for(int a = from, s = 0; d * (to - a) > 0; a += d, s++) {
        int b = d * (to - a - d) > 0 ? a + d : to;
        if(vertical) gt_step(s, at, a, at, b, c, style);
        else gt_step(s, a, at, b, at, c, style);
    }
}

static void draw_one(sketch_t const *s)
{
    int x = gt_sx(s->x), y = gt_sy(s->y);
    uint16_t c = popup_colours[s->colour];
    switch(s->kind) {
    case SK_LINE: line_through(s->x, s->y, s->a, c, s->style); break;
    case SK_VERT: upright(x, true, c, s->style); break;
    case SK_HORIZ: upright(y, false, c, s->style); break;
    case SK_SEG: gt_step(1, x, y, gt_sx(s->a), gt_sy(s->b), c, s->style == GT_BROKEN || s->style == GT_DOT ? GT_NORMAL : s->style); break;
    case SK_DOT:       /* a point plotted on anything drawn rubs it out (measured) */
        if(x >= 0 && x < FR_W && y >= 0 && y < FR_H)
            gt_dot3(x, y, gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] == OS_WHITE ? c : OS_WHITE);
        break;
    case SK_CIRCLE: circle(s->x, s->y, s->a, c, s->style); break;
    case SK_INVERSE: if(s->fn < gt_nfn && gt_yfn(s->fn)) inverse(s->fn, c, s->style); break;
    case SK_TEXT: os_text(FR_X + x, FR_Y + y - 2, OSF_MENU, c, s->text); break;
    }
}

void gt_sketch_draw(void)
{
    for(int i = 0; i < nsk; i++) draw_one(&sk[i]);
}

//--- the pointer ------------------------------------------------------------------

/* The arrows move it 3 dots; the number keys jump to nine places, as they
   lie on the keypad, 120 columns and 60 rows apart (measured: 3 and 4) */
static void move(int k, int *col, int *row)
{
    static uint8_t const num[9] = { K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9 };
    if(k == K_RIGHT) *col += 3;
    if(k == K_LEFT) *col -= 3;
    if(k == K_UP) *row -= 3;
    if(k == K_DOWN) *row += 3;
    for(int i = 0; i < 9; i++)
        if(k == num[i]) {
            *col = (GX0 + GX1) / 2 + (i % 3 - 1) * 120;
            *row = (GY0 + GY1) / 2 - (i / 3 - 1) * 60;
        }
    if(*col < TX0) *col = TX0;
    if(*col > TX1) *col = TX1;
    if(*row < PY0) *row = PY0;
    if(*row > PY1) *row = PY1;
}

static void point_at(int col, int row, double *x, double *y)
{
    *x = gt_col_x(col);
    *y = gt_row_y(row);
    if(fabs(*x) < 1e-12 * (gt_xmax - gt_xmin)) *x = 0;
    if(fabs(*y) < 1e-12 * (gt_ymax - gt_ymin)) *y = 0;
}

static void readouts(char const *what, double x, double y)
{
    char t[48], a[24];
    os_text(FR_X + at_right(379) - os_text_width(OSF_MENU, what), FR_Y + at_bottom(150), OSF_MENU, OS_BLACK, what);
    ev_num_text(x, 10, (char)0x87, a, sizeof a);
    snprintf(t, sizeof t, "X=%s", a);
    gt_readout(0, at_bottom(198), OS_BLACK, t);
    ev_num_text(y, 10, (char)0x87, a, sizeof a);
    snprintf(t, sizeof t, "Y=%s", a);
    gt_readout(at_mid_x(192), at_bottom(198), OS_BLACK, t);
}

/* the centre's mark while the circle's other point is picked */
static void centre_mark(int x, int y)
{
    for(int d = -4; d <= 4; d++)
        for(int e = -1; e <= 1; e++) { gt_plot(x + d, y + e, 0xf81f); gt_plot(x + e, y + d, 0xf81f); }
}

static bool leaves(int k) { return k == K_BACK || k == K_AC || k == K_HOME; }

/* Plot, Line, Circle, Vertical, Horizontal and Pen (kind: the menu's index) */
static void draw_tool(int kind)
{
    static char const *const names[10] = { "", "", "", "", "Plot", "Line", "Circle", "Vertical",
                                           "Horizontal", "PEN" };
    int col = (GX0 + GX1) / 2, row = (GY0 + GY1) / 2;
    bool second = false;          /* the first of two points is down */
    double x0 = 0, y0 = 0;
    key_wait_release();
    while(1) {
        double x, y;
        point_at(col, row, &x, &y);
        gt_draw_bare();
        gt_status_prompt(kind == 4 ? "Select Plot point" : kind >= 7 && kind <= 8 ? "Select run position"
            : kind == 6 ? (second ? "Select point on circle" : "Select center point")
            : second ? "Select terminal point" : "Select start point");
        int live = nsk;
        if(second && kind == 5) add(SK_SEG, x0, y0, x, y);
        if(kind == 7) add(SK_VERT, x, y, 0, 0);
        if(kind == 8) add(SK_HORIZ, x, y, 0, 0);
        readouts(names[kind], x, y);
        if(nsk > live) { draw_one(&sk[live]); nsk = live; }
        if(second && kind == 6) centre_mark(gt_sx(x0), gt_sy(y0));
        gt_pointer(col, row, SKETCH_COL);
        dupdate();
        int k = key_wait();
        if(leaves(k)) return;
        if(k == K_OK || k == K_EXE) {
            if(kind == 4) add(SK_DOT, x, y, 0, 0);
            else if(kind == 7) add(SK_VERT, x, y, 0, 0);
            else if(kind == 8) add(SK_HORIZ, x, y, 0, 0);
            else {
                if(second && kind == 5) add(SK_SEG, x0, y0, x, y);
                if(second && kind == 6) add(SK_CIRCLE, x0, y0, hypot(x - x0, y - y0), 0);
                x0 = x; y0 = y;
                second = !second;
            }
            continue;
        }
        int c0 = col, r0 = row;
        move(k, &col, &row);
        if(kind == 9 && second && (col != c0 || row != r0)) {
            /* the pen draws as it goes; a straight run stays one stroke */
            double nx, ny;
            point_at(col, row, &nx, &ny);
            sketch_t *s = nsk ? &sk[nsk - 1] : NULL;
            if(s && s->kind == SK_SEG && s->a == x && s->b == y
               && (gt_sx(s->x) == c0) == (col == c0) && (gt_sy(s->y) == r0) == (row == r0)
               && (col == c0 || (gt_sx(s->x) < c0) == (c0 < col))
               && (row == r0 || (gt_sy(s->y) < r0) == (r0 < row))) {
                s->a = nx;
                s->b = ny;
            }
            else add(SK_SEG, x, y, nx, ny);
        }
    }
}

/* Text: typed at the pointer, which moves along behind it */
static void text_tool(void)
{
    int col = (GX0 + GX1) / 2, row = (GY0 + GY1) / 2;
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    int live = -1;                 /* the sketch being typed */
    key_wait_release();
    while(1) {
        double x, y;
        int w = live >= 0 ? os_text_width(OSF_MENU, sk[live].text) : 0;
        point_at(col + w, row, &x, &y);
        gt_draw_bare();
        os_status(&img_status_list);
        readouts("Text", x, y);
        gt_pointer(col + w, row, SKETCH_COL);
        dupdate();
        int k = key_wait();
        if(leaves(k)) break;
        if(k == K_OK || k == K_EXE || k == K_LEFT || k == K_RIGHT || k == K_UP || k == K_DOWN) {
            if(live >= 0) col += w;
            live = -1;
            m2_clear(e);
            c.e = e;            /* (the cursor may have been inside a fraction that is gone now) */
            c.pos = 0;
            move(k, &col, &row);
            continue;
        }
        if(!keypad_type(&c, k)) continue;
        if(live < 0) {
            point_at(col, row, &x, &y);
            if(!add(SK_TEXT, x, y, 0, 0)) continue;
            live = nsk - 1;
        }
        m2_to_linear(e, sk[live].text, sizeof sk[live].text);
    }
    m2_free(e);
}

//--- Tangent and Normal lines ----------------------------------------------------

/* PFIX4 (+ on): the line as an equation, y=mx+c (x=a when upright), its numbers to 8 places */
static void line_eq(double x, double y, double m, bool up, char *t, int size)
{
    char a[24], b[24];
    if(up) { ev_num_text(round(x * 1e8) / 1e8, 10, (char)0x87, a, sizeof a); snprintf(t, size, "Line: x=%s", a); return; }
    m = round(m * 1e8) / 1e8;
    double c = round((y - m * x) * 1e8) / 1e8;
    if(m == 0) { ev_num_text(c, 10, (char)0x87, b, sizeof b); snprintf(t, size, "Line: y=%s", b); return; }
    ev_num_text(m, 10, (char)0x87, a, sizeof a);
    if(m == 1) a[0] = 0;
    if(m == -1) { a[0] = (char)0x87; a[1] = 0; }
    ev_num_text(fabs(c), 10, (char)0x87, b, sizeof b);
    snprintf(t, size, "Line: y=%s\x90%s%s", a, c == 0 ? "" : c < 0 ? "\x87" : "+", c == 0 ? "" : b);
}

/* NOV2FIX1 (+ on; AQA 7357/1 Jun22 Q5): y=f(x) differentiated exactly where X is a short decimal: the line's
   gradient and point are then exact (y=-32x+16, not -32.00000013x from the difference quotient), and
   TOOLS > Show Working has the lines a student writes: dy/dx, its value at x, y, y - y1 = m(x - x1), y=mx+c */
void working_view(struct expr const *q, struct expr *const *work, int nwork);   /* calc.c */
extern char working_title[48];
static struct { int fi; double x; bool normal, ok; double m, y; } ex = { -1 };
static expr_t **ex_rows;
static int ex_n;
static void ex_free(void)
{
    for(int i = 0; i < ex_n; i++) m2_free(ex_rows[i]);
    free(ex_rows);
    ex_rows = NULL;
    ex_n = 0;
}
static bool short_frac(double x, int64_t *p, int64_t *q)
{
    for(int64_t d = 1; d <= 1000; d++) {
        double n = round(x * d);
        if(fabs(x * d - n) < 1e-9 && fabs(n) < 1e12) { *p = (int64_t)n; *q = d; return true; }
    }
    return false;
}
static bool exact_line(int fi, double x, bool normal, double *m, double *y)
{
    if(ex.fi == fi && ex.x == x && ex.normal == normal) { if(ex.ok) { *m = ex.m; *y = ex.y; } return ex.ok; }
    ex.fi = fi; ex.x = x; ex.normal = normal; ex.ok = false;
    ex_free();
    int64_t p, q, a, b;
    if(!os_extras || fi < 0 || !gt_fn[fi].e || !short_frac(x, &p, &q) || !cas_init(0, 0, 0)) return false;
    cas_reset();
    char t[200];
    m2_to_ascii(gt_fn[fi].e, t, sizeof t);
    cx f = cas_parse(t);
    if(!f || cas_error || c_has_float(f)) { cas_error = 0; return false; }
    cx x0 = c_rat(p, q);
    cx d = cas_diff(f, S_X);
    cx df = d ? cas_factor(d) : 0;          /* 4(x-2)³, as the chain rule gives it */
    if(df && !cas_error) { char u[200], v[200]; if(cas_text(df, u, sizeof u) > cas_text(d, v, sizeof v) + 6) df = d; }
    else { cas_error = 0; df = d; }
    cx mv = d ? cas_simplify(cas_subst(d, S_X, x0)) : 0, yv = cas_simplify(cas_subst(f, S_X, x0));
    if(!mv || !yv || cas_error || !c_rational(mv, &a, &b) || !c_rational(yv, &a, &b)) { cas_error = 0; return false; }
    cx g = mv;
    if(normal) {
        if(c_rational(mv, &a, &b) && a == 0) return false;      /* (an upright normal: x=a, as before) */
        g = cas_simplify(c_div(c_int(-1), mv));
    }
    cx line = cas_simplify(c_add(c_mul(g, c_sym(S_X)), c_sub(yv, c_mul(g, x0))));
    if(!g || !line || cas_error) { cas_error = 0; return false; }
    cas_work_reset();
    cas_work("dy/dx =", df);
    cas_work_text("", "At x=\x06" "0: dy/dx = \x06" "1", (cx[]){ x0, mv }, 2);
    if(normal) cas_work_text("", "Normal gradient = -1 \xb9 \x06" "0 = \x06" "1", (cx[]){ mv, g }, 2);
    cas_work_text("", "y = \x06" "0", (cx[]){ yv }, 1);
    cas_work_text("", "y - \x06" "0 = \x06" "1(x - \x06" "2)", (cx[]){ yv, g, x0 }, 3);
    cas_work("y =", line);
    cas_render_work();
    ex_rows = cas_work_rows;
    ex_n = cas_work_nrows;
    cas_work_rows = NULL;
    cas_work_nrows = 0;
    ex.m = *m = cas_eval(g, NULL);
    ex.y = *y = cas_eval(yv, NULL);
    ex.ok = true;
    return true;
}
static void tangent_screen(void);
/* TOOLS (+ on, an exact line shown): Show Working, as Calculate's TOOLS has it */
static void tangent_tools(void)
{
    if(!os_extras || !ex.ok || !ex_n) return;
    popitem_t it[1] = { { "Show Working", NULL, 0 } };
    if(popup_list("Tools", it, 1, 0, tangent_screen) != 0) return;
    expr_t *q = m2_new(NULL, 0, false);
    if(!q) return;
    cursor_t c = { q, 0 };
    m2_insert_string(&c, "y=");
    m2_insert_expr(&c, gt_fn[ex.fi].e);
    char t[40], a[24];
    ev_num_text(ex.x, 10, (char)0x87, a, sizeof a);
    snprintf(t, sizeof t, ", %s at x=%s", ex.normal ? "normal" : "tangent", a);
    m2_insert_string(&c, t);
    snprintf(working_title, sizeof working_title, "Working: %s Line", ex.normal ? "Normal" : "Tangent");
    working_view(q, ex_rows, ex_n);
    working_title[0] = 0;
    m2_free(q);
}

/* "Select run position" (measured): a trace pointer on the graph with the
   line drawn live; OK keeps the line (and marks the point), and another can
   be placed; BACK leaves. PFIX4 (+ on): on a Param graph (no y= graph on) the
   pointer moves on T by the pitch; a number key types the X (or T) to go to;
   the line's equation is shown under the graph */
static struct { int fi, col; bool normal, param, xset; double t, xv; } tg;
static double tg_x, tg_y, tg_m;
static bool tg_up, tg_ok;
static void tangent_screen(void)
{
    double x, y, m = 0, h;
    bool ok, up = false;
    if(tg.param) {
        double x1, y1, x2, y2, lo, hi, p;
        gt_t_range(&lo, &hi, &p);
        h = 1e-6 * (fabs(tg.t) + 1);
        ok = gt_t_point(tg.fi, tg.t, &x, &y) && gt_t_point(tg.fi, tg.t + h, &x2, &y2) && gt_t_point(tg.fi, tg.t - h, &x1, &y1);
        double dx = (x2 - x1) / (2 * h), dy = (y2 - y1) / (2 * h);
        if(ok) {
            up = fabs(dx) < 1e-9 * (1 + fabs(dy));
            m = up ? 0 : dy / dx;
            if(tg.normal) { if(up) up = false, m = 0; else if(fabs(m) < 1e-9) up = true; else m = -1 / m; }
        }
        tg.col = gt_sx(x);
    }
    else {
        x = tg.xset ? tg.xv : gt_xmin + (tg.col - GX0) * (gt_xmax - gt_xmin) / (GX1 - GX0);
        if(fabs(x) < 1e-12 * (gt_xmax - gt_xmin)) x = 0;
        bool o1, o2;
        h = 1e-5 * (gt_xmax - gt_xmin);
        y = gt_fval(tg.fi, x, &ok);
        m = (gt_fval(tg.fi, x + h, &o1) - gt_fval(tg.fi, x - h, &o2)) / (2 * h);
        if(fabs(m) < 1e-9) m = 0;
        ok = ok && o1 && o2;
        if(tg.normal) { if(m == 0) up = true; else m = -1 / m; }
        double em, ey;
        if(ok && !up && exact_line(tg.fi, x, tg.normal, &em, &ey)) { m = em; y = ey; }   /* NOV2FIX1 */
    }
    gt_guide_on = ok;
    gt_guide_x = x;
    gt_guide_y = y;
    gt_draw_bare();
    gt_guide_on = false;
    gt_status_prompt("Select run position");
    gt_fn_label(tg.fi);
    char t[48], a[24];
    char const *what = tg.normal ? "Normal" : "Tangent";
    os_text(FR_X + at_right(379) - os_text_width(OSF_MENU, what), FR_Y + at_bottom(150), OSF_MENU, OS_BLACK, what);
    if(tg.param) {
        ev_num_text(tg.t, 10, (char)0x87, a, sizeof a);
        snprintf(t, sizeof t, "T=%s", a);
        gt_readout(0, at_bottom(150), OS_BLACK, t);
    }
    if(ok || !tg.param) ev_num_text(x, 10, (char)0x87, a, sizeof a); else a[0] = 0;
    snprintf(t, sizeof t, "X=%s", a);
    gt_readout(0, at_bottom(198), OS_BLACK, t);
    if(ok) ev_num_text(y, 10, (char)0x87, a, sizeof a); else a[0] = 0;
    snprintf(t, sizeof t, "Y=%s", a);
    gt_readout(at_mid_x(192), at_bottom(198), OS_BLACK, t);
    if(ok) {      /* over the readouts (measured) */
        int col = tg.param || tg.xset ? gt_sx(x) : tg.col;
        if(up) upright(col, true, SKETCH_COL, gt_set.sketch);
        else line_through(x, y, m, SKETCH_COL, gt_set.sketch);
        gt_pointer(col, gt_sy(y), SKETCH_COL);
        if(os_extras) {
            line_eq(x, y, m, up, t, sizeof t);
            gt_readout(0, at_bottom(174), OS_BLACK, t);
        }
    }
    tg_x = x; tg_y = y; tg_m = m; tg_up = up; tg_ok = ok;
}

static void tangent(bool normal)
{
    tg.fi = gt_first_graph();
    tg.param = false;
    if(tg.fi < 0 && os_extras) {               /* PFIX4: a Param graph, the pointer on T */
        for(int i = 0; i < gt_nfn && tg.fi < 0; i++)
            if(gt_fn[i].on && gt_fn[i].type == GT_PARAM && !m2_empty(gt_fn[i].e)) tg.fi = i;
        tg.param = tg.fi >= 0;
        double lo, hi, p;
        gt_t_range(&lo, &hi, &p);
        tg.t = lo <= 0 && hi >= 0 ? 0 : lo;
    }
    if(tg.fi < 0) return;
    tg.normal = normal;
    tg.xset = false;
    tg.col = (GX0 + GX1) / 2;
    key_wait_release();
    while(1) {
        tangent_screen();
        dupdate();
        int k = key_wait();
        if(leaves(k)) break;
        if(tg.param && (k == K_RIGHT || k == K_LEFT)) {
            double lo, hi, p;
            gt_t_range(&lo, &hi, &p);
            tg.t += k == K_RIGHT ? p : -p;
            if(tg.t > hi) tg.t = hi;
            if(tg.t < lo) tg.t = lo;
            if(fabs(tg.t) < 1e-12) tg.t = 0;
        }
        else if(k == K_RIGHT || k == K_LEFT) {
            if(tg.xset) tg.col = gt_sx(tg.xv);
            tg.xset = false;
            tg.col += k == K_RIGHT ? 3 : -3;
        }
        if(os_extras && ((k >= K_1 && k <= K_9) || k == K_0 || k == K_MINUS || k == K_DOT)) {     /* PFIX4: the X (T) to go to */
            double v;
            if(gt_ask_number(tg.param ? "T:" : "X:", &v, k, tangent_screen)) {
                if(tg.param) tg.t = v;
                else { tg.xv = v; tg.xset = true; }
            }
            continue;
        }
        if((k == K_OK || k == K_EXE) && tg_ok
           && add(tg_up ? SK_VERT : SK_LINE, tg_x, tg_y, tg_m, 0))
            gt_keep_mark(tg_x, tg_y);
        if(!tg.param && (k == K_DOWN || k == K_UP)) tg.fi = gt_step_graph(tg.fi, k == K_DOWN);
        if(k == K_TOOLS) tangent_tools();       /* NOV2FIX1 */
    }
}

void gt_sketch(int s)
{
    if(s == 0) nsk = 0;
    if(s == 1 || s == 2) tangent(s == 2);
    if(s == 3) {
        int fi = gt_first_graph();
        if(fi < 0) return;
        fi = gt_pick_plain(fi, "Inverse", 150);
        if(fi >= 0 && add(SK_INVERSE, 0, 0, 0, 0)) sk[nsk - 1].fn = fi;
    }
    if(s >= 4 && s <= 9) draw_tool(s);
    if(s == 10) text_tool();
}

//--- Modify ------------------------------------------------------------------------

/* Tools > Modify: the letters in the graphs' formulae are changed while they
   are drawn, each curve as it was before the last change staying on in a 1 px
   line of the sketch colour (measured). UP/DOWN pick a letter or the Step, LEFT/RIGHT change the letter by
   the step, a number types a value; BACK leaves. */
gt_modify_t gt_modify;
static double mod_step = 1;
static int mod_sel, mod_n;
static uint8_t mod_var[8];

void gt_set_var(int v, double d)
{
    ev_vars[v].d = d;
    ev_vars[v].exact = false;
    ev_vars[v].n = 0;
    ev_vars[v].im = 0;
}

static void letters(expr_t const *e, uint32_t *set)
{
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind == IT_CHAR && it->code >= 'A' && it->code <= 'Z') *set |= 1u << (it->code - 'A');
        expr_t const *sub[4] = { it->a, it->b, it->c, it->d };
        for(int q = 0; q < 4; q++)
            if(sub[q]) letters(sub[q], set);
    }
}

/* the letters of every y= graph that is on into mod_var; how many graphs
   have any, with the first of them in *first */
static int find_letters(int *first)
{
    uint32_t set = 0;
    int graphs = 0;
    for(int i = 0; i < gt_nfn; i++) {
        uint32_t own = 0;
        if(gt_yfn(i)) letters(gt_fn[i].e, &own);
        if(own && !graphs++) *first = i;
        set |= own;
    }
    mod_n = 0;
    for(int v = 0; v < 26 && mod_n < 8; v++)
        if((set >> v) & 1) mod_var[mod_n++] = v;
    return graphs;
}

bool gt_has_letters(int i)
{
    uint32_t own = 0;
    letters(gt_fn[i].e, &own);
    return own != 0;
}

static void modify_screen(void)
{
    static uint8_t const mark[7] = { 2, 4, 6, 7, 6, 4, 2 };
    gt_draw_bare();
    gt_status_prompt("Use [\xe6\x90]/[\xe6\x91]keys, or input.");
    if(gt_modify.fi >= 0) gt_fn_label(gt_modify.fi);      /* only one graph: named */
    for(int i = 0; i <= mod_n; i++) {
        int y = at_bottom(199 - 15 * (mod_n - i));
        char t[40], a[24];
        double v = i < mod_n ? ev_vars[mod_var[i]].d : mod_step;
        ev_num_text(v, 10, (char)0x87, a, sizeof a);
        uint16_t col = i == mod_sel ? 0xf81f : i == mod_n ? 0x001f : OS_BLACK;
        if(i < mod_n) {         /* (measured: the letter has 13 px) */
            snprintf(t, sizeof t, "%c", 'A' + mod_var[i]);
            gt_readout(11, y, col, t);
            snprintf(t, sizeof t, "=%s", a);
            gt_readout(24, y, col, t);
        }
        else {
            snprintf(t, sizeof t, "Step=%s", a);
            gt_readout(10, y, col, t);
        }
        if(i == mod_sel)
            for(int r = 0; r < 7; r++)
                for(int b = 0; b < mark[r]; b++) gt_plot(2 + b, y + 4 + r, 0xf81f);
    }
    gt_readout(at_right(379) - os_text_width(OSF_MENU, "MODIFY"), at_bottom(174), OS_BLACK, "MODIFY");
}

/* the values go into the shared store, the one before kept for the thin curve */
static void change(int v, double d)
{
    for(int i = 0; i < 26; i++) gt_modify.old[i] = ev_vars[i].d;
    gt_modify.prev = true;
    vars_set_alpha_d(v, d);
}

/* Copy (measured): the graph is picked, then the function memory it goes
   into, one not in use */
static popitem_t copy_it[NFUNC];
static int copy_sel;

/* behind the list: the graph with the picking prompt still up */
static void copy_behind(void)
{
    gt_draw_bare();
    os_status(&img_gt_status_select);
}
static void copy_list(void) { popup_draw("Copy", copy_it, NFUNC, copy_sel, copy_behind); }

static void modify_copy(int fi)
{
    fi = gt_pick_plain(fi, "Copy", 174);
    if(fi < 0) return;
    static char text[NFUNC][40];
    for(int i = 0; i < NFUNC; i++) {
        char lin[32] = "";
        if(i < gt_nfn) m2_to_shown(gt_fn[i].e, lin, sizeof lin);       /* EZ3 */
        snprintf(text[i], sizeof text[i], "\xE6\xF1%d: %s", i + 1, lin);
        copy_it[i] = (popitem_t){ text[i], NULL, 0 };
    }
    copy_sel = 0;
    while(fi >= 0 && (copy_sel = popup_list("Copy", copy_it, NFUNC, copy_sel, copy_behind)) >= 0) {
        if(copy_sel >= gt_nfn || m2_empty(gt_fn[copy_sel].e)) {
            gt_fn_copy(fi, copy_sel);
            break;
        }
        popup_message("Expression in use", NULL, copy_list);
        key_wait();
    }
}

/* Modify's own Tools (measured): Copy, Zoom, Pan */
static void gt_modify_tools(int first, void (*under)(void))
{
    static popitem_t const tl[3] = { { "Copy", NULL, 0 }, { "Zoom", NULL, POP_CHEVRON }, { "Pan", NULL, 0 } };
    int t = 0;
    while((t = popup_list("Tools", tl, 3, t, under)) >= 0) {
        if(t == 0) modify_copy(first);
        if(t == 1 && !gt_zoom_menu(under)) continue;
        if(t == 2) gt_pan();
        return;
    }
}

/* False if no graph that is on has a letter in it */
bool gt_modify_run(void)
{
    int first = -1;
    int graphs = find_letters(&first);
    if(!graphs) return false;
    vars_init();
    mod_sel = 0;
    gt_modify.on = true;
    gt_modify.fi = graphs == 1 ? first : -1;
    gt_modify.prev = false;
    key_wait_release();
    while(1) {
        modify_screen();
        dupdate();
        int k = key_wait();
        if(leaves(k) || k == K_EXE) break;
        if(k == K_TOOLS) gt_modify_tools(first, modify_screen);
        if(k == K_UP) mod_sel = mod_sel ? mod_sel - 1 : mod_n;
        if(k == K_DOWN) mod_sel = mod_sel < mod_n ? mod_sel + 1 : 0;
        if((k == K_LEFT || k == K_RIGHT) && mod_sel < mod_n) {
            double v = ev_vars[mod_var[mod_sel]].d + (k == K_RIGHT ? mod_step : -mod_step);
            if(fabs(v) < 1e-9 * fabs(mod_step)) v = 0;
            change(mod_var[mod_sel], v);
        }
        if((k >= K_1 && k <= K_9) || k == K_0 || k == K_MINUS || k == K_DOT) {
            char label[8];
            if(mod_sel < mod_n) snprintf(label, sizeof label, "%c:", 'A' + mod_var[mod_sel]);
            else snprintf(label, sizeof label, "Step:");
            double v;
            if(gt_ask_number(label, &v, k, modify_screen)) {
                if(mod_sel < mod_n) change(mod_var[mod_sel], v);
                else if(v > 0) mod_step = v;
            }
        }
    }
    gt_modify.on = false;
    return true;
}
