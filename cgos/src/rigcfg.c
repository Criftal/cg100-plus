/* RIG1: what the TR's rig (cgos/tools/rig.py) sets over the cable before it
   replays a test's keys on the real calculator, so the screens can match the
   simulator's: the "+" extras (the suites run with SIM_VANILLA) and the angle
   unit (SIM_RAD / SIM_DEG). lib/remote.c's "cfg" message brings the text,
   e.g. "extras=0 angle=1"; an empty one only asks. The answer is the values
   now: "cfg extras=1 angle=0". Nothing is saved: the rig ends a replay with
   a restart, which reads the settings back from storage. */
#include "os.h"
#include "settings.h"
#include "eval.h"
#include <stdio.h>
#include <string.h>

char const cg_app_id[] = "CG100+";

int cg_remote_cfg(char const *in, char *out, int max)
{
    for(char const *p = in; p && *p; ) {
        while(*p == ' ') p++;
        if(!strncmp(p, "extras=", 7) && (p[7] == '0' || p[7] == '1'))
        {
            os_extras = p[7] == '1';
            settings_power_apply();             /* CLK1: extras off is the plain OS: Normal */
        }
        else if(!strncmp(p, "angle=", 6) && p[6] >= '0' && p[6] <= '2') {
            int a = p[6] - '0';                 /* Settings' order: Degree, Radian, Gradian */
            set_v[SI_ANGLE] = a;
            ev_angle = a == 0 ? ANGLE_DEG : a == 1 ? ANGLE_RAD : ANGLE_GRA;
        }
        p = strchr(p, ' ');
    }
    int a = ev_angle == ANGLE_DEG ? 0 : ev_angle == ANGLE_RAD ? 1 : 2;
    return snprintf(out, max, "cfg extras=%d angle=%d", os_extras ? 1 : 0, a);
}
