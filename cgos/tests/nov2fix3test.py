"""NOV2FIX3: coordinate geometry from the question's words, and search phrases (AQA 7357/1 June 2022 Q8a(i), Q8a(ii);
June 2023 Q9a; critique nov2). The novice's paths from HOME (SIM_APP=os, + on, angle Degree: the sim's default),
answers and method lines read with SIM_TEXTLOG/SIM_MATHLOG; the Working (TOOLS EXE on the Result) as its WORK lines.
Search words are typed as letter keys (A=XTT ... Z=0, space=DOT).
    python3 tests/nov2fix3test.py [-v]
Prints 'passed N of M'."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info if not ok else ''))

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\x87', '-'), ('\\xb9', '/'), ('\\x86', '√'), ('\\xe6\\xbb', '∫')]
def run(keys, vanilla=False, app='os'):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_APP=app)
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return r.stderr.decode('latin-1')
def sub(t):
    for a, b in SUB: t = t.replace(a, b)
    return t
def text(log):
    """the TEXT/MATH strings drawn after the last key, each once, in order"""
    seen = []
    for l in log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4 and p[3].strip() and p[3] not in seen: seen.append(p[3])
    return sub(' | '.join(seen))
def work(log):
    return sub('\n'.join(l[5:] for l in log.splitlines() if l.startswith('WORK ')))

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper())
D = lambda n: ' DOWN' * n
W = ' TOOLS EXE'
Y = 'ALPHA MINUS'           # y
EQ = 'SHIFT LPAR'           # =

# Q8a(i), step 1: P is where L1 (5x+3y=15) meets the y-axis. Fields top to bottom: Point A, Point B empty (EXE EXE),
# Line 1 typed, EXE (to Line 2), EXE (to Execute), EXE (runs)
Q8P = '1 ' + S('y axis') + ' EXE EXE EXE 5 XTT PLUS 3 %s %s 1 5 EXE EXE EXE' % (Y, EQ)
# step 2: Q is the point on L2 (5x+3y=83) closest to P = (0, 5); Q8a(ii) PQ = k sqrt 34 from the same screen
Q8Q = '1 ' + S('closest') + ' EXE LPAR 0 COMMA 5 RPAR EXE EXE 5 XTT PLUS 3 %s %s 8 3 EXE EXE EXE' % (Y, EQ)
# both lines at once (the question gives both): parallel, the distance between them from P on L1's y-axis point
Q8B = '1 ' + S('parallel') + ' EXE EXE EXE 5 XTT PLUS 3 %s %s 1 5 EXE 5 XTT PLUS 3 %s %s 8 3 EXE EXE' % (Y, EQ, Y, EQ)
# Jun23 Q9a: A(-6, 15), B(12, 19): midpoint and the perpendicular bisector
Q9 = '1 ' + S('midpoint') + ' EXE LPAR MINUS 6 COMMA 1 5 RPAR EXE LPAR 1 2 COMMA 1 9 RPAR EXE EXE EXE EXE'
LP = '1 ' + S('line') + ' EXE '
MEET = LP + 'EXE EXE 5 XTT PLUS 3 %s %s 1 5 EXE %s %s 2 XTT MINUS 1 EXE EXE' % (Y, EQ, Y, EQ)
VERT = LP + 'LPAR 1 COMMA 2 RPAR EXE EXE XTT %s 3 EXE EXE EXE' % EQ
ONL = LP + 'LPAR 0 COMMA 5 RPAR EXE EXE 5 XTT PLUS 3 %s %s 1 5 EXE EXE EXE' % (Y, EQ)
SURD = LP + 'LPAR SQRT 2 RIGHT COMMA 1 RPAR EXE LPAR 0 COMMA 3 RPAR EXE EXE EXE EXE'
EMPTY = LP + 'EXE EXE EXE EXE EXE'
ONEPT = LP + 'LPAR 1 COMMA 2 RPAR EXE EXE EXE EXE EXE'
CURVE = LP + 'EXE EXE XTT SQUARE PLUS %s %s 3 EXE EXE EXE' % (Y, EQ)

# (name, keys, wanted in the drawn text, wanted in the Working (TOOLS EXE), not wanted in the text)
CASES = [
    ('Q8a(i) y axis: gradient, meets the y-axis at (0, 5)', Q8P, ['Lines and Points', 'Gradient=', '-(5)/(3)', 'Meets the y-axis at', '(0, 5)', 'Meets the x-axis at'], [], ['ERROR']),
    ('Q8a(i) y axis: the line x = 0 put in, on the Result', Q8P + D(10), ['Meets the y-axis where x = 0:', 'x = 0: 3y = 15, y = 5: (0, 5)', '(3, 0)'], [], []),
    ('Q8a(i) y axis: Working', Q8P + W, [], ['Rearrange as y = mx + c: y = -(5)/(3)x + 5', 'Meets the y-axis where x = 0: x = 0: 3y = 15, y = 5: (0, 5)', 'Meets the x-axis where y = 0: y = 0: 5x = 15, x = 3: (3, 0)'], []),
    ('Q8a(i) closest: Q = (10, 11), distance 2 sqrt 34', Q8Q, ['Closest point=', '(10, 11)', 'Distance=', '2√(34)'], [], ['ERROR', 'vdist']),
    ('Q8a(i) closest: perpendicular gradient 3/5 on the Result', Q8Q + D(5), ['Perpendicular gradient:', '(3)/(5)', 'The perpendicular through A:'], [], []),
    ('Q8a(i) closest: 3x-5y=-25 solved with 5x+3y=83 on the Result', Q8Q + D(9), ['3x-5y=-25', 'Solve with Line 1:', '5x+3y=83', 'x = 10, y = 11'], [], []),
    ('Q8a(ii) PQ = sqrt((10-0)^2+(11-5)^2) = sqrt 136 = 2 sqrt 34 on the Result', Q8Q + D(14), ['Distance from A to the closest point:', '√((10-0)²+(11-5)²)', '√(136)', '√(34)'], [], []),
    ('Q8a closest: Working', Q8Q + W, [], ['Gradient of Line 1: y = -(5)/(3)x + (83)/(3), m = -(5)/(3)', 'Perpendicular gradient: m = -1 / (-(5)/(3)) = (3)/(5)',
        'The perpendicular through A: y - 5 = (3)/(5)x', '3x-5y=-25', 'Solve with Line 1: 5x+3y=83', 'x = 10, y = 11', 'Closest point on the line: (10, 11)',
        'd = √((10-0)²+(11-5)²) = √(136) = 2√(34)'], []),
    ('Q8 both lines: parallel, distance between 2 sqrt 34', Q8B, ['The lines are parallel', 'Distance between them=', '2√(34)', 'Line 1: ', '5x+3y=15'], [], ['ERROR']),
    ('Q8 both lines: Working from P = (0, 5) to Q = (10, 11)', Q8B + W, [], ['Parallel (the same gradient): Gradient of both = -(5)/(3)', 'A point on Line 1 (x = 0): P = (0, 5)',
        'Solve with Line 2: 5x+3y=83', 'x = 10, y = 11', 'Distance from P to the closest point: d = √((10-0)²+(11-5)²) = √(136) = 2√(34)'], []),
    ('Jun23 Q9a midpoint: (3, 17), gradient 2/9, length 2 sqrt 85', Q9, ['Midpoint=', '(3, 17)', 'Gradient AB=', '(2)/(9)', 'Length AB=', '2√(85)', 'Line AB:'], [], ['ERROR']),
    ('Jun23 Q9a: the perpendicular bisector 9x+2y=61 in the answers', Q9 + D(4), ['Perpendicular bisector:', '9x+2y=61'], [], []),
    ('Jun23 Q9a: Working', Q9 + W, [], ['Midpoint of AB: ((-6+12)/(2), (15+19)/(2)) = (3, 17)', 'Gradient of AB: m = (19-15)/(12-(-6)) = (2)/(9)',
        'Length of AB: AB = √(18²+4²) = √(340) = 2√(85)', 'Line AB (through A): y - 15 = (2)/(9)(x + 6)', '2x-9y=-147', 'y = (2)/(9)x + (49)/(3)',
        'Perpendicular gradient: m = -1 / (2)/(9) = -(9)/(2)', 'Through the midpoint: y - 17 = -(9)/(2)(x - 3)', '9x+2y=61'], []),
    ('two lines meet at (18/11, 25/11)', MEET, ['The lines meet at', '((18)/(11), (25)/(11))'], ['Solve Line 1 and Line 2 together: 5x+3y=15', '2x-y=1', 'x = (18)/(11), y = (25)/(11)'], []),
    ('y=2x-1 typed as printed: gradient 2, (0, -1)', MEET + W, [], ['Line 2: ', '2x-y=1', 'Rearrange as y = mx + c: y = 2x - 1', 'Gradient = 2', 'x = 0: -y = 1, y = -1: (0, -1)'], []),
    ('x=3 and (1, 2): closest (3, 2), distance 2', VERT, ['Closest point=', '(3, 2)', 'Distance=', '2'], ['The line is vertical, the perpendicular horizontal: y = 2'], ['ERROR']),
    ('a point on the line says so', ONL, ['A is on Line 1', '5x+3y=15 at (0, 5): true'], [], ['Closest']),
    ('surds stay exact: (sqrt 2, 1), (0, 3)', SURD, ['((√(2))/(2), 2)', '-√(2)', '√(6)', '√(2)x+y=3'], [], ['ERROR', '.']),
    ('nothing filled: Missing Value', EMPTY, ['Missing Value', 'Fill in a point or a line'], [], []),
    ('one point alone: says what else to fill', ONEPT, ['Missing Value', 'Fill in a second point or a line'], [], []),
    ('a curve in a line field: says so', CURVE, ['A straight line in x and y, e.g. 5x+3y=15'], [], []),
]

# the search: the first result for the question's words
LINES = 'Lines and Points  Equation'
FIRST = [(q, LINES) for q in ('midpoint', 'mid point', 'coordinates', 'closest', 'nearest', 'y axis', 'x axis', 'axis', 'intercept',
         'intersects', 'meets', 'perpendicular', 'bisector', 'perpendicular bisector', 'distance', 'line', 'lines', 'parallel', 'point on')] + [
    ('equation of the tangent', 'Tangent to y=f(x)'), ('tangent to the curve', 'Tangent to y=f(x)'), ('exact area', 'Area  Equation'),
    ('small values', 'Small Angles  Expansions'), ('common difference', 'Arithmetic Series  Formula Solver'),
    ('first three terms', 'Arithmetic Series  Formula Solver'), ('ascending powers', 'Binomial  Expansions'),
    ('lies in the interval', 'Sign Change  Equation')]
# what a search no longer lists (and still lists for its own words)
NOT = [(q, ['vdist', 'vmeet', 'vpar', 'vpgram']) for q in ('closest', 'perpendicular', 'distance', 'line', 'lines', 'intersects', 'parallel', 'point on')] + [
    ('intercept', ['linmodel']), ('area', ['∫(,,)']), ('sum', ['Sum()', 'CellSum()']), ('tangent', ['Tangent, Normal']),
    ('closest', ['Distance, closest point', 'no screen yet'])]
YES = [('perpendicular vector', ['vdist()']), ('parallel vectors', ['vpar()']), ('integral', ['∫(,,)']), ('list sum', ['Sum()']),
       ('linear model', ['linmodel()']), ('tangent', ['Tangent: parametric curve'])]

def search_rows(log):
    t = log[log.find('\n', log.rfind('KEY ')) + 1:]
    rows = [l.split(' ', 3)[3] for l in t.splitlines() if l.startswith('TEXT ') and len(l.split(' ', 3)) == 4]
    return [r for r in rows if not r.startswith('Search:')]

def main():
    jobs = [(n, k, a, w, x) for n, k, a, w, x in CASES]
    with ThreadPoolExecutor(8) as ex:
        logs = list(ex.map(lambda j: run(j[1]), jobs))
        wlogs = list(ex.map(lambda j: run(j[1] + (W if j[3] and not j[1].endswith(W) else '')) if j[3] else '', jobs))
        qs = sorted({q for q, _ in FIRST} | {q for q, _ in NOT} | {q for q, _ in YES} | {'sum', 'area', 'integral', 'tangent', 'vector', 'equation', 'fully justify'})
        slog = dict(zip(qs, ex.map(lambda q: run('1 ' + S(q)), qs)))
        van = list(ex.map(lambda a: run(*a), [('UP', True, 'equation'), ('DOWN DOWN DOWN', True, 'equation'), ('CATALOG', True, 'calc'), ('CATALOG', False, 'calc'),
                                                ('DOWN DOWN DOWN DOWN DOWN DOWN DOWN EXE', False, 'equation'), ('1 ' + S('closest'), True, 'os')]))
    for (n, k, a, w, x), log, wl in zip(jobs, logs, wlogs):
        t = text(log)
        miss = [s for s in a if s not in t]
        bad = [s for s in x if s in t]
        check(n, not miss and not bad, 'missing %r unwanted %r in %r' % (miss, bad, t[:400]))
        if w:
            wk = work(wl)
            wmiss = [s for s in w if s not in wk]
            check(n + ' [Working]', not wmiss, 'missing %r in %r' % (wmiss, wk[:600]))
    for q, want in FIRST:
        rows = search_rows(slog[q])
        check('search %r: first %r' % (q, want), rows and rows[0].startswith(want), repr(rows[:4]))
    for q, nots in NOT:
        rows = [sub(r) for r in search_rows(slog[q])]
        bad = [s for s in nots if any(s in r for r in rows)]
        check('search %r: not %r' % (q, nots), rows and not bad, repr(rows[:6]))
    for q, yes in YES:
        rows = [sub(r) for r in search_rows(slog[q])]
        check('search %r: still %r' % (q, yes), all(any(r.startswith(s) for r in rows) for s in yes), repr(rows[:6]))
    # every result's description fits the popup width: none cut short with dots
    cut = {q: r for q in slog for r in search_rows(slog[q]) if '\\xe5\\x94' in r}
    check('every search row shown in full (%d searches)' % len(slog), not cut, repr(cut))
    # the tangent entry says where its screen is, in full
    t = text(run('1 ' + S('tangent') + ' EXE'))
    check('Tangent to y=f(x) EXE says where the screen is', 'Tangent to y=f(x)' in t and 'Sketch &gt; Tangent Line' in t.replace('>', '&gt;'), t)
    # + off: Casio's Equation menu and Catalog
    tv = text(van[1])
    check('+ off: Equation types are Casio\'s three', tv == 'Equation | Simultaneous | Polynomial | Solver', tv)
    check('+ off: UP wraps to Solver (no fourth type)', text(van[0]) == tv + ' | Setup' and van[0].count('Lines and Points') == 0, text(van[0]))
    tc = text(van[2])
    check('+ off: Catalog as Casio\'s', tc.startswith('Catalog | ') and 'Lines and Points' not in tc and 'Lines and Points' not in van[2], tc)
    check('+ on: Equation > Lines and Points opens its Setup', 'Point A=' in text(van[4]) and 'Line 2=' in text(van[4]), text(van[4]))
    check('+ off: no search from HOME', 'Lines and Points' not in van[5], text(van[5])[:200])
    print('nov2fix3test: passed %d of %d' % (passed, total))

main()
