#!/usr/bin/env python3
"""bat1test: battery (Sayer, 5 Dec: "the battery is going down fast"). REPORT-bat1.md.

  1. lib/keys.c on the host (bat1keys.c: a clock that moves one tick per cg_idle()): a key wait
     sleeps one clock tick between key scans, so 10 s with no key is 625 wake-ups at CG100+'s
     16 ms tick (it was 1250 sleeps of 8 ms on top of a 250 Hz clock and gint's 128 Hz key timer);
     a 16 ms tap is still seen; the cursor keys still repeat after KEY_REPEAT_FIRST_MS.
  2. Idle screens do no work: 10 s with no key (PAUSE=10000) on every main screen and popup wakes
     the app 0 times, except Calculate's input line, whose cursor blinks at 2 a second: there the
     first blink draws the screen once and every later one sends only the cursor's box
     (cg_update_rect), never a whole frame.
  3. The blink without a redraw gives the same pictures as the redraw (cursor on and off), on
     plain, tall (fraction), scrolled and history screens.
  4. The idle steps at the OS's times: dim after the Backlight time (30 s, 1 min, 3 min; none
     with 0), a key brings it back and still acts, the idle time restarts at each key, Auto Power
     Off at 10 or 60 min turns off as SHIFT+AC does (dark, keys ignored, ON brings the screen
     back), the pause save after 5 s.
  5. System > Power Properties, as on the real OS (emulator frames in tests/bat1_ref/, 0 pixels
     apart): the page, the two popups, a pick; what is picked is what CG100+ then does (Auto Power
     Off 60 Min. turns off at 60 min, Backlight 1 Min. dims at 1 min), from HOME as a student would.
    python3 tests/bat1test.py [-v]"""
import os, re, subprocess, sys, tempfile
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('BAT1_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
ok = tot = 0

def check(cond, what):
    global ok, tot
    tot += 1
    if cond: ok += 1
    else: print('FAIL', what)
    if VERB and cond: print('ok  ', what)

def sim(keys, app, extra=None, vanilla=True):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_PAUSELOG='1')
    for k in ('SIM_VANILLA', 'SIM_DEG', 'SIM_STORE', 'SIM_COST', 'SIM_FULL', 'SIM_TEXTLOG', 'SIM_DIM_S', 'SIM_OFF_S'):
        env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if extra: env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return r.stdout, r.stderr.decode('latin-1')

def black(ppm):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    return m and not any(ppm[m.end():])

def pause_line(err):
    m = re.findall(r'^PAUSE (\d+) wakes (\d+) frames (\d+) rects (\d+) rectpx (\d+)', err, re.M)
    return tuple(int(x) for x in m[-1]) if m else None

def events(err, what):
    return [int(x) for x in re.findall(r'^%s at (\d+)' % what, err, re.M)]

# 1. the key layer ---------------------------------------------------------------------------
def keys_layer():
    exe = '/tmp/bat1keys_%d' % os.getpid()
    r = subprocess.run(['gcc', '-O1', '-w', '-DKEYS_HOST', '-I', '../../lib', '-I', '../sim', '-o', exe,
                        '../../lib/keys.c', 'bat1keys.c'], capture_output=True, text=True)
    check(r.returncode == 0, 'bat1keys.c builds: ' + r.stderr[:300])
    if r.returncode: return
    out = subprocess.run([exe], capture_output=True, text=True).stdout
    os.remove(exe)
    ev = {l.split()[0]: dict(kv.split('=') for kv in l.split()[1:]) for l in out.splitlines()}
    i = ev.get('idle10s', {})
    check(i.get('key') == '-1' and i.get('idles') == '625', '10 s with no key: 625 sleeps of one 16 ms tick (%s)' % i)
    check(int(i.get('scans', 0)) <= 627, '10 s with no key: one key scan per tick (%s scans)' % i.get('scans'))
    check(ev.get('tap20ms', {}).get('key') == str(0x32), 'a 20 ms tap is seen (%s)' % ev.get('tap20ms'))
    check(ev.get('tap16ms', {}).get('key') == str(0x15), 'a 16 ms tap is seen (%s)' % ev.get('tap16ms'))
    f = int(ev.get('repeat', {}).get('first', 0))
    check(500 <= f <= 520, 'RIGHT held: first repeat after 500 ms, to the tick (%d ms)' % f)
    check(ev.get('idle1s_tick4', {}).get('idles') == '250', "lib's default tick for the other add-ins is still 4 ms (%s)" % ev.get('idle1s_tick4'))

# 2. idle screens ------------------------------------------------------------------------------
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE'
SCREENS = [            # name, app, keys to the screen, blinks
    ('home', 'home', 'RIGHT', False),
    ('calc', 'calc', '1 2 PLUS 3', True),
    ('calc-empty', 'calc', '1 DEL', True),
    ('calc-history', 'calc', '1 PLUS 2 EXE 3 FRAC 4 RIGHT EXE UP', False),
    ('calc-tools', 'calc', '1 2 TOOLS', False),
    ('calc-catalog', 'calc', 'CATALOG DOWN', False),
    ('calc-settings', 'calc', 'SETTINGS DOWN', False),
    ('equation-type', 'equation', 'DOWN', False),
    ('equation-poly', 'equation', 'DOWN OK OK 1 EXE', False),
    ('equation-typing', 'equation', 'DOWN OK OK 1 2', False),   # (INP2, measured: no cursor in a cell's value)
    ('equation-result', 'equation', 'DOWN OK OK 1 EXE MINUS 3 EXE 2 EXE EXE', False),
    ('solver', 'equation', 'DOWN DOWN OK XTT SHIFT LPAR 2 EXE', False),
    ('trig-solve', 'equation', 'DOWN DOWN DOWN EXE SIN XTT RPAR', False),
    ('gt-func', 'gt', G, False),
    ('gt-graph', 'gt', G + ' NEXTTAB OK', False),
    ('gt-table', 'gt', G + ' NEXTTAB OK NEXTTAB', False),
    ('stat', 'stat', 'RIGHT LEFT 1 EXE 2 EXE', False),
    ('dist', 'dist', 'DOWN', False),
    ('dist-form', 'dist', 'OK', False),
    ('recur', 'recur', 'DOWN', False),
    ('numineq', 'numineq', 'DOWN', False),
    ('system', 'sys', 'DOWN', False),
]

def idle_screens():
    for name, app, keys, blinks in SCREENS:
        _, err = sim(keys + ' PAUSE=10000', app)
        p = pause_line(err)
        check(p is not None, '%s: the pause ran' % name)
        if not p: continue
        _, wakes, frames, rects, _ = p
        if VERB: print('     %-16s wakes %3d frames %d rects %3d' % (name, wakes, frames, rects))
        if blinks:
            check(wakes == 20, '%s: the cursor blinks twice a second (%d wake-ups in 10 s)' % (name, wakes))
            check(frames <= 1 and rects >= wakes - 2, '%s: one whole frame, then only the cursor box (%d frames, %d boxes)' % (name, frames, rects))
        else:
            check(wakes == 0 and frames == 0 and rects == 0, '%s: nothing runs while idle (%d wake-ups, %d frames)' % (name, wakes, frames))

# 3. the blink's pictures -------------------------------------------------------------------------
BLINKS = [
    ('plain', '1 2 PLUS 3'),
    ('fraction', '1 FRAC 2'),
    ('power', '2 POW 3'),
    ('scrolled', ' '.join('1234567890123456789012345678')),
    ('history', '1 PLUS 2 EXE 3 FRAC 4'),
    ('left', '1 2 PLUS 3 LEFT LEFT LEFT'),
]

def blink_pictures():
    for name, keys in BLINKS:
        on, _ = sim(keys, 'calc')
        off, _ = sim(keys + ' PAUSE=500', 'calc')
        on2, _ = sim(keys + ' PAUSE=1000', 'calc')
        off2, _ = sim(keys + ' PAUSE=1500', 'calc')
        old, _ = sim(keys + ' BLINK', 'calc')
        check(on != off, '%s: the cursor is hidden on the first blink' % name)
        check(old == off, '%s: BLINK (the old token) is that same picture' % name)
        check(on2 == on, '%s: the second blink (the box alone) shows the cursor exactly as a redraw' % name)
        check(off2 == off, '%s: the third blink (the box alone) hides it exactly as a redraw' % name)

# 4. dim, auto power off, the pause save -------------------------------------------------------
def idle_steps():
    K = 'DOWN'
    _, err = sim(K + ' PAUSE=29999', 'equation')
    check(events(err, 'DIM') == [], 'no dim before 30 s')
    _, err = sim(K + ' PAUSE=30000', 'equation')
    check(events(err, 'DIM') == [30000], 'Backlight 30 Sec. (the default): dim at 30 s (%s)' % events(err, 'DIM'))
    for s in (60, 180):
        _, err = sim(K + ' PAUSE=200000', 'equation', {'SIM_DIM_S': str(s)})
        check(events(err, 'DIM') == [s * 1000], 'Backlight %d s: dim at %d s (%s)' % (s, s, events(err, 'DIM')))
    _, err = sim(K + ' PAUSE=599000', 'equation', {'SIM_DIM_S': '0'})
    check(events(err, 'DIM') == [], 'Backlight 0: never dims')
    a, err = sim(K + ' PAUSE=40000 DOWN', 'equation')
    b, _ = sim(K + ' DOWN', 'equation')
    check(events(err, 'UNDIM') == [40000], 'a key brings the backlight back (%s)' % events(err, 'UNDIM'))
    check(a == b, 'the key that brings it back also acts (DOWN moved the selection)')
    _, err = sim(K + ' PAUSE=20000 UP PAUSE=20000', 'equation')
    check(events(err, 'DIM') == [], 'the idle time starts again at each key')
    _, err = sim(K + ' PAUSE=20000 UP PAUSE=40000', 'equation')
    check(events(err, 'DIM') == [50000], '... and dims 30 s after the last key (%s)' % events(err, 'DIM'))
    _, err = sim(K + ' PAUSE=599999', 'equation')
    check(events(err, 'POWER OFF') == [], 'no power off before 10 min')
    out, err = sim(K + ' PAUSE=600000', 'equation')
    check(events(err, 'POWER OFF') == [600000], 'Auto Power Off 10 Min. (the default): off at 10 min (%s)' % events(err, 'POWER OFF'))
    check(black(out), 'off: the screen is dark')
    out, err = sim(K + ' PAUSE=4000000', 'equation', {'SIM_OFF_S': '3600'})
    check(events(err, 'POWER OFF') == [3600000], 'Auto Power Off 60 Min.: off at 60 min (%s)' % events(err, 'POWER OFF'))
    on, _ = sim(K, 'equation')
    back, err = sim(K + ' PAUSE=600000 1 2 EXE ON', 'equation')
    check(back == on and events(err, 'POWER ON') == [600000], 'keys do nothing while off, ON brings the same screen back')
    back, err = sim(K + ' PAUSE=600000 ON DOWN', 'equation')
    after, _ = sim(K + ' DOWN', 'equation')
    check(back == after, 'after ON the keys work as before')
    _, err = sim('1 2 PAUSE=1200000', 'calc')
    check(events(err, 'POWER OFF') == [600000], 'Calculate (cursor blinking): off at 10 min too (%s)' % events(err, 'POWER OFF'))
    on, _ = sim('1 2', 'calc')
    off, _ = sim('1 2 PAUSE=500', 'calc')
    back, _ = sim('1 2 PAUSE=600000 ON', 'calc')
    check(back in (on, off), 'Calculate after ON: the same screen')
    with tempfile.TemporaryDirectory() as d:
        sim('1 PLUS 2 EXE PAUSE=4000', 'calc', {'SIM_STORE': d})
        n0 = len(os.listdir(d))
    with tempfile.TemporaryDirectory() as d:
        sim('1 PLUS 2 EXE PAUSE=6000', 'calc', {'SIM_STORE': d})
        n1 = len(os.listdir(d))
    check(n0 == 0 and n1 > 0, 'the pause save comes after 5 s of no key (%d files at 4 s, %d at 6 s)' % (n0, n1))

# 5. System > Power Properties ---------------------------------------------------------------
def far(ppm, png):
    """pixels further apart than the emulator's colour rounding"""
    from PIL import Image
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    w, h, d = int(m.group(1)), int(m.group(2)), ppm[m.end():]
    im = Image.open(png).convert('RGB')
    if im.size != (w, h): return 10 ** 6
    ref = im.tobytes()
    return sum(1 for i in range(0, len(d), 3)
               if abs(d[i] - ref[i]) + abs(d[i + 1] - ref[i + 1]) + abs(d[i + 2] - ref[i + 2]) > 48)

def power_properties():
    P = 'DOWN DOWN DOWN DOWN DOWN OK'
    for what, keys, ref in [('the page', P, 'power_page'), ('Backlight selected', P + ' DOWN', 'power_page_backlight'),
                            ('Auto Power Off popup', P + ' OK', 'power_apo_popup'),
                            ('Backlight popup', P + ' DOWN OK', 'power_backlight_popup'),
                            ('60 Min. picked', P + ' OK DOWN OK', 'power_page_60'),
                            ('the popup after: 60 Min. checked, the bar on 10 Min.', P + ' OK DOWN OK OK', 'power_apo_popup_60')]:
        out, _ = sim(keys, 'sys')
        n = far(out, 'bat1_ref/%s.png' % ref)
        check(n == 0, 'Power Properties: %s (as the real OS: %d pixels apart)' % (what, n))
    a, _ = sim(P + ' OK 2', 'sys')
    b, _ = sim(P + ' OK DOWN OK', 'sys')
    check(a == b, 'Power Properties: 2 picks 60 Min. at once, as DOWN OK')
    a, _ = sim(P + ' OK DOWN BACK', 'sys')
    b, _ = sim(P, 'sys')
    check(a == b, 'Power Properties: BACK in the popup changes nothing')
    # what is picked is what happens (the student's keys from HOME: System is badge J, TAN)
    H = 'TAN DOWN DOWN DOWN DOWN DOWN OK'
    out, _ = sim(H, 'os')
    check(far(out, 'bat1_ref/power_page.png') == 0, 'from HOME: TAN (System), 5 DOWN, OK is Power Properties')
    _, err = sim(H + ' OK 2 PAUSE=4000000', 'os')
    check(events(err, 'POWER OFF') == [3600000], 'Auto Power Off 60 Min. picked: off at 60 min (%s)' % events(err, 'POWER OFF'))
    _, err = sim(H + ' OK 2 OK 1 PAUSE=700000', 'os')
    check(events(err, 'POWER OFF') == [600000], '... and 10 Min. again: off at 10 min (%s)' % events(err, 'POWER OFF'))
    _, err = sim(H + ' DOWN OK 2 PAUSE=100000', 'os')
    check(events(err, 'DIM') == [60000], 'Backlight 1 Min. picked: dim at 1 min (%s)' % events(err, 'DIM'))
    _, err = sim(H + ' DOWN OK 3 PAUSE=200000', 'os')
    check(events(err, 'DIM') == [180000], 'Backlight 3 Min. picked: dim at 3 min (%s)' % events(err, 'DIM'))
    _, err = sim(H + ' DOWN OK 2 HOME 1 PAUSE=100000', 'os')
    check(events(err, 'DIM') == [60000], 'the setting holds in the other apps (Calculate: dim at 1 min)')

keys_layer()
idle_screens()
power_properties()
blink_pictures()
idle_steps()
print('bat1test: passed %d of %d' % (ok, tot))
