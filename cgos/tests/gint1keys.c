/* GINT1: lib/keys.c's key waits on the CG100+ gint, on the host.
   tests/gint1test.py builds it with -DKEYS_HOST -DKEYS_TICKLESS: keys.c then
   sleeps with cg_idle_for(), and this file's cg_idle_for() is sys.c's (the
   same lib/idle.h policy) over a model of gint's cu_wait_ms():
     - the deadline timer ends the wait after the time asked;
     - the key interrupt, when armed, ends it the moment a key goes down
       (mode "works"), never (mode "never"), or at once with no key
       (mode "storm": an interrupt that keeps firing).
   Each cu_wait is one CPU wake-up. Prints, per scenario:
       NAME key=<code> at=<ms> wakes=<n> state=<kw> */
#include <stdio.h>
#include <string.h>
#include "cg.h"
#include "idle.h"

uint16_t keys_host_sc[6];
uint8_t cg_remote_rows[12];
static uint32_t now_ms;
static int wakes;
static int mode;                /* 0 works, 1 never, 2 storm */
static cg_kw_t kw;
#define TICK 16

static int press_code[8];
static uint32_t press_from[8], press_to[8];
static int npress;

uint32_t cg_ms(void) { return now_ms; }
void cg_sleep_ms(int ms) { now_ms += ms; }
void cg_idle(void) { cg_idle_for(TICK); }

static bool held_at(uint32_t t)
{
    for(int i = 0; i < npress; i++)
        if(t >= press_from[i] && t < press_to[i]) return true;
    return false;
}

void cg_remote_poll(void)
{
    memset(keys_host_sc, 0, sizeof keys_host_sc);
    for(int i = 0; i < npress; i++) {
        if(now_ms < press_from[i] || now_ms >= press_to[i]) continue;
        int code = press_code[i], row = code >> 4, col = 7 - (code & 15);
        keys_host_sc[row / 2] |= (uint16_t)(1 << col) << ((row & 1) ? 8 : 0);
    }
}

/* the first key-down moment in (now, now + ms] */
static int next_down(int ms)
{
    for(int i = 0; i < npress; i++)
        if(press_from[i] > now_ms && press_from[i] <= now_ms + (uint32_t)ms)
            return (int)(press_from[i] - now_ms);
    return -1;
}

/* sys.c's cg_idle_for() on the CG100+ gint, with cu_wait_ms() modelled */
void cg_idle_for(int ms)
{
    bool down = held_at(now_ms), armed;
    ms = cg_idle_plan(&kw, ms, down, true, false, false, TICK, CG_CLOCK_DROP_MS, &armed);
    if(ms <= 0) return;
    wakes++;
    int why = CG_WAKE_TIMEOUT;
    if(armed && mode == 2)
        why = CG_WAKE_KEY;                      /* fires with nothing down */
    else {
        int d = (armed && mode == 0) ? next_down(ms) : -1;
        if(d >= 0) { now_ms += d; why = CG_WAKE_KEY; }
        else now_ms += ms;
    }
    cg_idle_learn(&kw, armed, true, why, held_at(now_ms));
}

static void start(int m, int state, uint32_t t0)
{
    mode = m;
    kw = (cg_kw_t){ state, 0, 0 };
    now_ms = t0; wakes = 0; npress = 0;
    keys_update();
}

static void press(int code, uint32_t from, uint32_t to)
{
    press_code[npress] = code;
    press_from[npress] = from;
    press_to[npress++] = to;
}

static char const *modes[] = { "works", "never", "storm" };
#define OUT(name, k) printf("%s mode=%s key=%d at=%u wakes=%d state=%d\n", name, modes[mode], k, now_ms, wakes, kw.kw)

int main(void)
{
    int k;
    for(int m = 0; m < 3; m++) {
        /* 10 s, no key, the interrupt already seen to work (or not) */
        start(m, m == 0 ? CG_KW_WORKS : CG_KW_UNSEEN, 0);
        k = key_wait_timeout(10000);
        OUT("idle10s", k);

        /* From a fresh start: the first press at 3 s (held 120 ms) */
        start(m, CG_KW_UNSEEN, 0);
        press(K_5, 3000, 3120);
        k = key_wait();
        OUT("first", k);
        /* then 10 s with no key */
        npress = 0;
        keys_update();
        uint32_t t = now_ms;
        k = key_wait_timeout(10000);
        printf("after mode=%s key=%d gone=%u wakes=%d state=%d\n", modes[m], k, now_ms - t, wakes, kw.kw);

        /* A quick tap (20 ms) at 4.5 s after the state settled */
        int st = kw.kw;
        start(m, st, 0);
        press(K_EXE, 4500, 4520);
        k = key_wait();
        OUT("tap20ms", k);

        /* RIGHT held from 100 ms: the first repeat, then the next ones */
        start(m, st, 0);
        press(K_RIGHT, 100, 2000);
        k = key_wait();
        uint32_t p = now_ms;
        k = key_wait();
        uint32_t r1 = now_ms;
        k = key_wait();
        uint32_t r2 = now_ms;
        k = key_wait();
        uint32_t r3 = now_ms;
        printf("repeat mode=%s key=%d press=%u first=%u next=%u,%u wakes=%d\n", modes[m], k, p,
            r1 - p, r2 - r1, r3 - r2, wakes);

        /* key_wait_timeout ends exactly at its time */
        start(m, st, 0);
        k = key_wait_timeout(777);
        OUT("timeout777", k);

        /* three presses with the interrupt never coming: the state gives up */
        start(m, CG_KW_UNSEEN, 0);
        press(K_1, 1000, 1100);
        press(K_2, 2000, 2100);
        press(K_3, 3000, 3100);
        press(K_4, 4000, 4100);
        int got = 0;
        for(int i = 0; i < 4; i++) {
            k = key_wait();
            got += k >= 0;
        }
        printf("presses mode=%s got=%d at=%u wakes=%d state=%d\n", modes[m], got, now_ms, wakes, kw.kw);
    }
    return 0;
}
