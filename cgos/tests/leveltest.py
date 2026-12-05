#!/usr/bin/env python3
"""leveltest (issue 3): CG100+'s significance Level on Statistics' test forms is on screen, and the
conclusion says which level it used. AQA 7357/3 Jun23: Q17 (binomial test, Level 0.025) and then
Q14(b) (1-Sample Z Test, 5%, "has changed") in one sitting, from HOME, with a SIM_STORE; the text drawn
(SIM_TEXTLOG) after the novice's keys. Expected numbers from math.erf here, shown as Casio shows a result
(9 significant digits, cut to 10 characters). Extras on; the vanilla cases set SIM_VANILLA=1.
    python3 tests/leveltest.py [-v]"""
import math, os, shutil, subprocess, sys, tempfile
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
    ('Q14b Level 0.05 typed after n', AFTER + ' 0 DOT 0 5 EXE NEXTTAB', False,
     has(ZS, PS, 'p=%s<0.05' % PS, 'Reject H0', 'Evidence for H1')),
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

def go(c):
    name, keys, vanilla, test = c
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
