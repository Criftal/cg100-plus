/* CG100+ Help (UX2): one scrolling page that says, in short plain lines, what
   CG100+ adds to each app and how to type each of its commands. The command
   list is read from the Catalog's help table (tools/mkcatalog.py HELP), so a
   new command shows here without a line of its own.

   Reached from Calculate: TOOLS > CG100+ Help, or SHIFT TOOLS.
   Keys: UP / DOWN a row, PGUP / PGDOWN a page, LEFT / RIGHT the part before /
   after, BACK, AC, EXE or OK close. */
#include "os.h"
#include "osfont.h"
#include "catalog.h"
#include "help.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

extern bopti_image_t img_calc_status;

enum { H_BODY, H_HEAD, H_MORE };            /* H_MORE: the rest of a wrapped line (indented) */
typedef struct { char t[64]; uint8_t style; } hline_t;
static hline_t *rows;
static int nrows, cap;

#define TOP    27
#define PITCH  19
#define LEFT_X 4
#define INDENT 14
#define MAXW   (FR_W - 12)

static void push(char const *t, int style)
{
    if(nrows == cap) {
        int c = cap ? 2 * cap : 128;
        hline_t *p = realloc(rows, c * sizeof *p);
        if(!p) return;
        rows = p;
        cap = c;
    }
    snprintf(rows[nrows].t, sizeof rows[nrows].t, "%s", t);
    rows[nrows++].style = (uint8_t)style;
}

/* a line of words, cut where the screen ends; the rest goes on indented rows */
static void add(char const *s, int style)
{
    char buf[64] = "";
    int n = 0, first = 1;
    while(*s) {
        int w = 0;
        while(s[w] && s[w] != ' ') w++;
        char try_[64];
        if(n + w + 1 >= (int)sizeof try_) w = sizeof try_ - n - 2;
        memcpy(try_, buf, n);
        if(n) try_[n] = ' ';
        memcpy(try_ + n + (n ? 1 : 0), s, w);
        try_[n + (n ? 1 : 0) + w] = 0;
        int room = MAXW - (style == H_HEAD ? 0 : INDENT) - (first ? 0 : INDENT);
        if(n && os_text_width(OSF_MENU, try_) > room) {
            push(buf, first ? style : H_MORE);
            first = 0;
            n = 0;
            buf[0] = 0;
            continue;
        }
        memcpy(buf, try_, sizeof buf);
        n = (int)strlen(buf);
        s += w;
        while(*s == ' ') s++;
    }
    if(n) push(buf, first ? style : H_MORE);
}

/* The page. A line starting with '#' is a part's heading. */
static char const *const help_page[] = {
    "#CG100+ Help",
    "UP and DOWN scroll. LEFT and RIGHT jump to the next part. BACK closes.",
    "Everything here is extra: Casio's own keys and menus work as they always do.",
    "#Calculate: typing",
    "6 then the fraction key gives 6 over an empty box, as on Casio.",
    "= is SHIFT then the ( key. Letters are ALPHA then a key.",
    "A point or a list is typed in brackets: (3,4).",
    "#Calculate: solving",
    "Type an equation and press EXE: x^2-5x+6=0 gives {2,3}.",
    "It solves for x, or for the one letter in it.",
    "More control: solve( , trigsolve( and simult( in the Catalog.",
    "#Calculate: old lines",
    "UP highlights an old line. LEFT or RIGHT puts the cursor in it.",
    "Change it, press EXE: that line and every line under it are worked out again.",
    "BACK undoes the change.",
    "UP to an answer, then OK: the answer is copied into the new line.",
    "AC on an empty line asks before it clears the history.",
    "#Calculate: commands",
    "CATALOG > Algebra and CATALOG > Calculus hold CG100+'s commands.",
    "SHIFT CATALOG searches them all: type part of a name or a word like area.",
    "Inside a command's brackets a bar above the tabs says what to type next.",
    "Under an answer with a method, a grey row says TOOLS: Working. FORMAT turns it exact or decimal.",
    "A wrong argument gives Argument ERROR with what was expected.",
    "#Calculate: settings",
    "SETTINGS > Unlimited Integers: whole numbers of any length (2^200).",
    "SETTINGS > Exact ln and e: answers like ln(2) and e^2 stay exact.",
    "SETTINGS > Error Reasons: a line under Math ERROR that says why.",
    "#Graph&Table",
    "Graph tab, TOOLS > Graph Solve: Root, Maximum, Minimum, Intersection, x-Cal and y-Cal show the exact value in blue above Casio's decimals.",
    "Graph tab, TOOLS > Explore: a clear view. OK steps through the roots, turning points and crossings with exact labels. + and - zoom. FORMAT shows the Working.",
    "@EQ",
    "#Equation",
    "TOOLS > Formula Solver: Mechanics, Normal Distribution and Pure forms. Fill in what you know, Execute finds the rest.",
    "Type a letter in a field to get a formula instead of a number.",
    "Mechanics > Free Body: forces on a slope or a pulley, with the diagram and the Working.",
    "#Statistics and Distribution",
    "A test's result ends with H0, H1 and the conclusion in words.",
    "Distribution > Normal > TOOLS: find x, P, mu or sigma.",
    "#The commands",
    "Each is typed as shown. What comes after \"if you like\" can be left out.",
    "@CMD",
    NULL
};

/* body text: one row group per sentence, without its full stop (the menu font's is a wide cell) */
static void body(char const *s)
{
    char part[200];
    while(*s) {
        int n = 0;
        while(s[n] && !(s[n] == '.' && (s[n + 1] == ' ' || !s[n + 1])) && n < (int)sizeof part - 1) n++;
        memcpy(part, s, n);
        part[n] = 0;
        if(n) add(part, H_BODY);
        s += n;
        if(*s == '.') s++;
        while(*s == ' ') s++;
    }
}

static void build(void)
{
    nrows = 0;
    for(int i = 0; help_page[i]; i++) {
        char const *s = help_page[i];
        if(!strcmp(s, "@EQ")) {
            if(help_gt_equations)
                body("Function tab, header, Setup > Type > Equation: type any equation in x and Y, like x^2+Y^2=9 or cos(x)=sin(x), and it is drawn. TOOLS > Solve gives its exact solutions.");
            continue;
        }
        if(!strcmp(s, "@CMD")) {
            char sig[80], line[160];
            char const *name;
            for(int k = 0; cat_help_command(k, sig, sizeof sig, &name); k++) {
                snprintf(line, sizeof line, "%s%s%s", sig, name ? "  " : "", name ? name : "");
                add(line, H_BODY);
            }
            continue;
        }
        if(*s == '#') { add(s + 1, H_HEAD); continue; }
        body(s);
    }
}

static void draw(int top, int shown)
{
    os_clear();
    os_status(&img_calc_status);
    for(int k = 0; k < shown && top + k < nrows; k++) {
        hline_t const *r = &rows[top + k];
        int y = TOP + PITCH * k;
        if(r->style == H_HEAD) {
            os_text(FR_X + LEFT_X, FR_Y + y, OSF_MENU, 0x001f, r->t);
            if(k > 0)                           /* a dotted rule over a heading */
                for(int x = LEFT_X; x < FR_W - 8; x += 2) gint_vram[DWIDTH * (FR_Y + y - 2) + FR_X + x] = OS_BLACK;
        }
        else os_text(FR_X + LEFT_X + INDENT + (r->style == H_MORE ? INDENT : 0), FR_Y + y, OSF_MENU, OS_BLACK, r->t);
    }
    /* the scrollbar, as Calculate's */
    int y0 = 24, y1 = FR_H - 3, track = y1 - y0 + 1;
    if(nrows > shown) {
        int len = track * shown / nrows, t0 = y0 + track * top / nrows;
        if(t0 + len - 1 > y1) t0 = y1 - len + 1;
        y0 = t0; y1 = t0 + len - 1;
    }
    int x = FR_X + FR_W - 3;
    drect(x, FR_Y + y0, x, FR_Y + y1, OS_BLACK);
    drect(x - 1, FR_Y + y0 + 1, x - 1, FR_Y + y1 - 1, OS_BLACK);
    drect(x + 1, FR_Y + y0 + 1, x + 1, FR_Y + y1 - 1, OS_BLACK);
    dupdate();
}

bool help_gt_equations = true;

void help_run(void)
{
    int top = 0, shown = (FR_H - TOP) / PITCH;
    build();
    if(!nrows) return;
    key_wait_release();
    while(1) {
        int max = nrows > shown ? nrows - shown : 0;
        if(top > max) top = max;
        if(top < 0) top = 0;
        draw(top, shown);
        int k = key_wait();
        if(k == K_UP) top--;
        else if(k == K_DOWN) top++;
        else if(k == K_PGUP) top -= shown - 1;
        else if(k == K_PGDOWN) top += shown - 1;
        else if(k == K_RIGHT) {
            for(int i = top + 1; i < nrows; i++) if(rows[i].style == H_HEAD) { top = i; break; }
        }
        else if(k == K_LEFT) {
            for(int i = top - 1; i >= 0; i--) if(rows[i].style == H_HEAD) { top = i; break; }
        }
        else if(k == K_BACK || k == K_AC || k == K_EXE || k == K_OK || k == K_HOME) break;
    }
    free(rows);
    rows = NULL;
    nrows = cap = 0;
    key_wait_release();
}
