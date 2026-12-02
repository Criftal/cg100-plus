/* Host test of lib/putrecv.c, the receiving end of "Update CG100+" over the
   cable: the messages the installer sends (~/dev/cg100-installer src/link.rs),
   files in RAM with the calculator's rules (a file is made at its full size;
   parts are written in place), and a restart of the add-in after every pute
   (put_state with PUTLAST.TXT, as remote.c does when it starts).
     puthost RAW PACKED [RAW2 PACKED2]   (PACKED: lzpack.py's blocks of RAW)
   Prints one line per check and "puttest passed N of M". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../lib/putrecv.h"

/* ---- files ---- */
typedef struct { char name[16]; uint8_t *data; int size; } hfile;
static hfile g_fs[8];
static long g_room = 1L << 30;         /* storage left for new files */
static int g_os;                       /* OS calls */

static hfile *find(char const *n)
{
    for(int i = 0; i < 8; i++) if(g_fs[i].data && !strcmp(g_fs[i].name, n)) return &g_fs[i];
    return NULL;
}
static void rm(char const *n)
{
    hfile *f = find(n);
    if(f) { g_room += f->size; free(f->data); f->data = NULL; }
}
static hfile *mk(char const *n, int size)
{
    if(size > g_room) return NULL;
    for(int i = 0; i < 8; i++) if(!g_fs[i].data) {
        snprintf(g_fs[i].name, sizeof g_fs[i].name, "%s", n);
        g_fs[i].data = calloc(size + 2, 1);
        g_fs[i].size = size;
        g_room -= size;
        return &g_fs[i];
    }
    return NULL;
}
int file_write(char const *name, void const *data, int size)
{
    g_os++; rm(name);
    hfile *f = mk(name, size);
    if(!f) return -8;
    memcpy(f->data, data, size);
    return 0;
}
int file_write_part(char const *name, int offset, void const *data, int size, int total)
{
    g_os++;
    if(size < 0 || offset < 0 || total < offset + size) return -9;
    total = (total + 1) & ~1;
    if(offset == 0) { rm(name); if(!mk(name, total)) return -8; }
    hfile *f = find(name);
    if(!f) return -1;
    if(offset + size > f->size) return -10;
    memcpy(f->data + offset, data, size);
    return 0;
}
int file_read_part(char const *name, int offset, void *buf, int size)
{
    g_os++;
    hfile *f = find(name);
    if(!f) return -1;
    if(offset > f->size) return -11;
    int n = f->size - offset < size ? f->size - offset : size;
    memcpy(buf, f->data + offset, n);
    return n;
}
int file_size(char const *name) { g_os++; hfile *f = find(name); return f ? f->size : -1; }
int file_delete(char const *name) { g_os++; rm(name); return 0; }

/* ---- the link ---- */
static uint8_t const *g_pay;
static uint32_t g_paylen;
static char g_reply[64];
int put_io_read(void *dst, uint32_t size)
{
    if(size > g_paylen) return -1;
    memcpy(dst, g_pay, size);
    return 0;
}
void put_io_reply(char const *text) { snprintf(g_reply, sizeof g_reply, "%s", text); }

static void msg(void (*fn)(uint32_t), void const *p, uint32_t n)
{
    g_pay = p; g_paylen = n; g_reply[0] = 0;
    fn(n);
}

/* The add-in starts (again): PUTLAST.TXT read once, as remote.c does */
static char g_putlast[64];
static void start(void)
{
    hfile *f = find("PUTLAST.TXT");
    snprintf(g_putlast, sizeof g_putlast, "%s", "putstat none");
    if(f) { int n = f->size < 63 ? f->size : 63; memcpy(g_putlast, f->data, n); g_putlast[n] = 0; }
    put_state(g_putlast);
}
/* pute: link closed, saved, exit(3), started again */
static void pute(void) { char t[80]; put_save(t, sizeof t); start(); }

static void be(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

/* putb + putc.. ; 0 when every answer was right */
static int upload(uint8_t const *head, uint32_t hn, uint8_t const *data, uint32_t n)
{
    msg(put_begin, head, hn);
    if(strcmp(g_reply, "ok 0")) return -1;
    for(uint32_t o = 0; o < n; o += 1024) {
        uint32_t k = n - o < 1024 ? n - o : 1024;
        char want[32];
        msg(put_chunk, data + o, k);
        snprintf(want, sizeof want, "ok %u", o + k);
        if(strcmp(g_reply, want)) return -2;
    }
    return 0;
}

static int g_pass, g_total;
static void check(char const *what, int ok, char const *detail)
{
    g_total++; g_pass += !!ok;
    printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", what, detail && *detail ? ": " : "", detail ? detail : "");
}

static uint8_t *slurp(char const *p, uint32_t *n)
{
    FILE *f = fopen(p, "rb");
    if(!f) { perror(p); exit(2); }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc(*n + 1);
    if(fread(d, 1, *n, f) != *n) exit(2);
    fclose(f);
    return d;
}

/* The block boundaries of a packed file: offsets into packed and raw */
typedef struct { uint32_t p, r; } bnd;
static int blocks(uint8_t const *pk, uint32_t pn, bnd *b)
{
    int k = 0; uint32_t p = 0, r = 0;
    while(p < pn) {
        b[k].p = p; b[k].r = r; k++;
        uint32_t c = (pk[p] << 24) | (pk[p+1] << 16) | (pk[p+2] << 8) | pk[p+3];
        uint32_t l = (pk[p+4] << 24) | (pk[p+5] << 16) | (pk[p+6] << 8) | pk[p+7];
        p += 8 + c; r += l;
    }
    b[k].p = p; b[k].r = r;
    return k;
}

static void reset_fs(void)
{
    for(int i = 0; i < 8; i++) { free(g_fs[i].data); g_fs[i].data = NULL; }
    g_room = 1L << 30;
}

/* The installer's way (link.rs put_parts): the last part as big as cap allows,
   the ones before it greedy from the start. Returns the PUTLAST.TXT text after
   it, or a reason. stop_after: leave after that many parts (-1: all). */
static char g_res[128];
static char const *send_parts(char const *name, uint8_t const *pk, uint32_t pn, uint32_t raw_total, uint32_t cap, int stop_after)
{
    static bnd b[4096];
    int nb = blocks(pk, pn, b);
    int first_last = nb;                    /* the last part: blocks first_last..nb-1 */
    while(first_last > 0 && b[nb].p - b[first_last - 1].p <= cap) first_last--;
    uint32_t stage = b[first_last].r;
    int cuts[64], nc = 0, i = 0;
    while(i < first_last) {
        cuts[nc++] = i;
        int j = i;
        while(j < first_last && b[j + 1].p - b[i].p <= cap) j++;
        if(j == i) return "a block bigger than cap";
        i = j;
    }
    cuts[nc++] = first_last;
    cuts[nc] = nb;
    for(int k = 0; k < nc; k++) {
        if(stop_after >= 0 && k == stop_after) return "stopped";
        uint8_t head[28] = {0};
        memcpy(head, name, strlen(name));
        uint32_t p0 = b[cuts[k]].p, p1 = b[cuts[k + 1]].p;
        be(head + 12, p1 - p0); be(head + 16, raw_total); be(head + 20, b[cuts[k]].r); be(head + 24, stage);
        int u = upload(head, 28, pk + p0, p1 - p0);
        if(u) { snprintf(g_res, sizeof g_res, "part %d: %s", k, g_reply); return g_res; }
        pute();
        if(k + 1 < nc) {
            char want[96];
            snprintf(want, sizeof want, "part %s %u %u %u 0", name, b[cuts[k + 1]].r, raw_total, stage);
            if(strcmp(g_putlast, want)) { snprintf(g_res, sizeof g_res, "after part %d: %s", k, g_putlast); return g_res; }
        }
    }
    snprintf(g_res, sizeof g_res, "%s", g_putlast);
    return g_res;
}

static int same(char const *n, uint8_t const *d, uint32_t len)
{
    hfile *f = find(n);
    return f && (uint32_t)f->size >= len && f->size <= (int)len + 1 && !memcmp(f->data, d, len);
}

int main(int argc, char **argv)
{
    if(argc < 3) { fprintf(stderr, "usage: puthost RAW PACKED [RAW2 PACKED2]\n"); return 2; }
    uint32_t rn, pn;
    uint8_t *raw = slurp(argv[1], &rn), *pk = slurp(argv[2], &pn);
    char d[160], want[96];
    static uint8_t old[1000];
    memset(old, 0x5a, sizeof old);
    char const *r;

    /* putv */
    start();
    msg((void (*)(uint32_t))put_version, NULL, 0);
    check("putv answers putv 2 921600", !strcmp(g_reply, "putv 2 921600"), g_reply);

    /* the whole thing in parts of at most 900 KiB packed */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    int os0 = g_os;
    r = send_parts("CGOS.g3a", pk, pn, rn, PUT_CAP, -1);
    snprintf(want, sizeof want, "put CGOS.g3a %u 0", rn);
    snprintf(d, sizeof d, "%u B packed to %u, %s, %d OS calls", rn, pn, r, g_os - os0);
    check("parts of 900 KiB: saved, put .. 0", !strcmp(r, want), d);
    check("parts of 900 KiB: CGOS.g3a byte for byte, PUTPART.BIN gone", same("CGOS.g3a", raw, rn) && !find("PUTPART.BIN") && !find("PUTROOM.BIN"), "");

    /* small parts: several go through PUTPART.BIN */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    r = send_parts("CGOS.g3a", pk, pn, rn, 200u << 10, -1);
    check("parts of 200 KiB: saved byte for byte", !strcmp(r, want) && same("CGOS.g3a", raw, rn) && !find("PUTPART.BIN"), r);

    /* stopped after the first part: the old CGOS.g3a is still there, whole */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    r = send_parts("CGOS.g3a", pk, pn, rn, 200u << 10, 1);
    check("stopped after part 1: old CGOS.g3a untouched", same("CGOS.g3a", old, sizeof old) && find("PUTPART.BIN") && !strncmp(g_putlast, "part CGOS.g3a ", 14), g_putlast);
    /* ... then a part out of turn is refused, and a fresh start works */
    {
        static bnd b[4096];
        int nb = blocks(pk, pn, b);
        uint8_t head[28] = "CGOS.g3a";
        be(head + 12, b[nb].p - b[nb - 1].p); be(head + 16, rn); be(head + 20, b[nb - 1].r); be(head + 24, b[nb - 1].r);
        msg(put_begin, head, 28);
        check("a part that doesn't follow on -> error 6", !strcmp(g_reply, "error 6"), g_reply);
        be(head + 20, 4096);  be(head + 24, 4096 * 3);
        msg(put_begin, head, 28);
        check("a part from somewhere else -> error 6", !strcmp(g_reply, "error 6"), g_reply);
        be(head + 20, 0); be(head + 24, rn);
        msg(put_begin, head, 28);
        check("stage = whole size (no last part) -> error 6", !strcmp(g_reply, "error 6"), g_reply);
    }
    r = send_parts("CGOS.g3a", pk, pn, rn, PUT_CAP, -1);
    check("then all again from the start: saved", !strcmp(r, want) && same("CGOS.g3a", raw, rn) && !find("PUTPART.BIN"), r);

    /* a part that failed to save can't be followed */
    reset_fs(); start();
    file_write("PUTLAST.TXT", "part CGOS.g3a 32768 99999 65536 -5", 35); start();
    {
        uint8_t head[28] = "CGOS.g3a";
        be(head + 12, 100); be(head + 16, 99999); be(head + 20, 32768); be(head + 24, 65536);
        msg(put_begin, head, 28);
        check("after a part that didn't save (rc -5) -> error 6", !strcmp(g_reply, "error 6"), g_reply);
        file_write("PUTLAST.TXT", "part CGOS.g3a 32768 99999 65536 0", 34); start();
        msg(put_begin, head, 28);
        check("after one that did -> ok 0", !strcmp(g_reply, "ok 0"), g_reply);
    }

    /* not enough room for the new file beside the parts: nothing changes */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    {
        static bnd b[4096];
        int nb = blocks(pk, pn, b);
        (void)nb;
        g_room = (long)rn + 300000;            /* room for PUTPART.BIN, not for both */
        r = send_parts("CGOS.g3a", pk, pn, rn, 200u << 10, -1);
        snprintf(want, sizeof want, "put CGOS.g3a %u -204", rn);
        snprintf(d, sizeof d, "%s", r);
        check("no room for the new one -> -204, old CGOS.g3a whole, PUTPART.BIN deleted", !strcmp(r, want) && same("CGOS.g3a", old, sizeof old) && !find("PUTPART.BIN") && !find("PUTROOM.BIN"), d);
        g_room = 1L << 30;
    }

    /* blocks that don't add up to what the header says -> -203, nothing written */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    {
        static bnd b[4096];
        int nb = blocks(pk, pn, b);
        uint8_t head[28] = "CGOS.g3a";
        /* the last block only, claiming to start at stage 0 = a whole file */
        be(head + 12, b[nb].p - b[nb - 1].p); be(head + 16, rn); be(head + 20, 0); be(head + 24, 0);
        int u = upload(head, 28, pk + b[nb - 1].p, b[nb].p - b[nb - 1].p);
        pute();
        snprintf(want, sizeof want, "put CGOS.g3a %u -203", rn);
        check("blocks short of the file size -> -203, old CGOS.g3a whole", u == 0 && !strcmp(g_putlast, want) && same("CGOS.g3a", old, sizeof old), g_putlast);
    }

    /* the old ways, as before cab1 */
    reset_fs(); start();
    {
        static bnd b[4096];
        int nb = blocks(pk, pn, b), k = 0;
        while(k < nb && b[k + 1].p <= 300000) k++;
        uint8_t head[20] = "CGOS.g3a";
        be(head + 12, b[k].p); be(head + 16, b[k].r);
        int u = upload(head, 20, pk, b[k].p);
        pute();
        snprintf(want, sizeof want, "put CGOS.g3a %u 0", b[k].r);
        check("one packed upload (20-byte putb), as before", u == 0 && !strcmp(g_putlast, want) && same("CGOS.g3a", raw, b[k].r), g_putlast);
        uint8_t h16[16] = "NOTE.TXT";
        be(h16 + 12, 5000);
        u = upload(h16, 16, raw, 5000);
        pute();
        check("one raw upload (16-byte putb), as before", u == 0 && !strcmp(g_putlast, "put NOTE.TXT 5000 0") && same("NOTE.TXT", raw, 5000), g_putlast);
        be(head + 12, PUT_CAP + 1);
        msg(put_begin, head, 20);
        check("one upload over 900 KiB packed -> error 5", !strcmp(g_reply, "error 5"), g_reply);
        uint8_t h28[28] = "CGOS.g3a";
        be(h28 + 12, PUT_CAP + 1); be(h28 + 16, rn); be(h28 + 20, 0); be(h28 + 24, 32768);
        msg(put_begin, h28, 28);
        check("a part over 900 KiB packed -> error 5", !strcmp(g_reply, "error 5"), g_reply);
        msg(put_begin, h28, 24);
        check("a putb of another size -> error 1", !strcmp(g_reply, "error 1"), g_reply);
    }
    /* a whole upload after one in parts stopped: PUTPART.BIN cleared away */
    reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
    send_parts("CGOS.g3a", pk, pn, rn, 200u << 10, 1);
    {
        uint8_t head[20] = "CGOS.g3a";
        static bnd b[4096];
        blocks(pk, pn, b);
        be(head + 12, b[1].p); be(head + 16, b[1].r);
        int u = upload(head, 20, pk, b[1].p);
        pute();
        check("a whole upload after parts that stopped: saved, PUTPART.BIN deleted", u == 0 && !strncmp(g_putlast, "put CGOS.g3a 32768 0", 20) && !find("PUTPART.BIN"), g_putlast);
    }

    /* a second file (the real CG100+ build when there is one) */
    if(argc >= 5) {
        uint32_t rn2, pn2;
        uint8_t *raw2 = slurp(argv[3], &rn2), *pk2 = slurp(argv[4], &pn2);
        reset_fs(); file_write("CGOS.g3a", old, sizeof old); start();
        r = send_parts("CGOS.g3a", pk2, pn2, rn2, PUT_CAP, -1);
        snprintf(want, sizeof want, "put CGOS.g3a %u 0", rn2);
        snprintf(d, sizeof d, "%s: %u B packed to %u, %s", argv[3], rn2, pn2, r);
        check("second file in parts: saved byte for byte", !strcmp(r, want) && same("CGOS.g3a", raw2, rn2), d);
    }

    printf("puttest passed %d of %d\n", g_pass, g_total);
    return g_pass == g_total ? 0 : 1;
}
