/* CG100+ (+ mode): exact whole-number arithmetic with no size limit. */
#ifndef BIGINT_H
#define BIGINT_H

/* Work out a line (ASCII form from m2_to_ascii) with whole numbers only:
   + - × ^ ! and exact ÷ by a small number, brackets. Returns the result
   as Casio-coded text (malloc'd; the caller frees it), or NULL if the line
   is anything else. */
char *bi_eval(char const *ascii);

#endif
