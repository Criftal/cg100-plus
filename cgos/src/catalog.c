/* CG100+: the Catalog of OS 02.20: its category tree, History with pins, All
   (A to Z with the letter jump, and Symbol) and what each item inserts.

   The lists are tables (catalog_data.h, made by tools/mkcatalog.py) that
   point at the OS's own strings in flash. An item inserts its text; a name of
   more than one character is one token, as the OS types and deletes it,
   whether or not the evaluator can compute it yet.

   Measured on the real OS: a list shows 5 rows, UP/DOWN wrap, PGUP/PGDOWN go
   to the window's edge and then 5 at a time; BACK or LEFT goes up a level
   with its row still lit; AC or CATALOG closes everything. Rows are picked by
   their badge (1-9, 0, then A-Z: M to Z need ALPHA), and in All's letter list
   any letter key goes straight to that letter, with or without ALPHA. */
#include "os.h"
#include "osfont.h"
#include "catalog.h"
#include "advanced.h"
#include "giac_fb.h"
#include "settings.h"
#include "fn_dist.h"
#include "fn_stat.h"     /* ST3 */
#include "eval.h"        /* UX6: ev_angle for the trig hints */
#include <stdio.h>
#include "catalog_data.h"
#include "x_formula.h"       /* PFIX4: search by topic opens forms */
#include "x_eqx.h"
#include "apps.h"          /* NOV0FIX2: recur_run */
#include "popup_panel.h"
#include <string.h>

void (*catalog_behind)(void);

//--- Items -------------------------------------------------------------------

#ifdef M2_HOST
extern uint8_t const *m2_os;      /* simulator: the OS image */
static char const *os_str(uint32_t a) { return (char const *)m2_os + (os_rom(a) - 0x80000000u); }
#else
static char const *os_str(uint32_t a) { return (char const *)os_rom(a); }   /* 02.00: osfont.h */
#endif

enum { A_TEXT, A_ABS, A_DERIV, A_DERIV2, A_INTEG, A_SUM, A_LOGB, A_EPOW, A_POW10, A_CBRT, A_SQRT,
       A_NROOT, A_INV, A_SQR, A_POWB, A_AFTER, A_BOTH, A_BRACES, A_PLAIN, A_EXP10, A_FRAC, A_TOKEN };

static char const *item_label(int i)
{
    int w = cat_info[i] & 3;
    return w < 3 ? os_str(cat_windows[w] + cat_off[i]) : cat_own + cat_off[i];
}

static char const *row_name(uint16_t n)
{
    return n & 0x8000 ? cat_own + (n & 0x7fff) : os_str(cat_windows[0] + n);
}

/* Bytes of the Casio character at s */
static int char_len(char const *s)
{
    uint8_t c = (uint8_t)s[0];
    return (c == 0x7f || (c >= 0xe5 && c <= 0xe7)) && s[1] ? 2 : 1;
}

static uint16_t char_code(char const *s)
{
    return char_len(s) == 2 ? (uint16_t)(((uint8_t)s[0] << 8) | (uint8_t)s[1]) : (uint8_t)s[0];
}

/* The bytes of item i's label that are typed: without the note after " ("
   ("n (Statistics)"). *open: the bytes up to and including a function's "(",
   or 0 if it is not a function. */
static int typed_len(int i, int *open)
{
    char const *s = item_label(i);
    int n = (int)strlen(s);
    char const *note = strstr(s, " (");
    if(note) n = (int)(note - s);
    *open = 0;
    if(n > 1 && s[n - 1] == ')' && s[0] != '[')
        for(int k = 0; k < n; k += char_len(s + k))
            if(s[k] == '(') { *open = k + 1; break; }
    return n;
}

/* Two token blocks: values (variables, units) sit below TOK_BASE, so that a
   power typed after one raises it; functions and operators sit above, where
   a power gets its own empty base, as after "(" */
#define CAT_TOK_VALUE 0xD000
#define CAT_TOK_FN    0xF100

static int tok_item(uint16_t code)
{
    return code >= CAT_TOK_FN ? code - CAT_TOK_FN : code - CAT_TOK_VALUE;
}

void cat_token_text(uint16_t code, char *out, int size)
{
    int i = tok_item(code), open, n = 0;
    out[0] = 0;
    if(i < 0 || i >= CAT_ITEMS) return;
    int len = typed_len(i, &open), act = cat_info[i] >> 2;
    if(open) len = open;
    if(len > size - 3) len = size - 3;
    if(act == A_BOTH) out[n++] = ' ';
    memcpy(out + n, item_label(i), len);
    n += len;
    if(act == A_BOTH || act == A_AFTER) out[n++] = ' ';
    out[n] = 0;
}

void cat_token_ascii(uint16_t code, char *out, int size)
{
    char name[32];
    cat_token_text(code, name, sizeof name);
    char const *own = dist_token_ascii(name);   /* P( Q( R( p xInv ...: fn_dist.c */
    if(!own) { int it = tok_item(code); if(it >= 0 && it < CAT_ITEMS) own = stat_token_ascii(item_label(it)); }   /* ST3: x-bar, minX, a (Regression) ...: fn_stat.c */
    if(own) { snprintf(out, size, "%s", own); return; }
    static struct { uint16_t code; char const *ascii; } const map[] = {
        { 0xA9, "*" }, { 0xB9, "/" }, { 0x87, "~" }, { 0x86, "sqrt" }, { 0x90, "x" },
        { 0xE64F, "pi" }, { 0xE5C2, "^2" }, { 0xE691, ">" }, { 0xE647, "theta" },
        { 0xE5B1, "nPr" }, { 0x1C, "nCr" },
    };
    /* names the evaluator would read as a product of variables (eV, MSe,
       ReP(2)): they get a "?" in front, a Syntax ERROR until some package
       registers the name */
    char t[32];
    cat_token_text(code, t, sizeof t);
    int n = 0;
    bool inverse = false;
    for(char const *s = t; *s && n < size - 8; s += char_len(s)) {
        uint16_t c = char_code(s);
        char const *a = NULL;
        if(c == ' ') continue;
        if(c == 0xE5CA) { inverse = true; continue; }       /* sinh\u207b\u00b9( -> asinh( */
        for(unsigned k = 0; k < sizeof map / sizeof *map; k++)
            if(map[k].code == c) a = map[k].ascii;
        if(a) while(*a) out[n++] = *a++;
        else out[n++] = (c < 0x7f && c >= 0x20) ? (char)c : '?';
    }
    out[n] = 0;
    bool letters = n > 0;
    for(int k = 0; k < n; k++)
        if(!((out[k] >= 'A' && out[k] <= 'Z') || out[k] == 'e' || out[k] == 'i')) letters = false;
    letters = (letters && code < CAT_TOK_FN)
        || !strcmp(out, "P(") || !strcmp(out, "Q(") || !strcmp(out, "R(") || !strcmp(out, "ReP(");
    if((inverse || letters) && n < size - 1) {
        memmove(out + 1, out, n + 1);
        out[0] = inverse ? 'a' : '?';
    }
}

//--- Command help: one table (tools/mkcatalog.py HELP), read here -------------------

static int help_of(int item)
{
    int lo = 0, hi = CAT_HELP_N - 1;
    while(lo <= hi) {
        int m = (lo + hi) / 2;
        if(cat_help_item[m] == item) return m;
        if(cat_help_item[m] < item) lo = m + 1;
        else hi = m - 1;
    }
    return -1;
}
static char const *help_spec(int h) { return cat_help_text + cat_help_off[h]; }
static char const *help_keys(int h) { char const *s = help_spec(h); return s + strlen(s) + 1; }

int cat_help_by_name(char const *name)
{
    size_t n = strlen(name);
    for(int h = 0; h < CAT_HELP_N; h++)
        if(cat_help_item[h] >= CAT_ALG_FIRST && !strncmp(item_label(cat_help_item[h]), name, n)) return h;
    return -1;
}

int cat_help_args(int h, cat_arg_t *a, int max, bool *more)
{
    char const *s = help_spec(h);
    int n = 0;
    if(more) *more = false;
    while(*s) {
        char const *end = strchr(s, ',');
        int len = end ? (int)(end - s) : (int)strlen(s);
        if(len == 1 && *s == '*') { if(more) *more = true; }
        else if(n < max) {
            cat_arg_t *x = &a[n++];
            char const *p = s, *stop = s + len;
            int k = 0;
            x->opt = *p == '?';
            if(x->opt) p++;
            while(p < stop && *p != ':' && k < (int)sizeof x->name - 1) x->name[k++] = *p++;
            x->name[k] = 0;
            x->type = p + 1 < stop ? p[1] : 'x';
            p += 2;
            k = 0;
            if(p < stop && *p == ':')
                for(p++; p < stop && k < (int)sizeof x->note - 1; ) x->note[k++] = *p++;
            x->note[k] = 0;
        }
        s += len;
        if(*s == ',') s++;
    }
    return n;
}

char const *cat_type_text(char type)
{
    switch(type) {
    case 'p': return "a point, typed (x,y)";
    case 'c': return "a vector, typed (a,b,c)";
    case 'l': return "a list, typed (a,b,c,...)";
    case 'm': return "a matrix, typed ((a,b),(c,d))";
    case 'e': return "an expression";
    case 'q': return "an equation";
    case 's': return "a letter";
    case 'n': return "a whole number";
    case 'v': return "a number";
    case 'x': return "a value or an expression";       /* UX6: was empty */
    }
    return "";
}

/* UX6: words: the hint bar's first row, "trigsolve(equation, then, if you like: variable,
   from, to)"; else (error messages, the Help page) "trigsolve(equation,variable,from,to)".
   No [ ]. *a0 .. *a1: the bytes of argument arg's name (both 0 if there is none) */
static void signature(int h, char *out, int size, int arg, int *a0, int *a1, int words)
{
    cat_arg_t a[CAT_ARGS_MAX];
    bool more, opt = false;
    int na = cat_help_args(h, a, CAT_ARGS_MAX, &more), n = 0, o0 = 0, o1 = 0;
    char const *s = item_label(cat_help_item[h]);
    while(*s && n < size - 8) { out[n++] = *s; if(*s++ == '(') break; }
    for(int i = 0; i < na && n < size - 8; i++) {
        char const *sep = !i ? "" : words ? ", " : ",";
        if(words && a[i].opt && !opt) { sep = !i ? "if you like: " : words > 1 ? ", then, if you like: " : ", if you like: "; opt = true; }
        while(*sep && n < size - 8) out[n++] = *sep++;
        if(i == arg) o0 = n;
        for(char const *p = a[i].name; *p && n < size - 8; ) out[n++] = *p++;
        if(i == arg) o1 = n;
    }
    if(more && n < size - 8) { char const *m = words ? ", ..." : ",..."; while(*m) out[n++] = *m++; }
    out[n++] = ')';
    out[n] = 0;
    if(a0) *a0 = o0;
    if(a1) *a1 = o1;
}

void cat_help_signature(int h, char *out, int size, int arg, int *a0, int *a1)
{
    signature(h, out, size, arg, a0, a1, 0);
}

/* UX6: a note "@F" / "@T" is the angle unit's whole turn: "0 (in degrees now)", "360 (in
   degrees now)", "2\xd0 (in radians now)"; any other note as it is */
static void note_text(char const *n, char *out, int size)
{
    static char const *const unit[3] = { "radians", "degrees", "gradians" };
    static char const *const turn[3] = { "2\xd0", "360", "400" };
    int u = ev_angle >= 0 && ev_angle <= 2 ? ev_angle : 1;
    if(!strcmp(n, "@F")) snprintf(out, size, "0 (in %s now)", unit[u]);
    else if(!strcmp(n, "@T")) snprintf(out, size, "%s (in %s now)", turn[u], unit[u]);
    else snprintf(out, size, "%s", n);
}

/* UX6: the font a hint row fits in: the menu font, else the condensed one (plain
   ASCII only: it has no theta, sigma or superscripts), else -1 */
static int hint_font(char const *s, int room)
{
    if(os_text_width(OSF_MENU, s) <= room) return OSF_MENU;
    for(char const *p = s; *p; p++) if((unsigned char)*p >= 0x80 || (unsigned char)*p < 0x20) return -1;
    if(os_text_width(OSF_NARROW, s) <= room) return OSF_NARROW;
    return -1;
}

/* The name a category row gives the item ("Circle Through 3 Points"), or NULL */
static char const *item_name(int item)
{
    /* OPT1: the row of every item looked up once (the search asked for each item and word, every key) */
    static int16_t row[CAT_ITEMS];
    static bool made;
    if(!made) {
        for(int i = 0; i < CAT_ITEMS; i++) row[i] = -1;
        for(int r = CAT_NAMED - 1; r >= 0; r--)
            if(cat_names[r] && cat_refs[r] < CAT_ITEMS) row[cat_refs[r]] = (int16_t)r;
        made = true;
    }
    if(item >= 0 && item < CAT_ITEMS) return row[item] >= 0 ? row_name(cat_names[row[item]]) : NULL;
    for(int r = 0; r < CAT_NAMED; r++)
        if(cat_refs[r] == item && cat_names[r]) return row_name(cat_names[r]);
    return NULL;
}

/* Does this character open a function's bracket? Its help row, or -1. */
static bool opens(uint16_t code, int *help)
{
    *help = -1;
    if(code >= TOK_BASE && code < CAT_TOK_FN) return code != TOK_ANS;
    if(code < CAT_TOK_FN) return false;
    char t[32];
    cat_token_text(code, t, sizeof t);
    int n = (int)strlen(t);
    if(!n || t[n - 1] != '(') return false;
    *help = help_of(code - CAT_TOK_FN);
    if(*help >= 0 && !*help_spec(*help)) *help = -1;
    return true;
}

bool cat_hint_typed;                    /* NOV4FIX2: the bracket the hint is for has something typed in it */
int cat_hint_find(expr_t const *line, cursor_t const *cur, int *arg)
{
    expr_t const *e = cur->e;
    int pos = cur->pos, d = 0;
    while(e->parent) { pos = e->parent_item; e = e->parent; }
    if(e != line) return -1;
    struct { int16_t help; uint8_t arg; bool comma; int16_t at; } st[16];      /* WK1: 136 help rows now (int8_t wrapped past 127) */
    bool tuple = false;                 /* the item before was the ")" of a group with a comma */
    cat_hint_typed = false;
    for(int i = 0; i < pos && i < line->n; i++) {
        item_t const *it = &line->it[i];
        bool was = tuple;
        int h;
        tuple = false;
        if(it->kind != IT_CHAR) continue;
        uint16_t k = it->code;
        bool fn = opens(k, &h);
        if(fn || k == '(' || k == '{' || k == '[') {
            if(!fn && was && d && st[d - 1].arg < 255) st[d - 1].arg++;       /* (6,2)(-1,1): the next value */
            if(d == 16) return -1;
            st[d].help = (int16_t)h; st[d].arg = 0; st[d].comma = false; st[d].at = (int16_t)i;
            d++;
        }
        else if(k == ')' || k == '}' || k == ']') {
            if(d) { d--; tuple = st[d].comma || k != ')'; }
        }
        else if(k == ',' && d) { if(st[d - 1].arg < 255) st[d - 1].arg++; st[d - 1].comma = true; }
    }
    while(d-- > 0)
        if(st[d].help >= 0) { *arg = st[d].arg; cat_hint_typed = pos > st[d].at + 1; return st[d].help; }
    return -1;
}

static void label(int x, int y, uint16_t color, char const *s, int limit);

void cat_hint_draw(int h, int arg, int x0, int y0, int w)
{
    cat_arg_t a[CAT_ARGS_MAX];
    bool more;
    int na = cat_help_args(h, a, CAT_ARGS_MAX, &more), a0, a1;
    char sig[160], t[120], note[64];
    drect(x0, y0, x0 + w - 1, y0 + CAT_HINT_H - 1, OS_WHITE);
    for(int x = 0; x < w; x += 2) gint_vram[DWIDTH * y0 + x0 + x] = OS_BLACK;
    /* ", then, if you like:", else ", if you like:", else (too long even condensed) the short form */
    int x = x0 + 3, y = y0 + 3, f = -1;
    for(int words = 2; words >= 0 && f < 0; words--) {
        signature(h, sig, sizeof sig, arg, &a0, &a1, words);
        f = hint_font(sig, w - 6);
    }
    if(f < 0) label(x - OS_X, y - OS_Y, OS_BLACK, sig, x0 + w - 3 - OS_X);
    else {
        char c = sig[a0];
        sig[a0] = 0;
        x = os_text(x, y, f, OS_BLACK, sig);
        sig[a0] = c; c = sig[a1]; sig[a1] = 0;
        x = os_text(x, y, f, 0x001f, sig + a0);
        sig[a1] = c;
        os_text(x, y, f, OS_BLACK, sig + a1);
    }
    char const *name = item_name(cat_help_item[h]);
    if(arg < na) {
        cat_arg_t const *g = &a[arg];
        char const *type = cat_type_text(g->type);
        bool list = g->type == 'p' || g->type == 'c' || g->type == 'l' || g->type == 'm';
        note_text(g->note, note, sizeof note);
        if(list && note[0]) snprintf(t, sizeof t, "%s: %s%s", g->name, note, strchr(type, ','));
        else {
            snprintf(t, sizeof t, "%s: %s%s", g->name, note[0] ? note : type, g->opt ? " (can leave out)" : "");
            if(g->opt && hint_font(t, w - 6) < 0)        /* no room for the words: the first row says it */
                snprintf(t, sizeof t, "%s: %s", g->name, note[0] ? note : type);
        }
    }
    else if(more) snprintf(t, sizeof t, "%s", name ? name : "");
    else snprintf(t, sizeof t, "Too many values: it takes %d", na);
    /* NOV4FIX2: solve()'s equation once something is typed: where Casio keeps > < \x12 \x10 and |x| (AQA Jun20 Q4b, Q8b) */
    if(arg == 0 && cat_hint_typed && !strcmp(item_label(cat_help_item[h]), "solve()"))
        snprintf(t, sizeof t, "> <: CATALOG All>Symbol  |x|: Numeric Calc");
    int f2 = hint_font(t, w - 6);
    if(f2 < 0) label(x0 + 3 - OS_X, y0 + 22 - OS_Y, OS_BLACK, t, x0 + w - 3 - OS_X);
    else os_text(x0 + 3, y0 + 22, f2, OS_BLACK, t);
}

//--- Inserting ---------------------------------------------------------------

/* Is there a value just before the cursor for a power to raise? */
static bool has_base(cursor_t const *c)
{
    if(c->pos == 0) return false;
    item_t const *it = &c->e->it[c->pos - 1];
    if(it->kind != IT_CHAR) return true;
    uint16_t k = it->code;
    if(k >= TOK_BASE) return k == TOK_ANS;
    return !(k == '+' || k == '-' || k == 0xA9 || k == 0xB9 || k == '(' || k == ',' || k == '='
          || k == ':' || k == 0x87 || k == 0xE691 || k == '{' || k == '[');
}

/* ^, x^2 and the inverse: on the value before the cursor, or with a box to
   type it in */
static void put_power(cursor_t *c, char const *exp)
{
    if(has_base(c)) { m2_insert_pow(c, exp); return; }
    m2_insert_template(c, IT_POWB);
    if(exp) {
        expr_t *base = c->e;
        cursor_t x = { base->parent->it[base->parent_item].b, 0 };
        m2_insert_string(&x, exp);
    }
}

/* The characters s[0 .. n-1] one by one */
static void put_chars(cursor_t *c, char const *s, int n)
{
    for(int k = 0; k < n; k += char_len(s + k))
        m2_insert_char(c, char_code(s + k));
}

static void insert_item(cursor_t *c, int i)
{
    static uint8_t const templ[] = {        /* A_ABS .. A_NROOT */
        IT_ABS, IT_DERIV, IT_DERIV, IT_INTEG, IT_SUM, IT_LOGB, IT_POW, IT_POW, IT_NROOT, IT_SQRT, IT_NROOT };
    char const *s = item_label(i);
    int open, len = typed_len(i, &open), act = cat_info[i] >> 2;
    if(act >= A_TOKEN) {                    /* sin( ... ln( and Ans: the keys' own tokens */
        int t = TOK_BASE + act - A_TOKEN;
        m2_insert_char(c, (uint16_t)t);
        /* NOV1FIX3: in a CG+ field, log( alone, as the LOG key (fields read printed notation: log 4 + log(x+8)) */
        if(t != TOK_ANS && !catalog_fields) { m2_insert_char(c, ')'); m2_left(c); }
        return;
    }
    switch(act) {
    case A_EPOW:  m2_insert_char(c, 'e'); break;
    case A_POW10: m2_insert_char(c, 0xB5); break;
    case A_EXP10: m2_insert_char(c, 0xE6F4); m2_insert_char(c, 0xE6F5); m2_insert_template(c, IT_POW); return;
    case A_INV:   put_power(c, "\x87" "1"); return;
    case A_SQR:   put_power(c, "2"); return;
    case A_POWB:  put_power(c, NULL); return;
    case A_FRAC:  m2_insert_frac(c); return;
    case A_BRACES: m2_insert_char(c, '{'); m2_insert_char(c, '}'); m2_left(c); return;
    case A_PLAIN: break;                    /* CG100+'s own commands: one token like the OS's functions, below */
    }
    if(act >= A_ABS && act <= A_NROOT) {
        m2_insert_template(c, templ[act - A_ABS]);
        if(act == A_DERIV2) c->e->parent->it[c->e->parent_item].code = 2;
        if(act == A_CBRT) { m2_insert_char(c, '3'); m2_right(c); }
        return;
    }
    int head = open ? open : len;
    bool spaced = act == A_AFTER || act == A_BOTH;
    if(head == char_len(s) && !spaced && !dist_token_ascii(s) && !stat_token_ascii(s)) m2_insert_char(c, char_code(s));
    else m2_insert_char(c, (uint16_t)(((open || spaced) ? CAT_TOK_FN : CAT_TOK_VALUE) + i));
    if(open) {                              /* ",,)": the cursor stays after "(" */
        int at = c->pos;
        put_chars(c, s + open, len - open);
        c->pos = at;
    }
}

//--- History -----------------------------------------------------------------

/* The last 10 items picked. A pin moves its item to the front; an unpin
   leaves it where it is; using an item moves it in front of the other
   unpinned ones (a pinned one stays). The list is shown pinned first, in an
   order that only changes when the Catalog is opened again (measured). */
#define HIST_MAX 10
#define PIN 0x8000
static uint16_t hist[HIST_MAX];             /* item | PIN */
static int nhist;
static bool hist_loaded;
#define HIST_FILE "CG100P.CAT"
#define HIST_MAGIC (0xCA700000u | CAT_ITEMS)

typedef struct { uint32_t magic; uint16_t n, h[HIST_MAX]; } histfile_t;

static void hist_load(void)
{
    histfile_t f;
    if(hist_loaded) return;
    hist_loaded = true;
    if(file_read(HIST_FILE, &f, sizeof f) != (int)sizeof f || f.magic != HIST_MAGIC || f.n > HIST_MAX) return;
    for(int i = 0; i < f.n; i++)
        if((f.h[i] & ~PIN) < CAT_ITEMS) hist[nhist++] = f.h[i];
}

/* Written when a pin changes, not on every pick: flash writes are slow */
static void hist_save(void)
{
    histfile_t f = { HIST_MAGIC, (uint16_t)nhist, { 0 } };
    memcpy(f.h, hist, sizeof hist);
    bool usb = cg_remote_connected();
    if(usb) cg_remote_stop();
    file_write(HIST_FILE, &f, sizeof f);
    if(usb) cg_remote_start();
}

static int hist_find(int item)
{
    for(int i = 0; i < nhist; i++)
        if((hist[i] & ~PIN) == item) return i;
    return -1;
}

static void hist_cut(int i)
{
    memmove(hist + i, hist + i + 1, (--nhist - i) * sizeof *hist);
}

static void hist_put(int i, uint16_t v)
{
    memmove(hist + i + 1, hist + i, (nhist++ - i) * sizeof *hist);
    hist[i] = v;
}

static void hist_use(int item)
{
    int i = hist_find(item), first = 0;
    if(i >= 0) {
        if(hist[i] & PIN) return;
        hist_cut(i);
    }
    else if(nhist == HIST_MAX) {            /* drop the last unpinned one */
        for(i = nhist - 1; i >= 0 && (hist[i] & PIN); i--) {}
        if(i < 0) return;
        hist_cut(i);
    }
    while(first < nhist && (hist[first] & PIN)) first++;
    hist_put(first, (uint16_t)item);
}

static void hist_toggle(int item)
{
    int i = hist_find(item);
    if(i < 0) return;
    if(hist[i] & PIN) hist[i] &= ~PIN;
    else {
        hist_cut(i);
        hist_put(0, (uint16_t)(item | PIN));
    }
    hist_save();
}

//--- The lists ---------------------------------------------------------------

/* A list on the screen: a menu of the tables, History, All's letters, or one
   letter's items */
enum { L_MENU, L_HIST, L_ALL, L_LETTER };
typedef struct { uint8_t kind; uint16_t id; uint8_t sel, top; } level_t;
#define DEPTH 6
#define ROWS_MAX 64
#define ALL_ROWS 27                 /* A .. Z, Symbol */
#define OS_SYMBOL 0x801a30ceu       /* "Symbol" */

typedef struct {
    int n;
    uint16_t ref[ROWS_MAX];         /* an item, or CAT_SUB | menu, CAT_HISTORY, CAT_ALL */
    uint16_t name[ROWS_MAX];        /* a menu row's name, 0: the item's label */
} list_t;

static int root_menu, extra_menu;   /* of the app */
static uint16_t view[HIST_MAX];     /* History as shown: set when the Catalog opens */
static int nview;

/* GIAC1: giac() is the Advanced tube's (advanced.c), and only in a CG100+ built with giac: else it is in no
   list, search or History */
static bool adv_hidden(int i)
{
    return i >= CAT_ALG_FIRST && i < CAT_ITEMS && (!cg_advanced() || !giac_on()) && !strcmp(item_label(i), "giac()");
}

static void add(list_t *l, uint16_t name, uint16_t ref)
{
    if(l->n >= ROWS_MAX || adv_hidden(ref)) return;
    l->name[l->n] = name;
    l->ref[l->n++] = ref;
}

static void add_menu_rows(list_t *l, int m)
{
    cat_menu_t const *mn = &cat_menus[m];
    for(int i = 0; i < mn->n; i++)
        add(l, mn->first + i < CAT_NAMED ? cat_names[mn->first + i] : 0, cat_refs[mn->first + i]);
}

static void build(list_t *l, level_t const *v)
{
    l->n = 0;
    if(v->kind == L_HIST)
        for(int i = 0; i < nview; i++) add(l, 0, view[i]);
    else if(v->kind == L_ALL)
        for(int i = 0; i < ALL_ROWS; i++) add(l, 0, (uint16_t)i);
    else if(v->kind == L_LETTER) {
        for(int i = cat_letter[v->id]; i <= cat_letter[v->id + 1]; i++) {
            if(os_extras)                   /* CG100+'s items, in their places */
                for(unsigned k = 0; k < sizeof cat_alg_at / sizeof *cat_alg_at; k++)
                    if(cat_alg_at[k][0] == v->id && cat_alg_at[k][1] == i)
                        add(l, 0, (uint16_t)(CAT_ALG_FIRST + k));
            if(i < cat_letter[v->id + 1]) add(l, 0, (uint16_t)i);
        }
    }
    else {
        if(v->id == CM_ROOT && extra_menu >= 0)
            add(l, cat_menus[extra_menu].title, (uint16_t)(CAT_SUB | extra_menu));
        add_menu_rows(l, v->id);
        if(v->id == CM_ROOT && os_extras) {         /* CG100+'s Algebra and Calculus, just before All */
            static uint16_t const own[2] = { CM_ALGEBRA, CM_CALCULUS };
            for(int k = 0; k < 2; k++) {
                add(l, l->name[l->n - 1], l->ref[l->n - 1]);
                l->name[l->n - 2] = cat_menus[own[k]].title;
                l->ref[l->n - 2] = CAT_SUB | own[k];
            }
        }
    }
}

//--- Drawing -----------------------------------------------------------------

#define POP_ROWS 5
#define ITEM0 72
#define PITCH 25
#define TEXT_X 67
#define TITLE_MAX 275               /* wider: "\u00b7\u00b7\u00b7 > ..." */
#define DOTS "\xe5\x94"             /* the OS's "\u00b7\u00b7\u00b7" */

static void px(int x, int y, uint16_t color)
{
    if((unsigned)(OS_X + x) < DWIDTH && (unsigned)(OS_Y + y) < DHEIGHT)
        gint_vram[DWIDTH * (OS_Y + y) + OS_X + x] = color;
}

static void bits16(int x, int y, uint16_t const *rows, int h, uint16_t color)
{
    for(int r = 0; r < h; r++)
        for(int i = 0; i < 16; i++)
            if((rows[r] >> (15 - i)) & 1) px(x + i, y + r, color);
}

static uint16_t const chevron[10] = { 0xc000, 0xe000, 0x7000, 0x3800, 0x1c00,
    0x1c00, 0x3800, 0x7000, 0xe000, 0xc000 };

/* The letters of badges F to Z, cut from the OS (popup.c has 1-9, 0 and
   A-E): rows 5-16, columns 7-16, one bit each, row after row */
static uint8_t const badge_letters[21][15] = {
    { 0x7f,0x9f,0xe6,0x01,0x80,0x60,0x1f,0xc7,0xf1,0x80,0x60,0x18,0x06,0x01,0x80 }, /* F */
    { 0x1f,0x0f,0xe7,0x19,0x80,0x60,0x19,0xe6,0x79,0x86,0x61,0x9c,0x63,0xf8,0x7c }, /* G */
    { 0x61,0x98,0x66,0x19,0x86,0x61,0x9f,0xe7,0xf9,0x86,0x61,0x98,0x66,0x19,0x86 }, /* H */
    { 0x3f,0x0f,0xc0,0xc0,0x30,0x0c,0x03,0x00,0xc0,0x30,0x0c,0x03,0x03,0xf0,0xfc }, /* I */
    { 0x03,0x00,0xc0,0x30,0x0c,0x03,0x00,0xc0,0x30,0x0c,0x03,0x19,0xc7,0xe0,0xf0 }, /* J */
    { 0x61,0x98,0xe6,0x31,0x9c,0x6e,0x1f,0x07,0xe1,0xdc,0x63,0x18,0xe6,0x19,0x86 }, /* K */
    { 0x60,0x18,0x06,0x01,0x80,0x60,0x18,0x06,0x01,0x80,0x60,0x18,0x07,0xf9,0xfe }, /* L */
    { 0xc0,0xf0,0x3e,0x1f,0x87,0xf3,0xff,0xfd,0xef,0x7b,0xcc,0xf3,0x3c,0xcf,0x03 }, /* M */
    { 0x61,0x9c,0x67,0x19,0xe6,0x79,0x9b,0x66,0xd9,0x9e,0x67,0x98,0xe6,0x39,0x86 }, /* N */
    { 0x3f,0x1f,0xee,0x1f,0x03,0xc0,0xf0,0x3c,0x0f,0x03,0xc0,0xf8,0x77,0xf8,0xfc }, /* O */
    { 0x7f,0x1f,0xe6,0x1d,0x83,0x60,0xd8,0x77,0xf9,0xfc,0x60,0x18,0x06,0x01,0x80 }, /* P */
    { 0x3f,0x1f,0xee,0x1f,0x03,0xc0,0xf0,0x3c,0x6f,0x1b,0xe3,0xdf,0xe3,0xdc,0x03 }, /* Q */
    { 0x7f,0x1f,0xe6,0x1d,0x83,0x60,0xd8,0x77,0xf9,0xfc,0x61,0x98,0x66,0x0d,0x83 }, /* R */
    { 0x1f,0x0f,0xe7,0x19,0x80,0x70,0x0f,0x81,0xf0,0x0e,0x01,0x98,0xe7,0xf0,0xf8 }, /* S */
    { 0x7f,0x9f,0xe0,0xc0,0x30,0x0c,0x03,0x00,0xc0,0x30,0x0c,0x03,0x00,0xc0,0x30 }, /* T */
    { 0x61,0x98,0x66,0x19,0x86,0x61,0x98,0x66,0x19,0x86,0x61,0x98,0x67,0xf8,0xfc }, /* U */
    { 0x61,0x98,0x66,0x18,0xcc,0x33,0x0c,0xc1,0xe0,0x78,0x1e,0x03,0x00,0xc0,0x30 }, /* V */
    { 0xc0,0xf3,0x3c,0xcf,0x7b,0xde,0xf7,0xbf,0x3f,0xcf,0x73,0x98,0x66,0x19,0x86 }, /* W */
    { 0x61,0x98,0x63,0x30,0xcc,0x1e,0x07,0x81,0xe0,0x78,0x33,0x0c,0xc6,0x19,0x86 }, /* X */
    { 0x61,0x98,0x66,0x18,0xcc,0x33,0x07,0x81,0xe0,0x30,0x0c,0x03,0x00,0xc0,0x30 }, /* Y */
    { 0x7f,0x9f,0xe0,0x38,0x1c,0x06,0x03,0x81,0xc0,0x60,0x38,0x1c,0x07,0xf9,0xfe }, /* Z */
};

static void badge(int y, int k, bool sel)
{
    /* the disc: its left edge on each row */
    static uint8_t const edge[22] = { 12, 12, 10, 8, 6, 5, 5, 4, 4, 3, 3, 3, 3, 4, 4, 5, 5, 6, 8, 10, 12, 12 };
    if(k < 15) { popup_badge(40, y, k, sel); return; }
    for(int r = 0; r < 22; r++)
        for(int i = 0; i < 24; i++) {
            bool on = i >= edge[r] && i <= 23 - edge[r];
            if(on && r >= 5 && r <= 16 && i >= 7 && i < 17) {
                int b = 10 * (r - 5) + i - 7;
                if((badge_letters[k - 15][b >> 3] >> (7 - (b & 7))) & 1) on = false;
            }
            if(sel) on = !on;
            if(on) px(40 + i, y + r, OS_BLACK);
            else if(sel) px(40 + i, y + r, OS_WHITE);
        }
}

static int put_text(int x, int y, uint16_t color, char const *s)
{
    return os_text(OS_X + x, OS_Y + y, OSF_MENU, color, s) - OS_X;
}

/* A label, cut with "\u00b7\u00b7\u00b7" if it would pass x = limit */
static void label(int x, int y, uint16_t color, char const *s, int limit)
{
    if(x + os_text_width(OSF_MENU, s) <= limit) { put_text(x, y, color, s); return; }
    char t[64];
    int n = (int)strlen(s), room = limit - x - os_text_width(OSF_MENU, DOTS);
    if(n > 60) n = 60;
    while(n > 0) {
        memcpy(t, s, n);
        t[n] = 0;
        if(os_text_width(OSF_MENU, t) <= room) break;
        n--;
        if(n > 0 && char_len(s + n - 1) == 2) n--;
    }
    strcpy(t + n, DOTS);
    put_text(x, y, color, t);
}

/* "Catalog > A > B", centred, the front replaced by dots if it is too wide */
static void title(char const **part, int n)
{
    int from = 0, w;
    while(1) {
        w = from ? os_text_width(OSF_MENU, DOTS) + 20 : 0;
        for(int i = from; i < n; i++) w += os_text_width(OSF_MENU, part[i]) + (i > from ? 20 : 0);
        if(w <= TITLE_MAX || from >= n - 1) break;
        from++;
    }
    int x = 191 - w / 2;
    for(int i = from ? from - 1 : 0; i < n; i++) {
        x = put_text(x, 45, OS_BLACK, i < from ? DOTS : part[i]);
        if(i < n - 1) bits16(x + 7, 49, chevron, 10, OS_BLACK);
        x += 20;
    }
}

static void row_text(list_t const *l, level_t const *v, int i, char *out, char const **s)
{
    if(v->kind == L_ALL) {
        if(i == 26) *s = os_str(OS_SYMBOL);
        else { out[0] = (char)('A' + i); out[1] = 0; *s = out; }
    }
    else *s = l->name[i] ? row_name(l->name[i]) : item_label(l->ref[i]);
}

static bool cat_under = true;
bool catalog_solid_edge;
static void draw_list(list_t const *l, level_t const *v, char const **part, int nparts)
{
    static uint32_t const dots_icon[17] = {         /* TOOLS, on History's lit row: 17 x 17 */
        0x007c0, 0x01ff0, 0x07ffc, 0x07ffc, 0x0fffe, 0x0fffe, 0x1ffff, 0x18c63, 0x18c63,
        0x18c63, 0x1ffff, 0x0fffe, 0x0fffe, 0x07ffc, 0x07ffc, 0x01ff0, 0x007c0 };
    /* (speed: the screen behind is drawn when the Catalog opens, not on each key) */
    if(cat_under || OS_SLOW) {
    if(catalog_behind) catalog_behind();
    else os_clear();
    popup_dim();
    }
    cat_under = false;
    for(int r = 0; r < POP_H; r++)
        for(int c = 0; c < POP_W; c++) {
            int i = r * POP_W + c;
            PANEL_WHITE4(pop_panel, i, c, POP_W, POP_X + c, POP_Y + r)
            int p = (pop_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            if(p) px(POP_X + c, POP_Y + r, p == 1 ? OS_WHITE : OS_BLACK);
        }
    if(catalog_solid_edge) {
        /* BASEN1 (measured over Base-N's white screen): the panel's bottom right edge is solid
           black there (the panel image was cut over Calculate's black tab bar, where it shows none) */
        static int16_t const edge[13][3] = { {190, 354, 358}, {191, 354, 357}, {192, 354, 358}, {193, 354, 357},
            {194, 353, 358}, {195, 353, 357}, {196, 352, 356}, {197, 351, 357}, {198, 349, 356},
            {199, 270, 355}, {200, 270, 354}, {201, 270, 353}, {202, 270, 350} };
        for(int r = 0; r < 13; r++)
            for(int x = edge[r][1]; x <= edge[r][2]; x++)
                gint_vram[DWIDTH * (OS_Y + edge[r][0]) + OS_X + x] = OS_BLACK;
    }
    title(part, nparts);
    for(int k = 0; k < POP_ROWS && v->top + k < l->n; k++) {
        int i = v->top + k, y = ITEM0 + PITCH * k;
        bool lit = i == v->sel;
        uint16_t fg = lit ? OS_WHITE : OS_BLACK;
        if(lit) popup_row(y, true, false, false);
        else if(i + 1 != v->sel && k < POP_ROWS - 1) popup_row(y, false, true, false);
        if(k == 0 && !lit)                          /* and one above the first row */
            popup_row(y - PITCH, false, true, false);
        /* badges: 1-9, 0, A-Z; All's rows carry their own letters */
        int b = v->kind == L_ALL ? (i < 26 ? 10 + i : -1) : (i < 36 ? i : -1);
        if(b >= 0) badge(y - 2, b, lit);
        char one[2];
        char const *s;
        row_text(l, v, i, one, &s);
        if(v->kind == L_HIST) {
            int h = hist_find(l->ref[i]);
            if(h >= 0 && (hist[h] & PIN)) put_text(TEXT_X, y + 1, fg, "\xe6\xea");
            label(TEXT_X + 18, y, fg, s, 320);
            if(lit)
                for(int r = 0; r < 17; r++)
                    for(int j = 0; j < 17; j++)
                        if((dots_icon[r] >> (16 - j)) & 1) px(324 + j, y + r, OS_WHITE);
            continue;
        }
        bool chev = v->kind == L_ALL || (l->ref[i] & CAT_SUB);
        if(l->ref[i] == CAT_HISTORY && v->kind == L_MENU && !nview) {
            put_text(322 - os_text_width(OSF_MENU, os_str(0x801a2077u)), y, fg, os_str(0x801a2077u));     /* "No Data" */
            chev = false;
        }
        label(TEXT_X, y, fg, s, chev ? 328 : 336);
        if(chev) bits16(333, y + 4, chevron, 10, fg);
    }
    if(l->n > POP_ROWS) {
        /* both ends cut from 126 rows (fits 6 to 47 rows) */
        int y0 = 68 + 126 * v->top / l->n, y1 = 68 + 126 * (v->top + POP_ROWS) / l->n - 1;
        for(int y = y0; y <= y1; y++) px(350, y, OS_BLACK);
        for(int y = y0 + 1; y < y1; y++) { px(349, y, OS_BLACK); px(351, y, OS_BLACK); }
    }
    dupdate();
}

//--- Keys --------------------------------------------------------------------

/* The key that types badge k (0-8: "1"-"9", 9: "0", 10-35: A-Z) */
static uint8_t const letter_keys[26] = { K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE, K_EXP, K_COMMA, K_SIN,
    K_COS, K_TAN, K_LPAR, K_RPAR, K_7, K_8, K_9, K_4, K_5, K_6, K_MUL, K_DIV, K_1, K_2, K_3,
    K_PLUS, K_MINUS, K_0 };

static int letter_of(int key)
{
    for(int i = 0; i < 26; i++)
        if(letter_keys[i] == key) return i;
    return -1;
}

static int badge_of(int key, bool alpha)
{
    /* the number keys are the letters M to Z with ALPHA */
    static char const digit_letter[] = "UVWPQRMNOZ";       /* 1-9, 0 */
    int l = letter_of(key);
    if(l >= 0 && !alpha)
        for(int i = 0; i < 10; i++)
            if(digit_letter[i] == 'A' + l) return i;
    return l < 0 ? -1 : 10 + l;
}

//--- Search (SHIFT CATALOG) --------------------------------------------------------

static void panel(void)
{
    for(int r = 0; r < POP_H; r++)
        for(int c = 0; c < POP_W; c++) {
            int i = r * POP_W + c;
            PANEL_WHITE4(pop_panel, i, c, POP_W, POP_X + c, POP_Y + r)
            int p = (pop_panel[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            if(p) px(POP_X + c, POP_Y + r, p == 1 ? OS_WHITE : OS_BLACK);
        }
}

static bool word_char(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static bool same(char const *a, char const *b, int n)
{
    for(int i = 0; i < n; i++) if(lower(a[i]) != lower(b[i])) return false;
    return true;
}

/* NOV0FIX2: a word's stem, so the question's word finds the screen's (iterative: Iteration,
   differentiate: differentiation, sign: Signs); at least 3 letters are kept */
static int stem_len(char const *w, int n)
{
    static char const *const suf[] = { "ations", "ation", "ative", "ions", "ives", "ion", "ing", "ive", "ate",
                                       "ed", "es", "al", "s", "e", "y" };
    for(unsigned i = 0; i < sizeof suf / sizeof *suf; i++) {
        int l = (int)strlen(suf[i]);
        if(n - l >= 3 && same(w + n - l, suf[i], l)) return n - l;
    }
    return n;
}

/* q (one word, lower case) in s[0 .. n-1], capitals and small letters alike. 0: not there;
   1: inside a word; 2: at a word's start (or the same stem); 3: the first word.
   NOV0FIX2: in keywords (kw) only a whole word, the same stem, or the start of a word when q has
   5 letters or more (sign is not significance, sec not second or intersect) */
static int find_in(char const *s, int n, char const *q, bool kw)
{
    int ql = (int)strlen(q), qs = stem_len(q, ql), best = 0;
    for(int i = 0; i < n && best < 3; ) {
        if(!word_char(s[i])) { i++; continue; }
        int j = i;
        while(j < n && word_char(s[j])) j++;
        int wl = j - i;
        bool hit = wl >= ql && same(s + i, q, ql) && (!kw || wl == ql || ql >= 5);
        /* OPT1: the cheap test first (the stem is never longer than the word): the same answer */
        if(!hit) hit = wl >= qs && same(s + i, q, qs) && stem_len(s + i, wl) == qs;
        if(hit) { int v = i == 0 ? 3 : 2; if(v > best) best = v; }
        else if(!kw && best < 1 && ql < 4)      /* NOV3FIX3: a word of 4 letters or more never inside another (term: deTERMinant) */
            for(int k = i + 1; k + ql <= j; k++) if(same(s + k, q, ql)) { best = 1; break; }
        i = j;
    }
    return best;
}

/* NOV0FIX2: words a search may hold besides the ones that name something.
   NOV2FIX3: and the question's filler words ("exact area", "first three terms", "lies in the interval") */
static bool stop_word(char const *w)
{
    static char const *const stop[] = { "a", "an", "the", "of", "to", "and", "for", "in", "on", "by", "with", "find",
        "is", "that", "which", "value", "values", "exact", "exactly", "show", "fully", "justify", "smallest", "positive",
        "only", "first", "three", "given", "your", "answer", "hence" };
    for(unsigned i = 0; i < sizeof stop / sizeof *stop; i++) if(!strcmp(w, stop[i])) return true;
    return w[0] && !w[1];           /* NOV3FIX3: a single letter beside other words ("gradient of C") names nothing */
}

/* NOV0FIX2: a query of several words (the space is the DOT key, as ALPHA DOT types one): the score is
   the worst of the words that name something. NOV2FIX3: a word that misses no longer fails the query
   ("equation of the tangent"): each one missing puts the item a step (MISS) lower */
#define MISS 8
#define MISSES 6
/* OPT1: the query's words, split and checked against the filler list once per query (words_score was
   asked for every item and screen, and split the query twice each time) */
static struct { char q[80]; int n; char w[40][32]; } wq;   /* (zero: the query "", which has no words) */
static void words_split(char const *q)
{
    if(!strcmp(wq.q, q)) return;
    int named = 0, k = 0;
    static char w[40][32];
    static bool stop[40];
    for(char const *p = q; *p && k < 40; ) {
        while(*p == ' ') p++;
        int n = 0;
        while(p[n] && p[n] != ' ') n++;
        if(!n) break;
        int m = n > 31 ? 31 : n;        /* (a longer word goes on as the next one, as before) */
        memcpy(w[k], p, m); w[k][m] = 0;
        p += m;
        stop[k] = stop_word(w[k]);
        named += !stop[k++];
    }
    wq.n = 0;
    for(int j = 0; j < k; j++)
        if(!named || !stop[j]) memcpy(wq.w[wq.n++], w[j], 32);
    snprintf(wq.q, sizeof wq.q, "%s", q);
}
static int words_score(int (*one)(int, char const *), int i, char const *q)
{
    int worst = -1, all = 0, hit = 0;
    words_split(q);
    for(int j = 0; j < wq.n; j++) {
        all++;
        int s = one(i, wq.w[j]);
        if(s == 255) continue;
        hit++;
        if(s > worst) worst = s;
    }
    if(!hit || all - hit >= MISSES) return 255;
    return (all - hit) * MISS + worst;
}

/* PFIX4: setup screens and hints found by topic words (not Catalog items): EXE opens the form (Formula
   Solver, Calculate's TOOLS forms), types a hint's keys (cot x = 1/tan x: no key), or says where the screen is.
   G3a: SC_TOPIC says where (or gives the fact) like SC_SAY, but is listed with the screens that open, ahead of
   typed commands found only by a keyword (PLAN rule 2: SIGNIFICAN finds Hypothesis Test before binomtest()) */
enum { SC_FORM, SC_CALC, SC_TYPE, SC_SAY, SC_EQN, SC_APP, SC_LINES, SC_TRIG, SC_AREA, SC_TOPIC };     /* NOV3FIX3: SC_AREA Area */     /* NOV3FIX1: SC_TRIG Trig Solve */     /* NOV0FIX2: SC_EQN Numerical Methods' screen a, SC_APP Recursion; NOV2FIX3: SC_LINES Lines and Points */
typedef struct { char const *label, *keys; int kind, a, b; char const *l2, *l3; } cat_screen_t;
static cat_screen_t const screens[] = {
    /* NOV2FIX3: coordinate geometry (Equation > Lines and Points), first for the question's words */
    { "Lines and Points  Equation", "midpoint mid point points coordinates closest nearest y x axis axes intercept intercepts "
      "intersect intersects intersection meet meets perpendicular bisector distance line lines parallel gradient straight",
      SC_LINES, 0, 0, 0, 0 },
    /* NOV3FIX3: the region between a curve and a line or the x-axis (AQA 7357/1 Jun21 Q10b "area of the shaded region") */
    { "Area  Equation", "area areas shaded region enclosed bounded under", SC_AREA, 0, 0, 0, 0 },
    /* NOV3FIX3: a term by its number ("ninth term"): both series have an nth term */
    { "Arithmetic Series  Formula Solver", "arith arithmetic series sequence progression ap nth term terms sum common difference "
      "second third fourth fifth sixth seventh eighth ninth tenth", SC_FORM, XF_PURE, 0, 0, 0 },
    { "Geometric Series  Formula Solver", "geom geometric series sequence progression gp ratio sum to infinity nth term terms "
      "second third fourth fifth sixth seventh eighth ninth tenth", SC_FORM, XF_PURE + 1, 0, 0, 0 },
    { "Binomial  Expansions", "binomial expansion expand coefficient term binterm ascending powers independent", SC_CALC, 1, 0, 0, 0 },     /* NOV1FIX2: binterm's job; crif1: "term independent of x" (PR #28 kept binterm() under it) */
    { "Small Angles  Expansions", "small angle angles approx approximation approximate smallangle", SC_CALC, 1, 3, 0, 0 },
    /* NOV3FIX1: the Trig Solve screen, not trigsolve() (AQA 7357/1 Jun21 Q8b: "solve ... in the interval") */
    { "Trig Solve  Equation", "solve trig trigonometric trigonometry interval sin cos tan theta trigsolve",
      SC_TRIG, 0, 0, 0, 0 },
    { "Sign Change  Equation", "sign change root interval lies between locate signchange", SC_EQN, 0, 0, 0, 0 },
    { "Fixed-Point Iteration  Equation", "fixed point iteration iterative cobweb staircase converge root fixedpt", SC_EQN, 2, 0, 0, 0 },
    { "Newton-Raphson  Equation", "newton raphson iteration iterative root", SC_EQN, 1, 0, 0, 0 },
    { "Trapezium Rule  Equation", "trapezium trapezoidal rule estimate ordinates strips trap", SC_EQN, 3, 0, 0, 0 },
    { "By Parts  Integration", "parts integration by integrate", SC_CALC, 0, 1, 0, 0 },
    { "By Substitution  Integration", "substitution integration integrate", SC_CALC, 0, 0, 0, 0 },
    { "Show That  (Start, Target)", "show that prove hence showthat", SC_CALC, 2, 0, 0, 0 },
    /* NOV2FIX3: named for what they take (two entries were both "Tangent, Normal") */
    { "Tangent to y=f(x)", "tangent normal gradient line equation curve", SC_SAY, 0, 0,
      "Graph&Table, Graph tab: TOOLS >", "Sketch > Tangent Line" },
    { "Tangent: parametric curve", "tangent normal parametric gradient", SC_SAY, 0, 0,
      "Graph&Table, a Param row: TOOLS >", "dy/dx, At T=: Tangent, Normal" },
    { "Composite gf(x)  Function tab", "composite composition gf fg function of", SC_SAY, 0, 0,
      "Graph&Table, Function tab: TOOLS >", "Composite (here: compose()" },
    { "Range  Graph Solve", "range set of values", SC_SAY, 0, 0,
      "Graph&Table, Graph tab: TOOLS >", "Graph Solve > Range" },
    { "Sequence Behaviour  Recursion", "convergent divergent periodic increasing decreasing oscillating behaviour sequence recurrence consecutive term terms", SC_APP, 0, 0, 0, 0 },
    /* NOV0FIX1: they type the function (fields and Calculate read cosec, sec, cot), no longer 1÷sin( */
    { "cot()  1\xb9tan x", "cot cotangent", SC_TYPE, 0, 0, "cot(", 0 },
    { "sec()  1\xb9" "cos x", "sec secant", SC_TYPE, 0, 0, "sec(", 0 },
    { "cosec()  1\xb9sin x", "cosec csc cosecant", SC_TYPE, 0, 0, "cosec(", 0 },
    /* G3a: AQA Paper 3's words (no moment, product, coefficient, independent: Paper 1/2 and mechanics use them).
       Jun19 Q16(c) "with reference to the 10% significance level": what the level means (x_statnotes' T_LEVEL) is on
       this form's TOOLS > Which Test? pages, with no data (a question with no numbers), as well as on a result's
       Assumptions. "level: TOOLS > Which Test?" is too wide. No error, chance, type keys */
    { "Hypothesis Test", "significance level evidence investigate", SC_TOPIC, 0, 0,
      "Statistics, Setup tab: top row >", "Hypothesis Test; level: Which Test?" },
    /* Jun25 Q17(b) "find the variance" of a data list: its Comment line gives sigma^2 and s^2. "variances" finds
       VARIANCE too, above dtable() and cpdf() (help keys); VAR..VARIA already list the row by its label.
       Jun25 Q18(a): quartiles a, b of a Normal model and no data, so the Comment is out of reach: the line says
       what the IQR is (b - a = 1.62). "Results" moves up a line to make room */
    { "Mean, SD, quartiles  1-Variable", "standard deviation variances median interquartile iqr outliers", SC_TOPIC, 0, 0,
      "Statistics: data in List 1, Results:", "TOOLS > Comment;  IQR = Q3 - Q1" },
    /* Jun22 Q11: N(14, 0.35) gives the variance second, so the SD is root 0.35, not 0.35. No room left for
       "Distribution > Normal": the label names the app. Above the sums row: STANDARD, DEVIATION (the question's
       only words) list both, and equal scores keep this order, so DOWN EXE opens this row, not the sums */
    { "Normal  Distribution", "normally distributed distribution standard deviation", SC_TOPIC, 0, 0,
      "N(\xe6\x4b, \xe6\x51\xe5\xc2): \xe6\x4b = mean, \xe6\x51\xe5\xc2 = variance,", "\xe6\x51 = standard deviation = \x86(2nd)" },
    /* Nov21 Q18(a)(i) "equal to 372", Jun23 Q14(a) "not equal to", Jun19 Q17(b)(i) "P(X not= 35)": 0 and 1 were only
       on Normal's TOOLS > Conditions, and Jun19 Q17(a), Nov21 Q18(b) need its Find items: all found by browsing. The
       row above has no room, so a second row, which NORMAL lists second. The label has no letter first (N keeps
       integrate() on page 1), no single letter (X: cexample()), mu, sigma (E6 4B, E6 51 read as K, Q) or "and", so
       the facts go on the lines. NOTEQUAL (No Match before) finds it alone; EQUAL only inside the key word, so it
       lists the row last and keeps dsolve() on page 1.
       Nov20 Q17(a)(i) "is normally distributed ... P(X not= 8)": NORMALLY, the stem's word, listed only the row above.
       Glued to "notequal", so it is found inside the key word and listed last (second under NORMALLY); as a word of its
       own, NORM, NORMA, NORMAL (its first letters) would move this row up above Casio's Norm() rows */
    { "=, \x11: Normal TOOLS", "notequalnormally", SC_TOPIC, 0, 0,
      "Conditions: P(X=a) = 0, P(X\x11" "a) = 1", "Find \xe6\x4b and \xe6\x51; Find x, P, \xe6\x4b or \xe6\x51" },
    /* Jun22 Q18(c): sums given, no data for 1-Variable. Two lines only (popup_message3), so both Sxx forms share one.
       Jun24 Q14(b): sigma, divide by n, as both mark schemes do (400 only; Jun22's 0.265 is root(2.81/40), /39 allowed).
       No "unbiased" key: that is Sxx/(n-1), and no room is left to say so */
    { "Mean, SD from sums", "estimates summarised summary sums sxx standard deviation", SC_TOPIC, 0, 0,
      "\xc2 = \xe5\x51x \xb9 n,  \xe6\x51 = \x86(Sxx \xb9 n)", "Sxx = \xe5\x51(x-\xc2)\xe5\xc2 or \xe5\x51x\xe5\xc2 - (\xe5\x51x)\xe5\xc2 \xb9 n" },
    /* Jun19 Q17(c): "no more than 3 in a batch of 13" never names the binomial. Its count words find the row, and
       line 1 says when it applies (x and n as the form and Conditions name them). The words are only inside a key
       word, glued to "binomial" (its prefixes already find the label): as words of their own they would push Paper
       1/2 commands off N, NO, AT, BA. No atleast (#46's row), independent, number, probability, sample. No room for
       "no more than a: X<=a" or a "How many of n" line beside the location and the Conditions route.
       Nov21 Q11, Jun24 Q15(a)(b), Jun19 Q13(a): "X ~ B(n, p)" and its mean and variance, no other word. MEAN lists the
       row after 1-Variable and the sums row (equal scores keep this order; rmsval() leaves MEAN's page), B fourth.
       No "variance": a key word is found by its first 4 letters, so VARI, VARIA listed this row too, and on the real
       OS (Casio's Variance(), Population Variance) VARIA's frequencies row left the page. Conditions has both, and
       the way back to p. "Mean, variance, assumptions: TOOLS > Conditions" is too wide for one line, so the label
       names the app, as the Normal row's does.
       Nov20 Q18(a): "boxes of 30", "exactly 5", "fewer than 15", "at least 20", the binomial not named: glued to "binomial"
       too, so EXACTLY, FEWERTHAN, BOXES (No Match before) list it, and last: ATLEAST keeps #46's row first, FEWER solve(),
       BOX the Box plot row */
    { "Binomial  Distribution", "assumption binomialnomorethanatmost binomialbatches binomialexactlyfewerthanatleast binomialboxes "
      "distribution mean", SC_TOPIC, 0, 0,
      "x out of n. Its TOOLS > Conditions:", "mean, variance, assumptions" },
    /* Nov21 Q16 "The discrete random variable X has the probability function", Jun23 Q15(b) "the probability
       distribution": the screen for both is Distribution's 9th row, found only by browsing; DISCRETE listed only the
       typed dtable(). DISCRETE now lists this row first, DISTRIBUTI third (after Normal, Binomial). No "Table" in the
       label: TABLE would list it second, and on the real OS (Casio's Table Results) push the "1 = P(A) + P(A')" row off
       TABLE's page, so line 1 names the row. "random", "variable" only inside the key word (RANDOMVARI, No Match before,
       finds it; RANDOM, VARIABLE only add it last). No probability, function: PROBABILIT keeps its page (Casio's
       Probability rows on the real OS), FUNCTION its Paper 1 rows. Two letters: #100's equations, then Simultaneous */
    { "Discrete  Distribution", "discreterandomvariable", SC_TOPIC, 0, 0,
      "Its 9th row, Discrete (Table):", "x and P(X=x) (letters: k, or c and k)" },
    { "Sampling methods", "sample quota stratified systematic opportunity cluster", SC_TOPIC, 0, 0,
      "Statistics, List Editor: TOOLS >", "Sampling (the last row)" },
    /* facts with no screen that shows them without data (Jun23 Q10, Q11). Jun25 Q13: which scatter diagram has
       r = 0.47 needs the sign (rising) and the size (not near 1: scattered), so both ends of the spread are named.
       "scatter" only inside a word: SCATTER finds the row, SC and SCA keep vangle() first. No diagram, product,
       moment, coefficient, positive, negative: they lead to Paper 1/2 routes. Jun19 Q10 picks moderate or strong for
       crosses in a line: "strong" beside the picture it names (the 2-Variable Comment's word for |r| >= 0.7). "Near"
       stays: without it only r = 1 or -1 would read as strong. No room for moderate's 0.4 */
    { "Correlation r (pmcc)", "pmccscatter", SC_TOPIC, 0, 0,
      "r is -1 to 1 only; r>0: rise, r<0: fall", "Near 1, -1: strong (line); 0: scattered" },
    /* Jun19 Q14(b): 14 with back trouble and 38 with stress among 50 teachers can't be exclusive. That turns on what
       0 means: nobody in both (the counts row's "number in both"), so 14 + 38 = 52 people, more than the 50 */
    { "Mutually exclusive", "", SC_TOPIC, 0, 0,
      "P(A and B) = 0: none in both", "P(A or B) = P(A) + P(B)" },
    { "Conditional: P(A given B)", "", SC_TOPIC, 0, 0,
      "P(A given B) = P(A and B)\xb9P(B)", "A, knowing that B has happened" },
    /* Jun22 Q16(c), Q18(b)(iii). "Independent" in the label, not the keys: INDEPENDE lists this row first and
       binterm() (Paper 1's "term independent of x") next. No "Both:" on the rule: BOTH also finds this row for
       "A or B or both", where multiplying is wrong.
       Jun19 Q13(c)(i): "at least 5 times on each of the 5 days" is the day's 0.745 multiplied five times (0.229), so
       the rule goes on past two events and EACH finds it. "each" only inside a key word, after "both" (B..BOTH find
       the row as before): as a word of its own, EA would list the row first and push linmodel() off page 1. No
       "every" (Jun22 Q15's every 100th: sampling), "consecutive" (Paper 1/2's integers, terms) or "day" */
    { "Independent events", "botheach", SC_TOPIC, 0, 0,
      "P(A and B) = P(A) \xa9 P(B), and so on", "If not equal: not independent" },
    /* Jun22 Q18(d): x_statnotes' Compare words (C_AVG, C_VAR) without the two data lists they need. "Bigger"
       says which group goes where; no "range" on the line: the mark scheme refuses a comparison that has it.
       Nov20 Q12(a): a box plot has no mean or SD, and that mark scheme takes the median and IQR (or range) only: Med is
       the Box plot row's word, and Q3-Q1 gives the IQR from the plot. "spread" is that question's word (Jun22, Jun24
       and Jun25 take it too); "or median" is too wide. "central tendency" only inside a key word: TENDENCY (No Match
       before) finds the row, CENTRAL lists it after circle() and circle3() */
    { "Compare two groups", "comparison comparecentraltendency varied variation spread consistent average", SC_TOPIC, 0, 0,
      "Bigger mean/Med: higher on average", "Bigger SD/IQR (Q3-Q1): more spread" },
    /* Jun22 Q12: a box plot's shape, x_statnotes' skew rule (C_SKP, C_SKN, C_SKS) without the data. The label
       names all five lines: told only Q1, Med, Q3, a novice can take them as the first three numbers */
    { "Box plot: min, Q1, Med, Q3, max", "skewed skewness symmetrical whisker shape boxplot", SC_TOPIC, 0, 0,
      "Q3-Med > Med-Q1: positive skew", "<: negative skew, =: symmetrical" },
    /* Jun22 Q15(a): "identify the population". It names the list the sample is taken from, so the answer has the
       question's list in it: the mark scheme needs "adults on the electoral register", not "adults in the town" */
    { "Population (census: all of it)", "frame", SC_TOPIC, 0, 0,
      "Whole group the sample is from:", "all ___ on the list (sampling frame)" },
    /* Jun22 Q16(b)(i), (c): a table of counts gives no P(C) until it is divided by the total; with the Independent
       events row this makes 153/240 x 45/240 against 21/240. "both" names the table's "C and T" column.
       Jun25 Q19(b): on a Venn diagram P(X) is every number inside circle X (0.27 + 0.11 = 0.38): "all of A". Not
       "whole circle": Jun22's "cat only" is one region (101, not 153); not "added up": on Jun22's table C is 153.
       Jun19 Q14: a teacher can have several issues or none, so the table adds to 114, not the 120 teachers (Jun22's to
       386, not 240): the total counts everyone once. "number in" goes to make room (line 2 has none); "total" stays,
       so a table or Venn of probabilities still takes 1 from the "1 = P(A) + P(A')" row */
    { "Probability from counts (table)", "chosen random total", SC_TOPIC, 0, 0,
      "P(A) = all of A \xb9 total (everyone)", "P(A and B) = number in both \xb9 total" },
    /* Jun23 Q13: two coins, put back. "At least one" is 1 - none, "same type" is the two "both" cases added, and the
       coin put back is why both A is P(A) x P(A) (the mark scheme's 0.2 x 0.2): 0.04 + 0.64 = 0.68, 1 - 0.64 = 0.36.
       Three facts, two lines: the at-least rule goes in the label, which still starts "At least 1" (A, AT, LEAST keep
       it where it was); "Put back" stays on the product, which is wrong for picks not put back. Keys: the phrases
       typed without spaces (search takes letters only). "1", and no "one", "no" or "both" as words: ONE stays the
       "one-to-one" route to inverse() (Paper 1/2), NO and BOTH keep their pages. REPLACE was the critique's word;
       BACK (the question's) finds it only inside "putback", so PLACES keeps Casio's decimal places row */
    { "At least 1 = 1 - P(none); same type", "atleast sametype replace replacement putback", SC_TOPIC, 0, 0,
      "Same type: P(both A) + P(both B)", "Put back: P(both A) = P(A) \xa9 P(A)" },
    /* Nov20 Q13(c): "three different teachers", 109 of 200 secondary: picks kept out, so 109/200 x 108/199 x 107/198
       (the mark scheme refuses (109/200)^3, the put-back line's). After the row above, so equal scores keep it and the
       counts row first (CHOSEN: counts, then this). The label starts with a digit and has no "not", "back", "different"
       or "ones": they would push integrate() (N), implicit() (DIFFEREN) and paramdiff() (DIFFERENT) off page 1, and
       list it above fnrange() (NOT), the put-back row (BACK) and leastn() (ONE). "different" goes on line 1, with what
       a and n are; three factors, so the third pick is not left to the dots. No "notputback" key: PUT BACK would lose
       the put-back row */
    { "2+ picks without replacement", "chosen withoutreplacement", SC_TOPIC, 0, 0,
      "Different ones, a of n are A: P(all A)", "= a\xb9n \xa9 (a-1)\xb9(n-1) \xa9 (a-2)\xb9(n-2)..." },
    /* Jun24 Q13, Q18(a): (A u C) n B, P[(G n H)'], P(H | G') give no word to search. Casio's own cap and cup (E6 C4,
       E6 C3), as the paper prints them; in words they lead to the counts and Conditional rows (0.79, 7/61). No
       intersection, not, set, notation (vmeet(), fnrange(): Paper 1/2) or region (binomtest()) in the keys, and no
       shaded, diagram (Paper 1/2's area questions). "events" only inside a word: EVENT finds it after Independent
       events, and EVEN (Paper 1's odd/even proofs) keeps nproof() above it */
    { "\xe6\xc4 \xe6\xc3 ' |  Venn symbols", "union complement probabilityevents", SC_TOPIC, 0, 0,
      "A\xe6\xc4" "B: A and B (both);  A\xe6\xc3" "B: A or B", "A': not A;  P(A|B): P(A given B)" },
    /* Nov21 Q14: P(A n B) = 0.1, P(A' n B') = 0.2, P(B) = 2P(A), find P(A). Mutually exclusive's "P(A or B) = P(A) + P(B)"
       is only the P(A and B) = 0 case; nothing said "neither". Line 2 is written to put the given in: 1 - 0.2 = 0.8 =
       P(A) + 2P(A) - 0.1. The cup first: a letter first (P, A, N, E) would list it above Paper 1 commands. "events" only
       inside a key word, as the Venn row: EVENTS lists it third, EVEN keeps nproof() second. No "and" or "not" in the
       label (AND, NOT: Paper 1/2 pages); its "or" lists it first for OR, whose rows only have "or" inside their names */
    { "\xe6\xc3: P(A or B), neither", "neither union addition twoevents", SC_TOPIC, 0, 0,
      "P(A or B) = P(A) + P(B) - P(A and B)", "P(A or B) = 1 - P(A' and B'): neither" },
    /* Jun24 Q12: a frequency table typed as data gives IQR 4 (a printed wrong choice), not 3. Casio's Setup row and
       choice by name; the 1-Variable row above it says "data in List 1". The label starts with a digit: "Frequency"
       first would top F (factor(), fnrange(): Paper 1). "interquartile" only inside a word: INTERQUART, QUARTILE list
       it after 1-Variable, and IN..INTER (integrate(), binterm(), fnrange() on the way) keep their page */
    { "1-Variable: frequencies in List 2", "frequency iqrinterquartile iqr", SC_TOPIC, 0, 0,
      "Setup tab: 1Var Freq > List > 2,", "then Results tab: TOOLS > Comment" },
    /* Jun24 Q18: a table of probabilities read with the counts row needs its total, 1, and (a)(ii)'s 1 - 0.21 needs
       P(A') = 1 - P(A). No room on the counts or Venn rows. The label starts with a digit and "table" is only inside
       a word: PROBABILIT, TABLE list it third, and P, PR, PRO, TA (partfrac(), Show That, statpts(): Paper 1) keep
       their page. Jun25 Q19: a Venn diagram of probabilities adds to 1 too (a Venn of counts adds to the total, so
       "Probabilities" leads the line) */
    { "1 = P(A) + P(A')", "probabilitytable", SC_TOPIC, 0, 0,
      "Probabilities (table, Venn) add to 1,", "so P(A') = P(not A) = 1 - P(A)" },
    /* Jun25 Q16: a histogram with no scale (340 people; how many from 3 to 5 km, 340 x 19 / 34 = 190; why only an
       estimate; the skew; why density). SC_SAY, not SC_TOPIC: listed after the commands, so H (showthat(), factorthm()),
       DEN, FR, G, N, TO, W keep their page; nothing else matches HISTOGRAM, WIDTH, GROUPED, so the rows still come first.
       No area, estimate, interval, range (Paper 1/2 routes, the sums row), and no "class": CLA would list it above
       Maclaurin Expansions. With no scale, "area" gives the novice nothing to measure: the grid squares inside the bars
       are the mark scheme's own unit (34 in all, 19 from 3 to 5 km); "squares" alone could mean the whole grid column */
    { "Histogram: frequency density", "widths skewed skewness", SC_SAY, 0, 0,
      "Used as the class widths differ", "Long tail on the left: negative skew" },
    { "Histogram: number from a to b", "grouped", SC_SAY, 0, 0,
      "= total \xa9 bar squares a to b \xb9 all", "An estimate: exact values unknown" },
};
#define NSCREENS (int)(sizeof screens / sizeof *screens)
#define SCREEN0 0xF000                      /* found[] holds SCREEN0 + s for a screen */
#define SETROW0 0xE000                      /* SET2: ... and SETROW0 + i for a setting (settings_search_*) */
#define NSETROWS 128
bool catalog_fields;                        /* UX8: a search from a setup field: commands only, no screens */
bool catalog_go_home;                       /* PFIX4: a screen opened from search was left with HOME */
bool catalog_area_pick;                     /* NOV1FIX3: the last pick came from an "area" search */
/* crif1: the topic rows (SC_TOPIC, Criftal's AQA Paper 3 rows, G3a) were written for the public tree's plain
   matcher: a label's words as typed (no stems: GROUPED is not "groups"), keys of words run together
   ("probabilityevents", "probabilitytable") found inside them */
static int plain_in(char const *s, char const *q)
{
    int ql = (int)strlen(q), best = 0;
    for(int i = 0; s[i] && best < 3; i++) {
        int k = 0;
        while(k < ql && s[i + k] && (s[i + k] | (s[i + k] >= 'A' && s[i + k] <= 'Z' ? 32 : 0)) == q[k]) k++;
        if(k < ql) continue;
        int v = i == 0 ? 3 : !word_char(s[i - 1]) ? 2 : 1;
        if(v > best) best = v;
    }
    return best;
}
static int topic_score(int s, char const *q)
{
    char const *l = screens[s].label, *keys = screens[s].keys;
    int ql = (int)strlen(q), w = plain_in(l, q), v = find_in(keys, (int)strlen(keys), q, true);
    if(ql <= 2 && w < 3 && !find_in(l, (int)strlen(l), q, true)) w = 0;     /* two letters (TA, PR): the label's start or a whole word (SD) */
    if(w == 1 && ql < 4) w = 0;
    if(v >= 2 || w == 3) return 0;     /* a key word: ahead of a typed command named by it (MEDIAN: 1-Variable, then Median()) */
    bool in = false;                   /* run together: 4 letters at its start are a key word (PROB; PRO keeps its page), inside it low (EVENT) */
    for(char const *k = keys; *k && ql >= 3; ) {
        while(*k == ' ') k++;
        int n = (int)strcspn(k, " ");
        if(ql >= 4 && n >= ql && !strncmp(k, q, ql)) return 0;
        for(int j = 1; j + ql <= n; j++) if(!strncmp(k + j, q, ql)) in = true;
        k += n;
    }
    return w >= 2 ? 1 : w || in ? 5 : 255;
}
static int screen_score1(int s, char const *q)
{
    if(screens[s].kind == SC_TOPIC) return topic_score(s, q);
    /* NOV3FIX3: the name only, never the category after it ("Formula Solver", "Equation") */
    char const *l = screens[s].label, *cat = strstr(l, "  ");
    int v = find_in(screens[s].keys, (int)strlen(screens[s].keys), q, true), w = find_in(l, cat ? (int)(cat - l) : (int)strlen(l), q, false);
    return w == 3 ? 0 : v >= 2 || w >= 2 ? 1 : v || w ? 5 : 255;   /* 0: the label starts with q, as a command's name would */
}

/* How well item i answers q. 0: its text starts with q; 1, 2: a later word
   of it does, or q is inside it; 3: a word of its category name starts with
   q; 4: a keyword does; 5, 6: inside the name, inside a keyword; 255: no */
#define SCORES 7
static int search_score1(int i, char const *q)
{
    int open, v = find_in(item_label(i), typed_len(i, &open), q, false), h = help_of(i);
    if(v) return 3 - v;
    char const *name = item_name(i);
    int w = name ? find_in(name, (int)strlen(name), q, false) : 0;
    int k = h >= 0 ? find_in(help_keys(h), (int)strlen(help_keys(h)), q, true) : 0;
    return w >= 2 ? 3 : k >= 2 ? 4 : w ? 5 : k ? 6 : 255;
}
static bool query_has(char const *q, char const *words);
static int screen_score(int s, char const *q)
{
    int r = words_score(screen_score1, s, q);
    /* NOV3FIX1: Trig Solve for "solve" without a trig word: after the general solvers (x²-5x+6=0 is not its job) */
    if(screens[s].kind == SC_TRIG && r != 255 && *q
       && !query_has(q, "trig trigonometric trigonometry interval sin cos tan theta sec cosec cot trigsolve"))
        r += MISS;
    /* NOV4FIX1: "consecutive" is Sequence Behaviour's word only beside "terms" (not "consecutive days": AQA Jun20 Q8b) */
    if(screens[s].kind == SC_APP && r != 255 && query_has(q, "consecutive") && !query_has(q, "term terms")) r += MISS;
    /* (a command's letters typed, TRIGE for trigexact(): the command first, not "Trig" by its stem) */
    if(screens[s].kind == SC_TRIG && r != 255)
        for(char const *p = q; *p; ) {
            while(*p == ' ') p++;
            int n = 0;
            while(p[n] && p[n] != ' ') n++;
            if(n > 4 && !strncmp(p, "trig", 4) && strncmp(p, "trigsolve", n) && strncmp(p, "trigonometr", n < 11 ? n : 11)) { r += MISS; break; }
            p += n;
        }
    return r;
}
static int search_score(int i, char const *q) { return words_score(search_score1, i, q); }

/* SET2: how well setting i answers a word of q: 0 its name starts with it, 1 a later word of the
   name does, 2 one of its words (settings.c) is it, 3 the word is "setting" or "option", 4 inside
   its name (3 letters or fewer); 255 no */
static int set_score1(int i, char const *q)
{
    /* (whether the word is "setting" or "option" is the same for every row: worked out once a word) */
    static char const any[] = "setting settings option options";
    static char last[32];
    static bool any_hit;
    if(strncmp(last, q, sizeof last)) {
        snprintf(last, sizeof last, "%s", q);
        any_hit = find_in(any, (int)sizeof any - 1, q, true) >= 2;
    }
    char const *l = settings_search_label(i), *k = settings_search_keys(i);
    int w = find_in(l, (int)strlen(l), q, false);
    if(w >= 2) return 3 - w;
    if(*k && find_in(k, (int)strlen(k), q, true) >= 2) return 2;
    if(any_hit) return 3;
    return w ? 4 : 255;
}

/* NOV0FIX2: the tool a question's words mean, listed first for them (dy/dx, chain rule: diff) */
static struct { char const *label, *words; } const leads[] = {
    { "diff()", "dy dx chain product quotient rule derivative differentiate differentiation" },
    /* NOV4FIX2: a question's inequality words (AQA 7357/1 Jun20 Q8b "exceeds 14", Q4b "the inequality") */
    { "solve()", "exceeds exceed exceeding exceeded inequality inequalities more greater less fewer below above than" },
};
static int lead_one(int l, char const *q)
{
    return strlen(q) >= 2 && find_in(leads[l].words, (int)strlen(leads[l].words), q, false) >= 2 ? 0 : 255;
}
static bool searchable(int i)
{
    if(cat_nosearch[i >> 3] >> (i & 7) & 1) return false;
    if(adv_hidden(i)) return false;         /* GIAC1 */
    /* NOV3FIX3: Further Maths (AQA A-level Maths only): typable, never listed by search */
    static char const *const fm[] = { "cis(", "cisbin(", "induct(", "rootpat(", "mdet(" };
    char const *l = item_label(i);
    for(unsigned k = 0; k < sizeof fm / sizeof *fm; k++) if(!strncmp(l, fm[k], strlen(fm[k]))) return false;
    return true;
}

/* EX1: a question's word whose tool would otherwise come below a command that only has the word inside its
   name ("area under the curve": parea() matched "area" first): the item to list first */
static struct { char const *word, *item; } const topic_first[] = { { "integral", "integrate()" } };    /* NOV3FIX3: "area": the Area screen */
/* NOV3FIX2: every word given: "gradient of the curve" (an equation in x and y, AQA 7357/1 Jun21 Q12a) lists implicit()
   first; "gradient of C" (a parametric C) does not */
static struct { char const *words, *item; } const topic_all[] = { { "gradient curve", "implicit()" } };

/* NOV2FIX3: items kept out of searches whose words mean another tool: the 3D vector tools out of the 2D
   words (Lines and Points answers them; a vector word keeps them), linmodel() out of "intercept", the
   integral template out of "area" (integrate() answers it), the list and spreadsheet sums out of "sum" */
static struct { char const *words, *items, *keep; } const hide[] = {
    { "closest nearest perpendicular bisector distance line lines intersect intersects intersection meet meets "
      "parallel point points midpoint mid axis intercept coordinates", "vdist( vmeet( vpar( vpgram(",
      "vector vectors plane planes 3d skew direction position" },
    { "intercept intercepts", "linmodel(", "log model linear" },
    /* NOV3FIX3: the Area screen answers these; a word for integrating keeps them */
    { "area areas shaded region enclosed bounded", "integrate( parea( \xe6\xbb(", "integrate integral integration integrating parametric" },
    /* NOV3FIX3: the stats lane out of the pure words (binomtest's critical region) */
    { "shaded enclosed bounded area areas axis axes curve", "binomtest(", "critical hypothesis test binomial significance" },
    { "sum sums", "Sum( CellSum(", "list lists cell cells spreadsheet" },
    /* NOV4FIX2: zsolve() is Further Maths (z and z*): typable, not under "solve"; Min()/Max() (of a list) under FMin/FMax */
    { "solve solves solving solution solutions", "zsolve(", "complex conjugate" },
    { "minimum maximum min max", "Min( Max(", "list lists" },
    /* NOV4FIX3: the Arithmetic Series form takes a Σ ("the sum of this series", AQA 7357/1 Jun20 Q10b): not
       sumseries() (the sum alone) or seriesx() under "series"; an expansion word keeps seriesx() */
    { "series", "sumseries( seriesx(", "expansion expansions expand binomial maclaurin" },
};
/* a word of q (filler words aside) is one of words */
static bool query_has(char const *q, char const *words)
{
    char w[32];
    for(char const *p = q; *p; ) {
        while(*p == ' ') p++;
        int n = 0;
        while(p[n] && p[n] != ' ') n++;
        if(!n) break;
        if(n > 31) n = 31;
        memcpy(w, p, n); w[n] = 0;
        p += n;
        if(!stop_word(w) && find_in(words, (int)strlen(words), w, true) >= 2) return true;
    }
    return false;
}
#define NHIDE (int)(sizeof hide / sizeof *hide)
static bool hide_on[NHIDE];                 /* the rules this query sets off (search_fill) */
static bool hidden(int i)
{
    for(int h = 0; h < NHIDE; h++) {
        if(!hide_on[h]) continue;
        char const *l = item_label(i);
        for(char const *p = hide[h].items; *p; ) {
            char const *e = strchr(p, ' ');
            size_t n = e ? (size_t)(e - p) : strlen(p);
            if(!strncmp(l, p, n)) return true;
            p += n;
            while(*p == ' ') p++;
        }
    }
    return false;
}

/* NOV2FIX3: a word of q (3 letters or more, filler aside) starts topic word t ("are", "area": area) */
static bool topic_word(char const *q, char const *t)
{
    for(char const *p = q; *p; ) {
        while(*p == ' ') p++;
        int n = 0;
        while(p[n] && p[n] != ' ') n++;
        if(!n) break;
        char w[32];
        int k = n > 31 ? 31 : n;
        memcpy(w, p, k); w[k] = 0;
        p += n;
        if(k >= 3 && !stop_word(w) && !strncmp(t, w, k) && (size_t)k <= strlen(t)) return true;
    }
    return false;
}

/* The items that answer q, best first; equally good: CG100+'s commands, then All's lists in their order */
static int search_fill(char const *q, uint16_t *found)
{
    static uint8_t score[CAT_ITEMS];
    static int ss[NSCREENS];                /* OPT1: each screen's score, worked out once (it was asked up to 90 times a screen) */
    int n = 0;
    for(int k = 0; *q && k < NSCREENS; k++) ss[k] = screen_score(k, q);
    for(int h = 0; h < NHIDE; h++) hide_on[h] = *q && query_has(q, hide[h].words) && !query_has(q, hide[h].keep);
    for(int i = 0; i < CAT_ITEMS; i++)
        score[i] = (i >= cat_letter[27] && i < CAT_ALG_FIRST) || !searchable(i) || hidden(i) ? 255 : *q ? search_score(i, q) : 0;
    for(unsigned t = 0; t < sizeof topic_first / sizeof *topic_first; t++)
        if(topic_word(q, topic_first[t].word))
            for(int i = CAT_ALG_FIRST; i < CAT_ITEMS; i++)
                if(searchable(i) && !strcmp(item_label(i), topic_first[t].item)) score[i] = 0;   /* NOV1FIX1: even when its keys need the whole word (NOV0FIX2) */
    for(unsigned t = 0; t < sizeof topic_all / sizeof *topic_all; t++) {
        bool all = true;
        for(char const *p = topic_all[t].words; *p && all; ) {
            char w[16];
            int k = 0;
            while(*p == ' ') p++;
            while(*p && *p != ' ' && k < 15) w[k++] = *p++;
            w[k] = 0;
            if(k && !topic_word(q, w)) all = false;
        }
        if(all)
            for(int i = CAT_ALG_FIRST; i < CAT_ITEMS; i++)
                if(searchable(i) && !strcmp(item_label(i), topic_all[t].item)) score[i] = 0;
    }
    /* NOV3FIX3: "gradient of C" (AQA 7357/1 Jun21 Q14a, a parametric C): the letter names the curve, and nothing
       else (single letters match nothing): paramdiff() first, as NOV3FIX2 had it */
    for(int l = 0; *q && l < (int)(sizeof leads / sizeof *leads); l++)
        if(words_score(lead_one, l, q) == 0) {
            int h = cat_help_by_name(leads[l].label);
            if(h >= 0) { found[n++] = cat_help_item[h]; score[cat_help_item[h]] = 255; }
        }
    /* NOV4FIX2: "at least" / "at most" alone (not "at least one": leastn()) is an inequality: solve() first */
    if(*q && !catalog_fields && query_has(q, "at") && query_has(q, "least most")) {
        bool other = false;
        for(char const *p = q; *p; ) {
            while(*p == ' ') p++;
            int k = 0;
            char w[32];
            while(p[k] && p[k] != ' ') k++;
            if(!k) break;
            int m = k > 31 ? 31 : k;
            memcpy(w, p, m); w[m] = 0;
            p += k;
            if(!stop_word(w) && strcmp(w, "at") && strcmp(w, "least") && strcmp(w, "most")) other = true;
        }
        int h = other ? -1 : cat_help_by_name("solve()");
        if(h >= 0 && score[cat_help_item[h]] != 255 - 1) { found[n++] = cat_help_item[h]; score[cat_help_item[h]] = 255; }
    }
    /* NOV3FIX3: a screen or a lead that has every word of the query ("quotient rule": diff, "ninth term": the
       series, "area of the shaded region": Area) is what the words mean: the ones that miss a word are not listed */
    bool whole = n > 0;
    for(int k = 0; *q && !whole && k < NSCREENS; k++)
        if((!catalog_fields || screens[k].kind == SC_TYPE) && screens[k].kind != SC_SAY && ss[k] < MISS) whole = true;   /* (a "where it is" note is no tool) */
    /* NOV3FIX3: "gradient of C" (AQA 7357/1 Jun21 Q14a, a parametric C): the letter names the curve, and nothing
       else (single letters match nothing): paramdiff() and the parametric tangent's note first, as NOV3FIX2 had them */
    int first_say = -1;
    if(*q && !catalog_fields && topic_word(q, "gradient")) {
        bool letter = false;
        for(char const *p = q; *p; p++)
            if(*p != ' ' && (p == q || p[-1] == ' ') && (!p[1] || p[1] == ' ') && *p != 'x' && *p != 'y' && *p != 'a') letter = true;
        for(int i = CAT_ALG_FIRST; letter && i < CAT_ITEMS; i++)
            if(searchable(i) && score[i] != 255 && !strcmp(item_label(i), "paramdiff()")) { found[n++] = (uint16_t)i; score[i] = 255; }
        for(int k = 0; letter && k < NSCREENS; k++)
            if(!strcmp(screens[k].label, "Tangent: parametric curve")) { found[n++] = (uint16_t)(SCREEN0 + k); first_say = k; }
    }
    /* NOV2FIX3: by how many of the query's words match (MISS steps), then as before within each */
    for(int m = 0; m < MISSES * MISS; m += MISS) {
        for(int s = m; s < m + SCORES && !(whole && m); s++) {
            /* PFIX4: screens that open here first; those that say where a screen is, after all of them */
            for(int k = 0; *q && k < NSCREENS; k++) if((!catalog_fields || screens[k].kind == SC_TYPE) && screens[k].kind != SC_SAY && s - m < 5 && ss[k] == s) found[n++] = (uint16_t)(SCREEN0 + k);
            for(int pass = 0; pass < 2; pass++)
                for(int i = pass ? 0 : CAT_ALG_FIRST; i < (pass ? CAT_ALG_FIRST : CAT_ITEMS); i++)
                    if(score[i] == s) found[n++] = (uint16_t)i;
        }
        for(int s = m; s < m + SCORES; s++)         /* the ones that only say where: after every command (a word missed too) */
            for(int k = 0; *q && !catalog_fields && k < NSCREENS; k++) if(screens[k].kind == SC_SAY && k != first_say && ss[k] == s) found[n++] = (uint16_t)(SCREEN0 + k);
    }
    for(int k = 0; *q && k < NSCREENS; k++)  /* q only inside a word (TANGENT in cotangent): last */
        if((!catalog_fields || screens[k].kind == SC_TYPE) && screens[k].kind != SC_SAY && ss[k] % MISS == 5 && (!whole || ss[k] < MISS)) found[n++] = (uint16_t)(SCREEN0 + k);
    /* SET2: every setting by its name, after everything above (so no tool moves for it), and only
       one that has every word of the query ("dark theme": Theme; "decimal places": Display) */
    int ns = *q && !catalog_fields ? settings_search_count() : 0;
    if(ns > NSETROWS) ns = NSETROWS;
    for(int s = 0; s < MISS && ns; s++)
        for(int i = 0; i < ns; i++) if(words_score(set_score1, i, q) == s) found[n++] = (uint16_t)(SETROW0 + i);
    return n;
}

static void draw_search(char const *q, uint16_t const *found, int n, int sel, int top)
{
    if(cat_under || OS_SLOW) {
        if(catalog_behind) catalog_behind();
        else os_clear();
        popup_dim();
    }
    cat_under = false;
    panel();
    char t[80];
    snprintf(t, sizeof t, "Search: %s", *q ? q : "type a name or a word");
    /* NOV0FIX2: a long query scrolls: its end stays in view, the front replaced by dots */
    for(char const *s = q; *s && os_text_width(OSF_MENU, t) > 290; ) snprintf(t, sizeof t, "Search: " DOTS "%s", ++s);
    if(*q) for(char *p = t + 8; *p; p++) if(*p >= 'a' && *p <= 'z') *p -= 32;      /* as the keys print the letters */
    int x = put_text(191 - os_text_width(OSF_MENU, t) / 2, 45, OS_BLACK, t);
    if(*q) for(int r = 0; r < 18; r++) { px(x + 1, 45 + r, OS_BLACK); px(x + 2, 45 + r, OS_BLACK); }
    if(!n) put_text(TEXT_X, ITEM0, OS_BLACK, "No Match");
    for(int k = 0; k < POP_ROWS && top + k < n; k++) {
        int i = top + k, y = ITEM0 + PITCH * k, item = found[i], open;
        bool lit = i == sel;
        if(lit) popup_row(y, true, false, false);
        else if(i + 1 != sel && k < POP_ROWS - 1) popup_row(y, false, true, false);
        if(k == 0 && !lit) popup_row(y - PITCH, false, true, false);
        if(item >= SCREEN0) snprintf(t, sizeof t, "%s", screens[item - SCREEN0].label);     /* PFIX4 */
        else if(item >= SETROW0) {
            /* SET2: a setting and where it is ("Theme  System > CG100+"); its name alone when that is too wide */
            snprintf(t, sizeof t, "%s  %s", settings_search_label(item - SETROW0), settings_search_where(item - SETROW0));
            if(44 + os_text_width(OSF_MENU, t) > (n > POP_ROWS ? 340 : 344)) snprintf(t, sizeof t, "%s", settings_search_label(item - SETROW0));
        }
        else {
        int len = typed_len(item, &open);
        char const *name = item_name(item);
        if(len > 40) len = 40;
        memcpy(t, item_label(item), len);
        snprintf(t + len, sizeof t - len, "%s%s", name ? "  " : "", name ? name : "");
        /* NOV0FIX2: a row too wide to show in full shows its name alone (Casio's own row name) */
        if(name && 44 + os_text_width(OSF_MENU, t) > (n > POP_ROWS ? 340 : 344)) snprintf(t, sizeof t, "%s", name);
        }
        label(44, y, lit ? OS_WHITE : OS_BLACK, t, n > POP_ROWS ? 340 : 344);
    }
    if(n > POP_ROWS) {
        int y0 = 68 + 126 * top / n, y1 = 68 + 126 * (top + POP_ROWS) / n - 1;
        if(y1 < y0 + 2) y1 = y0 + 2;
        for(int y = y0; y <= y1; y++) px(350, y, OS_BLACK);
        for(int y = y0 + 1; y < y1; y++) { px(349, y, OS_BLACK); px(351, y, OS_BLACK); }
    }
    dupdate();
}

bool catalog_search(cursor_t *c)
{
    static uint16_t found[CAT_ITEMS + NSCREENS + NSETROWS];
    char q[72] = "", qs[72];
    int nq = 0, n = 0, sel = 0, top = 0, picked = -1;
    bool fresh = true, capped = false;      /* NOV4FIX1: 64 letters; a word cut by the cap is not searched */
    hist_load();
    cat_under = true;
    key_wait_release();
    while(picked < 0) {
        if(fresh) {
            snprintf(qs, sizeof qs, "%s", q);
            if(capped && strchr(qs, ' ')) *strrchr(qs, ' ') = 0;
            n = search_fill(qs, found); sel = top = 0; fresh = false;
#ifdef M2_HOST
            {   /* OPT1: SIM_SEARCHLOG=1: the whole list found, on stderr (tests/opt1test.py compares it with main's) */
                extern char *getenv(char const *);
                if(getenv("SIM_SEARCHLOG")) {
                    fprintf(stderr, "SEARCH %s|%d:", qs, catalog_fields);
                    for(int i = 0; i < n; i++) fprintf(stderr, " %u", found[i]);
                    fprintf(stderr, "\n");
                }
            }
#endif
        }
        if(sel < top) top = sel;
        if(sel >= top + POP_ROWS) top = sel - POP_ROWS + 1;
        draw_search(q, found, n, sel, top);
        int k = key_wait(), l = letter_of(k);
        if(k == K_AC || k == K_BACK || k == K_CATALOG) break;
        if(k == K_DEL) { if(nq) { q[--nq] = 0; fresh = true; capped = false; } }
        else if(k == K_UP) { if(n) sel = (sel + n - 1) % n; }
        else if(k == K_DOWN) { if(n) sel = (sel + 1) % n; }
        else if(k == K_PGDOWN) { sel += POP_ROWS; if(sel >= n) sel = n ? n - 1 : 0; }
        else if(k == K_PGUP) { sel -= POP_ROWS; if(sel < 0) sel = 0; }
        else if(k == K_OK || k == K_EXE) { if(n) picked = found[sel]; }
        else if(l >= 0 && nq < 64) { q[nq++] = (char)('a' + l); q[nq] = 0; fresh = true; }
        else if(l >= 0 && !capped) { capped = true; fresh = true; }
        else if(k == K_DOT && nq && nq < 64 && q[nq - 1] != ' ') { q[nq++] = ' '; q[nq] = 0; fresh = true; }   /* NOV0FIX2: a space */
    }
    key_wait_release();
    catalog_go_home = false;
    catalog_area_pick = picked >= 0 && nq >= 3 && !strncmp(q, "area", nq < 4 ? (size_t)nq : 4);
    if(picked >= SETROW0 && picked < SCREEN0) {    /* SET2: a setting: its list or page, the row lit */
        catalog_go_home = settings_search_open(picked - SETROW0, catalog_behind);
        catalog_behind = NULL;
        return true;
    }
    if(picked >= SCREEN0) {                 /* PFIX4: a screen or a hint */
        cat_screen_t const *sc = &screens[picked - SCREEN0];
        if(sc->kind == SC_TYPE) m2_insert_string(c, sc->l2);       /* NOV0FIX1: cosec( */
        else if(sc->kind == SC_FORM) catalog_go_home = x_formula_form(sc->a);
        else if(sc->kind == SC_CALC) {
            expr_t *p = NULL;
            catalog_go_home = xq_calc_form(sc->a, sc->b, &p);
            if(p) { m2_insert_expr(c, p); m2_free(p); }
        }
        else if(sc->kind == SC_EQN) catalog_go_home = xq_num_form(sc->a);      /* NOV0FIX2 */
        else if(sc->kind == SC_APP) { recur_run(); catalog_go_home = true; }
        else if(sc->kind == SC_LINES) catalog_go_home = xq_lines_form();     /* NOV2FIX3 */
        else if(sc->kind == SC_TRIG) catalog_go_home = xq_trig_form();       /* NOV3FIX1 */
        else if(sc->kind == SC_AREA) catalog_go_home = xq_area_form();       /* NOV3FIX3 */
        else popup_message3(sc->label, sc->l2, sc->l3, catalog_behind);
        catalog_behind = NULL;
        return true;
    }
    catalog_behind = NULL;
    if(picked < 0) return false;
    hist_use(picked);
    insert_item(c, picked);
    return true;
}

bool catalog_run(cursor_t *c, int app)
{
    /* apps whose CATALOG key does nothing (Equation, Distribution, Num Ineq,
       Conic Graphs, 3D Graph, Database, Financial, Geometry, Prob Sim,
       Memory, System, Exam Mode, E-CON5), and Python, whose own is not here */
    static uint32_t const with = 1u << 0 | 1u << 3 | 1u << 4 | 1u << 6 | 1u << 9 | 1u << 10 | 1u << 13;
#ifdef M2_HOST
    /* tests: another app's Catalog from Calculate (only the popup is compared) */
    extern char *getenv(char const *);
    if(getenv("SIM_CATALOG_APP")) {
        char const *s = getenv("SIM_CATALOG_APP");
        app = s[0] - '0';
        if(s[1]) app = 10 * app + s[1] - '0';
    }
#endif
    if(!((with >> app) & 1)) return false;
    root_menu = app == 13 ? CM_BASEN : CM_ROOT;
    extra_menu = app == 6 ? CM_RECURSION : app == 10 ? CM_SHEET : -1;

    hist_load();
    nview = 0;
    for(int pass = 0; pass < 2; pass++)
        for(int i = 0; i < nhist; i++) {
            int item = hist[i] & ~PIN;
            if(((hist[i] & PIN) != 0) == (pass == 0) && (os_extras || item < CAT_ALG_FIRST) && !adv_hidden(item))
                view[nview++] = (uint16_t)item;
        }

    static level_t stack[DEPTH];
    static list_t l;
    int depth = 0;
    bool alpha = false;
    stack[0] = (level_t){ L_MENU, (uint16_t)root_menu, 0, 0 };
    cat_under = true;
    key_wait_release();
    int picked = -1;
    while(picked < 0) {
        level_t *v = &stack[depth];
        char const *part[DEPTH + 1];
        char heads[DEPTH][2];
        part[0] = os_str(0x801a204au);             /* "Catalog" */
        for(int d = 1; d <= depth; d++) {          /* each level is named by its parent's row */
            level_t const *up = &stack[d - 1];
            build(&l, up);
            if(up->kind == L_ALL && up->sel < 26) { heads[d - 1][0] = (char)('A' + up->sel); heads[d - 1][1] = 0; part[d] = heads[d - 1]; }
            else row_text(&l, up, up->sel, heads[d - 1], &part[d]);
        }
        build(&l, v);
        if(v->sel >= l.n) v->sel = 0;
        if(v->sel < v->top) v->top = v->sel;
        if(v->sel >= v->top + POP_ROWS) v->top = (uint8_t)(v->sel - POP_ROWS + 1);
        draw_list(&l, v, part, depth + 1);

        int k = key_wait(), n = l.n, sel = v->sel;
        bool enter = false;
        if(k == K_ALPHA) { alpha = !alpha; continue; }
        if(k == K_AC || k == K_CATALOG) break;
        if(k == K_BACK || k == K_LEFT) {
            if(!depth) break;
            depth--;
        }
        else if(k == K_UP) sel = (sel + n - 1) % n;
        else if(k == K_DOWN) sel = (sel + 1) % n;
        else if(k == K_PGDOWN) {
            if(sel != v->top + POP_ROWS - 1) sel = v->top + POP_ROWS - 1;
            else sel += POP_ROWS;
            if(sel >= n) sel = n - 1;
        }
        else if(k == K_PGUP) {
            sel = sel != v->top ? v->top : sel - POP_ROWS;
            if(sel < 0) sel = 0;
        }
        else if(k == K_TOOLS && v->kind == L_HIST) hist_toggle(l.ref[sel]);
        else if(k == K_OK || k == K_EXE) enter = true;
        else if(k == K_RIGHT) enter = v->kind == L_ALL || (l.ref[sel] & CAT_SUB);
        else if(v->kind == L_ALL) {                /* a letter goes to its list */
            int b = letter_of(k);
            if(b >= 0) { sel = b; enter = true; }
        }
        else {
            int b = badge_of(k, alpha);
            if(b >= 0 && b < n && b < 36) { sel = b; enter = true; }
        }
        alpha = false;
        if(k == K_BACK || k == K_LEFT) continue;
        v->sel = (uint8_t)sel;
        if(!enter) continue;
        if(v->sel < v->top) v->top = v->sel;
        if(v->sel >= v->top + POP_ROWS) v->top = (uint8_t)(v->sel - POP_ROWS + 1);

        uint16_t ref = l.ref[sel];
        level_t next = { L_MENU, 0, 0, 0 };
        if(v->kind == L_ALL) { next.kind = L_LETTER; next.id = (uint16_t)sel; }
        else if(v->kind == L_MENU && ref == CAT_HISTORY) {
            if(!nview) continue;
            next.kind = L_HIST;
        }
        else if(v->kind == L_MENU && ref == CAT_ALL) next.kind = L_ALL;
        else if(v->kind == L_MENU && (ref & CAT_SUB)) next.id = (uint16_t)(ref & ~CAT_SUB);
        else { picked = ref; continue; }
        if(depth < DEPTH - 1) stack[++depth] = next;
    }
    key_wait_release();
    catalog_behind = NULL;          /* set it anew for each call */
    if(picked < 0) return false;
    hist_use(picked);
    insert_item(c, picked);
    return true;
}

/* UX2, the Help page: CG100+'s own commands in turn (k from 0): the signature
   ("circle3(P,Q,R)") and the name its Catalog row has. False past the last. */
bool cat_help_command(int k, char *sig, int size, char const **name)
{
    for(int h = 0; h < CAT_HELP_N; h++) {
        if(cat_help_item[h] < CAT_ALG_FIRST || adv_hidden(cat_help_item[h])) continue;     /* GIAC1 */
        if(k-- == 0) {
            signature(h, sig, size, -1, NULL, NULL, 1);      /* UX6: "if you like:" before what can be left out */
            *name = item_name(cat_help_item[h]);
            return true;
        }
    }
    return false;
}
