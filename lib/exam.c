/* cg: CASIO's Exam Mode (EXAMLOCK). See exam.h.

   The OS keeps the state in a record log in flash: 0x800 slots of 64 bytes at
   0xA0B20000, filled from the start; an all-0xFF slot is free. A record counts once
   its first u16 is 0x0FFF (the OS writes that last). The newest such record before
   the first free slot is the state, u16 at +2: 0x95FF = in Exam Mode (every kind:
   IB, UK, NL, Texas, Portugal), 0x9505 = left it, 0x0000 = a kind chosen on a log
   with no record yet. OS 02.00 and 02.20 read it this way themselves (IsExamMode at
   0x802A3F40 / 0x80308A8C, the same code in both); cu-loader's tests run that OS
   code and compare. */
#include "exam.h"
#include <string.h>

static unsigned rd16(uint8_t const *p)
{
    return (unsigned)p[0] << 8 | p[1];
}

int cg_exam_state(uint8_t const *log)
{
    int first = -1;
    for(int i = 0; i < CG_EXAM_SLOTS && first < 0; i++) {
        uint8_t const *s = log + i * CG_EXAM_SLOT;
        int k = 0;
        while(k < CG_EXAM_SLOT && s[k] == 0xff)
            k++;
        if(k == CG_EXAM_SLOT)
            first = i;
    }
    if(first < 0)
        return CG_EXAM_UNKNOWN;         /* no free slot: the OS never leaves it so */
    for(int i = first - 1; i >= 0; i--) {
        uint8_t const *s = log + i * CG_EXAM_SLOT;
        if(rd16(s) != 0x0fff)
            continue;                   /* never finished: the OS skips it too */
        unsigned st = rd16(s + 2);
        if(st == 0x9505 || st == 0x0000)
            return CG_EXAM_OFF;
        return st == 0x95ff ? CG_EXAM_ON : CG_EXAM_UNKNOWN;
    }
    return CG_EXAM_OFF;                 /* no record: never been in Exam Mode */
}

bool cg_exam_allowed(char const *version, uint8_t const *log)
{
    if(memcmp(version, "02.20.0000", 10) && memcmp(version, "02.00.0000", 10))
        return false;                   /* log not proved on this OS */
    return cg_exam_state(log) == CG_EXAM_OFF;
}
