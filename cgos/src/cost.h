/* Cost counters: only in the simulator (sim/build.sh defines SIM_COST_ON; run
   with SIM_COST=1, see tests/costtest.py). On the calculator, and in the test
   harnesses, COST() is nothing. */
#ifndef COST_H
#define COST_H
enum { COST_GLYPH,      /* characters drawn (osfont.c, math2d.c) */
       COST_MEASURE,    /* characters and expressions measured, not drawn */
       COST_EVAL,       /* ev_line / ev_value: a line parsed and evaluated */
       COST_COPY,       /* pixels copied to or from a kept picture (COST_ADD) */
       COST_N };
#ifdef SIM_COST_ON
extern _Bool sim_slow;          /* SIM_SLOW=1: every key draws everything again (costtest.py --check) */
#define OS_SLOW sim_slow
extern long sim_cost[COST_N];
#define COST(i) (sim_cost[i]++)
#define COST_ADD(i, n) (sim_cost[i] += (n))
#else
#define OS_SLOW 0
#define COST(i) ((void)0)
#define COST_ADD(i, n) ((void)0)
#endif
#endif
