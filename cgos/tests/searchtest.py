#!/usr/bin/env python3
"""G3a: search finds AQA Paper 3's words (AQA 7357/3 Jun23 Q10, Q11, and the routes to Q14(b)-Q17).
    tests/searchtest.py [-v]                  COST_SIM=path: another build
Keys from HOME as the zero-knowledge student types them: HOME, OK (Calculate), SHIFT CATALOG, the word's letters
(no ALPHA; ten are kept). The words drawn are read from SIM_TEXTLOG (no frames, so no real-OS image needed):
1. each exam word's row comes first (or is listed, or comes above a typed command), drawn in full;
2. EXE on it: the fact (Q10 pmcc, Q11 mutually exclusive, conditional) or where the screen is;
3. each route a row names, replayed from HOME: the screen is there;
4. rows that were there keep their place (STATI, COMPOS, TANGENT, BINOMIAL); + off: no search;
5. Q10's and Q11's answers worked out here (fractions, a small sample space) and found in what the screen says;
6. Jun22 Q18(c) (sums given, no data): the row's lines with the question's numbers put in give the mark scheme's
   1.73 and sqrt(2.81/39), and on random data they agree with python's statistics module.
Prints 'passed N of M'."""
import math, os, random, re, statistics, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from itertools import combinations
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
MU, SG, DIV = '\xe6\x4b', '\xe6\x51', '\xb9'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
SEARCH = lambda w: 'HOME OK SHIFT CATALOG ' + ' '.join(LETTER[c] for c in w[:10])

def run(keys, vanilla=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_APP='os', SIM_TEXTLOG='1')
    if vanilla: e['SIM_VANILLA'] = '1'
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=e)
    log = p.stderr.decode('latin-1')
    last = log[log.rfind('KEY '):] if 'KEY ' in log else log
    out = []                                # (x, y, text) drawn after the last key
    for l in last.split('\n'):
        m = re.match(r'TEXT (-?\d+) (-?\d+) (.*)$', l)
        if m:
            t = re.sub(r'\\x([0-9a-f]{2})', lambda g: chr(int(g.group(1), 16)), m.group(3))
            out.append((int(m.group(1)), int(m.group(2)), t))
    return out

rows = lambda d: [t for x, y, t in sorted(d, key=lambda r: r[1]) if x == 44 and y >= 72]   # the search list
said = lambda d: [t for x, y, t in d]

NORMAL, BINOM, HYP = 'Normal  Distribution', 'Binomial  Distribution', 'Hypothesis Test'
ONEVAR, SAMP = 'Mean, SD, quartiles  1-Variable', 'Sampling methods'
PMCC, MUTEX, GIVEN = 'Correlation r (pmcc)', 'Mutually exclusive', 'Conditional: P(A given B)'
# Jun22 Q18(c), written from the mark scheme: x-bar = sum x / n, s = root(Sxx / (n-1)), Sxx either form
XB, SUMG, SQ2, ROOT = '\xc2', '\xe5\x51', '\xe5\xc2', '\x86'
SUMS = 'Mean, SD from sums'
SUMS2 = '%s = %sx %s n,  s = %s(Sxx %s (n-1))' % (XB, SUMG, DIV, ROOT, DIV)
SUMS3 = 'Sxx = %s(x-%s)%s or %sx%s - (%sx)%s %s n' % (SUMG, XB, SQ2, SUMG, SQ2, SUMG, SQ2, DIV)
# 1. (word, row, how): 'first', 'listed', or a command's row it must be above
LIST = [
    ('CORRELATION', PMCC, 'first'), ('PMCC', PMCC, 'first'),                              # Q10
    ('MUTUALLY', MUTEX, 'first'), ('EXCLUSIVE', MUTEX, 'first'),                          # Q11
    ('SIGNIFICANCE', HYP, 'first'), ('SIGNIFICANCE', HYP, 'binomtest()  Binomial Test'),  # Q14(b), Q17
    ('HYPOTHESIS', HYP, 'first'), ('TEST', HYP, 'binomtest()  Binomial Test'), ('LEVEL', HYP, 'first'),
    ('EVIDENCE', HYP, 'first'), ('INVESTIGATE', HYP, 'first'),
    ('NORMAL', NORMAL, 'first'), ('NORMALLY', NORMAL, 'first'), ('DISTRIBUTED', NORMAL, 'first'),   # Q14, Q16
    ('DISTRIBUTION', NORMAL, 'dtable()  Discrete Table E, Var'),
    ('DEVIATION', ONEVAR, 'first'), ('DEVIATION', NORMAL, 'listed'), ('STANDARD', NORMAL, 'listed'),
    ('MEAN', ONEVAR, 'first'), ('MEAN', ONEVAR, 'meanval()  Mean Value of f'), ('SD', ONEVAR, 'first'),
    ('MEDIAN', ONEVAR, 'first'), ('QUARTILE', ONEVAR, 'first'), ('INTERQUARTILE', ONEVAR, 'first'),   # Q15(a)
    ('IQR', ONEVAR, 'first'), ('OUTLIER', ONEVAR, 'first'),
    ('SAMPLING', SAMP, 'first'), ('SAMPLE', SAMP, 'first'), ('QUOTA', SAMP, 'first'),     # Q15(c)(ii)
    ('STRATIFIED', SAMP, 'first'), ('OPPORTUNITY', SAMP, 'first'),
    ('GIVEN', GIVEN, 'first'), ('CONDITIONAL', GIVEN, 'first'),                           # Q13(b)
    ('BINOMIAL', BINOM, 'listed'), ('ASSUMPTION', BINOM, 'first'),                        # Q12(a), Q17
    # Jun22 Q18(c): the novice's words; ESTIMATE keeps trap() (Paper 1) below; MEAN, SD keep 1-Variable first
    ('ESTIMATE', SUMS, 'first'), ('ESTIMATE', 'trap()  Trapezium Rule', 'listed'), ('ESTIMATES', SUMS, 'first'),
    ('SUMMARISED', SUMS, 'first'), ('SUMMARY', SUMS, 'first'), ('SXX', SUMS, 'first'), ('UNBIASED', SUMS, 'first'),
    ('SUMS', SUMS, 'listed'), ('MEAN', SUMS, 'listed'), ('MEAN', ONEVAR, SUMS), ('SD', SUMS, 'listed'),
    # 4. rows that were there keep their place
    ('STATI', 'statpts()  Stationary Points', 'first'), ('COMPOS', 'compose()  Composite gf(x)', 'first'),
    ('TANGENT', 'Tangent, Normal  Graph Sketch', 'first'), ('BINOMIAL', 'Binomial  Expansions', 'first'),
    ('NORMAL', 'Tangent, Normal  Graph Sketch', 'listed'), ('NORMAL', 'Tangent, Normal  Param dy/dx', 'listed'),
]
# 2. (word, the row's popup lines after EXE)
POP = [
    ('PMCC', [PMCC, 'r is always between -1 and 1;', 'any other value is impossible']),
    ('EXCLUSIVE', [MUTEX, 'P(A and B) = 0', 'P(A or B) = P(A) + P(B)']),
    ('GIVEN', [GIVEN, 'P(A given B) = P(A and B)%sP(B)' % DIV, 'A, knowing that B has happened']),
    ('SIGNIFICANCE', [HYP, 'Statistics, Setup tab: top row >', 'Hypothesis Test']),
    ('OUTLIER', [ONEVAR, 'Statistics: data in List 1, then', 'Results tab: TOOLS > Comment']),
    ('NORMAL', [NORMAL, 'Distribution > Normal: %s = mean,' % MU, '%s = standard deviation' % SG]),
    ('ASSUMPTION', [BINOM, 'Distribution > Binomial', 'Assumptions: TOOLS > Conditions']),
    ('QUOTA', [SAMP, 'Statistics, List Editor: TOOLS >', 'Sampling (the last row)']),
    ('ESTIMATE', [SUMS, SUMS2, SUMS3]), ('SUMMARISED', [SUMS, SUMS2, SUMS3]),           # Jun22 Q18(c)
]
# 3. each route, from HOME (HOME 3 = Distribution, HOME 4 = Statistics, as on the HOME screen)
ROUTES = [
    ('Hypothesis Test: Statistics, Setup tab, top row', 'HOME 4 NEXTTAB OK', ['Select Type:', 'Hypothesis Test']),
    ('1-Variable: data in List 1, Results tab, TOOLS > Comment', 'HOME 4 1 EXE 2 EXE 7 EXE NEXTTAB NEXTTAB TOOLS OK',
     ['Describe']),
    ('Normal: Distribution > Normal, its mu and sigma rows', 'HOME 3 DOWN OK', ['Normal', MU, SG]),
    ('Binomial: Distribution > Binomial > TOOLS > Conditions', 'HOME 3 OK TOOLS', ['Conditions']),
    ('Sampling: Statistics, List Editor, TOOLS, the last row', 'HOME 4 TOOLS UP', ['Sampling']),
]

with ThreadPoolExecutor(16) as ex:
    words = sorted({w for w, _, _ in LIST} | {w for w, _ in POP})
    lists = dict(zip(words, ex.map(lambda w: rows(run(SEARCH(w))), words)))
    pops = list(ex.map(lambda p: said(run(SEARCH(p[0]) + ' EXE')), POP))
    routes = list(ex.map(lambda r: said(run(r[1])), ROUTES))
    off = said(run(SEARCH('NORMAL'), True))

for w, row, how in LIST:
    r = lists[w]
    if how == 'first': ok = r[:1] == [row]
    elif how == 'listed': ok = row in r
    else: ok = row in r and (how not in r or r.index(row) < r.index(how))
    check('search %s: %s %s' % (w[:10], row, how if how in ('first', 'listed') else 'above ' + how), ok, '-> %r' % r)
for (w, want), got in zip(POP, pops):
    check('search %s EXE: %s' % (w[:10], want[1]), all(l in got for l in want), '-> %r' % got)
for (name, keys, want), got in zip(ROUTES, routes):
    check('route ' + name, all(any(l in t for t in got) for l in want), '-> %r' % got)
check('+ off: SHIFT CATALOG is not search, no rows', not any(n in t for t in off for n in (NORMAL, HYP, PMCC, 'Search')), '-> %r' % off)

# 5. Q10: the options; the bounds read from the screen's line; only -6/5 (the mark scheme's answer) falls outside
q10 = [Fraction(-6, 5), Fraction(-3, 5), Fraction(0), Fraction(1)]
m = re.search(r'between (-?\d+) and (-?\d+)', ' '.join(pops[0]))
lo, hi = (int(m.group(1)), int(m.group(2))) if m else (0, 0)
check('Q10: the screen\'s rule leaves only -6/5 impossible', [v for v in q10 if not lo <= v <= hi] == [Fraction(-6, 5)],
      'bounds %r' % ((lo, hi),))
# Q11: every pair of mutually exclusive events on six equally likely outcomes; which statements always hold
S = range(6)
subsets = [set(c) for n in range(1, 6) for c in combinations(S, n)]
P = lambda E: Fraction(len(E), 6)
pairs = [(A, B) for A in subsets for B in subsets if not A & B]
tick = {'P(AuB)=P(A)xP(B)': all(P(A | B) == P(A) * P(B) for A, B in pairs),
        'P(AuB)=P(A)-P(B)': all(P(A | B) == P(A) - P(B) for A, B in pairs),
        'P(AnB)=0': all(P(A & B) == 0 for A, B in pairs), 'P(AnB)=1': all(P(A & B) == 1 for A, B in pairs)}
check('Q11: of the four statements only P(AnB)=0 always holds, and the screen says it (n = and)',
      [k for k in tick if tick[k]] == ['P(AnB)=0'] and 'P(A and B) = 0' in pops[1], repr(tick))
check('Q11: P(A or B) = P(A) + P(B) for every mutually exclusive pair',
      all(P(A | B) == P(A) + P(B) for A, B in pairs) and 'P(A or B) = P(A) + P(B)' in pops[1])
# conditional: counting outcomes of A inside B gives P(A and B)/P(B), for every pair of events
check('given: P(A given B) by counting = P(A and B) / P(B)',
      all(Fraction(len(A & B), len(B)) == P(A & B) / P(B) for A in subsets for B in subsets))

# 6. Jun22 Q18(c): the formulas as the screen says them after ESTIMATE EXE ('name = form or form', parts split by ',  ')
got = pops[[w for w, _ in POP].index('ESTIMATE')]
form = {}
for l in got:
    for part in l.split(',  '):
        if ' = ' in part: form[part.split(' = ')[0]] = part.split(' = ', 1)[1].split(' or ')
calc = lambda e: eval(e.replace(DIV, '/').replace(ROOT, 'math.sqrt'), {'math': math, 'Fraction': Fraction})
# what the student writes: the question's sum h = 69.2 for sum x, its sum (h - h-bar)^2 = 2.81 for Sxx, its 40 for n
put = lambda e: re.sub(r'\bn\b', '40', e.replace(SUMG + 'x', '69.2').replace('Sxx', '2.81'))
mean, sd = put(form.get(XB, [''])[0]), put(form.get('s', [''])[0])
check('Q18(c) B1: mean = 69.2 %s 40 = 1.73' % DIV, mean == '69.2 %s 40' % DIV and
      calc(mean.replace('69.2', 'Fraction("69.2")')) == Fraction('1.73'), '-> %r' % mean)
check('Q18(c) M1: s = %s(2.81 %s 39)' % (ROOT, DIV), sd == '%s(2.81 %s (40-1))' % (ROOT, DIV) and
      abs(calc(sd) - math.sqrt(2.81 / 39)) < 1e-12, '-> %r' % sd)
check('Q18(c) A1: s = 0.268, in the mark scheme\'s [0.265, 0.27]', sd and 0.265 <= calc(sd) <= 0.27 and
      round(calc(sd), 3) == 0.268, '-> %r' % sd)
check('Q18(c): the first Sxx form is the question\'s sum (h - h-bar)^2 written with x',
      form.get('Sxx', [''])[0] == '%s(x-%s)%s' % (SUMG, XB, SQ2), '-> %r' % form.get('Sxx'))
# on data: sum binds the term after it with its square (sum (x - x-bar)^2 = the sum of the squares)
def over(e, d, xb=None, sxx=None):
    e = e.replace(SQ2, '**2').replace(SUMG, 'S_').replace(XB, 'xb').replace(DIV, '/').replace(ROOT, 'math.sqrt')
    e = re.sub(r'S_(\([^()]*\)|x)((?:\*\*2)?)', r'sum((\1\2 for x in d), Fraction(0))', e)
    return eval(e, {'math': math, 'Fraction': Fraction, 'd': d, 'n': len(d), 'xb': xb, 'Sxx': sxx})
rnd, ok_m, ok_x, ok_s = random.Random(18), True, True, True
for _ in range(40):
    d = [Fraction(rnd.randint(100, 250), 100) for _ in range(rnd.randint(2, 60))]
    try:
        xb = over(form[XB][0], d)
        sxx = [over(f, d, xb) for f in form['Sxx']]
        ok_m &= xb == statistics.mean(d)
        ok_x &= len(sxx) == 2 and sxx[0] == sxx[1] == statistics.variance(d) * (len(d) - 1)
        ok_s &= math.isclose(over(form['s'][0], d, xb, sxx[0]), statistics.stdev(d), rel_tol=1e-12)
    except Exception: ok_m = ok_x = ok_s = False
check('data: x-bar = sum x / n is statistics.mean (40 random samples)', ok_m)
check('data: both Sxx forms are the same number, (n-1) x statistics.variance', ok_x)
check('data: s = root(Sxx / (n-1)) is statistics.stdev', ok_s)
print('passed %d of %d' % (passed, total))
