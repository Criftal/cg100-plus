#!/usr/bin/env python3
"""statdist.c (Statistics' tests and intervals) against scipy on many random
cases, the numbers read off the real OS (emulator, OS 02.20), and textbook-style
cases for CG100+'s "Expected: Model" goodness of fit.

    python3 -m venv V && V/bin/pip install scipy numpy
    V/bin/python tests/stat2math_test.py
"""
import math, os, random, subprocess, sys
import numpy as np
from scipy import stats
os.chdir(os.path.dirname(os.path.abspath(__file__)))
os.makedirs('out', exist_ok=True)
subprocess.run(['gcc', '-Wall', '-O1', '-I../src', '-o', 'out/stat2harness', 'stat2harness.c',
                '../src/statdist.c', '../src/distmath.c', '-lm'], check=True)
proc = subprocess.Popen(['out/stat2harness'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

def ask(op, *args):
    flat = []
    for a in args:
        if isinstance(a, (list, tuple, np.ndarray)): flat += list(a)
        else: flat.append(a)
    proc.stdin.write(op + ' ' + ' '.join(repr(float(v)) for v in flat) + '\n')
    proc.stdin.flush()
    r = proc.stdout.readline().split()
    if r[0] == 'err': return ' '.join(r[1:])
    return [float(v) for v in r[1:]]

good = bad = 0
def check(name, got, want, tol=1e-8, absolute=1e-12):
    global good, bad
    if isinstance(got, str) or isinstance(want, str):
        ok = got == want
    else:
        ok = all(math.isclose(g, w, rel_tol=tol, abs_tol=absolute) for g, w in zip(got, want)) \
             and len(got) >= len(want)
    if ok: good += 1
    else:
        bad += 1
        if bad <= 25: print('FAIL', name, '\n   got ', got, '\n   want', want)

def tails(sf, cdf, s, tail):
    lo, hi = cdf(s), sf(s)
    return lo if tail == 1 else hi if tail == 2 else min(1.0, 2 * min(lo, hi))
znorm = lambda s, t: tails(stats.norm.sf, stats.norm.cdf, s, t)
tdist = lambda s, df, t: tails(lambda v: stats.t.sf(v, df), lambda v: stats.t.cdf(v, df), s, t)
fdist = lambda s, a, b, t: tails(lambda v: stats.f.sf(v, a, b), lambda v: stats.f.cdf(v, a, b), s, t)

rng = random.Random(7)
for case in range(600):
    tail = case % 3
    n1, n2 = rng.randint(2, 200), rng.randint(2, 200)
    d1 = np.array([rng.gauss(rng.uniform(-3, 3), rng.uniform(0.1, 5)) for _ in range(n1)])
    d2 = np.array([rng.gauss(rng.uniform(-3, 3), rng.uniform(0.1, 5)) for _ in range(n2)])
    m1, m2, s1, s2 = d1.mean(), d2.mean(), d1.std(ddof=1), d2.std(ddof=1)
    sg1, sg2, mu0 = rng.uniform(0.1, 9), rng.uniform(0.1, 9), rng.uniform(-4, 4)
    conf = rng.choice([0.9, 0.95, 0.99, rng.uniform(0.01, 0.999)])
    two = [m1, s1, n1, sg1, m2, s2, n2, sg2]
    # 1-sample Z, t
    z = (m1 - mu0) / (sg1 / math.sqrt(n1))
    check('z1', ask('z1', mu0, sg1, m1, n1, tail), [z, znorm(z, tail)])
    r = stats.ttest_1samp(d1, mu0, alternative=['two-sided', 'less', 'greater'][tail])
    check('t1', ask('t1', mu0, m1, s1, n1, tail), [r.statistic, r.pvalue, n1 - 1])
    se = math.sqrt(sg1 ** 2 / n1 + sg2 ** 2 / n2)
    z = (m1 - m2) / se
    check('z2', ask('z2', two, tail), [z, znorm(z, tail)])
    for pooled in (0, 1):
        r = stats.ttest_ind(d1, d2, equal_var=bool(pooled), alternative=['two-sided', 'less', 'greater'][tail])
        got = ask('t2', two, pooled, tail)
        check('t2', got, [r.statistic, r.pvalue, r.df])
        ci = r.confidence_interval(conf) if tail == 0 else \
            stats.ttest_ind(d1, d2, equal_var=bool(pooled)).confidence_interval(conf)
        check('it2', ask('it2', conf, two, pooled), [ci.low, ci.high, r.df], 1e-7, 1e-9)
    F = s1 ** 2 / s2 ** 2
    check('f2', ask('f2', two, tail), [F, fdist(F, n1 - 1, n2 - 1, tail)])
    k = stats.norm.isf((1 - conf) / 2)
    check('iz1', ask('iz1', conf, sg1, m1, n1), [m1 - k * sg1 / math.sqrt(n1), m1 + k * sg1 / math.sqrt(n1)], 1e-7, 1e-9)
    check('iz2', ask('iz2', conf, two), [m1 - m2 - k * se, m1 - m2 + k * se], 1e-7, 1e-9)
    ci = stats.ttest_1samp(d1, 0).confidence_interval(conf)
    check('it1', ask('it1', conf, m1, s1, n1), [ci.low, ci.high, n1 - 1], 1e-7, 1e-9)
    # proportions
    N1, N2 = rng.randint(1, 500), rng.randint(1, 500)
    x1, x2 = rng.randint(0, N1), rng.randint(0, N2)
    p0 = rng.uniform(0.01, 0.99)
    ph = x1 / N1
    z = (ph - p0) / math.sqrt(p0 * (1 - p0) / N1)
    check('p1', ask('p1', p0, x1, N1, tail), [z, znorm(z, tail)])
    pp = (x1 + x2) / (N1 + N2)
    if 0 < pp < 1:
        z = (ph - x2 / N2) / math.sqrt(pp * (1 - pp) * (1 / N1 + 1 / N2))
        got = ask('p2', x1, N1, x2, N2, tail)
        check('p2', got, [z, znorm(z, tail)])
        check('p2 phat', got[4:], [ph, x2 / N2, pp])
    e = k * math.sqrt(ph * (1 - ph) / N1)
    check('ip1', ask('ip1', conf, x1, N1), [ph - e, ph + e], 1e-7, 1e-9)
    q = x2 / N2
    e = k * math.sqrt(ph * (1 - ph) / N1 + q * (1 - q) / N2)
    check('ip2', ask('ip2', conf, x1, N1, x2, N2), [ph - q - e, ph - q + e], 1e-7, 1e-9)
    # regression
    n = rng.randint(3, 40)
    xs = np.array([rng.uniform(-10, 10) for _ in range(n)])
    fs = np.array([rng.randint(1, 4) for _ in range(n)])
    ys = 1.5 + rng.uniform(-2, 2) * xs + np.array([rng.gauss(0, 3) for _ in range(n)])
    X, Y = np.repeat(xs, fs), np.repeat(ys, fs)
    r = stats.linregress(X, Y, alternative=['two-sided', 'less', 'greater'][tail])
    df = len(X) - 2
    se = math.sqrt(((Y - r.intercept - r.slope * X) ** 2).sum() / df)
    check('lr', ask('lr', n, tail, xs, ys, fs),
          [r.rvalue * math.sqrt(df / (1 - r.rvalue ** 2)), r.pvalue, df, r.intercept, r.slope, se, r.rvalue, r.rvalue ** 2], 1e-7)
    # goodness of fit
    c = rng.randint(2, 15)
    obs = np.array([rng.randint(0, 60) for _ in range(c)], float)
    if obs.sum() == 0: obs[0] = 1
    w = np.array([rng.uniform(0.2, 3) for _ in range(c)])
    expd = obs.sum() * w / w.sum()
    r = stats.chisquare(obs, expd)
    check('gof', ask('gof', c, c - 1, obs, expd),
          [r.statistic, r.pvalue] + list((obs - expd) ** 2 / expd))
    rows, cols = rng.randint(2, 6), rng.randint(2, 6)
    tab = np.array([[rng.randint(1, 50) for _ in range(cols)] for _ in range(rows)], float)
    chi, p, df, ex = stats.chi2_contingency(tab, correction=False)
    check('tw', ask('tw', rows, cols, tab.ravel()), [chi, p, df] + list(ex.ravel()))
    # ANOVA, one-way (unbalanced allowed)
    g = rng.randint(2, 6)
    groups = [np.array([rng.gauss(i * rng.uniform(0, 1), 2) for _ in range(rng.randint(2, 12))]) for i in range(g)]
    A = np.concatenate([[i + 1] * len(v) for i, v in enumerate(groups)])
    D = np.concatenate(groups)
    order = list(range(len(D))); rng.shuffle(order)
    r = stats.f_oneway(*groups)
    got = ask('an', len(D), 1, A[order], D[order])
    ssa = sum(len(v) * (v.mean() - D.mean()) ** 2 for v in groups)
    sse = sum(((v - v.mean()) ** 2).sum() for v in groups)
    check('an1', got, [2, g - 1, ssa, ssa / (g - 1), r.statistic, r.pvalue, len(D) - g, sse, sse / (len(D) - g), 0, 0])
    # two-way, balanced, from the cell means
    ka, kb, each = rng.randint(2, 4), rng.randint(2, 4), rng.randint(1, 4)
    cube = np.array([[[rng.gauss(i + 0.5 * j, 2) for _ in range(each)] for j in range(kb)] for i in range(ka)])
    A = [i + 1 for i in range(ka) for j in range(kb) for _ in range(each)]
    B = [j + 1 for i in range(ka) for j in range(kb) for _ in range(each)]
    D = cube.ravel()
    gm = cube.mean()
    ssa = kb * each * ((cube.mean(axis=(1, 2)) - gm) ** 2).sum()
    ssb = ka * each * ((cube.mean(axis=(0, 2)) - gm) ** 2).sum()
    cm = cube.mean(axis=2)
    ssab = each * ((cm - cube.mean(axis=(1, 2))[:, None] - cube.mean(axis=(0, 2))[None, :] + gm) ** 2).sum()
    sst = ((D - gm) ** 2).sum()
    terms = [(ka - 1, ssa), (kb - 1, ssb)]
    if each > 1:
        terms.append(((ka - 1) * (kb - 1), ssab))
        dfe, sse = ka * kb * (each - 1), sst - ssa - ssb - ssab
    else:
        dfe, sse = (ka - 1) * (kb - 1), ssab
    want = [len(terms) + 1]
    for d, ss in terms:
        Fv = (ss / d) / (sse / dfe)
        want += [d, ss, ss / d, Fv, stats.f.sf(Fv, d, dfe)]
    want += [dfe, sse, sse / dfe, 0, 0]
    check('an2', ask('an', len(D), 2, A, B, D), want, 1e-7, 1e-9)

# CG100+: expected counts from a model, with the same pooling rule in Python
def model_cells(model, obs, first, N, param, est, ratio):
    k, tot = len(obs), sum(obs)
    mean = sum(o * (first + i) for i, o in enumerate(obs)) / tot
    if model == 1:
        p = mean / N if est else param
        d = stats.binom(N, p)
    if model == 2:
        p = mean if est else param
        d = stats.poisson(p)
    if model in (1, 2):
        probs = [d.pmf(first + i) for i in range(k)]
        probs[0] = d.cdf(first)
        probs[-1] = d.sf(first + k - 2)
    elif model == 0: probs, p = [1 / k] * k, 0
    else: probs, p = [r / sum(ratio) for r in ratio], 0
    return [[i, i, obs[i], tot * probs[i]] for i in range(k)], p

def pool(cells):
    while len(cells) > 1:
        short = [i for i, c in enumerate(cells) if c[3] < 5 - 1e-9]
        if not short: break
        i = min(short, key=lambda q: (cells[q][3], q))
        if i == 0: j = 1
        elif i == len(cells) - 1: j = i - 1
        else: j = i - 1 if cells[i - 1][3] <= cells[i + 1][3] else i + 1
        a = min(i, j)
        x, y = cells[a], cells[a + 1]
        cells[a:a + 2] = [[x[0], y[1], x[2] + y[2], x[3] + y[3]]]
    return cells

for case in range(1500):
    model = case % 4
    k = rng.randint(3, 12)
    first = rng.choice([0, 0, 0, 1]) if model in (1, 2) else 0
    N = rng.randint(first + k - 1, first + k + 8)
    obs = [rng.randint(0, 30) for _ in range(k)]
    if sum(obs) == 0: obs[0] = 5
    est = rng.random() < 0.5
    do_pool = rng.random() < 0.7
    param = rng.uniform(0.05, 0.95) if model == 1 else rng.uniform(0.2, 8)
    ratio = [rng.randint(1, 9) for _ in range(k)]
    got = ask('gm', model, k, first, N, param, est, do_pool, obs, ratio if model == 3 else [])
    cells, p = model_cells(model, obs, first, N, param, est, ratio)
    if do_pool: cells = pool(cells)
    df = len(cells) - 1 - (1 if model in (1, 2) and est else 0)
    if model in (1, 2) and not (p > 0 and (model == 2 or p < 1)):
        check('gm domain', got, 'Out of Domain'); continue
    if df < 1:
        check('gm df', got, 'Not Enough Elements'); continue
    if any(c[3] <= 0 for c in cells): continue
    chi = sum((c[2] - c[3]) ** 2 / c[3] for c in cells)
    want = [len(cells), p, df, chi, stats.chi2.sf(chi, df)]
    for c in cells: want += [c[0], c[1], c[2], c[3], (c[2] - c[3]) ** 2 / c[3]]
    check('gm', got, want, 1e-7, 1e-9)

# the numbers the real OS shows (emulator captures), to 9 significant digits
L1, L2 = [1, 2, 3, 4, 5, 6, 7, 8], [2, 4, 5, 4, 5, 7, 8, 9]
S1 = [4.5, np.std(L1, ddof=1), 8, 1]
S2 = [5.5, np.std(L2, ddof=1), 8, 1]
V1 = [4.5, 2.44948974278318, 20, 1]
V2 = [5.5, 2.32992949004289, 25, 1]
real = [
    ('2-Z list', ask('z2', S1 + S2, 0)[:2], [-2, 0.04550026]),
    ('1-prop Z', ask('p1', 0.5, 15, 20, 0)[:2], [2.236067977, 0.02534731]),
    ('2-prop Z', ask('p2', 15, 20, 8, 25, 0)[:2], [2.86737475, 4.13892598e-3]),
    ('1-Z var', ask('z1', 0, 1, 4.5, 20, 0)[:2], [20.1246118, 4.4928e-90]),
    ('2-t welch var', ask('t2', V1 + V2, 0, 0)[:3], [-1.390576, 0.17206058, 39.907187]),
    ('2-t welch list', ask('t2', S1 + S2, 0, 0)[:3], [-0.83666, 0.41687122, 13.9650873]),
    ('2-t pooled', ask('t2', S1 + S2, 1, 0)[:4], [-0.8366600265, 0.41683667, 14, 2.39045722]),
    ('linreg', ask('lr', 8, 0, L1, L2, [1] * 8),
     [7.54983444, 2.8018e-4, 6, 1.42857143, 0.9047619, 0.77664316, 0.95118973, 0.9047619]),
    ('GOF', ask('gof', 8, 6, L1, L2)[:2], [2.678968254, 0.84792516]),
    ('2-F', ask('f2', S1 + S2, 0)[:2], [1.105263158, 0.8983528]),
    ('ANOVA 1', ask('an', 8, 1, [1, 1, 1, 1, 2, 2, 2, 2], L2),
     [2, 1, 24.5, 24.5, 10.88888889, 0.01641131958, 6, 13.5, 2.25, 0, 0]),
    ('2-Z int', ask('iz2', 0.95, S1 + S2)[:2], [-1.979982, -0.020018]),
    ('1-prop int', ask('ip1', 0.95, 15, 20)[:2], [0.5602273, 0.93977269]),
    ('2-t int pooled', ask('it2', 0.95, S1 + S2, 1)[:3], [-3.5635104, 1.56351041, 14]),
    ('1-t int', ask('it1', 0.95, 4.5, S1[1], 8)[:2], [2.45217533, 6.54782467]),
    ('1-Z int', ask('iz1', 0.95, 1, 4.5, 8)[:2], [3.80704809, 5.19295191]),
]
for name, got, want in real:
    # (the OS cuts a result to 10 characters, so up to 4e-7 is hidden)
    check(name, got, want, 6e-5 if 'e-' in str(want) else 5e-7, 1e-8)

# errors
for name, got, want in [
    ('x>n', ask('ip1', 0.95, 20, 8), 'Out of Domain'),
    ('sigma 0', ask('z1', 0, 0, 1, 5, 0), 'Out of Domain'),
    ('n 2.5', ask('z1', 0, 1, 1, 2.5, 0), 'Out of Domain'),
    ('C 1.5', ask('iz1', 1.5, 1, 1, 5), 'Out of Domain'),
    ('p0 1', ask('p1', 1, 2, 5, 0), 'Out of Domain'),
    ('sx 0', ask('t1', 0, 1, 0, 5, 0), 'Out of Domain'),
    ('anova 1 each', ask('an', 4, 1, [1, 2, 3, 4], [1, 5, 2, 8]), 'Math ERROR')]:
    check(name, got, want)

print('stat2math: %d of %d' % (good, good + bad))
sys.exit(1 if bad else 0)
