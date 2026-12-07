#!/usr/bin/env python3
"""NOV3FIX1: the nov3 critique's wrong answers (AQA 7357/1 June 2021), replayed from HOME (SIM_APP=os, + on, Degree)
with the novice's keys, as critiques/nov3 and the brief write them.
- Q6a Arithmetic Series, a fact for each n: nth term: n=9, nth term=3, Sum Sn=42, Sum Sn: n=21 -> a=7, d=-1/2 exactly,
  with u9=a+8d=3, S21=21/2(2a+20d)=42, a+10d=2, 2d=-1, d=-1/2, a=7. Today's keys (one n) never give 6.333333333:
  42 lands in Sum Sn and Execute says "Sum Sn: n" is missing. Facts that don't fit together say so.
- Q6b the 2nd series rows (a=-18, d=3/4): Sn=Tn -> n=41 with Sn=n/2(14-0.5(n-1)), Tn=n/2(-36+0.75(n-1)),
  n=0 or n=41, n=0 rejected (no terms).
- Q8b Trig Solve with a range in pi: radians (From/To show rad), 1.11, 1.82, 4.25, 4.96 rad, never No Solution;
  every root also in the other unit (63.43 deg (1.11 rad)); + off: no Trig Solve (Casio's Equation menu).
- Search: solve in the interval / trig / interval / sin list the Trig Solve screen, never trigsolve(); a plain
  "solve the equation" keeps the general solvers first.
- Rechecks: nov2 Q12b (135 deg (3pi/4 rad)), Q9a (x=5), Q9c (N=133), Sign Change ends as typed (1.5<x<1.6).
    python3 tests/nov3fix1test.py [-v]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
VERB = '-v' in sys.argv
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def esc(s):
    return ''.join(c if ord(c) < 0x80 else '\\x%02x' % ord(c) for c in s)

def run(keys, vanilla=False):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_FIELDLOG='1', SIM_TEXTW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return esc(r.stderr.decode('latin-1')), hashlib.md5(r.stdout).hexdigest()[:16]

def after_last_key(log):
    return log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines()

def strings(log):
    out = []
    for l in after_last_key(log):
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH', 'FIELD') and len(p) == 4 and p[3].strip(): out.append(p[3])
    return out

def work(log):
    return [l[5:] for l in log.splitlines() if l.startswith('WORK ')]

def too_wide(log):
    bad = []
    for l in after_last_key(log):
        p = l.split(' ')
        if p[0] in ('TEXTW', 'MATHW') and len(p) == 4 and int(p[3]) > 384: bad.append(l)
    return bad

def ordered(have, want):
    at, miss = 0, []
    for w in want:
        for i in range(at, len(have) + 1):
            if i == len(have): miss.append(w); break
            if w in have[i]: at = i + 1; break
    return miss

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return '1 SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper()) + ' '

TH, DEG, PI, SUBN, NEG, FR = r'\xe6G', r'\x9c', r'\xe6O', r'\xe5\xde', r'\x87', r'\xb9'
ARS = S('arithmetic series') + 'EXE'                       # opens on First terms=
TODAY = ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 9 EXE 3 EXE 4 2 EXE EXE'      # critiques/nov3/q6a.keys, 2nd line (one n); NOV4FIX3: 3 more DOWNs (the Sigma rows)
Q6A = ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 9 EXE 3 EXE 4 2 EXE 2 1 EXE EXE EXE EXE'   # nth term: n=9, nth term=3, Sum Sn=42, Sum Sn: n=21, Execute
Q6B = Q6A + ' BACK UP UP MINUS 1 8 EXE 3 FRAC 4 EXE EXE'    # back to Setup (on Execute), up to 2nd series a, d
DIRECT = ARS + ' DOWN DOWN DOWN DOWN 7 EXE MINUS 1 FRAC 2 EXE DOWN DOWN DOWN DOWN MINUS 1 8 EXE 3 FRAC 4 EXE EXE'
AF = ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN '
U9, S21 = r'u\xe79=a+8d=3', r'S\xe72\xe5\xd1=(21)\xb9(2)(2a+20d)=42'
Q6A_LINES = [U9, S21, 'a+10d=2', '2d=' + NEG + '1', 'd=' + NEG + '(1)' + FR + '(2)', 'a=7']
SN = 'S' + SUBN + '=(n)' + FR + '(2)(14-0.5(n-1))'
TN = 'T' + SUBN + '=(n)' + FR + '(2)(' + NEG + '36+0.75(n-1))'
Q6B_LINES = [SN, TN, 'S' + SUBN + '=T' + SUBN + ': n=0 or n=41', 'n=0 rejected', '(no terms)', 'n=41']

TQ = '9 SIN SQUARE SHIFT 2 PLUS SIN 2 SHIFT 2 SHIFT LPAR 8 EXE'
Q8B = '2 DOWN DOWN DOWN EXE ' + TQ + ' 0 EXE 2 SHIFT 7 EXE EXE'          # critiques/nov3/q8b.keys, 2nd line
Q8B_DEG = '2 DOWN DOWN DOWN EXE ' + TQ + ' EXE EXE EXE'                # 3rd line: From, To left as 0, 360
Q8B_SEARCH = S('solve in the interval') + 'EXE ' + TQ + ' 0 EXE 2 SHIFT 7 EXE EXE'
RAD_ROWS = [TH + '=', '1.11', ' rad', '(63.43' + DEG + ')', '1.82', '(104.04' + DEG + ')', '4.25', '(243.43' + DEG + ')', '4.96', '(284.04' + DEG + ')']

with open(os.path.join(HERE, '..', '..', '..', 'cg100', 'critiques', 'nov3', 'recheck-nov2.keys')) as f:
    RECHECK = [l.strip() for l in f if l.strip() and not l.startswith('#')]
SIGN = (S('change of sign').replace('CATALOG ', 'CATALOG ') + 'EXE XTT SQUARE SHIFT LPAR XTT POW 3 RIGHT PLUS XTT MINUS 3 EXE 1 DOT 5 EXE 1 DOT 6 EXE EXE')

CASES = [
    # (name, keys, vanilla, [must show, in order], [must not show], [Working lines, in order])
    # Q6a
    ('Q6a today\'s keys (one n): never 6.333333333; 42 in Sum Sn, its n asked for', TODAY, False,
     ['nth term: n', '9', 'nth term', '3', 'Sum S' + SUBN, '42', 'Sum S' + SUBN + ': n'], ['6.333333333', '0.4166666667'], []),
    ('Q6a today\'s keys, EXE on to Execute: "Missing Value: Sum Sn: n"', TODAY + ' EXE EXE EXE', False,
     ['Missing Value', 'Sum S' + SUBN + ': n'], ['6.333333333', '0.4166666667'], []),
    ('Q6a the rows in the question\'s words', ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN DOWN', False,     # NOV4FIX3: under the Sigma rows
     ['First term a', 'Difference d', 'nth term: n', 'nth term', 'Sum S' + SUBN], ['Terms n', 'Last term'], []),
    ('Q6a the 2nd series rows last', ARS + ' UP', False, ['Sum S' + SUBN + ': n', '2nd series a', '2nd series d'], [], []),
    ('Q6a Execute: a=7, d=-1/2 exactly, then u9, S21', Q6A, False,
     ['First term a=7', 'Difference d=' + NEG + '(1)' + FR + '(2)', U9, S21], ['6.333333333', '0.4166666667', '-0.5', NEG + '0.5'], []),
    ('Q6a scrolled: a+10d=2, 2d=-1, d=-1/2, a=7', Q6A + ' DOWN DOWN DOWN DOWN', False, ['a+10d=2', '2d=' + NEG + '1'], [], []),
    ('Q6a [W]: the lines a student writes', Q6A + ' TOOLS EXE', False, [], [], Q6A_LINES),
    ('Q6a result: nothing past the right edge', Q6A, False, [], [], []),
    ('Q6a facts that never fit (S17=17u9): says so', AF + '9 EXE 3 EXE 5 0 EXE 1 7 EXE EXE EXE EXE', False,
     ['No Solution', "The term and the sum"], ['First term a='], []),
    ('Q6a facts that are one equation: not enough', AF + '9 EXE 3 EXE 5 1 EXE 1 7 EXE EXE EXE EXE', False,
     ['Not enough values', 'the same equation'], ['First term a='], []),
    ('Q6a even n for the sum: a=1, d=3', AF + '4 EXE 1 0 EXE 1 4 5 EXE 1 0 EXE EXE EXE EXE', False,
     ['First term a=1', 'Difference d=3', r'u\xe74=a+3d=10'], [], []),
    ('Q6a even n [W]: 2a+9d=29, 2a+6d=20, 3d=9', AF + '4 EXE 1 0 EXE 1 4 5 EXE 1 0 EXE EXE EXE EXE TOOLS EXE', False,
     [], [], ['2a+9d=29', '2a+6d=20', '3d=9', 'd=3', 'a=1']),
    ('a, d known with both n: u4 and S10', ARS + ' DOWN DOWN DOWN DOWN 1 EXE 3 EXE 4 EXE EXE EXE 1 0 EXE EXE EXE EXE', False,
     [r'u\xe74=a+3d=10', '=145'], ['nth term='], []),
    ('Sum Sn: n not whole: Range ERROR', AF + '9 EXE 3 EXE 4 2 EXE 2 DOT 5 EXE EXE EXE EXE', False, ['Range ERROR', 'a whole number'], [], []),
    ('Sum Sn: n alone (a, d given): the sum at that n, no nth term', ARS + ' DOWN DOWN DOWN DOWN 2 EXE 3 EXE DOWN DOWN DOWN 1 0 EXE EXE EXE EXE', False,
     ['Sum S' + SUBN, '155'], ['nth term', 'S=n/2(a+l)'], []),
    # Q6b
    ('Q6b after Q6a: 2nd series -18, 3/4: n=41 first, then its own lines (NOV4FIX3)', Q6B, False, ['n=41', SN, TN], ['Not enough'], []),
    ('Q6b [W]: Sn, Tn, n=0 or n=41, n=0 rejected, n=41', Q6B + ' TOOLS EXE', False, [], [], Q6A_LINES + Q6B_LINES),
    ('Q6b a=7, d=-1/2 typed with the 2nd series: n=41', DIRECT, False, ['n=41', SN, TN, 'n=0 or n=41'], ['Not enough'], []),
    ('2nd series a alone: asks for its d', ARS + ' DOWN DOWN DOWN DOWN 7 EXE 1 EXE DOWN DOWN DOWN DOWN 5 EXE EXE EXE', False,
     ['Missing Value', '2nd series d'], [], []),
    ('2nd series with the same d: only at n=0, said plainly', ARS + ' DOWN DOWN DOWN DOWN 7 EXE 1 EXE DOWN DOWN DOWN DOWN 5 EXE 1 EXE EXE', False,
     ['only at n=0', 'no n&gt;0 makes them equal'.replace('&gt;', '>')], ['n=41'], []),
    # Q8b
    ('Q8b setup: From, To typed in pi show rad', Q8B[:-4], False, ['Eq:', 'From=', '0', 'rad', 'To=', '2' + PI, 'rad'], [DEG], []),
    ('Q8b the novice\'s keys: 1.11, 1.82, 4.25, 4.96 rad, never No Solution', Q8B, False,
     ['Every root in 0'] + RAD_ROWS, ['No Solution'], []),
    ('Q8b [W]: more digits in the Working (radians)', Q8B + ' TOOLS EXE', False, [], [], [TH + '=1.107148718, 1.81577499, 4.248741371, 4.957367644']),
    ('Q8b result: nothing past the right edge', Q8B, False, [], [], []),
    ('Q8b default 0 to 360: degrees with radians', Q8B_DEG, False,
     [TH + '=', '63.43', DEG, '(1.11 rad)', '104.04', DEG, '(1.82 rad)', '243.43', DEG, '(4.25 rad)', '284.04', DEG, '(4.96 rad)'], ['No Solution'], []),
    ('Trig Solve exact roots in degrees: 30 deg (pi/6 rad)', '2 DOWN DOWN DOWN EXE 2 SIN SHIFT 2 SHIFT LPAR 1 EXE EXE EXE EXE', False,
     ['30', DEG, '(' + PI + '/6 rad)', '150', DEG, '(5' + PI + '/6 rad)'], [], []),
    ('Trig Solve exact roots in a pi range: pi/6 rad (30 deg)', '2 DOWN DOWN DOWN EXE 2 SIN SHIFT 2 SHIFT LPAR 1 EXE 0 EXE 2 SHIFT 7 EXE EXE', False,
     [' rad', '(30' + DEG + ')', ' rad', '(150' + DEG + ')'], ['No Solution'], []),
    ('+ off: no Trig Solve in Equation (Casio\'s menu)', '2 DOWN DOWN DOWN EXE', True, ['Simultaneous'], ['Trig Solve', 'rad'], []),
    # search
    ('search "solve in the interval": Trig Solve first, no trigsolve()', S('solve in the interval'), False,
     ['Trig Solve  Equation'], ['trigsolve('], []),
    ('search "trig": Trig Solve first, no trigsolve()', S('trig'), False, ['Trig Solve  Equation'], ['trigsolve('], []),
    ('search "interval": Trig Solve, no trigsolve()', S('interval'), False, ['Trig Solve  Equation', 'Sign Change  Equation'], ['trigsolve('], []),
    ('search "solve cos": Trig Solve first', S('solve cos'), False, ['Trig Solve  Equation'], ['trigsolve('], []),
    ('search "sin": Trig Solve listed', S('sin'), False, ['Trig Solve  Equation'], ['trigsolve('], []),
    ('search "solve in the interval" EXE: the setup screen', S('solve in the interval') + 'EXE', False,
     ['Trig Solve', 'Eq:', 'From=', 'To='], ['trigsolve('], []),
    ('Q8b from search: 1.11, 1.82, 4.25, 4.96 rad', Q8B_SEARCH, False, ['Every root in 0'] + RAD_ROWS, ['No Solution'], []),
    ('search "solve the equation": the general solvers first, not Trig Solve', S('solve the equation'), False,
     ['SolveN()', 'solve()'], ['Trig Solve'], []),
    ('search "equation of the tangent": not Trig Solve', S('equation of the tangent'), False, ['Tangent to y=f(x)'], ['Trig Solve'], []),
    # rechecks
    ('nov2 Q12b recheck: 135 deg (3pi/4 rad)', RECHECK[0], False, ['Smallest positive:', TH + '=135' + DEG + ' ((3' + PI + ')' + FR + '(4) rad)'], ['No Solution'], []),
    ('nov2 Q9a recheck: x=5 (the only solution)', RECHECK[1], False, [], [], [r'\x90=5 (the only solution)']),
    ('nov2 Q9c recheck (EXE on past the new rows): N=133', RECHECK[2] + ' EXE EXE EXE', False, ['133.9791019', 'so N=133'], ['ERROR'], []),
    ('Sign Change: ends as typed, 1.5<x<1.6', SIGN, False, ['Sign change and f continuous,', r'so a root lies in 1.5<\x90<1.6'], ['3/2', '8/5'], []),
]

def one(c):
    name, keys, vanilla, want, nots, wk = c
    log, _ = run(keys, vanilla)
    return c, log

with ThreadPoolExecutor(max_workers=8) as ex:
    for (name, keys, vanilla, want, nots, wk), log in ex.map(one, CASES):
        have = strings(log)
        miss = ordered(have, want)
        bad = [n for n in nots if any(n in h for h in have)]
        wmiss = ordered(work(log), wk) if wk else []
        wide = too_wide(log) if 'right edge' in name else []
        check(name, not miss and not bad and not wmiss and not wide,
              ('missing %s ' % miss if miss else '') + ('shows %s ' % bad if bad else '') + ('Working missing %s ' % wmiss if wmiss else '') +
              ('too wide %s' % wide[:3] if wide else ''))

print('nov3fix1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
