/* CG100+: the Recursion app. recur.c has the Sequence tab, the numeric table,
   the menus and the key loop; recur_graph.c the graphs; this is what they
   share. */
#pragma once
#include "gt.h"

#define RC_NSEQ 3
/* the formula types, in the OS's order */
enum { RT_N, RT_N1, RT_N2, RT_AB, RT_AB1, RT_A1B, RT_A1B1, RT_COUNT };

/* one sequence (u, v, w): its formula, its one or two first terms, Select,
   Line Style and Line Color */
typedef struct { expr_t *f, *init[2]; bool on; uint8_t style, colour; } rc_seq_t;
extern rc_seq_t rc_seq[RC_NSEQ];
extern int rc_type, rc_first;
int rc_kind(int i);          /* -1 the type has no sequence i, 0 a general term, 1 two-term, 2 three-term */

/* a term: its value, and p/q where the OS shows a fraction (q 0: it does not);
   err: the OS's cell says ERROR */
typedef struct { double v; int32_t p, q; bool err; } rc_cell_t;
/* the table: rc_rows rows (n = rc_n0 + row), the sequences in rc_cols[0 ..
   rc_ncol - 1] (those with Select on) */
extern int rc_rows, rc_n0, rc_ncol;
extern uint8_t rc_cols[RC_NSEQ];
rc_cell_t rc_term(int row, int seq, bool sum);
double rc_formula(int seq, double n, double x, bool *ok);   /* y = f(x) of a two-term formula (Web Graph) */
void rc_linear(int seq, char *out, int size);               /* "un+1=2\xA9un+1" as the OS writes it */

//--- recur_graph.c ----------------------------------------------------------------
enum { RG_NONE, RG_POINTS, RG_JOINED, RG_WEB, RG_PHASE };
extern int rg_mode;                  /* the graph on the Table tab */
extern double rg_webstart[RC_NSEQ];
void rg_draw(bool tabs);             /* the graph screen, without dupdate */
bool rg_view_window(void (*under)(void), bool with_draw);
/* Tools > Graph Points ... Phase Graph: the View Window where Show V-Win
   Settings is on, then the graph. pair: Phase Graph's two sequences and
   whether their sums are drawn. False if backed out */
bool rg_open(int mode, int a, int b, bool sums, void (*under)(void));
/* a key while the graph is shown; false: the graph is to be left (BACK) */
bool rg_key(int k);
void rg_split(void);                 /* Table with Graph: the graph's half */
void rg_reset(void);                 /* the table changed: no graph */

/* recur.c's tab bar: which 0 Sequence, 1 Table */
void rc_tabs(int which);
