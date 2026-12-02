/* CG100+: the VARIABLE key's menu (Alpha, Function, Vector, Matrix, List),
   as Calculate and the other apps open it on OS 02.20. Every variable is shown
   with what the shared store (vars.c) holds: the value of an Alpha variable,
   the line form of a function, vector, matrix or list.

   Keys in a list (measured on the OS): UP/DOWN (wrapping), OK/EXE; the option
   numbers 1-9, 0, then A-L on their keys without ALPHA, M-S after ALPHA;
   BACK/LEFT back to the five kinds (the kind stays lit); AC leaves the menu.
   The menu opens at Alpha every time. */
#include "os.h"
#include "eval.h"
#include "math2d.h"
#include "vars.h"
#include "osfont.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//--- Numbers in a menu row ----------------------------------------------------------

/* The digits of |v| to 15 figures, trailing zeros cut: v = 0.d1 d2... shifted
   so that d1 is worth 10^e. Returns how many there are. */
static int digits_of(double v, char *d, int *e)
{
    char t[40];
    ev_num_text(v < 0 ? -v : v, 15, '-', t, sizeof t);
    int n = 0, point = -1, lead = 0, i = 0;
    for(; t[i] && t[i] != 'E'; i++) {
        if(t[i] == '.') point = n + lead;
        else if(!n && t[i] == '0') lead++;
        else if(n < 19) d[n++] = t[i];
    }
    if(point < 0) point = n + lead;
    *e = point - lead - 1 + (t[i] ? atoi(t + i + 1) : 0);
    while(n > 1 && d[n - 1] == '0') n--;
    return n;
}

/* A number in at most width characters (the sign and point count). From 10^6
   up and under 10^-2 it is written with an exponent: in the Alpha list with
   6 figures (5 with a two-digit exponent) and the small x10; in a line form
   with what fits in 6, the exponent after the small E. Figures are cut, not
   rounded (all measured on the OS). */
static void number_text(double v, int width, char *out, int size)
{
    char d[20], t[40];
    int e, n = 0;
    if(v == 0 || v != v) { snprintf(out, size, "0"); return; }
    int nd = digits_of(v, d, &e);
    bool neg = v < 0;
    if(neg) t[n++] = (char)0x87;             /* the OS's (-), shorter than minus */
    if(e >= -2 && e < 6 && neg + (e < 0 ? 1 : e + 1) <= width) {
        if(e < 0) { t[n++] = '0'; t[n++] = '.'; for(int i = e + 1; i < 0; i++) t[n++] = '0'; }
        for(int i = 0; i < nd || i <= e; i++) {
            if(e >= 0 && i == e + 1) t[n++] = '.';
            t[n++] = i < nd ? d[i] : '0';
        }
        if(n > width) n = width;
        if(memchr(t, '.', n)) {
            while(t[n - 1] == '0') n--;
            if(t[n - 1] == '.') n--;
        }
        t[n] = 0;
        snprintf(out, size, "%s", t);
        return;
    }
    char ex[8];
    int a = e < 0 ? -e : e, ne = snprintf(ex, sizeof ex, "%d", a);
    /* figures of the mantissa */
    int m = width == 10 ? 7 - ne : width - 2 - neg - ne - (e < 0);
    if(m < 1) m = 1;
    if(m > nd) m = nd;
    while(m > 1 && d[m - 1] == '0') m--;
    t[n++] = d[0];
    if(m > 1) { t[n++] = '.'; for(int i = 1; i < m; i++) t[n++] = d[i]; }
    if(width == 10) {
        /* x10 small, with its raised minus; then superscript digits */
        t[n++] = (char)0xE6; t[n++] = (char)0xFC; t[n++] = (char)0xE6; t[n++] = e < 0 ? (char)0xFE : (char)0xFD;
        for(int i = 0; i < ne; i++) { t[n++] = (char)0xE5; t[n++] = (char)(0xC0 + ex[i] - '0'); }
    }
    else {
        t[n++] = 0x0F;
        if(e < 0) t[n++] = (char)0x87;
        for(int i = 0; i < ne; i++) t[n++] = ex[i];
    }
    t[n] = 0;
    snprintf(out, size, "%s", t);
}

void vars_value_text(double v, char *out, int size) { number_text(v, 10, out, size); }
void vars_element_text(double v, char *out, int size) { number_text(v, 6, out, size); }

//--- The rows -----------------------------------------------------------------------

enum { KIND_ALPHA, KIND_FN, KIND_VCT, KIND_MAT, KIND_LIST };
static uint8_t const kind_rows[5] = { 29, VARS_FUNCS, 27, 27, 27 };

#define TEXT_X   67
#define VALUE_R  336                /* a value's right edge */
#define LINE_W   (VALUE_R - TEXT_X) /* a row's room: longer ends in "..." */
#define DOTS     "\xE5\x94"
#define LINE_MAX 96

static void append(char *s, char const *more)
{
    if(strlen(s) + strlen(more) < LINE_MAX) strcat(s, more);
}

/* Elements v[0..n-1], comma separated, while the line can still use them */
static void elements(char *s, double const *v, int n)
{
    char t[16];
    for(int i = 0; i < n && strlen(s) < LINE_MAX - 16; i++) {
        if(i) append(s, ",");
        vars_element_text(v[i], t, sizeof t);
        append(s, t);
    }
}

/* A function memory's name, "y1", "r2", "Xt3", "X4": the row labels of
   Graph&Table (y is the OS's italic one) */
static void fn_name(int i, char *out, int size)
{
    static char const *const names[4] = { "\xE6\xF1", "r", "Xt", "X" };
    snprintf(out, size, "%s%d", names[vars_fn_attr(i).type], i + 1);
}

/* Row i's name and contents, cut to the row's width */
static void line_row(int kind, int i, char *s)
{
    s[0] = 0;
    if(kind == KIND_FN) {
        fn_name(i, s, LINE_MAX);
        append(s, ": ");
        if(!vars_fn_empty(i)) {
            char t[LINE_MAX];
            vars_fn_text(i, 0, t, sizeof t - 8);
            append(s, t);
        }
    }
    else if(kind == KIND_LIST) {
        if(i == VARS_ANS) strcpy(s, "List Ans: ");
        else snprintf(s, LINE_MAX, "List %d: ", i + 1);
        if(vars_list_len(i)) {
            append(s, "{");
            elements(s, vars_list_data(i), vars_list_len(i));
            append(s, "}");
        }
    }
    else {
        char const *pre = kind == KIND_VCT ? "Vct" : "Mat";
        if(i == VARS_ANS) snprintf(s, LINE_MAX, "%s Ans: ", pre);
        else snprintf(s, LINE_MAX, "%s %c: ", pre, 'A' + i);
        vars_mat_t const *m = kind == KIND_VCT ? vars_vct(i) : vars_mat(i);
        if(m) {
            append(s, "[");
            for(int r = 0; r < m->rows && strlen(s) < LINE_MAX - 16; r++) {
                append(s, "[");
                elements(s, m->v + r * m->cols, m->cols);
                append(s, "]");
            }
            append(s, "]");
        }
    }
    if(os_text_width(OSF_MENU, s) <= LINE_W) return;
    /* drop whole characters until it and the dots fit */
    int at = strlen(s), room = LINE_W - os_text_width(OSF_MENU, DOTS);
    while(at > 0 && os_text_width(OSF_MENU, s) > room) {
        int k = 0, last = 0;
        while(k < at) {
            last = k;
            unsigned char c = s[k];
            k += (c == 0x7F || (c >= 0xE5 && c <= 0xE7)) ? 2 : 1;
        }
        s[at = last] = 0;
    }
    strcat(s, DOTS);
}

/* name: "A".."Z", r, theta, Ans; value: 96 bytes */
static void alpha_row(int i, char *name, char *value)
{
    if(i < 26) { name[0] = 'A' + i; name[1] = 0; }
    else strcpy(name, i == VA_R ? "r" : i == VA_THETA ? "\xE6\x47" : "Ans");
    value_t v = vars_alpha(i);
    vars_value_text(v.d, value, 48);
    if(v.im) {
        /* a complex value: both parts (not measured on the OS) */
        char t[40];
        vars_value_text(v.im, t, sizeof t);
        if(!v.d) value[0] = 0;
        else if(v.im > 0) strcat(value, "+");
        strcat(value, t);
        strcat(value, "\x7F\x50");
    }
}

/* What the picked row types at the cursor */
static void insert(cursor_t *c, int kind, int i)
{
    char t[16];
    if(kind == KIND_ALPHA) {
        if(i == VA_ANS) { m2_insert_char(c, TOK_ANS); return; }
        if(i < 26) { t[0] = 'A' + i; t[1] = 0; }
        else strcpy(t, i == VA_R ? "r" : "\xE6\x47");
    }
    else if(kind == KIND_FN) fn_name(i, t, sizeof t);
    else if(kind == KIND_LIST) {
        m2_insert_char(c, TOK_LIST);           /* LST1: "List " is one token */
        if(i == VARS_ANS) { m2_insert_char(c, TOK_ANS); return; }
        snprintf(t, sizeof t, "%d", i + 1);
    }
    else {
        char const *pre = kind == KIND_VCT ? "Vct" : "Mat";
        if(i == VARS_ANS) snprintf(t, sizeof t, "%s Ans", pre);
        else snprintf(t, sizeof t, "%s %c", pre, 'A' + i);
    }
    m2_insert_string(c, t);
}

//--- The list -----------------------------------------------------------------------

/* popup.c's badges stop at E. F-S, cut from the real Alpha list: rows 2-19
   of the 24 x 22 badge, bit 23 the left column, set = black on a plain row */
static uint32_t const more_badges[14][18] = {
    {0x003c00,0x00ff00,0x03ffc0,0x0700e0,0x0700e0,0x0f3ff0,0x0f3ff0,0x1f3ff8,0x1f01f8,0x1f01f8,0x1f3ff8,0x0f3ff0,0x0f3ff0,0x073fe0,0x073fe0,0x03ffc0,0x00ff00,0x003c00},   /* F */
    {0x003c00,0x00ff00,0x03ffc0,0x07c1e0,0x0780e0,0x0f1cf0,0x0f3ff0,0x1f3ff8,0x1f30f8,0x1f30f8,0x1f3cf8,0x0f3cf0,0x0f1cf0,0x0780e0,0x07c1e0,0x03ffc0,0x00ff00,0x003c00},   /* G */
    {0x003c00,0x00ff00,0x03ffc0,0x073ce0,0x073ce0,0x0f3cf0,0x0f3cf0,0x1f3cf8,0x1f00f8,0x1f00f8,0x1f3cf8,0x0f3cf0,0x0f3cf0,0x073ce0,0x073ce0,0x03ffc0,0x00ff00,0x003c00},   /* H */
    {0x003c00,0x00ff00,0x03ffc0,0x0781e0,0x0781e0,0x0fe7f0,0x0fe7f0,0x1fe7f8,0x1fe7f8,0x1fe7f8,0x1fe7f8,0x0fe7f0,0x0fe7f0,0x0781e0,0x0781e0,0x03ffc0,0x00ff00,0x003c00},   /* I */
    {0x003c00,0x00ff00,0x03ffc0,0x07f9e0,0x07f9e0,0x0ff9f0,0x0ff9f0,0x1ff9f8,0x1ff9f8,0x1ff9f8,0x1ff9f8,0x0ff9f0,0x0f31f0,0x0703e0,0x0787e0,0x03ffc0,0x00ff00,0x003c00},   /* J */
    {0x003c00,0x00ff00,0x03ffc0,0x073ce0,0x0738e0,0x0f39f0,0x0f31f0,0x1f23f8,0x1f07f8,0x1f03f8,0x1f11f8,0x0f39f0,0x0f38f0,0x073ce0,0x073ce0,0x03ffc0,0x00ff00,0x003c00},   /* K */
    {0x003c00,0x00ff00,0x03ffc0,0x073fe0,0x073fe0,0x0f3ff0,0x0f3ff0,0x1f3ff8,0x1f3ff8,0x1f3ff8,0x1f3ff8,0x0f3ff0,0x0f3ff0,0x0700e0,0x0700e0,0x03ffc0,0x00ff00,0x003c00},   /* L */
    {0x003c00,0x00ff00,0x03ffc0,0x067e60,0x067e60,0x0e3c70,0x0e3c70,0x1e1878,0x1e0078,0x1e4278,0x1e4278,0x0e6670,0x0e6670,0x066660,0x067e60,0x03ffc0,0x00ff00,0x003c00},   /* M */
    {0x003c00,0x00ff00,0x03ffc0,0x073ce0,0x071ce0,0x0f1cf0,0x0f0cf0,0x1f0cf8,0x1f24f8,0x1f24f8,0x1f30f8,0x0f30f0,0x0f38f0,0x0738e0,0x073ce0,0x03ffc0,0x00ff00,0x003c00},   /* N */
    {0x003c00,0x00ff00,0x03ffc0,0x0781e0,0x0700e0,0x0e3c70,0x0e7e70,0x1e7e78,0x1e7e78,0x1e7e78,0x1e7e78,0x0e7e70,0x0e3c70,0x0700e0,0x0781e0,0x03ffc0,0x00ff00,0x003c00},   /* O */
    {0x003c00,0x00ff00,0x03ffc0,0x0701e0,0x0700e0,0x0f3c70,0x0f3e70,0x1f3e78,0x1f3c78,0x1f00f8,0x1f01f8,0x0f3ff0,0x0f3ff0,0x073fe0,0x073fe0,0x03ffc0,0x00ff00,0x003c00},   /* P */
    {0x003c00,0x00ff00,0x03ffc0,0x0781e0,0x0700e0,0x0e3c70,0x0e7e70,0x1e7e78,0x1e7e78,0x1e7278,0x1e7278,0x0e3870,0x0f00f0,0x078460,0x07fe60,0x03ffc0,0x00ff00,0x003c00},   /* Q */
    {0x003c00,0x00ff00,0x03ffc0,0x0701e0,0x0700e0,0x0f3c70,0x0f3e70,0x1f3e78,0x1f3c78,0x1f00f8,0x1f01f8,0x0f3cf0,0x0f3cf0,0x073e60,0x073e60,0x03ffc0,0x00ff00,0x003c00},   /* R */
    {0x003c00,0x00ff00,0x03ffc0,0x07c1e0,0x0780e0,0x0f1cf0,0x0f3ff0,0x1f1ff8,0x1f83f8,0x1fc1f8,0x1ff8f8,0x0ffcf0,0x0f38f0,0x0701e0,0x0783e0,0x03ffc0,0x00ff00,0x003c00},   /* S */
};

static void row_badge(int y, int i, bool sel)
{
    if(i < 15) { popup_badge(40, y - 2, i, sel); return; }
    for(int r = 0; r < 18; r++)
        for(int x = 0; x < 24; x++)
            if(more_badges[i - 15][r] >> (23 - x) & 1)
                gint_vram[DWIDTH * (OS_Y + y + r) + OS_X + 40 + x] = sel ? OS_WHITE : OS_BLACK;
}

enum { KIND_TOP = -1 };     /* the five kinds themselves */
static char const *const kind_names[5] = { "Alpha", "Function", "Vector", "Matrix", "List" };

/* popup_list's chevron: 6 x 10 at a row's right end and in the title */
static void chevron(int x, int y, uint16_t c)
{
    static uint8_t const bits[10] = { 0xc0, 0xe0, 0x70, 0x38, 0x1c, 0x1c, 0x38, 0x70, 0xe0, 0xc0 };
    for(int r = 0; r < 10; r++)
        for(int b = 0; b < 6; b++)
            if(bits[r] >> (7 - b) & 1) gint_vram[DWIDTH * (OS_Y + y + r) + OS_X + x + b] = c;
}

static void list_draw(int kind, int sel, int top, void (*behind)(void))
{
    int n = kind == KIND_TOP ? 5 : kind_rows[kind];
    /* the screen behind, dimmed, and the panel */
    popup_draw(kind == KIND_TOP ? "Variable" : "", NULL, 0, 0, behind);
    if(kind != KIND_TOP) {
        int w1 = os_text_width(OSF_MENU, "Variable");
        int x = 191 - (w1 + 20 + os_text_width(OSF_MENU, kind_names[kind])) / 2;
        os_text(OS_X + x, OS_Y + 45, OSF_MENU, OS_BLACK, "Variable");
        chevron(x + w1 + 7, 49, OS_BLACK);
        os_text(OS_X + x + w1 + 20, OS_Y + 45, OSF_MENU, OS_BLACK, kind_names[kind]);
    }
    for(int k = 0; k < 5; k++) {
        int i = top + k, y = 72 + 25 * k;
        bool s = i == sel;
        popup_row(y, s, i + 1 != sel && k < 4, false);
        if(k == 0 && !s) popup_row(y - 25, false, true, false);    /* the line above */
        row_badge(y, i, s);
        uint16_t fg = s ? OS_WHITE : OS_BLACK;
        char text[LINE_MAX + 4], value[96] = "";
        if(kind == KIND_TOP) {
            strcpy(text, kind_names[i]);
            chevron(333, y + 4, fg);
        }
        else if(kind == KIND_ALPHA) {
            alpha_row(i, text, value);
            os_text(OS_X + VALUE_R - os_text_width(OSF_MENU, value), OS_Y + y, OSF_MENU, fg, value);
        }
        else line_row(kind, i, text);
        os_text(OS_X + TEXT_X, OS_Y + y, OSF_MENU, fg, text);
    }
    if(n > 5) {          /* the scroll bar: both ends cut from 126 rows (measured) */
        int y0 = 68 + 126 * top / n, y1 = 68 + 126 * (top + 5) / n - 1;
        for(int y = y0; y <= y1; y++)
            for(int x = 349; x <= 351; x++)
                if(x == 350 || (y > y0 && y < y1)) gint_vram[DWIDTH * (OS_Y + y) + OS_X + x] = OS_BLACK;
    }
    dupdate();
}

/* The option letter keys: A-L as they are, then M-S (typed after ALPHA) */
static int const letter_keys[19] = {
    K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE, K_EXP, K_COMMA, K_SIN, K_COS, K_TAN, K_LPAR, K_RPAR,
    K_7, K_8, K_9, K_4, K_5, K_6, K_MUL,
};

enum { LIST_BACK = -1, LIST_LEAVE = -2 };

/* One level of the menu with row sel lit: the row picked, or LIST_* */
static int list_run(int kind, int sel, void (*behind)(void))
{
    int n = kind == KIND_TOP ? 5 : kind_rows[kind], top = 0, picked = -3;
    bool alpha = false, again = false;
    key_wait_release();
    while(picked == -3) {
        if(sel < top) top = sel;
        if(sel >= top + 5) top = sel - 4;
        popup_keep_under = again;       /* (speed: the screen behind is there already) */
        list_draw(kind, sel, top, behind);
        popup_keep_under = false;
        again = true;
        int k = key_wait();
        if(k == K_ALPHA) { alpha = !alpha; continue; }
        if(k == K_UP) sel = (sel + n - 1) % n;
        else if(k == K_DOWN) sel = (sel + 1) % n;
        else if(k == K_OK || k == K_EXE || (k == K_RIGHT && kind == KIND_TOP)) picked = sel;
        else if(k == K_BACK || k == K_LEFT) picked = LIST_BACK;
        else if(k == K_AC || k == K_TOOLS) picked = LIST_LEAVE;
        else {
            static int const digit[10] = { K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0 };
            int i = -1;
            for(int l = 0; !alpha && l < 10; l++)
                if(digit[l] == k) i = l;
            for(int l = 0; l < (alpha ? 19 : 12); l++)
                if(letter_keys[l] == k) i = 10 + l;
            if(i >= 0 && i < n) picked = i;
        }
        alpha = false;
    }
    key_wait_release();
    return picked;
}

bool varmenu_whole_frame;

void varmenu_run(cursor_t *cur, void (*draw_behind)(void))
{
    vars_init();
    /* the same panel in every app, whatever it uses for its own popups */
    bool whole = popup_whole_frame;
    popup_whole_frame = varmenu_whole_frame;
    int kind = 0;
    while(1) {
        kind = list_run(KIND_TOP, kind, draw_behind);
        if(kind < 0) break;
        int i = list_run(kind, 0, draw_behind);
        if(i >= 0) insert(cur, kind, i);
        if(i != LIST_BACK) break;
    }
    popup_whole_frame = whole;
}
