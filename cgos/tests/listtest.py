#!/usr/bin/env python3
"""LST1: lists in Calculate (src/fn_list.c). Sets its own SIM_VANILLA per case.

  a. values, through sim --eval (the evaluator's ASCII form):
       every function of Catalog > Statistics with the manual's examples and answers read off the real OS;
       N random list expressions (arithmetic, scalar functions, the list functions, stores and elements) against
       Python; SolveN's list against numpy's roots; FMin / FMax; the random lists; the distribution lists; errors
  b. screens: the real OS (list_ref/: frames taken from Casio's emulator on 1 Dec 2026; index.json = frame, what,
     keys, allowed pixels; the emulator was in the US region, the keys are the simulator's UK ones), extras off,
     every pixel but the blinking cursor. A negative allowance -k: the frame is compared up to k rows up or down
     and by shape (under 1200 pixels): a history that has scrolled past a line with tall braces rests 1 to 3 rows
     off (REPORT-lst1.md, NOT exact)
  c. the shared store (SIM_STORE): a list stored in Calculate is in Statistics' List Editor, and the reverse

    tests/listtest.py [N] [seed] [-v]        N random expressions (default 300)
Prints "passed X of Y"."""
import io, json, math, os, random, re, statistics, subprocess, sys, tempfile
from fractions import Fraction
import numpy as np
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from conform import cursor_mask
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
args = [a for a in sys.argv[1:] if not a.startswith('-')]
verbose = '-v' in sys.argv
N = int(args[0]) if args else 300
rnd = random.Random(int(args[1]) if len(args) > 1 else 1)
good = tot = 0

def check(name, ok, why=''):
    global good, tot
    tot += 1
    good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))
    elif verbose: print('ok   %s' % name)

# ---- a. values ------------------------------------------------------------------------
def ev(lines):
    r = subprocess.run([SIM, '--eval'], input='\n'.join(lines) + '\n', capture_output=True, encoding='latin-1', timeout=600)
    return r.stdout.split('\n')[:-1]

def num(t):
    """one element of a drawn answer as a number"""
    t = t.replace('\x87', '-')
    m = re.fullmatch(r'(-?)\((\d+)\)\xb9\((\d+)\)', t)
    if m: return (-1 if m.group(1) else 1) * int(m.group(2)) / int(m.group(3))
    m = re.fullmatch(r'(-?)(\d*)\x86\((\d+)\)', t)
    if m: return (-1 if m.group(1) else 1) * int(m.group(2) or 1) * math.sqrt(int(m.group(3)))
    m = re.fullmatch(r'(-?[\d.]+)\xe6\xfc\xe6([\xfd\xfe])((?:\xe5[\xc0-\xc9])+)', t)       # mantissa x10 exponent
    if m: return float(m.group(1)) * 10.0 ** ((-1 if m.group(2) == '\xfe' else 1) * int(''.join(str(ord(c) - 0xc0) for c in m.group(3)[1::2])))
    return float(t)

def answer(got):
    """'OK {1,2} | ..' -> [1.0, 2.0]; 'OK 3 | ..' -> 3.0; 'ERR 4' -> 'ERR4'; words -> the words"""
    if got.startswith('ERR'): return got.replace(' ', '')
    t = got[3:].split(' | ')[0]
    try:
        if t.startswith('{'): return [num(x) for x in t[1:-1].split(',')]
        return num(t)
    except ValueError:
        return t

def close(a, b):
    if isinstance(a, list) or isinstance(b, list):
        return isinstance(a, list) and isinstance(b, list) and len(a) == len(b) and all(close(x, y) for x, y in zip(a, b))
    if isinstance(a, str) or isinstance(b, str): return a == b
    return abs(a - b) <= 6e-10 * max(1e-9, abs(b)) or abs(a - b) < 1e-12

def values(name, cases):
    """cases: (lines, the last line's answer)"""
    flat = []
    for lines, _ in cases: flat += lines
    got = ev(flat)
    i = 0
    for lines, want in cases:
        i += len(lines)
        g = answer(got[i - 1]) if i - 1 < len(got) else '(no answer)'
        check('%s %s' % (name, ' ; '.join(lines)), close(g, want), 'got %r want %r' % (g, want))

L = '{36,16,58,46,56}'; F = '{75,89,98,72,67}'
values('fixed', [
    # literals, arithmetic, element by element (manual: List Calculations)
    (['{1,2,3}'], [1, 2, 3]), (['{1,2,3}+{4,5,6}'], [5, 7, 9]), (['{1,2,3}*2'], [2, 4, 6]), (['2{1,2,3}'], [2, 4, 6]),
    (['{1,2,3}^2'], [1, 4, 9]), (['sqrt({1,4,2})'], [1, 2, math.sqrt(2)]), (['{1,2,3}+{4,5,6}', 'ListAns^2'], [25, 49, 81]),
    (['-{1,2}'], [-1, -2]), (['{1,2,3}-1'], [0, 1, 2]), (['10/{1,2,4}'], [10, 5, 2.5]), (['{6,8}/{3,2}'], [2, 4]),
    (['2^{1,2,3}'], [2, 4, 8]), (['{1,2,3}!'], [1, 2, 6]), (['abs({~1,2})'], [1, 2]), (['{5,7}`C{2,3}'], [10, 35]),
    (['sin({0,pi/6})'], [0, 0.5]), (['ln({1,e})'], [0, 1]), (['log({1,100})'], [0, 2]), (['{((1)/(2)),((1)/(3))}+1'], [1.5, 4 / 3]),
    (['{1,2}+{1,2,3}'], 'ERR4'), (['{1,2}*{1,2,3}'], 'ERR4'), (['{1,2}/{0,1}'], 'ERR2'), (['{}'], 'ERR1'), (['{1,[[1,2]]}'], 'ERR7'),
    (['{1,2}+[[1,2]]'], 'ERR7'),
    # variables: store, read, element, Dim (OS: an empty list is No Data; 5 -> List 1 and {1,2} -> A are Invalid Type)
    (['{1,2,3}>List1', 'List1'], [1, 2, 3]), (['{1,2,3}>List 1', 'List 1[2]'], 2), (['{1,2,3}>List1', '5>List1[2]', 'List1'], [1, 5, 3]),
    (['{1,2,3}>List1', 'List1>List2', 'List2*2'], [2, 4, 6]), (['{1,2,3}>List1', '7>List1[4]', 'List1'], [1, 2, 3, 7]),
    (['{1,2,3}>List1', 'List1[4]'], 'ERR4'), (['{1,2,3}>List1', 'List1[0]'], 'ERR4'), (['{1,2,3}>List1', '9>List1[5]'], 'ERR4'),
    (['List26'], 'ERR8'), (['List27'], 'ERR1'), (['List0'], 'ERR1'), (['5>List1'], 'ERR7'), (['{1,2}`>A'], 'ERR7'),
    (['{4,5}', 'ListAns'], [4, 5]), (['{4,5}', 'List Ans[2]'], 5), (['3>Dim(List3)', 'List3'], [0, 0, 0]), (['0>Dim(List3)'], 'ERR4'),
    (['{((1)/(2)),sqrt(2)}>List4', 'List4'], [0.5, math.sqrt(2)]),
    # Catalog > Statistics, in its order
    (['{1,2,3}>List1', 'Dim(List1)'], 3), (['Dim({1,2,3,4})'], 4), (['Dim(5)'], 'ERR10'),      # (matrix.c's answer for a number: not checked on the OS)
    (['{1,2,3}>List1', 'Fill(9,List1)', 'List1'], [9, 9, 9]), (['Fill(9,{1,2})'], 'ERR5'),
    (['Seq(x^2,x,1,11,5)'], [1, 36, 121]), (['Seq(2x,x,1,3,1)'], [2, 4, 6]), (['Seq(A,A,5,1,~2)'], [5, 3, 1]), (['Seq(x,x,1,3,0)'], 'ERR5'),
    (['Seq(1/x,x,1,3,1)'], [1, 0.5, 1 / 3]), (['Seq(x,x,1,1000,1)'], 'ERR6'),
    (['Min({3,1,2})'], 1), (['Min({3,1,2},{0,5,2})'], [0, 1, 2]), (['Max({3,1,2})'], 3), (['Max({3,1,2},{0,5,2})'], [3, 5, 2]),
    (['Min(5)'], 'ERR11'), (['Max({1,2},{1,2,3})'], 'ERR4'),
    (['Mean({1,2,4})'], 7 / 3), (['Mean(%s,%s)' % (L, F)], sum(a * b for a, b in zip(eval(L.replace('{', '[').replace('}', ']')), eval(F.replace('{', '[').replace('}', ']')))) / 401),
    (['Median({1,2,4})'], 2), (['Median({4,1,3,2})'], 2.5), (['Median(%s,%s)' % (L, F)], 46),                 # manual
    (['Augment({1,2},{3})'], [1, 2, 3]), (['Augment({1,2},3)'], 'ERR11'),
    (['Sum({1,2,3,4})'], 10), (['Sum(5)'], 'ERR11'), (['Prod({1,2,3,4})'], 24),
    (['Cuml({2,3,6,5,4})'], [2, 5, 11, 16, 20]),                                                               # manual
    (['Percent({1,1,2})'], [25, 25, 50]), (['Percent({1,~1})'], 'ERR2'),
    (['{2,3,6,5,4}>List1', '?List1'], [1, 3, -1, -1]), (['{2}>List1', '?List1'], 'ERR4'), (['{2,3,6,5,4}>List1', '?List 1>List2', 'List2'], [1, 3, -1, -1]),
    (['StdDev({10,20,30,40},{3,5,4,1})'], 9.26808696),                                                         # manual
    (['StdDev({1,2,3,4})'], statistics.stdev([1, 2, 3, 4])), (['StdDev_?({1,2,3,4})'], statistics.pstdev([1, 2, 3, 4])),
    (['Variance({1,2,3,4})'], statistics.variance([1, 2, 3, 4])), (['Variance_?^2({1,2,3,4})'], 1.25),
    (['Variance_?^2({10,20,30,40},{3,5,4,1})'], statistics.pvariance([10] * 3 + [20] * 5 + [30] * 4 + [40])),
    (['StdDev({5})'], 'ERR2'), (['StdDev({1,2},{1,2,3})'], 'ERR4'),
    (['List>Mat({2,3,4},{20,30,40})', 'Mat>List(MatAns,2)'], [20, 30, 40]),                                   # manual
    (['List>Mat({2,3,4},{20,30,40})', 'Mat>List(Mat Ans,1)'], [2, 3, 4]), (['List>Mat({2,3,4},{20,30})'], 'ERR4'),
    (['[[1,2][3,4]]>MatA', 'Mat>List(MatA,3)'], 'ERR4'), (['Mat>List(5,1)'], 'ERR9'),
    (['[[1,2][3,4]]>MatA', 'Dim(MatA)'], [2, 2]), (['{2,3}>Dim(MatB)', 'Dim(MatB)'], [2, 3]), (['Det({1,2})'], 'ERR9'),
    # what waited for lists: SolveN, FMin / FMax, the random lists, the distribution lists
    (['SolveN(x^(2)-5x-6)'], [-1, 6]),                                                                         # manual, OS
    (['SolveN(x^(2)-2)'], [-math.sqrt(2), math.sqrt(2)]),                                                      # OS
    (['SolveN(x^(2)+1)'], 'No Solution'),                                                                      # OS
    (['SolveN(sin(x),x,0,7)'], [0, math.pi, 2 * math.pi]), (['SolveN(x^(3)-x)'], [-1, 0, 1]), (['SolveN((x-1)^(2))'], [1]),
    (['SolveN(sin(x))'], [k * math.pi for k in range(-5, 5)]),
    (['SolveN(SolveN(x-1))'], 'No Solution'),                                                                  # (the inner one is refused: a guard against 2300 x 2300 samples; not checked on the OS)                                                # (the ten nearest 0: not checked on the OS)
    (['FMin(x^(2)-2x,0,3)'], [1, -1]),                                                                         # OS
    (['FMin(x^(2),~2,1)'], [0, 0]), (['FMax(4x-x^(2),0,5)'], [2, 4]),                                          # manual
    (['BinomialPD(3,0.5)'], [0.125, 0.375, 0.375, 0.125]), (['BinomialCD(3,0.5)'], [0.125, 0.5, 0.875, 1]),
    (['BinomialPD({0,1,2},3,0.5)'], [0.125, 0.375, 0.375]), (['NormPD({0.5,1})'], [0.3520653268, 0.2419707245]),   # manual
    (['NormCD({0,1},{1,2})'], [0.3413447461, 0.135905122]), (['BinomialPD(3,0.5)', 'Sum(ListAns)'], 1),
])

# the random functions: lengths and ranges
got = [answer(g) for g in ev(['RanInt#(1,6,20)', 'Mean(RanNorm#(2,10,200))', 'RanBin#(10,0.5,20)', 'RanList#(20)', 'RanSamp#({1,2,3,4,5},5)',
                               'RanSamp#({1,2,3},8,1)', 'RanSamp#({1,2,3},4)', 'RanSamp#(1,2)', 'RanList#(3,1)', 'Ran#0', 'RanList#(3,1)',
                               'Dim(RanInt#(1,6,50))', 'Dim(RanList#(999))', 'RanList#(1000)'])]
check('RanInt#(1,6,20)', isinstance(got[0], list) and len(got[0]) == 20 and set(got[0]) <= {1, 2, 3, 4, 5, 6} and len(set(got[0])) > 3)
check('Mean(RanNorm#(2,10,200))', isinstance(got[1], float) and 9.4 < got[1] < 10.6, repr(got[1]))
check('RanBin#(10,0.5,20)', isinstance(got[2], list) and len(got[2]) == 20 and all(x == int(x) and 0 <= x <= 10 for x in got[2]))
check('RanList#(20)', isinstance(got[3], list) and len(got[3]) == 20 and all(0 <= x < 1 for x in got[3]) and len(set(got[3])) == 20)
check('RanSamp# without repeats', isinstance(got[4], list) and sorted(got[4]) == [1, 2, 3, 4, 5])
check('RanSamp# with repeats', isinstance(got[5], list) and len(got[5]) == 8 and set(got[5]) <= {1, 2, 3})
check('RanSamp# more than there are', got[6] == 'ERR5', repr(got[6]))
check('RanSamp# of a number', got[7] == 'ERR11', repr(got[7]))
check('RanList# sequence repeats', isinstance(got[8], list) and got[8] == got[10], '%r %r' % (got[8], got[10]))
check('a count of 50, of 999, and 1000 refused', got[11:] == [50, 999, 'ERR2'], repr(got[11:]))

# random list expressions against Python
def rlist(n, kind):
    if kind == 0: return [Fraction(rnd.randint(-20, 20)) for _ in range(n)]
    if kind == 1: return [Fraction(rnd.randint(-999, 999), 100) for _ in range(n)]
    return [Fraction(rnd.randint(1, 30)) for _ in range(n)]
def txt(v):
    v = Fraction(v)
    s = ('%d' % v) if v.denominator == 1 else ('%.2f' % float(v)).rstrip('0')
    return s.replace('-', '~')
def ltxt(l): return '{' + ','.join(txt(v) for v in l) + '}'
def median(x, f=None):
    f = f or [1] * len(x)
    p = sorted(zip(x, f)); w = sum(f); c = 0
    for i, (v, k) in enumerate(p):
        if k == 0: continue
        c += k
        if c * 2 < w: continue
        if c * 2 == w:
            nxt = [q for q in p[i + 1:] if q[1]]
            return (v + nxt[0][0]) / 2 if nxt else v
        return v
cases = []
for i in range(N):
    n = rnd.randint(1, 12)
    a = rlist(n, rnd.randint(0, 2)); b = rlist(n, rnd.randint(0, 2)); pos = rlist(n, 2)
    s = Fraction(rnd.randint(-9, 9)) or Fraction(3)
    w = float(sum(pos)); m = float(sum(x * f for x, f in zip(a, pos))) / w
    ss = sum(float(f) * (float(x) - m) ** 2 for x, f in zip(a, pos)); mu = float(sum(a)) / n; s0 = sum((float(x) - mu) ** 2 for x in a)
    pick = [
        ('%s+%s' % (ltxt(a), ltxt(b)), [float(x + y) for x, y in zip(a, b)]),
        ('%s-%s' % (ltxt(a), ltxt(b)), [float(x - y) for x, y in zip(a, b)]),
        ('%s*%s' % (ltxt(a), ltxt(b)), [float(x * y) for x, y in zip(a, b)]),
        ('%s/%s' % (ltxt(a), ltxt(pos)), [float(x / y) for x, y in zip(a, pos)]),
        ('%s*%s+%s' % (txt(s), ltxt(a), txt(s)), [float(s * x + s) for x in a]),
        ('%s/%s' % (ltxt(a), txt(s)), [float(x / s) for x in a]),
        ('%s^2' % ltxt(a), [float(x * x) for x in a]),
        ('sqrt(%s)' % ltxt(pos), [math.sqrt(x) for x in pos]),
        ('abs(%s)' % ltxt(a), [abs(float(x)) for x in a]),
        ('ln(%s)' % ltxt(pos), [math.log(x) for x in pos]),
        ('cos(%s)' % ltxt(a), [math.cos(x) for x in a]),
        ('Sum(%s)' % ltxt(a), float(sum(a))),
        ('Prod(%s)' % ltxt(a[:6]), float(np.prod([float(x) for x in a[:6]]))),
        ('Mean(%s)' % ltxt(a), float(sum(a)) / n),
        ('Mean(%s,%s)' % (ltxt(a), ltxt(pos)), m),
        ('Median(%s)' % ltxt(a), float(median(a))),
        ('Median(%s,%s)' % (ltxt(a), ltxt(pos)), float(median(a, pos))),
        ('Min(%s)' % ltxt(a), float(min(a))), ('Max(%s)' % ltxt(a), float(max(a))),
        ('Min(%s,%s)' % (ltxt(a), ltxt(b)), [float(min(x, y)) for x, y in zip(a, b)]),
        ('Max(%s,%s)' % (ltxt(a), ltxt(b)), [float(max(x, y)) for x, y in zip(a, b)]),
        ('Cuml(%s)' % ltxt(a), [float(sum(a[:k + 1])) for k in range(n)]),
        ('Percent(%s)' % ltxt(pos), [float(x * 100 / sum(pos)) for x in pos]),
        ('Augment(%s,%s)' % (ltxt(a), ltxt(b)), [float(x) for x in a + b]),
        ('Dim(Augment(%s,%s))' % (ltxt(a), ltxt(b)), 2 * n),
        ('Variance_?^2(%s,%s)' % (ltxt(a), ltxt(pos)), ss / w),
        ('StdDev_?(%s,%s)' % (ltxt(a), ltxt(pos)), math.sqrt(ss / w)),
        ('Variance(%s,%s)' % (ltxt(a), ltxt(pos)), ss / (w - 1) if w > 1 else 'ERR2'),
        ('StdDev(%s)' % ltxt(a), math.sqrt(s0 / (n - 1)) if n > 1 else 'ERR2'),
        ('Sum(Seq(x^2+%s,x,1,%d,1))' % (txt(s), n), float(sum(k * k + s for k in range(1, n + 1)))),
    ]
    line, want = rnd.choice(pick)
    cases.append(([line], want))
    if i % 6 == 0:                                   # through the variables
        k = rnd.randint(1, n); j = rnd.randint(1, 26)
        c = list(a); c[k - 1] = s
        cases.append((['%s>List%d' % (ltxt(a), j), '%s>List %d[%d]' % (txt(s), j, k), 'List%d+%s' % (j, ltxt(b))], [float(x + y) for x, y in zip(c, b)]))
        if n > 1: cases.append((['%s>List%d' % (ltxt(a), j), '?List%d' % j], [float(a[q + 1] - a[q]) for q in range(n - 1)]))
values('random', cases)

# SolveN against numpy's roots: polynomials with known, well separated roots
cases = []
for i in range(60):
    k = rnd.randint(1, 4)
    roots = sorted(rnd.sample(range(-40, 41), k))
    den = rnd.choice([1, 2, 4, 5])
    exact = [Fraction(1)]                              # the coefficients, exactly (finite decimals)
    for r in roots:
        exact = [x - Fraction(r, den) * y for x, y in zip(exact + [Fraction(0)], [Fraction(0)] + exact)]
    coef = [float(x) for x in exact]
    dec = lambda x: ('%.8f' % float(x)).rstrip('0').rstrip('.').replace('-', '~')
    expr = '+'.join('(%s)%s' % (dec(c), ('x^(%d)' % (k - j)) if k - j else '') for k in [len(exact) - 1] for j, c in enumerate(exact))
    want = sorted(float(z.real) for z in np.roots(coef) if abs(z.imag) < 1e-9)
    cases.append((['SolveN(%s)' % expr], want))
def close_roots(a, b):
    return isinstance(a, list) and len(a) == len(b) and all(abs(x - y) <= 1e-7 * max(1, abs(y)) for x, y in zip(a, b))
got = ev([c[0][0] for c in cases])
for (lines, want), g in zip(cases, got):
    check('SolveN vs numpy %s' % lines[0], close_roots(answer(g), want), 'got %r want %r' % (answer(g), want))

# ---- b. screens: the real OS ------------------------------------------------------------
def run(keys, app='calc', store=None, vanilla=True):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_APP', 'SIM_STORE'): env.pop(k, None)
    env['SIM_APP'] = app
    if vanilla: env['SIM_VANILLA'] = '1'
    if store: env['SIM_STORE'] = store
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return Image.open(io.BytesIO(r.stdout)).convert('RGB') if r.returncode == 0 and r.stdout else None

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

def diff(a, b, cursor=True, dy=0):
    if a is None or b is None: return 10 ** 6
    qa, qb = q(a), q(b)
    d = (qa != qb).any(axis=2)
    if cursor:
        ink = lambda im: np.asarray(im, dtype=np.int32).sum(axis=2) < 200
        d &= ~(cursor_mask(ink(a)) | cursor_mask(ink(b)))
    if dy:                                          # the history area alone, b moved dy rows
        d = (qa[28:188] != qb[28 + dy:188 + dy]).any(axis=2)
    return int(d.sum())

for frame, what, keys, allow in json.load(open('list_ref/index.json')):
    ref = Image.open('list_ref/' + frame).convert('RGB')
    im = run(keys)
    if allow >= 0:
        n = diff(ref, im)
        check('real %s %s' % (frame, what), n <= allow, '%d pixels' % n)
    else:
        n = min(diff(ref, im, dy=dy) for dy in range(allow, -allow + 1))
        check('real %s %s (by shape)' % (frame, what), n <= 1200, '%d pixels at the best shift' % n)

# the Catalog and the VARIABLE menu type lists without a brace key; "List " is one token
same = lambda name, a, b, expect=True: check(name, (diff(run(a), run(b), cursor=False) == 0) == expect)
CAT = 'CATALOG ' + 'DOWN ' * 12 + 'OK '
same('VARIABLE > List > List 1 = Catalog > Statistics > List, 1', 'VARIABLE UP OK OK', CAT + '2 1')
same('DEL takes "List " whole', CAT + '2 DEL 7', '7')
same('DEL after VARIABLE > List 1 leaves "List "', 'VARIABLE UP OK OK DEL 2', CAT + '2 2')
same('LEFT crosses "List " in one step', CAT + '2 1 LEFT LEFT 5 RIGHT RIGHT', '5 ' + CAT + '2 1')
same('All > Symbol route types braces too ({ } then 1)', CAT + '1 1 COMMA 2 EXE', CAT + '1 1 COMMA 2 RIGHT EXE')
same('Catalog > All > Symbol types { and } too', 'CATALOG UP OK UP OK 3 1 COMMA 2 CATALOG UP OK UP OK 4 EXE', CAT + '1 1 COMMA 2 RIGHT EXE')
same('List Ans from VARIABLE = Catalog List, Ans', CAT + '1 5 EXE VARIABLE UP OK UP OK EXE', CAT + '1 5 EXE ' + CAT + '2 ALPHA FORMAT EXE')

# ---- c. the shared store ------------------------------------------------------------------
STORE = CAT + '1 4 COMMA 5 COMMA 6 RIGHT SHIFT XTT ' + CAT + '2 1 EXE'           # {4,5,6} -> List 1
SUM = CAT + 'XTT ' + CAT + '2 1 EXE'                                           # Sum(List 1)
with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b, tempfile.TemporaryDirectory() as c:
    run(STORE + ' AC OK HOME', store=a)                 # Calculate stores it (and empties its history)
    run('RIGHT LEFT 4 EXE 5 EXE 6 EXE UP UP UP HOME', 'stat', store=b)      # Statistics' List Editor types it (SAVE1: its cell is kept, as the real OS does: back to row 1)
    in_stat = run('', 'stat', store=a)
    check('stored in Calculate, seen in the List Editor', diff(in_stat, run('', 'stat', store=b), cursor=False) == 0)
    check('... and the editor is not empty', diff(in_stat, run('', 'stat', store=c), cursor=False) > 0)
    sum_a = run(SUM, store=a)
    check('typed in the List Editor, read in Calculate', diff(sum_a, run(SUM, store=b), cursor=False) == 0)
    check('... and Sum(List 1) is 15', diff(sum_a, run(STORE + ' AC OK ' + SUM), cursor=False) == 0)
    run('RIGHT LEFT 9 EXE HOME', 'stat', store=b)       # the editor changes it: Calculate sees the change
    check('changed in the List Editor, seen in Calculate', diff(sum_a, run(SUM, store=b), cursor=False) > 0)
    run('9 SHIFT XTT ' + CAT + '2 1 SHIFT 4 2 SHIFT 5 EXE AC OK HOME', store=a)       # 9 -> List 1[2]
    run(CAT + '1 4 COMMA 9 COMMA 6 RIGHT SHIFT XTT ' + CAT + '2 1 EXE AC OK HOME', store=c)
    check('an element stored in Calculate, seen in the List Editor', diff(run('', 'stat', store=a), run('', 'stat', store=c), cursor=False) == 0)

print('passed %d of %d' % (good, tot))
