/* EXAMLOCK: lib/exam.c on the PC. examharness LOGFILE [VERSION]
   LOGFILE: the 0x800 x 64-byte Exam Mode log (tests/examtest.py writes it).
   Prints "state off|on|unknown allowed 0|1". */
#include <stdio.h>
#include <stdlib.h>
#include "../../lib/exam.c"

int main(int argc, char **argv)
{
    static uint8_t log[CG_EXAM_SLOTS * CG_EXAM_SLOT];
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if(!f || fread(log, 1, sizeof log, f) != sizeof log) { fprintf(stderr, "bad log file\n"); return 2; }
    fclose(f);
    char const *v = argc > 2 ? argv[2] : "02.20.0000";
    static char const *names[] = { "off", "on", "unknown" };
    printf("state %s allowed %d\n", names[cg_exam_state(log)], cg_exam_allowed(v, log));
    return 0;
}
