#!/usr/bin/env python3
"""PFIX2: ranges, inverses and composite functions (AQA 7357/1 Jun25 Q9b(iii), Q12).
    tests/pfix2test.py [-v] [--update]
1. sim --cas (SIM_WORK=1, SIM_CASTEXT=1): the lines a mark depends on, word for word:
   fnrange( over all real x (no From/To), over an open interval where f is undefined at the ends (the limits),
   with an asymptote inside (two pieces), a gap in the domain, a hole; the range three ways (f(x) >= 5,
   {y : y >= 5}, [5, oo)), where the least / greatest value is, "No upper bound", "As x -> 0+, f(x) -> oo";
   inverse( (not one-to-one: f(-1) = f(1) = 6, the inverse each side of the turning point with its domain,
   sqrt tidied; one-to-one: the domain of the inverse = the range of f); compose(g, f) with its domain and
   range; honest errors. + on and + off (SIM_VANILLA: the same CAS).
2. Key scripts as a student types them in Graph&Table (HOME, 5; SIM_TEXTLOG for the words drawn; frame
   hashes in pfix2test_frames.txt, PNGs in tests/pfix2_frames/): Graph Solve > Range with From/To empty
   (Q12a) and From 0 To 1 on 60/(x-x^2) (Q9b(iii)); Minimum / Maximum Value next to an asymptote, + on and
   + off (Casio's own value); Function tab > TOOLS > Inverse (Q12b, Q12c) and Draw; Composite (Q12d);
   typed inverse( with Show Working; SHIFT CATALOG search COMPOS, GF, FG, INVERSE, RANGE, DOMAIN, ONE-TO-ONE,
   MANY; + off: no Inverse / Composite in TOOLS; Casio's Sketch > Inverse kept.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
X, SQ, GE, LE, INF, ARW, NEG, INV, RT = '\x90', '\xe5\xc2', '\x12', '\x10', '\x7fS', '\xe6\x91', '\x87', '\xe5\xca', '\x86'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(vanilla=False, app=None, **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    e['SIM_DEG'] = '1'
    if app: e['SIM_APP'] = app
    e.update(kw)
    return e

# ---- 1. the CAS: lines word for word ----------------------------------------------------------------------------
def cas(cmd, vanilla=False):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(vanilla, SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1').replace('\xb9', '/')

Q9 = '60/(x-x^(2))'
CAS = [  # (name, command, vanilla, must contain, must not contain)
    ('range of x^2+5 over all real x (AQA 7357/1 Jun25 Q12a)', 'fnrange(x^(2)+5)', False,
     ['= F0>=5', 'Stationary at x= 0', 'Set notation: {y : y %s 5}' % GE, 'Interval: [5, %s)' % INF,
      'Least value at x = 0: f = 5', 'No upper bound', 'As x %s %s%s, f(x) %s %s' % (ARW, NEG, INF, ARW, INF),
      'As x %s %s, f(x) %s %s' % (ARW, INF, ARW, INF)], ['ERROR', 'needs 3']),
    ('range of x^2+5, + off: the same CAS', 'fnrange(x^(2)+5)', True, ['= F0>=5', 'Set notation: {y : y %s 5}' % GE], ['ERROR']),
    ('range on 0..1 where f is undefined at both ends (Q9b(iii))', 'fnrange(%s,0,1)' % Q9, False,
     ['= F0>=240', 'Stationary at x= (1/2)', 'f(x)= 240', 'Set notation: {y : y %s 240}' % GE, 'Interval: [240, %s)' % INF,
      'Least value at x = (1)/(2): f = 240', 'No upper bound', 'f is undefined at x = 0 and x = 1', 'The range is for 0 < x < 1',
      'As x %s 0\xe5\xcb, f(x) %s %s' % (ARW, ARW, INF), 'As x %s 1\xe5\xcc, f(x) %s %s' % (ARW, ARW, INF)],
     ['ERROR', 'not continuous', 'Rejected']),
    ('range over all real x with asymptotes inside: two pieces', 'fnrange(%s)' % Q9, False,
     ['= [F0<0,F0>=240]', 'Set notation: {y : y < 0} \xe6\xc3 {y : y %s 240}' % GE, 'Interval: (%s%s, 0) \xe6\xc3 [240, %s)' % (NEG, INF, INF),
      'As x %s 0\xe5\xcc, f(x) %s %s%s' % (ARW, ARW, NEG, INF)], ['ERROR']),
    ('range of 1/x: y < 0 or y > 0, limits 0 at infinity', 'fnrange(1/x)', False,
     ['= [F0<0,F0>0]', 'As x %s %s, f(x) %s 0' % (ARW, INF, ARW), 'No lower bound'], ['e-08', 'ERROR']),
    ('range of e^x: never reaches 0', 'fnrange(e^(x))', False,
     ['= F0>0', 'Interval: (0, %s)' % INF, 'No least value: f never reaches 0'], []),
    ('range of 5+1/x^2: open at 5', 'fnrange(5+1/x^(2))', False, ['= F0>5', 'No least value: f never reaches 5'], []),
    ('range of ln x: the gap in the domain', 'fnrange(ln(x))', False, ['Undefined for x %s 0' % LE, 'As x %s 0\xe5\xcb, f(x) %s %s%s' % (ARW, ARW, NEG, INF)], ['ERROR']),
    ('range with a hole: (x^2-1)/(x-1)', 'fnrange((x^(2)-1)/(x-1))', False, ['= [F0<2,F0>2]', 'As x %s 1\xe5\xcc, f(x) %s 2' % (ARW, ARW)], []),
    ('range from 0 only (To left out)', 'fnrange(x^(2),0)', False, ['= F0>=0', 'At x= 0'], ['ERROR']),
    ('range on a closed interval (unchanged values)', 'fnrange(x^(2)+5,0,1)', False,
     ['= 5<=F0<=6', 'Set notation: {y : 5 %s y %s 6}' % (LE, LE), 'Interval: [5, 6]', 'Greatest value at x = 1: f = 6'], []),
    ('range x/(x^2+1): both turning points', 'fnrange(x/(x^(2)+1))', False, ['= (-1/2)<=F0<=(1/2)', 'Greatest value at x = 1: f = (1)/(2)'], []),
    ('range: From after To, the true reason', 'fnrange(x^(2),1,0)', False, ['Math ERROR', 'From must be less than To'], ['not continuous']),
    ('range of sin over all x: honest', 'fnrange(sin(x))', False, ['Math ERROR', 'f has no limit at an end: give From, To'], []),
    ('inverse of x^2+5: not one-to-one (Q12b)', 'inverse(x^(2)+5)', False,
     ['= [(((-5)+x)**(1/2)),x>=5]', 'f is not one-to-one: f(%s1) = f(1) = 6' % NEG, 'So f has no inverse for all real x',
      'On x %s 0: f%s(x) = %s(%s-5), x %s 5' % (GE, INV, RT, X, GE), 'On x %s 0: f%s(x) = %s%s(%s-5), x %s 5' % (LE, INV, NEG, RT, X, GE)],
     ['More than one', '4x', '20']),
    ('inverse of sqrt x: its domain (Q12c)', 'inverse(sqrt(x))', False,
     ['= [(x**2),x>=0]', 'f%s(x) = %s%s, x %s 0' % (INV, X, SQ, GE), 'The domain of f%s is the range of f' % INV], []),
    ('inverse of 2x+3: one-to-one, all real (unchanged answer)', 'inverse(2x+3)', False, ['= ((-3/2)+((1/2)*x))', 'f%s(x) = ' % INV], ['not one-to-one']),
    ('inverse of (x-2)^2: turning point at 2', 'inverse((x-2)^(2))', False,
     ['f is not one-to-one: f(1) = f(3) = 1', 'On x %s 2: f%s(x) = ' % (GE, INV), 'x %s 0' % GE], []),
    ('composite gf = sqrt(x^2+5) (Q12d)', 'compose(sqrt(x),x^(2)+5)', False,
     ['= ((5+(x**2))**(1/2))', 'gf(x) = g(f(x)) = %s(%s%s+5)' % (RT, X, SQ), 'Domain: all real x', 'Range: gf(x) %s %s(5)' % (GE, RT),
      'Set notation: {y : y %s %s(5)}' % (GE, RT), 'Least value at x = 0: gf = %s(5)' % RT], []),
    ('composite fg = x+5 on x >= 0', 'compose(x^(2)+5,sqrt(x))', False, ['= (5+x)', 'Domain: x %s 0' % GE, 'Range: gf(x) %s 5' % GE], []),
    ('composite: one argument, honest', 'compose(x)', False, ['Argument ERROR', 'compose needs 2 values'], []),
]
for name, cmd, van, want, bad in CAS:
    out = cas(cmd, van)
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %r in\n%s' % (miss, out)) if miss else '')

# ---- 2. key scripts --------------------------------------------------------------------------------------------
def run(keys, vanilla=False, app='gt'):
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env(vanilla, app, SIM_TEXTLOG='1'))
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ-', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0 MINUS'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w)
D = lambda n: 'DOWN ' * n
F12 = 'XTT SQUARE PLUS 5 EXE SQRT XTT RIGHT EXE '              # y1 = x^2+5 (f), y2 = sqrt x (g): Q12
RQ12 = 'XTT SQUARE PLUS 5 EXE NEXTTAB OK TOOLS 2 9 '          # Draw, TOOLS > Graph Solve > Range: From, To empty
Y9 = 'FRAC 6 0 DOWN XTT MINUS XTT SQUARE RIGHT EXE NEXTTAB OK '  # y1 = 60/(x-x^2), drawn: Q9b(iii)
RQ9 = Y9 + 'TOOLS 2 9 DOWN 0 EXE 1 EXE '
INVK = F12 + 'UP UP TOOLS UP UP EXE '                          # on y1: TOOLS > Inverse
INVG = F12 + 'UP TOOLS UP UP EXE '                            # on y2: TOOLS > Inverse
COMP = F12 + 'UP UP TOOLS UP EXE '                            # TOOLS > Composite: g = y2, f = y1
SCREENS = [  # (name, keys, vanilla, app, words drawn, words not drawn)
    ('q12a range setup: From, To empty', RQ12, False, 'gt', ['Range', 'From=', 'To=', '(empty: all real x)'], []),
    ('q12a range descriptions', RQ12 + 'TOOLS EXE', False, 'gt', ['(empty: all real x that way)'], []),
    ('q12a range result: all real x', RQ12 + 'NEXTTAB', False, 'gt',
     ['For all real x, the range is', 'Set notation: {y : y %s 5}' % GE, 'Interval: [5, %s)' % INF, 'Least value at x = 0: f = 5', 'No upper bound'], ['ERROR']),
    ('q12a range result, down', RQ12 + 'NEXTTAB ' + D(4), False, 'gt', ['As x %s %s%s, f(x) %s %s' % (ARW, NEG, INF, ARW, INF)], []),
    ('q12a range working', RQ12 + 'NEXTTAB TOOLS EXE', False, 'gt', ['dy/dx=2' + X, 'Stationary at x=0'], []),
    ('q09 range from 0 to 1 result', RQ9 + 'NEXTTAB', False, 'gt',
     ['For these x, the range is', 'Set notation: {y : y %s 240}' % GE, 'Interval: [240, %s)' % INF, 'Least value at x = 1/2: f = 240'],
     ['ERROR', 'not continuous']),
    ('q09 range from 0 to 1 result, down', RQ9 + 'NEXTTAB ' + D(4), False, 'gt',
     ['f is undefined at x = 0 and x = 1', 'The range is for 0 < x < 1', 'As x %s 0\xe5\xcb, f(x) %s %s' % (ARW, ARW, INF)], []),
    ('q09 range from 1 to 0: the true reason', Y9 + 'TOOLS 2 9 DOWN 1 EXE 0 EXE NEXTTAB', False, 'gt', ['From must be less than To'], ['not continuous']),
    ('q09 minimum value + on: past the asymptote', Y9 + 'TOOLS 2 3 EXE', False, 'gt', ['MIN', 'X=1/2', 'Y=240'], ['E-5']),
    ('q09 minimum value + off: Casio', Y9 + 'TOOLS 2 3 EXE', True, 'gt', ['MIN', 'X=%s1.258850098E-5' % NEG, 'Y=%s4766194.546' % NEG], []),
    ('q09 maximum value + on: none in the window', Y9 + 'TOOLS 2 2 EXE', False, 'gt', ['No maximum in this window', '(asymptote at x = 0)'], []),
    ('1/x minimum + on: none in the window', 'FRAC 1 DOWN XTT RIGHT EXE NEXTTAB OK TOOLS 2 3 EXE', False, 'gt', ['No minimum in this window', '(asymptote at x = 0)'], []),
    ('x^2-2 minimum + on: unchanged', 'XTT SQUARE MINUS 2 EXE NEXTTAB OK TOOLS 2 3 EXE', False, 'gt', ['MIN', 'X=0', 'Y=%s2' % NEG], ['No minimum']),
    ('function tools on y=: Inverse, Composite', F12 + 'UP UP TOOLS UP', False, 'gt', ['Transformation', 'Inverse', 'Composite'], []),
    ('q12b inverse setup', INVK, False, 'gt', ['Inverse Function', 'Graph:', 'y1=' + X + SQ + '+5'], []),
    ('q12b inverse descriptions', INVK + 'TOOLS EXE', False, 'gt', ['Graph: the function f whose'], []),
    ('q12b inverse result', INVK + 'NEXTTAB', False, 'gt',
     ['f is not one-to-one: f(%s1) = f(1) = 6' % NEG, 'So f has no inverse for all real x', 'On x %s 0: f%s(x) = %s(%s-5), x %s 5' % (GE, INV, RT, X, GE),
      'On x %s 0: f%s(x) = %s%s(%s-5), x %s 5' % (LE, INV, NEG, RT, X, GE)], ['{', 'More than one']),
    ('q12b inverse working', INVK + 'NEXTTAB TOOLS EXE', False, 'gt', ['Let Y =', 'Make x the subject:', 'f is not one-to-one:'], []),
    ('q12b inverse tools: Draw', INVK + 'NEXTTAB TOOLS', False, 'gt', ['Show Working', 'Draw'], []),
    ('q12b inverse draw: graph', INVK + 'NEXTTAB TOOLS DOWN EXE', False, 'gt', [], ['ERROR']),
    ('q12b inverse draw: the new row', INVK + 'NEXTTAB TOOLS DOWN EXE NEXTTAB NEXTTAB', False, 'gt', [], []),
    ('q12c inverse of sqrt x', INVG + 'NEXTTAB', False, 'gt', ['f%s(x) = %s%s, x %s 0' % (INV, X, SQ, GE), 'The domain of f%s is the range of f' % INV], []),
    ('q12c inverse of sqrt x draw', INVG + 'NEXTTAB TOOLS DOWN EXE', False, 'gt', [], ['ERROR']),
    ('q12d composite setup: g = y2, f = y1', COMP, False, 'gt', ['Composite Function', 'Outer (g):', 'Inner (f):', 'y2=', 'y1='], []),
    ('q12d composite descriptions', COMP + 'TOOLS EXE', False, 'gt', ['gf(x) means g(f(x))'], []),
    ('q12d composite result', COMP + 'NEXTTAB', False, 'gt',
     ['gf(x) = g(f(x)) = %s(%s%s+5)' % (RT, X, SQ), 'Domain: all real x', 'Range: gf(x) %s %s(5)' % (GE, RT),
      'Set notation: {y : y %s %s(5)}' % (GE, RT), 'Interval: [%s(5), %s)' % (RT, INF)], []),
    ('q12d composite result, down', COMP + 'NEXTTAB ' + D(4), False, 'gt', ['Least value at x = 0: gf = %s(5)' % RT, 'No upper bound'], []),
    ('q12d composite draw', COMP + 'NEXTTAB TOOLS DOWN EXE', False, 'gt', [], ['ERROR']),
    ('typed inverse Q12b', 'SHIFT CATALOG ' + word('INVERS') + ' EXE XTT SQUARE PLUS 5 EXE', False, None, [], ['ERROR']),
    ('typed inverse Q12b working', 'SHIFT CATALOG ' + word('INVERS') + ' EXE XTT SQUARE PLUS 5 EXE TOOLS 5', False, None,
     ['f is not one-to-one: f(-1) = f(1) = 6', 'So f has no inverse for all real x'], []),
    ('typed fnrange all real x Q12a', 'SHIFT CATALOG ' + word('RANGE') + ' EXE XTT SQUARE PLUS 5 EXE', False, None, [], ['ERROR']),
    ('typed compose Q12d', 'SHIFT CATALOG ' + word('COMPOS') + ' EXE SQRT XTT RIGHT COMMA XTT SQUARE PLUS 5 EXE', False, None, [], ['ERROR']),
    ('search COMPOS', 'SHIFT CATALOG ' + word('COMPOS'), False, None, ['compose()  Composite gf(x)'], ['No Match']),
    ('search COMPOSITE', 'SHIFT CATALOG ' + word('COMPOSITE'), False, None, ['compose()  Composite gf(x)'], ['No Match']),
    ('search GF', 'SHIFT CATALOG ' + word('GF'), False, None, ['compose()  Composite gf(x)'], []),
    ('search FG', 'SHIFT CATALOG ' + word('FG'), False, None, ['compose()  Composite gf(x)'], []),
    ('search INVERSE', 'SHIFT CATALOG ' + word('INVERSE'), False, None, ['inverse()  Inverse Function'], []),
    ('search RANGE', 'SHIFT CATALOG ' + word('RANGE'), False, None, ['fnrange()  Range on Interval', 'compose()'], []),
    ('search DOMAIN', 'SHIFT CATALOG ' + word('DOMAIN'), False, None, ['fnrange()', 'inverse()', 'compose()'], []),
    ('search ONETOONE', 'SHIFT CATALOG ' + word('ONETOONE'), False, None, ['inverse()  Inverse Function'], ['No Match']),
    ('search ONE', 'SHIFT CATALOG ' + word('ONE'), False, None, ['inverse()  Inverse Function'], []),
    ('search MANY', 'SHIFT CATALOG ' + word('MANY'), False, None, ['inverse()  Inverse Function'], ['No Match']),
    ('+ off: no Inverse, Composite in TOOLS', F12 + 'UP UP TOOLS UP', True, 'gt', [], ['Inverse', 'Composite', 'Transformation']),
    ('+ off: Graph Solve has no Range', RQ12.replace('TOOLS 2 9 ', 'TOOLS 2 UP'), True, 'gt', [], ['Range']),
    ("Casio's Sketch > Inverse kept", 'SQRT XTT RIGHT EXE NEXTTAB OK TOOLS 6 4 EXE', False, 'gt', [], ['ERROR']),
]
exp = {}
if os.path.exists('pfix2test_frames.txt'):
    for l in open('pfix2test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2], s[3]), SCREENS))
os.makedirs('pfix2_frames', exist_ok=True)
got = {}
for (name, keys, van, app, want, bad), (h, ppm, text) in zip(SCREENS, res):
    last = text[text.rfind('KEY '):] if 'KEY ' in text else text
    shown = '\n'.join(l.split(' ', 3)[3] for l in last.split('\n') if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    shown = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), shown)
    miss = [w for w in want if w not in shown] + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%s; drawn: %r' % (miss, shown[:500])) if miss else '')
    got[name] = h
    try:
        from PIL import Image
        import io
        Image.open(io.BytesIO(ppm)).save('pfix2_frames/%s.png' % re.sub(r'[^A-Za-z0-9+=.-]+', '-', name).strip('-'))
    except Exception: pass
    if not UPDATE:
        check('frame ' + name, exp.get(name) == h, 'hash %s, expected %s' % (h, exp.get(name)))
if UPDATE:
    with open('pfix2test_frames.txt', 'w', encoding='utf-8') as f:
        for n in got: f.write('%s %s\n' % (n, got[n]))
    print('updated pfix2test_frames.txt (%d frames)' % len(got))
print('passed %d of %d' % (passed, total))
