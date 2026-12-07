#!/usr/bin/env python3
"""PFIX1: show-that lines (AQA 7357/1 Jun25 Q8, Q10a, Q17a, Q9b(i)).
    tests/pfix1test.py [-v] [--update]
1. sim --cas (SIM_WORK=1, SIM_CASTEXT=1): the Working lines a mark depends on, word for word:
   smallangle( (Small angles: ..., the substituted fraction, one fraction, factorised, cancelled, y ~ 3x+1),
   series( (one line per factor's series), showthat( with equations (rearrange, take ln / log / e to the
   power of both sides, the log laws), intsub( / intparts( / integrate( (+ c as they integrate, k = c + 1,
   Take out 4). + on (Deg: the radian note) and + off (SIM_VANILLA: no note, the CAS itself unchanged).
2. Key scripts from HOME as a student types them (SIM_TEXTLOG for the words drawn; frame hashes in
   pfix1test_frames.txt, PNGs in tests/pfix1_frames/): Calculate > TOOLS > Expansions > Small Angles,
   Show That (Q10a, Q9b(i)), Integration Methods > By Substitution (Q17a), Maclaurin (Q8 the old way),
   SHIFT CATALOG search SMALL / ANGLE / APPROX, + off: no Expansions in TOOLS.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv
NOTE = 'Calculus: x in radians'
X, AP, SQ, DOTS, TH = '\x90', '\xe6\xb1', '\xe5\xc2', '\xe5\x94', '\xe6G'      # x, approx, squared, ..., theta

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(vanilla=False, angle='deg', **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    if angle == 'deg': e['SIM_DEG'] = '1'
    elif angle == 'rad': e['SIM_RAD'] = '1'
    e.update(kw)
    return e

# ---- 1. the CAS: Working lines word for word ----------------------------------------------------------------
def cas(cmd, angle='deg', vanilla=False):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(vanilla, angle, SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

Q8 = '(4+sin(5x)-3cos(2x))/(1+2tan(x))'
Q8LINES = ['Small angles: sin(5%s) %s 5%s, cos(2%s) %s 1-((2%s)%s)/(2), tan(%s) %s %s' % (X, AP, X, X, AP, X, SQ, X, AP, X),
           'Substitute: (4+5%s-3(1-((2%s)%s)/(2)))/(1+2%s)' % (X, X, SQ, X),
           'One fraction: (6%s%s+5%s+1)/(2%s+1)' % (X, SQ, X, X),
           'Factorise: ((2%s+1)(3%s+1))/(2%s+1)' % (X, X, X),
           'Cancel: (1+(3*x))', ' y %s 3%s+1' % (AP, X)]
LN21 = '(21-%s)' % TH
CAS = [  # (name, command, angle, vanilla, must contain, must not contain)
    # NOV1FIX3: no "Calculus: x in radians" under Small Angles (nov1: an unasked line)
    ('smallangle Q8 (AQA 7357/1 Jun25 Q8)', 'smallangle(%s)' % Q8, 'deg', False, Q8LINES, [NOTE]),
    ('smallangle Q8 Rad: no note', 'smallangle(%s)' % Q8, 'rad', False, Q8LINES, [NOTE]),
    ('smallangle Q8 + off: no note', 'smallangle(%s)' % Q8, 'deg', True, Q8LINES, [NOTE]),
    ('smallangle not a polynomial: first and second order', 'smallangle(cos(x)/(1+sin(x)))', 'deg', False,
     ['Small angles: cos(%s) %s 1-(%s%s)/(2), sin(%s) %s %s' % (X, AP, X, SQ, X, AP, X), 'Substitute: (1-(%s%s)/(2))/(1+%s)' % (X, SQ, X),
      'To first order: y %s ' % AP, 'To second order: y %s ' % AP, '= (1+((-1)*x)+((1/2)*(x**2)))'], ['Cancel']),
    ('smallangle -cos 2x in brackets', 'smallangle(xsin(x)/(1-cos(2x)))', 'deg', False,
     ['Substitute: (%s(%s))/(1-(1-((2%s)%s)/(2)))' % (X, X, X, SQ), 'Cancel: (1/2)'], []),
    ('smallangle no trig: honest error', 'smallangle(x^(2))', 'deg', False, ['No sin, cos or tan of x to replace'], []),
    ('smallangle sin(x+1): honest error', 'smallangle(sin(x+1))', 'deg', False, ['sin, cos, tan of kx only'], []),
    ('series Q8: a line per factor', 'series(%s,x,1)' % Q8, 'deg', False,
     [' sin(5%s) = 5%s+%s' % (X, X, DOTS), ' cos(2%s) = 1+%s' % (X, DOTS), ' sin(5%s)-3cos(2%s)+4 = 5%s+1+%s' % (X, X, X, DOTS),
      '(2tan(%s)+1) = ' % X, "Multiply the factors' series: (1+(3*x))"], []),
    ('showthat Q10a: ln of both sides (AQA 7357/1 Jun25 Q10a)', 'showthat(theta=21-Ae^(-KT),ln(21-theta)=-KT+ln(A))', 'deg', False,
     ['Shown', 'Start: theta==(21+((-1)*A*(E**((-1)*K*T))))', 'Rearrange: (A*(E**((-1)*K*T)))==(21+((-1)*theta))',
      'Take ln of both sides: ln(Ae^(\x87KT)) = ln%s' % LN21, 'Log laws: ln A + ln e^(\x87KT) = ln %s' % LN21,
      ' ln A - KT = ln %s' % LN21, 'Rearrange: log((21+((-1)*theta)))==(log(A)+((-1)*K*T))', 'As required'], ['Cannot']),
    ('showthat Q10a the other way: e to the power', 'showthat(ln(21-theta)=-KT+ln(A),theta=21-Ae^(-KT))', 'deg', False,
     ['Shown', 'Take e to the power of both sides: 21-%s = e^(ln(A)-KT)' % TH, ' = e^(ln(A))e^(\x87KT)', ' = Ae^(\x87KT)',
      'So (21+((-1)*theta))==(A*(E**((-1)*K*T)))', 'Rearrange: theta==(21+((-1)*A*(E**((-1)*K*T))))', 'As required'], ['Cannot']),
    ('showthat y=ax^n: log y = log a + n log x', 'showthat(Y=AX^(N),log(Y)=log(A)+Nlog(X))', 'deg', False,
     ['Shown', 'Take log of both sides: log(AX^(N)) = log(Y)', 'Log laws: log A + log X^(N) = log Y', ' log A + N log X = log Y',
      'Rearrange: log Y = N log X + log A', 'As required'], ['Cannot']),
    ('showthat y=ab^x: ln y = ln a + x ln b', 'showthat(Y=AB^(X),ln(Y)=ln(A)+Xln(B))', 'deg', False,
     ['Shown', 'Take ln of both sides: ln(AB^(X)) = ln(Y)', 'Log laws: ln A + ln B^(X) = ln Y', ' ln A + X ln B = ln Y', 'As required'], []),
    ('showthat y=ab^x in log base 10', 'showthat(Y=AB^(X),log(Y)=log(A)+Xlog(B))', 'deg', False,
     ['Shown', 'Take log of both sides: log(AB^(X)) = log(Y)', ' log A + X log B = log Y', 'Rearrange: log Y = X log B + log A'], []),
    ('smallangle in theta', 'smallangle((1-cos(4theta))/(thetasin(theta)))', 'rad', False,
     ['Small angles: cos(4%s) %s 1-((4%s)%s)/(2), sin(%s) %s %s' % (TH, AP, TH, SQ, TH, AP, TH), 'Cancel: 8', ' y %s 8' % AP], []),
    ('showthat log y = log a + n log x the other way', 'showthat(ln(Y)=ln(A)+Nln(X),Y=AX^(N))', 'deg', False,
     ['Shown', 'Take e to the power of both sides:', 'As required'], ['Cannot']),
    ('showthat wrong target: not shown', 'showthat(Y=AX^(N),ln(Y)=ln(A)+2ln(X))', 'deg', False, ['Cannot Reach Form'], ['Shown']),
    ('showthat Q9b(i): one fraction ends on the target, no second line', 'showthat((60/R)/(1-R),60/(R-R^(2)))', 'deg', False,
     ['Shown', 'One fraction:', 'As required'], ['Rearrange:']),
    ('showthat equations, constant multiple (unchanged)', 'showthat(2x+4Y=6,x+2Y=3)', 'deg', False, ['Shown', 'Divide by', 'As required'], []),
    ('intsub Q17a: + c as they integrate, k = c + 1 (AQA 7357/1 Jun25 Q17a)', 'intsub(e^(2x)/(e^(x)+1),U=(e^(x)+1))', 'deg', False,
     ['Integrate: U-ln(', ')+c', 'Back in x: e^(%s)-ln(e^(%s)+1)+1+c' % (X, X), ' = e^(%s)-ln(e^(%s)+1)+k, where k=c+1' % (X, X)], ['goes into C']),
    ('intsub between limits: no c', 'intsub(e^(2x)/(e^(x)+1),U=(e^(x)+1),0,1)', 'deg', False, ['Integrate: (U+((-1)*log(Abs(U))))'], ['+c']),
    ('intparts: + c', 'intparts(xe^(x))', 'deg', False, ['Integral: ', '+c'], []),
    ('integrate 4x sin 2x: Take out 4, + c (AQA 7357/1 Jun25 Q14)', 'integrate(4xsin(2x))', 'deg', False,
     [' Take out 4: ', ' = \x872%scos(2%s)+sin(2%s)+c' % (X, X, X), 'By parts: u= x'], []),
    ('integrate 4x sin 2x from 0 to pi: Take out 4, no c', 'integrate(4xsin(2x),x,0,pi)', 'rad', False, [' Take out 4: ', 'F(b)-F(a)= ((-2)*pi)'], ['+c']),
    ('integrate x^2: + c', 'integrate(x^(2))', 'deg', False, ['Standard integral', ' = (%s%s)/(3)+c' % (X, '\xe5\xc3')], []),
    ('integrate between limits: no c', 'integrate(x^(2),x,0,1)', 'deg', False, ['F(b)-F(a)='], ['+c']),
]
def norm(s):            # the fraction bar as cas_work_row_text writes it
    return s.replace('\xa9', '*')
for name, cmd, ang, van, want, bad in CAS:
    out = cas(cmd, ang, van).replace('\xb9', '/')
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %r in\n%s' % (miss, out)) if miss else '')

# ---- 2. key scripts from HOME -----------------------------------------------------------------------------------
def run(keys, angle='deg', vanilla=False):
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env(vanilla, angle, SIM_TEXTLOG='1'))
    return hashlib.md5(p.stdout).hexdigest()[:16], p.stdout, p.stderr.decode('latin-1')

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w)
CALC = 'EXE '                                             # HOME > Calculate (the first icon)
TE = CALC + 'TOOLS DOWN DOWN DOWN DOWN DOWN DOWN EXE '    # Calculate > TOOLS > Expansions
TI = CALC + 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE '         # ... Integration Methods
TS = CALC + 'TOOLS UP UP EXE '                            # ... Show That
F8 = 'FRAC 4 PLUS SIN 5 XTT RPAR MINUS 3 COS 2 XTT RPAR DOWN 1 PLUS 2 TAN XTT RPAR RIGHT EXE '
SA = TE + 'DOWN DOWN EXE ' + F8                     # Small Angles, f(x) typed
MAC = TE + 'DOWN EXE ' + F8 + '1 EXE '                   # Maclaurin (NOV1FIX2: One Term left the list), up to power 1 (the paper's route)
A_, K_, T_, R_ = 'ALPHA XTT ', 'ALPHA LPAR ', 'ALPHA DIV ', 'ALPHA 6 '
Q10 = (TS + 'EXE SHIFT 2 SHIFT LPAR 2 1 MINUS ' + A_ + 'EXP MINUS ' + K_ + T_ + 'RIGHT EXE '
       + 'SHIFT EXP 2 1 MINUS SHIFT 2 RPAR SHIFT LPAR MINUS ' + K_ + T_ + 'PLUS SHIFT EXP ' + A_ + 'RPAR EXE ')
Q9 = TS + 'EXE FRAC 6 0 DOWN ' + R_ + 'RIGHT DIV LPAR 1 MINUS ' + R_ + 'RPAR EXE FRAC 6 0 DOWN ' + R_ + 'MINUS ' + R_ + 'SQUARE RIGHT EXE '
Q17 = TI + 'EXE FRAC EXP 2 XTT RIGHT DOWN EXP XTT RIGHT PLUS 1 RIGHT EXE EXP XTT RIGHT PLUS 1 EXE '
D = lambda n: 'DOWN ' * n
SCREENS = [  # (name, keys, angle, vanilla, words drawn, words not drawn)
    ('expansions popup', TE, 'deg', False, ['Binomial', 'Maclaurin', 'Small Angles', 'From Known Results'], ['One Term']),
    ('small angles setup', SA, 'deg', False, ['Small Angles', 'f(x)='], []),
    ('small angles descriptions', TE + 'DOWN DOWN EXE TOOLS EXE', 'deg', False, ['f(x): with sin, cos, tan of kx,'], []),
    ('small angles result Q8', SA + 'NEXTTAB', 'deg', False, ['Small Angles', 'y' + AP], [NOTE, 'ERROR']),     # NOV0FIX3: no radians note on Small Angles
    ('small angles result Q8 rad', SA + 'NEXTTAB', 'rad', False, ['y' + AP], [NOTE, 'ERROR']),
    ('small angles working Q8', SA + 'NEXTTAB TOOLS EXE', 'deg', False,
     ['Working: Small Angles', 'Small angles: sin(5%s) %s 5%s, ' % (X, AP, X), 'tan(%s) %s %s' % (X, AP, X)], []),
    ('small angles working Q8, down', SA + 'NEXTTAB TOOLS EXE ' + D(4), 'deg', False, ['One fraction:', 'Factorise:', 'Cancel: 1+3', 'y ' + AP], []),
    ('maclaurin Q8 working: a line per factor', MAC + 'NEXTTAB TOOLS EXE ' + D(4), 'deg', False, ['= 5' + X + '+' + DOTS], []),
    ('maclaurin Q8 working, down', MAC + 'NEXTTAB TOOLS EXE ' + D(9), 'deg', False, ["Multiply the factors' series:"], []),
    ('search SMALL', CALC + 'SHIFT CATALOG ' + word('SMALL'), 'deg', False, ['Small Angles  Expansions'], ['No Match']),
    ('search ANGLE', CALC + 'SHIFT CATALOG ' + word('ANGLE'), 'deg', False, ['Small Angles  Expansions'], []),
    ('search APPROX', CALC + 'SHIFT CATALOG ' + word('APPROX'), 'deg', False, ['Small Angles  Expansions'], ['No Match']),
    ('show that Q10a result', Q10 + 'NEXTTAB', 'deg', False, ['Start:', 'Rearrange:'], ['Cannot Reach Form']),
    ('show that Q10a result, down', Q10 + 'NEXTTAB ' + D(3), 'deg', False,
     ['Take ln of both sides: ln(Ae^(\x87KT)) =', 'Log laws: ln A + ln e^(\x87KT) = ln (21-' + TH + ')', 'ln A - KT = ln (21-' + TH + ')'], []),
    ('show that Q10a result, end', Q10 + 'NEXTTAB ' + D(9), 'deg', False, ['Rearrange:', 'As required'], []),
    ('show that Q9b(i) result', Q9 + 'NEXTTAB', 'deg', False, ['Start:', 'One fraction:'], []),
    ('show that Q9b(i) result, end', Q9 + 'NEXTTAB ' + D(3), 'deg', False, ['One fraction:', 'As required'], ['Rearrange:']),
    ('show that Q9b(i) FORMAT: no 1r', Q9 + 'NEXTTAB FORMAT', 'deg', False, ['Start:', 'One fraction:'], []),
    ('by substitution Q17a result', Q17 + 'NEXTTAB', 'deg', False, ['Integral='], ['ERROR']),
    ('by substitution Q17a working', Q17 + 'NEXTTAB TOOLS EXE ' + D(8), 'deg', False,
     ['Integrate: u-ln(', 'Back in x: e', '+1)+1+c', '+1)+k, where k=c+1'], ['goes into C']),
    ('+ off: no Expansions in TOOLS', CALC + 'TOOLS UP', 'deg', True, [], ['Expansions', 'Show That', 'Small Angles']),
]
exp = {}
if os.path.exists('pfix1test_frames.txt'):
    for l in open('pfix1test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2], s[3]), SCREENS))
os.makedirs('pfix1_frames', exist_ok=True)
got = {}
for (name, keys, ang, van, want, bad), (h, ppm, text) in zip(SCREENS, res):
    last = text[text.rfind('KEY '):] if 'KEY ' in text else text
    shown = '\n'.join(l.split(' ', 3)[3] for l in last.split('\n') if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3)
    shown = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), shown)
    miss = [w for w in want if w not in shown] + ['NOT ' + b for b in bad if b in shown]
    check('keys ' + name, not miss, ('%s; drawn: %r' % (miss, shown[:400])) if miss else '')
    got[name] = h
    try:
        from PIL import Image
        import io
        Image.open(io.BytesIO(ppm)).save('pfix1_frames/%s.png' % name.replace(' ', '-').replace('/', '-').replace(':', '').replace(',', ''))
    except Exception: pass
    if not UPDATE:
        check('frame ' + name, exp.get(name) == h, 'hash %s, expected %s' % (h, exp.get(name)))
if UPDATE:
    with open('pfix1test_frames.txt', 'w', encoding='utf-8') as f:
        for n in got: f.write('%s %s\n' % (n, got[n]))
    print('updated pfix1test_frames.txt (%d frames)' % len(got))
print('passed %d of %d' % (passed, total))
