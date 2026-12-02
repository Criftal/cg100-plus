/* CG100+: Graph&Table, the Table tab (and Table Setting, Store List). */
#include "gt.h"
#include "vars.h"
#include "settings.h"

double gt_tstart = 1, gt_tend = 5, gt_tstep = 1;
double gt_tx[NTABLE];
int gt_ntx, gt_trow, gt_tcol, gt_ttop, gt_tleft;
bool gt_tdirty = true;        /* the range changed: fill the table again */

//--- Table tab --------------------------------------------------------------------

/* Measured (Table, y1..y3): header row y 48 (menu font, centred, the
   function colours), a 1-row underline at y 66 per column; columns x 48-119,
   132-203, 216-287, 300-371; rows every 24 px from y 78, values right-
   aligned to the column's edge, cut to 6 characters; the selected cell is a
   black bar (y-4 .. y+17); a bracket at x 36; the selected row's number in
   the maths font right-aligned to x 381 at y 168. */
void gt_cell_text(double v, char *out, int size)
{
    char t[32];
    ev_num_text(v, 10, (char)0x87, t, sizeof t);
    int len = (int)strlen(t);
    if(len > 6 && strchr(t, '.') && !strchr(t, 'E')) {
        int dot = (int)(strchr(t, '.') - t);
        if(dot <= 5) { t[6] = 0; len = 6; if(t[5] == '.') t[5] = 0; }
    }
    snprintf(out, size, "%s", t);
}

/* The y columns on show: up to 3 of the drawn functions from tleft. With
   Settings > Derivative each is followed by its y' column (DERIV set) */
#define DERIV 64
#define NCOLS (2 * NFUNC)
#define YT 128                 /* GT4: a Param row's Yt column (its Xt column has no flag) */
#define COLROW(c) ((c) & 63)
static int table_funcs(int *out)
{
    int n = 0;
    for(int i = 0; i < gt_nfn; i++) {
        /* GT4: r= rows give an r column, Param rows Xt and Yt (measured) */
        bool on = gt_fn[i].on && !m2_empty(gt_fn[i].e);
        if(on && gt_fn[i].type == GT_R) { out[n++] = i; continue; }
        if(on && gt_fn[i].type == GT_PARAM) { out[n++] = i; out[n++] = i | YT; continue; }
        if(gt_yfn(i)) {
            out[n++] = i;
            if(gt_derivative) out[n++] = i | DERIV;
        }
    }
    return n;
}

/* column c's value at x; slopes are given to 8 decimals */
static double col_value(int c, double x, bool *ok)
{
    func_t const *f = &gt_fn[COLROW(c)];                  /* GT4: theta / T for r= and Param */
    if(f->type == GT_R) return gt_eval(f->e, 27, x, ok);
    if(f->type == GT_PARAM) return (c & YT) ? (f->e2 ? gt_eval(f->e2, 19, x, ok) : (*ok = false, 0)) : gt_eval(f->e, 19, x, ok);
    if(!(c & DERIV)) return gt_fval(c, x, ok);
    bool o1, o2;
    double h = 1e-6 * (fabs(x) > 1 ? fabs(x) : 1);
    double d = (gt_fval(c - DERIV, x + h, &o1) - gt_fval(c - DERIV, x - h, &o2)) / (2 * h);
    *ok = o1 && o2;
    return round(d * 1e8) / 1e8 + 0.0;
}

static void table_fill(void)
{
    gt_ntx = 0;
    if(gt_tstep == 0) return;
    double span = (gt_tend - gt_tstart) / gt_tstep;
    if(span < 0) return;
    int n = (int)floor(span + 1e-9) + 1;
    if(n > NTABLE) n = NTABLE;
    for(int i = 0; i < n; i++) {
        double v = gt_tstart + i * gt_tstep;
        gt_tx[i] = fabs(v) < 1e-9 * fabs(gt_tstep) ? 0 : v;
    }
    gt_ntx = n;
}

/* keep the selected cell on the screen */
static void table_view(void)
{
    int f[NCOLS], nf = table_funcs(f);
    if(gt_trow >= gt_ntx) gt_trow = gt_ntx ? gt_ntx - 1 : 0;
    if(gt_tcol > nf) gt_tcol = nf;
    if(gt_trow < gt_ttop) gt_ttop = gt_trow;
    if(gt_trow >= gt_ttop + 4) gt_ttop = gt_trow - 3;
    if(gt_ttop > gt_ntx - 4) gt_ttop = gt_ntx - 4;
    if(gt_ttop < 0) gt_ttop = 0;
    if(gt_tcol && gt_tcol - 1 < gt_tleft) gt_tleft = gt_tcol - 1;
    if(gt_tcol - 1 >= gt_tleft + 3) gt_tleft = gt_tcol - 3;
    if(gt_tleft > nf - 3) gt_tleft = nf - 3;
    if(gt_tleft < 0) gt_tleft = 0;
}


/* Readouts over the graph (the menu font, with the same white shadow) */
void gt_readout(int x, int y, uint16_t c, char const *t)
{
    os_text(FR_X + x + 1, FR_Y + y + 1, OSF_MENU, OS_WHITE, t);
    os_text(FR_X + x, FR_Y + y, OSF_MENU, c, t);
}

static bool linking;               /* GT4: Graph-Link: no tab bar, no value below */
static void table_screen(bool tabs)
{
    bool split = gt_set.with_table;          /* GT4: Table with Graph */
    int sh = split ? 168 : 0;
    if(split) gt_split_graph();
    else os_clear();
    os_status(&img_status_list);
    int f[NCOLS], nf = table_funcs(f);
    int cols[4], nc = 1;
    cols[0] = -1;
    for(int i = gt_tleft; i < nf && nc < (split ? 2 : 4); i++) cols[nc++] = f[i];
    int selc = gt_tcol ? gt_tcol - gt_tleft : 0;
    if(selc > 0 && selc < nc && !split) {
        if(cols[selc] & DERIV) gt_readout(0, 24, OS_BLACK, "d\xe6\xf0/d\x90");
        else gt_fn_label(COLROW(cols[selc]));
    }
    for(int c = 0; c < nc; c++) {
        int x0 = sh + 48 + 84 * c + FR_DR * c / 3, x1 = x0 + 71;
        uint16_t col = c ? gt_fcol(COLROW(cols[c])) : OS_BLACK;
        char h[8];
        if(c) snprintf(h, sizeof h, "\xE6\xF1%s%d", cols[c] & DERIV ? "'" : "", (cols[c] & ~DERIV) + 1);
        else snprintf(h, sizeof h, "\x90");
        /* GT4: r1, Xt1 / Yt1, and theta or T over the first column (the first row's kind) */
        int ty = nf ? gt_fn[COLROW(f[0])].type : GT_Y;
        if(c && gt_fn[COLROW(cols[c])].type == GT_R) snprintf(h, sizeof h, "r%d", COLROW(cols[c]) + 1);
        if(c && gt_fn[COLROW(cols[c])].type == GT_PARAM) snprintf(h, sizeof h, "%ct%d", cols[c] & YT ? 'Y' : 'X', COLROW(cols[c]) + 1);
        if(!c && ty == GT_R) snprintf(h, sizeof h, "\xE6\x47");
        int nudge = !c && ty == GT_R ? -1 : 0;        /* (measured: the theta sits 1 px left of where an x would) */
        if(!c && ty == GT_PARAM) snprintf(h, sizeof h, "T");
        int w = os_text_width(OSF_MENU, h);
        os_text(FR_X + (x0 + x1 + (c ? -3 : -1) - w) / 2 + nudge, FR_Y + 48, OSF_MENU, col, h);
        drect(FR_X + x0, FR_Y + 66, FR_X + x1, FR_Y + 66, 0x001f);
    }
    char big[40] = "";
    for(int r = 0; r < 4 && gt_ttop + r < gt_ntx; r++) {
        int ri = gt_ttop + r, y = 78 + 24 * r;
        double x = gt_tx[ri];
        for(int c = 0; c < nc; c++) {
            int x0 = sh + 48 + 84 * c + FR_DR * c / 3, x1 = x0 + 71;
            bool s = (ri == gt_trow && c == selc) && !(split && gt_split_graph_on);
            char t[32];
            uint16_t col = c ? gt_fcol(COLROW(cols[c])) : OS_BLACK;
            bool ok = true;
            double v = c ? col_value(cols[c], x, &ok) : x;
            if(ok) gt_cell_text(v, t, sizeof t); else snprintf(t, sizeof t, "ERROR");
            if(s) {
                drect(FR_X + x0, FR_Y + y - 3, FR_X + x1, FR_Y + y + 17, col);
                col = OS_WHITE;
                if(ok) ev_num_text(v, 10, (char)0x87, big, sizeof big);
                else snprintf(big, sizeof big, "ERROR");
            }
            int w = os_text_width(OSF_MENU, t);
            os_text(FR_X + x1 + 1 - w, FR_Y + y, OSF_MENU, col, t);
        }
    }
    if(gt_ntx > 0) {
        /* the matrix bracket: a serif only where the table begins or ends */
        int shown = gt_ntx - gt_ttop < 4 ? gt_ntx - gt_ttop : 4;
        int last = 78 + 24 * (shown - 1) + 12;
        drect(FR_X + sh + 36, FR_Y + 78, FR_X + sh + 36, FR_Y + last, 0x001f);
        int rb = FR_X + at_right(381);         /* the right bracket */
        /* (measured: none while more columns wait to the right) */
        bool right = gt_tleft + nc - 1 >= nf;
        if(right) drect(rb, FR_Y + 78, rb, FR_Y + last, 0x001f);
        if(gt_ttop == 0) {
            drect(FR_X + sh + 36, FR_Y + 78, FR_X + sh + 42, FR_Y + 78, 0x001f);
            if(right) drect(rb - 6, FR_Y + 78, rb, FR_Y + 78, 0x001f);
        }
        if(gt_ttop + 4 >= gt_ntx) {
            drect(FR_X + sh + 36, FR_Y + last, FR_X + sh + 42, FR_Y + last, 0x001f);
            if(right) drect(rb - 6, FR_Y + last, rb, FR_Y + last, 0x001f);
        }
        /* the selected value in full, in the maths font */
        int cells = 0, len = 1;
        for(unsigned char const *q = (unsigned char const *)big; *q; q += len) { math_cell(q, &len); cells++; }
        if(!linking) os_text(FR_X + at_right(381) - 18 * cells, FR_Y + at_bottom(168), OSF_MATH, OS_BLACK, big);
    }
    if(tabs) os_tabs(&img_gt_tabs_table);
}

void gt_draw_table(void) { table_screen(true); }
static void draw_table_bare(void) { table_screen(false); }

#define NLISTS VARS_LISTS
static int tlist = -1;             /* -1: x from the range, else from this list */

void gt_table_ready(void)
{
    if(!gt_tdirty) return;
    if(tlist >= 0) {
        gt_ntx = vars_list_len(tlist);
        if(gt_ntx > NTABLE) gt_ntx = NTABLE;       /* lists run to 999 */
        if(gt_ntx) memcpy(gt_tx, vars_list_data(tlist), gt_ntx * sizeof *gt_tx);
    }
    else table_fill();
    gt_tdirty = false;
    gt_trow = gt_ttop = gt_tcol = gt_tleft = 0;
}

/* A table made from a list follows what the list holds now */
void gt_table_reload(void)
{
    if(tlist < 0) return;
    gt_tdirty = true;
    if(gt_tab == 2 || gt_points_mode) gt_table_ready();
}

static int list_pick(char const *title, int sel)
{
    static char names[NLISTS][8];
    static popitem_t it[NLISTS];
    for(int i = 0; i < NLISTS; i++) {
        snprintf(names[i], 8, "List%d", i + 1);
        /* (measured: indented for a tick on the list in use) */
        it[i] = (popitem_t){ names[i], NULL, POP_CHECK_ANY | (tlist == i && strstr(title, "Setting") ? POP_CHECK : 0) };
    }
    return popup_list(title, it, NLISTS, sel, gt_draw_table);
}

/* Table Setting > Range (measured): Start, End, Step and [Display Table].
   True when the table is to be shown. */
bool gt_table_range(void)
{
    double val[3] = { gt_tstart, gt_tend, gt_tstep };
    int sel = 0;
    while(1) {
        static char v[3][24];
        static popitem_t it[4];
        static char const *const names[3] = { "Start", "End", "Step" };
        for(int q = 0; q < 3; q++) {
            gt_value_text(val[q], v[q], 24);
            it[q] = (popitem_t){ names[q], v[q], POP_VALUE };
        }
        it[3] = (popitem_t){ "", NULL, POP_PILL };
        gt_pill_set(3, false);
        sel = gt_form_run("Table Setting > Range", it, 4, sel, gt_draw_table);
        bool done = sel == 3 || sel < 0;
        if(done) {
            if(sel == 3 || val[0] != gt_tstart || val[1] != gt_tend || val[2] != gt_tstep) {
                gt_tstart = val[0]; gt_tend = val[1]; gt_tstep = val[2];
                tlist = -1;
                gt_tdirty = true;
                gt_table_ready();
            }
            return sel == 3;
        }
        gt_form.title = "Table Setting > Range"; gt_form.it = it; gt_form.n = 4; gt_form.sel = popup_from;
        gt_form.under = gt_draw_table;
        char label[8];
        snprintf(label, sizeof label, "%s:", names[sel]);
        if(gt_form_edit(label, &val[sel])) sel++;
    }
}

static void table_domain(void)
{
    popitem_t ts[2] = { { "Range", NULL, POP_CHEVRON | POP_CHECK_ANY | (tlist < 0 ? POP_CHECK : 0) },
                        { "List", NULL, POP_CHEVRON | POP_CHECK_ANY | (tlist >= 0 ? POP_CHECK : 0) } };
    int sel = 0;
    while((sel = popup_list("Table Setting", ts, 2, sel, gt_draw_table)) >= 0) {
        if(sel == 0 && gt_table_range()) return;
        if(sel == 1) {
            int l = list_pick("Table Setting > List", tlist < 0 ? 0 : tlist);
            if(l >= 0) {
                if(!vars_list_len(l)) { popup_message("The list is", "empty .", gt_draw_table); continue; }
                tlist = l;
                gt_tdirty = true;
                gt_table_ready();
                return;
            }
        }
    }
}

/* Type a new x for the selected row (first: the key already typed, or -1) */
static void table_edit_x(int first)
{
    if(gt_trow >= gt_ntx) return;
    expr_t *e = m2_new(NULL, 0, false);
    if(popup_input("\x90:", e, gt_draw_table, first)) {
        char ascii[128];
        double v;
        m2_to_ascii(e, ascii, sizeof ascii);
        if(ev_value(ascii, &v)) gt_tx[gt_trow] = v;
    }
    m2_free(e);
}

static void table_insert(int at)
{
    if(gt_ntx >= NTABLE) return;
    memmove(gt_tx + at + 1, gt_tx + at, (gt_ntx - at) * sizeof *gt_tx);
    gt_tx[at] = at < gt_ntx ? gt_tx[at + 1] : (gt_ntx ? gt_tx[gt_ntx - 1] : 0);
    gt_ntx++;
    gt_trow = at;
}

static void table_store(void)
{
    if(!gt_ntx) return;
    int l = list_pick("Tools > Store List", 0);
    if(l < 0) return;
    double *p = malloc(gt_ntx * sizeof *p);      /* l may be the x list itself */
    if(!p) return;
    int f[NCOLS];
    table_funcs(f);
    for(int r = 0; r < gt_ntx; r++) {
        bool ok = true;
        double v = gt_tcol ? col_value(f[gt_tcol - 1], gt_tx[r], &ok) : gt_tx[r];
        p[r] = ok ? v : 0;
    }
    if(!vars_list_store(l, p, gt_ntx))
        popup_message("Memory ERROR", NULL, gt_draw_table);
    free(p);
}

/* Table > Tools. Returns the tab to be on afterwards. */
/* GT4: Table with Graph. Measured: Tools gains Switch Active Window (first)
   and, once the graph is drawn, Graph-Link; Switch draws the table's points
   in the half window and makes it the active one (no cell highlighted);
   there Tools is Switch Active Window, Graph-Link, View Window, Trace, Zoom,
   Sketch (Trace, Zoom and Sketch are not done here). Graph-Link: a pointer
   at the table cursor's point, UP / DOWN move both, BACK ends. */
static void graph_link(void)
{
    int f[NCOLS], nf = table_funcs(f);
    bool was = gt_split_graph_on;
    gt_split_graph_on = false;
    if(!gt_tcol) gt_tcol = 1;        /* (measured: the y cell is the one lit) */
    table_view();
    key_wait_release();
    linking = true;
    while(nf) {
        gt_no_tabs = true;
        table_screen(false);
        gt_no_tabs = false;
        bool ok = false;
        double y = 0;
        if(gt_trow < gt_ntx) {
            y = col_value(f[0], gt_tx[gt_trow], &ok);
            if(ok) gt_split_pointer(gt_tx[gt_trow], y);
        }
        gt_fn_label(COLROW(f[0]));
        char v[24], t[32];
        if(gt_trow < gt_ntx) {
            ev_num_text(gt_tx[gt_trow], 10, (char)0x87, v, sizeof v); snprintf(t, sizeof t, "X=%s", v);
            gt_readout(0, at_bottom(198), OS_BLACK, t);
            if(ok) { ev_num_text(y, 10, (char)0x87, v, sizeof v); snprintf(t, sizeof t, "Y=%s", v); gt_readout(at_mid_x(192), at_bottom(198), OS_BLACK, t); }
        }
        dupdate();
        int k = key_wait();
        if(k == K_BACK || k == K_AC || k == K_HOME || k == K_EXE) break;
        if(k == K_UP || k == K_DOWN) { gt_table_key(k); table_view(); }
    }
    linking = false;
    gt_split_graph_on = was;
}
void gt_split_tools(void)
{
    static popitem_t const gt[6] = { { "Switch Active Window", NULL, 0 }, { "Graph-Link", NULL, 0 },
        { "View Window", NULL, 0 }, { "Trace", NULL, 0 }, { "Zoom", NULL, POP_CHEVRON }, { "Sketch", NULL, POP_CHEVRON } };
    int t = popup_list("Tools", gt, 6, 0, gt_draw_table);
    if(t == 0) gt_split_graph_on = false;
    if(t == 1) graph_link();
    if(t == 2) gt_view_window(gt_draw_table, false);
}
static int split_table_tools(void)
{
    popitem_t it[10];
    int map[10], n = 0;
    it[n] = (popitem_t){ "Switch Active Window", NULL, 0 }; map[n++] = 100;
    it[n] = (popitem_t){ "Set Table Domain", NULL, 0 }; map[n++] = 0;
    it[n] = (popitem_t){ "Graph Points", NULL, 0 }; map[n++] = 101;
    it[n] = (popitem_t){ "Graph Points (Joined)", NULL, 0 }; map[n++] = 102;
    if(gt_split_pts) { it[n] = (popitem_t){ "Graph-Link", NULL, 0 }; map[n++] = 103; }
    it[n] = (popitem_t){ "View Window", NULL, 0 }; map[n++] = 3;
    it[n] = (popitem_t){ "Row", NULL, POP_CHEVRON }; map[n++] = 4;
    it[n] = (popitem_t){ "Edit", NULL, 0 }; map[n++] = 5;
    it[n] = (popitem_t){ "Store List", NULL, 0 }; map[n++] = 6;
    it[n] = (popitem_t){ "Delete", NULL, POP_CHEVRON }; map[n++] = 7;
    int t = popup_list("Tools", it, n, 0, gt_draw_table);
    if(t < 0) return -1;
    t = map[t];
    if(t == 100) { if(!gt_split_pts) gt_split_pts = 1; gt_split_graph_on = true; return -2; }
    if(t == 101 || t == 102) {
        if(gt_view_window(gt_draw_table, true)) { gt_split_pts = t - 100; gt_split_graph_on = true; }
        return -2;
    }
    if(t == 103) { graph_link(); return -2; }
    return t;
}

int gt_table_tools(void)
{
    static popitem_t const tt[8] = { { "Set Table Domain", NULL, 0 }, { "Graph Points", NULL, 0 },
        { "Graph Points (Joined)", NULL, 0 }, { "View Window", NULL, 0 }, { "Row", NULL, POP_CHEVRON },
        { "Edit", NULL, 0 }, { "Store List", NULL, 0 }, { "Delete", NULL, POP_CHEVRON } };
    int t = 0;
    if(gt_set.with_table) {                 /* GT4 */
        t = split_table_tools();
        if(t == -2) return 2;
        if(t < 0) return 2;
        goto picked;
    }
again:      /* BACK in the Row or Delete list comes back to Tools (measured) */
    t = popup_list("Tools", tt, 8, t, gt_draw_table);
picked:
    if(t == 0) table_domain();
    if(t == 1 || t == 2) {
        if(gt_view_window(draw_table_bare, true)) { gt_points_mode = t; return 1; }
    }
    if(t == 3) gt_view_window(gt_draw_table, false);
    if(t == 4) {
        static popitem_t const rw[2] = { { "Insert", NULL, 0 }, { "Add", NULL, 0 } };
        int r = popup_list("Tools > Row", rw, 2, 0, gt_draw_table);
        if(r < 0) goto again;
        if(r == 0) table_insert(gt_trow);
        if(r == 1) table_insert(gt_ntx);
    }
    if(t == 5) table_edit_x(-1);
    if(t == 6) table_store();
    if(t == 7) {
        static popitem_t const dl[2] = { { "Row", NULL, 0 }, { "Table", NULL, 0 } };
        int r = popup_list("Tools > Delete", dl, 2, 0, gt_draw_table);
        if(r < 0) goto again;
        if(r == 0 && gt_trow < gt_ntx) { memmove(gt_tx + gt_trow, gt_tx + gt_trow + 1, (gt_ntx - gt_trow - 1) * sizeof *gt_tx); gt_ntx--; }
        if(r == 1) gt_ntx = 0;
    }
    table_view();
    return 2;
}

void gt_table_key(int k)
{
    int f[NCOLS], nf = table_funcs(f);
    if(k == K_DOWN && gt_ntx) gt_trow = (gt_trow + 1) % gt_ntx;
    if(k == K_UP && gt_ntx) gt_trow = (gt_trow + gt_ntx - 1) % gt_ntx;
    if(k == K_RIGHT && gt_tcol < nf) gt_tcol++;
    if(k == K_LEFT && gt_tcol > 0) gt_tcol--;
    /* PGDOWN: to the last row on show, then a screen at a time */
    if(k == K_PGDOWN) {
        if(gt_trow < gt_ttop + 3) gt_trow = gt_ttop + 3;
        else { gt_trow += 4; gt_ttop += 4; }
        if(gt_trow > gt_ntx - 1) gt_trow = gt_ntx ? gt_ntx - 1 : 0;
    }
    if(k == K_PGUP) {
        if(gt_trow > gt_ttop) gt_trow = gt_ttop;
        else { gt_trow -= 4; gt_ttop -= 4; }
        if(gt_trow < 0) gt_trow = 0;
    }
    if(gt_tcol == 0 && ((k >= K_1 && k <= K_9) || k == K_0 || k == K_MINUS || k == K_DOT)) table_edit_x(k);
    table_view();
}

/* GT4: a row that is on and cannot be tabled: an X= row, or a y= row with a
   domain or a family (measured: "Invalid Graph Type", then the Function tab) */
/* UX6: with Error Reasons (extras), the row the Table cannot show; NULL otherwise */
char const *gt_table_invalid_why(void)
{
    static char t[40];
    if(!os_extras || !set_reasons) return NULL;
    for(int i = 0; i < gt_nfn; i++) {
        if(!gt_fn[i].on || m2_empty(gt_fn[i].e)) continue;
        if(gt_fn[i].type == GT_X || (gt_fn[i].type == GT_Y && gt_has_form(i))) {
            snprintf(t, sizeof t, "Table: turn row %d off", i + 1);
            return t;
        }
    }
    return NULL;
}

bool gt_table_invalid(void)
{
    for(int i = 0; i < gt_nfn; i++) {
        if(!gt_fn[i].on || m2_empty(gt_fn[i].e)) continue;
        if(gt_fn[i].type == GT_X) return true;
        if(gt_fn[i].type == GT_Y && gt_has_form(i)) return true;
    }
    return false;
}
