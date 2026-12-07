#!/usr/bin/env python3
"""inp1test: input feel (Sayer, 5 Dec: lag spikes, the same key again after a spike, EXE on
Polynomial and the other forms, SHIFT+AC from any screen). REPORT-inp1.md.

  1. lib/keys.c on the host (inp1keys.c: a made-up clock and key matrix): a tapped key fires once;
     a held digit or EXE fires once (Casio repeats only the cursor keys and DEL); a held cursor key
     repeats after KEY_REPEAT_FIRST_MS, then every KEY_REPEAT_NEXT_MS; after a slow step nothing is
     replayed: a key held through it waits its delay again, a key tapped during it is not seen.
  2. SHIFT then AC (OFF) on every main screen and in popups: the screen goes dark, keys other than
     ON do nothing, ON brings back the same screen with SHIFT off; the state is saved first, and a
     CG100+ started again opens the app that was open (SIM_STORE).
  3. EXE flow, against the real OS (emulator frames in tests/inp1_ref/, 0 pixels apart):
     Polynomial and Simultaneous (a typed value + EXE goes to the next cell, the last cell keeps
     it, EXE with nothing typed solves from any cell), Equation > Solver (EXE on the equation goes
     to Solve for, a pick there goes on to the value), and the CG100+ forms (Trig Solve: EXE goes
     down the fields and runs on Execute).
    python3 tests/inp1test.py [-v]"""
import os, re, subprocess, sys, tempfile
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('INP1_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
ok = tot = 0

def check(cond, what):
    global ok, tot
    tot += 1
    if cond: ok += 1
    else: print('FAIL', what)
    if VERB and cond: print('ok  ', what)

def sim(keys, app, extra=None, vanilla=True):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_DEG', 'SIM_STORE', 'SIM_COST', 'SIM_FULL'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if extra: env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return r.stdout, r.stderr.decode('latin-1')

def pixels(ppm):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', ppm)
    w, h = int(m.group(1)), int(m.group(2))
    return w, h, ppm[m.end():]

def black(ppm):
    return not any(pixels(ppm)[2])

def far(ppm, png):
    """pixels further apart than the emulator's colour rounding"""
    from PIL import Image
    w, h, d = pixels(ppm)
    im = Image.open(png).convert('RGB')
    if im.size != (w, h): return 10 ** 6
    ref = im.tobytes()
    n = 0
    for i in range(0, len(d), 3):
        if abs(d[i] - ref[i]) + abs(d[i + 1] - ref[i + 1]) + abs(d[i + 2] - ref[i + 2]) > 48: n += 1
    return n

# 1. the key layer ---------------------------------------------------------------------------
def keys_layer():
    exe = '/tmp/inp1keys_%d' % os.getpid()
    r = subprocess.run(['gcc', '-O1', '-w', '-DKEYS_HOST', '-I', '../../lib', '-I', '../sim', '-o', exe,
                        '../../lib/keys.c', 'inp1keys.c'], capture_output=True, text=True)
    check(r.returncode == 0, 'inp1keys.c builds: ' + r.stderr[:300])
    if r.returncode: return
    out = subprocess.run([exe], capture_output=True, text=True).stdout
    os.unlink(exe)
    lines = out.splitlines()
    codes = dict(kv.split('=') for kv in lines[0].split()[1:])
    times = dict(kv.split('=') for kv in lines[1].split()[1:])
    first, nxt = int(times['first']), int(times['next'])
    check((first, nxt) == (500, 50), "repeat delay and rate are OS 02.20's 500 / 50 ms (EZ2): %s" % times)
    ev = {}
    for l in lines[2:]:
        p = l.split()
        ev[p[0]] = [(int(a), int(b)) for a, b in (x.split(':') for x in p[1:])]
    K = {k: int(v) for k, v in codes.items()}
    def keys_of(name): return [c for _, c in ev[name]]
    check(keys_of('tap1') == [K['1']], 'a tapped key fires once: %s' % ev['tap1'])
    check(keys_of('hold1') == [K['1']], 'a digit held 2 s fires once (no repeat): %s' % ev['hold1'][:4])
    check(keys_of('holdEXE') == [K['EXE']], 'EXE held 2 s fires once: %s' % ev['holdEXE'][:4])
    t = [a for a, _ in ev['holdRIGHT']]
    check(len(t) >= 12 and all(c == K['RIGHT'] for c in keys_of('holdRIGHT')), 'RIGHT held 2 s repeats (%d)' % len(t))
    check(len(t) > 1 and abs(t[1] - t[0] - first) <= 10, 'the first repeat comes %d ms after the press' % (t[1] - t[0] if len(t) > 1 else -1))
    gaps = [b - a for a, b in zip(t[1:], t[2:])]
    # EZ2: the scan is a 16 ms tick, so each gap is within a tick of 50 ms and they average 50 ms
    check(gaps and all(abs(g - nxt) <= 16 for g in gaps) and abs(sum(gaps) / len(gaps) - nxt) <= 2,
          'then one every %d ms on average, each within a 16 ms tick: %s, mean %.1f' % (nxt, sorted(set(gaps)), sum(gaps) / max(1, len(gaps))))
    check(keys_of('holdDEL') == [K['DEL']], 'DEL held 1 s fires once (EZ2: OS 02.20 repeats only the arrows): %s' % ev['holdDEL'][:4])
    # stallRIGHT: the first key's work runs from its press to +800 ms with RIGHT held all through
    s = ev['stallRIGHT']
    check(len(s) >= 2 and s[1][0] - (s[0][0] + 800) >= first - 10,
          'RIGHT held through an 800 ms step: no repeat until %d ms after it (got %s)' % (first, s[:3]))
    check(keys_of('stallEXE') == [K['EXE']], 'EXE held while its 1 s solve runs: one EXE, none replayed (%s)' % ev['stallEXE'])
    check(keys_of('tapDuringStall') == [K['1'], K['3']],
          'a key tapped during a 1 s step is dropped, one still held after it comes once: %s' % ev['tapDuringStall'])
    t = [a for a, _ in ev['slowRepeat']]
    gaps = [b - a for a, b in zip(t, t[1:])]
    check(len(t) >= 5 and min(gaps) >= 150 + nxt - 10, 'a held cursor key on a slow screen: no burst (gaps %d..%d ms)' % (min(gaps), max(gaps)))
    check(keys_of('twoTaps') == [K['1'], K['1']], 'two taps 200 ms apart: two keys')

# 2. SHIFT + AC ---------------------------------------------------------------------------------
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE'
SCREENS = [            # name, app, keys to the screen
    ('home', 'home', 'RIGHT'),
    ('calc', 'calc', '1 2 PLUS 3'),
    ('calc-history', 'calc', '1 PLUS 2 EXE 3 FRAC 4 RIGHT EXE UP'),
    ('calc-tools', 'calc', '1 2 TOOLS'),
    ('calc-catalog', 'calc', 'CATALOG DOWN'),
    ('calc-settings', 'calc', 'SETTINGS DOWN'),
    ('calc-alpha', 'calc', '1 ALPHA'),
    ('equation-type', 'equation', 'DOWN'),
    ('equation-poly', 'equation', 'DOWN OK OK 1 EXE'),
    ('equation-typing', 'equation', 'DOWN OK OK 1 2'),
    ('equation-result', 'equation', 'DOWN OK OK 1 EXE MINUS 3 EXE 2 EXE EXE'),
    ('solver', 'equation', 'DOWN DOWN OK XTT SHIFT LPAR 2 EXE'),
    ('trig-solve', 'equation', 'DOWN DOWN DOWN EXE SIN XTT RPAR'),
    ('gt-func', 'gt', G),
    ('gt-graph', 'gt', G + ' NEXTTAB OK'),
    ('gt-table', 'gt', G + ' NEXTTAB OK NEXTTAB'),
    ('stat', 'stat', 'RIGHT LEFT 1 EXE 2 EXE'),
    ('dist', 'dist', 'DOWN'),
    ('dist-form', 'dist', 'OK'),
    ('recur', 'recur', 'DOWN'),
    ('numineq', 'numineq', 'DOWN'),
]
def power():
    for name, app, keys in SCREENS:
        vanilla = name != 'trig-solve'
        before, _ = sim(keys, app, vanilla=vanilla)
        off, err = sim(keys + ' SHIFT AC', app, vanilla=vanilla)
        check(black(off) and 'POWER OFF' in err, '%s: SHIFT AC turns it off (dark screen)' % name)
        on, err = sim(keys + ' SHIFT AC 5 EXE DEL ON', app, vanilla=vanilla)
        # after ON the app has had SHIFT twice: SHIFT off again. Where SHIFT itself changes the
        # screen (a Graph&Table row opens for typing; ALPHA then SHIFT) that change stays.
        twice, _ = sim(keys + ' SHIFT SHIFT', app, vanilla=vanilla)
        check(on == twice and 'POWER ON' in err, '%s: keys while off do nothing; ON gives the screen back, SHIFT off' % name)
        if name not in ('calc-alpha', 'gt-func'):
            check(on == before, '%s: the very same screen as before SHIFT' % name)
    a, _ = sim('1 ALPHA SHIFT AC ON', 'calc')
    b, _ = sim('1', 'calc')
    check(a == b, 'calc: ALPHA, SHIFT, AC, ON: both ALPHA and SHIFT are off after ON')
    # SHIFT cleared: the next key is a plain key
    a, _ = sim('1 2 PLUS 3 SHIFT AC ON 4', 'calc')
    b, _ = sim('1 2 PLUS 3 4', 'calc')
    check(a == b, 'calc: after ON the next key types (no SHIFT left on)')
    a, _ = sim('1 2 PLUS 3 SHIFT AC ON', 'calc')
    check(far(a, 'inp1_ref/calc_after_on.png') == 0, 'calc: after ON as the real OS (same line, no SHIFT)')
    a, _ = sim('1 SHIFT SHIFT AC', 'calc')
    b, _ = sim('1 AC', 'calc')
    check(a == b and not black(a), 'SHIFT SHIFT AC is a plain AC (SHIFT toggled off)')
    a, _ = sim('1 SHIFT 7 AC', 'calc')
    check(not black(a), 'SHIFT, another key, then AC is a plain AC')
    with tempfile.TemporaryDirectory() as d:
        _, err = sim('2 DOWN OK OK 1 EXE SHIFT AC', 'os', extra={'SIM_STORE': d, 'SIM_COST': '1'})
        rows = [l.split() for l in err.splitlines() if l.startswith('COST ')]
        ac = [r for r in rows if r[1] == 'AC']
        check(os.path.exists(os.path.join(d, 'CG100P.VAR')), 'SHIFT AC saves before it goes dark')
        # started again: the app that was open, in its state; HOME then shows it lit
        again, _ = sim('', 'os', extra={'SIM_STORE': d})
        was, _ = sim('2 DOWN OK OK 1 EXE', 'os')
        check(again == was, 'started again after the off: Equation as it was (not HOME)')
        home, _ = sim('HOME', 'os', extra={'SIM_STORE': d})
        lit, _ = sim('2 HOME', 'os')
        check(home == lit, 'then HOME shows Equation lit')
    with tempfile.TemporaryDirectory() as d:
        sim('2 DOWN OK OK 1 EXE HOME SHIFT AC', 'os', extra={'SIM_STORE': d})
        again, _ = sim('', 'os', extra={'SIM_STORE': d})
        home, _ = sim('', 'os')
        check(again == home, 'turned off on HOME: started again on HOME')

# 3. EXE flow ----------------------------------------------------------------------------------
FLOW = [
    ('poly: 1 EXE goes to the next cell', 'DOWN OK OK 1 EXE', 'poly_1exe'),
    ('poly: the last cell keeps its value', 'DOWN OK OK 1 EXE MINUS 3 EXE 2 EXE', 'poly_last_cell'),
    ('poly: EXE with nothing typed solves', 'DOWN OK OK 1 EXE MINUS 3 EXE 2 EXE EXE', 'poly_exe_solves'),
    ('poly: EXE on the first cell solves (all 0: Math ERROR)', 'DOWN OK OK EXE', 'poly_exe_first_cell'),
    ('simul: EXE goes on to the next row', 'OK OK 1 EXE 2 EXE 3 EXE', 'simul_row_wrap'),
    ('simul: the last cell keeps its value', 'OK OK 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE', 'simul_last_cell'),
    ('simul: EXE with nothing typed solves', 'OK OK 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE EXE', 'simul_exe_solves'),
    ('solver: EXE on the equation goes to Solve for', 'DOWN DOWN OK XTT SHIFT LPAR 2 EXE', 'solver_eq_exe'),
    ('solver: a pick in Solve for goes on to the value', 'DOWN DOWN OK XTT SHIFT LPAR 2 EXE EXE EXE', 'solver_pick_moves_on'),
]
def flow():
    for what, keys, ref in FLOW:
        out, _ = sim(keys, 'equation')
        n = far(out, 'inp1_ref/%s.png' % ref)
        check(n == 0, '%s (as the real OS: %d pixels apart)' % (what, n))
    # Trig Solve (the CG100+ form): EXE down the fields, EXE on Execute solves
    _, err = sim('DOWN DOWN DOWN EXE SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE EXE EXE EXE', 'equation', vanilla=False)
    text = ' '.join(l.split(' ', 3)[3] for l in err.splitlines() if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    check('Result' in text or 'x=' in text, 'Trig Solve: EXE down the fields, then EXE on Execute shows the result')
    a, _ = sim('DOWN DOWN DOWN EXE SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE EXE EXE EXE', 'equation', vanilla=False)
    b, _ = sim('DOWN DOWN DOWN EXE SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE NEXTTAB', 'equation', vanilla=False)
    check(a == b, 'Trig Solve: EXE to Execute and EXE is the same result as NEXTTAB')

keys_layer()
power()
flow()
print('inp1test: passed %d of %d' % (ok, tot))
