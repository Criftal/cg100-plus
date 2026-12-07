#!/usr/bin/env python3
"""tailtest (issue 7): Distribution > Binomial's Tail list goes on with "(X<) fewer than" and "(X>) more than"
(extras only), worked out with the whole-number step and shown as the method line P(X>12)=P(X>=13)=...
AQA 7357/3 Jun23 Q12(d): B(32, 0.4), "more than 12 of the drivers pass" (M1 P(X>=13), A1 0.538). The novice's
keys from HOME, the text drawn after the last key (SIM_TEXTLOG). Expected probabilities from math.comb with
exact fractions here, not from the code, as the result row shows them (10 significant digits). The graph
below the P(...) row is compared with Casio's own tail for the same whole numbers (X>12 against X>=13).
With SIM_VANILLA=1 Casio's four rows only.
    python3 tests/tailtest.py [-v]"""
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction as F
from math import comb
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv

N, P = 32, F(2, 5)
PM = [comb(N, k) * P**k * (1 - P)**(N - k) for k in range(N + 1)]
def le(k): return sum(PM[:k + 1]) if k >= 0 else F(0)       # P(X<=k)
def ge(k): return 1 - le(k - 1)                            # P(X>=k)
def r10(v): return '%.10g' % float(v)
def row(*parts): return 'ROW ' + '|'.join(parts)              # the result row as drawn, field by field

LE, GE = '\x10', '\x12'                                    # Casio's <= and >=
DIST = 'HOME RIGHT RIGHT OK'                               # Distribution (the third icon)
TAIL = DIST + ' OK OK'                                     # Binomial, OK on the Tail row: the list
def form(pick, x):                                         # pick a Tail row, x, Numtrial 32, p 0.4, Execute
    return '%s %s DOWN DOWN %s EXE 3 2 EXE 0 DOT 4 EXE NEXTTAB' % (TAIL, pick, ' '.join(str(x)))
Q12D = form(6, 12)                                         # "(X>) more than", 12
OLD = form(3, 12)                                          # the novice's keys before: (X>=) 12
FEWER = form(5, 10)                                        # "fewer than 10"

def run(keys, vanilla=False, store=None):
    """the strings drawn after the last key (TEXT), with the result row's (y 25) joined by | as one more
    ('ROW P(X>|12|)=|...'), and the last frame (rows of RGB bytes)"""
    env = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_FULL', 'SIM_PANEL'): env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if store: env['SIM_STORE'] = store
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    err = re.sub(r'\\x([0-9a-f]{2})', lambda m: chr(int(m.group(1), 16)), r.stderr.decode('latin-1')).splitlines()
    last = max([i for i, l in enumerate(err) if l.startswith('KEY ')] + [0])
    tl = [l.split(' ', 3) for l in err[last + 1:] if l.startswith('TEXT ')]
    text = [t[3] for t in tl if len(t) == 4]
    text.append('ROW ' + '|'.join(t[3] for t in tl if len(t) == 4 and t[2] == '25'))
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', r.stdout)
    rows = []
    if m:
        w, h, px = int(m.group(1)), int(m.group(2)), r.stdout[m.end():]
        rows = [px[3 * w * y: 3 * w * (y + 1)] for y in range(h)]
    return text, rows

def has(*want): return lambda t: [w for w in want if w not in t]
def lacks(*never): return lambda t: [n + ' (drawn)' for n in never if n in t]
def both(a, b): return lambda t: a(t) + b(t)

CASIO4 = ['(X' + LE + ')', '(' + LE + 'X' + LE + ')', '(X' + GE + ')', '(X=)']
NEW2 = ['(X<) fewer than', '(X>) more than']
CASES = [
    # the Tail list: Casio's four, then the two in the question's words
    ('list: Casio four and the two new rows', TAIL, has(*(CASIO4 + NEW2))),
    # Q12(d): more than 12 -> P(X>12)=P(X>=13)=0.5381934002 (the M1 and the A1)
    ('Q12d: more than 12, the answer', Q12D, has(r10(ge(13)))),
    ('Q12d: more than 12, the method line', Q12D, has(row('P(X>', '12', ')=', 'P(X%s13)=' % GE, r10(ge(13))))),
    ('Q12d: not the X>=12 value', Q12D, lacks(r10(ge(12)))),
    ('Q12d: the Tail row reads more than', form(6, 12).rsplit(' NEXTTAB', 1)[0], has('Tail', '(X>) more than')),
    ('Q12d: picked with DOWN and OK', '%s DOWN DOWN DOWN DOWN DOWN OK DOWN DOWN 1 2 EXE 3 2 EXE 0 DOT 4 EXE NEXTTAB' % TAIL,
     has('P(X%s13)=' % GE, r10(ge(13)))),
    # fewer than 10 -> P(X<10)=P(X<=9)
    ('fewer than 10: answer and method line', FEWER, has(row('P(X<', '10', ')=', 'P(X%s9)=' % LE, r10(le(9))))),
    ('fewer than 10: not the X<=10 value', FEWER, lacks(r10(le(10)))),
    # from the results: Tools > Tail goes on with the two rows, and picks one
    ('results Tools > Tail: rows 1-5', FEWER + ' TOOLS DOWN OK', has(*(CASIO4 + NEW2[:1]))),
    ('results Tools > Tail: row 6 under them', FEWER + ' TOOLS DOWN OK UP', has('(X=)', *NEW2)),
    ('results Tools > Tail: more than', FEWER + ' TOOLS DOWN OK 6', has(row('P(X>', '10', ')=', 'P(X%s11)=' % GE, r10(ge(11))))),
    # a new x typed on the results: the line follows it
    ('results: x typed again', Q12D + ' 1 5 EXE', has(row('P(X>', '15', ')=', 'P(X%s16)=' % GE, r10(ge(16))))),
    # the inverse (typing on the probability) is not offered for X<, X> (as for X=): nothing changes
    ('results: no inverse for X>', Q12D + ' RIGHT 0 DOT 5 EXE', both(has(r10(ge(13))), lacks('Enter Value', 'Argument ERROR'))),
    # ends of the range
    ('more than 0', form(6, 0), has(row('P(X>', '0', ')=', 'P(X%s1)=' % GE, r10(ge(1))))),
    ('more than 32 is 0', form(6, 32), has(row('P(X>', '32', ')=', 'P(X%s33)=' % GE, r10(ge(33))))),
    ('fewer than 0 is 0', form(5, 0), has(row('P(X<', '0', ')=', 'P(X%s\x871)=' % LE, r10(le(-1))))),
    # Casio's rows: unchanged, no method line; (<=X<=) keeps both ends
    ('Casio X>=: no method line', OLD, has(row('P(X' + GE, '12', ')=', r10(ge(12))))),
    ('Casio range 13..32 is the same as more than 12',
     '%s 2 DOWN DOWN 1 3 EXE 3 2 EXE 3 2 EXE 0 DOT 4 EXE NEXTTAB' % TAIL,
     has(row('P(', '13', LE + 'X' + LE, '32', ')=', r10(le(32) - le(12))))),
    # + off: Casio's four rows, a 6 does nothing, Tools > Tail has four rows
    ('vanilla: Casio four only', TAIL, both(has(*CASIO4), lacks('fewer than', 'more than'))),
    ('vanilla: 6 picks nothing', TAIL + ' 6', both(has(*CASIO4), lacks('more than'))),
    ('vanilla: results Tools > Tail four rows', OLD + ' TOOLS DOWN OK', both(has(*CASIO4), lacks('fewer than', 'more than'))),
]
# the graph and everything under the P(...) row: the same picture as Casio's tail for the same whole numbers
SAME = [
    ('graph: X>12 colours X>=13', Q12D, form(3, 13)),
    ('graph: X<10 colours X<=9', FEWER, form(1, 9)),
]
# kept over a restart (SAVE1); a store saved with a new row opens plain with the + off
KEPT = Q12D + ' IDLE'
TWO = [
    ('kept: more than 12 after a restart', KEPT, DIST, False, has(row('P(X>', '12', ')=', 'P(X%s13)=' % GE, r10(ge(13))))),
    ('vanilla: a store with more than opens plain', KEPT, DIST, True, both(has('Binomial'), lacks('P(X>', 'more than'))),
]

def go(c):
    kind, c = c
    if kind == 'same':
        name, a, b = c
        (ta, fa), (tb, fb) = run(a), run(b)
        top = 46                                     # under the P(...) row
        miss = [] if fa and fa[top:] == fb[top:] else ['the same picture under row %d as %s' % (top, b)]
        return name, miss, ta + tb
    if kind == 'two':
        name, first, second, vanilla, test = c
        d = tempfile.mkdtemp(prefix='tail')
        try:
            run(first, store=d)
            t, _ = run(second, vanilla=vanilla, store=d)
        finally:
            shutil.rmtree(d, ignore_errors=True)
    else:
        name, keys, test = c
        t, _ = run(keys, vanilla=name.startswith('vanilla'))
    return name, test(t) if t else ['nothing drawn'], t

ALL = [('one', c) for c in CASES] + [('same', c) for c in SAME] + [('two', c) for c in TWO]
with ThreadPoolExecutor(8) as ex: res = list(ex.map(go, ALL))
bad = 0
for name, miss, t in res:
    if miss:
        bad += 1
        print('FAIL', name, 'missing', miss)
        if VERB: print('   ', ' | '.join(t)[:900])
    elif VERB: print('ok  ', name)
print('tailtest passed %d of %d' % (len(ALL) - bad, len(ALL)))
sys.exit(1 if bad else 0)
