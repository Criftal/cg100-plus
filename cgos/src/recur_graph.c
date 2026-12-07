/* CG100+: the Recursion app's graphs: Graph Points (and Joined), Web Graph
   and Phase Graph.

   Measured on OS 02.20 (scrape Recursion/wf2, wf3; emulator): the axes,
   grid and labels are Graph&Table's (drawn by gt_graph_screen with no
   functions, in the Recursion app's own View Window); points are 3 x 3 dots,
   Joined is 3 px lines from point to point. Web Graph: y=x a 1 px black
   line, y=f(x) the 3 px curve, status "Press [OK]"; each OK draws one more
   1 px magenta line, with the trace pointer at its end, the formula at
   (0, 24) and X= / Y= along the bottom. After a key the tab bar goes
   (Graph&Table's full graph); the arrows move the window 36 columns or
   rows. */
#include "recur_graph.h"
#include "theme.h"
#include "settings.h"
#include <gint/display.h>

int rg_mode;
double rg_webstart[RC_NSEQ];
static double win[6] = { -6.3, 6.3, 1, -3.1, 3.1, 1 }, other[6];
static int depth;
static bool full;               /* the tab bar is gone */
static int web_at = -1;         /* Web Graph: the point the pointer is on; -1 not started */
static int web_lines;           /* ... and how many lines are drawn */
static int web_seq, ph_a, ph_b;
static bool ph_sums;

static void get_window(double *w) { w[0] = gt_xmin; w[1] = gt_xmax; w[2] = gt_xscl; w[3] = gt_ymin; w[4] = gt_ymax; w[5] = gt_yscl; }
static void put_window(double const *w) { gt_xmin = w[0]; gt_xmax = w[1]; gt_xscl = w[2]; gt_ymin = w[3]; gt_ymax = w[4]; gt_yscl = w[5]; }

/* Between these two, Graph&Table's window is this app's */
static void enter(void) { if(!depth++) { get_window(other); put_window(win); } }
static void leave(void) { if(!--depth) { get_window(win); put_window(other); } }

void rg_reset(void) { rg_mode = RG_NONE; web_at = -1; web_lines = 0; full = false; }

static void px(int x, int y, uint16_t c)
{
    if(x >= PX0 && x <= PX1 && y >= PY0 && y <= PY1) gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

static void line1(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    /* only what can be seen: an end far off the screen is not walked to */
    for(int k = 0; k < 3000; k++) {
        px(x0, y0, c);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if(e2 >= dy) { e += dy; x0 += sx; }
        if(e2 <= dx) { e += dx; y0 += sy; }
    }
}

static void dot(int x, int y, uint16_t c)
{
    for(int i = -1; i <= 1; i++) for(int j = -1; j <= 1; j++) px(x + i, y + j, c);
}

static void points(int a, int b, bool sums, bool joined)
{
    /* b < 0: the terms of a against n */
    uint16_t c = popup_colours[rc_seq[a].colour];
    int lx = 0, ly = 0;
    bool have = false;
    for(int r = 0; r < rc_rows; r++) {
        rc_cell_t u = rc_term(r, a, b >= 0 && sums);
        rc_cell_t v = b < 0 ? u : rc_term(r, b, sums);
        if(u.err || v.err) { have = false; continue; }
        int x = gt_sx(b < 0 ? rc_n0 + r : u.v), y = gt_sy(v.v);
        if(joined) {
            if(have && abs(x - lx) < 2000 && abs(y - ly) < 2000) gt_curve_line(lx, ly, x, y, c);
        }
        else dot(x, y, c);
        lx = x; ly = y; have = true;
    }
}

static void formula_curve(int s)
{
    int lx = 0, ly = 0;
    bool have = false;
    for(int x = CX0; x <= CX1; x += 3) {
        bool ok;
        double v = rc_formula(s, rc_n0, gt_col_x(x), &ok);
        if(!ok) { have = false; continue; }
        int y = gt_sy(v);               /* (measured: a half goes up) */
        y = y < -2000 ? -2000 : y > 2000 ? 2000 : y;
        if(have) gt_curve_line(lx, ly, x, y, popup_colours[rc_seq[s].colour]);
        lx = x; ly = y; have = true;
    }
}

/* y = x (measured): sampled every third column like the curves and joined as
   gt_curve_line joins them, 1 px thick */
static void diagonal(void)
{
    for(int x0 = CX0; x0 + 3 <= CX1; x0 += 3) {
        int y0 = gt_sy(gt_col_x(x0)), y1 = gt_sy(gt_col_x(x0 + 3));
        int dy = abs(y1 - y0), sy = y1 < y0 ? -1 : 1, n = dy > 3 ? dy : 3, m = dy > 3 ? 3 : dy;
        for(int k = 0; k <= n && k < 3000; k++) {
            int j = (2 * k * m + n - 1) / (2 * n);
            if(dy >= 3) px(x0 + j, y0 + sy * k, OS_BLACK);
            else px(x0 + k, y0 + sy * j, OS_BLACK);
        }
    }
}

/* The web's points: (start, 0), up to the curve, across to y = x, ... Draws
   the first lines of them and returns point number at in *x, *y */
static void web_walk(int lines, int at, double *x, double *y)
{
    double a = rg_webstart[web_seq], b = 0;
    *x = a; *y = b;
    for(int k = 1; k <= lines || k <= at; k++) {
        double na = a, nb = b;
        if(k & 1) {
            bool ok;
            nb = rc_formula(web_seq, rc_n0, a, &ok);
            if(!ok) break;
        }
        else na = b;
        if(k <= lines) line1(gt_sx(a), gt_sy(b), gt_sx(na), gt_sy(nb), 0xf81f);
        a = na; b = nb;
        if(k == at) { *x = a; *y = b; }
    }
}

/* the trace pointer, cut at the plot's left and bottom edges (measured) */
static void pointer(int cx, int cy)
{
    uint16_t keep[19][19];
    for(int pass = 0; pass < 2; pass++) {
        for(int r = 0; r < 19; r++)
            for(int c = 0; c < 19 && !pass; c++) {
                int x = cx - 9 + c, y = cy - 9 + r;
                if((x >= PX0 && y <= PY1) || x < 0 || x >= FR_W || y < 0 || y >= FR_H) continue;
                uint16_t *p = &gint_vram[DWIDTH * (FR_Y + y) + FR_X + x];
                keep[r][c] = *p;
            }
        if(pass) break;
        gt_pointer(cx, cy, 0xf81f);
        /* (measured: inside the outline is not quite white) */
        for(int y = cy - 9; y <= cy + 9; y++) {
            if(y < 23 || y > PY1) continue;
            uint16_t *row = &gint_vram[DWIDTH * (FR_Y + y) + FR_X];
            int a = cx - 9, z = cx + 9;
            while(a <= cx + 9 && row[a < 0 ? 0 : a] != 0xf81f) a++;
            while(z >= a && row[z] != 0xf81f) z--;
            for(int x = a < PX0 ? PX0 : a; x <= z && x < FR_W; x++) if(row[x] == OS_WHITE) row[x] = 0xffdf;
        }
    }
    for(int r = 0; r < 19; r++)
        for(int c = 0; c < 19; c++) {
            int x = cx - 9 + c, y = cy - 9 + r;
            if((x >= PX0 && y <= PY1) || x < 0 || x >= FR_W || y < 0 || y >= FR_H) continue;
            gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = keep[r][c];
        }
}

static void readout(int x, char const *head, double v)
{
    char t[48], a[24];
    ev_num_text(v, 10, (char)0x87, a, sizeof a);
    snprintf(t, sizeof t, "%s=%s", head, a);
    gt_readout(x, at_bottom(198), OS_BLACK, t);
}

void rg_draw(bool tabs)
{
    enter();
    int nfn = gt_nfn, nmark = gt_nmark;
    bool gfull = gt_graph_full, notabs = gt_no_tabs;
    gt_nfn = 0; gt_nmark = 0;
    gt_graph_full = full && web_at < 0; gt_no_tabs = true;
    gt_bare_axes = true;
    gt_graph_screen();
    gt_bare_axes = false;
    gt_nfn = nfn; gt_nmark = nmark; gt_graph_full = gfull; gt_no_tabs = notabs;
    if(rg_mode == RG_POINTS || rg_mode == RG_JOINED) {
        for(int i = 0; i < rc_ncol; i++) points(rc_cols[i], -1, false, rg_mode == RG_JOINED);
    }
    else if(rg_mode == RG_PHASE) points(ph_a, ph_b, ph_sums, false);
    else if(rg_mode == RG_WEB) {
        for(int i = 0; i < rc_ncol; i++) formula_curve(rc_cols[i]);
        diagonal();
        double x, y;
        web_walk(web_lines, web_at, &x, &y);
        gt_status_prompt("Press [OK]");
        if(full && web_at < 0) gt_full_marks();
        if(web_at >= 0) {
            char t[200];
            rc_linear(web_seq, t, sizeof t);
            gt_readout(0, 24, popup_colours[rc_seq[web_seq].colour], t);
            readout(0, "X", x);
            readout(at_mid_x(192), "Y", y);
            pointer(gt_sx(x), gt_sy(y));
        }
    }
    if(tabs && !full) {
        drect(FR_X, FR_Y + TABS_ROW - 1, FR_X + FR_W - 1, FR_Y + TABS_ROW - 1, OS_WHITE);
        rc_tabs(1);
    }
    leave();
}

/* Values as the View Window writes them here (measured: nine figures and at most 8 decimals, cut, not
   rounded; false where the value needs an exponent) */
static bool cut_value_text(double v, char *out, int size)
{
    char t[40];
    ev_num_text(v, 15, (char)0x87, t, sizeof t);
    if(strchr(t, 'E') || strchr(t, 0x0F)) return false;
    int n = 0, figures = 0, decimals = -1;
    for(; t[n]; n++) {
        if(t[n] == '.') { decimals = 0; continue; }
        if(t[n] < '0' || t[n] > '9') continue;
        if(figures || t[n] != '0') figures++;
        if(decimals >= 0 && (figures > 9 || ++decimals > 8)) break;
    }
    t[n] = 0;
    if(decimals >= 0) {
        while(t[n - 1] == '0') t[--n] = 0;
        if(t[n - 1] == '.') t[--n] = 0;
    }
    snprintf(out, size, "%s", t);
    return true;
}

bool rg_view_window(void (*under)(void), bool with_draw)
{
    enter();
    gt_value_hook = cut_value_text;
    bool r = gt_view_window(under, with_draw);
    gt_value_hook = NULL;
    leave();
    return r;
}

bool rg_open(int mode, int a, int b, bool sums, void (*under)(void))
{
    if(set_v[SI_VWIN] && !rg_view_window(under, true)) return false;
    rg_reset();
    rg_mode = mode;
    ph_a = a; ph_b = b; ph_sums = sums;
    web_seq = rc_cols[0];
    return true;
}

static void behind_graph(void) { rg_draw(true); }

/* Trace along the plotted terms (LEFT, RIGHT; UP, DOWN change sequence) */
static void trace(void)
{
    int r = 0, s = 0;
    bool was = full;
    full = true;
    key_wait_release();
    while(rc_rows) {
        rg_draw(false);
        enter();
        int a = rg_mode == RG_PHASE ? ph_a : rc_cols[s];
        rc_cell_t u = rc_term(r, a, rg_mode == RG_PHASE && ph_sums);
        rc_cell_t v = rg_mode == RG_PHASE ? rc_term(r, ph_b, ph_sums) : u;
        double x = rg_mode == RG_PHASE ? u.v : rc_n0 + r;
        char t[32];
        snprintf(t, sizeof t, "n=%d", rc_n0 + r);
        gt_readout(0, at_bottom(174), OS_BLACK, t);
        if(!u.err && !v.err) {
            readout(0, "X", x);
            readout(at_mid_x(192), "Y", v.v);
            gt_pointer(gt_sx(x), gt_sy(v.v), 0xf81f);
        }
        leave();
        dupdate();
        int k = key_wait();
        if(k == K_BACK || k == K_AC || k == K_EXE || k == K_HOME) break;
        if(k == K_RIGHT && r < rc_rows - 1) r++;
        if(k == K_LEFT && r > 0) r--;
        if(k == K_UP || k == K_DOWN) s = (s + (k == K_DOWN ? 1 : rc_ncol - 1)) % rc_ncol;
    }
    full = was;
}

static void tools(void)
{
    static popitem_t const it[5] = { { "View Window", NULL, 0 }, { "Trace", NULL, 0 }, { "Zoom", NULL, POP_CHEVRON },
        { "Sketch", NULL, POP_CHEVRON }, { "Pan", NULL, 0 } };
    int t = popup_list("Tools", it, 5, 0, behind_graph);
    if(t < 0) return;
    full = true;
    if(t == 0) rg_view_window(behind_graph, false);
    if(t == 1) trace();
    if(t == 2) {
        static popitem_t const zl[2] = { { "Zoom In", NULL, 0 }, { "Zoom Out", NULL, 0 } };
        int z = popup_list("Tools > Zoom", zl, 2, 0, behind_graph);
        if(z >= 0) {
            double f = z ? 2 : 0.5;
            for(int a = 0; a < 6; a += 3) {
                double c = (win[a] + win[a + 1]) / 2, h = (win[a + 1] - win[a]) / 2 * f;
                win[a] = c - h; win[a + 1] = c + h;
            }
        }
    }
}

bool rg_key(int k)
{
    if(k == K_BACK) {
        if(web_at >= 0) { web_at = -1; return true; }
        return false;
    }
    if(k == K_TOOLS) { tools(); return true; }
    if(k == K_OK || k == K_EXE) {
        full = true;
        if(rg_mode == RG_WEB) {
            if(web_at < 0) { web_at = 0; web_lines = 0; }
            else if(web_at < 400) { web_at++; if(web_at > web_lines) web_lines = web_at; }
        }
        return true;
    }
    if(web_at >= 0) return true;        /* (measured: no moving while a web is drawn) */
    int dx = k == K_RIGHT ? 1 : k == K_LEFT ? -1 : 0, dy = k == K_UP ? 1 : k == K_DOWN ? -1 : 0;
    if(dx || dy) {
        double w = (win[1] - win[0]) * 36 / GW, h = (win[4] - win[3]) * 36 / GH;
        win[0] += dx * w; win[1] += dx * w;
        win[3] += dy * h; win[4] += dy * h;
        full = true;
    }
    return true;
}

/* Table with Graph: the graph window in the left half. (Measured: the
   window's rows, half its columns, nothing from row 168 down, where the
   table's value is. The graphs drawn in it are not measured.) */
#define HX1 189
static int half_x(double v) { return GX0 + gt_to_px((v - win[0]) / (win[1] - win[0]) * (HX1 - GX0)); }
static int full_y(double v) { return GY1 - gt_to_px((v - win[3]) / (win[4] - win[3]) * GH); }
static void part(int x, int y, uint16_t c)
{
    if(x >= GX0 && x <= HX1 && y >= GY0 && y < 168) gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

void rg_split(void)
{
    double sx = win[2], sy = win[5];
    int ay = half_x(0), ax = full_y(0);
    bool grid = sx > 0 && sy > 0 && sx * (HX1 - GX0) / (win[1] - win[0]) >= 16 && sy * GH / (win[4] - win[3]) >= 16;
    for(int dir = 0; dir < 2; dir++) {
        double s = dir ? sy : sx, lo = win[dir ? 3 : 0], hi = win[dir ? 4 : 1];
        if(!(s > 0)) continue;
        double k = ceil(lo / s - 1e-9), n = floor(hi / s + 1e-9) - k + 1;
        for(int i = 0; i < n && n <= 200; i++) {
            int at = dir ? full_y((k + i) * s) : half_x((k + i) * s);
            if(grid) {
                if(dir) for(int x = GX0; x <= HX1; x++) part(x, at, theme_grid_colour());
                else for(int y = GY0; y < 168; y++) part(at, y, theme_grid_colour());
            }
        }
        for(int i = 0; i < n && n <= 200; i++) {
            int at = dir ? full_y((k + i) * s) : half_x((k + i) * s);
            for(int d = 1; d <= 3; d++) {
                if(dir) part(ay + d, at, OS_BLACK);
                else part(at, ax - d, OS_BLACK);
            }
        }
    }
    for(int x = GX0; x <= HX1; x++) part(x, ax, OS_BLACK);
    for(int y = GY0; y < 168; y++) part(ay, y, OS_BLACK);
    if(rg_mode == RG_NONE) return;
    for(int i = 0; i < rc_ncol; i++)
        for(int r = 0; r < rc_rows; r++) {
            rc_cell_t v = rc_term(r, rc_cols[i], false);
            if(v.err) continue;
            int x = half_x(rc_n0 + r), y = full_y(v.v);
            for(int a = -1; a <= 1; a++) for(int b = -1; b <= 1; b++) part(x + a, y + b, popup_colours[rc_seq[rc_cols[i]].colour]);
        }
}

/* SAVE1: Recursion's View Window, for its state record (recur.c) */
void rg_window(double *w, bool set)
{
    if(set) memcpy(win, w, sizeof win);
    else if(depth) get_window(w);
    else memcpy(w, win, sizeof win);
}
