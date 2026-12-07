/* NOV0FIX1: printed notation in CG+ setup fields (never Calculate's line, never Casio's Solver).

   A function key opens a bracket that printed maths never closes. In a CG+ field, a function's own
   bracket that the student left open closes before the next top-level +, -, =, comma, the next function
   name, or the end of the field ("cos 4θ + 2 sin 3θ" = cos(4θ)+2sin(3θ), "sin 2θ cosec θ" =
   sin(2θ)cosec(θ)); a plain bracket left open closes at the end (Calculate's line accepts that).
   The field is then drawn with the brackets it was read with.
   SIN (COS, TAN, or a function typed from the search) followed at once by x² or ^ is sin²( as
   printed: the letters, the power, then the function's own bracket. m2_to_ascii reads
   sin^(2)(x) as (sin(x))^(2). */
#include "math2d.h"
#include "printed.h"
#include <string.h>
#include <stdlib.h>

bool field_printed;

static char const *const names[] = { "cosec", "sec", "cot", "sin", "cos", "tan", "ln", "log" };
#define NNAMES (int)(sizeof names / sizeof *names)

static bool lower_at(expr_t const *e, int i)
{
    return i >= 0 && i < e->n && e->it[i].kind == IT_CHAR && e->it[i].code >= 'a' && e->it[i].code <= 'z';
}
static bool ch_at(expr_t const *e, int i, uint16_t c) { return i >= 0 && i < e->n && e->it[i].kind == IT_CHAR && e->it[i].code == c; }
static bool fn_token(uint16_t c) { return c >= TOK_SIN && c <= TOK_LN; }

/* A function's name ends just before item j: the index of its first letter, else -1 */
static int name_before(expr_t const *e, int j)
{
    for(int k = 0; k < NNAMES; k++) {
        int n = (int)strlen(names[k]), s = j - n;
        if(s < 0) continue;
        bool ok = true;
        for(int i = 0; i < n && ok; i++) ok = ch_at(e, s + i, (uint16_t)names[k][i]);
        if(ok) return s;
    }
    return -1;
}

/* Item i opens a bracket: 1 a function's own (sin(, cosec(, sin²( ...), 2 a plain one, 0 not */
static int opens(expr_t const *e, int i)
{
    item_t const *it = &e->it[i];
    if(it->kind != IT_CHAR) return 0;
    if(fn_token(it->code)) return 1;
    if(it->code >= 0xD000 && it->code != TOK_ANS && it->code != TOK_LIST) {     /* the Catalog's GCD( ...: a plain bracket */
        char const *t = m2_token_text(it->code);
        return t && *t && t[strlen(t) - 1] == '(' ? 2 : 0;
    }
    if(it->code != '(') return 0;
    if(i > 0 && e->it[i - 1].kind == IT_POW && name_before(e, i - 1) >= 0) return 1;
    return name_before(e, i) >= 0 ? 1 : 2;
}

/* A function starts at item i (its token, or the first letter of its name) */
static bool fn_starts(expr_t const *e, int i)
{
    if(e->it[i].kind == IT_CHAR && fn_token(e->it[i].code)) return true;
    for(int k = 0; k < NNAMES; k++) {
        int n = (int)strlen(names[k]);
        bool ok = true;
        for(int j = 0; j < n && ok; j++) ok = ch_at(e, i + j, (uint16_t)names[k][j]);
        if(!ok) continue;
        if(ch_at(e, i + n, '(')) return true;
        if(i + n < e->n && e->it[i + n].kind == IT_POW) return true;
    }
    return false;
}

static bool is_op(expr_t const *e, int i)
{
    if(i < 0 || i >= e->n || e->it[i].kind != IT_CHAR) return false;
    uint16_t c = e->it[i].code;
    return c == 0x89 || c == '+' || c == 0x99 || c == '-' || c == 0xA9 || c == '*' || c == 0xB9 || c == '/'
        || c == 0x87 || c == '=' || c == '<' || c == '>' || c == 0x10 || c == 0x11 || c == 0x12 || c == 0x0F
        || c == ',' || c == '^';
}
static bool closer(expr_t const *e, int i)
{
    if(e->it[i].kind != IT_CHAR) return false;
    uint16_t c = e->it[i].code;
    if(c == '=' || c == '<' || c == '>' || c == 0x10 || c == 0x11 || c == 0x12) return true;
    if(c == ',') return true;           /* NOV1FIX3: a command's next argument (integrate(x sin 4x, x, 0, π/2)) */
    if(c == 0x89 || c == '+' || c == 0x99 || c == '-') return i > 0 && !is_op(e, i - 1) && opens(e, i - 1) == 0;  /* binary */
    return false;
}

static void insert_at(expr_t *e, int pos, uint16_t code)
{
    cursor_t c = { e, pos };
    m2_insert_char(&c, code);
}

#define DEPTH 48
static void close_one(expr_t *e)
{
    /* sin² x: the function's own bracket after the power */
    for(int i = 1; i < e->n; i++)
        if(e->it[i].kind == IT_POW && name_before(e, i) >= 0 && !ch_at(e, i + 1, '(')) insert_at(e, i + 1, '(');
    int n = e->n;
    if(!n) return;
    bool *matched = calloc((size_t)n, sizeof *matched);
    int *pos = malloc(((size_t)n + DEPTH) * sizeof *pos);
    if(!matched || !pos) { free(matched); free(pos); return; }
    int st[DEPTH], sp = 0, np = 0;
    for(int i = 0; i < n; i++) {
        if(opens(e, i)) { if(sp < DEPTH) st[sp++] = i; }
        else if(ch_at(e, i, ')') && sp) matched[st[--sp]] = true;
        else if(ch_at(e, i, ',')) while(sp && opens(e, st[sp - 1]) == 1) sp--;    /* NOV1FIX3: sin(4x, ...: not sin's */
    }
    struct { bool fn, m; int cnt; } S[DEPTH];
    sp = 0;
    for(int i = 0; i < n; i++) {
        if(closer(e, i) || (fn_starts(e, i) && !is_op(e, i - 1)))
            while(sp && S[sp - 1].fn && !S[sp - 1].m && S[sp - 1].cnt > 0) { pos[np++] = i; sp--; }
        int o = opens(e, i);
        if(sp) S[sp - 1].cnt++;
        if(o && sp < DEPTH) { S[sp].fn = o == 1; S[sp].m = matched[i]; S[sp].cnt = 0; sp++; }
        else if(ch_at(e, i, ')') && sp) sp--;
    }
    while(sp) { if(!S[sp - 1].m) pos[np++] = n; sp--; }
    for(int k = np - 1; k >= 0; k--) insert_at(e, pos[k], ')');
    free(matched);
    free(pos);
}

void pn_close(expr_t *e)
{
    if(!e) return;
    close_one(e);
    for(int i = 0; i < e->n; i++) {
        item_t *it = &e->it[i];
        if(it->a) pn_close(it->a);
        if(it->b) pn_close(it->b);
        if(it->c) pn_close(it->c);
        if(it->d) pn_close(it->d);
    }
}

/* SIN then x² (or ^): sin²( ... the letters, the power; True: done */
bool pn_power_key(cursor_t *c, bool square)
{
    if(!field_printed || !c || !c->e || c->pos <= 0) return false;
    expr_t *e = c->e;
    item_t *p = &e->it[c->pos - 1];
    if(p->kind != IT_CHAR) return false;
    if(p->code == TOK_SIN || p->code == TOK_COS || p->code == TOK_TAN) {
        char const *nm = p->code == TOK_SIN ? "sin" : p->code == TOK_COS ? "cos" : "tan";
        m2_delete(c);
        m2_insert_string(c, nm);
    }
    else if(p->code == '(' && name_before(e, c->pos - 1) >= 0 && !(c->pos >= 2 && e->it[c->pos - 2].kind == IT_POW))
        m2_delete(c);
    else return false;
    m2_insert_pow(c, square ? "2" : NULL);
    return true;
}

/* sin^(2)(A) in the ASCII line: (sin(A))^(2) */
static int match(char const *s, int i)          /* s[i] == '(': the index of its ')', or -1 */
{
    int d = 0;
    for(; s[i]; i++) { if(s[i] == '(') d++; else if(s[i] == ')' && --d == 0) return i; }
    return -1;
}
void pn_ascii_powers(char *s, int size)
{
    for(int guard = 0; guard < 16; guard++) {
        bool done = false;
        for(int p = 0; s[p] && !done; p++) {
            for(int k = 0; k < NNAMES && !done; k++) {
                int n = (int)strlen(names[k]);
                if(strncmp(s + p, names[k], n) || s[p + n] != '^' || s[p + n + 1] != '(') continue;
                int q = match(s, p + n + 1);
                if(q < 0 || s[q + 1] != '(') continue;
                int r = match(s, q + 1);
                if(r < 0) continue;
                /* (name(A))^(E) */
                int len = (int)strlen(s);
                char *t = malloc((size_t)len + 8);
                if(!t) return;
                int el = q - (p + n + 2), al = r - (q + 2), m = 0;
                memcpy(t, s, (size_t)p); m = p;
                t[m++] = '(';
                memcpy(t + m, s + p, (size_t)n); m += n;
                t[m++] = '(';
                memcpy(t + m, s + q + 2, (size_t)al); m += al;
                t[m++] = ')'; t[m++] = ')'; t[m++] = '^'; t[m++] = '(';
                memcpy(t + m, s + p + n + 2, (size_t)el); m += el;
                t[m++] = ')';
                strcpy(t + m, s + r + 1);
                if((int)strlen(t) < size) strcpy(s, t);
                free(t);
                done = true;
            }
        }
        if(!done) return;
    }
}
