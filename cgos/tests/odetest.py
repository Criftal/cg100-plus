#!/usr/bin/env python3
"""cas_ode.c: differential equations against reviewed answers, and every
explicit answer Y = ... checked by SymPy (dY/dx - f = 0, or aY''+bY'+cY-f = 0).
    ~/dev/cg100/venv/bin/python tests/odetest.py [--update]"""
import os, subprocess, sys, random
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/odetest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe, HERE + '/castest.c']
    + [HERE + '/../src/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')] + ['-lm'])
cases = [l.strip() for l in open(HERE + '/odetest_cases.txt') if l.strip()]
got = subprocess.run([exe], input=''.join(c + '\n' for c in cases), capture_output=True, text=True).stdout.splitlines()
exp_path = HERE + '/odetest_expected.txt'
if '--update' in sys.argv:
    open(exp_path, 'w').write('\n'.join(got) + '\n'); print('updated'); sys.exit()
exp = open(exp_path).read().splitlines()
good = 0
try:
    import sympy as sp
    x = sp.Symbol('x'); NS = dict(x=x, E=sp.E, pi=sp.pi, A=sp.Symbol('A'), B=sp.Symbol('B'), C=sp.Symbol('C'), Y=sp.Symbol('Y'), e=sp.E)
except ImportError: sp = None
def conv(s): return s.replace('~', '-').replace('^', '**')
for c, g, e in zip(cases, got, exp):
    ok = g == e
    if ok and sp and g.startswith('OK Y=='):
        Yx = sp.sympify(g[6:], locals=NS)
        kind, rest = c.split(' ', 1); f = rest.split(';')
        import re
        imp = lambda s: sp.parse_expr(conv(s), local_dict=NS, transformations=sp.parsing.sympy_parser.standard_transformations + (sp.parsing.sympy_parser.implicit_multiplication_application,))
        if kind in ('dsolve', 'dsolvec'): res = sp.diff(Yx, x) - imp(f[0]).subs(NS['Y'], Yx)
        else:
            a, b, cc = [imp(t) for t in f[:3]]; ff = imp(f[3]) if len(f) > 3 else 0
            res = a * sp.diff(Yx, x, 2) + b * sp.diff(Yx, x) + cc * Yx - ff
        vals = {NS['A']: 1.3, NS['B']: -0.7, NS['C']: 0.4}
        for xv in (0.3, 1.1, 2.2):
            v = complex(sp.N(res.subs(vals).subs(x, xv)))
            if abs(v) > 1e-8: ok = False; print('WRONG', c, g)
    if ok: good += 1
    elif g != e: print('DIFF', c, '\n  got', g, '\n  want', e)
print('passed %d of %d' % (good, len(exp)))
