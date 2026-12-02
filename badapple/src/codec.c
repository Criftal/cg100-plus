/* BADAPPLE.BIN decoder: see codec.h for the format. */
#include "codec.h"

#include <string.h>

#define TOP (1u << 24)

static uint16_t be16(uint8_t const *p)
{
    return (uint16_t)((p[0] << 8) | p[1]);
}

static uint32_t be32(uint8_t const *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

uint32_t ba_group_offset(uint8_t const *head, int g)
{
    return be32(head + BA_FIXED_HEAD + 4 * g);
}

bool ba_parse_header(uint8_t const *head, int len, ba_info_t *info)
{
    if(len < BA_FIXED_HEAD + 8 || memcmp(head, "BADA", 4) || be16(head + 4) != 1)
        return false;
    info->width = be16(head + 6);
    info->height = be16(head + 8);
    info->fps = be16(head + 10);
    info->gop = be16(head + 12);
    info->groups = be16(head + 14);
    info->frames = be32(head + 16);
    info->file_size = be32(head + 20);
    if(info->width != BA_W || info->height != BA_H || info->fps < 1 || info->fps > 60
        || info->gop < 1 || info->groups < 1 || info->groups > BA_MAX_GROUPS
        || info->frames < 1 || info->frames > (uint32_t)info->gop * info->groups
        || info->frames <= (uint32_t)info->gop * (info->groups - 1))
        return false;
    int head_size = BA_FIXED_HEAD + 4 * (info->groups + 1);
    if(len < head_size)
        return false;
    uint32_t prev = head_size;
    for(int g = 0; g <= info->groups; g++) {
        uint32_t off = ba_group_offset(head, g);
        if(off < prev || off > info->file_size)
            return false;
        prev = off;
    }
    return true;
}

static inline uint32_t next_byte(ba_source_t *s)
{
    if(__builtin_expect(s->p == s->end, 0))
        s->more(s);
    return *s->p++;
}

void ba_start_group(ba_decoder_t *d, uint8_t const *head, ba_source_t *src)
{
    for(int i = 0; i < BA_CONTEXTS; i++)
        d->prob[i] = be16(head + 24 + 2 * i);
    d->row_prob[0] = d->row_prob[1] = 0x8000;
    d->row_last = 0;
    memset(d->plane, 0, sizeof d->plane);
    d->cur = 0;
    d->src = src;
    d->range = 0xffffffffu;
    d->code = 0;
    /* The first byte is the encoder's carry byte, always 0 */
    for(int i = 0; i < 5; i++)
        d->code = (d->code << 8) | next_byte(src);
}

/* One binary decision with probability *prob (of a 1, in 1/65536). The range
   coder state is in locals of the caller. */
#define DECODE(bit, prob_ptr, shift) do {                             \
        uint32_t p_ = *(prob_ptr);                                    \
        uint32_t bound_ = (range >> 16) * p_;                         \
        if(code < bound_) {                                           \
            range = bound_;                                           \
            *(prob_ptr) = (uint16_t)(p_ + ((65536 - p_) >> (shift))); \
            (bit) = 1;                                                \
        }                                                             \
        else {                                                        \
            code -= bound_;                                           \
            range -= bound_;                                          \
            *(prob_ptr) = (uint16_t)(p_ - (p_ >> (shift)));           \
            (bit) = 0;                                                \
        }                                                             \
        while(__builtin_expect(range < TOP, 0)) {                     \
            range <<= 8;                                              \
            code = (code << 8) | next_byte(src);                      \
        }                                                             \
    } while(0)

void ba_decode_frame(ba_decoder_t *d)
{
    ba_source_t *src = d->src;
    uint32_t range = d->range, code = d->code;
    uint16_t *prob = d->prob;

    uint8_t const *prev = d->plane[d->cur];
    d->cur ^= 1;
    uint8_t *out = d->plane[d->cur];

    for(int y = 0; y < BA_H; y++) {
        int at = (y + BA_PAD) * BA_STRIDE + BA_PAD;
        uint8_t *row = out + at;
        uint8_t const *above = row - BA_STRIDE;
        uint8_t const *above2 = row - 2 * BA_STRIDE;
        uint8_t const *p0 = prev + at;
        uint8_t const *pdown = p0 + BA_STRIDE;
        uint8_t const *pup = p0 - BA_STRIDE;

        int same;
        DECODE(same, &d->row_prob[d->row_last], BA_ROW_SHIFT);
        d->row_last = same;
        if(same) {
            memcpy(row, p0, BA_W);
            continue;
        }

        /* Shift registers holding the neighbours left of and at x */
        uint32_t a = (above[0] << 1) | above[1];   /* x-1 (black), x, x+1 */
        uint32_t w = 0;                            /* x-1, x-2 */
        uint32_t c = p0[0];                        /* x-1 (black), x */
        for(int x = 0; x < BA_W; x++) {
            a = ((a << 1) | above[x + 2]) & 15;
            c = ((c << 1) | p0[x + 1]) & 7;
            uint32_t ctx = a | (w << 4) | (c << 6) | ((uint32_t)above2[x] << 9)
                | ((uint32_t)pdown[x] << 10) | ((uint32_t)pup[x] << 11);
            uint32_t bit;
            DECODE(bit, &prob[ctx], BA_SHIFT);
            row[x] = (uint8_t)bit;
            w = ((w << 1) | bit) & 3;
        }
    }

    d->range = range;
    d->code = code;
}
