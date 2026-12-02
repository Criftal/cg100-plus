#!/usr/bin/env python3
"""homes2test: the A-level extras put inside Casio's apps (HOMES2, src/x_eqx.c,
matrix_ui.c, equation.c):
  Calculate > Vector tab > TOOLS > Lines & Planes (angle, lines meet, plane, distance, triangle)
  Calculate > Matrix tab > (a matrix) > TOOLS > With Letters > TOOLS: Determinant, Inverse
  Equation > Polynomial > (the editor) > TOOLS: Divide, Factor Theorem, Root Patterns

Each screen's frame against homes2test_frames.txt (every frame was looked at;
PNGs in tests/homes2_frames/), the text drawn (SIM_TEXTLOG) for the labelled
rows, "no [ ] { } or command name" on every screen, and behaviours (FORMAT
twice, BACK, fields kept, VARIABLE, extras off = Casio's menus).
    python3 tests/homes2test.py [-v] [--update]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv

def run(app, keys, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_RAD='1')
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_DEG', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

# Calculate
VT = 'AC NEXTTAB TOOLS '                                     # the Vector list's Tools
LP = VT + 'DOWN DOWN DOWN EXE '                              # > Lines & Planes
ANG = LP + 'EXE '
ANGV = ANG + '1 EXE 2 EXE 2 EXE 3 EXE MINUS 1 EXE 0 EXE '      # a=(1,2,2), b=(3,-1,0)
MEET = LP + 'DOWN EXE '
MEETV = MEET + '0 EXE 1 EXE 1 EXE 1 EXE 0 EXE 1 EXE 2 EXE MINUS 1 EXE 3 EXE 0 EXE 1 EXE 0 EXE '   # meet at (2,1,3)
SKEW = MEET + '0 EXE 0 EXE 0 EXE 1 EXE 0 EXE 0 EXE 0 EXE 1 EXE 1 EXE 0 EXE 1 EXE 0 EXE '
PAR = MEET + '0 EXE 0 EXE 0 EXE 1 EXE 2 EXE 3 EXE 1 EXE 1 EXE 1 EXE 2 EXE 4 EXE 6 EXE '
PLANE = LP + 'DOWN DOWN EXE '
PLANEV = PLANE + '1 EXE 0 EXE 0 EXE 0 EXE 1 EXE 0 EXE 0 EXE 0 EXE 1 EXE '
DIST = LP + 'DOWN DOWN DOWN EXE '
DISTV = DIST + '1 EXE 2 EXE 3 EXE 0 EXE 0 EXE 0 EXE 1 EXE 1 EXE 0 EXE '
TRI = LP + 'DOWN DOWN DOWN DOWN EXE '
TRIV = TRI + '0 EXE 0 EXE DOWN 3 EXE 0 EXE DOWN 0 EXE 4 EXE '        # 2D: (0,0), (3,0), (0,4)
VCTA = 'AC NEXTTAB OK 3 EXE 1 EXE OK 1 EXE 2 EXE 2 EXE BACK '         # VctA = (1, 2, 2)
MO = 'AC NEXTTAB NEXTTAB OK 2 EXE 2 EXE OK 1 EXE 2 EXE 3 EXE 4 EXE '   # MatA 2x2
LET = MO + 'TOOLS UP EXE '                                       # > With Letters
LETX = LET + 'XTT EXE '                                          # x in the first cell
M3 = 'AC NEXTTAB NEXTTAB OK 3 EXE 3 EXE OK 1 EXE 2 EXE 0 EXE 0 EXE 1 EXE 3 EXE 2 EXE 0 EXE 1 EXE TOOLS UP EXE '
M23 = 'AC NEXTTAB NEXTTAB OK 2 EXE 3 EXE OK TOOLS UP EXE '
# Equation: x^3-2x^2-5x+6 (roots 1, -2, 3) in the Polynomial editor
PE = 'DOWN EXE DOWN EXE 1 EXE MINUS 2 EXE MINUS 5 EXE 6 EXE '
PT = PE + 'TOOLS '
DIV = PT + 'DOWN DOWN EXE '
FAC = PT + 'DOWN DOWN DOWN EXE '
RP = PT + 'UP EXE '

SCREENS = [
    # name, app, keys
    ('vector list tools', 'calc', VT),
    ('lines and planes popup', 'calc', LP),
    ('angle setup', 'calc', ANG),
    ('angle descriptions', 'calc', ANG + 'TOOLS EXE'),
    ('angle typing', 'calc', ANG + '1 EXE 2'),
    ('angle setup filled', 'calc', ANGV),
    ('angle result', 'calc', ANGV + 'NEXTTAB'),
    ('angle result FORMAT', 'calc', ANGV + 'NEXTTAB FORMAT'),
    ('angle working', 'calc', ANGV + 'NEXTTAB TOOLS EXE'),
    ('angle 2D perpendicular', 'calc', ANG + '1 EXE 2 EXE DOWN 2 EXE MINUS 1 EXE NEXTTAB'),
    ('angle missing value', 'calc', ANG + '1 EXE NEXTTAB'),
    ('angle VARIABLE none stored', 'calc', ANG + 'VARIABLE'),
    ('angle VARIABLE list', 'calc', VCTA + 'TOOLS DOWN DOWN DOWN EXE EXE VARIABLE'),
    ('angle VARIABLE filled', 'calc', VCTA + 'TOOLS DOWN DOWN DOWN EXE EXE VARIABLE EXE'),
    ('meet setup', 'calc', MEET),
    ('meet descriptions', 'calc', MEET + 'TOOLS EXE'),
    ('meet result', 'calc', MEETV + 'NEXTTAB'),
    ('meet working', 'calc', MEETV + 'NEXTTAB TOOLS EXE'),
    ('meet skew', 'calc', SKEW + 'NEXTTAB'),
    ('meet parallel', 'calc', PAR + 'NEXTTAB'),
    ('plane setup', 'calc', PLANE),
    ('plane result', 'calc', PLANEV + 'NEXTTAB'),
    ('plane working', 'calc', PLANEV + 'NEXTTAB TOOLS EXE'),
    ('distance setup', 'calc', DIST),
    ('distance result', 'calc', DISTV + 'NEXTTAB'),
    ('distance result FORMAT', 'calc', DISTV + 'NEXTTAB FORMAT'),
    ('triangle setup', 'calc', TRI),
    ('triangle result', 'calc', TRIV + 'NEXTTAB'),
    ('triangle working', 'calc', TRIV + 'NEXTTAB TOOLS EXE'),
    ('matrix editor tools', 'calc', MO + 'TOOLS'),
    ('with letters editor', 'calc', LET),
    ('with letters x typed', 'calc', LETX),
    ('with letters typing', 'calc', LET + 'XTT PLUS 1'),
    ('with letters tools', 'calc', LETX + 'TOOLS'),
    ('determinant result', 'calc', LETX + 'TOOLS EXE'),
    ('determinant working', 'calc', LETX + 'TOOLS EXE TOOLS EXE'),
    ('inverse result', 'calc', LETX + 'TOOLS DOWN EXE'),
    ('inverse FORMAT', 'calc', LETX + 'TOOLS DOWN EXE FORMAT'),
    ('inverse working', 'calc', LETX + 'TOOLS DOWN EXE TOOLS EXE'),
    ('inverse 3x3', 'calc', M3 + 'TOOLS DOWN EXE'),
    ('inverse 3x3 FORMAT', 'calc', M3 + 'TOOLS DOWN EXE FORMAT'),
    ('inverse det 0', 'calc', 'AC NEXTTAB NEXTTAB OK 2 EXE 2 EXE OK 1 EXE 2 EXE 2 EXE 4 EXE TOOLS UP EXE TOOLS DOWN EXE'),
    ('with letters not square', 'calc', M23),
    ('polynomial tools', 'equation', PT),
    ('divide popup', 'equation', DIV),
    ('divide x-a setup', 'equation', DIV + 'EXE'),
    ('divide x-a descriptions', 'equation', DIV + 'EXE TOOLS EXE'),
    ('divide x-a result', 'equation', DIV + 'EXE 2 EXE NEXTTAB'),
    ('divide x-a factor', 'equation', DIV + 'EXE 1 EXE NEXTTAB'),
    ('divide x-a working', 'equation', DIV + 'EXE 2 EXE NEXTTAB TOOLS EXE'),
    ('divide px+q result', 'equation', DIV + 'DOWN EXE 2 EXE MINUS 1 EXE NEXTTAB'),
    ('divide quadratic setup', 'equation', DIV + 'DOWN DOWN EXE'),
    ('divide quadratic result', 'equation', DIV + 'DOWN DOWN EXE 1 EXE 0 EXE MINUS 1 EXE NEXTTAB'),
    ('factor setup', 'equation', FAC),
    ('factor descriptions', 'equation', FAC + 'TOOLS EXE'),
    ('factor yes', 'equation', FAC + '3 EXE NEXTTAB'),
    ('factor no', 'equation', FAC + '2 EXE NEXTTAB'),
    ('factor working', 'equation', FAC + '3 EXE NEXTTAB TOOLS EXE'),
    ('factor missing a', 'equation', FAC + 'NEXTTAB'),
    ('root patterns popup', 'equation', RP),
    ('roots k setup', 'equation', RP + 'EXE'),
    ('roots k descriptions', 'equation', RP + 'EXE TOOLS EXE'),
    ('roots 2 alpha', 'equation', RP + 'EXE 2 EXE NEXTTAB'),
    ('roots 2 alpha working', 'equation', RP + 'EXE 2 EXE NEXTTAB TOOLS EXE'),
    ('roots alpha+1', 'equation', RP + 'DOWN EXE 1 EXE NEXTTAB'),
    ('roots alpha-3', 'equation', RP + 'DOWN EXE MINUS 3 EXE NEXTTAB'),
    ('roots 1 over alpha', 'equation', RP + 'DOWN DOWN EXE NEXTTAB'),
    ('roots 1 over alpha working', 'equation', RP + 'DOWN DOWN EXE NEXTTAB TOOLS EXE'),
    ('roots alpha squared', 'equation', RP + 'UP EXE NEXTTAB'),
    ('roots alpha squared working', 'equation', RP + 'UP EXE NEXTTAB TOOLS EXE'),
    ('simultaneous tools unchanged', 'equation', 'EXE EXE TOOLS'),
]
# text that must be drawn (SIM_TEXTLOG) on a screen
TEXTS = {
    'vector list tools': ['Lines & Planes'],
    'lines and planes popup': ['Angle Between Vectors', 'Lines Meet?', 'Plane Through 3 Points', 'Point to Line Distance', 'Triangle From Vectors'],
    'angle setup': ['Vector a', 'Vector b', 'x=', 'y=', 'z='],
    'angle descriptions': ['a: the first vector, its x, y, z', '(z empty: a 2D vector)', 'b: the second vector'],
    'angle result': ['Angle=', 'cos(Angle)='],
    'angle working': ['Working: Angle Between Vectors', 'a=(1, 2, 2), b=(3, -1, 0)'],
    'angle 2D perpendicular': ['perpendicular'],
    'angle missing value': ['Missing Value', 'Fill in y= (Vector a)'],
    'angle VARIABLE none stored': ['No Vector Stored', 'Store one in the Vector tab'],
    'angle VARIABLE list': ['VctA'],
    'meet setup': ['Line 1: point a', 'Line 1: direction b'],
    'meet descriptions': ['a: a point on it', 'b: its direction'],
    'meet result': ['Meet at '],
    'meet skew': ['Skew', 'The lines do not meet'],
    'meet parallel': ['Parallel', 'The lines do not meet'],
    'plane setup': ['Plane: 3 Points', 'Point P', 'Point Q'],
    'plane result': ['Plane: ', 'Normal n='],
    'distance result': ['Distance='],
    'triangle result': ['Area=', '|AB|=', '|AC|=', '|BC|=', 'AB.AC=0: right angle at A'],
    'matrix editor tools': ['With Letters'],
    'with letters editor': ['With Letters'],
    'with letters tools': ['Determinant', 'Inverse', 'Edit'],
    'determinant result': ['det A=', 'No inverse (singular) when'],
    'determinant working': ['Working: Determinant'],
    'inverse det 0': ['det=0: no inverse'],
    'with letters not square': ['Dimension ERROR', 'A square matrix, 2x2 to 4x4'],
    'polynomial tools': ['Edit', 'Delete All', 'Divide', 'Factor Theorem', 'Root Patterns'],
    'divide popup': ['By x-a', 'By px+q'],
    'divide x-a setup': ['Divide by (x-a)', 'f(x)=', 'a='],
    'divide x-a descriptions': ['f(x): the polynomial typed in', 'a: divides by (x-a), e.g. 2'],
    'divide x-a result': ['Quotient=', 'Remainder='],
    'divide x-a factor': ['Remainder 0: it is a factor'],
    'factor yes': ['f(3)=', 'f(3)=0: (\\x90-3) is a factor'],
    'factor no': ['f(2)=', 'Not 0: (\\x90-2) is not a factor', 'Remainder='],
    'factor missing a': ['Fill in a='],
    'root patterns popup': ['New Roots'],
    'roots k descriptions': ['k: each new root is k times'],
    'roots 2 alpha': ['New roots: 2\\xe6@, 2\\xe6A, 2\\xe6B'],
    'roots alpha-3': ['New roots: \\xe6@-3'],
    'roots alpha squared working': ['Square both sides:'],
}
# the answer as drawn in the Working (the WORK lines of SIM_TEXTLOG)
WORK = {
    'roots 2 alpha working': 'So the new equation is w\\xe5\\xc3-4w\\xe5\\xc2-20w+48=0',
    'roots alpha+1 ': None,
    'roots 1 over alpha working': 'So the new equation is 6w\\xe5\\xc3-5w\\xe5\\xc2-2w+1=0',
    'roots alpha squared working': 'So the new equation is w\\xe5\\xc3-14w\\xe5\\xc2+49w-36=0',
    'meet working': 'Every part fits: they meet at (2, 1, 3)',
    'plane working': 'n=PQ',
    'determinant working': 'det=4\\x90-6',
}

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

exp = {}
if os.path.exists('homes2test_frames.txt'):
    for l in open('homes2test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2]), SCREENS))
got = {}
os.makedirs('homes2_frames', exist_ok=True)
for (name, app, keys), (h, ppm, log) in zip(SCREENS, res):
    got[name] = h
    check('frame: ' + name, UPDATE or exp.get(name) == h, h)
    if UPDATE:
        try:
            from PIL import Image
            import io
            Image.open(io.BytesIO(ppm)).save('homes2_frames/' + name.replace(' ', '-').replace('/', '') + '.png')
        except Exception as e: print('png', e)
    texts = [l.split(' ', 3)[3] for l in log.splitlines() if l.startswith('TEXT ') and l.count(' ') >= 3]
    work = [l[5:] for l in log.splitlines() if l.startswith('WORK ')]
    for t in TEXTS.get(name, []):
        check('text: %s: "%s"' % (name, t), any(t in x for x in texts), '' if VERB else ' | '.join(texts[-8:]))
    if WORK.get(name):
        check('working: %s' % name, any(WORK[name] in w for w in work), ' | '.join(work[-4:]))
    # no programmer notation on any screen: [ ] { } or a command's name
    drawn = '\n'.join(texts)
    check('no [ ] { } or command name: ' + name, not any(c in drawn for c in '[]{}') and not any(
        w in drawn for w in ('vangle', 'vmeet', 'vplane', 'vdist', 'vtri', 'mdet', 'minv', 'polydiv', 'factorthm', 'rootmap', 'rootpat')))

# behaviours
h = lambda app, k, vanilla=False: run(app, k, vanilla)[0]
txt = lambda app, k, vanilla=False: run(app, k, vanilla)[2]
check('FORMAT twice is back to the exact result', h('calc', DISTV + 'NEXTTAB FORMAT FORMAT') == h('calc', DISTV + 'NEXTTAB'))
check('FORMAT changes a surd distance', h('calc', DISTV + 'NEXTTAB FORMAT') != h('calc', DISTV + 'NEXTTAB'))
check('FORMAT changes a numeric inverse', h('calc', M3 + 'TOOLS DOWN EXE FORMAT') != h('calc', M3 + 'TOOLS DOWN EXE'))
check('BACK from the result is the Setup as it was', h('calc', ANGV + 'NEXTTAB BACK') == h('calc', ANGV))
check('BACK from the Setup is the Lines & Planes list? no: the Vector list',
      h('calc', ANG + 'BACK') == h('calc', 'AC NEXTTAB'))
check('fields are kept after leaving', h('calc', ANGV + 'BACK ' + VT + 'DOWN DOWN DOWN EXE EXE') != h('calc', ANG))
check('EXE on Execute = NEXTTAB', h('calc', ANGV + 'EXE') == h('calc', ANGV + 'NEXTTAB'))
check('headings are skipped: UP from a: x= goes to Execute', h('calc', ANG + 'UP') == h('calc', ANG + 'DOWN DOWN DOWN DOWN DOWN DOWN'))
check('VARIABLE fills x, y, z (as typing them)', h('calc', VCTA + 'TOOLS DOWN DOWN DOWN EXE EXE VARIABLE EXE NEXTTAB') ==
      h('calc', VCTA + 'TOOLS DOWN DOWN DOWN EXE EXE 1 EXE 2 EXE 2 EXE NEXTTAB'))
check('BACK from the result is the letters editor', h('calc', LETX + 'TOOLS DOWN EXE BACK') == h('calc', LETX))
check('letters are kept after leaving', h('calc', LETX + 'BACK TOOLS UP EXE') == h('calc', LETX + 'LEFT'))
check('BACK from the letters editor is the matrix', h('calc', LETX + 'BACK') == h('calc', MO))
check('BACK from the polynomial setup is the editor', h('equation', FAC + 'BACK') == h('equation', PE))
check('the polynomial is not typed again: a new editor value is used',
      h('equation', 'DOWN EXE DOWN EXE 1 EXE 0 EXE 0 EXE MINUS 8 EXE TOOLS DOWN DOWN DOWN EXE 2 EXE NEXTTAB') != h('equation', FAC + '2 EXE NEXTTAB'))
# extras off: Casio's own menus
check('extras off: Vector list Tools has no Lines & Planes', 'Lines & Planes' not in txt('calc', VT, True))
check('extras off: Vector list Tools has Delete All', 'Delete All' in txt('calc', VT, True))
check('extras off: matrix Tools has no With Letters', 'With Letters' not in txt('calc', MO + 'TOOLS', True))
check('extras off: Polynomial Tools has no Divide', 'Divide' not in txt('equation', PT, True) and 'Delete All' in txt('equation', PT, True))
check('extras off: Polynomial Tools DOWN DOWN wraps to Edit', h('equation', PT + 'DOWN DOWN', True) == h('equation', PT, True))

if UPDATE:
    with open('homes2test_frames.txt', 'w', encoding='utf-8') as f:
        for n, v in got.items(): f.write(n + ' ' + v + '\n')
print('homes2test: passed %d of %d' % (passed, total))
