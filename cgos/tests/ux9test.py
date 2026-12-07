#!/usr/bin/env python3
"""ux9test: results a student can read, rows they could not find (CRITIQUE-2 findings 4 and 5).
  1. The Result tab of the setup screens (src/x_eqx.c, result_layout()): the answer first as a
     headline in the big font, never cut silently (LEFT/RIGHT scroll it with the blue marks), then
     the explanation in the Working viewer's small font.
  2. Rows that were hidden: Equation's type list scrollbar, chi-squared "Edit Mat A" first.
  3. Forms that say what they mean: the model line under the title, fraction rows, optional loads 0.
Each screen's frame against ux9test_frames.txt (PNGs: tests/ux9_frames/after/; before/ = the same keys
on main 3b7f047, UX9_SIM=<main's sim> --png ux9_frames/before), the text drawn (SIM_TEXTLOG), LEFT/RIGHT
scrolling, and the + off screens pixel for pixel as main's.
    python3 tests/ux9test.py [-v] [--update] [--png DIR]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('UX9_SIM', '../sim/build/sim')     # UX9_SIM: main's simulator, for the before/ frames
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
PNG = sys.argv[sys.argv.index('--png') + 1] if '--png' in sys.argv else ('ux9_frames/after' if UPDATE else None)

def run(keys, app, deg=False, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_RAD='1')
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_DEG', None)
    if deg: env.pop('SIM_RAD'); env['SIM_DEG'] = '1'
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

E, C, RC, ST, GT = 'equation', 'calc', 'recur', 'stat', 'gt'
DE2 = 'UP EXE DOWN EXE '                                          # Equation > Differential Equation > Second Order
SHM = DE2 + '1 EXE 2 EXE 2 EXE 2 COS 2 XTT RPAR EXE 2 EXE 1 EXE '  # OCR Y420 Jun22: x''+2x'+2x=2cos2t, 2, 1
D2C = DE2 + '1 EXE MINUS 3 EXE 2 EXE XTT EXE 0 EXE 1 EXE '        # y''-3y'+2y=x, 0, 1
TR = 'TOOLS UP UP UP EXE '                                        # Calculate > TOOLS > R Form
RF17 = TR + 'MINUS 4 EXE 1 EXE '                                  # -4 sin x + cos x
G2 = 'SIN XTT RPAR EXE SQRT 3 RIGHT SIN XTT RPAR MINUS 3 COS XTT RPAR PLUS 4 EXE UP TOOLS 8 '   # AQA 7357/2 Jun18 Q8a
R, N = 'ALPHA 6 ', 'ALPHA 8 '
IND = 'TOOLS 3 ' + R + 'LPAR ' + R + 'PLUS 1 RPAR EXE ' + N + 'LPAR ' + N + 'PLUS 1 RPAR LPAR ' + N + 'PLUS 2 RPAR DIV 3 EXE '
TE = 'TOOLS DOWN DOWN DOWN DOWN DOWN DOWN EXE '                   # Calculate > TOOLS > Expansions
BINH = TE + 'EXE LPAR 1 PLUS XTT RPAR POW 1 FRAC 2 RIGHT RIGHT EXE '   # (1+x)^(1/2), AQA 7357/2 Jun23 Q9a (NOV1FIX2: as printed)
HT = 'NEXTTAB PGUP PGUP OK 3'
TW = HT + ' PGUP PGUP DOWN OK 3 2'                                # Statistics > chi-squared Two-Way
GOF = HT + ' PGUP PGUP DOWN OK 3 1'                               # ... Goodness of Fit
SCREENS = [
    ('second order shm result', SHM + 'NEXTTAB', E, False),
    ('second order shm result, right', SHM + 'NEXTTAB RIGHT', E, False),
    ('second order shm result, right x3', SHM + 'NEXTTAB RIGHT RIGHT RIGHT', E, False),
    ('second order shm result, down', SHM + 'NEXTTAB DOWN DOWN DOWN', E, False),
    ('second order y=x result', D2C + 'NEXTTAB', E, False),
    ('second order complex roots', DE2 + '1 EXE 2 EXE 5 EXE NEXTTAB', E, False),
    ('r form sqrt17 result deg', RF17 + 'NEXTTAB', C, True),
    ('r form sqrt17 result deg, right', RF17 + 'NEXTTAB RIGHT', C, True),
    ('r form sqrt17 result deg, FORMAT', RF17 + 'NEXTTAB FORMAT', C, True),
    ('r form sqrt17 result deg, FORMAT right', RF17 + 'NEXTTAB FORMAT RIGHT', C, True),
    ('r form sqrt17 result deg, FORMAT right left', RF17 + 'NEXTTAB FORMAT RIGHT LEFT', C, True),
    ('r form sqrt17 result rad', RF17 + 'NEXTTAB', C, False),
    ('transformation result deg', G2 + 'NEXTTAB', GT, True),
    ('transformation result deg, down', G2 + 'NEXTTAB DOWN DOWN DOWN DOWN DOWN', GT, True),
    ('induction result', IND + 'NEXTTAB', RC, False),
    ('induction result, down', IND + 'NEXTTAB DOWN DOWN DOWN DOWN', RC, False),
    ('equation type list', 'DOWN UP', E, False),
    ('chi two-way observed list', TW + ' DOWN OK', ST, False),
    ('chi two-way expected list', TW + ' DOWN DOWN OK', ST, False),
    ('chi goodness of fit', GOF, ST, False),
    ('chi two-way observed list, vanilla', TW + ' DOWN OK', ST, False, True),
    ('moments setup, vanilla Equation', 'DOWN UP', E, False, True),
    ('binomial setup (1+x)^1/2', BINH, C, False),
    ('binomial result (1+x)^1/2', BINH + 'NEXTTAB', C, False),
    ('binomial setup', TE + 'EXE', C, False),
    ('binomial (2+3x)^5 result', TE + 'EXE LPAR 2 PLUS 3 XTT RPAR POW 5 RIGHT EXE NEXTTAB', C, False),
    ('moments setup', 'TOOLS 1 5', E, False),
    ('moments setup, down', 'TOOLS 1 5 DOWN DOWN DOWN DOWN DOWN DOWN', E, False),
    ('equation type list, down', 'DOWN', E, False),
    ('equation type list, vanilla', 'DOWN UP', E, False, True),
    ('chi two-way edit first row', TW + ' DOWN OK UP OK', ST, False),
    ('chi two-way typed', TW + ' DOWN OK UP OK 2 EXE 3 EXE EXE 9 EXE 1 8 EXE 5 EXE 3 EXE 1 3 EXE 1 2 EXE', ST, False),
    ('first order sqrt(4-x^2)', 'UP EXE EXE MINUS FRAC XTT DOWN ALPHA MINUS RIGHT EXE 0 EXE 2 EXE NEXTTAB', E, False),
    ('calculate a+bi roots sqrt3+i', 'SETTINGS 2 2 BACK XTT SQUARE MINUS 2 SQRT 3 RIGHT XTT PLUS 4 SHIFT LPAR 0 EXE', C, False),
    ('by substitution sqrt(4-x^2)', 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE EXE FRAC XTT DOWN SQRT 4 MINUS XTT SQUARE RIGHT RIGHT EXE 4 MINUS XTT SQUARE EXE NEXTTAB', C, False),
    ('show that result', 'TOOLS UP UP EXE EXE FRAC SIN 2 XTT RPAR DOWN 1 PLUS COS 2 XTT RPAR RIGHT EXE TAN XTT RPAR EXE NEXTTAB', C, False),
]

def final_text(log):
    """the strings drawn on the last screen (after the last key)"""
    lines = log.split('\n')
    last = max([i for i, s in enumerate(lines) if s.startswith('KEY ')] + [-1])
    return [s.split(' ', 3)[3] for s in lines[last + 1:] if s.startswith('TEXT ') and len(s.split(' ', 3)) == 4]

HAS = [   # (screen, a string drawn on it)
    ('transformation result deg', 'Stretch parallel to the y-axis'),
    ('transformation result deg', 'then translation by the vector (60'),
    ('induction result', 'n=1: left side=2'),
    ('second order shm result, down', 'Auxiliary equation:'),
    ('second order shm result, down', 'CF: Y=e'),
    ('second order y=x result', 'CF: Y=Ae'),
    ('r form sqrt17 result deg', 'Best fit: R cos(x+'),
    ('chi two-way observed list', 'Edit Mat A'),
    ('chi two-way expected list', 'Edit Mat B'),
    ('chi two-way edit first row', 'Dimension m'),
]
LACKS = [
    ('chi two-way observed list, vanilla', 'Edit Mat'),
    ('transformation result deg', 'Stretch (y), Translation'),
]
SAME = [  # (screen, screen): the same frame
    ('r form sqrt17 result deg, FORMAT', 'r form sqrt17 result deg, FORMAT right left'),
]
DIFF = [  # LEFT/RIGHT scroll a headline wider than the screen
    ('r form sqrt17 result deg, FORMAT', 'r form sqrt17 result deg, FORMAT right'),
    ('r form sqrt17 result deg', 'r form sqrt17 result deg, FORMAT'),
]
BEFORE_SAME = ['equation type list, vanilla', 'chi two-way observed list, vanilla', 'moments setup, vanilla Equation']   # + off: as main

if __name__ == '__main__':
    with ThreadPoolExecutor(16) as ex:
        res = list(ex.map(lambda s: run(s[1], s[2], s[3], s[4] if len(s) > 4 else False), SCREENS))
    want = {}
    if os.path.exists('ux9test_frames.txt'):
        for l in open('ux9test_frames.txt'):
            n, _, h = l.rstrip('\n').rpartition(' ')
            want[n] = h
    ok = tot = 0
    if PNG:
        import io
        from PIL import Image
        os.makedirs(PNG, exist_ok=True)
    for (name, keys, app, deg, *_v), (h, ppm, log) in zip(SCREENS, res):
        if PNG:
            try: Image.open(io.BytesIO(ppm)).save(os.path.join(PNG, name.replace(' ', '-').replace(',', '').replace('/', '_') + '.png'))
            except Exception as e: print('png', name, e)
        tot += 1
        if want.get(name) == h: ok += 1
        elif not UPDATE: print('FAIL frame', name, h, want.get(name))
    by = {s[0]: r for s, r in zip(SCREENS, res)}
    def check(ok_, what):
        global ok, tot
        tot += 1
        if ok_: ok += 1
        else: print('FAIL', what)
    for n, s in HAS: check(any(s in t for t in final_text(by[n][2])), 'text: %s: %r' % (n, s))
    for n, s in LACKS: check(not any(s in t for t in final_text(by[n][2])), 'drawn: %s: %r' % (n, s))
    for a, b in SAME: check(by[a][0] == by[b][0], 'not the same: %s / %s' % (a, b))
    for a, b in DIFF: check(by[a][0] != by[b][0], 'the same: %s / %s' % (a, b))
    t = final_text(by['chi two-way observed list'][2])
    i = t.index('Edit Mat A') if 'Edit Mat A' in t else -1
    nxt = [s for s in t[i + 1:] if 'Mat ' in s] if i >= 0 else []
    check(nxt[:2] == ['Mat A', 'Mat B'], 'Edit Mat A is not the first row, Mat A, Mat B after it: %r' % nxt[:3])
    if os.path.exists('ux9_frames/before'):
        import io
        from PIL import Image
        for n in BEFORE_SAME:
            p = os.path.join('ux9_frames/before', n.replace(' ', '-').replace(',', '').replace('/', '_') + '.png')
            same = os.path.exists(p) and Image.open(p).convert('RGB').tobytes() == Image.open(io.BytesIO(by[n][1])).convert('RGB').tobytes()
            check(same, 'vanilla frame differs from main: %s' % n)
    if UPDATE:
        with open('ux9test_frames.txt', 'w') as f:
            for (name, *_), (h, *_r) in zip(SCREENS, res): f.write('%s %s\n' % (name, h))
    print('ux9test: passed %d of %d' % (ok, tot))
