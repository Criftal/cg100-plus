/* CG100+: the Base-N app (OS 02.20), measured on the emulator (BASEN1, 9 Dec 2026;
   tests/basen1_ref, tests/basen1test.py).

   One calculation at a time, no history. The answer is shown in all four
   number systems at once.

   Screen: the System app's status bar (the battery; SHIFT / ALPHA at x 16).
   The line being typed: maths font, from x 0, its top at LINE_L. Under it the
   number system that typing uses, "[Decimal]" (menu font) and the FORMAT key's
   icon 12 px after its "]"; a dotted rule (row 94, every other column from 12
   to 368); Hex, Dec, Oct, Bin in blue and, after EXE, their values in the small
   maths font, 10 px a character (cells from x 13 and 53, rows 100, 122, 144, 166): Hex 8 digits, Dec signed, Oct 11 digits, Bin 32 digits in two
   rows (166, 184) of four groups of four.

   Keys (measured):
     0-9; A-F on the keys x,θ,t ... e^x (no ALPHA), in any number system;
     + - x / ( ); ALPHA FORMAT: Ans (the last answer; 0 when Base-N opens).
     CATALOG: Logic Operation (Neg(), Not(), and, or, xor, xnor), Base Prefix
     (d h b o: the number after it is in that system), Hex Value (A-F).
     FORMAT (also SHIFT FORMAT): the next number system, Decimal ->
     Hexadecimal -> Binary -> Octal; with an answer on show it also clears the
     line, otherwise the line stays.
     EXE: the answer (EXE on an empty line: nothing). With an answer on show,
     a typing key starts a new line (an operator too: no Ans), RIGHT edits the
     line from its start, AC clears; LEFT, DEL, UP, DOWN do nothing.
     AC on a line: clears it. BACK, UP, DOWN, TOOLS, SETTINGS, VARIABLE: nothing
     (CG100+: TOOLS opens the Computer Science tools, x_basen.c).
   Maths: 32-bit two's complement. Precedence: Neg( Not( and brackets, then
   the sign, x and / (and a number before a bracket), + -, and, then or xor
   xnor left to right. Division cuts the fraction off (towards 0). A missing
   ")" at the end is supplied.
   Errors (any key closes; the cursor goes where it went wrong):
     Syntax ERROR   a digit the number system does not have (at it), a
                    missing operand (at the operator), an extra ")" (at it)
     Math ERROR     division by 0 (at the divisor)
     Out of Domain  a number past 2147483647 in decimal, FFFFFFFF in the
                    others (at the digit that went past)
     Out of Range   an answer past the 32-bit range (at the right operand) */
#include "apps.h"
#include "osfont.h"
#include "math2d.h"
#include "catalog.h"
#include "basen.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern bopti_image_t img_sys_status;
bool keypad_type(cursor_t *c, int k);
int keypad_mod(void);
void keypad_mod_clear(void);

#define BLUE    0x001f
#define LINE_L  37              /* the typed line's top */
#define NAME_X  14
#define NAME_Y  73
#define ICON_Y  72
#define ICON_BG 0xffdf          /* the icon's square, 17 x 18 (255, 250, 255 on the OS's screen) */
#define ICON_DX 6               /* the icon's left column after the name's advance */
#define RULE_Y  94
#define LAB_X   13
#define VAL_X   53
#define ROW0    100
#define ROW_H   22

enum { MOD_NONE, MOD_SHIFT, MOD_ALPHA, MOD_ALOCK, MOD_ALOCK_SHIFT };    /* calc.c's */

int bn_base;                    /* 0 Decimal, 1 Hexadecimal, 2 Binary, 3 Octal (FORMAT's order); kept while CG100+ runs */
static char const *const base_name[4] = { "[Decimal]", "[Hexadecimal]", "[Binary]", "[Octal]" };
static int const radix_of[4] = { 10, 16, 2, 8 };

static expr_t *line;
static cursor_t cur;
static bool shown;              /* an answer is on show */
static bool no_cursor;          /* behind an error popup */
static int32_t answer;          /* ... its value */
int32_t bn_ans;                 /* Ans (0 when Base-N opens) */

/* The FORMAT key's icon after the number system's name: its black, 17 x 17 from ICON_Y (cut from the OS's screen) */
static uint32_t const fmt_icon[17] = {
    0x007c0, 0x01c70, 0x0701c, 0x04784, 0x0c856, 0x09032, 0x18073, 0x10001, 0x13bb9, 0x10001, 0x19c03, 0x09812, 0x0d426, 0x043c4, 0x0701c, 0x01c70, 0x007c0 };

//--- Drawing -------------------------------------------------------------------------

static void px(int x, int y, uint16_t c)
{
    if(x < 0 || y < 0 || x >= FR_W || y >= FR_H) return;
    gint_vram[DWIDTH * (FR_Y + y) + FR_X + x] = c;
}

/* text in the small maths font, 10 px a character (frame coordinates: the cells' top left) */
void bn_small_text(int x, int y, char const *s, uint16_t c)
{
    for(; *s; s++, x += 10)
        if(*s != ' ') m2_small_char(x, y, (unsigned char)*s, c);
}

/* a value: its hex letters are the bold A-F (1A-1F), its minus the negative sign (87) */
void bn_small_value(int x, int y, char const *s, uint16_t c)
{
    for(; *s; s++, x += 10) {
        unsigned char ch = (unsigned char)*s;
        if(ch >= 'A' && ch <= 'F') ch = (unsigned char)(0x1a + ch - 'A');
        if(ch == '-') ch = 0x87;
        if(ch != ' ') m2_small_char(x, y, ch, c);
    }
}

static void bits_text(uint32_t v, int from, char *out)     /* 16 bits from bit from-1 down, in fours */
{
    int n = 0;
    for(int b = from - 1; b >= from - 16; b--) {
        out[n++] = (char)('0' + ((v >> b) & 1));
        if(b % 4 == 0 && b != from - 16) out[n++] = ' ';
    }
    out[n] = 0;
}

static void draw_values(int32_t v)
{
    char t[40];
    uint32_t u = (uint32_t)v;
    snprintf(t, sizeof t, "%08lX", (unsigned long)u);
    bn_small_value(VAL_X, ROW0, t, OS_BLACK);
    snprintf(t, sizeof t, "%ld", (long)v);
    bn_small_value(VAL_X, ROW0 + ROW_H, t, OS_BLACK);
    snprintf(t, sizeof t, "%011lo", (unsigned long)u);
    bn_small_value(VAL_X, ROW0 + 2 * ROW_H, t, OS_BLACK);
    bits_text(u, 32, t);
    bn_small_value(VAL_X, ROW0 + 3 * ROW_H, t, OS_BLACK);
    bits_text(u, 16, t);
    bn_small_value(VAL_X, ROW0 + 3 * ROW_H + 18, t, OS_BLACK);
}

/* The typed line scrolls a character at a time (measured): the cursor stays between the 2nd
   character's place and x 360; with an answer on show the line is drawn from its start. A
   character that does not fit whole before x 378 is left out. */
static int scroll;              /* the first item shown */

static int width_to(int n)      /* the width of items 0..n-1 */
{
    if(n <= 0) return 0;
    expr_t *part = m2_copy_range(line, 0, n);
    int w = 0, up, down;
    if(part) { m2_measure(part, &w, &up, &down); m2_free(part); }
    return w;
}

static void draw_line(void)
{
    bool cursor = !shown && !no_cursor;
    int s = 0;
    if(!shown && no_cursor) s = scroll;           /* behind an error popup: as it was at EXE */
    else if(!shown) {
        if(scroll > line->n) scroll = line->n;
        if(cur.pos - scroll < 1) scroll = cur.pos > 0 ? cur.pos - 1 : 0;
        while(width_to(cur.pos) - width_to(scroll) > 360) scroll++;
        s = scroll;
    }
    int x0, x1, y0, y1;
    m2_clip_get(&y0, &y1, &x0, &x1);
    m2_clip_x(0, 377);
    m2_whole_chars = true;
    m2_no_box = true;
    m2_cursor_off = !cursor;    /* (measured: behind a popup the brackets stay blue, with no cursor) */
    m2_draw(line, -width_to(s), LINE_L, shown ? NULL : &cur);
    m2_cursor_off = false;
    m2_no_box = false;
    m2_whole_chars = false;
    m2_clip_x(x0, x1);
}

static void draw(void)
{
    os_clear();
    os_status(&img_sys_status);
    keypad_mod_icon(FR_X + 16, FR_Y);
    draw_line();
    int x = os_text(FR_X + NAME_X, FR_Y + NAME_Y, OSF_MENU, OS_BLACK, base_name[bn_base]) - FR_X;
    for(int r = 0; r < 18; r++)
        for(int c = 0; c < 17; c++) px(x + ICON_DX + c, ICON_Y + r, ICON_BG);
    for(int r = 0; r < 17; r++)
        for(int c = 0; c < 17; c++)
            if((fmt_icon[r] >> (16 - c)) & 1) px(x + ICON_DX + c, ICON_Y + r, OS_BLACK);
    for(int c = 12; c <= 368; c += 2) px(c, RULE_Y, OS_BLACK);
    static char const *const lab[4] = { "Hex", "Dec", "Oct", "Bin" };
    for(int i = 0; i < 4; i++)
        bn_small_text(LAB_X, ROW0 + i * ROW_H, lab[i], BLUE);
    if(shown) draw_values(answer);
}

//--- Evaluation ----------------------------------------------------------------------

enum { T_END, T_NUM, T_ANS, T_PLUS, T_MINUS, T_MUL, T_DIV, T_LPAR, T_RPAR, T_NEG, T_NOT,
       T_AND, T_OR, T_XOR, T_XNOR };

typedef struct { uint8_t kind; int at; int64_t v; } tok_t;
#define MAXTOK 128

static tok_t tk[MAXTOK];
static int ntk, ti, err, err_at;

static int digit_of(uint16_t code)
{
    if(code >= '0' && code <= '9') return code - '0';
    if(code >= 0x1a && code <= 0x1f) return 10 + code - 0x1a;
    return -1;
}

static int prefix_of(uint16_t code)
{
    switch(code) { case 'd': return 10; case 'h': return 16; case 'b': return 2; case 'o': return 8; }
    return 0;
}

static int word_of(item_t const *it)
{
    if(it->code < 0xD000) return -1;
    char const *t = m2_token_text(it->code);
    static char const *const w[] = { "Neg(", "Not(", "and", "or", "xor", "xnor" };
    static uint8_t const k[] = { T_NEG, T_NOT, T_AND, T_OR, T_XOR, T_XNOR };
    for(int i = 0; i < 6; i++)
        if(!strcmp(t, w[i])) return k[i];
    if(it->code == TOK_ANS) return T_ANS;
    return -1;
}

static bool fail(int e, int at)
{
    if(!err) { err = e; err_at = at; }
    return false;
}

/* The items of e as tokens; numbers checked and read (a prefix then digits) */
static bool lex(expr_t const *e, int radix)
{
    ntk = 0;
    for(int i = 0; i < e->n; ) {
        item_t const *it = &e->it[i];
        if(ntk >= MAXTOK - 1) return fail(BN_SYNTAX, i);
        if(it->kind != IT_CHAR) return fail(BN_SYNTAX, i);
        int r = radix, at = i;
        if(prefix_of(it->code)) {
            r = prefix_of(it->code);
            i++;
            if(i >= e->n || e->it[i].kind != IT_CHAR || digit_of(e->it[i].code) < 0) return fail(BN_SYNTAX, i < e->n ? i : e->n - 1);
            it = &e->it[i];
        }
        if(digit_of(it->code) >= 0) {
            uint64_t v = 0, lim = r == 10 ? 0x7fffffffu : 0xffffffffu;
            for(; i < e->n && e->it[i].kind == IT_CHAR && digit_of(e->it[i].code) >= 0; i++) {
                int d = digit_of(e->it[i].code);
                if(d >= r) return fail(BN_SYNTAX, i);
                v = v * r + d;
                if(v > lim) return fail(BN_DOMAIN, i);
            }
            tk[ntk++] = (tok_t){ T_NUM, at, (int64_t)(int32_t)(uint32_t)v };
            continue;
        }
        int k = -1;
        switch(it->code) {
        case '+': k = T_PLUS; break;
        case '-': k = T_MINUS; break;
        case 0xA9: k = T_MUL; break;
        case 0xB9: k = T_DIV; break;
        case '(': k = T_LPAR; break;
        case ')': k = T_RPAR; break;
        default: k = word_of(it);
        }
        if(k < 0) return fail(BN_SYNTAX, i);
        tk[ntk++] = (tok_t){ (uint8_t)k, i, k == T_ANS ? bn_ans : 0 };
        i++;
    }
    tk[ntk] = (tok_t){ T_END, e->n > 0 ? e->n - 1 : 0, 0 };     /* (measured: an error at the end puts the cursor before the last item) */
    return true;
}

static bool in_range(int64_t v) { return v >= -2147483648LL && v <= 2147483647LL; }

static bool orx(int64_t *v);

/* Where an error is reported (measured): the token the evaluator is looking at, which for an
   operator's result is the one after its right operand; at the end, the last item */
static int here(void) { return tk[ti].at; }

static bool primary(int64_t *v)
{
    tok_t t = tk[ti];
    switch(t.kind) {
    case T_NUM: case T_ANS:
        ti++; *v = t.v; return true;
    case T_LPAR: case T_NEG: case T_NOT:
        ti++;
        if(!orx(v)) return false;
        if(tk[ti].kind == T_RPAR) ti++;
        else if(tk[ti].kind != T_END) return fail(BN_SYNTAX, here());
        if(t.kind == T_NEG) {
            *v = -*v;
            if(!in_range(*v)) return fail(BN_RANGE, here());
        }
        if(t.kind == T_NOT) *v = (int32_t)~(uint32_t)(int32_t)*v;
        return true;
    default:
        return fail(BN_SYNTAX, here());
    }
}

static bool unary(int64_t *v)
{
    int k = tk[ti].kind;
    if(k == T_PLUS || k == T_MINUS) {
        ti++;
        if(!unary(v)) return false;
        if(k == T_MINUS) *v = -*v;
        return in_range(*v) || fail(BN_RANGE, here());
    }
    return primary(v);
}

static bool starts_value(int k) { return k == T_NUM || k == T_ANS || k == T_LPAR || k == T_NEG || k == T_NOT; }

static bool mul(int64_t *v)
{
    if(!unary(v)) return false;
    while(1) {
        int k = tk[ti].kind;
        bool implicit = starts_value(k);
        if(k != T_MUL && k != T_DIV && !implicit) return true;
        if(!implicit) ti++;
        int64_t b;
        if(!unary(&b)) return false;
        if(k == T_DIV) {
            if(b == 0) return fail(BN_MATH, here());
            *v = *v / b;
        }
        else *v = *v * b;
        if(!in_range(*v)) return fail(BN_RANGE, here());
    }
}

static bool add(int64_t *v)
{
    if(!mul(v)) return false;
    while(tk[ti].kind == T_PLUS || tk[ti].kind == T_MINUS) {
        int k = tk[ti++].kind;
        int64_t b;
        if(!mul(&b)) return false;
        *v = k == T_PLUS ? *v + b : *v - b;
        if(!in_range(*v)) return fail(BN_RANGE, here());
    }
    return true;
}

static bool andx(int64_t *v)
{
    if(!add(v)) return false;
    while(tk[ti].kind == T_AND) {
        ti++;
        int64_t b;
        if(!add(&b)) return false;
        *v = (int32_t)((uint32_t)*v & (uint32_t)b);
    }
    return true;
}

static bool orx(int64_t *v)
{
    if(!andx(v)) return false;
    while(tk[ti].kind == T_OR || tk[ti].kind == T_XOR || tk[ti].kind == T_XNOR) {
        int k = tk[ti++].kind;
        int64_t b;
        if(!andx(&b)) return false;
        uint32_t x = (uint32_t)*v, y = (uint32_t)b;
        *v = (int32_t)(k == T_OR ? x | y : k == T_XOR ? x ^ y : ~(x ^ y));
    }
    return true;
}

int bn_eval(expr_t const *e, int radix, int32_t *out, int *at)
{
    err = BN_OK; err_at = 0; ti = 0;
    int64_t v = 0;
    if(lex(e, radix) && orx(&v) && tk[ti].kind != T_END) fail(BN_SYNTAX, here());
    if(at) *at = err_at;
    if(!err) *out = (int32_t)v;
    return err;
}

//--- Keys ----------------------------------------------------------------------------

static char const *const err_text[] = { "", "Syntax ERROR", "Math ERROR", "Out of Domain", "Out of Range" };

static void execute(void)
{
    if(m2_empty(line)) return;
    int32_t v;
    int at, e = bn_eval(line, radix_of[bn_base], &v, &at);
    if(e) {
        shown = false;
        no_cursor = true;
        popup_message(err_text[e], NULL, draw);
        no_cursor = false;
        cur.e = line;
        cur.pos = at;
        scroll = 0;             /* (measured: behind the popup the line is as it was; after it, the cursor is placed from the start) */
        return;
    }
    answer = bn_ans = v;
    shown = true;
}

static void clear_line(void)
{
    m2_clear(line);
    cur = (cursor_t){ line, 0 };
    shown = false;
    scroll = 0;
}

/* What a key types: a Casio code, TOK_ANS, or 0 */
static uint16_t typed(int k, int mod)
{
    if(mod == MOD_ALPHA || mod == MOD_ALOCK) return k == K_FORMAT ? TOK_ANS : 0;
    if(mod != MOD_NONE) return 0;
    switch(k) {
    case K_0: case K_1: case K_2: case K_3: case K_4:
    case K_5: case K_6: case K_7: case K_8: case K_9: {
        static int const keys[10] = { K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9 };
        for(int i = 0; i < 10; i++) if(keys[i] == k) return (uint16_t)('0' + i);
        return 0;
    }
    case K_XTT: return 0x1a;
    case K_FRAC: return 0x1b;
    case K_SQRT: return 0x1c;
    case K_POW: return 0x1d;
    case K_SQUARE: return 0x1e;
    case K_EXP: return 0x1f;
    case K_PLUS: return '+';
    case K_MINUS: return '-';
    case K_MUL: return 0xA9;
    case K_DIV: return 0xB9;
    case K_LPAR: return '(';
    case K_RPAR: return ')';
    }
    return 0;
}

static bool go_home;

static void key(int k)
{
    int mod = keypad_mod();
    if(k == K_SHIFT || k == K_ALPHA) {
        keypad_type(&(cursor_t){ NULL, 0 }, k);
        return;
    }
    if(mod == MOD_SHIFT || mod == MOD_ALPHA) keypad_mod_clear();
    if(k == K_FORMAT && mod != MOD_ALPHA && mod != MOD_ALOCK) {
        bn_base = (bn_base + 1) % 4;
        if(shown) clear_line();
        return;
    }
    if(k == K_TOOLS && os_extras && mod == MOD_NONE) {
        catalog_behind = draw;
        if(bn_tools(draw)) go_home = true;
        return;
    }
    uint16_t code = typed(k, mod);
    if(code || k == K_CATALOG) {
        if(shown) clear_line();
        if(k == K_CATALOG) {
            catalog_behind = draw;
            catalog_solid_edge = true;
            no_cursor = true;           /* (measured: no cursor behind the Catalog) */
            catalog_run(&cur, 13);
            no_cursor = false;
            catalog_solid_edge = false;
            if(catalog_go_home) { catalog_go_home = false; go_home = true; }
        }
        else m2_insert_char(&cur, code);
        return;
    }
    switch(k) {
    case K_EXE:
        if(!shown) execute();
        break;
    case K_AC:
        clear_line();
        break;
    case K_RIGHT:
        if(shown) { shown = false; cur = (cursor_t){ line, 0 }; scroll = 0; }
        else m2_right(&cur);
        break;
    case K_LEFT:
        if(!shown) m2_left(&cur);
        break;
    case K_DEL:
        if(!shown) m2_delete(&cur);
        break;
    }
}

#ifdef M2_HOST
bool bn_tool_harness(void);
#endif

os_next_t basen_run(void)
{
#ifdef M2_HOST
    if(bn_tool_harness()) return GO_QUIT;
#endif
    if(!line) line = m2_new(NULL, 0, false);
    clear_line();
    bn_ans = 0;
    key_wait_release();
    while(1) {
        draw();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return GO_HOME;
        key(k);
        if(go_home) { go_home = false; return GO_HOME; }
    }
}
