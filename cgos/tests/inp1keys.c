/* INP1: lib/keys.c on the host, with a clock and a key matrix made up here
   (tests/inp1test.py builds it with -DKEYS_HOST). Each scenario is a list of
   keys held from..to (ms) and how long the "program" works after each key it
   takes; it prints the keys key_wait() gave and when:
       NAME t:code t:code ... */
#include <stdio.h>
#include <string.h>
#include "cg.h"

uint16_t keys_host_sc[6];
uint8_t cg_remote_rows[12];
static uint32_t now_ms;
uint32_t cg_ms(void) { return now_ms; }
void cg_sleep_ms(int ms) { now_ms += ms; }
void cg_idle(void) { now_ms += 16; }          /* BAT1: key_wait sleeps one clock tick (16 ms in CG100+) */

struct iv { int code; uint32_t from, to; };
static struct iv const *ivs;
static int niv;

/* scan() calls this first: the matrix as it is at now_ms */
void cg_remote_poll(void)
{
    uint8_t rows[12] = { 0 };
    for(int i = 0; i < niv; i++)
        if(now_ms >= ivs[i].from && now_ms < ivs[i].to)
            rows[ivs[i].code >> 4] |= 1 << (7 - (ivs[i].code & 15));
    for(int i = 0; i < 6; i++) keys_host_sc[i] = rows[2 * i] | rows[2 * i + 1] << 8;
}

static void run(char const *name, struct iv const *v, int n, int work, int first_work, uint32_t end)
{
    ivs = v; niv = n; now_ms = 0;
    key_wait_release();         /* a clean start (about 30 ms): every key below starts at 110 ms or later */
    printf("%s", name);
    int got = 0;
    while(now_ms < end) {
        int k = key_wait_timeout(end - now_ms);
        if(k < 0) break;
        printf(" %u:%d", (unsigned)now_ms, k);
        now_ms += got++ ? work : first_work;     /* the program busy with the key */
    }
    printf("\n");
}

#define RUN(name, work, first, end, ...) do { static struct iv const v[] = { __VA_ARGS__ }; \
    run(name, v, sizeof v / sizeof *v, work, first, end); } while(0)

int main(void)
{
    printf("CODES 1=%d 2=%d 3=%d EXE=%d RIGHT=%d DEL=%d\n", K_1, K_2, K_3, K_EXE, K_RIGHT, K_DEL);
    printf("TIMES first=%d next=%d stall=%d\n", KEY_REPEAT_FIRST_MS, KEY_REPEAT_NEXT_MS, KEY_STALL_MS);
    RUN("tap1", 5, 5, 3000, { K_1, 110, 190 });
    RUN("hold1", 5, 5, 3000, { K_1, 110, 2110 });
    RUN("holdEXE", 5, 5, 3000, { K_EXE, 110, 2110 });
    RUN("holdRIGHT", 5, 5, 3000, { K_RIGHT, 110, 2110 });
    RUN("holdDEL", 5, 5, 3000, { K_DEL, 110, 1110 });
    /* the first key takes 800 ms (a solve): RIGHT held all through it */
    RUN("stallRIGHT", 5, 800, 3000, { K_RIGHT, 110, 1610 });
    /* EXE held 1.1 s while its work takes 1 s: one EXE */
    RUN("stallEXE", 5, 1000, 3000, { K_EXE, 110, 1210 });
    /* 1 tapped, 1 s of work; 2 tapped and let go during it; 3 pressed during it and still held after */
    RUN("tapDuringStall", 5, 1000, 3000, { K_1, 110, 160 }, { K_2, 400, 500 }, { K_3, 1000, 1300 });
    /* a held cursor key on a screen where every step takes 150 ms: no burst */
    RUN("slowRepeat", 150, 150, 3000, { K_RIGHT, 110, 3110 });
    /* two taps 200 ms apart, quick program: both */
    RUN("twoTaps", 5, 5, 3000, { K_1, 110, 180 }, { K_1, 380, 450 });
    return 0;
}
