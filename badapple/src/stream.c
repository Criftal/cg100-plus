/* Double-buffered chunk reader: see stream.h. */
#include "stream.h"

#include <string.h>

static uint8_t const g_zeros[64];

static void fail(ba_stream_t *s)
{
    /* The decoder cannot stop in the middle of a frame: feed it zeros and
       let the player look at the flag afterwards. */
    s->src.failed = true;
    s->src.p = g_zeros;
    s->src.end = g_zeros + sizeof g_zeros;
}

static int chunk_count(ba_stream_t const *s)
{
    return (int)((s->size + BA_CHUNK - 1) / BA_CHUNK);
}

static int slot_of(ba_stream_t const *s, int chunk)
{
    return (s->chunk[0] == chunk) ? 0 : (s->chunk[1] == chunk) ? 1 : -1;
}

/* Loads a chunk into the buffer that does not hold the current one. */
static int load(ba_stream_t *s, int chunk)
{
    int slot = (slot_of(s, s->cur) == 0) ? 1 : 0;
    uint32_t offset = (uint32_t)chunk * BA_CHUNK;
    int n = (s->size - offset < BA_CHUNK) ? (int)(s->size - offset) : BA_CHUNK;

    s->chunk[slot] = -1;
    for(int tries = 0; tries < 2; tries++) {
        if(s->read(offset, s->buf[slot], n) == n) {
            s->chunk[slot] = chunk;
            s->len[slot] = n;
            s->bad = -1;
            return slot;
        }
    }
    s->bad = chunk;
    return -1;
}

static void point(ba_stream_t *s, int chunk, int at)
{
    int slot = slot_of(s, chunk);
    if(slot < 0)
        slot = load(s, chunk);
    if(slot < 0 || at >= s->len[slot]) {
        fail(s);
        return;
    }
    s->cur = chunk;
    s->src.p = s->buf[slot] + at;
    s->src.end = s->buf[slot] + s->len[slot];
}

static void more(ba_source_t *src)
{
    ba_stream_t *s = (ba_stream_t *)src;
    int next = s->cur + 1;
    if(s->src.failed || next >= chunk_count(s)) {
        fail(s);
        return;
    }
    if(slot_of(s, next) < 0)
        s->stalls++;
    point(s, next, 0);
}

void ba_stream_init(ba_stream_t *s, ba_read_t *read, uint32_t size,
    uint8_t *buf0, uint8_t *buf1)
{
    memset(s, 0, sizeof *s);
    s->src.more = more;
    s->read = read;
    s->size = size;
    s->buf[0] = buf0;
    s->buf[1] = buf1;
    s->chunk[0] = s->chunk[1] = -1;
    s->cur = -1;
    s->bad = -1;
}

void ba_stream_seek(ba_stream_t *s, uint32_t offset)
{
    s->src.failed = false;
    if(offset >= s->size) {
        fail(s);
        return;
    }
    point(s, (int)(offset / BA_CHUNK), (int)(offset % BA_CHUNK));
}

void ba_stream_prefetch(ba_stream_t *s)
{
    int next = s->cur + 1;
    if(!s->src.failed && next < chunk_count(s) && next != s->bad
        && slot_of(s, next) < 0)
        load(s, next);
}
