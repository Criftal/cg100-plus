/* CG100+: Statistics' Hypothesis Tests and Confidence Intervals (package S2):
   their forms, results, tables and graphs. stat.c keeps the screen loop and
   draws the form lines; the maths is statdist.c's. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* the tests, in the OS's menu order; then CG100+'s two */
enum { SK_Z1, SK_Z2, SK_P1, SK_P2, SK_T1, SK_T2, SK_LR, SK_GOF, SK_TW, SK_F, SK_ANOVA,
       SK_MODEL, SK_BINOM,
       SK_IZ1, SK_IZ2, SK_IP1, SK_IP2, SK_IT1, SK_IT2 };
extern int st_test, st_interval;        /* the ones the two forms show */

/* stat.c's form field codes from here on are this file's: ST_FIELD + a letter */
#define ST_FIELD 128

//--- for stat.c ------------------------------------------------------------------

int st_lines(bool interval, int *k);    /* the form's fields under the title */
char const *st_name(bool interval);     /* line 1: the test's name */
/* a field's label and value; *sw >= 0: a colour swatch instead */
void st_field(int f, bool interval, char const **label, char *val, int size, int *sw);
double *st_value(int f);                /* a number to type over, else NULL */
void st_open(int f, bool interval);     /* OK on any other field */
void st_value_set(int f);               /* st_value(f) was typed over */
void st_choose(bool interval);          /* OK on the name line: the type menus */

/* what the Results tab shows after st_run */
enum { SV_TEXT, SV_TABLE };
extern int st_view;
char const *st_run(bool interval);      /* NULL, or the OS's error */
bool st_has_graph(void);
bool st_form_graphs(void);              /* the form's test has a graph */
void st_table_draw(void);
void st_table_key(int k);
void st_graph_open(void);
void st_graph_draw(void);
bool st_graph_key(int k);               /* false: leave the graph for the results */
void st_result_tools(void);             /* TOOLS on the Results tab */
void st_form_tools(void);               /* TOOLS on a test's form */
void st_note_one(double mean, double sx, double n);   /* 1-Variable sets x-bar, sx, n */

//--- from stat.c -----------------------------------------------------------------

extern int tdata_tail;                  /* ST_NE, ST_LT, ST_GT */
extern double tlevel;                   /* CG100+: the conclusion's Level */
extern bool stat_go_home;
/* small: a field's short panel; else the type menus' full one */
int stat_pick(char const *title, char const *const *items, int n, int cur, unsigned sub, int sel,
              bool small);
bool stat_list_no(int *l, char const *title, void (*behind)(void));
void stat_pick_list(char const *title, int *l, bool one);
void stat_colour_popup(int *colour);
void stat_list_name(int l, char *out, int size);
void stat_fit_text(double v, int n, char *out, int size);
/* the Results tab's lines: name, sign and value; sign 0: val from x = 0 */
void stat_line(char const *name, char sign, char const *val);
void stat_results_clear(char const *title);
int stat_line_count(void);
bool stat_line_value(int i, double *v);         /* line i's number, for Save Result */
void stat_note_value(double v);                 /* ... of the line just added */
int stat_gather(int xl, int yl, int fl, double **x, double **y, double **f, char const **why);
void stat_draw_results(void);
/* APPS1: LinearReg t Test > Save Function: b x + a into the y memory picked (stat.c) */
void stat_save_line(double a, double b, void (*behind)(void));
void stat_draw_form(void);              /* the setup form (UX6) */
void stat_tabs_test(int kind);          /* 0 "Setup | Results", 1 "Results | Graph" */
void stat_tabs_table(bool graph);       /* under a results table */
void stat_draw_blank(void);             /* a clear screen with the status bar */
void stat_arrow(int x, int y, bool left);       /* a table head's blue arrow */
/* graph text in the OS's axis digits: centred on x, or ending at x */
void stat_graph_text(int x, int y, char const *s, int align_right, int bottom);
void stat_axis_marks(int ax, int ay, int xx);   /* the axis names x and O */
void stat_value_text(int x, int y, char const *s);
