/* Host harness for the Free Body engine (src/x_freebody.c): reads problems
   from stdin, prints the Working lines and the answers of each.
     cd cgos && gcc -O1 -g -fsanitize=address,undefined -DFB_HOST -Isrc \
         tests/fbtest.c src/x_freebody.c src/cas*.c -lm -o /tmp/fbtest
   (tests/fbtest.py does that, runs it and checks the answers with SymPy.)
   A problem:
     # name
     P name xy x y | P name on base to dist | P name polar base dist angle
     F dir|toward|perp|comp|couple|out at to body flags mag ang fr mu     (- = empty; to: a point, or 0-3 for dir)
     E H|V|ALONG|PERP|MOM|FRIC|TYPED|TOTAL|MSUM|COND|SLIDE|SHOW|MOMX|MOMY ref body text   (ref: a point, or a force's number)
     U letters to solve for (theta, mu)        G 0 (g stays a letter)
     S                                         (solve and print) */
#include "x_freebody.h"
#include "cas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int point(char const *s)
{
    for(int i = 0; i < fb.np; i++) if(fb.p[i].name == s[0]) return i;
    return s[0] >= '0' && s[0] <= '9' ? atoi(s) : 255;
}
static void txt(char *to, char const *from, int size)
{
    snprintf(to, size, "%s", strcmp(from, "-") ? from : "");
}
static int which(char const *s, char const *names)
{
    int n = 0;
    size_t len = strlen(s);
    for(char const *p = names; *p; n++) {
        char const *e = strchr(p, ' ');
        size_t l = e ? (size_t)(e - p) : strlen(p);
        if(l == len && !strncmp(p, s, l)) return n;
        p += l + (e != NULL);
    }
    return 0;
}
/* Casio codes as UTF-8 */
static void put(char const *s)
{
    static struct { char const *c, *u; } const map[] = {
        { "\xa9", "×" }, { "\x9c", "°" }, { "\x86", "√" }, { "\xe5\xc2", "²" },
        { "\xe6\x4b", "μ" }, { "\xe6\x47", "θ" }, { "\xe6\x91", "→" }, { "\xe6\x92", "↑" },
        { "\x12", "≥" }, { "\x10", "≤" }, { "\xe6\x4f", "π" }, { "\x90", "x" } };
    while(*s) {
        unsigned k;
        for(k = 0; k < sizeof map / sizeof *map; k++)
            if(!strncmp(s, map[k].c, strlen(map[k].c))) { fputs(map[k].u, stdout); s += strlen(map[k].c); break; }
        if(k == sizeof map / sizeof *map) putchar(*s++);
    }
}

int main(void)
{
    char line[400], a[10][80];
    while(fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        if(line[0] == '#') {
            memset(&fb, 0, sizeof fb);
            fb.g98 = true;
            printf("%s\n", line);
            continue;
        }
        for(int i = 0; i < 10; i++) a[i][0] = 0;
        int n = sscanf(line, "%79s %79s %79s %79s %79s %79s %79s %79s %79s %79s", a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]);
        if(n < 1) continue;
        if(a[0][0] == 'P') {
            fb_point_t *p = &fb.p[fb.np];
            p->name = a[1][0];
            p->kind = (uint8_t)which(a[2], "xy on polar");
            if(p->kind == FB_PT_XY) { txt(p->x, a[3], FB_TXT); txt(p->y, a[4], FB_TXT); }
            else if(p->kind == FB_PT_ON) { p->base = (uint8_t)point(a[3]); p->to = (uint8_t)point(a[4]); txt(p->x, a[5], FB_TXT); }
            else { p->base = (uint8_t)point(a[3]); txt(p->x, a[4], FB_TXT); txt(p->y, a[5], FB_TXT); }
            fb.np++;
        }
        else if(a[0][0] == 'F') {
            fb_force_t *f = &fb.f[fb.nf++];
            f->kind = (uint8_t)which(a[1], "dir toward perp comp couple out");
            f->at = (uint8_t)point(a[2]);
            f->to = (uint8_t)point(a[3]);
            f->body = (uint8_t)atoi(a[4]);
            f->flags = (uint8_t)atoi(a[5]);
            txt(f->mag, a[6], FB_TXT); txt(f->ang, a[7], FB_TXT); txt(f->fr, a[8], 4); txt(f->mu, a[9], FB_TXT);
        }
        else if(a[0][0] == 'E') {
            fb_eq_t *e = &fb.e[fb.ne++];
            e->kind = (uint8_t)which(a[1], "H V ALONG PERP MOM FRIC TYPED TOTAL MSUM COND SLIDE SHOW MOMX MOMY");
            e->ref = (uint8_t)point(a[2]);
            e->body = (uint8_t)atoi(a[3]);
            txt(e->txt, a[4], sizeof e->txt);
        }
        else if(a[0][0] == 'U') {
            for(int i = 1; i < n && fb.nunk < FB_MAXU; i++)
                fb.unk[fb.nunk++] = (uint8_t)(!strcmp(a[i], "theta") ? S_THETA : !strcmp(a[i], "mu") ? FB_MU : a[i][0] - 'A');
        }
        else if(a[0][0] == 'G') fb.g98 = atoi(a[1]);
        else if(a[0][0] == 'S') {
            int rc = fb_solve();
            printf("rc %d\n", rc);
            for(int i = 0; i < fb_nrow; i++) {
                char t[400] = "";
                if(fb_row[i].e) cas_text(fb_row[i].e, t, sizeof t);
                printf("%c ", i < fb_nwork ? 'W' : 'R');
                put(fb_row[i].t);
                if(fb_row[i].e) { char s[300]; fb_text(fb_row[i].e, s, sizeof s); put(s); }
                put(fb_row[i].tail);
                printf(" | %s\n", t);
            }
        }
    }
    return 0;
}
