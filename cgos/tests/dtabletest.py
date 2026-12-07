#!/usr/bin/env python3
"""dtabletest (issue 17): Distribution > Discrete (Table) (a CG100+ extra) has Find:, From=, To= under the table, and
the Result gives P(From<=X<=To) as it is written: P(1<=X<5)=P(1<=X<=4), =the probabilities added, =the total.
AQA 7357/3 Jun23 Q15(b): P(N=n) = 0.14, 0.37, 0.9k, 0.25, 0.4k, 1.7k, 0 for n = 0..6, "Find the value of
P(1 <= N < 5)" (M1 A1 k = 0.08, M1 0.37+0.9k+0.25+0.4k, A1 0.724). The novice's keys from HOME, the text and
maths drawn after the last key (SIM_TEXTLOG, SIM_MATHLOG) and the Working's rows. Expected values worked out here
with exact fractions, not taken from the code. From and To left empty: the Result as before (k, E(X), Var(X), SD).
Issue 98, AQA 7357/3 Nov21 Q16: two letters (7c, 5c, 3c, c, k): 16c+k=1 and P(X>=3)=c+k instead of Math ERROR, never a
value, then Equation > Simultaneous gives c=1/40, k=3/5.
    python3 tests/dtabletest.py [-v]"""
import math, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction as F
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv

LE, GE, DIV, ROOT = '\x10', '\x12', '\xb9', '\x86'         # Casio's <=, >=, the fraction bar (linear), square root

# Q15(b): the table as typed, k from the total 1, then every P(N=n)
X = [0, 1, 2, 3, 4, 5, 6]
K = (1 - F('0.14') - F('0.37') - F('0.25')) / (F('0.9') + F('0.4') + F('1.7'))
PN = [F('0.14'), F('0.37'), F('0.9') * K, F('0.25'), F('0.4') * K, F('1.7') * K, F(0)]
assert sum(PN) == 1
E = sum(x * p for x, p in zip(X, PN))
VAR = sum(x * x * p for x, p in zip(X, PN)) - E * E

def frac(v): return '(%d)%s(%d)' % (v.numerator, DIV, v.denominator) if v.denominator != 1 else str(v.numerator)
def dec(v): return '%.10g' % float(v)
def terms(xs, f): return '+'.join(f(PN[x]) for x in xs)
def prob(test): return sum(PN[x] for x in X if test(x))

TABLE = ('HOME RIGHT RIGHT OK ' + 'DOWN ' * 8 + 'OK '                 # Distribution > Discrete (Table), the 9th row
         '0 EXE 0 DOT 1 4 EXE 1 EXE 0 DOT 3 7 EXE 2 EXE 0 DOT 9 ALPHA LPAR EXE 3 EXE 0 DOT 2 5 EXE '
         '4 EXE 0 DOT 4 ALPHA LPAR EXE 5 EXE 1 DOT 7 ALPHA LPAR EXE 6 EXE 0 EXE')
def find(pick, lo, hi):
    """from the empty row under the table: Find (pick 1-4 from its list), From=, To= (None: left empty)"""
    k = 'DOWN' + (' OK %d' % pick if pick else '') + ' DOWN'
    for v in (lo, hi): k += ' ' + (' '.join({'.': 'DOT', '-': 'MINUS'}.get(c, c) for c in str(v)) + ' EXE' if v is not None else 'DOWN')
    return k
Q15B = TABLE + ' ' + find(2, 1, 5) + ' NEXTTAB'                 # P(From<=X<To), From 1, To 5

def run(keys, vanilla=False):
    """the strings and maths drawn after the last key (TEXT / MATH, as (y, kind, text)), and every WORK row"""
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_FULL', 'SIM_PANEL'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    err = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), r.stderr.decode('latin-1')).splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    shown = []
    for l in err[last + 1:]:
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4: shown.append((int(p[2]), p[0], p[3]))
    work = [l[5:] for l in err if l.startswith('WORK ')]
    return shown, work

def strings(shown, work): return [s for _, _, s in shown] + ['WORK ' + w for w in work]
def has(*want): return lambda sh, wk: [w for w in want if not any(w in s for s in strings(sh, wk))]
def exact(*want): return lambda sh, wk: [w for w in want if w not in strings(sh, wk)]     # a whole string drawn
def lacks(*never): return lambda sh, wk: [n + ' (drawn)' for n in never if any(n in s for s in strings(sh, wk))]
def both(*t): return lambda sh, wk: sum((f(sh, wk) for f in t), [])
def above(a, b):
    """the row with a is drawn above the row with b (the screen's order)"""
    def t(sh, wk):
        ya = [y for y, _, s in sh if a in s]; yb = [y for y, _, s in sh if b in s]
        return [] if ya and yb and ya[0] < yb[0] else ['%s above %s' % (a, b)]
    return t

# issue 98: AQA 7357/3 Nov21 Q16: P(X=x) = c(7-2x) for x = 0..3, k for x = 4. (a) show that 16c+k=1 (M1 R1),
# (b) P(X>=3) = 5/8: c and k (M1 c+k=5/8, A1 c=1/40, k=3/5). Two letters: no value from the table, but the
# lines a student writes, then Equation > Simultaneous. The equations and the answers worked out here.
Q16C = [7 - 2 * x for x in range(4)]                             # c's coefficient in P(X=0..3): 7, 5, 3, 1
def cterm(a): return 'c' if a == 1 else '%dc' % a
Q16SUM = '+'.join(cterm(a) for a in Q16C) + '+k=1'               # 7c+5c+3c+c+k=1, the five added
Q16EQ = '%s+k=1' % cterm(sum(Q16C))                              # 16c+k=1
Q16GE = '+'.join([cterm(Q16C[x]) for x in range(4) if x >= 3] + ['k'])     # P(X>=3) = P(X=3)+P(X=4) = c+k
PB = F(5, 8)
QC = (1 - PB) / (sum(Q16C) - Q16C[3])                            # 16c+k=1 take c+k=5/8: 15c = 3/8
QK = PB - Q16C[3] * QC
assert Q16EQ == '16c+k=1' and Q16GE == 'c+k' and (QC, QK) == (F(1, 40), F(3, 5))     # the mark scheme's 1/40, 3/5
Q16TAB = ('HOME 3 ' + 'DOWN ' * 8 + 'OK ' + ' '.join('%d EXE %s ALPHA SQRT EXE' % (x, ' '.join(str(a)) if a > 1 else '')
          for x, a in enumerate(Q16C)) + ' 4 EXE ALPHA LPAR EXE').replace('  ', ' ')
Q16FN = ('HOME 3 ' + 'DOWN ' * 8 + 'OK ' + ' '.join('%d EXE ALPHA SQRT LPAR 7 MINUS 2 MUL %d RPAR EXE' % (x, x)
         for x in range(4)) + ' 4 EXE ALPHA LPAR EXE')            # the critique's keys: c(7-2x) as printed
Q16B = Q16TAB + ' ' + find(None, 3, None) + ' NEXTTAB'          # Find: P(From<=X<=To), From 3, To empty
Q16NEXT = 'then Equation > Simultaneous (c as X, k as Y)'
def num(v): return ' '.join(str(v.numerator)) + ('' if v.denominator == 1 else ' FRAC ' + ' '.join(str(v.denominator)))
SIMUL = 'HOME 2 OK OK ' + ' EXE '.join(num(F(v)) for v in (sum(Q16C), 1, 1, Q16C[3], 1, PB)) + ' EXE EXE'
def once(s):
    """s is one Working row, not two"""
    return lambda sh, wk: [] if sum(w == s for w in wk) == 1 else ['WORK %s once (%d)' % (s, sum(w == s for w in wk))]

S = prob(lambda x: 1 <= x < 5)                                   # 181/250 = 0.724 (the mark scheme's 0.724)
assert S == F(181, 250) and dec(S) == '0.724'
STEP = 'P(1%sX<5)=P(1%sX%s4)' % (LE, LE, LE)
CASES = [
    # the Setup: three rows under the table, Find's list in the question's shape, Input Descriptions
    ('setup: Find, From, To under the table', 'HOME RIGHT RIGHT OK ' + 'DOWN ' * 8 + 'OK',
     has('x', 'P(X=x)', 'Find:', 'P(From%sX%sTo)' % (LE, LE), 'From=', 'To=')),
    ('setup: Find lists the four shapes', TABLE + ' DOWN OK',
     has('P(From%sX%sTo)' % (LE, LE), 'P(From%sX<To)' % LE, 'P(From<X%sTo)' % LE, 'P(From<X<To)')),
    ('setup: the picked shape, From and To shown', TABLE + ' ' + find(2, 1, 5),
     both(has('Find:', 'P(From%sX<To)' % LE, 'From=', 'To='), lacks('P(From%sX%sTo)' % (LE, LE)))),
    ('setup: Input Descriptions say what Find is', 'HOME RIGHT RIGHT OK ' + 'DOWN ' * 8 + 'OK TOOLS 1 DOWN DOWN DOWN DOWN',
     has('Find: the probability, with <')),
    # Q15(b): k first (M1 A1), then P(1<=N<5) as written (M1 A1)
    ('Q15b: k=2/25 first', Q15B, both(has('k=' + frac(K)), above('k=', STEP))),
    ('Q15b: the < step, X<5 is X<=4', Q15B, has(STEP)),
    ('Q15b: the probabilities added', Q15B, has(terms([1, 2, 3, 4], frac))),
    ('Q15b: the total, 181/250', Q15B + ' DOWN DOWN', has(frac(S))),
    ('Q15b: FORMAT: 0.37+0.072+0.25+0.032', Q15B + ' FORMAT', has(terms([1, 2, 3, 4], dec), dec(S), 'k=' + dec(K))),
    ('Q15b: FORMAT: E(X), Var(X) still there', Q15B + ' FORMAT', has('E(X)=' + dec(E), 'Var(X)=' + dec(VAR))),
    ('Q15b: FORMAT: SD under them', Q15B + ' FORMAT DOWN DOWN DOWN', has('SD=', dec(F(math.sqrt(VAR))))),
    ('Q15b: not P(5) added in', Q15B + ' FORMAT', lacks(dec(prob(lambda x: 1 <= x <= 5)), dec(PN[5]))),
    ('Q15b: Show Working', Q15B + ' TOOLS EXE',
     has('WORK So k=' + frac(K), 'WORK ' + STEP, 'WORK =P(X=1)+P(X=2)+P(X=3)+P(X=4)',
         'WORK =' + terms([1, 2, 3, 4], frac), 'WORK =' + frac(S))),
    # From and To left empty: the Result as before, nothing about a probability
    ('empty: k, E(X) as before', TABLE + ' NEXTTAB', both(has('k=' + frac(K), 'E(X)=' + frac(E)), lacks('P('))),
    # crif1: our Result has Working rows under SD (one DOWN less); as decimals all four fit (no DOWN)
    ('empty: Var(X), SD as before', TABLE + ' NEXTTAB DOWN DOWN', has('Var(X)=' + frac(VAR), 'SD=', '(%s(157926))%s(250)' % (ROOT, DIV))),
    ('empty: FORMAT as before', TABLE + ' NEXTTAB FORMAT',
     both(has('k=' + dec(K), 'E(X)=' + dec(E), 'Var(X)=' + dec(VAR), dec(F(math.sqrt(VAR)))), lacks('P('))),
    ('empty: Working as before', TABLE + ' NEXTTAB TOOLS EXE',
     both(has('WORK So k=' + frac(K), 'WORK E(X)=\xe5\x9bxp=' + frac(E)), lacks('WORK P(1', 'WORK =P(X'))),
    ('empty: a shape picked, no ends: none', TABLE + ' DOWN OK 4 NEXTTAB', lacks('P(')),
    # the other shapes; <= at both ends needs no step
    ('at most: P(1<=X<=4), no step', TABLE + ' ' + find(None, 1, 4) + ' NEXTTAB DOWN',
     both(has('P(1%sX%s4)' % (LE, LE), terms([1, 2, 3, 4], frac)), lacks('<'))),
    ('at most: the same total', TABLE + ' ' + find(None, 1, 4) + ' NEXTTAB FORMAT', has(dec(S))),
    ('up to 5 takes P(5) in', TABLE + ' ' + find(1, 1, 5) + ' NEXTTAB FORMAT',
     has('P(1%sX%s5)' % (LE, LE), dec(prob(lambda x: 1 <= x <= 5)))),
    ('fewer than 2: P(X<2)=P(X<=1)', TABLE + ' ' + find(2, None, 2) + ' NEXTTAB FORMAT',
     has('P(X<2)=P(X%s1)' % LE, terms([0, 1], dec), dec(prob(lambda x: x < 2)))),
    ('more than 3: P(X>3)=P(X>=4)', TABLE + ' ' + find(3, 3, None) + ' NEXTTAB FORMAT',
     has('P(X>3)=P(X%s4)' % GE, dec(prob(lambda x: x > 3)))),
    ('both strict: P(1<X<5)=P(2<=X<=4)', TABLE + ' ' + find(4, 1, 5) + ' NEXTTAB FORMAT',
     has('P(1<X<5)=P(2%sX%s4)' % (LE, LE), terms([2, 3, 4], dec), dec(prob(lambda x: 1 < x < 5)))),
    ('one value: no sum, P(X=3)', TABLE + ' ' + find(None, 3, 3) + ' NEXTTAB FORMAT',
     both(has('P(3%sX%s3)' % (LE, LE), dec(PN[3])), lacks('+'))),
    ('none in range: 0', TABLE + ' ' + find(None, 5, 1) + ' NEXTTAB FORMAT', both(has('P(5%sX%s1)' % (LE, LE)), exact('0'))),
    # x values that are not whole numbers: the sum is still over the table's x, no X<5-is-X<=4 step
    ('halves: no step, the right x', 'HOME RIGHT RIGHT OK ' + 'DOWN ' * 8 + 'OK 0 DOT 5 EXE 0 DOT 2 EXE 1 DOT 5 EXE 0 DOT 3 EXE '
     '2 DOT 5 EXE 0 DOT 5 EXE ' + find(2, 0.5, 2.5) + ' NEXTTAB FORMAT',
     both(has('P(0.5%sX<2.5)' % LE, '0.2+0.3'), exact('0.5'), lacks('=P(0.5'))),
    # the keys as the other forms take them: EXE moves on, DEL empties, a From that is not a number
    ('EXE on Find moves to From', TABLE + ' DOWN EXE 1 EXE 4 EXE EXE', has('P(1%sX%s4)' % (LE, LE))),
    ('DEL empties To: P(X>=1)', TABLE + ' ' + find(None, 1, 4) + ' UP DEL NEXTTAB FORMAT',
     has('P(X%s1)' % GE, dec(prob(lambda x: x >= 1)))),
    ('From not a number: says so', TABLE + ' DOWN DOWN 1 PLUS EXE 4 EXE NEXTTAB', has('From: a number')),
    ('empty table: as before', 'HOME RIGHT RIGHT OK ' + 'DOWN ' * 8 + 'OK DOWN DOWN 1 EXE 4 EXE NEXTTAB', has('Fill in the table')),
    # issue 98, Nov21 Q16: two letters. (a) the five P(X=x) added to 1 (M1 R1), never a value, no Math ERROR
    ('Q16a: 16c+k=1, no Math ERROR', Q16TAB + ' NEXTTAB', both(exact(Q16EQ), lacks('ERROR', 'E(X)', 'Var(X)', 'SD='))),
    ('Q16a: the five added to 1', Q16TAB + ' NEXTTAB',
     has('P(X=x): (%s, k)' % ', '.join(cterm(a) for a in Q16C), 'Total probability = 1: ' + Q16SUM, 'So ' + Q16EQ)),
    ('Q16a: Working, no value', Q16TAB + ' NEXTTAB TOOLS EXE',
     both(has('WORK Total probability = 1: ' + Q16SUM, 'WORK So ' + Q16EQ, 'WORK Two letters: a second equation is needed,',
              'WORK ' + Q16NEXT), lacks('So c', 'So k', 'E(X)'))),
    ('Q16a: typed c(7-2x) as printed', Q16FN + ' NEXTTAB TOOLS EXE',
     has('WORK P(X=x): (%s, k)' % ', '.join(cterm(a) for a in Q16C), 'WORK Total probability = 1: ' + Q16SUM, 'WORK So ' + Q16EQ)),
    # (b) Find From=3: P(X>=3) in the letters (M1), then where the second equation goes
    ('Q16b: P(X>=3)=c+k under 16c+k=1', Q16B, both(exact(Q16EQ, 'P(X%s3)' % GE, Q16GE), above(Q16EQ, 'P(X%s3)' % GE))),
    ('Q16b: Working: P(X=3)+P(X=4), c+k once', Q16B + ' TOOLS EXE',
     both(has('WORK P(X%s3)=P(X=3)+P(X=4)' % GE, 'WORK Two letters: set this equal to the value given,', 'WORK ' + Q16NEXT),
          once('=' + Q16GE), lacks('So c', 'So k', 'E(X)'))),
    ('Q16b: where to go next, on the Result', Q16B + ' DOWN DOWN DOWN', has('Two letters: set this equal', 'Equation > Simultaneous')),
    ('Q16b: Equation > Simultaneous: c=0.025, k=0.6', SIMUL, both(exact(dec(QC), dec(QK)), has(frac(QC)))),
    # + off: Distribution has no Discrete (Table)
    ('vanilla: no Discrete (Table)', 'HOME RIGHT RIGHT OK ' + 'DOWN ' * 8, lacks('Discrete (Table)', 'Find:')),
]

def cas(cmd):
    """the typed command in Calculate (sim --cas): its answer, for dtable( unchanged"""
    env = dict(os.environ, SIM_CASTEXT='1')
    r = subprocess.run([SIM, '--cas', cmd], env=env, capture_output=True, timeout=60)
    return (r.stdout.split(b'\nP6\n')[0] + b'\n' + r.stderr).decode('latin-1')    # (a picture follows the answer)

def go(c):
    name, keys, test = c
    sh, wk = run(keys, vanilla=name.startswith('vanilla'))
    return name, test(sh, wk) if sh else ['nothing drawn'], strings(sh, wk)

with ThreadPoolExecutor(8) as ex: res = list(ex.map(go, CASES))
# the Calculate command is not changed: no probability in its answer
t = cas('dtable((0,1,2),(1/4,1/2,1/4))')
res.append(('Calculate dtable( unchanged', [] if 'E(X)=1,Var(X)=(1)%s(2)}' % DIV in t and 'P(' not in t else ['E(X)=1, Var(X)=1/2, no P( in: ' + t[:200]], [t]))
# two letters typed in Calculate: the equation, no value; three letters: still Math ERROR
t = cas('dtable((0,1,2,3,4),(7C,5C,3C,C,K))')
res.append(('Calculate dtable( two letters: 16C+K=1', [] if '{16C+K=1}' in t and 'E(X)' not in t else ['{16C+K=1} in: ' + t[:200]], [t]))
t = cas('dtable((0,1,2),(A,B,C))')
res.append(('Calculate dtable( three letters: error', [] if 'ERROR' in t and '=' not in t.split('ERROR')[0] else ['ERROR in: ' + t[:200]], [t]))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', ' | '.join(t)[:900])
    elif VERB: print('ok  ', name)
print('dtabletest passed %d of %d' % (len(res) - bad, len(res)))
sys.exit(1 if bad else 0)
