#!/usr/bin/env python3
"""NOV4FIX2: a model in t with pi inside sin, and inequalities a novice can type (critiques/nov4.md item 2,
AQA 7357/1 June 2020 Q8a, Q8b, Q4b), replayed from HOME (SIM_APP=os, + on, Degree) with the novice's keys.
- Q8a: FMin(3.87sin(2pi(T+101.75)/365)+11.7, 0, 350) -> {172, 783/100} (never 11.8183), Working "pi inside sin:
  radians", "Minimum at T = 172", "value = 3.87sin(3pi/2) + 11.7 = -3.87 + 11.7 = 7.83"; H= typed first names it H.
  COMMA over the template's commas: Syntax ERROR with "The commas are already there: > moves over them".
- solve(model=14) in Degree: never "No Solution" (the radian roots, 300.220275 ...).
- Q8b: "exceeds" -> solve(); the hint names the > keys; solve(model>14) -> the pieces in two periods,
  300.22<T<408.78, "Each lasts 108.55945", Working: the equation, the period, the roots, Holds/Fails, the subtraction.
- Q4b: "inequality" -> solve(); |x| via Catalog > Numeric Calc; solve(4-|2x-6|>2) -> {2<x<4}, "|2x-6| = 2: x = 2 or x = 4".
- Search: the inequality words list solve() first; zsolve() not under "solve"; Min()/Max() not under minimum/maximum.
- Old: x in Radian {172, 783/100}; SIM_VANILLA=1: Casio's FMin (degrees, T not the variable, no Working row).
    python3 tests/nov4fix2test.py [-v]"""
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

def run(keys, vanilla=False, rad=False):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_FIELDLOG='1', SIM_TEXTW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    if rad: e['SIM_RAD'] = '1'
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

PI, LE, X, FR, NEG = r'\xe6O', r'\x10', r'\x90', r'\xb9', r'\x87'
MODEL = '3 DOT 8 7 SIN FRAC 2 SHIFT 7 LPAR ALPHA DIV PLUS 1 0 1 DOT 7 5 RPAR DOWN 3 6 5 RIGHT RPAR PLUS 1 1 DOT 7'
MODELX = MODEL.replace('ALPHA DIV', 'XTT')
GT = 'CATALOG UP EXE UP EXE DOWN DOWN DOWN DOWN DOWN DOWN EXE'     # Catalog > All > Symbol > ">"
ABS = 'CATALOG DOWN DOWN DOWN EXE EXE'                             # Catalog > Numeric Calc > Absolute Value
Q8A = S('minimum') + 'EXE ' + MODEL + ' RIGHT 0 RIGHT 3 5 0 EXE'
Q8A_COMMA = S('minimum') + 'EXE ' + MODEL + ' COMMA 0 COMMA 3 5 0 EXE'
Q8B = S('exceeds') + 'EXE ' + MODEL + ' ' + GT + ' 1 4 EXE'
Q4B = S('inequality') + 'EXE 4 MINUS ' + ABS + ' 2 XTT MINUS 6 RIGHT ' + GT + ' 2 EXE'
VAN_FMIN = '1 CATALOG DOWN EXE ' + ' '.join(['DOWN'] * 8) + ' EXE '

jobs = {
    'q8a': (Q8A, {}), 'q8a_w': (Q8A + ' TOOLS EXE', {}), 'q8a_comma': (Q8A_COMMA, {}),
    'q8a_h': (S('minimum') + 'EXE ALPHA SIN SHIFT LPAR ' + MODEL + ' RIGHT 0 RIGHT 3 5 0 EXE TOOLS EXE', {}),
    'fmax': (S('maximum') + 'EXE ' + MODEL + ' RIGHT 0 RIGHT 3 5 0 EXE TOOLS EXE', {}),
    'solve_eq': (S('solve') + 'EXE ' + MODEL + ' SHIFT LPAR 1 4 EXE TOOLS EXE', {}),
    'solve_eq_r': (S('solve') + 'EXE ' + MODEL + ' SHIFT LPAR 1 4 EXE', {}),
    'q8b_hint': (S('exceeds') + 'EXE ' + MODEL, {}),
    'q8b': (Q8B, {}), 'q8b_w': (Q8B + ' TOOLS EXE', {}),
    'q4b_hint': (S('inequality') + 'EXE 4 MINUS', {}),
    'q4b_empty': (S('inequality') + 'EXE', {}),
    'q4b': (Q4B, {}), 'q4b_w': (Q4B + ' TOOLS EXE', {}),
    'rad_x': (S('minimum') + 'EXE ' + MODELX + ' RIGHT 0 RIGHT 3 5 0 EXE', {'rad': True}),
    'van_t': (VAN_FMIN + MODEL + ' RIGHT 0 RIGHT 3 5 0 EXE', {'vanilla': True}),
    'van_x': (VAN_FMIN + MODELX + ' RIGHT 0 RIGHT 3 5 0 EXE', {'vanilla': True}),
    'plus_x_deg': (S('minimum') + 'EXE ' + MODELX.replace('SHIFT 7 ', '') + ' RIGHT 0 RIGHT 3 5 0 EXE', {}),
}
WORDS = ['exceeds', 'more than', 'greater than', 'less than', 'below', 'above', 'at least', 'at most', 'inequality',
         'solve', 'solve the inequality', 'complex roots', 'minimum', 'maximum', 'at least one', 'least value',
         'minimum number of hours']
for w in WORDS: jobs['s:' + w] = (S(w), {})
with ThreadPoolExecutor(8) as ex:
    futs = {k: ex.submit(run, v[0], **v[1]) for k, v in jobs.items()}
    L = {k: f.result() for k, f in futs.items()}

def has(log, *subs): return all(any(s in t for t in strings(log)) for s in subs)
def none_of(log, sub): return not any(sub in t for t in strings(log))

# --- Q8a: FMin of the model in T, Degree
check('Q8a FMin -> {172, 783/100}', has(L['q8a'], '{172,(783)' + FR + '(100)}'), strings(L['q8a'])[-3:])
check('Q8a never 11.8183 (degrees, T ignored)', none_of(L['q8a'], '11.8183') and none_of(L['q8a'], '(7)' + FR + '(4)'))
check('Q8a TOOLS: Working row', has(L['q8a'], 'TOOLS: Working'))
w = work(L['q8a_w'])
check('Q8a Working lines in order', not ordered(w, [PI + ' inside sin: radians', 'Minimum at T = 172',
      'value = 3.87sin((3' + PI + ')' + FR + '(2)) + 11.7 = ' + NEG + '3.87 + 11.7 = 7.83']), w)
check('Q8a Working drawn (value line)', has(L['q8a_w'], 'Minimum at T = 172', PI + ' inside sin: radians'))
check('Q8a H= typed first: the line names H', any(l.startswith('H = 3.87sin(') for l in work(L['q8a_h'])), work(L['q8a_h']))
check('Q8a H= typed first: same answer', has(L['q8a_h'], 'Minimum at T = 172'))
check('Q8a COMMA: Syntax ERROR', has(L['q8a_comma'], 'Syntax ERROR'))
check('Q8a COMMA: the reason names the commas', has(L['q8a_comma'], 'The commas are already there:'), strings(L['q8a_comma'])[-3:])
check('Q8a COMMA: the reason names the key', has(L['q8a_comma'], r'\xe6\x9e moves over them'))
wf = work(L['fmax'])
check('FMax: radians and T', not ordered(wf, [PI + ' inside sin: radians', 'Maximum at T = ']) and none_of(L['fmax'], '11.8183'), wf)
# --- solve(model=14) in Degree
check('solve(model=14) Degree: not No Solution', none_of(L['solve_eq_r'], 'No Solution'))
check('solve(model=14) Degree: the radian roots', has(L['solve_eq_r'], '300.220275,', '408.779725,'), strings(L['solve_eq_r'])[:4])
check('solve(model=14): the reading in the Working', any(PI + ' inside sin: radians' in l for l in work(L['solve_eq'])), work(L['solve_eq'])[:2])
# --- Q8b
r = rows(L['s:exceeds'])
check('"exceeds" lists solve() first', bool(r) and r[0][0].startswith('solve()'), r[:3])
check('Q8b hint names the > keys', has(L['q8b_hint'], '&gt; &lt;: CATALOG All&gt;Symbol') or has(L['q8b_hint'], '> <: CATALOG All>Symbol'), strings(L['q8b_hint'])[-2:])
check('Q8b answer: 300.22<T<408.78', has(L['q8b'], '300.22&lt;T&lt;408.78') or has(L['q8b'], '300.22<T<408.78'), strings(L['q8b']))
check('Q8b answer: the pieces in two periods', has(L['q8b'], '{0' + LE + 'T') and (has(L['q8b'], '665.22&lt;T' + LE + '730}') or has(L['q8b'], '665.22<T' + LE + '730}')))
check('Q8b row: Each lasts 108.55945', has(L['q8b'], 'Each lasts 108.55945'))
check('Q8b no No Solution', none_of(L['q8b'], 'No Solution'))
w = [l.replace('&lt;', '<').replace('&gt;', '>') for l in work(L['q8b_w'])]
check('Q8b Working in order', not ordered(w, [PI + ' inside sin: radians', 'Equation: 3.87sin(', 'Repeats every 365',
      'Roots: {43.77972499,300.220275,408.779725,665.220275}', 'Holds: 300.220275<T<408.779725',
      'Fails: 408.779725<T<665.220275', 'Lasts 408.779725 - 300.220275 = 108.55945']), w)
check('Q8b Working: the equation H = 14 (M1)', any(l.startswith('Equation:') and l.endswith('=14') for l in w), w[:2])
# --- Q4b
r = rows(L['s:inequality'])
check('"inequality" lists solve() first', bool(r) and r[0][0].startswith('solve()'), r[:3])
check('Q4b hint names |x| once typing', has(L['q4b_hint'], '|x|: Numeric Calc'))
check('Q4b hint: the example while empty', has(L['q4b_empty'], 'equation: like 2ln'))
check('Q4b answer {2<x<4}', has(L['q4b'], '{2&lt;' + X + '&lt;4}') or has(L['q4b'], '{2<' + X + '<4}'), strings(L['q4b'])[-3:])
w = [l.replace('&lt;', '<').replace('&gt;', '>') for l in work(L['q4b_w'])]
check('Q4b Working: critical values line', not ordered(w, ['Critical values: {2,4}', ' = 2: ' + X + ' = 2 or ' + X + ' = 4', 'Holds: 2<' + X + '<4']), w)
# --- search words
for wd in ['exceeds', 'more than', 'greater than', 'less than', 'below', 'above', 'at least', 'at most']:
    r = rows(L['s:' + wd])
    check('"%s" lists solve() first' % wd, bool(r) and r[0][0].startswith('solve()'), r[:2])
r = rows(L['s:at least one'])
check('"at least one" keeps leastn() first', bool(r) and r[0][0].startswith('leastn()'), r[:2])
r = rows(L['s:least value'])
check('"least value" is not solve()', not (r and r[0][0].startswith('solve()')), r[:2])
for wd in ['solve', 'solve the inequality']:
    r = rows(L['s:' + wd])
    check('"%s": no zsolve()' % wd, r and not any(x[0].startswith('zsolve') for x in r), r)
r = rows(L['s:complex roots'])
check('"complex roots" keeps zsolve()', any(x[0].startswith('zsolve') for x in r), r)
for wd, f, m in (('minimum', 'FMin', 'Min('), ('maximum', 'FMax', 'Max(')):
    r = rows(L['s:' + wd])
    check('"%s": %s first' % (wd, f), bool(r) and r[0][0].startswith(f), r[:2])
    check('"%s": no %s)' % (wd, m), not any(x[0].startswith(m) for x in r), r)
r = rows(L['s:minimum number of hours'])
check('"minimum number of hours": FMin first', bool(r) and r[0][0].startswith('FMin'), r[:2])
for k in ('q8a_w', 'q8b_w', 'q4b_w', 'q8b_hint', 'q4b_hint'):     # (q8b's own line scrolls, as Casio's does)
    check('%s: nothing past the screen edge' % k, not too_wide(L[k]), too_wide(L[k])[:2])
# --- old routes kept
check('x in Radian: {172, 783/100} as before', has(L['rad_x'], '{172,(783)' + FR + '(100)}'), strings(L['rad_x'])[-2:])
check('+ on, x with no pi in Degree: no radian line', none_of(L['plus_x_deg'], PI + ' inside'))
check('VANILLA FMin with T: Casio (degrees, x the variable)', has(L['van_t'], '11.8183'), strings(L['van_t'])[-2:])
check('VANILLA FMin: no Working row', none_of(L['van_t'], 'TOOLS: Working'))
check('VANILLA FMin with x: degrees as set (not 172)', none_of(L['van_x'], '{172,'), strings(L['van_x'])[-2:])
print('passed %d of %d' % (passed, total))
