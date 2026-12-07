#!/usr/bin/env python3
"""nov0fix1test: printed notation in CG+ setup fields (critique nov0, AQA 7357/1 June 2024).
Each case replays the novice's keys from HOME (SIM_APP=os, + on, Degree as a fresh CG100+) and
checks the text drawn (SIM_TEXTLOG, SIM_MATHLOG, SIM_FIELDLOG, the Working): every piece in
'want' is there and nothing in 'never' is. + off (SIM_VANILLA=1) and Casio's own Calculate line
and Equation > Solver keep Casio's bracket behaviour.
    python3 tests/nov0fix1test.py [-v]"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\x87', '-'), ('\\xb9', '/'), ('\\xe6G', 'θ'),
       ('\\xe6\\xb1', '≈'), ('\\x9c', '°'), ('\\xe5\\xde', 'ₙ'), ('\\x10', '≤'), ('&gt;', '>'), ('&lt;', '<')]

def run(keys, vanilla=False, since=1):
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_FIELDLOG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    err = r.stderr.decode('latin-1').splitlines()
    ks = [i for i, l in enumerate(err) if l.startswith('KEY ')]
    first = ks[-since] if len(ks) >= since else 0
    seen = []
    for l in err[first + 1:]:
        if l.startswith('WORK'): t = l.split(' ', 1)[1] if ' ' in l else ''
        else:
            p = l.split(' ', 3)
            t = p[3] if len(p) == 4 else ''
        if t.strip() and t not in seen: seen.append(t)
    t = ' | '.join(seen)
    for a, b in SUB: t = t.replace(a, b)
    return t

D7 = '2 DOWN DOWN DOWN DOWN DOWN DOWN EXE'          # HOME > Equation > Numerical Methods
TRIG = '2 DOWN DOWN DOWN EXE'                         # HOME > Equation > Trig Solve
SMALL = '1 SHIFT CATALOG MUL 7 XTT RPAR RPAR EXE'     # Calculate, search SMALL > Small Angles
SHOW = '1 SHIFT CATALOG MUL SIN 9 3 EXE'              # Calculate, search SHOW > Show That
COSEC = 'SHIFT CATALOG SQRT 9 MUL SQUARE SQRT EXE'    # the field's search: COSEC
SEC = 'SHIFT CATALOG MUL SQUARE SQRT EXE'             # ... SEC (its first entry)
Q15 = (SHOW + ' SIN 2 SHIFT 2 ' + COSEC + ' SHIFT 2 PLUS COS 2 SHIFT 2 ' + SEC + ' SHIFT 2 EXE 4 COS SHIFT 2 MINUS '
       + SEC + ' SHIFT 2 EXE EXE')
# NOV1FIX1: Recursion straight from HOME (since NOV0FIX2 the search's "periodic" EXE opens Recursion itself)
Q12 = 'HOME 7 UP EXE 2 2 DOWN EXE MINUS FRAC 6 DOWN'
DOWN8 = ' DOWN' * 8
CASES = [
 # (id, keys, want, never, vanilla, since)
 # 1. Q5 sin²x = 1: the wrong answer
 ('Q5 novice SIN x² x', TRIG + ' SIN SQUARE XTT SHIFT LPAR 1 EXE EXE EXE EXE', ['Every root in 0≤x≤360°', 'x=', '90', '270'], ['No Solution', 'ERROR'], 0, 1),
 ('Q5 field drawn sin²(x)=1', TRIG + ' SIN SQUARE XTT SHIFT LPAR 1 EXE', ['sin²(x)=1'], [], 0, 1),
 ('Q5 typing shows sin²x', TRIG + ' SIN SQUARE XTT SHIFT LPAR 1', ['sin²x=1'], [], 0, 1),
 ('Q5 cos²x=1/4', TRIG + ' COS SQUARE XTT SHIFT LPAR 1 FRAC 4 EXE EXE EXE EXE', ['60', '120', '240', '300'], ['No Solution'], 0, 1),
 ('Q5 sin x² as printed: said plainly', TRIG + ' SIN XTT SQUARE SHIFT LPAR 1 EXE EXE EXE EXE', ["Can't solve: sin of x²"], ['No Solution'], 0, 1),
 ('Q5 sin(x²)=1 closed: never No Solution', TRIG + ' SIN XTT SQUARE RPAR SHIFT LPAR 1 EXE EXE EXE EXE', ["Can't solve: sin of x²"], ['No Solution'], 0, 1),
 # NOV3FIX1: trigsolve() is no search result: TRIGS opens the Trig Solve screen, where sin x=1 is the Eq (no bracket to close)
 ('Q5 TRIGS search: the Trig Solve screen, sin x=1 typed', '1 SHIFT CATALOG DIV 6 COS COMMA MUL EXE SIN XTT SHIFT LPAR 1 EXE', ['Trig Solve', 'Eq:', 'From='], ['Syntax ERROR', 'trigsolve('], 0, 1),
 ('Q5 plain sin(x)²=1', TRIG + ' SIN XTT RPAR SQUARE SHIFT LPAR 1 EXE EXE EXE EXE', ['90', '270'], ['No Solution', 'ERROR'], 0, 1),
 # 2, 3. Q9a small angles, typed as printed in θ
 ('Q9a novice', SMALL + ' COS 4 SHIFT 2 PLUS 2 SIN 3 SHIFT 2 MINUS TAN 2 SHIFT 2 EXE EXE', ['y≈', '1+4θ-8θ²'], ['ERROR', 'No sin'], 0, 1),
 ('Q9a field drawn', SMALL + ' COS 4 SHIFT 2 PLUS 2 SIN 3 SHIFT 2 MINUS TAN 2 SHIFT 2 EXE', ['cos(4θ)+2sin(3θ)-tan(2θ)'], [], 0, 1),
 ('Q9a substitution lines', SMALL + ' COS 4 SHIFT 2 PLUS 2 SIN 3 SHIFT 2 MINUS TAN 2 SHIFT 2 EXE EXE TOOLS 1',
  ['Small angles: sin(3θ) ≈ 3θ', 'cos(4θ) ≈ 1-', 'tan(2θ) ≈ 2θ', 'Substitute: 2(3θ)+1-', 'Expand: 1+4θ-8θ²'], [], 0, 1),
 ('Q9a plain, brackets typed', SMALL + ' COS 4 SHIFT 2 RPAR PLUS 2 SIN 3 SHIFT 2 RPAR MINUS TAN 2 SHIFT 2 RPAR EXE EXE', ['1+4θ-8θ²'], ['ERROR'], 0, 1),
 ('Q9a in x', SMALL + ' COS 4 XTT PLUS 2 SIN 3 XTT MINUS TAN 2 XTT EXE EXE', ['1+4x-8x²'], ['ERROR'], 0, 1),
 # 2. Q14c(i) iteration: a trailing open bracket is no ERROR
 ('Q14ci novice', D7 + ' 3 3 MINUS 3 FRAC 2 RIGHT SHIFT EXP XTT EXE EXE DOWN EXE 4 EXE EXE EXE', ['0.9205584583', '3.12416216', '1.291250792'], ['ERROR'], 0, 1),
 ('Q14ci field drawn', D7 + ' 3 3 MINUS 3 FRAC 2 RIGHT SHIFT EXP XTT EXE', ['ln(x)'], [], 0, 1),
 ('Q14ci plain, bracket typed', D7 + ' 3 3 MINUS 3 FRAC 2 RIGHT SHIFT EXP XTT RPAR EXE EXE DOWN EXE 4 EXE EXE EXE', ['0.9205584583', '3.12416216', '1.291250792'], ['ERROR'], 0, 1),
 # 4. Q15a cosec, sec in Show That
 ('Q15a novice', Q15, ['Shown', 'Start:', 'sin(2θ)cosec(θ)+cos(2θ)sec(θ)', 'Compound and double angles:'], ['ERROR'], 0, 1),
 ('Q15a method lines', Q15 + DOWN8, ['Use sin²=1-cos²:', '(4cos(θ)²-1)/(cos(θ))', 'Expand:', 'As required'], ['ERROR'], 0, 9),
 ('Q15a fields drawn', SHOW + ' SIN 2 SHIFT 2 ' + COSEC + ' SHIFT 2 PLUS COS 2 SHIFT 2 ' + SEC + ' SHIFT 2 EXE 4 COS SHIFT 2 MINUS ' + SEC + ' SHIFT 2 EXE',
  ['sin(2θ)cosec(θ)+cos(2θ)sec(θ)', '4cos(θ)-sec(θ)'], [], 0, 1),
 ('Q15a field search COSEC', SHOW + ' SHIFT CATALOG SQRT 9 MUL SQUARE SQRT', ['cosec()  1/sin x'], ['No Match', 'cosec x = '], 0, 1),
 ('Q15a field search SEC: first', SHOW + ' SHIFT CATALOG MUL SQUARE SQRT', ['Search: SEC | sec()  1/cos x'], ['No Match', 'sec x = '], 0, 1),
 ('cosec in Calculate', '1 ' + COSEC + ' 3 0 EXE', ['cosec(30', '2'], ['ERROR'], 0, 1),
 ('sec in Calculate', '1 ' + SEC + ' 6 0 EXE', ['sec(60', '2'], ['ERROR'], 0, 1),
 ('cot in Calculate', '1 SHIFT CATALOG SQRT 9 DIV EXE 4 5 EXE', ['cot(45 | 1'], ['ERROR'], 0, 1),
 # 5. Q14a the equation as printed in Sign Change, Newton-Raphson, signchange()
 ('Q14a novice', D7 + ' 1 XTT POW 3 RIGHT SHIFT LPAR EXP 6 MINUS 2 XTT RIGHT EXE 0 EXE 4 EXE EXE',
  ['f(x)= | x³-e^(-2x+6)', 'f(0)=-403.4287935', 'f(4)=63.86466472', 'Sign change and f continuous,', 'so a root lies in 0<x<4'], ['ERROR', 'no value'], 0, 1),
 ('Q14a Newton-Raphson L=R', D7 + ' 2 XTT POW 3 RIGHT SHIFT LPAR EXP 6 MINUS 2 XTT RIGHT EXE EXE DOWN EXE 2 EXE EXE EXE',     # NOV1FIX2: Start as x1 picked first
  ['f(x)= | x³-e^(-2x+6)', '1.977357764'], ['ERROR'], 0, 1),
 # NOV1FIX1: "sign" opens Equation > Sign Change since NOV0FIX2 (signchange() is not listed): the same printed equation there
 ('Q14a Sign Change: x³=e^(6-2x) as printed', '1 SHIFT CATALOG MUL COS COMMA 8 EXE XTT POW 3 RIGHT SHIFT LPAR EXP 6 MINUS 2 XTT RIGHT EXE 0 EXE 4 EXE EXE',
  ['x³-e^(-2x+6)', 'f(0)=-403.4287935', 'a root lies in 0<x<4'], ['ERROR', 'no value'], 0, 1),
 # 6. Q12a u n typed as ALPHA U ALPHA N
 ('Q12a U×N: where uₙ is', Q12 + ' ALPHA 1 ALPHA 8 EXE 3 EXE NEXTTAB', ['ERROR', 'uₙ: CATALOG > Recursion'], [], 0, 1),
 ('Q12a uₙ from CATALOG: no line', Q12 + ' CATALOG EXE 2 EXE 3 EXE NEXTTAB', ['-2'], ['CATALOG > Recursion', 'ERROR'], 0, 1),
 # Casio's own lines keep Casio's brackets, + on and off
 ('Calculate + on: sin(30+60', '1 SIN 3 0 PLUS 6 0 EXE', ['sin(30+60 | 1'], [], 0, 1),
 ('Calculate + off: sin(30+60', '1 SIN 3 0 PLUS 6 0 EXE', ['sin(30+60 | 1'], [], 1, 1),
 ('Calculate + on: SIN x² as Casio', '1 SIN SQUARE 3 0 EXE', ['sin((30,2) | 0'], [], 0, 1),
 ('Calculate + off: SIN x² as Casio', '1 SIN SQUARE 3 0 EXE', ['sin((30,2) | 0'], [], 1, 1),
 ('Solver + on: SIN x² as Casio', '2 DOWN DOWN EXE SIN SQUARE XTT PLUS 3 0 SHIFT LPAR 1', ['sin((x+30=1,2)'], ['sin²'], 0, 1),
 ('Solver + off: SIN x² as Casio', '2 DOWN DOWN EXE SIN SQUARE XTT PLUS 3 0 SHIFT LPAR 1', ['sin((x+30=1,2)'], ['sin²'], 1, 1),
 ('Solver + on: 2(x+1=8 left open', '2 DOWN DOWN EXE 2 LPAR XTT PLUS 1 SHIFT LPAR 8 EXE EXE', ['2(x+1=8'], ['2(x+1)=8'], 0, 1),
 ('Solver + off: 2(x+1=8 left open', '2 DOWN DOWN EXE 2 LPAR XTT PLUS 1 SHIFT LPAR 8 EXE EXE', ['2(x+1=8'], ['2(x+1)=8'], 1, 1),
]

def go(c):
    name, keys, want, never, van, since = c
    t = run(keys, van, since)
    return name, [w for w in want if w not in t] + ['NOT ' + n for n in never if n in t], t

with ThreadPoolExecutor(16) as ex: res = list(ex.map(go, CASES))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', t[:900])
    elif VERB: print('ok  ', name)
print('nov0fix1test passed %d of %d' % (len(CASES) - bad, len(CASES)))
sys.exit(1 if bad else 0)
