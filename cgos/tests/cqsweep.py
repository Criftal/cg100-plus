#!/usr/bin/env python3
"""CQ1 sweep: typical A-level / Further Pure inputs through sim --cas, each answer compared with SymPy.
    ~/dev/cg100/venv/bin/python3 tests/cqsweep.py [cases file] [-v]
One command per line (calculator ASCII form; INF = the infinity glyph 7F 53). Prints WRONG / REFUSED / UNCHECKED lines and
a count. The comparison is by value (random points, roots found by sign changes), so it does not judge the form."""
import atexit, math, os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import sympy as sp
HERE = os.path.dirname(os.path.abspath(__file__))
SIM = HERE + '/../sim/build/sim'
exe = '/tmp/cqharness-%d' % os.getpid()   # one per process: cqtest and wa1test run in parallel (run.sh)
atexit.register(lambda: os.path.exists(exe) and os.remove(exe))
SRC = ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')
def build_harness():
    subprocess.check_call(['gcc', '-O1', '-g', '-I', HERE + '/../src', '-o', exe, HERE + '/castest.c'] + [HERE + '/../src/' + f for f in SRC] + ['-lm'])
x = sp.Symbol('x', real=True)
NS = dict(x=x, E=sp.E, pi=sp.pi, log=sp.log, Abs=sp.Abs, I=sp.I, oo=sp.oo, A=sp.Symbol('A'), B=sp.Symbol('B'), y=sp.Symbol('Y'), Y=sp.Symbol('Y'))

def run_sim(cmd, env=None):
    e = dict(os.environ, SIM_CASTEXT='1', SIM_WORK='1'); e.pop('SIM_VANILLA', None)
    if env: e.update(env)
    p = subprocess.run([SIM.encode(), b'--cas', cmd.replace('INF', '\x7f\x53').encode('latin-1')], capture_output=True, env=e)
    lines = p.stderr.decode('latin-1').split('\n')
    shown = lines[0] if lines else ''
    text = None; work = []
    for l in lines[1:]:
        if l.startswith('    = ') and text is None: text = l[6:]
        elif l.strip(): work.append(l.strip())
    return shown, text, work

def split_args(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '({[': d += 1
        if ch in ')}]': d -= 1
        if ch == ',' and d == 0: out.append(cur); cur = ''
        else: cur += ch
    out.append(cur)
    return out

def parse_all(exprs):
    inp = ''.join('parse %s\n' % e for e in exprs)
    out = subprocess.run([exe], input=inp, capture_output=True, text=True).stdout.split('\n')
    return [o[3:] if o.startswith('OK') else None for o in out[:len(exprs)]]

def S(t): return sp.sympify(t.replace('==', '-(') + ')' if False else t, locals=NS)
def rel_split(t):
    """'a==b' / 'a<b' at depth 0 -> (lhs, op, rhs)"""
    d = 0
    for i, ch in enumerate(t):
        if ch in '([': d += 1
        elif ch in ')]': d -= 1
        elif d == 0:
            for op in ('==', '<=', '>=', '!=', '<', '>'):
                if t.startswith(op, i): return t[:i], op, t[i + len(op):]
    return t, None, None

def fnum(e):
    return sp.lambdify(x, e, modules=['math', {'Abs': abs, 'log': lambda v: math.log(v), 'sec': lambda v: 1 / math.cos(v), 'csc': lambda v: 1 / math.sin(v), 'cot': lambda v: 1 / math.tan(v)}])
def val(f, v):
    try:
        r = f(v)
        if isinstance(r, complex): return r.real if abs(r.imag) < 1e-12 else float('nan')
        return float(r)
    except Exception: return float('nan')

def defined_at(f, w):
    """UX3: f has a value at w (w made exact: p/q or p/q pi) - a float scan finds 'roots' where a bottom is 0"""
    try:
        we = sp.nsimplify(w, [sp.pi], tolerance=1e-9, rational=False)
        if abs(float(we) - w) > 1e-7 * (1 + abs(w)): return True
        v = f.subs(x, we)                       # sin(2 pi) is 0 by itself: no simplify (slow)
        return not (v.has(sp.zoo) or v.has(sp.nan) or v.has(sp.oo) or v.has(-sp.oo))
    except Exception: return True

def really_zero(g, w):
    """UX3: g has a root near w (Newton from w settles there), not just a tiny value"""
    try:
        r = sp.nsolve(g, x, w, prec=30)
        return abs(complex(r) - w) < 1e-4 * (1 + abs(w))
    except Exception: return False

def roots_scan(e, lo, hi, n=40000):
    """real roots of e in [lo, hi] by sign changes and touching minima"""
    f = fnum(e); out = []
    def add(r):
        if not any(abs(r - o) < 1e-6 * (1 + abs(r)) for o in out): out.append(r)
    xs = [lo + (hi - lo) * i / n for i in range(n + 1)]
    vs = [val(f, t) for t in xs]
    scale = sum(min(abs(v), 100) for v in vs if v == v) / max(1, sum(1 for v in vs if v == v))
    for i in range(1, n + 1):
        a, b = vs[i - 1], vs[i]
        if b == 0 or (i == n and abs(b) < 1e-11): add(xs[i])
        if i == 1 and abs(a) < 1e-11: add(xs[0])
        if a == a and b == b and a * b < 0:
            l, r_, fl = xs[i - 1], xs[i], a
            for _ in range(80):
                m = (l + r_) / 2; fm = val(f, m)
                if fm != fm: break
                if (fl < 0) == (fm < 0): l, fl = m, fm
                else: r_ = m
            m = (l + r_) / 2
            if abs(val(f, m)) < 1e-6 * (1 + scale): add(m)
        if i >= 2:
            p, q, c = vs[i - 2], vs[i - 1], vs[i]
            if p == p and q == q and c == c and abs(q) <= abs(p) and abs(q) <= abs(c) and abs(q) < 1e-3 * (1 + scale) and (p < 0) == (q < 0) == (c < 0):
                l, r_ = xs[i - 2], xs[i]
                for _ in range(100):
                    m1, m2 = l + (r_ - l) * 0.381966, l + (r_ - l) * 0.618034
                    if abs(val(f, m1)) < abs(val(f, m2)): r_ = m2
                    else: l = m1
                m = (l + r_) / 2
                if abs(val(f, m)) < 1e-9 * (1 + scale): add(m)
    return sorted(out)

def same_at_points(a, b, rnd, lo=-4, hi=4, need=4):
    fa, fb = fnum(a), fnum(b); ok = 0
    for _ in range(60):
        v = rnd.uniform(lo, hi)
        p, q = val(fa, v), val(fb, v)
        if p != p or q != q or abs(p) > 1e9 or abs(q) > 1e9: continue
        if abs(p - q) > 1e-7 * (1 + abs(q)): return 'differs at x=%.4f: %.9g vs %.9g' % (v, p, q)
        ok += 1
    return None if ok >= need else 'unchecked'

def subs_letters(e, rnd_vals):
    return e.subs(rnd_vals)

def check(cmd, parsed, text, shown, deg=False):
    """None = right; 'unchecked'; else what is wrong"""
    name = cmd[:cmd.index('(')]
    args = split_args(cmd[cmd.index('(') + 1:cmd.rindex(')')])
    rnd = random.Random(7)
    letters = {NS['A']: sp.Rational(13, 10), NS['B']: sp.Rational(7, 10), NS['y']: sp.Rational(17, 10)}
    a0 = parsed[0]
    if a0 is None: return 'unchecked'
    k = math.pi / 180 if deg else 1
    if name in ('solve', 'trigsolve'):
        l, op, r_ = rel_split(a0)
        f = S(l) - S(r_) if op else S(l)
        if op in ('<', '>', '<=', '>=', '!='):
            trig = bool(f.atoms(sp.sin, sp.cos, sp.tan))
            if deg: f = f.subs(x, x * sp.pi / 180)
            if shown in ('All Real Numbers', 'No Solution'): pieces = []; allr = shown[0] == 'A'
            elif text is None: return 'unchecked'
            else: pieces = split_args(text[1:-1]); allr = False
            ff = fnum(f)
            ops = {'<': lambda v: v < 0, '>': lambda v: v > 0, '<=': lambda v: v <= 0, '>=': lambda v: v >= 0, '!=': lambda v: v != 0}[op]
            ns = dict(math.__dict__, Abs=abs, E=math.e, log=math.log)
            lo, hi = (0, 2 * math.pi / k) if trig else (-20, 20)
            for i in range(4001):
                v = lo + (hi - lo) * i / 4000 + (0 if trig else 0.000123)
                fv = val(ff, v)
                want = fv == fv and ops(fv)
                ns['x'] = v
                got = allr or any(eval(p.replace('==', '=='), ns) for p in pieces)
                if abs(fv) < 1e-7 or abs(fv) > 1e6: continue
                if got != want: return 'at x=%.5f the inequality is %s, the answer says %s' % (v, want, got)
            return None
        if shown in ('No Solution', 'No Real Roots'): ours = []
        elif text is None: return 'unchecked'
        else:
            ours = []
            for t in split_args(text[1:-1]):
                if not t: continue
                v = complex(sp.N(S(t)))
                if abs(v.imag) > 1e-12: return 'complex root shown in Real mode'
                ours.append(v.real)
        trig = bool(f.atoms(sp.sin, sp.cos, sp.tan))
        lo, hi = -60.0, 60.0
        if name == 'trigsolve' or trig:
            lo, hi = 0.0, 2 * math.pi
            if name == 'trigsolve' and len(args) >= 4:
                lo, hi = float(sp.N(S(parsed[2]))), float(sp.N(S(parsed[3])))
        if deg: f = f.subs(x, x * sp.pi / 180); lo, hi = lo / k, hi / k
        want = roots_scan(f, lo, hi)
        want = [w for w in want if defined_at(f, w)]           # UX3: sin 360 is 0 exactly: cosec 360 is not a root
        ff = fnum(f)
        for o in ours:
            fv = val(ff, o)
            if not (abs(fv) < 1e-6): return 'x=%.9g is not a root (f=%.3g)' % (o, fv)
        miss = [w for w in want if not any(abs(w - o) < 1e-6 * (1 + abs(w)) for o in ours)]
        if miss: return 'missing roots: ' + ', '.join('%.9g' % m for m in miss)
        extra = [o for o in ours if lo - 1e-9 <= o <= hi + 1e-9 and not any(abs(w - o) < 1e-6 * (1 + abs(w)) for w in want)]
        if extra: return 'unchecked'          # roots the scan did not see (it is the scan that may be short)
        return None
    if text is None and shown != 'Diverges': return 'unchecked'
    if name in ('expand', 'simplify', 'factor', 'together', 'partfrac'):
        e, g = S(a0).subs(letters), S(text).subs(letters)
        if not e.free_symbols and not g.free_symbols:
            p, q = complex(sp.N(e)), complex(sp.N(g))
            return None if abs(p - q) < 1e-9 * (1 + abs(q)) else 'value %s, should be %s' % (q, p)
        return same_at_points(e, g, rnd)
    if name == 'diff':
        e, g = S(a0).subs(letters), S(text).subs(letters)
        return same_at_points(sp.diff(e, x), g, rnd)
    if name == 'integrate':
        e = S(a0)
        if len(args) >= 3:
            lo, hi = S(parsed[-2]), S(parsed[-1])
            if shown == 'Diverges':
                ex = sp.integrate(e, (x, lo, hi))
                return None if ex in (sp.oo, -sp.oo, sp.zoo, sp.nan) or ex.has(sp.oo) else 'says Diverges, SymPy says %s' % ex
            if lo.is_finite and hi.is_finite:
                ff = fnum(e); a_, b_ = float(lo), float(hi); n_ = 200000; h_ = (b_ - a_) / n_       # Simpson: sure at the corners of |..|
                want = (val(ff, a_ + h_ * 1e-6) + val(ff, b_ - h_ * 1e-6) + sum((4 if i % 2 else 2) * val(ff, a_ + i * h_) for i in range(1, n_))) * h_ / 3
                got = complex(sp.N(S(text)))
                return None if abs(got - want) < 1e-6 * (1 + abs(want)) else 'value %.10g, should be %.10g' % (got.real, want)
            want = sp.N(sp.integrate(e, (x, lo, hi)), 15)
            got = complex(sp.N(S(text)))
            return None if abs(got - complex(want)) < 1e-8 * (1 + abs(want)) else 'value %.10g, should be %.10g' % (got.real, float(want))
        return same_at_points(sp.diff(S(text), x), e, rnd, -6, 6, 2)
    if name == 'limit':
        e = S(a0); at = S(parsed[-1])
        want = sp.limit(e, x, at); got = S(text)
        return None if abs(complex(sp.N(want - got))) < 1e-9 else 'limit %s, should be %s' % (got, want)
    if name == 'statpts':
        e = S(a0)
        if deg: e = e.subs(x, x * sp.pi / 180)
        pts = split_args(text[1:-1]) if text != '[]' else []
        xs = []
        for p in pts:
            c = split_args(p[1:-1])
            xv, yv = float(sp.N(S(c[0]))), float(sp.N(S(c[1])))
            if abs(float(sp.N(e.subs(x, xv))) - yv) > 1e-7 * (1 + abs(yv)): return 'y at x=%.6g is wrong' % xv
            xs.append(xv)
        trig = bool(e.atoms(sp.sin, sp.cos, sp.tan))
        want = roots_scan(sp.diff(e, x), 0 if trig else -10, 2 * math.pi / k if trig else 10)
        want = [w for w in want if really_zero(sp.diff(e, x), w)]   # UX3: e^(3x-5) at x=-10 is ~1e-15, not a stationary point
        miss = [w for w in want if not any(abs(w - o) < 1e-6 * (1 + abs(w)) for o in xs)]
        if miss: return 'missing stationary points at x = ' + ', '.join('%.6g' % m for m in miss)
        ff = fnum(sp.diff(e, x))
        for o in xs:
            if not abs(val(ff, o)) < 1e-6: return 'x=%.6g is not stationary' % o
        return None
    return 'unchecked'

def main():
    build_harness()
    path = HERE + '/cqsweep_cases.txt'
    for a in sys.argv[1:]:
        if not a.startswith('-'): path = a
    cases = [l.strip() for l in open(path) if l.strip() and not l.startswith('#')]
    with ThreadPoolExecutor(16) as ex: res = list(ex.map(run_sim, cases))
    n = dict(ok=0, WRONG=0, REFUSED=0, UNCHECKED=0)
    for c, (shown, text, work) in zip(cases, res):
        args = split_args(c[c.index('(') + 1:c.rindex(')')])
        parsed = parse_all([a.replace('~INF', '~oo').replace('INF', 'oo') if 'INF' in a else a for a in args])
        for i, a in enumerate(args):
            if 'INF' in a: parsed[i] = '-oo' if a.startswith('~') or a.startswith('-') else 'oo'
        if 'ERROR' in shown: kind, why = 'REFUSED', shown
        else:
            try: why = check(c, parsed, text, shown)
            except Exception as e: why = 'unchecked'; shown += '   [%s: %s]' % (type(e).__name__, str(e)[:80])
            kind = 'ok' if why is None else 'UNCHECKED' if why == 'unchecked' else 'WRONG'
        n[kind] += 1
        if kind != 'ok' or '-v' in sys.argv:
            print('%-9s %s  ->  %s%s' % (kind, c, shown.encode('ascii', 'replace').decode(), '' if kind in ('ok', 'REFUSED', 'UNCHECKED') else '\n          ' + why))
            if kind == 'WRONG' or '-v' in sys.argv: print('          = %s' % text)
    print('%d inputs: %d right, %d WRONG, %d REFUSED, %d UNCHECKED' % (len(cases), n['ok'], n['WRONG'], n['REFUSED'], n['UNCHECKED']))

if __name__ == '__main__': main()
