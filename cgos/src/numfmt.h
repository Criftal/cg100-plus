/* CG100+: numbers written as the OS writes them (Settings > Display).
   The text is in Casio's characters, ready for m2_insert_string: 0x87 the
   answer's minus, E6FC E6FD (E6FE: raised minus) the "×10", E5C0-E5C9 the
   superscript exponent digits (always two). */
#pragma once
#include <stdbool.h>

/* The Display setting (settings.h SD_*): Fix 0-9, Sci 1-10, Norm1, Norm2 */
#define NF_FIX(n)  (n)
#define NF_SCI(n)  (10 + ((n) + 9) % 10)    /* Sci1 .. Sci10 */
#define NF_NORM1   20
#define NF_NORM2   21

/* v with the current Display setting (Engineer Symbol included) */
int nf_text(double v, char *out, int size);
/* v with display mode disp; eng: engineering symbols (k, M, m, μ ...) */
int nf_format(double v, int disp, bool eng, char *out, int size);
/* v rounded as the OS keeps it: 15 significant digits */
double nf_round15(double v);
/* The Settings > Display value text: "Norm1", "Fix3", "Sci10" */
void nf_mode_name(int disp, char *out);
