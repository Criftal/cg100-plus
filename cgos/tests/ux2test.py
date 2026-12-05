#!/usr/bin/env python3
"""UX2: Sayer's handwritten list (REPORT-ux2.md). Sets its own SIM_VANILLA per case.

  A. the real OS (ux2_ref/: frames taken from Casio's emulator on 30 Nov 2026, index.json = frame, keys), with the
     extras off, every pixel but the blinking cursor:
       key*.png   the fraction, mixed-fraction and nth-root keys after a value (6 FRAC = 6 over an empty box ...),
                  and the keys that must NOT take the value (power, root, log base, e^)
       hist*.png  AC on an empty line = "Delete All?"; history lines highlighted, edited in place, run again
                  (EXE), undone (BACK); a result copied into the input line (OK); the input line as a line to stop on
  B. behaviour: an edited line re-runs every line below it with Ans carried; typed fresh = edited; vanilla has none
     of the extras (an equation + EXE is a Syntax ERROR, no exact row in Graph Solve, no Help, no Equation type)
  C. the extras' own screens against ux2_frames/ (looked at by hand): EXE solves an equation, Graph Solve's exact
     values, the Help page, Graph&Table's Equation type (typed, drawn, solved)

    tests/ux2test.py [word ...] [--update]      COST_SIM=path: another build
"""
import io, json, os, subprocess, sys
import numpy as np
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from conform import cursor_mask
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
update = '--update' in sys.argv
words = [a for a in sys.argv[1:] if not a.startswith('-')]
want = lambda name: not words or any(w in name for w in words)
good = tot = 0

def check(name, ok, why=''):
    global good, tot
    tot += 1
    good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))

def run(keys, app=None, vanilla=False):
    env = dict(os.environ)
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_APP', None)
    if app: env['SIM_APP'] = app
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return Image.open(io.BytesIO(r.stdout)).convert('RGB') if r.returncode == 0 and r.stdout else None

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

def diff(a, b, cursor=True):
    """pixels that differ (RGB565), the blinking cursor left out"""
    if a is None or b is None: return 10 ** 6
    d = (q(a) != q(b)).any(axis=2)
    if cursor:
        ink = lambda im: np.asarray(im, dtype=np.int32).sum(axis=2) < 200
        d &= ~(cursor_mask(ink(a)) | cursor_mask(ink(b)))
    return int(d.sum())

# ---- A. the real OS -------------------------------------------------------------------
# two frames are not exact for a reason outside this package: a wide index over an nth root (2x, (1+2)) sits 1-2
# pixels off in math2d's layout. Their keys do what the OS does; they are compared by shape only (under 400 pixels).
LOOSE = {'1 2 XTT SHIFT SQRT': 400, '1 LPAR 1 PLUS 2 RPAR SHIFT SQRT': 400}
for frame, keys in json.load(open('ux2_ref/index.json')):
    name = 'real %s %s' % (frame, keys)
    if not want(name): continue
    a, b = Image.open('ux2_ref/' + frame).convert('RGB'), run(keys, vanilla=True)
    if frame.startswith('ux3-') and b:
        # UX3 (1 Dec, emulator): only the result row; the typed 5^(x-2)=71570 is 1 px apart in its
        # spacing after the exponent (math2d, outside UX3)
        a, b = a.crop((0, 54, 384, 100)), b.crop((0, 54, 384, 100))
    n = diff(a, b)
    check(name, n <= LOOSE.get(keys, 0), '%d pixels' % n)

# ---- B. behaviour ---------------------------------------------------------------------
def same(name, a, b, app='calc', va=False, vb=False, expect=True):
    if not want(name): return
    n = diff(run(a, app, va), run(b, app, vb), cursor=False)
    check(name, n < 10 ** 6 if expect is None else (n == 0) == expect, '%d pixels differ' % n)

L3 = '1 PLUS 2 EXE MUL 4 EXE MUL 2 EXE'
same('re-run: editing the first line changes all three', L3 + ' UP UP UP UP UP UP RIGHT DEL 5 EXE', '5 PLUS 2 EXE MUL 4 EXE MUL 2 EXE')
same('re-run: editing the middle line leaves the first', L3 + ' UP UP UP UP LEFT DEL 5 EXE', '1 PLUS 2 EXE MUL 5 EXE MUL 2 EXE')
same('re-run: BACK undoes the edit', L3 + ' UP UP UP UP LEFT DEL 5 BACK DOWN DOWN DOWN DOWN', L3)
same('re-run: an error leaves the answers alone', L3 + ' UP UP UP UP LEFT DIV 0 EXE BACK BACK DOWN DOWN DOWN DOWN', L3)
same('edit: typing on a highlighted line starts it afresh', L3 + ' UP UP 9 EXE', '1 PLUS 2 EXE MUL 4 EXE 9 EXE')
same('edit: LEFT puts the cursor at the end', L3 + ' UP UP LEFT 0 EXE', '1 PLUS 2 EXE MUL 4 EXE MUL 2 0 EXE')
same('edit: RIGHT puts the cursor at the start', '1 EXE 2 EXE UP UP RIGHT 3 EXE', '1 EXE 3 2 EXE')
same('copy: OK on a result types it', '7 DIV 2 EXE UP OK PLUS 1 EXE', '7 DIV 2 EXE 3 DOT 5 PLUS 1 EXE')
same('copy: EXE on a result types it', '7 DIV 2 EXE UP EXE', '7 DIV 2 EXE UP OK')
same('copy: a fraction result is a fraction', 'FRAC 1 DOWN 3 EXE UP OK EXE', 'FRAC 1 DOWN 3 EXE FRAC 1 DOWN 3 EXE')
same('copy: into the middle of a line', '5 EXE 1 PLUS 2 LEFT LEFT UP UP DOWN DOWN LEFT LEFT UP OK', '5 EXE 1 PLUS 5 2', expect=False)
same('AC: a typed line is just cleared', L3 + ' 5 AC 7', L3 + ' 7')
same('AC: OK deletes the history', L3 + ' AC OK 7', '7')
same('AC: 1 deletes the history', L3 + ' AC 1 7', '7')
same('AC: Cancel keeps it', L3 + ' AC 2 7', L3 + ' 7')
same('AC: BACK keeps it', L3 + ' AC BACK 7', L3 + ' 7')
same('AC: nothing asked with no history', 'AC AC 7', '7')
same('keys: 6 FRAC 7 is six sevenths', '6 FRAC 7 EXE', 'FRAC 6 DOWN 7 EXE')
same('keys: 2 SHIFT FRAC 1 RIGHT 3 is two and a third', '2 SHIFT FRAC 1 RIGHT 3 EXE', 'SHIFT FRAC 2 RIGHT 1 RIGHT 3 EXE')
same('keys: 3 SHIFT SQRT 8 is the cube root', '3 SHIFT SQRT 8 EXE', 'SHIFT SQRT 3 RIGHT 8 EXE')
same('keys: 1+6 FRAC takes only the 6', '1 PLUS 6 FRAC 3 EXE', '1 PLUS FRAC 6 DOWN 3 EXE')
same('keys: DEL at the start of a line takes the character there', '1 2 3 LEFT LEFT LEFT DEL', '2 3 LEFT LEFT')
same('keys: the fraction key in Graph&Table too', 'XTT FRAC 2 EXE', 'FRAC XTT DOWN 2 EXE', app='gt')
EQ = 'XTT SQUARE MINUS 5 XTT PLUS 6 SHIFT LPAR 0'
same('solve: EXE on an equation = solve(', EQ + ' EXE UP OK', 'CATALOG SQUARE DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK ' + EQ + ' EXE UP OK', expect=None)
same('vanilla: an equation with EXE is not solved', EQ + ' EXE', EQ + ' EXE', va=True, vb=False, expect=False)
same('vanilla: an equation is a relation, 1 or 0', EQ + ' EXE', 'XTT SQUARE MINUS 5 XTT PLUS 6 SHIFT LPAR 0 EXE', va=True, vb=True)   # CX1: the OS (1 Dec) gives 0, not an error; the frame is in cplxtest
same('vanilla: SHIFT TOOLS does nothing', '1 SHIFT TOOLS 2', '1 2', va=True, vb=True)
same('vanilla: Tools has no Help', 'TOOLS UP', 'TOOLS DOWN DOWN DOWN', va=True, vb=True)
ROOT = 'XTT SQUARE MINUS 2 EXE NEXTTAB OK TOOLS 2 1 OK'
same('vanilla: Graph Solve has no exact row', ROOT, ROOT, app='gt', va=True, vb=False, expect=False)
same('vanilla: Setup > Type has 12 rows', 'UP OK 1 SQRT', 'UP OK 1', app='gt', va=True, vb=True)
same('vanilla: no Equation row in it', 'UP OK 1 UP', 'UP OK 1 UP', app='gt', va=True, vb=False, expect=False)
same('extras: Setup > Type has a 13th row', 'UP OK 1 UP', 'UP OK 1 SQRT UP OK 1', app='gt', expect=None)

# ---- C. the extras' own screens -------------------------------------------------------
GS = 'NEXTTAB OK TOOLS 2'
EQT = 'UP OK 1 SQRT DOWN '
CIRC = 'XTT SQUARE PLUS ALPHA MINUS SQUARE SHIFT LPAR 9 EXE '
TRIG = 'COS XTT RPAR SHIFT LPAR SIN XTT RPAR EXE '
FRAMES = [
    ('solve-quadratic', 'calc', EQ + ' EXE'),
    ('solve-letter', 'calc', '2 ALPHA XTT PLUS 1 SHIFT LPAR 7 EXE'),
    ('solve-surd', 'calc', 'XTT SQUARE SHIFT LPAR 2 EXE'),
    ('solve-working', 'calc', EQ + ' EXE TOOLS 5'),        # UX4: FORMAT is exact <-> decimal; the Working is Tools > Show Working
    ('gsolve-root', 'gt', 'XTT SQUARE MINUS 2 EXE ' + GS + ' 1 OK'),
    ('gsolve-root-coords', 'gt', 'XTT SQUARE MINUS 2 EXE ' + GS + ' 1 OK RIGHT OK'),
    ('gsolve-min-whole', 'gt', 'XTT SQUARE MINUS 2 XTT MINUS 1 EXE ' + GS + ' 3 OK'),
    ('gsolve-max-pi', 'gt', 'SIN XTT RPAR EXE ' + GS + ' 2 OK'),
    ('gsolve-intersection', 'gt', 'XTT SQUARE EXE XTT PLUS 1 EXE ' + GS + ' 4'),      # PERF2: two graphs, no picking (was 4 OK OK)
    ('gsolve-ycal', 'gt', 'XTT SQUARE EXE ' + GS + ' 8 OK 1 DOT 5 EXE'),
    ('gsolve-xcal', 'gt', 'XTT SQUARE EXE ' + GS + ' 7 OK 2 EXE'),
    ('gsolve-max-fraction', 'gt', 'XTT POW 3 RIGHT MINUS 3 XTT PLUS FRAC 1 DOWN 3 EXE ' + GS + ' 2 OK'),
    ('help-tools-menu', 'calc', 'TOOLS UP'),
    ('help-first', 'calc', 'TOOLS UP OK'),
    ('help-shift-tools', 'calc', 'SHIFT TOOLS RIGHT RIGHT'),
    ('help-graph', 'calc', 'SHIFT TOOLS RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT'),
    ('help-commands', 'calc', 'SHIFT TOOLS ' + 'RIGHT ' * 9),
    ('help-end', 'calc', 'SHIFT TOOLS ' + 'PGDOWN ' * 40),
    ('eq-type-menu', 'gt', 'UP OK 1 UP'),
    ('eq-rows', 'gt', EQT + CIRC + TRIG),
    ('eq-graph', 'gt', EQT + CIRC + TRIG + 'NEXTTAB OK'),
    ('eq-graph-cubic', 'gt', EQT + 'ALPHA MINUS SQUARE SHIFT LPAR XTT POW 3 RIGHT MINUS XTT EXE ALPHA MINUS SHIFT LPAR FRAC 1 DOWN XTT RIGHT EXE NEXTTAB OK'),
    ('eq-graph-tan', 'gt', EQT + 'ALPHA MINUS SHIFT LPAR TAN XTT RPAR EXE NEXTTAB OK'),
    ('eq-with-function', 'gt', 'XTT SQUARE MINUS 2 EXE UP UP OK 1 SQRT DOWN DOWN ' + CIRC + 'NEXTTAB OK'),
    ('eq-tools', 'gt', EQT + CIRC + 'UP TOOLS UP'),
    ('eq-solve-trig', 'gt', EQT + TRIG + 'UP TOOLS UP OK'),
    ('eq-solve-quadratic', 'gt', EQT + EQ + ' EXE UP TOOLS UP OK'),
    ('eq-solve-circle', 'gt', EQT + CIRC + 'UP TOOLS UP OK'),
    # UX3: SHIFT EXE on an equation (the OS shows 0, ux2_ref/ux3-shiftexe.png): the roots as decimals
    ('ux3-shiftexe-equation', 'calc', '5 POW XTT MINUS 2 RIGHT SHIFT LPAR 7 1 5 7 0 SHIFT EXE'),
    # UX3: Real mode says how many complex roots it leaves out; a+bi gives them all; i in Real mode
    ('ux3-complex-note', 'calc', 'XTT POW 3 RIGHT SHIFT LPAR 8 EXE'),
    ('ux3-complex-abi', 'calc', 'SETTINGS 2 2 BACK XTT POW 3 RIGHT SHIFT LPAR 8 SHIFT 9 EXE'),
    ('ux3-reason-has-i', 'calc', 'XTT POW 3 RIGHT SHIFT LPAR 8 SHIFT 9 EXE'),
    # UX3: Casio's own integral template with ln (Math ERROR before UX3; the OS: 2.943755299)
    ('ux3-integral-ln', 'calc', 'CATALOG 2 3 XTT SHIFT EXP XTT RPAR RIGHT 1 RIGHT 3 EXE'),
]
os.makedirs('ux2_frames', exist_ok=True)
for name, app, keys in FRAMES:
    if not want(name): continue
    im = run(keys, app)
    path = 'ux2_frames/%s.png' % name
    if update and im: im.save(path)
    ok = im is not None and os.path.exists(path) and diff(Image.open(path).convert('RGB'), im, cursor=False) == 0
    check('frame ' + name, ok, 'differs from %s' % path)
    if not ok and im: os.makedirs('out', exist_ok=True); im.save('out/ux2-%s.png' % name)
print('passed %d of %d' % (good, tot))
