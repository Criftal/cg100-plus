#!/usr/bin/env python3
"""Evaluator value tests (not pixels): fixed cases from Casio's manual and
checks on the real OS, then random expressions checked against Python.
    evaltest.py [N] [seed]      N random expressions (default 20000)
Uses sim/sim --eval (the ASCII form m2_to_ascii produces: * / ^(..) sqrt(
((a)/(b)) ~ for the negative sign, pi). Prints "passed X of Y"."""
import math, os, random, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))

# (line, expected): a number, a result text in "", or 'ERR2' Math / 'ERR1' Syntax / 'ERR3' Non-Real
X10, X10NEG = '\xe6\xfc\xe6\xfd', '\xe6\xfc\xe6\xfe'        # Casio's "x10" (E6FE: raised minus)
SUP = lambda d: ''.join('\xe5' + chr(0xc0 + int(c)) for c in d)     # superscript digits
FIXED = [
    # implied multiplication binds tighter than x and / (manual: Calculation Priority Sequence 6 and 8)
    ('6/2(1+2)', 1), ('1/2pi', 1 / (2 * math.pi)), ('100/5sqrt(4)', 10), ('3`>A', 3), ('2/3A', 2 / 9),
    ('2(3)(4)', 24), ('2pi/2pi', 1), ('8/2*4', 16), ('8/4/2', 1), ('2+3*4', 14), ('2*3^(2)', 18),
    ('~2^(2)', -4), ('(~2)^(2)', 4), ('2^(~1)', 0.5), ('3!^(2)', 36), ('2^(3)!', 64),
    # powers: an exponent inside an exponent
    ('2^(3^(2))', 512), ('(2^(3))^(2)', 64), ('(3^(2))^(2)', 81),
    # exact results
    ('((1)/(2))+((1)/(3))', ('exact', 5 / 6)), ('sqrt(8)', ('exact', 8 ** 0.5)), ('7/4', '"1.75"'), ('0.1+0.2', '"0.3"'),
    ('0^(0)', 'ERR2'),
    # functions that were missing
    ('asinh(1)', math.asinh(1)), ('acosh(2)', math.acosh(2)), ('atanh(0.5)', math.atanh(0.5)),
    ('acosh(0.5)', 'ERR2'), ('atanh(1)', 'ERR2'), ('Rnd(2/3)', 0.6666666667), ('RndFix(3.14159,2)', 3.14),
    ('sinh(1)', math.sinh(1)), ('cosh(0)', 1), ('tanh(1)', math.tanh(1)),
    # domain and range
    ('1/0', 'ERR2'), ('sqrt(~1)', 'ERR3'), ('ln(0)', 'ERR2'), ('log(~1)', 'ERR3'), ('0^(~1)', 'ERR2'),   # log(~1): OS 1 Dec (CX1): Non-Real ERROR
    ('69!', math.factorial(69)), ('70!', 'ERR2'), ('10^(99)*10', 'ERR2'), ('10^(99)*9', 9e99),
    ('tan(pi/2)', 'ERR2'), ('asin(2)', 'ERR2'), ('(~8)^(((1)/(3)))', -2), ('(~8)^(((1)/(2)))', 'ERR3'),
    ('1+', 'ERR1'), ('2**3', 'ERR1'), ('(2', 2), ('sin(', 'ERR1'), ('1..2', 'ERR1'), ('(2)3', 'ERR1'), ('2~3', 'ERR1'), ('2pi3', 'ERR1'), ('2(3)', 6), ('(2)(3)', 6), ('2pi', 2 * math.pi),
    # complex mode
    ('@abi', None), ('sqrt(~4)', (0, 2)), ('sqrt(~4)*sqrt(~9)', -6), ('@real', None),
    ('@deg', None), ('sin(30)', 0.5), ('cos(60)', 0.5), ('tan(45)', 1), ('asin(0.5)', 30), ('@rad', None),
    ('sin(pi/6)', 0.5), ('cos(pi)', -1),
    # Norm1 (numfmt.c): 10 digits, the x10 form below 10^-2 and from 10^10, two exponent digits
    ('9999999999.0+0', '"9999999999"'), ('0.01', '"0.01"'), ('~1/3.0', '"\x870.3333333333"'), ('2/3.0', '"0.6666666667"'),
    ('10^(10)', '"1' + X10 + SUP('10') + '"'), ('99999999999.9', '"1' + X10 + SUP('11') + '"'),
    ('1/200.0', '"5' + X10NEG + SUP('03') + '"'), ('1.0*10^(~99)', '"1' + X10NEG + SUP('99') + '"'),
    ('123456.789*1000000', '"1.23456789' + X10 + SUP('11') + '"'), ('0.00999999999999', '"0.01"'),
]

class N:
    """A node: ascii text for the evaluator, a Python value (or an exception)."""
    def __init__(self, a, f, atom=False, lead=None): self.a, self.f, self.atom, self.lead = a, f, atom, lead

def num(r):
    k = r.random()
    if k < 0.7: v = r.randint(0, 12); return N(str(v), lambda v=v: float(v), True, 'd')
    if k < 0.85: v = r.choice([0.5, 1.5, 2.25, 0.1, 3.2, 10.0, 0.25]); return N(repr(v), lambda v=v: v, True, 'd')
    if k < 0.93: return N('pi', lambda: math.pi, True, 'p')
    a, b = r.randint(1, 9), r.randint(1, 9)
    return N('((%d)/(%d))' % (a, b), lambda a=a, b=b: a / b, True, '(')

def gen(r, d):
    if d <= 0 or r.random() < 0.25: return num(r)
    k = r.random()
    if k < 0.40:
        op = r.choice('+-*/'); x, y = gen(r, d - 1), gen(r, d - 1)
        # the left side of * / + - is taken as written; lower-priority parts get brackets
        xa = x.a if (x.atom or op in '+-') else '(' + x.a + ')'
        ya = y.a if y.atom else '(' + y.a + ')'
        fn = {'+': lambda: x.f() + y.f(), '-': lambda: x.f() - y.f(), '*': lambda: x.f() * y.f(), '/': lambda: x.f() / y.f()}[op]
        return N(xa + op + ya, fn)
    if k < 0.55:
        # implied multiplication: a(b), a pi, a sqrt(b), (a)(b): one tight unit
        x, y = gen(r, d - 1), gen(r, d - 1)
        left = x.a if x.a.isdigit() else '(' + x.a + ')'
        right = '(' + y.a + ')'
        return N(left + right, lambda: x.f() * y.f(), False)
    if k < 0.65:
        x = gen(r, d - 1)
        return N('sqrt(' + x.a + ')', lambda: math.sqrt(x.f()), True, 's')
    if k < 0.78:
        x = gen(r, d - 1); e = r.randint(-3, 4)
        base = x.a if x.a.isdigit() else '(' + x.a + ')'
        ea = ('~%d' % -e) if e < 0 else str(e)
        def f():
            b = x.f()
            if b == 0 and e <= 0: raise ZeroDivisionError       # 0^0 too: Math ERROR on the OS
            return b ** e
        return N(base + '^(' + ea + ')', f, False)
    if k < 0.86:
        x = gen(r, d - 1)
        return N('~' + (x.a if x.atom else '(' + x.a + ')'), lambda: -x.f(), False)
    if k < 0.93:
        x = gen(r, d - 1)
        fn = r.choice(['sin', 'cos', 'abs', 'ln', 'log'])
        py = {'sin': math.sin, 'cos': math.cos, 'abs': abs, 'ln': math.log, 'log': math.log10}[fn]
        return N(fn + '(' + x.a + ')', lambda: py(x.f()), True, 'f')
    x = gen(r, d - 1)
    return N('(' + x.a + ')', x.f, True, '(')

def expect(n):
    try:
        v = n.f()
    except (ZeroDivisionError, OverflowError):
        return 'ERR2'
    except ValueError:
        return 'ERR'          # sqrt/ln of a negative: Non-Real or Math
    if isinstance(v, complex): return 'ERR'
    if math.isnan(v) or math.isinf(v) or abs(v) >= 1e100: return 'ERR2'
    return v

def run(lines):
    r = subprocess.run(['sim/sim', '--eval'], input='\n'.join(lines) + '\n', capture_output=True, encoding='latin-1')
    return r.stdout.split('\n')[:-1]      # (latin-1: Casio's bytes as they are; 0x85 is not a line end)

def close(a, b):
    # 1e-9 relative; near zero an absolute 1e-9 (sin(pi) is exactly 0 here, 1.2e-16 in Python)
    return abs(a - b) <= 1e-9 * max(1, abs(a), abs(b))

def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    good = tot = 0
    bad = []
    lines = [a for a, _ in FIXED]
    out = iter(run(lines))
    for a, want in FIXED:
        if a.startswith('@') and '=' not in a: continue
        got = next(out)
        if a.startswith('@'): continue
        if want is None: continue
        tot += 1
        ok = False
        if isinstance(want, str) and want.startswith('ERR'): ok = got == 'ERR ' + want[3:]
        elif isinstance(want, str): ok = got.startswith('OK ' + want.strip('"') + ' |')
        elif isinstance(want, tuple) and want[0] == 'exact':
            p = got.split('|'); ok = got.startswith('OK') and close(float(p[1]), want[1]) and '.' not in p[0]
        elif isinstance(want, tuple):
            p = got.split('|'); ok = got.startswith('OK') and close(float(p[1]), want[0]) and close(float(p[2]), want[1])
        else:
            p = got.split('|'); ok = got.startswith('OK') and close(float(p[1]), want) and float(p[2]) == 0
        good += ok
        if not ok: bad.append('%s   want %s   got %s' % (a, want, got))
    r = random.Random(seed)
    nodes = [gen(r, r.randint(1, 4)) for _ in range(n)]
    nodes = [x for x in nodes if len(x.a) < 200]
    outs = run([x.a for x in nodes])
    for x, got in zip(nodes, outs):
        want = expect(x)
        tot += 1
        if isinstance(want, str):
            ok = got.startswith('ERR') and (want == 'ERR' and got in ('ERR 2', 'ERR 3') or got == 'ERR ' + want[3:])
            # a value that only just reaches a limit can fall either side
        else:
            p = got.split('|')
            ok = got.startswith('OK') and close(float(p[1]), want)
        good += ok
        if not ok and len(bad) < 40: bad.append('%s   want %s   got %s' % (x.a, want, got))
    for b in bad: print(b)
    print('passed %d of %d' % (good, tot))

main()
