#!/usr/bin/env python3
"""Num Ineq's answers against SymPy (needs it: ~/dev/cg100/venv/bin/python
tests/numineqvals_test.py [seed] ; build the simulator first: sim/build.sh).

The app's solver is run through the simulator (SIM_NUMINEQ, see numineq.c) and
its text, "X<X1, X2<X" and so on, is read back as a set. Checked for each
case against the exact real roots and the exact sign between them:
  - the same points belong: every root, and every gap between roots;
  - every X listed is a root where membership changes (the OS names no other),
    they are listed ascending, and their values agree to 1e-8;
  - "No Solution" / "All Real Values of X" exactly when the set is empty / all."""
import os, random, re, subprocess, sys
import sympy as sp

os.chdir(os.path.dirname(os.path.abspath(__file__)))
x = sp.symbols('x')
rnd = random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
OPS = ['>', '<', '>=', '<=']


def ascii_of(c):
    """a coefficient as a line the evaluator takes, without spaces"""
    c = sp.nsimplify(c) if c.is_Float else c
    return str(c).replace(' ', '')


def from_roots(factors, lead):
    """factors: (polynomial in x, [(root, multiplicity)]); -> coefficients, roots"""
    p, roots = sp.Integer(1) * lead, {}
    for f, rs in factors:
        p *= f
        for r, m in rs:
            roots[r] = roots.get(r, 0) + m
    cs = [sp.radsimp(sp.expand(c)) for c in sp.Poly(sp.expand(p), x).all_coeffs()]
    return cs, sorted(roots.items(), key=lambda rm: sp.N(rm[0], 40))


def linear(r):
    return (x - r, [(r, 1)])


def quadratic(s, t):
    """x^2 - s x + t with its real roots"""
    d = s * s - 4 * t
    if d < 0:
        rs = []
    elif d == 0:
        rs = [(s / 2, 2)]
    else:
        rs = [((s - sp.sqrt(d)) / 2, 1), ((s + sp.sqrt(d)) / 2, 1)]
    return (x * x - s * x + t, rs)


def rat():
    return sp.Rational(rnd.randint(-12, 12), rnd.choice([1, 1, 1, 2, 3, 4, 5, 8]))


def built():
    deg = rnd.choice([2, 3, 4])
    factors, have = [], 0
    pool = [rat() for _ in range(2)]            # a small pool: repeats happen
    while have < deg:
        if deg - have >= 2 and rnd.random() < 0.3:
            f = quadratic(sp.Integer(rnd.randint(-6, 6)), sp.Integer(rnd.randint(-9, 9)))
            if deg - have >= 4 and rnd.random() < 0.3:
                factors.append(f)               # the same surd pair twice
                have += 2
            factors.append(f)
            have += 2
        else:
            factors.append(linear(rnd.choice(pool) if rnd.random() < 0.6 else rat()))
            have += 1
    lead = rnd.choice([1, 1, 1, -1, 2, -2, 3, -3, sp.Rational(1, 2), sp.Rational(-2, 3), 12])
    return from_roots(factors, lead)


def from_coeffs(cs):
    p = sp.Poly(sum(c * x ** (len(cs) - 1 - i) for i, c in enumerate(cs)), x)
    roots = {}
    for r in p.real_roots():
        roots[r] = roots.get(r, 0) + 1
    return cs, sorted(roots.items(), key=lambda rm: sp.N(rm[0], 40))


def random_ints():
    deg = rnd.choice([2, 3, 4])
    cs = [sp.Integer(rnd.choice([-3, -2, -1, 1, 2, 3, 5]))]
    cs += [sp.Integer(rnd.randint(-30, 30)) if rnd.random() < 0.8 else sp.Integer(0) for _ in range(deg)]
    return from_coeffs(cs)


def random_decimals():
    deg = rnd.choice([2, 3, 4])
    cs = [sp.Rational(rnd.randint(1, 99), 10) * rnd.choice([1, -1])]
    cs += [sp.Rational(rnd.randint(-999, 999), rnd.choice([10, 100])) for _ in range(deg)]
    return from_coeffs(cs)


def hard():
    """repeated roots with irrational coefficients, near and far roots"""
    s2, s3 = sp.sqrt(2), sp.sqrt(3)
    out = []
    for a, b in ((s2, 1), (-s3, 2), (s2, -s2), (s3, s3), (sp.sqrt(5), 0)):
        out.append(from_roots([linear(a), linear(sp.Integer(0) + b)], 1))
        out.append(from_roots([linear(a), linear(a)], -1))
        out.append(from_roots([linear(a), linear(a), linear(sp.Integer(0) + b)], 1))
        out.append(from_roots([linear(a), linear(a), linear(b), linear(b)], 1))
    r = sp.Rational
    for roots in ([1, r(1001, 1000)], [-250, 100, 1000], [r(1, 1000), r(2, 1000), 5], [0, 0, 0, 0],
                  [2, 2, 2], [2, 2, 2, 2], [7, 7, 7, -1], [r(1, 7), r(1, 7), r(1, 7), r(1, 7)],
                  [100000, -100000], [1, 2, 3, 4], [-4, -3, -2, -1], [r(1, 3), r(1, 3), r(5, 6), r(5, 6)],
                  [99, 99, 101, 101], [123456, 123457]):
        out.append(from_roots([linear(r(v)) for v in roots], rnd.choice([1, -1])))
    out.append(from_roots([quadratic(sp.Integer(0), sp.Integer(1)), quadratic(sp.Integer(0), sp.Integer(4))], 1))
    out.append(from_roots([quadratic(sp.Integer(2), sp.Integer(5))] * 2, -3))
    return out


cases = hard()
cases += [built() for _ in range(900)]
cases += [random_ints() for _ in range(600)]
cases += [random_decimals() for _ in range(150)]

lines, meta = [], []
for cs, roots in cases:
    for rel in range(4):
        lines.append('%d %s' % (rel, ' '.join(ascii_of(c) for c in cs)))
        meta.append((cs, roots, rel))
run = subprocess.run(['sim/sim' if os.path.exists('sim/sim') else '../sim/build/sim'],
                     input='\n'.join(lines) + '\n', capture_output=True, text=True, timeout=600,
                     env=dict(os.environ, SIM_APP='numineq', SIM_NUMINEQ='1'))
answers = run.stdout.splitlines()
if len(answers) != len(lines):
    sys.exit('sim gave %d answers for %d cases %s' % (len(answers), len(lines), run.stderr[-500:]))

TERM = [(re.compile(r'X(<=|<)X(\d)$'), lambda t, a, op: t < a or (op == '<=' and t == a)),
        (re.compile(r'X(\d)(<=|<)X$'), None),
        (re.compile(r'X(\d)(<=|<)X(<=|<)X(\d)$'), None),
        (re.compile(r'X(=|!=)X(\d)$'), None)]


def holds(term, t, pos, named):
    """does position t satisfy the term? pos[k]: the position of Xk"""
    def below(a, op, b):
        return a < b or (op == '<=' and a == b)
    m = re.match(r'X(<=|<)X(\d)$', term)
    if m:
        named.add(int(m[2]))
        return below(t, m[1], pos[int(m[2])])
    m = re.match(r'X(\d)(<=|<)X$', term)
    if m:
        named.add(int(m[1]))
        return below(pos[int(m[1])], m[2], t)
    m = re.match(r'X(\d)(<=|<)X(<=|<)X(\d)$', term)
    if m:
        named.update((int(m[1]), int(m[4])))
        return below(pos[int(m[1])], m[2], t) and below(t, m[3], pos[int(m[4])])
    m = re.match(r'X(=|!=)X(\d)$', term)
    if m:
        named.add(int(m[2]))
        return (t == pos[int(m[2])]) == (m[1] == '=')
    raise ValueError('unread term %r' % term)


def check(cs, roots, rel, answer):
    """None if right, else what is wrong"""
    poly = sum(c * x ** (len(cs) - 1 - i) for i, c in enumerate(cs))
    vals = [sp.N(r, 40) for r, _ in roots]
    # positions: 2i the gap below root i, 2i + 1 root i itself
    want = []
    for i in range(len(vals) + 1):
        if not vals:
            t = sp.Integer(0)
        elif i == 0:
            t = vals[0] - 1
        elif i == len(vals):
            t = vals[-1] + 1
        else:
            t = (vals[i - 1] + vals[i]) / 2
        v = sp.N(poly.subs(x, t), 60)
        want.append(bool(v > 0) if rel in (0, 2) else bool(v < 0))
        if i < len(vals):
            want.append(rel >= 2)
    parts = answer.split('|')
    kind = parts[0]
    if kind == 'none':
        return None if not any(want) else 'said No Solution'
    if kind == 'all':
        return None if all(want) else 'said All Real'
    if kind != 'list':
        return 'said ' + answer
    if not any(want) or all(want):
        return 'listed a trivial set'
    xs = [float(v) for v in parts[2].split()]
    if xs != sorted(xs) or len(set(xs)) != len(xs):
        return 'X not ascending'
    pos = {}
    for k, v in enumerate(xs, 1):
        i = min(range(len(vals)), key=lambda i: abs(float(vals[i]) - v))
        if abs(float(vals[i]) - v) > 1e-8 * max(1, abs(v)):
            return 'X%d = %r is no root (nearest %r)' % (k, v, float(vals[i]))
        pos[k] = 2 * i + 1
    boundary = {t for t in range(1, len(want), 2) if not (want[t - 1] == want[t] == want[t + 1])}
    if set(pos.values()) != boundary:
        return 'listed roots %s, boundaries %s' % (sorted(pos.values()), sorted(boundary))
    named = set()
    for t in range(len(want)):
        got = False
        for piece in parts[1].split(', '):
            terms = [holds(term, t, pos, named) for term in piece.split(' and ')]
            got = got or all(terms)
        if got != want[t]:
            return 'position %d of %s: want %s' % (t, [str(r) for r, _ in roots], want[t])
    if named != set(pos):
        return 'names %s, lists %s' % (sorted(named), sorted(pos))
    return None


bad = 0
for line, (cs, roots, rel), answer in zip(lines, meta, answers):
    why = check(cs, roots, rel, answer)
    if why:
        bad += 1
        if bad <= 25:
            print('%s %s -> %s : %s' % (OPS[rel], line[2:], answer, why))
print('passed %d of %d' % (len(lines) - bad, len(lines)))
sys.exit(1 if bad else 0)
