#!/usr/bin/env python3
"""nov0fix2test: the question's words lead to the right tool (critiques/nov0.md, AQA 7357/1 June 2024).
1. The novice's keys from HOME (SIM_APP=os, + on, Degree): the answer and the method lines drawn
   (SIM_TEXTLOG + SIM_MATHLOG): Q6 dy/dx (chain rule), Q14a Sign Change, Q14c(i) Fixed-Point Iteration,
   Q16 Trapezium Rule from the table's y values, Q10a Arithmetic Series in the question's words, Q12a periodic.
2. The first screen of results (5 rows) for each question word holds the right tool, first, and none of
   the entries taken out of the search.
3. No search row or query is cut off: every row of the whole list (empty query) and of every word here.
4. With + off (SIM_VANILLA=1) Casio's Catalog is unchanged: frame hashes recorded from main's build
   (NOV0_SIM=path --update records them from another build).
    python3 tests/nov0fix2test.py [-v] [--update]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('NOV0_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
UPDATE = '--update' in sys.argv
FRAMES = 'nov0fix2test_frames.txt'

LET = dict(zip('abcdefghijklmnopqrstuvwxyz', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
def S(words):
    """HOME, Calculate, SHIFT CATALOG, then the words (letters without ALPHA, DOT a space)"""
    return '1 SHIFT CATALOG ' + ' '.join('DOT' if c == ' ' else LET[c] for c in words)
def T(s):
    return ' '.join({'-': 'MINUS', ',': 'COMMA', '.': 'DOT'}.get(c, c) for c in s)

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\xe5\\xc6', '⁶'), ('\\xe5\\xc7', '⁷'), ('\\x87', '-'),
       ('\\xb9', '/'), ('\\xe5\\x94', '…'), ('\\xe5\\xd1', '1'), ('\\xe7', '')]
def sim(keys, env=None, frame=False):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_SLOW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    e.update(env or {})
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    if frame: return hashlib.md5(r.stdout).hexdigest()[:16]
    err = r.stderr.decode('latin-1').splitlines()
    return err
def last(err):
    """the strings drawn after the last key, in order, each once"""
    at = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    seen = []
    for l in err[at + 1:]:
        p = l.split(' ', 3)
        if len(p) == 4 and p[3].strip() and p[3] not in seen: seen.append(p[3])
    return seen
def tidy(t):
    for a, b in SUB: t = t.replace(a, b)
    return t
def rows(err):
    """the search's rows (x = 44) and its title line"""
    at = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    r, title = [], ''
    for l in err[at + 1:]:
        p = l.split(' ', 3)
        if len(p) == 4 and p[0] == 'TEXT':
            if p[1] == '44': r.append(tidy(p[3]))
            elif p[3].startswith('Search:'): title = tidy(p[3])
    return title, r

YS = '-3,-2.943,-2.752,-2.353,-1.572,0'
AP_FORM = '1 SHIFT CATALOG XTT 6 COS DIV SIN 7 SQUARE DIV COS SQRT EXE MINUS 7 EXE DOWN 3 0 0 EXE 3 2 EXE'   # critiques/nov0/q10a.keys
AP = AP_FORM + ' EXE EXE EXE EXE EXE'     # NOV3FIX1: the Sum's own n and the 2nd series rows follow (EXE past them to Execute)
DIFF = '1 SHIFT CATALOG POW MINUS EXE LPAR XTT POW 3 RIGHT PLUS 5 XTT RPAR POW 7 RIGHT EXE'
TRAP = S('trapezium') + ' EXE DOWN ' + T(YS) + ' EXE 0 EXE 2 EXE EXE EXE'
FIXED = '1 SHIFT CATALOG COS DIV SQUARE 6 XTT DIV COS 2 SQUARE EXE'
SIGN = '1 SHIFT CATALOG MUL COS COMMA 8 EXE'
PATHS = [
 # name, keys, pieces the last screen must show (tidied), pieces it must not
 ('Q6 dy/dx: diff from "dy", answer', DIFF, ['7(3x²+5)(x³+5x)⁶'], ['ERROR']),
 ('Q6 dy/dx: the Working has the chain rule', DIFF + ' TOOLS 5', ['Chain rule: u=', 'du/dx=3x', 'dy/dx = dy/du × du/dx'.replace('×', '\\xa9')], []),
 ('Q6 "chain" lists diff first', S('chain'), ['diff()  dy/dx: Differentiate'], ['derates']),
 ('Q14a "sign" EXE: the Sign Change screen', SIGN, ['Sign Change', 'f(x)=', 'a=', 'b='], ['signchange(']),
 ('Q14a Sign Change: f(0), f(4), the conclusion', SIGN + ' XTT POW 3 RIGHT MINUS EXP 6 MINUS 2 XTT RIGHT EXE 0 EXE 4 EXE EXE',
  ['f(0)=-403.4287935', 'f(4)=63.86466472', 'so a root lies in 0<x<4'], ['ERROR']),
 ('Q14c(i) "iterative" EXE: the Fixed-Point screen', FIXED, ['Fixed-Point', 'g(x)=', 'Steps='], ['No Match']),
 ('Q14c(i) x2, x3, x4 from x1=4', FIXED + ' 3 MINUS 3 FRAC 2 RIGHT SHIFT EXP XTT RPAR EXE EXE DOWN EXE 4 EXE 3 EXE EXE',     # NOV1FIX2: Start as (x1) picked before the value
  ['0.9205584583', '3.12416216', '1.291250792'], ['ERROR']),
 ('Q16 "trapezium" EXE: f(x) or y values, From, To', S('trapezium') + ' EXE', ['Trapezium Rule', 'f(x)=', 'y values=', 'From=', 'To=', 'Strips='], []),
 ('Q16 table: h, the values put in, the estimate, the area', TRAP,
  # NOV2FIX1: the answer first (Estimate, Area), then the ordinates, h and the rule; its last line under the window
  ['Estimate=', '-4.448', 'Area=|Estimate|', 'Area=', '4.448', 'Ordinates: 6, Strips: 5', 'h=', '0.4', '0.4/2(-3+0+2(-2.943-2.752-2.353'], ['ERROR']),
 ('Q16 f(x) route: the values put in (4 s.f.)', S('trapezium') + ' EXE SQRT XTT RIGHT EXE EXE 0 EXE 1 EXE EXE EXE',
  ['h=', '0.25/2(0+1+2(0.5+0.7071+0.866))', 'Estimate='], ['ERROR']),
 # NOV3FIX1: a fact for each n (AQA Jun21 Q6a): nth term: n, nth term, Sum Sₙ, Sum Sₙ: n
 ('Q10a the fields in the question\'s words', AP_FORM, ['Arithmetic Series', 'First term a', 'Difference d', 'nth term: n', 'nth term', 'Sum S', 'Sum S'], ['Term n', 'Sum n']),
 ('Q10a Sum=3750 with S=n/2(a+l)', AP, ['Sum', '3750', 'S=n/2(a+l)=300/2(-7+32)', '=3750'], ['Not enough']),
 ('Q10a Working: S=n/2(a+l) first', AP + ' TOOLS EXE', ['Sum of n terms: S = ', '(a + l)', '(-7 + 32)', 'S = 3750'], []),
 ('Q12a "periodic" EXE opens Recursion', S('periodic') + ' EXE', ['Type:'], ['TOOLS >', 'Behaviour of a sequence']),
]

REMOVED = ['pa  ', 'Fa  ', 'Adf  ', 'SSa  ', 'MSa  ', 'pab  ', 'Factor A', 'Factor B', 'Factor AB', 'Regression Coefficient', 'Hi-Ord',
           '[dyne]', 'Degs Mins Secs', 'Maclaurin', 'series()', 'showthat()', 'binomial()', 'smallangle()', 'signchange()',
           'fixedpt()', 'trap()', 'newton()']
WORDS = [
 # the question's word, the first row, more rows that must be on the first screen, rows that must not be there
 ('chain', 'diff()  dy/dx: Differentiate', [], ['derates()']),
 ('dy', 'diff()  dy/dx: Differentiate', [], []),
 ('dx', 'diff()  dy/dx: Differentiate', [], []),
 ('rule', 'diff()  dy/dx: Differentiate', ['Trapezium Rule  Equation'], ['derates()']),
 ('derivative', 'diff()  dy/dx: Differentiate', [], []),
 ('differentiate', 'diff()  dy/dx: Differentiate', [], []),
 ('chain rule', 'diff()  dy/dx: Differentiate', [], ['derates()']),
 ('show', 'Show That  (Start, Target)', [], []),
 ('expansion', 'Binomial  Expansions', [], ['Small Angles  Expansions']),     # NOV3FIX3: a category word ("Expansions") matches nothing
 ('small', 'Small Angles  Expansions', [], ['leastn()']),
 ('factor', 'factor()  Factorize', ['factorthm()  Factor Theorem'], []),
 ('sign', 'Sign Change  Equation', [], ['binomtest()']),
 ('change of sign', 'Sign Change  Equation', [], ['binomtest()']),
 ('iterative', 'Fixed-Point Iteration  Equation', [], []),
 ('trapezium', 'Trapezium Rule  Equation', [], []),
 ('sec', 'sec()  1/cos x', [],   # NOV0FIX1 renamed the entry (it types sec()); NOV1FIX1 merge
  ['vmeet()', 'dsolve2()', 'dsolvec()']),
 ('coefficient', 'Binomial  Expansions', [], ['binterm()  Binomial: Term in x^k']),     # NOV1FIX2: the form's Term in x^k does it
 ('periodic', 'Sequence Behaviour  Recursion', [], []),
]
# more words, only for the rows' widths: every setup screen of the search, long names
WIDTH_WORDS = [w for w, *_ in WORDS] + ['tangent', 'composite', 'range', 'closest', 'cot', 'cosec', 'parts', 'substitution',
               'arithmetic', 'geometric', 'newton', 'inverse', 'normal', 'binomial', 'random', 'cumulative', 'proof', 'vector']

# + off: Casio's Catalog (Calculate) as main's build draws it
VANILLA = ['CATALOG', 'CATALOG PGDOWN', 'CATALOG UP EXE', 'CATALOG UP EXE PGDOWN PGDOWN PGDOWN', 'CATALOG UP EXE UP',
           'CATALOG DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN EXE', 'CATALOG DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN EXE',
           'CATALOG UP UP UP EXE', 'AC 1 SHIFT CATALOG 2', 'AC 1 SHIFT CATALOG CATALOG']

def hit(x, row):
    """a removed entry in a row: a command at the row's start (sumseries() is not series()), else anywhere"""
    return row.startswith(x) if x.endswith('()') else x in row

good = tot = 0
def check(name, ok, info=''):
    global good, tot
    tot += 1
    good += bool(ok)
    if not ok: print('FAIL', name, info)
    elif VERB: print('ok  ', name)

def path(c):
    name, keys, want, bad = c
    t = ' | '.join(tidy(s) for s in last(sim(keys)))
    return name, [w for w in want if w not in t], [b for b in bad if b in t], t
def word(c):
    w, first, more, bad = c
    title, r = rows(sim(S(w)))
    return c, title, r
def widths(w):
    err = sim(S(w) + ' ' + ' '.join(['PGDOWN'] * 8))
    return w, [tidy(l.split(' ', 3)[3]) for l in err if l.startswith('TEXT ') and '\\xe5\\x94' in l]

with ThreadPoolExecutor(16) as ex:
    res_p = list(ex.map(path, PATHS))
    res_w = list(ex.map(word, WORDS))
    res_x = list(ex.map(widths, WIDTH_WORDS))
    allrows = sim('1 SHIFT CATALOG ' + ' '.join(['PGDOWN'] * 150))
    whole = ex.submit(lambda: sim(S('differentiation of a function')))
    van = list(ex.map(lambda k: sim(k, {'SIM_APP': 'calc', 'SIM_VANILLA': '1'}, frame=True), VANILLA))
    van_plain = sim('AC 1 2', {'SIM_APP': 'calc', 'SIM_VANILLA': '1'}, frame=True)

for name, miss, extra, t in res_p:
    check(name, not miss and not extra, 'missing %s, should not show %s\n    %s' % (miss, extra, t[:700]) if (miss or extra) else '')
for (w, first, more, bad), title, r in res_w:
    top = r[:5]
    check('"%s": query shown in full' % w, title == 'Search: ' + w.upper(), title)
    check('"%s": %s first' % (w, first), top[:1] == [first], '-> %s' % top)
    check('"%s": the first screen holds %s' % (w, more), all(m in top for m in more), '-> %s' % top)
    gone = [x for x in REMOVED + bad if any(hit(x, row) for row in top)]
    check('"%s": none of the removed entries' % w, not gone, '%s in %s' % (gone, top))
cut = [l for l in allrows if l.startswith('TEXT 44 ') and '\\xe5\\x94' in l]
n_all = len({l for l in allrows if l.startswith('TEXT 44 ')})
check('no row of the whole list is cut off (%d rows)' % n_all, n_all > 250 and not cut, cut[:5])
gone = sorted({x for x in REMOVED for l in allrows if l.startswith('TEXT 44 ') and hit(x, tidy(l).split(' ', 3)[3])})
check('the whole list holds none of the removed entries', not gone, gone)
for w, c in res_x:
    check('"%s": no row cut off' % w, not c, c)
t, _ = rows(whole.result())
check('a long query scrolls: its end in view', t.startswith('Search: …') and t.endswith('A FUNCTION'), t)
check('+ off: SHIFT CATALOG does nothing', van[-2] == van_plain, '')
if UPDATE:
    open(FRAMES, 'w').write(''.join('%s\t%s\n' % (h, k) for k, h in zip(VANILLA, van)))
    print('updated', FRAMES)
want = dict((k, h) for h, k in (l.rstrip('\n').split('\t', 1) for l in open(FRAMES)))
for k, h in zip(VANILLA, van):
    check('+ off: Casio\'s Catalog unchanged: %s' % k, want.get(k) == h, '%s, main %s' % (h, want.get(k)))
print('nov0fix2test passed %d of %d' % (good, tot))
sys.exit(1 if good < tot else 0)
