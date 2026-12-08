#!/usr/bin/env python3
"""BOOT1: CG100+'s boot screen (src/boot.c) and "Start in CG100+".

  render  the renderer alone (boot1check.c, on the host): drawn by changes =
          drawn whole, it stands still before the fade, the fade lands exactly
  when    it plays when the calculator is switched on after an off from CG100+
          (SHIFT AC, Auto Power Off) and when the loader started CG100+ at
          power-on (its info tag 0x20); never on a normal start, never with
          CG100+'s extras off (Casio's own screens: Casio has no boot screen)
  keys    a key pressed during it ends it and is not lost: the screen after
          gets it; after it, the screen is the one that was there
  look    frames from the simulator: black at the start, the red C and the
          white wordmark with a red + at rest, the brand's colours in every
          theme, the fade going into the screen that comes back
  setting System > Power Properties > Start in CG100+: Off for a fresh
          CG100+, hidden with the extras off, kept in CG100P.CFG; On writes the
          loader's start flag CUSTART.BIN ("CUSTART1" + "CGOS.g3a"), Off deletes it
  lib     cg_power_on_start() reads the loader's info list safely
"""
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)))


def sim(keys, app='os', extra=None, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_FULL', 'SIM_PANEL', 'SIM_POWERON',
              'SIM_BOOTSHOT', 'SIM_BOOTLOG', 'SIM_COST', 'SIM_HASHLOG'):
        env.pop(k, None)
    env['SIM_BOOTLOG'] = '1'
    if vanilla:
        env['SIM_VANILLA'] = '1'
    if extra:
        env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return r.stdout, r.stderr.decode('latin-1')


def pixels(ppm):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    w, h = int(m.group(1)), int(m.group(2))
    d = ppm[m.end():]
    return w, h, d


def at(ppm, x, y):
    w, h, d = pixels(ppm)
    i = (y * w + x) * 3
    return d[i], d[i + 1], d[i + 2]


def shot(t, keys='1 SHIFT AC ON', extra=None):
    e = {'SIM_BOOTSHOT': str(t), 'SIM_PANEL': '1'}
    if extra:
        e.update(extra)
    return sim(keys, extra=e)[0]


# render -------------------------------------------------------------------------------------
exe = os.path.join(tempfile.gettempdir(), 'boot1check-%d' % os.getpid())
r = subprocess.run(['cc', '-O2', '-DBOOT_NO_PLAY', '-o', exe, os.path.join(HERE, 'boot1check.c')],
                   capture_output=True, text=True)
case('render: boot1check.c builds', r.returncode == 0, r.stderr[-400:])
if r.returncode == 0:
    out = subprocess.run([exe], capture_output=True, text=True, timeout=300).stdout
    os.remove(exe)
    lines = [l for l in out.splitlines() if l.strip()]
    case('render: four checks ran', len(lines) == 4, out)
    for l in lines:
        case('render: ' + l[l.index(' ') + 1:], l.startswith('ok '), l)

# when ---------------------------------------------------------------------------------------
_, err = sim('1 SHIFT AC ON')
case('when: SHIFT AC, then ON: it plays', 'BOOT played' in err, err[-300:])
_, err = sim('1 PAUSE=700000 ON', extra={'SIM_OFF_S': '600'})
case('when: Auto Power Off, then ON: it plays', 'POWER OFF' not in err or 'BOOT played' in err, err[-300:])
_, err = sim('1 SHIFT AC ON', app='calc')
case('when: off and on inside an app started alone (SIM_APP=calc) plays too', 'BOOT played' in err, err[-300:])
_, err = sim('1')
case('when: a normal start (from the Add-ins menu): none', 'BOOT' not in err, err[-300:])
_, err = sim('1 SHIFT AC', extra={})
case('when: off, not yet on: none', 'BOOT' not in err, err[-300:])
_, err = sim('PAUSE=100', extra={'SIM_POWERON': '1'})
case('when: started by the loader at power-on: it plays', 'BOOT played' in err, err[-300:])
_, err = sim('1', extra={'SIM_POWERON': '2'})
case('when: any other value of the tag: none', 'BOOT' not in err, err[-300:])
_, err = sim('1 SHIFT AC ON', vanilla=True)
case('when: CG100+\'s extras off (Casio\'s screens only): none after ON', 'BOOT' not in err, err[-300:])
_, err = sim('1', extra={'SIM_POWERON': '1'}, vanilla=True)
case('when: ... nor at power-on', 'BOOT' not in err, err[-300:])
_, err = sim('1 SHIFT AC ON PAUSE=100 SHIFT AC ON')
case('when: every time it is switched on', err.count('BOOT played') == 2, err[-300:])

# keys ---------------------------------------------------------------------------------------
_, err = sim('1 SHIFT AC ON 2')
case('keys: a key during it ends it', 'BOOT skipped at 0 ms' in err, err[-300:])
a, _ = sim('1 SHIFT AC ON 2 PLUS 3 EXE')
b, _ = sim('1 2 PLUS 3 EXE')
case('keys: ... and is not lost (1, off, on, 2+3 EXE is 12+3 EXE)', a == b and a)
a, _ = sim('1 SHIFT AC ON')
b, _ = sim('1')
case('keys: after it, the same screen as before the off', a == b and a)
a, _ = sim('TAN DOWN SHIFT AC ON')
b, _ = sim('TAN DOWN')
case('keys: ... in System too (the selection kept)', a == b and a)
a, _ = sim('1 SHIFT AC ON PAUSE=5000 2')
b, _ = sim('1 2')
case('keys: a pause after ON lets it play out; keys work after', a == b and a)
for th in ('1', '2'):
    a, _ = sim('1 SHIFT AC ON', extra={'SIM_THEME': th})
    b, _ = sim('1', extra={'SIM_THEME': th})
    case('keys: theme %s: the same screen comes back' % th, a == b and a)

# look ---------------------------------------------------------------------------------------
s0 = shot(0)
w, h, d = pixels(s0)
case('look: the whole panel (396 x 224)', (w, h) == (396, 224), (w, h))
lit0 = sum(1 for i in range(0, len(d), 3) if d[i] + d[i + 1] + d[i + 2] > 60)
case('look: at 0 ms all but black (the C edge-on, small)', lit0 < 2500, lit0)
s = shot(1200)
_, _, d = pixels(s)
case('look: at rest the C is red (#ff1a08 lit) in the middle of its left bar', at(s, 62, 112)[0] > 200 and at(s, 62, 112)[1] < 90, at(s, 62, 112))
white = [(x, y) for y in range(95, 130) for x in range(162, 330) if min(at(s, x, y)) > 230]
case('look: the wordmark is white', len(white) > 400, len(white))
plus = [(x, y) for y in range(95, 130) for x in range(332, 360) if at(s, x, y)[0] > 200 and at(s, x, y)[1] < 80]
case('look: the + is red', len(plus) > 40, len(plus))
corner = [at(s, x, y) for x, y in ((2, 2), (393, 2), (2, 221), (393, 221))]
case('look: the corners are black', all(c == (0, 0, 0) for c in corner), corner)
glow = at(s, 150, 112)
case('look: a red glow next to the C, faint', 6 < glow[0] < 120 and glow[1] < glow[0], glow)
for th in ('1', '2', '3'):
    t = shot(1200, extra={'SIM_THEME': th})
    case('look: theme %s: the brand\'s colours (the same picture)' % th, t == s)
m = shot(800)
case('look: at 800 ms it is moving (not the rest picture)', m != s)
end = shot(1504)
ref = sim('1 SHIFT', extra={'SIM_PANEL': '1'})[0]
case('look: the fade ends on the screen that comes back (as it was left: SHIFT on; the app takes it off next)', end == ref)
mid = shot(1424)
mr = at(mid, 30, 60)
rr = at(ref, 30, 60)
case('look: mid-fade, between the two', mid != end and mid != s, (mr, rr))
p = shot(1200, keys='PAUSE=100', extra={'SIM_POWERON': '1'})
case('look: at power-on, the same boot screen', p == s)
pe = shot(1504, keys='PAUSE=100', extra={'SIM_POWERON': '1'})
_, _, d = pixels(pe)
case('look: at power-on it fades to black (HOME is drawn after it)', max(d) == 0)

# setting ------------------------------------------------------------------------------------
P = 'DOWN DOWN DOWN DOWN DOWN OK'
_, log = sim(P + ' DOWN DOWN', app='sys', extra={'SIM_TEXTLOG': '1'})
case('setting: Power Properties has Start in CG100+ ...', 'Start in CG100+:' in log, log[-500:])
case('setting: ... Off for a fresh CG100+', re.search(r'TEXT \d+ \d+ Off\n', log) is not None, log[-300:])
_, log = sim(P + ' DOWN DOWN', app='sys', extra={'SIM_TEXTLOG': '1'}, vanilla=True)
case('setting: hidden with the extras off (Casio\'s two rows only)', 'Start in CG100+' not in log and 'Backlight:' in log)
a, _ = sim(P + ' DOWN DOWN', app='sys', vanilla=True)
b, _ = sim(P + ' DOWN', app='sys', vanilla=True)
case('setting: ... and DOWN wraps on two rows there', a != b)
with tempfile.TemporaryDirectory() as dd:
    st = {'SIM_STORE': dd}
    sim(P + ' DOWN DOWN OK', app='sys', extra=st)
    case('setting: opening the popup writes nothing', not os.path.exists(os.path.join(dd, 'CUSTART.BIN')))
    sim(P + ' DOWN DOWN OK 2', app='sys', extra=st)
    f = os.path.join(dd, 'CUSTART.BIN')
    data = open(f, 'rb').read() if os.path.exists(f) else b''
    case('setting: On writes the start flag CUSTART.BIN', data == b'CUSTART1CGOS.g3a' + bytes(16), data)
    _, log = sim(P + ' DOWN DOWN', app='sys', extra=dict(st, SIM_TEXTLOG='1'))
    case('setting: kept after a restart (shows On)', re.search(r'TEXT \d+ \d+ On\n', log) is not None, log[-300:])
    sim(P + ' DOWN DOWN OK 1', app='sys', extra=st)
    case('setting: Off deletes the flag', not os.path.exists(f))
    _, log = sim(P + ' DOWN DOWN', app='sys', extra=dict(st, SIM_TEXTLOG='1'))
    case('setting: ... and shows Off again', re.search(r'TEXT \d+ \d+ Off\n', log) is not None, log[-300:])
    sim(P + ' DOWN DOWN OK DOWN OK', app='sys', extra=st)
    case('setting: DOWN OK in the popup is On too', os.path.exists(f))
    sim(P + ' DOWN DOWN OK BACK', app='sys', extra=st)
    case('setting: BACK in the popup changes nothing', os.path.exists(f))
a, _ = sim('TAN ' + P + ' DOWN DOWN', app='os')
b, _ = sim(P + ' DOWN DOWN', app='sys')
case('setting: the novice\'s route from HOME: TAN (System), 5 DOWN, OK, then 2 DOWN', a == b and a)

# lib ----------------------------------------------------------------------------------------
src = open(os.path.join(HERE, '..', '..', 'lib', 'sys.c')).read()
m = re.search(r'bool cg_power_on_start\(void\)\n\{.*?\n\}\n', src, re.S)
case('lib: cg_power_on_start is in lib/sys.c', m is not None)
if m:
    fn = m.group(0).replace('a < 0x8C000000u || a > 0x8CFFFF80u', '!ram_ok(a)')
    harness = r'''#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
static uint32_t ram[64];
static bool ram_ok(uintptr_t a) { return a >= (uintptr_t)ram && a <= (uintptr_t)(ram + 32); }
uint32_t *gint_load_info;
''' + fn + r'''
int main(void) {
    static uint32_t const cases[][12] = {
        {1, 1, 0x10, 5, 0x11, 6, 0x20, 1, 0, 0},     /* the tag, 1: yes */
        {1, 1, 0x10, 5, 0x11, 6, 0, 0},               /* no tag */
        {1, 1, 0x20, 0, 0, 0},                        /* 0 */
        {1, 1, 0x20, 2, 0, 0},                        /* another value */
        {0, 0, 0x20, 1},                              /* after the end */
    };
    for(int i = 0; i < 5; i++) {
        for(int k = 0; k < 64; k++) ram[k] = 0;
        for(int k = 0; k < 12; k++) ram[k] = cases[i][k];
        gint_load_info = ram;
        printf("%d", cg_power_on_start());
    }
    for(int k = 0; k < 64; k++) ram[k] = 7;          /* no end within 16 pairs */
    gint_load_info = ram;
    printf("%d", cg_power_on_start());
    gint_load_info = 0;
    printf("%d", cg_power_on_start());
    gint_load_info = (uint32_t *)((char *)ram + 2);  /* not aligned */
    printf("%d", cg_power_on_start());
    uint32_t far[2] = {0x20, 1};                     /* not in RAM */
    gint_load_info = far;
    printf("%d\n", cg_power_on_start());
    return 0;
}
'''
    with tempfile.TemporaryDirectory() as dd:
        c = os.path.join(dd, 'h.c')
        open(c, 'w').write(harness)
        r = subprocess.run(['cc', '-O1', '-o', os.path.join(dd, 'h'), c], capture_output=True, text=True)
        got = subprocess.run([os.path.join(dd, 'h')], capture_output=True, text=True).stdout.strip() if r.returncode == 0 else r.stderr
    case('lib: yes only for tag 0x20 = 1 before the end; no list, odd values, no end, unaligned, not RAM: no',
         got == '100000000', got)

main = open(os.path.join(HERE, '..', 'src', 'main.c')).read()
case('src: main.c plays it only when the loader says power-on',
     re.search(r'if\(cg_power_on_start\(\)\) os_boot\(NULL\);', main) is not None)
kw = open(os.path.join(HERE, '..', 'src', 'keywait.c')).read()
case('src: keywait.c plays it after the OS\'s power-off, into the kept screen',
     re.search(r'os_hw_off\(\);.*?os_boot\(keep\);', kw, re.S) is not None)
case('src: the key that ended it is the next key both key waits return',
     kw.count('if(boot_key >= 0) { int b = boot_key; boot_key = -1; return wait_done(b); }') == 2)
# BOOT2: os_boot_screen() is the extras and System > Power Properties > Boot Screen (boot2test)
case('src: nothing when the extras are off', 'if(!os_boot_screen()) return;' in kw
     and 'bool os_boot_screen(void) { return os_extras && set_v[SI_BOOTSCREEN] == 1; }' in kw)

print('boot1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
