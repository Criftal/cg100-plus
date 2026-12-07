#!/usr/bin/env python3
"""PFIX3: numbers that answer the question asked (AQA 7357/1 Jun25 Q14, Q15b, Q15c).
    tests/pfix3test.py [-v] [--update]
1. sim --cas (SIM_WORK=1, SIM_CASTEXT=1): the lines a mark depends on, word for word, + on and + off (SIM_VANILLA:
   the same CAS): integrate( / intparts( / intsub( between limits where the curve crosses the x-axis: "Crosses the
   x-axis at x = pi/2", each part [F(x)] from .. to .., "Area = pi + |-3pi| = 4pi", the note under the answer
   "Area (crosses at pi/2) = 4pi" (Casio's value -2pi stays the answer); no area lines when it does not cross or
   only touches; newton( Working: the general step x(n+1) = x(n) - f/f' with f and f' put in, as one fraction,
   = (4x(n)^3+3)/(6x(n)^2-4); fixedpt( Working: x(n+1) = g(x(n)), each value from the one before.
2. Key scripts from HOME as a student types them (SIM_TEXTLOG for the words drawn; frame hashes in
   pfix3test_frames.txt, PNGs in tests/pfix3_frames/): Calculate: search AREA > (NOV3FIX3) Equation > Area, 4x sin 2x, 0 to pi, x-axis
   (Q14), FORMAT, TOOLS > Show Working; Casio's integral template (+ on: the area line, FORMAT, Working;
   + off: Casio's value alone); TOOLS > Integration Methods > By Parts / By Substitution with limits;
   Graph&Table > Graph Solve > integral dx (+ on: where it crosses, Area = part + part = total; + off: Casio's);
   Equation > Numerical Methods > Newton-Raphson (Q15b, c): Start as x0 / x1, the Result rows named from it,
   the Working's iteration formula; Fixed-Point Iteration the same; Sign Change keeps its sentence.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
X, PI, NEG, DIV, SQ, CU = '\x90', '\xe6O', '\x87', '\xb9', '\xe5\xc2', '\xe5\xc3'
XN, XN1 = 'x\xe5\xde', 'x\xe5\xde\xe5\xdb\xe5\xce'
S0, S1, S2, S3 = '\xe70', '\xe5\xd1', '\xe72', '\xe73'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(vanilla=False, angle='deg', app=None, **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    e['SIM_DEG' if angle == 'deg' else 'SIM_RAD'] = '1'
    if app: e['SIM_APP'] = app
    e.update(kw)
    return e

# ---- 1. the CAS: lines word for word ----------------------------------------------------------------------------
def cas(cmd, vanilla=False):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(vanilla, SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

Q14 = 'integrate(4xsin(2x),x,0,pi)'
AREA14 = ['Crosses the x-axis at x = (%s)%s(2)' % (PI, DIV), 'So the area is in 2 parts:',
          '[F(x)] from 0 to (%s)%s(2) = %s' % (PI, DIV, PI), '[F(x)] from (%s)%s(2) to %s = %s3%s' % (PI, DIV, PI, NEG, PI),
          'Area = %s + |%s3%s| = 4%s' % (PI, NEG, PI, PI)]
NR = ['f\'(x)= ((-4)+(6*(x**2)))', 'Each step: new x = x - f(x)/f\'(x)',
      '%s = %s - (2%s%s-4%s-3)%s(6%s%s-4)' % (XN1, XN, XN, CU, XN, DIV, XN, SQ),
      '= (%s(6%s%s-4)-(2%s%s-4%s-3))%s(6%s%s-4)' % (XN, XN, SQ, XN, CU, XN, DIV, XN, SQ),
      '= (4%s%s+3)%s(6%s%s-4)' % (XN, CU, DIV, XN, SQ)]
CAS = [  # (name, command, vanilla, must contain, must not contain)
    ('integrate 4x sin 2x, 0 to pi: Casio value, the area 4pi (Q14)', Q14, False,
     ['= ((-2)*pi)', 'area: Area (crosses at %s/2) = 4%s' % (PI, PI), 'F(x)= (sin((2*x))+((-2)*x*cos((2*x))))', 'F(b)-F(a)= ((-2)*pi)'] + AREA14, []),
    ('integrate 4x sin 2x, + off: the same CAS', Q14, True, ['= ((-2)*pi)'] + AREA14, []),
    ('integrate x^2-1, 0 to 3: crosses at 1, area 22/3', 'integrate(x^(2)-1,x,0,3)', False,
     ['= 6', 'area: Area (crosses at 1) = 22/3', '[F(x)] from 0 to 1 = %s(2)%s(3)' % (NEG, DIV), '[F(x)] from 1 to 3 = (20)%s(3)' % DIV,
      'Area = |%s(2)%s(3)| + (20)%s(3) = (22)%s(3)' % (NEG, DIV, DIV, DIV)], []),
    ('integrate sin x, 0 to 2pi: 0, the area 4', 'integrate(sin(x),x,0,2pi)', False,
     ['= 0', 'area: Area (crosses at %s) = 4' % PI, 'Area = 2 + |%s2| = 4' % NEG], []),
    ('integrate x^3, -1 to 2: crosses at 0', 'integrate(x^(3),x,-1,2)', False, ['area: Area (crosses at 0) = 17/4'], []),
    ('integrate x^2, 0 to 1: no crossing, no area lines', 'integrate(x^(2),x,0,1)', False, ['= (1/3)'], ['Crosses', 'Area']),
    ('integrate x sin x, 0 to pi: no crossing', 'integrate(xsin(x),x,0,pi)', False, ['= pi'], ['Crosses', 'Area']),
    ('integrate (x-1)^2, 0 to 3: touches the axis only', 'integrate((x-1)^(2),x,0,3)', False, ['= 3'], ['Crosses', 'Area']),
    ('integrate between limits the wrong way round: no area lines', 'integrate(x^(2)-1,x,3,0)', False, ['= (-6)'], ['Crosses']),
    ('intparts 4x sin 2x, 0 to pi: the area (By Parts)', 'intparts(4xsin(2x),x,0,pi)', False,
     ['Integral: (sin((2*x))+((-2)*x*cos((2*x))))', 'Upper - lower: ((-2)*pi)', 'area: Area (crosses at %s/2) = 4%s' % (PI, PI)] + AREA14, []),
    ('intsub 2x(x^2-1)^3, U=x^2-1, 0 to 2: the area in x', 'intsub(2x(x^(2)-1)^(3),U=x^(2)-1,0,2)', False,
     ['= 20', 'Crosses the x-axis at x = 1', 'area: Area (crosses at 1) = 41/2', 'Area = |%s(1)%s(4)| + (81)%s(4) = (41)%s(2)' % (NEG, DIV, DIV, DIV)], []),
    ('newton 2x^3-4x-3 from 3: the iteration formula as one fraction (Q15b), typed: x1 first', 'newton(2x^(3)-4x-3,3,3)', False,
     NR + ['x%s = 3 - (39)%s(50) = 2.22' % (S2, DIV), 'x\xe74 = 1.828840847 - (1.918334041)%s(16.06795307) = 1.709452022' % DIV], []),
    ('newton, + off: the same CAS', 'newton(2x^(3)-4x-3,3,3)', True, NR, []),
    ('newton e^x-3x: one fraction', 'newton(e^(x)-3x,1,2)', False,
     ['= (%se^(%s)-e^(%s))%s(e^(%s)-3)' % (XN, XN, XN, DIV, XN)], []),
    ('newton ln x - 1/x: x under a bar, no one-fraction lines', 'newton(ln(x)-1/x,2,2)', False,
     ['%s = %s - (ln(%s)-(1)%s(%s))' % (XN1, XN, XN, DIV, XN)], ['= (%s(' % XN]),
    ('fixedpt 2+1/x from 1: the iteration and each value', 'fixedpt(2+1/x,1,3)', False,
     ['Iterate: %s = (1)%s(%s)+2' % (XN1, DIV, XN), 'x%s = g(1) = 3' % S2, 'x%s = g(3) = 2.333333333' % S3, '|g\'|<1 there: it converges'], []),
]
for name, cmd, van, want, bad in CAS:
    out = cas(cmd, van)
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %r in\n%s' % (miss, out)) if miss else '')

# ---- 2. key scripts from HOME ------------------------------------------------------------------------------------
def run(keys, vanilla=False, angle='deg', app=None):
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env(vanilla, angle, app, SIM_TEXTLOG='1'))
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w)
D = lambda n: 'DOWN ' * n
CALC, EQ, GT = 'HOME 1 ', 'HOME 2 ', 'HOME 5 '
F14 = '4 XTT SIN 2 XTT RPAR '                                                  # 4x sin(2x)
# NOV3FIX3: "area" opens Equation > Area (Curve, From, To, Line: x-axis): the area lines are its Working, under the answer
TYPED = CALC + 'SHIFT CATALOG ' + word('AREA') + ' EXE ' + F14 + 'EXE 0 EXE SHIFT 7 EXE EXE EXE EXE '   # Q14 the paper's way
TPL = CALC + 'CATALOG 2 3 ' + F14 + 'RIGHT 0 RIGHT SHIFT 7 EXE '              # the integral template, 0 to pi
TI = CALC + 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE '                              # Calculate > TOOLS > Integration Methods
PARTS = TI + 'DOWN EXE ' + F14 + 'EXE DOWN 0 EXE SHIFT 7 EXE '               # By Parts, u empty, From 0 To pi
SUBS = TI + 'EXE 2 XTT LPAR XTT SQUARE MINUS 1 RPAR POW 3 RIGHT EXE XTT SQUARE MINUS 1 EXE 0 EXE 2 EXE '
GS = GT + F14 + 'EXE NEXTTAB OK TOOLS 2 5 1 EXE 0 EXE SHIFT 7 EXE '         # Graph Solve > integral dx, 0 to pi
GS2 = GT + 'XTT SQUARE MINUS 1 EXE NEXTTAB OK TOOLS 2 5 1 EXE 0 EXE 3 EXE '
NUM = EQ + D(6) + 'EXE '                                                       # Equation > Numerical Methods
# NOV1FIX2: Start as comes after f(x) and EXE opens its list (x0 first, the default), so it is picked before the value
NRF = NUM + 'DOWN EXE 2 XTT POW 3 RIGHT MINUS 4 XTT MINUS 3 EXE '               # f (Q15), on Start as
X0 = 'EXE EXE '         # Start as: x0 (EXE opens the list, EXE picks the lit x0)
X1 = 'EXE DOWN EXE '    # Start as: x1
NR = NRF + 'DOWN 3 EXE 3 EXE '                                                  # x0=3, Steps=3 (Start as left as it is)
FPF = NUM + 'DOWN DOWN EXE 2 PLUS FRAC 1 DOWN XTT RIGHT EXE '                    # g = 2+1/x, on Start as
FP = FPF + 'DOWN 1 EXE 3 EXE '
AREA_TXT = 'Area (crosses at %s/2) = 4%s' % (PI, PI)
AREA_DEC = 'Area (crosses at 1.570796327) = 12.56637061'
SCREENS = [  # (name, keys, vanilla, angle, app, words drawn, words not drawn)
    ('Q14 "area" search, Area: 4pi, the area', TYPED, False, 'deg', None, ['Area=', 'Take out 4', 'By parts: u=' + X], ['ERROR']),     # (the value is maths: the frame holds 4pi)
    ('Q14 "area" search, Area, FORMAT: decimals', TYPED + 'FORMAT', False, 'deg', None, ['Area=', 'Take out 4'], ['ERROR']),     # (the frame holds 12.56637061)
    ('Q14 "area" search, Area, Working: the area lines', TYPED + 'TOOLS EXE ' + D(12), False, 'deg', None,
     ['Crosses the x-axis at x =', '[F(x)] from 0 to', 'Area = %s + |%s3%s| = 4%s' % (PI, '-', PI, PI)], []),
    # NOV1FIX3: the template typed from the Catalog asks for the integral, not the area: no area lines (nov1 Q8)
    ('Q14 integral template: no area line (not asked)', TPL, False, 'deg', None, ['TOOLS: Working'], [AREA_TXT]),
    ('Q14 integral template rad: no area line', TPL, False, 'rad', None, ['TOOLS: Working'], [AREA_TXT]),
    ('Q14 integral template, FORMAT: decimals, no area', TPL + 'FORMAT', False, 'deg', None, [], [AREA_DEC, AREA_TXT]),
    ('Q14 integral template, FORMAT twice: no area', TPL + 'FORMAT FORMAT', False, 'deg', None, [], [AREA_TXT]),
    ('Q14 integral template, Working: the limits, no area', TPL + 'TOOLS 5 ' + D(10), False, 'deg', None, ['F(b)-F(a)='], ['Area = ', 'Crosses']),
    ('integral template + off: Casio only', TPL, True, 'deg', None, [], ['Area', 'Crosses']),
    ('integral template, no crossing: no area line', CALC + 'CATALOG 2 3 XTT SQUARE RIGHT 0 RIGHT 1 EXE', False, 'deg', None, [], ['Area', 'Crosses']),
    # NOV1FIX3: the Integration Methods screens give the integral asked for; the area only after an "area" search
    ('Q14 By Parts with limits: no area line', PARTS + 'NEXTTAB', False, 'deg', None, ['Integral='], [AREA_TXT]),
    ('Q14 By Parts working: no area lines', PARTS + 'NEXTTAB TOOLS EXE PGDOWN ' + D(8), False, 'deg', None,
     [], ['Crosses the x-axis at x =', 'Area = ']),
    ('By Substitution with limits: no area line', SUBS + 'NEXTTAB', False, 'deg', None, ['Integral='], ['Area (crosses at 1) = 41/2']),
    ('Q14 Graph Solve integral dx: both parts, the area', GS, False, 'rad', 'gt',
     ['LOWER=0', 'UPPER=3.141592654', 'Crosses at x=1.570796327', 'Area=3.1415926+9.4247779=12.56637'], []),
    ('Q14 Graph Solve integral dx deg', GS, False, 'deg', 'gt', ['Crosses at x=1.570796327', 'Area=3.1415926+9.4247779=12.56637', 'x in radians'], []),
    ('Graph Solve integral dx x^2-1, 0 to 3', GS2, False, 'deg', 'gt', ['Crosses at x=1', 'Area=0.66666666+6.6666666=7.3333333'], []),
    ('Graph Solve integral dx + off: Casio only', GS2, True, 'deg', 'gt', ['LOWER=0', 'UPPER=3'], ['Area', 'Crosses']),
    ('Graph Solve integral dx, no crossing', GT + 'XTT SQUARE EXE NEXTTAB OK TOOLS 2 5 1 EXE 0 EXE 1 EXE', False, 'deg', 'gt', ['LOWER=0'], ['Area', 'Crosses']),
    ('Q15 Newton-Raphson setup: Start as row', NR, False, 'deg', 'equation', ['Newton-Raphson', 'f(x)=', 'Start as:', 'x%s' % S0, 'Steps='], ['x%s' % S1]),
    ('Q15 Newton-Raphson, Start as picked: x0', NRF + X0, False, 'deg', 'equation', ['x%s' % S0, 'Start as:'], ['x%s' % S1]),
    ('Q15c Newton-Raphson from x0: x3 = 1.709452022', NRF + X0 + '3 EXE 3 EXE NEXTTAB', False, 'deg', 'equation',
     ['x%s' % S0, 'x%s' % S1, 'x%s' % S2, 'x%s' % S3], ['x\xe74']),        # (the values are drawn as maths: the frame)
    ('Newton-Raphson from x1 (picked): x4 = 1.709452022', NRF + X1 + '3 EXE 3 EXE NEXTTAB', False, 'deg', 'equation', ['x%s' % S1, 'x\xe74'], ['x%s' % S0]),
    ('Q15b Newton-Raphson working: the formula as one fraction', NRF + X0 + '3 EXE 3 EXE NEXTTAB TOOLS EXE ' + D(4), False, 'deg', 'equation',
     [XN1 + ' = ' + XN + ' -', '= '], []),
    ('Q15b Newton-Raphson working: the numbers from x0', NRF + X0 + '3 EXE 3 EXE NEXTTAB TOOLS EXE ' + D(9), False, 'deg', 'equation',
     ['x%s = 3 - ' % S1, '= 2.22'], []),
    ('Newton-Raphson descriptions', NUM + 'DOWN EXE TOOLS EXE', False, 'deg', 'equation', ['Start as: what the question'], []),   # NOV1FIX2: Start as is described second
    ('Fixed-Point from x0: rows and Working', FPF + X0 + '1 EXE 3 EXE NEXTTAB TOOLS EXE', False, 'deg', 'equation',
     ['Iterate:', 'x%s = g(1) = 3' % S1], []),
    ('Fixed-Point from x1 (picked)', FPF + X1 + '1 EXE 3 EXE NEXTTAB', False, 'deg', 'equation', ['x%s' % S1, 'x\xe74', 'converges'], ['x%s' % S0]),
    ('Sign Change keeps its sentence', NUM + 'EXE XTT POW 3 RIGHT MINUS 2 XTT MINUS 5 EXE 2 EXE 3 EXE NEXTTAB', False, 'deg', 'equation', ['Sign Change'], []),
]
exp = {}
if os.path.exists('pfix3test_frames.txt'):
    for l in open('pfix3test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2], s[3], s[4]), SCREENS))
os.makedirs('pfix3_frames', exist_ok=True)
got = {}
for (name, keys, van, ang, app, want, bad), (h, ppm, text) in zip(SCREENS, res):
    last = text[text.rfind('KEY '):] if 'KEY ' in text else text
    shown = '\n'.join(l.split(' ', 3)[3] for l in last.split('\n') if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    shown = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), shown)
    joined, tight = shown.replace('\n', ' '), shown.replace('\n', '')
    miss = [w for w in want if w not in shown and w not in joined and w not in tight] + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%s; drawn: %r' % (miss, shown[:600])) if miss else '')
    got[name] = h
    try:
        from PIL import Image
        import io
        Image.open(io.BytesIO(ppm)).save('pfix3_frames/%s.png' % re.sub(r'[^A-Za-z0-9+=.-]+', '-', name).strip('-'))
    except Exception: pass
    if not UPDATE:
        check('frame ' + name, exp.get(name) == h, 'hash %s, expected %s' % (h, exp.get(name)))
if UPDATE:
    with open('pfix3test_frames.txt', 'w', encoding='utf-8') as f:
        for n in got: f.write('%s %s\n' % (n, got[n]))
    print('updated pfix3test_frames.txt (%d frames)' % len(got))
print('passed %d of %d' % (passed, total))
