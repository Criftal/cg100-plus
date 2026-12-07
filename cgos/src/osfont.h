/* CGOS: text in Casio's own fonts, read straight from the OS in flash
   (OS 02.20 only; cg_init() refuses other versions for this add-in). */
#ifndef OSFONT_H
#define OSFONT_H

#include <stdint.h>

typedef enum {
    OSF_MENU,     /* menus, lists, tabs: proportional, 18 rows */
    OSF_BOLD,     /* bold, 18 rows */
    OSF_SMALL,    /* small, 11 rows */
    OSF_SERIF,    /* small serif bold, 11 rows */
    OSF_NARROW,   /* condensed, 16 rows */
    OSF_MATH,     /* Calculate's input and results: fixed 18 px advance, 24 rows */
} osfont_t;

/* The fonts and strings above are read at their OS 02.20 addresses. OS 02.00
   (model 875, old display) has the same bytes lower in flash: os_rom() maps a
   02.20 address to this OS's (osfont.c). */
uint32_t os_rom(uint32_t a);

/* Draw str (ASCII) with its top-left corner at (x, y). Returns the x after it. */
int os_text(int x, int y, osfont_t font, uint16_t color, char const *str);
int os_text_width(osfont_t font, char const *str);
int os_text_height(osfont_t font);
/* Maths-font cell of the Casio character at s (one or two bytes, *len set). */
int math_cell(unsigned char const *s, int *len);

/* Casio character codes used in Calculate */
#define CH_MUL    "\xA9"
#define CH_DIV    "\xB9"
#define CH_SQRT   "\x86"
#define CH_NEG    "\x87"      /* the answer's negative sign */
#define CH_EXP    "\x0F"      /* x10^ exponent mark */
#define CH_PI     "\xE6\x4F"
#define CH_SQUARE "\xE5\xC2"
#define CH_INV    "\xE5\xCA"

#endif
