#!/usr/bin/env python3
"""BOOT1/BOOT3: CG100+'s screens at ON, "Start in CG100+", the mark at rest.

BOOT3 (Sayer, 9 Dec: "we need to remove our power on screen and only have a
power off one") took the boot screen out. Its cases now check the new route:
ON goes straight to CG100+'s screen; a power-on start shows black until
HOME's first frame; the mark at rest is kept as the power-off's still
(boot2test has the power-off itself).

  render  the mark at rest alone (boot1check.c, on the host): boot2's picture
          exactly, every pixel drawn, its boxes hold all of the mark
  when    no boot screen anywhere: after SHIFT AC or Auto Power Off, ON shows
          the screen as it was, the moment PowerOff returns; started by the
          loader at power-on ("Start in CG100+"): black at once, then HOME;
          with CG100+'s extras off, Casio's own screens only
  keys    the first key after ON acts at once and is not lost; the screen
          after ON is the one that was there (themes too)
  look    the mark at rest in the simulator (the power-off's first frame): the
          red C, the white wordmark, the red +, the glow, the brand's colours
          in every theme; the frames at ON: the OS's own wake, its black
          screen, then CG100+'s screen, nothing else
  setting System > Power Properties > Start in CG100+: Off for a fresh
          CG100+, hidden with the extras off, kept in CG100P.CFG; On writes the
          loader's start flag CUSTART.BIN ("CUSTART1" + "CGOS.g3a"), Off deletes it
  lib     cg_power_on_start() reads the loader's info list safely
  src     the boot screen's code is gone; what ON and a power-on start do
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
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)[:400]))


def sim(keys, app='os', extra=None, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_FULL', 'SIM_PANEL', 'SIM_POWERON',
              'SIM_BOOTLOG', 'SIM_COST', 'SIM_HASHLOG', 'SIM_FRAMELOG', 'SIM_FRAMEDIR', 'SIM_PANELCOST',
              'SIM_CLOCKLOG', 'SIM_PAUSELOG', 'SIM_BATT'):
        env.pop(k, None)
    env['SIM_BOOTLOG'] = '1'
    env['SIM_FRAMELOG'] = '1'
    if vanilla:
        env['SIM_VANILLA'] = '1'
    if extra:
        env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return r.stdout, r.stderr.decode('latin-1')


def frames(err):
    """[(n, what, black, white, other)]"""
    return [(int(m[0]), m[1], int(m[2]), int(m[3]), int(m[4]))
            for m in re.findall(r'^FRAME (\d+) (\S+) black (\d+) white (\d+) other (\d+)$', err, re.M)]


def framedir(keys, extra=None, vanilla=False, app='os'):
    """the run's frames as {n: (what, ppm bytes)}, its stdout and stderr"""
    with tempfile.TemporaryDirectory() as d:
        e = dict(extra or {}, SIM_FRAMEDIR=d)
        out, err = sim(keys, app, e, vanilla)
        fr = {}
        for f in sorted(os.listdir(d)):
            n, what = f[:-4].split('-', 1)
            fr[int(n)] = (what, open(os.path.join(d, f), 'rb').read())
    return fr, out, err


def pixels(ppm):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    w, h = int(m.group(1)), int(m.group(2))
    d = ppm[m.end():]
    return w, h, d


def at(ppm, x, y):
    w, h, d = pixels(ppm)
    i = (y * w + x) * 3
    return d[i], d[i + 1], d[i + 2]


def after_off(err):
    """the frames' names from the OS's off on"""
    names = [f[1] for f in frames(err)]
    return names[names.index('os-off') + 1:] if 'os-off' in names else None


# render -------------------------------------------------------------------------------------
exe = os.path.join(tempfile.gettempdir(), 'boot1check-%d' % os.getpid())
r = subprocess.run(['cc', '-O2', '-Wall', '-DBOOT_NO_PLAY', '-o', exe, os.path.join(HERE, 'boot1check.c')],
                   capture_output=True, text=True)
case('render: boot1check.c builds', r.returncode == 0, r.stderr[-400:])
if r.returncode == 0:
    out = subprocess.run([exe], capture_output=True, text=True, timeout=300).stdout
    os.remove(exe)
    lines = [l for l in out.splitlines() if l.strip()]
    case('render: five checks ran', len(lines) == 5, out)
    for l in lines:
        case('render: ' + l[l.index(' ') + 1:], l.startswith('ok '), l)

# when ---------------------------------------------------------------------------------------
WAKE = ['os-wake', 'os-putdisp', 'cg-wake']
_, err = sim('1 SHIFT AC ON')
case('when: SHIFT AC, then ON: no boot screen: the OS\'s wake, its black screen, then CG100+\'s screen',
     'BOOT' not in err and after_off(err) == WAKE, after_off(err))
shifted, _ = sim('1 SHIFT', extra={'SIM_PANEL': '1'})
fr, _, err = framedir('1 SHIFT AC ON', {'SIM_PANEL': '1'})
cw = [b for n, (w, b) in fr.items() if w == 'cg-wake']
case('when: ... and that screen is the one left (SHIFT\'s indicator still on), the moment PowerOff returns',
     cw and cw[0] == shifted)
_, err = sim('1 PAUSE=600000 PAUSE=1000 ON', extra={'SIM_PAUSELOG': '1'})
case('when: Auto Power Off, then ON: no boot screen either', 'POWER OFF' in err and 'BOOT' not in err
     and after_off(err) == WAKE, after_off(err))
_, err = sim('1 SHIFT AC ON', app='calc')
case('when: off and on inside an app started alone (SIM_APP=calc): the same', 'BOOT' not in err
     and after_off(err) == WAKE, after_off(err))
_, err = sim('1')
case('when: a normal start (from the Add-ins menu): nothing first (no black frame, no boot)',
     'BOOT' not in err and not any(f[1] == 'cg-start' for f in frames(err)), [f[1] for f in frames(err)][:3])
_, err = sim('1 SHIFT AC')
case('when: off, not yet on: nothing after the off', 'BOOT' not in err and after_off(err) == [], after_off(err))
_, err = sim('PAUSE=100', extra={'SIM_POWERON': '1'})
fl = frames(err)
case('when: started by the loader at power-on: first of all a black frame (cg-start), every pixel',
     fl and fl[0][1] == 'cg-start' and fl[0][2] == 396 * 224, fl[:2])
a, _ = sim('PAUSE=100', extra={'SIM_POWERON': '1'})
b, _ = sim('PAUSE=100')
case('when: ... then HOME, as at a normal start (no boot screen in between)', a == b and a and 'BOOT' not in err)
_, err = sim('1', extra={'SIM_POWERON': '2'})
case('when: any other value of the tag: no black frame', not any(f[1] == 'cg-start' for f in frames(err)))
_, err = sim('1 SHIFT AC ON', vanilla=True)
case('when: CG100+\'s extras off (Casio\'s screens only): the OS\'s off and wake only',
     'BOOT' not in err and [f[1] for f in frames(err)] == ['os-message', 'os-off', 'os-wake'], [f[1] for f in frames(err)])
_, err = sim('1', extra={'SIM_POWERON': '1'}, vanilla=True)
case('when: ... nor anything at power-on', 'BOOT' not in err and not frames(err), [f[1] for f in frames(err)])
_, err = sim('1 SHIFT AC ON PAUSE=100 SHIFT AC ON')
names = [f[1] for f in frames(err)]
case('when: every time it is switched on: the screen straight away', 'BOOT' not in err and names.count('cg-wake') == 2
     and names.count('os-off') == 2, names.count('cg-wake'))

# keys ---------------------------------------------------------------------------------------
a, err = sim('1 SHIFT AC ON 2')
b, _ = sim('1 2')
case('keys: a key straight after ON acts (nothing to end first: 1, off, on, 2 is 12)', 'BOOT' not in err and a == b and a)
a, _ = sim('1 SHIFT AC ON 2 PLUS 3 EXE')
b, _ = sim('1 2 PLUS 3 EXE')
case('keys: ... and is not lost (1, off, on, 2+3 EXE is 12+3 EXE)', a == b and a)
a, _ = sim('1 SHIFT AC ON')
b, _ = sim('1')
case('keys: after ON, the same screen as before the off', a == b and a)
a, _ = sim('TAN DOWN SHIFT AC ON')
b, _ = sim('TAN DOWN')
case('keys: ... in System too (the selection kept)', a == b and a)
a, _ = sim('1 SHIFT AC ON PAUSE=5000 2')
b, _ = sim('1 2')
case('keys: a pause after ON; keys work after', a == b and a)
for th in ('1', '2', '3'):
    a, _ = sim('1 SHIFT AC ON', extra={'SIM_THEME': th})
    b, _ = sim('1', extra={'SIM_THEME': th})
    case('keys: theme %s: the same screen comes back' % th, a == b and a)

# look ---------------------------------------------------------------------------------------
fr, _, err = framedir('1 SHIFT AC')
s = fr.get(0, ('', None))[1]
case('look: the mark at rest is the power-off\'s first frame (off-still)', fr.get(0, ('',))[0] == 'off-still' and s)
w, h, d = pixels(s)
case('look: the whole panel (396 x 224)', (w, h) == (396, 224), (w, h))
case('look: the C is red (#ff1a08 lit) in the middle of its left bar', at(s, 62, 112)[0] > 200 and at(s, 62, 112)[1] < 90, at(s, 62, 112))
white = [(x, y) for y in range(95, 130) for x in range(162, 330) if min(at(s, x, y)) > 230]
case('look: the wordmark is white', len(white) > 400, len(white))
plus = [(x, y) for y in range(95, 130) for x in range(332, 360) if at(s, x, y)[0] > 200 and at(s, x, y)[1] < 80]
case('look: the + is red', len(plus) > 40, len(plus))
corner = [at(s, x, y) for x, y in ((2, 2), (393, 2), (2, 221), (393, 221))]
case('look: the corners are black', all(c == (0, 0, 0) for c in corner), corner)
glow = at(s, 150, 112)
case('look: a red glow next to the C, faint', 6 < glow[0] < 120 and glow[1] < glow[0], glow)
for th in ('1', '2', '3'):
    ft, _, _ = framedir('1 SHIFT AC', {'SIM_THEME': th})
    case('look: theme %s: the brand\'s colours (the same picture)' % th, ft.get(0, ('', b''))[1] == s)
case('look: it cuts to it: the frame after is the same picture (held, no fade)', fr.get(1, ('', b''))[1] == s)
fr, _, err = framedir('1 SHIFT AC ON')
names = [w for n, (w, b) in sorted(fr.items())]
case('look: no frame of a boot screen anywhere', not any(n.startswith('boot') for n in names), names[-6:])
i = names.index('os-off') if 'os-off' in names else -1
wk = fr[i + 1][1] if i >= 0 else None
case('look: at ON the OS\'s own wake (white over its area, modelled), then its screen, black',
     i >= 0 and names[i + 1:i + 3] == ['os-wake', 'os-putdisp'] and max(pixels(fr[i + 2][1])[2]) == 0, names[i:i + 4])
case('look: then CG100+\'s screen, the last frame', names[-1] == 'cg-wake', names[-1:])
themed, _ = sim('1 SHIFT', extra={'SIM_PANEL': '1', 'SIM_THEME': '1'})
ft, _, _ = framedir('1 SHIFT AC ON', {'SIM_THEME': '1', 'SIM_PANEL': '1'})
cw = [b for n, (w, b) in ft.items() if w == 'cg-wake']
case('look: in a theme (Dark) the screen at ON is as the theme shows it (not a Light frame first)', cw and cw[0] == themed)
fp, _, _ = framedir('PAUSE=100', {'SIM_POWERON': '1', 'SIM_THEME': '1'})
case('look: at power-on in a theme: black first too (black is black in every theme)',
     fp.get(0, ('', b''))[0] == 'cg-start' and max(pixels(fp[0][1])[2]) == 0)
fp, _, _ = framedir('PAUSE=100', {'SIM_POWERON': '1'})
case('look: at power-on nothing of the mark (no red C)', not any(at(b, 62, 112)[0] > 200 for w, b in fp.values()),
     [w for w, b in fp.values()])

# setting ------------------------------------------------------------------------------------
# SET2: Start in CG100+ is in System > CG100+ now (the System Manager's last row, UP from the top), a
# switch as Casio's toggles (OK flips it); it was Power Properties' third row with an Off/On popup
P = 'UP OK'
S = P + ' DOWN DOWN DOWN DOWN DOWN'     # Level, Theme, Full Screen, Boot Screen, Power Mode, Start in CG100+
PP = 'DOWN DOWN DOWN DOWN DOWN OK'      # Power Properties
_, log = sim(S, app='sys', extra={'SIM_TEXTLOG': '1'})
case('setting: System > CG100+ has Start in CG100+ ...', re.search(r'TEXT \d+ \d+ Start in CG100\+\n', log) is not None, log[-500:])
_, log = sim(PP + ' DOWN DOWN', app='sys', extra={'SIM_TEXTLOG': '1'}, vanilla=True)
case('setting: Power Properties is Casio\'s two rows (no Start in CG100+ there)', 'Start in CG100+' not in log and 'Backlight:' in log)
_, log = sim(P, app='sys', extra={'SIM_TEXTLOG': '1'}, vanilla=True)
case('setting: hidden with the extras off (no CG100+ row: UP is User Name)', 'CG100+' not in log and 'User Name' in log, log[-300:])
a, _ = sim(PP + ' DOWN DOWN', app='sys', vanilla=True)
b, _ = sim(PP + ' DOWN', app='sys', vanilla=True)
case('setting: ... and DOWN wraps on two rows there', a != b)
with tempfile.TemporaryDirectory() as dd:
    st = {'SIM_STORE': dd}
    off_px, _ = sim(S, app='sys', extra=st)
    f = os.path.join(dd, 'CUSTART.BIN')
    case('setting: ... Off for a fresh CG100+ (lit, nothing written)', not os.path.exists(f) and not os.path.exists(os.path.join(dd, 'CG100P.CFG')))
    sim(S + ' OK', app='sys', extra=st)
    data = open(f, 'rb').read() if os.path.exists(f) else b''
    case('setting: On (OK) writes the start flag CUSTART.BIN', data == b'CUSTART1CGOS.g3a' + bytes(16), data)
    on_px, _ = sim(S, app='sys', extra=st)
    case('setting: kept after a restart (shows On: the switch is not the fresh one)', on_px and off_px and on_px != off_px)
    sim(S + ' OK', app='sys', extra=st)
    case('setting: Off (OK again) deletes the flag', not os.path.exists(f))
    again, _ = sim(S, app='sys', extra=st)
    case('setting: ... and shows Off again', again == off_px)
    sim(S + ' EXE', app='sys', extra=st)
    case('setting: EXE flips it as OK does (On)', os.path.exists(f))
    sim(S + ' RIGHT BACK', app='sys', extra=st)
    case('setting: RIGHT does not flip a switch, BACK leaves it: still On', os.path.exists(f))
a, _ = sim('TAN ' + S, app='os')
b, _ = sim(S, app='sys')
case('setting: the novice\'s route from HOME: TAN (System), UP, OK, then 5 DOWN', a == b and a)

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

src = os.path.join(HERE, '..', 'src')
main = open(os.path.join(src, 'main.c')).read()
kw = open(os.path.join(src, 'keywait.c')).read()
boot = open(os.path.join(src, 'boot.c')).read() + open(os.path.join(src, 'boot.h')).read()
allsrc = ''.join(open(os.path.join(src, f)).read() for f in os.listdir(src) if f.endswith(('.c', '.h')))
case('src: main.c puts black up at a power-on start right after the settings are read, and plays nothing',
     re.search(r'calc_load_settings\(\);\s*os_power_on_black\(\);', main) is not None and 'os_boot' not in main)
case('src: black only with the extras and the loader\'s power-on tag',
     'if(os_extras && cg_power_on_start()) show_black("cg-start");' in kw)
case('src: nothing plays after the OS\'s off: the screen is put back as PowerOff returns',
     'os_boot' not in kw and 'os_hw_wake = os_extras ? os_wake_screen : NULL;' in kw)
case('src: the key that stopped Auto Power Off\'s picture is the next key both key waits return',
     kw.count('if(boot_key >= 0) { int b = boot_key; boot_key = -1; return wait_done(b); }') == 2)
case('src: the boot screen\'s code is gone (boot_frame, boot_play, boot_reset, BOOT_MS, os_boot, SIM_BOOTSHOT)',
     not any(re.search(r'\b%s\b' % n, allsrc) for n in ('boot_frame', 'boot_play', 'boot_reset', 'BOOT_MS', 'os_boot', 'os_boot_screen'))
     and 'SIM_BOOTSHOT' not in open(os.path.join(HERE, '..', 'sim', 'sim.c')).read())

print('boot1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
