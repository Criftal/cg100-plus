#!/usr/bin/env python3
"""cas_int.c against SymPy: every integrand in inttest_cases.txt (calculator
ASCII form) must integrate, and SymPy's derivative of our answer must equal
the integrand at random points.   ~/dev/cg100/venv/bin/python tests/inttest.py"""
import os, random, subprocess, sys
import sympy as sp
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/inttest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe,
                       HERE + '/castest.c', HERE + '/../src/cas.c', HERE + '/../src/cas_alg.c', HERE + '/../src/cas_int.c', HERE + '/../src/cas_trig.c', HERE + '/../src/cas_ineq.c', HERE + '/../src/cas_sim.c', HERE + '/../src/cas_series.c', HERE + '/../src/cas_ode.c', HERE + '/../src/cas_tools.c', '-lm'])
x = sp.Symbol('x', real=True)
NS = dict(x=x, E=sp.E, pi=sp.pi, log=sp.log, Abs=sp.Abs, I=sp.I)
cases = [l.strip() for l in open(HERE + '/inttest_cases.txt') if l.strip() and not l.startswith('#')]
inp = ''.join('parse %s\nintegrate %s\n' % (c, c) for c in cases)
out = subprocess.run([exe], input=inp, capture_output=True, text=True).stdout.split('\n')
good = 0
rnd = random.Random(1)
for i, c in enumerate(cases):
    p, r = out[2 * i], out[2 * i + 1]
    if not p.startswith('OK') or not r.startswith('OK'):
        print('FAIL', c, p, r); continue
    f = sp.sympify(p[3:], locals=NS); F = sp.sympify(r[3:], locals=NS)
    d = sp.diff(F, x); ok = 0; bad = False
    for _ in range(12):
        v = rnd.uniform(-6, 6)
        try:
            a, b = complex(sp.N(d.subs(x, v))), complex(sp.N(f.subs(x, v)))
            if abs(complex(sp.N(F.subs(x, v))).imag) > 1e-9: continue   # outside the answer's real domain
        except Exception: continue
        if abs(a.imag) > 1e-9 or abs(b.imag) > 1e-9 or not all(map(lambda z: abs(z) < 1e12, (a, b))): continue
        if abs(a - b) > 1e-7 * (1 + abs(b)): bad = True; break
        ok += 1
    if bad or ok < 2: print('WRONG' if bad else 'UNCHECKED', c, r[3:]); continue
    good += 1
    if '-v' in sys.argv: print('ok', c, '=', r[3:])
print('passed %d of %d' % (good, len(cases)))
