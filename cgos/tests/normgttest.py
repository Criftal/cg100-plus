#!/usr/bin/env python3
"""normgttest (issue 5): the Normal forms' probability rows take "greater than" (OK on the row: a list,
less than / greater than). AQA 7357/3 Jun23 Q16(b): "60% ... less than 5.9 cm", "20% ... greater than
6.1 cm", find the mean and standard deviation. The novice's keys from HOME (Distribution > Normal > TOOLS >
Find mu and sigma), the text drawn after the last key (SIM_TEXTLOG: TEXT rows, and the Working's WORKQ /
WORK rows). Expected numbers from math.erf here (inverse normal by bisection), not from the code: results
as the form shows them (10 significant digits), Working values to 5. Extras on (the Formula Solver is
CG100+'s own); the vanilla case sets SIM_VANILLA=1.
AQA 7357/3 Nov21 Q18(b)(i): "Given that P(Y < 346) = 0.975, show that 346 - mu = 1.96 sigma": Find x, P, mu or sigma
with mu and sigma both unknown writes that line (x - mu = z sigma) after (x-mu)/sigma = z, both tails and a negative z
(z from statistics.NormalDist here); never with mu or sigma given, x unknown or two values.
AQA 7357/3 Nov20 Q17(b): "Determine the lifetime exceeded by 90%" (N(8, 1.5^2)): the "greater than" side also says
"exceeds" (status bar, list, Input Descriptions), so P(X>x) = 0.9 is picked: x = 6.0777, not 9.9223 (P(X<x) = 0.9).
    python3 tests/normgttest.py [-v]"""
import math, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from statistics import NormalDist
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv

def Phi(z): return 0.5 * (1 + math.erf(z / math.sqrt(2)))
def inv(p):
    lo, hi = -10.0, 10.0
    for _ in range(200):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if Phi(mid) < p else (lo, mid)
    return (lo + hi) / 2
def r10(v): return ('%.10g' % v).replace('-', '\x87')      # a result row (Casio's negative sign)
def r5(v): return '%.5g' % v                    # a Working value

# Q16(b): P(X<5.9) = 0.6, P(X>6.1) = 0.2, so P(X<6.1) = 0.8
Z1, Z2 = inv(0.6), inv(1 - 0.2)
SG = (6.1 - 5.9) / (Z2 - Z1)
MU = 5.9 - SG * Z1
# the same form, both "greater than": P(X>50) = 0.2, P(X>40) = 0.9
B1, B2 = inv(0.8), inv(0.1)
BSG = (50 - 40) / (B1 - B2)
BMU = 50 - BSG * B1
# Find x, P, mu or sigma: P(X>x) = 0.05 with N(100, 15^2); P(X>120) with N(100, 15^2)
X05 = 100 + 15 * inv(0.95)
P120 = 1 - Phi(20 / 15)

S1, S2, M, S = '\xe5\xd1', '\xe5\xd2', '\xe6\x4b', '\xe6\x51'        # subscript 1, 2, mu, sigma (Casio codes)
NS = 'HOME RIGHT RIGHT OK DOWN OK TOOLS DOWN DOWN OK'                 # Distribution > Normal > Tools > Find mu and sigma
N1 = 'HOME RIGHT RIGHT OK DOWN OK TOOLS DOWN OK'                      # ... > Find x, P, mu or sigma
TO_P2 = NS + ' 5 DOT 9 EXE 0 DOT 6 EXE DOWN 6 DOT 1 EXE'             # x1 5.9, P(X<x1) 0.6, x2 6.1: on the second P row
Q16B = TO_P2 + ' OK DOWN OK 0 DOT 2 EXE NEXTTAB'                      # OK, "greater than", 0.2, Execute
OLD = TO_P2 + ' 0 DOT 2 EXE NEXTTAB'                                  # the novice's keys before: 0.2 under P(X<x2)
LESS = TO_P2 + ' 0 DOT 8 EXE NEXTTAB'                                 # the "less than" route, 0.8 typed
RESULT = [r10(Z1), r10(Z2), r10(MU), r10(SG)]                          # 0.2533471031 0.8416212336 5.813867672 0.3399775541

def run(keys, vanilla=False, store=None, app='os'):
    """the strings drawn after the last key (TEXT), and every WORKQ / WORK row of the run"""
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if store: env['SIM_STORE'] = store
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    err = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), r.stderr.decode('latin-1')).splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    text = [l.split(' ', 3)[3] for l in err[last + 1:] if l.startswith('TEXT ') and len(l.split(' ', 3)) == 4]
    work = [l.split(' ', 1)[1] for l in err if l.startswith('WORK') and ' ' in l]
    return text + work

def two_runs(first, second):
    """first, then second in a fresh start with the same store (SAVE1)"""
    d = tempfile.mkdtemp(prefix='normgt')
    try:
        run(first, store=d)
        return run(second, store=d)
    finally:
        shutil.rmtree(d, ignore_errors=True)

def has(*want): return lambda t: [w for w in want if w not in ' | '.join(t)]
def lacks(*never): return lambda t: [n + ' (drawn)' for n in never if n in ' | '.join(t)]
def both(a, b): return lambda t: a(t) + b(t)
def flat(*want): return lambda t: [w for w in want if w not in ' '.join(t)]      # rows wrapped at spaces, joined again
def after(a, b): return lambda t: [] if a in t and t[t.index(a) + 1:t.index(a) + 2] == [b] else ['%s, right after %s' % (b, a)]

# Nov21 Q18(b)(i): x 346, P(X<x) 0.975, mu and sigma unknown (the critique's keys, HOME 3 > Normal > TOOLS > Find x, P, mu
# or sigma). The Working's line times sigma is the "show that" (R1); with P(X<336) = 0.14 it is the mark scheme's
# (b)(ii) line 336 - mu = -1.08 sigma. Working values to 5 figures, Casio's negative sign
ZN = NormalDist().inv_cdf
def w5(v): return r5(v).replace('-', '\x87')
DIV = '\xb9'
Q18 = 'HOME 3 DOWN OK TOOLS DOWN OK 3 4 6 EXE 0 DOT 9 7 5 EXE NEXTTAB'
STD346 = '%s = (346-%s)%s(%s)' % (w5(ZN(0.975)), M, DIV, S)                  # 1.96 = (346-mu)/(sigma)
SHOW346 = '346 - %s = %s%s' % (M, w5(ZN(0.975)), S)                          # 346 - mu = 1.96 sigma
STD336 = '%s = (336-%s)%s(%s)' % (w5(ZN(0.14)), M, DIV, S)
SHOW336 = '336 - %s = %s%s' % (M, w5(ZN(0.14)), S)                           # 336 - mu = -1.0803 sigma
NO_SHOW = ' - %s = ' % M                                                     # no "x - mu =" line

# Nov20 Q17(b): X ~ N(8, 1.5^2), "the lifetime exceeded by 90%": P(X>x) = 0.9, so P(X<x) = 0.1 and x = 8 + 1.5 z.
# The critique's keys from HOME (Distribution > Normal > TOOLS > Find x, P, mu or sigma, the P row, OK, 2)
ZQ17 = inv(0.1)
XQ17 = 8 + 1.5 * ZQ17                                                         # 6.0776726517 (P(X<x) = 0.9: 9.9223)
Q17 = 'HOME 3 DOWN OK TOOLS DOWN OK'
Q17B = Q17 + ' DOWN OK 2 0 DOT 9 EXE DOWN 8 EXE 1 DOT 5 EXE NEXTTAB'

WORK_Q16B = ['P(X > 6.1) = 0.2, so P(X < 6.1) = 1 - 0.2 = 0.8',
             'Inverse normal: P(Z < z%s) = 0.6, so z%s = %s' % (S1, S1, r5(Z1)),
             'Inverse normal: P(Z < z%s) = 0.8, so z%s = %s' % (S2, S2, r5(Z2)),
             '5.9 = %s + %s%s' % (M, r5(Z1), S), '6.1 = %s + %s%s' % (M, r5(Z2), S),
             '%s = %s' % (S, r5(SG)), '%s = %s' % (M, r5(MU))]
CASES = [
    # on the P(X<x2) row: the status bar says how to say "greater than"
    ('Q16b: hint on the probability row', TO_P2, has('[OK]: greater than, exceeds', 'P(X<x' + S2)),
    ('Q16b: OK opens the list', TO_P2 + ' OK', has('P(X<x%s): less than' % S2, 'P(X>x%s): greater than, exceeds' % S2)),
    ('Q16b: picked, the row reads P(X>x2)', TO_P2 + ' OK DOWN OK', has('P(X>x' + S2, '[OK]: less than')),
    ('Q16b: the other row stays P(X<x1)', TO_P2 + ' OK DOWN OK UP UP UP', has('P(X<x' + S1, 'P(X>x' + S2)),
    # the answer the mark scheme wants: z-values, mu and sigma
    ('Q16b: z1, z2, mu, sigma', Q16B, has(*RESULT)),
    ('Q16b: picked with the number key', TO_P2 + ' OK 2 0 DOT 2 EXE NEXTTAB', has(*RESULT)),
    ('Q16b: Working, what was given', Q16B + ' FORMAT', has('P(X<x%s)=0.6' % S1, 'P(X>x%s)=0.2' % S2)),
    ('Q16b: Working, 1 - 0.2 and the two equations', Q16B + ' FORMAT', has(*WORK_Q16B)),
    ('Q16b: Working from Tools > Show Working', Q16B + ' TOOLS 2', has(*WORK_Q16B)),
    ('Q16b: from Equation > Formula Solver', ('equation', 'TOOLS 2 2 5 DOT 9 EXE 0 DOT 6 EXE DOWN 6 DOT 1 EXE OK 2 0 DOT 2 EXE NEXTTAB'),
     has(*RESULT)),
    # the novice's old keys: still no solution, and now it names the probability rows
    ('Q16b old keys: No Solution', OLD, has('No Solution', 'P(X<x%s), P(X<x%s)' % (S1, S2))),
    ('Q16b old keys: not the x rows', OLD, lacks('check x' + S1)),
    # "less than" (0.8 typed): the same answers and Working as before, no 1 - p line
    ('less than: z1, z2, mu, sigma', LESS, has(*RESULT)),
    ('less than: Working as before', LESS + ' FORMAT', both(has(*WORK_Q16B[1:]), lacks('P(X >'))),
    ('less than: hint and row unchanged', TO_P2 + ' 0 DOT 8 EXE UP', has('P(X<x' + S2, '0.8', '[OK]: greater than, exceeds')),
    # back to "less than" from the list
    ('back to less than', TO_P2 + ' OK 2 OK 1', both(has('P(X<x' + S2, '[OK]: greater than, exceeds'), lacks('P(X>x' + S2))),
    # both statements "greater than"
    ('both greater than: mu, sigma', NS + ' 5 0 EXE OK 2 0 DOT 2 EXE DOWN 4 0 EXE OK 2 0 DOT 9 EXE NEXTTAB',
     has(r10(B1), r10(B2), r10(BMU), r10(BSG))),
    # a "greater than" value out of range: the error names the row as shown
    ('range error names P(X>x2)', TO_P2 + ' OK 2 1 DOT 5 EXE NEXTTAB', has('P(X>x%s) must be between 0 and 1' % S2)),
    # Find x, P, mu or sigma: the same row choice
    ('one value: x from P(X>x)', N1 + ' DOWN OK 2 0 DOT 0 5 EXE DOWN 1 0 0 EXE 1 5 EXE NEXTTAB', has(r10(X05))),
    ('one value: Working 1 - 0.05', N1 + ' DOWN OK 2 0 DOT 0 5 EXE DOWN 1 0 0 EXE 1 5 EXE NEXTTAB FORMAT',
     has('P(X > x) = 0.05, so P(X < x) = 1 - 0.05 = 0.95', 'x = %s' % r5(X05))),
    ('one value: P(X>120)', N1 + ' 1 2 0 EXE OK 2 DOWN DOWN 1 0 0 EXE 1 5 EXE NEXTTAB', has('P(X>x)', r10(P120))),
    ('one value: Working P(X>120)', N1 + ' 1 2 0 EXE OK 2 DOWN DOWN 1 0 0 EXE 1 5 EXE NEXTTAB FORMAT',
     has('P(X < 120) = P(Z < 1.3333) = %s' % r5(1 - P120), 'P(X > 120) = 1 - %s = %s' % (r5(1 - P120), r5(P120)))),
    # Nov21 Q18(b)(i): mu and sigma unknown: 346 - mu = 1.96 sigma right after (346-mu)/(sigma) = 1.96, by FORMAT and by Tools
    ('Q18b(i): Working, 346 - mu = 1.96 sigma', Q18 + ' FORMAT',
     both(has('Inverse normal: P(Z < z) = 0.975, so z = %s' % w5(ZN(0.975)), '%s = ?' % M, '%s = ?' % S), after(STD346, SHOW346))),
    ('Q18b(i): from Tools > Show Working', Q18 + ' TOOLS OK', after(STD346, SHOW346)),
    ('Q18b(i): result screen as before', Q18, has('z', r10(ZN(0.975)), '?', 'TOOLS: Working')),
    ('Q18b(i) greater than: P(X>346) = 0.025', 'HOME 3 DOWN OK TOOLS DOWN OK 3 4 6 EXE OK 2 0 DOT 0 2 5 EXE NEXTTAB FORMAT',
     both(has('P(X > 346) = 0.025, so P(X < 346) = 1 - 0.025 = 0.975'), after(STD346, SHOW346))),
    ('Q18b(i) negative z: P(X<336) = 0.14', 'HOME 3 DOWN OK TOOLS DOWN OK 3 3 6 EXE 0 DOT 1 4 EXE NEXTTAB FORMAT',
     after(STD336, SHOW336)),
    ('Q18b(i) greater than, negative z: P(X>336) = 0.86', 'HOME 3 DOWN OK TOOLS DOWN OK 3 3 6 EXE OK 2 0 DOT 8 6 EXE NEXTTAB FORMAT',
     both(has('P(X > 336) = 0.86, so P(X < 336) = 1 - 0.86 = 0.14'), after(STD336, SHOW336))),
    ('Q18b(i) z given: x 346, z 1.96', 'HOME 3 DOWN OK TOOLS DOWN OK 3 4 6 EXE DOWN 1 DOT 9 6 EXE NEXTTAB FORMAT',
     both(has('P(X < 346) = P(Z < 1.96) = %s' % r5(NormalDist().cdf(1.96))), after(STD346, SHOW346))),
    # not with mu or sigma given, x unknown, or two values (Q18(b)(ii): its own 346 = mu + 1.96 sigma)
    ('Q18b(i) mu given: no times-sigma line', 'HOME 3 DOWN OK TOOLS DOWN OK 3 4 6 EXE 0 DOT 9 7 5 EXE DOWN 3 4 0 EXE NEXTTAB FORMAT',
     both(has('%s = %s' % (S, r5((346 - 340) / ZN(0.975)))), lacks(NO_SHOW))),
    ('Q18b(i) sigma given: no times-sigma line', 'HOME 3 DOWN OK TOOLS DOWN OK 3 4 6 EXE 0 DOT 9 7 5 EXE DOWN DOWN 3 EXE NEXTTAB FORMAT',
     both(has('%s = %s' % (M, r5(346 - 3 * ZN(0.975)))), lacks(NO_SHOW))),
    ('Q18b(i) x unknown too: no times-sigma line', 'HOME 3 DOWN OK TOOLS DOWN OK DOWN 0 DOT 9 7 5 EXE NEXTTAB FORMAT',
     both(has('x = ?', '%s = ?' % M), lacks(NO_SHOW))),
    ('Q18b(ii) two values: Working as before', 'HOME 3 DOWN OK TOOLS DOWN DOWN OK 3 4 6 EXE 0 DOT 9 7 5 EXE DOWN 3 3 6 EXE 0 DOT 1 4 EXE NEXTTAB FORMAT',
     both(has('346 = %s + %s%s' % (M, w5(ZN(0.975)), S), '336 = %s + (%s)%s' % (M, w5(ZN(0.14)), S)), lacks(NO_SHOW))),
    # Nov20 Q17(b) from HOME: the P row's status bar and list say "exceeds" (the question's word), the answer and Working
    ('Nov20 Q17b: hint on P(X<x) says exceeds', Q17 + ' DOWN', has('P(X<x)', '[OK]: greater than, exceeds')),
    ('Nov20 Q17b: OK lists greater than, exceeds', Q17 + ' DOWN OK', has('P(X<x): less than', 'P(X>x): greater than, exceeds')),
    ('Nov20 Q17b: picked, the row reads P(X>x)', Q17 + ' DOWN OK 2', both(has('P(X>x)', '[OK]: less than'), lacks('exceeds'))),
    ('Nov20 Q17b: x and z', Q17B, both(has('x', r10(XQ17), 'z', r10(ZQ17)), lacks(r10(8 - 1.5 * ZQ17)))),
    ('Nov20 Q17b: Working, 1 - 0.9 and x', Q17B + ' FORMAT',
     has('P(X>x)=0.9, %s=8, %s=1.5' % (M, S), 'P(X > x) = 0.9, so P(X < x) = 1 - 0.9 = 0.1',
         'Inverse normal: P(Z < z) = 0.1, so z = %s' % w5(ZQ17), '%s = (x-8)%s(1.5)' % (w5(ZQ17), DIV), 'x = %s' % r5(XQ17))),
    # Input Descriptions say it too (either form; both rows of the two-value form, the second scrolled to)
    ('Input Descriptions: greater than, exceeds', Q17 + ' TOOLS OK',
     flat('P(X<x): probability that X is less than x ([OK]: greater than, exceeds)')),
    ('Input Descriptions, two values: second row, scrolled', NS + ' TOOLS OK' + ' DOWN' * 8,
     flat('P(X<x%s): probability that X is less than x%s ([OK]: greater than, exceeds)' % (S2, S2))),
    ('Input Descriptions, two values: first row', NS + ' TOOLS OK',
     flat('P(X<x%s): probability that X is less than x%s ([OK]: greater than, exceeds)' % (S1, S1))),
    # + off: Casio's own Normal Input Descriptions don't change
    ('vanilla: Casio Normal Input Descriptions', 'HOME RIGHT RIGHT OK DOWN OK TOOLS OK', both(has('OK'), lacks('exceeds'))),
    # + off: Distribution's Normal Tools has Casio's item only
    ('vanilla: no Find mu and sigma', 'HOME RIGHT RIGHT OK DOWN OK TOOLS', both(has('Input Descriptions'), lacks('Find'))),
]
# kept over a restart (SAVE1): the row still reads P(X>x2) with its 0.2, and gives the same answer
KEPT = TO_P2 + ' OK 2 0 DOT 2 EXE BACK IDLE'
AGAIN = 'HOME RIGHT RIGHT OK TOOLS DOWN DOWN OK'             # Distribution opens on Normal, where it was left
TWO = [
    ('kept: P(X>x2) and 0.2 after a restart', KEPT, AGAIN, has('P(X>x' + S2, '0.2', 'P(X<x' + S1)),
    ('kept: same answer after a restart', KEPT, AGAIN + ' NEXTTAB', has(*RESULT)),
]

def go(c):
    if len(c) == 4:
        name, first, second, test = c
        t = two_runs(first, second)
    else:
        name, keys, test = c
        vanilla = name.startswith('vanilla')
        t = run(keys[1], app=keys[0]) if isinstance(keys, tuple) else run(keys, vanilla)
    return name, test(t) if t else ['nothing drawn'], t

with ThreadPoolExecutor(8) as ex: res = list(ex.map(go, CASES + TWO))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', ' | '.join(t)[:900])
    elif VERB: print('ok  ', name)
total = len(CASES) + len(TWO)
print('normgttest passed %d of %d' % (total - bad, total))
sys.exit(1 if bad else 0)
