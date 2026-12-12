/* BATLOG1: the battery diary (batlog.c). */
#ifndef BATLOG_H
#define BATLOG_H

#include <stdbool.h>
#include <stdint.h>

#define BATLOG_N 1024           /* entries kept; the oldest goes first */
#define BATLOG_ENTRY 16         /* bytes per entry, packed */
#define BATLOG_HEAD 8           /* "CGBL", version, entry size, count */
#define BATLOG_MAX (BATLOG_HEAD + BATLOG_N * BATLOG_ENTRY)
#define BATLOG_MS 300000        /* one timed entry every 5 minutes while on */

enum { BL_TIMED = 0, BL_START = 1, BL_ON = 2, BL_OFF = 3 };
#define BL_USB    0xFFFF        /* adc: not read, the cable link was open (the OS skips it too) */
#define BL_NOREAD 0xFFFE        /* adc: not read (the rig's sandbox, or the read failed) */
/* flags */
#define BLF_DIMMED 0x01         /* the backlight was dimmed (no key for the Backlight time) */
#define BLF_EXTRAS 0x02         /* CG100+'s extras on */
#define BLF_PM(f)  (((f) >> 2) & 3)     /* Power Mode: 0 Battery Saver, 1 Normal, 2 Fast */
#define BLF_TYPE(f) (((f) >> 4) & 3)    /* Battery Settings: 0 not set, 1 Alkaline, 2 Ni-MH */

typedef struct {
    uint32_t t;         /* the calculator's clock (RTC): seconds since 1 Jan 2000 */
    uint16_t adc;       /* the OS's raw battery reading 0..1023, or BL_USB / BL_NOREAD */
    uint16_t awake_s;   /* since the entry before: seconds the CPU worked ... */
    uint16_t asleep_s;  /* ... and slept (in the key waits); 0 for BL_START and BL_ON */
    uint16_t x;         /* BL_TIMED, BL_OFF: seconds dimmed since the entry before;
                           BL_ON: minutes switched off; BL_START: minutes since the
                           last entry (CG100+ not running: off, or in the OS) */
    uint8_t kind;       /* BL_* */
    uint8_t light;      /* CG100+'s backlight level 0..34 (34 = the OS's brightest); 255 not known */
    uint8_t flags;      /* BLF_* */
    uint8_t level;      /* the OS's battery state then: 3, 2, 1, 17, 18; 0 not read */
} batlog_t;

/* The thresholds UpdateBatteryState compares the reading with (REPORT-bat2.md):
   [0] above it 3 bars, [1] 2 bars, [2] 1 bar, [3] low batteries; at or below [3] dead */
void batlog_thresholds(int type, int th[4]);

/* the ring (pure: host tests) */
void batlog_clear(void);
int batlog_count(void);
batlog_t const *batlog_at(int i);       /* 0 = the oldest */
void batlog_push(batlog_t const *e);
int batlog_pack(uint8_t *out, int max); /* the bytes saved and sent: BATLOG_HEAD + count * 16 */
bool batlog_unpack(uint8_t const *d, uint32_t n);      /* false: not a log (nothing changed) */

/* What the screen and bin/batlog print, from the entries alone */
typedef struct {
    int n, readings, usb;
    uint32_t first_t, last_t;
    int lo, hi;                 /* lowest and highest reading; 0 0 with none */
    double on_s, on_drop;       /* switched on: time between readings, and the drop over it */
    double off_s, off_drop;     /* switched off (an off entry, then the ON entry after it) */
    double awake_s, asleep_s, dim_s;
    double lit_s, light_sum;    /* not dimmed: seconds, and level x seconds */
} batlog_sum_t;
void batlog_summary(batlog_sum_t *s);

/* The diary (keywait.c, batt.c, main.c): only when the OS's battery reading is known */
void batlog_start(void);        /* CG100+ started: the log loaded, the first entry */
int batlog_next(void);          /* ms to the next timed entry; -1 none */
void batlog_step(void);         /* the timed entry when due (the key waits' idle step) */
void batlog_off(void);          /* just before the off (after the save's checks, before the save) */
void batlog_on(void);           /* just after ON */

/* the file (vars.c): unsaved entries; the write has them now */
int batlog_unsaved(void);
void batlog_saved(void);

/* System > Battery Settings > Battery Log (sysapp.c): true for HOME */
bool batlog_page(void (*title)(char const *));

/* the calculator's (batlog.c) or the simulator's (sim.c) */
int os_batlog_adc(void);        /* -1: not readable now */
uint32_t os_rtc_s(void);
bool os_usb_on(void);
uint32_t os_slept_ms(void);
int os_light(void);             /* 0..34, 255 not known */
bool os_dimmed(void);           /* keywait.c */
uint32_t os_dim_total_ms(void); /* keywait.c: ms dimmed since start */

#endif
