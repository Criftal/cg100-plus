/* CG100+: the shared variable store (Casio's Main Memory) and its file.
   See vars.h. Package P2, 29 Nov 2026.

   File CG100P.VAR:
     header  "CGVR", u16 version (1), u16 header size (16), u32 payload size,
             u32 Adler-32 of the payload
     payload records: u8 tag, u8 index, u32 length, length bytes
   A reader skips the tags it does not know, so later versions only add tags.
   A short or damaged file, or one with a bad checksum, is ignored whole.
   SAVE1 (2 Dec 2026): version 2 writes every number little-endian (a file
   from the simulator and one from the calculator are the same); version 1
   files (this machine's own order) still load. New records: T_APP, one
   app's state (vars_set_app, packed with vp_* / read with vr_*), and
   T_EXACT, the exact form of a stored list, matrix or vector. */
#include "os.h"
#include "vars.h"
#include "batlog.h"
#include <stdlib.h>
#include <string.h>

enum { T_ALPHA = 1, T_LIST, T_VCT, T_MAT, T_FN, T_META, T_HIST,     /* T_HIST (HIST1): Calculate's history, as calc.c packs it */
       T_APP, T_EXACT, T_SYMANS,
       T_BATLOG };      /* BATLOG1: the battery diary (batlog.c); never makes the file count as changed */                                  /* SAVE1 */
int cas_ans_export(uint8_t *out, int size);         /* cas.c: the symbolic Ans (SAVE1) */
void cas_ans_import(uint8_t const *d, int n);
#define VERSION 2
#define HEAD 16
#define CHUNK 8192          /* file parts: the lib's bounce buffer stays small */

typedef struct { uint16_t n, cap; char sub[2 * VARS_SUB_MAX + 1]; double v[]; } vlist_t;
typedef struct { vars_fnattr_t a; uint16_t len1, len2; uint8_t data[]; } vfn_t;

static vlist_t *lists[VARS_FILES][VARS_LISTS + 1];     /* [0][VARS_ANS]: List Ans */
static vars_mat_t *mats[27], *vcts[27];
static vfn_t *fns[VARS_FUNCS];
int vars_list_file;
static bool loaded;
static uint32_t saved_sum, saved_size;

static uint32_t adler(uint8_t const *p, uint32_t n)
{
    uint32_t a = 1, b = 0;
    while(n) {
        uint32_t k = n < 3800 ? n : 3800;     /* no overflow before the modulo */
        n -= k;
        while(k--) { a += *p++; b += a; }
        a %= 65521; b %= 65521;
    }
    return (b << 16) | a;
}

int vars_resume = -1;
void vars_touch(void) { }      /* the file's checksum decides what changed */

/* SAVE1: fixed byte order. Written: always little-endian. Read: little-endian,
   or (rd_le false: a version 1 file) this machine's own order. */
static bool rd_le = true;
static void w16(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; }
static void w32(uint8_t *p, uint32_t v) { w16(p, v); w16(p + 2, v >> 16); }
static void w64(uint8_t *p, uint64_t v) { w32(p, (uint32_t)v); w32(p + 4, (uint32_t)(v >> 32)); }
static void wd(uint8_t *p, double d) { uint64_t u; memcpy(&u, &d, 8); w64(p, u); }
static uint32_t le16(uint8_t const *p) { return p[0] | p[1] << 8; }
static uint32_t le32(uint8_t const *p) { return le16(p) | le16(p + 2) << 16; }
static uint64_t le64(uint8_t const *p) { return le32(p) | (uint64_t)le32(p + 4) << 32; }
static uint32_t r16(uint8_t const *p) { uint16_t v; if(rd_le) return le16(p); memcpy(&v, p, 2); return v; }
static uint32_t r32(uint8_t const *p) { uint32_t v; if(rd_le) return le32(p); memcpy(&v, p, 4); return v; }
static uint64_t r64(uint8_t const *p) { uint64_t v; if(rd_le) return le64(p); memcpy(&v, p, 8); return v; }
static double rdd(uint8_t const *p) { uint64_t u = r64(p); double d; memcpy(&d, &u, 8); return d; }
static bool host_le(void) { uint16_t one = 1; return *(uint8_t *)&one == 1; }

//--- Alpha -------------------------------------------------------------------------

static value_t *alpha_slot(int i)
{
    if(i == VA_ANS) return &ev_ans;
    if(i == VA_R) return &ev_vars[28];
    if(i == VA_THETA) return &ev_vars[27];
    if(i == VA_X) return &ev_vars[26];
    return (unsigned)i < 26 ? &ev_vars[i] : NULL;
}

value_t vars_alpha(int i)
{
    vars_init();
    value_t *s = alpha_slot(i);
    return s ? *s : ev_real(0);
}

void vars_set_alpha(int i, value_t v)
{
    vars_init();
    value_t *s = alpha_slot(i);
    if(s) *s = v;
}

double vars_alpha_d(int i) { return vars_alpha(i).d; }
void vars_set_alpha_d(int i, double d) { vars_set_alpha(i, ev_real(d)); }

//--- Lists -------------------------------------------------------------------------

static vlist_t **list_slot(int file, int list)
{
    if(list == VARS_ANS) return &lists[0][VARS_ANS];
    if((unsigned)list >= VARS_LISTS || (unsigned)file >= VARS_FILES) return NULL;
    return &lists[file][list];
}

static vlist_t *list_at(int list)
{
    vars_init();
    vlist_t **s = list_slot(vars_list_file, list);
    return s ? *s : NULL;
}

int vars_list_len(int list) { vlist_t *l = list_at(list); return l ? l->n : 0; }
int vars_list_len_in(int file, int list)
{
    vars_init();
    vlist_t **s = list_slot(file, list);
    return s && *s ? (*s)->n : 0;
}

double vars_list_get(int list, int i)
{
    vlist_t *l = list_at(list);
    return l && (unsigned)i < l->n ? l->v[i] : 0;
}

double *vars_list_data(int list) { vlist_t *l = list_at(list); return l && l->n ? l->v : NULL; }
double *vars_list_data_in(int file, int list)
{
    vars_init();
    vlist_t **s = list_slot(file, list);
    return s && *s && (*s)->n ? (*s)->v : NULL;
}

static bool list_resize_in(int file, int list, int n)
{
    vlist_t **s = list_slot(file, list);
    if(!s || n < 0 || n > VARS_LIST_MAX) return false;
    vlist_t *l = *s;
    if(!l && !n) return true;
    if(!l || n > l->cap) {
        int cap = n < 8 ? 8 : n + n / 4;
        if(cap > VARS_LIST_MAX) cap = VARS_LIST_MAX;
        vlist_t *m = realloc(l, sizeof *m + cap * sizeof(double));
        if(!m) return false;
        if(!l) { m->n = 0; m->sub[0] = 0; }
        m->cap = cap;
        l = *s = m;
    }
    for(int i = l->n; i < n; i++) l->v[i] = 0;
    l->n = n;
    if(!n && !l->sub[0]) { free(l); *s = NULL; }
    return true;
}

bool vars_list_resize(int list, int n) { vars_init(); return list_resize_in(vars_list_file, list, n); }

bool vars_list_set(int list, int i, double v)
{
    if(i < 0) return false;
    if(i >= vars_list_len(list) && !vars_list_resize(list, i + 1)) return false;
    list_at(list)->v[i] = v;
    return true;
}

bool vars_list_store(int list, double const *v, int n)
{
    if(!vars_list_resize(list, n)) return false;
    if(n) memcpy(list_at(list)->v, v, n * sizeof *v);
    return true;
}

char const *vars_list_sub(int list) { vlist_t *l = list_at(list); return l ? l->sub : ""; }

void vars_set_list_sub(int list, char const *sub)
{
    vars_init();
    vlist_t **s = list_slot(vars_list_file, list);
    if(!s) return;
    if(!*s) {
        if(!sub[0] || !list_resize_in(vars_list_file, list, 1)) return;
        (*s)->n = 0;
    }
    strncpy((*s)->sub, sub, sizeof (*s)->sub - 1);
    (*s)->sub[sizeof (*s)->sub - 1] = 0;
    if(!(*s)->n && !sub[0]) { free(*s); *s = NULL; }
}

//--- Vectors and matrices ----------------------------------------------------------

static vars_mat_t **mat_slot(vars_mat_t **t, int m) { return (unsigned)m <= VARS_ANS ? &t[m] : NULL; }

vars_mat_t const *vars_mat(int m) { vars_init(); vars_mat_t **s = mat_slot(mats, m); return s ? *s : NULL; }
vars_mat_t const *vars_vct(int m) { vars_init(); vars_mat_t **s = mat_slot(vcts, m); return s ? *s : NULL; }

/* (put_mat: also for load(), inside vars_init) */
static bool put_mat(vars_mat_t **t, int m, int rows, int cols, double const *v)
{
    vars_mat_t **s = mat_slot(t, m);
    if(!s || rows < 0 || cols < 0 || rows > VARS_MAT_MAX || cols > VARS_MAT_MAX) return false;
    if(!rows || !cols) { free(*s); *s = NULL; return true; }
    vars_mat_t *x = malloc(sizeof *x + rows * cols * sizeof(double));
    if(!x) return false;
    x->rows = rows; x->cols = cols;
    for(int i = 0; i < rows * cols; i++) x->v[i] = v ? v[i] : 0;
    free(*s);
    *s = x;
    return true;
}

static bool set_mat(vars_mat_t **t, int m, int rows, int cols, double const *v)
{
    vars_init();
    return put_mat(t, m, rows, cols, v);
}

bool vars_set_mat(int m, int rows, int cols, double const *v) { return set_mat(mats, m, rows, cols, v); }
bool vars_set_vct(int m, int rows, int cols, double const *v)
{
    if(rows > 1 && cols > 1) return false;
    return set_mat(vcts, m, rows, cols, v);
}

double vars_mat_get(int m, int r, int c)
{
    vars_mat_t const *x = vars_mat(m);
    return x && (unsigned)r < x->rows && (unsigned)c < x->cols ? x->v[r * x->cols + c] : 0;
}

bool vars_mat_put(int m, int r, int c, double v)
{
    vars_mat_t const *x = vars_mat(m);
    if(!x || (unsigned)r >= x->rows || (unsigned)c >= x->cols) return false;
    mats[m]->v[r * x->cols + c] = v;
    return true;
}

bool vars_vct_put(int m, int i, double v)
{
    vars_mat_t const *x = vars_vct(m);
    if(!x || (unsigned)i >= (unsigned)(x->rows * x->cols)) return false;
    vcts[m]->v[i] = v;
    return true;
}

//--- Expressions as bytes ----------------------------------------------------------
/* expr: u16 n (bit 15: small), then per item: u8 kind | slots present << 4,
   u16 code, then each present slot's expr */

static int pack(expr_t const *e, uint8_t *o, int size, int at)
{
    if(at + 2 > size) return -1;
    unsigned n = e->n | (e->small ? 0x8000 : 0);
    o[at++] = n >> 8; o[at++] = n;
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        expr_t *sl[4] = { it->a, it->b, it->c, it->d };
        int mask = 0;
        for(int k = 0; k < 4; k++) if(sl[k]) mask |= 1 << k;
        if(at + 3 > size) return -1;
        o[at++] = it->kind | mask << 4;
        o[at++] = it->code >> 8; o[at++] = it->code;
        for(int k = 0; k < 4; k++)
            if(sl[k] && (at = pack(sl[k], o, size, at)) < 0) return -1;
    }
    return at;
}

int vars_pack_expr(expr_t const *e, uint8_t *out, int size) { return e ? pack(e, out, size, 0) : -1; }

static expr_t *unpack(uint8_t const *in, int size, int *at, expr_t *parent, int pi, int depth)
{
    if(depth > 40 || *at + 2 > size) return NULL;
    unsigned n = in[*at] << 8 | in[*at + 1];
    *at += 2;
    expr_t *e = m2_new(parent, pi, n >> 15);
    if(!e) return NULL;
    n &= 0x7fff;
    if(n) {
        if(n > (unsigned)(size - *at) / 3 || !(e->it = calloc(n, sizeof *e->it))) { m2_free(e); return NULL; }
        e->cap = n;
    }
    for(unsigned i = 0; i < n; i++) {
        if(*at + 3 > size) { m2_free(e); return NULL; }
        item_t *it = &e->it[i];
        int mask = in[*at] >> 4;
        it->kind = in[*at] & 15;
        it->code = in[*at + 1] << 8 | in[*at + 2];
        *at += 3;
        e->n = i + 1;
        expr_t **sl[4] = { &it->a, &it->b, &it->c, &it->d };
        for(int k = 0; k < 4; k++)
            if(mask >> k & 1 && !(*sl[k] = unpack(in, size, at, e, i, depth + 1))) { m2_free(e); return NULL; }
    }
    return e;
}

expr_t *vars_unpack_expr(uint8_t const *in, int size)
{
    int at = 0;
    return unpack(in, size, &at, NULL, 0, 0);
}

//--- Function memory ---------------------------------------------------------------

static vfn_t *fn_at(int f) { vars_init(); return (unsigned)f < VARS_FUNCS ? fns[f] : NULL; }

bool vars_fn_empty(int f) { return !fn_at(f); }
vars_fnattr_t vars_fn_attr(int f) { vfn_t *x = fn_at(f); return x ? x->a : (vars_fnattr_t){ 0 }; }
void vars_set_fn_attr(int f, vars_fnattr_t a) { vfn_t *x = fn_at(f); if(x && a.type <= VF_EQ) x->a = a; }
void vars_clear_fn(int f) { if(fn_at(f)) { free(fns[f]); fns[f] = NULL; } }

bool vars_set_fn(int f, vars_fnattr_t a_, expr_t const *e, expr_t const *e2)
{
    vars_init();
    if((unsigned)f >= VARS_FUNCS || a_.type > VF_EQ) return false;
    if((!e || m2_empty(e)) && (!e2 || m2_empty(e2))) { vars_clear_fn(f); return true; }
    int cap = 256;
    while(1) {
        vfn_t *x = malloc(sizeof *x + cap);
        if(!x) return false;
        int a = e ? pack(e, x->data, cap, 0) : 0;
        int b = a >= 0 && e2 ? pack(e2, x->data + a, cap - a, 0) : 0;
        if(a >= 0 && b >= 0) {
            x->a = a_; x->len1 = a; x->len2 = b;
            vfn_t *s = realloc(x, sizeof *x + a + b);
            free(fns[f]);
            fns[f] = s ? s : x;
            return true;
        }
        free(x);
        if(cap > 60000) return false;
        cap *= 4;
    }
}

expr_t *vars_fn_expr(int f, int part)
{
    vfn_t *x = fn_at(f);
    if(!x) return NULL;
    int len = part ? x->len2 : x->len1;
    return len ? vars_unpack_expr(x->data + (part ? x->len1 : 0), len) : NULL;
}

/* The OS's line form, as the Variable menu writes a function: a fraction is
   its two parts either side of the corner mark 0xBB (a part that is more than
   a number or one letter goes in brackets, and so does the whole fraction when
   it has neighbours), a square is the small 2, other powers ^(n). Measured for
   characters, fractions, roots and powers; the other templates are written
   name(parts) and were not measured. */
static void cat(char *out, int size, char const *s)
{
    if((int)(strlen(out) + strlen(s)) < size) strcat(out, s);
}

static void line_form(expr_t const *e, char *out, int size);

static void bracketed(expr_t const *e, char *out, int size, bool brackets)
{
    if(brackets) cat(out, size, "(");
    line_form(e, out, size);
    if(brackets) cat(out, size, ")");
}

static bool plain(expr_t const *e)      /* a number, or a single character */
{
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind != IT_CHAR || (e->n > 1 && it->code != '.' && (it->code < '0' || it->code > '9')))
            return false;
    }
    return true;
}

static void line_form(expr_t const *e, char *out, int size)
{
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        expr_t const *sl[4] = { it->a, it->b, it->c, it->d };
        if(it->kind == IT_CHAR) {       /* one character or token */
            expr_t one = { .n = 1, .cap = 1, .it = (item_t *)it };
            char t[16];
            m2_to_linear(&one, t, sizeof t);
            cat(out, size, t);
        }
        else if(it->kind == IT_FRAC) {
            bool wrap = e->n > 1;
            if(wrap) cat(out, size, "(");
            bracketed(it->a, out, size, !plain(it->a));
            cat(out, size, "\xBB");
            bracketed(it->b, out, size, !plain(it->b));
            if(wrap) cat(out, size, ")");
        }
        else if(it->kind == IT_MIXED)
            for(int k = 0; k < 3; k++) { if(k) cat(out, size, "\xBB"); line_form(sl[k], out, size); }
        else if(it->kind == IT_POW && it->a->n == 1 && it->a->it[0].kind == IT_CHAR && it->a->it[0].code == '2')
            cat(out, size, "\xE5\xC2");
        else if(it->kind == IT_POWB) {
            line_form(it->a, out, size);
            cat(out, size, "^");
            bracketed(it->b, out, size, true);
        }
        else {
            cat(out, size, it->kind == IT_POW ? "^(" : it->kind == IT_SQRT ? "\x86(" : it->kind == IT_ABS ? "Abs("
                : it->kind == IT_LOGB ? "log(" : it->kind == IT_NROOT ? "\x86(" : it->kind == IT_INTEG ? "\xE6\xBB("
                : it->kind == IT_SUM ? "\xE5\x51(" : "d/d\x90(");
            for(int k = 0; k < 4 && sl[k]; k++) {
                if(k) cat(out, size, ",");
                line_form(sl[k], out, size);
            }
            cat(out, size, ")");
        }
    }
}

static void fn_text(int f, int part, char *out, int size, bool ascii)
{
    out[0] = 0;
    expr_t *e = vars_fn_expr(f, part);
    if(!e) return;
    if(ascii) m2_to_ascii(e, out, size);
    else line_form(e, out, size);
    m2_free(e);
}

void vars_fn_text(int f, int part, char *out, int size) { fn_text(f, part, out, size, false); }
void vars_fn_ascii(int f, int part, char *out, int size) { fn_text(f, part, out, size, true); }

//--- The file ----------------------------------------------------------------------

typedef vpack_t buf_t;

static void put(buf_t *b, void const *d, uint32_t n)
{
    if(b->fail) return;
    if(b->n + n > b->cap) {
        uint32_t cap = (b->n + n) * 3 / 2 + 256;
        uint8_t *p = realloc(b->p, cap);
        if(!p) { b->fail = true; return; }
        b->p = p; b->cap = cap;
    }
    memcpy(b->p + b->n, d, n);
    b->n += n;
}

static void rhead(buf_t *b, int tag, int idx, uint32_t len)
{
    uint8_t h[6] = { tag, idx };
    w32(h + 2, len);
    put(b, h, 6);
}

static void record(buf_t *b, int tag, int idx, void const *d1, uint32_t n1, void const *d2, uint32_t n2)
{
    rhead(b, tag, idx, n1 + n2);
    put(b, d1, n1);
    if(n2) put(b, d2, n2);
}

static void putd(buf_t *b, double d) { uint8_t t[8]; wd(t, d); put(b, t, 8); }

/* The records' own layouts (the compiler's structs may change; these only
   grow in a later version, so old files stay readable):
     ALPHA  double d, double im, u8 exact, u8 terms,
            then per term: i64 p, i64 q, i32 s, u8 pi          (TERM bytes)
     LIST   u16 n, char sub[SUBLEN], n doubles       (index: file * 27 + list)
     VCT/MAT u16 rows, u16 cols, rows * cols doubles
     FN     u8 type, rel, style, colour, on, 0, u16 len1, u16 len2, the two
            packed expressions
     META   u8 version, u8 current list file */
#define ALPHA_HEAD 18
#define TERM       21
#define SUBLEN     (2 * VARS_SUB_MAX + 2)
#define LIST_HEAD  (2 + SUBLEN)
#define FN_HEAD    10

/* ALPHA's layout of one number (also used by T_EXACT and vp_value): bytes written */
static int value_bytes(value_t const *s, uint8_t *r)
{
    int n = s->exact && !s->kind && s->n >= 0 && s->n <= EV_TERMS ? s->n : 0;
    wd(r, s->d); wd(r + 8, s->kind ? 0 : s->im);
    r[16] = s->exact && !s->kind; r[17] = n;
    for(int k = 0; k < n; k++) {
        uint8_t *t = r + ALPHA_HEAD + k * TERM;
        w64(t, (uint64_t)s->t[k].p); w64(t + 8, (uint64_t)s->t[k].q); w32(t + 16, (uint32_t)s->t[k].s);
        t[20] = (uint8_t)s->t[k].pi;
    }
    return ALPHA_HEAD + n * TERM;
}

/* bytes used, or -1 (short, too many terms, a zero denominator) */
static int value_read(uint8_t const *d, uint32_t len, value_t *v)
{
    if(len < ALPHA_HEAD) return -1;
    int n = d[17];
    if(n > EV_TERMS || len < ALPHA_HEAD + (uint32_t)n * TERM) return -1;
    memset(v, 0, sizeof *v);
    v->d = rdd(d); v->im = rdd(d + 8);
    v->exact = d[16] != 0; v->n = n;
    for(int k = 0; k < n; k++) {
        uint8_t const *t = d + ALPHA_HEAD + k * TERM;
        v->t[k].p = (int64_t)r64(t); v->t[k].q = (int64_t)r64(t + 8); v->t[k].s = (int32_t)r32(t + 16);
        v->t[k].pi = (int8_t)t[20];
        if(!v->t[k].q) return -1;
    }
    return ALPHA_HEAD + n * TERM;
}

static void image_extra(buf_t *b);
static bool take_extra(int tag, int idx, uint8_t const *d, uint32_t len);

/* HIST1: Calculate's history, one record that calc.c packs and reads (hist_save / hist_load there) */
#define HIST_MAX 65536
static uint8_t *hist_blob;
static uint32_t hist_len;
void vars_set_hist(uint8_t const *d, uint32_t len)
{
    free(hist_blob);
    hist_blob = NULL;
    hist_len = 0;
    if(!d || !len || len > HIST_MAX) return;
    hist_blob = malloc(len);
    if(!hist_blob) return;
    memcpy(hist_blob, d, len);
    hist_len = len;
}
uint8_t const *vars_hist(uint32_t *len)
{
    vars_init();
    *len = hist_len;
    return hist_blob;
}

static void image(buf_t *b)
{
    for(int i = 0; i < VA_COUNT; i++) {
        value_t const *s = alpha_slot(i);
        if(s->kind) continue;         /* lists and matrices in Ans are not kept */
        uint8_t r[ALPHA_HEAD + EV_TERMS * TERM];
        record(b, T_ALPHA, i, r, value_bytes(s, r), NULL, 0);
    }
    /* META's own layout (2: INP1 added the app to resume, +1; layout 1 had 2 bytes); the header has the file's version */
    uint8_t meta[3] = { 2, vars_list_file, (uint8_t)(vars_resume >= 0 && vars_resume < 255 ? vars_resume + 1 : 0) };
    record(b, T_META, 0, meta, 3, NULL, 0);
    for(int f = 0; f < VARS_FILES; f++)
        for(int l = 0; l <= VARS_LISTS; l++) {
            vlist_t *x = lists[f][l];
            if(!x) continue;
            uint8_t h[LIST_HEAD] = { 0 };
            w16(h, x->n);
            strncpy((char *)h + 2, x->sub, SUBLEN - 1);
            rhead(b, T_LIST, f * 27 + l, LIST_HEAD + x->n * 8);
            put(b, h, LIST_HEAD);
            for(int i = 0; i < x->n; i++) putd(b, x->v[i]);
        }
    for(int k = 0; k < 2; k++)
        for(int m = 0; m <= VARS_ANS; m++) {
            vars_mat_t *x = (k ? vcts : mats)[m];
            if(!x) continue;
            uint8_t h[4];
            w16(h, x->rows); w16(h + 2, x->cols);
            int n = x->rows * x->cols;
            rhead(b, k ? T_VCT : T_MAT, m, 4 + n * 8);
            put(b, h, 4);
            for(int i = 0; i < n; i++) putd(b, x->v[i]);
        }
    for(int f = 0; f < VARS_FUNCS; f++)
        if(fns[f]) {
            vfn_t const *x = fns[f];
            uint8_t h[FN_HEAD] = { x->a.type, x->a.rel, x->a.style, x->a.colour, x->a.on };
            w16(h + 6, x->len1); w16(h + 8, x->len2);
            record(b, T_FN, f, h, FN_HEAD, x->data, x->len1 + x->len2);
        }
    if(hist_blob && hist_len) record(b, T_HIST, 0, hist_blob, hist_len, NULL, 0);
    image_extra(b);
}

static void take(int tag, int idx, uint8_t const *d, uint32_t len)
{
    if(take_extra(tag, idx, d, len)) return;
    if(tag == T_ALPHA && idx < VA_COUNT && len >= ALPHA_HEAD) {
        value_t v;
        if(value_read(d, len, &v) < 0) return;
        *alpha_slot(idx) = v;
    }
    else if(tag == T_META && len >= 2) {
        if(d[1] < VARS_FILES) vars_list_file = d[1];
        if(d[0] >= 2 && len >= 3) vars_resume = (int)d[2] - 1;
    }
    else if(tag == T_LIST && idx < VARS_FILES * 27 && len >= LIST_HEAD) {
        uint32_t n = r16(d);
        int f = idx / 27, l = idx % 27;
        if(n > VARS_LIST_MAX || len != LIST_HEAD + n * sizeof(double) || (l == VARS_ANS && f)) return;
        if(!list_resize_in(f, l, n ? n : 1)) return;
        vlist_t *x = *list_slot(f, l);
        x->n = n;
        memcpy(x->sub, d + 2, sizeof x->sub - 1);
        x->sub[sizeof x->sub - 1] = 0;
        for(uint32_t i = 0; i < n; i++) x->v[i] = rdd(d + LIST_HEAD + 8 * i);
    }
    else if((tag == T_MAT || tag == T_VCT) && idx <= VARS_ANS && len >= 4) {
        uint32_t h[2] = { r16(d), r16(d + 2) };
        if(h[0] > VARS_MAT_MAX || h[1] > VARS_MAT_MAX || !h[0] || !h[1]
           || len != 4 + (uint32_t)h[0] * h[1] * sizeof(double)) return;
        vars_mat_t **t = tag == T_MAT ? mats : vcts;
        if(put_mat(t, idx, h[0], h[1], NULL))
            for(uint32_t i = 0; i < h[0] * h[1]; i++) t[idx]->v[i] = rdd(d + 4 + 8 * i);
    }
    else if(tag == T_FN && idx < VARS_FUNCS && len >= FN_HEAD) {
        uint32_t len1 = r16(d + 6), len2 = r16(d + 8);
        if(len != FN_HEAD + (uint32_t)len1 + len2 || d[0] > VF_EQ) return;
        vfn_t *x = malloc(sizeof *x + len1 + len2);
        if(!x) return;
        x->a = (vars_fnattr_t){ d[0], d[1], d[2], d[3], d[4] != 0 };
        x->len1 = len1; x->len2 = len2;
        memcpy(x->data, d + FN_HEAD, len1 + len2);
        free(fns[idx]);
        fns[idx] = x;
    }
    else if(tag == T_HIST && idx == 0 && len <= HIST_MAX) vars_set_hist(d, len);
}

/* An OS file call drops a USB link that is open: close it first (and the
   caller opens it again after) */
static bool usb_hold(void)
{
    bool usb = cg_remote_connected();
    if(usb) cg_remote_stop();
    return usb;
}

static void load(void)
{
    uint8_t h[HEAD];
    if(file_read(VARS_FILE, h, HEAD) < HEAD || memcmp(h, "CGVR", 4)) return;
    /* version 2 on: little-endian (bytes 02 00); version 1: this machine's order */
    uint16_t v1;
    memcpy(&v1, h + 4, 2);
    rd_le = h[4] >= 2 && h[5] == 0;
    if(!rd_le) { if(v1 != 1) return; rd_le = host_le(); }
    uint32_t hsize = r16(h + 6), size = r32(h + 8), sum = r32(h + 12);
    if(hsize < HEAD || size > (8u << 20)) { rd_le = true; return; }
    uint8_t *p = malloc(size ? size : 1);
    if(!p) return;
    for(uint32_t at = 0; at < size; ) {
        uint32_t k = size - at < CHUNK ? size - at : CHUNK;
        if(file_read_part(VARS_FILE, hsize + at, p + at, k) != (int)k) { free(p); rd_le = true; return; }
        at += k;
    }
    if(adler(p, size) != sum) { free(p); rd_le = true; return; }
    for(uint32_t at = 0; at + 6 <= size; ) {
        uint32_t len = r32(p + at + 2);
        if(len > size - at - 6) break;
        take(p[at], p[at + 1], p + at + 6, len);
        at += 6 + len;
    }
    free(p);
    rd_le = true;       /* everything read from now on (app records) is little-endian */
}

void vars_init(void)
{
    if(loaded) return;
    loaded = true;
    bool usb = usb_hold();
    load();
    if(usb) cg_remote_start();
    /* what is in storage now: nothing to write until something changes */
    buf_t b = { 0 };
    image(&b);
    saved_sum = b.fail ? 0 : adler(b.p, b.n);
    saved_size = b.n;
    free(b.p);
}

/* BATLOG1: the battery log rides with every write, last, and is left out of
   the sums that say whether anything changed: it never causes a write of its
   own (force: it does, when it has entries the file has not: vars_save_log) */
static void save(bool force)
{
    if(!loaded) { vars_init(); if(!force) return; }
    buf_t b = { 0 };
    uint8_t h[HEAD] = { 'C', 'G', 'V', 'R' };
    put(&b, h, HEAD);
    image(&b);
    if(b.fail) { free(b.p); return; }
    uint32_t size = b.n - HEAD, sum = adler(b.p + HEAD, size);
    if(sum == saved_sum && size == saved_size && !(force && batlog_unsaved())) { free(b.p); return; }
    uint32_t state_sum = sum, state_size = size;
    int logged = batlog_unsaved();
    if(batlog_count()) {
        uint8_t *lg = malloc(BATLOG_MAX);
        int n = lg ? batlog_pack(lg, BATLOG_MAX) : -1;
        if(n > 0) record(&b, T_BATLOG, 0, lg, n, NULL, 0);
        free(lg);
        if(b.fail) { free(b.p); return; }
        size = b.n - HEAD;
        sum = adler(b.p + HEAD, size);
    }
    w16(b.p + 4, VERSION); w16(b.p + 6, HEAD);
    w32(b.p + 8, size); w32(b.p + 12, sum);
    bool usb = usb_hold();
    int rc = 0;
    if(b.n <= CHUNK) rc = file_write(VARS_FILE, b.p, b.n);
    else
        for(uint32_t at = 0; at < b.n && rc >= 0; at += CHUNK) {
            uint32_t k = b.n - at < CHUNK ? b.n - at : CHUNK;
            rc = file_write_part(VARS_FILE, at, b.p + at, k, b.n);
        }
    if(usb) cg_remote_start();
    if(rc >= 0) {
        saved_sum = state_sum; saved_size = state_size;
        if(logged == batlog_unsaved()) batlog_saved();
    }
    free(b.p);
}

void vars_save_if_dirty(void) { save(false); }
void vars_save_log(void) { save(true); }

//--- SAVE1: app state, exact forms, saving on a pause -------------------------------

static uint8_t *app_blob[VA_APPS];
static uint32_t app_len[VA_APPS];
#define APP_MAX 65536

void vars_set_app(int app, uint8_t const *d, uint32_t len)
{
    if((unsigned)app >= VA_APPS) return;
    free(app_blob[app]);
    app_blob[app] = NULL;
    app_len[app] = 0;
    if(!d || !len || len > APP_MAX || !(app_blob[app] = malloc(len))) return;
    memcpy(app_blob[app], d, len);
    app_len[app] = len;
}

uint8_t const *vars_app(int app, uint32_t *len)
{
    vars_init();
    *len = (unsigned)app < VA_APPS ? app_len[app] : 0;
    return *len ? app_blob[app] : NULL;
}

void vars_clear_apps(void)
{
    for(int i = 0; i < VA_APPS; i++) vars_set_app(i, NULL, 0);
}

/* APPS1: System > Reset > Main Memory: every variable, list, matrix, vector, function,
   Calculate's history and app record goes; the file is written at once */
static void exact_clear(void);
void vars_reset_all(void)
{
    vars_init();
    for(int i = 0; i < 29; i++) ev_vars[i] = ev_real(0);
    ev_ans = ev_real(0);
    for(int f = 0; f < VARS_FILES; f++)
        for(int l = 0; l <= VARS_LISTS; l++) { free(lists[f][l]); lists[f][l] = NULL; }
    for(int m = 0; m < 27; m++) { free(mats[m]); mats[m] = NULL; free(vcts[m]); vcts[m] = NULL; }
    for(int f = 0; f < VARS_FUNCS; f++) vars_clear_fn(f);
    vars_set_hist(NULL, 0);
    vars_clear_apps();
    exact_clear();
    vars_save_if_dirty();
}

/* Exact forms: lists by (file, list), matrices 0-26 and vectors 27-53. An element
   whose double is not the stored one any more is not written (and comes back as
   the double). */
#define XSLOTS (VARS_FILES * 27 + 54)
static value_t *xv[XSLOTS];
static int xn[XSLOTS];

static int xslot(int kind, int slot)
{
    if(kind == VX_LIST) return (unsigned)slot <= VARS_ANS ? vars_list_file * 27 + slot : -1;
    return (unsigned)slot < 54 ? VARS_FILES * 27 + slot : -1;
}

static bool needs_exact(value_t const *v) { return v->exact && !v->kind && !v->im && v->n > 0 && !(v->n == 1 && v->t[0].q == 1 && v->t[0].s == 1 && !v->t[0].pi); }

static void exact_clear(void)
{
    for(int x = 0; x < XSLOTS; x++) { free(xv[x]); xv[x] = NULL; xn[x] = 0; }
}

void vars_set_exact(int kind, int slot, value_t const *v, int n)
{
    int x = xslot(kind, slot);
    if(x < 0) return;
    free(xv[x]);
    xv[x] = NULL;
    xn[x] = 0;
    bool any = false;
    for(int i = 0; v && i < n && !any; i++) any = needs_exact(&v[i]);
    if(!any || n > VARS_LIST_MAX * VARS_MAT_MAX || !(xv[x] = malloc(n * sizeof *v))) return;
    memcpy(xv[x], v, n * sizeof *v);
    xn[x] = n;
}

void vars_put_exact(int kind, int slot, int i, value_t const *v, int n)
{
    int x = xslot(kind, slot);
    if(x < 0 || i < 0 || i >= n) return;
    if(xv[x] && xn[x] != n) { free(xv[x]); xv[x] = NULL; xn[x] = 0; }
    if(!xv[x]) {
        if(!needs_exact(v) || !(xv[x] = malloc(n * sizeof *v))) return;
        for(int k = 0; k < n; k++) { memset(&xv[x][k], 0, sizeof *v); xv[x][k].d = __builtin_nan(""); }
        xn[x] = n;
    }
    xv[x][i] = *v;
}

value_t const *vars_exact(int kind, int slot, int *n)
{
    vars_init();
    int x = xslot(kind, slot);
    *n = x < 0 ? 0 : xn[x];
    return *n ? xv[x] : NULL;
}

/* the stored doubles of exact slot x (NULL: empty) */
static double const *x_doubles(int x, int *n)
{
    if(x < VARS_FILES * 27) { vlist_t *l = lists[x / 27][x % 27]; *n = l ? l->n : 0; return l ? l->v : NULL; }
    int m = x - VARS_FILES * 27;
    vars_mat_t const *s = m < 27 ? mats[m] : vcts[m - 27];
    *n = s ? s->rows * s->cols : 0;
    return s ? s->v : NULL;
}

static void image_extra(buf_t *b)
{
    for(int x = 0; x < XSLOTS; x++) {
        int n;
        double const *d = x_doubles(x, &n);
        if(!xv[x] || !d || n != xn[x]) continue;
        uint32_t len = 2, at = b->n;
        uint8_t h[2];
        w16(h, n);
        rhead(b, T_EXACT, x, 0);
        put(b, h, 2);
        for(int i = 0; i < n; i++) {
            uint8_t r[1 + ALPHA_HEAD + EV_TERMS * TERM] = { 0 };
            int k = 1;
            if(xv[x][i].d == d[i] && needs_exact(&xv[x][i])) { r[0] = 1; k += value_bytes(&xv[x][i], r + 1); }
            put(b, r, k);
            len += k;
        }
        if(!b->fail) w32(b->p + at + 2, len);
    }
    for(int a = 0; a < VA_APPS; a++)
        if(app_blob[a]) record(b, T_APP, a, app_blob[a], app_len[a], NULL, 0);
    uint8_t *s = malloc(4096);
    int n = s ? cas_ans_export(s, 4096) : 0;
    if(n > 0) record(b, T_SYMANS, 0, s, n, NULL, 0);
    free(s);
}

static bool take_extra(int tag, int idx, uint8_t const *d, uint32_t len)
{
    if(tag == T_BATLOG) {
        if(!idx) batlog_unpack(d, len);
        return true;
    }
    if(tag == T_APP) {
        if(idx < VA_APPS) vars_set_app(idx, d, len);
        return true;
    }
    if(tag == T_SYMANS) {
        if(!idx) cas_ans_import(d, len);
        return true;
    }
    if(tag != T_EXACT) return false;
    if(idx >= XSLOTS || len < 2) return true;
    uint32_t n = r16(d), at = 2;
    if(!n || n > len) return true;
    value_t *v = malloc(n * sizeof *v);
    if(!v) return true;
    for(uint32_t i = 0; i < n; i++) {
        memset(&v[i], 0, sizeof *v);
        v[i].d = __builtin_nan("");
        if(at >= len) { free(v); return true; }
        if(d[at++]) {
            int k = value_read(d + at, len - at, &v[i]);
            if(k < 0) { free(v); return true; }
            at += k;
        }
    }
    if(at != len) { free(v); return true; }
    free(xv[idx]);
    xv[idx] = v;
    xn[idx] = n;
    return true;
}

/* The app now open packs its state on leaving and on a pause */
static void (*app_pack)(void);
void vars_app_hook(void (*pack)(void)) { app_pack = pack; }
void vars_app_leave(void)
{
    if(app_pack) app_pack();
    app_pack = NULL;
}
void vars_idle(void)
{
    if(!loaded) return;
    if(app_pack) app_pack();
    vars_save_if_dirty();
}

//--- Packing an app's state (little-endian) ---

void vp_begin(vpack_t *w, int version) { memset(w, 0, sizeof *w); vp_u8(w, version); }
void vp_u8(vpack_t *w, int v) { uint8_t b = v; put(w, &b, 1); }
void vp_u16(vpack_t *w, int v) { uint8_t b[2]; w16(b, v); put(w, b, 2); }
void vp_i32(vpack_t *w, int32_t v) { uint8_t b[4]; w32(b, (uint32_t)v); put(w, b, 4); }
void vp_d(vpack_t *w, double v) { putd(w, v); }
void vp_value(vpack_t *w, value_t const *v)
{
    uint8_t r[ALPHA_HEAD + EV_TERMS * TERM];
    put(w, r, value_bytes(v, r));
}
void vp_expr(vpack_t *w, expr_t const *e)
{
    if(!e) { vp_u16(w, 0); return; }
    uint8_t *t = malloc(65535);
    int n = t ? vars_pack_expr(e, t, 65535) : -1;
    if(n <= 0) w->fail = true;
    else { vp_u16(w, n); put(w, t, n); }
    free(t);
}
void vp_text(vpack_t *w, char const *s)
{
    size_t n = strlen(s);
    if(n > 65535) { w->fail = true; return; }
    vp_u16(w, n);
    put(w, s, n);
}
void vp_end(vpack_t *w, int app)
{
    if(!w->fail) vars_set_app(app, w->p, w->n);
    free(w->p);
    memset(w, 0, sizeof *w);
}

bool vr_begin(vread_t *r, int app, int version)
{
    uint32_t len;
    memset(r, 0, sizeof *r);
    r->p = vars_app(app, &len);
    r->n = len;
    r->bad = !r->p || len < 1 || r->p[0] != version;
    r->at = 1;
    return !r->bad;
}
static uint8_t const *vr_take(vread_t *r, uint32_t k)
{
    if(r->bad || r->n - r->at < k) { r->bad = true; return NULL; }
    r->at += k;
    return r->p + r->at - k;
}
int vr_u8(vread_t *r) { uint8_t const *p = vr_take(r, 1); return p ? p[0] : 0; }
int vr_u16(vread_t *r) { uint8_t const *p = vr_take(r, 2); return p ? (int)le16(p) : 0; }
int32_t vr_i32(vread_t *r) { uint8_t const *p = vr_take(r, 4); return p ? (int32_t)le32(p) : 0; }
double vr_d(vread_t *r)
{
    uint8_t const *p = vr_take(r, 8);
    if(!p) return 0;
    uint64_t u = le64(p);
    double d;
    memcpy(&d, &u, 8);
    return d;
}
value_t vr_value(vread_t *r)
{
    value_t v;
    memset(&v, 0, sizeof v);
    if(r->bad) return v;
    bool le = rd_le;
    rd_le = true;
    int k = value_read(r->p + r->at, r->n - r->at, &v);
    rd_le = le;
    if(k < 0) { r->bad = true; memset(&v, 0, sizeof v); return v; }
    r->at += k;
    return v;
}
expr_t *vr_expr(vread_t *r)
{
    int n = vr_u16(r);
    if(!n) return NULL;
    uint8_t const *p = vr_take(r, n);
    expr_t *e = p ? vars_unpack_expr(p, n) : NULL;
    if(!e) r->bad = true;
    return e;
}
void vr_text(vread_t *r, char *out, int size)
{
    int n = vr_u16(r);
    uint8_t const *p = vr_take(r, n);
    out[0] = 0;
    if(!p || n >= size) { r->bad = true; return; }
    memcpy(out, p, n);
    out[n] = 0;
}
bool vr_done(vread_t const *r) { return !r->bad && r->at == r->n; }
void vp_bytes(vpack_t *w, void const *d, uint32_t n) { put(w, d, n); }
bool vr_bytes(vread_t *r, void *out, uint32_t n)
{
    uint8_t const *p = vr_take(r, n);
    if(p) memcpy(out, p, n);
    return p != NULL;
}
