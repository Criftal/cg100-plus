#!/usr/bin/env python3
"""Check cgos/src/eqroots.c against NumPy (and exact answers against their
own decimal values).   python3 cgos/tests/eqroots_test.py"""
import os, subprocess, random, math, sys, tempfile
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'src')
exe = os.path.join(tempfile.mkdtemp(prefix='eqh'), 'eqharness')
subprocess.check_call(['gcc', '-O1', '-g', '-Wall', '-Wextra', '-fsanitize=address,undefined', '-DM2_HOST',
    '-I', SRC, '-I', os.path.join(HERE, '..', 'sim'),
    os.path.join(HERE, 'eqharness.c'), os.path.join(SRC, 'eqroots.c'), '-o', exe, '-lm'])

def run(lines):
    r = subprocess.run([exe], input='\n'.join(lines) + '\n', capture_output=True, text=True, check=True, timeout=300)
    return r.stdout.split('\n')[:len(lines)]

class T:
    def __init__(s, line): s.t = line.split(); s.i = 0
    def num(s, f=int):
        v = f(s.t[s.i]); s.i += 1; return v
    def val(s):
        d = s.num(float); ex = s.num()
        if ex:
            n = s.num(); tot = 0.0
            for _ in range(n):
                p, q, sq = s.num(), s.num(), s.num()
                assert q > 0 and sq >= 1 and math.gcd(p, q) == 1, (p, q, sq)
                assert all(sq % (f * f) for f in range(2, int(sq ** .5) + 1)), 'not square-free %d' % sq
                tot += p / q * math.sqrt(sq)
            # the exact form must say what the double says
            assert abs(tot - d) <= 1e-7 * max(1, abs(d)), ('exact != double', tot, d)
        return d, bool(ex)

random.seed(100)
fails = []
def check_poly(name, coefs, truth, tol, want_exact=None):
    deg = len(coefs) - 1
    t = T(run(['P %d %s' % (deg, ' '.join(repr(float(c)) for c in coefs))])[0])
    return name, t, truth, tol, want_exact

cases = []
# 1. built from known roots: integers, fractions, surd pairs, complex pairs, repeats
for _ in range(3000):
    deg = random.randint(2, 6)
    poly = np.array([1.0]); truth = []; exact = True
    left = deg
    while left:
        kind = random.choice(['int', 'frac', 'surd', 'cplx', 'int'])
        if kind in ('surd', 'cplx') and left < 2: kind = 'int'
        if kind == 'int':
            r = random.randint(-9, 9); f = [1, -r]; truth.append(complex(r))
        elif kind == 'frac':
            p, q = random.randint(-9, 9), random.randint(2, 6); f = [q, -p]; truth.append(complex(p / q))
        elif kind == 'surd':
            while True:
                a, b = random.randint(-5, 5), random.choice([2, 3, 5, 6, 7, 10, 11])
                break
            f = [1, -2 * a, a * a - b]; truth += [complex(a + b ** .5), complex(a - b ** .5)]
        else:
            a, b = random.randint(-5, 5), random.randint(1, 12)
            f = [1, -2 * a, a * a + b]; truth += [complex(a, b ** .5), complex(a, -b ** .5)]
        poly = np.polymul(poly, f); left -= len(f) - 1
    k = random.choice([1, 1, 2, -1, -3])
    cases.append(('built', [int(round(c)) * k for c in poly], truth, 1e-7, True))
# 2. random integer coefficients (distinct roots almost surely): NumPy is the truth
for _ in range(2000):
    deg = random.randint(2, 6)
    c = [random.randint(-20, 20) for _ in range(deg + 1)]
    if c[0] == 0: c[0] = 1
    cases.append(('random', c, list(np.roots(c)), 1e-6, None))
# 3. decimal coefficients, including large and small ones
for _ in range(1000):
    deg = random.randint(2, 6)
    c = [round(random.uniform(-1, 1) * 10 ** random.randint(-2, 4), 3) for _ in range(deg + 1)]
    if c[0] == 0: c[0] = 1.5
    cases.append(('decimal', c, list(np.roots(c)), 1e-5, None))

# 4. the manual's examples, many-fold roots, extreme sizes
def mul(*f):
    r = np.array([1.0])
    for g in f: r = np.polymul(r, g)
    return [int(round(v)) for v in r]
def known(coefs, roots, tol=1e-7, exact=True):
    cases.append(('known', coefs, [complex(z) for z in roots], tol, exact))
s2, s3 = 2 ** .5, 3 ** .5
known([1, 2, -2], [-1 + s3, -1 - s3])
known([1, 3, 3, 1], [-1] * 3)
for m in range(2, 7):
    known(mul(*[[1, -1]] * m), [1] * m)
    known(mul(*[[3, -1]] * m), [1 / 3] * m)
    known(mul(*[[10, -7]] * m), [.7] * m)
    known(mul(*[[1, -100]] * m), [100] * m)
known(mul(*[[1, 0, -2]] * 2), [s2, s2, -s2, -s2])
known(mul(*[[1, 0, -2]] * 3), [s2] * 3 + [-s2] * 3)
known(mul(*[[1, 0, 1]] * 3), [1j] * 3 + [-1j] * 3)
known(mul(*[[1, 2, 5]] * 2, [1, -4], [1, -4]), [-1 + 2j] * 2 + [-1 - 2j] * 2 + [4, 4])
known([1, 0, 0, 0, 0, 0, -1], np.roots([1, 0, 0, 0, 0, 0, -1]))
known([1, 0, 0, 0, 0, 0, 0], [0] * 6)
known([1, -1000001, 1000000], [1000000, 1])
known([1, -(10 ** 9 + 7), 7 * 10 ** 9], [10 ** 9, 7])
known([1e50, 0, -1e50], [1, -1], exact=None)
known([1, 0, -1e40], [1e20, -1e20], exact=None)
known([1e-30, -3e-30, 2e-30], [2, 1], exact=None)
known([1, -2 * s2, 2], [s2, s2], 1e-6, exact=None)
known([1, -(1 + np.pi), np.pi], [np.pi, 1], exact=None)
known([2.5, -1.25, -3.75], [1.5, -1])

lines = ['P %d %s' % (len(c) - 1, ' '.join(repr(float(v)) for v in c)) for _, c, _, _, _ in cases]
out = run(lines)
inexact_built = 0
for (name, c, truth, tol, want), line in zip(cases, out):
    try:
        t = T(line)
        rc, n = t.num(), t.num()
        assert rc == 0, 'rc %d' % rc
        got = []; allex = True
        for _ in range(n):
            m = t.num()
            re, e1 = t.val(); im, e2 = t.val()
            got += [complex(re, im)] * m
            allex &= e1 and e2
        assert len(got) == len(c) - 1, ('count', len(got))
        rest = list(truth)
        for g in got:
            j = min(range(len(rest)), key=lambda j: abs(rest[j] - g))
            assert abs(rest[j] - g) <= tol * max(1, abs(g)), ('root', g, rest[j])
            rest.pop(j)
        if want and not allex: inexact_built += 1
        if len(c) == 3:
            d, _ = t.val()
            D = c[1] ** 2 - 4 * c[0] * c[2]
            assert abs(d - D) <= 1e-9 * max(1, abs(D)), ('disc', d, D)
    except AssertionError as e:
        fails.append((name, c, str(e)))
print('polynomials: %d, failed %d; built-from-exact-roots not fully exact: %d' % (len(cases), len(fails), inexact_built))
for f in fails[:8]: print('  ', f)

# linear systems
lc = []
for _ in range(3000):
    n = random.randint(2, 6)
    A = [[random.randint(-9, 9) for _ in range(n)] for _ in range(n)]
    b = [random.randint(-30, 30) for _ in range(n)]
    kind = random.choice(['any', 'any', 'any', 'dep', 'inc', 'dec'])
    if kind in ('dep', 'inc'):
        A[-1] = [2 * v for v in A[0]]; b[-1] = 2 * b[0] + (0 if kind == 'dep' else 1)
    if kind == 'dec':
        A = [[v / 10 for v in r] for r in A]; b = [v / 100 for v in b]
    lc.append((n, A, b))
out = run(['L %d %s' % (n, ' '.join(repr(float(v)) for i in range(n) for v in A[i] + [b[i]])) for n, A, b in lc])
lf = []; ninexact = 0
for (n, A, b), line in zip(lc, out):
    M = np.array(A, float); Ab = np.column_stack([M, b])
    r, ra = np.linalg.matrix_rank(M), np.linalg.matrix_rank(Ab)
    want = 0 if r == n else (2 if ra > r else 3)
    try:
        t = T(line); rc = t.num()
        assert rc == want, ('rc', rc, want)
        if rc == 0:
            x = np.linalg.solve(M, b)
            for i in range(n):
                v, e = t.val(); ninexact += not e
                assert abs(v - x[i]) <= 1e-7 * max(1, abs(x[i])), ('x', v, x[i])
    except AssertionError as e:
        lf.append((n, A, b, str(e)))
print('linear systems: %d, failed %d; inexact values on rational input: %d' % (len(lc), len(lf), ninexact))
for f in lf[:8]: print('  ', f)
sys.exit(1 if fails or lf else 0)
