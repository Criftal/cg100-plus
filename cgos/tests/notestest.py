#!/usr/bin/env python3
"""STW1: statistics sentences (src/x_statnotes.c), the word lines of a statistics answer.

Every list is read as text (SIM_TEXTLOG=1: the Working viewer logs its rows as WORKQ / WORK, and the title
is the first os_text string drawn after them) and compared with notestest_expected.txt, whose lines were
checked by hand against the mark schemes named in each case (PAPER-COVERAGE PG08, PG11, PG13, PG17).
A case with a 'pre' part runs that first in the same SIM_STORE folder (Statistics' last data in
Distribution). Then: with SIM_VANILLA=1 no Tools menu shows any of the five rows, and with the extras on
each one does.

    tests/notestest.py [word ...] [-v]       -v: print every list
    tests/notestest.py --update               write notestest_expected.txt again (check each new line first)
"""
import os, re, subprocess, sys, tempfile
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')

def lst(vals):
    return ' '.join(' '.join('DOT' if c == '.' else 'MINUS' if c == '-' else c for c in v) + ' EXE' for v in vals)
def digits(s):
    return ' '.join('DOT' if c == '.' else c for c in s)
L = lst('12345678') + ' RIGHT ' + lst('24545789') + ' LEFT' + ' UP' * 8      # List 1, List 2 (as stattest2)
HT = L + ' NEXTTAB PGUP PGUP OK 3'                                          # Setup > Hypothesis Test
CALC1 = ' NEXTTAB PGUP PGUP OK 1 NEXTTAB'                                    # 1-Variable results
CALC2 = ' NEXTTAB PGUP PGUP OK 1 DOWN OK 2 NEXTTAB'                          # 2-Variable results
REG = ' NEXTTAB PGUP PGUP OK 1 DOWN OK 3 NEXTTAB'                            # LinearReg(ax+b) results
def one_list(vals): return 'RIGHT LEFT ' + lst(vals) + ' UP' * len(vals)          # (RIGHT LEFT: as stattest2's ST3L)
def two_lists(a, b): return 'RIGHT LEFT ' + lst(a) + ' RIGHT ' + lst(b) + ' LEFT' + ' UP' * len(b)
BIN = 'OK DOWN DOWN DOWN %s EXE %s EXE TOOLS 2'                              # Distribution > Binomial
POI = 'DOWN DOWN OK DOWN DOWN DOWN %s EXE TOOLS 2'
NRM = 'DOWN OK OK 2 DOWN DOWN DOWN %s EXE %s EXE %s EXE %s EXE TOOLS 4'       # Normal, Lower Upper mu sigma
GEO = 'DOWN DOWN DOWN OK DOWN DOWN DOWN %s EXE TOOLS 2'
POIS_DATA = ['2', '3', '1', '4', '2', '3', '5', '2', '3', '1', '0', '4']

# name, app, keys, mark scheme, pre (app, keys) or None
CASES = [
    # PG08 Conditions (Distribution) and Assumptions (tests)
    ('bin-sqp12b', 'dist', BIN % ('7', digits('0.65')), 'a3 SQP Q12b', None),
    ('bin-nov21q17a', 'dist', BIN % ('1 0', digits('0.6')), 'a3 Nov21 Q17a', None),
    ('bin-poisson', 'dist', BIN % ('1 0 0', digits('0.03')), 'n large p small', None),
    ('bin-normal', 'dist', BIN % ('5 0', digits('0.4')), 'np>5 nq>5', None),
    ('bin-data', 'dist', BIN % ('8', digits('0.5')), 'np npq vs data', ('stat', L + CALC1)),
    # the novice's keys from HOME (critique Jun23 Q12(e)(f)): Conditions, then PGDOWN to the Numbers; the SD is the A1
    ('bin-sd-jun23q12f', 'os', 'HOME RIGHT RIGHT OK OK DOWN DOWN DOWN 3 2 EXE 0 DOT 4 EXE TOOLS DOWN OK PGDOWN', 'a3 Jun23 Q12f', None),
    ('poi-y422jun19q2a', 'dist', POI % digits('1.6'), 'y422 jun19 Q2a', None),
    ('poi-y432samq4', 'dist', POI % digits('7.4'), 'y432 SAM Q4(i)', None),
    ('poi-data', 'dist', POI % digits('2.5'), 'mean vs variance', ('stat', one_list(POIS_DATA) + CALC1)),
    ('nrm-jun22q18a', 'dist', NRM % (digits('1.33'), digits('2.22'), digits('1.78'), digits('0.23')), 'a3 Jun22 Q18a', None),
    ('nrm-negative', 'dist', NRM % ('1', '9', '5', '2'), 'impossible negative', None),
    ('nrm-data', 'dist', NRM % ('1', '9', '5', '2'), 'xbar 2s 3s vs min max', ('stat', one_list(['1', '2', '3', '4', '5', '6', '7', '30']) + CALC1)),
    ('nrm-data-neg', 'dist', NRM % ('1', '9', '5', '2'), 'xbar-2s<0, no negative value', ('stat', one_list(['1', '1', '2', '2', '3', '4', '6', '15']) + CALC1)),
    ('nrm-data-fit', 'dist', NRM % ('4 6', '5 4', '5 0', '3'), 'data inside xbar 3s', ('stat', one_list(['47', '44', '49', '50', '50', '51', '53', '56']) + CALC1)),
    # the novice's keys from HOME (critique Jun23 Q14(a)): N(24500, 5200^2), then Conditions; "not equal to" is the B1 (1)
    ('nrm-ne-jun23q14a', 'os', 'HOME RIGHT RIGHT OK DOWN OK DOWN DOWN DOWN DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE TOOLS DOWN DOWN DOWN OK', 'a3 Jun23 Q14a', None),
    ('geo', 'dist', GEO % digits('0.2'), 'geometric', None),
    ('test-1prop', 'stat', HT + ' PGUP PGUP DOWN OK 1 3 DOWN DOWN ' + digits('0.5') + ' EXE 1 5 EXE 2 0 EXE NEXTTAB TOOLS 2', '1-Prop Z', None),
    ('test-t1-jun19q16c', 'stat', HT + ' PGUP PGUP DOWN OK 2 1 PGDOWN DOWN DOWN ' + digits('0.1') + ' EXE NEXTTAB TOOLS 2', 'a3 Jun19 Q16c', None),
    ('test-z2', 'stat', HT + ' PGUP PGUP DOWN OK 1 2 NEXTTAB TOOLS 2', '2-Sample Z', None),
    ('int-z1', 'stat', L + ' NEXTTAB PGUP PGUP OK 4 NEXTTAB TOOLS 2', '1-Sample Z Interval', None),
    ('test-linreg', 'stat', HT + ' PGUP PGUP DOWN OK 2 3 NEXTTAB TOOLS 4', 'pmcc test', None),
    # the novice's keys from HOME (critique Jun23 Q14(b)), then Results > TOOLS > Assumptions for Q14(c): another sample
    ('test-z1-jun23q14c', 'os', 'HOME RIGHT RIGHT RIGHT OK NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE '
     '6 4 1 5 2 0 DIV 2 4 EXE 2 4 EXE NEXTTAB TOOLS DOWN OK', 'a3 Jun23 Q14c', None),
    # PG17 Comment
    ('com-outliers', 'stat', one_list(['1', '2', '3', '4', '5', '6', '7', '30']) + CALC1 + ' TOOLS 1 1', 'a3 Nov21 Q13a(ii)', None),
    # the novice's keys from HOME (critique Jun23 Q15(a)(i)): IQR=Q3-Q1 is the line that lets the question's quartiles be used
    ('com-iqr-jun23q15a', 'os', 'HOME RIGHT RIGHT RIGHT OK ' + lst(['950', '989', '1247', '1415', '1506', '1680', '1833', '2040'])
     + ' NEXTTAB NEXTTAB TOOLS OK OK', 'a3 Jun23 Q15a(i)', None),
    ('com-iqr-negq1', 'stat', one_list(['-5', '-3', '-2', '0', '1', '4', '6', '8']) + CALC1 + ' TOOLS 1 1', 'IQR=Q3-Q1, Q1<0 in brackets', None),
    ('com-remove0-nov21q13b', 'stat', one_list(['0', '140', '145', '150', '155', '160']) + CALC1 + ' TOOLS 1 2 0 EXE', 'a3 Nov21 Q13b', None),
    ('com-compare-jun22q18d', 'stat', two_lists(['1.55', '1.78', '2', '1.9', '1.6', '1.85'], ['1.82', '1.85', '1.8', '1.88', '1.79', '1.86']) + CALC2 + ' TOOLS 1 1', 'a3 Jun22 Q18d', None),
    ('com-corr-sqp10e', 'stat', L + CALC2 + ' TOOLS 1 2', 'a3 SQP Q10e', None),
    ('com-reg', 'stat', L + REG + ' TOOLS 3', 'regression', None),
    # PG11 Sampling
    ('smp-srs-nov20q15b', 'stat', L + ' TOOLS 8 1 4 7 3 5 EXE 2 5 EXE', 'a3 Nov20 Q15b', None),
    ('smp-sys-nov21q12', 'stat', L + ' TOOLS 8 2 8 0 0 0 EXE 1 0 0 EXE', 'a3 Nov21 Q12', None),
    ('smp-strat', 'stat', one_list(['120', '80', '50']) + ' TOOLS 8 3 2 5 EXE', 'stratum sizes', None),
    ('smp-other', 'stat', L + ' TOOLS 8 4', 'definitions', None),
    ('smp-design', 'stat', L + ' TOOLS 8 5', 'y422 jun19 Q8b, y432 SAM Q2(iii), y432 Jun23 Q2c', None),
    # PG13 Which Test?
    ('wt-y422jun19q8a', 'stat', HT + ' TOOLS 2 1 2 ' + digits('0.01') + ' EXE', 'y422 jun19 Q8a', None),
    ('wt-y422jun24q7b', 'stat', HT + ' TOOLS 2 1 1 ' + digits('0.89') + ' EXE', 'y422 jun24 Q7b', None),
    ('wt-y422samq7', 'stat', HT + ' TOOLS 2 1 1 ' + digits('0.2') + ' EXE', 'y422 sam Q7(i)', None),
    ('wt-mixed', 'stat', HT + ' TOOLS 2 1 1 ' + digits('0.01') + ' EXE', 'plot and K-S disagree', None),
    ('wt-noks', 'stat', HT + ' TOOLS 2 1 2 BACK', 'no K-S p', None),
    ('wt-y432nov20q5a', 'stat', HT + ' TOOLS 2 2 3', 'y432 Nov20 Q5a', None),
    ('wt-y422samq6', 'stat', HT + ' TOOLS 2 2 2', 'y422 sam Q6(i)', None),
    ('wt-y432jun25q6a', 'stat', HT + ' TOOLS 2 2 5', 'y432 Jun25 Q6a', None),
    ('wt-elliptical', 'stat', HT + ' TOOLS 2 2 1', 'pmcc valid', None),
]

# the Tools menus with a new row: app, keys, the row
MENUS = [
    ('dist', 'OK TOOLS', 'Conditions'),
    ('dist', 'DOWN OK NEXTTAB TOOLS', 'Conditions'),
    ('stat', L + ' TOOLS UP', 'Sampling'),
    ('stat', L + CALC1 + ' TOOLS', 'Comment'),
    ('stat', L + REG + ' TOOLS', 'Comment'),
    ('stat', HT + ' TOOLS', 'Which Test?'),
    ('stat', HT + ' NEXTTAB TOOLS', 'Assumptions'),
]

def run(app, keys, store, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_STORE=store)
    env.pop('SIM_VANILLA', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=60)
    return r.stderr.decode('latin-1')

def text_of(log):
    """the last list the viewer showed: its title, then its rows"""
    lines = log.splitlines()
    at = max((i for i, l in enumerate(lines) if l.startswith('WORKQ ')), default=-1)
    if at < 0: return ['(no list)']
    out = []
    for l in lines[at + 1:]:
        m = re.match(r'^TEXT -?\d+ -?\d+ (.+)$', l)
        if m: out.append('title: ' + m.group(1)); break
    out.append('top: ' + lines[at][6:])
    k = at + 1
    while k < len(lines) and not lines[k].startswith('WORK '): k += 1
    while k < len(lines) and lines[k].startswith('WORK '):
        out.append(lines[k][5:])
        k += 1
    return out

def main():
    args = sys.argv[1:]
    verbose, update = '-v' in args, '--update' in args
    words = [a for a in args if not a.startswith('-')]
    got = {}
    for name, app, keys, ref, pre in CASES:
        if words and not any(w in name for w in words): continue
        with tempfile.TemporaryDirectory() as store:
            if pre: run(pre[0], pre[1] + ' IDLE', store)          # IDLE: the pause that saves
            got[name] = ['## %s (%s)' % (name, ref)] + text_of(run(app, keys, store))
    exp_file = 'notestest_expected.txt'
    exp = {}
    if os.path.exists(exp_file):
        cur = None
        for l in open(exp_file, encoding='latin-1').read().splitlines():
            if l.startswith('## '):
                cur = l.split()[1]
                exp[cur] = []
            if cur and l: exp[cur].append(l)
    ok = 0
    for name, lines in got.items():
        if verbose: print('\n'.join(lines) + '\n')
        if exp.get(name) == lines: ok += 1
        elif not update:
            print('FAIL', name)
            e = exp.get(name, [])
            for i in range(max(len(e), len(lines))):
                a = e[i] if i < len(e) else '(none)'
                b = lines[i] if i < len(lines) else '(none)'
                if a != b: print('   expected:', a); print('   got:     ', b)
    if update:
        exp.update(got)
        with open(exp_file, 'w', encoding='latin-1') as f:
            for name, _a, _k, _r, _p in CASES:
                if name in exp: f.write('\n'.join(exp[name]) + '\n\n')
        print('wrote', exp_file)
    # the rows exist with the extras on, and not at all with SIM_VANILLA=1
    rows = 0
    menus = [m for m in MENUS if not words]
    for app, keys, row in menus:
        for vanilla in (False, True):
            with tempfile.TemporaryDirectory() as store:
                log = run(app, keys, store, vanilla)
            last = log[log.rfind('\nKEY ') + 1:] if '\nKEY ' in log else log
            seen = any(re.match(r'^TEXT -?\d+ -?\d+ (.*)$', l) and l.split(' ', 3)[3] == row for l in last.splitlines())
            if seen != vanilla: rows += 1
            else: print('FAIL menu', app, row, 'vanilla' if vanilla else 'extras', 'shown' if seen else 'missing')
    total = len(got) + 2 * len(menus)
    print('notestest passed %d of %d' % (ok + rows, total))
    return 0 if ok + rows == total or update else 1

if __name__ == '__main__':
    sys.exit(main())
