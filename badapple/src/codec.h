/* BADAPPLE.BIN decoder. Portable C: the add-in and the host test
   (tools/hostdec.c) compile this same source.

   File (all numbers big-endian):
     0   "BADA"
     4   u16 version (1)       6   u16 width        8   u16 height
     10  u16 fps              12   u16 frames per group (GOP)
     14  u16 groups           16   u32 frames       20  u32 file size
     24  u16 probs[4096]      initial pixel probabilities
     24+8192   u32 offset[groups + 1]   file offset of each group; the last
                                        entry is the end of the data
     then the groups.

   Each group is one range-coded stream (the LZMA binary coder) that depends
   on nothing before it: the previous frame starts all black and the
   probabilities start from probs[], so playback can start at any group.

   Each frame, each row, top to bottom: one bit "same as this row in the
   previous frame"; if it is 0, every pixel of the row, left to right. A
   pixel's probability comes from a context of 12 neighbours, adapting by
   1/32 per bit:

       bits 0-3   this frame, row above:   x+2  x+1  x    x-1
       bits 4-5   this frame, this row:    x-1  x-2
       bits 6-8   previous frame, row y:   x+1  x    x-1
       bit  9     this frame, two rows up: x
       bit  10    previous frame, row y+1: x
       bit  11    previous frame, row y-1: x
*/
#ifndef BA_CODEC_H
#define BA_CODEC_H

#include <stdbool.h>
#include <stdint.h>

#define BA_W 148
#define BA_H 111
#define BA_PAD 2
#define BA_STRIDE (BA_W + 2 * BA_PAD)
/* One frame, one byte per pixel (0 black, 1 white), with a black border of
   BA_PAD pixels so the context never needs bounds checks. */
#define BA_PLANE (BA_STRIDE * (BA_H + 2 * BA_PAD))

#define BA_CONTEXTS 4096
#define BA_SHIFT 5
#define BA_ROW_SHIFT 4

#define BA_FIXED_HEAD (24 + 2 * BA_CONTEXTS)
#define BA_MAX_GROUPS 128
#define BA_MAX_HEAD (BA_FIXED_HEAD + 4 * (BA_MAX_GROUPS + 1))

/* Where the compressed bytes come from. When p reaches end, more() must set
   p/end to the next bytes of the file; if there are none (end of file or a
   read error) it points them at zeros and sets failed. */
typedef struct ba_source {
    uint8_t const *p, *end;
    void (*more)(struct ba_source *s);
    bool failed;
} ba_source_t;

typedef struct {
    int width, height, fps, gop, groups;
    uint32_t frames, file_size;
} ba_info_t;

typedef struct {
    uint16_t prob[BA_CONTEXTS];
    uint16_t row_prob[2];
    int row_last;
    uint32_t range, code;
    ba_source_t *src;
    int cur;                   /* index of the newest decoded plane */
    uint8_t plane[2][BA_PLANE];
} ba_decoder_t;

/* Checks the header (the first BA_MAX_HEAD bytes of the file, or the whole
   file if shorter: len says how many are there). */
bool ba_parse_header(uint8_t const *head, int len, ba_info_t *info);
/* File offset of group g (0..groups; groups = end of the data). */
uint32_t ba_group_offset(uint8_t const *head, int g);
/* Starts a group: src must be positioned at ba_group_offset(head, g). */
void ba_start_group(ba_decoder_t *d, uint8_t const *head, ba_source_t *src);
/* Decodes the next frame of the group. */
void ba_decode_frame(ba_decoder_t *d);
/* First pixel of row y of the newest frame (BA_W bytes of 0/1). */
static inline uint8_t const *ba_row(ba_decoder_t const *d, int y)
{
    return d->plane[d->cur] + (y + BA_PAD) * BA_STRIDE + BA_PAD;
}

#endif
