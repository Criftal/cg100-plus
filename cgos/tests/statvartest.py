#!/usr/bin/env python3
"""ST3: the statistics result variables (Catalog > Variable Data > Statistics)
after a 1-Variable, a 2-Variable and a Linear Regression calculation in
Statistics, read back in a fresh evaluator through CG100P.VAR (sim --eval with
SIM_STORE), against Python's statistics module and numpy.
    statvartest.py [-v]"""
import os, subprocess, sys, tempfile, statistics
import numpy as np
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
verbose = '-v' in sys.argv

def keys_for(xs, ys):
    t = lambda v: ('MINUS ' if v < 0 else '') + ' '.join('DOT' if ch == '.' else ch for ch in str(abs(v))) + ' EXE'
    k = 'RIGHT LEFT ' + ' '.join(t(v) for v in xs) + ' RIGHT ' + ' '.join(t(v) for v in ys) + ' LEFT' + ' UP' * len(xs)
    return k.split()

ONE = 'NEXTTAB NEXTTAB'.split()
TWO = 'PREVTAB DOWN OK 2 NEXTTAB'.split()
LIN = 'PREVTAB PGUP PGUP DOWN OK 3 NEXTTAB'.split()

def run(keys, names):
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, SIM_APP='stat', SIM_VANILLA='1', SIM_STORE=d)
        subprocess.run([SIM] + keys + ['HOME'], env=env, capture_output=True, timeout=60, check=True)
        env = dict(os.environ, SIM_STORE=d)
        src = ''.join('(@S%s())\n' % n for n in names)
        r = subprocess.run([SIM, '--eval'], input=src.encode(), env=env, capture_output=True, timeout=60)
    out = {}
    lines = [l for l in r.stdout.decode('latin-1').splitlines() if l.startswith('OK') or 'ERROR' in l]
    for n, l in zip(names, lines):
        parts = l.split('|')
        out[n] = float(parts[1].replace('\x87', '-')) if l.startswith('OK') else None
    return out

def quart(v):
    s = sorted(v); n = len(s); h = n // 2
    lo, hi = s[:h], s[h + (n % 2):]
    return statistics.median(lo), statistics.median(s), statistics.median(hi)

SETS = [([3, 7, 2, 9, 4, 6, 4], [1, 5, 2.5, 8, 3, 7, 4]),
        ([1.5, 2, 3.25, 4, 5, 8, 10, 11], [2, 4, 5, 4, 5, 7, 8, 9]),
        ([-2, 0, 1, 3, 3, 6], [5, 3, 2, 0, -1, -4])]
good = tot = 0
for xs, ys in SETS:
    x, y = np.array(xs, float), np.array(ys, float)
    q1, med, q3 = quart(xs)
    a, b = np.polyfit(x, y, 1)
    r = np.corrcoef(x, y)[0, 1]
    sse = ((y - (a * x + b)) ** 2).sum()
    want1 = {'xm': x.mean(), 'Sx': x.sum(), 'Sx2': (x * x).sum(), 'sgx': x.std(), 'sx': x.std(ddof=1), 'n': len(x),
             'minX': x.min(), 'maxX': x.max(), 'Q1': q1, 'Med': med, 'Q3': q3, 'Mod': statistics.multimode(xs)[0]}
    want2 = {'ym': y.mean(), 'Sy': y.sum(), 'Sy2': (y * y).sum(), 'Sxy': (x * y).sum(), 'sgy': y.std(), 'sy': y.std(ddof=1),
             'minY': y.min(), 'maxY': y.max(), 'xm': x.mean(), 'n': len(x)}
    want3 = {'a': a, 'b': b, 'r': r, 'r2': r * r, 'MSe': sse / (len(x) - 2), 'ym': y.mean()}
    base = keys_for(xs, ys)
    for stage, keys, want in (('1-Variable', base + ONE, want1), ('2-Variable', base + ONE + TWO, want2),
                              ('LinearReg', base + ONE + TWO + LIN, want3)):
        got = run(keys, list(want))
        for n, w in want.items():
            tot += 1
            g = got.get(n)
            ok = g is not None and abs(g - w) <= 1e-9 * max(1, abs(w))
            good += ok
            if verbose or not ok:
                print('%-10s %-5s want %.12g got %s %s' % (stage, n, w, g, '' if ok else 'WRONG'))
print('statvartest: passed %d of %d' % (good, tot))
