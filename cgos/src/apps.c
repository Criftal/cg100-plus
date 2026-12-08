/* The app table and the stubs for apps that are not built yet. */
#include "apps.h"
#include "osfont.h"

bool os_extras = true;
char const cg_app_name[] = "CG100+";        /* EZ3: lib's Exam Mode line: "CG100+ doesn't run in Exam Mode" */

char const *const app_names[APP_COUNT] = {
    "Calculate", "Equation", "Distribution", "Statistics", "Graph&Table",
    "Num Ineq", "Recursion", "Conic Graphs", "3D Graph", "Dyna Graph",
    "Spreadsheet", "Database", "Python", "Base-N", "Financial", "Geometry",
    "Prob Sim", "Memory", "System", "Exam Mode", "E-CON5",
};

os_next_t app_placeholder(int app)
{
    key_wait_release();
    os_clear();
    drect(FR_X, FR_Y, FR_X + FR_W - 1, FR_Y + 22, OS_BLACK);
    os_text(FR_X + 4, FR_Y + 3, OSF_MENU, OS_WHITE, app_names[app]);
    os_text(FR_X + 8, FR_Y + 34, OSF_MENU, OS_BLACK, "Not built yet. HOME or BACK returns.");
    dupdate();
    while(1) {
        int k = key_wait();
        if(k == K_HOME || k == K_BACK)
            return GO_HOME;
    }
}

#define STUB(fn, index) __attribute__((weak)) os_next_t fn(void) { return app_placeholder(index); }
STUB(numineq_run, 5)
STUB(conic_run, 7)
STUB(g3d_run, 8)
STUB(dyna_run, 9)
STUB(sheet_run, 10)
STUB(db_run, 11)
STUB(python_run, 12)
STUB(basen_run, 13)
STUB(fin_run, 14)
STUB(geom_run, 15)
STUB(probsim_run, 16)
STUB(memory_run, 17)
STUB(exam_run, 19)
STUB(econ_run, 20)

app_t const apps[APP_COUNT] = {
    {"calc", calc_run}, {"equation", eq_run}, {"dist", dist_run}, {"stat", stat_run}, {"gt", gt_run},
    {"numineq", numineq_run}, {"recur", recur_run}, {"conic", conic_run}, {"g3d", g3d_run}, {"dyna", dyna_run},
    {"sheet", sheet_run}, {"db", db_run}, {"python", python_run}, {"basen", basen_run}, {"fin", fin_run},
    {"geom", geom_run}, {"probsim", probsim_run}, {"memory", memory_run}, {"sys", sys_run},
    {"exam", exam_run}, {"econ", econ_run},
};
