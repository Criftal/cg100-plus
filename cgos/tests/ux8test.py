#!/usr/bin/env python3
"""UX8: one field editor for every setup field, one EXE flow, f(x) typed once.
    tests/ux8test.py [-v]
1. The real OS (TR emulator, frames in tests/ux8_ref): Casio's Solver line and Polynomial cells open the Catalog
   and Variable (also while typing); SHIFT CATALOG does nothing there; Distribution's number fields take neither.
   The simulator with + off (SIM_VANILLA) is compared pixel by pixel.
2. The field editor in each kind of field (+ on): CATALOG, SHIFT CATALOG (search, commands only), VARIABLE, ALPHA
   FORMAT (Ans) in the x_eqx.c forms (Trig Solve, Newton-Raphson, Discrete (Table), Series Sum, Induction), the
   Formula Solver, Casio's Solver line and coefficient cells. The CRITIQUE-2 tasks: Induction of sum r*r! =
   (n+1)!-1 proved, |sin x| in Trig Solve, nCr in Series Sum, Ans in a Newton-Raphson x1.
3. One EXE flow on every setup screen: EXE on a field moves down without opening it, the last field's EXE lands on
   Execute (the same frame as UP from the first field), EXE on Execute runs (the same frame as NEXTTAB); OK opens a
   field with its value (a default too), AC clears.
4. f(x) typed once: Numerical Methods' Sign Change / Newton-Raphson / Trapezium Rule share theirs, Integration
   Methods' five screens theirs; AC clears it for all; Fixed-Point's g(x) is its own; kept by the save (SIM_STORE).
Prints 'passed N of M'."""
import hashlib, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def run(keys, app='equation', vanilla=False, **kw):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_ANS'): env.pop(k, None)
    env.update(SIM_APP=app, SIM_TEXTLOG='1', SIM_RAD='1')
    if vanilla: env['SIM_VANILLA'] = '1'
    env.update(kw)
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env)
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

def last_frame_text(log):
    """the words drawn after the last key"""
    i = log.rfind('KEY ')
    return log[log.find('\n', i) + 1:] if i >= 0 else log

def pixels_off(ppm, ref):
    from PIL import Image, ImageChops
    import io
    a = Image.open(io.BytesIO(ppm)).convert('RGB')
    b = Image.open(os.path.join('ux8_ref', ref)).convert('RGB')
    d = ImageChops.difference(a, b).convert('L')
    return sum(1 for v in d.getdata() if v > 40)

# ---- 1. Casio's own fields, + off, against the real OS ----------------------------------------------------------
POLY, SOLV = 'DOWN EXE EXE ', 'DOWN DOWN EXE '
REAL = [  # (name, keys, app, reference frame, pixels allowed)
    ('Polynomial cell: CATALOG opens the Catalog', POLY + 'CATALOG', 'equation', 'poly-cell-catalog.png', 10),
    ('Polynomial cell: VARIABLE opens Variable', POLY + 'VARIABLE', 'equation', 'poly-cell-variable.png', 10),
    ('Polynomial cell typing: CATALOG opens the Catalog', POLY + '5 CATALOG', 'equation', 'poly-typing-catalog.png', 60),
    ('Solver line: VARIABLE opens Variable', SOLV + 'VARIABLE', 'equation', 'solver-variable.png', 10),
    ('Solver line: SHIFT CATALOG does nothing', SOLV + 'SHIFT CATALOG', 'equation', 'solver-shift-catalog-nothing.png', 10),
]
for name, keys, app, ref, allow in REAL:
    n = pixels_off(run(keys, app, vanilla=True)[1], ref)
    check('real OS: ' + name, n <= allow, '%d px off %s' % (n, ref))

def same(a, b, app='equation', vanilla=False, **kw):
    return run(a, app, vanilla, **kw)[0] == run(b, app, vanilla, **kw)[0]

def close(a, b, app='equation', allow=0, **kw):
    """the two frames differ in at most allow pixels"""
    from PIL import Image, ImageChops
    import io
    x = Image.open(io.BytesIO(run(a, app, **kw)[1])).convert('RGB')
    y = Image.open(io.BytesIO(run(b, app, **kw)[1])).convert('RGB')
    return sum(1 for v in ImageChops.difference(x, y).convert('L').getdata() if v > 40) <= allow

def same_head(a, b, y1, app='equation', **kw):
    """NOV0FIX3: the same answer: the frames agree above y1, the scrollbar left out (the Working under the
    answer follows the input as typed, so it differs)"""
    from PIL import Image
    import io
    x = Image.open(io.BytesIO(run(a, app, **kw)[1])).convert('RGB').crop((0, 0, 376, y1))
    y = Image.open(io.BytesIO(run(b, app, **kw)[1])).convert('RGB').crop((0, 0, 376, y1))
    return x.tobytes() == y.tobytes()

def words(keys, app='equation', vanilla=False, **kw):
    return last_frame_text(run(keys, app, vanilla, **kw)[2])

for van in (True, False):
    tag = '+off' if van else '+on'
    w = words(SOLV + 'CATALOG', vanilla=van)
    check(tag + ' Solver line: CATALOG opens the Catalog', 'Catalog' in w and 'Numeric Calc' in w, w[-200:])
    w = words(SOLV + '3 CATALOG 4 1', vanilla=van)
    check(tag + ' Solver line typing: Catalog > Numeric Calc > 1 types the Abs template', not same(SOLV + '3 CATALOG 4 1', SOLV + '3', vanilla=van), '')
    w = words(SOLV + '3 VARIABLE', vanilla=van)
    check(tag + ' Solver line typing: VARIABLE opens Variable', 'Variable' in w and 'Alpha' in w, w[-200:])
    w = words('DOWN EXE EXE 5 VARIABLE', vanilla=van)
    check(tag + ' Polynomial typing: VARIABLE opens Variable', 'Variable' in w and 'Alpha' in w, w[-200:])
    check(tag + ' Simultaneous cell: CATALOG opens the Catalog', 'Catalog' in words('EXE EXE CATALOG', vanilla=van))
    # Distribution's number fields (Casio's): the OS takes neither key (tests/ux8_ref/dist-*)
    check(tag + ' Distribution x field: CATALOG does nothing', same('EXE DOWN DOWN CATALOG', 'EXE DOWN DOWN', 'dist', van))
    check(tag + ' Distribution x typing: CATALOG does nothing', same('EXE DOWN DOWN 3 CATALOG', 'EXE DOWN DOWN 3', 'dist', van))
w = words(SOLV + 'SHIFT CATALOG')
check('+on Solver line: SHIFT CATALOG opens the search', 'Search' in w, w[-200:])

# ---- 2. the field editor in every kind of CG100+ field -------------------------------------------------------------
TS = 'DOWN DOWN DOWN EXE '                          # Equation > Trig Solve
NM = 'DOWN DOWN DOWN DOWN DOWN DOWN EXE '           # Equation > Numerical Methods
R, N = 'ALPHA 6 ', 'ALPHA 8 '
for name, keys, app in [
        ('Trig Solve Eq', TS, 'equation'), ('Trig Solve From', TS + 'DOWN ', 'equation'),
        ('Newton-Raphson f(x)', NM + '2 ', 'equation'), ('Series Sum Term', 'TOOLS 2 ', 'recur'),
        ('Induction Sum', 'TOOLS 3 DOWN ', 'recur'), ('Integration Methods By Parts', 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE DOWN EXE ', 'calc'),
        ('Linearise x1', 'NEXTTAB TOOLS 2 DOWN ', 'stat')]:
    w = words(keys + 'CATALOG', app)
    check('field %s: CATALOG opens the Catalog' % name, 'Catalog' in w and 'Probability' in w, w[-160:])
    w = words(keys + 'SHIFT CATALOG', app)
    check('field %s: SHIFT CATALOG opens the search' % name, 'Search' in w, w[-160:])
    w = words(keys + 'VARIABLE', app)
    check('field %s: VARIABLE opens Variable' % name, 'Variable' in w and 'Alpha' in w, w[-160:])
    w = words(keys + '2 CATALOG', app)
    check('field %s typing: CATALOG opens the Catalog' % name, 'Catalog' in w, w[-160:])
    check('field %s: CATALOG then BACK leaves the field as it was' % name, same(keys + 'CATALOG BACK', keys, app))
# the search from a field offers commands only (no screens: they would open over the field)
w = words(TS + 'SHIFT CATALOG ALPHA 1 ALPHA LPAR')      # "ar..."? letters typed straight: a r
check('field search: no screens offered', 'Formula Solver' not in w, w[-200:])
check('Discrete (Table) cell: CATALOG opens the Catalog', 'Catalog' in words('TOOLS 1 CATALOG', 'dist') or 'Catalog' in words('UP EXE CATALOG', 'dist'))
check('Hypothesis Test (Distribution > Binomial > TOOLS) p field: CATALOG opens the Catalog', 'Catalog' in words('EXE TOOLS 3 DOWN CATALOG', 'dist'))
check('Hypothesis Test p field: VARIABLE opens Variable', 'Variable' in words('EXE TOOLS 3 DOWN VARIABLE', 'dist'))
check('Hypothesis Test p typing: CATALOG opens the Catalog', 'Catalog' in words('EXE TOOLS 3 DOWN 1 CATALOG', 'dist'))
check('Least n field: CATALOG opens the Catalog', 'Catalog' in words('EXE TOOLS 4 CATALOG', 'dist'))
check('r-th Success field: VARIABLE opens Variable', 'Variable' in words('EXE TOOLS 5 VARIABLE', 'dist'))
check('Formula Solver field: CATALOG opens the Catalog', 'Catalog' in words('TOOLS 1 5 7 EXE CATALOG'))
check('Formula Solver field: VARIABLE opens Variable', 'Variable' in words('TOOLS 1 5 7 EXE VARIABLE'))

# CRITIQUE-2 task 14 (OCR Y420 Nov20 Q7): sum r*r! = (n+1)!-1 by induction, x! from CATALOG > Probability > 1
IND = 'TOOLS 3 ' + R + 'MUL ' + R + 'CATALOG 3 1 EXE LPAR ' + N + 'PLUS 1 RPAR CATALOG 3 1 MINUS 1 EXE '
w = words(IND + 'EXE' + ' DOWN' * 12, 'recur')
check('induction r*r! = (n+1)!-1: proved (EXE on Execute runs)', 'They are equal' in w or 'true for all n' in w, w[-300:])
check('induction r*r! = (n+1)!-1: not an error', 'ERROR' not in words(IND + 'EXE', 'recur'))
w = words('TOOLS 3 ' + R + 'MUL ' + R + 'CATALOG 3 1 EXE LPAR ' + N + 'PLUS 1 RPAR CATALOG 3 1 EXE NEXTTAB' + ' DOWN' * 12, 'recur')
check('induction r*r! = (n+1)!: not proved', 'They are equal' not in w and 'true for all n' not in w, w[-200:])
# |sin x| = 1/2 in Trig Solve (Abs from CATALOG > Numeric Calc > 1)
TSA = TS + 'CATALOG 4 1 SIN XTT RPAR RIGHT SHIFT LPAR 1 FRAC 2 RIGHT EXE '
# the roots are drawn in the maths font (not in the text log): the same frame as sin(x)^2=1/4, whose roots are 30, 150, 210, 330
check('Trig Solve |sin x|=1/2: the roots of sin(x)^2=1/4', same_head(TSA + 'NEXTTAB', TS + 'SIN XTT RPAR SQUARE SHIFT LPAR 1 FRAC 4 RIGHT EXE NEXTTAB', 192, SIM_DEG='1'))
check('Trig Solve |sin x|=1/2: four roots, not an error', 'Every root' in words(TSA + 'NEXTTAB', SIM_DEG='1'))
# nCr in Series Sum: sum of 5Cr, r=1..5 = 31
check('Series Sum 5Cr, r=1 to 5: 31 (the frame of 31/5 summed 5 times)', same_head('TOOLS 2 5 CATALOG 3 3 ' + R + 'EXE DOWN 5 EXE EXE', 'TOOLS 2 3 1 FRAC 5 RIGHT EXE DOWN 5 EXE EXE', 70, 'recur'))
# Ans (ALPHA FORMAT) as Newton-Raphson's x1, Ans=1: x2=1.5 for x^2-2
# (NOV1FIX2: Start as is the row after f(x), left as it is with DOWN)
NR = NM + '2 XTT SQUARE MINUS 2 EXE DOWN ALPHA FORMAT EXE '
check('Newton-Raphson x1=Ans typed on the lit field', not same(NR, NM + '2 XTT SQUARE MINUS 2 EXE DOWN EXE', SIM_ANS='1'))
check('Newton-Raphson x1=Ans (Ans=1): the result of x1=1', same(NR + 'NEXTTAB', NM + '2 XTT SQUARE MINUS 2 EXE DOWN 1 EXE NEXTTAB', SIM_ANS='1'))
# a stored variable: VARIABLE > Alpha > A in Trig Solve's To (A=90)
w = words(TS + 'SIN XTT RPAR SHIFT LPAR 0 EXE EXE VARIABLE 1 1 EXE NEXTTAB', SIM_DEG='1', SIM_VARS='A=180')
check('Trig Solve sin x=0, To=A (VARIABLE > Alpha > A, A=180): two roots (0, 180), not three', w.count(' x=') == 2 and 'ERROR' not in w, w[-200:])

# ---- 3. one EXE flow ----------------------------------------------------------------------------------------------
def exe_to_execute(name, keys, app, n):
    """n EXE from the first field land on Execute (the frame of UP from the first field); EXE there runs"""
    check('EXE flow %s: %d EXE reach Execute' % (name, n), same(keys + 'EXE ' * n, keys + 'UP', app), '')
    # NOV2FIX1: against NEXTTAB from the same lit Execute (Trapezium's 6 rows scroll: UP shows the list scrolled)
    check('EXE flow %s: EXE on Execute runs' % name, same(keys + 'UP EXE', keys + 'UP NEXTTAB', app), '')
TI = 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE '
TE = 'TOOLS DOWN DOWN DOWN DOWN DOWN DOWN EXE '
SCREENS = [
    ('Trig Solve', TS + 'SIN XTT RPAR EXE UP ', 'equation', 3),
    ('Simultaneous (Curves)', 'DOWN DOWN DOWN DOWN EXE ', 'equation', 3),
    ('Circle 3 points', 'DOWN DOWN DOWN DOWN DOWN EXE EXE ', 'equation', 6),
    ('Sign Change', NM + '1 ', 'equation', 3),
    ('Newton-Raphson', NM + '2 ', 'equation', 5),      # NOV1FIX2: EXE on Start as opens its list, EXE picks
    ('Fixed-Point', NM + '3 ', 'equation', 5),
    ('Trapezium', NM + '4 ', 'equation', 5),       # NOV0FIX2: f(x), y values, From, To; NOV2FIX1: Ordinates (EXE skips Strips, which follows it)
    ('By Substitution', TI + 'EXE ', 'calc', 4),
    ('Mean Value', TI + 'DOWN DOWN DOWN EXE ', 'calc', 4),
    ('Binomial Expansion', TE + 'EXE ', 'calc', 3),   # NOV1FIX2: Bracket, Terms, Term in x^k
    ('R Form', 'TOOLS UP UP UP EXE ', 'calc', 3),
    ('Series Sum', 'TOOLS 2 ', 'recur', 3),
    ('Induction', 'TOOLS 3 ', 'recur', 2),
    ('Linearise', 'NEXTTAB TOOLS 2 ', 'stat', 5),
]
for name, keys, app, n in SCREENS:
    exe_to_execute(name, keys, app, n)
# Newton-Raphson after x1 (CRITIQUE-2: Steps opened for editing): x1 EXE, then EXE EXE reach Execute
NR1 = NM + '2 XTT SQUARE MINUS 2 EXE EXE EXE 1 EXE '      # NOV1FIX2: f, Start as x0 (EXE EXE), x0=1: on Steps
check('Newton-Raphson: EXE on Steps moves on (does not open it)', same(NR1 + 'EXE', NR1 + 'DOWN'))
# Trig Solve's From: EXE no longer empties it; OK opens it with 0 and the cursor at the end
T1 = TS + 'SIN XTT RPAR EXE '
check('Trig Solve: EXE on From keeps 0 and moves to To', same(T1 + 'EXE', T1 + 'DOWN'))
check('Trig Solve: OK opens From with its 0 (cursor at the end)', 'From=' in words(T1 + 'OK') and not same(T1 + 'OK', T1 + 'OK AC'))
check('Trig Solve: OK on To (360), DEL DEL 0 0: To=300', same(T1 + 'DOWN OK DEL DEL 0 0 EXE', T1 + 'DOWN 3 0 0 EXE', SIM_DEG='1'))
check('Trig Solve: a default left as it was stays the default', same(T1 + 'DOWN OK EXE', T1 + 'DOWN DOWN'))
check('Trig Solve: AC clears the opened field', same(T1 + 'DOWN OK AC 1 8 0 EXE', T1 + 'DOWN 1 8 0 EXE'))
check('Formula Solver: EXE moves down, OK opens', same('TOOLS 1 5 7 EXE EXE', 'TOOLS 1 5 7 EXE DOWN') and not same('TOOLS 1 5 7 EXE OK', 'TOOLS 1 5 7 EXE DOWN'))

# ---- 4. f(x) typed once ------------------------------------------------------------------------------------------
F = '3 POW XTT RIGHT SQRT XTT RIGHT MINUS 1 '      # 3^x root x - 1 (AQA 7357/1 Nov20 Q14)
SC = NM + '1 ' + F + 'EXE 0 EXE 1 EXE NEXTTAB '
check('shared f(x): Newton-Raphson after Sign Change starts from its f(x)',
      same(SC + 'BACK BACK EXE 2 DOWN 1 EXE NEXTTAB', NM + '2 ' + F + 'EXE 1 EXE NEXTTAB'))
check('shared f(x): Trapezium after Sign Change too',
      same(SC + 'BACK BACK EXE 4', NM + '4 ' + F + 'EXE UP'))
check('shared f(x): Fixed-Point g(x) is its own (empty)',
      same(SC + 'BACK BACK EXE 3', NM + '3'))
check('shared f(x): AC on f(x) clears it for the others',
      same(SC + 'BACK BACK EXE 2 AC BACK EXE 1', NM + '1 DOWN 0 EXE 1 EXE UP UP UP'))
IP = TI + 'EXE XTT SIN XTT RPAR EXE BACK '
check('shared f(x): Integration Methods Mean Value starts from By Substitution\'s f(x)',
      close(IP + 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE DOWN DOWN DOWN EXE', TI + 'DOWN DOWN DOWN EXE XTT SIN XTT RPAR EXE UP', 'calc', 40))
with tempfile.TemporaryDirectory() as st:
    run(NM + '1 ' + F + 'EXE BACK BACK HOME', SIM_STORE=st)
    a = run(NM + '2', SIM_STORE=st)[0]
    b = run(NM + '2 ' + F + 'EXE UP')[0]
    check('shared f(x): kept by the save (SIM_STORE, a new run)', a == b)

print('passed %d of %d' % (passed, total))
