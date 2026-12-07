/* BAT1: lib/keys.c on the host (tests/bat1test.py builds it with -DKEYS_HOST),
   with a clock that moves one tick per cg_idle() and a key matrix made up here.
   It counts the key scans and the sleeps (cg_idle: each one is a CPU wake-up on
   the calculator) while key_wait / key_wait_timeout wait, and prints:
       NAME key=<code or -1> at=<ms> idles=<n> scans=<n> */
#include <stdio.h>
#include <string.h>
#include "cg.h"

uint16_t keys_host_sc[6];
uint8_t cg_remote_rows[12];
static uint32_t now_ms;
static int tick = 16, idles, scans;
static int hold_code = -1;
static uint32_t hold_from, hold_to;

uint32_t cg_ms(void) { return now_ms; }
void cg_sleep_ms(int ms) { now_ms += ms; }
void cg_idle(void) { now_ms += tick; idles++; }

/* scan() calls this first: the matrix as it is at now_ms */
void cg_remote_poll(void)
{
    scans++;
    memset(keys_host_sc, 0, sizeof keys_host_sc);
    if(hold_code >= 0 && now_ms >= hold_from && now_ms < hold_to) {
        int row = hold_code >> 4, col = 7 - (hold_code & 15);
        keys_host_sc[row / 2] |= (uint16_t)(1 << col) << ((row & 1) ? 8 : 0);
    }
}

static void start(int t, int code, uint32_t from, uint32_t to)
{
    now_ms = 0; tick = t; idles = scans = 0;
    hold_code = -1;
    keys_update();          /* nothing held */
    hold_code = code; hold_from = from; hold_to = to;
    scans = 0;
}

int main(void)
{
    int k;
    /* 10 s with no key, the calculator's tick (16 ms) */
    start(16, -1, 0, 0);
    k = key_wait_timeout(10000);
    printf("idle10s key=%d at=%u idles=%d scans=%d\n", k, now_ms, idles, scans);
    /* a quick tap (20 ms) at 3 s is still seen */
    start(16, K_5, 3000, 3020);
    k = key_wait();
    printf("tap20ms key=%d at=%u idles=%d scans=%d\n", k, now_ms, idles, scans);
    /* a tap of one tick (16 ms) */
    start(16, K_EXE, 5001, 5017);
    k = key_wait();
    printf("tap16ms key=%d at=%u idles=%d scans=%d\n", k, now_ms, idles, scans);
    /* RIGHT held: the first repeat comes after KEY_REPEAT_FIRST_MS */
    start(16, K_RIGHT, 100, 5000);
    k = key_wait();
    uint32_t t1 = now_ms;
    k = key_wait();
    printf("repeat key=%d at=%u first=%u\n", k, now_ms, now_ms - t1);
    /* lib's own default tick (4 ms: the other add-ins) */
    start(4, -1, 0, 0);
    k = key_wait_timeout(1000);
    printf("idle1s_tick4 key=%d at=%u idles=%d scans=%d\n", k, now_ms, idles, scans);
    return 0;
}
