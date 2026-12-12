/* SET2: the Advanced tube's flag and the list of what it adds (advanced.h) */
#include "advanced.h"
#include "settings.h"
#include "os.h"
#include <string.h>
#ifdef M2_HOST
#include <stdlib.h>
#endif

bool cg_advanced(void)
{
    return os_extras && set_v[SI_LEVEL] == 1;
}

/* ADVANCED ENTRIES: each thing the Advanced tube adds goes here, one line, in the order the
   Level setting should name them. The code that adds it asks cg_advanced(). Empty today. */
static adv_entry_t const adv_entries[] = {
#if defined(CG_GIAC) && CG_GIAC
    { "giac commands" },        /* GIAC1: Catalog > Algebra > giac Command, giac(...) in Calculate (cas_cmd.c) */
#endif
    { NULL },       /* (the end; keeps the array from being empty) */
};

#ifdef M2_HOST
/* tests/set2test.py: SIM_ADVTEST=1 lists one entry, to see the Level setting's line */
static adv_entry_t const adv_test[] = { { "Test entry" }, { NULL } };
static adv_entry_t const *list(void) { return getenv("SIM_ADVTEST") ? adv_test : adv_entries; }
#else
static adv_entry_t const *list(void) { return adv_entries; }
#endif

int adv_count(void)
{
    int n = 0;
    while(list()[n].name) n++;
    return n;
}

adv_entry_t const *adv_entry(int i)
{
    return i >= 0 && i < adv_count() ? &list()[i] : NULL;
}

char const *adv_summary(void)
{
    static char line[80];
    int n = adv_count();
    if(!n) return NULL;
    strcpy(line, "Advanced adds: ");
    for(int i = 0; i < n; i++) {
        char const *s = list()[i].name;
        if(strlen(line) + strlen(s) + 3 >= sizeof line) break;
        if(i) strcat(line, ", ");
        strcat(line, s);
    }
    return line;
}
