#!/usr/bin/env python3
"""leveltest (issue 3): CG100+'s significance Level on Statistics' test forms is on screen, and the
conclusion says which level it used. AQA 7357/3 Jun23: Q17 (binomial test, Level 0.025) and then
Q14(b) (1-Sample Z Test, 5%, "has changed") in one sitting, from HOME, with a SIM_STORE; the text drawn
(SIM_TEXTLOG) after the novice's keys. Expected numbers from math.erf here, shown as Casio shows a result
(9 significant digits, cut to 10 characters). Extras on; the vanilla cases set SIM_VANILLA=1.
G9: the conclusion in the question's context (the R1 mark of every test): Jun23 Q14(b), Q17 and Jun22
Q17, Q19 from HOME, the 1-Proportion and pmcc (LinearReg t) tests, binomtest()'s Working. The sentences
are written here by hand from AQA's mark schemes; the decisions from p worked out here (math.erf,
math.comb, Simpson's rule for t).
G10: the Binomial Test form's results also give both hypotheses (the B1: "H0: p = 0.42", "H1: p > 0.42") and
the comparison (the M1: "0.169 > 0.10"): Jun23 Q17 and Jun22 Q19 from HOME, and the other H1 signs (half the
level each side for p not equal). The whole result list is read row by row (DOWN to the end) and written
here by hand; its numbers from math.comb.
G13: the 1-Sample Z Test's results also compare z with the critical value (the M1's other form: "2.10 > 1.96"),
right under the p row: Jun23 Q14(b) and Jun22 Q17 from HOME, both tails and two-tailed, reject and do not
reject, ties to 4 d.p.; critical values from statistics.NormalDist.
V4: under the critical region the Binomial Test gives its boundary probabilities, named, in place of "Sig": the
region's own (at most the level) and the first one past it, in each tail of H1 (AQA 7357/3 Nov20 Q18(b)(i): "P(X<=11)
=0.02947524", "P(X<=12)=0.05677068", each an A1). Nov20 Q18(b) and Nov21 Q17(d) from HOME, empty regions, regions
at X<=0 and X>=n, one tail empty, and the widest row (n 2000); numbers from math.comb.
    python3 tests/leveltest.py [-v]"""
import math, os, re, shutil, subprocess, sys, tempfile
from fractions import Fraction
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv

# Q14(b): 24 days, 641 520 kg in all; N(24500, 5200^2); two-tailed
XBAR = 641520 / 24
Z = (XBAR - 24500) / (5200 / math.sqrt(24))
P2 = 2 * (1 - 0.5 * (1 + math.erf(Z / math.sqrt(2))))
def casio(v): return ('%.9g' % v)[:10]
ZS, PS = casio(Z), casio(P2)                    # 2.10090851, 0.03564899

# Q17 by the Distribution route: B(25, 0.7), Tools > Hypothesis Test, H1 p>, x 21, Level 0.025, Execute
Q17 = ('HOME RIGHT RIGHT OK OK DOWN DOWN DOWN 2 5 EXE 0 DOT 7 EXE TOOLS DOWN DOWN OK OK 3 DOWN DOWN 2 1 EXE'
       ' DOWN 0 DOT 0 2 5 EXE NEXTTAB IDLE')
# Q14(b): HOME (its cursor still on Distribution) > Statistics > Setup > Hypothesis Test, Data: Variable,
# mu: not= ("has changed"), mu0 24500, sigma 5200, x-bar 641520/24, n 24
TYPED = ('OK NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN OK 1 DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE'
         ' 6 4 1 5 2 0 DIV 2 4 EXE 2 4 EXE')
AFTER = Q17 + ' HOME RIGHT ' + TYPED
FRESH = 'HOME RIGHT RIGHT RIGHT ' + TYPED         # nothing before it (vanilla has no Distribution route)
HT = 'HOME RIGHT RIGHT RIGHT OK NEXTTAB OK DOWN DOWN OK'      # Statistics > Setup > Hypothesis Test

def run(keys, vanilla=False):
    """the strings drawn after the last key, in order"""
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_SLOW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    d = tempfile.mkdtemp(prefix='lvl')
    env['SIM_STORE'] = d
    try:
        r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    err = r.stderr.decode('latin-1').splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    return [l.split(' ', 3)[3] for l in err[last + 1:] if l.startswith('TEXT ') and len(l.split(' ', 3)) == 4]

def result_list(keys, downs=14):
    """G10: every row of a Results list, top to bottom: the screen after keys, then one row more per DOWN
    until DOWN no longer scrolls. A row is what is drawn on its line (y 48 to 168), left to right, joined:
    " p  >0.42" -> "p>0.42". Also how many DOWNs it takes to see the last row."""
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_SLOW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): env.pop(k, None)
    d = tempfile.mkdtemp(prefix='lvl')
    env['SIM_STORE'] = d
    try:
        r = subprocess.run([SIM] + (keys + ' DOWN' * downs).split(), env=env, capture_output=True, timeout=120)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    blocks, cur = [], None
    for l in r.stderr.decode('latin-1').splitlines():
        if l.startswith('KEY '): cur = []; blocks.append(cur)
        elif l.startswith('TEXT ') and cur is not None and len(l.split(' ', 3)) == 4:
            _, x, y, s = l.split(' ', 3)
            if 48 <= int(y) <= 168: cur.append((int(y), int(x), s))
    screens = [[''.join(s for _, _, s in sorted(b for b in blk if b[0] == y)) for y in sorted({b[0] for b in blk})]
               for blk in blocks[-(downs + 1):]]
    if not screens: return [], 0            # nothing drawn: the case fails, the suite goes on
    rows = list(screens[0])
    for i in range(1, len(screens)):
        if screens[i] == screens[i - 1]: return rows, i - 1
        if screens[i][:-1] != rows[i:i + len(screens[i]) - 1]: return rows + ['(scrolled wrong)'], i
        rows.append(screens[i][-1])
    return rows, downs

def work(keys):
    """the Working viewer's rows (WORK lines after its last WORKQ)"""
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_SLOW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): env.pop(k, None)
    d = tempfile.mkdtemp(prefix='lvl')
    env['SIM_STORE'] = d
    try:
        r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    err = r.stderr.decode('latin-1').splitlines()
    at = max([i for i, l in enumerate(err) if l.startswith('WORKQ ')] + [-1])
    return [l[5:] for l in err[at + 1:] if l.startswith('WORK ')] if at >= 0 else []

def has(*want): return lambda t: [w for w in want if w not in ' | '.join(t)]
def lacks(*never): return lambda t: [n + ' (drawn)' for n in never if n in ' | '.join(t)]
def before(a, b):           # the row a drawn, and the row b not above it (b further down, off the screen, is fine)
    return lambda t: [] if a in t and (b not in t or t.index(a) < t.index(b)) else ['%s before %s' % (a, b)]

CASES = [
    # the screen the student is looking at after typing n: the Level, with the value kept from Q17
    ('Q14b form after n: Level on screen', AFTER, False, has('Level', '0.025')),
    ('Q14b form after n: Level above Color', AFTER, False, before('Level', 'Color')),
    # run as it stands: the conclusion names the level it compared with
    ('Q14b Level 0.025: z', AFTER + ' NEXTTAB', False, has(ZS, PS)),
    ('Q14b Level 0.025: level in the conclusion', AFTER + ' NEXTTAB', False, has('p=%s>0.025' % PS, 'Do not reject H0')),
    ('Q14b Level 0.025: no bare p>Level', AFTER + ' NEXTTAB', False, lacks('p>Level', 'p<Level')),
    # the cursor is on Level after n: the student types the question's 5%
    ('Q14b Level 0.05 typed after n', AFTER + ' 0 DOT 0 5 EXE NEXTTAB DOWN', False,
     has(ZS, PS, 'p=%s<0.05' % PS, 'Reject H0', 'Sufficient evidence')),
    # a fresh form: the default 0.05
    ('Q14b fresh: Level 0.05 on screen after n', FRESH, False, has('Level', '0.05')),
    ('Q14b fresh: conclusion at 0.05', FRESH + ' NEXTTAB', False, has('p=%s<0.05' % PS, 'Reject H0')),
    # every test form: above Color (1-Prop Z: on the first page)
    ('1-Prop Z form: Level on the first page', HT + ' DOWN OK 1 3', False, before('Level', 'Color')),
    ('2-Sample Z form: Level above Color', HT + ' DOWN OK 1 2 UP UP', False, before('Level', 'Color')),
    # + off: Casio's form and results only
    ('vanilla: no Level on the form', FRESH, True, lacks('Level')),
    ('vanilla: no conclusion lines', FRESH + ' NEXTTAB', True, lacks('p=', 'Reject H0', 'Level')),
    ('vanilla: Casio results there', FRESH + ' NEXTTAB', True, has(ZS, PS)),
]

# ---- G9: the conclusion in context ----------------------------------------------------------------------
# AQA's R1: "(in)sufficient evidence to suggest that the [context] has [changed / increased / decreased]",
# never definite (Jun23 Q17: "Conclusion must not be definite"). The screen gives the sentence with ___ for
# the question's words; 21 of the results font's 18 px cells fit left of the scroll bar.
def phi(z): return 0.5 * (1 + math.erf(z / math.sqrt(2)))
def bin_ge(x, n, p): return sum(math.comb(n, k) * p ** k * (1 - p) ** (n - k) for k in range(x, n + 1))
def t_cdf(t, df):           # Simpson's rule on the t density from 0 to t
    c = math.exp(math.lgamma((df + 1) / 2) - math.lgamma(df / 2)) / math.sqrt(df * math.pi)
    f = lambda u: c * (1 + u * u / df) ** (-(df + 1) / 2)
    m = 2000; h = t / m
    return 0.5 + h / 3 * (f(0) + f(t) + sum((4 if i % 2 else 2) * f(i * h) for i in range(1, m)))
def says(word, level, what, rel):
    """the sentence, written out by hand from the mark schemes' wording (not from the C code)"""
    tail = {'mean': 'that the mean ___ has %s', 'prop': 'that the proportion of ___ has %s'}
    verb = {'!=': 'changed', '<': 'decreased', '>': 'increased'}[rel]
    if what == 'corr':
        rest = 'a %scorrelation between ___ and ___' % {'!=': '', '<': 'negative ', '>': 'positive '}[rel]
    else: rest = tail[what] % verb
    return '%s evidence at the %s%% level to suggest %s' % (word, level, rest)

def concl(sentence, reject):
    """the sentence's lines on screen, in order, right under the decision, each at most 21 characters"""
    def test(t):
        j = next((i for i, l in enumerate(t) if l.startswith(sentence.split(' ')[0] + ' ')), None)
        if j is None: return ['no line starting %r' % sentence.split(' ')[0]]
        k, got = j, ''
        while k < len(t) and len(got) < len(sentence):
            got = (got + ' ' + t[k]).strip(); k += 1
        bad = [] if got == sentence else ['sentence %r' % got]
        bad += ['line %r: %d characters' % (l, len(l)) for l in t[j:k] if len(l) > 21]
        if j == 0 or t[j - 1] != ('Reject H0' if reject else 'Do not reject H0'): bad.append('decision above it')
        bad += ['%r drawn' % w for w in ('Evidence for H1', 'No evidence for H1', 'prove', 'accept') if w in ' | '.join(t)]
        return bad
    return test

# the four questions, the novice's keys from HOME (critiques jun23-B and jun22-B, on #2's H1 words and
# #4's Level row), then DOWN until the whole sentence is on screen
J23Q14B = ('HOME RIGHT RIGHT RIGHT OK NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE'
           ' 6 4 1 5 2 0 DIV 2 4 EXE 2 4 EXE NEXTTAB')
J23Q17 = Q17[:-len(' IDLE')]
J22Q17 = ('HOME 4 NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN OK 3 DOWN 3 4 EXE 4 DOT 5 EXE 3 6 DOT 2 EXE 3 0 EXE'
          ' 0 DOT 0 2 5 EXE NEXTTAB')
J22Q19 = ('HOME 4 NEXTTAB OK DOWN DOWN OK DOWN OK UP OK DOWN OK 3 DOWN 0 DOT 4 2 EXE 1 8 EXE 3 5 EXE 0 DOT 1 EXE'
          ' NEXTTAB')
# p worked out here: Jun23 Q14(b) two-tailed z; Jun22 Q17 z=(36.2-34)/(4.5/sqrt 30); binomial tails by comb
Z22 = (36.2 - 34) / (4.5 / math.sqrt(30))
DEC = {'j23q14b': P2 <= 0.05, 'j23q17': bin_ge(21, 25, 0.7) <= 0.025, 'j22q17': 1 - phi(Z22) <= 0.025,
       'j22q19': bin_ge(18, 35, 0.42) <= 0.1, 'j22q17<': phi(Z22) <= 0.025}
assert DEC == {'j23q14b': True, 'j23q17': False, 'j22q17': True, 'j22q19': False, 'j22q17<': False}
# Jun23 Q14(b) MS: "sufficient evidence to suggest that the mean daily mass of aluminium cans recycled has changed"
S_J23Q14B = 'Sufficient evidence at the 5% level to suggest that the mean ___ has changed'
# Jun23 Q17 MS: "insufficient evidence of an increase in the proportion of local businesses that made a profit ..."
S_J23Q17 = 'Insufficient evidence at the 2.5% level to suggest that the proportion of ___ has increased'
# Jun22 Q17 MS: "sufficient evidence to suggest that the mean working hours have increased"
S_J22Q17 = 'Sufficient evidence at the 2.5% level to suggest that the mean ___ has increased'
# Jun22 Q19 MS: "insufficient evidence to suggest an increase in the proportion of bank customers registered ..."
S_J22Q19 = 'Insufficient evidence at the 10% level to suggest that the proportion of ___ has increased'
assert (S_J23Q14B, S_J23Q17, S_J22Q17, S_J22Q19) == (says('Sufficient', 5, 'mean', '!='),
       says('Insufficient', 2.5, 'prop', '>'), says('Sufficient', 2.5, 'mean', '>'), says('Insufficient', 10, 'prop', '>'))
# filled with the question's words, each reads as its mark scheme's claim
for s_, ctx, claim in ((S_J23Q14B, 'daily mass of aluminium cans recycled', 'mean daily mass of aluminium cans recycled has changed'),
                       (S_J22Q17, 'working hours', 'mean working hours has increased'),
                       (S_J23Q17, 'local businesses that made a profit in their first year',
                        'proportion of local businesses that made a profit in their first year has increased'),
                       (S_J22Q19, 'bank customers registered for an internet banking account',
                        'proportion of bank customers registered for an internet banking account has increased')):
    assert claim in s_.replace('___', ctx) and 'to suggest' in s_
def b10(v): return ('%.10g' % v)[:10]           # the form's result: 10 significant digits, cut to 10 characters

# pmcc through LinearReg t Test: x 1..6, y 2 4 5 4 6 7 (r and t worked out here)
LX, LY = [1, 2, 3, 4, 5, 6], [2, 4, 5, 4, 6, 7]
mx, my = sum(LX) / 6, sum(LY) / 6
R = sum((a - mx) * (b - my) for a, b in zip(LX, LY)) / math.sqrt(sum((a - mx) ** 2 for a in LX) * sum((b - my) ** 2 for b in LY))
TL = R * math.sqrt(4 / (1 - R * R))
assert 2 * (1 - t_cdf(TL, 4)) <= 0.05 and 1 - t_cdf(TL, 4) <= 0.05 and not t_cdf(TL, 4) <= 0.05
LR = ('HOME RIGHT RIGHT RIGHT OK 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE RIGHT UP UP UP UP UP UP 2 EXE 4 EXE 5 EXE 4 EXE'
      ' 6 EXE 7 EXE NEXTTAB OK DOWN DOWN OK DOWN OK 2 3')
# 1-Proportion Z Test with Jun22 Q19's numbers (p from the Normal approximation, worked out here)
P1Z = (18 / 35 - 0.42) / math.sqrt(0.42 * 0.58 / 35)
assert not 1 - phi(P1Z) <= 0.1
P1 = HT + ' DOWN OK 1 3 DOWN OK 3 DOWN 0 DOT 4 2 EXE 1 8 EXE 3 5 EXE 0 DOT 1 EXE NEXTTAB'
# 2-Sample Z (Further Maths: kept as before): sigma 1 1, x-bar 5 and 4, n 10 10, z = 1/sqrt(0.2)
assert 2 * (1 - phi(1 / math.sqrt(0.2))) <= 0.05
Z2 = HT + ' DOWN OK 1 2 DOWN OK 2 DOWN DOWN 1 EXE 1 EXE 5 EXE 1 0 EXE 4 EXE 1 0 EXE NEXTTAB'
# binomtest() typed, searched by its own name (with #14, SIGNIFICAN lists the Hypothesis Test screen first): its Working's last row
BTT = ('HOME OK SHIFT CATALOG FRAC COS 8 9 7 DIV SQUARE MUL DIV EXE 2 1 COMMA 2 5 COMMA 0 DOT 7 COMMA'
       ' 0 DOT 0 2 5 COMMA 3 EXE TOOLS 5')      # 5 Show Working (crif1: TOOLS opens on it after a result)
def last_work(want):
    return lambda w: [] if w and w[-1] == want else ['last Working row %r' % (w[-1] if w else None)]

# G10: the binomial results have the comparison row above the decision, so their sentence is one row lower;
# G13: so have the 1-Sample Z results (z against the critical value), D4. V4: the binomial results give the
# critical region's two boundary probabilities in place of Sig (four two-tailed), so the decision is the 7th row
# and the sentence another row lower again (D6; two-tailed D8)
D3, D4 = ' DOWN DOWN DOWN', ' DOWN DOWN DOWN DOWN'
D6, D8 = ' DOWN' * 6, ' DOWN' * 8
CASES += [
    ('G9 Jun23 Q14(b) from HOME: z and p', J23Q14B, False, has(ZS, PS, 'p=%s<0.05' % PS)),
    ('G9 Jun23 Q14(b) from HOME: in context, has changed', J23Q14B + D4, False, concl(S_J23Q14B, DEC['j23q14b'])),
    ('G9 Jun23 Q17 from HOME: P(X>=21)', J23Q17 + ' DOWN', False, has(b10(bin_ge(21, 25, 0.7)), 'Do not reject H0')),
    ('G9 Jun23 Q17 from HOME: in context, proportion increased', J23Q17 + D6, False, concl(S_J23Q17, DEC['j23q17'])),
    ('G9 Jun22 Q17 from HOME: z', J22Q17, False, has(casio(Z22), '<0.025', 'Reject H0')),
    ('G9 Jun22 Q17 from HOME: in context, mean increased', J22Q17 + D4, False, concl(S_J22Q17, DEC['j22q17'])),
    ('G9 Jun22 Q19 from HOME: P(X>=18)', J22Q19 + ' DOWN', False, has(b10(bin_ge(18, 35, 0.42)), 'Do not reject H0')),
    ('G9 Jun22 Q19 from HOME: in context, proportion increased', J22Q19 + D6, False, concl(S_J22Q19, DEC['j22q19'])),
    # the other H1 signs: decreased (Jun22 Q17's numbers, mu < picked), changed (Jun23 Q17 left at p not equal)
    ('G9 Z test, mu<: mean decreased', J22Q17.replace('OK 3 DOWN 3 4', 'OK 2 DOWN 3 4') + D4, False,
     concl(says('Insufficient', 2.5, 'mean', '<'), DEC['j22q17<'])),
    ('G9 binomial, H1 left at changed', J23Q17.replace(' OK 3 DOWN DOWN 2 1', ' DOWN DOWN 2 1') + D8, False,
     concl(says('Insufficient', 2.5, 'prop', '!='), bin_ge(21, 25, 0.7) <= 0.025 / 2)),
    ('G9 1-Proportion Z: proportion', P1 + ' PGDOWN PGDOWN', False, concl(says('Insufficient', 10, 'prop', '>'), 1 - phi(P1Z) <= 0.1)),
    ('G9 pmcc (LinearReg t), not equal: a correlation', LR + ' NEXTTAB PGDOWN PGDOWN PGDOWN', False,
     concl(says('Sufficient', 5, 'corr', '!='), 2 * (1 - t_cdf(TL, 4)) <= 0.05)),
    ('G9 pmcc (LinearReg t), >: a positive correlation', LR + ' DOWN OK 3 NEXTTAB PGDOWN PGDOWN PGDOWN', False,
     concl(says('Sufficient', 5, 'corr', '>'), 1 - t_cdf(TL, 4) <= 0.05)),
    ('G9 pmcc (LinearReg t), <: a negative correlation', LR + ' DOWN OK 2 NEXTTAB PGDOWN PGDOWN PGDOWN', False,
     concl(says('Insufficient', 5, 'corr', '<'), t_cdf(TL, 4) <= 0.05)),
    ('G9 2-Sample Z (Further Maths): line as before', Z2 + ' PGDOWN PGDOWN', False, has('Reject H0', 'Evidence for H1')),
    ('G9 binomtest() Working: in context', BTT, False, None),
    ('G9 vanilla: no sentence on the Z results', J23Q14B + D3, True, lacks('evidence', 'suggest', '___')),
]

# ---- G10: H0, H1 and the comparison on the Binomial Test form ----------------------------------------------
# B1 (both MSs): "H0 : p = 0.42 / H1 : p > 0.42" (Jun22 Q19), "H0 : p = 0.7 / H1 : p > 0.7" (Jun23 Q17).
# M1: "comparing their P(X >= 18) with 0.10" or the critical region with 18; typical "0.169 > 0.10" and
# "0.0905 > 0.025". Two-tailed: each tail against half the level. Every row below is written by hand; the
# numbers are checked here against sums of math.comb terms (and the MSs' ranges), the decisions too.
def bin_le(x, n, p): return sum(math.comb(n, k) * p ** k * (1 - p) ** (n - k) for k in range(0, x + 1))
def cr_hi(n, p, a): return min(c for c in range(n + 2) if c > n or bin_ge(c, n, p) <= a)       # X >= c
def cr_lo(n, p, a): return max(c for c in range(-1, n + 1) if c < 0 or bin_le(c, n, p) <= a)   # X <= c
def whole(rows, downs):
    """the Results list, every row in order, and the DOWNs it takes to see the last one"""
    def test(res):
        got, n = res
        bad = [] if got == rows else ['rows %r' % got]
        return bad + ([] if n == downs else ['%d DOWNs to the last row, not %d' % (n, downs)])
    test.rows = True
    return test
H0, H1 = 'H\\xe5\\xd0:p=', 'H\\xe5\\xd1:p'          # H with subscript 0 / 1 (Casio E5 D0, E5 D1), as the Z test's
GE, LE, NE = '\\x12', '\\x10', '\\x11'
# Jun22 Q19: B(35, 0.42), x 18, 10%, increase. MS: P(X>=18) in [0.168, 0.17], CR >= 19, 0.169 > 0.10
assert '0.16863849' == b10(bin_ge(18, 35, 0.42)) and 0.168 <= bin_ge(18, 35, 0.42) <= 0.17
assert cr_hi(35, 0.42, 0.1) == 19 and '0.09725689' == b10(bin_ge(19, 35, 0.42)) and not DEC['j22q19']
R_J22Q19 = ['p>0.42', 'P(X' + GE + '18)=0.16863849', 'CR: X' + GE + '19', 'P(X' + GE + '19)=0.09725689',
            'P(X' + GE + '18)=0.16863849',
            '0.16863849>0.1', 'Do not reject H0',
            'Insufficient evidence', 'at the 10% level to', 'suggest that the', 'proportion of ___ has', 'increased',
            'x=18', 'n=35', H0 + '0.42', H1 + '>0.42']
# Jun23 Q17: B(25, 0.7), x 21, 2.5%, increase. MS: P(X>=21) in [0.09, 0.091], CR >= 23, 0.0905 > 0.025
assert '0.09047191' == b10(bin_ge(21, 25, 0.7)) and 0.09 <= bin_ge(21, 25, 0.7) <= 0.091
assert cr_hi(25, 0.7, 0.025) == 23 and abs(bin_ge(23, 25, 0.7) - 8.9605e-3) < 5e-8 and not DEC['j23q17']
assert '0.03324051' == b10(bin_ge(22, 25, 0.7)) and bin_ge(22, 25, 0.7) > 0.025      # the first past the level
R_J23Q17 = ['p>0.7', 'P(X' + GE + '21)=0.09047191', 'CR: X' + GE + '23', 'P(X' + GE + '23)=8.9605\\x0f\\x8703',
            'P(X' + GE + '22)=0.03324051',
            '0.09047191>0.025', 'Do not reject H0',
            'Insufficient evidence', 'at the 2.5% level to', 'suggest that the', 'proportion of ___ has', 'increased',
            'x=21', 'n=25', H0 + '0.7', H1 + '>0.7']
# the other signs, on the Statistics form (Jun22 Q19's route, H1 picked 1 changed / 2 decreased):
# B(25, 0.3), x 3, 5%: P(X<=3) = 0.0332 is under 0.05 but over half of it, so "decreased" rejects and
# "changed" does not (each tail 0.025: CR X<=2 or X>=13). B(25, 0.7), x 23, changed: the upper tail rejects.
def form(h1, p, x, n, lvl):
    k = lambda v: ' '.join('DOT' if ch == '.' else ch for ch in v)
    return ('HOME 4 NEXTTAB OK DOWN DOWN OK DOWN OK UP OK DOWN OK %d DOWN %s EXE %s EXE %s EXE %s EXE NEXTTAB'
            % (h1, k(p), k(x), k(n), k(lvl)))
P3 = bin_le(3, 25, 0.3)
assert '0.03324051' == b10(P3) and 0.025 < P3 <= 0.05                         # half the level matters here
assert (cr_lo(25, 0.3, 0.025), cr_hi(25, 0.3, 0.025), cr_lo(25, 0.3, 0.05)) == (2, 13, 3)
# V4: each tail's boundary probability and the first past half the level, lower tail first (was Sig, the sum of
# the two in the region, 0.02643026)
assert abs(bin_le(2, 25, 0.3) - 8.9605e-3) < 5e-8 and bin_le(3, 25, 0.3) > 0.025
assert ('0.01746974', '0.04424649') == (b10(bin_ge(13, 25, 0.3)), b10(bin_ge(12, 25, 0.3))) and bin_ge(12, 25, 0.3) > 0.025
R_NE_LO = ['p' + NE + '0.3', 'P(X' + LE + '3)=0.03324051', 'CR: X' + LE + '2 or X' + GE + '13',
           'P(X' + LE + '2)=8.9605\\x0f\\x8703', 'P(X' + LE + '3)=0.03324051',
           'P(X' + GE + '13)=0.01746974', 'P(X' + GE + '12)=0.04424649',
           '0.03324051>0.025', 'Do not reject H0',
           'Insufficient evidence', 'at the 5% level to', 'suggest that the', 'proportion of ___ has', 'changed',
           'x=3', 'n=25', H0 + '0.3', H1 + NE + '0.3']
assert '0.09047191' == b10(bin_le(4, 25, 0.3)) and bin_le(4, 25, 0.3) > 0.05
R_LT = ['p<0.3', 'P(X' + LE + '3)=0.03324051', 'CR: X' + LE + '3', 'P(X' + LE + '3)=0.03324051',
        'P(X' + LE + '4)=0.09047191',
        '0.03324051<0.05', 'Reject H0',
        'Sufficient evidence', 'at the 5% level to', 'suggest that the', 'proportion of ___ has', 'decreased',
        'x=3', 'n=25', H0 + '0.3', H1 + '<0.3']
assert bin_ge(23, 25, 0.7) <= 0.025 and (cr_lo(25, 0.7, 0.025), cr_hi(25, 0.7, 0.025)) == (12, 23)
assert ('0.01746974', '0.04424649', '0.03324051') == (b10(bin_le(12, 25, 0.7)), b10(bin_le(13, 25, 0.7)), b10(bin_ge(22, 25, 0.7)))
assert bin_le(13, 25, 0.7) > 0.025 and bin_ge(22, 25, 0.7) > 0.025
R_NE_HI = ['p' + NE + '0.7', 'P(X' + GE + '23)=8.9605\\x0f\\x8703', 'CR: X' + LE + '12 or X' + GE + '23',
           'P(X' + LE + '12)=0.01746974', 'P(X' + LE + '13)=0.04424649',
           'P(X' + GE + '23)=8.9605\\x0f\\x8703', 'P(X' + GE + '22)=0.03324051',
           '8.9605\\x0f\\x8703<0.025', 'Reject H0',
           'Sufficient evidence', 'at the 5% level to', 'suggest that the', 'proportion of ___ has', 'changed',
           'x=23', 'n=25', H0 + '0.7', H1 + NE + '0.7']
CASES += [
    ('G10 Jun22 Q19 from HOME: H0, H1 and 0.16863849>0.1, every row', J22Q19, False, whole(R_J22Q19, 10)),
    ('G10 Jun23 Q17 from HOME (Distribution): H0, H1 and 0.09047191>0.025, every row', J23Q17, False, whole(R_J23Q17, 10)),
    ('G10 Jun22 Q19: two PGDOWNs show H0 and H1', J22Q19 + ' PGDOWN PGDOWN', False, has(H0 + '0.42', H1 + '>0.42')),
    ('G10 changed (p not equal), lower tail: half the level', form(1, '0.3', '3', '25', '0.05'), False, whole(R_NE_LO, 12)),
    ('G10 decreased (p<): the whole level', form(2, '0.3', '3', '25', '0.05'), False, whole(R_LT, 10)),
    ('G10 changed (p not equal), upper tail rejects', form(1, '0.7', '23', '25', '0.05'), False, whole(R_NE_HI, 12)),
]

# ---- V4: the critical region's boundary probabilities (AQA 7357/3 Nov20 Q18(b)(i)) -----------------------------
# "H0: p = 0.3, H1: p < 0.3 ... sample of 60 ... Using a 5% level of significance, find the critical region for x."
# MS: B1 X ~ B(60, 0.30) and M1 a value of P(X <= x); A1 "Obtains P(X <= 12) = 0.0568" (AWFW [0.05677, 0.0568]) and A1
# "Obtains P(X <= 11) = 0.0295" (AWFW [0.02947, 0.0295]), neither implied by the region; R1 x <= 11. The results give,
# under the CR row, the region's own boundary probability (at most the level) and the first one past it, named, in
# H1's tail(s) (lower first); an empty tail only the first past it (P(X<=0), P(X>=n)). Every row is written here by
# hand, its numbers from math.comb (exact Fractions for n 2000). A P(X...) row is 1 indent cell + name + '=' +
# value: at most the 21 cells left of the scroll bar.
def shown(v):
    """a form result from 0.01 up: 10 significant digits, cut to 10 characters, no zeros left at the end"""
    t = '%.10g' % v
    return t[:10].rstrip('0').rstrip('.') if len(t) > 10 else t
def cells(row): return 1 + len(re.sub(r'\\x[0-9a-f]{2}', '.', row))
def starts(rows):
    """the Results list's first rows, in order (the rest not read), and every P(X...) row in 21 cells"""
    def test(res):
        got, n = res
        bad = [] if got[:len(rows)] == rows else ['rows %r' % got[:len(rows) + 1]]
        return bad + ['%r: %d cells' % (r, cells(r)) for r in got if r.startswith('P(X') and cells(r) > 21]
    test.rows = True
    return test
N20 = 'HOME 4 NEXTTAB OK DOWN DOWN OK TOOLS DOWN DOWN OK OK 2 DOWN 0 DOT 3 EXE DOWN 6 0 EXE 0 DOT 0 5 EXE NEXTTAB'
P11, P12, P13 = bin_le(11, 60, 0.3), bin_le(12, 60, 0.3), bin_le(13, 60, 0.3)
assert cr_lo(60, 0.3, 0.05) == 11 and 0.02947 <= P11 <= 0.0295 and 0.05677 <= P12 <= 0.0568
assert (shown(P11), shown(P12), shown(P13)) == ('0.02947524', '0.05677068', '0.09996346') and P13 > 0.05
assert abs(bin_le(0, 60, 0.3) - 5.0802e-10) < 5e-15           # x left at 0 (no x yet): 0.7^60
N20_TOP = ['p<0.3', 'P(X' + LE + '0)=5.0802\\x0f\\x8710', 'CR: X' + LE + '11',
           'P(X' + LE + '11)=0.02947524', 'P(X' + LE + '12)=0.05677068', '5.0802\\x0f\\x8710<0.05']
# (b)(ii): 13 shirts. MS: 13 > 11, or P(X <= 13) = 0.09996 > 0.05, so H0 is not rejected
N20B = N20.replace(' EXE DOWN 6 0 EXE', ' EXE 1 3 EXE 6 0 EXE')
# Nov21 Q17(d), the upper tail: B(15, 0.6), 12 of 15, 5%, "increased". MS: CR X >= 13, P(X >= 12) = 0.0905 > 0.05
N21 = 'HOME 4 NEXTTAB OK DOWN DOWN OK TOOLS DOWN DOWN OK OK 3 DOWN 0 DOT 6 EXE 1 2 EXE 1 5 EXE 0 DOT 0 5 EXE NEXTTAB'
assert cr_hi(15, 0.6, 0.05) == 13 and (shown(bin_ge(13, 15, 0.6)), shown(bin_ge(12, 15, 0.6))) == ('0.027114', '0.0905019')
R_N21 = ['p>0.6', 'P(X' + GE + '12)=0.0905019', 'CR: X' + GE + '13', 'P(X' + GE + '13)=0.027114',
         'P(X' + GE + '12)=0.0905019', '0.0905019>0.05', 'Do not reject H0',
         'Insufficient evidence', 'at the 5% level to', 'suggest that the', 'proportion of ___ has', 'increased',
         'x=12', 'n=15', H0 + '0.6', H1 + '>0.6']
# the edges: B(4, 0.5) has no region at 5% (P(X<=0) = P(X>=4) = 0.0625), B(5, 0.5) has X<=0 and X>=5 (0.03125);
# B(10, 0.9) two-tailed has a lower region only (P(X>=10) = 0.3487 > 0.025)
assert (cr_lo(4, 0.5, 0.05), cr_hi(4, 0.5, 0.05), cr_lo(5, 0.5, 0.05), cr_hi(5, 0.5, 0.05)) == (-1, 5, 0, 5)
assert [shown(v) for v in (bin_le(0, 4, 0.5), bin_le(1, 4, 0.5), bin_ge(2, 4, 0.5), bin_le(0, 5, 0.5), bin_le(1, 5, 0.5))] \
    == ['0.0625', '0.3125', '0.6875', '0.03125', '0.1875']
assert (cr_lo(10, 0.9, 0.025), cr_hi(10, 0.9, 0.025)) == (6, 11)
assert [shown(v) for v in (bin_le(6, 10, 0.9), bin_le(7, 10, 0.9), bin_ge(10, 10, 0.9))] == ['0.01279519', '0.07019082', '0.34867844']
# the widest rows: n 2000 (BINOM_MAXN), p 0.6, increased, x 1250, 5%: CR X>=1237, "P(X>=1237)=0.04757461" is 21 cells
PM, TOT = [math.comb(2000, k) * 3 ** k * 2 ** (2000 - k) for k in range(2001)], 5 ** 2000
GEW = lambda c: Fraction(sum(PM[c:]), TOT)
assert GEW(1237) <= Fraction(1, 20) < GEW(1236)
assert [shown(float(GEW(c))) for c in (1250, 1237, 1236)] == ['0.01172389', '0.04757461', '0.05229986']
def wide(res):
    got, n = res
    want = ['p>0.6', 'P(X' + GE + '1250)=0.01172389', 'CR: X' + GE + '1237', 'P(X' + GE + '1237)=0.04757461',
            'P(X' + GE + '1236)=0.05229986']
    # n 2000 in doubles: the labels exactly, the values to 1e-8
    if len(got) < 5 or [r.split('=')[0] for r in got[:5]] != [w.split('=')[0] for w in want]: return ['rows %r' % got[:6]]
    bad = ['%r, not %r' % (g, w) for g, w in zip(got[1:5], want[1:5]) if '=' in w and '=' in g
           and abs(float(g.split('=')[1]) - float(w.split('=')[1])) > 1e-8]
    return bad + ['%r: %d cells' % (r, cells(r)) for r in got[:5] if r.startswith('P(X') and cells(r) != 21]
wide.rows = True
CASES += [
    ('V4 Nov20 Q18(b)(i) from HOME: CR X<=11, P(X<=11)=0.02947524, P(X<=12)=0.05677068', N20, False, starts(N20_TOP)),
    ('V4 Nov20 Q18(b)(ii) from HOME: 13 shirts, the same rows, 0.09996346>0.05', N20B, False,
     starts(['p<0.3', 'P(X' + LE + '13)=0.09996346'] + N20_TOP[2:5] + ['0.09996346>0.05', 'Do not reject H0'])),
    ('V4 Nov21 Q17(d) from HOME (upper): P(X>=13)=0.027114, P(X>=12)=0.0905019, every row', N21, False, whole(R_N21, 10)),
    ('V4 no lower region: P(X<=0)=0.0625 only', form(2, '0.5', '1', '4', '0.05'), False,
     starts(['p<0.5', 'P(X' + LE + '1)=0.3125', 'CR: none', 'P(X' + LE + '0)=0.0625', '0.3125>0.05', 'Do not reject H0'])),
    ('V4 no upper region: P(X>=4)=0.0625 only', form(3, '0.5', '3', '4', '0.05'), False,
     starts(['p>0.5', 'P(X' + GE + '3)=0.3125', 'CR: none', 'P(X' + GE + '4)=0.0625', '0.3125>0.05', 'Do not reject H0'])),
    ('V4 no region either side (p not equal): P(X<=0), P(X>=4)', form(1, '0.5', '2', '4', '0.05'), False,
     starts(['p' + NE + '0.5', 'P(X' + GE + '2)=0.6875', 'CR: none', 'P(X' + LE + '0)=0.0625', 'P(X' + GE + '4)=0.0625',
             '0.6875>0.025', 'Do not reject H0'])),
    ('V4 region X<=0: P(X<=0), P(X<=1)', form(2, '0.5', '0', '5', '0.05'), False,
     starts(['p<0.5', 'P(X' + LE + '0)=0.03125', 'CR: X' + LE + '0', 'P(X' + LE + '0)=0.03125', 'P(X' + LE + '1)=0.1875',
             '0.03125<0.05', 'Reject H0'])),
    ('V4 region X>=n: P(X>=5), P(X>=4)', form(3, '0.5', '5', '5', '0.05'), False,
     starts(['p>0.5', 'P(X' + GE + '5)=0.03125', 'CR: X' + GE + '5', 'P(X' + GE + '5)=0.03125', 'P(X' + GE + '4)=0.1875',
             '0.03125<0.05', 'Reject H0'])),
    ('V4 p not equal, lower region only: P(X<=6), P(X<=7), P(X>=10)', form(1, '0.9', '7', '10', '0.05'), False,
     starts(['p' + NE + '0.9', 'P(X' + LE + '7)=0.07019082', 'CR: X' + LE + '6', 'P(X' + LE + '6)=0.01279519',
             'P(X' + LE + '7)=0.07019082', 'P(X' + GE + '10)=0.34867844', '0.07019082>0.025', 'Do not reject H0'])),
    ('V4 widest rows: n 2000, P(X>=1237)= in 21 cells', form(3, '0.6', '1250', '2000', '0.05'), False, wide),
]

# ---- G13: the 1-Sample Z Test compares z with the critical value ------------------------------------------
# Jun23 Q14(b) MS, second M1: "compares their positive test statistic with AWRT 1.96 or their negative test
# statistic with AWRT -1.96" (or p with 0.025); Jun22 Q17 MS: "compares their [2.67, 2.68] with 1.96". The row
# sits right under "p=...<Level" and above the decision. Critical values from statistics.NormalDist here:
# two-tailed z(1 - level/2) on z's side, upper z(1 - level), lower -z(1 - level); z and it both to 4 d.p.
# (the formulae booklet's table), trailing zeros cut, Casio's minus (\x87); the sign from the comparison,
# which must agree with the decision from p (math.erf).
from statistics import NormalDist
MINUS = '\\x87'
def dp4(v):
    t = ('%.4f' % abs(v)).rstrip('0').rstrip('.')
    return (MINUS if v < 0 and t != '0' else '') + t
def zrow(z, lvl, h1):
    p = {'!=': 2 * (1 - phi(abs(z))), '>': 1 - phi(z), '<': phi(z)}[h1]
    c = NormalDist().inv_cdf(1 - lvl / 2 if h1 == '!=' else 1 - lvl)
    if h1 == '<' or (h1 == '!=' and z < 0): c = -c
    beyond = z >= c if c > 0 else z <= c
    assert beyond == (p <= lvl)                                 # agrees with the decision from p
    rel = '>' if z > c else '<'
    if dp4(z) == dp4(c): rel = {'>': GE, '<': LE}[rel]         # equal to 4 d.p.: >= or <=
    return 'z=%s%s%s' % (dp4(z), rel, dp4(c))
def zcase(h1, mu0, sd, xb, n, lvl):
    """the form from HOME (Jun22 Q17's route): H1 popup 1 not equal / 2 < / 3 >, mu0, sigma, x-bar, n, Level"""
    k = lambda v: ' '.join('DOT' if ch == '.' else ch for ch in v)
    return ('HOME 4 NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN OK %d DOWN %s EXE %s EXE %s EXE %s EXE %s EXE NEXTTAB'
            % ('!<>'.index(h1[0]) + 1, k(mu0), k(sd), k(xb), k(n), k(lvl)))
def zsd(mu0, sd, xb, n): return (xb - mu0) / (sd / math.sqrt(n))
def zline(row, decision, pline=None):
    """row drawn right above the decision (and right under pline), at most 21 cells"""
    def test(t):
        if row not in t: return ['row %r' % row]
        i = t.index(row)
        bad = [] if i + 1 < len(t) and t[i + 1] == decision else ['%r not right under it' % decision]
        if pline and not (i and t[i - 1] == pline): bad.append('%r not right above it' % pline)
        cells = len(row.replace(MINUS, '-').replace(GE, '>').replace(LE, '<'))
        return bad + (['%d cells' % cells] if cells > 21 else [])
    return test
# the critical values to the digits shown (AQA's table: 1.9600, 1.6449, 2.2414)
assert [dp4(NormalDist().inv_cdf(q)) for q in (0.975, 0.95, 0.9875)] == ['1.96', '1.6449', '2.2414']
# Jun23 Q14(b): two-tailed 5%, z = 2.1009 > 1.96, reject (the replay's keys from HOME, replay-integ.md)
R14 = zrow(Z, 0.05, '!=')
assert R14 == 'z=2.1009>1.96' and DEC['j23q14b']
J23Q14B_R = ('HOME 4 NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN OK 1 DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE'
             ' 6 4 1 5 2 0 DIV 2 4 EXE 2 4 EXE NEXTTAB')
# Jun22 Q17: upper 2.5%, z = 2.6778 > 1.96, reject
assert zrow(Z22, 0.025, '>') == 'z=2.6778>1.96' and DEC['j22q17']
# the rest with Jun22 Q17's mu0 34, sigma 4.5, n 30 (x-bar 35, 32.5, 33) and Q14(b)'s with x-bar 22000
ZU, ZL, ZL2, ZN = zsd(34, 4.5, 35, 30), zsd(34, 4.5, 32.5, 30), zsd(34, 4.5, 33, 30), zsd(24500, 5200, 22000, 24)
assert zrow(ZU, 0.05, '>') == 'z=1.2172<1.6449'
assert zrow(ZL, 0.05, '<') == 'z=%s1.8257<%s1.6449' % (MINUS, MINUS)
assert zrow(ZL2, 0.05, '<') == 'z=%s1.2172>%s1.6449' % (MINUS, MINUS)
assert zrow(ZN, 0.05, '!=') == 'z=%s2.3553<%s1.96' % (MINUS, MINUS)
assert zrow(Z, 0.025, '!=') == 'z=2.1009<2.2414' and not P2 <= 0.025
# ties to 4 d.p. (mu0 0, sigma 1, n 1, two-tailed 5%): z = 1.96 is past 1.959964 (p 0.04999579, reject),
# z = 1.95996 is not (p 0.05000047)
assert 2 * (1 - phi(1.96)) <= 0.05 < 2 * (1 - phi(1.95996))
assert zrow(1.96, 0.05, '!=') == 'z=1.96' + GE + '1.96' and zrow(1.95996, 0.05, '!=') == 'z=1.96' + LE + '1.96'
CASES += [
    ('G13 Jun23 Q14(b) from HOME: z=2.1009>1.96 under the p row', J23Q14B_R, False,
     zline(R14, 'Reject H0', 'p=%s<0.05' % PS)),
    ('G13 Jun23 Q14(b) at Level 0.025: z=2.1009<2.2414', AFTER + ' NEXTTAB', False,
     zline(zrow(Z, 0.025, '!='), 'Do not reject H0', 'p=%s>0.025' % PS)),
    ('G13 two-tailed, negative z rejects: z<-1.96', zcase('!=', '24500', '5200', '22000', '24', '0.05'), False,
     zline(zrow(ZN, 0.05, '!='), 'Reject H0')),
    ('G13 Jun22 Q17 from HOME (upper) rejects: z=2.6778>1.96', J22Q17, False,
     zline(zrow(Z22, 0.025, '>'), 'Reject H0')),
    ('G13 upper, do not reject: z=1.2172<1.6449', zcase('>', '34', '4.5', '35', '30', '0.05'), False,
     zline(zrow(ZU, 0.05, '>'), 'Do not reject H0')),
    ('G13 lower rejects: z=-1.8257<-1.6449', zcase('<', '34', '4.5', '32.5', '30', '0.05'), False,
     zline(zrow(ZL, 0.05, '<'), 'Reject H0')),
    ('G13 lower, do not reject: z=-1.2172>-1.6449', zcase('<', '34', '4.5', '33', '30', '0.05'), False,
     zline(zrow(ZL2, 0.05, '<'), 'Do not reject H0')),
    ('G13 tie to 4 d.p., reject: z=1.96>=1.96', zcase('!=', '0', '1', '1.96', '1', '0.05'), False,
     zline(zrow(1.96, 0.05, '!='), 'Reject H0')),
    ('G13 tie to 4 d.p., do not reject: z=1.96<=1.96', zcase('!=', '0', '1', '1.95996', '1', '0.05'), False,
     zline(zrow(1.95996, 0.05, '!='), 'Do not reject H0')),
    ('G13 vanilla: no critical value row', FRESH + ' NEXTTAB', True, lambda t: has(ZS, PS)(t) + lacks('z=', '1.96')(t)),
]

def go(c):
    name, keys, vanilla, test = c
    if test is None:            # binomtest()'s Working
        w = work(keys)
        return name, last_work(S_J23Q17)(w), w
    if getattr(test, 'rows', False):        # G10: the whole Results list
        rows, n = result_list(keys)
        return name, test((rows, n)), rows
    t = run(keys, vanilla)
    return name, test(t) if t else ['nothing drawn'], t

with ThreadPoolExecutor(8) as ex: res = list(ex.map(go, CASES))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', ' | '.join(t)[:600])
    elif VERB: print('ok  ', name, '|', ' | '.join(t)[:200])
print('leveltest passed %d of %d' % (len(CASES) - bad, len(CASES)))
sys.exit(1 if bad else 0)
