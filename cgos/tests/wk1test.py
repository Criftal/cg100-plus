#!/usr/bin/env python3
"""wk1test: the Working pages (TOOLS > Show Working, and the Vector setups' Working) of the AS
questions that had none before wk1 (cas_wk1.c, linmodel's gradient/intercept, the d2/dx2 template).
Each case: the keys, then the text drawn (SIM_TEXTLOG) must hold every expected piece, in Degree.
    python3 tests/wk1test.py [-v]"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv

LET = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
M = {'x': 'XTT', '+': 'PLUS', '-': 'MINUS', '*': 'MUL', '/': 'DIV', '(': 'LPAR', ')': 'RPAR', '^': 'POW', '>': 'RIGHT',
     '²': 'SQUARE', 'sqrt': 'SQRT', 'frac': 'FRAC', 'v': 'DOWN', '.': 'DOT', 'neg': 'SHIFT MINUS', ',': 'COMMA', 'cos': 'COS', '=': 'SHIFT LPAR'}
def K(spec):
    out = []
    for t in spec.split():
        if t in M: out.append(M[t])
        elif t.startswith('@'): out += ['ALPHA', LET[t[1]]]
        elif t.startswith('srch:'): out += ['SHIFT', 'CATALOG'] + [LET[c] for c in t[5:]]
        elif t.isdigit(): out += list(t)
        else: out.append(t)
    return ' '.join(out)

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\x87', '-'), ('\\xb9', '/'), ('\\x86', '√'), ('\\xa9', '×'),
       ('\\x9c', '°'), ('\\xe5\\xca', '⁻¹')]
def run(keys):
    env = dict(os.environ, SIM_APP='calc', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_DEG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD'): env.pop(k, None)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    err = r.stderr.decode('latin-1').splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    seen = []
    for l in err[last + 1:]:
        p = l.split(' ', 3)
        if len(p) == 4 and p[3].strip() and p[3] not in seen: seen.append(p[3])
    t = ' | '.join(seen)
    for a, b in SUB: t = t.replace(a, b)
    return t

W = ' TOOLS 5'                                   # Calculate: TOOLS > Show Working
P2 = W + ' PGDOWN'
LP = 'AC NEXTTAB TOOLS DOWN DOWN DOWN EXE '      # Vector tab > TOOLS > Lines & Planes
CASES = [
 # id, keys (K form unless raw), the pieces the page must show
 ('Q10 quadtp', K('srch:QUADT EXE ( neg 2 , 18 ) , ( neg 8 , 0 ) EXE') + W,
  ['Working: quadtp', 'Turning point form: y = a(x - p)² + q', 'Through (-8, 0): 0 = ', '0=36A+18', 'a = -']),
 ('T15 trigexact', K('srch:TRIGE EXE cos x ) = frac 5 v 6 EXE') + W,
  ['Use: sin²x + cos²x = 1', 'sin²x = 1 - (', 'x acute, so sin x > 0', '(√(11))/(6)']),
 ('T15 tan line', K('srch:TRIGE EXE cos x ) = frac 5 v 6 EXE') + P2, ['tan x = ', '(√(11))/(5)']),
 ('T16 cosrule', K('srch:COSRU EXE 7 , 8 , 60 EXE') + W,
  ['Cosine rule: c² = a² + b² - 2ab cos C', 'c² = 7² + 8² - 2×7×8×cos 60°', 'c² = 49 + 64 - 56', 'c² = 57', '55 (3 s']),
 ('T19 trisin', K('srch:TRISI EXE 5 , 7 , 120 EXE') + W, ['Area: Area = ', 'ab sin C', '×5×7×sin 120°', 'sin 120° = ', '(√(3))/(2)']),
 ('T20 cosrulea', K('srch:COSRULEA EXE 5 , 6 , 8 EXE') + W,
  ['The largest angle is opposite the longest', 'side, 8', '(5²+6²-8²)/(2×5×6)', '(1)/(20)', 'cos C < 0, so C is obtuse']),
 ('T20 angle', K('srch:COSRULEA EXE 5 , 6 , 8 EXE') + P2, ['C = cos⁻¹(', '86598398°']),
 ('D5 normal', K('CATALOG 2 1 4 sqrt x > > 4 EXE') + P2, ['Normal: y-8=-(x-4)', 'y=-x+12']),
 ('D11 d2/dx2', K('CATALOG 2 2 2 x ^ frac 5 v 2 > > > 4 EXE') + W, ['dy/dx = 5x', 'd²y/dx² = ', '(15√(x))/(2)']),
 ('D11 value', K('CATALOG 2 2 2 x ^ frac 5 v 2 > > > 4 EXE') + P2, ['At x = 4: d²y/dx² = ', '(15√(4))/(2)', ' = 15']),
 ('D13 gradpt', K('srch:GRADP EXE x ² - 5 x + 3 , 3 EXE') + W, ['dy/dx = 2x-5', '2x-5 = 3', ': y = -1', 'Point: (4, -1)']),
 ('E13 linmodel 1', K('srch:LINMO EXE 1 , neg 0 . 235 , 2 . 25 EXE') + W,
  ['Power model: y = ax', 'so log y = log a + n log x', 'Gradient: n = -0', 'Intercept: log a = 2', '177']),
 ('E14 linmodel 2', K('srch:LINMO EXE 2 , 0 . 1 , 2 EXE') + W,
  ['Exponential model: y = ab', 'so log y = log a + x log b', 'Gradient: log b = 0', '258925412', 'Intercept: log a = 2, so a = 10']),
 ('V1 vmag', K('srch:VMAG EXE ( 3 , neg 4 ) EXE') + W, ['|a| = ', '√(3²+(-4)²)', '√(25)', ' = 5', 'Unit vector = ', '(a)/(|a|)', '(3, -4) = (']),
 ('V2 vangle', K('srch:VANGL EXE ( 2 , 5 ) , ( 1 , 0 ) EXE') + W, ['b=2', '|a|=', '√(29)', '|b|=1']),
 ('V3 |AB|', K('srch:VMAG EXE ( 1 , 2 ) , ( 7 , 10 ) EXE') + W, ['AB = OB - OA = (7, 10) - (1, 2) = (6, 8)', '|AB| = ', '√(6²+8²)', ' = 10']),
 ('V4 vratio', K('srch:VRATI EXE ( 2 , neg 1 ) , ( 10 , 7 ) , 1 , 3 EXE') + W, ['AB = OB - OA = (8, 8)', 'AP:PB = 1:3, so AP = ', 'OP = (2, -1) + ']),
 ('V4 answer', K('srch:VRATI EXE ( 2 , neg 1 ) , ( 10 , 7 ) , 1 , 3 EXE') + P2, ['OP = (4, 1)']),
 ('V5 vpar', K('srch:VPAR EXE ( 2 , @K ) , ( 6 , neg 9 ) EXE') + W, ['Parallel: one is a multiple of the other', '(2)/(6)', '-18=6K', 'K=-3']),
 ('V6 length 15', K('srch:VMAG EXE ( 4 , neg 3 ) , 15 EXE') + W, ['|a| = ', ' = 5', 'Unit vector: ', 'Length 15: ', '(4, -3) = (12, -9)']),
 ('V7 vpgram', K('srch:VPGRA EXE ( 1 , 1 ) , ( 4 , 2 ) , ( 6 , 5 ) EXE') + W,
  ['ABCD a parallelogram: AD = BC', 'BC = OC - OB = (6, 5) - (4, 2) = (2, 3)', 'OD = OA + BC = (1, 1) + (2, 3) = (3, 4)']),
 ('V8 parallel to i', K('srch:VPAR EXE ( 2 + @K , neg 1 + 3 @K ) , ( 1 , 0 ) EXE') + W, ['Parallel to (1, 0): no j part, so', '3K-1=0', 'K=', 'Check: (']),
 ('P1 cexample', K('srch:CEXAM EXE @N ² + @N + 41 EXE') + W, ['Claim: N', 'is prime', 'N = 1: 43, prime', 'N = 4: 61, prime']),
 ('P1 counter', K('srch:CEXAM EXE @N ² + @N + 41 EXE') + P2, ['N = 6 to 39: all prime (34 cases)', ' = 1681 = 41', 'Not prime: a counter-example']),
 ('P2 nproof', K('srch:NPROO EXE @N + @N + 1 + @N + 2 EXE') + W, ['Collect: 3N+3', '= 3(N+1)', 'so this is a multiple of 3']),
 ('P2 answer', K('srch:NPROO EXE @N + @N + 1 + @N + 2 EXE'), ['Multiple of 3']),
 ('P4 nproof', K('srch:NPROO EXE ( @N + 1 ) ^ 3 > - @N ^ 3 EXE') + W,
  ['Expand: ', '+3N+1 = 3N(N+1) + 1', 'N(N+1) is even: one of N, N + 1 is even', 'N even, N = 2M: 12M', ') + 1: odd']),
 ('P4 odd case', K('srch:NPROO EXE ( @N + 1 ) ^ 3 > - @N ^ 3 EXE') + P2, ['N odd, N = 2M + 1: 12M', 'Odd in both cases']),
 ('P5 primes', K('srch:CEXAM EXE 2 ^ @P > - 1 EXE') + W, ['Try the primes P = 2, 3, 5, 7', 'P = 7: 127, prime']),
 ('P5 counter', K('srch:CEXAM EXE 2 ^ @P > - 1 EXE') + P2, ['P = 11: -1+2', ' = 2047 = 23×89', 'Not prime: a counter-example']),
 # the Vector setups (Lines & Planes): their Working
 ('setup magnitude', LP + 'DOWN DOWN DOWN DOWN DOWN EXE 3 EXE MINUS 4 EXE NEXTTAB TOOLS EXE',
  ['Working: Magnitude, Unit Vector', 'a=(3, -4)', 'Unit vector = ']),
 ('setup length', LP + 'DOWN DOWN DOWN DOWN DOWN EXE 4 EXE MINUS 3 EXE DOWN 1 5 EXE NEXTTAB TOOLS EXE', ['a=(4, -3), Length=15', '(4, -3) = (12, -9)']),
 ('setup distance', LP + 'UP UP UP UP EXE 1 EXE 2 EXE DOWN 7 EXE 1 0 EXE NEXTTAB TOOLS EXE', ['Working: Distance AB', 'AB = OB - OA = (7, 10) - (1, 2) = (6, 8)']),
 ('setup divide', LP + 'UP UP UP EXE 2 EXE MINUS 1 EXE DOWN 1 0 EXE 7 EXE DOWN 1 EXE 3 EXE NEXTTAB TOOLS EXE', ['A=(2, -1), B=(10, 7), m=1, n=3', 'AB = OB - OA = (8, 8)']),
 ('setup parallel', LP + 'UP UP EXE 2 EXE ALPHA LPAR EXE DOWN 6 EXE MINUS 9 EXE NEXTTAB TOOLS EXE', ['u=(2, K), v=(6, -9)', '-18=6K', 'K=-3']),
 ('setup parallelogram', LP + 'UP EXE 1 EXE 1 EXE DOWN 4 EXE 2 EXE DOWN 6 EXE 5 EXE NEXTTAB TOOLS EXE', ['OD = OA + BC = (1, 1) + (2, 3) = (3, 4)']),
 ('popup lists them', LP + 'UP', ['Divide AB in m:n', 'Parallel Vectors: Find k', 'Parallelogram: 4th Corner']),
 # limits: what each says when it cannot
 ('cexample none', K('srch:CEXAM EXE @N - @N + 7 EXE'), ['Math ERROR', 'cexample(f): f in N, or P for']),
 ('cosrulea not a triangle', K('srch:COSRULEA EXE 1 , 2 , 8 EXE'), ['cosrulea(a, b, c): three sides']),
]

def go(c):
    name, keys, want = c
    t = run(keys)
    return name, [w for w in want if w not in t], t

with ThreadPoolExecutor(16) as ex: res = list(ex.map(go, CASES))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', t[:900])
    elif VERB: print('ok  ', name)
print('wk1test passed %d of %d' % (len(CASES) - bad, len(CASES)))
sys.exit(1 if bad else 0)
