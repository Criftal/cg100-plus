#!/usr/bin/env python3
"""AS2: the fixes from Sayer's AS Double Maths check (4 Dec 2026; ~/dev/cg100/AS2-QUESTIONS.md).
    tests/as2test.py [-v]
1. sim --cas (Degree, SIM_WORK, SIM_CASTEXT): cos 60 exact in the CAS (cosine rule solved for a side), a^f = b^g
   exact by logs, diff(f, x, 2), integrate with a letter as a limit, factor( of a whole number (counter-examples),
   Show That for trig equations (tan = sin/cos, times cos, sin^2 = 1 - cos^2, factorise), the Working of
   exponential equations (ln of both sides; Let U = 2^x, the quadratic in U).
2. Key routes from Calculate as a student types them (SIM_MATHLOG: the maths drawn, sim/sim.c): the same answers
   on screen, the integral template in an equation (int from 1 to K of 2x+1 = 18), the Working rows.
Prints 'passed N of M'."""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv
X, NEG, SQ = '\x90', '\x87', '\xe5\xc2'
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def env(**kw):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e['SIM_DEG'] = '1'
    e.update(kw)
    return e

def cas(cmd):
    p = subprocess.run([SIM, '--cas', cmd.encode('latin-1')], capture_output=True, timeout=60,
                       env=env(SIM_WORK='1', SIM_REASON='1', SIM_CASTEXT='1'))
    return p.stderr.decode('latin-1')

CAS = [  # (name, command, words in the output, words not in it)
    ('cosine rule for a side: cos 60 = 1/2', 'solve(7^(2)=B^(2)+5^(2)-2*B*5cos(60),B)', ['= [(-3),8]'], ['cos(60)']),
    ('cosine rule c^2: sqrt 57', 'solve(C^(2)=7^(2)+8^(2)-2*7*8cos(60),C)', ['(3**(1/2))*(19**(1/2))'], ['cos(60)']),
    ('sin 30 + cos 45 exact', 'simplify(sin(30)+cos(45))', ['= ((1/2)+((1/2)*(2**(1/2))))'], []),
    ('sin 40 stays (no exact value)', 'trigsolve(sin(x)=11sin(40)/8,x,0,180)', ['62.10824575', '117.8917542'], []),
    ('2^x = 3^(x-1): ln 3/ln(3/2)', 'solve(2^(x)=3^(x-1))', ['= [(log(3)*((((-1)*log(2))+log(3))**(-1)))]', 'Take ln of both sides:'], ['2.7095']),
    ('3^x = 5^(2x-1) exact', 'solve(3^(x)=5^(2x-1))', ['log(5)*', 'Take ln of both sides:'], ['0.759']),
    ('3^x = 20: Working takes ln', 'solve(3^(x)=20)', ['Take ln of both sides: (x*log(3))=='], []),
    ('e^(3x-2) = 5: Working', 'solve(e^(3x-2)=5)', ['= [((2/3)+((1/3)*log(5)))]', 'Take ln of both sides: ((-2)+(3*x))==log(5)'], []),
    ('hidden quadratic 2^(2x): Let U = 2^x', 'solve(2^(2x)-5*2^(x)+4=0)', ['= [0,2]', 'Let U = (2**x)', 'A quadratic in U: (4+((-5)*U)+(U**2))==0', 'U = [1,4]'], []),
    ('hidden quadratic e^(2x): Let U = e^x', 'solve(e^(2x)-7e^(x)+12=0)', ['= [log(3),(2*log(2))]', 'Let U = (E**x)', 'Factorise:'], []),
    ('x^2 = 4 Working unchanged', 'solve(x^(2)=4)', ['Factorise: (((-2)+x)*(2+x))==0'], ['Take ln', 'Let U']),
    ('d2y/dx2: diff(f, x, 2)', 'diff(2x^(5/2),x,2)', ['= ((15/2)*(x**(1/2)))', 'Differentiate again'], []),
    ('d2y/dx2 of a cubic', 'diff(x^(3)-12x,x,2)', ['= (6*x)'], []),
    ('diff order out of range', 'diff(x^(3),x,9)', ['Math ERROR', 'n is 1 to 5'], []),
    ('diff(f) unchanged', 'diff(x^(3))', ['= (3*(x**2))'], ['again']),
    ('integral 1 to K', 'integrate(2x+1,x,1,K)', ['= ((-2)+K+(K**2))', 'F(b)-F(a)='], ['ERROR']),
    ('integral 0 to 4 unchanged', 'integrate(4x-x^(2),x,0,4)', ['= (32/3)'], []),
    ('factor 1681 = 41^2', 'factor(1681)', ['41^(2)'], []),
    ('factor 2047 = 23 x 89', 'factor(2047)', ['23\xa989'], []),
    ('factor 360', 'factor(360)', ['2^(3)\xa93^(2)\xa95'], []),
    ('factor 89: prime', 'factor(89)', ['89 is Prime'], []),
    ('factor of letters unchanged', 'factor(N+(N+1)+(N+2))', ['= (3+(3*N))'], []),
    ('Show That HW10 2a: 3 sin tan = 5cos - 2', 'showthat(3sin(x)tan(x)=5cos(x)-2,(4cos(x)-3)(2cos(x)+1)=0)',
     ['Shown', 'tan = sin/cos:', 'Multiply by cos(x)', 'Use sin' + SQ + '=1-cos' + SQ, 'Factorise:', 'As required'], []),
    ('Show That 2sin^2 + 3cos = 3', 'showthat(2sin(x)^(2)+3cos(x)=3,2cos(x)^(2)-3cos(x)+1=0)', ['Shown', 'Divide by (-1)'], []),
    ('Show That into sin: 2cos^2 = 3 sin', 'showthat(2cos(x)^(2)=3sin(x),2sin(x)^(2)+3sin(x)-2=0)', ['Shown', 'Use cos' + SQ + '=1-sin' + SQ], []),
    ('Show That a wrong target is not shown', 'showthat(3sin(x)tan(x)=5cos(x)-2,(4cos(x)-3)(2cos(x)-1)=0)', [], ['Shown']),
    ('Show That non-trig equation unchanged', 'showthat(x^(2)+2x=3,x^(2)+2x-3=0)', ['Shown', 'All on one side:'], []),
]
for name, cmd, want, bad in CAS:
    out = cas(cmd)
    miss = [w for w in want if w not in out] + ['NOT ' + b for b in bad if b in out]
    check('cas ' + name, not miss, ('missing %r in\n%s' % (miss, out)) if miss else '')

# ---- 2. key routes ----------------------------------------------------------------------------------------------
LET = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
M = {'x': 'XTT', '=': 'SHIFT LPAR', '+': 'PLUS', '-': 'MINUS', '*': 'MUL', '/': 'DIV', '(': 'LPAR', ')': 'RPAR', '^': 'POW',
     '>': 'RIGHT', 'sq': 'SQUARE', 'sqrt': 'SQRT', 'frac': 'FRAC', 'v': 'DOWN', 'ln': 'SHIFT EXP', 'e^': 'EXP', 'neg': 'SHIFT MINUS', ',': 'COMMA'}
def K(spec):
    out = []
    for t in spec.split():
        if t in M: out.append(M[t])
        elif t.startswith('@'): out += ['ALPHA', LET[t[1]]]
        elif t.startswith('srch:'): out += ['SHIFT', 'CATALOG'] + [LET[c] for c in t[5:]]
        elif t.isdigit(): out += list(t)
        else: out.append(t)
    return 'HOME 1 ' + ' '.join(out)

def drawn(spec):
    """the maths and text drawn after the last key"""
    p = subprocess.run([SIM] + K(spec).split(), capture_output=True, timeout=60, env=env(SIM_TEXTLOG='1', SIM_MATHLOG='1'))
    err = p.stderr.decode('latin-1').splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    return '\n'.join(l.split(' ', 3)[3] for l in err[last + 1:] if len(l.split(' ', 3)) == 4)

E = lambda s: s.replace('\\', '\\\\')
ROUTES = [  # (name, keys, words drawn)
    ('cosine rule typed, EXE solves for B', '7 sq = @B sq + 5 sq - 2 * 5 @B COS 60 ) EXE', ['{\\x87' + '3,8}']),
    ('2^x = 3^(x-1) typed, EXE', '2 ^ x > = 3 ^ x - 1 > EXE', ['ln(3)', 'ln((3)\\xb9(2))']),
    ('3^x = 20: Working row', '3 ^ x > = 20 EXE TOOLS 5', ['Take ln of both sides: \\x90ln(3)=ln(20)']),
    ('2^(2x) hidden quadratic: Working rows', '2 ^ 2 x > - 5 * 2 ^ x > + 4 = 0 EXE TOOLS 5', ['Let U = 2', 'Factorise: (U-1)(U-4)=0', 'U = {1,4}']),
    ('integral template = 18 solves for K', 'CATALOG 2 3 2 x + 1 > 1 > @K > = 18 EXE', ['{\\x87' + '5,4}']),
    ('integral template alone unchanged', 'CATALOG 2 3 4 x - x sq > 0 > 4 EXE', ['(32)\\xb9(3)']),
    ('diff(f, x, 2) from search', 'srch:DIFF EXE x ^ 3 > - 12 x , x , 2 EXE', ['6\\x90']),
    ('factor(2047) from search', 'srch:FACTO EXE 2 ^ 11 > - 1 EXE', ['23\\xa989']),
    ('factor(40^2+40+41) from search', 'srch:FACTO EXE 40 sq + 40 + 41 EXE', ['41^(2)']),
    ('Show That HW10 2a from the search (its form: NOV0FIX2)', 'srch:SHOWT EXE 3 SIN x ) TAN x ) = 5 COS x ) - 2 EXE ( 4 COS x ) - 3 ) ( 2 COS x ) + 1 ) = 0 EXE EXE', ['Shown']),
    ('Show That HW10 2a Working', 'srch:SHOWT EXE 3 SIN x ) TAN x ) = 5 COS x ) - 2 EXE ( 4 COS x ) - 3 ) ( 2 COS x ) + 1 ) = 0 EXE EXE TOOLS EXE',
     ['tan = sin/cos:', 'Multiply by', 'All on one side:']),
    ('integral template: Working', 'CATALOG 2 3 3 sqrt x > - 1 > 1 > 4 EXE TOOLS 5', ['Integrate term by term', 'F(4)-F(1)=(']),     # NOV0FIX3: the limits line; F(b)-F(a)=11 is on the next page (nov0fix3test)
    ('x^4 - 5x^2 + 4: Let U = x^2', 'x ^ 4 > - 5 x sq + 4 = 0 EXE TOOLS 5', ['Let U = ', 'Factorise: (U-1)(U-4)=0']),
    ('ln(2x+1) = 3: undo the log', 'ln 2 x + 1 ) = 3 EXE TOOLS 5', ['Undo the log: 2\\x90+1=e']),
    ('3^(2x+1) - 10 3^x + 3: Let U = 3^x', '3 ^ 2 x + 1 > - 10 * 3 ^ x > + 3 = 0 EXE TOOLS 5', ['Let U = 3', 'Factorise: (3U-1)(U-3)=0']),
    ('Show That HW10 2a Working page 2', 'srch:SHOWT EXE 3 SIN x ) TAN x ) = 5 COS x ) - 2 EXE ( 4 COS x ) - 3 ) ( 2 COS x ) + 1 ) = 0 EXE EXE TOOLS EXE PGDOWN',
     ['Use sin', 'Factorise:', 'As required']),
]
for name, keys, want in ROUTES:
    out = drawn(keys)
    shown = ''.join(ch if ' ' <= ch < '\x7f' else '\\x%02x' % ord(ch) for ch in out)
    miss = [w for w in want if w not in shown]
    check('keys ' + name, not miss, ('missing %r in\n%s' % (miss, shown[-600:])) if miss else '')
print('passed %d of %d' % (passed, total))
