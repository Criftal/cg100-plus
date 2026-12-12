/* BATLOG1: the battery diary (Sayer, 9 Dec: fresh alkalines on 1/3 after a day,
   back to 2/3 after an off and ON; "one tick on one day is still too fast").
   This only measures: the savings come later, from what it shows.

   What is recorded. One entry (16 bytes, batlog.h) every BATLOG_MS (5 min)
   while CG100+ waits for keys, one when CG100+ starts, one just before every
   off (SHIFT AC, Auto Power Off, dead batteries) and one just after ON:
   - the raw battery reading: the OS's own ADC reader, the value its
     UpdateBatteryState compares with the thresholds (lib/battery.c's
     cg_battery_raw: channel 1 read twice, >> 6, averaged), or "USB" while the
     cable link is open (the OS's battery code skips it then too, and an OS call
     with the link open freezes the calculator);
   - the calculator's clock (RTC), so the time switched off is known at ON;
   - since the entry before: seconds the CPU worked and slept (lib's
     cg_slept_ms: the key waits' sleep), seconds the backlight was dimmed;
   - the backlight level, dimmed or not, Power Mode, CG100+'s extras on or
     off, the battery type, the OS's battery state (the icon's bars).
   Nothing is read or recorded while a key is being dealt with: only from the
   key waits' idle steps (keywait.c), as the battery icon's readings (batt.c).

   Where it lives. A RAM ring of BATLOG_N (1024) entries: 16 KiB, about three
   and a half days of CG100+ switched on without a break, or two weeks at five
   hours a day (60 timed entries and a few offs and ONs a day). The oldest go first. It
   is saved in CG100P.VAR (vars.c, record T_BATLOG: 6 + 8 + 16 x count bytes,
   16,398 at most) whenever that file is written anyway: a new entry never
   makes the file count as changed, so the log adds no flash write of its own.
   Two exceptions, where the RAM copy would otherwise be lost: leaving CG100+
   (main.c) and the off for dead batteries (keywait.c) write it if it has
   entries the file has not. An off with nothing else changed does not write:
   the entries stay in RAM (CG100+ keeps running through the OS's off) and go
   with the next write.

   Only on an OS whose battery reading is known (02.20, 02.00: batt.c); with
   CG100+'s extras off it records all the same (Casio's screens show nothing
   of it). The screen: System > Battery Settings > Battery Log (extras on).
   The cable: cg100-remote's "batlog" message sends the packed log
   (lib/remote.c); ~/dev/cg100/bin/batlog saves it as CSV. */
#include "batlog.h"
#include <string.h>
#include <stdlib.h>

static batlog_t ring[BATLOG_N];
static int head, count, unsaved;

void batlog_thresholds(int type, int th[4])
{
    static int const ni[4] = { 465, 447, 429, 402 }, alk[4] = { 475, 429, 383, 347 };
    memcpy(th, type == 2 ? ni : alk, sizeof ni);
}

void batlog_clear(void) { head = count = unsaved = 0; }
int batlog_count(void) { return count; }
batlog_t const *batlog_at(int i) { return i >= 0 && i < count ? &ring[(head + i) % BATLOG_N] : NULL; }

void batlog_push(batlog_t const *e)
{
    if(count < BATLOG_N) ring[(head + count++) % BATLOG_N] = *e;
    else { ring[head] = *e; head = (head + 1) % BATLOG_N; }
    if(unsaved < BATLOG_N) unsaved++;
}

int batlog_unsaved(void) { return unsaved; }
void batlog_saved(void) { unsaved = 0; }

static void w16(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; }
static void w32(uint8_t *p, uint32_t v) { w16(p, v); w16(p + 2, v >> 16); }
static uint32_t r16(uint8_t const *p) { return p[0] | p[1] << 8; }
static uint32_t r32(uint8_t const *p) { return r16(p) | r16(p + 2) << 16; }

/* "CGBL", version 1, entry size, u16 count; then the entries, oldest first:
   u32 t, u16 adc, u16 awake_s, u16 asleep_s, u16 x, u8 kind, light, flags, level
   (little-endian, as every record in the file) */
int batlog_pack(uint8_t *out, int max)
{
    int n = BATLOG_HEAD + count * BATLOG_ENTRY;
    if(!out || n > max) return -1;
    memcpy(out, "CGBL", 4);
    out[4] = 1;
    out[5] = BATLOG_ENTRY;
    w16(out + 6, count);
    for(int i = 0; i < count; i++) {
        batlog_t const *e = batlog_at(i);
        uint8_t *p = out + BATLOG_HEAD + i * BATLOG_ENTRY;
        w32(p, e->t); w16(p + 4, e->adc); w16(p + 6, e->awake_s); w16(p + 8, e->asleep_s); w16(p + 10, e->x);
        p[12] = e->kind; p[13] = e->light; p[14] = e->flags; p[15] = e->level;
    }
    return n;
}

bool batlog_unpack(uint8_t const *d, uint32_t n)
{
    if(!d || n < BATLOG_HEAD || memcmp(d, "CGBL", 4) || d[4] != 1 || d[5] != BATLOG_ENTRY) return false;
    uint32_t c = r16(d + 6);
    if(c > BATLOG_N || n != BATLOG_HEAD + c * BATLOG_ENTRY) return false;
    /* entries already in RAM (none, at start) come after the file's */
    int had = count;
    batlog_t *keep = had ? malloc(had * sizeof *keep) : NULL;
    if(had && !keep) return false;
    for(int i = 0; i < had; i++) keep[i] = *batlog_at(i);
    int u = unsaved;
    head = count = 0;
    for(uint32_t i = 0; i < c; i++) {
        uint8_t const *p = d + BATLOG_HEAD + i * BATLOG_ENTRY;
        batlog_t e = { r32(p), r16(p + 4), r16(p + 6), r16(p + 8), r16(p + 10), p[12], p[13], p[14], p[15] };
        if(e.kind > BL_OFF) e.kind = BL_TIMED;
        batlog_push(&e);
    }
    for(int i = 0; i < had; i++) batlog_push(&keep[i]);
    free(keep);
    unsaved = u;
    return true;
}

static bool read_ok(batlog_t const *e) { return e->adc <= 1023; }

void batlog_summary(batlog_sum_t *s)
{
    memset(s, 0, sizeof *s);
    int prev = -1;              /* the last reading this session */
    double acc = 0;             /* seconds on since it */
    for(int i = 0; i < count; i++) {
        batlog_t const *e = batlog_at(i), *b = i ? batlog_at(i - 1) : NULL;
        bool ok = read_ok(e);
        if(!s->n) s->first_t = e->t;
        s->last_t = e->t;
        s->n++;
        if(e->adc == BL_USB) s->usb++;
        if(ok) {
            if(!s->readings || e->adc < s->lo) s->lo = e->adc;
            if(!s->readings || e->adc > s->hi) s->hi = e->adc;
            s->readings++;
        }
        if(e->kind == BL_START || e->kind == BL_ON) {
            /* switched off: from the off entry to this one (the clock's time) */
            if(e->kind == BL_ON && b && b->kind == BL_OFF && ok && read_ok(b) && e->t >= b->t) {
                s->off_s += e->t - b->t;
                s->off_drop += (int)b->adc - (int)e->adc;
            }
            prev = ok ? e->adc : -1;
            acc = 0;
            continue;
        }
        double t = e->awake_s + e->asleep_s, dim = e->x < t ? e->x : t;
        s->awake_s += e->awake_s;
        s->asleep_s += e->asleep_s;
        s->dim_s += dim;
        if(e->light <= 34) { s->lit_s += t - dim; s->light_sum += (t - dim) * e->light; }
        acc += t;
        if(!ok) continue;
        if(prev >= 0) { s->on_s += acc; s->on_drop += prev - (int)e->adc; }
        prev = e->adc;
        acc = 0;
    }
}

#ifndef BATLOG_CORE_ONLY
//--- the diary ---------------------------------------------------------------------
#include "os.h"
#include "batt.h"
#include "vars.h"
#include "settings.h"
#include "osfont.h"
#include "theme.h"
#include <stdio.h>

static bool started;
static uint32_t last_ms, last_slept, last_dim;

static void add(int kind)
{
    uint32_t now = cg_ms(), slept = os_slept_ms(), dim = os_dim_total_ms();
    batlog_t e = { 0 };
    e.t = os_rtc_s();
    e.kind = kind;
    if(kind == BL_TIMED || kind == BL_OFF) {
        uint32_t dt = now - last_ms, ds = slept - last_slept, dd = dim - last_dim;
        if(ds > dt) ds = dt;
        if(dd > dt) dd = dt;
        uint32_t aw = (dt - ds + 500) / 1000, as = (ds + 500) / 1000, dm = (dd + 500) / 1000;
        e.awake_s = aw > 65535 ? 65535 : aw;
        e.asleep_s = as > 65535 ? 65535 : as;
        e.x = dm > 65535 ? 65535 : dm;
    }
    else if(count) {
        batlog_t const *b = batlog_at(count - 1);
        uint32_t m = e.t >= b->t ? (e.t - b->t + 30) / 60 : 0;
        e.x = m > 65535 ? 65535 : m;
    }
    if(os_usb_on()) e.adc = BL_USB;
    else {
        int v = os_batlog_adc();
        e.adc = v >= 0 && v <= 1023 ? v : BL_NOREAD;
    }
    e.light = os_light();
    int pm = os_extras ? set_v[SI_POWERMODE] % 3 : 1, ty = os_batt_type();
    e.flags = (os_dimmed() ? BLF_DIMMED : 0) | (os_extras ? BLF_EXTRAS : 0) | pm << 2 | (ty >= 0 && ty <= 2 ? ty : 0) << 4;
    /* the OS's state: after ON the OS has just set it back to 3 and it is not read yet */
    e.level = kind == BL_ON ? 0 : batt_level;
    batlog_push(&e);
#ifdef M2_HOST
    void sim_batlog(batlog_t const *e);
    sim_batlog(&e);             /* (SIM_BATLOGLOG) */
#endif
    last_ms = now;
    last_slept = slept;
    last_dim = dim;
}

void batlog_start(void)
{
    if(started || !os_batt_known()) return;
    vars_init();                /* the log saved before comes first */
    started = true;
    add(BL_START);
}

int batlog_next(void)
{
    if(!started) return -1;
    int left = BATLOG_MS - (int)(cg_ms() - last_ms);
    return left > 0 ? left : 0;
}

void batlog_step(void)
{
    if(batlog_next() == 0) add(BL_TIMED);
}

void batlog_off(void) { if(started) add(BL_OFF); }
void batlog_on(void) { if(started) add(BL_ON); }

/* lib/remote.c: "batlog" */
int cg_remote_batlog(uint8_t const **data)
{
    static uint8_t *buf;
    free(buf);
    buf = malloc(BATLOG_MAX);
    *data = buf;
    return buf ? batlog_pack(buf, BATLOG_MAX) : 0;
}

//--- the page ---------------------------------------------------------------------
/* System > Battery Settings > Battery Log. The reading over the whole log, the
   battery type's thresholds drawn in (the icon's 3, 2, 1 bars and Low above
   each line), the first and last entry's dates under it, and four lines of
   what the entries say. BACK goes back. */
#define GX0 34          /* the graph's box (frame coordinates) */
#define GX1 370
#define GY0 50
#define GY1 124
#define BL_BLUE 0x001f
#define BL_GREY 0x8410

static void gpx(int x, int y, uint16_t c) { dpixel(FR_X + x, FR_Y + y, c); }

static void gline(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    while(1) {
        gpx(x0, y0, c);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x0 += sx; }
        if(e2 <= dx) { err += dx; y0 += sy; }
    }
}

static char const *const months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

/* "9 Dec 13:05" from the clock's seconds since 2000 */
static void when(uint32_t t, char *out)
{
    uint32_t days = t / 86400, s = t % 86400;
    int y = 2000;
    while(1) {
        int n = (y % 4 == 0 && (y % 100 || y % 400 == 0)) ? 366 : 365;
        if(days < (uint32_t)n) break;
        days -= n;
        y++;
    }
    static int const ml[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int m = 0;
    while(m < 11) {
        int n = ml[m] + (m == 1 && y % 4 == 0 && (y % 100 || y % 400 == 0));
        if(days < (uint32_t)n) break;
        days -= n;
        m++;
    }
    sprintf(out, "%d %s %02d:%02d", (int)days + 1, months[m], (int)(s / 3600), (int)(s / 60 % 60));
}

/* one decimal, no %.*s or %f width tricks (the calculator's printf) */
static void dec1(double v, char *out)
{
    long t = (long)(v * 10 + (v >= 0 ? 0.5 : -0.5));
    if(t < 0) t = -t;
    sprintf(out, "%ld.%ld", t / 10, t % 10);
}

static void rate(char *line, char const *what, double drop, double s)
{
    char v[24];
    if(s < 3600) { sprintf(line, "Each hour %s: not enough data yet", what); return; }
    double r = drop * 3600 / s;
    dec1(r, v);
    long t = (long)(r * 10 + (r >= 0 ? 0.5 : -0.5));
    if(!t) sprintf(line, "Each hour %s: reading the same", what);
    else sprintf(line, "Each hour %s: reading %s %s", what, t > 0 ? "down" : "up", v);
}

/* a share in percent: whole numbers, one decimal under 10% (the CPU's awake share is small) */
static void pct(double a, double b, char *out)
{
    double p = b > 0 ? 100 * a / b : 0;
    if(p < 9.95) { dec1(p, out); strcat(out, "%"); }
    else sprintf(out, "%d%%", (int)(p + 0.5));
}

static void draw_page(void (*title)(char const *))
{
    title("Battery Log");
    int th[4], ty = os_batt_type();
    batlog_thresholds(ty, th);
    batlog_sum_t s;
    batlog_summary(&s);
    int lo = th[3] - 12, hi = th[0] + 12;
    if(s.readings && s.lo - 6 < lo) lo = s.lo - 6;
    if(s.readings && s.hi + 6 > hi) hi = s.hi + 6;
    #define YV(v) (GY1 - (int)((long)((v) - lo) * (GY1 - GY0) / (hi - lo)))
    int gx1 = at_right(GX1);
    /* the box, then the thresholds: a dotted line, its bars to the left */
    for(int x = GX0; x <= gx1; x++) { gpx(x, GY0, OS_BLACK); gpx(x, GY1, OS_BLACK); }
    for(int y = GY0; y <= GY1; y++) { gpx(GX0, y, OS_BLACK); gpx(gx1, y, OS_BLACK); }
    static char const *const lab[4] = { "3", "2", "1", "Low" };
    for(int i = 0; i < 4; i++) {
        int y = YV(th[i]);
        for(int x = GX0 + 2; x < gx1; x += 3) gpx(x, y, BL_GREY);
        os_text(FR_X + GX0 - 4 - os_text_width(OSF_SMALL, lab[i]), FR_Y + y - 11, OSF_SMALL, OS_BLACK, lab[i]);
    }
    char line[64], a[24], b[24];
    if(!os_batt_known()) {
        os_text(FR_X + GX0 + 8, FR_Y + GY0 + 6, OSF_MENU, OS_BLACK, "No readings: this OS's");
        os_text(FR_X + GX0 + 8, FR_Y + GY0 + 26, OSF_MENU, OS_BLACK, "battery reading is not known");
        return;
    }
    if(!s.readings) {
        os_text(FR_X + GX0 + 8, FR_Y + GY0 + 6, OSF_MENU, OS_BLACK, "No readings yet: one is taken");
        os_text(FR_X + GX0 + 8, FR_Y + GY0 + 26, OSF_MENU, OS_BLACK, "every 5 minutes while on");
    }
    else {
        uint32_t span = s.last_t > s.first_t ? s.last_t - s.first_t : 1;
        int px = -1, py = 0;
        for(int i = 0; i < count; i++) {
            batlog_t const *e = batlog_at(i);
            if(e->kind == BL_START || e->kind == BL_ON) px = -1;      /* no line across an off */
            if(!read_ok(e)) continue;
            uint32_t dt = e->t >= s.first_t ? e->t - s.first_t : 0;
            int x = GX0 + 2 + (int)((uint64_t)(dt > span ? span : dt) * (gx1 - GX0 - 4) / span);
            int y = YV(e->adc);
            if(y < GY0 + 1) y = GY0 + 1;
            if(y > GY1 - 1) y = GY1 - 1;
            if(px >= 0) gline(px, py, x, y, BL_BLUE);
            gpx(x, y, BL_BLUE); gpx(x + 1, y, BL_BLUE); gpx(x, y + 1, BL_BLUE); gpx(x + 1, y + 1, BL_BLUE);
            px = x; py = y;
        }
        when(s.first_t, a);
        when(s.last_t, b);
        os_text(FR_X + GX0, FR_Y + GY1 + 2, OSF_SMALL, OS_BLACK, a);
        os_text(FR_X + gx1 - os_text_width(OSF_SMALL, b), FR_Y + GY1 + 2, OSF_SMALL, OS_BLACK, b);
    }
    int y = at_bottom(140);
    rate(line, "on", s.on_drop, s.on_s);
    os_text(FR_X + 6, FR_Y + y, OSF_MENU, OS_BLACK, line);
    rate(line, "off", s.off_drop, s.off_s);
    os_text(FR_X + 6, FR_Y + y + 18, OSF_MENU, OS_BLACK, line);
    double on = s.awake_s + s.asleep_s;
    if(on > 0) { pct(s.awake_s, on, a); sprintf(line, "CPU awake %s of the time on", a); }
    else strcpy(line, "CPU awake: no data yet");
    os_text(FR_X + 6, FR_Y + y + 36, OSF_MENU, OS_BLACK, line);
    if(s.lit_s > 0) {
        pct(s.light_sum / 34, s.lit_s, a);
        pct(s.dim_s, on, b);
        sprintf(line, "Backlight %s, dimmed %s of the time", a, b);
    }
    else strcpy(line, "Backlight: no data yet");
    os_text(FR_X + 6, FR_Y + y + 54, OSF_MENU, OS_BLACK, line);
    #undef YV
}

bool batlog_page(void (*title)(char const *))
{
    while(1) {
        draw_page(title);
        dupdate();
        int k = key_wait();
        if(k == K_HOME) return true;
        if(k == K_BACK || k == K_LEFT || k == K_AC) return false;
    }
}

#ifndef M2_HOST
//--- the calculator's ---
#include "battery.h"
#include "backlight.h"
#include <gint/rtc.h>
#include <gint/usb.h>

int os_batlog_adc(void) { return cg_battery_raw(); }
bool os_usb_on(void) { return usb_is_open(); }
uint32_t os_slept_ms(void) { return cg_slept_ms(); }
int os_light(void)
{
    int l = backlight_get();
    return l >= 0 && l <= 34 ? l : 255;
}

uint32_t os_rtc_s(void)
{
    rtc_time_t t;
    rtc_get_time(&t);
    int y = t.year, m = t.month + 1, d = t.month_day;
    if(y < 2000 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    /* days since 1 Jan 2000 (March-based year: leap days at its end) */
    int yy = m <= 2 ? y - 1 : y, mm = m <= 2 ? m + 9 : m - 3;
    long days = 365L * yy + yy / 4 - yy / 100 + yy / 400 + (153 * mm + 2) / 5 + d - 1;
    long base = 365L * 1999 + 1999 / 4 - 1999 / 100 + 1999 / 400 + (153 * 10 + 2) / 5;   /* 1 Jan 2000 */
    return (uint32_t)(days - base) * 86400u + t.hours * 3600u + t.minutes * 60u + t.seconds;
}
#endif
#endif
