/* The compressed data, read from the file in 32 KB chunks into two buffers:
   the decoder works through one while the next chunk is loaded into the
   other at a quiet moment (ba_stream_prefetch, after a frame is shown). */
#ifndef BA_STREAM_H
#define BA_STREAM_H

#include "codec.h"

#define BA_CHUNK (32 << 10)

/* Reads size bytes at offset; returns the number read, or < 0. */
typedef int ba_read_t(uint32_t offset, void *buf, int size);

typedef struct {
    ba_source_t src;          /* must stay first */
    ba_read_t *read;
    uint32_t size;            /* bytes of the file that are used */
    uint8_t *buf[2];          /* BA_CHUNK bytes each */
    int chunk[2];             /* which chunk each holds, -1 = none */
    int len[2];
    int cur;                  /* the chunk the decoder is in */
    int bad;                  /* a chunk that could not be read, -1 = none */
    int stalls;               /* times the decoder had to wait for a read */
} ba_stream_t;

void ba_stream_init(ba_stream_t *s, ba_read_t *read, uint32_t size,
    uint8_t *buf0, uint8_t *buf1);
/* Moves to a file offset; reads if that chunk is not loaded. On failure
   src.failed is set. */
void ba_stream_seek(ba_stream_t *s, uint32_t offset);
/* Loads the chunk after the current one, if it is not already there. A chunk
   that fails here is only tried again when the decoder needs it. */
void ba_stream_prefetch(ba_stream_t *s);

#endif
