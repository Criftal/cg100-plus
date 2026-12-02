#!/usr/bin/env python3
"""Writes distvalues.txt, the reference values disttest.py holds distmath.h to:
40-digit mpmath (SciPy is not installed on the build machine). Run it with a
python that has mpmath (~/dev/cg100/venv/bin/python) only to add cases.
Lines:  p d tail a b c x1 x2 value     a probability
        i d tail a b c p x             an inverse
        c mu sigma p halfwidth         Normal's central inverse
        d d a b c code                 the OS's limits (0 ok, 1 Out of
                                       Domain, 2 not an integer)"""
import os
from mpmath import mp, mpf, ncdf, gammainc, betainc, binomial, exp, factorial, findroot, floor, ceil, sqrt, log

mp.dps = 40
BIN, NOR, POI, GEO, HYP, STU, CHI, FD = range(8)
LE, RANGE, GE, EQ = range(4)

def pmf(d, a, b, c, k):
    if d == BIN: return binomial(a, k) * b**k * (1 - b)**(a - k) if 0 <= k <= a else mpf(0)
    if d == POI: return exp(-a) * a**k / factorial(k) if k >= 0 else mpf(0)
    if d == GEO: return a * (1 - a)**(k - 1) if k >= 1 else mpf(0)
    if d == HYP:
        if k < max(0, a + b - c) or k > min(a, b): return mpf(0)
        return binomial(b, k) * binomial(c - b, a - k) / binomial(c, a)

def below(d, a, b, c, x):           # P(X <= x), continuous
    x = mpf(x)
    if d == NOR: return ncdf((x - a) / b)
    if d == STU:
        t = betainc(a / mpf(2), mpf(1) / 2, 0, a / (a + x * x), regularized=True) / 2
        return t if x < 0 else 1 - t
    if x <= 0: return mpf(0)
    if d == CHI: return gammainc(a / mpf(2), 0, x / 2, regularized=True)
    return betainc(a / mpf(2), b / mpf(2), 0, a * x / (a * x + b), regularized=True)

def above(d, a, b, c, x):
    x = mpf(x)
    if d == NOR: return ncdf((a - x) / b)
    if d == STU: return below(d, a, b, c, -x)
    if x <= 0: return mpf(1)
    if d == CHI: return gammainc(a / mpf(2), x / 2, mp.inf, regularized=True)
    return betainc(b / mpf(2), a / mpf(2), 0, b / (a * x + b), regularized=True)

def discrete(d): return d in (BIN, POI, GEO, HYP)

def prob(d, tail, a, b, c, x1, x2):
    if discrete(d):
        if tail == EQ: return pmf(d, a, b, c, x1)
        lo = {LE: 0, RANGE: x1, GE: x1}[tail]
        if tail == GE:
            return 1 - sum((pmf(d, a, b, c, k) for k in range(0, x1)), mpf(0))
        hi = x1 if tail == LE else x2
        return sum((pmf(d, a, b, c, k) for k in range(lo, hi + 1)), mpf(0))
    if tail == LE: return below(d, a, b, c, x1)
    if tail == GE: return above(d, a, b, c, x1)
    if below(d, a, b, c, x1) > mpf(1) / 2:
        return above(d, a, b, c, x1) - above(d, a, b, c, x2)
    return below(d, a, b, c, x2) - below(d, a, b, c, x1)

def M(v): return mpf(str(v))        # the decimal as typed

lines = []
def P(d, tail, par, x1, x2=0):
    a, b, c = (list(par) + [0, 0])[:3]
    q = [M(v) if isinstance(v, float) else v for v in (a, b, c)]
    x = [v if discrete(d) else M(v) for v in (x1, x2)]
    r = prob(d, tail, *q, *x)
    lines.append('p %d %d %r %r %r %r %r %s' % (d, tail, a, b, c, x1, x2, mp.nstr(r, 17)))

for t in (LE, GE, EQ):
    P(BIN, t, (10, 0.3), 3); P(BIN, t, (20, 0.5), 14); P(BIN, t, (50, 0.02), 4); P(BIN, t, (1000, 0.4), 385)
    P(POI, t, (3.5,), 2); P(POI, t, (12.0,), 20); P(POI, t, (250.0,), 230)
    P(GEO, t, (0.2,), 3); P(GEO, t, (0.05,), 40)
    P(HYP, t, (5, 10, 30), 2); P(HYP, t, (40, 60, 200), 15)
P(BIN, RANGE, (10, 0.3), 2, 5); P(BIN, RANGE, (200, 0.45), 80, 100)
P(POI, RANGE, (3.5,), 1, 8); P(GEO, RANGE, (0.2,), 2, 6); P(HYP, RANGE, (40, 60, 200), 8, 14)
for t in (LE, GE):
    for x in (-3.5, -0.4, 0.0, 1.96, 6.5):
        P(NOR, t, (0.0, 1.0), x)
    P(NOR, t, (50.0, 4.0), 55.5); P(NOR, t, (50.0, 4.0), 12.0)
    for df in (1, 7, 30, 1000): P(STU, t, (df,), 1.5); P(STU, t, (df,), -2.75)
    for df in (1, 2, 9, 100): P(CHI, t, (df,), 3.84); P(CHI, t, (df,), 120.0)
    P(FD, t, (3, 12), 3.49); P(FD, t, (1, 1), 0.2); P(FD, t, (40, 60), 1.7)
P(NOR, RANGE, (50.0, 4.0), 46.0, 54.0); P(NOR, RANGE, (0.0, 1.0), 4.0, 5.0)
P(STU, RANGE, (7,), -1.0, 2.0); P(CHI, RANGE, (9,), 2.7, 19.02); P(FD, RANGE, (3, 12), 0.5, 3.49)

# inverses: continuous by bisection on the exact function
def solve(f, lo, hi):
    flo = f(lo)
    while f(hi) * flo > 0: hi *= 2
    for _ in range(140):
        m = (lo + hi) / 2
        if f(m) * flo > 0: lo = m
        else: hi = m
    return (lo + hi) / 2

for d, par, lo, hi in ((NOR, (50.0, 4.0), -200, 300), (NOR, (0.0, 1.0), -40, 40), (STU, (7,), -50, 50),
                       (STU, (1,), -10**5, 10**5), (CHI, (1,), 0, 100), (CHI, (9,), 0, 100),
                       (FD, (3, 12), 0, 100)):
    a, b, c = (list(par) + [0, 0])[:3]
    for tail in (LE, GE):
        for p in ('0.001', '0.05', '0.5', '0.9', '0.975'):
            f = lambda x: (below if tail == LE else above)(d, mpf(a), mpf(b), c, x) - mpf(p)
            x = solve(f, mpf(lo), mpf(hi))
            if abs(x) < mpf('1e-15'): x = mpf(0)
            lines.append('i %d %d %r %r %r %s %s' % (d, tail, a, b, c, p, mp.nstr(x, 17)))
# discrete: the smallest x with P(X<=x) >= p; the largest with P(X>=x) >= p
for d, par in ((BIN, (10, 0.3)), (BIN, (100, 0.5)), (POI, (3.5,)), (GEO, (0.2,)), (HYP, (5, 10, 30))):
    a, b, c = (list(par) + [0, 0])[:3]
    q = [M(v) if isinstance(v, float) else v for v in (a, b, c)]
    for tail in (LE, GE):
        for p in ('0.01', '0.05', '0.5', '0.9', '0.995'):
            if tail == LE:
                k = 0
                while prob(d, LE, *q, k, 0) < mpf(p): k += 1
            else:
                k = 0
                while prob(d, GE, *q, k + 1, 0) >= mpf(p): k += 1
            lines.append('i %d %d %r %r %r %s %d' % (d, tail, a, b, c, p, k))
for mu, s in ((50, 4), (0, 1), (-3, 0.25)):
    for p in ('0', '0.5', '0.68', '0.95', '0.999'):
        z = mpf(0) if p == '0' else solve(lambda z: 2 * ncdf(z) - 1 - mpf(p), mpf(0), mpf(10))
        lines.append('c %r %r %s %s' % (mu, s, p, mp.nstr(z * M(s), 17)))

# the manual's Out of Domain list, either side of each limit
for d, a, b, c, code in (
    (BIN, 99999, .5, 0, 0), (BIN, 100000, .5, 0, 1), (BIN, 10, .00001, 0, 1), (BIN, 10, .000011, 0, 0),
    (BIN, 10, .99999, 0, 1), (BIN, 10, .99998, 0, 0), (BIN, 10, 0, 0, 0), (BIN, 10, 1, 0, 0),
    (BIN, 10, 2, 0, 1), (BIN, -1, .5, 0, 1), (BIN, 2.5, .5, 0, 2),
    (NOR, 1e10, 1, 0, 1), (NOR, 9e9, 1, 0, 0), (NOR, 1e-10, 1, 0, 1), (NOR, 0, 1, 0, 0),
    (NOR, 0, 1e10, 0, 1), (NOR, 0, 0, 0, 1),
    (POI, 999, 0, 0, 0), (POI, 1000, 0, 0, 1), (POI, 0, 0, 0, 1),
    (GEO, .00001, 0, 0, 1), (GEO, .000011, 0, 0, 0), (GEO, .99999, 0, 0, 1), (GEO, 1, 0, 0, 0),
    (HYP, 200, 300, 400, 0), (HYP, 201, 300, 400, 1), (HYP, 5, 100000, 200000, 1),
    (HYP, 5, 10, 100000, 1), (HYP, 5, 31, 30, 1), (HYP, 5.5, 10, 30, 2),
    (STU, 0, 0, 0, 1), (STU, 2.5, 0, 0, 0), (CHI, 2.5, 0, 0, 2), (CHI, 0, 0, 0, 1), (CHI, 1e8, 0, 0, 0),
    (CHI, 1e16, 0, 0, 1), (FD, 2000000, 5, 0, 0), (FD, 2000001, 5, 0, 1), (FD, 5, 1.5, 0, 2)):
    lines.append('d %d %r %r %r %d' % (d, a, b, c, code))

path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'distvalues.txt')
open(path, 'w').write('\n'.join(lines) + '\n')
print(len(lines), 'cases')
