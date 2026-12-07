#!/usr/bin/env python3
"""UX4: the Working viewer and the Working text, FORMAT exact <-> decimal (crit1 findings 2 and 3).

1. Working text: the rows the viewer is given (SIM_TEXTLOG=1: "WORKQ" the question, "WORK" each row, whole),
   for CRITIQUE-1's tasks 1, 2, 5, 6, 7, 10, 11, 19 and two forms of each Formula Solver section, against
   worktest_expected.txt (each checked by hand against the mark scheme's wording; --update writes it again).
2. FORMAT: on every kind of answer, one press changes it and a second press brings back the same screen.
3. The viewer: its title row, frames (worktest_frames.txt), DOWN / PGDOWN / PGUP, how many presses a long
   Working takes, nothing of it with CG100+'s extras off.

    tests/worktest.py [word ...] [-v] [--update]      COST_SIM=path: another build
Run without SIM_VANILLA."""
import hashlib, os, re, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
UPDATE, VERBOSE = '--update' in sys.argv, '-v' in sys.argv
words = [a for a in sys.argv[1:] if not a.startswith('-')]
src = open('../tools/mkcatalog.py', encoding='latin1').read()
order = lambda name: re.findall(r"'(\w+)\(\)'", re.search(name + r' = \[(.*?)\]', src, re.S).group(1))
PICK = {}
for menu, rows in (('SQUARE', order('ALG_ORDER')), ('EXP', order('CALC_ORDER'))):
    for k, n in enumerate(rows):
        PICK.setdefault(n, 'CATALOG %s %sOK ' % (menu, 'DOWN ' * k))

# Casio codes in the log, as a student reads them
CODES = [(b'\xe6\x47', 'θ'), (b'\xe6\x40', 'α'), (b'\xe6\x51', 'σ'), (b'\xe6\x4b', 'μ'), (b'\xe6\x4f', 'π'), (b'\xe6\x4a', 'λ'), (b'\xe5\xca', '⁻¹'),
         (b'\xe5\xd1', '₁'), (b'\xe5\xd2', '₂'), (b'\xe5\xd3', '₃'), (b'\x7f\x53', '∞')] + \
        [(bytes([0xe5, 0xc0 + d]), '⁰¹²³⁴⁵⁶⁷⁸⁹'[d]) for d in range(10)] + \
        [(b'\x86', '√'), (b'\xb9', '/'), (b'\xa9', '×'), (b'\x87', '−'), (b'\x99', '−'), (b'\x90', 'x'),
         (b'\x9c', '°'), (b'\x10', '≤'), (b'\x12', '≥'), (b'\xb1', '±'), (b'\xbb', '÷')]

def readable(line):
    b = re.sub(rb'\\x([0-9a-f]{2})', lambda m: bytes([int(m.group(1), 16)]), line.encode('latin-1'))
    table = dict(CODES)
    pat = re.compile(b'|'.join(re.escape(c) for c in sorted(table, key=len, reverse=True)))
    return pat.sub(lambda m: table[m.group(0)].encode(), b).decode('utf-8', 'replace')

def run(app, keys, deg=False, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1')
    env.pop('SIM_VANILLA', None); env.pop('SIM_DEG', None)
    if deg: env['SIM_DEG'] = '1'
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return r.stdout, r.stderr.decode('latin-1')

def working(app, keys, deg=False):
    _, log = run(app, keys, deg)
    rows = [l for l in log.splitlines() if l.startswith('WORK')]
    q = max([i for i, l in enumerate(rows) if l.startswith('WORKQ')], default=-1)
    return [readable(l) for l in (rows[q:] if q >= 0 else [])]

def title(app, keys, deg=False):
    _, log = run(app, keys, deg)
    last = log[log.rfind('\nKEY ') + 1:] if '\nKEY ' in log else log
    t = [m.group(1) for m in re.finditer(r'^TEXT -?\d+ \d+ (Working.*)$', last, re.M)]
    return t[-1] if t else None

def h(app, keys, deg=False, vanilla=False):
    return hashlib.md5(run(app, keys, deg, vanilla)[0]).hexdigest()[:12]

T1 = 'SIN 2 XTT RPAR DIV SIN XTT RPAR PLUS COS 2 XTT RPAR DIV COS XTT RPAR SHIFT LPAR 3 EXE '   # sin2x cosec x + cos2x sec x = 3
SW = 'TOOLS 5'                                                          # Tools > Show Working
GP = 'TOOLS 3 2 DOWN DOWN SQRT 2 RIGHT FRAC 4 EXE SQRT 2 RIGHT FRAC 2 EXE 8 EXE NEXTTAB '   # a = √2/4, r = √2/2, n = 8 (NOV2FIX1: under the Σ term and n from rows)
FS = 'NEXTTAB TOOLS 2'                                                  # Result tab, Tools > Show Working
# name, app, keys, degrees
WORK = [
    ('t01 trig in Calculate, degrees', 'calc', T1 + SW, True),
    ('t01 trig in Calculate, radians', 'calc', T1 + SW, False),
    ('t01 trigsolve factorised', 'calc', PICK['trigsolve'] + 'SIN 2 XTT RPAR SHIFT LPAR COS XTT RPAR COMMA XTT COMMA 0 COMMA 3 6 0 EXE ' + SW, True),
    ('t01 trigsolve sin2 = 1 - cos2', 'calc', PICK['trigsolve'] + '2 SIN XTT RPAR SQUARE PLUS COS XTT RPAR SHIFT LPAR 1 COMMA XTT COMMA 0 COMMA 3 6 0 EXE ' + SW, True),
    ('t02 statpts', 'calc', PICK['statpts'] + 'XTT POW 3 RIGHT MINUS 3 XTT SQUARE MINUS 9 XTT PLUS 5 EXE ' + SW, False),
    ('t10 sumseries', 'calc', PICK['sumseries'] + 'SQRT 2 RIGHT FRAC 4 RIGHT LPAR SQRT 2 RIGHT FRAC 2 RIGHT RPAR POW XTT MINUS 1 RIGHT COMMA XTT COMMA 1 COMMA 8 EXE ' + SW, False),
    ('t11 rform', 'calc', PICK['rform'] + 'COS XTT RPAR MINUS 4 SIN XTT RPAR EXE ' + SW, True),
    ('t19 binomial 3 terms', 'calc', PICK['binomial'] + 'LPAR 1 PLUS XTT RPAR POW 1 FRAC 2 RIGHT RIGHT COMMA XTT COMMA 3 EXE ' + SW, False),
    # Formula Solver: Mechanics
    ('t05 forces and friction', 'equation', 'TOOLS 1 3 0 EXE 2 EXE DOWN DOT 3 EXE DOWN 0 DOT 5 EXE ' + FS, True),
    ('t06 energy and work', 'equation', 'TOOLS 1 7 5 EXE DOWN 2 EXE 6 EXE 1 0 SIN 1 5 RIGHT EXE DEL DOWN 4 EXE 1 0 EXE ' + FS, True),
    ('t07 moments', 'equation', 'TOOLS 1 5 6 EXE 1 0 0 EXE 1 EXE 1 EXE 5 0 EXE 2 EXE ' + FS, True),
    ('t07 moments in g', 'equation', 'TOOLS 1 5 6 EXE 1 0 ALPHA COMMA EXE 1 EXE 1 EXE 5 ALPHA COMMA EXE 2 EXE ' + FS, True),
    ('suvat', 'equation', 'TOOLS 1 1 2 0 EXE 0 EXE DOWN 9 DOT 8 EXE ' + FS, True),
    # Formula Solver: Pure
    ('t10 geometric series exact', 'equation', GP + 'TOOLS 2', False),
    ('arithmetic series', 'equation', 'TOOLS 3 1 3 EXE 2 EXE 1 0 EXE ' + FS, False),
    ('triangle', 'equation', 'TOOLS 3 3 5 EXE 6 EXE DOWN 5 0 EXE ' + FS, True),
    # Formula Solver: Further
    ('energy on a slope', 'equation', 'TOOLS 4 3 2 0 EXE DOWN 9 EXE 4 EXE 3 0 EXE DOWN FRAC SQRT 3 DOWN 4 9 EXE ' + FS, True),
    ('vertical circle', 'equation', 'TOOLS 4 5 DOT 5 EXE 2 EXE DOWN 8 EXE DOWN DOWN DOWN 0 EXE ' + FS, True),
    # Formula Solver: Normal
    ('t16 normal find mu and sigma', 'equation', 'TOOLS 2 2 5 DOT 9 EXE DOT 6 EXE DOWN 6 DOT 1 EXE DOT 8 EXE ' + FS, False),
    ('normal P from x', 'equation', 'TOOLS 2 1 1 0 EXE DOWN DOWN 8 EXE 2 EXE ' + FS, False),
    ('normal x from P', 'equation', 'TOOLS 2 1 DOWN DOT 9 7 5 EXE DOWN 8 EXE 2 EXE ' + FS, False),
]
LOG = '5 POW XTT MINUS 2 RIGHT SHIFT LPAR 7 1 5 7 0 EXE '
# FORMAT on every kind of answer: name, app, keys
FMT = [
    ('equation solved by EXE (a list)', 'calc', LOG, False),
    ('trig equation, radians (a list)', 'calc', T1, False),
    ('quadratic with surds (a list)', 'calc', 'XTT SQUARE MINUS XTT MINUS 1 SHIFT LPAR 0 EXE', False),
    ('statpts (labelled points)', 'calc', PICK['statpts'] + 'XTT POW 3 RIGHT MINUS 2 XTT EXE', False),
    ('sumseries (a surd)', 'calc', PICK['sumseries'] + 'SQRT 2 RIGHT FRAC 4 RIGHT LPAR SQRT 2 RIGHT FRAC 2 RIGHT RPAR POW XTT MINUS 1 RIGHT COMMA XTT COMMA 1 COMMA 8 EXE', False),
    ('binomial (an expression)', 'calc', PICK['binomial'] + 'LPAR 1 PLUS XTT RPAR POW 1 FRAC 2 RIGHT RIGHT COMMA XTT COMMA 3 EXE', False),
    ('rform (R and an angle)', 'calc', PICK['rform'] + 'COS XTT RPAR MINUS 4 SIN XTT RPAR EXE', False),
    ('integrate (a fraction)', 'calc', PICK['integrate'] + 'XTT SQUARE COMMA XTT COMMA 0 COMMA 2 EXE', False),
    ('Casio fraction (vanilla)', 'calc', '1 FRAC 3 EXE', True),
    ('Casio surd (vanilla)', 'calc', 'SQRT 8 EXE', True),
    ('Formula Solver exact result', 'equation', GP, False),
]

expected, got = {}, {}
if os.path.exists('worktest_expected.txt'):
    name = None
    for l in open('worktest_expected.txt', encoding='utf-8').read().splitlines():
        if l.startswith('## '): name = l[3:]; expected[name] = []
        elif name is not None and l: expected[name].append(l)
frames_exp = {}
if os.path.exists('worktest_frames.txt'):
    for l in open('worktest_frames.txt').read().splitlines():
        if l.strip(): n, v = l.rsplit(' ', 1); frames_exp[n] = v
frames = {}
passed = total = 0
def want(name): return not words or any(w in name for w in words)
def check(name, ok, why=''):
    global passed, total
    total += 1; passed += bool(ok)
    if not ok or VERBOSE: print(('ok   ' if ok else 'FAIL ') + name + (': ' + why if why and not ok else ''))

for name, app, keys, deg in WORK:
    if not want(name): continue
    rows = working(app, keys, deg)
    got[name] = rows
    if VERBOSE: print('## ' + name + '\n' + '\n'.join(rows))
    check('working: ' + name, rows and (UPDATE or rows == expected.get(name)),
          'got\n    ' + '\n    '.join(rows) + '\n  want\n    ' + '\n    '.join(expected.get(name, ['(none)'])))
    check('no caret, no "=0" form: ' + name, rows and not any(re.search(r'\^[^(]', r) or r.endswith('=0') and 'Use' in r for r in rows))   # (^( is a 2D power in the log)

for name, app, keys, vanilla in FMT:
    if not want(name): continue
    a, b, c = (h(app, keys + f, vanilla=vanilla) for f in ('', ' FORMAT', ' FORMAT FORMAT'))
    check('FORMAT changes it: ' + name, a != b)
    check('FORMAT twice: the same again: ' + name, a == c)

# the Formula Solver keeps a value typed exactly: √2/4 stays √2/4, and its answer is exact
if want('field'):
    rows = working('equation', GP + 'TOOLS 2')
    check('field: √2/4 typed is √2/4 in the Working', rows and rows[0].startswith('WORKQ a=(√(2))/(4), r=(√(2))/(2), n=8'), rows[0] if rows else '')
    check('Sum n exact: 15(1+√2)/32', any(r == 'WORK Sum n = (15(1+√(2)))/(32)' for r in rows))
    mg = working('equation', 'TOOLS 1 5 6 EXE 1 0 ALPHA COMMA EXE 1 EXE 1 EXE 5 ALPHA COMMA EXE 2 EXE ' + FS, True)   # (UX5: q from Q)
    check('G typed for g is shown as g', any('g' in r and 'G' not in r for r in mg[1:]))
    check('G typed for g is g in the first row too (W=10g)', mg and 'W=10g' in mg[0] and 'G' not in mg[0], mg[0] if mg else '')

# the viewer
if want('viewer'):
    long = ('calc', T1 + SW, True)
    check('viewer: title "Working: solve"', title(*long) == 'Working: solve', str(title(*long)))
    check('viewer: title "Working: trigsolve"', title('calc', WORK[2][2], True) == 'Working: trigsolve', str(title('calc', WORK[2][2], True)))
    check('viewer: title names the form', title('equation', GP + 'TOOLS 2') == 'Working: Geometric Series', str(title('equation', GP + 'TOOLS 2')))
    # presses to the end: the frame stops changing
    seen, n = h('calc', T1 + SW, True), 0
    for n in range(1, 30):
        f = h('calc', T1 + SW + ' DOWN' * n, True)
        if f == seen: break
        seen = f
    check('viewer: the 12-row trig Working ends within 10 DOWN presses (16 before)', n - 1 <= 10, '%d presses' % (n - 1))
    pg = h('calc', T1 + SW + ' PGDOWN', True)
    check('viewer: PGDOWN moves a page', pg != h('calc', T1 + SW, True) and pg != h('calc', T1 + SW + ' DOWN', True))
    check('viewer: PGDOWN PGUP is back at the top', h('calc', T1 + SW + ' PGDOWN PGUP', True) == h('calc', T1 + SW, True))
    check('viewer: UP at the top does nothing', h('calc', T1 + SW + ' UP', True) == h('calc', T1 + SW, True))
    check('viewer: any other key closes it', h('calc', T1 + SW + ' AC', True) == h('calc', T1, True))
    for nm, app, keys, deg in [('trig first page', *long), ('trig down 3', 'calc', T1 + SW + ' DOWN DOWN DOWN', True),
                               ('trig page 2', 'calc', T1 + SW + ' PGDOWN', True), ('trig end', 'calc', T1 + SW + ' PGDOWN' * 6, True),
                               ('geometric series', 'equation', GP + 'TOOLS 2', False),
                               ('energy (rows carried on)', 'equation', WORK[9][2], True), ('moments in g', 'equation', WORK[11][2], True),
                               ('statpts', 'calc', WORK[4][2], False), ('sumseries', 'calc', WORK[5][2], False),
                               ('rform in decimals: the number first', 'calc', PICK['rform'] + 'COS XTT RPAR MINUS 4 SIN XTT RPAR EXE FORMAT', True)]:
        frames[nm] = h(app, keys, deg)
        check('viewer frame: ' + nm, UPDATE or frames[nm] == frames_exp.get(nm), frames[nm])
    # extras off: TOOLS has no Show Working, FORMAT is Casio's
    check('viewer: extras off, Calculate TOOLS 5 opens nothing', h('calc', '1 FRAC 3 EXE TOOLS 5', vanilla=True) == h('calc', '1 FRAC 3 EXE TOOLS', vanilla=True))

if UPDATE and not words:
    with open('worktest_expected.txt', 'w', encoding='utf-8') as f:
        for n, rows in got.items(): f.write('## ' + n + '\n' + '\n'.join(rows) + '\n\n')
    with open('worktest_frames.txt', 'w') as f:
        for n, v in frames.items(): f.write(n + ' ' + v + '\n')
print('worktest: passed %d of %d' % (passed, total))
