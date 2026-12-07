#!/usr/bin/env python3
"""UX7: calculus in radians with + on, angle units, R Form / Transformation / Parametric defaults.
    tests/ux7test.py [-v] [--update]
1. sim --eval (SIM_NOTE prints the "Calculus: x in radians" flag): the integral, d/dx, d2/dx2 and sum templates in
   Deg / Rad / Gra, + on and + off (SIM_VANILLA: Casio's own rule, the angle unit; checked on the real OS in Deg).
2. sim --cas: Transformation in degrees under Deg, R Form (Best fit, a signed alpha and the line naming the form that
   fits), Parametric Cartesian by powers of T, the radian note on CAS calculus with trig.
3. Key scripts as a student presses them (SIM_TEXTLOG for the words drawn; frame hashes in ux7test_frames.txt,
   PNGs in tests/ux7_frames/): Calculate's integral template, R Form's default, Transformation's default From/To,
   TOOLS > Swap, the other way round, Param Cartesian, dy/dx At T=, Graph Solve integral.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
NOTE = 'Calculus: x in radians'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(vanilla=False, angle='deg', **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    if angle == 'deg': e['SIM_DEG'] = '1'
    elif angle == 'rad': e['SIM_RAD'] = '1'
    e.update(kw)
    return e

# ---- 1. the evaluator ------------------------------------------------------------------------------------------
def ev(lines, vanilla):
    p = subprocess.run([SIM, '--eval'], input='\n'.join(lines).encode('latin-1'), capture_output=True,
                       env=env(vanilla, angle='rad', SIM_NOTE='1'), timeout=60)
    out, res = p.stdout.decode('latin-1').split('\n'), []
    for l in out:
        if l.startswith('OK') or l.startswith('ERR'): res.append([l, False])
        elif l.startswith('NOTE') and res: res[-1][1] = True
    return res

PI2 = 'pi/2'
EV = [  # (angle, line, value with + on, note with + on, value with + off)
    ('deg', 'integ(x*sin(4x),0,%s)' % PI2, -0.39269908169872414, True, 0.090085184237444313),   # AQA 7357/1 Jun23 Q8
    ('rad', 'integ(x*sin(4x),0,%s)' % PI2, -0.39269908169872414, False, -0.39269908169872414),
    ('gra', 'integ(x*sin(4x),0,%s)' % PI2, -0.39269908169872414, True, None),
    ('deg', 'deriv(sin(x),0)', 1, True, 0.017453292519943299),
    ('rad', 'deriv(sin(x),0)', 1, False, 1),
    ('deg', 'deriv2(sin(x),%s)' % PI2, -1, True, None),
    ('deg', 'sigma(sin(x),x,1,3)', 1.8918884196934453, True, 0.10468785938272832),
    ('deg', 'sigma(sin(x),x,1,9,2)', None, True, None),
    ('deg', 'integ(cos(x),0,pi)', 0, True, None),
    ('deg', 'integ(x^2,0,1)', 1 / 3, False, 1 / 3),              # no trig: nothing changes, no note
    ('deg', 'integ(sin(30),0,1)', 0.5, False, 0.5),              # trig of a number, not of x: the setting
    ('deg', 'sin(30)', 0.5, False, 0.5),                          # plain trig follows the setting
    ('deg', 'deriv(x^3,2)', 12, False, 12),
    ('deg', 'integ(e^(x),0,1)', 1.718281828459045, False, 1.718281828459045),
]
for vanilla in (False, True):
    lines, want = [], []
    for ang, line, von, non, voff in EV:
        lines += ['@' + ang, line]
        want.append((ang, line, voff if vanilla else von, non and not vanilla))
    got = ev(lines, vanilla)
    for (ang, line, v, note), (r, n) in zip(want, got):
        name = 'eval %s %s %s' % ('+off' if vanilla else '+on', ang, line)
        val = float(r.split('|')[1]) if r.startswith('OK') else None
        ok = r.startswith('OK') and (v is None or abs(val - v) <= 1e-9 * (1 + abs(v))) and n == note
        check(name, ok, '%s note=%s' % (r, n))

# ---- 2. the CAS ----------------------------------------------------------------------------------------------------
def cas(cmd, angle='deg', vanilla=False):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(vanilla, angle, SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

AL = '\xe6@'
CAS = [  # (name, command, angle, vanilla, must contain, must not contain)
    ('transf R form Deg (AQA 7357/2 Jun18 Q8a)', 'transf(sin(x),sqrt(3)sin(x)-3cos(x)+4)', 'deg', False,
     ['Stretch (y), Translation', AL + '= 60', 'then translation by the vector [60,4]'], ['pi']),
    ('transf R form Rad', 'transf(sin(x),sqrt(3)sin(x)-3cos(x)+4)', 'rad', False, ['then translation by the vector [((1/3)*pi),4]'], []),
    ('transf sin(x+60) Deg', 'transf(sin(x),sin(x+60))', 'deg', False, ['Translation by the vector [(-60),0]'], []),
    ('transf cos R form Deg', 'transf(cos(x),3sin(x)+4cos(x))', 'deg', False, ['translation by the vector [(36.869897'], ['atan']),
    ('rform best fit, b<0, Deg', 'rform(sqrt(3)sin(x)-3cos(x),x)', 'deg', False,
     ['R sin(x-' + AL + ')=', AL + '= 60', '= (2*(3**(1/2))*sin(((-60)+x)))'], ['ERROR']),
    ('rform R sin(x+a), b<0, Deg: signed, no error', 'rform(sqrt(3)sin(x)-3cos(x),x,1)', 'deg', False,
     [AL + '= (-60)', 'note: a>0, b<0: R sin(x-' + AL + ') fits', 'Max R when x==150'], ['ERROR']),
    ('rform R sin(x+a), b<0, Rad', 'rform(sqrt(3)sin(x)-3cos(x),x,1)', 'rad', False,
     [AL + '= ((-1/3)*pi)', 'a>0, b<0: R sin(x-' + AL + ') fits'], ['ERROR']),
    ('rform R sin(x+a), a=1 b=-4, Deg', 'rform(1sin(x)-4cos(x),x,1)', 'deg', False, ['a>0, b<0: R sin(x-' + AL + ') fits'], ['ERROR']),
    ('rform R cos(x-a), a<0 b>0, Deg', 'rform(-1sin(x)+4cos(x),x,4)', 'deg', False, ['a<0, b>0: R cos(x+' + AL + ') fits'], ['ERROR']),
    ('pcart powers (AQA 7357/2 SQP Q3b)', 'pcart(2+T^(3),T^(2)-1)', 'deg', False,
     ['= (((-2)+X)**2)==((1+Y)**3)', 'Powers of t: (T**3)==((-2)+X)', 'Powers 2 and 3: both are T^6'], ['ERROR']),
    ('pcart powers with coefficients', 'pcart(3T^(2),2T^(3))', 'rad', False, ['Powers 3 and 2: both are T^6'], ['ERROR']),
    ('pcart y linear', 'pcart(T^(2)+T,2T+1)', 'rad', False, ['Make t the subject: T==((-1/2)+((1/2)*Y))', 'Put it into x'], ['ERROR']),
    ('pcart x linear', 'pcart(T+1,T^(2))', 'rad', False, ['Put it into y: Y==(1+((-2)*X)+(X**2))'], []),
    ('pcart trig', 'pcart(1+2cos(T),3sin(T))', 'rad', False, ['Use sin'], ['ERROR']),
    ('pcart fails: says what it tried', 'pcart(e^(T)+T,T^(3)+T)', 'rad', False, ['Tried t from x or y, powers of t and sin'], []),
    # NOV1FIX3: no "Calculus: x in radians" under integrate and its screens (nov1: an unasked line)
    ('integrate asin Deg: no radian note', 'integrate(1/sqrt(4-x^(2)))', 'deg', False, ['asin'], [NOTE]),
    ('integrate asin Rad: no note', 'integrate(1/sqrt(4-x^(2)))', 'rad', False, [], [NOTE]),
    ('integrate x^2 Deg: no note', 'integrate(x^(2))', 'deg', False, [], [NOTE]),
    ('intparts Deg: no radian note', 'intparts(xsin(4x),x,0,pi/2)', 'deg', False, ['dv/dx= sin((4*x))'], [NOTE]),
    # NOV3FIX2: no "Calculus: x in radians" under a typed command (nov1, nov2, nov3 asked); the numeric templates keep it
    ('dsolve Deg (OCR Y420 Jun22 Q12): no radian note (NOV3FIX2)', 'dsolve((1+xY)/(4-x^(2)),0,1)', 'deg', False, ['asin'], [NOTE, 'ERROR']),
    ('dsolve Rad: no note', 'dsolve((1+xY)/(4-x^(2)),0,1)', 'rad', False, ['asin'], [NOTE]),
]
for name, cmd, ang, van, want, bad in CAS:
    out = cas(cmd, ang, van)
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %s in\n%s' % (miss, out)) if miss else '')

# ---- 3. key scripts -------------------------------------------------------------------------------------------------
def run(keys, app, angle='deg', vanilla=False):
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env(vanilla, angle, SIM_APP=app, SIM_TEXTLOG='1'))
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

INT = 'CATALOG 2 3 XTT SIN 4 XTT RPAR RIGHT 0 RIGHT SHIFT 7 FRAC 2 EXE'        # the integral template (CATALOG > Function Analysis)
DDX = 'CATALOG 2 1 SIN XTT RPAR RIGHT 0 EXE'
RF = 'TOOLS UP UP UP EXE SQRT 3 RIGHT EXE MINUS 3 EXE '                       # Calculate > TOOLS > R Form, a=root 3, b=-3
G2 = 'SIN XTT RPAR EXE SQRT 3 RIGHT SIN XTT RPAR MINUS 3 COS XTT RPAR PLUS 4 EXE UP TOOLS 8 '   # y1, y2, cursor on y2, Transformation
PAR = 'UP EXE EXE 3 BACK DOWN 2 PLUS XTT POW 3 RIGHT EXE XTT SQUARE MINUS 1 EXE UP '            # Param row x=2+T^3, y=T^2-1
GS = 'XTT SIN 4 XTT RPAR EXE NEXTTAB OK TOOLS 2 5 1 EXE 0 EXE 7 DIV 2 EXE'     # Graph Solve > integral, 0 to 3.5
D12 = 'DOWN ' * 12
DE1 = 'UP EXE EXE FRAC 1 PLUS XTT ALPHA MINUS DOWN 4 MINUS XTT SQUARE RIGHT EXE 0 EXE 1 EXE '   # Equation > DE > First Order
SCREENS = [  # (name, keys, app, angle, vanilla, words drawn, words not drawn)
    ('int deg', INT, 'calc', 'deg', False, [NOTE], []),
    ('int deg vanilla', INT, 'calc', 'deg', True, [], [NOTE]),
    ('int rad', INT, 'calc', 'rad', False, [], [NOTE]),
    ('ddx deg', DDX, 'calc', 'deg', False, [NOTE], []),
    ('ddx deg vanilla', DDX, 'calc', 'deg', True, [], [NOTE]),
    ('sin30 deg', 'SIN 3 0 RPAR EXE', 'calc', 'deg', False, [], [NOTE]),
    ('rform default setup', RF, 'calc', 'deg', False, ['Best fit'], []),
    ('rform default result', RF + 'NEXTTAB', 'calc', 'deg', False, ['Best fit: R sin(x-\xe6\x40)'], ['ERROR', 'Check each field']),
    ('rform default result rad', RF + 'NEXTTAB', 'calc', 'rad', False, ['Best fit: R sin(x-\xe6\x40)'], ['ERROR']),
    ('rform R sin(x+a) result', RF + 'OK DOWN EXE NEXTTAB', 'calc', 'deg', False, ['a>0, b<0: R sin(x-\xe6\x40) fits'], ['ERROR', 'Check each field']),
    ('rform R sin(x+a) result rad', RF + 'OK DOWN EXE NEXTTAB', 'calc', 'rad', False, ['a>0, b<0: R sin(x-\xe6\x40) fits'], ['ERROR']),
    ('transf default setup', G2, 'gt', 'deg', False, ['From:', 'y1=sin(', 'To:', 'y2='], []),
    ('transf default result', G2 + 'NEXTTAB', 'gt', 'deg', False, ['R sin(x-\xe6\x40)=R cos'], ['Not Found']),
    # UX9: the answer is the Result's headline now (it was the last of 13 rows): no DOWNs to reach it
    ('transf default result end', G2 + 'NEXTTAB', 'gt', 'deg', False, ['then translation by the vector'], ['Not Found']),
    ('transf default result end rad', G2 + 'NEXTTAB', 'gt', 'rad', False, ['then translation by the vector'], ['Not Found']),
    ('transf tools swap', G2 + 'TOOLS', 'gt', 'deg', False, ['Swap From/To'], []),
    ('transf swapped: the other way', G2 + 'TOOLS 2 NEXTTAB', 'gt', 'deg', False, ['y2 to y1: Not Found. The other way, y1'], []),
    ('param cartesian result', PAR + 'TOOLS 8 NEXTTAB', 'gt', 'deg', False, [], ['ERROR', "Can't"]),
    ('param cartesian working', PAR + 'TOOLS 8 NEXTTAB TOOLS EXE', 'gt', 'deg', False, ['Powers 2 and 3: both are T^6'], []),
    ('param dydx setup', PAR + 'TOOLS 0', 'gt', 'deg', False, ['At T='], []),
    ('param dydx at T=-2', PAR + 'TOOLS 0 DOWN DOWN MINUS 2 EXE NEXTTAB', 'gt', 'deg', False, ['At T=', 'dy/dx='], ['ERROR']),
    ('param dydx at T=-2 point', PAR + 'TOOLS 0 DOWN DOWN MINUS 2 EXE NEXTTAB DOWN DOWN DOWN', 'gt', 'deg', False, ['Point'], ['ERROR']),
    ('param dydx no T', PAR + 'TOOLS 0 NEXTTAB', 'gt', 'deg', False, ['dy/dx='], ['At T=']),
    ('de first order deg (OCR Y420 Jun22 Q12)', DE1 + 'NEXTTAB DOWN DOWN ', 'equation', 'deg', False, [], [NOTE, 'ERROR']),     # NOV3FIX2: no radians line     # NOV0FIX3: the Working follows the note now
    ('de first order rad', DE1 + 'NEXTTAB ' + D12, 'equation', 'rad', False, [], [NOTE, 'ERROR']),
    ('trace dy/dx deg', 'SETTINGS 5 BACK SIN XTT RPAR EXE NEXTTAB OK TOOLS 3', 'gt', 'deg', False, ['x in radians'], ['=0.0174']),
    ('trace dy/dx deg vanilla', 'SETTINGS 5 BACK SIN XTT RPAR EXE NEXTTAB OK TOOLS 3', 'gt', 'deg', True, ['=0.0174'], ['x in radians']),
    ('graph solve integral deg', GS, 'gt', 'deg', False, ['x in radians'], []),
    ('graph solve integral deg vanilla', GS, 'gt', 'deg', True, [], ['x in radians']),
    ('graph solve integral rad', GS, 'gt', 'rad', False, [], ['x in radians']),
]
exp = {}
if os.path.exists('ux7test_frames.txt'):
    for l in open('ux7test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2], s[3], s[4]), SCREENS))
os.makedirs('ux7_frames', exist_ok=True)
got = {}
for (name, keys, app, ang, van, want, bad), (h, ppm, text) in zip(SCREENS, res):
    # the words of the last screen only (after the last key)
    last = text[text.rfind('KEY '):] if 'KEY ' in text else text
    shown = '\n'.join(l.split(' ', 3)[3] for l in last.split('\n') if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    shown = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), shown)
    miss = [w for w in want if w not in shown] + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%s; drawn: %r' % (miss, shown[:300])) if miss else '')
    got[name] = h
    try:
        from PIL import Image
        import io
        Image.open(io.BytesIO(ppm)).save('ux7_frames/%s.png' % name.replace(' ', '-').replace('/', '-'))
    except Exception: pass
    if not UPDATE:
        check('frame ' + name, exp.get(name) == h, 'hash %s, expected %s' % (h, exp.get(name)))
if UPDATE:
    with open('ux7test_frames.txt', 'w', encoding='utf-8') as f:
        for n in got: f.write('%s %s\n' % (n, got[n]))
    print('updated ux7test_frames.txt (%d frames)' % len(got))
print('passed %d of %d' % (passed, total))
