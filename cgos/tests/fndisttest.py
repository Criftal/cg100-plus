#!/usr/bin/env python3
"""Distribution commands (fn_dist.c), values and rules, through sim/sim --eval.
  - Casio's manual examples (as printed, 10 digits)
  - answers, errors and warnings seen on the real OS 02.20 (emu.sh)
  - SciPy to 10 significant digits: reference values in fndist_ref.txt
    (no SciPy needed to run). With SciPy installed they are recomputed and
    compared too;  fndisttest.py --regen  rewrites the file.
Prints "passed X of Y"; -v lists the failures."""
import io, json, math, os, random, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))

TOL = 5e-10          # 10 significant digits

# manual, Catalog > Distribution: (line, the result as the manual prints it)
MANUAL = [
    ('NormPD(1)', '0.2419707245'), ('NormPD(0.5)', '0.3520653268'), ('NormCD(~1,1)', '0.6826894921'),
    ('NormCD(~2,2)', '0.9544997361'), ('InvNormCD("L",0.7,35,2)', '36.04880103'), ('InvNormCD(0.5,35,2)', '35'),
    ('tPD(1,1)', '0.1591549431'), ('tPD(0,1)', '0.3183098862'), ('tCD(0,1,1)', '0.25'), ('tCD(0,2,1)', '0.3524163823'),
    ('InvTCD(0.25,1)', '1'), ('InvTCD(0.75,1)', '~1'), ('ChiPD(1,1)', '0.2419707245'), ('ChiCD(0,1,1)', '0.6826894921'),
    ('ChiCD(0,2,1)', '0.8427007929'), ('InvChiCD(0.319,1)', '0.9930420738'), ('InvChiCD(0.64,1)', '0.2187421667'),
    ('FPD(1,1,2)', '0.1924500897'), ('FPD(2,1,2)', '0.08838834765'), ('FCD(0,1,1,2)', '0.5773502692'),
    ('FCD(0,2,1,2)', '0.7071067812'), ('InvFCD(0.43,1,2)', '0.9625240705'), ('InvFCD(0.86,1,2)', '0.03998368013'),
    ('BinomialPD(3,5,0.5)', '0.3125'), ('BinomialPD(5,5,0.5)', '0.03125'), ('BinomialCD(5,10,0.5)', '0.623046875'),
    ('BinomialCD(5,8,10,0.5)', '0.6123046875'), ('InvBinomialCD(0.6,10,0.5)', '5'), ('InvBinomialCD(0.3,10,0.5)', '4'),
    ('PoissonPD(1,1.2)', '0.3614330543'), ('PoissonPD(2,1.2)', '0.2168598326'), ('PoissonCD(1,2,1.2)', '0.5782928869'),
    ('PoissonCD(1,3,1.2)', '0.6650368199'), ('InvPoissonCD(0.58,1.2)', '1'), ('InvPoissonCD(0.75,1.2)', '2'),
    ('GeoPD(2,0.8)', '0.16'), ('GeoPD(3,0.8)', '0.032'), ('GeoCD(1,2,0.8)', '0.96'), ('GeoCD(1,3,0.8)', '0.992'),
    ('InvGeoCD(0.96,0.8)', '2'), ('InvGeoCD(0.992,0.8)', '3'), ('HypergeoPD(1,5,10,20)', '0.1354489164'),
    ('HypergeoPD(2,5,10,20)', '0.3482972136'), ('HypergeoCD(1,2,5,10,20)', '0.48374613'),
    ('HypergeoCD(1,3,5,10,20)', '0.8320433437'), ('InvHypergeoCD(0.48,5,10,20)', '2'),
    ('InvHypergeoCD(0.83,5,10,20)', '3'),
]

# rules: (lines..., what the last line answers). A number, or 'ERR1'/'ERR2'/'ERR3'
RULES = [
    # tails of InvNormCD: -1/0/1 are L/C/R; Centre answers Lower
    (['InvNormCD(0.7,35,2)'], 36.048801025416076), (['InvNormCD(~1,0.7,35,2)'], 36.048801025416076),
    (['InvNormCD("R",0.3,35,2)'], 36.048801025416076), (['InvNormCD(1,0.3,35,2)'], 36.048801025416076),
    (['InvNormCD("C",0.95)'], -1.959963984540054), (['InvNormCD(0,0.95,0,1)'], -1.959963984540054),
    (['InvNormCD(0,0.95)'], -9.99e99),
    (['InvNormCD("L",0.975)'], 1.959963984540054), (['InvNormCD("R",0.025)'], 1.959963984540054),
    (['InvNormCD(0.5)'], 0), (['InvNormCD(~1,0.5,0,1)'], 0),
    # lower omitted
    (['BinomialCD(5,10,0.5)'], 0.623046875), (['PoissonCD(2,1.2)'], 0.8794870987501548),
    (['GeoCD(2,0.8)'], 0.96), (['HypergeoCD(2,5,10,20)'], 0.5),
    # result variables
    (['NormCD(30,40,35,2)', '@zLow()'], -2.5), (['NormCD(30,40,35,2)', '@zUp()'], 2.5),
    (['NormCD(30,40,35,2)', '@p()'], 0.9875806693484477),
    (['tCD(~1,2,5)', '@tLow()'], -1), (['tCD(~1,2,5)', '@tUp()'], 2),
    (['BinomialPD(3,5,0.5)', '@p()'], 0.3125), (['InvTCD(0.25,1)', '@xInv()'], 1),
    (['InvNormCD("C",0.95)', '@x1InvN()'], -1.959963984540054),
    (['InvNormCD("C",0.95)', '@x2InvN()'], 1.959963984540054),
    (['InvBinomialCD(0.7,10,0.5)', '@xInv()'], 6), (['InvBinomialCD(0.7,10,0.5)', '@*xInv()'], 5),
    (['InvBinomialCD(0.6,10,0.5)', '@*xInv()'], 5), (['NormPD(0)', '2*@p()'], 0.7978845608028654),
    (['BinomialPD(3,5,0.5)', 'Ans*16'], 5), (['3NormPD(0)'], 1.1968268412042982),
    (['InvBinomialCD(0.5,10,0.5)/2'], 2.5), (['NormCD(~10^(99),0)'], 0.5), (['NormCD(0,10^(99))'], 0.5),
    # standard normal P Q R
    (['stdP(1)'], 0.8413447460685429), (['stdQ(1)'], 0.3413447460685429), (['stdR(1)'], 0.15865525393145707),
    (['stdP(~1)'], 0.15865525393145707), (['stdQ(~1)'], 0.3413447460685429), (['t(180)'], 'ERR2'),
    # a typed P, Q or R before a bracket is still the variable
    (['@P=3', 'P(2)'], 6),
    # number of values: Normal's mu and sigma can be left off one at a time
    (['NormCD(1)'], 'ERR1'), (['tPD(1)'], 'ERR1'), (['HypergeoCD(2,5,10)'], 'ERR1'),
    (['NormPD(1,0)'], 0.24197072451914337), (['NormCD(0,1,0)'], 0.3413447460685429),
    (['InvNormCD(0.5,2)'], 2), (['InvNormCD("L",0.5,3)'], 3),
    # Binomial with only n and P is a list (LST1: every x from 0 to n, in List Ans); P outside 0..1 is still checked
    (['BinomialPD(5,0.5)', 'ListAns[1]'], 0.03125), (['BinomialCD(5,10)'], 'ERR2'),
    # Real OS: no Distribution app limits in Calculate
    (['BinomialPD(3,100000,0.5)'], 0), (['PoissonPD(1,1000)'], 0), (['GeoPD(1,0)'], 0),
    (['GeoCD(3,0)'], 0), (['HypergeoPD(1,201,300,400)'], 0),
    (['BinomialPD(0,5,0.000001)'], 0.999995), (['GeoPD(1,0.000005)'], 0.000005),
    (['NormPD(1,0,10^(10))'], 3.989422804014327e-11),
    # Real OS: outside the support is 0
    (['BinomialPD(6,5,0.5)'], 0), (['BinomialPD(~1,5,0.5)'], 0), (['GeoPD(0,0.5)'], 0),
    # Real OS: p of 0 or 1 in an inverse
    (['InvNormCD(0)'], -9.99e99), (['InvNormCD(1)'], 9.99e99), (['InvTCD(0,3)'], 9.99e99),
    (['InvChiCD(1,2)'], 0), (['InvNormCD(1,0.3)'], 9.99e99), (['InvBinomialCD(0,10,0.5)'], 0),
    (['InvBinomialCD(1,10,0.5)'], 10), (['InvBinomialCD(1,10,0.5)', '@*xInv()'], 7),
    (['InvPoissonCD(1,2)'], 9.99e99), (['InvPoissonCD(1,2)', '@*xInv()'], 4),
    (['InvBinomialCD(0.376953126,10,0.5)', '@*xInv()'], 4),
    # the result variables as the Catalog types them
    (['tPD(0,1)', '(@p())'], 0.3183098861837907), (['InvTCD(0.25,1)', '2(@xInv())'], 2),
    (['2stdP(0)'], 1), (['3t(1)'], 'ERR2'),
    # Out of Domain, Input value must be integer, Wrong argument size relationship: all Math errors here
    (['NormCD(0,1,0,0)'], 'ERR2'), (['NormCD(0,1,0,~1)'], 'ERR2'), (['BinomialPD(3,5,2)'], 'ERR2'),
    (['InvNormCD(2)'], 'ERR2'), (['InvNormCD(~0.1)'], 'ERR2'), (['InvNormCD(2,0.5,0,1)'], 'ERR2'),
    (['BinomialPD(2.5,5,0.5)'], 'ERR2'), (['BinomialPD(3,5.5,0.5)'], 'ERR2'), (['PoissonPD(1.5,2)'], 'ERR2'),
    (['GeoPD(1.5,0.5)'], 'ERR2'), (['BinomialCD(2.5,10,0.5)'], 'ERR2'), (['PoissonPD(1,0)'], 'ERR2'),
    (['PoissonPD(1,~1)'], 'ERR2'), (['GeoPD(1,2)'], 'ERR2'), (['HypergeoPD(1,25,10,20)'], 'ERR2'),
    (['HypergeoPD(1,5,30,20)'], 'ERR2'), (['NormCD(1,0)'], 'ERR2'), (['tCD(2,1,5)'], 'ERR2'),
    (['BinomialCD(5,3,10,0.5)'], 'ERR2'), (['tPD(1,0)'], 'ERR2'), (['InvBinomialCD(1.5,10,0.5)'], 'ERR2'),
    (['ChiCD(0,1,~1)'], 'ERR2'), (['FPD(1,0,2)'], 'ERR2'), (['InvTCD(1.5,3)'], 'ERR2'),
    (['NormPD(sqrt(~1))'], 'ERR3'),
]


def evaluate(lines):
    """One sim run over all the lines; returns one answer per non-@mode line"""
    out = subprocess.run(['sim/sim', '--eval'], input=('\n'.join(lines) + '\n').encode(),
                         capture_output=True, check=True).stdout.decode('latin-1').splitlines()
    res = []
    for line in out:
        p = line.split()
        if p[0] == 'ERR':
            res.append(('ERR' + p[1], None, None))
        else:
            text, val, im = line[3:].split(' | ')
            res.append(('OK', text, float(val)))
    return res


def close(got, want, scale=0.0):
    return abs(got - want) <= TOL * max(abs(want), scale) + 1e-300


# --- SciPy cases -------------------------------------------------------------

def num(v):
    """v as the evaluator's ASCII (it has no E notation here)"""
    s = repr(float(v))
    if 'e' in s:
        s = ('%.25f' % v).rstrip('0')
    if s.endswith('.0'):
        s = s[:-2]
    return s.replace('-', '~')


def make_cases(seed=100, per=60):
    """(line, kind, args) with random arguments over each command's range"""
    r = random.Random(seed)
    sig = lambda v, n=6: float('%.*g' % (n, v))
    logu = lambda a, b: sig(math.exp(r.uniform(math.log(a), math.log(b))))
    prob = lambda: r.choice([sig(r.uniform(0.001, 0.999), 4), sig(r.uniform(0.001, 0.999), 4),
                             logu(1e-12, 1e-2), sig(1 - logu(1e-6, 1e-2), 7)])
    cases = []

    def add(cmd, *a):
        cases.append((cmd + '(' + ','.join(a if isinstance(a, tuple) else []) + ')', cmd, a))

    for _ in range(per):
        mu, sd = sig(r.uniform(-100, 100)), logu(0.01, 100)
        x = sig(mu + sd * r.uniform(-6, 6), 8)
        lo, hi = sorted([x, sig(mu + sd * r.uniform(-6, 6), 8)])
        add('NormPD', num(x), num(mu), num(sd))
        add('NormCD', num(lo), num(hi), num(mu), num(sd))
        p = prob()
        add('InvNormCD', num(r.choice([-1, 0, 1])), num(p), num(mu), num(sd))
        add('stdP', num(sig(r.uniform(-8, 8))))
        add('stdQ', num(sig(r.uniform(-8, 8))))
        add('stdR', num(sig(r.uniform(-8, 8))))

        df = r.choice([r.randint(1, 30), logu(0.3, 5000), r.randint(1, 200)])
        x = sig(r.uniform(-8, 8))
        lo, hi = sorted([x, sig(r.uniform(-8, 8))])
        add('tPD', num(x), num(df))
        add('tCD', num(lo), num(hi), num(df))
        add('InvTCD', num(prob()), num(df))

        df = r.choice([r.randint(1, 30), r.randint(1, 500), logu(0.5, 3000)])
        x, y = sig(df * logu(0.05, 3)), sig(df * logu(0.05, 3))
        add('ChiPD', num(x), num(df))
        add('ChiCD', num(min(x, y)), num(max(x, y)), num(df))
        add('InvChiCD', num(prob()), num(df))

        d1, d2 = r.choice([r.randint(1, 20), r.randint(1, 500)]), r.choice([r.randint(1, 20), r.randint(1, 500)])
        x, y = logu(0.05, 20), logu(0.05, 20)
        add('FPD', num(x), num(d1), num(d2))
        add('FCD', num(min(x, y)), num(max(x, y)), num(d1), num(d2))
        add('InvFCD', num(prob()), num(d1), num(d2))

        n = r.choice([r.randint(1, 50), r.randint(1, 1000), r.randint(1000, 99999)])
        pp = r.choice([sig(r.uniform(0.01, 0.99), 3), 0.5, logu(0.0001, 0.05)])
        near = lambda m, s, a, b: max(a, min(b, int(round(m + s * r.uniform(-4, 4)))))
        m, s = n * pp, math.sqrt(n * pp * (1 - pp)) + 1
        k, j = near(m, s, 0, n), near(m, s, 0, n)
        add('BinomialPD', num(k), num(n), num(pp))
        add('BinomialCD', num(min(k, j)), num(max(k, j)), num(n), num(pp))
        add('InvBinomialCD', num(sig(r.uniform(0.001, 0.999), 4)), num(n), num(pp))

        lam = r.choice([logu(0.01, 20), logu(1, 999)])
        k, j = near(lam, math.sqrt(lam) + 1, 0, 10**6), near(lam, math.sqrt(lam) + 1, 0, 10**6)
        add('PoissonPD', num(k), num(lam))
        add('PoissonCD', num(min(k, j)), num(max(k, j)), num(lam))
        add('InvPoissonCD', num(sig(r.uniform(0.001, 0.999), 4)), num(lam))

        pp = r.choice([sig(r.uniform(0.01, 0.99), 3), logu(0.0001, 0.05)])
        k, j = r.randint(1, int(3 / pp) + 3), r.randint(1, int(3 / pp) + 3)
        add('GeoPD', num(k), num(pp))
        add('GeoCD', num(min(k, j)), num(max(k, j)), num(pp))
        add('InvGeoCD', num(sig(r.uniform(0.001, 0.999), 4)), num(pp))

        N = r.choice([r.randint(5, 60), r.randint(200, 99999)])
        nn, M = r.randint(1, min(N, 200)), r.randint(1, N)
        lo_s, hi_s = max(0, nn + M - N), min(nn, M)
        m, s = nn * M / N, math.sqrt(nn * M / N) + 1
        k, j = near(m, s, lo_s, hi_s), near(m, s, lo_s, hi_s)
        add('HypergeoPD', num(k), num(nn), num(M), num(N))
        add('HypergeoCD', num(min(k, j)), num(max(k, j)), num(nn), num(M), num(N))
        add('InvHypergeoCD', num(sig(r.uniform(0.001, 0.999), 4)), num(nn), num(M), num(N))
    return cases


def scipy_value(cmd, a):
    """(value, scale): scale is the size a difference was taken from, for
    answers near zero (a quantile in the middle of Normal or t)"""
    from scipy import stats as S
    v = [float(s.replace('~', '-')) for s in a]

    def between(d, lo, hi, discrete=False):
        if discrete:
            lo -= 1
        l1, l2 = d.cdf(lo), d.cdf(hi)
        return float(d.sf(lo) - d.sf(hi)) if l1 > 0.5 else float(l2 - l1)

    if cmd == 'stdP': return float(S.norm.cdf(v[0])), 0
    if cmd == 'stdR': return float(S.norm.sf(v[0])), 0
    if cmd == 'stdQ':
        from scipy.special import erf
        return abs(float(erf(v[0] / math.sqrt(2)) / 2)), 0
    if cmd == 'NormPD': return float(S.norm.pdf(v[0], v[1], v[2])), 0
    if cmd == 'NormCD': return between(S.norm(v[2], v[3]), v[0], v[1]), 0
    if cmd == 'InvNormCD':
        tail, p, mu, sd = v
        d = S.norm(mu, sd)
        if tail < 0: return float(d.ppf(p)), sd
        if tail > 0: return float(d.isf(p)), sd
        return float(d.ppf((1 - p) / 2)), sd
    if cmd == 'tPD': return float(S.t.pdf(v[0], v[1])), 0
    if cmd == 'tCD': return between(S.t(v[2]), v[0], v[1]), 0
    if cmd == 'InvTCD': return float(S.t.isf(v[0], v[1])), 0.01
    if cmd == 'ChiPD': return float(S.chi2.pdf(v[0], v[1])), 0
    if cmd == 'ChiCD': return between(S.chi2(v[2]), v[0], v[1]), 0
    if cmd == 'InvChiCD': return float(S.chi2.isf(v[0], v[1])), 0
    if cmd == 'FPD': return float(S.f.pdf(v[0], v[1], v[2])), 0
    if cmd == 'FCD': return between(S.f(v[2], v[3]), v[0], v[1]), 0
    if cmd == 'InvFCD':
        # f.isf is only good to 5-7 digits for a tiny p (checked with mpmath):
        # Newton steps on f.sf, which is accurate, finish it
        x = float(S.f.isf(v[0], v[1], v[2]))
        for _ in range(4):
            x += float((S.f.sf(x, v[1], v[2]) - v[0]) / S.f.pdf(x, v[1], v[2]))
        return x, 0
    if cmd.startswith('Inv'):
        name, par = cmd[3:-2], v[1:]
    else:
        name, par = cmd[:-2], None
    if name == 'Binomial': make, np = (lambda q: S.binom(int(q[0]), q[1])), 2
    if name == 'Poisson': make, np = (lambda q: S.poisson(q[0])), 1
    if name == 'Geo': make, np = (lambda q: S.geom(q[0])), 1
    if name == 'Hypergeo': make, np = (lambda q: S.hypergeom(int(q[2]), int(q[1]), int(q[0]))), 3
    d = make(v[-np:] if par is None else par)
    if cmd.startswith('Inv'): return float(d.ppf(v[0])), 0
    if cmd.endswith('PD'): return float(d.pmf(v[0])), 0
    return between(d, v[0], v[1], True), 0


def reference(regen):
    cases = [(line, cmd, a) for line, cmd, a in make_cases()]
    cases = [(cmd + '(' + ','.join(a) + ')', cmd, a) for _, cmd, a in cases]
    try:
        import scipy  # noqa: F401
        live = [(line,) + scipy_value(cmd, a) for line, cmd, a in cases]
    except ImportError:
        live = None
    if regen:
        if live is None:
            sys.exit('--regen needs SciPy')
        with open('fndist_ref.txt', 'w') as f:
            f.write('# line | SciPy value | scale   (fndisttest.py --regen)\n')
            for line, v, s in live:
                f.write('%s|%.17g|%g\n' % (line, v, s))
    ref = []
    for row in open('fndist_ref.txt'):
        if not row.startswith('#'):
            line, v, s = row.rstrip('\n').split('|')
            ref.append((line, float(v), float(s)))
    return ref, live


# every item of Catalog > Distribution (and NormPD from All, and Variable Data >
# Distribution), picked and typed with the keys: (the same line in ASCII, keys).
# The keys must not end in an error panel and the ASCII must evaluate
CATALOG = [
    ('NormPD(1)', 'CATALOG SQUARE 8 PGDOWN DOWN DOWN DOWN DOWN OK 1 EXE'),
    ('(@p())', 'CATALOG 9 2 1 EXE'),
    ('(@xInv())', 'CATALOG 9 2 2 EXE'),
    ('(@x1InvN())', 'CATALOG 9 2 3 EXE'),
    ('(@x2InvN())', 'CATALOG 9 2 4 EXE'),
    ('(@zLow())', 'CATALOG 9 2 5 EXE'),
    ('(@zUp())', 'CATALOG 9 2 6 EXE'),
    ('(@tLow())', 'CATALOG 9 2 7 EXE'),
    ('(@tUp())', 'CATALOG 9 2 8 EXE'),
    ('NormCD(0,1)', 'CATALOG FRAC OK 0 RIGHT 1 EXE'),
    ('InvNormCD(0.5)', 'CATALOG FRAC DOWN OK 0 DOT 5 EXE'),
    ('BinomialPD(3,5,0.5)', 'CATALOG FRAC DOWN DOWN OK 3 RIGHT 5 COMMA 0 DOT 5 EXE'),
    ('BinomialCD(3,5,0.5)', 'CATALOG FRAC DOWN DOWN DOWN OK 3 RIGHT 5 COMMA 0 DOT 5 EXE'),
    ('InvBinomialCD(0.5,10,0.5)', 'CATALOG FRAC DOWN DOWN DOWN DOWN OK 0 DOT 5 RIGHT 1 0 RIGHT 0 DOT 5 EXE'),
    ('PoissonPD(1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 2 EXE'),
    ('PoissonCD(1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 2 EXE'),
    ('InvPoissonCD(0.5,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 5 RIGHT 2 EXE'),
    ('tPD(1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 2 EXE'),
    ('tCD(0,1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 RIGHT 1 RIGHT 2 EXE'),
    ('InvTCD(0.25,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 2 5 RIGHT 2 EXE'),
    ('ChiPD(1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 2 EXE'),
    ('ChiCD(0,1,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 RIGHT 1 RIGHT 2 EXE'),
    ('InvChiCD(0.5,2)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 5 RIGHT 2 EXE'),
    ('GeoPD(2,0.5)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 2 RIGHT 0 DOT 5 EXE'),
    ('GeoCD(2,0.5)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 2 RIGHT 0 DOT 5 EXE'),
    ('InvGeoCD(0.6,0.5)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 6 RIGHT 0 DOT 5 EXE'),
    ('HypergeoPD(1,5,10,20)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 5 RIGHT 1 0 RIGHT 2 0 EXE'),
    ('HypergeoCD(1,5,10,20)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 5 RIGHT 1 0 RIGHT 2 0 EXE'),
    ('InvHypergeoCD(0.5,5,10,20)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 5 RIGHT 5 RIGHT 1 0 RIGHT 2 0 EXE'),
    ('FPD(1,2,3)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 1 RIGHT 2 RIGHT 3 EXE'),
    ('FCD(0,1,2,3)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 RIGHT 1 RIGHT 2 RIGHT 3 EXE'),
    ('InvFCD(0.5,2,3)', 'CATALOG FRAC DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK 0 DOT 5 RIGHT 2 RIGHT 3 EXE'),
]


def run_keys(keys, app='calc'):
    env = dict(os.environ, SIM_APP=app, SIM_VANILLA='1')
    env.pop('SIM_STORE', None)
    r = subprocess.run(['sim/sim'] + keys, capture_output=True, env=env, timeout=60)
    return r.stdout if r.returncode == 0 else b''


def catalog_typing():
    """(line, answered): no error panel (its red) after the item's own typing,
    and the line it left is one the evaluator accepts"""
    from PIL import Image
    out = []
    for line, keys in CATALOG:
        data = run_keys(keys.split())
        ok = bool(data)
        if ok:
            im = Image.open(io.BytesIO(data)).convert('RGB')
            ok = not any(p[0] > 200 and p[1] < 40 and p[2] < 40 for p in im.getdata())
        st = evaluate([line.replace('-', '~')])[-1][0]
        out.append((line, ok and st == 'OK'))
    return out


def screens(sheet_dir=None):
    """(name, pixels that differ) for each frame in fndist_frames/ (captured
    from the real OS 02.20 with emu.sh): the dialog's own box, or the lines of
    the history that both screens hold. Compared in RGB565."""
    import numpy as np
    from PIL import Image
    from conform import cursor_mask
    out = []
    for c in json.load(open('fndist_frames/index.json')):
        data = run_keys(c['keys'])
        if not data:
            out.append((c['name'], -1))
            continue
        got = Image.open(io.BytesIO(data)).convert('RGB').crop(c['box'])
        want = Image.open('fndist_frames/%s.png' % c['name']).convert('RGB').crop(c['box'])
        q = lambda im: np.asarray(im, int) >> [3, 2, 3]
        diff = (q(got) != q(want)).any(axis=2)
        if c['box'][1] == 24:                 # history: Casio's cursor blinks
            dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
            diff &= ~(cursor_mask(dark(want)) | cursor_mask(dark(got)))
        bad = int(diff.sum())
        if bad and sheet_dir:
            os.makedirs(sheet_dir, exist_ok=True)
            w, h = got.size
            s = Image.new('RGB', (w * 2 + 8, h), (255, 0, 255))
            s.paste(want, (0, 0))
            s.paste(got, (w + 8, 0))
            s.save('%s/%s.png' % (sheet_dir, c['name']))
        out.append((c['name'], bad))
    return out


def main():
    verbose = '-v' in sys.argv
    fails, passed, total = [], 0, 0

    def check(ok, what):
        nonlocal passed, total
        total += 1
        if ok:
            passed += 1
        else:
            fails.append(what)

    for (line, want), (st, text, val) in zip(MANUAL, evaluate([m[0] for m in MANUAL])):
        got = text.replace('−', '-').replace('-', '~') if st == 'OK' else st
        # the linear text of a result: the minus may be any of Casio's
        ok = st == 'OK' and close(val, float(want.replace('~', '-')))
        check(ok, 'manual %s: %s, want %s' % (line, got, want))

    for lines, want in RULES:
        feed = [('@%s' % l[1:]) if l.startswith('@P=') else l for l in lines]
        if lines[0].startswith('@P='):
            feed = [lines[0][3:] + '`>P'] + lines[1:]          # WA1: the store is "`>" in the ASCII form
        st, text, val = evaluate(feed)[-1]
        if isinstance(want, str):
            ok = st == want
        else:
            ok = st == 'OK' and close(val, want, 0 if want else 1e-3)
        check(ok, 'rule %s: %s %s, want %s' % (' ; '.join(lines), st, val, want))

    ref, live = reference('--regen' in sys.argv)
    got = evaluate([r[0] for r in ref])
    worst = {}
    for i, ((line, want, scale), (st, text, val)) in enumerate(zip(ref, got)):
        if live is not None:
            lv = live[i]
            if lv[0] != line or not close(lv[1], want, scale):
                check(False, 'reference out of date: ' + line)
                continue
        if math.isnan(want):
            check(False, 'bad reference: ' + line)
            continue
        # answers outside the calculator's range are 0 on it
        if abs(want) < 1e-99:
            want = 0.0
        ok = st == 'OK' and close(val, want, scale)
        if st == 'OK' and want:
            cmd = line.split('(')[0]
            e = abs(val - want) / max(abs(want), scale)
            worst[cmd] = max(worst.get(cmd, 0), e)
        check(ok, 'scipy %s: %s %r, want %r' % (line, st, val, want))

    for line, ok in catalog_typing():
        check(ok, 'catalog typing: ' + line)

    for name, bad in screens('out/fndist' if verbose else None):
        check(bad == 0, 'screen %s: %d pixels differ' % (name, bad))

    if verbose:
        for f in fails:
            print(f)
        for c in sorted(worst):
            print('%-15s worst relative error %.2g' % (c, worst[c]))
    elif fails:
        print('\n'.join(fails[:10]))
    print('passed %d of %d' % (passed, total))


main()
