/* CG100+ (GT4): the function memories y1-y20 used as functions in any app's
   evaluator: y1(2), y1(A+1), bare y1 (the variable as it is now), y1(y2(x)).

   The OS's name is the italic y (E6F1) and ordinary digits after it (DEL
   takes the 1 of y1 and leaves the y: measured). m2_to_ascii writes the y as
   "`y" and fnmem_prep() rewrites the call:
       `y1(arg)  ->  yfn(1,d,arg)     d: how deep the call is written in its
       `y1       ->  yfn(1,0)            expression (more than 5: Stack ERROR)
       `y        ->  yfn(0,0)         (a y with no number: Invalid Type)
   A memory is worked out in the variable of its type: x (y=), theta (r=),
   T (Xt of a Param pair), Y (X=). A memory that uses itself, however far
   round, ends in Stack ERROR as on the OS. */
#ifndef FN_FNMEM_H
#define FN_FNMEM_H
#include "math2d.h"

void fnmem_prep(char *ascii, int size);

/* Where the memories are read: NULL is the shared store (vars.h). Graph&Table
   sets its own rows (the copy it edits) while it runs. */
extern expr_t const *(*fnmem_rows)(int f, int part, int *type);
/* The memories' text is kept between calls (one curve calls y1 at every
   point): forget it after a memory changed */
void fnmem_forget(void);
/* A Stack ERROR has been raised since the flag was last cleared (Graph&Table
   shows the OS's popup after drawing) */
extern bool fnmem_stack_hit;

#endif
