/* CG100+: the screens of Calculate's Vector and Matrix tabs (matrix_ui.c) */
#pragma once
#include "math2d.h"
#include "eval.h"

/* A key on the Vector (vct) or Matrix list with row i lit: OK/EXE/RIGHT open
   the variable (its dimension first if it is empty), TOOLS the list's menu;
   other keys do nothing here. True if HOME was pressed inside. */
bool mat_ui_list_key(bool vct, int i, int key, void (*behind)(void));
/* Tools > m x n: asks for the size (up to 6 x 6) and inserts the template */
void mat_ui_template(cursor_t *c, void (*behind)(void));
/* The Ans window of an answer too big for the history; BACK or OK leaves */
void mat_ui_window(value_t const *v);
