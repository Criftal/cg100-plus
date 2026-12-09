/* CG100+ (BASEN1): Base-N > TOOLS, the AQA A-level Computer Science (7517) tools, sections
   4.5 (data representation). CG100+ only: with SIM_VANILLA (the plain OS) TOOLS does nothing.

   Each tool is a setup screen in the Equation forms' look (blue title, labelled rows, the lit
   row black, Execute), then a Result screen: the answer first, then the Working an exam answer
   shows (place values, flipped bits, carries, the moved binary point...), in the small maths
   font so that bit rows line up column for column. UP/DOWN scroll it; BACK goes back to the
   setup, HOME home. A tool that cannot do what was typed says so plainly (never a guess). */
#include "basen.h"
#include "osfont.h"
#include "eqapp.h"
#include "catalog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef M2_HOST
extern char *getenv(char const *);
#endif

extern bopti_image_t img_sys_status, img_eq_execute;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);
void keypad_mod_clear(void);
enum { MOD_NONE, MOD_SHIFT, MOD_ALPHA, MOD_ALOCK, MOD_ALOCK_SHIFT };    /* calc.c's */

#define BLUE 0x001f
#define NF 6
#define VLEN 40

enum { BF_TEXT, BF_NUM, BF_CHOICE };
typedef struct { char const *label; uint8_t kind; char const *opts; char const *def; } bfield_t;
typedef struct { char const *menu, *title; int nf; bfield_t f[NF]; } btool_t;

enum { T_CONVERT, T_ARITH, T_FLOAT, T_FIXED, T_SHIFT, T_SIZE, T_CHECK, T_CHAR, NT };

static btool_t const tools[NT] = {
    [T_CONVERT] = { "Binary, Denary, Hex", "Convert a Number", 4, {
        { "Number=", BF_TEXT, NULL, "" },
        { "Typed In", BF_CHOICE, "Denary|Binary|Hexadecimal", "0" },
        { "Bits=", BF_NUM, NULL, "8" },
        { "Binary Is", BF_CHOICE, "Two's Complement|Unsigned|Sign and Magnitude", "0" } } },
    [T_ARITH] = { "Binary +, -, \xa9", "Binary Arithmetic", 5, {
        { "A=", BF_TEXT, NULL, "" },
        { "Do", BF_CHOICE, "A + B|A - B|A \xa9 B", "0" },
        { "B=", BF_TEXT, NULL, "" },
        { "Numbers", BF_CHOICE, "Unsigned|Two's Complement", "0" },
        { "Bits=", BF_NUM, NULL, "" } } },
    [T_FLOAT] = { "Floating Point", "Floating Point", 6, {
        { "Do", BF_CHOICE, "Binary to Denary|Denary to Binary|Normalise", "0" },
        { "Mantissa=", BF_TEXT, NULL, "" },
        { "Exponent=", BF_TEXT, NULL, "" },
        { "Number=", BF_TEXT, NULL, "" },
        { "Mantissa Bits=", BF_NUM, NULL, "8" },
        { "Exponent Bits=", BF_NUM, NULL, "4" } } },
    [T_FIXED] = { "Fixed Point", "Fixed Point", 5, {
        { "Do", BF_CHOICE, "Binary to Denary|Denary to Binary", "0" },
        { "Number=", BF_TEXT, NULL, "" },
        { "Bits=", BF_NUM, NULL, "8" },
        { "After Point=", BF_NUM, NULL, "4" },
        { "Binary Is", BF_CHOICE, "Unsigned|Two's Complement", "0" } } },
    [T_SHIFT] = { "Shifts and Masks", "Shifts and Masks", 4, {
        { "Value=", BF_TEXT, NULL, "" },
        { "Do", BF_CHOICE, "Logical Shift Left|Logical Shift Right|Arithmetic Shift Left|Arithmetic Shift Right|"
                           "Circular Shift Left|Circular Shift Right|AND Mask|OR Mask|XOR Mask", "1" },
        { "Places=", BF_NUM, NULL, "1" },
        { "Mask=", BF_TEXT, NULL, "" } } },
    [T_SIZE] = { "File Size, Units", "File Size and Units", 5, {
        { "Find", BF_CHOICE, "Sound File Size|Image File Size|Convert Units", "0" },
        { "", BF_NUM, NULL, "" }, { "", BF_NUM, NULL, "" }, { "", BF_NUM, NULL, "" },
        { "Unit", BF_CHOICE, "bits|bytes|kB|KiB|MB|MiB|GB|GiB|TB|TiB", "1" } } },
    [T_CHECK] = { "Parity, BCD, Check Digit", "Parity, BCD, Check Digit", 3, {
        { "Find", BF_CHOICE, "Parity Bit|Majority Vote|Denary to BCD|BCD to Denary|ISBN-13 Check Digit|ISBN-10 Check Digit", "0" },
        { "", BF_TEXT, NULL, "" },
        { "Parity", BF_CHOICE, "Even|Odd", "0" } } },
    [T_CHAR] = { "Character Codes (ASCII)", "Character Codes", 4, {
        { "Find", BF_CHOICE, "Code of a Character|Character of a Code", "0" },
        { "Character=", BF_TEXT, NULL, "" },
        { "Code=", BF_TEXT, NULL, "" },
        { "Code In", BF_CHOICE, "Denary|Binary|Hexadecimal", "0" } } },
};

static char fv[NT][NF][VLEN];       /* the fields as typed, kept while CG100+ runs */
static uint8_t fc[NT][NF];          /* the choices */
static bool inited;
static int tool, line, top;
static bool fresh;                  /* the lit row's next typed key replaces its value */

static int choice(int t, int i) { return fc[t][i]; }

static void opt_text(char const *opts, int k, char *out, int size)
{
    char const *p = opts;
    for(int i = 0; i < k && p; i++) { p = strchr(p, '|'); if(p) p++; }
    if(!p) p = "";
    int n = 0;
    while(p[n] && p[n] != '|' && n < size - 1) { out[n] = p[n]; n++; }
    out[n] = 0;
}

static int opt_count(char const *opts)
{
    int n = 1;
    for(char const *p = opts; *p; p++) n += *p == '|';
    return n;
}

/* the label a field shows (File Size's and Check's change with Find) */
static char const *label_of(int t, int i)
{
    if(t == T_SIZE && i >= 1 && i <= 3) {
        static char const *const l[3][3] = {
            { "Sample Rate=", "Resolution=", "Seconds=" },
            { "Width=", "Height=", "Colour Depth=" },
            { "Value=", "", "" } };
        return l[choice(t, 0)][i - 1];
    }
    if(t == T_CHECK && i == 1) {
        static char const *const l[6] = { "Data Bits=", "Bits Received=", "Number=", "BCD=", "First 12 Digits=", "First 9 Digits=" };
        return l[choice(t, 0)];
    }
    return tools[t].f[i].label;
}

/* which fields the choices make use of */
static bool visible(int t, int i)
{
    int c = choice(t, 0);
    switch(t) {
    case T_FLOAT:
        if(i == 1 || i == 2) return c != 1;
        if(i == 3 || i == 4 || i == 5) return c == 1;
        return true;
    case T_FIXED:
        if(i == 2 || i == 3) return c == 1;
        return true;
    case T_SHIFT:
        if(i == 2) return choice(t, 1) < 6;
        if(i == 3) return choice(t, 1) >= 6;
        return true;
    case T_SIZE:
        if(i == 2 || i == 3) return c != 2;
        if(i == 4) return c == 2;
        return true;
    case T_CHECK:
        if(i == 2) return c == 0;
        return true;
    case T_CHAR:
        if(i == 1) return c == 0;
        if(i == 2 || i == 3) return c == 1;
        return true;
    }
    return true;
}

static void init(void)
{
    if(inited) return;
    inited = true;
    for(int t = 0; t < NT; t++)
        for(int i = 0; i < tools[t].nf; i++) {
            bfield_t const *f = &tools[t].f[i];
            if(f->kind == BF_CHOICE) fc[t][i] = (uint8_t)(f->def[0] - '0');
            else snprintf(fv[t][i], VLEN, "%s", f->def);
        }
}

//--- The result: lines of text -------------------------------------------------------

#define MAXL 96
#define LW 37                       /* characters a line holds (10 px each from x 4) */
static char ltext[MAXL][LW + 1];
static uint8_t lkind[MAXL];
static bool lcont[MAXL];            /* the rest of a wrapped line */         /* 0 black, 1 blue (a heading or a note), 2 the answer (menu font) */
static int nl;

static bool cont;
static void put_line(int kind, char const *s)
{
    if(nl >= MAXL) return;
    snprintf(ltext[nl], LW + 1, "%s", s);
    lcont[nl] = cont;
    lkind[nl++] = (uint8_t)kind;
}

/* a line, wrapped at spaces (the rest indented 2) */
static void say_kind(int kind, char const *s)
{
    int n = (int)strlen(s), lw = kind == 2 ? 36 : LW;
    bool first = true;
    while(n > 0) {
        int room = first ? lw : lw - 2;
        char part[LW + 3];
        int take = n;
        if(take > room) {
            take = room;
            while(take > room / 2 && s[take] != ' ') take--;
            if(s[take] != ' ') take = room;
        }
        int k = 0;
        if(!first) { part[k++] = ' '; part[k++] = ' '; }
        memcpy(part + k, s, take);
        part[k + take] = 0;
        cont = !first;
        put_line(kind, part);
        cont = false;
        s += take;
        n -= take;
        while(*s == ' ') { s++; n--; }
        first = false;
    }
}

static void say(char const *fmt, ...) __attribute__((format(printf, 1, 2)));
static void note(char const *fmt, ...) __attribute__((format(printf, 1, 2)));
static void answer(char const *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void say(char const *fmt, ...)
{
    char b[200];
    va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    say_kind(0, b);
}
static void note(char const *fmt, ...)
{
    char b[200];
    va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    say_kind(1, b);
}
static void answer(char const *fmt, ...)
{
    char b[200];
    va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    say_kind(2, b);
}
static void working(void) { put_line(1, "Working"); }

/* appends to a char array, never past its end (k stays the length) */
#define APP(s, k, ...) do { if((k) < (int)sizeof(s) - 1) { (k) += snprintf((s) + (k), sizeof(s) - (k), __VA_ARGS__); \
    if((k) > (int)sizeof(s) - 1) (k) = (int)sizeof(s) - 1; } } while(0)

/* "label" then the bits right-aligned so that column c of every row is the same bit */
static void row(char const *lab, char const *bitsx, int width)
{
    char t[LW + 1];
    int k = 0, n = (int)strlen(bitsx), lw = 9;
    if(lw + width > LW) {               /* too wide: the label on a line of its own, the bits from the left */
        if(lab[0]) say("%s", lab);
        lab = "";
        lw = 0;
        if(width > LW) width = LW;
    }
    for(; lab[k] && k < lw - 1; k++) t[k] = lab[k];
    while(k < lw) t[k++] = ' ';
    for(int i = n; i < width && k < LW; i++) t[k++] = ' ';
    for(int i = 0; i < n && k < LW; i++) t[k++] = bitsx[i];
    t[k] = 0;
    say("%s", t);
}


//--- Numbers as text -----------------------------------------------------------------

/* v's n low bits */
static void bits(uint64_t v, int n, char *out)
{
    for(int i = 0; i < n; i++) out[i] = (char)('0' + ((v >> (n - 1 - i)) & 1));
    out[n] = 0;
}

/* the same in groups of 4 from the right ("1101 1011") */
static void bits4(uint64_t v, int n, char *out)
{
    int k = 0;
    for(int i = 0; i < n; i++) {
        out[k++] = (char)('0' + ((v >> (n - 1 - i)) & 1));
        if((n - 1 - i) % 4 == 0 && i != n - 1) out[k++] = ' ';
    }
    out[k] = 0;
}

static void hex(uint64_t v, int n, char *out)
{
    int d = (n + 3) / 4;
    for(int i = 0; i < d; i++) {
        int x = (int)((v >> (4 * (d - 1 - i))) & 15);
        out[i] = (char)(x < 10 ? '0' + x : 'A' + x - 10);
    }
    out[d] = 0;
}

static void i64_text(int64_t v, char *out)
{
    char t[24];
    int n = 0;
    uint64_t u = v < 0 ? (uint64_t)(-(v + 1)) + 1 : (uint64_t)v;
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while(u);
    int k = 0;
    if(v < 0) out[k++] = '-';
    while(n) out[k++] = t[--n];
    out[k] = 0;
}

static void num_text(double v, char *out);

/* v to 10 significant figures as "1.234567891©10^38" (sizes past what 15 digits show) */
static void sci_text(double v, char *out)
{
    bool neg = v < 0;
    if(neg) v = -v;
    int e = (int)floor(log10(v));
    double m = v / pow(10, e);
    if(m >= 9.9999999995) { m /= 10; e++; }
    if(m < 1) { m *= 10; e--; }
    char t[40], ex[12];
    num_text(floor(m * 1e9 + 0.5) / 1e9, t);
    i64_text(e, ex);
    sprintf(out, "%s%s\xa9" "10^%s", neg ? "-" : "", t, ex);
}

/* p / 2^q exactly, no trailing zeros; past 64 bits, 10 significant figures (and *rounded set) */
static bool rounded;
static void dyadic(int64_t p, int q, char *out)
{
    bool neg = p < 0;
    uint64_t u = neg ? (uint64_t)(-(p + 1)) + 1 : (uint64_t)p;
    int len = 0;
    while(len < 64 && (u >> len)) len++;
    if(u && ((q < 0 && len - q > 62) || q > 60)) {
        sci_text((double)p * ldexp(1, -q), out);
        rounded = true;
        return;
    }
    if(q < 0) { u <<= -q; q = 0; }
    uint64_t ip = q ? u >> q : u, fr = q ? u & ((1ull << q) - 1) : 0;
    char t[80];
    i64_text((int64_t)ip, t);
    int k = 0;
    if(neg && (ip || fr)) out[k++] = '-';
    strcpy(out + k, t);
    k += (int)strlen(t);
    if(fr) {
        out[k++] = '.';
        while(fr && k < 70) {           /* each step: one decimal digit, exactly */
            fr *= 10;
            out[k++] = (char)('0' + (fr >> q));
            fr &= (1ull << q) - 1;
        }
    }
    out[k] = 0;
}

/* a double, up to 10 significant figures, no trailing zeros */
static void num_text(double v, char *out)
{
    if(v == 0) { strcpy(out, "0"); return; }
    if(v == floor(v) && fabs(v) < 1e15) { i64_text((int64_t)v, out); return; }
    if(fabs(v) >= 1e15 || fabs(v) < 1e-9) { sci_text(v, out); return; }
    bool neg = v < 0;
    if(neg) v = -v;
    int e = (int)floor(log10(v));
    int dp = 9 - e;                      /* decimal places for 10 s.f. */
    if(dp < 0) dp = 0;
    if(dp > 15) dp = 15;
    double scale = pow(10, dp);
    double r = floor(v * scale + 0.5);
    char t[40];
    i64_text((int64_t)r, t);
    int len = (int)strlen(t);
    char o[48];
    int k = 0;
    if(neg) o[k++] = '-';
    if(len <= dp) {
        o[k++] = '0'; o[k++] = '.';
        for(int i = 0; i < dp - len; i++) o[k++] = '0';
        memcpy(o + k, t, len); k += len;
    }
    else {
        memcpy(o + k, t, len - dp); k += len - dp;
        if(dp) { o[k++] = '.'; memcpy(o + k, t + len - dp, dp); k += dp; }
    }
    o[k] = 0;
    if(strchr(o, '.')) {
        while(o[k - 1] == '0') o[--k] = 0;
        if(o[k - 1] == '.') o[--k] = 0;
    }
    strcpy(out, o);
}


/* a double to 4 significant figures (errors) */
static void sf4(double v, char *out)
{
    if(v == 0) { strcpy(out, "0"); return; }
    int e = (int)floor(log10(fabs(v)));
    double p = pow(10, 3 - e);
    num_text(floor(fabs(v) * p + 0.5) / p * (v < 0 ? -1 : 1), out);
}

//--- Reading what was typed --------------------------------------------------------

static void strip(char const *s, char *out)       /* without spaces */
{
    int k = 0;
    for(; *s; s++) if(*s != ' ') out[k++] = *s;
    out[k] = 0;
}

/* binary digits: the value and how many; false if empty, too long or not 0/1 */
static bool read_bin(char const *s, uint64_t *v, int *n)
{
    char t[VLEN];
    strip(s, t);
    int len = (int)strlen(t);
    if(len == 0 || len > 32) return false;
    uint64_t x = 0;
    for(int i = 0; i < len; i++) {
        if(t[i] != '0' && t[i] != '1') return false;
        x = x * 2 + (uint64_t)(t[i] - '0');
    }
    *v = x; *n = len;
    return true;
}

static bool read_int(char const *s, int64_t *v)
{
    char t[VLEN];
    strip(s, t);
    char const *p = t;
    bool neg = *p == '-';
    if(neg) p++;
    if(!*p || strlen(p) > 15) return false;
    int64_t x = 0;
    for(; *p; p++) {
        if(*p < '0' || *p > '9') return false;
        x = x * 10 + (*p - '0');
    }
    *v = neg ? -x : x;
    return true;
}

static bool read_hex(char const *s, uint64_t *v, int *n)
{
    char t[VLEN];
    strip(s, t);
    int len = (int)strlen(t);
    if(len == 0 || len > 8) return false;
    uint64_t x = 0;
    for(int i = 0; i < len; i++) {
        int d = t[i] >= '0' && t[i] <= '9' ? t[i] - '0' : t[i] >= 'A' && t[i] <= 'F' ? t[i] - 'A' + 10 : -1;
        if(d < 0) return false;
        x = x * 16 + (uint64_t)d;
    }
    *v = x; *n = len;
    return true;
}

/* a decimal like -6.75 or .5: exactly as p / 10^q */
static bool read_dec(char const *s, double *v)
{
    char t[VLEN];
    strip(s, t);
    char const *p = t;
    bool neg = *p == '-';
    if(neg) p++;
    if(!*p) return false;
    double x = 0, scale = 1;            /* digits as a whole number, then one division: exact when it can be */
    bool point = false, digit = false;
    int nd = 0;
    for(; *p; p++) {
        if(*p == '.') { if(point) return false; point = true; continue; }
        if(*p < '0' || *p > '9') return false;
        digit = true;
        if(++nd > 15) return false;
        x = x * 10 + (*p - '0');
        if(point) scale *= 10;
    }
    if(!digit) return false;
    x /= scale;
    *v = neg ? -x : x;
    return true;
}

static bool read_num(int t, int i, int64_t *v) { return read_int(fv[t][i], v); }

static bool err(char const *l1, char const *l2);

//--- Tool: convert a number -----------------------------------------------------------

static char const *const mode_name[3] = { "two's complement", "unsigned", "sign and magnitude" };

static void range_line(int n, int mode)
{
    char a[24], b[24];
    int64_t lo, hi;
    if(mode == 1) { lo = 0; hi = (int64_t)((1ull << n) - 1); }
    else if(mode == 0) { lo = -(int64_t)(1ull << (n - 1)); hi = (int64_t)(1ull << (n - 1)) - 1; }
    else { lo = -((int64_t)(1ull << (n - 1)) - 1); hi = (int64_t)(1ull << (n - 1)) - 1; }
    i64_text(lo, a); i64_text(hi, b);
    note("Range of %d-bit %s: %s to %s", n, mode_name[mode], a, b);
}

/* place values over the bits (8 or fewer), then the sum of those set */
static void place_table(uint64_t v, int n, int mode)
{
    char row1[LW + 1] = "", row2[LW + 1] = "", t[12];
    if(n <= 8) {
        for(int i = 0; i < n; i++) {
            int64_t pv = (int64_t)1 << (n - 1 - i);
            if(i == 0 && mode == 0) pv = -pv;
            if(i == 0 && mode == 2) { strcat(row1, "sign"); }
            else { i64_text(pv, t); snprintf(row1 + strlen(row1), 6, "%4s", t); }
            snprintf(row2 + strlen(row2), 6, "%4c", (int)('0' + ((v >> (n - 1 - i)) & 1)));
        }
        say("%s", row1);
        say("%s", row2);
    }
}

static void sum_line(uint64_t v, int n, int mode, int64_t value)
{
    char s[200] = "", t[24];
    int k = 0;
    for(int i = 0; i < n; i++) {
        if(!((v >> (n - 1 - i)) & 1)) continue;
        if(i == 0 && mode == 2) continue;
        int64_t pv = (int64_t)1 << (n - 1 - i);
        if(i == 0 && mode == 0) pv = -pv;
        i64_text(pv, t);
        APP(s, k, "%s%s", k ? (pv < 0 ? " - " : " + ") : "", pv < 0 && k ? t + 1 : t);
    }
    i64_text(value, t);
    if(n > 16) { say("= %s", t); return; }
    if(!k) strcpy(s, "0");
    if(mode == 2 && (v >> (n - 1)) & 1) say("Sign bit 1: negative. Magnitude = %s, so %s", s, t);
    else if(mode == 2) say("Sign bit 0: positive. %s = %s", s, t);
    else say("= %s = %s", s, t);
}

static int64_t value_of(uint64_t v, int n, int mode)
{
    bool top = (v >> (n - 1)) & 1;
    if(mode == 1 || !top) return (int64_t)v;
    if(mode == 0) return (int64_t)v - (int64_t)(1ull << n);
    return -(int64_t)(v & ((1ull << (n - 1)) - 1));
}

static void hex_line(uint64_t v, int n)
{
    char h[12], b[48], t[200] = "";
    hex(v, n, h);
    int d = (n + 3) / 4, k = 0;
    for(int i = 0; i < d; i++) {
        bits((v >> (4 * (d - 1 - i))) & 15, 4, b);
        APP(t, k, "%s%s=%c", i ? ", " : "", b, h[i]);
    }
    say("Hex, 4 bits a digit: %s", t);
}

static bool run_convert(void)
{
    int t = T_CONVERT, given = choice(t, 1), mode = choice(t, 3);
    int64_t n64;
    char b[48], h[12], s[24];
    if(given == 0) {
        int64_t x;
        if(!read_int(fv[t][0], &x)) return err("Number: a whole number", "in denary, e.g. -37");
        if(!read_num(t, 2, &n64) || n64 < 1 || n64 > 32) return err("Bits: 1 to 32", NULL);
        int n = (int)n64;
        if(mode == 2 && n < 2) return err("Sign and magnitude needs", "2 bits or more");
        int64_t lo = mode == 1 ? 0 : mode == 0 ? -(int64_t)(1ull << (n - 1)) : -((int64_t)(1ull << (n - 1)) - 1);
        int64_t hi = mode == 1 ? (int64_t)((1ull << n) - 1) : (int64_t)(1ull << (n - 1)) - 1;
        i64_text(x, s);
        if(x < lo || x > hi) {
            answer("%s does not fit in %d bits", s, n);
            range_line(n, mode);
            return true;
        }
        uint64_t v = mode == 2 && x < 0 ? (1ull << (n - 1)) | (uint64_t)(-x) : (uint64_t)x & ((n == 64 ? 0 : 1ull << n) - 1);
        bits4(v, n, b);
        hex(v, n, h);
        answer("%s = %s", s, b);
        answer("Hex: %s", h);
        working();
        if(x < 0 && mode == 0) {
            char p[48], f[48];
            bits((uint64_t)(-x), n, p);
            bits(~(uint64_t)(-x) & ((1ull << n) - 1), n, f);
            char ps[24];
            i64_text(-x, ps);
            note("%s in binary, then flip every bit and add 1:", ps);
            bits(v, n, b);
            row(ps, p, n);
            row("Flip", f, n);
            row("Add 1", b, n);
            note("Check with the place values:");
        }
        else if(x < 0 && mode == 2) {
            char m[48], ps[24];
            bits((uint64_t)(-x), n - 1, m);
            i64_text(-x, ps);
            say("Sign bit 1 (negative), then %s in %d bits: %s", ps, n - 1, m);
        }
        place_table(v, n, mode);
        sum_line(v, n, mode, x);
        hex_line(v, n);
        range_line(n, mode);
        return true;
    }
    uint64_t v;
    int n;
    if(given == 1) {
        if(!read_bin(fv[t][0], &v, &n)) return err("Number: binary digits", "0 and 1, at most 32");
    }
    else {
        int d;
        if(!read_hex(fv[t][0], &v, &d)) return err("Number: hex digits 0-9, A-F", "(A-F: the top row of maths keys)");
        n = 4 * d;
    }
    if(mode == 2 && n < 2) return err("Sign and magnitude needs", "2 bits or more");
    int64_t x = value_of(v, n, mode);
    i64_text(x, s);
    bits4(v, n, b);
    hex(v, n, h);
    if(given == 2) answer("%s hex = %s", h, s);
    else answer("%s = %s", b, s);
    if(given == 1) answer("Hex: %s", h);
    else answer("Binary: %s", b);
    working();
    if(given == 2) hex_line(v, n);
    note("As %d-bit %s:", n, mode_name[mode]);
    place_table(v, n, mode);
    sum_line(v, n, mode, x);
    if(given == 1) hex_line(v, n);
    range_line(n, mode);
    return true;
}

//--- Tool: binary arithmetic ----------------------------------------------------------


static bool run_arith(void)
{
    int t = T_ARITH, op = choice(t, 1), mode = choice(t, 3) == 1 ? 0 : 1;      /* mode as convert's: 0 two's, 1 unsigned */
    uint64_t a, b;
    int na, nb;
    if(!read_bin(fv[t][0], &a, &na)) return err("A: binary digits", "0 and 1, at most 32");
    if(!read_bin(fv[t][2], &b, &nb)) return err("B: binary digits", "0 and 1, at most 32");
    int n = na > nb ? na : nb;
    int64_t n64;
    if(fv[t][4][0]) {
        if(!read_num(t, 4, &n64) || n64 < 1 || n64 > 16) return err("Bits: 1 to 16", "(empty: as typed)");
        if(n64 < n) return err("A or B has more digits", "than Bits");
        n = (int)n64;
    }
    if(n > 16) return err("At most 16 bits here", NULL);
    /* the shorter one is widened: 0s in front, or copies of its sign bit (two's complement) */
    if(mode == 0) {
        if(na < n && (a >> (na - 1)) & 1) a |= ((1ull << n) - 1) & ~((1ull << na) - 1);
        if(nb < n && (b >> (nb - 1)) & 1) b |= ((1ull << n) - 1) & ~((1ull << nb) - 1);
    }
    uint64_t mask = (1ull << n) - 1;
    char sa[48], sb[48], sr[48], d1[24], d2[24], d3[24];
    int64_t va = value_of(a, n, mode), vb = value_of(b, n, mode);
    i64_text(va, d1); i64_text(vb, d2);
    bits(a, n, sa); bits(b, n, sb);
    if(op == 2) {                               /* multiply: shift and add */
        uint64_t p = a * b;
        int w = 2 * n;
        bits(p, w, sr);
        char sp[48];
        int pn = 0;
        while(pn < w - 1 && !((p >> (w - 1 - pn)) & 1)) pn++;
        bits(p, w - pn, sp);
        i64_text((int64_t)a * (int64_t)b, d3);
        bool fits = !fv[t][4][0] || p <= mask;
        if(fv[t][4][0] && fits) { bits(p, n, sr); answer("A \xa9 B = %s (%s)", sr, d3); }
        else answer("A \xa9 B = %s (%s)", sp, d3);
        if(!fits) answer("Overflow: needs %d bits, more than %d", w - pn, n);
        working();
        if(mode == 0) note("Worked as unsigned numbers (AQA multiplies unsigned binary)");
        row("", sa, n + 4);
        row("\xa9", sb, n + 4);
        int shown = 0;
        for(int k = 0; k < n; k++) {
            if(!((b >> k) & 1)) continue;
            char pp[48], lab[12];
            bits(a << k, n + k, pp);
            snprintf(lab, sizeof lab, "<<%d", k);
            row(lab, pp, n + 4);
            shown++;
        }
        if(!shown) say("B is 0, so the product is 0");
        bits(p, w - pn > 0 ? w - pn : 1, sp);
        row("Sum", sp, n + 4);
        note("Each 1 in B adds A shifted left by its place");
        i64_text((int64_t)a, d1); i64_text((int64_t)b, d2);
    say("Check: %s \xa9 %s = %s", d1, d2, d3);
        return true;
    }
    uint64_t bb = b;
    if(op == 1) bb = (~b + 1) & mask;           /* A - B = A + (-B) */
    uint64_t sum = a + bb;
    uint64_t carry = 0;                          /* the carry into each column (bit k: into column k) */
    for(int k = 1; k <= n; k++) {
        uint64_t lo = ((a & ((1ull << k) - 1)) + (bb & ((1ull << k) - 1))) >> k;
        if(lo & 1) carry |= 1ull << k;
    }
    bool cout = (sum >> n) & 1;
    uint64_t r = sum & mask;
    int64_t vr = value_of(r, n, mode);
    i64_text(vr, d3);
    bool over;
    if(mode == 1) over = op == 0 ? cout : a < b;
    else {
        bool sa1 = (a >> (n - 1)) & 1, sb1 = (bb >> (n - 1)) & 1, sr1 = (r >> (n - 1)) & 1;
        over = sa1 == sb1 && sr1 != sa1;
    }
    bits(r, n, sr);
    if(over) answer("A %c B = %s", op ? '-' : '+', sr);
    else answer("A %c B = %s (%s)", op ? '-' : '+', sr, d3);
    if(over && mode == 1 && op == 0 && !fv[t][4][0]) {
        char full[48];
        bits(sum, n + 1, full);
        i64_text((int64_t)sum, d3);
        answer("Keeping the carry: %s (%s)", full, d3);
    }
    if(over) {
        if(mode == 1 && op == 1) answer("Not possible: A < B (negative)");
        else if(mode == 1) answer("Overflow: the carry out needs bit %d", n + 1);
        else answer("Overflow: the sign bit is wrong");
    }
    working();
    if(op == 1) {
        char f[48], m[48];
        bits(~b & mask, n, f);
        bits(bb, n, m);
        note("Subtract by adding -B: flip B's bits, add 1");
        row("B", sb, n + 2);
        row("Flip", f, n + 2);
        row("Add 1", m, n + 2);
    }
    /* the carries over the columns: top[0] the carry out of the left bit, top[n - k] the carry into bit k */
    char top[48];
    for(int j = 0; j <= n; j++) top[j] = ' ';
    for(int k = 1; k <= n; k++) if((carry >> k) & 1) top[n - k] = '1';
    top[n + 1] = 0;
    row("Carry", top, n + 2);
    {
        char m[48];
        bits(bb, n, m);
        row("", sa, n + 2);
        row(op ? "+ (-B)" : "+", m, n + 2);
        char full[48];
        bits(sum, n + 1, full);
        if(!cout) full[0] = ' ';
        row("=", full, n + 2);
    }
    if(cout) {
        if(op == 1 || mode == 0) note("The carry out of the left bit is discarded");
        else note("The carry out of the left bit is lost: overflow");
    }
    if(mode == 0) {
        int64_t real = op ? va - vb : va + vb;
        char rs[24];
        i64_text(real, rs);
        if(over) {
            say("Check: %s %c %s = %s, out of range", d1, op ? '-' : '+', d2, rs);
            note("Overflow: two numbers of the same sign gave an answer of the other sign");
        }
        else say("Check: %s %c %s = %s", d1, op ? '-' : '+', d2, rs);
    }
    else {
        int64_t real = op ? (int64_t)a - (int64_t)b : (int64_t)a + (int64_t)b;
        char rs[24];
        i64_text(real, rs);
        say("Check: %s %c %s = %s", d1, op ? '-' : '+', d2, rs);
    }
    range_line(n, mode);
    return true;
}

//--- Tool: floating point ---------------------------------------------------------------

/* "0.1101000": the mantissa's bits with the point after the first */
static void mant_text(uint64_t m, int mb, char *out)
{
    char b[48];
    bits(m, mb, b);
    out[0] = b[0]; out[1] = '.';
    strcpy(out + 2, b + 1);
}

static void range_float(int mb, int eb)
{
    int emax = (1 << (eb - 1)) - 1, emin = -(1 << (eb - 1));
    char t[80], e1[12], e2[12];
    i64_text(emax, e1); i64_text(emin, e2);
    /* largest: (1 - 2^-(mb-1)) * 2^emax; smallest positive normalised: 0.5 * 2^emin; most negative: -1 * 2^emax */
    int64_t p = ((int64_t)1 << (mb - 1)) - 1;
    dyadic(p, mb - 1 - emax, t);
    note("Largest: 0.1...1 \xa9 2^%s = %s", e1, t);
    dyadic(1, 1 - emin, t);
    note("Smallest positive normalised: 0.10...0 \xa9 2^%s = %s", e2, t);
    dyadic(-1, -emax, t);
    note("Most negative: 1.0...0 \xa9 2^%s = %s", e1, t);
    note("More mantissa bits: more precision; more exponent bits: more range");
}

static bool normalised(uint64_t m, int mb)
{
    return ((m >> (mb - 1)) & 1) != ((m >> (mb - 2)) & 1);
}

/* the mantissa (mb bits, two's complement, point after bit 1) with the point moved e places right */
static void moved(uint64_t m, int mb, int e, char *out)
{
    char b[80];
    int lead = e < 0 ? -e : 0;          /* sign bits added in front */
    int k = 0;
    char sign = (char)('0' + ((m >> (mb - 1)) & 1));
    for(int i = 0; i < lead; i++) b[k++] = sign;
    char mbits[48];
    bits(m, mb, mbits);
    for(int i = 0; i < mb; i++) b[k++] = mbits[i];
    int tail = 1 + e - mb;              /* 0s after, when the point moves past the end */
    for(int i = 0; i < tail; i++) b[k++] = '0';
    b[k] = 0;
    int point = lead + 1 + e;           /* digits before the point */
    if(point < 1) point = 1;
    int o = 0;
    for(int i = 0; i < k; i++) {
        if(i == point) out[o++] = '.';
        out[o++] = b[i];
    }
    if(point >= k) { out[o++] = '.'; out[o++] = '0'; }
    out[o] = 0;
}

static bool run_float(void)
{
    int t = T_FLOAT, mode = choice(t, 0);
    char ms[64], es[24], vs[80], t1[80];
    if(mode != 1) {
        uint64_t m, e;
        int mb, eb;
        if(!read_bin(fv[t][1], &m, &mb) || mb < 2 || mb > 24) return err("Mantissa: 2 to 24 binary digits", "(two's complement)");
        if(!read_bin(fv[t][2], &e, &eb) || eb < 2 || eb > 8) return err("Exponent: 2 to 8 binary digits", "(two's complement)");
        int64_t mi = value_of(m, mb, 0), ei = value_of(e, eb, 0);
        mant_text(m, mb, ms);
        bits(e, eb, es);
        if(mode == 2) {                         /* normalise */
            if(mi == 0) {
                answer("0 cannot be normalised");
                note("Its mantissa is all 0s: no 01 or 10 to move to the front");
                return true;
            }
            int k = 0;
            uint64_t mm = m;
            while(!normalised(mm, mb)) { mm = (mm << 1) & ((1ull << mb) - 1); k++; }
            int64_t ne = ei - k, emin = -(1 << (eb - 1));
            char nm[64], ne_s[24], nes[24];
            mant_text(mm, mb, nm);
            if(ne < emin) {
                answer("Cannot normalise in %d exponent bits", eb);
                i64_text(ne, ne_s);
                note("The exponent would be %s: underflow", ne_s);
                return true;
            }
            bits((uint64_t)ne & ((1ull << eb) - 1), eb, nes);
            answer("Mantissa %s", nm);
            answer("Exponent %s", nes);
            working();
            if(!k) say("Already normalised: it starts %c%c", ms[0], ms[2]);
            else {
                say("Not normalised: it starts %c%c", ms[0], ms[2]);
                note("Normalised starts 01 (positive) or 10 (negative)");
                say("Move the bits %d left: %s", k, nm);
                i64_text(ei, t1);
                i64_text(ne, ne_s);
                say("Exponent %s - %d = %s: %s", t1, k, ne_s, nes);
                note("Bits moved left: the exponent goes down by as many");
            }
            dyadic(mi, mb - 1 - (int)ei, vs);
            say("Value unchanged: %s", vs);
            return true;
        }
        dyadic(mi, mb - 1 - (int)ei, vs);
        answer("Value = %s", vs);
        working();
        char mv[48], ev[24];
        dyadic(mi, mb - 1, mv);
        i64_text(ei, ev);
        /* the mantissa's place values */
        char s[200] = "", pv[24];
        int k = 0;
        for(int i = 0; i < mb; i++) {
            if(!((m >> (mb - 1 - i)) & 1)) continue;
            if(i == 0) { APP(s, k, "-1"); continue; }
            dyadic(1, i, pv);
            APP(s, k, "%s%s", k ? " + " : "", pv);
        }
        if(!k) strcpy(s, "0");
        int ones = 0;
        for(int i = 0; i < mb; i++) ones += (m >> i) & 1;
        if(ones > 8) say("Mantissa %s = %s", ms, mv);
        else say("Mantissa %s = %s = %s", ms, s, mv);
        say("Exponent %s = %s", es, ev);
        if(ei >= -16 && ei <= 16) {
            moved(m, mb, (int)ei, t1);
            say("Move the point %d %s: %s", (int)(ei < 0 ? -ei : ei), ei < 0 ? "left" : "right", t1);
        }
        say("= %s \xa9 2^%s = %s", mv, ev, vs);
        if(normalised(m, mb)) note("Normalised: it starts %c%c", ms[0], ms[2]);
        else note("Not normalised: it starts %c%c (normalised: 01 or 10)", ms[0], ms[2]);
        return true;
    }
    double x;
    int64_t mb64, eb64;
    if(!read_dec(fv[t][3], &x)) return err("Number: a decimal", "e.g. 6.75 or -0.1");
    if(!read_num(t, 4, &mb64) || mb64 < 2 || mb64 > 24) return err("Mantissa Bits: 2 to 24", NULL);
    if(!read_num(t, 5, &eb64) || eb64 < 2 || eb64 > 8) return err("Exponent Bits: 2 to 8", NULL);
    int mb = (int)mb64, eb = (int)eb64, f = mb - 1;
    int emax = (1 << (eb - 1)) - 1, emin = -(1 << (eb - 1));
    char xs[48];
    strip(fv[t][3], xs);
    if(x == 0) {
        answer("Mantissa %s", (bits(0, mb, ms), mant_text(0, mb, ms), ms));
        answer("Exponent %s", (bits(0, eb, es), es));
        note("0 is all 0s; it cannot be normalised");
        return true;
    }
    /* as AQA works it: the positive number normalised (0.1...), then for a negative one the
       mantissa's two's complement; 1.1000... (a power of 2) then moves left one more */
    int e = 0;
    double ax = fabs(x);
    while(ax >= 1) { ax /= 2; e++; }
    while(ax < 0.5) { ax *= 2; e--; }
    int64_t mp = (int64_t)floor(ax * ldexp(1, f) + 0.5);
    if(mp >= ((int64_t)1 << f)) { e++; mp >>= 1; }     /* rounded up to 1.0 */
    int ep = e;
    int64_t mi = x < 0 ? -mp : mp;
    bool pow2 = x < 0 && mp == ((int64_t)1 << (f - 1));
    if(pow2) { mi = -((int64_t)1 << f); e--; }
    if(e > emax) {
        answer("Overflow: too large for %d exponent bits", eb);
        range_float(mb, eb);
        return true;
    }
    if(e < emin) {
        answer("Underflow: too small for %d exponent bits", eb);
        range_float(mb, eb);
        return true;
    }
    uint64_t m = (uint64_t)mi & ((1ull << mb) - 1);
    mant_text(m, mb, ms);
    bits((uint64_t)e & ((1ull << eb) - 1), eb, es);
    double stored = (double)mi * ldexp(1, e - f);
    answer("Mantissa %s", ms);
    answer("Exponent %s", es);
    working();
    char pm[64], pe[12];
    mant_text((uint64_t)mp, mb, pm);
    i64_text(ep, pe);
    /* |x| in binary: whole part, point, up to the stored bits and a few more */
    {
        double w = floor(fabs(x)), fr = fabs(x) - w;
        char wb[80] = "", fb[48] = "";
        uint64_t wi = (uint64_t)w;
        if(wi) { int nb = 0; while((wi >> nb) > 1) nb++; bits(wi, nb + 1, wb); }
        else strcpy(wb, "0");
        int k = 0;
        while(fr > 0 && k < 16) { fr *= 2; fb[k++] = fr >= 1 ? '1' : '0'; if(fr >= 1) fr -= 1; }
        fb[k] = 0;
        say("%s%s = %s%s%s%s", x < 0 ? "-" : "", xs[0] == '-' ? xs + 1 : xs, x < 0 ? "-" : "", wb, k ? "." : "", fb);
        if(fr > 0) note("(its binary goes on: it cannot be stored exactly)");
    }
    char ev[12], mv[48];
    i64_text(e, ev);
    dyadic(mi, f, mv);
    say("Point moved to start 0.1: %s \xa9 2^%s", pm, pe);
    if(x < 0) {
        char fl[64], neg[64];
        mant_text(~(uint64_t)mp & ((1ull << mb) - 1), mb, fl);
        mant_text((uint64_t)(-mp) & ((1ull << mb) - 1), mb, neg);
        say("Negative: flip the mantissa %s, add 1: %s", fl, neg);
        if(pow2) say("It starts 11: move left 1 (1.0000...), exponent %s - 1 = %s", pe, ev);
    }
    say("Mantissa %s (%d bits) = %s", ms, mb, mv);
    say("Exponent %s = %s (%d-bit two's complement)", es, ev, eb);
    char st[80];
    dyadic(mi, f - e, st);
    if(stored != x) {
        say("Stored value: %s (nearest that fits)", st);
        char ae[48], re[48];
        sf4(fabs(stored - x), ae);
        sf4(fabs(stored - x) / fabs(x), re);
        say("Absolute error = |%s - %s| = %s", st, xs, ae);
        char rp[48];
        sf4(fabs(stored - x) / fabs(x) * 100, rp);
        say("Relative error = %s \xb9 %s = %s (%s%%)", ae, xs[0] == '-' ? xs + 1 : xs, re, rp);
    }
    else say("Stored exactly: %s", st);
    range_float(mb, eb);
    return true;
}

//--- Tool: fixed point -----------------------------------------------------------------

static bool run_fixed(void)
{
    int t = T_FIXED, mode = choice(t, 0), sign = choice(t, 4) == 1 ? 0 : 1;     /* 0 two's, 1 unsigned */
    char b[64], s[80], vs[80];
    if(mode == 0) {
        char in[VLEN];
        strip(fv[t][1], in);
        char const *dot = strchr(in, '.');
        int after = dot ? (int)strlen(dot + 1) : -1;
        if(!dot) return err("Number: binary with its point", "e.g. 0101.1010");
        char digits[VLEN];
        int k = 0;
        for(char const *p = in; *p; p++) if(*p != '.') digits[k++] = *p;
        digits[k] = 0;
        uint64_t v;
        int n;
        if(!read_bin(digits, &v, &n)) return err("Number: binary digits", "0 and 1, and one point");
        int64_t iv = value_of(v, n, sign);
        dyadic(iv, after, vs);
        answer("%s = %s", in, vs);
        working();
        /* place values: 2^(n-after-1) ... 2^-after */
        char row1[200] = "";
        int r = 0;
        for(int i = 0; i < n; i++) {
            if(!((v >> (n - 1 - i)) & 1)) continue;
            int p = n - after - 1 - i;
            char pv[32];
            if(p >= 0) i64_text((int64_t)1 << p, pv); else dyadic(1, -p, pv);
            bool neg = i == 0 && sign == 0;
            APP(row1, r, "%s%s", r ? (neg ? " - " : " + ") : (neg ? "-" : ""), pv);
        }
        if(!r) strcpy(row1, "0");
        int ones = 0;
        for(int i = 0; i < n; i++) ones += (v >> i) & 1;
        note("Place values: ..., 4, 2, 1 . 0.5, 0.25, 0.125, ...%s", sign == 0 ? " (left bit negative)" : "");
        if(ones <= 8) say("= %s = %s", row1, vs);
        dyadic(1, after, s);
        note("Precision: steps of %s (1 \xb9 2^%d)", s, after);
        return true;
    }
    double x;
    int64_t n64, a64;
    if(!read_dec(fv[t][1], &x)) return err("Number: a decimal", "e.g. 5.625");
    if(!read_num(t, 2, &n64) || n64 < 2 || n64 > 32) return err("Bits: 2 to 32", NULL);
    if(!read_num(t, 3, &a64) || a64 < 0 || a64 >= n64) return err("After Point: 0 to Bits - 1", NULL);
    int n = (int)n64, f = (int)a64;
    double scaled = x * ldexp(1, f);
    int64_t q = (int64_t)floor(scaled + 0.5);
    int64_t lo = sign == 1 ? 0 : -((int64_t)1 << (n - 1)), hi = sign == 1 ? ((int64_t)1 << n) - 1 : ((int64_t)1 << (n - 1)) - 1;
    char xs[48];
    strip(fv[t][1], xs);
    if(q < lo || q > hi) {
        char l1[48], l2[48];
        dyadic(lo, f, l1); dyadic(hi, f, l2);
        answer("%s does not fit", xs);
        note("Range: %s to %s", l1, l2);
        return true;
    }
    uint64_t v = (uint64_t)q & ((1ull << n) - 1);
    bits(v, n, b);
    char pt[64];
    int k = 0;
    for(int i = 0; i < n; i++) { if(i == n - f) pt[k++] = '.'; pt[k++] = b[i]; }
    pt[k] = 0;
    answer("%s = %s", xs, pt);
    working();
    if(q < 0) {
        char p[48], fl[48];
        uint64_t pos = (uint64_t)(-q);
        bits(pos, n, p);
        bits(~pos & ((1ull << n) - 1), n, fl);
        dyadic(-q, f, s);
        note("%s in binary (point ignored), then flip every bit and add 1:", s);
        row(s, p, n);
        row("Flip", fl, n);
        row("Add 1", b, n);
    }
    else {
        char row1[200] = "";
        int r = 0;
        for(int i = 0; i < n; i++) {
            if(!((v >> (n - 1 - i)) & 1)) continue;
            int p = n - f - 1 - i;
            char pv[32];
            if(p >= 0) i64_text((int64_t)1 << p, pv); else dyadic(1, -p, pv);
            APP(row1, r, "%s%s", r ? " + " : "", pv);
        }
        if(!r) strcpy(row1, "0");
        dyadic(q, f, vs);
        int ones = 0;
        for(int i = 0; i < n; i++) ones += (v >> i) & 1;
        if(ones <= 8) say("%s = %s", vs, row1);
    }
    dyadic(q, f, vs);
    if((double)q != scaled) {
        char ae[48], re[48];
        say("Not exact: nearest is %s", vs);
        sf4(fabs((double)q / ldexp(1, f) - x), ae);
        say("Absolute error = %s", ae);
        sf4(fabs((double)q / ldexp(1, f) - x) / fabs(x), re);
        say("Relative error = %s \xb9 %s = %s", ae, xs[0] == '-' ? xs + 1 : xs, re);
    }
    dyadic(1, f, s);
    note("Precision: steps of %s", s);
    {
        char l1[48], l2[48];
        dyadic(lo, f, l1); dyadic(hi, f, l2);
        note("Range: %s to %s", l1, l2);
    }
    return true;
}

//--- Tool: shifts and masks --------------------------------------------------------------

static bool run_shift(void)
{
    int t = T_SHIFT, op = choice(t, 1);
    uint64_t v;
    int n;
    if(!read_bin(fv[t][0], &v, &n)) return err("Value: binary digits", "0 and 1, at most 32");
    uint64_t mask = (1ull << n) - 1, r;
    char sv[48], sr[48], sm[48], d1[24], d2[24];
    bits(v, n, sv);
    static char const *const name[9] = { "LSL", "LSR", "ASL", "ASR", "Circ L", "Circ R", "AND", "OR", "XOR" };
    if(op >= 6) {
        uint64_t m;
        int nm;
        if(!read_bin(fv[t][3], &m, &nm)) return err("Mask: binary digits", "0 and 1");
        if(nm > n) return err("The mask has more bits", "than the value");
        r = op == 6 ? v & m : op == 7 ? v | m : v ^ m;
        bits(m, n, sm);
        if(n > 16) { char g[48]; bits4(r, n, g); answer("Result %s", g); }
        else { bits(r, n, sr); answer("Result %s", sr); }
        bits(r, n, sr);
        working();
        row("Value", sv, n);
        row(name[op], sm, n);
        row("Result", sr, n);
        if(op == 6) note("AND: a 0 in the mask clears the bit (0), a 1 keeps it");
        if(op == 7) note("OR: a 1 in the mask sets the bit (1), a 0 keeps it");
        if(op == 8) note("XOR: a 1 in the mask flips (toggles) the bit, a 0 keeps it");
        return true;
    }
    int64_t k64;
    if(!read_num(t, 2, &k64) || k64 < 0 || k64 > n) return err("Places: 0 to the number", "of bits");
    int k = (int)k64;
    char lost[48] = "";
    switch(op) {
    case 0: case 2:
        r = (v << k) & mask;
        if(k) bits(v >> (n - k), k, lost);
        break;
    case 1:
        r = v >> k;
        if(k) bits(v & ((1ull << k) - 1), k, lost);
        break;
    case 3: {
        int64_t sv64 = value_of(v, n, 0);
        r = (uint64_t)(sv64 >> k) & mask;
        if(k) bits(v & ((1ull << k) - 1), k, lost);
        break;
    }
    case 4: r = k % n ? ((v << (k % n)) | (v >> (n - k % n))) & mask : v; break;
    default: r = k % n ? ((v >> (k % n)) | (v << (n - k % n))) & mask : v; break;
    }
    if(n > 16) { char g[48]; bits4(r, n, g); answer("Result %s", g); }
    else { bits(r, n, sr); answer("Result %s", sr); }
    bits(r, n, sr);
    working();
    char lab[16];
    snprintf(lab, sizeof lab, "%s %d", name[op], k);
    row("Value", sv, n);
    row(lab, sr, n);
    if(lost[0]) say("Bits off the %s end (lost): %s", op == 0 || op == 2 ? "left" : "right", lost);
    switch(op) {
    case 0: note("Logical left: 0s come in on the right"); break;
    case 1: note("Logical right: 0s come in on the left"); break;
    case 2: note("Arithmetic left: as logical left; if the sign bit changes, overflow"); break;
    case 3: note("Arithmetic right: copies of the sign bit come in on the left (keeps the sign)"); break;
    default: note("Circular: the bits that go off one end come in at the other"); break;
    }
    if(op == 0 || op == 2) {
        i64_text((int64_t)value_of(v, n, op == 2 ? 0 : 1), d1);
        i64_text((int64_t)value_of(r, n, op == 2 ? 0 : 1), d2);
        bool lost1 = op == 0 ? (k && (v >> (n - k))) : (value_of(v, n, 0) * ((int64_t)1 << k) != value_of(r, n, 0));
        if(lost1) say("%s \xa9 2^%d does not fit: %s (overflow)", d1, k, d2);
        else { char pw[24]; i64_text((int64_t)1 << k, pw); say("Multiplies by 2^%d: %s \xa9 %s = %s", k, d1, pw, d2); }
    }
    if(op == 1 || op == 3) {
        i64_text((int64_t)value_of(v, n, op == 3 ? 0 : 1), d1);
        i64_text((int64_t)value_of(r, n, op == 3 ? 0 : 1), d2);
        char pw[24]; i64_text((int64_t)1 << k, pw);
        say("Divides by 2^%d, rounding down: %s \xb9 %s = %s", k, d1, pw, d2);
    }
    return true;
}

//--- Tool: file sizes and units ------------------------------------------------------------

static void sizes(double bitsv)
{
    char t[48];
    static char const *const u[10] = { "bits", "bytes", "kB", "KiB", "MB", "MiB", "GB", "GiB", "TB", "TiB" };
    num_text(bitsv, t); say("= %s bits", t);
    num_text(bitsv / 8, t); say("= %s bytes (\xb9 8)", t);
    for(int i = 2; i < 10; i++) {
        int p = i / 2;                  /* kilo .. tera */
        double d = i % 2 ? pow(1024, p) : pow(1000, p);
        num_text(bitsv / 8 / d, t);
        say("= %s %s (\xb9 %s%s)", t, u[i], i % 2 ? "1024" : "1000", p > 1 ? (p == 2 ? "^2" : p == 3 ? "^3" : "^4") : "");
    }
    (void)u;
}

static bool run_size(void)
{
    int t = T_SIZE, find = choice(t, 0);
    double a, b, c;
    char s1[48], s2[48], s3[48], r[48];
    if(find == 2) {
        if(!read_dec(fv[t][1], &a) || a < 0) return err("Value: a number", NULL);
        static double const mult[10] = { 1, 8, 8e3, 8192, 8e6, 8388608, 8e9, 8589934592.0, 8e12, 8796093022208.0 };
        static char const *const u[10] = { "bits", "bytes", "kB", "KiB", "MB", "MiB", "GB", "GiB", "TB", "TiB" };
        int k = choice(t, 4);
        num_text(a, s1);
        num_text(a * mult[k] / 8, s2);
        answer("%s %s = %s bytes", s1, u[k], s2);
        working();
        note("kilo, mega, giga, tera: \xa9 1000 each; kibi, mebi, gibi, tebi: \xa9 1024 each. 1 byte = 8 bits");
        sizes(a * mult[k]);
        return true;
    }
    if(!read_dec(fv[t][1], &a) || !read_dec(fv[t][2], &b) || !read_dec(fv[t][3], &c) || a < 0 || b < 0 || c < 0)
        return err("Fill in all three", "with numbers");
    num_text(a, s1); num_text(b, s2); num_text(c, s3);
    double bitsv = a * b * c;
    num_text(bitsv, r);
    if(find == 0) {
        char kb[48];
        num_text(bitsv / 8 / 1000, kb);
        answer("%s bits = %s kB", r, kb);
        working();
        say("Size = sample rate \xa9 resolution \xa9 seconds");
        say("= %s \xa9 %s \xa9 %s", s1, s2, s3);
        note("(Hz = samples a second; resolution in bits a sample)");
    }
    else {
        char kb[48];
        num_text(bitsv / 8 / 1000, kb);
        answer("%s bits = %s kB", r, kb);
        working();
        say("Size = width \xa9 height \xa9 colour depth");
        say("= %s \xa9 %s \xa9 %s", s1, s2, s3);
        if(c == floor(c) && c <= 48) {
            char cols[48];
            num_text(pow(2, c), cols);
            note("Colours: 2^%s = %s", s3, cols);
        }
        note("(colour depth in bits a pixel; metadata not counted)");
    }
    sizes(bitsv);
    return true;
}

//--- Tool: parity, majority vote, BCD, check digits -------------------------------------------

static bool run_check(void)
{
    int t = T_CHECK, find = choice(t, 0);
    char in[VLEN], b[48];
    strip(fv[t][1], in);
    if(find == 0) {
        uint64_t v;
        int n;
        if(!read_bin(in, &v, &n)) return err("Data Bits: binary digits", "0 and 1");
        int ones = 0;
        for(int i = 0; i < n; i++) ones += (v >> i) & 1;
        bool even = choice(t, 2) == 0;
        int p = even ? ones % 2 : !(ones % 2);
        bits(v, n, b);
        answer("Parity bit %d", p);
        answer("With it in front: %d%s", p, b);
        working();
        say("1s in %s: %d (%s)", b, ones, ones % 2 ? "odd" : "even");
        if(even) say("Even parity: the 1s in all the bits must be even, so the parity bit is %d", p);
        else say("Odd parity: the 1s in all the bits must be odd, so the parity bit is %d", p);
        note("A check counts the 1s again: wrong count = an error (two flipped bits are not seen)");
        return true;
    }
    if(find == 1) {
        uint64_t v;
        int n;
        if(!read_bin(in, &v, &n)) return err("Bits Received: binary digits", "0 and 1");
        if(n % 3) return err("Bits Received: each bit sent", "3 times (a multiple of 3)");
        char out[16], groups[200] = "";
        int k = 0, g = 0;
        for(int i = 0; i < n; i += 3) {
            int a = (v >> (n - 1 - i)) & 1, bb = (v >> (n - 2 - i)) & 1, c = (v >> (n - 3 - i)) & 1;
            int m = a + bb + c >= 2;
            out[g++] = (char)('0' + m);
            APP(groups, k, "%s%d%d%d>%d%s", k ? " " : "", a, bb, c, m, (a == bb && bb == c) ? "" : "*");
        }
        out[g] = 0;
        answer("Data: %s", out);
        working();
        say("Each group of 3 gives the bit most of them are:");
        say("%s", groups);
        note("* a group that disagreed: an error corrected");
        return true;
    }
    if(find == 2) {
        int64_t x;
        if(!read_int(in, &x) || x < 0) return err("Number: a whole number", "0 or more (denary)");
        char ds[24], out[200] = "", work[200] = "";
        i64_text(x, ds);
        int k = 0, w = 0;
        for(char const *p = ds; *p; p++) {
            bits((uint64_t)(*p - '0'), 4, b);
            APP(out, k, "%s%s", k ? " " : "", b);
            APP(work, w, "%s%c=%s", w ? ", " : "", *p, b);
        }
        answer("BCD: %s", out);
        working();
        say("Each denary digit in 4 bits: %s", work);
        note("BCD codes each digit on its own (not the whole number in binary)");
        return true;
    }
    if(find == 3) {
        uint64_t v;
        int n;
        if(!read_bin(in, &v, &n)) return err("BCD: binary digits", "0 and 1");
        if(n % 4) return err("BCD: groups of 4 bits", NULL);
        char out[16], work[200] = "";
        int w = 0;
        for(int i = 0; i < n; i += 4) {
            int d = (int)((v >> (n - 4 - i)) & 15);
            if(d > 9) return err("Not BCD: a group is", "more than 9 (1010 to 1111)");
            out[i / 4] = (char)('0' + d);
            bits((uint64_t)d, 4, b);
            APP(work, w, "%s%s=%d", w ? ", " : "", b, d);
        }
        out[n / 4] = 0;
        answer("Denary: %s", out);
        working();
        say("Each 4 bits is one digit: %s", work);
        return true;
    }
    int need = find == 4 ? 12 : 9;
    if((int)strlen(in) != need) return err(find == 4 ? "Type the first 12 digits" : "Type the first 9 digits", NULL);
    for(int i = 0; i < need; i++) if(in[i] < '0' || in[i] > '9') return err("Digits 0-9 only", NULL);
    int sum = 0;
    char work[200] = "";
    int w = 0;
    for(int i = 0; i < need; i++) {
        int d = in[i] - '0', wt = find == 4 ? (i % 2 ? 3 : 1) : 10 - i;
        sum += d * wt;
        APP(work, w, "%s%d\xa9%d", w ? "+" : "", d, wt);
    }
    if(find == 4) {
        int c = (10 - sum % 10) % 10;
        answer("Check digit %d", c);
        answer("ISBN %s%d", in, c);
        working();
        note("Weights 1, 3, 1, 3, ...; the total with the check digit is a multiple of 10");
        say("%s = %d", work, sum);
        say("%d mod 10 = %d; (10 - %d) mod 10 = %d", sum, sum % 10, sum % 10, c);
    }
    else {
        int c = (11 - sum % 11) % 11;
        answer("Check digit %c", c == 10 ? 'X' : '0' + c);
        answer("ISBN %s%c", in, c == 10 ? 'X' : '0' + c);
        working();
        note("Weights 10, 9, ..., 2; the total with the check digit (weight 1) is a multiple of 11");
        say("%s = %d", work, sum);
        say("%d mod 11 = %d; (11 - %d) mod 11 = %d%s", sum, sum % 11, sum % 11, c, c == 10 ? " (written X)" : "");
    }
    note("A receiver works the same sum: a different digit = an error");
    return true;
}

//--- Tool: character codes ------------------------------------------------------------------

static char const *const ctrl[33] = { "NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL", "BS (backspace)", "TAB",
    "LF (new line)", "VT", "FF", "CR (return)", "SO", "SI", "DLE", "DC1", "DC2", "DC3", "DC4", "NAK", "SYN", "ETB",
    "CAN", "EM", "SUB", "ESC (escape)", "FS", "GS", "RS", "US", "space" };

static void code_lines(int c)
{
    char b[48], h[12];
    bits((uint64_t)c, c < 128 ? 7 : c < 256 ? 8 : 16, b);
    hex((uint64_t)c, c < 256 ? 8 : 16, h);
    say("Denary %d, hex %s", c, h);
    say("Binary %s%s", b, c < 128 ? " (7-bit ASCII)" : "");
    if(c < 128) {
        bits((uint64_t)c, 8, b);
        say("In a byte: %s", b);
    }
    say("Unicode U+%04X%s", c, c < 128 ? " (the first 128 are ASCII's)" : "");
    if(c >= 'A' && c <= 'Z') note("Lower case: add 32 (%c = %d)", c + 32, c + 32);
    if(c >= 'a' && c <= 'z') note("Upper case: take 32 (%c = %d)", c - 32, c - 32);
    if(c >= '0' && c <= '9') note("The digit's code is not its value: '%c' = %d", c, c);
}

static bool run_char(void)
{
    int t = T_CHAR;
    if(choice(t, 0) == 0) {
        char const *s = fv[t][1];
        if(!s[0]) return err("Character: type one", "(letters: ALPHA then the key)");
        int c = (unsigned char)s[0];
        if(s[1]) return err("One character only", NULL);
        if(c == 0xA9 || c == 0xB9 || c == 0x87) c = c == 0xA9 ? '*' : c == 0xB9 ? '/' : '-';
        answer("'%c' = %d", c, c);
        working();
        code_lines(c);
        return true;
    }
    uint64_t v;
    int n;
    int64_t x;
    int in = choice(t, 3);
    if(in == 0) { if(!read_int(fv[t][2], &x) || x < 0 || x > 0xffff) return err("Code: 0 to 65535", NULL); }
    else if(in == 1) { if(!read_bin(fv[t][2], &v, &n) || v > 0xffff) return err("Code: binary digits", "0 and 1"); x = (int64_t)v; }
    else { if(!read_hex(fv[t][2], &v, &n) || v > 0xffff) return err("Code: hex digits", "0-9, A-F"); x = (int64_t)v; }
    int c = (int)x;
    if(c < 33 || c == 127) answer("%d = %s", c, c == 127 ? "DEL" : ctrl[c]);
    else if(c < 127) answer("%d = '%c'", c, c);
    else answer("%d: not ASCII (0 to 127)", c);
    working();
    code_lines(c);
    if(c < 32 || c == 127) note("0-31 and 127: control codes, not printed");
    return true;
}

//--- Screens ------------------------------------------------------------------------------

static bool (*const run_tool[NT])(void) = { run_convert, run_arith, run_float, run_fixed, run_shift, run_size, run_check, run_char };

static void (*err_behind)(void);
static bool err(char const *l1, char const *l2)
{
    nl = 0;
    if(err_behind) popup_message(l1, l2, err_behind);
#ifdef M2_HOST
    else fprintf(stderr, "ERROR %s%s%s\n", l1, l2 ? " " : "", l2 ? l2 : "");
#endif
    return false;
}

static void status(void)
{
    os_clear();
    os_status(&img_sys_status);
    keypad_mod_icon(FR_X + 16, FR_Y);
}

static void pencil(int y)
{
    static uint16_t const pr[15] = { 0x0018, 0x003c, 0x001e, 0x00ce, 0x01e4, 0x03f0, 0x07f0,
        0x0fe0, 0x1fc0, 0x3f80, 0x7f00, 0xfe00, 0xfc00, 0xf800, 0xf000 };
    for(int j = 0; j < 15; j++)
        for(int i = 0; i < 15; i++)
            if((pr[j] >> (15 - i)) & 1) eq_bar(at_right(362 + i), y + 4 + j, at_right(362 + i), y + 4 + j, OS_WHITE);
}

/* the rows on show: the visible fields, then Execute */
static int rows[NF + 1], nrows;
static void list_rows(void)
{
    nrows = 0;
    for(int i = 0; i < tools[tool].nf; i++) if(visible(tool, i)) rows[nrows++] = i;
    rows[nrows++] = -1;
    if(line >= nrows) line = nrows - 1;
}

#define ROW0 48
#define VIS 7                           /* rows 48..215 */

static void draw_form(void)
{
    btool_t const *T = &tools[tool];
    list_rows();
    status();
    eq_put(0, 24, OSF_MATH, BLUE, T->title);
    if(line < top) top = line;
    if(line >= top + VIS) top = line - VIS + 1;
    for(int r = top; r < nrows && r < top + VIS; r++) {
        int y = ROW0 + 24 * (r - top);
        bool lit = r == line;
        if(rows[r] < 0) {
            dsubimage(FR_X + at_right(289), FR_Y + y, &img_eq_execute, 0, lit ? 24 : 0, 90, 24, DIMAGE_NONE);
            continue;
        }
        int i = rows[r];
        bfield_t const *f = &T->f[i];
        uint16_t fg = lit ? OS_WHITE : OS_BLACK;
        if(lit) eq_bar(0, y, at_right(378), y + 23, OS_BLACK);
        int x = eq_put(18, y, OSF_MATH, fg, label_of(tool, i));
        if(f->kind == BF_CHOICE) {
            char t[48];
            opt_text(f->opts, fc[tool][i], t, sizeof t);
            if(f->label[0] && f->label[strlen(f->label) - 1] != '=') x += 6;
            eq_put(x + 6, y + 3, OSF_MENU, fg, t);
        }
        else {
            char const *v = fv[tool][i];
            int room = at_right(358) - x, len = (int)strlen(v);
            if(18 * len <= room) eq_put(x, y, OSF_MATH, fg, v);
            else {                      /* too long for the big font: the small one, its end if need be */
                int fit = room / 10;
                char const *s = len > fit ? v + len - fit : v;
                bn_small_text(x, y + 4, s, fg);
            }
            if(lit && !fresh) {         /* typing: the cursor after the value */
                int w = 18 * len <= room ? 18 * len : 10 * (len < room / 10 ? len : room / 10);
                eq_bar(x + w, y + 2, x + w + 1, y + 21, fg);
            }
        }
        if(lit) pencil(y);
    }
}

#define RES_Y 48
#define PITCH 18
#define RVIS 9
static int rtop;

static void draw_result(void)
{
    status();
    eq_put(0, 24, OSF_MATH, BLUE, tools[tool].title);
    if(rtop > nl - RVIS) rtop = nl - RVIS;
    if(rtop < 0) rtop = 0;
    for(int i = rtop; i < nl && i < rtop + RVIS; i++) {
        int y = RES_Y + PITCH * (i - rtop);
        if(lkind[i] == 2) eq_put(4, y, OSF_MENU, OS_BLACK, ltext[i]);
        else bn_small_text(4, y + 2, ltext[i], lkind[i] == 1 ? BLUE : OS_BLACK);
#ifdef M2_HOST
        if(getenv("SIM_TEXTLOG")) fprintf(stderr, "BNLINE %s\n", ltext[i]);
#endif
    }
    if(nl > RVIS) {                     /* the scrollbar (as the Equation forms') */
        int track = at_bottom(214) - RES_Y;
        int y0 = RES_Y + track * rtop / nl, y1 = RES_Y + track * (rtop + RVIS) / nl - 1;
        eq_bar(at_right(381), y0, at_right(381), y1, OS_BLACK);
        eq_bar(at_right(380), y0 + 1, at_right(382), y1 - 1, OS_BLACK);
    }
}

/* the key typed into a field: a character, or 0 */
static char typed_char(int k, int mod, bool letters)
{
    if(mod == MOD_ALPHA || mod == MOD_ALOCK) {
        static int const keys[26] = { K_XTT, K_FRAC, K_SQRT, K_POW, K_SQUARE, K_EXP, K_COMMA, K_SIN, K_COS, K_TAN,
            K_LPAR, K_RPAR, K_7, K_8, K_9, K_4, K_5, K_6, K_MUL, K_DIV, K_1, K_2, K_3, K_PLUS, K_MINUS, K_0 };
        if(!letters) return 0;
        for(int i = 0; i < 26; i++) if(keys[i] == k) return (char)('A' + i);
        if(k == K_DOT) return ' ';
        return 0;
    }
    if(mod != MOD_NONE) return 0;
    static int const digit[10] = { K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9 };
    for(int i = 0; i < 10; i++) if(digit[i] == k) return (char)('0' + i);
    switch(k) {
    case K_XTT: return 'A';
    case K_FRAC: return 'B';
    case K_SQRT: return 'C';
    case K_POW: return 'D';
    case K_SQUARE: return 'E';
    case K_EXP: return 'F';
    case K_MINUS: return '-';
    case K_DOT: return '.';
    case K_PLUS: return letters ? '+' : 0;
    case K_MUL: return letters ? '*' : 0;
    case K_DIV: return letters ? '/' : 0;
    case K_LPAR: return letters ? '(' : 0;
    case K_RPAR: return letters ? ')' : 0;
    case K_COMMA: return letters ? ',' : 0;
    }
    return 0;
}

static bool execute(void)
{
    nl = 0;
    rtop = 0;
    err_behind = draw_form;
    bool ok = run_tool[tool]();
    err_behind = NULL;
    return ok;
}

/* a tool's screens; true: HOME */
static bool run_form(void)
{
    line = 0; top = 0;
    fresh = true;
    bool result = false;
    key_wait_release();
    while(1) {
        if(result) draw_result(); else draw_form();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        int mod = keypad_mod();
        if(k == K_SHIFT || k == K_ALPHA) { keypad_type(&(cursor_t){ NULL, 0 }, k); continue; }
        if(mod == MOD_SHIFT || mod == MOD_ALPHA) keypad_mod_clear();
        if(result) {
            if(k == K_UP && rtop > 0) rtop--;
            else if(k == K_DOWN && rtop < nl - RVIS) rtop++;
            else if(k == K_BACK || k == K_EXE || k == K_AC || k == K_PREVTAB) result = false;
            continue;
        }
        list_rows();
        int i = rows[line];
        if(k == K_BACK) return false;
        if(k == K_UP) { line = (line + nrows - 1) % nrows; fresh = true; continue; }
        if(k == K_DOWN) { line = (line + 1) % nrows; fresh = true; continue; }
        if(i < 0) {
            if(k == K_EXE || k == K_OK) result = execute();
            continue;
        }
        bfield_t const *f = &tools[tool].f[i];
        if(f->kind == BF_CHOICE) {
            if(k == K_EXE || k == K_OK || k == K_RIGHT) {
                popitem_t it[12];
                char names[12][40];
                int n = opt_count(f->opts);
                for(int j = 0; j < n && j < 12; j++) {
                    opt_text(f->opts, j, names[j], sizeof names[j]);
                    it[j] = (popitem_t){ names[j], NULL, j == fc[tool][i] ? POP_CHECK : 0 };
                }
                int p = popup_list(label_of(tool, i), it, n, fc[tool][i], draw_form);
                if(p >= 0) { fc[tool][i] = (uint8_t)p; line++; list_rows(); if(line >= nrows) line = nrows - 1; }
            }
            continue;
        }
        if(k == K_EXE || k == K_OK) { line = (line + 1) % nrows; fresh = true; continue; }
        char *v = fv[tool][i];
        if(k == K_AC) { v[0] = 0; fresh = false; continue; }
        if(k == K_DEL) { if(fresh) v[0] = 0; else if(v[0]) v[strlen(v) - 1] = 0; fresh = false; continue; }
        char c = typed_char(k, mod, tool == T_CHAR && i == 1);
        if(!c) continue;
        if(fresh) v[0] = 0;
        fresh = false;
        int n = (int)strlen(v);
        if(n < VLEN - 1) { v[n] = c; v[n + 1] = 0; }
    }
}

static void (*tools_behind)(void);
bool bn_tools(void (*behind)(void))
{
    init();
    tools_behind = behind;
    static int sel;
    while(1) {
        popitem_t it[NT];
        for(int t = 0; t < NT; t++) it[t] = (popitem_t){ tools[t].menu, NULL, 0 };
        int p = popup_list("Computer Science", it, NT, sel, behind);
        if(p < 0) return false;
        sel = p;
        tool = p;
        if(run_form()) return true;
    }
}

#ifdef M2_HOST
/* tests: SIM_BNTOOL="tool;field;field;..." (choices as their number): the result's lines on stderr */
bool bn_tool_harness(void)
{
    char const *s = getenv("SIM_BNTOOL");
    if(!s) return false;
    init();
    tool = atoi(s);
    char const *p = strchr(s, ';');
    for(int i = 0; p && i < tools[tool].nf; i++) {
        p++;
        char const *e = strchr(p, ';');
        int n = e ? (int)(e - p) : (int)strlen(p);
        char v[VLEN];
        if(n >= VLEN) n = VLEN - 1;
        memcpy(v, p, n); v[n] = 0;
        if(tools[tool].f[i].kind == BF_CHOICE) fc[tool][i] = (uint8_t)atoi(v);
        else strcpy(fv[tool][i], v);
        p = e;
    }
    nl = 0;
    err_behind = NULL;
    run_tool[tool]();
    for(int i = 0; i < nl; i++) fprintf(stderr, "%c%c%s\n", "  #="[lkind[i] == 2 ? 3 : lkind[i] == 1 ? 2 : 0], lcont[i] ? '+' : ' ', ltext[i]);
    exit(0);
}
#endif
