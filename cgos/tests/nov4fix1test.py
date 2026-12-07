#!/usr/bin/env python3
"""NOV4FIX1: Equation > Area finds where the curve and the line meet, and the search keeps the whole phrase
(critiques/nov4.md, AQA 7357/1 June 2020), replayed from HOME (SIM_APP=os, + on, Degree) with the novice's keys.
- Q15: Curve y=e^x, From=0, To left empty, Line: y=6-e^(x/2) -> the To row says "(empty: where they meet)";
  Area=6ln(4)-5 with the mark scheme's lines: e^x = 6-e^(x/2), u = e^(x/2): u²+u-6 = 0, the factors, u = -3 rejected,
  u = 2: x = 2ln(2) = ln(4), Area = the integral from 0 to ln 4 of (6-e^(x/2)-e^x), [6x-2e^(x/2)-e^x] from 0 to ln(4),
  (6ln(4)-2e^(ln(2))-e^(ln(4))) - (0-2-1), = 6ln(4)-4-4+3, Area = 6ln(4)-5, = 12ln(2)-5.
- The knowledge path (To = ln 4 typed): the same lines from "Area =" on.
- From empty, a polynomial meet (x² and x+2), a decimal meet (e^x and x+2), never meeting, a sloped line's new lines.
- Regressions: nov3 Q10b (pi-2), nov2 Q14b (32ln 2 - 33/2), Line: x-axis with To empty still says what is missing.
- Search: 64 letters; "region enclosed between the curves" Area first, no Cumulative; "consecutive terms of a sequence"
  Sequence Behaviour first, no Binomial; a word cut by the cap is not searched.
    python3 tests/nov4fix1test.py [-v]"""
import os, subprocess, sys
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
    return esc(r.stderr.decode('latin-1'))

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

def rows(log):
    out, last = [], None
    for l in after_last_key(log):
        p = l.split(' ', 3)
        if p[0] == 'TEXT' and len(p) == 4 and p[1] == '44' and not p[3].startswith('Search: '): last = [p[3], 0]; out.append(last)     # (NOV4FIX1: a long query's box can start at x=44)
        elif p[0] == 'TEXTW' and last is not None and p[1] == '44': last[1] = int(p[3]); last = None
    return out

def too_wide(log, edge=384):
    bad = []
    for l in after_last_key(log):
        p = l.split(' ')
        if p[0] in ('TEXTW', 'MATHW') and len(p) == 4 and int(p[3]) > edge: bad.append(l)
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

PI, NEG, FR, SQ, CU, X, INT, TIMES = r'\xe6O', r'\x87', r'\xb9', r'\xe5\xc2', r'\xe5\xc3', r'\x90', r'\xe6\xbb', r'\xa9'
EX, EH = 'e^(' + X + ')', 'e^((' + X + ')' + FR + '(2))'
AREA = S('area of the shaded region') + 'EXE '
# AQA 7357/1 Jun20 Q15, the brief's keys: Curve e^x, From 0, To empty, Line: y= (popup 2), Line y=6-e^(x/2), Execute
Q15 = AREA + 'EXP XTT RIGHT EXE 0 EXE DOWN EXE 2 6 MINUS EXP FRAC XTT DOWN 2 RIGHT RIGHT EXE EXE'
Q15_SETUP = AREA + 'EXP XTT RIGHT EXE 0 EXE DOWN EXE 2'                      # on Line y=, with Line: y=
Q15K = AREA + 'EXP XTT RIGHT EXE 0 EXE SHIFT EXP 4 RPAR EXE EXE 2 6 MINUS EXP FRAC XTT DOWN 2 RIGHT RIGHT EXE EXE'
MEET = [EX + ' = 6-' + EH,
        'u = ' + EH + ': u' + SQ + '+u-6 = 0',
        '(u-2)(u+3) = 0',
        'u = ' + NEG + '3 rejected (' + EH + ' > 0)',
        'u = 2: x = 2ln(2) = ln(4)']
INTEGRAL = ['Area = ((6-' + EH + '-' + EX + '),0,ln(4))',
            '= [6' + X + '-2' + EH + '-' + EX + '] from 0 to ln(4)',
            '= (6ln(4)-2e^(ln(2))-e^(ln(4))) - (0-2-1)',
            '= 6ln(4)-4-4+3',
            'Area = 6ln(4)-5',
            '= 12ln(2)-5']
W = ' TOOLS EXE'
DOWN12 = ' DOWN' * 12
LINE_Y = 'EXE DOWN EXE '
# nov3 Q10b and nov2 Q14b (nov3fix3's keys)
Q10B = S('area of the shaded region') + 'EXE TAN SQUARE XTT EXE MINUS SHIFT 7 FRAC 4 EXE SHIFT 7 FRAC 4 EXE EXE 3 EXE'
Q10B_LINES = ['Line: y = tan((' + PI + ')' + FR + '(4))' + SQ + ' = 1',
              'Rectangle: ((' + PI + ')' + FR + '(4) - (' + NEG + '(' + PI + ')' + FR + '(4))) ' + TIMES + ' 1 = (' + PI + ')' + FR + '(2)',
              'tan' + SQ + X + ' = sec' + SQ + X + ' - 1',
              'Area = (' + PI + ')' + FR + '(2) - (2-(' + PI + ')' + FR + '(2)) = ' + PI + '-2']
Q14B = AREA + 'LPAR 2 XTT MINUS 8 RPAR SHIFT EXP XTT EXE 1 EXE 4 EXE EXE EXE EXE'
FROM_EMPTY = AREA + 'XTT SQUARE EXE DOWN 2 EXE ' + LINE_Y + 'XTT PLUS 2 EXE EXE'     # x², To 2, y=x+2: From = -1, 9/2
TO_POLY = AREA + 'XTT SQUARE EXE 0 EXE DOWN ' + LINE_Y + 'XTT PLUS 2 EXE EXE'        # x², From 0, y=x+2: To = 2, 10/3
DECIMAL = AREA + 'EXP XTT RIGHT EXE 0 EXE DOWN ' + LINE_Y + 'XTT PLUS 2 EXE EXE'     # e^x = x+2: no exact x
NEVER = AREA + 'EXP XTT RIGHT EXE 0 EXE DOWN ' + LINE_Y + 'MINUS 1 EXE EXE'          # e^x = -1
SLOPE = AREA + 'XTT SQUARE EXE 0 EXE 2 EXE ' + LINE_Y + '2 XTT EXE EXE'              # x², 0 to 2, y=2x: 4/3
XAXIS_EMPTY = AREA + 'XTT SQUARE EXE 0 EXE DOWN EXE EXE EXE'                         # Line: x-axis, To empty

SCREENS = [  # (name, keys, words drawn in order, words not drawn, Working lines in order)
    ('Q15 Setup: Line: y= -> To says "(empty: where they meet)"', Q15_SETUP, ['From=', '0', 'To=', '(empty: where they meet)', 'Line:', 'y='], ['?'], []),
    ('Q15 Setup: Line: x-axis -> To keeps "?"', AREA + 'EXP XTT RIGHT EXE 0 EXE', ['To=', '?'], ['(empty: where they meet)'], []),
    ('Q15: Area=6ln(4)-5 on the Result, the meeting lines under it', Q15, ['Area=', '6ln(4)-5', EX[:1], 'u = e', ': u'], ['Missing Value', 'ERROR', 'Fill in'], []),
    ('Q15 [W]: the meeting point, then the integral lines', Q15 + W, ['Working: Area'], [], MEET + INTEGRAL),
    ('Q15 [W] end of the Working: evaluation, Area = 6ln(4)-5, = 12ln(2)-5', Q15 + W + DOWN12, ['= [6' + X + '-2e', '] from 0 to ln(4)', '= (6ln(4)-2e', '^(ln(2))', '^(ln(4))', ') - (0-2-1)',
     '= 6ln(4)-4-4+3', 'Area = 6ln(4)-5', '= 12ln(2)-5'], [], []),
    ('Q15 To = ln 4 typed: Area=6ln(4)-5', Q15K, ['Area=', '6ln(4)-5'], ['ERROR', 'u = '], []),
    ('Q15 To = ln 4 typed [W]: the same lines from Area = on', Q15K + W, ['Working: Area'], [], INTEGRAL),
    ('From empty (x², To 2, y=x+2): From = -1, 9/2', FROM_EMPTY, ['Area=', '(9)' + FR + '(2)'], ['ERROR'], []),
    ('From empty [W]: meet at -1, 2; So From = -1', FROM_EMPTY + W, ['Working: Area'], [],
     [X + SQ + ' = ' + X + '+2', 'Meet at x = ' + NEG + '1, 2', 'So From = ' + NEG + '1', 'Area = ((2+' + X + '-' + X + SQ + '),' + NEG + '1,2)', 'Area = (9)' + FR + '(2)']),
    ('To empty (x², From 0, y=x+2): To = 2, 10/3', TO_POLY + W, ['Working: Area'], [], ['Meet at x = ' + NEG + '1, 2', 'So To = 2', 'Area = (10)' + FR + '(3)']),
    ('No exact meeting point (e^x = x+2): said so, a decimal', DECIMAL + W, ['Working: Area'], ['ERROR'], ['Meet at x = 1.146193221 (no exact x: a decimal)', 'Area = ']),
    ('They never meet (e^x = -1): said plainly', NEVER, ['Math ERROR', 'They never meet after From'], ['Area='], []),
    ('Sloped line (x², y=2x) [W]: Area = integral of (2x - x²), 4/3', SLOPE + W, ['Working: Area'], ['ERROR'],
     ['Area = ((2' + X + '-' + X + SQ + '),0,2)', '= [' + X + SQ + '-(' + X + CU + ')' + FR + '(3)] from 0 to 2', '= (4-(8)' + FR + '(3)) - 0', 'Area = (4)' + FR + '(3)']),
    ('nov3 Q10b: Area = pi-2', Q10B, ['Area=', PI + '-2', 'Line: y = tan('], ['ERROR', 'No exact'], []),
    ('nov3 Q10b [W]: line, rectangle, identity, area', Q10B + W, ['Working: Area'], [], Q10B_LINES),
    ('nov2 Q14b: Area = 32ln 2 - 33/2', Q14B, ['Area=', '32ln(2)-(33)' + FR + '(2)', 'By parts: u=ln('], ['(' + NEG], []),
    ('nov2 Q14b [W]: below the x-axis', Q14B + W, [], [], ['By parts: u=ln(' + X + ')', 'Negative: the region is below the x-axis, so Area=32ln(2)-(33)' + FR + '(2)']),
    ('Line: x-axis, To empty: Missing Value, Fill in To=', XAXIS_EMPTY, ['Missing Value', 'Fill in To='], ['where they meet'], []),
]

# search: (query, first row, rows (prefixes) never listed)
LONG = 'find the exact area of the region enclosed between the two curves'      # 65 letters: cut in "curves" at 64
SEARCH = [
    ('region enclosed between the curves', 'Area  Equation', ['Cuml()', 'Binomial Cumulative']),
    ('consecutive terms of a sequence', 'Sequence Behaviour  Recursion', ['Binomial']),
    (LONG, 'Area  Equation', ['Cuml()', 'Binomial Cumulative']),
    ('maximum number of consecutive days', 'FMax(,,)  Function Maximum', ['Sequence Behaviour']),
    ('area of the shaded region', 'Area  Equation', ['integrate()', 'parea()']),
]

with ThreadPoolExecutor(16) as ex:
    res_s = list(ex.map(lambda c: run(c[1]), SCREENS))
    res_q = list(ex.map(lambda c: run(S(c[0])), SEARCH))
    long_log = run(S(LONG))

for (name, keys, want, bad, wl), log in zip(SCREENS, res_s):
    have = strings(log)
    miss = ordered(have, want)
    found = [b for b in bad if any((b == h.strip()) if b == '?' else (b in h) for h in have)]
    wmiss = ordered(work(log), wl) if wl else []
    check(name, not miss and not found and not wmiss,
          ('missing %s' % miss if miss else '') + (' drawn %s' % found if found else '') + (' Working missing %s' % wmiss if wmiss else ''))
    check(name + ': fits', not too_wide(log), str(too_wide(log)[:3]))

for (q, first, never), log in zip(SEARCH, res_q):
    names = [n for n, w in rows(log)]
    ok = names and names[0] == first and not any(n.startswith(b) for n in names for b in never)
    check('search "%s"' % q, ok, '-> %s' % names)
    check('search "%s": each row in full' % q, all(w <= 344 for n, w in rows(log)), '')

# the query takes 64 letters (the box scrolls, its end in view), not 30
box = [s for s in strings(long_log) if s.startswith('Search: ')]
check('search keeps 64 letters: the box ends "TWO CURVE"', box and box[-1].endswith('BETWEEN THE TWO CURVE'), str(box[-1:]))

print('passed %d of %d' % (passed, total))
