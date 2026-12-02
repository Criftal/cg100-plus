#!/bin/sh
# keytest.sh: src/keywait.c against lib/keys.c on a made-up keyboard (a timeline of
# presses and a clock). Prints OK when: a key pressed while the last one is still
# down is taken (lib's key_wait_release loses it and waits for the finger); the
# held key's auto-repeat is dropped after a "release"; a key held on its own still
# repeats; key_wait_timeout still times out.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$HERE/out/keytest"
cd "$HERE/out/keytest"
{
cat <<'EOF'
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
static uint16_t fake_keysc[6];
uint8_t cg_remote_rows[12];
static uint32_t now_ms;
/* timeline: code, down at, up at */
static struct { int code; uint32_t down, up; } tl[8]; static int ntl;
static void apply(void) {
    memset(fake_keysc, 0, sizeof fake_keysc);
    for(int i = 0; i < ntl; i++) if(now_ms >= tl[i].down && now_ms < tl[i].up) {
        int row = tl[i].code >> 4, col = 7 - (tl[i].code & 15);
        if(row & 1) fake_keysc[row / 2] |= (uint16_t)(1 << col) << 8; else fake_keysc[row / 2] |= 1 << col;
    }
}
void cg_remote_poll(void) { apply(); }
uint32_t cg_ms(void) { return now_ms; }
void cg_sleep_ms(int ms) { now_ms += ms; if(now_ms > 100000) { printf("STUCK\n"); _exit(1); } }
bool key_down(int code); bool key_pressed(int code); int key_any_pressed(void); bool key_any_down(void);
int key_wait(void); int key_wait_timeout(int ms); void key_wait_release(void);
EOF
sed -e 's|#include "cg.h"||' -e 's|^#define KEYSC .*|#define KEYSC fake_keysc|' "$HERE/../../lib/keys.c" > keys_body.c
# drop key_name function (needs tables) if present: keep everything before it
awk '/^char const \*key_name/{exit} {print}' keys_body.c
sed -e 's|#include "os.h"||' -e 's|#if !defined(M2_HOST) \&\& !OS_KEYS_WAIT|#if 1|' "$HERE/../src/keywait.c"
cat <<'EOF'
#include <unistd.h>
#define T 0x76
#define K2 0x22
#define DN 0x74
int main(void) {
    /* TOOLS 0..500, "2" 200..600 (pressed before TOOLS is let go), DOWN 700..1500 */
    tl[0] = (typeof(tl[0])){ T, 0, 500 }; tl[1] = (typeof(tl[0])){ K2, 200, 600 }; tl[2] = (typeof(tl[0])){ DN, 700, 1500 }; ntl = 3;
    int k = os_key_wait(); printf("%02x at %u\n", k, now_ms);          /* TOOLS at 0 */
    os_keys_released(); now_ms += 50;                                  /* the popup draws: 50 ms */
    k = os_key_wait(); printf("%02x at %u\n", k, now_ms);              /* 2 at about 200, not TOOLS' repeat at 350 */
    os_keys_released(); now_ms += 30;
    k = os_key_wait(); printf("%02x at %u\n", k, now_ms);              /* DOWN at about 700 (2's repeat at 550 dropped) */
    for(int i = 0; i < 3; i++) { k = os_key_wait(); printf("%02x at %u\n", k, now_ms); }   /* DOWN repeats from 1050, every 60 */
    os_keys_released();
    k = os_key_wait_timeout(200); printf("%d at %u\n", k, now_ms);     /* -1 after 200 ms: DOWN's repeats dropped */
    /* lib's own, for comparison: the same three presses */
    now_ms = 0; g_rep_code = -1; memset(g_now, 0, 12); memset(g_prev, 0, 12);
    k = key_wait(); printf("lib %02x at %u\n", k, now_ms);
    key_wait_release(); printf("lib released at %u\n", now_ms);
    now_ms += 50; k = key_wait(); printf("lib %02x at %u\n", k, now_ms);
    return 0;
}
EOF
} > h.c
gcc -w -O1 -o h h.c && ./h > got.txt
cat got.txt
if [ "$(tr '\n' ' ' < got.txt)" = "76 at 0 22 at 202 74 at 704 74 at 1056 74 at 1120 74 at 1184 -1 at 1384 lib 76 at 0 lib released at 630 lib 74 at 704 " ]; then echo "keytest OK"; else echo "keytest FAIL"; exit 1; fi
