#!/usr/bin/env python3
"""PFIX4: curves at a point, and small things that cost a mark each (AQA 7357/1 Jun25 Q11, Q13b, Q13c, Q2, Q3).
    tests/pfix4test.py [-v] [--update]
1. sim --cas (SIM_WORK=1, SIM_CASTEXT=1): the lines a mark depends on, word for word, + on and + off (SIM_VANILLA:
   the same CAS): statpts( on a curve in x and Y (Q11: the WRONG ANSWER "No Stationary Points" is gone): implicit
   differentiation term by term, dy/dx, "dy/dx = 0: 8-2xY = 0, so y = 4/x", put into the curve, x^4 = 64, both
   roots, 2 sqrt 2 = sqrt 8, d2y/dx2 at each point and its nature; implicit( the same lines; simult( Working: the
   substituted equation as written, then x^4 = 64, then the real roots only, then the surd's other form; pcart(
   with a T range: which root and why (Q13c); logcombine( / simplify( on log_3 terms: log_3 2 (Q3).
2. Key scripts from HOME as a student types them (SIM_TEXTLOG for the words drawn; frame hashes in
   pfix4test_frames.txt, PNGs in tests/pfix4_frames/): Calculate search STATP / IMPLIC (Q11), the Working pages;
   Equation > Simultaneous (Curves) (Q11b): "Other form: 2 sqrt 2 = sqrt 8", the Working; Graph&Table Param row
   (Q13): dy/dx At T=0 with Tangent and Normal rows, Graph > TOOLS > Sketch > Tangent / Normal on the Param graph
   (cursor on T, "Line: y=..." under the graph), on a y= graph a typed X; Cartesian with For T from, to (Q13c);
   Recursion Table > TOOLS > Behaviour (Q2) and other sequences; logcombine( / simplify( typed (Q3); Casio's d/dx
   template's tangent row and Working; SHIFT CATALOG search by topic (ARITH, GEOM, SMALL, TANGENT, COT, CLOSEST,
   COMPOS): the hits, and EXE opening the form / typing 1/tan(. + off: none of the extras.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
X, NEG, DIV, SQ, CU, RT = '\x90', '\x87', '\xb9', '\xe5\xc2', '\xe5\xc3', '\x86'
LE, GE = '\x10', '\x12'
D2 = 'd%sy/dx%s' % (SQ, SQ)

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(vanilla=False, angle='deg', app=None, **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    e['SIM_DEG' if angle == 'deg' else 'SIM_RAD'] = '1'
    if app: e['SIM_APP'] = app
    e.update(kw)
    return e

# ---- 1. the CAS: lines word for word ----------------------------------------------------------------------------
def cas(cmd, vanilla=False):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(vanilla, SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

Q11 = 'x^(2)Y+4Y^(3)=8x'
IMPL = ['Differentiate each term (y terms get dy/dx)',
        'd/dx(%s%sY) = 2%sY + %s%s dy/dx' % (X, SQ, X, X, SQ), 'd/dx(4Y%s) = 12Y%s dy/dx' % (CU, SQ), 'd/dx(8%s) = 8' % X,
        '2%sY + %s%s dy/dx + 12Y%s dy/dx = 8' % (X, X, SQ, SQ),
        'dy/dx = ((8+((-2)*x*Y))*(((12*(Y**2))+(x**2))**(-1)))']
IMPL0 = IMPL[:]      # NOV3FIX2: implicit() alone: no stationary points line (nov3: nobody asked); statpts keeps it
IMPL = IMPL + ['Stationary points: dy/dx = 0: 8-2%sY = 0, so y = (4)%s(%s)' % (X, DIV, X)]
STAT = IMPL + ['Put into the curve: ((4*((4*(x**(-1)))**3))+((4*(x**(-1)))*(x**2)))==(8*x)', 'So (x**4)==64',
        'x = %s2%s(2) or x = 2%s(2)' % (NEG, RT, RT), '2%s(2) = %s(8)' % (RT, RT),
        'Differentiate again, with dy/dx = 0: %s = %s(2Y)%s(%s%s+12Y%s)' % (D2, NEG, DIV, X, SQ, SQ),
        '(%s2%s(2), %s%s(2)): %s = (%s(2))%s(16) > 0: minimum' % (NEG, RT, NEG, RT, D2, RT, DIV),
        '(2%s(2), %s(2)): %s = %s(%s(2))%s(16) < 0: maximum' % (RT, RT, D2, NEG, RT, DIV),
        'min (%s2%s(2), %s%s(2))  max (2%s(2), %s(2))' % (NEG, RT, NEG, RT, RT, RT)]
SIMQ = ['From equation 2: Y==(4*(x**(-1)))', 'Substitute: ((4*((4*(x**(-1)))**3))+((4*(x**(-1)))*(x**2)))==(8*x)',
        'So (x**4)==64', 'Solve: x = %s2%s(2) or x = 2%s(2)' % (NEG, RT, RT), '2%s(2) = %s(8)' % (RT, RT)]
PC = '4(4T+1)^(2),e^(-4T)'
CAS = [  # (name, command, vanilla, must contain, must not contain)
    ('Q11 statpts on the implicit curve: both points, their nature (was No Stationary Points)', 'statpts(%s)' % Q11, False, STAT, ['No Stationary']),
    ('Q11 statpts, + off: the same CAS', 'statpts(%s)' % Q11, True, STAT, ['No Stationary']),
    ('Q11a implicit: term by term, dy/dx, no stationary points line (NOV3FIX2)', 'implicit(%s)' % Q11, False,
     IMPL0 + ['(8-2Y%s)%s(%s%s+12Y%s)' % (X, DIV, X, SQ, SQ)], ['Treating', 'Stationary points']),
    ('statpts circle x^2+y^2=25: (0,5) max, (0,-5) min', 'statpts(x^(2)+Y^(2)=25)', False,
     ['Stationary points: dy/dx = 0: %s = 0, so x = 0' % X, 'So (Y**2)==25', 'min (0, %s5)  max (0, 5)' % NEG], []),
    ('statpts xy=4: none (y = 0 is not on the curve)', 'statpts(xY=4)', False,
     ['No Stationary Points', 'This has no solution: no stationary point here'], []),
    ('statpts y^2=x: dy/dx never 0', 'statpts(Y^(2)=x)', False, ['No Stationary Points', 'dy/dx is never 0: no stationary points'], ['ERROR']),
    ('statpts of a y= function unchanged', 'statpts(x^(3)-3x)', False, ['max (%s1, 2)  min (1, %s2)' % (NEG, NEG), 'dy/dx = 0: x = %s1 or x = 1' % NEG], ['Differentiate each term']),
    ('Q11b simult Working: substituted as written, x^4 = 64, real roots only, sqrt 8', 'simult(%s,Y=4/x)' % Q11, False, SIMQ, ['I)', '*I']),
    ('simult, + off: the same CAS', 'simult(%s,Y=4/x)' % Q11, True, SIMQ, ['*I']),
    ('simult line and parabola: So x^2-x-2 = 0', 'simult(Y=x^(2),Y=x+2)', False,
     ['Substitute: (x**2)==(2+x)', 'So ((-2)+((-1)*x)+(x**2))==0', 'Solve: x = %s1 or x = 2' % NEG], []),
    ('Q13c pcart with -1/4 <= T <= 0: the positive root and why', 'pcart(%s,-1/4,0)' % PC, False,
     ['4T+1 = (%s(X))%s(2) (positive root: 4T+1 %s 0 for %s(1)%s(4) %s T %s 0)' % (RT, DIV, GE, NEG, DIV, LE, LE), 'Y=e^(1-(%s(X))%s(2))' % (RT, DIV)], []),
    ('pcart with -1 <= T <= -1/2: the negative root', 'pcart(%s,-1,-1/2)' % PC, False,
     ['(negative root: 4T+1 %s 0 for %s1 %s T %s %s(1)%s(2))' % (LE, NEG, LE, LE, NEG, DIV), 'Y=e^((%s(X))%s(2)+1)' % (RT, DIV)], []),
    ('pcart with no range: says the range decides', 'pcart(%s)' % PC, False, ['(the positive root; the range of T decides: give For T from, to)'], []),
    ('Q3 logcombine log_3(2x) - log_3(x) = log_3 2', 'logcombine(logb(3,2x)-logb(3,x))', False,
     ['(3,2)', '= (log(2)*(log(3)**(-1)))', 'Same base: k log a = log a^k, log a + log b = log ab'], ['ERROR']),
    ('Q3 simplify does the same', 'simplify(logb(3,2x)-logb(3,x))', False, ['(3,2)', '= (log(2)*(log(3)**(-1)))'], ['ERROR']),
    ('Q3 + off: the same CAS', 'logcombine(logb(3,2x)-logb(3,x))', True, ['= (log(2)*(log(3)**(-1)))'], ['ERROR']),
    ('logcombine of ln unchanged', 'logcombine(2ln(x)-ln(x+1))', False, ['ln((%s%s)%s(%s+1))' % (X, SQ, DIV, X), 'k ln a = ln a^k, then ln a + ln b = ln ab'], []),
    ('logcombine two bases: says so', 'logcombine(logb(2,x)+logb(3,x))', False, ['No two logs of one base to combine'], []),
]
for name, cmd, van, want, bad in CAS:
    out = cas(cmd, van)
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %r in\n%s' % (miss, out)) if miss else '')

# ---- 2. key scripts from HOME ------------------------------------------------------------------------------------
def run(keys, vanilla=False, angle='deg', app=None):
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env(vanilla, angle, app, SIM_TEXTLOG='1'))
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w)
D = lambda n: 'DOWN ' * n
CALC = 'HOME 1 '
SEARCH = lambda w: CALC + 'SHIFT CATALOG ' + word(w) + ' '
CURVE = 'XTT SQUARE ALPHA MINUS PLUS 4 ALPHA MINUS POW 3 RIGHT SHIFT LPAR 8 XTT '      # x^2Y+4Y^3=8x
STATP = SEARCH('STATP') + 'EXE ' + CURVE + 'EXE '
IMPLI = SEARCH('IMPLIC') + 'EXE ' + CURVE + 'EXE '
SIMC = 'HOME 2 ' + D(4) + 'EXE ' + CURVE + 'EXE ALPHA MINUS SHIFT LPAR 4 DIV XTT EXE '   # Simultaneous (Curves): Y=4/x
PAR = 'UP EXE EXE 3 BACK DOWN 4 LPAR 4 XTT PLUS 1 RPAR SQUARE EXE EXP MINUS 4 XTT RIGHT EXE UP '   # Param row x=4(4T+1)^2, y=e^(-4T)
PDX = PAR + 'TOOLS 0 DOWN DOWN 0 EXE NEXTTAB '                                  # dy/dx, At T=0
CART = PAR + 'TOOLS 8 '                                                          # Cartesian
RANGE = 'DOWN DOWN MINUS 1 FRAC 4 EXE 0 EXE '                                     # For T from -1/4 to 0
REC = 'EXE MINUS 1 FRAC 4 RIGHT CATALOG 1 2 EXE 3 2 EXE '                         # u(n+1) = -1/4 u(n), u0 = 32
BEH = 'NEXTTAB TOOLS UP EXE'
LOGQ = 'SHIFT POW 3 RIGHT 2 XTT RIGHT MINUS SHIFT POW 3 RIGHT XTT RIGHT EXE'
DD = CALC + 'CATALOG 2 1 XTT SQUARE RIGHT 1 EXE '                                # d/dx(x^2) at x=1
SCREENS = [  # (name, keys, vanilla, angle, app, words drawn, words not drawn)
    ('Q11 statpts typed: min and max (was No Stationary Points)', STATP, False, 'deg', None, [], ['No Stationary', 'ERROR']),   # min and max are drawn as maths: the frame
    ('Q11 statpts + off: search is + on only, typed the same', CALC + 'XTT', True, 'deg', None, [], []),
    ('Q11 statpts Working page 1: term by term', STATP + 'TOOLS 5', False, 'deg', None,
     ['d/dx(%s' % X, ') = 2%sY + %s' % (X, X), 'dy/dx + 12Y', 'dy/dx = 8'], []),
    ('Q11 statpts Working page 2: dy/dx = 0, y = 4/x', STATP + 'TOOLS 5 PGDOWN', False, 'deg', None, ['Stationary points: dy/dx = 0: 8-2%sY = 0,' % X, 'so y ='], []),
    ('Q11 statpts Working page 3: into the curve, x^4 = 64, sqrt 8', STATP + 'TOOLS 5 PGDOWN PGDOWN', False, 'deg', None, ['Put into the curve:', 'So ', '=64', ' or x = 2'], []),
    ('Q11 statpts Working page 4: the nature', STATP + 'TOOLS 5 PGDOWN PGDOWN PGDOWN', False, 'deg', None, ['Differentiate again,', 'minimum'], []),
    ('Q11a implicit Working: term by term', IMPLI + 'TOOLS 5', False, 'deg', None, ['dy/dx + 12Y', 'dy/dx = 8'], ['Treating']),
    ('Q11b Simultaneous (Curves) result: Other form sqrt 8', SIMC + 'NEXTTAB ' + D(3), False, 'deg', 'equation', ['Solution 2', 'Other form:'], []),     # NOV0FIX3: the Working follows
    ('Q11b Simultaneous (Curves) Working', SIMC + 'NEXTTAB TOOLS EXE', False, 'deg', 'equation', ['Substitute:', 'So ', '=64', 'Solve: x = -2'], []),
    ('Q13b Param dy/dx At T=0: the point and Tangent', PDX + D(4), False, 'deg', 'gt', ['Point ', 'Tangent:'], ['ERROR']),
    ('Q13b Param dy/dx At T=0: Normal', PDX + D(8), False, 'deg', 'gt', ['Normal:'], []),
    ('Q13b Sketch Tangent on the Param graph: on T, the equation', PAR + 'NEXTTAB OK TOOLS 6 2', False, 'deg', 'gt',
     ['Tangent', 'T=0', 'X=4', 'Y=1', 'Line: y=%s0.125%s+1.5' % (NEG, X)], []),
    ('Q13b Sketch Normal on the Param graph', PAR + 'NEXTTAB OK TOOLS 6 3', False, 'deg', 'gt', ['Normal', 'Line: y=8%s%s31' % (X, NEG)], []),
    ('Sketch Tangent on the Param graph, T=0.25 typed', PAR + 'NEXTTAB OK TOOLS 6 2 0 DOT 2 5 EXE', False, 'deg', 'gt', ['T=0.25', 'Line: y='], []),
    ('Sketch Tangent on the Param graph, + off: nothing (as before)', PAR + 'NEXTTAB OK TOOLS 6 2', True, 'deg', 'gt', [], ['Line:', 'T=0']),
    ('Sketch Tangent on y=x^2, X=1 typed: y=2x-1', 'XTT SQUARE EXE NEXTTAB OK TOOLS 6 2 1 EXE', False, 'deg', 'gt', ['X=1', 'Y=1', 'Line: y=2%s%s1' % (X, NEG)], []),
    ('Sketch Tangent on y=x^2, + off: no equation', 'XTT SQUARE EXE NEXTTAB OK TOOLS 6 2', True, 'deg', 'gt', ['Tangent'], ['Line:']),
    ('Q13c Cartesian setup: For T from, to rows', CART + RANGE, False, 'deg', 'gt', ['For T from=', 'to='], []),
    ('Q13c Cartesian with the range: positive root, why', CART + RANGE + 'NEXTTAB', False, 'deg', 'gt', ['Positive root, since 4t+1%s0 for' % GE], []),
    ('Q13c Cartesian with the range: the range line', CART + RANGE + 'NEXTTAB DOWN DOWN DOWN', False, 'deg', 'gt', ['T'], []),
    ('Cartesian with no range: says the range decides', CART + 'NEXTTAB', False, 'deg', 'gt', ['Positive root taken: the range of T'], []),
    ('Cartesian one end only: asks for both', CART + 'DOWN DOWN 0 EXE NEXTTAB', False, 'deg', 'gt', ['Fill in both ends of T, or neither'], []),
    ('Q2 Recursion Behaviour: convergent to 0, oscillating', REC + BEH, False, 'deg', 'recur', ['Behaviour of u', 'Convergent (to 0)', 'Oscillating (sign alternates)'], []),
    ('Recursion Behaviour u+2: divergent, increasing', 'EXE CATALOG 1 2 PLUS 2 EXE 0 EXE ' + BEH, False, 'deg', 'recur', ['Divergent', 'Increasing'], []),
    ('Recursion Behaviour -u from 1: periodic 2', 'EXE MINUS CATALOG 1 2 EXE 1 EXE ' + BEH, False, 'deg', 'recur', ['Periodic (period 2)'], []),
    ('Recursion Behaviour 0.5u+1 from 0: convergent to 2, increasing', 'EXE 0 DOT 5 CATALOG 1 2 PLUS 1 EXE 0 EXE ' + BEH, False, 'deg', 'recur', ['Convergent (to 2)', 'Increasing'], []),
    ('Recursion Behaviour 1-0.5u from 0: convergent to 2/3, oscillating', 'EXE 1 MINUS 0 DOT 5 CATALOG 1 2 EXE 0 EXE ' + BEH, False, 'deg', 'recur', ['Convergent (to 2/3)', 'Oscillating (either side of it)'], []),
    ('Recursion TOOLS + off: no Behaviour', REC + 'NEXTTAB TOOLS UP', True, 'deg', 'recur', [], ['Behaviour']),
    ('Q3 logcombine typed: log_3 2', SEARCH('LOG') + 'EXE ' + LOGQ, False, 'deg', None, [], ['ERROR']),
    ('Q3 simplify typed: log_3 2', SEARCH('SIMPLIF') + 'EXE ' + LOGQ, False, 'deg', None, [], ['ERROR']),
    ('d/dx template at x=1: the tangent row', DD, False, 'deg', None, ['Tangent: y=2%s%s1' % (X, '-')], []),
    ('d/dx template: Working with tangent and normal', DD + 'TOOLS 5 ' + D(6), False, 'deg', None, ['At x = 1: dy/dx = 2, y = 1', 'Tangent:', 'Normal:'], []),
    ('d/dx template + off: Casio only', DD, True, 'deg', None, [], ['Tangent']),
    ('search ARITH: Arithmetic Series first', SEARCH('ARITH'), False, 'deg', None, ['Arithmetic Series  Formula Solver'], ['No Match']),
    ('search ARITH EXE: the form opens', SEARCH('ARITH') + 'EXE', False, 'deg', None, ['Arithmetic Series', 'First terms', '\xe5Q term', 'r from', 'r to', 'First term a'], []),     # NOV3FIX1: a fact for each n; NOV4FIX3: the Sigma rows first
    ('search GEOM: Geometric Series first', SEARCH('GEOM'), False, 'deg', None, ['Geometric Series  Formula Solver'], []),
    ('search SMALL EXE: Small Angles opens', SEARCH('SMALL') + 'EXE', False, 'deg', None, ['Small Angles', 'f(x)='], []),
    ('search TANGENT: where the screens are', SEARCH('TANGENT'), False, 'deg', None, ['Tangent to y=f(x)', 'Tangent: parametric curve'], ['No Match', 'Tangent, Normal']),     # NOV2FIX3: named for what they take
    ('search TANGENT EXE: the route', SEARCH('TANGENT') + 'EXE', False, 'deg', None, ['Sketch > Tangent Line'], []),
    # NOV0FIX1: the hints "cot x = 1/tan x", "sec x = 1/cos x" became entries that type cot(, sec( (fields read them)
    ('search COT: the entry', SEARCH('COT'), False, 'deg', None, ['cot()  1%stan x' % DIV], ['No Match', 'cot x = ']),
    ('search COT EXE: types cot(', SEARCH('COT') + 'EXE', False, 'deg', None, [], ['No Match']),
    ('search SEC: the entry', SEARCH('SEC'), False, 'deg', None, ['sec()  1%scos x' % DIV], ['sec x = ']),
    ('search CLOSEST: what exists', SEARCH('CLOSEST'), False, 'deg', None, ['Lines and Points  Equation'], ['No Match', 'Distance, closest point', 'vdist']),     # NOV2FIX3: the screen now exists
    ('search COMPOS: compose() still first', SEARCH('COMPOS'), False, 'deg', None, ['compose()', 'Composite gf(x)  Function tab'], []),
]
exp = {}
if os.path.exists('pfix4test_frames.txt'):
    for l in open('pfix4test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2], s[3], s[4]), SCREENS))
os.makedirs('pfix4_frames', exist_ok=True)
got = {}
for (name, keys, van, ang, app, want, bad), (h, ppm, text) in zip(SCREENS, res):
    last = text[text.rfind('KEY '):] if 'KEY ' in text else text
    shown = '\n'.join(l.split(' ', 3)[3] for l in last.split('\n') if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    shown = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), shown)
    shown = shown.replace('&gt;', '>').replace('&lt;', '<').replace('&amp;', '&')
    joined, tight = shown.replace('\n', ' '), shown.replace('\n', '')
    miss = [w for w in want if w not in shown and w not in joined and w not in tight] + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%s; drawn: %r' % (miss, shown[:600])) if miss else '')
    got[name] = h
    try:
        from PIL import Image
        import io
        Image.open(io.BytesIO(ppm)).save('pfix4_frames/%s.png' % re.sub(r'[^A-Za-z0-9+=.-]+', '-', name).strip('-'))
    except Exception: pass
    if not UPDATE:
        check('frame ' + name, exp.get(name) == h, 'hash %s, expected %s' % (h, exp.get(name)))
if UPDATE:
    with open('pfix4test_frames.txt', 'w', encoding='utf-8') as f:
        for n in got: f.write('%s %s\n' % (n, got[n]))
    print('updated pfix4test_frames.txt (%d frames)' % len(got))
print('passed %d of %d' % (passed, total))
