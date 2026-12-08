#!/usr/bin/env python3
"""EZ1: four of Sayer's calculator notes (7 Dec), against the real OS (emulator frames in tests/ez1_ref,
saved with ~/dev/cg100/emu.sh: a US unit, so only screens inside an app are compared).
    tests/ez1test.py [-v]
1. Settings: the list stays where it is when a toggle is switched or a sub-list closes (the OS keeps its
   scroll); picking a row off the screen with its number scrolls just far enough. + on as well (12 rows).
2. The x10 Key setting: (1) Power types a plain x10 and a power box (1/2x10^3 = 500, Ans in front at the
   start of a line); (2) Sci Notation types the small x10 mark, digits after it on the line (1/2x10 3 =
   5x10^-4, alone it is 1x10^n); (3) the x10 box (the factory setting: the history shows it in brackets).
   Each typed, evaluated and compared with the OS; the Settings value survives a restart; a x10 number is
   one value in every app (Graph&Table's table of 1/2x10^3 x was 500 at x = 1).
3. Graph&Table: the cursor shows in a power's exponent, nested, after LEFT/RIGHT, and blinks (the BLINK
   key is the blink's off phase); the small cursor's place and height, as the OS's (Calculate too).
4. Catalog: BACK goes up one level, from the root it closes (Calculate, Graph&Table while typing,
   Recursion; CG100+'s Catalog the same).
Prints 'passed N of M'."""
import io, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
from conform import cursor_mask
SIM = os.environ.get('EZ1_SIM', '../sim/build/sim')     # (EZ1_SIM: another build, e.g. main's)
VERB = '-v' in sys.argv
REF = 'ez1_ref'
SCRAPE = 'ref/scrape/frames'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def run(keys, vanilla=True, **kw):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_ANS', 'SIM_SLOW'): env.pop(k, None)
    env.update(SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_SLOW='1', SIM_RAD='1')
    if vanilla: env['SIM_VANILLA'] = '1'
    env.update(kw)
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env)
    return p.stdout, p.stderr.decode('latin-1')

def img(ppm):
    return Image.open(io.BytesIO(ppm)).convert('RGB')

def q(im):
    a = np.asarray(im.convert('RGB'), int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

def off(ppm, ref, masked=False, box=None):
    """pixels that differ from the reference (masked: the text cursor left out, as the screen suites do)"""
    a, b = img(ppm), Image.open(ref).convert('RGB')
    d = (q(a) != q(b)).any(axis=2)
    if masked:
        ink = lambda im: np.asarray(im, dtype=np.int32).sum(axis=2) < 200
        d &= ~(cursor_mask(ink(a)) | cursor_mask(ink(b)))
    if box:
        m = np.zeros(d.shape, bool); m[box[1]:box[3], box[0]:box[2]] = True; d &= m
    return int(d.sum())

def shown(log, value):
    """the value drawn as a result (SIM_MATHLOG: "MATH x y text") after the last key"""
    return re.search(r'^MATH -?\d+ -?\d+ %s$' % re.escape(value), last_text(log), re.M) is not None

def last_text(log):
    i = log.rfind('KEY ')
    return log[log.find('\n', i) + 1:] if i >= 0 else log

# every simulator run at once
JOBS = {}
def want(keys, vanilla=True, **kw):
    JOBS[(keys, vanilla, tuple(sorted(kw.items())))] = None
def got(keys, vanilla=True, **kw):
    return JOBS[(keys, vanilla, tuple(sorted(kw.items())))]

D8, U3 = 'DOWN ' * 8, 'UP UP UP '
SET = '1 SETTINGS '
S1 = [  # (name, keys, reference)
    ('rows 5-9 after DOWN x8, UP x3', SET + D8 + U3, 'settings-scrolled-up3.png'),
    ('pi/root Result switched off: the rows stay', SET + D8 + U3 + 'OK', 'settings-pirt-off-stays.png'),
    ('... and on again: the rows stay', SET + D8 + U3 + 'OK OK', 'settings-pirt-on-stays.png'),
    ('the x10 Key sub-list', SET + D8 + U3 + 'OK OK DOWN OK', 'settings-x10-sublist.png'),
    ('BACK from the sub-list: the rows stay', SET + D8 + U3 + 'OK OK DOWN OK BACK', 'settings-x10-back-stays.png'),
    ('7 then 1 from the top: scrolled just to the row', SET + '7 1', 'settings-x10-pick1-scrolls.png'),
]
X = {1: 'power', 2: 'sci', 3: 'box'}
def xk(o, rest): return '1 SETTINGS 7 %d BACK ' % o + rest
S2 = []
for o in (1, 2, 3):
    S2 += [('(%d) the key types' % o, xk(o, '2 EXP10'), 'x10-%s-key.png' % X[o], True),
           ('(%d) 2 x10 3' % o, xk(o, '2 EXP10 3'), 'x10-%s-typed.png' % X[o], True),
           ('(%d) EXE' % o, xk(o, '2 EXP10 3 EXE'), 'x10-%s-exe.png' % X[o], True),
           ('(%d) 1/2 x10 3 EXE' % o, xk(o, '2 EXP10 3 EXE 1 DIV 2 EXP10 3 EXE'), 'x10-%s-div.png' % X[o], True)]
S2 += [('(2) x10 2 alone EXE is 100', xk(2, '2 EXP10 3 EXE 1 DIV 2 EXP10 3 EXE EXP10 2 EXE'), 'x10-sci-alone.png', True),
       ('(3) x10 2 alone EXE is a Syntax ERROR', xk(3, '2 EXP10 3 EXE 1 DIV 2 EXP10 3 EXE EXP10 2 EXE'), 'x10-box-alone-error.png', True)]
GT = '5 XTT POW 2 '
S3 = [  # (name, keys, reference, pixels allowed) the cursor compared too
    ('x^2: the cursor in the exponent', GT, 'gt-pow-cursor.png', 0),
    ('x^2^3: the cursor in the nested exponent', GT + 'POW 3', 'gt-nested-cursor.png', 0),
    ('LEFT LEFT, the blink off', GT + 'POW 3 LEFT LEFT BLINK', 'gt-nested-left2-off.png', 0),
    ('RIGHT x3 +1 LEFT x3, the blink off', GT + 'POW 3 LEFT LEFT RIGHT RIGHT RIGHT PLUS 1 LEFT LEFT LEFT BLINK', 'gt-plus1-off.png', 30),
    ('... the blink on', GT + 'POW 3 LEFT LEFT RIGHT RIGHT RIGHT PLUS 1 LEFT LEFT LEFT', 'gt-plus1-cursor.png', 30),
]
# Calculate's small cursor (scraped OS frames)
CALC = [('POW', '99a3a6a'), ('4 EXP10 5', '5fbdd962'), ('4 EXP10 5 LEFT', '7730873a'), ('2 POW SHIFT MINUS 1', 'e97f32c7'),
        ('8 POW FRAC 2 DOWN 3', '622e9fed'), ('2 POW 1 0 0', '787fdf8b'), ('2 POW 1 0', '4c89d23f')]
GTF = GT + 'POW 3 LEFT LEFT RIGHT RIGHT RIGHT PLUS 1 LEFT LEFT LEFT '
# (the emulator is a US unit: its Function Analysis list has one row more, Simplification, so its
#  scrollbar is shorter: 18 px; the UK list is the scrape's)
S4 = [  # (name, keys, reference, pixels allowed, cursor masked)
    ('Calculate: Catalog > Function Analysis', '1 CATALOG DOWN OK', 'cat-fa-list.png', 18, False),   # (see below)
    ('Calculate: BACK goes up to the Catalog', '1 CATALOG DOWN OK BACK', 'cat-fa-back-root.png', 0, False),
    ('Calculate: Catalog > Variable Data', '1 CATALOG ' + D8 + 'OK', 'cat-vd-list.png', 0, False),
    ('Calculate: ... > Variable Data > Statistics', '1 CATALOG ' + D8 + 'OK OK', 'cat-vd-stat.png', 0, False),
    ('Calculate: BACK goes up one level', '1 CATALOG ' + D8 + 'OK OK BACK', 'cat-vd-stat-back.png', 0, False),
    ('Graph&Table typing: Catalog > Function Analysis', GTF + 'CATALOG DOWN OK', 'gt-cat-fa-list.png', 18, False),
    ('Graph&Table typing: BACK to the Catalog', GTF + 'CATALOG DOWN OK BACK', 'gt-cat-back-root.png', 0, False),
    ('Graph&Table typing: BACK again, the line', GTF + 'CATALOG DOWN OK BACK BACK', 'gt-cat-back-typing.png', 30, True),
    ('Recursion: History (no data) OK, then BACK closes', '7 CATALOG DOWN OK BACK', 'recur-cat-back-closed.png', 0, False),
]
for _, k, _r in S1: want(k)
for _, k, _r, _m in S2: want(k)
for _, k, _r, _a in S3: want(k)
for k, _f in CALC: want('1 ' + k)
for _, k, _r, _a, _m in S4: want(k)
# + on
PLUS = ['1 SETTINGS UP UP UP', '1 SETTINGS UP UP UP OK', '1 SETTINGS UP UP UP UP UP UP UP UP OK',
        '1 SETTINGS UP UP UP UP UP UP UP UP', '5 XTT POW 2', '5 XTT POW 2 BLINK', '5 XTT POW 2 POW 3 LEFT LEFT',
        '5 XTT POW 2 POW 3 LEFT LEFT BLINK', '1 CATALOG UP UP UP OK', '1 CATALOG UP UP UP OK BACK',
        '1 CATALOG UP UP UP OK BACK BACK', '1 CATALOG DOWN OK BACK BACK']
for k in PLUS: want(k, False)
want(xk(1, '1 DIV 2 EXP10 3 EXE EXP10 2 EXE'))
want(xk(2, '1 DIV 2 EXP10 SHIFT MINUS 3 EXE'))
want(xk(2, '2 EXP10 DEL'))
GT_TABLE = '5 1 DIV 2 EXP10 3 RIGHT MUL XTT EXE DOWN DOWN OK'      # Graph&Table, y1 = 1÷2×10□3·x, Display Table
want(GT_TABLE)
with ThreadPoolExecutor(16) as ex:
    keys = list(JOBS)
    for k, r in zip(keys, ex.map(lambda j: run(j[0], j[1], **dict(j[2])), keys)): JOBS[k] = r

# ---- 1. Settings ------------------------------------------------------------------------------------
for name, k, ref in S1:
    n = off(got(k)[0], os.path.join(REF, ref))
    check('settings: ' + name, n == 0, '%d px off %s' % (n, ref))
# + on: Unlimited Integers (row 11 of 13) switched: the rows stay (the labels' columns the same before and after)
# (EZ3: Lowercase Letters is row 10 now, so pi/root Result, row 6, is 8 UPs from the top)
for a, b, what in [('1 SETTINGS UP UP UP', '1 SETTINGS UP UP UP OK', 'Unlimited Integers'),
                   ('1 SETTINGS UP UP UP UP UP UP UP UP', '1 SETTINGS UP UP UP UP UP UP UP UP OK', 'pi/root Result')]:
    x, y = q(img(got(a, False)[0])), q(img(got(b, False)[0]))
    same = (x[60:200, 30:290] == y[60:200, 30:290]).all()
    check('settings +on: %s switched, the rows stay' % what, same, '')

# ---- 2. x10 Key ---------------------------------------------------------------------------------------
for name, k, ref, masked in S2:
    n = off(got(k)[0], os.path.join(REF, ref), masked)
    check('x10 key ' + name, n <= 30, '%d px off %s' % (n, ref))
w = last_text(got(xk(1, '1 DIV 2 EXP10 3 EXE EXP10 2 EXE'))[1])
check('x10 key (1): 1/2x10^3 = 500, then x10^2 alone is Ans x10^2 = 50000', ' 500\n' in w + '\n' and '50000' in w, w[-200:])
w = last_text(got(xk(2, '1 DIV 2 EXP10 SHIFT MINUS 3 EXE'))[1])
check('x10 key (2): 1/2 x10 -3 = 500 (the mark binds its number)', '500' in w, w[-200:])
x, y = got(xk(2, '2 EXP10 DEL'))[0], run('1 2', True)[0]
check('x10 key (2): DEL takes the whole mark (one character)', q(img(x)).tobytes() == q(img(y)).tobytes(), '')
# (3), the factory setting, outside Calculate (no EXE brackets there): y1 = 1÷2×10□3·x is 0.0005 at x = 1, not 500
w = last_text(got(GT_TABLE)[1])
check('x10 key (3): Graph&Table table of 1/2x10^3 x is 0.0005 at x = 1 (it was 500)',
      re.search(r'^TEXT \d+ \d+ 0\.0005$', w, re.M) is not None and not re.search(r'^TEXT \d+ \d+ 500$', w, re.M), w[-200:])
# the setting is kept (CG100P.CFG)
with tempfile.TemporaryDirectory() as d:
    run('1 SETTINGS 7 1 BACK', True, SIM_STORE=d)
    w = last_text(run('1 1 DIV 2 EXP10 3 EXE', True, SIM_STORE=d)[1])
    check('x10 key (1) kept after a restart: 1/2x10^3 = 500', '500' in w, w[-160:])

# ---- 3. Graph&Table cursor ------------------------------------------------------------------------------
for name, k, ref, allow in S3:
    n = off(got(k)[0], os.path.join(REF, ref))
    check('cursor: ' + name, n <= allow, '%d px off %s' % (n, ref))
for k, f in CALC:
    n = off(got('1 ' + k)[0], os.path.join(SCRAPE, f + '.png'))
    check('cursor: Calculate %s, the cursor as the OS draws it' % k, n == 0, '%d px off %s' % (n, f))
for a in ('5 XTT POW 2', '5 XTT POW 2 POW 3 LEFT LEFT'):
    on, offp = q(img(got(a, False)[0])), q(img(got(a + ' BLINK', False)[0]))
    d = (on != offp).any(axis=2)
    ys, xs = np.nonzero(d)
    ok = d.sum() > 0 and xs.max() - xs.min() <= 3 and ys.min() >= 40
    check('cursor +on: %s blinks (on and off differ only in the bar)' % a, ok, '%d px' % d.sum())

# ---- 4. Catalog ------------------------------------------------------------------------------------------
for name, k, ref, allow, masked in S4:
    n = off(got(k)[0], os.path.join(REF, ref), masked)
    check('catalog: ' + name, n <= allow, '%d px off %s' % (n, ref))
w = last_text(got('1 CATALOG UP UP UP OK BACK', False)[1])
check('catalog +on: BACK from Algebra goes up to the Catalog', 'Catalog' in w and 'Algebra' in w, w[-200:])
w = last_text(got('1 CATALOG UP UP UP OK BACK BACK', False)[1])
check('catalog +on: BACK again closes it', 'Catalog' not in w, w[-200:])
w = last_text(got('1 CATALOG DOWN OK BACK BACK', False)[1])
check('catalog +on: Function Analysis, BACK BACK closes it', 'Catalog' not in w, w[-200:])

print('passed %d of %d' % (passed, total))
