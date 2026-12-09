/* CG100+: Graph&Table, what its three files share (gt_func.c the Function
   tab and the key loop, gt_graph.c the Graph tab, gt_table.c the Table tab).

   The graph-window helpers are here for the other graphing apps too
   (Recursion, Conic, Dyna Graph, Statistics): the View Window (gt_xmin ..
   gt_yscl, gt_view_window), the mapping (gt_sx/gt_sy, gt_col_x/gt_row_y),
   the curve line (gt_curve_line), Trace, Zoom and Sketch. */
#ifndef CG_GT_H
#define CG_GT_H
#include "os.h"
#include "osfont.h"
#include "math2d.h"
#include "eval.h"
#include "gt_art.h"

#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern bopti_image_t img_gt_status_trace, img_gt_status_select, img_gt_tabs_table;
extern bopti_image_t img_gt_buttons_draw, img_gt_buttons_table, img_gt_header_sel;
extern bopti_image_t img_status_list, img_gt_header, img_gt_tabs_func, img_gt_tabs_graph,
    img_gt_buttons, img_gt_style_blue, img_gt_style_red, img_gt_style_green;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);
void gt_angle_toggle(void);         /* GT5: SHIFT SETTINGS */              /* SHIFT / ALPHA waiting for a key (0 none) */
void popup_dim(void);

//--- the functions (gt_func.c) ---------------------------------------------------
#define NFUNC 20
/* A function row: its expression, Select (on), Change Symbol (rel: an index
   of gt_rel_text), Line Style (style: 0 Normal, 1 Thick, 2 Broken, 3 Dot,
   4 Thin) and Line Color (colour: an index of popup_colours) */
/* type: GT_Y y=f(x), GT_R r=f(theta), GT_PARAM Xt=e(T), Yt=e2(T), GT_X X=f(Y);
   with rel > 0 a y= or X= row is an inequality (y>, X<= ...) */
enum { GT_Y, GT_R, GT_PARAM, GT_X, GT_EQ };       /* GT_EQ (CG100+): "Equation", lhs = rhs in x and Y, typed whole */
typedef struct { expr_t *e, *e2; bool on; uint8_t rel, style, colour, type; } func_t;
extern char const *const gt_rel_text[5];
extern func_t gt_fn[NFUNC];
extern int gt_nfn;                 /* rows in use (defined functions) */
extern int gt_tab;                 /* 0 Function, 1 Graph, 2 Table */
extern int gt_points_mode;         /* Graph tab showing the table: 1 points, 2 joined */
extern bool gt_show_vwin;          /* Settings > Show V-Win Settings */
extern bool gt_derivative;         /* Settings > Derivative */
void gt_draw_functions(cursor_t const *edit, int editing);
/* a y= function that is on: Trace, G-Solve and the table work on these */
static inline bool gt_yfn(int i) { return gt_fn[i].on && gt_fn[i].type == GT_Y && !m2_empty(gt_fn[i].e); }

//--- the table (gt_table.c) --------------------------------------------------------
#define NTABLE 400
extern double gt_tstart, gt_tend, gt_tstep;
extern double gt_tx[NTABLE];
extern int gt_ntx, gt_trow, gt_tcol, gt_ttop, gt_tleft;
extern bool gt_tdirty;             /* the range changed: fill the table again */
void gt_cell_text(double v, char *out, int size);
void gt_readout(int x, int y, uint16_t c, char const *t);
void gt_draw_table(void);
void gt_table_ready(void);
void gt_table_reload(void);        /* entering the app: the lists may have changed */
bool gt_table_range(void);
bool gt_table_invalid(void);       /* GT4: an X= row or a domain / family is on */
char const *gt_table_invalid_why(void);     /* UX6: its Error Reasons line, or NULL */
/* GT4: Settings > Table with Graph: the graph window in the left half of the
   Table tab (axes only until Switch Active Window, then the table's points) */
#define GT_SPLIT_W 186
extern int gt_split_pts;           /* 0 axes only, 1 the table's points drawn */
extern bool gt_split_graph_on;     /* the graph window is the active one */
void gt_split_graph(void);
void gt_split_pointer(double x, double y);
void gt_split_tools(void);         /* gt_table.c: TOOLS while the graph window is active */
int gt_lin_kind(int i, double *v); /* GT4: a Linear Equation template row (1 ax+by+c=0, 2 y-y1=m(x-x1)), its values */
int gt_table_tools(void);
void gt_table_key(int k);

//--- the graph window (gt_graph.c) ---------------------------------------------------
/* The View Window's columns and rows: the OS's, centred in the frame */
#define GW 378
#define GH 186
#define GX0 at_mid_x(3)
extern int gt_gw;                  /* GT4: the window's columns: GW, or the left half with Table with Graph */
#define GX1 (GX0 + gt_gw)
#define GY0 at_mid_y(27)
#define GY1 (GY0 + GH)

/* What of the plane is drawn: the window, or with Full Screen everything
   from edge to edge below the status bar. The mapping (sx, sy) is the
   window's either way. */
#define PX0 (os_full_screen ? 0 : GX0)
#define PX1 (os_full_screen ? FR_W - 1 : GX1)
#define PY0 (os_full_screen ? 23 : GY0)
#define PY1 (os_full_screen ? FR_H - 1 : GY1)
/* Curves and pointers go in steps of 3 columns from GX0: the first and last
   sample that cover the plot, and the pointer's first and last column */
#define CX0 (os_full_screen ? GX0 - 9 : GX0)
#define CX1 (os_full_screen ? GX1 + 9 : GX1)
#define TX0 (os_full_screen ? GX0 - 9 : GX0)
#define TX1 (os_full_screen ? GX1 + 6 : GX1)
#define TABS_ROW at_bottom(193)         /* the tab bar's first row */

#define NCOL 5                 /* y4 magenta, y5 black, y6 blue again (measured) */
#define GT_CYCLE "\1\2\4\3\0" /* indices of popup_colours */
/* function i's Line Color */
static inline uint16_t gt_fcol(int i) { return popup_colours[gt_fn[i].colour]; }
extern double gt_xmin, gt_xmax, gt_xscl, gt_ymin, gt_ymax, gt_yscl;
extern int gt_shade_fn, gt_shade_fn2;     /* ∫dx: down to the axis, or to graph 2 */
extern double gt_shade_lo, gt_shade_hi;
extern bool gt_guide_on;
extern double gt_guide_x, gt_guide_y;
extern bool gt_no_tabs, gt_bare_axes;
extern bool gt_graph_full;         /* after a tool: the tab bar stays away */
extern int gt_nmark;               /* points kept with OK in Trace and Sketch */
extern int gt_hilite, gt_hilite2, gt_label2;   /* G-Solve graph selection */

int gt_to_px(double v);
int gt_sx(double x);               /* the column of x, the row of y */
int gt_sy(double y);
double gt_col_x(int col);          /* the x of a column and the y of a row */
double gt_row_y(int row);
void gt_status_prompt(char const *text);
void gt_curve_line(int x0, int y0, int x1, int y1, uint16_t c);
double gt_fval(int i, double x, bool *ok);
double gt_eval(expr_t const *e, int var, double v, bool *ok);
/* GT4: a row's domain / family (gt_graph.c): the member gt_eval works out
   (0 outside a family's drawing and Trace), how many a row has, its colour */
extern int gt_member;
int gt_members(int i);
bool gt_has_form(int i);
uint16_t gt_member_col(int i, int m);
void gt_fn_label(int i);
void gt_graph_screen(void);
void gt_graph_keep(bool on);       /* keep the graph's picture between keys (Graph tab); false frees it */
void gt_full_marks(void);          /* Recursion */
void gt_stroke_box(int x, int y, int k, bool sel);
int gt_stroke_list(char const *t, uint8_t const *st, char const *const *names, int cur, void (*u)(void));
void gt_behind_graph(void);
void gt_hold_graph(void);
void gt_behind_tool(void);
void gt_behind_func(void);
void gt_behind_modify(void);
void gt_trace(void);
void gt_sketch(int s);
void gt_zoom(int z);
void gt_pan(void);
void gt_range_check(void);          /* "Out of Drawing Range" */
void gt_graph_key(int k);          /* the keys of the Graph tab itself */
void gt_gsolve(int kind);
/* gt_sketch.c: Sketch and Modify */
void gt_sketch_draw(void);          /* what has been sketched, over the graph */
void gt_sketch_clear(void);
bool gt_modify_run(void);           /* false: no formula on has a letter */
typedef struct { bool on, prev; int fi; double old[26]; } gt_modify_t;     /* fi: the one graph, or -1 */
bool gt_has_letters(int i);
void gt_fn_copy(int from, int to);     /* gt_func.c: into an unused function memory */
extern gt_modify_t gt_modify;
void gt_set_var(int v, double d);
void gt_plot(int x, int y, uint16_t c);
void gt_dot3(int x, int y, uint16_t c);
void gt_step(int s, int x0, int y0, int x1, int y1, uint16_t c, int style);   /* a Line Style */
void gt_pointer(int cx, int cy, uint16_t c);
void gt_draw_bare(void);            /* the graph with no tab bar */
int gt_first_graph(void);           /* the first y= graph that is on, or -1 */
bool gt_t_point(int i, double t, double *x, double *y);     /* PFIX4: a Param row's point at T */
void gt_t_range(double *lo, double *hi, double *pitch);     /* PFIX4: Tmin, Tmax, pitch */
int gt_step_graph(int fi, bool down);
int gt_pick_plain(int fi, char const *what, int y);     /* "Select graph", the name at row y */
void gt_keep_mark(double x, double y);
bool gt_zoom_menu(void (*under)(void));      /* Tools > Zoom; false: BACK */
bool gt_ask_number(char const *label, double *v, int first, void (*under)(void));

/* The View Window and the other value forms */
typedef struct { char const *title; popitem_t const *it; int n, sel; void (*under)(void); } gt_form_t;
extern gt_form_t gt_form;
void gt_pill_set(int row, bool draw);
int gt_form_run(char const *title, popitem_t const *it, int n, int sel, void (*under)(void));
void gt_value_text(double v, char *out, int size);
extern bool (*gt_value_hook)(double v, char *out, int size);
bool gt_form_edit(char const *label, double *v);
bool gt_view_window(void (*under)(void), bool with_draw);
void gt_eq_solve(int f, void (*under)(void));   /* gt_func.c (CG100+): an Equation row's exact solutions, with the Working */
/* gt_exact.c (CG100+): a Graph Solve point's exact coordinates as text ("" where there is none) */
void gt_exact_point(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size);
extern void (*gt_exact_slow)(void);   /* PERF2: called (once) just before gt_exact_one starts a slow solve */
void gt_exact_begin(void);     /* PERF2: gt_exact_one for each result of one Graph Solve: the CAS session is kept between them */
void gt_exact_one(int kind, int fi, int fb, double x, double y, char *xs, char *ys, int size);
/* EZ2 (gt_graph.c): a held arrow's quick frame is shown (the exact one follows when it is let
   go: gt_run waits GT_QUIET_MS for the next repeat); held this long, a pan step is 72, then 144 dots */
extern bool gt_pan_quick;
#define GT_QUIET_MS 120
#define GT_PAN_MID_MS 1000
#define GT_PAN_FAST_MS 2000
/* EZ2 (gt_exact.c, CG100+): Graph Solve's TOOLS > Show Working on a result; false: no exact working */
bool gt_point_working(int kind, int fi, int fb, double x, double y);
extern bool gt_vw_preset;          /* a Pre-set Window was picked in it */


//--- the menus (gt_setup.c) ----------------------------------------------------------
/* SETTINGS' rows that are not kept elsewhere (gt_show_vwin, gt_derivative, ev_angle) */
typedef struct {
    bool with_table, intersect, coord, label, showeq, simul, eng, numbers;
    uint8_t grid, axes, plot, sketch, plot_type, complex, back;     /* the lists' choices */
} gt_setup_t;
extern gt_setup_t gt_set;
enum { GT_NORMAL, GT_THICK, GT_BROKEN, GT_DOT, GT_THIN };     /* Line Style */
enum { GT_GRID_DOTS, GT_GRID_OFF, GT_GRID_LINE };
enum { GT_AXES_ON, GT_AXES_OFF, GT_AXES_SCALE };
void gt_setup_menu(void (*under)(void));
int gt_func_tools(int f, void (*under)(void));
void gt_zoom_factors(void (*under)(void));     /* APPS1: Tools > Zoom > Zoom In/Out Factors over under */
extern double gt_zfx, gt_zfy;
extern bool gt_dim_hit;        /* APPS1: set while drawing a row with lists of different lengths */
extern int gt_select_held;      /* APPS1: the row whose Select the open Tools popup may flip, */
extern bool gt_select_was;      /* and how the list behind shows it */

/* KEYS1 (gt_graph.c): SHIFT . on the Graph tab draws the clipboard's f(x) or y=f(x) over the
   graphs (false: not one); gt_paste_clear when the tab is left */
bool gt_paste_graph(expr_t const *clip);
void gt_paste_clear(void);

#endif
