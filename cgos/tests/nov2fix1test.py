#!/usr/bin/env python3
"""NOV2FIX1: the nov2 critique's wrong and inexact answers (AQA 7357/1 June 2022), replayed from HOME
(SIM_APP=os, + on, Degree) with the novice's keys, as critiques/nov2 and the brief write them.
- Q12b Geometric Series: the sum of (cos t)^n from n=0 is 2-sqrt2. The Sigma term / n from rows fill a and r;
  a letter inside r is solved for: every t in 0..360, the smallest positive in degrees and radians. The
  knowledge route (a=1, r=cos t typed) never says No Solution; r left empty is simplified (-sqrt2/2).
- Q14a Trapezium Rule: Ordinates (the question's word) and Strips, each set from the other; 5 ordinates give
  h=3/4 and 5.276344302. nov1's Q5a (y values) still gives h=0.6 and 2.331513.
- Q10b Sign Change: the conclusion with the ends as typed and f's letter: pi/5 < t < 2pi/5.
- Q5 Graph&Table Tangent Line (+ on): y=-32x+16 exactly, TOOLS > Show Working; + off: Casio's screen (no line).
- No result line in these forms ends past the right edge (x + width <= 384, SIM_TEXTW).
    python3 tests/nov2fix1test.py [-v]"""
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

def run(keys, vanilla=False):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_FIELDLOG='1', SIM_TEXTW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return r.stderr.decode('latin-1'), hashlib.md5(r.stdout).hexdigest()[:16]

def after_last_key(log):
    return log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines()

def strings(log):
    """TEXT, MATH and FIELD strings drawn after the last key, in order"""
    out = []
    for l in after_last_key(log):
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH', 'FIELD') and len(p) == 4 and p[3].strip(): out.append(p[3])
    return out

def work(log):
    return [l[5:] for l in log.splitlines() if l.startswith('WORK ')]

def too_wide(log):
    """the drawn strings and expressions that end past the right edge"""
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
def S(word): return '1 SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper()) + ' EXE '

TH = r'\xe6G'                                   # theta, as the log writes it
GEO = S('sum to infinity')                       # Geometric Series: Sigma term, n from, a, r, n, Last term, Sum, Sum to infinity
NOVICE = GEO + 'LPAR COS SHIFT 2 RPAR POW ALPHA 8 RIGHT EXE 0 EXE DOWN DOWN DOWN DOWN DOWN 2 MINUS SQRT 2 EXE EXE'
KNOW = GEO + 'DOWN DOWN 1 EXE COS SHIFT 2 EXE DOWN DOWN DOWN 2 MINUS SQRT 2 EXE EXE'
R_EMPTY = GEO + 'DOWN DOWN 1 EXE EXE DOWN DOWN DOWN 2 MINUS SQRT 2 EXE EXE'
NO_ROOT = GEO + 'LPAR COS SHIFT 2 RPAR POW ALPHA 8 RIGHT EXE 0 EXE DOWN DOWN DOWN DOWN DOWN 0 DOT 2 5 EXE EXE'
ARITH = ('1 SHIFT CATALOG XTT 6 COS DIV SIN 7 SQUARE DIV COS SQRT DOT MUL SQUARE 5 1 SQUARE 8 SQRT SQUARE EXE '
         '1 5 EXE 1 1 EXE EXE EXE 1 0 0 0 0 0 EXE EXE EXE EXE EXE')   # critiques/nov2/q9c.keys (a=15, d=11, Sum=100000); NOV3FIX1: EXE past the new rows
TRAP = S('trapezium') + 'LPAR 2 XTT MINUS 8 RPAR SHIFT EXP XTT EXE EXE 1 EXE 4 EXE 5 EXE EXE'
Q5A = (S('trapezium') + 'DOWN 2 DOT 9 0 9 8 8 COMMA 1 DOT 2 6 4 8 5 COMMA 0 DOT 6 2 3 0 5 COMMA 0 DOT 3 2 3 7 4 COMMA '
       '0 DOT 1 7 2 6 3 COMMA 0 DOT 0 9 3 2 9 EXE 1 EXE 4 EXE EXE EXE')          # critiques/nov1/q5a.keys
SIGN = (S('change of sign') + 'SHIFT 2 SHIFT LPAR SIN 2 SHIFT 2 EXE FRAC SHIFT 7 DOWN 5 RIGHT EXE FRAC 2 SHIFT 7 DOWN 5 RIGHT EXE EXE')
TAN = '5 LPAR XTT MINUS 2 RPAR POW 4 RIGHT EXE DOWN EXE TOOLS 6 2 0 EXE'

ANSWER = [r'Smallest positive:', TH + r'=135\x9c ((3\xe6O)\xb9(4) rad)']
LINES = [r'n=0: a=(cos(' + TH + r')\xe5\xc0)=1', r'r=(term(n+1))\xb9(term(n))=cos(' + TH + ')',
         r'(1)\xb9(1-cos(' + TH + r')) = 2-\x86(2)', r'cos(' + TH + r') = 1 - (1)\xb9(2-\x86(2))', r'= \x87(\x86(2))\xb9(2)',
         r'Every ' + TH + r' in 0\x10' + TH + r'\x10360\x9c:', TH + r'=135\x9c', TH + r'=225\x9c'] + ANSWER

# (name, keys, vanilla, wanted strings in order on the last screen, strings that must not be there, Working lines in order)
CASES = [
    ('Q12b novice route (Sigma term, n from=0): the answer first, every theta, 3pi/4 rad', NOVICE, False,
     ANSWER + LINES[:2], ['No Solution'], []),
    ('Q12b novice route: Show Working has every line', NOVICE + ' TOOLS 2', False, [], [], LINES),
    ('Q12b novice route scrolled: cos theta = -sqrt2/2, theta=135, 225', NOVICE + ' DOWN DOWN DOWN DOWN DOWN DOWN', False,
     [r'= \x87(\x86(2))\xb9(2)', TH + r'=135\x9c', TH + r'=225\x9c'], ['No Solution'], []),
    ('Q12b knowledge route (a=1, r=cos theta): never No Solution', KNOW, False, ANSWER, ['No Solution', 'No values fit'], []),
    ('Q12b knowledge route: the lines without the Sigma rows', KNOW + ' TOOLS 2', False, [], [],
     LINES[2:]),
    ('Q12b r left empty: r=-sqrt2/2, simplified, on screen', R_EMPTY, False, ['Ratio r', r'\x87(\x86(2))\xb9(2)'], [r'(\x872+\x86(2))'], []),
    ('Q12b |r| >= 1: says why, not No Solution', NO_ROOT, False, ['No ' + TH + ' fits:', 'a sum to infinity', 'needs -1<r<1'], ['No Solution'], []),
    ('Q12b setup: Sum to infinity=2-sqrt2 shown whole', NOVICE[:-4], False, ['Sum to infinity', r'2-\x86(2)'], [], []),
    ('Q9c Arithmetic: nth term on screen, not cut', ARITH, False, ['nth term', '1477.77012'], [], []),
    ('Q14a 5 ordinates: Estimate, Area, then Ordinates: 5, h=3/4, the rule', TRAP, False,
     ['Estimate=', r'\x875.276344302', 'Area=', '5.276344302', 'Ordinates: 5, Strips: 4'], ['ERROR'], []),
    ('Q14a scrolled: h=3/4, the rule with the values put in', TRAP + ' DOWN DOWN DOWN DOWN', False,
     ['Ordinates: 5, Strips: 4', 'h=', r'(3)\xb9(4)', '0.75/2(-0+0+2(-2.518-2.749', '-1.768))'], ['ERROR'], []),
    ('Q14a setup: Ordinates=5 after To, Strips=4 under it', S('trapezium'), False, ['To=', 'Ordinates=', '5', 'Strips=', '4'], [], []),
    ('Trapezium: Ordinates=7 sets Strips=6', S('trapezium') + 'DOWN DOWN DOWN DOWN 7 EXE', False, ['Ordinates=', '7', 'Strips=', '6'], [], []),
    ('Trapezium: Strips=3 sets Ordinates=4', S('trapezium') + 'DOWN DOWN DOWN DOWN DOWN 3 EXE', False, ['Ordinates=', '4', 'Strips=', '3'], [], []),
    ('nov1 Q5a y values: h=0.6, 2.331513', Q5A, False, ['Estimate=', '2.331513', 'Ordinates: 6, Strips: 5', 'h=', '0.6'], ['ERROR'], []),
    ('Q10b Sign Change: f(a), f(b), then pi/5 < theta < 2pi/5', SIGN, False,
     ['f(0.6283185307)=', 'f(1.256637061)=0.6688518091', 'Sign change and f continuous,', 'so a root lies in', r'(\xe6O)\xb9(5)', r'(2\xe6O)\xb9(5)'],
     ['0.6283185307<'], []),
    ('Q5 tangent (+ on): Line: y=-32x+16 exactly', TAN, False, [r'Line: y=\x8732\x90+16'], ['32.0000'], []),
    ('Q5 tangent (+ on): TOOLS > Show Working', TAN + ' TOOLS EXE', False, ['Working: Tangent Line'], [],
     [r'dy/dx = 4(\x90-2)\xe5\xc3', r'At x=0: dy/dx = \x8732', 'y = 16', r'y - 16 = \x8732(x - 0)', r'y = \x8732\x90+16']),
    ('Q5 tangent (+ off): Casio\'s screen, no line', TAN, True, ['Select run position', 'Tangent', 'X=0', 'Y=16'], ['Line:'], []),
]

def one(c):
    name, keys, van, want, lack, wl = c
    log, frame = run(keys, van)
    return log, frame

with ThreadPoolExecutor(16) as ex:
    logs = list(ex.map(one, CASES))
for (name, keys, van, want, lack, wl), (log, frame) in zip(CASES, logs):
    have = strings(log)
    miss = ordered(have, want) + ['NOT ' + w for w in lack if any(w in s for s in have)]
    if wl: miss += ['WORK ' + w for w in ordered(work(log), wl)]
    check(name, not miss, '%s\n     drawn: %s\n     work: %s' % (miss, ' | '.join(have)[:700], ' | '.join(work(log))[:400]))
    if 'TOOLS' not in keys.split()[-2:]:
        bad = too_wide(log)
        check(name + ': nothing past the right edge', not bad, str(bad[:4]))

# + off: TOOLS on the tangent screen does what Casio's does (nothing here)
a, b = run(TAN, True), run(TAN + ' TOOLS', True)
check('Q5 tangent (+ off): TOOLS leaves Casio\'s screen as it is', a[1] == b[1], '')
print('passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
