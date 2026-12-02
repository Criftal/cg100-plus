/* The app table: one entry per HOME cell, in HOME order. An app that is not
   built yet has a weak stub in apps.c (the "Not built yet" page); building it
   means adding a file that defines its run function, nothing else. */
#pragma once
#include "os.h"

typedef struct {
    char const *sim;              /* SIM_APP name in the simulator */
    os_next_t (*run)(void);
} app_t;
extern app_t const apps[APP_COUNT];

os_next_t numineq_run(void);
os_next_t recur_run(void);
os_next_t conic_run(void);
os_next_t g3d_run(void);
os_next_t dyna_run(void);
os_next_t sheet_run(void);
os_next_t db_run(void);
os_next_t python_run(void);
os_next_t basen_run(void);
os_next_t fin_run(void);
os_next_t geom_run(void);
os_next_t probsim_run(void);
os_next_t memory_run(void);
os_next_t exam_run(void);
os_next_t econ_run(void);
