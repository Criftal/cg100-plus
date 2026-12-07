#!/usr/bin/env python3
"""NOV3FIX3: the area between a curve and a line, and the search clutter (critiques/nov3.md, AQA 7357/1 June 2021),
replayed from HOME (SIM_APP=os, + on, Degree) with a novice's keys.
- Q10b: SHIFT CATALOG "area of the shaded region" opens Equation > Area (first result). Curve y= tan²x typed as printed
  (TAN x²), From -pi/4, To pi/4, Line: Through curve at From and To -> Area=pi-2 and the lines a student writes:
  Line: y = tan(pi/4)² = 1, Rectangle: (pi/4 - (-pi/4)) x 1 = pi/2, tan²x = sec²x - 1, the integral = tan x - x,
  [tan x - x] from -pi/4 to pi/4 = 2-pi/2, Area = pi/2 - (2-pi/2) = pi-2.
- nov2 Q14b: (2x-8)ln x, 1 to 4, Line: x-axis -> 32ln 2 - 33/2 with the by-parts lines and "below the x-axis".
- Line: y= (a typed line, flat or sloped), a curve that crosses the line, a curve not at one height, + off.
- Search: every query of nov3's clutter list: the right first result, Further Maths gone (cis, cisbin, induct,
  rootpat, mdet), no category-word or mid-word matches, single letters match nothing, every row fits in full.
    python3 tests/nov3fix3test.py [-v]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
VERB = '-v' in sys.argv
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def esc(s):
    return ''.join(c if ord(c) < 0x80 else '\\x%02x' % ord(c) for c in s)

def run(keys, vanilla=False):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_FIELDLOG='1', SIM_TEXTW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return esc(r.stderr.decode('latin-1'))

def after_last_key(log):
    return log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines()

def strings(log):
    out = []
    for l in after_last_key(log):
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH', 'FIELD') and len(p) == 4 and p[3].strip(): out.append(p[3])
    return out

def work(log):
    return [l[5:] for l in log.splitlines() if l.startswith('WORK ')]

def rows(log):
    """the search's result rows (x=44), and each row's right edge"""
    out, last = [], None
    for l in after_last_key(log):
        p = l.split(' ', 3)
        if p[0] == 'TEXT' and len(p) == 4 and p[1] == '44' and not p[3].startswith('Search: '): last = [p[3], 0]; out.append(last)     # (NOV4FIX1: a long query's box can start at x=44)
        elif p[0] == 'TEXTW' and last is not None and p[1] == '44': last[1] = int(p[3]); last = None
    return out

def too_wide(log, edge=384):
    bad = []
    for l in after_last_key(log):
        p = l.split(' ')
        if p[0] in ('TEXTW', 'MATHW') and len(p) == 4 and int(p[3]) > edge: bad.append(l)
    return bad

def ordered(have, want):
    at, miss = 0, []
    for w in want:
        for i in range(at, len(have) + 1):
            if i == len(have): miss.append(w); break
            if w in have[i]: at = i + 1; break
    return miss

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return '1 SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper()) + ' '

PI, NEG, FR, SQ, X, INT, TIMES = r'\xe6O', r'\x87', r'\xb9', r'\xe5\xc2', r'\x90', r'\xe6\xbb', r'\xa9'
AREA = S('area of the shaded region') + 'EXE '                 # Equation > Area, on Curve y=
X_AXIS = 'EXE EXE EXE'                                        # Line: EXE opens its list, EXE picks x-axis; Execute
THROUGH = 'EXE DOWN DOWN EXE EXE'                            # ... Through curve at From and To; Execute
LINE_Y = 'EXE DOWN EXE '                                      # ... y=: on Line y=
# AQA 7357/1 Jun21 Q10b, the brief's keys
Q10B = AREA + 'TAN SQUARE XTT EXE MINUS SHIFT 7 FRAC 4 RIGHT EXE SHIFT 7 FRAC 4 RIGHT EXE ' + THROUGH
Q10B_LINES = ['Line: y = tan((' + PI + ')' + FR + '(4))' + SQ + ' = 1',
              'Rectangle: ((' + PI + ')' + FR + '(4) - (' + NEG + '(' + PI + ')' + FR + '(4))) ' + TIMES + ' 1 = (' + PI + ')' + FR + '(2)',
              'tan' + SQ + X + ' = sec' + SQ + X + ' - 1',
              INT + 'tan(' + X + ')' + SQ + ' dx = tan(' + X + ')-' + X,
              '[tan(' + X + ')-' + X + '] from (' + NEG + '(' + PI + ')' + FR + '(4)) to (' + PI + ')' + FR + '(4) = 2-(' + PI + ')' + FR + '(2)',
              'Area = (' + PI + ')' + FR + '(2) - (2-(' + PI + ')' + FR + '(2)) = ' + PI + '-2']
# nov2 (AQA 7357/1 Jun22) Q14b
Q14B = AREA + 'LPAR 2 XTT MINUS 8 RPAR SHIFT EXP XTT EXE 1 EXE 4 EXE ' + X_AXIS
Q14B_LINES = ['By parts: u=ln(' + X + ')', 'dv/dx=2' + X + '-8', 'du/dx=(1)' + FR + '(' + X + ')', 'v=' + X + SQ + '-8' + X,
              'F(4)-F(1)=(24-16ln(4))-(15)' + FR + '(2)', 'Negative: the region is below the x-axis, so Area=32ln(2)-(33)' + FR + '(2)']
FLAT = AREA + 'XTT SQUARE EXE 0 EXE 2 EXE ' + LINE_Y + '4 EXE EXE'              # x², 0 to 2, y=4: 16/3
SLOPE = AREA + 'XTT SQUARE EXE 0 EXE 2 EXE ' + LINE_Y + '2 XTT EXE EXE'          # x², 0 to 2, y=2x: 4/3
CROSS = AREA + 'XTT SQUARE EXE 0 EXE 2 EXE ' + LINE_Y + '1 EXE EXE'              # x², 0 to 2, y=1: crosses at 1, area 2
HEIGHT = AREA + 'XTT EXE 0 EXE 1 EXE ' + THROUGH                                 # y=x: not at one height
CROSSX = AREA + '4 XTT SIN 2 XTT RPAR EXE 0 EXE SHIFT 7 EXE ' + X_AXIS             # PFIX3's 4x sin 2x, 0 to pi: 4pi
W = ' TOOLS EXE'
EQ_TYPES = 'HOME 2 '

SCREENS = [  # (name, keys, vanilla, words drawn in order, words not drawn, Working lines in order)
    ('Q10b: "area of the shaded region" opens Area', AREA, False, ['Area', 'Curve y=', 'From=', 'To=', 'Line:', 'x-axis'], ['Line y='], []),
    ('Q10b: Area = pi-2, the lines on the Result', Q10B, False, ['Area=', PI + '-2', 'Line: y = tan(', ' = 1', 'Rectangle: ('],
     ['ERROR', 'No exact'], []),
    ('Q10b [W]: line, rectangle, identity, integral, limits, area', Q10B + W, False, ['Working: Area'], [], Q10B_LINES),
    ('Q10b: Line: shows Through curve at From and To', Q10B + ' BACK', False, ['Line:', 'Through curve at From and To'], ['Line y='], []),
    ('Q14b: Area = 32 ln 2 - 33/2, by parts under it', Q14B, False, ['Area=', '32ln(2)-(33)' + FR + '(2)', 'By parts: u=ln('], ['(' + NEG], []),
    ('Q14b [W]: by parts, the limits, below the x-axis', Q14B + W, False, [], [], Q14B_LINES),
    ('Line y=4 (flat): 16/3', FLAT, False, ['Area=', '(16)' + FR + '(3)'], ['ERROR'], []),
    ('Line y=4 (flat) [W]: the rectangle, 8 - 8/3', FLAT + W, False, ['Working: Area'], [], ['Rectangle: (2 - 0) ' + TIMES + ' 4 = 8', 'Area = 8 - (8)' + FR + '(3) = (16)' + FR + '(3)']),
    ('Line y=2x (sloped): 4/3', SLOPE, False, ['Area=', '(4)' + FR + '(3)'], ['ERROR', 'Rectangle'], []),
    ('Line y=2x (sloped) [W]: integral of (2x - x²), 4/3', SLOPE + W, False, ['Working: Area'], ['Rectangle'], ['Area = ((2' + X + '-' + X + SQ + '),0,2)', '= (4-(8)' + FR + '(3)) - 0', 'Area = (4)' + FR + '(3)']),     # NOV4FIX1: Area = ∫(top - bottom) dx
    ('Line y=1 crossed at x=1 [W]: the parts added, 2', CROSS + W, False, ['Working: Area'], ['ERROR'],
     ['Meets the line at x = 1', 'So the area is in 2 parts:', 'Area = |' + NEG + '(2)' + FR + '(3)| + (4)' + FR + '(3) = 2']),
    ('x-axis crossed (4x sin 2x, 0 to pi): 4pi', CROSSX, False, ['Area=', '4' + PI], ['ERROR'], []),
    ('x-axis crossed [W]: 4pi in 2 parts', CROSSX + W, False, ['Working: Area'], [],
     ['Crosses the x-axis at x =', 'So the area is in 2 parts:', 'Area = ' + PI + ' + |' + NEG + '3' + PI + '| = 4' + PI]),
    ('No exact integral (e^(x²), 0 to 1): a sure decimal, said so', AREA + 'EXP XTT SQUARE EXE 0 EXE 1 EXE ' + X_AXIS, False,
     ['Area=', '1.462651746', 'No exact integral: the area as a decimal'], ['ERROR'], []),
    ('Through curve, y=x from 0 to 1: says it is not at one height', HEIGHT, False, ['Not one height at From and To'], ['Area='], []),
    ('Line: y= with Line y= empty: Missing Value', AREA + 'XTT SQUARE EXE 0 EXE 2 EXE ' + LINE_Y + 'EXE EXE', False, ['Missing Value', 'Fill in Line y='], [], []),
    ('Equation list: Area before Differential Equation', EQ_TYPES + 'UP UP', False, ['Area', 'Differential Equation'], [], []),
    ('Equation list: Area opens its Setup', EQ_TYPES + 'UP UP EXE', False, ['Area', 'Curve y=', 'From=', 'To=', 'Line:'], [], []),
    ('+ off: no Area in the Equation list', EQ_TYPES + 'UP UP', True, [], ['Area', 'Differential Equation'], []),
]

# search: (query, first row, rows that must be on the first screen, rows (prefixes) never listed, only these rows)
FM = ['cis()', 'cisbin()', 'induct()', 'rootpat()', 'mdet()']
SEARCH = [
    ('area of the shaded region', 'Area  Equation', [], ['integrate()', 'parea()', 'vtri()'], ['Area  Equation']),
    ('region enclosed', 'Area  Equation', [], ['binomtest()'], ['Area  Equation']),
    ('area', 'Area  Equation', [], ['integrate()', 'parea()', r'\xe6\xbb('], None),
    ('shaded', 'Area  Equation', [], ['integrate()', 'parea()'], None),
    ('region', 'Area  Equation', [], ['integrate()', 'parea()'], None),
    ('enclosed', 'Area  Equation', [], ['integrate()', 'parea()'], None),
    ('integrate', r'integrate()  Integral \xe6\xbb', [], ['Area  Equation'], None),
    ('integral', r'integrate()  Integral \xe6\xbb', [], [], None),
    ('parametric area', 'parea()  Parametric Area', [], [], None),
    ('iterative formula', 'Fixed-Point Iteration  Equation', [], ['Arithmetic Series', 'Geometric Series'], None),
    ('parametric equations', None, ['paramdiff()  Parametric dy/dx'], ['Sign Change', 'Fixed-Point', 'Newton-Raphson', 'Lines and Points'], None),
    ('ninth term', 'Arithmetic Series  Formula Solver', [], ['Det', 'mdet()', r'r\xe5\xc2', 'Binomial'], ['Arithmetic Series  Formula Solver', 'Geometric Series  Formula Solver']),
    ('quotient rule', 'diff()  dy/dx: Differentiate', [], ['Trapezium Rule', 'cosrule', 'polydiv'], ['diff()  dy/dx: Differentiate']),
    ('sum of the first n terms', 'Arithmetic Series  Formula Solver', [], FM, None),
    ('arithmetic series', 'Arithmetic Series  Formula Solver', [], FM, None),
    ('sum to infinity', 'Geometric Series  Formula Solver', [], FM, None),
    ('term', None, [], ['Det', 'mdet()', r'r\xe5\xc2'], None),
    ('x axis', 'Lines and Points  Equation', [], [r'x\xa5', 'x1InvN', 'x2InvN'], None),
    ('gradient of c', 'paramdiff()  Parametric dy/dx', ['Tangent: parametric curve'], ['cot()', 'cosec()', 'compsq()'], None),
    ('solve in the interval', 'Trig Solve  Equation', [], ['trigsolve()'], None),
    ('show that a root lies in the interval', 'Sign Change  Equation', [], [], None),
    ('dy', 'diff()  dy/dx: Differentiate', [], [], None),
    ('equation of the tangent', 'Tangent to y=f(x)', [], [], None),
    ('stationary points', 'statpts()  Stationary Points', [], [], None),
    ('cis', None, [], FM, None),
    ('mdet', None, [], FM, None),
    ('rootpat', None, [], FM, None),
    ('induct', None, [], FM, None),
]

with ThreadPoolExecutor(16) as ex:
    res_s = list(ex.map(lambda c: run(c[1], c[2]), SCREENS))
    res_q = list(ex.map(lambda c: run(S(c[0])), SEARCH))

for (name, keys, van, want, bad, wl), log in zip(SCREENS, res_s):
    have = strings(log)
    miss = ordered(have, want)
    found = [b for b in bad if any(b in h for h in have)]
    wmiss = ordered(work(log), wl) if wl else []
    check(name, not miss and not found and not wmiss,
          ('missing %s' % miss if miss else '') + (' drawn %s' % found if found else '') + (' Working missing %s' % wmiss if wmiss else ''))
    if not van and want: check(name + ': fits', not too_wide(log), str(too_wide(log)[:3]))

for (q, first, want, never, only), log in zip(SEARCH, res_q):
    r = rows(log)
    names = [n for n, w in r]
    ok = (first is None or (names and names[0] == first)) and all(w in names for w in want) \
         and not any(n.startswith(b) for n in names for b in never) and (only is None or names == only)
    check('search "%s"' % q, ok, '-> %s' % names)
    check('search "%s": each row in full' % q, all(w <= 344 for n, w in r), str([(n, w) for n, w in r if w > 344]))

print('passed %d of %d' % (passed, total))
