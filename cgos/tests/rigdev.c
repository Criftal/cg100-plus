/* RIG1: a stand-in for CG100+'s end of an upload, for tests/rigtest.py: lib/putrecv.c
   with puthost.c's files in RAM (a file is made at its full size, the add-in
   starts again after every pute). One request per line on stdin, one answer per
   line on stdout ("-" = no answer, as the calculator gives none):
     putv | putb HEX | putc HEX | pute | putstat   the link's messages
     old                    from now on act as a CG100+ from before cab1 (no putv)
     room N                 storage left for new files
     get NAME               the file in hex, or "-" */
#define main puthost_main
#include "puthost.c"
#undef main

static uint8_t g_msg[1 << 16];

static uint32_t unhex(char const *s)
{
    uint32_t n = 0;
    while(s[0] && s[1] && s[0] != '\n' && n < sizeof g_msg) {
        unsigned v;
        sscanf(s, "%2x", &v);
        g_msg[n++] = v;
        s += 2;
    }
    return n;
}

int main(void)
{
    static char line[1 << 18];
    bool old = false;
    start();
    setvbuf(stdout, NULL, _IOLBF, 0);
    while(fgets(line, sizeof line, stdin)) {
        char *arg = strchr(line, ' ');
        if(arg) *arg++ = 0;
        else { arg = line + strlen(line); line[strcspn(line, "\n")] = 0; }
        g_reply[0] = 0;
        if(!strcmp(line, "putv")) { if(!old) put_version(); }
        else if(!strcmp(line, "putb")) { uint32_t n = unhex(arg); if(!(old && n == 28)) msg(put_begin, g_msg, n); else snprintf(g_reply, sizeof g_reply, "error 1"); }
        else if(!strcmp(line, "putc")) { uint32_t n = unhex(arg); msg(put_chunk, g_msg, n); }
        else if(!strcmp(line, "pute")) pute();
        else if(!strcmp(line, "putstat")) snprintf(g_reply, sizeof g_reply, "%s", g_putlast);
        else if(!strcmp(line, "old")) { old = true; snprintf(g_reply, sizeof g_reply, "ok"); }
        else if(!strcmp(line, "room")) { g_room = atol(arg); snprintf(g_reply, sizeof g_reply, "ok"); }
        else if(!strcmp(line, "get")) {
            arg[strcspn(arg, "\n")] = 0;
            hfile *f = find(arg);
            if(f) { for(int i = 0; i < f->size; i++) printf("%02x", f->data[i]); printf("\n"); continue; }
        }
        printf("%s\n", g_reply[0] ? g_reply : "-");
    }
    return 0;
}
