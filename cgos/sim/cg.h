/* Host stand-in for lib/cg.h (CG100+ simulator): display + keys only. */
#ifndef CG_H
#define CG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <gint/display.h>
#include "../../lib/clock.h"     /* CLK1: the real lib/clock.c, built with CG_CLOCK_HOST (build.sh) */
enum {
    K_ON = 0x91, K_HOME = 0x92, K_PREVTAB = 0x93, K_UP = 0x94, K_NEXTTAB = 0x95, K_PGUP = 0x96,
    K_SETTINGS = 0x81, K_BACK = 0x82, K_LEFT = 0x83, K_OK = 0x84, K_RIGHT = 0x85, K_PGDOWN = 0x86,
    K_SHIFT = 0x71, K_ALPHA = 0x72, K_VARIABLE = 0x73, K_DOWN = 0x74, K_CATALOG = 0x75, K_TOOLS = 0x76,
    K_XTT = 0x61, K_FRAC = 0x62, K_SQRT = 0x63, K_POW = 0x64, K_SQUARE = 0x65, K_EXP = 0x66,
    K_COMMA = 0x51, K_SIN = 0x52, K_COS = 0x53, K_TAN = 0x54, K_LPAR = 0x55, K_RPAR = 0x56,
    K_7 = 0x41, K_8 = 0x42, K_9 = 0x43, K_DEL = 0x44,
    K_4 = 0x31, K_5 = 0x32, K_6 = 0x33, K_MUL = 0x34, K_DIV = 0x35,
    K_1 = 0x21, K_2 = 0x22, K_3 = 0x23, K_PLUS = 0x24, K_MINUS = 0x25,
    K_0 = 0x11, K_DOT = 0x12, K_EXP10 = 0x13, K_FORMAT = 0x14, K_EXE = 0x15,
    K_AC = 0x07,
};
int key_wait(void);
int key_wait_timeout(int ms);
/* EZ2: as lib/cg.h (OS 02.20's repeat, ez2test checks they agree); a key
   script's "RIGHT:1500" is RIGHT held 1.5 s, sim.c */
#define KEY_REPEAT_FIRST_MS 500
#define KEY_REPEAT_NEXT_MS  50
extern bool key_del_repeats;     /* KEYS1 (lib/keys.c): DEL repeats too */
int key_held_ms(void);
void key_wait_release(void);
bool cg_remote_connected(void);
bool cg_remote_open(void);
bool cg_remote_start(void);
void cg_remote_stop(void);
uint32_t cg_ms(void);
void cg_sleep_ms(int ms);
void cg_tick_ms(int ms);
void cg_idle(void);
void cg_update_rect(int x0, int y0, int x1, int y1);
int file_read(char const *name, void *buf, int max);
int file_read_part(char const *name, int offset, void *buf, int size);
int file_write(char const *name, void const *data, int size);
int file_write_part(char const *name, int offset, void const *data, int size, int total);
#endif
