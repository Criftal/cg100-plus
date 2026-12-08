/* BAT2: the battery icon, its refresh and the low-battery warning (batt.c). */
#ifndef CG_BATT_H
#define CG_BATT_H

#include <stdbool.h>

/* the icon's place in the status bar (the frame's), and size */
#define BATT_X 2
#define BATT_Y 1
#define BATT_W 13
#define BATT_H 19
/* the warning's panel height (not measured: DEVICE-TODO) */
#define BATT_WARN_H 114

extern int batt_level;          /* 3, 2, 1, 17, 18; 0 not read */

void batt_start(void);          /* the first reading (main.c, sim.c) */
int batt_next(void);            /* ms to the next reading, -1 none (keywait.c) */
void batt_step(void);           /* the reading when due (keywait.c's idle step) */
void batt_after_on(void);       /* after an off: read again at the next key wait */
bool batt_frame(void);          /* each frame: the level's icon over the OS's (theme.c, sim.c); true if drawn */
void batt_icon(int x, int y, int level);
void batt_warning(void);        /* "Low Batteries!", 3 s */
bool batt_check(void);          /* the OS's BatteryCheck(0, 1): true to refuse */

/* the calculator's (batt.c) or the simulator's (sim.c) */
bool os_batt_known(void);
int os_batt_read(void);
int os_batt_type(void);
bool os_batt_set_type(int type);
bool os_batt_external(void);
void os_batt_hold(int ms);
void os_power_off_dead(void);   /* keywait.c */

#endif
