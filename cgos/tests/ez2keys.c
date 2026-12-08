/* EZ2: lib/keys.c on the host at CG100+'s own clock (one key scan per 16 ms tick, as
   on the calculator: BAT1), built by tests/ez2test.py with -DKEYS_HOST. Each scenario
   holds keys from..to (ms); the "program" takes work ms per key. Prints
       NAME t:code:held t:code:held ...
   (held = key_held_ms() right after the key came). */
#include <stdio.h>
#include <string.h>
#include "cg.h"

uint16_t keys_host_sc[6];
uint8_t cg_remote_rows[12];
static uint32_t now_ms;
uint32_t cg_ms(void) { return now_ms; }
void cg_sleep_ms(int ms) { now_ms += ms; }
void cg_idle(void) { now_ms += 16; }

struct iv { int code; uint32_t from, to; };
static struct iv const *ivs;
static int niv;
void cg_remote_poll(void)
{
    uint8_t rows[12] = { 0 };
    for(int i = 0; i < niv; i++)
        if(now_ms >= ivs[i].from && now_ms < ivs[i].to)
            rows[ivs[i].code >> 4] |= 1 << (7 - (ivs[i].code & 15));
    for(int i = 0; i < 6; i++) keys_host_sc[i] = rows[2 * i] | rows[2 * i + 1] << 8;
}

static void run(char const *name, struct iv const *v, int n, int work, uint32_t end)
{
    ivs = v; niv = n; now_ms = 0;
    key_wait_release();
    printf("%s", name);
    while(now_ms < end) {
        int k = key_wait_timeout(end - now_ms);
        if(k < 0) break;
        printf(" %u:%d:%d", (unsigned)now_ms, k, key_held_ms());
        now_ms += work;
    }
    printf("\n");
}
#define RUN(name, work, end, ...) do { static struct iv const v[] = { __VA_ARGS__ }; \
    run(name, v, sizeof v / sizeof *v, work, end); } while(0)

int main(void)
{
    printf("CODES UP=%d DOWN=%d LEFT=%d RIGHT=%d DEL=%d EXE=%d 1=%d OK=%d\n", K_UP, K_DOWN, K_LEFT, K_RIGHT, K_DEL, K_EXE, K_1, K_OK);
    printf("TIMES first=%d next=%d\n", KEY_REPEAT_FIRST_MS, KEY_REPEAT_NEXT_MS);
    RUN("holdDOWN", 2, 6000, { K_DOWN, 100, 5100 });          /* 5 s, a quick screen (2 ms a step) */
    RUN("holdUP", 2, 3000, { K_UP, 100, 2100 });
    RUN("holdLEFT", 2, 3000, { K_LEFT, 100, 2100 });
    RUN("holdRIGHT30", 30, 6000, { K_RIGHT, 100, 5100 });     /* 30 ms a step: still 50 ms apart */
    RUN("holdDEL", 2, 3000, { K_DEL, 100, 2100 });
    RUN("holdEXE", 2, 3000, { K_EXE, 100, 2100 });
    RUN("hold1", 2, 3000, { K_1, 100, 2100 });
    RUN("holdOK", 2, 3000, { K_OK, 100, 2100 });
    RUN("slow80", 80, 4000, { K_DOWN, 100, 3100 });           /* 80 ms a step: one every step, no burst */
    key_del_repeats = true;                                     /* KEYS1: CG100+'s extras on (keywait.c) */
    RUN("holdDELplus", 2, 3000, { K_DEL, 100, 2100 });
    RUN("slowDEL80", 80, 4000, { K_DEL, 100, 3100 });
    key_del_repeats = false;
    return 0;
}
