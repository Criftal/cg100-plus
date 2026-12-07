/* CG100+: the Recursion app: the Sequence tab, the numeric table, its menus
   and the key loop (recur_graph.c: the graphs; recur_graph.h: what they
   share).

   Measured on OS 02.20 (scrape Recursion/..., and the emulator):
   Sequence tab: Graph&Table's list status bar and header picture ("| Viewing
   Setup >"), "Type:un+1(u1)" at (6, 26); rows 24 px apart from L = 48 in the
   maths font. A formula's name ends at its "=" (":" when empty), which is
   at x 76 in the general-term types and 112 in the others; first terms are
   rows of their own under it, their names ending at the same column. The
   next sequence's row shows once the one before has a formula. The Execute
   button follows the last row.
   Table tab: Graph&Table's table with the column n, a column per selected
   sequence (and its sum with Sigma Display), three value columns on show;
   the cell's value in full at the bottom right, as a fraction where a
   fraction went into it. */
#include "recur_graph.h"
#include "theme.h"
#include "apps.h"
#include "vars.h"
#include "settings.h"
#include "catalog.h"
#include "x_eqx.h"
#include <gint/display.h>

extern bopti_image_t img_recur_tabs, img_recur_execute;

rc_seq_t rc_seq[RC_NSEQ];
int rc_type = RT_N1, rc_first = 0;
static int dom_start = 0, dom_end = 5;

static uint8_t const type_kind[RT_COUNT][RC_NSEQ] = {    /* kind + 1; 0: not in the type */
    { 1, 1, 1 }, { 2, 2, 2 }, { 3, 3, 3 }, { 1, 1, 0 }, { 1, 2, 0 }, { 2, 1, 0 }, { 2, 2, 0 } };
int rc_kind(int i) { return type_kind[rc_type][i] - 1; }
static bool pure_general(void) { return rc_type == RT_N || rc_type == RT_AB; }

/* "u" and the subscripts, in the maths and menu fonts alike */
#define SUB_N    "\xE5\xDE"
#define SUB_PLUS "\xE5\xDB"
static char const *const sub_digit[3] = { "\xE5\xCD", "\xE5\xCE", "\xE5\xCF" };

/* the name of sequence i at offset off: "un", "un+1", "un+2" */
static void seq_name(char *out, int i, int off)
{
    int n = sprintf(out, "%c" SUB_N, "uvw"[i]);
    if(off) sprintf(out + n, SUB_PLUS "%s", sub_digit[off]);
}

/* its first term number k: "u0", "u1", "u2" */
static void first_name(char *out, int i, int k) { sprintf(out, "%c%s", "uvw"[i], sub_digit[rc_first + k]); }

//--- the numeric table ------------------------------------------------------------

int rc_rows, rc_n0, rc_ncol;
uint8_t rc_cols[RC_NSEQ];
static rc_cell_t *cells;       /* rows x 6: the three terms, then their sums */
static bool have_table;

rc_cell_t rc_term(int row, int seq, bool sum) { return cells[row * 6 + seq + (sum ? 3 : 0)]; }

/* the formulas ready for the evaluator: each name replaced by a letter the
   formulas do not use, whose variable is set for every term */
typedef struct {
    char ascii[3][200];
    uint8_t letter[7];          /* n, then u, u+1, v, v+1, w, w+1 */
    uint8_t refs[3];            /* bit 2s+off: formula refers to sequence s at offset off */
    bool frac[3];
    value_t saved[7];
} prog_t;
static prog_t *prog;

static expr_t **slot(item_t *it, int k) { return k == 0 ? &it->a : k == 1 ? &it->b : k == 2 ? &it->c : &it->d; }

/* the name a Catalog token stands for: 2s + off, or -1 */
static int token_name(uint16_t code)
{
    if(!((code >= 0xD000 && code < 0xE000) || code >= 0xF100)) return -1;
    char t[32];
    cat_token_text(code, t, sizeof t);
    if(t[0] < 'u' || t[0] > 'w' || (uint8_t)t[1] != 0xE5 || (uint8_t)t[2] != 0xDE) return -1;
    return 2 * (t[0] - 'u') + (t[3] != 0);
}

static void scan(expr_t *e, uint32_t *used, uint8_t *refs, bool *frac, uint8_t const *letter)
{
    for(int i = 0; i < e->n; i++) {
        item_t *it = &e->it[i];
        if(it->kind == IT_CHAR) {
            int s = token_name(it->code);
            if(s >= 0) {
                if(refs) *refs |= 1 << s;
                if(letter) it->code = letter[1 + s];
            }
            else if(it->code == 'n' && letter) it->code = letter[0];
            else if(it->code >= 'A' && it->code <= 'Z' && used) *used |= 1u << (it->code - 'A');
            continue;
        }
        if(it->kind == IT_FRAC && frac) *frac = true;
        for(int k = 0; k < 4; k++)
            if(*slot(it, k)) scan(*slot(it, k), used, refs, frac, letter);
    }
}

static void prep_ascii(expr_t const *f, char *out, int size)
{
    expr_t *c = m2_copy(f, NULL, 0);
    scan(c, NULL, NULL, NULL, prog->letter);
    m2_to_ascii(c, out, size);
    m2_free(c);
}

/* a line's value: exact where want_exact (a fraction is to be shown) */
static bool eval_line(char const *ascii, bool want_exact, value_t *out)
{
    if(!want_exact) {
        double d;
        if(!ev_value(ascii, &d)) return false;
        *out = ev_real(d);
        return true;
    }
    value_t keep = ev_ans;
    expr_t *res = m2_new(NULL, 0, false);
    bool ok = ev_line(ascii, res) == EV_OK && !ev_ans.kind && !ev_ans.im;
    *out = ev_ans;
    ev_ans = keep;
    m2_free(res);
    return ok;
}

static bool fraction_of(value_t v, int32_t *p, int32_t *q)
{
    if(!v.exact || v.n != 1 || v.t[0].s != 1 || v.t[0].pi || v.t[0].q == 1) return false;
    int64_t a = v.t[0].p, b = v.t[0].q;
    if(a < -999999999 || a > 999999999 || b < 0 || b > 999999999) return false;
    *p = (int32_t)a; *q = (int32_t)b;
    return true;
}

static void to_cell(rc_cell_t *c, value_t v, bool ok, bool frac)
{
    c->err = !ok; c->v = ok ? v.d : 0; c->q = 0; c->p = 0;
    if(ok && frac) fraction_of(v, &c->p, &c->q);
}

static char const *why;        /* CG100+'s Error Reasons line for the message */
#define FAIL(message, reason) return (why = (reason), (message))

/* a line that does not parse at all: Casio's Syntax ERROR, not an ERROR cell */
static bool bad_syntax(char const *ascii)
{
    value_t keep = ev_ans;
    expr_t *res = m2_new(NULL, 0, false);
    bool bad = ev_line(ascii, res) == EV_SYNTAX;
    ev_ans = keep;
    m2_free(res);
    return bad;
}

/* Fills the table for the selected sequences. 0, or the error's message */
static char const *build_table(void)
{
    why = NULL;
    uint32_t used = 0;
    int sel = 0, need = 0;
    uint8_t refs[3] = { 0 };
    bool frac[3] = { false };
    rc_ncol = 0;
    for(int i = 0; i < RC_NSEQ; i++) {
        if(rc_kind(i) < 0 || m2_empty(rc_seq[i].f)) continue;
        scan(rc_seq[i].f, &used, &refs[i], &frac[i], NULL);
        for(int k = 0; k < rc_kind(i); k++) scan(rc_seq[i].init[k], &used, NULL, &frac[i], NULL);
        if(rc_seq[i].on) { rc_cols[rc_ncol++] = i; sel |= 1 << i; }
    }
    if(!sel) return "No item is selected";
    /* UX6: the reason names the setting (Setup > Set Table Domain) */
    static char reason[64];
    if(dom_start < (pure_general() ? 0 : rc_first)) {
        snprintf(reason, sizeof reason, "Table Start %d is before %c%s", dom_start,
                 rc_type == RT_AB1 ? 'v' : 'u', sub_digit[rc_first]);
        FAIL("Invalid Setting", reason);
    }
    if(dom_end <= dom_start) FAIL("Invalid Setting", "Table End must be > Start");

    /* what the selected formulas need: referring to a later term or to a
       sequence with no formula is a Syntax ERROR */
    need = sel;
    for(int pass = 0; pass < RC_NSEQ; pass++)
        for(int i = 0; i < RC_NSEQ; i++) {
            if(!(need >> i & 1)) continue;
            for(int b = 0; b < 6; b++) {
                int s = b / 2, off = b % 2;
                if(!(refs[i] >> b & 1)) continue;
                if(rc_kind(s) < 0 || m2_empty(rc_seq[s].f)) FAIL("Syntax ERROR", "A formula uses an empty sequence");
                if(off > rc_kind(i)) FAIL("Syntax ERROR", "A formula uses a later term");
                need |= 1 << s;
                frac[i] |= frac[s];
            }
        }
    /* an order in which each term's same-step references are already there */
    uint8_t order[3];
    int no = 0, done = 0;
    for(int pass = 0; pass < RC_NSEQ; pass++)
        for(int i = 0; i < RC_NSEQ; i++) {
            if(!(need >> i & 1) || (done >> i & 1)) continue;
            bool ready = true;
            for(int s = 0; s < RC_NSEQ; s++)
                for(int off = 0; off < 2; off++)
                    if((refs[i] >> (2 * s + off) & 1) && off == rc_kind(i) && !(done >> s & 1)) ready = false;
            if(ready) { order[no++] = i; done |= 1 << i; }
        }
    if(done != need) FAIL("Circular ERROR", "Two terms each need the other");

    if(!prog && !(prog = malloc(sizeof *prog))) return "Memory ERROR";
    for(int k = 0, c = 0; k < 7; k++) {
        while(c < 25 && (used >> c & 1)) c++;
        prog->letter[k] = 'A' + c;
        if(c < 25) c++;
    }
    for(int i = 0; i < RC_NSEQ; i++) {
        prog->refs[i] = refs[i];
        prog->frac[i] = frac[i];
        if(need >> i & 1) prep_ascii(rc_seq[i].f, prog->ascii[i], sizeof prog->ascii[i]);
    }

    int rows = dom_end - dom_start + 1;
    if(rows > 999) rows = 999;
    free(cells);
    cells = calloc(rows * 6, sizeof *cells);
    if(!cells) { have_table = false; return "Memory ERROR"; }
    rc_rows = rows; rc_n0 = dom_start;

    value_t keep[7];
    for(int k = 0; k < 7; k++) keep[k] = ev_vars[prog->letter[k] - 'A'];

    int base = pure_general() ? dom_start : rc_first;
    value_t hist[3][3], sum[3];
    uint8_t bad[3] = { 0 };          /* bit k: hist[i][k] is an error */
    bool sumbad[3] = { false };
    char const *err = NULL;
    /* the first terms */
    value_t first[3][2];
    bool firstok[3][2];
    for(int i = 0; i < RC_NSEQ; i++) {
        sum[i] = ev_frac(0, 1);
        if(!(need >> i & 1)) continue;
        for(int k = 0; k < rc_kind(i); k++) {
            char a[200];
            m2_to_ascii(rc_seq[i].init[k], a, sizeof a);
            if(m2_empty(rc_seq[i].init[k])) strcpy(a, "0");
            firstok[i][k] = eval_line(a, frac[i], &first[i][k]);
            if(!firstok[i][k]) { err = "Syntax ERROR"; why = "A first term has no value"; }
        }
    }
    int total = dom_start + rows - base;
    for(int step = 0; step < total && !err; step++) {
        int m = base + step, row = m - dom_start;
        for(int j = 0; j < no; j++) {
            int i = order[j], K = rc_kind(i);
            value_t v = ev_real(0);
            bool ok = true;
            if(step < K) { v = first[i][step]; ok = firstok[i][step]; }
            else {
                value_t nv = ev_frac(m - K, 1);
                ev_vars[prog->letter[0] - 'A'] = nv;
                /* a name at offset off is the term K - off steps back */
                for(int b = 0; b < 6; b++) {
                    int s = b / 2, back = K - b % 2;
                    if(!(refs[i] >> b & 1)) continue;
                    if(back > step || (bad[s] >> back & 1)) ok = false;
                    else ev_vars[prog->letter[1 + b] - 'A'] = hist[s][(step - back) % 3];
                }
                if(ok) {
                    ok = eval_line(prog->ascii[i], frac[i], &v);
                    if(!ok && step == K && bad_syntax(prog->ascii[i])) { err = "Syntax ERROR"; why = ev_reason; }
                }
            }
            hist[i][step % 3] = v;
            /* a recursion that has stopped being exact stays so: the
               quicker evaluation from here on */
            if(ok && K && step >= K && !v.exact) frac[i] = false;
            /* shift the error marks: bit 0 is this step's term */
            bad[i] = (bad[i] << 1 | !ok) & 7;
            if(!ok) sumbad[i] = true;
            else if(!sumbad[i]) {
                if(sum[i].exact && v.exact && frac[i]) sum[i] = ev_add(sum[i], v);
                else sum[i] = ev_real(sum[i].d + v.d);
            }
            if(row >= 0) {
                to_cell(&cells[row * 6 + i], v, ok, frac[i]);
                to_cell(&cells[row * 6 + 3 + i], sum[i], !sumbad[i], frac[i]);
            }
        }
        /* sequences later in the order have not shifted yet this step */
    }
    for(int k = 0; k < 7; k++) ev_vars[prog->letter[k] - 'A'] = keep[k];
    if(err) return err;
    have_table = true;
    return NULL;
}

double rc_formula(int seq, double n, double x, bool *ok)
{
    char ascii[200];
    value_t keep[7];
    if(!prog) { *ok = false; return 0; }
    for(int k = 0; k < 7; k++) keep[k] = ev_vars[prog->letter[k] - 'A'];
    ev_vars[prog->letter[0] - 'A'] = ev_real(n);
    ev_vars[prog->letter[1 + 2 * seq] - 'A'] = ev_real(x);
    memcpy(ascii, prog->ascii[seq], sizeof ascii);
    double r;
    *ok = ev_value(ascii, &r) && fabs(r) < 1e9;
    for(int k = 0; k < 7; k++) ev_vars[prog->letter[k] - 'A'] = keep[k];
    return r;
}

//--- a formula in line form (the label over the table and the graphs) ---------------

static int lin_put(char *out, int n, int size, char const *s)
{
    int l = (int)strlen(s);
    if(n + l >= size) return n;
    memcpy(out + n, s, l + 1);
    return n + l;
}

static int lin(expr_t const *e, char *out, int n, int size);

/* a fraction's part: in brackets unless it is a plain number */
static int lin_part(expr_t const *e, char *out, int n, int size)
{
    bool plain = true;
    for(int i = 0; i < e->n; i++)
        if(e->it[i].kind != IT_CHAR || !(e->it[i].code == '.' || (e->it[i].code >= '0' && e->it[i].code <= '9')))
            plain = false;
    if(!plain) n = lin_put(out, n, size, "(");
    n = lin(e, out, n, size);
    if(!plain) n = lin_put(out, n, size, ")");
    return n;
}

static int lin(expr_t const *e, char *out, int n, int size)
{
    for(int i = 0; i < e->n; i++) {
        item_t const *it = &e->it[i];
        if(it->kind == IT_FRAC) {
            n = lin_part(it->a, out, n, size);
            n = lin_put(out, n, size, "\xBB");
            n = lin_part(it->b, out, n, size);
        }
        else {
            /* one item at a time through math2d's own line form */
            expr_t one = { 1, 1, (item_t *)it, NULL, 0, false };
            char t[96];
            m2_to_linear(&one, t, sizeof t);
            /* (measured: a leading minus is the shorter negative sign) */
            if(t[0] == '-' && !t[1] && (!i || (e->it[i - 1].kind == IT_CHAR && e->it[i - 1].code == '(')))
                t[0] = (char)0x87;
            n = lin_put(out, n, size, t);
        }
    }
    return n;
}

void rc_linear(int seq, char *out, int size)
{
    seq_name(out, seq, rc_kind(seq));
    int n = (int)strlen(out);
    n = lin_put(out, n, size, "=");
    lin(rc_seq[seq].f, out, n, size);
}

//--- the Sequence tab --------------------------------------------------------------

static int tab;                 /* 0 Sequence, 1 Table */
static int fsel = 0, scroll;    /* -1 the header, 0 .. rows - 1, rows: Execute */
typedef struct { uint8_t seq, part; } row_t;   /* part 0 the formula, 1.. its first terms */
static int editing = -1;        /* the row being typed */
static cursor_t const *edit_cursor;

static int edit_new = -1;      /* the formula being typed for the first time: no row after it yet */

static int list_rows(row_t *r)
{
    int n = 0;
    for(int i = 0; i < RC_NSEQ && rc_kind(i) >= 0; i++) {
        for(int p = 0; p <= rc_kind(i); p++) r[n++] = (row_t){ i, p };
        /* the next sequence's rows show once this one has a formula */
        if(m2_empty(rc_seq[i].f) || i == edit_new) {
            bool later = false;
            for(int j = i + 1; j < RC_NSEQ && rc_kind(j) >= 0; j++) later |= !m2_empty(rc_seq[j].f);
            if(!later) break;
        }
    }
    return n;
}

static expr_t *row_expr(row_t r) { return r.part ? rc_seq[r.seq].init[r.part - 1] : rc_seq[r.seq].f; }

void rc_tabs(int which)
{
    dsubimage(FR_X, FR_Y + at_bottom(193), &img_recur_tabs, 0, 23 * which, 384, 23, DIMAGE_NONE);
    if(FR_DR) os_strip_rows(at_bottom(193), &img_recur_tabs, 23 * which, 23, OS_SPLIT);
}

/* the "..." button of the row the cursor is on (rows 3-19 of 24, from x 357) */
static uint32_t const more_icon[17] = { 0x00f80, 0x03fe0, 0x0fff8, 0x0fff8, 0x1fffc, 0x1fffc, 0x3fffe,
    0x318c6, 0x318c6, 0x318c6, 0x3fffe, 0x1fffc, 0x1fffc, 0x0fff8, 0x0fff8, 0x03fe0, 0x00f80 };

/* the line picture in a row's colour box (Graph&Table's, recoloured) */
static void colour_box(int L, int seq, bool lit)
{
    static bopti_image_t const *const styles[3] = { &img_gt_style_blue, &img_gt_style_red, &img_gt_style_green };
    int ci = rc_seq[seq].colour, k = ci == 2 ? 1 : ci == 4 ? 2 : 0;
    dimage(FR_X + 4, FR_Y + L + 1, styles[k]);
    for(int r = L + 1; r < L + 23 && r <= at_bottom(192); r++) {
        if(r < 48 || (lit && r >= L + 22)) continue;
        uint16_t *row = &gint_vram[DWIDTH * (FR_Y + r) + FR_X];
        if(k == 0 && ci != 1)
            for(int x = 4; x < 36; x++) if(row[x] == 0x001f) row[x] = popup_colours[ci];
        if(!lit) continue;       /* on the black bar the outline is white */
        int a = 4, z = 33;
        while(a <= 33 && row[a] != OS_BLACK) a++;
        while(z >= a && row[z] != OS_BLACK) z--;
        for(int x = 4; x <= 33; x++)
            if(x < a || x > z) row[x] = OS_BLACK;
            else if(row[x] == OS_BLACK) row[x] = OS_WHITE;
    }
}

/* the types' names, as the Setup list and the header write them */
static char const *const type_labels[RT_COUNT] = {
    "u" SUB_N, "u" SUB_N SUB_PLUS "\xE5\xCE", "u" SUB_N SUB_PLUS "\xE5\xCF",
    "u" SUB_N ",v" SUB_N, "u" SUB_N ",v" SUB_N SUB_PLUS "\xE5\xCE",
    "u" SUB_N SUB_PLUS "\xE5\xCE,v" SUB_N,
    "u" SUB_N SUB_PLUS "\xE5\xCE,v" SUB_N SUB_PLUS "\xE5\xCE" };

static void draw_sequences(void)
{
    os_clear();
    row_t r[9];
    int nr = list_rows(r), bot = at_bottom(192);
    int eq = pure_general() ? 76 : 112;
    int tops[10], Ls[9], downs[9], top = 48;
    for(int i = 0; i < nr; i++) {
        expr_t *e = row_expr(r[i]);
        int w, up = 0, down = 21;
        if(!m2_empty(e) || i == editing) m2_measure(e, &w, &up, &down);
        if(down < 21) down = 21;
        tops[i] = top; Ls[i] = top + up; downs[i] = down;
        top = Ls[i] + down + 3;
    }
    tops[nr] = top;
    int fy0 = 48, fy1 = 71, at = editing >= 0 ? editing : fsel;
    if(at >= 0 && at < nr) { fy0 = tops[at]; fy1 = Ls[at] + downs[at] + 2; }
    else if(at == nr) { fy0 = tops[nr]; fy1 = tops[nr] + 22; }
    if(at == -1) scroll = 0;
    if(fy1 - scroll > bot - 1) scroll = fy1 - (bot - 1);
    if(fy0 - scroll < 48) scroll = fy0 - 48;
    if(scroll < 0) scroll = 0;

    m2_clip(48, bot);
    for(int i = 0; i < nr; i++) {
        int L = Ls[i] - scroll, t0 = tops[i] - scroll;
        if(L > bot || L + downs[i] < 48) continue;
        bool s = editing < 0 && i == fsel, ed = i == editing;
        int seq = r[i].seq, part = r[i].part;
        expr_t *e = row_expr(r[i]);
        bool filled = !m2_empty(e);
        if(s) {
            int y0 = t0 < 48 ? 48 : t0, y1 = L + downs[i] + 2 > bot ? bot : L + downs[i] + 2;
            drect(FR_X, FR_Y + y0, FR_X + at_right(378), FR_Y + y1, OS_BLACK);
            theme_sel_rect(FR_X, FR_Y + y0, FR_X + at_right(378), FR_Y + y1);
        }
        if(!part && filled && !ed && rc_seq[seq].on) colour_box(L, seq, s);
        char name[16];
        if(part) first_name(name, seq, part - 1);
        else seq_name(name, seq, rc_kind(seq));
        uint16_t fg = s ? OS_WHITE : OS_BLACK, lc = ed ? popup_colours[rc_seq[seq].colour] : fg;
        int w = os_text_width(OSF_MATH, name);
        os_text(FR_X + eq - w, FR_Y + L, OSF_MATH, lc, name);
        os_text(FR_X + eq, FR_Y + L, OSF_MATH, lc, !part && (filled || ed) ? "=" : ":");
        if(ed) m2_draw(e, eq + 18, L, edit_cursor);
        else if(filled) {
            if(s) m2_draw_color(e, eq + 18, L, OS_WHITE);
            else m2_draw(e, eq + 18, L, NULL);
        }
        else if(part) os_text(FR_X + eq + 18, FR_Y + L, OSF_MATH, fg, "0");
        if(s)
            for(int y = 0; y < 17; y++)
                for(int b = 0; b < 21; b++)
                    if(((more_icon[y] >> (20 - b)) & 1) && L + y + 3 <= bot)
                        gint_vram[DWIDTH * (FR_Y + L + y + 3) + FR_X + at_right(357) + b] = OS_WHITE;
    }
    m2_clip(0, FR_H - 1);
    int by = tops[nr] - scroll;
    if(by <= bot) {
        int h = bot - by + 1 < 23 ? bot - by + 1 : 23;
        dsubimage(FR_X + at_right(288), FR_Y + by, &img_recur_execute, 0,
                  editing < 0 && fsel == nr ? 23 : 0, img_recur_execute.width, h, DIMAGE_NONE);
    }
    os_status(&img_status_list);
    bool hs = editing < 0 && fsel == -1;
    os_strip(23, hs ? &img_gt_header_sel : &img_gt_header, OS_SPLIT);
    drect(FR_X, FR_Y + 24, FR_X + 185, FR_Y + 46, hs ? OS_BLACK : OS_WHITE);
    if(hs) theme_sel_rect(FR_X, FR_Y + 24, FR_X + 185, FR_Y + 46);
    /* "un+1(u1)": the type and, where it has one, its first term */
    char tn[64];
    int tl = snprintf(tn, sizeof tn, "%s", type_labels[rc_type]);
    if(!pure_general())
        snprintf(tn + tl, sizeof tn - tl, "(%c%s)", rc_type == RT_AB1 ? 'v' : 'u', sub_digit[rc_first]);
    int x = os_text(FR_X + 6, FR_Y + 27, OSF_MENU, hs ? OS_WHITE : OS_BLACK, "Type:");
    os_text(x + 4, FR_Y + 27, OSF_MENU, hs ? OS_WHITE : OS_BLACK, tn);
    /* the list is clipped at row 191: row 192 stays white above the tabs */
    drect(FR_X, FR_Y + bot, FR_X + FR_W - 1, FR_Y + bot, OS_WHITE);
    rc_tabs(0);
}

static void sequence_error(char const *msg)
{
    popup_message(msg, os_extras && set_reasons ? why : NULL, draw_sequences);
}

//--- Setup ------------------------------------------------------------------------

static void clear_all(void)
{
    for(int i = 0; i < RC_NSEQ; i++) {
        rc_seq_t *s = &rc_seq[i];
        m2_clear(s->f); m2_clear(s->init[0]); m2_clear(s->init[1]);
        s->on = true; s->style = 0; s->colour = "\1\2\4"[i];
    }
    have_table = false;
    rg_reset();
    scroll = 0;
}

/* a popup of underlined values: OK or a typed key edits, EXE after it goes on
   to the next row. names are the rows' labels */
static bool value_form(char const *title, char const *const *names, double *v, int n,
                       bool (*valid)(double const *v), void (*under)(void))
{
    int sel = 0;
    bool changed = false;
    while(1) {
        static char text[3][24];
        static popitem_t it[3];
        for(int q = 0; q < n; q++) {
            gt_value_text(v[q], text[q], 24);
            it[q] = (popitem_t){ names[q], text[q], POP_VALUE };
        }
        gt_pill_set(-1, false);
        sel = gt_form_run(title, it, n, sel, under);
        if(sel < 0) return changed;
        gt_form.title = title; gt_form.it = it; gt_form.n = n; gt_form.sel = popup_from; gt_form.under = under;
        double old = v[sel];
        char label[32];
        snprintf(label, sizeof label, "%s:", names[sel]);
        if(gt_form_edit(label, &v[sel])) {
            if(valid && !valid(v)) v[sel] = old;
            else changed = true;
            if(sel < n - 1) sel++;
        }
    }
}

static bool domain_valid(double const *v)
{
    return v[0] >= 0 && v[1] >= 0 && v[0] == floor(v[0]) && v[1] == floor(v[1]) && v[0] <= 1e6 && v[1] <= 1e6;
}

static bool set_domain(void (*under)(void))
{
    static char const *const names[2] = { "Start", "End" };
    double v[2] = { dom_start, dom_end };
    if(!value_form("Table Setting", names, v, 2, domain_valid, under)) return false;
    dom_start = (int)v[0]; dom_end = (int)v[1];
    if(dom_end - dom_start > 998) dom_end = dom_start + 998;
    have_table = false;
    rg_reset();
    return true;
}

static int pick_list(char const *title, char const *const *labels, int n, int cur, void (*under)(void))
{
    popitem_t o[RT_COUNT];
    for(int i = 0; i < n; i++) o[i] = (popitem_t){ labels[i], NULL, POP_CHECK_ANY | (i == cur ? POP_CHECK : 0) };
    return popup_list(title, o, n, 0, under);
}

static void setup_menu(void)
{
    int sel = 0;
    while(1) {
        popitem_t it[5];
        int n = 0, ids[5];
        static char const *const firsts[2] = { "u\xE5\xCD", "u\xE5\xCE" };
        it[n] = (popitem_t){ "Type", type_labels[rc_type], POP_CHEVRON }; ids[n++] = 0;
        if(!pure_general()) { it[n] = (popitem_t){ "First Term", firsts[rc_first], POP_CHEVRON }; ids[n++] = 1; }
        it[n] = (popitem_t){ "View Window", NULL, 0 }; ids[n++] = 2;
        it[n] = (popitem_t){ "Set Table Domain", NULL, 0 }; ids[n++] = 3;
        if(rc_type == RT_N1) { it[n] = (popitem_t){ "Set Web Graph Start", NULL, 0 }; ids[n++] = 4; }
        sel = popup_list("Setup", it, n, sel, draw_sequences);
        if(sel < 0) return;
        switch(ids[sel]) {
        case 0: {
            int c = pick_list("Setup > Type", type_labels, RT_COUNT, rc_type, draw_sequences);
            if(c < 0) continue;
            if(c != rc_type) { rc_type = c; have_table = false; rg_reset(); }
            return;
        }
        case 1: {
            int c = pick_list("Setup > First Term", firsts, 2, rc_first, draw_sequences);
            if(c < 0) continue;
            if(c != rc_first) { rc_first = c; have_table = false; rg_reset(); }
            /* CG100+ (UX6): the Table starts at the first term (the OS keeps Start 0 and
               the Table says Invalid Setting) */
            if(os_extras && dom_start < rc_first) {
                dom_start = rc_first;
                if(dom_end <= dom_start) dom_end = dom_start + 5;
            }
            return;
        }
        case 2: rg_view_window(draw_sequences, false); break;
        case 3: set_domain(draw_sequences); return;
        case 4: {
            static char const *const names[3] = { "u" SUB_N "Start", "v" SUB_N "Start", "w" SUB_N "Start" };
            value_form("Web Graph Start", names, rg_webstart, 3, NULL, draw_sequences);
            return;
        }
        }
    }
}

//--- Tools on the Sequence tab -----------------------------------------------------

static char const *const colour_labels[7] = { "\x03" "0Black", "\x03" "1Blue", "\x03" "2Red",
    "\x03" "3Magenta", "\x03" "4Green", "\x03" "5Cyan", "\x03" "6Yellow" };

/* the Line Style and Line Color pictures on the Tools popup's rows */
static uint8_t art_style, art_colour;
static void tools_art(int i, int y, bool sel)
{
    if(i == 1) gt_stroke_box(296, y, art_style, sel);
    if(i == 2) popup_swatch(at_mid_x(296), at_mid_y(y), popup_colours[art_colour], sel ? OS_WHITE : OS_BLACK);
}

/* seq: the formula the cursor is on, or -1 */
static void sequence_tools(int seq)
{
    int sel = 0;
    while(1) {
        popitem_t it[6];
        int n = 0, t;
        if(seq >= 0) {
            it[n++] = (popitem_t){ "Select", NULL, rc_seq[seq].on ? POP_TOGGLE_ON : POP_TOGGLE_OFF };
            it[n++] = (popitem_t){ "Line Style", NULL, POP_CHEVRON };
            it[n++] = (popitem_t){ "Line Color", NULL, POP_CHEVRON };
        }
        it[n++] = (popitem_t){ "Delete", NULL, POP_CHEVRON };
        int ndel = n - 1;
        if(os_extras) {             /* HOMES4: CG100+'s setups (x_eqx.c) */
            it[n++] = (popitem_t){ "Series Sum", NULL, 0 };
            it[n++] = (popitem_t){ "Induction", NULL, 0 };
        }
        art_style = rc_seq[seq < 0 ? 0 : seq].style;
        art_colour = rc_seq[seq < 0 ? 0 : seq].colour;
        popup_art = seq >= 0 ? tools_art : NULL;
        t = sel = popup_list("Tools", it, n, sel, draw_sequences);
        popup_art = NULL;
        if(t < 0) return;
        if(t > ndel) { xq_home = xq_recur(t - ndel - 1, draw_sequences); return; }
        if(seq < 0) t = 3;
        if(t == 0) { rc_seq[seq].on = !rc_seq[seq].on; have_table = false; rg_reset(); return; }
        if(t == 1) {
            static uint8_t const st[5] = { 0, 1, 2, 4, 3 };
            static char const *const names[5] = { "Normal", "Thick", "Broken", "Thin", "Dot" };
            int cur = 0;
            for(int i = 0; i < 5; i++) if(st[i] == rc_seq[seq].style) cur = i;
            int c = gt_stroke_list("Tools > Line Style", st, names, cur, draw_sequences);
            if(c < 0) continue;
            rc_seq[seq].style = st[c];
            return;
        }
        if(t == 2) {
            int c = pick_list("Tools > Line Color", colour_labels, 7, rc_seq[seq].colour, draw_sequences);
            if(c < 0) continue;
            rc_seq[seq].colour = c;
            return;
        }
        static popitem_t const dl[2] = { { "Delete Formula", NULL, 0 }, { "Delete All", NULL, 0 } };
        int c = popup_list("Tools > Delete", dl, 2, 0, draw_sequences);
        if(c < 0) continue;
        if(c == 0 && seq >= 0) { m2_clear(rc_seq[seq].f); have_table = false; rg_reset(); }
        if(c == 1) { clear_all(); fsel = 0; }
        return;
    }
}

//--- typing ------------------------------------------------------------------------

static void behind_edit(void) { draw_sequences(); }

/* Edit row i. first: the key that starts it afresh, or -1 (edit what is
   there); with: what a menu picked, to start it with. BACK and AC put it
   back as it was. */
/* UX6: does a formula hold Casio's x (the x key types 0x90)? In Recursion x is
   not the sequence's term: a trap the real OS lets pass in silence */
static bool has_x(expr_t const *e)
{
    if(!e) return false;
    for(int i = 0; i < e->n; i++) {
        item_t const *t = &e->it[i];
        if(t->kind == IT_CHAR && t->code == 0x90) return true;
        if(has_x(t->a) || has_x(t->b) || has_x(t->c) || has_x(t->d)) return true;
    }
    return false;
}

static void edit_row(int i, int first, expr_t const *with)
{
    row_t r[9];
    list_rows(r);
    expr_t **pe = r[i].part ? &rc_seq[r[i].seq].init[r[i].part - 1] : &rc_seq[r[i].seq].f;
    expr_t *keep = m2_copy(*pe, NULL, 0);
    edit_new = !r[i].part && m2_empty(*pe) ? r[i].seq : -1;
    if(first >= 0) m2_clear(*pe);
    if(with) { m2_free(*pe); *pe = m2_copy(with, NULL, 0); }
    expr_t *e = *pe;
    cursor_t c = { e, first < 0 ? e->n : 0 };
    editing = i;
    edit_cursor = &c;
    int k = first;
    bool cancel = false, fresh = first >= 0;
    while(1) {
        if(!fresh) {
            draw_sequences();
            dupdate();
            k = key_wait();
        }
        fresh = false;
        if(k == K_EXE) break;
        if(k == K_BACK || k == K_AC || k == K_HOME) { cancel = true; break; }
        if(k == K_OK) break;
        if(k == K_LEFT) m2_left(&c);
        else if(k == K_RIGHT) m2_right(&c);
        else if(k == K_UP) m2_up(&c);
        else if(k == K_DOWN) m2_down(&c);
        else if(k == K_DEL) m2_delete(&c);
        else if(k == K_CATALOG) { catalog_behind = behind_edit; catalog_run(&c, 6); }
        else if(k == K_VARIABLE) { varmenu_whole_frame = true; varmenu_run(&c, behind_edit); varmenu_whole_frame = false; }
        else keypad_type(&c, k);
    }
    editing = edit_new = -1;
    edit_cursor = NULL;
    if(cancel) {
        m2_free(*pe);
        *pe = keep;
        return;
    }
    m2_free(keep);
    have_table = false;
    rg_reset();
    /* CG100+ (UX6): one line about x, as the formula is entered */
    if(os_extras && !r[i].part && has_x(*pe)) {
        char t1[32], t2[48];
        if(pure_general()) {
            snprintf(t1, sizeof t1, "x is not n here:");
            snprintf(t2, sizeof t2, "n is in CATALOG > Recursion");
        }
        else {
            snprintf(t1, sizeof t1, "x is not %c\xE5\xDE here:", "uvw"[r[i].seq]);
            snprintf(t2, sizeof t2, "%c\xE5\xDE is in CATALOG > Recursion", "uvw"[r[i].seq]);
        }
        popup_message(t1, t2, draw_sequences);
    }
    int nr = list_rows(r);
    fsel = i + 1 < nr ? i + 1 : nr;
}

//--- the Table tab -----------------------------------------------------------------

static int trow, tcol, ttop, tleft;
static bool split_graph;        /* Table with Graph: the graph window is active */

static int value_cols(uint8_t *seq, bool *sum)
{
    int n = 0;
    for(int i = 0; i < rc_ncol; i++) {
        seq[n] = rc_cols[i]; sum[n++] = false;
        if(set_v[SI_SIGMA]) { seq[n] = rc_cols[i]; sum[n++] = true; }
    }
    return n;
}

static void full_text(rc_cell_t c, char *out, int size)
{
    if(c.err) { snprintf(out, size, "ERROR"); return; }
    if(c.q) {
        long p = c.p < 0 ? -c.p : c.p;
        int n = snprintf(out, size, "%s%ld\xBB%ld", c.p < 0 ? "\x87" : "", p, (long)c.q);
        if(n - (c.p < 0) <= 10) return;
    }
    ev_num_text(c.v, 10, (char)0x87, out, size);
}

/* split: Table with Graph, the table in the right half */
static void table_screen(bool tabs)
{
    os_clear();
    bool split = set_v[SI_TABLEGRAPH];
    if(split) rg_split();
    os_status(&img_status_list);
    uint8_t seq[6];
    bool sum[6];
    int nv = value_cols(seq, sum), show = split ? 1 : 3;
    int shift = split ? 168 : 0;
    int ncols = 1 + (nv - tleft < show ? nv - tleft : show);
    int selc = tcol ? tcol - tleft : 0;
    if(tcol) {
        char t[200];
        rc_linear(seq[tcol - 1], t, sizeof t);
        gt_readout(0, 24, popup_colours[rc_seq[seq[tcol - 1]].colour], t);
    }
    char big[40] = "";
    int lastx = 0;
    bool un_hint = false;                   /* NOV0FIX1: U×N typed for uₙ gave an ERROR cell */
    for(int c = 0; c < ncols; c++) {
        int x0 = shift + 48 + 84 * c + (split ? 0 : FR_DR * c / 3), x1 = x0 + 71;
        int s_i = c ? tleft + c - 1 : 0;
        uint16_t col = c ? popup_colours[rc_seq[seq[s_i]].colour] : OS_BLACK;
        char h[16] = "n";
        if(c) {
            int n = sum[s_i] ? sprintf(h, "\xE5\x51") : 0;
            seq_name(h + n, seq[s_i], 0);
        }
        int w = os_text_width(OSF_MENU, h);
        /* (measured: with all four columns the names sit 2 px further right,
           a sum's name 2 px left) */
        int hx = (x0 + x1 + (c ? 3 : 1) - w) / 2 + (ncols == 4 ? 2 : 0) - (c && sum[s_i] ? 2 : 0);
        os_text(FR_X + hx, FR_Y + 48, OSF_MENU, col, h);
        drect(FR_X + x0, FR_Y + 66, FR_X + x1, FR_Y + 66, 0x001f);
        lastx = x1;
        for(int r = 0; r < 4 && ttop + r < rc_rows; r++) {
            int ri = ttop + r, y = 78 + 24 * r;
            bool s = !split_graph && ri == trow && c == selc;
            char t[32];
            rc_cell_t v = { 0, 0, 0, false };
            if(c) {
                v = rc_term(ri, seq[s_i], sum[s_i]);
                if(v.err) strcpy(t, "ERROR");
                else vars_element_text(v.v, t, sizeof t);
                if(v.err && os_extras && !un_hint) {
                    char a[200];
                    m2_to_ascii(rc_seq[seq[s_i]].f, a, sizeof a);
                    un_hint = strchr(a, 'U') && strchr(a, 'N');
                }
            }
            else {
                v.v = rc_n0 + ri;
                snprintf(t, sizeof t, "%d", rc_n0 + ri);
                if(strlen(t) > 6) vars_element_text(v.v, t, sizeof t);
            }
            uint16_t fg = col;
            if(s) {
                drect(FR_X + x0, FR_Y + y - 3, FR_X + x1, FR_Y + y + 17, fg);
                fg = OS_WHITE;
                full_text(v, big, sizeof big);
            }
            os_text(FR_X + x1 + 1 - os_text_width(OSF_MENU, t), FR_Y + y, OSF_MENU, fg, t);
        }
    }
    if(rc_rows > 0) {
        /* the matrix bracket: a serif only where the table begins or ends */
        int shown = rc_rows - ttop < 4 ? rc_rows - ttop : 4;
        int last = 78 + 24 * (shown - 1) + 12;
        int lb = FR_X + shift + 36, rb = FR_X + (ncols == 4 ? at_right(381) : lastx + 10);
        bool more = tleft + show < nv;         /* columns off to the right: no bracket */
        drect(lb, FR_Y + 78, lb, FR_Y + last, 0x001f);
        if(!more) drect(rb, FR_Y + 78, rb, FR_Y + last, 0x001f);
        if(ttop == 0) {
            drect(lb, FR_Y + 78, lb + 6, FR_Y + 78, 0x001f);
            if(!more) drect(rb - 6, FR_Y + 78, rb, FR_Y + 78, 0x001f);
        }
        if(ttop + 4 >= rc_rows) {
            drect(lb, FR_Y + last, lb + 6, FR_Y + last, 0x001f);
            if(!more) drect(rb - 6, FR_Y + last, rb, FR_Y + last, 0x001f);
        }
        int cellsn = 0, len = 1;
        for(unsigned char const *q = (unsigned char const *)big; *q; q += len) { math_cell(q, &len); cellsn++; }
        os_text(FR_X + at_right(381) - 18 * cellsn, FR_Y + at_bottom(168), OSF_MATH, OS_BLACK, big);
        /* NOV0FIX1: "u n" typed as ALPHA U ALPHA N is U×N: where uₙ is (one Casio-style line, + on only) */
        if(un_hint) os_text(FR_X + 6, FR_Y + at_bottom(168), OSF_MENU, OS_BLACK, "u" SUB_N ": CATALOG > Recursion");
    }
    if(tabs) rc_tabs(1);
}

static void draw_table(void) { table_screen(true); }
static void draw_table_bare(void) { table_screen(false); }

static void table_view(void)
{
    uint8_t seq[6];
    bool sum[6];
    int nv = value_cols(seq, sum), show = set_v[SI_TABLEGRAPH] ? 1 : 3;
    if(trow >= rc_rows) trow = rc_rows ? rc_rows - 1 : 0;
    if(tcol > nv) tcol = nv;
    if(trow < ttop) ttop = trow;
    if(trow >= ttop + 4) ttop = trow - 3;
    if(ttop > rc_rows - 4) ttop = rc_rows - 4;
    if(ttop < 0) ttop = 0;
    if(tcol && tcol - 1 < tleft) tleft = tcol - 1;
    if(tcol - 1 >= tleft + show) tleft = tcol - show;
    if(tleft > nv - show) tleft = nv - show;
    if(tleft < 0) tleft = 0;
}

/* From the Sequence tab to the Table tab: the table is made if it is not
   there. False with the OS's message on show */
static bool open_table(void)
{
    if(!have_table) {
        char const *err = build_table();
        if(err) {
            have_table = false;
            sequence_error(err);
            return false;
        }
        trow = ttop = tcol = tleft = 0;
        rg_reset();
    }
    tab = 1;
    split_graph = false;
    return true;
}

/* "Store in List Memory" (measured): the title over a dotted rule, the
   prompt under it and the number typed over a short underline */
static bool store_ask(int *list)
{
    expr_t *e = m2_new(NULL, 0, false);
    cursor_t c = { e, 0 };
    bool ok = false, under1 = true;
    key_wait_release();
    while(1) {
        popup_under(draw_table, &under1);
        popup_frame(53, 132);
        os_text(OS_X + 48, OS_Y + 67, OSF_MENU, OS_BLACK, "Store in List Memory");
        for(int x = 32; x <= 344; x += 2) drect(OS_X + x, OS_Y + 108, OS_X + x, OS_Y + 108, OS_BLACK);
        os_text(OS_X + 48, OS_Y + 115, OSF_MENU, OS_BLACK, "List[1~26]:");
        if(m2_empty(e)) drect(OS_X + 288, OS_Y + 144, OS_X + 290, OS_Y + 165, OS_BLACK);
        else m2_draw(e, at_mid_x(290), at_mid_y(144), &c);
        drect(OS_X + 288, OS_Y + 168, OS_X + 326, OS_Y + 169, OS_BLACK);
        dupdate();
        int k = key_wait();
        if(k == K_BACK || k == K_HOME) break;
        if(k == K_EXE || k == K_OK) {
            char a[64];
            double v;
            m2_to_ascii(e, a, sizeof a);
            *list = ev_value(a, &v) && v == floor(v) && v >= 1 && v <= VARS_LISTS ? (int)v : 0;
            ok = true;
            break;
        }
        if(k == K_AC) { m2_clear(e); c.pos = 0; }
        else if(k == K_DEL) m2_delete(&c);
        else if(e->n < 2) keypad_type(&c, k);
    }
    m2_free(e);
    key_wait_release();
    return ok;
}

static void store_list(void)
{
    uint8_t seq[6];
    bool sum[6];
    value_cols(seq, sum);
    int l;
    if(!store_ask(&l)) return;
    if(!l) { popup_message("Argument ERROR", NULL, draw_table); return; }
    double *p = malloc(sizeof *p * rc_rows);
    if(!p) return;
    for(int r = 0; r < rc_rows; r++)
        p[r] = tcol ? rc_term(r, seq[tcol - 1], sum[tcol - 1]).v : rc_n0 + r;
    if(!vars_list_store(l - 1, p, rc_rows)) popup_message("Memory ERROR", NULL, draw_table);
    free(p);
}

/* PFIX4 (+ on): how a sequence behaves, in the words of the AQA multiple choice: from its first 500 terms
   (the table worked out again from the first term, then put back). Convergent to L when the last terms
   settle, oscillating when they alternate about L (or about 0 when divergent); increasing / decreasing;
   periodic (period p); divergent when the terms grow without settling */
static void fmt_limit(double L, double big, char *t, int size)
{
    if(fabs(L) < 1e-9 * (1 + big)) L = 0;
    for(int q = 1; q <= 64; q++) {
        double p = L * q;
        if(fabs(p - round(p)) < 1e-7 * (1 + fabs(p)) && fabs(p) < 1e9) {
            if(q == 1) snprintf(t, size, "%s%lld", round(p) < 0 ? "\x87" : "", (long long)fabs(round(p)));
            else snprintf(t, size, "%s%lld/%d", round(p) < 0 ? "\x87" : "", (long long)fabs(round(p)), q);
            return;
        }
    }
    ev_num_text(round(L * 1e9) / 1e9, 10, (char)0x87, t, size);
}
static void classify(double const *v, int n, bool blew, char *l2, char *l3, int size)
{
    l2[0] = l3[0] = 0;
    if(n < 4 && !blew) { snprintf(l2, size, "Too few terms to tell"); return; }
    double big = 0;
    for(int i = 0; i < n; i++) if(fabs(v[i]) > big) big = fabs(v[i]);
    double tol = 1e-9 * (1 + big);
    for(int p = 1; p <= 12 && !blew && n >= 3 * p; p++) {
        bool ok = true;
        for(int i = 0; i + p < n && ok; i++) ok = fabs(v[i + p] - v[i]) <= tol;
        if(!ok) continue;
        if(p == 1) snprintf(l2, size, "Constant");
        else snprintf(l2, size, "Periodic (period %d)", p);
        return;
    }
    bool inc = true, dec = true;
    for(int i = 0; i + 1 < n; i++) {
        double d = v[i + 1] - v[i];
        if(i > 0 && fabs(d) <= tol && fabs(v[i] - v[n - 1]) <= tol) break;   /* reached its limit in doubles */
        if(!(d > 0)) inc = false;
        if(!(d < 0)) dec = false;
    }
    double L = v[n - 1];
    bool conv = !blew && n >= 100;
    for(int i = n - 20; conv && i < n; i++) conv = fabs(v[i] - L) <= 1e-7 * (1 + fabs(L));
    double about = conv ? (fabs(L) < 1e-9 * (1 + big) ? 0 : L) : 0;
    bool alt = true;
    int seen = 0;
    for(int i = 0; i + 1 < n && alt; i++) {
        double a = v[i] - about, b = v[i + 1] - about;
        if(conv && (fabs(a) <= 1e-12 * (1 + big) || fabs(b) <= 1e-12 * (1 + big))) break;
        alt = a * b < 0;
        seen++;
    }
    alt = alt && seen >= 3;
    double first = 0;
    for(int i = 0; i < n && i < 10; i++) if(fabs(v[i]) > first) first = fabs(v[i]);
    bool div = blew || fabs(v[n - 1]) > 1e9 || fabs(v[n - 1]) > 1e3 * (1 + first)
            || ((inc || dec) && fabs(v[n - 1] - v[n - 2]) >= 0.5 * fabs(v[1] - v[0]));
    char a[32];
    if(conv) { fmt_limit(L, big, a, sizeof a); snprintf(l2, size, "Convergent (to %s)", a); }
    else if(div) snprintf(l2, size, "Divergent");
    else snprintf(l2, size, "Not settled after %d terms", n);
    snprintf(l3, size, "%s", inc ? "Increasing" : dec ? "Decreasing" : alt ? "Oscillating (sign alternates)" : "Neither increasing nor decreasing");
    if(alt && conv && about != 0) snprintf(l3, size, "Oscillating (either side of it)");
}
static void behaviour(void)
{
    static double v[500];
    int seq = rc_cols[0], n = 0, s0 = dom_start, e0 = dom_end;
    bool blew = false;
    dom_start = pure_general() ? (dom_start > 0 ? dom_start : 0) : rc_first;
    dom_end = dom_start + 499;
    char const *err = build_table();
    for(int r = 0; !err && r < rc_rows && n < 500; r++) {
        rc_cell_t c = rc_term(r, seq, false);
        if(c.err || isnan(c.v) || isinf(c.v) || fabs(c.v) > 1e99) { blew = n > 3 && fabs(v[n - 1]) > 1e6; break; }
        v[n++] = c.v;
    }
    dom_start = s0; dom_end = e0;
    build_table();
    char l1[32], l2[48], l3[48];
    snprintf(l1, sizeof l1, "Behaviour of %c%s:", rc_type == RT_AB1 ? 'v' : 'u' + seq, SUB_N);
    if(err) snprintf(l2, sizeof l2, "Cannot tell"), snprintf(l3, sizeof l3, "%s", err);
    else classify(v, n, blew, l2, l3, sizeof l2);
    popup_message3(l1, l2, l3, draw_table);
}

static void table_tools(void)
{
    popitem_t it[10];
    int ids[10], n = 0;
    enum { SWITCH, DOMAIN, POINTS, JOINED, WEB, PHASE, WINDOW, STORE, DEL, BEHAV };
#define ITEM(id, label, flags) (it[n] = (popitem_t){ label, NULL, flags }, ids[n++] = id)
    bool phase = rc_type <= RT_N2 && rc_ncol >= 2;
    if(set_v[SI_TABLEGRAPH]) ITEM(SWITCH, "Switch Active Window", 0);
    ITEM(DOMAIN, "Set Table Domain", 0);
    ITEM(POINTS, "Graph Points", 0);
    ITEM(JOINED, "Graph Points (Joined)", 0);
    if(rc_type == RT_N1) ITEM(WEB, "Web Graph", 0);
    if(phase) ITEM(PHASE, "Phase Graph", rc_ncol > 2 || set_v[SI_SIGMA] ? POP_CHEVRON : 0);
    ITEM(WINDOW, "View Window", 0);
    ITEM(STORE, "Store List", 0);
    ITEM(DEL, "Delete", 0);
    if(os_extras) ITEM(BEHAV, "Behaviour", 0);       /* PFIX4 */
#undef ITEM
    int sel = 0;
again:
    sel = popup_list("Tools", it, n, sel, draw_table);
    if(sel < 0) return;
    switch(ids[sel]) {
    case SWITCH: split_graph = true; break;
    case DOMAIN:
        if(set_domain(draw_table_bare)) {
            char const *err = build_table();
            if(err) { tab = 0; sequence_error(err); }
            trow = ttop = 0;
        }
        break;
    case POINTS: rg_open(RG_POINTS, 0, 0, false, draw_table_bare); break;
    case JOINED: rg_open(RG_JOINED, 0, 0, false, draw_table_bare); break;
    case WEB: rg_open(RG_WEB, 0, 0, false, draw_table_bare); break;
    case PHASE: {
        int a = rc_cols[0], b = rc_cols[1];
        bool sums = false;
        if(rc_ncol > 2) {
            static popitem_t const pairs[3] = { { "u" SUB_N "-v" SUB_N, NULL, 0 }, { "v" SUB_N "-w" SUB_N, NULL, 0 },
                                                { "u" SUB_N "-w" SUB_N, NULL, 0 } };
            int p = popup_list("Tools > Phase Graph", pairs, 3, 0, draw_table);
            if(p < 0) goto again;
            a = rc_cols[p == 1]; b = rc_cols[p == 0 ? 1 : 2];
        }
        if(set_v[SI_SIGMA]) {
            static popitem_t const kinds[2] = { { "u" SUB_N, NULL, 0 }, { "\xE5\x51" "u" SUB_N, NULL, 0 } };
            int p = popup_list("Tools > Phase Graph", kinds, 2, 0, draw_table);
            if(p < 0) goto again;
            sums = p == 1;
        }
        rg_open(RG_PHASE, a, b, sums, draw_table_bare);
        break;
    }
    case WINDOW: rg_view_window(draw_table, false); break;
    case STORE: store_list(); break;
    case BEHAV: behaviour(); break;
    case DEL: {
        static char const *const ok[2] = { "OK", "Cancel" };
        popup_ask_title_y = 49;
        int a = popup_ask("Delete Table?", ok, 2, draw_table);
        popup_ask_title_y = 45;
        if(a == 0) { have_table = false; rg_reset(); tab = 0; }
        break;
    }
    }
    table_view();
}

static void table_key(int k)
{
    uint8_t seq[6];
    bool sum[6];
    int nv = value_cols(seq, sum);
    if(k == K_DOWN && rc_rows) trow = (trow + 1) % rc_rows;
    if(k == K_UP && rc_rows) trow = (trow + rc_rows - 1) % rc_rows;
    if(k == K_RIGHT && tcol < nv) tcol++;
    if(k == K_LEFT && tcol > 0) tcol--;
    /* PGDOWN: to the last row on show, then a screen at a time */
    if(k == K_PGDOWN) {
        if(trow < ttop + 3) trow = ttop + 3;
        else { trow += 4; ttop += 4; }
        if(trow > rc_rows - 1) trow = rc_rows - 1;
    }
    if(k == K_PGUP) {
        if(trow > ttop) trow = ttop;
        else { trow -= 4; ttop -= 4; }
        if(trow < 0) trow = 0;
    }
    table_view();
}

//--- the key loop ------------------------------------------------------------------

static void settings(void (*under)(void))
{
    int sigma = set_v[SI_SIGMA], angle = set_v[SI_ANGLE];
    int n;
    uint8_t const *items = settings_items(SA_RECUR, &n);
    settings_run(items, n, under);
    /* (measured: a change to the sums drops the table) */
    if(set_v[SI_SIGMA] != sigma || set_v[SI_ANGLE] != angle) {
        have_table = false;
        rg_reset();
        tab = 0;
    }
}

static void under_graph(void) { rg_draw(false); }

static void recur_pack(void), recur_unpack(void);     /* SAVE1: at the end of this file */

os_next_t recur_run(void)
{
    if(!rc_seq[0].f) {
        for(int i = 0; i < RC_NSEQ; i++) {
            rc_seq[i].f = m2_new(NULL, 0, false);
            rc_seq[i].init[0] = m2_new(NULL, 0, false);
            rc_seq[i].init[1] = m2_new(NULL, 0, false);
        }
        clear_all();
        recur_unpack();
    }
    vars_app_hook(recur_pack);
    popup_whole_frame = true;
    key_wait_release();
    while(1) {
        bool graph = tab == 1 && rg_mode != RG_NONE && !set_v[SI_TABLEGRAPH];
        if(tab == 0) draw_sequences();
        else if(graph) rg_draw(true);
        else draw_table();
        dupdate();
        int k = key_wait();
        if(k == K_HOME) { popup_whole_frame = false; return GO_HOME; }
        if(k == K_SETTINGS) { settings(tab == 0 ? draw_sequences : graph ? under_graph : draw_table); continue; }
        if(tab == 1) {
            /* (measured: either tab key goes back) */
            if(k == K_PREVTAB || k == K_NEXTTAB) { tab = 0; rg_mode = RG_NONE; continue; }
            if(graph || split_graph) {
                if(split_graph && k == K_TOOLS && rg_mode == RG_NONE) { split_graph = false; table_tools(); continue; }
                if(!rg_key(k)) { rg_mode = RG_NONE; split_graph = false; }
                continue;
            }
            if(k == K_TOOLS) table_tools();
            else if(k == K_BACK) { if(rg_mode != RG_NONE) rg_reset(); }
            else table_key(k);
            continue;
        }
        row_t r[9];
        int nr = list_rows(r);
        if(fsel > nr) fsel = nr;
        if(k == K_NEXTTAB || k == K_PREVTAB) { open_table(); continue; }
        if(k == K_AC) {
            static char const *const ok[2] = { "OK", "Cancel" };
            popup_ask_title_y = 49;
            int a = popup_ask("Delete All?", ok, 2, draw_sequences);
            popup_ask_title_y = 45;
            if(a == 0) { clear_all(); fsel = 0; }
            continue;
        }
        if(k == K_DOWN) { fsel = fsel >= nr ? -1 : fsel + 1; continue; }
        if(k == K_UP) { fsel = fsel <= -1 ? nr : fsel - 1; continue; }
        if(k == K_TOOLS) {
            sequence_tools(fsel >= 0 && fsel < nr && !r[fsel].part && !m2_empty(rc_seq[r[fsel].seq].f) ? r[fsel].seq : -1);
            if(xq_home) { xq_home = false; popup_whole_frame = false; return GO_HOME; }     /* HOMES4 */
            continue;
        }
        if(fsel == -1) { if(k == K_OK || k == K_EXE || k == K_RIGHT) setup_menu(); continue; }
        if(fsel == nr) { if(k == K_OK || k == K_EXE) open_table(); continue; }
        if(k == K_OK || k == K_EXE || k == K_RIGHT || k == K_LEFT) edit_row(fsel, -1, NULL);
        else if(k == K_DEL) {
            m2_clear(row_expr(r[fsel]));
            have_table = false;
            rg_reset();
        }
        else if(k == K_CATALOG || k == K_VARIABLE) {
            /* the menu opens over the list; a pick starts the row with it */
            expr_t *e = m2_new(NULL, 0, false);
            cursor_t c = { e, 0 };
            if(k == K_CATALOG) { catalog_behind = draw_sequences; catalog_run(&c, 6); }
            else { varmenu_whole_frame = true; varmenu_run(&c, draw_sequences); varmenu_whole_frame = false; }
            if(!m2_empty(e)) edit_row(fsel, -1, e);
            m2_free(e);
        }
        else if(k != K_BACK && k != K_FORMAT && k != K_PGUP && k != K_PGDOWN && k != K_SHIFT && k != K_ALPHA)
            edit_row(fsel, k, NULL);
    }
}

//--- SAVE1: Recursion's state in CG100P.VAR --------------------------------------------
/* The real OS keeps the sequences, the lit row and the tab when Recursion is
   left (emulator, 2 Dec 2026): kept here with the type, the first term, the
   table range, the Web Graph start and the View Window. A graph that was on
   show comes back as its table. */
void rg_window(double *w, bool set);      /* recur_graph.c */
#define RC_STATE 1

static void recur_pack(void)
{
    vpack_t w;
    double win[6];
    rg_window(win, false);
    vp_begin(&w, RC_STATE);
    for(int i = 0; i < RC_NSEQ; i++) {
        rc_seq_t const *s = &rc_seq[i];
        vp_expr(&w, s->f); vp_expr(&w, s->init[0]); vp_expr(&w, s->init[1]);
        vp_u8(&w, s->on); vp_u8(&w, s->style); vp_u8(&w, s->colour);
        vp_d(&w, rg_webstart[i]);
    }
    vp_u8(&w, rc_type); vp_u8(&w, rc_first);
    vp_i32(&w, dom_start); vp_i32(&w, dom_end);
    for(int i = 0; i < 6; i++) vp_d(&w, win[i]);
    vp_u8(&w, tab && have_table); vp_i32(&w, fsel); vp_i32(&w, scroll);
    vp_i32(&w, trow); vp_i32(&w, tcol); vp_i32(&w, ttop); vp_i32(&w, tleft);
    vp_end(&w, VA_APP_RECUR);
}

static void recur_unpack(void)
{
    vread_t r;
    if(!vr_begin(&r, VA_APP_RECUR, RC_STATE)) return;
    expr_t *e[RC_NSEQ][3];
    int on[RC_NSEQ], style[RC_NSEQ], colour[RC_NSEQ];
    double web[RC_NSEQ], win[6];
    for(int i = 0; i < RC_NSEQ; i++) {
        for(int k = 0; k < 3; k++) e[i][k] = vr_expr(&r);
        on[i] = vr_u8(&r); style[i] = vr_u8(&r); colour[i] = vr_u8(&r);
        web[i] = vr_d(&r);
    }
    int type = vr_u8(&r), first = vr_u8(&r);
    int ds = vr_i32(&r), de = vr_i32(&r);
    for(int i = 0; i < 6; i++) win[i] = vr_d(&r);
    int t = vr_u8(&r), fs = vr_i32(&r), sc = vr_i32(&r);
    int tr = vr_i32(&r), tc = vr_i32(&r), tt = vr_i32(&r), tl = vr_i32(&r);
    bool ok = vr_done(&r) && type < RT_COUNT && first < 2 && ds >= 0 && de >= ds && de - ds < 100000
           && win[0] < win[1] && win[3] < win[4] && fs >= -1 && fs < 100 && sc >= 0 && sc < 100;
    for(int i = 0; i < RC_NSEQ; i++) ok = ok && e[i][0] && e[i][1] && e[i][2] && style[i] < 16 && colour[i] < 16;
    if(!ok) {
        for(int i = 0; i < RC_NSEQ; i++) for(int k = 0; k < 3; k++) if(e[i][k]) m2_free(e[i][k]);
        return;
    }
    for(int i = 0; i < RC_NSEQ; i++) {
        rc_seq_t *s = &rc_seq[i];
        m2_free(s->f); m2_free(s->init[0]); m2_free(s->init[1]);
        s->f = e[i][0]; s->init[0] = e[i][1]; s->init[1] = e[i][2];
        s->on = on[i] != 0; s->style = style[i]; s->colour = colour[i];
        rg_webstart[i] = web[i];
    }
    rc_type = type; rc_first = first;
    dom_start = ds; dom_end = de;
    rg_window(win, true);
    fsel = fs; scroll = sc;
    if(t && !build_table()) {
        tab = 1;
        if(tr >= 0 && tr < rc_rows && tc >= 0 && tt >= 0 && tt <= tr && tl >= 0 && tl <= tc && tc < 2 * RC_NSEQ + 1) {
            trow = tr; tcol = tc; ttop = tt; tleft = tl;
        }
    }
}
