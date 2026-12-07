#!/usr/bin/env python3
"""G3: the search from HOME, where every question starts (AQA 7357/3 Jun23: the route to Q10, Q11, Q14(b)-Q17).
    tests/homesearchtest.py [-v]                  COST_SIM=path: another build
CATALOG on HOME (SHIFT CATALOG too: SHIFT does nothing on HOME) opens Calculate's search over HOME (+ on only).
Keys from HOME as the zero-knowledge student types them (SIM_APP=os; letters with no ALPHA, ten kept); what is
drawn is read from SIM_TEXTLOG / SIM_MATHLOG, and screens reached two ways are compared frame for frame:
1. the search opens from HOME, and a word lists the same rows from HOME as from Calculate's SHIFT CATALOG;
2. each kind of pick: a command typed in Calculate's line and Calculate open (Q17's binomtest, answer worked out
   here with math.comb), a form (BACK or HOME: HOME again), a form's answer put in Calculate's line, a row that
   says where a screen is (its lines over HOME, then that app's badge key opens it), a hint's keys;
3. BACK / AC / CATALOG in the search: HOME as it was; HOME's other keys as they were;
4. + off (SIM_VANILLA=1): CATALOG and SHIFT CATALOG do nothing on HOME, letters are badge keys again.
Prints 'passed N of M'."""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from math import comb
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
X, SQ, CU, GE, DIV = '\x90', '\xe5\xc2', '\xe5\xc3', '\x12', '\xb9'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
WORD = lambda w: ' '.join(LETTER[c] for c in w[:10])
HOME_S = lambda w, pre='': ('HOME %s CATALOG %s' % (pre, WORD(w))).replace('  ', ' ')      # from HOME
CALC_S = lambda w: 'HOME OK SHIFT CATALOG ' + WORD(w)                                    # from Calculate

def run(keys, vanilla=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_APP', 'SIM_STORE'): e.pop(k, None)
    e.update(SIM_APP='os', SIM_TEXTLOG='1', SIM_MATHLOG='1')
    if vanilla: e['SIM_VANILLA'] = '1'
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=e)
    log = p.stderr.decode('latin-1')
    last = log[log.rfind('KEY '):] if 'KEY ' in log else log
    out = []                                # (kind, x, y, text) drawn after the last key
    for l in last.split('\n'):
        m = re.match(r'(TEXT|MATH) (-?\d+) (-?\d+) (.*)$', l)
        if m:
            t = re.sub(r'\\x([0-9a-f]{2})', lambda g: chr(int(g.group(1), 16)), m.group(4))
            out.append((m.group(1), int(m.group(2)), int(m.group(3)), t))
    return hashlib.md5(p.stdout).hexdigest(), out

rows = lambda d: [t for k, x, y, t in sorted(d, key=lambda r: r[2]) if k == 'TEXT' and x == 44 and y >= 72]
popup = lambda d: [t for k, x, y, t in sorted(d, key=lambda r: r[2])               # its title, rows, No Match
                   if k == 'TEXT' and ((y == 45 and t.startswith('Search:')) or (x in (44, 67) and y >= 72))]
said = lambda d: [t for k, x, y, t in d]
maths = lambda d: [t for k, x, y, t in d if k == 'MATH']
SEARCH_TITLE = 'Search: type a name or a word'

# the exam words of Paper 3 (and two of Paper 1): from HOME the same rows as from Calculate
WORDS = ['NORMAL', 'SIGNIFICANCE', 'HYPOTHESIS', 'BINOMIAL', 'MEAN', 'PROBABILITY', 'DISTRIBUTION', 'QUARTILE',
         'CORRELATION', 'SAMPLING', 'DEVIATION', 'TEST', 'TANGENT', 'ARITHMETIC']
# picks found by their row's words (so a row added above them elsewhere does not break the route)
BINOMTEST, ARITH, BINEXP = 'binomtest()  Binomial Test', 'Arithmetic Series  Formula Solver', 'Binomial  Expansions'
TANGENT, COT = 'Tangent to y=f(x)', 'cot()  1%stan x' % DIV     # crif1: our rows' names (NOV2FIX3, NOV0FIX1)
Q17 = '2 1 COMMA 2 5 COMMA 0 DOT 7 COMMA 0 DOT 0 2 5 COMMA 3 EXE'        # x=21, n=25, p=0.7, 2.5%, H1: p>0.7

with ThreadPoolExecutor(16) as ex:
    lists = list(ex.map(lambda w: (popup(run(HOME_S(w))[1]), popup(run(CALC_S(w))[1]), popup(run(HOME_S(w, 'SHIFT'))[1])), WORDS))
    find = {}                                                             # (word, row) -> DOWN presses
    for w, row in (('SIGNIFICANCE', BINOMTEST), ('ARITHMETIC', ARITH), ('BINOMIAL', BINEXP), ('TANGENT', TANGENT), ('COT', COT)):
        r = rows(run(HOME_S(w))[1])
        find[w] = 'DOWN ' * r.index(row) if row in r else None
    down = lambda w: 'BACK ' if find[w] is None else find[w]                              # (not listed: no pick)
    pick = lambda w, pre='': HOME_S(w, pre) + ' ' + down(w) + 'EXE'
    cpick = lambda w: CALC_S(w) + ' ' + down(w) + 'EXE'
    JOBS = {
        'open': 'HOME CATALOG', 'open shift': 'HOME SHIFT CATALOG', 'open moved': 'HOME RIGHT RIGHT DOWN CATALOG',
        'home': 'HOME', 'home right': 'HOME RIGHT', 'home 1 home': 'HOME 1 HOME', 'home pgdown': 'HOME PGDOWN',
        'q17 typed': pick('SIGNIFICANCE'), 'q17 typed calc': cpick('SIGNIFICANCE'),
        'q17': pick('SIGNIFICANCE') + ' ' + Q17, 'q17 calc': cpick('SIGNIFICANCE') + ' ' + Q17,
        'q17 shift': pick('SIGNIFICANCE', 'SHIFT') + ' ' + Q17,
        'q17 then home': pick('SIGNIFICANCE', 'RIGHT RIGHT') + ' HOME',
        'typed after text': 'HOME 1 1 2 PLUS HOME ' + pick('SIGNIFICANCE')[5:],
        'typed after text calc': 'HOME 1 1 2 PLUS SHIFT CATALOG ' + WORD('SIGNIFICANCE') + ' ' + down('SIGNIFICANCE') + 'EXE',
        'typed from matrix tab': 'HOME 1 NEXTTAB NEXTTAB HOME ' + pick('SIGNIFICANCE')[5:],
        'form': pick('ARITHMETIC', 'RIGHT'), 'form back': pick('ARITHMETIC', 'RIGHT') + ' BACK',
        'form home': pick('ARITHMETIC', 'RIGHT') + ' 3 EXE HOME', 'form back then 3': pick('ARITHMETIC', 'RIGHT') + ' BACK 3',
        'paste': pick('BINOMIAL') + ' LPAR 2 PLUS 3 XTT RPAR POW 5 EXE NEXTTAB OK',      # crif1: our form takes the bracket
        'paste calc': cpick('BINOMIAL') + ' LPAR 2 PLUS 3 XTT RPAR POW 5 EXE NEXTTAB OK',
        'paste form back': pick('BINOMIAL', 'PGDOWN') + ' BACK',
        'say': pick('TANGENT', 'PGDOWN'), 'say ok': pick('TANGENT', 'PGDOWN') + ' OK', 'say ok 5': pick('TANGENT') + ' OK 5',
        'home 5': 'HOME 5',
        'hint keys': pick('COT'), 'hint keys calc': cpick('COT'),
        'back': 'HOME RIGHT CATALOG ' + WORD('NORMAL') + ' BACK', 'ac': 'HOME RIGHT CATALOG AC',
        'catalog again': 'HOME RIGHT CATALOG CATALOG', 'no match back': 'HOME PGDOWN CATALOG ' + WORD('QQQ') + ' EXE BACK',
        'back then 3': 'HOME CATALOG BACK 3', 'home 3': 'HOME 3',
        'tools': 'HOME CATALOG BACK TOOLS',
    }
    names = list(JOBS)
    got = dict(zip(names, ex.map(lambda n: run(JOBS[n]), names)))
    VAN = {'v home': 'HOME', 'v catalog': 'HOME CATALOG', 'v shift catalog': 'HOME SHIFT CATALOG',
           'v home right': 'HOME RIGHT', 'v catalog moved': 'HOME RIGHT CATALOG', 'v shift catalog n': 'HOME SHIFT CATALOG 8',
           'v 8': 'HOME 8', 'v tools': 'HOME CATALOG TOOLS'}
    vn = list(VAN)
    van = dict(zip(vn, ex.map(lambda n: run(VAN[n], True), vn)))

F = lambda n: got[n][0]
D = lambda n: got[n][1]
# 1. it opens from HOME, over HOME
for n in ('open', 'open shift', 'open moved'):
    check('HOME %s: the search' % JOBS[n][5:], SEARCH_TITLE in said(D(n)), '-> %r' % said(D(n))[:3])
check('CATALOG and SHIFT CATALOG on HOME: the same screen', F('open') == F('open shift'))
for w, (h, c, s) in zip(WORDS, lists):
    check('search %s: the same rows from HOME as from Calculate' % w[:10], h and h == c and h == s, '-> %r / %r' % (h, c))
# 2. a command: typed in Calculate's line as Calculate types it, and Calculate opens
check('SIGNIFICANCE lists binomtest() (Q17)', find['SIGNIFICANCE'] is not None)
check('binomtest() picked on HOME: Calculate with it typed, its hint bar',
      any(t.startswith('binomtest(') for t in said(D('q17 typed'))) and F('q17 typed') == F('q17 typed calc'), '-> %r' % said(D('q17 typed')))
# Q17: X~B(25, 0.7), x = 21, H1: p > 0.7 at 2.5%: p = P(X>=21); critical region X>=c, c the least with P(X>=c) <= 0.025
tail = lambda c: sum(comb(25, k) * 0.7 ** k * 0.3 ** (25 - k) for k in range(c, 26))
cr = min(c for c in range(26) if tail(c) <= 0.025)
m = re.search(r'p=([0-9.]+), CR: X' + GE + r'(\d+)', ' '.join(maths(D('q17'))))
check('Q17 from HOME: p = P(X>=21) = %.6f and CR: X>=%d (math.comb)' % (tail(21), cr),
      m and abs(float(m.group(1)) - tail(21)) < 1e-6 and int(m.group(2)) == cr and cr == 23, '-> %r' % maths(D('q17')))
check('Q17 from HOME: the same screen as from Calculate', F('q17') == F('q17 calc'))
check('Q17 from HOME with SHIFT CATALOG: the same screen', F('q17 shift') == F('q17'))
check('HOME after the pick: Calculate lit, as after HOME 1', F('q17 then home') == F('home 1 home'))
check('Calculate had 12+: the pick goes at its cursor, as SHIFT CATALOG there', F('typed after text') == F('typed after text calc')
      and any('12+binomtest(' in t for t in maths(D('typed after text'))), '-> %r' % maths(D('typed after text')))
check('Calculate left on its Matrix tab: opens on the line with the pick (the screen of a first pick)',
      F('typed from matrix tab') == F('q17 typed'), '-> %r' % said(D('typed from matrix tab'))[:8])
# a form: opens; BACK or HOME: HOME again
check('ARITHMETIC: the Arithmetic Series form opens from HOME', find['ARITHMETIC'] is not None and 'Arithmetic Series' in said(D('form')),
      '-> %r' % said(D('form'))[:3])
check('the form, BACK: HOME as it was', F('form back') == F('home right'))
check('the form, HOME: HOME as it was', F('form home') == F('home right'))
check('the form, BACK, then 3: Distribution (badge keys work)', F('form back then 3') == F('home 3'))
# a form's answer: OK puts it in Calculate's line, Calculate opens; (2+3x)^5's first terms by comb
want = '+'.join('%d%s' % (comb(5, k) * 2 ** (5 - k) * 3 ** k, ['', X, X + SQ, X + CU][k]) for k in range(4))
check('BINOMIAL (2+3x)^5, OK: %s in Calculate\'s line' % want.encode('unicode_escape').decode(),
      want in maths(D('paste')) and F('paste') == F('paste calc'), '-> %r' % maths(D('paste')))
check('the expansion form, BACK: HOME as it was', F('paste form back') == F('home pgdown'))
# a row that says where: its lines over HOME, then the app it names is a badge key away
check('TANGENT lists Tangent to y=f(x); EXE: where it is', find['TANGENT'] is not None and
      all(l in said(D('say')) for l in (TANGENT, 'Graph&Table, Graph tab: TOOLS >', 'Sketch > Tangent Line')), '-> %r' % said(D('say')))
check('the message, OK: HOME as it was', F('say ok') == F('home pgdown'))
check('the message, OK, then 5: Graph&Table', F('say ok 5') == F('home 5'))
# a hint's keys: typed in Calculate's line
check('COT: cot( typed in Calculate, as from Calculate', any(t.startswith('cot(') for t in maths(D('hint keys')))
      and F('hint keys') == F('hint keys calc'), '-> %r' % maths(D('hint keys')))
# 3. left without a pick: HOME as it was
check('BACK in the search: HOME as it was', F('back') == F('home right'))
check('AC in the search: HOME as it was', F('ac') == F('home right'))
check('CATALOG in the search: HOME as it was', F('catalog again') == F('home right'))
check('No Match, EXE, BACK: HOME as it was', F('no match back') == F('home pgdown'))
check('BACK, then 3: Distribution', F('back then 3') == F('home 3'))
check('TOOLS on HOME: still Exit CG100+? (Casio\'s add-in key)', 'Exit CG100+?' in said(D('tools')))
# 4. + off: nothing on CATALOG, as the OS
V = lambda n: van[n][0]
check('+ off: CATALOG on HOME does nothing', V('v catalog') == V('v home') and SEARCH_TITLE not in said(van['v catalog'][1]))
check('+ off: SHIFT CATALOG on HOME does nothing', V('v shift catalog') == V('v home'))
check('+ off: CATALOG after a move does nothing', V('v catalog moved') == V('v home right'))
check('+ off: SHIFT CATALOG then N: the 8 badge key (Conic Graphs)', V('v shift catalog n') == V('v 8')
      and 'Conic Graphs' in said(van['v shift catalog n'][1]))
check('+ off: TOOLS after CATALOG: Exit CG100+?', 'Exit CG100+?' in said(van['v tools'][1]))
print('passed %d of %d' % (passed, total))
