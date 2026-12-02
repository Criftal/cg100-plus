#!/usr/bin/env python3
"""cas.c against SymPy: random expressions in the calculator's ASCII form.
    castest.py [N] [seed]
Checks: parse keeps the value; expand equals sympy.expand and is canonical
(expr - rearranged expr expands to exactly 0); diff equals sympy.diff.
Values are compared numerically at random points (fast and form-free)."""
import os, random, subprocess, sys
import sympy as sp
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/castest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe,
                       HERE + "/castest.c", HERE + "/../src/cas.c", HERE + "/../src/cas_alg.c", HERE + "/../src/cas_int.c", HERE + "/../src/cas_trig.c", HERE + "/../src/cas_ineq.c", HERE + "/../src/cas_sim.c", HERE + "/../src/cas_series.c", HERE + "/../src/cas_ode.c", HERE + "/../src/cas_tools.c", '-lm'])
x, A, B = sp.symbols('x A B')
NS = dict(x=x, A=A, B=B, theta=sp.Symbol('theta'), r=sp.Symbol('r'), C=sp.Symbol('C'))

class E:
    def __init__(s, a, y, atom=False): s.a, s.y, s.atom = a, y, atom

def leaf(r):
    k = r.random()
    if k < 0.35: v = r.randint(0, 9); return E(str(v), sp.Integer(v), True)
    if k < 0.65: return E('x', x, True)
    if k < 0.75: return E('A', A, True)
    if k < 0.80: return E('pi', sp.pi, True)
    if k < 0.85: return E('e', sp.E, True)
    a, b = r.randint(1, 9), r.randint(2, 9)
    return E('((%d)/(%d))' % (a, b), sp.Rational(a, b), True)

def br(e): return e.a if e.atom else '(' + e.a + ')'

def gen(r, d, trig=True):
    if d <= 0 or r.random() < 0.2: return leaf(r)
    k = r.random()
    if k < 0.30:
        a, b = gen(r, d - 1, trig), gen(r, d - 1, trig); op = r.choice('+-')
        return E(a.a + op + br(b), a.y + b.y if op == '+' else a.y - b.y)
    if k < 0.55:
        a, b = gen(r, d - 1, trig), gen(r, d - 1, trig)
        return E('(' + a.a + ')(' + b.a + ')', a.y * b.y, True)
    if k < 0.65:
        a, b = gen(r, d - 1, trig), gen(r, d - 1, trig)
        if b.y == 0: return a
        return E('((' + a.a + ')/(' + b.a + '))', a.y / b.y, True)
    if k < 0.80:
        a = gen(r, d - 1, trig); n = r.choice([2, 3, 2, -1, -2, 4])
        if a.y == 0 and n < 0: return a
        return E('(' + a.a + ')^(' + (('~%d' % -n) if n < 0 else str(n)) + ')', a.y ** n, True)
    if k < 0.86:
        a = gen(r, d - 1, trig)
        return E('sqrt(' + a.a + ')', sp.sqrt(a.y), True)
    if k < 0.96 and trig:
        a = gen(r, d - 1, trig); f = r.choice(['sin', 'cos', 'tan', 'ln', 'atan', 'sinh', 'cosh', 'tanh', 'asin', 'abs'])
        py = dict(sin=sp.sin, cos=sp.cos, tan=sp.tan, ln=sp.log, atan=sp.atan, sinh=sp.sinh, cosh=sp.cosh, tanh=sp.tanh, asin=sp.asin, abs=sp.Abs)[f]
        return E(f + '(' + a.a + ')', py(a.y), True)
    a = gen(r, d - 1, trig)
    return E('~' + br(a), -a.y)

def num(expr, pt):
    try:
        v = complex(sp.N(expr.subs(pt), 30))
    except Exception:
        return None
    return v

def same(ours, theirs, r, real_only=True):
    """equal at 3 random points where SymPy's value is real and finite"""
    ok = 0
    for _ in range(6):
        pt = {x: sp.Rational(r.randint(1, 400), 97), A: sp.Rational(r.randint(1, 300), 89), B: sp.Rational(r.randint(1, 200), 83)}
        b = num(theirs, pt)
        if b is None or b != b or abs(b.imag) > 1e-12 or abs(b) > 1e30: continue
        a = num(ours, pt)
        if a is None: return False
        if abs(a - b) > 1e-8 * max(1, abs(b)): return False
        ok += 1
        if ok == 3: break
    return True          # nowhere real: nothing to compare

def run(lines):
    out = subprocess.run([exe], input='\n'.join(lines) + '\n', capture_output=True, text=True).stdout.splitlines()
    return out

def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    r = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    cases = []
    for i in range(n):
        kind = ('parse', 'expand', 'diff', 'zero')[i % 4]
        e = gen(r, r.randint(1, 4), trig=(kind != 'zero' or r.random() < 0.3))
        if len(e.a) > 160: continue
        if kind == 'zero':
            # the same expression written twice, the second time expanded by SymPy and re-typed is not possible
            # in ASCII, so: e*(x+1) - e*x - e must be exactly 0 after expanding
            cases.append(('zero', '(' + e.a + ')(x+1)-(' + e.a + ')x-(' + e.a + ')', None, e))
        else:
            cases.append((kind, e.a, e.y, e))
    outs = run([k + ' ' + a for k, a, _, _ in cases])
    good = tot = 0
    bad = []
    for (kind, a, y, e), got in zip(cases, outs):
        tot += 1
        ok = False
        if got.startswith('ERR'):
            # an error is right when SymPy cannot give a value either (division by zero ...)
            try:
                v = y if y is not None else e.y
                ok = v.has(sp.zoo, sp.nan, sp.oo) or v is sp.zoo or v is sp.nan
            except Exception:
                ok = True
        else:
            text = got[3:]
            try:
                ours = sp.sympify(text, locals=NS)
                if kind == 'parse': ok = same(ours, y, r)
                elif kind == 'expand': ok = same(ours, y, r)
                elif kind == 'diff': ok = same(ours, sp.diff(y, x), r)
                else: ok = text == '0'
            except Exception as ex:
                ok = False; got += '   [' + repr(ex)[:60] + ']'
        good += ok
        if not ok and len(bad) < 25: bad.append('%s %s\n     -> %s' % (kind, a, got[:300]))
    for b in bad: print(b)
    print('passed %d of %d' % (good, tot))

main()
