#!/usr/bin/env python3
"""NOV0FIX3: the method lines on the result screen the novice reaches, the same way on every screen.
nov0 critique (AQA 7357/1 June 2024, played by a student with zero maths): Q13a, Q18b, Q7 and
Equation > Solver (80K=4x80K^2) lost 9 marks because Working was only behind TOOLS > Show Working.

1. The novice's keys from HOME (SIM_APP=os, + on, Degree) and at most the one key the screen names:
   - Calculate (factorthm, integrate): a grey row "TOOLS: Working" under the answer; TOOLS opens on Show Working, EXE shows it.
     NOV1FIX1: EXE on the empty line stays Casio's (it runs the last calculation again, INP2 measured).
   - Show That: the conjugate step and the fraction over 1-2n, under the answer (scroll).
   - Equation > Solver: Casio's K=0 / Lft / Rgt, then "Other roots: K=1/4" and "TOOLS: Working" (TOOLS EXE; EXE stays Casio's).
   - CG+ forms (Binomial, Small Angles, Sign Change, Fixed-Point): the Working under the answer.
2. The new lines: the substituted factor-theorem line, F(b)-F(a) with the limits put in, the conjugate.
3. + off (SIM_VANILLA=1): Solver and Calculate frames are the frames of main (tests/nov0fix3_vanilla.txt).
    python3 tests/nov0fix3test.py [-v] [--record MAINSIM]     (--record: write the + off hashes from main's sim)
Prints 'passed N of M'."""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv
REC = sys.argv[sys.argv.index('--record') + 1] if '--record' in sys.argv else None
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info if not ok else ''))

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\x87', '-'), ('\\xb9', '/'), ('\\x86', '√'),
       ('\\xa9', '×'), ('\\xe6\\xb1', '≈'), ('\\xe6O', 'π'), ('\\x9c', '°')]
def env(vanilla=False, **kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1')
    if vanilla: e['SIM_VANILLA'] = '1'
    e.update(kw)
    return e

def run(keys, vanilla=False, sim=SIM, **kw):
    """(the text drawn after the last key, or from the last EXE with since_exe; the frame's hash)"""
    r = subprocess.run([sim] + keys.split(), env=env(vanilla, **kw), capture_output=True, timeout=120)
    return r.stderr.decode('latin-1'), hashlib.sha1(r.stdout).hexdigest()[:16]

def text(log, since='KEY '):
    i = log.rfind(since)
    seen = []
    for l in log[log.find('\n', i) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4: s = p[3]
        elif p[0] in ('WORK', 'WORKQ'): s = l.split(' ', 1)[1] if ' ' in l else ''
        else: continue
        if s.strip() and s not in seen: seen.append(s)
    t = ' | '.join(seen)
    for a, b in SUB: t = t.replace(a, b)
    return t

def cas(cmd):
    r = subprocess.run([SIM, '--cas', cmd], env=env(SIM_DEG='1', SIM_WORK='1', SIM_CASTEXT='1'), capture_output=True, timeout=60)
    t = ''.join(c if 32 <= ord(c) < 127 or c == '\n' else '\\x%02x' % ord(c) for c in r.stderr.decode('latin-1'))
    for a, b in SUB: t = t.replace(a, b)
    return t

# the novice's keys (critiques/nov0/*.keys; Solver: the brief's)
Q13A = '1 SHIFT CATALOG EXP XTT SQRT DIV 9 6 DOWN EXE 4 XTT POW 3 RIGHT PLUS 8 XTT SQUARE PLUS 1 1 XTT PLUS 4 COMMA 2 XTT PLUS 1 EXE'
Q18B = '1 SHIFT CATALOG COS 8 DIV SQUARE COMMA 6 XTT RPAR EXE LPAR 4 XTT PLUS 1 RPAR LPAR 2 XTT PLUS 1 RPAR POW 1 FRAC 2 RIGHT RIGHT COMMA XTT COMMA 0 COMMA 4 EXE'
Q7 = ('1 SHIFT CATALOG MUL SIN 9 3 EXE FRAC 3 PLUS SQRT 8 ALPHA 8 RIGHT DOWN 1 PLUS SQRT 2 ALPHA 8 RIGHT RIGHT EXE FRAC 4 ALPHA 8 '
      'MINUS 3 PLUS SQRT 2 ALPHA 8 RIGHT DOWN 2 ALPHA 8 MINUS 1 RIGHT EXE EXE DOWN DOWN DOWN')
SOLV = '2 DOWN DOWN EXE 8 0 ALPHA LPAR SHIFT LPAR 4 MUL 8 0 ALPHA LPAR SQUARE EXE NEXTTAB'
NM = '2 DOWN DOWN DOWN DOWN DOWN DOWN EXE '            # Equation > Numerical Methods
FORMS = {
    'binomial': '1 SHIFT CATALOG SQUARE PLUS 4 XTT 8 MUL COS 9 8 DOWN DOWN EXE LPAR 2 PLUS ALPHA LPAR XTT RPAR POW 5 RIGHT EXE 3 EXE EXE EXE',     # NOV1FIX2: the bracket as printed
    'small angles': '1 SHIFT CATALOG MUL 7 XTT RPAR RPAR EXE COS 4 XTT RPAR PLUS 2 SIN 3 XTT RPAR MINUS TAN 2 XTT RPAR EXE EXE',
    'sign change': NM + '1 XTT POW 3 RIGHT MINUS EXP 6 MINUS 2 XTT RIGHT EXE 0 EXE 4 EXE EXE',
    'fixed point': NM + '3 3 MINUS 3 FRAC 2 RIGHT SHIFT EXP XTT RPAR EXE EXE DOWN EXE 4 EXE EXE EXE',     # NOV1FIX2: Start as x1 picked first
}
if '--probe' in sys.argv:
    for n, k in [('q13a', Q13A), ('q13a W', Q13A + ' TOOLS EXE'), ('q18b', Q18B), ('q18b W', Q18B + ' TOOLS EXE'), ('solver', SOLV), ('solver W', SOLV + ' TOOLS EXE')] + \
            [(n, k) for n, k in FORMS.items()] + [(n + ' down', k + ' DOWN DOWN DOWN DOWN DOWN DOWN') for n, k in FORMS.items()]:
        print('##', n, '::', text(run(k)[0]))
    print('## q7 ::', text(run(Q7)[0], 'KEY EXE'))
    sys.exit()

# + off: the same frames as main (Casio's screens untouched): Solver, Solver + EXE, Calculate
VAN = [('solver result', SOLV), ('solver result, EXE does nothing', SOLV + ' EXE'),
       ('calculate 80K=4x80K^2', '1 8 0 ALPHA LPAR SHIFT LPAR 4 MUL 8 0 ALPHA LPAR SQUARE EXE'),
       ('calculate sqrt 8, EXE on the empty line', '1 SQRT 8 EXE EXE'),
       ('calculate sqrt 8, FORMAT', '1 SQRT 8 EXE FORMAT'),
       ('calculate integral template', '1 CATALOG 2 3 3 XTT SQUARE RIGHT 0 RIGHT 3 EXE'),
       ('solver x^2=9', '2 DOWN DOWN EXE XTT SQUARE SHIFT LPAR 9 EXE NEXTTAB')]
VFILE = 'nov0fix3_vanilla.txt'
if REC:
    with open(VFILE, 'w') as f:
        for n, k in VAN: f.write('%s|%s\n' % (n, run(k, True, REC)[1]))
    print('recorded', VFILE)
    sys.exit()

CASES = [
 # (name, keys, where the text is read from ('KEY ' = the last screen, 'KEY EXE' = since the last EXE), [must show], [must not show])
 ('Q13a factorthm: the answer and the grey row', Q13A, 'KEY ', ['Factor', 'TOOLS: Working'], ['Show Working']),
 ('Q13a TOOLS EXE: the Working', Q13A + ' TOOLS EXE', 'KEY ', ['Working: factorthm', 'Put x=-(1)/(2)',
   'f(-1/2)= 4(-(1)/(2))³+8(-(1)/(2))²+11(-(1)/(2))+4=0', 'f(-1/2)=0', 'by the factor theorem this is a factor'], []),
 ('Q18b integrate: the answer and the grey row', Q18B, 'KEY ', ['(1322)/(15)', 'TOOLS: Working'], []),
 ('Q18b TOOLS EXE: the Working', Q18B + ' TOOLS EXE', 'KEY ', ['Working: integrate', 'Integrate term by term',
   'F(x)=(2(2x+1)^((5)/(2)))/(5)-((2x+1)^((3)/(2)))/(3)',
   'F(4)-F(0)=((2×9^((5)/(2)))/(5)-(9^((3)/(2)))/(3))-((2)/(5)-(1)/(3))', 'F(b)-F(a)=(1322)/(15)'], []),
 ('Q7 Show That: Shown, the conjugate, one fraction over 1-2n', Q7, 'KEY EXE', ['Shown', 'Start:',
   'Multiply top and bottom by', '(1-√(2)√(n))/(1-√(2)√(n))', '((2√(2)√(n)+3)(1-√(2)√(n)))/(1-2n)',
   'Expand the top:'], ['Rearrange:']),
 ('Q7 Show That scrolled on: the top expanded, the target, As required', Q7 + ' DOWN DOWN DOWN', 'KEY EXE', ['(3-4n-√(2)√(n))/(1-2n)', 'Multiply top and bottom by -1:',
   '(4n+√(2)√(n)-3)/(2n-1)', 'As required'], []),
 ('Solver 80K=4x80K^2: Casio lines, other root, grey row', SOLV, 'KEY ', ['Solver', 'Eq:', 'Lft=', 'Rgt=',
   'Other roots: K=', '(1)/(4)', 'TOOLS: Working'], []),
 ('Solver TOOLS EXE: the Working', SOLV + ' TOOLS EXE', 'KEY ', ['Working: Solver', '80K=4×80K²', 'Lft-Rgt=0: 80K-320K²=0',
   'Root found: K=0', 'Check: Lft=0, Rgt=0, so Lft=Rgt', 'Other roots: K=(1)/(4)'], []),
 ('Solver x+1=3: one root, the grey row, no Other roots', '2 DOWN DOWN EXE XTT PLUS 1 SHIFT LPAR 3 EXE NEXTTAB', 'KEY ',
   ['Lft=', 'TOOLS: Working'], ['Other roots']),
 ('Solver x^2=9: Other roots: x=-3', '2 DOWN DOWN EXE XTT SQUARE SHIFT LPAR 9 EXE NEXTTAB', 'KEY ', ['Other roots: x=-3'], []),
 ('Binomial Expansion: the Working under the answer, no hint', FORMS['binomial'], 'KEY ', ['32+80kx+80k²x²+...',
   'Expand (a+bx)', 'with a = 2, b = k, n = 5'], ['OK: put it in the Calculate line']),
 ('Small Angles: the Working under the answer, no radians note', FORMS['small angles'], 'KEY ', ['1+4x-8x²',
   'Small angles: sin(3x) ≈ 3x', 'Substitute: 2(3x)+1-'], ['Calculus: x in radians']),
 ('Small Angles scrolled: Expand', FORMS['small angles'] + ' DOWN DOWN DOWN DOWN', 'KEY ', ['Expand: 1+4x'], []),
 ('Sign Change: its rows are the method', FORMS['sign change'], 'KEY ', ['f(0)=-403.4287935', 'f(4)=63.86466472',
   'a root lies in 0&lt;x&lt;4'.replace('&lt;', '<')], ['f(0)=-403.429']),
 ('Fixed-Point: the values, then the Working', FORMS['fixed point'], 'KEY ', ['0.9205584583', 'it converges'], []),
 ('Fixed-Point scrolled: Iterate, x2 = g(4)', FORMS['fixed point'] + ' DOWN DOWN DOWN DOWN DOWN DOWN', 'KEY ',
   ['Iterate:', 'x\\xe72 = g(4) = 0.9205584583', 'a cobweb diagram'], []),
 ('TOOLS 5 (the digit) still picks Show Working', Q13A + ' TOOLS 5', 'KEY ', ['Working: factorthm', 'f(-1/2)=0'], []),
 # NOV1FIX1: Casio's EXE is not taken over (rule 5)
 ('Q13a EXE on the empty line: Casio runs it again, no Working', Q13A + ' EXE', 'KEY ', ['Factor', 'TOOLS: Working'], ['Working: factorthm']),
 ('Q18b EXE on the empty line: Casio runs it again, no Working', Q18B + ' EXE', 'KEY ', ['(1322)/(15)'], ['Working: integrate']),
 ('Solver EXE on the result: nothing (Casio), no Working', SOLV + ' EXE', 'KEY ', ['Lft=', 'TOOLS: Working'], ['Working: Solver']),
 ('Solver TOOLS on the result: the list has Show Working', SOLV + ' TOOLS', 'KEY ', ['Show Working'], ['Working: Solver']),
 ('a plain answer: no grey row', '1 1 PLUS 2 EXE', 'KEY ', ['3'], ['TOOLS: Working']),
 ('the grey row is on the newest answer only', Q13A + ' 1 PLUS 1 EXE', 'KEY ', ['Factor'], ['TOOLS: Working']),
 ('+ off Solver: no Other roots, no grey row', SOLV, 'KEY ', ['Lft=', 'Rgt='], ['Other roots', 'TOOLS: Working']),
]
CAS = [  # (name, command, must show, must not show): the Working's lines (sim --cas)
 # NOV1FIX3: cos kept with the limit in (mark scheme R1 "explicitly substituting"), each end on its own line
 ('definite integral: the limits put in (sin, 0 to pi)', 'integrate(sin(x),x,0,pi)', ['F(π)=-cos(π)', 'F(0)=-cos(0)', 'F(b)-F(a)= 2'], []),
 ('definite integral: a letter as a limit', 'integrate(x^2+1,x,1,K)', ['F(K)-F(1)=((K³)/(3)+K)-(1+(1)/(3))'], []),
 ('definite integral: e^(2x)', 'integrate(e^(2x),x,0,1)', ['F(1)-F(0)='], []),
 ('factor theorem: a whole number', 'factorthm(x^3-7x+6,1)', ['f(1)= (1)', '-7(1)+6=0', 'by the factor theorem'], []),
 ('factor theorem: not a factor', 'factorthm(x^3+2x+3,2)', ['f(2)= (2)', '+2(2)+3=15', 'Not 0, so not a factor'], []),
 ('Show That: rationalise 1/(3+sqrt2)', 'showthat(1/(3+sqrt(2)),(3-sqrt(2))/7)', ['Multiply top and bottom by (3-√(2))/(3-√(2))',
   '(3-√(2))/(7)', 'As required'], []),
 ('Show That: rationalise (sqrt3+1)/(sqrt3-1)', 'showthat((sqrt(3)+1)/(sqrt(3)-1),2+sqrt(3))', ['Multiply top and bottom by (1+√(3))/(1+√(3))'], []),
]

def one(c):
    name, keys, since, want, lack = c
    van = name.startswith('+ off')
    return c, text(run(keys, van)[0], since)
with ThreadPoolExecutor(16) as ex:
    for (name, keys, since, want, lack), t in ex.map(one, CASES):
        miss = [w for w in want if w not in t] + ['NOT ' + w for w in lack if w in t]
        check(name, not miss, '%s\n     drawn: %s' % (miss, t[:600]))
    for (name, cmd, want, lack), t in zip(CAS, ex.map(lambda c: cas(c[1]), CAS)):
        miss = [w for w in want if w not in t] + ['NOT ' + w for w in lack if w in t]
        check('cas: ' + name, not miss, '%s\n     got: %s' % (miss, t[:600]))
    ref = dict(l.rstrip('\n').split('|') for l in open(VFILE)) if os.path.exists(VFILE) else {}
    for (n, k), (log, h) in zip(VAN, ex.map(lambda v: run(v[1], True), VAN)):
        check('+ off, the frame of main: ' + n, ref.get(n) == h, '%s, main %s' % (h, ref.get(n)))
print('passed %d of %d' % (passed, total))
