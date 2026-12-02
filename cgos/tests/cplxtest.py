#!/usr/bin/env python3
"""CX1: complex numbers, polar entry, angles and relations in Calculate's evaluator (src/fn_cplx.c).

  a. values, through sim --eval (the evaluator's ASCII form):
       fixed cases with the answers read off the real OS 02.20 (marked OS) and the manual's examples
       (Catalog > Complex Number, Angle/Coord/Sexa, the priority table), the result text where the
       form matters; then N random complex expressions against Python's cmath in Real, a+bi and
       r<theta modes and all three angle units (principal values; Real mode: a function of a real
       value that is not real is Non-Real ERROR, as the OS), random relations and logic against
       Python, the angle marks, Pol( / Rec( against cmath.polar / cmath.rect
  b. screens: the real OS (cplx_ref/: 52 frames taken from Casio's emulator on 1 Dec 2026, one line
     each from an empty history unless the keys say otherwise; index.json = frame, what, keys,
     allowed pixels; the emulator was in the US region, the keys are the simulator's UK ones),
     extras off, every pixel but the blinking cursor. Allowances: the exponent i (the small font
     has no bold i), a sqrt(2)<(1/4)pi or sqrt(2)<-(3/4)pi line drawn 1 row high (REPORT-cx1.md, NOT exact)

ASCII forms: i is i, the polar mark `ang, the angle marks `dg `rd `gr, >r<theta ?r?theta, >a+bi ?a+b?,
>DMS ?DMS, ReP( ?ReP(, the relations = <> < > <= >= (WA1: "<>" not-equal, "`>" the store), And, Or, Xor, Not( (m2_to_ascii / catalog.c).

    tests/cplxtest.py [N] [seed] [-v]        N random expressions per mode (default 400)
Prints "passed X of Y"."""
import cmath, io, json, math, os, random, subprocess, sys
import numpy as np
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from conform import cursor_mask
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
args = [a for a in sys.argv[1:] if not a.startswith('-')]
verbose = '-v' in sys.argv
N = int(args[0]) if args else 400
rnd = random.Random(int(args[1]) if len(args) > 1 else 1)
good = tot = 0
BQ = chr(96)
ANG, DG, RD, GR = BQ + 'ang', BQ + 'dg', BQ + 'rd', BQ + 'gr'
SQ, I, PI, M = '\x86', '\x7fP', '\xe6O', '\x87'      # result text: sqrt, i, pi, the answer's minus
OVER = lambda a, b: '(%s)\xb9(%s)' % (a, b)

def check(name, ok, why=''):
    global good, tot
    tot += 1
    good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))
    elif verbose: print('ok   %s' % name)

def ev(lines):
    r = subprocess.run([SIM, '--eval'], input='\n'.join(lines) + '\n', capture_output=True, encoding='latin-1', timeout=600)
    return r.stdout.split('\n')[:-1]

def close(a, b, tol=1e-9):
    return abs(a - b) <= tol * max(1, abs(a), abs(b))

def answer(got):
    p = got.split(' | ')
    return complex(float(p[1]), float(p[2]))

# ---- a. fixed cases ----------------------------------------------------------------------
# (mode line(s) or None, line, expected): a number or complex, '"text"' the result as drawn, 'ERRn'
R3 = math.sqrt(3)
FIXED = [
    ('@real', None), ('@rad', None),
    ('(1+2i)/(3-4i)', '"' + M + '0.2+0.4' + I + '"'),                         # OS
    ('((1+2i))/((3-4i))', '"' + M + OVER(1, 5) + '+' + OVER(2, 5) + I + '"'), # the fraction template: exact parts
    ('sqrt(~3)', 'ERR3'), ('ln(~1)', 'ERR3'), ('log(~1)', 'ERR3'), ('(~4)^(0.5)', 'ERR3'),   # OS: Non-Real ERROR
    ('sin(i)', 'ERR3'), ('cos(1+i)', 'ERR3'), ('tan(i)', 'ERR3'), ('sinh(i)', 'ERR3'),       # OS (sin)
    ('(~8)^(((1)/(3)))', -2),                                                  # Real: the odd root
    ('3=3', '"1"'), ('2=3', '"0"'), ('x^2-5x+6=0', 0),                         # OS (x is 0)
    ('2' + ANG + '3', complex(2 * math.cos(3), 2 * math.sin(3))),              # OS: two lines
    ('Ans' + ANG + '3', None),
    ('abs(3+4i)', '"5"'), ('abs(1+i)', '"' + SQ + '(2)"'),                      # OS, manual
    ('Arg(1+i)', '"' + OVER(1, 4) + PI + '"'), ('Arg(~1)', '"' + PI + '"'),     # OS, manual
    ('Arg(~i)', '"' + M + OVER(1, 2) + PI + '"'), ('Arg(3)', 0), ('Arg(3+4i)', math.atan2(4, 3)),
    ('Conjg(1+i)', '"1-' + I + '"'), ('?ReP(1+2i)', '"1"'), ('ImP(1+2i)', '"2"'), ('ImP(5)', 0),   # OS, manual
    ('Pol(1,1)', '"{' + SQ + '(2),' + OVER(1, 4) + PI + '}"'),                 # OS
    ('Rec(2,((pi)/(4)))', '"{' + SQ + '(2),' + SQ + '(2)}"'),                  # OS, manual
    ('Pol(3,4)', None), ('ListAns[1]', 5), ('ListAns[2]', math.atan2(4, 3)),
    ('Pol(~1,0)', '"{1,' + PI + '}"'), ('Pol(0,~2)', '"{2,' + M + OVER(1, 2) + PI + '}"'),
    ('90' + DG, '"' + OVER(1, 2) + PI + '"'), ('30' + DG, '"' + OVER(1, 6) + PI + '"'),     # OS, manual
    ('100' + GR, '"' + OVER(1, 2) + PI + '"'),
    ('2.5?DMS', ('T', '2\x9c30\'00"')),                                           # OS, manual
    ('1+sqrt(3)i?r?theta', '"2' + '\x7fT' + OVER(1, 3) + PI + '"'),            # OS, manual
    ('2' + ANG + '((pi)/(3))?a+b?', '"1+' + SQ + '(3)' + I + '"'),              # OS, manual
    ('(1+i)' + ANG + '1', 'ERR12'), ('2' + ANG + 'i', 'ERR12'),                # OS: Invalid Polar Form
    ('@deg', None),
    ('((pi)/(2))' + RD, '"90"'), ('100' + GR, '"90"'), ('Arg(1+i)', '"45"'), ('Pol(1,1)', '"{' + SQ + '(2),45}"'),   # manual
    ('Rec(2,30)', '"{' + SQ + '(3),1}"'), ('2' + ANG + '30', complex(R3, 1)),
    ('@gra', None),
    ('90' + DG, '"100"'), ('Arg(i)', '"100"'),
    ('@rad', None), ('@abi', None),
    ('sqrt(~3)', '"' + SQ + '(3)' + I + '"'),                                   # OS
    ('(1+i)^8', '"16"'),                                                       # OS
    ('sqrt(i)', '"' + OVER(SQ + '(2)', 2) + '+' + OVER(SQ + '(2)', 2) + I + '"'),   # OS
    ('e^(i*pi)', '"' + M + '1"'),                                              # OS
    ('i^i', '"0.2078795764"'),                                                 # OS
    ('ln(~1)', '"' + PI + I + '"'),                                            # OS
    ('(~8)^(((1)/(3)))', '"1+' + SQ + '(3)' + I + '"'),                         # OS
    ('(~4)^0.5', '"2' + I + '"'),                                              # OS
    ('sin(i)', 'ERR3'),                                                        # OS
    ('0.5+0.5i', '"0.5+0.5' + I + '"'), ('sqrt(0.5)+i', '"' + OVER(SQ + '(2)', 2) + '+' + I + '"'),   # OS
    ('log(~100)', complex(2, math.pi / math.log(10))), ('2^i', cmath.exp(1j * math.log(2))),
    ('(1+i)^(~2)', complex(0, -0.5)), ('i^(~1)', -1j), ('(2+3i)(2-3i)', '"13"'),
    ('@polar', None),
    ('sqrt(~1)', '"1\x7fT' + OVER(1, 2) + PI + '"'),                            # OS, manual
    ('(1+i)', '"' + SQ + '(2)\x7fT' + OVER(1, 4) + PI + '"'),                   # OS
    ('1-i', '"' + SQ + '(2)\x7fT' + M + OVER(1, 4) + PI + '"'),                 # OS
    ('~2', '"2\x7fT' + PI + '"'), ('5', '"5"'),                                 # OS
    ('2' + ANG + '30', '"2\x7fT' + M + '1.415926536"'),                         # OS
    ('2+3i?a+b?', '"2+3' + I + '"'),
    ('0.5+0.5i', '"' + OVER(SQ + '(2)', 2) + '\x7fT' + OVER(1, 4) + PI + '"'),   # OS: exact after a decimal
    ('1.5+2i', '"' + OVER(5, 2) + '\x7fT0.927295218"'),                        # OS
    ('@deg', None),
    ('sqrt(~1)', '"1\x7fT90"'), ('1-i', '"' + SQ + '(2)\x7fT' + M + '45"'), ('2' + ANG + '30', '"2\x7fT30"'),   # OS
    ('@rad', None), ('@real', None),
    # relations and logic (priority 13, 14, 15; OS: 3=3 is 1)
    ('1+1=2', 1), ('2>1=1', 1), ('3<>3', 0), ('3<>4', 1), ('3<=3', 1), ('4>=5', 0), ('~1<0', 1),
    ('1And0', 0), ('1And2', 1), ('0Or0', 0), ('1Or0And0', 1), ('1Xor1', 0), ('1Xor0', 1),
    ('Not(0)', 1), ('Not(3)', 0), ('Not(0)+1', 2), ('1=1And2=3', 0), ('1<2Or1>2', 1),
    ('0.1+0.2=0.3', 1), ('i=i', 1), ('1+i=1-i', 0), ('i<1', 'ERR3'), ('3!=6', '"1"'), ('3!=4', 0),   # WA1: not-equal is "<>" in the ASCII form, so "3!=4" is 3! = 4 (0, as the OS)
    # WA1: the store is "`>" in the ASCII form, ">" is always the relation
    ('5`>A', 5), ('A', 5), ('A>3', 1), ('2>A+1', 0), ('7`>B', 7), ('B>A+0', 1), ('B>A', 1), ('A', 5),
]

def fixed():
    lines = [l for l, _ in FIXED]
    out = iter(ev(lines))
    mode = ''
    for line, want in FIXED:
        if line.startswith('@'):
            mode = line
            continue
        got = next(out)
        if want is None: continue
        name = 'fixed %s %s' % (mode, line)
        if isinstance(want, tuple): check(name, got.startswith('OK ' + want[1] + ' |'), repr(got))
        elif isinstance(want, str) and want.startswith('ERR'): check(name, got == 'ERR ' + want[3:], got)
        elif isinstance(want, str): check(name, got.startswith('OK ' + want.strip('"') + ' |'), repr(got))
        else:
            ok = got.startswith('OK') and close(answer(got).real, complex(want).real) and close(answer(got).imag, complex(want).imag)
            check(name, ok, got)

# ---- a. random complex expressions ----------------------------------------------------------
class Bad(Exception):
    def __init__(self, code): self.code = code

def clean(z):
    z = complex(z)
    re, im = z.real + 0.0, z.imag + 0.0                 # no -0.0: the OS's principal values
    return complex(re, im)

def arg(z):
    z = clean(z)
    if z.imag == 0: return math.pi if z.real < 0 else 0.0
    return math.atan2(z.imag, z.real)

def rect(r, t):
    # the OS's trig is exact at 90 degrees: no stray 1e-16 parts (fn_cplx.c cleans them below 1e-15 of the size)
    z = cmath.rect(r, t)
    re, im = z.real, z.imag
    if abs(im) < 1e-15 * abs(r): im = 0.0
    if abs(re) < 1e-15 * abs(r): re = 0.0
    return complex(re, im)

def unit(a, angle): return a * {'rad': 1, 'deg': 180 / math.pi, 'gra': 200 / math.pi}[angle]
def to_rad(a, angle): return a / {'rad': 1, 'deg': 180 / math.pi, 'gra': 200 / math.pi}[angle]

class Ctx:
    def __init__(self, cmode, angle): self.cmode, self.angle = cmode, angle

def real_only(ctx, z, args):
    # Real mode: a function of real values whose answer is not real is Non-Real ERROR
    if ctx.cmode == 'real' and all(abs(a.imag) == 0 for a in args) and abs(z.imag) > 1e-12 * max(1, abs(z)):
        raise Bad(3)
    return z

def f_pow(ctx, a, b):
    a, b = clean(a), clean(b)
    if a == 0:
        if b.imag == 0 and b.real > 0: return 0j
        raise Bad(2)
    if b.imag == 0 and b.real == int(b.real) and abs(b.real) <= 64 and a.imag != 0:
        n = int(b.real); r = 1 + 0j; base = a if n >= 0 else 1 / a
        for _ in range(abs(n)): r *= base
        return r
    if a.imag == 0 and b.imag == 0 and (a.real >= 0 or b.real == int(b.real)):
        return complex(a.real ** b.real)
    if a.imag == 0 and b.imag == 0 and ctx.cmode == 'real':
        rr = 1 / b.real if b.real else 0
        if abs(rr - round(rr)) < 1e-9 and round(rr) % 2 == 1: return complex(-(-a.real) ** b.real)   # the odd root
        raise Bad(3)
    z = cmath.exp(b * complex(math.log(abs(a)), arg(a)))
    return rect(abs(z), cmath.phase(z)) if z != 0 else z     # (-1.74)^0.5 has no 1e-17 real part on the OS

def f_sqrt(ctx, a):
    a = clean(a)
    if a.imag == 0 and a.real < 0 and ctx.cmode == 'real': raise Bad(3)
    if a.imag == 0 and a.real >= 0: return complex(math.sqrt(a.real))
    r = abs(a)
    re, im = math.sqrt((r + a.real) / 2), math.sqrt((r - a.real) / 2)
    return complex(re, -im if a.imag < 0 else im)

def f_ln(ctx, a):
    a = clean(a)
    if a == 0: raise Bad(2)
    if a.imag == 0 and a.real < 0 and ctx.cmode == 'real': raise Bad(3)
    return complex(math.log(abs(a)), arg(a))

class Node:
    def __init__(self, text, f, atom): self.text, self.f, self.atom = text, f, atom
    def wrap(self): return self.text if self.atom else '(' + self.text + ')'

def gen(r, d, ctx):
    k = r.random()
    if d <= 0 or k < 0.25:
        c = r.random()
        if c < 0.35:
            n = r.randint(1, 9); return Node(str(n), lambda n=n: complex(n), True)
        if c < 0.5: return Node('i', lambda: 1j, True)
        if c < 0.75:
            a, b = r.randint(-6, 6), r.randint(-6, 6)
            t = '%s%s%di' % ('~' + str(-a) if a < 0 else str(a), '+' if b >= 0 else '-', abs(b))
            return Node('(' + t + ')', lambda a=a, b=b: complex(a, b), True)
        if c < 0.85:
            v = round(r.uniform(-5, 5), 2); t = ('~' if v < 0 else '') + repr(abs(v))
            return Node('(' + t + ')', lambda v=v: complex(v), True)
        rr, th = r.randint(1, 5), r.choice([0, 1, 2, 30, 45, 60, 90, 120, 135, 150, 180, 3])
        return Node('(' + str(rr) + ANG + str(th) + ')', lambda rr=rr, th=th: rect(rr, to_rad(th, ctx.angle)), True)
    if k < 0.6:
        a, b = gen(r, d - 1, ctx), gen(r, d - 1, ctx)
        op = r.choice('+-*/')
        def f(a=a, b=b, op=op):
            x, y = a.f(), b.f()
            if op == '/' and clean(y) == 0: raise Bad(2)
            return {'+': x + y, '-': x - y, '*': x * y, '/': x / y if y != 0 else 0}[op]
        return Node(a.wrap() + op + b.wrap(), f, False)
    if k < 0.7:
        a = gen(r, d - 1, ctx); n = r.choice([2, 3, -1, -2, 0.5, '((1)/(3))', 'i'])
        e = {'i': 1j, '((1)/(3))': 1 / 3}.get(n, n) if isinstance(n, str) else n
        et = str(n) if isinstance(n, str) else ('(~%s)' % -n if n < 0 else repr(n))
        return Node(a.wrap() + '^' + et, lambda a=a, e=e: f_pow(ctx, a.f(), complex(e)), False)
    a = gen(r, d - 1, ctx)
    fn = r.choice(['sqrt', 'abs', 'ln', 'Arg', 'Conjg', '?ReP', 'ImP', 'e^'])
    def g(a=a, fn=fn):
        x = clean(a.f())
        if fn == 'sqrt': return f_sqrt(ctx, x)
        if fn == 'abs': return complex(abs(x))
        if fn == 'ln': return f_ln(ctx, x)
        if fn == 'Arg': return complex(unit(arg(x), ctx.angle))
        if fn == 'Conjg': return x.conjugate()
        if fn == '?ReP': return complex(x.real)
        if fn == 'ImP': return complex(x.imag)
        return f_pow(ctx, complex(math.e), x)
    if fn == 'e^': return Node('e^(' + a.text + ')', g, False)
    return Node(fn + '(' + a.text + ')', g, True)

def random_cases(cmode, angle, n):
    ctx = Ctx(cmode, angle)
    nodes = [gen(rnd, rnd.randint(1, 3), ctx) for _ in range(n)]
    lines = ['@' + {'real': 'real', 'abi': 'abi', 'polar': 'polar'}[cmode], '@' + angle] + [x.text for x in nodes]
    outs = ev(lines)
    bad = 0
    for x, got in zip(nodes, outs):
        try:
            want = clean(x.f())
            if not (abs(want) < 1e99) or math.isnan(abs(want)): want = 'ERR2'
        except Bad as b: want = 'ERR%d' % b.code
        except (ZeroDivisionError, OverflowError, ValueError): want = 'ERR2'
        if isinstance(want, str):
            ok = got == 'ERR ' + want[3:] or (want == 'ERR2' and got.startswith('ERR'))
        else:
            if got.startswith('OK'):
                v = answer(got)
                scale = max(1, abs(want))
                ok = abs(v.real - want.real) <= 1e-8 * scale and abs(v.imag - want.imag) <= 1e-8 * scale
            else:
                ok = False
        if not ok and bad < 12: print('   %s   want %s   got %s' % (x.text, want, got))
        bad += not ok
        check('random %s %s %s' % (cmode, angle, x.text), ok, '') if verbose else None
        if not verbose:
            global good, tot
            tot += 1; good += ok

def random_logic(n):
    lines, want = [], []
    for _ in range(n):
        a, b = rnd.randint(-3, 3), rnd.randint(-3, 3)
        op = rnd.choice(['=', '!=', '<', '>', '<=', '>=', 'And', 'Or', 'Xor'])
        c = rnd.randint(0, 9)
        t = lambda v: ('(~%d)' % -v) if v < 0 else str(v)
        lines.append(t(a) + op.replace('!=', '<>') + t(b) + '+' + str(c))      # + binds first: a op (b + c); WA1: not-equal is "<>"
        y = b + c
        w = {'=': a == y, '!=': a != y, '<': a < y, '>': a > y, '<=': a <= y, '>=': a >= y,
             'And': bool(a) and bool(y), 'Or': bool(a) or bool(y), 'Xor': bool(a) != bool(y)}[op]
        want.append(int(w))
    for line, w, got in zip(lines, want, ev(lines)):
        check('logic ' + line, got.startswith('OK %d |' % w), got)

def random_marks(n):
    lines, want = [], []
    for _ in range(n):
        angle = rnd.choice(['deg', 'rad', 'gra'])
        v = round(rnd.uniform(-400, 400), 3)
        mark, frm = rnd.choice([(DG, 'deg'), (RD, 'rad'), (GR, 'gra')])
        lines += ['@' + angle, '(%s%s)%s' % ('~' if v < 0 else '', repr(abs(v)), mark)]
        want.append(unit(to_rad(v, frm), angle))
    outs = ev(lines)
    for line, w, got in zip(lines[1::2], want, outs):
        check('mark ' + line, got.startswith('OK') and close(answer(got).real, w), '%s want %s' % (got, w))

def random_polrec(n):
    lines, want = ['@rad'], []
    for _ in range(n):
        x, y = rnd.randint(-9, 9), rnd.randint(-9, 9)
        if x == 0 and y == 0: x = 1
        r, th = cmath.polar(complex(x, y))
        if y == 0 and x < 0: th = math.pi
        lines += ['Pol(%s,%s)' % (('~%d' % -x) if x < 0 else x, ('~%d' % -y) if y < 0 else y), 'ListAns[1]', 'ListAns[2]']
        want.append((r, th))
        rr, tt = rnd.randint(1, 9), round(rnd.uniform(-3, 3), 3)
        lines += ['Rec(%d,%s%s)' % (rr, '~' if tt < 0 else '', repr(abs(tt))), 'ListAns[1]', 'ListAns[2]']
        z = cmath.rect(rr, tt); want.append((z.real, z.imag))
    outs = ev(lines)
    for k, (a, b) in enumerate(want):
        g1, g2 = outs[3 * k + 1], outs[3 * k + 2]
        ok = g1.startswith('OK') and g2.startswith('OK') and close(answer(g1).real, a) and abs(answer(g2).real - b) <= 1e-9 * max(1, abs(b))
        check('polrec ' + lines[1 + 3 * k], ok, '%s %s want %s %s' % (g1, g2, a, b))

fixed()
for cmode in ('real', 'abi', 'polar'):
    for angle in ('rad', 'deg', 'gra'):
        random_cases(cmode, angle, N // 3 if angle != 'rad' else N)
random_logic(150)
random_marks(150)
random_polrec(60)

# ---- b. screens: the real OS ------------------------------------------------------------------
def run(keys, app='calc'):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_APP', 'SIM_STORE'): env.pop(k, None)
    env['SIM_APP'] = app
    env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return Image.open(io.BytesIO(r.stdout)).convert('RGB') if r.returncode == 0 and r.stdout else None

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

def diff(a, b):
    if a is None or b is None: return 10 ** 6
    d = (q(a) != q(b)).any(axis=2)
    ink = lambda im: np.asarray(im, dtype=np.int32).sum(axis=2) < 200
    d &= ~(cursor_mask(ink(a)) | cursor_mask(ink(b)))
    return int(d.sum())

for frame, what, keys, allow in json.load(open('cplx_ref/index.json')):
    n = diff(Image.open('cplx_ref/' + frame).convert('RGB'), run(keys))
    check('real %s %s' % (frame, what), n <= allow, '%d pixels' % n)

print('passed %d of %d' % (good, tot))
