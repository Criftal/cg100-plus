#!/usr/bin/env python3
"""EX1: exact e and ln from Casio's numeric calculus (Sayer 4 Dec: "with an integral it gave a rational number
instead of e^2").    tests/ex1test.py [-v]
With + on, Calculate's line with the integral template, d/dx or d2/dx2 at a point is worked exactly by the CAS
(calc.c exact_calc): e^2-1, 2ln2, (e^2-1)/2 ..., a fraction only when the CAS finds the value rational, FORMAT
gives the decimal; the evaluator no longer fits a fraction to the decimal (eval.c rationalise_calc). With + off
(Casio's OS) a fit is tight enough that e^3 is not 87352/4349. Search "area" lists integrate() first.
Each case replays a novice's keys from HOME (Degree, as a fresh CG100+ starts) and reads the maths drawn
(SIM_TEXTLOG, SIM_MATHLOG). Prints 'passed N of M'."""
import os, subprocess, sys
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

def env(vanilla=False, **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e['SIM_DEG'] = '1'
    if vanilla: e['SIM_VANILLA'] = '1'
    e.update(kw)
    return e

def cas(cmd):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

LET = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
M = {'x': 'XTT', '=': 'SHIFT LPAR', '+': 'PLUS', '-': 'MINUS', '*': 'MUL', '/': 'DIV', '(': 'LPAR', ')': 'RPAR', '^': 'POW',
     '>': 'RIGHT', 'sq': 'SQUARE', 'sqrt': 'SQRT', 'frac': 'FRAC', 'v': 'DOWN', 'ln': 'SHIFT EXP', 'e^': 'EXP', ',': 'COMMA',
     'pi': 'SHIFT 7', '.': 'DOT', 'int': 'CATALOG 2 3', 'ddx': 'CATALOG 2 1', 'd2dx2': 'CATALOG 2 2'}
def K(spec):
    out = []
    for t in spec.split():
        if t in M: out.append(M[t])
        elif t.startswith('srch:'): out += ['SHIFT', 'CATALOG'] + [LET[c] for c in t[5:]]
        elif t.isdigit(): out += list(t)
        else: out.append(t)
    return 'HOME 1 ' + ' '.join(out)

def drawn(spec, vanilla=False):
    """the maths and text drawn after the last key, non-ASCII as \\xNN"""
    p = subprocess.run([SIM] + K(spec).split(), capture_output=True, timeout=60, env=env(vanilla, SIM_TEXTLOG='1', SIM_MATHLOG='1'))
    err = p.stderr.decode('latin-1').splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    out = '\n'.join(l.split(' ', 3)[3] for l in err[last + 1:] if len(l.split(' ', 3)) == 4)
    return ''.join(ch if ' ' <= ch < '\x7f' or ch == '\n' else '\\x%02x' % ord(ch) for ch in out)

def answer(shown):
    """the line under the calculation (the answer)"""
    ls = [l for l in shown.split('\n') if l.strip()]
    return ls[1] if len(ls) > 1 else ''

E2M1 = '\\x871+e\\xe5\\xc2'          # -1+e^2
ROUTES = [  # (name, keys, the answer line exactly (None: not checked), words drawn, words not drawn, + off)
    # the integral template from Calculate (CATALOG > Calculation > integral)
    ('int 0..2 e^x = e^2-1', 'int e^ x > > 0 > 2 EXE', E2M1, [], ['6.389'], False),
    ('int 1..e 1/x = 1', 'int frac 1 v x > > 1 > e^ 1 > EXE', '1', [], ['0.9999'], False),
    ('int 1..4 1/x = 2ln2', 'int frac 1 v x > > 1 > 4 EXE', '2ln(2)', [], ['1.386'], False),
    ('int 0..1 e^2x = (e^2-1)/2', 'int e^ 2 x > > 0 > 1 EXE', '(' + E2M1 + ')\\xb9(2)', [], ['3.194'], False),
    ('int 1..3 2/x = 2ln3 (ln9)', 'int frac 2 v x > > 1 > 3 EXE', '2ln(3)', [], ['2.197'], False),
    ('area under e^x from ln2 to ln5 = 3', 'int e^ x > > ln 2 ) > ln 5 ) EXE', '3', [], [], False),
    ('int 0..2 e^2x = (e^4-1)/2, not a fraction fit', 'int e^ 2 x > > 0 > 2 EXE', '(\\x871+e\\xe5\\xc4)\\xb9(2)', [], ['26.79'], False),
    ('int 0..1 e^3x = (e^3-1)/3', 'int e^ 3 x > > 0 > 1 EXE', '(\\x871+e\\xe5\\xc3)\\xb9(3)', [], ['6.36'], False),
    ('FORMAT gives the decimal', 'int e^ 2 x > > 0 > 2 EXE FORMAT', '26.79907502', [], [], False),
    ('FORMAT twice: exact again', 'int e^ 2 x > > 0 > 2 EXE FORMAT FORMAT', '(\\x871+e\\xe5\\xc4)\\xb9(2)', [], [], False),
    ('Working: exact F(x) and F(b)-F(a)', 'int e^ x > > 0 > 2 EXE TOOLS 5', None, ['Standard integral', 'F(x)=', 'F(b)-F(a)=-1+e'], ['6.389'], False),
    ('Working of (e^4-1)/2 (scrolled: NOV0FIX3 put F(2)-F(0) above it)', 'int e^ 2 x > > 0 > 2 EXE TOOLS 5 v v', None, ['F(b)-F(a)=', '(\\x871+e\\xe5\\xc4)\\xb9(2)'], [], False),
    ('int 0..1 x^2 = 1/3 (truly rational)', 'int x sq > 0 > 1 EXE', '(1)\\xb9(3)', [], [], False),
    ('int 0..4 sqrt x = 16/3', 'int sqrt x > > 0 > 4 EXE', '(16)\\xb9(3)', [], [], False),
    ('int 0..1 1/sqrt x = 2 (the OS gives 1.999999995)', 'int frac 1 v sqrt x > > > 0 > 1 EXE', '2', [], ['1.99'], False),
    ('int 1..2 x ln x = (-3+8ln2)/4', 'int x ln x ) > 1 > 2 EXE', '(\\x873+8ln(2))\\xb9(4)', [], [], False),
    ('int 0..1 x e^x = 1', 'int x e^ x > > 0 > 1 EXE', '1', [], [], False),
    ('no closed form: e^(x^2) stays a decimal', 'int e^ x sq > > 0 > 1 EXE', '1.462651746', [], [], False),
    ('integral inside a line: 2 int + 1 = 2e-1', '2 int e^ x > > 0 > 1 > + 1 EXE', '\\x871+2e', [], [], False),
    ('sin x 0..pi/3 in Degree: 1/2, radians note', 'int SIN x ) > 0 > pi / 3 EXE', '(1)\\xb9(2)', ['Calculus: x in radians'], [], False),
    ('sin^2 x 0..pi = pi/2', 'int SIN x ) sq > 0 > pi EXE', '(\\xe6O)\\xb9(2)', [], [], False),
    # d/dx and d2/dx2 at a point
    ('d/dx e^2x at 1 = 2e^2', 'ddx e^ 2 x > > 1 EXE', '2e\\xe5\\xc2', ['Tangent: y=2\\x90e\\xe5\\xc2-e\\xe5\\xc2'], ['14.77'], False),
    ('d/dx x e^x at 1 = 2e', 'ddx x e^ x > > 1 EXE', '2e', [], ['5.436'], False),
    ('d/dx x^2 ln x at e = 3e', 'ddx x sq ln x ) > e^ 1 > EXE', '3e', [], [], False),
    ('d/dx e^x at ln3 = 3', 'ddx e^ x > > ln 3 ) EXE', '3', [], [], False),
    ('d/dx ln x at 2 = 1/2', 'ddx ln x ) > 2 EXE', '(1)\\xb9(2)', [], [], False),
    ('d2/dx2 ln x at 2 = -1/4', 'd2dx2 ln x ) > 2 EXE', '\\x87(1)\\xb9(4)', [], [], False),
    ('d2/dx2 e^2x at 1 = 4e^2', 'd2dx2 e^ 2 x > > 1 EXE', '4e\\xe5\\xc2', [], ['29.55'], False),
    # equations with e and ln (EXE solves)
    ('ln(2x+1) = 3', 'ln 2 x + 1 ) = 3 EXE', '{(\\x871+e\\xe5\\xc3)\\xb9(2)}', [], [], False),
    ('e^x = 7', 'e^ x > = 7 EXE', '{ln(7)}', [], [], False),
    ('3e^2x - 4 = 0', '3 e^ 2 x > - 4 = 0 EXE', '{(ln((4)\\xb9(3)))\\xb9(2)}', [], [], False),
    # search: the question's words
    ('search integral: integrate() first', 'srch:INTEGRAL', None, ['Search: INTEGRAL\nintegrate()'], [], False),
    # NOV3FIX3: "area" opens Equation > Area (Curve y=, From, To, Line); integrate() and parea() are not listed for it
    ('search area: the Area screen first, no integrate() or parea()', 'srch:AREA', None, ['Search: AREA\nArea  Equation'], ['integrate()', 'parea()'], False),
    ('search are (3 letters): the Area screen first', 'srch:ARE', None, ['Search: ARE\nArea  Equation'], [], False),
    ('search area EXE: Area, e^x from ln2 to ln5, the x-axis = 3', 'srch:AREA EXE e^ x > EXE ln 2 ) EXE ln 5 ) EXE EXE EXE EXE', None, ['Area=\n3\n'], [], False),
    ('search integral EXE: e^x 0..2', 'srch:INTEGRAL EXE e^ x > , 0 , 2 EXE', E2M1, [], [], False),
    ('search integral EXE: 1/x 1..4', 'srch:INTEGRAL EXE frac 1 v x > , 1 , 4 EXE', '2ln(2)', [], [], False),
    ('search integral EXE: 2/x 1..3', 'srch:INTEGRAL EXE frac 2 v x > , 1 , 3 EXE', '2ln(3)', [], [], False),
    ('search integral EXE: e^2x 0..1 Working (scrolled: NOV0FIX3 put F(1)-F(0) above it)', 'srch:INTEGRAL EXE e^ 2 x > , 0 , 1 EXE TOOLS 5 v v', None, ['F(b)-F(a)=', '(' + E2M1 + ')\\xb9(2)'], [], False),
    # + off: Casio's OS (a fit only when it is tight)
    ('+ off: int 0..2 e^2x a decimal, no fraction', 'int e^ 2 x > > 0 > 2 EXE', '26.79907502', [], [], True),
    ('+ off: int 0..1 x^2 = 1/3', 'int x sq > 0 > 1 EXE', '(1)\\xb9(3)', [], [], True),
    ('+ off: int 0..4 sqrt x = 16/3', 'int sqrt x > > 0 > 4 EXE', '(16)\\xb9(3)', [], [], True),
    ('+ off: int 0..1 e^3x a decimal', 'int e^ 3 x > > 0 > 1 EXE', '6.361845641', [], [], True),
    ('+ off: d/dx ln x at 2 = 1/2', 'ddx ln x ) > 2 EXE', '(1)\\xb9(2)', [], [], True),
    ('+ off: e^3 FORMAT stays a decimal', 'e^ 3 > EXE FORMAT', '20.08553692', [], [], True),
    ('+ off: int 0..3 e^x a decimal (was 83003/4349)', 'int e^ x > > 0 > 3 EXE', '19.08553692', [], [], True),
    ('+ off: int 0..1 e^4x a decimal (was 52151/3892)', 'int e^ 4 x > > 0 > 1 EXE', '13.39953751', [], [], True),
    ('+ off: int 0..3 e^4x a decimal (no 6632217/163)', 'int e^ 4 x > > 0 > 3 EXE', '40688.44785', [], [], True),
    ('+ on: int 0..3 e^x = e^3-1', 'int e^ x > > 0 > 3 EXE', '\\x871+e\\xe5\\xc3', [], [], False),
    ('+ on: int 0..1 e^4x = (e^4-1)/4', 'int e^ 4 x > > 0 > 1 EXE', '(\\x871+e\\xe5\\xc4)\\xb9(4)', [], [], False),
    ('+ off: 0.1+0.2 FORMAT = 3/10', '0 . 1 + 0 . 2 EXE FORMAT', '(3)\\xb9(10)', [], [], True),
]
for name, keys, ans, want, bad, van in ROUTES:
    shown = drawn(keys, van)
    a = answer(shown)
    miss = ([] if ans is None or a == ans else ['answer %r, not %r' % (a, ans)]) + [w for w in want if w not in shown] \
           + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%r in\n%s' % (miss, shown[-500:])) if miss else '')

CAS = [  # typed integrate( (the CAS itself): (command, words in the output)
    ('integrate(e^(x),x,0,2)', ['= ((-1)+(E**2))']),
    ('integrate(1/x,x,1,4)', ['= (2*log(2))']),
    ('integrate(e^(2x),x,0,1)', ['= ((-1/2)+((1/2)*(E**2)))']),
    ('integrate(2/x,x,1,3)', ['= (2*log(3))']),
    ('integrate(e^(x),x,ln(2),ln(5))', ['= 3']),
    ('integrate(1/x,x,1,e)', ['= 1']),
]
for cmd, want in CAS:
    out = cas(cmd)
    miss = [w for w in want if w not in out]
    check('cas ' + cmd, not miss, ('missing %r in\n%s' % (miss, out[-400:])) if miss else '')
print('passed %d of %d' % (passed, total))
