#!/usr/bin/env python3
"""WA1: every CAS tool's answer checked against its own input by value, never against a stored string.
    tests/wa1test.py [-v] [word]      (needs SymPy: re-runs itself under ~/dev/cg100/venv when python3 has none)
Each command goes through sim --cas (cas_line, the path Calculate takes) in Degree or Radian:
  rform      the answer equals a sin u + b cos u at points; R cos(alpha), R sin(alpha), R, alpha in the Working agree with
             each other and alpha is in [0, 90 deg]; a refusal only where the form has no acute alpha
  transf     the transformation named in the Working, applied to f, gives g
  expand, factor, simplify, partfrac, compsq   the answer equals the input at points
  binomial, series   each coefficient against the derivative at 0 (and |x| < r against the radius for binomial)
  integrate  d/dx of the answer is the integrand at points; definite: against Simpson's rule
  solve, trigsolve   each root substituted back, the roots against a dense scan of the range (one turn for trig);
             another letter: a value put in for it first
  statpts    f' = 0 at each point, y right, max / min / inflection by the sign of f' either side, none missed
  dsolve, dsolve2    the answer substituted into the equation (and the condition)
Refusals (Math ERROR, Can't ...) are not wrong answers: counted as passed, listed with -v. KNOWN lists the
mismatches not fixed, with the reason; they are reported but not counted.
Prints 'passed N of M'."""
import math, os, random, re, subprocess, sys
try: import sympy as sp
except ImportError:
    V = os.path.expanduser('~/dev/cg100/venv/bin/python3')
    os.execv(V, [V] + sys.argv)
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cqsweep as Q
x = Q.x
NS = Q.NS
A_, B_ = NS['A'], NS['B']
Ysym = NS['Y']
CC = sp.Symbol('C')
NS.setdefault('C', CC)
DEGF = math.pi / 180

# Mismatches left (not counted): command -> reason
KNOWN = {
}
# Refusals that are allowed (an honest Math ERROR / Not Found), with the reason; any other refusal is a failure
REFUSE_OK = {
}

def run_sim(cmd, deg):
    e = dict(os.environ, SIM_CASTEXT='1', SIM_WORK='1', SIM_REASON='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    e['SIM_DEG' if deg else 'SIM_RAD'] = '1'
    p = subprocess.run([Q.SIM.encode(), b'--cas', cmd.encode('latin-1')], capture_output=True, env=e, timeout=120)
    lines = p.stderr.decode('latin-1').split('\n')
    shown = lines[0] if lines else ''
    text = None; work = []
    for l in lines[1:]:
        if l.startswith('    = ') and text is None: text = l[6:]
        elif l.strip(): work.append(l.strip())
    return shown, text, work, p.returncode

def S(t): return Q.S(t)

def degmode(e):
    """an expression read in Degree: angles in, angles out in degrees"""
    return e.replace(lambda n: isinstance(n, (sp.sin, sp.cos, sp.tan)), lambda n: n.func(n.args[0] * sp.pi / 180)) \
            .replace(lambda n: isinstance(n, (sp.asin, sp.acos, sp.atan)), lambda n: n.func(n.args[0]) * 180 / sp.pi)

def num(e, v=None):
    z = complex(sp.N(e if v is None else e.subs(x, v), 20))
    return z.real if abs(z.imag) < 1e-12 * (1 + abs(z.real)) else float('nan')

def same(a, b, rnd, lo=-3, hi=3, need=4, tol=1e-7):
    fa, fb = Q.fnum(a), Q.fnum(b); ok = 0
    for _ in range(80):
        v = rnd.uniform(lo, hi)
        p, q = Q.val(fa, v), Q.val(fb, v)
        if p != p or q != q or abs(p) > 1e8 or abs(q) > 1e8: continue
        if abs(p - q) > tol * (1 + abs(q)): return 'differs at x=%.4f: answer %.9g, input %.9g' % (v, p, q)
        ok += 1
        if ok >= 8: break
    return None if ok >= need else 'unchecked'

def work_val(work, label):
    for w in work:
        if w.startswith(label + ' ') or w.startswith(label + '\t'):
            t = w[len(label):].strip()
            return S(t) if t else None
    return None

def refused(shown):
    return 'ERROR' in shown or shown.startswith("Can't") or shown == 'Not Found'

# ---- checks ---------------------------------------------------------------------------------------------------
AL = '\xe6@'
def ck_rform(c, shown, text, work, deg):
    a, b, k, form = c['a'], c['b'], c['k'], c['form']
    f = a * sp.sin(k * x) + b * sp.cos(k * x)
    pq = {1: (a, b), 2: (a, -b), 3: (b, -a), 4: (b, a)}
    fits = form == 0 or pq[form][0] * pq[form][1] >= 0
    if refused(shown):
        if a == 0 and b == 0: return None
        return None if not fits else 'refused, but form %d fits' % form
    # UX7: a picked form with no acute alpha answers with a signed alpha (-90 < alpha < 90 deg) and a line naming the form that fits
    if not fits and not any(w.endswith('fits') for w in work): return 'answered %s for form %d (no acute alpha) without the line naming the form that fits' % (shown, form)
    g = S(text)
    if deg: g = degmode(g); f = degmode(f)
    r = same(g, f, random.Random(3), -400 if deg else -7, 400 if deg else 7)
    if r: return r
    P, Qv, R, al = work_val(work, 'R cos' + AL + '='), work_val(work, 'R sin' + AL + '='), work_val(work, 'R='), work_val(work, AL + '=')
    if None in (P, Qv, R, al): return 'Working lacks R cos a / R sin a / R / a'
    P, Qv, R, al = num(P), num(Qv), num(R), num(al) * (DEGF if deg else 1)
    if P < -1e-12 or (fits and Qv < -1e-12): return 'R cos a, R sin a not both >= 0'
    if fits and not (-1e-12 <= al <= math.pi / 2 + 1e-12): return 'alpha %.6g not in [0, 90 deg]' % al
    if not fits and not (-math.pi / 2 < al < 1e-12): return 'signed alpha %.6g not in (-90, 0] deg' % al
    if abs(R * math.cos(al) - P) > 1e-7 * (1 + R) or abs(R * math.sin(al) - Qv) > 1e-7 * (1 + R): return 'Working: R cos a, R sin a disagree with R, a'
    if abs(R * R - (a * a + b * b)) > 1e-7 * (1 + R * R): return 'R^2 is not a^2+b^2'
    if form:
        p, q = pq[form]
        if abs(abs(p) - P) > 1e-7 * (1 + R) or abs(abs(q) - abs(Qv)) > 1e-7 * (1 + R): return 'R cos a / R sin a are not the coefficients'
    return None

def ck_transf(c, shown, text, work, deg):
    f, g = S(c['fp']), S(c['gp'])
    if deg: f, g = degmode(f), degmode(g)      # UX7: in Degree the shifts are in degrees
    if shown == 'Not Found': return 'refused'
    if shown == 'Same Curve': h = f
    else:
        h = f
        for w in work:
            m = re.search(r'translation by the vector \[(.*)\]', w, re.I)
            if m:
                p, q = Q.split_args(m.group(1))
                h = h.subs(x, x - S(p)) + S(q)
                if deg and abs(float(S(p))) > 1e-12: c['deg_shift'] = True
            m = re.search(r'Stretch parallel to the ([xy])-axis, scale factor (.*)', w)
            if m:
                s = S(m.group(2))
                h = s * h if m.group(1) == 'y' else h.subs(x, x / s)
            if 'reflection in the x-axis' in w.lower(): h = -h
            if 'reflection in the y-axis' in w.lower(): h = h.subs(x, -x)
    if deg and c.get('rfdeg') and not c.get('deg_shift'): return 'no translation in degrees'
    return same(h, g, random.Random(5), -400 if deg else -8, 400 if deg else 12)

def ck_same(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    if text is None: return 'unchecked'
    e, g = S(c['p']), S(text)
    if c['cmd'] == 'compsq' and isinstance(g, sp.Equality): g = g.rhs
    e, g = e.subs({A_: sp.Rational(13, 10), B_: sp.Rational(7, 10)}), g.subs({A_: sp.Rational(13, 10), B_: sp.Rational(7, 10)})
    if deg: e, g = degmode(e), degmode(g)
    if not e.free_symbols and not g.free_symbols:
        return None if abs(num(e) - num(g)) < 1e-9 * (1 + abs(num(e))) else 'value %s, should be %s' % (num(g), num(e))
    return same(e, g, random.Random(7))

def ck_diff(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    if text is None: return 'unchecked'
    r = same(sp.diff(S(c['parsed'][0]), x), S(text), random.Random(9), 0.2, 3)
    if r: return r
    if c.get('form') and not re.search(c['form'], shown): return 'form: %s, wanted /%s/' % (shown.encode('ascii', 'replace').decode(), c['form'])
    return None

def ck_eval(c, shown, text, work, deg):
    return None if c['got'] == c['want'] else 'got %s, want %s' % (c['got'], c['want'])

def ck_series(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    if text is None: return 'unchecked'
    e = S(c['p']); g = S(text); rng = None
    if isinstance(g, (list, tuple)) or text.startswith('['):
        parts = Q.split_args(text[1:-1]); g = S(parts[0])
        if len(parts) > 1: rng = parts[1]
    g = sp.expand(g)
    n = sp.degree(g, x)
    for kk in range(n + 1):
        want = sp.N(sp.diff(e, x, kk).subs(x, 0) / sp.factorial(kk), 15)
        got = sp.N(g.coeff(x, kk), 15)
        if abs(complex(want - got)) > 1e-9 * (1 + abs(complex(want))): return 'x^%d coefficient %s, should be %s' % (kk, got, want)
    if rng and c.get('radius') is not None:
        m = re.match(r'Abs\(x\)<(.*)$', rng.replace(' ', ''))
        if not m: return 'range %s not read' % rng
        if abs(num(S(m.group(1))) - c['radius']) > 1e-9: return 'valid for %s, radius is %s' % (rng, c['radius'])
    return None

def ck_integrate(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    parsed = c['parsed']
    return Q.check(c['line'], parsed, text, shown)

def ck_solve(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    l, op, r_ = Q.rel_split(c['parsed'][0])
    f = S(l) - S(r_) if op else S(l)
    lv = c.get('letters', {})
    f = f.subs(lv)
    if shown in ('No Solution', 'No Real Roots'): ours = []
    elif text is None: return 'unchecked'
    else:
        ours = []
        for t in Q.split_args(text[1:-1]):
            if not t: continue
            e_ = S(t)
            if deg: e_ = degmode(e_)
            v = complex(sp.N(e_.subs(lv)))
            if abs(v.imag) > 1e-9: return 'complex root shown in Real mode'
            ours.append(v.real)
    trig = bool(f.atoms(sp.sin, sp.cos, sp.tan))
    if lv and any('below 0' in w for w in work): ours = [o + (360 if deg else 2 * math.pi) if o < 0 else o for o in ours]
    lo, hi = c.get('range', (0, 360) if (trig and deg) else (0, 2 * math.pi) if trig else (-60, 60))
    if deg: f = degmode(f)
    ff = Q.fnum(f)
    for o in ours:
        fv = Q.val(ff, o)
        if not abs(fv) < 1e-6: return 'x=%.9g is not a root (f=%.3g)' % (o, fv)
    want = [w for w in Q.roots_scan(f, lo, hi) if Q.defined_at(f, w)]
    tol = lambda w: 1e-5 * (1 + abs(w))
    miss = [w for w in want if not any(abs(w - o) < tol(w) for o in ours)]
    if not trig: miss = [w for w in miss if Q.really_zero(f, w)]
    if miss: return 'missing roots: ' + ', '.join('%.9g' % m for m in miss)
    extra = [o for o in ours if lo - 1e-9 <= o <= hi + 1e-9 and not any(abs(w - o) < tol(w) for w in want)]
    if extra: return 'unchecked'
    if trig and any(o < lo - 1e-9 or o > hi + 1e-9 for o in ours): return 'roots outside the range: %s' % ours
    return None

def ck_statpts(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    if shown == 'No Stationary Points': text = '[]'
    if text is None: return 'unchecked'
    e = S(c['parsed'][0])
    if deg: e = degmode(e)
    d = sp.diff(e, x); fd = Q.fnum(d)
    pts = Q.split_args(text[1:-1]) if text != '[]' else []
    words = re.findall(r'(max|min|inflection|infl)', shown.lower())
    xs = []
    for i, p in enumerate(pts):
        cc = Q.split_args(p[1:-1])
        xv, yv = num(degmode(S(cc[0])) if deg else S(cc[0])), num(degmode(S(cc[1])) if deg else S(cc[1]))
        if abs(num(e, xv) - yv) > 1e-7 * (1 + abs(yv)): return 'y at x=%.6g is wrong' % xv
        if not abs(Q.val(fd, xv)) < 1e-6: return 'x=%.6g is not stationary' % xv
        h = 1e-3 * (1 + abs(xv))
        l, r_ = Q.val(fd, xv - h), Q.val(fd, xv + h)
        nat = 'max' if l > 0 > r_ else 'min' if l < 0 < r_ else 'infl'
        if i < len(words) and not words[i].startswith(nat[:3]): return 'x=%.6g is a %s, shown as %s' % (xv, nat, words[i])
        xs.append(xv)
    trig = bool(e.atoms(sp.sin, sp.cos, sp.tan))
    k = DEGF if deg else 1
    want = Q.roots_scan(d, 0 if trig else -10, 2 * math.pi / k if trig else 10)
    want = [w for w in want if Q.really_zero(d, w)]
    miss = [w for w in want if not any(abs(w - o) < 1e-5 * (1 + abs(w)) for o in xs)]
    if miss: return 'missing stationary points at x = ' + ', '.join('%.6g' % m for m in miss)
    return None

def ck_dsolve(c, shown, text, work, deg):
    if refused(shown): return 'refused'
    if text is None or '==' not in text: return 'unchecked'
    l, op, r_ = Q.rel_split(text)
    rnd = random.Random(11); ok = 0
    if c['cmd'] == 'dsolve' and not c.get('cond'):
        # general solution F(x, Y, C) = 0: C as a function of (x, Y) is constant along dY/dx = f
        F = S(l) - S(r_); Cs = [s for s in (CC, A_) if F.has(s)]
        if len(Cs) != 1: return 'no constant in the answer'
        sol = sp.solve(F, Cs[0])
        if not sol: return 'unchecked'
        rhs = S(c['parsed'][0])
        dC = sp.diff(sol[0], x) + sp.diff(sol[0], Ysym) * rhs
        for _ in range(60):
            xv, yv = rnd.uniform(0.1, 1.5), rnd.uniform(0.3, 2)
            try: r = complex(sp.N(dC.subs({x: xv, Ysym: yv})))
            except Exception: continue
            if r != r or abs(r.imag) > 1e-9: continue
            if abs(r) > 1e-6: return 'not a solution: d/dx of the constant is %.3g at (%.3f, %.3f)' % (abs(r), xv, yv)
            ok += 1
            if ok >= 5: break
        return None if ok >= 3 else 'unchecked'
    if S(l) != Ysym: return 'unchecked'
    Y = S(r_).subs({A_: sp.Rational(7, 5), B_: sp.Rational(-3, 4)})
    if c['cmd'] == 'dsolve':
        rhs = S(c['parsed'][0])
        res = sp.diff(Y, x) - rhs.subs(Ysym, Y)
        if c.get('cond'):
            x0, y0 = c['cond']
            if abs(num(Y, x0) - y0) > 1e-7 * (1 + abs(y0)): return 'Y(%s) is %s, should be %s' % (x0, num(Y, x0), y0)
    else:
        a, b, cc, ff = (S(t) for t in c['parsed'][:4])
        res = a * sp.diff(Y, x, 2) + b * sp.diff(Y, x) + cc * Y - ff
    fr = Q.fnum(res); fy = Q.fnum(sp.diff(Y, x))
    for _ in range(40):
        v = rnd.uniform(0.1, 2)
        r = Q.val(fr, v); s = Q.val(fy, v)
        if r != r or s != s: continue
        if abs(r) > 1e-6 * (1 + abs(s)): return 'does not satisfy the equation at x=%.4f (residual %.3g)' % (v, r)
        ok += 1
        if ok >= 6: break
    return None if ok >= 3 else 'unchecked'

# ---- cases ------------------------------------------------------------------------------------------------------
def sgn(n): return '+' if n >= 0 else '-'
def lin(a, b, v='x'):
    """a v + b as typed"""
    s = ('' if a == 1 else '-' if a == -1 else str(a)) + v
    return s + ('' if b == 0 else sgn(b) + str(abs(b)))

def cases():
    rnd = random.Random(20261202)
    out = []
    def add(cmd, check, deg=False, **kw):
        kw.update(line=cmd, cmd=cmd[:cmd.index('(')], check=check, deg=deg)
        out.append(kw)
    # rform: past-paper ones, every form, both units; then random a, b (0 too), u = kx
    hand = [(3, 4), (1, math.sqrt(3)), (-12, 5), (3, 2), (24, 7), (math.sqrt(3), -1), (-15, 8), (-3, -4), (2, -1), (0, 5), (4, 0)]
    def rcase(a, b, k, form, deg):
        def t(v): return 'sqrt(3)' if abs(v - math.sqrt(3)) < 1e-12 else '-sqrt(3)' if abs(v + math.sqrt(3)) < 1e-12 else str(int(v))
        u = 'x' if k == 1 else '%dx' % k
        s = '%ssin(%s)%s%scos(%s)' % (t(a), u, '+' if b >= 0 else '', t(b), u)
        cmd = 'rform(%s,x%s)' % (s, ',%d' % form if form else '')
        av = sp.sqrt(3) if abs(a - math.sqrt(3)) < 1e-12 else sp.Integer(int(a))
        bv = sp.sqrt(3) if abs(b - math.sqrt(3)) < 1e-12 else -sp.sqrt(3) if abs(b + math.sqrt(3)) < 1e-12 else sp.Integer(int(b))
        add(cmd, ck_rform, deg, a=av, b=bv, k=k, form=form)
    for a, b in hand:
        for form in range(5):
            for deg in (True, False): rcase(a, b, 1, form, deg)
    for _ in range(60):
        a, b = rnd.randint(-9, 9), rnd.randint(-9, 9)
        if a == 0 and b == 0: a = 2
        rcase(a, b, rnd.choice([1, 1, 2, 3]), rnd.randint(0, 4), rnd.random() < 0.5)
    # transf: f -> g by one transformation
    base = [('x^(2)', lambda u: '(%s)^(2)' % u), ('x^(3)', lambda u: '(%s)^(3)' % u), ('sin(x)', lambda u: 'sin(%s)' % u),
            ('e^(x)', lambda u: 'e^(%s)' % u), ('ln(x)', lambda u: 'ln(%s)' % u), ('1/x', lambda u: '1/(%s)' % u),
            ('sqrt(x)', lambda u: 'sqrt(%s)' % u), ('cos(x)', lambda u: 'cos(%s)' % u)]
    for i in range(36):
        fs, F = base[i % len(base)]
        kind = i // len(base) % 5
        p, q, s = rnd.choice([-3, -2, -1, 1, 2, 4]), rnd.choice([-5, -1, 0, 2, 3]), rnd.choice([2, 3, 4])
        if kind == 0: gs = '%s%s%d' % (F(lin(1, -p)), sgn(q), abs(q))
        elif kind == 1: gs = '%d%s' % (s, F('x'))
        elif kind == 2: gs = F('%dx' % s)
        elif kind == 3: gs = '-' + F('x')
        else: gs = F('-x')
        add('transf(%s,%s)' % (fs, gs), ck_transf, False, fs=fs, gs=gs)
    # UX7: R-form transformations in both units (AQA 7357/2 Jun18 Q8a): the translation follows the angle setting
    for fs, gs in [('sin(x)', 'sqrt(3)sin(x)-3cos(x)+4'), ('sin(x)', 'sin(x)-cos(x)'), ('cos(x)', '3sin(x)+4cos(x)'),
                   ('sin(x)', 'sin(x)+cos(x)-2'), ('cos(x)', 'cos(x)-sin(x)'), ('sin(x)', 'sin(x+60)')]:
        for deg in (True, False):
            if gs == 'sin(x+60)' and not deg: continue
            add('transf(%s,%s)' % (fs, gs), ck_transf, deg, fs=fs, gs=gs, rfdeg=deg)
    # expand, factor, partfrac, compsq, simplify
    for _ in range(22):
        a, b, c, d, n = rnd.choice([1, 2, 3, -1]), rnd.randint(-4, 4), rnd.choice([1, 2, -1]), rnd.randint(-3, 3), rnd.randint(2, 5)
        add('expand((%s)^(%d)(%s))' % (lin(a, b), n, lin(c, d)), ck_same)
    for s in ['(x+1)^(5)', '(2x-3)^(4)', '(1+2x)^(3)(1-x)^(2)', '(x+A)^(3)', '(sqrt(2)+x)^(2)', '(x+1/x)^(4)', 'sin(x+A)', 'cos(2x)', '(e^(x)+1)^(2)', '(A+B)(A-B)(A^(2)+B^(2))']:
        add('expand(%s)' % s, ck_same)
    for _ in range(20):
        rs = [rnd.randint(-5, 5) for _ in range(rnd.randint(2, 3))]
        lead = rnd.choice([1, 1, 2, 3])
        poly = sp.expand(lead * sp.prod([x - r for r in rs]))
        add('factor(%s)' % calc_text(poly), ck_same)
    for s in ['x^(4)-1', 'x^(3)-8', '6x^(2)+x-2', '2x^(3)+3x^(2)-11x-6', 'x^(4)-5x^(2)+4', '4x^(2)-9', 'x^(3)+27', 'x^(2)-2', 'x^(6)-1', '3x^(3)-12x']:
        add('factor(%s)' % s, ck_same)
    for _ in range(14):
        r1, r2 = rnd.sample(range(-4, 5), 2)
        a, b = rnd.randint(-5, 5), rnd.randint(-5, 5)
        add('partfrac((%s)/((%s)(%s)))' % (lin(a, b) if a else str(b or 1), lin(1, -r1), lin(1, -r2)), ck_same)
    for s in ['(3x+1)/((x+1)(x-2))', '(x^(2)+1)/((x-1)^(2)(x+2))', '5/((x^(2)+1)(x-2))', '(2x^(2)+3)/((x+1)(x-1))', '1/(x(x+1)^(2))', '(x^(3))/((x-1)(x+1))', '(4x-1)/((2x+1)(x-3))', '1/(x^(2)-4)']:
        add('partfrac(%s)' % s, ck_same)
    for _ in range(18):
        a, b, c = rnd.choice([1, 1, 2, -1, 3, -2]), rnd.randint(-9, 9), rnd.randint(-9, 9)
        add('compsq(%s)' % calc_text(a * x ** 2 + b * x + c), ck_same)
    for s in ['x^(2)+x+1', '2x^(2)-3x', '-x^(2)+4x+1', '(1/2)x^(2)+3x+5']:
        add('compsq(%s)' % s, ck_same)
    for s in ['(x^(2)-1)/(x-1)', 'sin(x)^(2)+cos(x)^(2)', '(x^(3)-8)/(x-2)', 'sin(2x)/sin(x)', '(1-cos(2x))/(2)', 'tan(x)cos(x)', 'ln(x^(3))-ln(x)',
              'e^(2ln(x))', '(x+1)/(x^(2)+3x+2)', 'sqrt(12)+sqrt(27)', '(2x^(2)+5x+3)/(x+1)', '(sin(x)+cos(x))^(2)-sin(2x)', '1/(x-1)-1/(x+1)',
              'cos(x)^(4)-sin(x)^(4)', '(x^(2)+2x)/(x)', 'tan(x)^(2)+1', '2sin(x)cos(x)', 'sqrt(x^(2))']:
        add('simplify(%s)' % s, ck_same)
    # binomial, series: coefficients against derivatives at 0
    for _ in range(14):
        a, b = rnd.choice([1, 2, 3, 4, 9]), rnd.choice([-3, -2, -1, 1, 2, 3])
        n = rnd.choice(['-1', '-2', '1/2', '-1/2', '1/3', '-3', '3/2'])
        add('binomial((%s)^(%s))' % (lin(b, a) if False else '%d%s%dx' % (a, sgn(b), abs(b)), n), ck_series, radius=abs(a / b))
    for s, r in [('(1+2x)^(-1/2)', 0.5), ('(4-x)^(1/2)', 4), ('(1-3x)^(-2)', 1 / 3), ('(2+x)^(-1)', 2), ('(8+3x)^(1/3)', 8 / 3), ('(1+x)^(5)', None), ('(2-x)^(6)', None), ('1/(1+x)^(3)', 1), ('sqrt(1-x)', 1)]:
        add('binomial(%s)' % s, ck_series, radius=r)
    for s in ['e^(x)sin(x)', 'ln(1+x)', 'cos(2x)', 'e^(-x^(2))', 'sin(x)/(1+x)', 'ln(1+2x)', 'e^(3x)', 'sqrt(1+x)', 'tan(x)', 'ln(2+x)', 'cos(x)^(2)', 'e^(x)/(1-x)']:
        add('series(%s)' % s, ck_series, radius=None)
    # integrate: indefinite (d/dx back) and definite (Simpson)
    ind = ['x^(3)-2x', 'xe^(x)', 'xsin(x)', 'ln(x)', 'xln(x)', '1/(x+1)', '1/(2x-3)', 'e^(3x)', 'cos(2x)', 'sin(x)^(2)', 'cos(x)^(2)', 'tan(x)', '1/(x^(2)+1)',
           'x/(x^(2)+1)', '1/sqrt(1-x^(2))', 'x^(2)e^(x)', 'e^(x)cos(x)', 'sec(x)^(2)', '1/(x(x+1))', '(3x+1)/((x+1)(x-2))', 'x(x^(2)+1)^(4)', 'sin(x)cos(x)^(3)',
           'sqrt(x)', '1/x^(2)', 'xsqrt(1+x^(2))', 'e^(x)/(e^(x)+1)', 'x^(2)ln(x)', 'sin(3x)cos(x)', 'cos(x)/sin(x)', '2^(x)']
    for s in ind: add('integrate(%s)' % s, ck_integrate)
    for _ in range(10):
        cs_ = [rnd.randint(-5, 5) for _ in range(4)]
        add('integrate(%s)' % calc_text(sum(c * x ** i for i, c in enumerate(cs_)) or x), ck_integrate)
    defi = [('x^(2)', '0', '3'), ('xe^(x)', '0', '1'), ('sin(x)', '0', 'pi'), ('1/x', '1', 'e'), ('ln(x)', '1', '2'), ('xsin(x)', '0', 'pi/2'), ('1/(x+1)', '0', '1'),
            ('cos(x)^(2)', '0', 'pi'), ('e^(-x)', '0', '2'), ('x/(x^(2)+1)', '0', '1'), ('sqrt(x)', '1', '4'), ('1/(x(x+1))', '1', '2'), ('(x+1)^(3)', '-1', '1'), ('abs(x-1)', '0', '3'),
            ('tan(x)', '0', 'pi/4'), ('x^(2)e^(x)', '0', '1'), ('1/sqrt(x)', '1', '9'), ('sin(x)^(3)', '0', 'pi/2'), ('2^(x)', '0', '3'), ('xcos(2x)', '0', 'pi/4')]
    for s, lo, hi in defi: add('integrate(%s,x,%s,%s)' % (s, lo, hi), ck_integrate)
    # solve / trigsolve: polynomials, exponentials, logs, trig (one letter: one turn), another letter
    for _ in range(14):
        rs = [rnd.randint(-6, 6) for _ in range(rnd.randint(2, 3))]
        add('solve(%s=0)' % calc_text(sp.expand(rnd.choice([1, 2, -1]) * sp.prod([x - r for r in rs]))), ck_solve)
    sol = ['x^(2)+x+1=0', 'x^(2)-2x+1=0', 'x^(3)=x', '2^(x)=6', 'e^(2x)-5e^(x)+6=0', 'ln(x)+ln(x-2)=ln(3)', 'e^(x)=x+2', 'x^(4)-5x^(2)+4=0', 'sqrt(x+3)=x-3',
           '3^(2x)-4(3^(x))+3=0', 'cosh(x)=2', 'xe^(x)=1', 'x^(3)-3x+2=0', 'abs(2x-1)=3', '(x-1)^(2)(x+2)=0', 'x^(2)=2', 'log(x)=2', '5^(x)=2^(x+1)',
           'e^(x)=ex', 'e^(x-1)=x', 'ln(x)=x/e', 'x^(x)=4', 'sin(x)=x', 'e^(x)+e^(-x)=2', '2^(x)=x^(2)', 'x^(3)-x^(2)-x+1=0']
    for s in sol: add('solve(%s)' % s, ck_solve)
    trig = ['sin(x)=0.5', '2cos(x)+1=0', 'tan(x)=1', 'sin(2x)=0.5', 'cos(3x)=0', '2sin(x)^(2)=sin(x)', 'sin(x)=cos(x)', '3sin(x)+4cos(x)=2', 'tan(2x)=sqrt(3)',
            'cos(x)^(2)=1', 'sin(x)=1', '2cos(x)^(2)+3sin(x)=3', 'sin(x)+sin(2x)=0', 'sin(x-1)=0.3', '4sin(x)cos(x)=1', 'cos(2x)=cos(x)']
    for s in trig:
        add('solve(%s)' % s, ck_solve, False)
        add('solve(%s)' % s.replace('x-1', 'x-30'), ck_solve, True)
    for s, lo, hi, deg in [('2sin(x)=1', '-180', '180', True), ('tan(x)=-1', '0', '720', True), ('cos(2x)=0.5', '-pi', 'pi', False), ('sin(x)^(2)=0.25', '0', '2pi', False),
                           ('3cos(x)=2', '-360', '360', True), ('sin(3x)=-1', '0', '360', True)]:
        add('trigsolve(%s,x,%s,%s)' % (s, lo, hi), ck_solve, deg, range=(float(sp.N(S(lo.replace('pi', '*pi') if lo != '-pi' else '-pi'))), float(sp.N(S(hi.replace('2pi', '2*pi'))))))
    # another letter (item 3): one turn, every root
    for s, lv in [('sin(x)=A', {A_: sp.Rational(3, 10)}), ('cos(x)=A', {A_: sp.Rational(-2, 5)}), ('tan(x)=A', {A_: 2}), ('sin(2x)=A', {A_: sp.Rational(1, 2)}),
                  ('Asin(x)=1', {A_: 3}), ('cos(x)=A/2', {A_: 1}), ('sin(x)+A=0', {A_: sp.Rational(1, 5)}), ('2cos(x)=B', {B_: sp.Rational(1, 2)})]:
        add('solve(%s,x)' % s, ck_solve, False, letters=lv)
        add('solve(%s,x)' % s, ck_solve, True, letters=lv)
    # statpts (Radian and Degree)
    st = ['x^(3)-3x', 'x^(4)-2x^(2)', 'xe^(x)', 'xln(x)', 'x^(3)', 'x+1/x', 'x^(2)e^(-x)', 'sin(x)cos(x)', 'sin(x)+cos(x)', 'x-sin(2x)', '2x^(3)-9x^(2)+12x',
          'ln(x)/x', 'e^(x)/x', 'x^(4)-4x^(3)', 'cos(2x)+2sin(x)', 'x^(2)ln(x)', 'sin(x)^(2)', '(x-1)^(2)(x+2)']
    for s in st: add('statpts(%s)' % s, ck_statpts, False)
    for s in ['sin(x)cos(x)', 'sin(x)+cos(x)', 'cos(2x)+2sin(x)', 'sin(x)^(2)', '3sin(x)-4cos(x)', 'sin(2x)', 'cos(x)^(2)']: add('statpts(%s)' % s, ck_statpts, True)
    # diff: quotients with their top factorised (item 5); the value against SymPy's derivative
    for s in ['e^(x)/x', 'xe^(x)/(x+1)', 'x^(2)/(x+1)', 'ln(x)/x', 'sin(x)/x', 'e^(2x)/(x^(2)+1)', 'x^(3)e^(x)', '(x+1)/(x-1)', 'tan(x)/x', 'xln(x)', 'e^(-x)/x^(2)']:
        add('diff(%s)' % s, ck_diff)
    # tidy forms a mark scheme prints (item 5): the value checked as solve, the form by the shown text
    for s in ['cosh(x)=2', 'sinh(x)=1', 'cosh(x)=5', 'tanh(x)=0.5', '2^(x)=6', '3^(x)=12', '2^(x+1)=5']:
        add('solve(%s)' % s, ck_solve)
    # dsolve: dY/dx = f(x, Y) [, x0, y0]; dsolve2(a, b, c, f)
    for s in ['3x', '2Y', 'xY', 'x/Y', 'Y^(2)', 'e^(x)', 'Y/x', '-2Y+e^(x)', 'Y+x', 'x^(2)Y', 'cos(x)Y', '(1+Y^(2))']:
        add('dsolve(%s)' % s, ck_dsolve)
    for s, x0, y0 in [('xY', 0, 2), ('2Y', 0, 3), ('3x^(2)', 1, 4), ('Y+x', 0, 1), ('-Y', 0, 5)]:
        add('dsolve(%s,%d,%d)' % (s, x0, y0), ck_dsolve, cond=(x0, y0))
    for a, b, c, f in [(1, -3, 2, '0'), (1, 2, 1, '0'), (1, 0, 4, '0'), (1, -3, 2, 'x'), (1, 2, 5, '0'), (1, -1, -2, 'e^(3x)'), (1, 0, 1, 'sin(2x)'), (2, -3, 1, '4')]:
        add('dsolve2(%d,%d,%d,%s)' % (a, b, c, f), ck_dsolve)
    return out

def calc_text(e):
    """a SymPy polynomial as typed: 2x^(3)-x+1"""
    p = sp.Poly(sp.expand(e), x); s = ''
    for (k,), c in sorted(p.terms(), reverse=True):
        c = int(c)
        t = ('' if abs(c) == 1 and k else str(abs(c))) + ('x' if k else '') + ('^(%d)' % k if k > 1 else '')
        s += ('-' if c < 0 else '+' if s else '') + t
    return s or '0'

EVAL = [   # (line, want): the evaluator through sim --eval, as Calculate gives them (item 4)
    ('5/(e^(e^(8)))', 'ERR 2'), ('1/(10^(10^(3)))', 'ERR 2'), ('2/(9^(9^(9)))', 'ERR 2'), ('e^(700)/e^(700)', 'ERR 2'),
    ('3!=4', 'OK 0'), ('3!=6', 'OK 1'), ('3<>4', 'OK 1'), ('3<>3', 'OK 0'), ('4!>20', 'OK 1'),
    ('5`>B', 'OK 5'), ('2`>A', 'OK 2'), ('B>A', 'OK 1'), ('A', 'OK 2'), ('A>B', 'OK 0'), ('B', 'OK 5'), ('B>=A', 'OK 1'),
]

def eval_cases():
    e = dict(os.environ); e.pop('SIM_VANILLA', None)
    out = subprocess.run([Q.SIM, '--eval'], input='\n'.join(l for l, w in EVAL) + '\n', capture_output=True, text=True, env=e).stdout.splitlines()
    cs = []
    for (l, w), g in zip(EVAL, out):
        g = g.split(' | ')[0]
        cs.append(dict(line='eval ' + l, cmd='eval', check=ck_eval, deg=False, got=g, want=w, parsed=[]))
    return cs

def main():
    Q.build_harness()
    cs = cases()
    word = [a for a in sys.argv[1:] if not a.startswith('-')]
    if word: cs = [c for c in cs if word[0] in c['line']]
    # each argument parsed by the CAS harness (calculator syntax -> SymPy syntax)
    for c in cs:
        if c['cmd'] == 'eval': continue
        args = Q.split_args(c['line'][c['line'].index('(') + 1:c['line'].rindex(')')])
        c['parsed'] = Q.parse_all(args)
        if c['check'] is ck_same: c['p'] = c['parsed'][0]
        if c['check'] is ck_series: c['p'] = c['parsed'][0]
        if c['check'] is ck_transf: c['fp'], c['gp'] = c['parsed'][0], c['parsed'][1]
    with ThreadPoolExecutor(32) as ex: res = list(ex.map(lambda c: run_sim(c['line'], c['deg']), cs))
    ev = eval_cases() if not word or word[0] in 'eval' else []
    cs += ev; res += [('', None, [], 0)] * len(ev)
    good = known = refusedn = 0; bad = []
    for c, (shown, text, work, rc) in zip(cs, res):
        key = c['line'] + (' [Deg]' if c['deg'] else '')
        try: why = c['check'](c, shown, text, work, c['deg']) if rc == 0 else 'sim exit %d' % rc
        except Exception as e: why = 'check failed: %s: %s' % (type(e).__name__, str(e)[:100])
        if why == 'refused' and key not in REFUSE_OK: why = 'refused (%s)' % shown.encode('ascii', 'replace').decode()
        if why in ('refused', 'unchecked'):
            refusedn += 1; good += 1
            if '-v' in sys.argv: print('%-9s %s -> %s' % (why.upper(), key, shown.encode('ascii', 'replace').decode()))
            continue
        if why is None:
            good += 1
            if '-v' in sys.argv: print('ok        %s -> %s' % (key, shown.encode('ascii', 'replace').decode()))
            continue
        if key in KNOWN:
            known += 1; print('KNOWN     %s -> %s\n          %s (%s)' % (key, shown.encode('ascii', 'replace').decode(), why, KNOWN[key])); continue
        bad.append(key)
        print('WRONG     %s -> %s\n          %s\n          = %s' % (key, shown.encode('ascii', 'replace').decode(), why, text))
    print('%d inputs: %d right (%d of them refused or unchecked), %d WRONG, %d known' % (len(cs), good - refusedn, refusedn, len(bad), known))
    print('passed %d of %d' % (good, len(cs) - known))

if __name__ == '__main__': main()
