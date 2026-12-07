#!/usr/bin/env python3
"""STW1: statistics sentences (src/x_statnotes.c), the word lines of a statistics answer.

Every list is read as text (SIM_TEXTLOG=1: the Working viewer logs its rows as WORKQ / WORK, and the title
is the first os_text string drawn after them) and compared with notestest_expected.txt, whose lines were
checked by hand against the mark schemes named in each case (PAPER-COVERAGE PG08, PG11, PG13, PG17).
A case with a 'pre' part runs that first in the same SIM_STORE folder (Statistics' last data in
Distribution). Then: with SIM_VANILLA=1 no Tools menu shows any of the five rows, and with the extras on
each one does. Which Test? (AQA 7357's three tests only) also: its popup's rows, the routes its lines name
followed on the form, the pmcc comparison for H1: rho<0 on one row, the tail beside each H1 (1-tailed / 2-tailed),
what the significance level means on every page, with no data and with a blank for the number (Jun19 Q16(c)),
and no non-AQA test (K-S, Wilcoxon, Spearman) behind any of its choices. Sampling
also: the words on the prompts of Systematic, Simple Random and Stratified, and nothing of them with the + off.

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
COM = ' NEXTTAB NEXTTAB TOOLS OK OK'                                         # from List 1 (HOME 4): Results > Comment > Describe
def one_list(vals): return 'RIGHT LEFT ' + lst(vals) + ' UP' * len(vals)          # (RIGHT LEFT: as stattest2's ST3L)
def two_lists(a, b): return 'RIGHT LEFT ' + lst(a) + ' RIGHT ' + lst(b) + ' LEFT' + ' UP' * len(b)
BIN = 'OK DOWN DOWN DOWN %s EXE %s EXE TOOLS 2'                              # Distribution > Binomial
POI = 'DOWN DOWN OK DOWN DOWN DOWN %s EXE TOOLS 2'
NRM = 'DOWN OK OK 2 DOWN DOWN DOWN %s EXE %s EXE %s EXE %s EXE TOOLS 4'       # Normal, Lower Upper mu sigma
GEO = 'DOWN DOWN DOWN OK DOWN DOWN DOWN %s EXE TOOLS 2'
POIS_DATA = ['2', '3', '1', '4', '2', '3', '5', '2', '3', '1', '0', '4']
HT0 = 'HOME 4 NEXTTAB OK DOWN DOWN OK'                                       # from HOME: Statistics > Hypothesis Test
WT = HT0 + ' TOOLS DOWN OK'                                                  # its Tools > Which Test?
WT23 = 'HOME RIGHT RIGHT RIGHT OK NEXTTAB OK DOWN DOWN OK TOOLS DOWN OK'      # the same, Statistics by the arrows
SYS = 'HOME 4 TOOLS UP OK DOWN OK'                                           # from HOME: List Editor > Tools > Sampling > Systematic
SRS = 'HOME 4 TOOLS UP OK OK'                                                # ... > Simple Random
STR = 'HOME 4 3 7 EXE 4 5 EXE 1 8 EXE TOOLS UP OK DOWN DOWN OK'              # ... > Stratified, strata 37, 45, 18 in List 1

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
    # the novice's keys from HOME (critique Jun24 Q15(b)): "show that the variance is 6.93", the numbers put in are the B1
    ('bin-var-jun24q15b', 'os', 'HOME 3 OK DOWN DOWN DOWN 4 8 EXE 0 DOT 1 7 5 EXE TOOLS DOWN OK', 'a3 Jun24 Q15b', None),
    # the novice's keys from HOME (critique Nov21 Q11): "X ~ B(n, p)", mean 225, variance 144, find p. n and p are what is
    # asked, so the form keeps its defaults; the line under 8 is the way back: p = 1 - 144/225 = 0.36, the B1 (0.64 is 1-p,
    # a printed wrong choice)
    ('bin-p-nov21q11', 'os', 'HOME 3 OK TOOLS DOWN OK', 'a3 Nov21 Q11', None),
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
    # the novice's keys from HOME (critique Jun24 Q17(a)): N(50, 4^2), then Conditions; 50 and 54 go under the vertex and the
    # right-hand point of inflection (B1 B1), so the line names the points of inflection with their numbers
    ('nrm-infl-jun24q17a', 'os', 'HOME 3 DOWN OK DOWN DOWN DOWN 5 4 EXE 5 0 EXE 4 EXE TOOLS DOWN DOWN DOWN OK', 'a3 Jun24 Q17a', None),
    ('geo', 'dist', GEO % digits('0.2'), 'geometric', None),
    ('test-1prop', 'stat', HT + ' PGUP PGUP DOWN OK 1 3 DOWN DOWN ' + digits('0.5') + ' EXE 1 5 EXE 2 0 EXE NEXTTAB TOOLS 2', '1-Prop Z', None),
    ('test-t1-jun19q16c', 'stat', HT + ' PGUP PGUP DOWN OK 2 1 PGDOWN DOWN ' + digits('0.1') + ' EXE NEXTTAB TOOLS 2', 'a3 Jun19 Q16c', None),
    ('test-z2', 'stat', HT + ' PGUP PGUP DOWN OK 1 2 NEXTTAB TOOLS 2', '2-Sample Z', None),
    ('int-z1', 'stat', L + ' NEXTTAB PGUP PGUP OK 4 NEXTTAB TOOLS 2', '1-Sample Z Interval', None),
    ('test-linreg', 'stat', HT + ' PGUP PGUP DOWN OK 2 3 NEXTTAB TOOLS 4', 'pmcc test', None),
    # the novice's keys from HOME (critique Jun23 Q14(b)), then Results > TOOLS > Assumptions for Q14(c): another sample
    ('test-z1-jun23q14c', 'os', 'HOME RIGHT RIGHT RIGHT OK NEXTTAB OK DOWN DOWN OK DOWN DOWN OK 2 DOWN DOWN 2 4 5 0 0 EXE 5 2 0 0 EXE '
     '6 4 1 5 2 0 DIV 2 4 EXE 2 4 EXE NEXTTAB TOOLS DOWN OK', 'a3 Jun23 Q14c', None),
    # PG17 Comment
    ('com-outliers', 'stat', one_list(['1', '2', '3', '4', '5', '6', '7', '30']) + CALC1 + ' TOOLS 1 1', 'a3 Nov21 Q13a(ii)', None),
    # the novice's keys from HOME (critique Nov21 Q13(a)(ii)): the LDS extract's CO2; both limits on line 7 and "192 is the
    # only outlier" on line 8 are the R1F. "only" is said per rule when one observation, over all the data, is outside
    ('com-only-nov21q13a', 'os', 'HOME 4 ' + lst(['154', '146', '138', '159', '138', '130', '146', '146', '192', '122', '175', '140', '146'])
     + COM, 'a3 Nov21 Q13a(ii)', None),
    ('com-only-jun19q12a', 'os', 'HOME 4 ' + lst(['162', '169', '172', '156', '146', '161', '159', '164', '157', '160']) + COM,
     'a3 Jun19 Q12a: one, below', None),
    ('com-two-high', 'os', 'HOME 4 ' + lst(['10', '11', '12', '12', '13', '13', '13', '14', '14', '15', '15', '16', '30', '31']) + COM,
     'two outliers: no "only"', None),
    ('com-both-sides', 'os', 'HOME 4 ' + lst(['2', '20', '21', '22', '22', '23', '23', '24', '24', '25', '26', '45']) + COM,
     'one below, one above: no "only"', None),
    ('com-repeat', 'os', 'HOME 4 ' + lst(['1', '2', '3', '4', '5', '6', '7', '8', '9', '10', '30', '30']) + COM,
     '30 twice is two outliers: one line, no "only"', None),
    ('com-none-iqr', 'os', 'HOME 4 ' + lst(['10', '11', '12', '13', '14', '15', '16', '21']) + COM,
     'none by 1.5 IQR, the only one by 2 s', None),
    ('com-freq-twice', 'os', 'HOME 4 ' + lst(['10', '11', '12', '13', '14', '15', '16', '40']) + ' RIGHT ' + lst(['2', '2', '3', '3', '3', '2', '2', '2'])
     + ' NEXTTAB DOWN DOWN DOWN OK DOWN OK 2 EXE' + COM, 'Setup 1Var Freq List2: 40 with frequency 2, no "only"', None),
    # the novice's keys from HOME (critique Jun23 Q15(a)(i)): IQR=Q3-Q1 is the line that lets the question's quartiles be used
    ('com-iqr-jun23q15a', 'os', 'HOME RIGHT RIGHT RIGHT OK ' + lst(['950', '989', '1247', '1415', '1506', '1680', '1833', '2040'])
     + ' NEXTTAB NEXTTAB TOOLS OK OK', 'a3 Jun23 Q15a(i)', None),
    ('com-iqr-negq1', 'stat', one_list(['-5', '-3', '-2', '0', '1', '4', '6', '8']) + CALC1 + ' TOOLS 1 1', 'IQR=Q3-Q1, Q1<0 in brackets', None),
    # the novice's keys from HOME (critique Jun25 Q17(b)): "find the variance" of 2 4 3 1 4 5 2 3; the line gives it (B1: 1.5,
    # or AWRT 1.7), and (c)'s R1 needs it
    ('com-var-jun25q17b', 'os', 'HOME 4 ' + lst(['2', '4', '3', '1', '4', '5', '2', '3']) + ' NEXTTAB NEXTTAB TOOLS OK OK', 'a3 Jun25 Q17b', None),
    ('com-remove0-nov21q13b', 'stat', one_list(['0', '140', '145', '150', '155', '160']) + CALC1 + ' TOOLS 1 2 0 EXE', 'a3 Nov21 Q13b', None),
    ('com-compare-jun22q18d', 'stat', two_lists(['1.55', '1.78', '2', '1.9', '1.6', '1.85'], ['1.82', '1.85', '1.8', '1.88', '1.79', '1.86']) + CALC2 + ' TOOLS 1 1', 'a3 Jun22 Q18d', None),
    ('com-corr-sqp10e', 'stat', L + CALC2 + ' TOOLS 1 2', 'a3 SQP Q10e', None),
    ('com-reg', 'stat', L + REG + ' TOOLS 3', 'regression', None),
    # PG11 Sampling
    ('smp-srs-nov20q15b', 'stat', L + ' TOOLS 8 1 4 7 3 5 EXE 2 5 EXE', 'a3 Nov20 Q15b', None),
    ('smp-sys-nov21q12', 'stat', L + ' TOOLS 8 2 8 0 0 0 EXE 1 0 0 EXE', 'a3 Nov21 Q12', None),
    # the novice's keys from HOME (critique Jun22 Q15(b)): "every 100th adult" -> the method's name (B1) and an advantage (E1)
    ('smp-sys-jun22q15b', 'os', SYS + ' 1 0 0 0 EXE 1 0 EXE', 'a3 Jun22 Q15b', None),
    ('smp-strat', 'stat', one_list(['120', '80', '50']) + ' TOOLS 8 3 2 5 EXE', 'stratum sizes', None),
    ('smp-strat-round', 'os', STR + ' 1 5 EXE', 'from HOME: n is the whole sample, largest remainders', None),
    ('smp-other', 'stat', L + ' TOOLS 8 4', 'definitions', None),
    ('smp-design', 'stat', L + ' TOOLS 8 5', 'y422 jun19 Q8b, y432 SAM Q2(iii), y432 Jun23 Q2c', None),
    # PG13 Which Test? (AQA 7357 O1-O3 only), from HOME as the novice opens it on the test questions (critiques Jun23
    # Q14(b)/Q17: HOME RIGHT RIGHT RIGHT OK; Jun22 Q17/Q19: HOME 4), picked by OK, digit key or UP; the test and where it is
    ('wt-prop-jun23q17', 'os', WT23 + ' OK', 'a3 Jun23 Q17', None),
    ('wt-prop-jun22q19', 'os', WT + ' 1', 'a3 Jun22 Q19', None),
    ('wt-mean-jun23q14b', 'os', WT23 + ' DOWN OK', 'a3 Jun23 Q14b', None),
    ('wt-mean-jun22q17', 'os', WT + ' 2', 'a3 Jun22 Q17', None),
    ('wt-pmcc', 'os', WT + ' 3', 'AQA 7357 O1: r and a critical value or p given', None),
    ('wt-pmcc-up', 'os', WT + ' UP OK', 'UP to the last row', None),
    # the novice's keys from HOME (critique Jun24 Q16): H1 from the question's words (B1), the conclusion (R1)
    ('wt-pmcc-jun24q16', 'os', WT + ' DOWN DOWN OK', 'a3 Jun24 Q16', None),
    ('wt-prop-on-1prop', 'os', HT0 + ' DOWN OK 1 3 TOOLS DOWN OK 1', 'form on 1-Prop Z Test: AQA tests a proportion with the binomial', None),
    ('wt-mean-on-t', 'os', HT0 + ' DOWN OK 2 1 TOOLS DOWN OK 2', 'form on 1-Sample t Test: AQA gives sigma, so Z', None),
    ('wt-prop-on-binomial', 'os', HT0 + ' TOOLS 3 TOOLS DOWN OK 1', 'from the Binomial Test form', None),
    # the novice's keys from HOME (Jun19 Q16(c): "with reference to the 10% significance level", no numbers): the search
    # row's "level: Which Test?", the question's "mean"; the default form has no data. "Significance level:" and its
    # line with 10 in the blanks are the E1 E1 ("a 10% chance of rejecting null hypothesis in error")
    ('wt-level-jun19q16c', 'os', WT + ' DOWN OK', 'a3 Jun19 Q16c', None),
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

# Which Test?'s popup is AQA's three tests, each route its lines name is real, and no screen behind it names a
# non-AQA test (it used to choose between t / Wilcoxon by a K-S p-value and pmcc / Spearman by a scatter diagram)
WT_ROWS = ['Tools > Which Test?', 'Proportion or probability', 'Mean (Normal)', 'Correlation (pmcc)']
NON_AQA = ('K-S', 'Wilcoxon', 'Spearman', 'Probability Plot', 'Scatter', 'elliptical', 'bivariate')
WT_CHECKS = [
    # name, keys from HOME, the strings the last screen must draw (WT_ROWS: exactly those, from the popup's title on)
    ('wt-rows', WT, WT_ROWS),
    # the routes, followed: the test's name on the form's 2nd row (y 48), Data's value (x 180)
    ('wt-route-binomial', WT + ' 1 BACK TOOLS 3', ['0 48 Binomial Test']),            # "On this form: Tools > Binomial Test"
    ('wt-route-z', HT0 + ' DOWN OK 2 1 TOOLS DOWN OK 2 BACK PGUP DOWN OK 1 1 DOWN OK 2',  # "2nd row > Z Test > 1-Sample Z Test",
     ['0 48 1-Sample Z Test', '180 72 Variable']),                                    #  "Data: Variable"
    # Jun24 Q16 (H1: rho<0): the comparison with the critical value's sign, the A1's form (-0.45 < -0.2787), drawn whole
    # on one row of the list (a str: inside one string the last screen draws, wherever the rows fall; the log's \x escapes)
    ('wt-pmcc-rule-neg', WT + ' DOWN DOWN OK', r'r < -(critical value) for H\xe5\xd1: \xe6P<0,'),
    # Jun19 Q15 (the table's 5% is under "1-tailed" 0.549 and under "2-tailed" 0.632; the B1 is 0.549): the tail beside
    # each H1, each part drawn whole (a tuple: every part inside some string of the last screen, not cut at its "-");
    # DOWN: one line on, as the novice reads on to rows 4-5
    # crif1: on our screen row 2 wraps once more ("=0" on its own line): two lines on
    ('wt-pmcc-tails-jun19q15', WT + ' DOWN DOWN OK DOWN DOWN', ('negative (1-tailed),', 'positive (1-tailed),', 'correlation (2-tailed)')),
    # Jun19 Q16(c), the novice's keys from HOME: the level's line is on the first screen of the page (no scrolling), each
    # part drawn whole (it wraps after "when it is")
    ('wt-level-jun19q16c-drawn', WT + ' DOWN OK',
     ('Significance level:', r'__%: a __% chance of rejecting H\xe5\xd0 when it is', 'true (in error)')),
    # a blank, not the form's Level: after a run at Level 0.1 (Jun19 Q16(b)'s numbers), back on the Setup tab, the page
    # still says __% (Level is kept between runs, so an earlier question's 5% would be on screen under (c)'s 10%)
    ('wt-level-blank-after-run', HT0 + ' DOWN DOWN OK 2 DOWN OK 1 DOWN 7 8 DOT 9 EXE 2 5 EXE 8 0 DOT 4 EXE 9 1 8 EXE 0 DOT 1 EXE'
     ' NEXTTAB PREVTAB TOOLS DOWN OK 2', (r'__%: a __% chance of rejecting H\xe5\xd0 when it is',)),
]

# Sampling's prompts say which number is which (critique Jun22 Q15(b): Systematic's "N:" and "n:" were guessed), the
# same words on every screen, as the input panel's label at x 48, y 86; with the + off the same keys reach no Sampling screen
SMP_CHECKS = [
    # name, keys from HOME, + off, strings ('x y text') the last screen must draw, words no screen may draw
    ('smp-sys-prompt-list', SYS, False, ['48 86 N (how many on the list):'], []),
    ('smp-sys-prompt-sample', SYS + ' 1 0 0 0 EXE', False, ['48 86 n (sample size):'], []),
    ('smp-sys-plus-off', SYS + ' 1 0 0 0 EXE 1 0 EXE', True, ['53 28 List 1'], ['Sampling', 'Systematic', 'on the list', 'sample size']),
    ('smp-srs-prompt-list', SRS, False, ['48 86 N (how many on the list):'], []),
    ('smp-srs-prompt-sample', SRS + ' 4 7 3 5 EXE', False, ['48 86 n (sample size):'], []),
    ('smp-srs-plus-off', SRS + ' 4 7 3 5 EXE 2 5 EXE', True, ['53 28 List 1'], ['Sampling', 'Simple Random', 'on the list', 'sample size']),
    ('smp-strat-prompt-sample', STR, False, ['48 86 n (sample size):'], []),
    ('smp-strat-plus-off', STR + ' 1 5 EXE', True, ['53 28 List 1'], ['Sampling', 'Stratified', 'Strata', 'sample size']),
]

def run(app, keys, store, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_STORE=store)
    env.pop('SIM_VANILLA', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=60)
    return r.stderr.decode('latin-1')

def last_screen(log, at=False):
    """the strings drawn after the last key (at: with their x y, 'x y string')"""
    last = log[log.rfind('\nKEY ') + 1:] if '\nKEY ' in log else log
    return [l.split(' ', 1 if at else 3)[-1] for l in last.splitlines() if re.match(r'^TEXT -?\d+ -?\d+ ', l)]

def unwrapped(seen):
    """imp1: last_screen(log, True)'s rows with a row's pieces joined and a row drawn at x 20 (the indent a long line
    wraps to) joined back onto the row above: a line's words whatever font measures the wrap (Criftal's stand-in font
    fits on one row what the real OS 02.20 font wraps)"""
    out, prev = [], None
    for s in seen:
        x, y, t = s.split(' ', 2)
        if y == prev or (x == '20' and out): out[-1] += t
        else: out.append(t)
        prev = y
    return out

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
    # Which Test?: its rows, its routes, and nothing non-AQA after its Tools key on any choice
    checks = 0
    wt = [c for c in WT_CHECKS if not words or any(w in c[0] for w in words)]
    nonaqa = ['', ' 1', ' 2', ' 3'] if not words or any(w in 'wt-non-aqa' for w in words) else []
    for name, keys, want in wt:
        with tempfile.TemporaryDirectory() as store:
            seen = last_screen(run('os', keys, store), want is not WT_ROWS)
        if want is WT_ROWS: good = want[0] in seen and seen[seen.index(want[0]):] == want
        elif isinstance(want, str): good = any(want in s for s in seen)
        elif isinstance(want, tuple): good = all(any(w in s for s in seen + unwrapped(seen)) for w in want)   # imp1: wraps
        else: good = all(w in seen for w in want)
        if verbose: print(name, seen)
        if good: checks += 1
        else: print('FAIL', name, 'wanted', want, 'got', seen)
    smp = [c for c in SMP_CHECKS if not words or any(w in c[0] for w in words)]
    for name, keys, vanilla, want, never in smp:
        with tempfile.TemporaryDirectory() as store:
            log = run('os', keys, store, vanilla)
        seen = last_screen(log, True)
        drawn = [l.split(' ', 3)[3] for l in log.splitlines() if re.match(r'^TEXT -?\d+ -?\d+ ', l)]
        bad = [w for w in never if any(w in d for d in drawn)]
        if verbose: print(name, seen)
        if all(w in seen for w in want) and not bad: checks += 1
        else: print('FAIL', name, 'wanted', want, 'not', bad, 'got', seen)
    for pick in nonaqa:
        with tempfile.TemporaryDirectory() as store:
            log = run('os', WT + pick, store)
        after = log[log.find('KEY TOOLS'):]
        bad = [w for w in NON_AQA if w in after]
        if not bad: checks += 1
        else: print('FAIL wt-non-aqa', repr(pick), 'shows', bad)
    total = len(got) + 2 * len(menus) + len(wt) + len(smp) + len(nonaqa)
    print('notestest passed %d of %d' % (ok + rows + checks, total))
    return 0 if ok + rows + checks == total or update else 1

if __name__ == '__main__':
    sys.exit(main())
