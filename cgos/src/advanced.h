/* SET2: CG100+'s two tubes (NORTH-STAR.md, "TWO TUBES"). System > CG100+ > Level picks one:
   Student (the default: A-level and GCSE, the novice bar, every rule of the north star) or
   Advanced (opt-in, for university and research users: more power on top of Student).

   Every part of CG100+ that adds something for Advanced asks cg_advanced() and adds it only
   then; with Student nothing of it may show, change a screen, a menu, a search result or an
   answer. Switching back to Student hides all of it again.

   What Advanced adds is listed in advanced.c (adv_entries): one line each, so the Level
   setting can say in a short line what Advanced gives. The list is empty today: Advanced is
   the same as Student until the first entry is added. */
#pragma once
#include <stdbool.h>

/* the Advanced tube is on (with CG100+'s extras; the plain OS is never Advanced) */
bool cg_advanced(void);

/* a thing the Advanced tube adds: its name as the Level setting lists it ("giac commands") */
typedef struct { char const *name; } adv_entry_t;
int adv_count(void);
adv_entry_t const *adv_entry(int i);
/* "Advanced adds: giac commands, more precision" for the Level setting, or NULL when
   Advanced adds nothing yet (then the setting shows no line) */
char const *adv_summary(void);
