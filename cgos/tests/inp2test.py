#!/usr/bin/env python3
"""inp2test: keys that acted unlike the real OS 02.20 on the exam screens, and the cursor
(Sayer 5 Dec: "overall input parity still isn't the same as Casio's"; "the cursor can go
invisible when exiting apps"). REPORT-inp2.md, ~/dev/cg100/INPUT-PARITY.md.

  1. Each fixed difference against the emulator's frame (tests/inp2_ref/, taken 6 Dec 2026,
     0 pixels apart; the sim's frame in either blink phase, as the emulator's shot may catch
     the cursor off), keys from HOME:
       Calculate: EXE or OK on an empty line runs the last calculation again (Ans moves on).
       Graph&Table: BACK on the View Window that opens on the Graph tab goes back to the
       Function list; RIGHT, OK and EXE on a function row open it with the cursor at the start.
       Statistics: DEL on a list's last value lights the new last value.
       Equation: a value being typed for a Polynomial / Simultaneous cell shows no cursor.
     Plus: PREVTAB from the Table opens the View Window over the Table, BACK goes back there.
  2. The cursor (math2d.h m2_blink, keywait.c): it blinks (BLINK = the 0.5 s timer) in every
     input line: Calculate, Equation's Solver, Graph&Table's rows, Statistics' cells,
     Distribution's fields, CG100+ forms; after HOME and back, BACK out of a popup or the
     Catalog, AC, an error, the pause save, time passing, SHIFT+AC and ON, a restart. It never
     blinks behind a popup or where no input line is open; a key shows it again. The frame of
     each blinking case is kept in inp2test_frames.txt (--update after looking).
    python3 tests/inp2test.py [-v] [--update]"""
import hashlib, os, re, shutil, subprocess, sys, tempfile
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('INP2_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
UPDATE = '--update' in sys.argv
ok = tot = 0
BADGE = {'calc': '1', 'eq': '2', 'dist': '3', 'stat': '4', 'gt': '5'}     # the UK HOME (the emulator is US)

def check(cond, what):
    global ok, tot
    tot += 1
    if cond: ok += 1
    else: print('FAIL', what)
    if VERB and cond: print('ok  ', what)

def sim(keys, vanilla=True, extra=None):
    env = dict(os.environ, SIM_APP='os', SIM_RAD='1', SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_DEG', 'SIM_STORE', 'SIM_COST', 'SIM_FULL', 'SIM_SLOW'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if extra: env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return r.stdout, r.stderr.decode('latin-1')

def far(ppm, png):
    from PIL import Image
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    d = ppm[m.end():]
    ref = Image.open(png).convert('RGB').tobytes()
    if len(ref) != len(d): return 10 ** 6
    return sum(1 for i in range(0, len(d), 3)
               if abs(d[i] - ref[i]) + abs(d[i + 1] - ref[i + 1]) + abs(d[i + 2] - ref[i + 2]) > 48)

def texts(err):
    return [l.split(' ', 3)[3] for l in err.splitlines() if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3]

# 1. against the real OS ------------------------------------------------------------------------
REF = [
    ('calc_exe_repeat', 'calc', '2 EXE PLUS 1 EXE EXE', 'Calculate: EXE on the empty line runs Ans+1 again (3, then 4)'),
    ('calc_ok_repeat', 'calc', '1 PLUS 2 EXE OK', 'Calculate: OK on the empty line runs 1+2 again'),
    ('calc_exe_repeat_first', 'calc', 'EXE 1 PLUS 2 EXE EXE', 'Calculate: EXE with no history does nothing; after 1+2 it runs it again'),
    ('gt_vw_back', 'gt', 'XTT EXE NEXTTAB BACK', 'Graph&Table: BACK on the View Window goes back to the Function list'),
    ('gt_vw_back_sq', 'gt', 'XTT SQUARE EXE NEXTTAB BACK', 'Graph&Table: the same with y1=x^2'),
    ('gt_right_start', 'gt', 'XTT EXE UP RIGHT', 'Graph&Table: RIGHT on y1 opens it with the cursor at the start'),
    ('gt_right_type', 'gt', 'XTT EXE UP RIGHT 2', 'Graph&Table: RIGHT then 2 gives y1=2x'),
    ('gt_ok_type', 'gt', 'XTT EXE UP OK 2', 'Graph&Table: OK then 2 gives y1=2x'),
    ('gt_exe_type', 'gt', 'XTT EXE UP EXE 2', 'Graph&Table: EXE then 2 gives y1=2x'),
    ('stat_del_last', 'stat', '1 EXE 2 EXE 3 EXE UP DEL', 'Statistics: DEL on the last value lights the new last value'),
    ('eq_cell_typing', 'eq', 'DOWN OK OK 1', 'Equation: a value typed for a cell shows no cursor (8 frames over 2 s on the OS)'),
]
for name, app, keys, what in REF:
    k = BADGE[app] + ' ' + keys
    n = min(far(sim(k)[0], 'inp2_ref/%s.png' % name), far(sim(k + ' BLINK')[0], 'inp2_ref/%s.png' % name))
    check(n == 0, '%s (as the real OS: %d pixels apart)' % (what, n))

# Ans moves on: 2, Ans+1 = 3, EXE = 4, EXE = 5
_, err = sim('1 2 EXE PLUS 1 EXE EXE EXE', extra={'SIM_MATHLOG': '1'})
math = [l.split(' ', 3)[3] for l in err.splitlines() if l.startswith('MATH ') and len(l.split(' ', 3)) > 3]
math = [m for m in math if m]
check(math[-6:] == ['Ans+1', '3', 'Ans+1', '4', 'Ans+1', '5'], 'Calculate: EXE EXE after Ans+1 gives 4 then 5 (%s)' % math[-6:])
# PREVTAB from the Table: the View Window over the Table, BACK back to the Table
a, _ = sim('5 XTT EXE NEXTTAB OK NEXTTAB')
b, _ = sim('5 XTT EXE NEXTTAB OK NEXTTAB PREVTAB BACK')
check(a == b, 'Graph&Table: PREVTAB from the Table, BACK on the View Window: back on the Table')
_, err = sim('5 XTT EXE NEXTTAB OK NEXTTAB PREVTAB')
check('View Window' in texts(err) and '\\x90' in texts(err) and 'Draw Graph' not in texts(err), 'Graph&Table: that View Window is drawn over the Table')
# OK on Draw still draws
_, err = sim('5 XTT EXE NEXTTAB OK')
check('View Window' not in texts(err)[-12:], 'Graph&Table: OK on Draw still draws the graph')
# a middle value: the selection stays on its row (measured)
a, _ = sim('4 1 EXE 2 EXE 3 EXE UP UP DEL')
b, _ = sim('4 1 EXE 3 EXE UP')
check(a == b, 'Statistics: DEL on a middle value: the next value moves up into the lit row')
# LEFT opens a row at its end (as before, matched the OS)
a, _ = sim('5 XTT EXE UP LEFT 2')
_, err = sim('5 XTT EXE UP LEFT 2 EXE')
check(any('x2' in t.replace(' ', '') or t.endswith('2') for t in texts(err)), 'Graph&Table: LEFT then 2 types after x')

# 2. the cursor -------------------------------------------------------------------------------
def blinks(keys, vanilla=True, extra=None):
    a = sim(keys, vanilla, extra)[0]
    b = sim(keys + ' BLINK', vanilla, extra)[0]
    c = sim(keys + ' BLINK BLINK', vanilla, extra)[0]
    return a, a != b and a == c

def still(keys, vanilla=True):
    a = sim(keys, vanilla)[0]
    return a == sim(keys + ' BLINK', vanilla)[0] == sim(keys + ' BLINK BLINK', vanilla)[0]

BLINKS = [
    ('calc-typing', '1 1 2', True),
    ('calc-home-back', '1 1 2 HOME 1', True),
    ('calc-ac', '1 1 2 AC', True),
    ('calc-error', '1 1 DIV 0 EXE EXE', True),
    ('calc-error-back', '1 1 DIV 0 EXE BACK', True),
    ('calc-tools-back', '1 1 2 TOOLS BACK', True),
    ('calc-catalog-back', '1 1 2 CATALOG BACK', True),
    ('calc-variable-back', '1 1 2 VARIABLE BACK', True),
    ('calc-settings-back', '1 1 2 SETTINGS BACK', True),
    ('calc-pause-save', '1 1 2 IDLE', True),
    ('calc-off-on', '1 1 2 SHIFT AC ON', True),
    ('calc-ins', '1 3 3 LEFT LEFT SHIFT DEL', True),
    ('calc-fraction', '1 1 FRAC 2', True),
    ('calc-plus-on', '1 1 2', False),
    ('eq-solver-line', '2 DOWN DOWN OK XTT', True),
    ('eq-solver-home-back', '2 DOWN DOWN OK XTT HOME 2', True),
    ('gt-row', '5 XTT', True),
    ('gt-row-right', '5 XTT EXE UP RIGHT', True),
    ('gt-row-catalog-back', '5 XTT CATALOG BACK', True),
    ('stat-cell', '4 5', True),
    ('dist-field', '3 OK DOWN DOWN DOWN 5', True),
    ('trig-solve-field', '2 DOWN DOWN DOWN EXE SIN', False),
]
frames = {}
if os.path.exists('inp2test_frames.txt'):
    for l in open('inp2test_frames.txt'):
        p = l.split()
        if len(p) == 2: frames[p[0]] = p[1]
new = {}
for name, keys, van in BLINKS:
    a, ok_ = blinks(keys, van)
    check(ok_, '%s: the cursor blinks (%s)' % (name, keys))
    new[name] = hashlib.md5(a).hexdigest()[:16]
    if not UPDATE:
        check(frames.get(name) == new[name], '%s: frame as recorded (%s, %s)' % (name, new[name], frames.get(name)))
# time passing: 12 half-seconds = shown again, 13 = hidden
a = sim('1 1 2')[0]
check(sim('1 1 2 PAUSE=6000')[0] == a, 'calc: after 6 s (12 blinks, the pause save on the way) the cursor is shown')
check(sim('1 1 2 PAUSE=6500')[0] == sim('1 1 2 BLINK')[0], 'calc: after 6.5 s it is hidden')
# a key shows it again at once
check(sim('1 1 2 BLINK 3')[0] == sim('1 1 2 3')[0], 'calc: a key in the off phase: the cursor is back (same frame)')
check(sim('5 XTT BLINK SQUARE')[0] == sim('5 XTT SQUARE')[0], 'gt: a key in the off phase: the cursor is back')
# a restart (SIM_STORE): Calculate opens again with its cursor blinking
d = tempfile.mkdtemp()
try:
    sim('1 1 2 SHIFT AC', extra={'SIM_STORE': d})
    a, ok_ = blinks('', extra={'SIM_STORE': d})
    check(ok_, 'restart after OFF: Calculate is back and its cursor blinks')
finally:
    shutil.rmtree(d, ignore_errors=True)

STILL = [
    ('home', ''),
    ('calc-tools-popup', '1 1 2 TOOLS'),
    ('calc-catalog', '1 1 2 CATALOG'),
    ('calc-error-popup', '1 1 DIV 0 EXE'),
    ('calc-history-lit', '1 1 EXE UP'),
    ('eq-type-list', '2'),
    ('eq-poly-cell-lit', '2 DOWN OK OK'),
    ('eq-poly-cell-typing', '2 DOWN OK OK 1'),
    ('eq-simul-cell-typing', '2 OK OK 7'),
    ('eq-result', '2 DOWN OK OK 1 EXE MINUS 3 EXE 2 EXE EXE'),
    ('gt-list', '5'),
    ('gt-view-window', '5 XTT EXE NEXTTAB'),
    ('gt-graph', '5 XTT EXE NEXTTAB OK'),
    ('stat-list', '4'),
    ('dist-list', '3'),
]
for name, keys in STILL:
    check(still(keys), '%s: nothing blinks (%s)' % (name, keys))

if UPDATE:
    with open('inp2test_frames.txt', 'w') as f:
        for n, h in new.items(): f.write('%s %s\n' % (n, h))
    print('inp2test_frames.txt written (%d frames)' % len(new))
print('inp2test: passed %d of %d' % (ok, tot))
