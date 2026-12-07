#!/usr/bin/env python3
"""NOV3FIX2: the nov3 critique's "at P" gradients and "show that ... quotient rule" (AQA 7357/1 June 2021), replayed from
HOME (SIM_APP=os, + on, Degree) with the novice's keys, as critiques/nov3 and the brief write them.
- Q12a: diff() and gradpt() of an equation in x and y never give 0: "An equation in x and y: implicit() differentiates it".
  Search "gradient of the curve" lists implicit() first. implicit(eq, y=0): y=0: x^2=2x+8, x=4 or x=-2,
  Positive x-axis: P=(4, 0), dy/dx at (4, 0) = (2-8)/(8-4) = -3/2; the answer -3/2. No "Stationary points" line.
- Q14a: paramdiff(T^2+T, 4T^2-T^3, y=0): T=0 or T=4, T=4: x=20 (positive), dy/dt=8(4)-3(4)^2=-16, dx/dt=2(4)+1=9,
  dy/dx=-16/9. Without the extra argument both give today's results.
- Q10a: diff(tan x) by the quotient rule to sec^2(x); sec, cosec, cot the same; Show That ends on sec^2(x).
  No "Calculus: x in radians" line.
- Q7d: Fixed-Point: "x3, x4: root in 1.574<=x<=1.575".
- The hint lines and answers fit on screen (x + width <= 384).
    python3 tests/nov3fix2test.py [-v]"""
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
    return esc(r.stderr.decode('latin-1')), hashlib.md5(r.stdout).hexdigest()[:16]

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

def too_wide(log):
    bad = []
    for l in after_last_key(log):
        p = l.split(' ')
        if p[0] in ('TEXTW', 'MATHW') and len(p) == 4 and int(p[3]) > 384: bad.append(l)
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

NEG, FR, SQ, X, TM, LE = r'\x87', r'\xb9', r'\xe5\xc2', r'\x90', r'\xa9', r'\x10'
W = ' TOOLS EXE'
EQ = 'LPAR XTT PLUS ALPHA MINUS RPAR SQUARE SHIFT LPAR 4 ALPHA MINUS PLUS 2 XTT PLUS 8'      # (x+y)^2=4y+2x+8
IMPL = S('dy') + 'DOWN DOWN EXE ' + EQ                                                       # implicit( (3rd under "dy")
Q12 = IMPL + ' COMMA ALPHA MINUS SHIFT LPAR 0 EXE'                                           # , y=0
PXY = 'ALPHA DIV SQUARE PLUS ALPHA DIV COMMA 4 ALPHA DIV SQUARE MINUS ALPHA DIV POW 3 RIGHT'  # T^2+T, 4T^2-T^3
PD = S('gradient of c') + 'EXE ' + PXY
Q14 = PD + ' COMMA ALPHA MINUS SHIFT LPAR 0 EXE'
DIFFEQ = S('dy') + 'EXE ' + EQ + ' EXE'                                                      # critiques/nov3/q12a.keys, wrong turn 2
GRADPT = S('gradient of the curve') + 'DOWN DOWN DOWN DOWN EXE ' + EQ + ' COMMA MINUS 3 FRAC 2 RIGHT EXE'   # wrong turn 1
QR = S('quotient rule') + 'EXE '
Q10 = QR + 'TAN XTT COMMA XTT EXE'
SHOW = ('1 SHIFT CATALOG MUL SIN 9 3 DOT DIV SIN XTT DIV EXE SHIFT CATALOG POW MINUS EXE TAN XTT COMMA XTT EXE '
        'SHIFT CATALOG MUL SQUARE SQRT EXE SQUARE XTT EXE EXE')                              # critiques/nov3/q10a.keys, try 2
def fn(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper()) + ' EXE '
FP = ('1 SHIFT CATALOG COS DIV SQUARE 6 XTT DIV COS 2 SQUARE DOT EXP 9 6 7 1 RPAR XTT DOWN DOWN EXE SQRT XTT MINUS 1 PLUS 3 '
      'FRAC XTT RIGHT RIGHT EXE EXE 2 1 DOT 5 EXE EXE EXE')                                   # critiques/nov3/q7c.keys, last line
FP_STAIR = FP.replace('SQRT XTT MINUS 1 PLUS 3 FRAC XTT RIGHT RIGHT', 'LPAR XTT PLUS 2 RPAR DIV 3').replace('EXE EXE EXE', 'EXE 8 EXE EXE') + ' DOWN' * 6
Q12_LINES = ['y = 0: ' + X + SQ + ' = 2' + X + '+8', 'x = 4 or x = ' + NEG + '2', 'Positive x-axis: P = (4, 0)',
             'dy/dx at (4, 0) = (2-8)' + FR + '(8-4) = ' + NEG + '(3)' + FR + '(2)']
Q14_LINES = ['y = 0: ', 'T = 0 or T = 4', 'T = 0: x = 0', 'T = 4: x = 20 (positive)',
             'dy/dt = 8(4) - 3(4)' + SQ + ' = ' + NEG + '16', 'dx/dt = 2(4) + 1 = 9', 'dy/dx = (' + NEG + '16)' + FR + '(9)']
TAN_LINES = ['tan(x)=(sin(x))' + FR + '(cos(x))', 'Quotient rule: u=sin(x), v=cos(x)', 'du/dx=cos(x), dv/dx=-sin(x)',
             'dy/dx=(v du/dx - u dv/dx)/v' + SQ, '=(cos(x)' + TM + 'cos(x)-sin(x)' + TM + '(-sin(x)))' + FR + '(cos' + SQ + '(x))',
             '=(sin' + SQ + '(x)+cos' + SQ + '(x))' + FR + '(cos' + SQ + '(x))=(1)' + FR + '(cos' + SQ + '(x))', '=sec' + SQ + '(x)']
RADS = 'Calculus: x in radians'
FPLINE = r'x\xe73, x\xe74: root in 1.574' + LE + 'x' + LE + '1.575'

CASES = [
    # (name, keys, vanilla, [must show, in order], [must not show on screen], [Working lines, in order], [never in the Working])
    # Q12a wrong turns
    ('Q12a diff(equation): never 0, says implicit()', DIFFEQ, False, ['Math ERROR', 'An equation in x and y:', 'implicit() differentiates it'],
     ['Standard result', '=0'], [], ['Standard result']),
    ('Q12a diff(equation): the message fits', DIFFEQ, False, ['An equation in x and y:'], [], [], []),
    ('Q12a gradpt(equation, -3/2): says implicit() too', GRADPT, False, ['Math ERROR', 'An equation in x and y:', 'implicit() differentiates it'],
     ['the points where'], [], []),
    ('search "gradient of the curve": implicit() first', S('gradient of the curve'), False, ['implicit()  Implicit dy/dx', 'Tangent to y=f(x)'], [], [], []),
    ('search "dy": implicit() 3rd (the DOWN DOWN keys)', S('dy'), False, ['diff()', 'dsolve()', 'implicit()', 'paramdiff()'], [], [], []),
    ('search "gradient of c": paramdiff() first', S('gradient of c'), False, ['paramdiff()  Parametric dy/dx', 'Tangent: parametric curve'], ['implicit()'], [], []),
    # Q12a at
    ('Q12a hint: at, in the question\'s words, fits', IMPL + ' COMMA', False, ['at: like y=0 (meets the x-axis)'], [], [], []),
    ('Q12a implicit(eq, y=0): -3/2 and TOOLS: Working; fits', Q12, False, ['implicit(', NEG + '(3)' + FR + '(2)', 'TOOLS: Working'], ['ERROR'], [], []),
    ('Q12a [W]: y=0, x=4 or -2, positive x-axis P=(4,0), (2-8)/(8-4)=-3/2', Q12 + W, False, [], [], Q12_LINES, ['Stationary points']),
    ('Q12a [W]: the other crossing said too, (-2, 0): -3/4', Q12 + W, False, [], [],
     ['(' + NEG + '2, 0), negative x-axis: dy/dx = ' + NEG + '(3)' + FR + '(4)'], []),
    ('Q12a [W]: the differentiation lines kept before them', Q12 + W, False, [], [],
     ['Differentiate each term', 'd/dx(4Y) = 4 dy/dx', 'dy/dx = (2-2' + X + '-2Y)' + FR + '(2' + X + '+2Y-4)', 'y = 0: '], []),
    ('Q12a without at: today\'s dy/dx, no Stationary points line', IMPL + ' EXE' + W, False, [], [],
     ['dy/dx = (2-2' + X + '-2Y)' + FR + '(2' + X + '+2Y-4)'], ['Stationary points', 'y = 0']),
    ('Q12a without at: the answer as today', IMPL + ' EXE', False, ['(2-2' + X + '-2Y)' + FR + '(2' + X + '+2Y-4)', 'TOOLS: Working'], ['ERROR'], [], []),
    ('implicit at the point (4,0): -3/2', IMPL + ' COMMA LPAR 4 COMMA 0 RPAR EXE', False, [NEG + '(3)' + FR + '(2)'], ['ERROR'], [], []),
    ('implicit at x=4: both points, {-3/2, -1/2}', IMPL + ' COMMA XTT SHIFT LPAR 4 EXE' + W, False, [], [],
     ['x = 4: ', 'y = 0 or y = ' + NEG + '4', 'dy/dx at (4, 0) =', 'dy/dx at (4, ' + NEG + '4) ='], ['Positive']),
    ('implicit at (1,1), not on the curve: says so', IMPL + ' COMMA LPAR 1 COMMA 1 RPAR EXE', False, ['Math ERROR', 'That point is not on the curve'], [], [], []),
    # Q14a
    ('Q14a hint: at, fits', PD + ' COMMA', False, ['at: like y=0 (meets the x-axis)'], [], [], []),
    ('Q14a paramdiff(.., y=0): -16/9, TOOLS: Working; fits', Q14, False, ['paramdiff(', NEG + '(16)' + FR + '(9)', 'TOOLS: Working'], ['ERROR'], [], []),
    ('Q14a [W]: T=0 or 4, T=4: x=20 (positive), 8(4)-3(4)^2=-16, 2(4)+1=9, -16/9', Q14 + W, False, [], [],
     ['dx/dt=2T+1', 'dy/dt=' + NEG + '3T' + SQ + '+8T'] + Q14_LINES, [RADS]),
    ('Q14a without at: today\'s (-3T^2+8T)/(2T+1)', PD + ' EXE', False, ['(' + NEG + '3T' + SQ + '+8T)' + FR + '(2T+1)', 'TOOLS: Working'], ['ERROR'], [], []),
    ('paramdiff at T=2: 8(2)-3(2)^2=4, 2(2)+1=5, 4/5', PD + ' COMMA ALPHA DIV SHIFT LPAR 2 EXE' + W, False, [], [],
     ['dy/dt = 8(2) - 3(2)' + SQ + ' = 4', 'dx/dt = 2(2) + 1 = 5', 'dy/dx = (4)' + FR + '(5)'], ['y = 0']),
    ('paramdiff at the point (6,8): T=2, 4/5', PD + ' COMMA LPAR 6 COMMA 8 RPAR EXE' + W, False, [], [], ['T = 2 gives (6, 8)', 'dy/dx = (4)' + FR + '(5)'], []),
    ('paramdiff(cos T, sin T) in Degree: no radians line', S('gradient of c') + 'EXE COS ALPHA DIV RPAR COMMA SIN ALPHA DIV RPAR EXE', False,
     ['TOOLS: Working'], [RADS, 'ERROR'], [], []),
    # Q10a
    ('Q10a diff(tan x, x): 1/cos(x)^2, no radians line', Q10, False, ['(1)' + FR + '(cos(' + X + ')' + SQ + ')', 'TOOLS: Working'], [RADS], [], []),
    ('Q10a [W]: tan=sin/cos, quotient rule, sin^2+cos^2, = sec^2(x)', Q10 + W, False, [], [], TAN_LINES, ['Standard result', RADS]),
    ('Q10a Show That: Shown', SHOW, False, ['Shown'], ['Not Equal'], [], []),
    ('Q10a Show That [W]: the quotient rule lines, ends = sec^2(x), As required', SHOW + W, False, [], [], TAN_LINES + ['As required'],
     ['Standard result', '=(1)' + FR + '(cos(' + X + ')' + SQ + ')']),
    ('diff(sec x) [W]: 1/cos x by the quotient rule to sec(x)tan(x)', QR + fn('sec') + 'XTT RPAR COMMA XTT EXE' + W, False, [], [],
     ['sec(x)=(1)' + FR + '(cos(x))', 'Quotient rule: u=1, v=cos(x)', 'du/dx=0, dv/dx=-sin(x)', '=sec(x)tan(x)'], [RADS]),
    ('diff(cosec x) [W]: 1/sin x to -cosec(x)cot(x)', QR + fn('cosec') + 'XTT RPAR COMMA XTT EXE' + W, False, [], [],
     ['cosec(x)=(1)' + FR + '(sin(x))', 'Quotient rule: u=1, v=sin(x)', '=-cosec(x)cot(x)'], [RADS]),
    ('diff(cot x) [W]: cos x/sin x to -cosec^2(x)', QR + fn('cot') + 'XTT RPAR COMMA XTT EXE' + W, False, [], [],
     ['cot(x)=(cos(x))' + FR + '(sin(x))', 'Quotient rule: u=cos(x), v=sin(x)', '=-cosec' + SQ + '(x)'], [RADS]),
    ('diff(sin x) in Degree [W]: no radians line', QR + 'SIN XTT RPAR COMMA XTT EXE' + W, False, [], [], [], [RADS, 'Calculus:']),
    ('diff(tan 2x): the chain rule as before', QR + 'TAN 2 XTT RPAR COMMA XTT EXE' + W, False, [], [], ['Chain rule: u=2' + X], ['Quotient rule']),
    # Q7d
    ('Q7d Fixed-Point (q7c keys): x3, x4: root in 1.574<=x<=1.575, on screen, fits', FP, False,
     [r'x\xe73', '1.574326976', r'x\xe74', '1.57477083', FPLINE], [], [], []),
    ('Fixed-Point staircase g=(x+2)/3, 8 steps, scrolled: x7, x8: the root 1 inside the interval', FP_STAIR, False, [r'x\xe77, x\xe78: root in 1.000' + LE + 'x' + LE + '1.001', 'staircase'], [], [], []),
    ('Fixed-Point 1 step: no interval line', FP.replace('EXE EXE EXE', 'EXE 1 EXE EXE'), False, ['1.58113883'], ['root in'], [], []),
]

def wide_rows(log):
    bad = []
    for l in after_last_key(log):
        p = l.split(' ')
        if p[0] in ('TEXTW', 'MATHW') and len(p) == 4 and int(p[2]) > 40 and int(p[1]) >= 0 and int(p[3]) > 384: bad.append(l)
    return bad

def one(c):
    log, _ = run(c[1], c[2])
    return c, log

with ThreadPoolExecutor(max_workers=8) as ex:
    for (name, keys, vanilla, want, nots, wk, wnots), log in ex.map(one, CASES):
        have = strings(log)
        miss = ordered(have, want)
        bad = [n for n in nots if any(n in h for h in have)]
        wl = work(log)
        wmiss = ordered(wl, wk) if wk else []
        wbad = [n for n in wnots if any(n in h for h in wl)]
        wide = wide_rows(log) if 'fits' in name else []
        check(name, not miss and not bad and not wmiss and not wbad and not wide,
              ('missing %s ' % miss if miss else '') + ('shows %s ' % bad if bad else '') + ('Working missing %s ' % wmiss if wmiss else '') +
              ('Working has %s ' % wbad if wbad else '') + ('too wide %s' % wide[:3] if wide else ''))

print('nov3fix2test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
