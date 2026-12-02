/* The calculator's libc (fxlibc) has no '*' width or precision in printf: it
   skips the star, so the count is taken as the next argument ("%.*s" prints
   the memory at address <count>). glibc has it, so such a line looked right
   here and printed rubbish on the calculator (popup titles "Tools > ...").
   Every source file is compiled with this header (build.sh, -include): a
   format with a star prints SIM_STAR_RUBBISH instead and says so on stderr. */
#ifndef FXPRINTF_H
#define FXPRINTF_H
#include <stdio.h>
#include <stddef.h>
#define SIM_STAR_RUBBISH "F@FFGF!$R~tGf"
int sim_snprintf(char *out, size_t size, char const *fmt, ...) __attribute__((format(printf, 3, 4)));
int sim_sprintf(char *out, char const *fmt, ...) __attribute__((format(printf, 2, 3)));
#ifndef FXPRINTF_IMPL
#define snprintf sim_snprintf
#define sprintf sim_sprintf
#endif
#endif
