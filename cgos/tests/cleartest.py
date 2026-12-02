#!/usr/bin/env python3
"""Graph&Table > Graph tab > Tools > Explore (src/gt_clear.c, a CG100+ extra).

    tests/cleartest.py            the frames of a fixed set of views against cleartest_expected.txt,
                                  and the cost of each key (pan, zoom, next point, trace) against
                                  cleartest_cost.txt (a key FAILS at 15% and 30000 over)
    tests/cleartest.py --check    every prefix of every view drawn twice, normally and with SIM_SLOW=1
                                  (= everything plotted again on every key): the same pixel for pixel;
                                  and a key that comes during a plot ("!KEY") ends on the same frame
    tests/cleartest.py --poi      the points of interest of 20 function sets against SymPy
                                  (needs SymPy: ~/dev/cg100/venv/bin/python3 tests/cleartest.py --poi)
    tests/cleartest.py --fuzz N   N random key sequences in each of 6 function sets, compared the same way
                                  (FUZZ_SEED=word: other sequences; COST_SIM=path: another build, such as one
                                  made with -fsanitize=address,undefined)
    tests/cleartest.py --update   write cleartest_expected.txt and cleartest_cost.txt (after LOOKING
                                  at the frames: --shots DIR writes them as PNG)
"""
import hashlib, os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
EX = ' NEXTTAB OK TOOLS UP OK'
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE'
RAT = 'FRAC 1 DOWN XTT MINUS 1 RIGHT EXE TAN XTT RPAR EXE'
ROOT = 'SQRT XTT RIGHT EXE XTT POW 3 RIGHT MINUS 3 XTT EXE'
# name, the functions' keys, keys in Explore, environment
VIEWS = [
    ('first',        G, '', {}),
    ('first-full',   G, '', {'SIM_FULL': '1'}),
    ('pan-right',    G, 'RIGHT RIGHT RIGHT', {}),
    ('pan-around',   G, 'LEFT LEFT UP UP RIGHT DOWN DOWN DOWN DOWN', {}),
    ('axis-off',     G, 'UP UP UP UP RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT', {}),
    ('zoom-in',      G, 'PLUS PLUS', {}),
    ('zoom-out',     G, 'MINUS MINUS MINUS', {}),
    ('zoom-pan',     G, 'PLUS RIGHT RIGHT UP MINUS MINUS LEFT', {}),
    ('points',       G, 'OK', {}),
    ('points-step',  G, 'OK RIGHT OK RIGHT OK DOWN LEFT LEFT', {}),
    ('points-walk',  G, 'OK DOWN RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT', {}),
    ('points-zoom',  G, 'OK LEFT PLUS PLUS OK BACK', {}),
    ('trace',        G, 'XTT RIGHT RIGHT RIGHT DOWN OK RIGHT RIGHT RIGHT RIGHT', {}),
    ('trace-edge',   G, 'XTT DOWN ' + 'RIGHT ' * 100, {}),
    ('working',      G, 'OK DOWN RIGHT FORMAT', {}),
    ('asymptotes',   RAT, '', {}),
    ('asymptotes-z', RAT, 'MINUS RIGHT RIGHT OK DOWN RIGHT', {}),
    ('ends',         ROOT, 'OK DOWN RIGHT RIGHT OK RIGHT OK PLUS', {}),
    ('degrees',      'SIN XTT RPAR EXE COS XTT RPAR EXE', 'MINUS MINUS MINUS MINUS MINUS PLUS OK RIGHT', {'SIM_DEG': '1'}),
    ('one-line',     '2 XTT PLUS 1 EXE', 'PLUS PLUS PLUS PLUS OK', {}),
    ('letter',       'XTT LPAR XTT MINUS ALPHA XTT RPAR LPAR XTT MINUS 6 RPAR EXE', 'MINUS DIV DIV OK RIGHT OK RIGHT OK LEFT LEFT', {'SIM_VARS': 'A=2'}),
    ('back',         G, 'PLUS RIGHT UP BACK', {}),
    ('back-trace',   G, 'PLUS RIGHT UP BACK TOOLS 3 RIGHT RIGHT', {}),
]
# the keys whose cost is kept
COST = [
    ('open',   G, ''),
    ('pan',    G, 'RIGHT RIGHT LEFT UP DOWN'),
    ('zoom',   G, 'PLUS PLUS MINUS'),
    ('points', G, 'OK RIGHT LEFT UP DOWN OK'),
    ('trace',  G, 'XTT RIGHT RIGHT LEFT DOWN OK BACK'),
    ('tan',    RAT, 'RIGHT UP PLUS'),
]

def run(fkeys, keys, env=None, cost=False, poi=False):
    e = dict(os.environ, SIM_APP='gt')
    e.pop('SIM_VANILLA', None)
    if cost: e['SIM_COST'] = '1'
    if poi: e['SIM_POI'] = '1'
    if env: e.update(env)
    p = subprocess.run([SIM] + (fkeys + EX + ' ' + keys).split(), env=e, capture_output=True)
    return p.stdout, p.stderr.decode('latin-1').splitlines(), p.returncode

def frame_hash(b): return hashlib.md5(b).hexdigest()[:16]

def read_table(name):
    try: return dict(l.rsplit(' ', 1) for l in open(name).read().splitlines() if l.strip())
    except FileNotFoundError: return {}

def costs():
    out = []
    for name, f, keys in COST:
        _, err, _ = run(f, keys, cost=True)
        rows = [l.split() for l in err if l.startswith('COST ')]
        n0 = len((f + EX).split())            # the last key of the way in opens Explore
        for i, r in enumerate(rows[n0:]):
            if name != 'open' and i == 0: continue
            out.append(('%s %d %s' % (name, i, r[1]), int(r[2]) + int(r[10]), int(r[7]), int(r[9])))
    return out

def main_frames(update, shots):
    want = read_table('cleartest_expected.txt')
    got, ok = {}, 0
    for name, f, keys, env in VIEWS:
        ppm, _, rc = run(f, keys, env)
        got[name] = frame_hash(ppm)
        if shots:
            os.makedirs(shots, exist_ok=True)
            open(shots + '/' + name + '.ppm', 'wb').write(ppm)
        if rc == 0 and want.get(name) == got[name]: ok += 1
        elif not update: print('FRAME', name, 'differs' if name in want else 'is new', '(exit %d)' % rc)
    if update: open('cleartest_expected.txt', 'w').write(''.join('%s %s\n' % kv for kv in got.items()))
    print('cleartest frames: passed %d of %d' % (len(VIEWS) if update else ok, len(VIEWS)))
    base = read_table('cleartest_cost.txt')
    rows, slower = costs(), 0
    for key, c, ev, fr in rows:
        b = int(base.get(key, 0))
        mark = ''
        if b and c > b * 1.15 and c > b + 30000: mark = '  SLOWER (was %.2fM)' % (b / 1e6); slower += 1
        print('  %-18s %7.2fM  %4d evaluations  %d frame%s%s' % (key, c / 1e6, ev, fr, '' if fr == 1 else 's', mark))
    if update: open('cleartest_cost.txt', 'w').write(''.join('%s %d\n' % (k, c) for k, c, _, _ in rows))
    print('cleartest cost: %d keys, %d slower' % (len(rows), slower))
    return ok == len(VIEWS) and not slower or update

def check():
    bad = n = 0
    for name, f, keys, env in VIEWS:
        ks = keys.split()
        for i in range(len(ks) + 1):
            a, _, ra = run(f, ' '.join(ks[:i]), env)
            b, _, rb = run(f, ' '.join(ks[:i]), dict(env, SIM_SLOW='1'))
            n += 1
            if a != b or ra or rb: bad += 1; print('DIFFERENT', name, ' '.join(ks[:i]))
        # every key but the first pressed during the plot of the one before
        if len(ks) > 1 and 'FORMAT' not in ks:
            a, _, _ = run(f, keys, env)
            b, _, rb = run(f, ks[0] + ' ' + ' '.join('!' + k for k in ks[1:]), env)
            n += 1
            if a != b or rb: bad += 1; print('DIFFERENT when interrupted', name)
    print('cleartest check: %d frames, %d different' % (n, bad))
    return not bad

def fuzz(n):
    import random
    from concurrent.futures import ThreadPoolExecutor
    pool = ('LEFT RIGHT UP DOWN ' * 5 + 'PLUS MINUS OK ' * 3 + 'XTT BACK MUL DIV EXE OK').split()
    sets = [(G, {}), (RAT, {}), (ROOT, {}), ('SIN XTT RPAR EXE COS XTT RPAR EXE', {'SIM_DEG': '1'}),
            ('SHIFT EXP XTT RPAR EXE EXP XTT RIGHT EXE FRAC 1 DOWN XTT SQUARE RIGHT EXE', {}), (G, {'SIM_FULL': '1'})]
    jobs = []
    for si, (f, env) in enumerate(sets):
        rnd = random.Random('%d%s' % (si, os.environ.get('FUZZ_SEED', '')))
        for _ in range(n):
            ks, depth = [], 0
            for _ in range(rnd.randint(1, 14)):
                k = rnd.choice(pool)
                # (BACK from Moving leaves Explore: the sequence stays inside it)
                if k == 'BACK' and depth == 0: continue
                if k in ('OK', 'XTT', 'EXE') and depth == 0: depth = 1
                elif k == 'BACK': depth = 0
                elif k == 'XTT': depth = 0 if depth else 1
                ks.append(k)
            jobs.append((f, ' '.join(ks), env))
    def one(j):
        f, keys, env = j
        a, _, ra = run(f, keys, env)
        b, _, rb = run(f, keys, dict(env, SIM_SLOW='1'))
        return (j, a == b and ra == 0 and rb == 0, ra, rb)
    bad = 0
    with ThreadPoolExecutor(16) as ex:
        for j, same, ra, rb in ex.map(one, jobs):
            if not same: bad += 1; print('DIFFERENT (exit %d, %d)' % (ra, rb), j[2], j[0], '|', j[1])
    print('cleartest fuzz: %d sequences, %d different' % (len(jobs), bad))
    return not bad

# --- points of interest against SymPy ---------------------------------------------------
X2 = 'XTT SQUARE'
def P(n): return 'XTT POW %d RIGHT' % n
# keys of each function, the same in SymPy, keys in Explore, degrees
SETS = [
    ([X2 + ' MINUS 2 XTT MINUS 3'], ['x**2-2*x-3'], '', 0),
    ([P(3) + ' MINUS 3 XTT'], ['x**3-3*x'], '', 0),
    ([P(3) + ' MINUS XTT MINUS 1'], ['x**3-x-1'], '', 0),
    (['2 ' + X2 + ' PLUS XTT MINUS 3', 'XTT PLUS 1'], ['2*x**2+x-3', 'x+1'], '', 0),
    ([P(4) + ' MINUS 5 ' + X2 + ' PLUS 4'], ['x**4-5*x**2+4'], 'MINUS', 0),
    (['SIN XTT RPAR'], ['sin(x)'], '', 0),
    (['COS 2 XTT RPAR'], ['cos(2*x)'], '', 0),
    (['TAN XTT RPAR'], ['tan(x)'], '', 0),
    (['2 SIN XTT RPAR PLUS 1'], ['2*sin(x)+1'], '', 0),
    (['SIN XTT RPAR'], ['sin(x*pi/180)'], 'MINUS MINUS MINUS MINUS MINUS PLUS', 1),
    (['COS XTT RPAR', 'FRAC 1 DOWN 2 RIGHT'], ['cos(x*pi/180)', 'Rational(1,2)'], 'MINUS MINUS MINUS MINUS MINUS PLUS', 1),
    (['SIN XTT RPAR', 'COS XTT RPAR'], ['sin(x)', 'cos(x)'], '', 0),
    (['EXP XTT RIGHT MINUS 2'], ['exp(x)-2'], '', 0),
    (['EXP XTT RIGHT', 'XTT PLUS 2'], ['exp(x)', 'x+2'], '', 0),
    (['SHIFT EXP XTT RPAR'], ['log(x)'], '', 0),
    (['FRAC 1 DOWN XTT RIGHT'], ['1/x'], '', 0),
    (['FRAC 1 DOWN XTT MINUS 1 RIGHT', 'XTT'], ['1/(x-1)', 'x'], '', 0),
    (['FRAC ' + X2 + ' MINUS 1 DOWN XTT MINUS 2 RIGHT'], ['(x**2-1)/(x-2)'], 'MINUS MINUS', 0),
    (['SQRT XTT RIGHT', 'FRAC XTT DOWN 2 RIGHT'], ['sqrt(x)', 'x/2'], '', 0),
    ([X2 + ' MINUS 4 XTT PLUS 1', '2 XTT MINUS 1'], ['x**2-4*x+1', '2*x-1'], 'MINUS', 0),
]

def poi_main():
    try: import sympy as sp
    except ImportError:
        venv = os.path.expanduser('~/dev/cg100/venv/bin/python3')
        os.execv(venv, [venv, os.path.abspath(__file__)] + sys.argv[1:])
    import math
    x = sp.Symbol('x')
    def zeros(g, a, b, poles_of):
        """zeros of g in a..b by sign changes on a fine grid, bisected; not the poles"""
        f = sp.lambdify(x, g, 'math')
        def val(t):
            try:
                v = f(t)
                return v if isinstance(v, (int, float)) and math.isfinite(v) else None
            except (ValueError, ZeroDivisionError, OverflowError, TypeError): return None
        out, N = [], 40000
        pt, pv = a, val(a)
        for i in range(1, N + 1):
            t = a + (b - a) * i / N
            v = val(t)
            if v is not None and pv is not None:
                if v == 0: out.append(t)
                elif pv != 0 and (pv < 0) != (v < 0):
                    lo, hi, flo = pt, t, pv
                    for _ in range(200):
                        m = (lo + hi) / 2; fm = val(m)
                        if fm is None: break
                        if fm == 0: lo = hi = m; break
                        if (fm < 0) == (flo < 0): lo, flo = m, fm
                        else: hi = m
                    r = (lo + hi) / 2
                    if val(r) is not None and abs(val(r)) < 1e-6: out.append(r)
            pt, pv = t, v
        return out
    def decode(t):
        s = bytes.fromhex(t).decode('latin-1')
        s = s.replace('\x87', '-').replace('\xe6\x4f', 'pi')
        import re
        s = re.sub(r'\x86\(', 'sqrt(', s)
        s = re.sub(r'\x86(\d+)', r'sqrt(\1)', s)
        s = re.sub(r'(\d)(pi|sqrt|\()', r'\1*\2', s)
        s = s.replace(')(', ')*(').replace('e^', 'E**').replace('^', '**')
        return s
    total = good = exact = nexact_ok = 0
    for fk, fs, keys, deg in SETS:
        total += 1
        n = keys.split().count('MINUS') - keys.split().count('PLUS')
        ux = 12.6 / 378 * 2 ** n
        a, b = -192 * ux + 4 * ux, 191 * ux - 4 * ux       # 4 columns in from the edges
        fn = [sp.sympify(s) for s in fs]
        want = []                                           # (curve, other, x, y)
        for i, f in enumerate(fn):
            F = sp.lambdify(x, f, 'math')
            for r in zeros(f, a, b, f): want.append((i, -1, r, 0.0))
            for r in zeros(sp.diff(f, x), a, b, f):
                if sp.diff(f, x) != 0: want.append((i, -1, r, F(r)))
            try: want.append((i, -1, 0.0, float(F(0.0))))
            except (ValueError, ZeroDivisionError): pass
            for j in range(i + 1, len(fn)):
                for r in zeros(f - fn[j], a, b, f): want.append((i, j, r, F(r)))
        _, err, rc = run(' EXE '.join(fk) + ' EXE', keys, {'SIM_DEG': '1'} if deg else {}, poi=True)
        last = max(i for i, l in enumerate(err) if l.startswith('POIS '))
        got = []
        for l in err[last + 1:]:
            if not l.startswith('POI '): break
            w = l.split()
            got.append((int(w[2]), int(w[3]), float(w[4]), float(w[5]), int(w[6]), w[7]))
        tol = 1e-6 * max(1, 2 ** n)
        bad = []
        for w in want:
            if not any(g[0] == w[0] and g[1] == w[1] and abs(g[2] - w[2]) < tol and abs(g[3] - w[3]) < tol * 10 for g in got):
                bad.append('missing %s' % (w,))
        for g in got:
            if not (a <= g[2] <= b): continue
            if not any(g[0] == w[0] and g[1] == w[1] and abs(g[2] - w[2]) < tol and abs(g[3] - w[3]) < tol * 10 for w in want):
                bad.append('not a point %s' % (g[:4],))
            if g[4] == 2:                                  # an exact label: its value is the point
                exact += 1
                try:
                    px, py = decode(g[5])[1:-1].split(', ')
                    vx, vy = float(sp.sympify(px)), float(sp.sympify(py))
                    if abs(vx - g[2]) < 1e-7 * (1 + abs(vx)) and abs(vy - g[3]) < 1e-7 * (1 + abs(vy)): nexact_ok += 1
                    else: bad.append('exact label wrong %s' % decode(g[5]))
                except Exception as e: bad.append('exact label unreadable %r (%s)' % (decode(g[5]), e))
        labels = ' '.join(decode(g[5]) for g in got)
        if rc or bad: print('SET', fs, keys, rc, bad)
        else: good += 1
        if '-v' in sys.argv: print(fs, len(got), 'points:', labels)
    print('cleartest poi: %d of %d function sets; %d exact labels, %d right' % (good, total, exact, nexact_ok))
    return good == total and exact == nexact_ok

if __name__ == '__main__':
    a = sys.argv[1:]
    if '--check' in a: ok = check()
    elif '--fuzz' in a: ok = fuzz(int(a[a.index('--fuzz') + 1]))
    elif '--poi' in a: ok = poi_main()
    else: ok = main_frames('--update' in a, a[a.index('--shots') + 1] if '--shots' in a else None)
    sys.exit(0 if ok else 1)
