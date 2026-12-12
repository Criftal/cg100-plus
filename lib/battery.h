/* BAT2: the battery level and type, the OS's own (lib/battery.c). */
#ifndef CG_BATTERY_H
#define CG_BATTERY_H

#include <stdbool.h>
#include <stdint.h>

/* UpdateBatteryState's address on this OS, or 0: 02.20.0000 (gint's CASIOWIN
   API 3) and 02.00.0000 (API 2), each only when its bytes, the ADC reader's
   and the battery type's getter and setter are exactly the stock ones. The
   type byte's address likewise. Pure (no OS call): cgos/tests/bat2test.py
   runs them on the images. */
uint32_t cg_battery_addr(char const *version, int api, uint8_t const *rom);
uint32_t cg_battery_type_addr(char const *version, int api, uint8_t const *rom);
/* BATLOG1: the ADC reader's (0x8029381A on 02.20, 0x8022FB9E on 02.00), likewise */
uint32_t cg_battery_adc_addr(char const *version, int api, uint8_t const *rom);

/* true on an OS listed above */
bool cg_battery_known(void);

/* The OS's battery state now: 3, 2, 1 (the icon's bars), 17 (low
   batteries), 18 (dead), as the OS's status bar shows it. 0 when it cannot
   be read now: another OS, the rig's sandbox, or the cable link open (an OS
   call then freezes the calculator; files.c). One world switch and two ADC
   readings: call it now and then, not on every key. */
int cg_battery_level(void);

/* BATLOG1: the raw battery reading behind that state: the OS's ADC reader
   (channel 1 read twice, >> 6, averaged: 0..1023), the value the thresholds
   above are compared with. -1 when it cannot be read now (as above). One
   world switch. */
int cg_battery_raw(void);

/* System > Battery Settings: 1 Alkaline batteries, 2 Ni-MH, 0 never set (the
   OS then uses the Alkaline thresholds and shows Alkaline); -1 another OS.
   The setter stores what the OS's does (anything but 1 or 2 is 0); false on
   another OS or in the rig's sandbox. */
int cg_battery_type(void);
bool cg_battery_set_type(int type);

#endif
