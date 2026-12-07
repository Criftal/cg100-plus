#!/usr/bin/env python3
"""NOV4FIX3: Arithmetic Series takes a sum written with Sigma and letters (AQA 7357/1 June 2020 Q10b), replayed from
HOME (SIM_APP=os, + on, Degree) with the novice's keys.
- Q10b(i): Sigma term=BR+C, r from=10, r to=100, Sum Sn=7735 -> a=10b+c, d=b | n=100-10+1=91 | S=91/2(2(10b+c)+90b)
  | =7735 | 91(55b+c)=7735 | 55b+c=85, then which rows give b and c (one fact short).
- Q10b(ii): nth term: n=40, nth term=4u2 (4 ALPHA 1 2, shown 4u2 with a subscript) -> b=3/2, c=5/2 first, then
  u40=a+39d=49b+c | u2=a+d=11b+c | 49b+c=4(11b+c) | 5b-3c=0, every line read from the result frames (scrolled).
- Other Sigma cases: numbers only (the sum worked out), n as the counter, a term fact as a number, errors said plainly;
  4u2 without a Sigma (a and d unknown).
- nov3's Q6a (a=7, d=-1/2) and Q6b (n=41) with the rows moved (3 more DOWNs); Q6b opens on n=41 with its own
  Sn, Tn lines under it; "n=0 rejected" / "(no terms)" fit the screen.
- Search: "series" / "sum of this series" list the series forms, not sumseries() or seriesx().
- VANILLA: none of it.
    python3 tests/nov4fix3test.py [-v]"""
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
        if p[0] == 'TEXT' and len(p) == 4 and p[1] == '44' and not p[3].startswith('Search: '): last = [p[3], 0]; out.append(last)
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

FR, NEG, SIG, SUBN = r'\xb9', r'\x87', r'\xe5Q', r'\xe5\xde'
def sub(n): return ''.join(r'\xe5\xd1' if c == '1' else r'\xe7' + c for c in str(n))
ARS = S('arithmetic series') + 'EXE'
# the novice's keys: the Sigma's rows are under "First terms" (DOWN), the sum is 4 rows under "r to"; EXE on to Execute
Q10I = ARS + ' DOWN ALPHA FRAC ALPHA 6 PLUS ALPHA SQRT EXE 1 0 EXE 1 0 0 EXE DOWN DOWN DOWN DOWN 7 7 3 5 EXE EXE EXE EXE EXE'
# (ii): back to Setup (on Execute), up to "nth term: n", 40, 4u2, EXE on to Execute
Q10II = Q10I + ' BACK UP UP UP UP UP UP 4 0 EXE 4 ALPHA 1 2 EXE EXE EXE EXE EXE EXE'
Q6A = ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 9 EXE 3 EXE 4 2 EXE 2 1 EXE EXE EXE EXE'
Q6B = ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 9 EXE 3 EXE 4 2 EXE 2 1 EXE MINUS 1 8 EXE 3 FRAC 4 EXE EXE EXE'
SIGMA = ARS + ' DOWN '          # on the Sigma term row
TO_EXE = ' EXE EXE EXE EXE'      # from "Sum Sn: n" (after the sum's EXE) on to Execute, then Execute

I_LINES = ['a=10b+c, d=b', 'n=100-10+1=91', 'S=(91)' + FR + '(2)(2(10b+c)+90b)', '=7735', '91(55b+c)=7735', '55b+c=85']
II_LINES = ['u' + sub(40) + '=a+39d=49b+c', 'u' + sub(2) + '=a+d=11b+c', '49b+c=4(11b+c)', '5b-3c=0']
BC = 'b=(3)' + FR + '(2), c=(5)' + FR + '(2)'

jobs = {
    'open': (ARS, {}), 
    'q10i': (Q10I, {}), 'q10i_w': (Q10I + ' TOOLS EXE', {}),
    'q10ii_w': (Q10II + ' TOOLS EXE', {}),
    'u_row': (ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 4 0 EXE 4 ALPHA 1 2 EXE', {}),
    'num': (SIGMA + '3 ALPHA 6 PLUS 2 EXE 1 EXE 2 0 EXE' + ' EXE' * 9, {}),
    'num_w': (SIGMA + '3 ALPHA 6 PLUS 2 EXE 1 EXE 2 0 EXE' + ' EXE' * 9 + ' TOOLS EXE', {}),
    'num_bad': (SIGMA + '3 ALPHA 6 PLUS 2 EXE 1 EXE 2 0 EXE DOWN DOWN DOWN DOWN 6 0 0 EXE' + TO_EXE, {}),
    'n_ctr': (SIGMA + '2 ALPHA 8 MINUS 1 EXE', {}),
    'n_ctr_w': (SIGMA + '2 ALPHA 8 MINUS 1 EXE EXE 5 EXE' + ' EXE' * 9 + ' TOOLS EXE', {}),
    'term_num_w': (Q10I + ' BACK UP UP UP UP UP UP 4 0 EXE 6 1 EXE EXE EXE EXE EXE EXE TOOLS EXE', {}),
    'no_to': (SIGMA + 'ALPHA FRAC ALPHA 6 PLUS ALPHA SQRT EXE 1 0 EXE EXE DOWN DOWN DOWN DOWN 7 7 3 5 EXE' + TO_EXE, {}),
    'not_ap': (SIGMA + 'ALPHA 6 SQUARE EXE 1 EXE 1 0 EXE' + ' EXE' * 9, {}),
    'uk_ad_w': (ARS + ' DOWN DOWN DOWN DOWN DOWN DOWN 4 0 EXE 4 ALPHA 1 2 EXE 4 2 EXE 2 1 EXE EXE EXE EXE TOOLS EXE', {}),
    'q6a': (Q6A, {}), 'q6a_w': (Q6A + ' TOOLS EXE', {}),
    'q6b': (Q6B, {}), 'q6b_w': (Q6B + ' TOOLS EXE', {}),
    'van': (Q10II, {'vanilla': True}),
}
for k in range(0, 31, 2): jobs['desc_%d' % k] = (ARS + ' TOOLS 1' + ' DOWN' * k, {})
for k in range(1, 9): jobs['q10ii_%d' % k] = (Q10II + ' DOWN' * k, {})
jobs['q10ii_0'] = (Q10II, {})
for k in range(1, 7): jobs['q6b_%d' % k] = (Q6B + ' DOWN' * k, {})
for k in range(1, 7): jobs['q10i_%d' % k] = (Q10I + ' DOWN' * k, {})
WORDS = ['series', 'sum of this series', 'arithmetic series', 'series expansion', 'sum']
for w in WORDS: jobs['s:' + w] = (S(w), {})
with ThreadPoolExecutor(8) as ex:
    futs = {k: ex.submit(run, v[0], **v[1]) for k, v in jobs.items()}
    G = {k: f.result() for k, f in futs.items()}

def has(log, *subs): return all(any(s in t for t in strings(log)) for s in subs)
def none_of(log, sub_): return not any(sub_ in t for t in strings(log))
def seen(prefix, n): return [t for k in range(n) for t in strings(G['%s_%d' % (prefix, k)] if k else G[prefix if prefix != 'q10ii' else 'q10ii_0'])]

# --- the form
check('the Sigma rows under First terms', not ordered(strings(G['open']), ['First terms', SIG + ' term', 'r from', 'r to', 'First term a']), strings(G['open'])[:8])
d = ' '.join(t for k in range(0, 31, 2) for t in strings(G['desc_%d' % k]) if t not in ('=', '?'))
check('Input Descriptions: the Sigma term', SIG + ' term: the term after the ' + SIG in d, d[:200])
check('Input Descriptions: nth term takes 4u2', 'nth term: a number, or like' in d and '4u2 (4 ' in d and 'the 2nd term)' in d, d[-400:])
check('nth term row shows 4u' + sub(2), has(G['u_row'], '4u' + sub(2)), strings(G['u_row'])[-8:])
check('n in the Sigma term: the rows say n from, n to', has(G['n_ctr'], 'n from', 'n to') and none_of(G['n_ctr'], 'r from'), strings(G['n_ctr'])[:8])
# --- Q10b(i)
w = work(G['q10i_w'])
check('Q10b(i) Working: the mark scheme lines in order', not ordered(w, I_LINES), w)
check('Q10b(i) ends at 55b+c=85, then the missing fact', not ordered(w, ['55b+c=85', 'To find b and c:', 'fill in nth term: n', 'and nth term']), w)
check('Q10b(i) no b, c values', not any(l.startswith('b=') for l in w), w)
fr = [t for k in range(7) for t in strings(G['q10i_%d' % k] if k else G['q10i'])]
check('Q10b(i) result frames: every line', not ordered(fr, I_LINES), fr)
check('Q10b(i) opens on the first line', strings(G['q10i'])[1:2] == ['a=10b+c, d=b'], strings(G['q10i'])[:3])
check('Q10b(i) nothing past the right edge', not any(too_wide(G['q10i_%d' % k] if k else G['q10i']) for k in range(7)), too_wide(G['q10i']))
# --- Q10b(ii)
check('Q10b(ii) opens on b=3/2, c=5/2', strings(G['q10ii_0'])[1:2] == [BC], strings(G['q10ii_0'])[:3])
w = work(G['q10ii_w'])
check('Q10b(ii) Working: every line in order', not ordered(w, I_LINES + II_LINES + [BC]), w)
check('Q10b(ii) Working: no missing-fact rows', not any('To find' in l for l in w), w)
fr = [t for k in range(9) for t in strings(G['q10ii_%d' % k])]
check('Q10b(ii) result frames: b, c then every line', not ordered(fr, [BC] + I_LINES + II_LINES), [t for t in fr if t != 'Arithmetic Series'])
check('Q10b(ii) nothing past the right edge', not any(too_wide(G['q10ii_%d' % k]) for k in range(9)), [too_wide(G['q10ii_%d' % k]) for k in range(9)])
check('Q10b(ii) never sumseries 5005B+91C', none_of(G['q10ii_0'], '5005'))
# --- other Sigma cases
check('numbers only: the sum worked out first, 670', strings(G['num'])[1:2] == ['S=(20)' + FR + '(2)(10+57)'] and has(G['num'], '=670'), strings(G['num'])[:4])
check('numbers only [W]: a=5, d=3, n=20', not ordered(work(G['num_w']), ['a=5, d=3', 'n=20', 'S=(20)' + FR + '(2)(10+57)', '=670']), work(G['num_w']))
check('numbers only, a sum that does not fit: says so', has(G['num_bad'], 'No Solution'), strings(G['num_bad'])[-4:])
check('n as the counter (2n-1, to 5): a=1, d=2, n=5, 25', not ordered(work(G['n_ctr_w']), ['a=1, d=2', 'n=5', '=25']), work(G['n_ctr_w']))
w = work(G['term_num_w'])
check('a term as a number (u40=61): b=4, c=-135', not ordered(w, ['55b+c=85', 'u' + sub(40) + '=a+39d=49b+c', '49b+c=61', 'b=4, c=' + NEG + '135']), w)
check('no "r to": Missing Value names it', has(G['no_to'], 'Missing Value', 'r to'), strings(G['no_to'])[-4:])
check('r squared: Not arithmetic', has(G['not_ap'], 'Not arithmetic'), strings(G['not_ap'])[-4:])
w = work(G['uk_ad_w'])
check('4u2 without a Sigma: a=14/13, d=6/65', not ordered(w, ['u' + sub(40) + '=a+39d', 'a+39d=4(a+d)', '3a-35d=0', 'First term a=(14)' + FR + '(13)', 'Difference d=(6)' + FR + '(65)']), w)
# --- nov3's Q6a, Q6b with the rows moved
check('Q6a: a=7, d=-1/2', has(G['q6a'], 'First term a=7', 'Difference d=' + NEG + '(1)' + FR + '(2)'), strings(G['q6a'])[:4])
check('Q6a Working as nov3', not ordered(work(G['q6a_w']), ['u' + sub(9) + '=a+8d=3', 'S' + sub(21) + '=(21)' + FR + '(2)(2a+20d)=42', 'a+10d=2', '2d=' + NEG + '1', 'd=' + NEG + '(1)' + FR + '(2)', 'a=7']), work(G['q6a_w']))
s = strings(G['q6b'])
check('Q6b opens on n=41, then its Sn, Tn lines', s[1:2] == ['n=41'] and len(s) > 2 and s[2].startswith('S' + SUBN + '=(n)'), s[:4])
check('Q6b the a and d lines after (scrolled)', not ordered([t for k in range(7) for t in strings(G['q6b_%d' % k] if k else G['q6b'])], ['n=41', 'S' + SUBN + '=T' + SUBN + ': n=0 or n=41', 'n=0 rejected', '(no terms)', 'u' + sub(9) + '=a+8d=3']))
check('Q6b Working: n=0 rejected on two rows', not ordered(work(G['q6b_w']), ['n=0 or n=41', 'n=0 rejected', '(no terms)', 'n=41']), work(G['q6b_w']))
check('Q6b nothing past the right edge', not any(too_wide(G['q6b_%d' % k] if k else G['q6b']) for k in range(7)), [too_wide(G['q6b_%d' % k] if k else G['q6b']) for k in range(7)])
# --- search
for wd in ['series', 'sum of this series']:
    r = [x[0] for x in rows(G['s:' + wd])]
    check('"%s": the series forms, no sumseries()/seriesx()' % wd, any(x.startswith('Arithmetic Series') for x in r) and not any(x.startswith(('sumseries', 'seriesx')) for x in r), r)
r = [x[0] for x in rows(G['s:series expansion'])]
check('"series expansion" keeps seriesx()', any(x.startswith('seriesx') for x in r), r)
r = [x[0] for x in rows(G['s:sum'])]
check('"sum" keeps sumseries() (sums of r, r squared)', any(x.startswith('sumseries') for x in r), r)
# --- VANILLA
check('VANILLA: no Arithmetic Series, no Sigma rows', none_of(G['van'], 'Arithmetic Series') and none_of(G['van'], SIG + ' term') and none_of(G['van'], 'b=(3)'), strings(G['van'])[:4])
print('passed %d of %d' % (passed, total))
