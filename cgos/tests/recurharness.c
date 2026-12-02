/* The Recursion app's numbers on their own: recur.c's table builder, fed from
   stdin (recurtest.py's "values"). One case per line, fields split by '|':
       type first start end | u | v | w | u0 u0' | v0 v0' | w0 w0'
   A formula is plain text; "n" is n, "@u" un, "@u'" un+1 (the same for v,
   w) and "{a/b}" a fraction. Prints "ERR message", or one line per row:
   n, then for each selected sequence "term;sum", each as value[,p/q]. */
#include "../src/recur.c"
#include <stdio.h>

static uint16_t token_of(int name)
{
    for(int i = 0; i < 1000; i++) {
        uint16_t code = 0xD000 + i;
        if(token_name(code) == name) return code;
    }
    fprintf(stderr, "no Catalog token %d\n", name);
    exit(2);
}

static char const *type_in(cursor_t *c, char const *s, char stop)
{
    while(*s && *s != stop) {
        if(*s == '@') {
            int name = 2 * (s[1] - 'u') + (s[2] == '\'');
            m2_insert_char(c, token_of(name));
            s += s[2] == '\'' ? 3 : 2;
        }
        else if(*s == '{') {
            m2_insert_template(c, IT_FRAC);
            expr_t *f = c->e->parent;
            int at = c->e->parent_item;
            s = type_in(c, s + 1, '/') + 1;
            c->e = f->it[at].b; c->pos = 0;
            s = type_in(c, s, '}') + 1;
            c->e = f; c->pos = at + 1;
        }
        else if(*s == ' ') s++;
        else m2_insert_char(c, *s++);
    }
    return s;
}

static void set_expr(expr_t *e, char const *s)
{
    m2_clear(e);
    cursor_t c = { e, 0 };
    type_in(&c, s, 0);
}

static void put_cell(rc_cell_t c)
{
    if(c.err) printf("ERROR");
    else if(c.q) printf("%.15g,%d/%d", c.v, c.p, c.q);
    else printf("%.15g", c.v);
}

int main_harness(void)
{
    for(int i = 0; i < RC_NSEQ; i++) {
        rc_seq[i].f = m2_new(NULL, 0, false);
        rc_seq[i].init[0] = m2_new(NULL, 0, false);
        rc_seq[i].init[1] = m2_new(NULL, 0, false);
    }
    char line[1024];
    while(fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        char *part[7] = { 0 }, *p = line;
        for(int k = 0; k < 7; k++) {
            part[k] = p ? p : "";
            if(p && (p = strchr(p, '|'))) *p++ = 0;
        }
        clear_all();
        sscanf(part[0], "%d %d %d %d", &rc_type, &rc_first, &dom_start, &dom_end);
        for(int i = 0; i < RC_NSEQ; i++) {
            set_expr(rc_seq[i].f, part[1 + i]);
            char a[64] = "", b[64] = "";
            sscanf(part[4 + i], "%63s %63s", a, b);
            set_expr(rc_seq[i].init[0], a);
            set_expr(rc_seq[i].init[1], b);
        }
        char const *err = build_table();
        if(err) { printf("ERR %s\n.\n", err); continue; }
        for(int r = 0; r < rc_rows; r++) {
            printf("%d", rc_n0 + r);
            for(int k = 0; k < rc_ncol; k++) {
                printf(" ");
                put_cell(rc_term(r, rc_cols[k], false));
                printf(";");
                put_cell(rc_term(r, rc_cols[k], true));
            }
            printf("\n");
        }
        printf(".\n");
        fflush(stdout);
    }
    return 0;
}
