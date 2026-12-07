#!/usr/bin/env python3
"""tpl1test: the Equation app's extra types (TPL1, src/x_eqx.c): Trig Solve,
Simultaneous (Curves), Circle (3 points / equation), Numerical Methods (sign
change, Newton-Raphson, fixed point, trapezium rule).

Each screen's frame against tpl1test_frames.txt (every frame was looked at;
PNGs in tests/tpl1_frames/), the text drawn (SIM_TEXTLOG) for the labelled
rows, and behaviours (FORMAT twice, BACK, extras off = Casio's three types).
    python3 tests/tpl1test.py [-v] [--update]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv

def run(keys, deg=False, vanilla=False):
    env = dict(os.environ, SIM_APP='equation', SIM_TEXTLOG='1')
    env.pop('SIM_VANILLA', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if deg: env['SIM_DEG'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

D3 = 'DOWN DOWN DOWN '
TRIG = D3 + 'EXE '
SIMC = D3 + 'DOWN EXE '
CIRC = D3 + 'DOWN DOWN EXE '
NUM = D3 + 'DOWN DOWN DOWN EXE '
EQ1 = 'SIN 2 XTT RPAR SHIFT LPAR COS XTT RPAR EXE '                      # sin(2x)=cos(x)
EQREJ = 'SIN 2 XTT RPAR DIV SIN XTT RPAR PLUS COS 2 XTT RPAR DIV COS XTT RPAR SHIFT LPAR 3 EXE '   # CRITIQUE-1 task 1
F = 'XTT POW 3 RIGHT MINUS 2 XTT MINUS 5 EXE '                          # x^3-2x-5
SCREENS = [
    # name, keys, degree
    ('type list: Trig Solve lit', D3, False),
    ('type list: last row lit', D3 + 'DOWN DOWN DOWN', False),
    ('trig setup, Radian (0 to 2pi)', TRIG, False),
    ('trig setup, Degree (0 to 360)', TRIG, True),
    ('trig typing', TRIG + 'SIN 2 XTT RPAR', True),
    ('trig setup filled', TRIG + EQ1, True),
    ('trig tools', TRIG + 'TOOLS', True),
    ('trig input descriptions', TRIG + 'TOOLS EXE', True),
    ('trig input descriptions, down 3', TRIG + 'TOOLS EXE DOWN DOWN DOWN', True),
    ('trig result sin2x=cos x', TRIG + EQ1 + 'NEXTTAB', True),
    ('trig result rejected 0 and 360', TRIG + EQREJ + 'NEXTTAB', True),
    ('trig result rejected, FORMAT', TRIG + EQREJ + 'NEXTTAB FORMAT', True),
    ('trig result Radian exact', TRIG + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE NEXTTAB', False),
    ('trig result Radian decimal', TRIG + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE NEXTTAB FORMAT', False),
    ('trig result theta, -180 to 180', TRIG + 'COS SHIFT 2 RPAR SHIFT LPAR MINUS 1 FRAC 2 EXE MINUS 1 8 0 EXE 1 8 0 EXE NEXTTAB', True),
    ('trig no solution', TRIG + 'SIN XTT RPAR SHIFT LPAR 2 EXE NEXTTAB', True),
    ('trig result tools', TRIG + EQ1 + 'NEXTTAB TOOLS', True),
    ('trig working', TRIG + EQ1 + 'NEXTTAB TOOLS EXE', True),
    ('trig missing equation', TRIG + 'NEXTTAB', True),
    ('trig syntax error', TRIG + 'SIN XTT SHIFT LPAR EXE NEXTTAB', True),
    ('simultaneous setup', SIMC, False),
    ('simultaneous descriptions', SIMC + 'TOOLS EXE', False),
    ('simultaneous line and circle', SIMC + 'ALPHA MINUS SHIFT LPAR XTT PLUS 1 EXE XTT SQUARE PLUS ALPHA MINUS SQUARE SHIFT LPAR 2 5 EXE NEXTTAB', False),
    ('simultaneous surds', SIMC + 'ALPHA MINUS SHIFT LPAR 2 XTT EXE XTT SQUARE PLUS ALPHA MINUS SQUARE SHIFT LPAR 1 0 EXE NEXTTAB', False),
    ('simultaneous surds, FORMAT', SIMC + 'ALPHA MINUS SHIFT LPAR 2 XTT EXE XTT SQUARE PLUS ALPHA MINUS SQUARE SHIFT LPAR 1 0 EXE NEXTTAB FORMAT', False),
    ('circle popup', CIRC, False),
    ('circle 3 points setup', CIRC + 'EXE', False),
    ('circle 3 points descriptions', CIRC + 'EXE TOOLS EXE', False),
    ('circle 3 points result', CIRC + 'EXE 6 EXE 2 EXE MINUS 1 EXE 1 EXE 0 EXE MINUS 6 EXE NEXTTAB', False),
    ('circle 3 points on a line', CIRC + 'EXE 0 EXE 0 EXE 1 EXE 1 EXE 2 EXE 2 EXE NEXTTAB', False),
    ('circle equation result', CIRC + 'DOWN EXE XTT SQUARE PLUS ALPHA MINUS SQUARE MINUS 6 XTT PLUS 4 ALPHA MINUS MINUS 1 2 SHIFT LPAR 0 EXE NEXTTAB', False),
    ('circle equation surd radius', CIRC + 'DOWN EXE XTT SQUARE PLUS ALPHA MINUS SQUARE MINUS 2 XTT SHIFT LPAR 7 EXE NEXTTAB', False),
    ('circle equation surd radius, FORMAT', CIRC + 'DOWN EXE XTT SQUARE PLUS ALPHA MINUS SQUARE MINUS 2 XTT SHIFT LPAR 7 EXE NEXTTAB FORMAT', False),
    ('numerical popup', NUM, False),
    ('sign change setup', NUM + 'EXE', False),
    ('sign change descriptions', NUM + 'EXE TOOLS EXE', False),
    ('sign change root', NUM + 'EXE ' + F + '2 EXE 3 EXE NEXTTAB', False),
    ('sign change none', NUM + 'EXE ' + F + '0 EXE 1 EXE NEXTTAB', False),
    ('newton setup', NUM + 'DOWN EXE', False),
    ('newton descriptions', NUM + 'DOWN EXE TOOLS EXE', False),
    # NOV1FIX2: Start as (x1 picked: EXE DOWN EXE) comes before the first value
    ('newton result', NUM + 'DOWN EXE ' + F + 'EXE DOWN EXE 2 EXE NEXTTAB', False),
    ('newton working', NUM + 'DOWN EXE ' + F + 'EXE DOWN EXE 2 EXE NEXTTAB TOOLS EXE', False),
    ('newton steps out of range', NUM + 'DOWN EXE ' + F + 'EXE DOWN EXE 2 EXE 0 EXE NEXTTAB', False),
    ('fixed point result', NUM + 'DOWN DOWN EXE LPAR 2 XTT PLUS 5 RPAR POW 1 DIV 3 RIGHT EXE EXE DOWN EXE 2 EXE NEXTTAB', False),
    ('fixed point descriptions', NUM + 'DOWN DOWN EXE TOOLS EXE', False),
    ('trapezium setup', NUM + 'DOWN DOWN DOWN EXE', False),
    ('trapezium descriptions', NUM + 'DOWN DOWN DOWN EXE TOOLS EXE', False),
    ('trapezium result', NUM + 'DOWN DOWN DOWN EXE XTT SQUARE EXE EXE 0 EXE 1 EXE NEXTTAB', False),     # NOV0FIX2: y values (empty) after f(x)
    ('trapezium result, scrolled', NUM + 'DOWN DOWN DOWN EXE XTT SQUARE EXE EXE 0 EXE 1 EXE NEXTTAB DOWN DOWN DOWN DOWN', False),   # NOV2FIX1
]
# text that must be drawn (SIM_TEXTLOG) on a screen
TEXTS = {
    'trig setup, Radian (0 to 2pi)': ['Trig Solve', 'Eq:', 'From=', 'To=', 'rad'],
    'trig input descriptions': ['Eq: the equation, in x or', 'From: where the range starts'],
    'trig result sin2x=cos x': ['Every root in 0'],
    'trig result rejected 0 and 360': ['Rejected: \\x90 = 0, 360', 'A denominator is 0 there: sin(\\x90)=0'],
    'trig tools': ['Input Descriptions'],
    'trig result tools': ['Show Working'],
    'trig working': ['Working: Trig Solve'],
    'trig missing equation': ['Fill in Eq:'],
    'simultaneous line and circle': ['Solution 1', 'Solution 2'],
    'circle popup': ['Through 3 Points', 'From its Equation'],
    'circle 3 points result': ['Centre=', 'Radius='],
    'circle 3 points on a line': ['The points are on a line'],
    'numerical popup': ['Sign Change', 'Newton-Raphson', 'Fixed-Point Iteration', 'Trapezium Rule'],
    'sign change root': ['f(2)=\\x871', 'f(3)=16', 'so a root lies in 2'],       # NOV2FIX1: the ends as typed, f's letter
    'sign change none': ['Same sign: no root shown'],
    'newton steps out of range': ['Steps: a whole number 1 to 20'],
    'fixed point result': [': root in 2.094'],      # NOV3FIX2: the interval under the values ("converges" is below it now)
    'trapezium result': ['Estimate=', 'Ordinates: 5, Strips: 4'],        # NOV2FIX1: the answer first, then the method
    'trapezium result, scrolled': ['an overestimate'],
}

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

exp = {}
if os.path.exists('tpl1test_frames.txt'):
    for l in open('tpl1test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2]), SCREENS))
got = {}
os.makedirs('tpl1_frames', exist_ok=True)
for (name, keys, deg), (h, ppm, log) in zip(SCREENS, res):
    got[name] = h
    check('frame: ' + name, UPDATE or exp.get(name) == h, h)
    if UPDATE:
        try:
            from PIL import Image
            import io
            Image.open(io.BytesIO(ppm)).save('tpl1_frames/' + name.replace(' ', '-').replace(',', '').replace('/', '') + '.png')
        except Exception as e: print('png', e)
    for t in TEXTS.get(name, []):
        check('text: %s: "%s"' % (name, t), t in log)
    # no programmer notation on any of these screens: [ ] { } or a command's name
    shown = '\n'.join(l for l in log.splitlines() if not l.startswith('SIM'))
    check('no [ ] { } or command name: ' + name, not any(c in shown for c in '[]{}') and 'trigsolve' not in shown and 'circle3' not in shown and 'signchange' not in shown)

# behaviours
h = lambda k, deg=False, vanilla=False: run(k, deg, vanilla)[0]
R = TRIG + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE NEXTTAB'
check('FORMAT twice is back to the exact result', h(R + ' FORMAT FORMAT') == h(R))
check('FORMAT changes a result with exact values', h(R + ' FORMAT') != h(R))
check('BACK from the result is the Setup as it was', h(R + ' BACK') == h(TRIG + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE'))
check('BACK from the Setup is the Type list, Trig Solve lit', h(TRIG + 'BACK') == h(D3))
check('fields are kept after leaving', h(TRIG + EQ1 + 'BACK EXE', True) == h(TRIG + EQ1 + 'UP', True))
check('DEL empties a field', h(TRIG + EQ1 + 'UP DEL UP', True) != h(TRIG + EQ1 + 'UP UP', True))
check('EXE on Execute = NEXTTAB', h(TRIG + EQ1 + 'DOWN DOWN EXE', True) == h(TRIG + EQ1 + 'NEXTTAB', True))
check('UP from Simultaneous wraps to the last extra', h('UP') == h(D3 + 'DOWN DOWN DOWN DOWN DOWN DOWN'))      # NOV3FIX3: Area before it      # HOMES3: Differential Equation is last (NOV2FIX3: Lines and Points before it)
check('Trig Solve in Radian then Degree: To follows the unit', h(TRIG) != h(TRIG, True))
# extras off: Casio's three types, as before
check('extras off: DOWN x3 wraps to Simultaneous', h(D3, vanilla=True) == h('', vanilla=True))
check('extras off: UP goes to Solver', h('UP', vanilla=True) == h('DOWN DOWN', vanilla=True))
check('extras off: no scroll bar, list as Casio', h('', vanilla=True) != h(''))

if UPDATE:
    with open('tpl1test_frames.txt', 'w', encoding='utf-8') as f:
        for n, v in got.items(): f.write(n + ' ' + v + '\n')
print('tpl1test: passed %d of %d' % (passed, total))
