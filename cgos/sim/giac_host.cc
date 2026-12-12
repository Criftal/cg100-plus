// GIAC1: giac_cg.h (khicas-cg100's giaccore) on the host for the simulator, with the system's giac
// (Ubuntu's libgiac-dev) in place of the calculator's KhiCAS giac. build.sh SIM_GIAC=<giaccore dir>
// links it into build/sim-giac (tests/giac1test.py). GPL-3.0-or-later, like giac.
//   SIM_GIAC_FAKE=<text>: every answer is that text (tests: CG100+'s checks must turn a wrong one away)
#include <giac/config.h>
#include <giac/giac.h>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "giac_cg.h"
}
using namespace giac;

static context *ctx;
static unsigned lim_ms;

extern "C" int giac_cg_init(void)
{
    if (!ctx)
        ctx = new context;
    return 1;
}
extern "C" void giac_cg_limit_ms(unsigned ms) { lim_ms = ms; }
extern "C" void giac_cg_digits(int n) { giac_cg_init(); decimal_digits(n, ctx); }

extern "C" int giac_cg_eval(char const *in, char *out, int size, unsigned flags)
{
    if (size > 0)
        out[0] = 0;
    giac_cg_init();
    if (getenv("SIM_GIACLOG"))
        fprintf(stderr, "GIAC %s\n", in);
    if (char const *fake = getenv("SIM_GIAC_FAKE")) {
        if ((int)strlen(fake) >= size)
            return GIAC_CG_LONG;
        strcpy(out, fake);
        return GIAC_CG_OK;
    }
    angle_radian(!(flags & GIAC_CG_DEGREES), ctx);
    int code = GIAC_CG_OK;
    std::string s;
    try {
        gen g(in, ctx);
        if (first_error_line(ctx) > 0 || (g.type == _STRNG && g.subtype == -1))
            return GIAC_CG_SYNTAX;
        gen r = eval(g, 1, ctx);
        if (flags & GIAC_CG_DECIMAL)
            r = evalf(r, 1, ctx);
        if (is_undef(r) || (r.type == _STRNG && r.subtype == -1))
            code = GIAC_CG_MATH;
        s = r.type == _STRNG ? *r._STRNGptr : r.print(ctx);
    } catch (std::runtime_error &e) {
        s = e.what();
        code = GIAC_CG_MATH;
    }
    if (getenv("SIM_GIACLOG"))
        fprintf(stderr, "GIAC= %d %s\n", code, s.c_str());
    if ((int)s.size() >= size)
        return code == GIAC_CG_OK ? GIAC_CG_LONG : code;
    strcpy(out, s.c_str());
    return code;
}
