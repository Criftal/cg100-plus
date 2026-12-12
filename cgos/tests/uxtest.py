#!/usr/bin/env python3
"""UX1: CG100+'s commands can be used without knowing their syntax. Run without SIM_VANILLA (all of it is extras).

  1. hint bar: every command of tools/mkcatalog.py's ALGEBRA list, picked from the Catalog, shows its arguments
     above the tabs (row 1 the whole signature, never cut; row 2 the argument the cursor is in), for each of its
     arguments in turn; the bar follows the cursor, goes when the cursor leaves the brackets or the line is
     run, and is not there with CG100+ Mode off. Frames in ux_frames/ (looked at by hand).
  2. arguments as the keypad types them: (x,y), groups side by side without commas, [ ], the m x n template and
     Vct A give the answer the old {x,y} form gives (sim --cas, and key runs against frames).
  3. a wrong count or shape is an Argument ERROR that names what was expected (uxtest_expected.txt), never a
     Syntax ERROR.
  4. search (SHIFT CATALOG): frames; a pick is the Catalog's pick; every command is found by typing its letters.

    tests/uxtest.py [word ...] [--update]        COST_SIM=path: another build
"""
import io, os, re, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
src = open('../tools/mkcatalog.py', encoding='latin1').read()
order = lambda name: re.findall(r"'(\w+)\(\)'", re.search(name + r' = \[(.*?)\]', src, re.S).group(1))
ALG, CALC = order('ALG_ORDER'), order('CALC_ORDER')
ADV = order('ADVANCED_ONLY')            # GIAC1: Advanced with giac only: not in this build's Catalog
ALG, CALC = [c for c in ALG if c not in ADV], [c for c in CALC if c not in ADV]
PICK = {}
for menu, rows in (('SQUARE', ALG), ('EXP', CALC)):
    for k, n in enumerate(rows):
        PICK.setdefault(n, 'CATALOG %s %sOK' % (menu, 'DOWN ' * k))
ns = {}
exec(re.search(r"\nTT = .*?\n}\n", src, re.S).group(0), ns)
HELP = {k: v for k, v in ns['HELP'].items() if k not in ADV}
LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w.upper() if c in LETTER)
SEARCH = 'SHIFT CATALOG '

def run(keys, vanilla=False, textlog=False):
    env = dict(os.environ, SIM_APP='calc')
    env.pop('SIM_VANILLA', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if textlog: env['SIM_TEXTLOG'] = '1'
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return r if r.returncode == 0 and r.stdout else None

def screen(keys, vanilla=False):
    r = run(keys, vanilla)
    return r.stdout if r else None

def texts(keys, vanilla=False):
    """what the last screen wrote with the menu fonts: [(x, y, text)]"""
    r = run(keys, vanilla, True)
    if not r: return None
    log = r.stderr.decode('latin-1').split('\n')
    last = max([i for i, l in enumerate(log) if l.startswith('KEY ')] or [-1])
    out = []
    for l in log[last + 1:]:
        m = re.match(r'TEXT (-?\d+) (-?\d+) (.*)', l)
        if m: out.append((int(m.group(1)), int(m.group(2)), m.group(3)))
    return out

def hint(keys, vanilla=False):
    """the hint bar's two rows as text, or None when it is not drawn"""
    t = texts(keys, vanilla)
    if t is None: return None
    row = lambda y: ''.join(s for x, yy, s in t if yy == y)
    return (row(154), row(173)) if row(154) else None

def cas(text):
    env = dict(os.environ, SIM_REASON='1'); env.pop('SIM_VANILLA', None)
    r = subprocess.run([SIM, '--cas', text], capture_output=True, env=env, timeout=60)
    return ' | '.join(l.strip() for l in r.stderr.decode('latin-1').strip().split('\n'))

words = [a for a in sys.argv[1:] if not a.startswith('-')]
update = '--update' in sys.argv
good = tot = 0
def want(name): return not words or any(w in name for w in words)
def check(name, ok, why=''):
    global good, tot
    if not want(name): return
    tot += 1; good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))

def same(name, a, b, eq=True, va=False, vb=False):
    if not want(name): return
    x, y = screen(a, va), screen(b, vb)
    check(name, x is not None and y is not None and (x == y) == eq, '(%s | %s)' % (a, b))

def frame(name, keys):
    if not want(name): return
    from PIL import Image
    got = screen(keys)
    path = 'ux_frames/%s.png' % name
    if got is None: check(name, False, 'simulator failed: ' + keys); return
    im = Image.open(io.BytesIO(got)).convert('RGB')
    if update:
        os.makedirs('ux_frames', exist_ok=True); im.save(path)
    check(name, os.path.exists(path) and Image.open(path).convert('RGB').tobytes() == im.tobytes(), '(%s)' % keys)

DOTS = '\\xe5\\x94'
# ---- 1. the hint bar -----------------------------------------------------------------------------------------
for n, p in PICK.items():
    if not want('hint ' + n): continue
    spec = [a for a in HELP[n][0].split(',') if a != '*']
    for i, a in enumerate(spec):
        name = a.split(':')[0].lstrip('?')
        h = hint('AC ' + p + ' COMMA' * i)
        ok = h is not None and h[0].startswith(n + '(') and DOTS not in h[0] and h[1].startswith(name + ': ') and DOTS not in h[1]
        check('hint %s: argument %d (%s)' % (n, i + 1, name), ok, '-> %s' % (h,))
    h = hint('AC ' + p + ' COMMA' * len(spec))
    more = HELP[n][0].endswith('*')
    check('hint %s: past the last argument' % n, h is not None and (more or h[1].startswith('Too many values')), '-> %s' % (h,))
C3 = 'AC ' + PICK['circle3']
SAYER = C3 + ' LPAR 6 COMMA 2 RPAR LPAR SHIFT MINUS 1 COMMA 1 RPAR LPAR 0 COMMA SHIFT MINUS 6 RPAR'    # his line of 30 Nov
frame('hint-on-insert', C3)
frame('hint-second-point', C3 + ' LPAR 6 COMMA 2 RPAR COMMA LPAR')
frame('hint-third-point-no-commas', SAYER)
frame('hint-optional-argument', 'AC ' + PICK['integrate'] + ' XTT SQUARE COMMA')
frame('hint-inside-a-fraction', 'AC ' + PICK['expand'] + ' FRAC 1')
frame('hint-os-function', 'AC CATALOG 4 2 1 2')                       # GCD(12|,)
frame('hint-behind-a-popup', C3 + ' CATALOG')
check('hint: goes when the cursor leaves the brackets (right)', hint(C3 + ' RIGHT') is None)
check('hint: goes when the cursor leaves the brackets (left)', hint(C3 + ' LEFT') is None)
check('hint: back when the cursor returns', hint(C3 + ' LEFT RIGHT') is not None)
check('hint: gone when the line is run', hint(SAYER + ' EXE') is None)
check('hint: inner function without help shows the command', (hint(C3 + ' SIN') or ('',))[0].startswith('circle3('))
check('hint: not on a history line', hint('AC 1 EXE ' + C3[3:] + ' UP') is None)
check('hint: not with CG100+ Mode off', hint('AC CATALOG 4 2 1 2', True) is None and hint('AC CATALOG 4 2 1 2') is not None)
same('hint: a line with no command is drawn as with CG100+ Mode off', 'AC 1 PLUS SIN 2', 'AC 1 PLUS SIN 2', True, False, True)
check('hint: second argument of GCD', (hint('AC CATALOG 4 2 1 2 RIGHT') or ('', ''))[1].startswith('b: '))

# ---- 2. arguments as the keypad types them ------------------------------------------------------------------
FORMS = [   # the old form, then forms that must give the same answer
    ('circle3({6,2},{~1,1},{0,~6})', 'circle3((6,2),(~1,1),(0,~6))', 'circle3((6,2)(~1,1)(0,~6))', 'circle3([6,2][~1,1][0,~6])',
     'circle3((6,2)(~1,1)(0,~6', 'circle3({6,2}{~1,1}{0,~6})', 'circle3((6,2),{~1,1}[0,~6])'),
    ('dtable({1,2,3,4},{K,2K,3K,4K})', 'dtable((1,2,3,4),(K,2K,3K,4K))', 'dtable((1,2,3,4)(K,2K,3K,4K))', 'dtable([1,2,3,4],[K,2K,3K,4K])'),
    ('mdet({{K,2},{3,K+1}})', 'mdet(((K,2),(3,K+1)))', 'mdet(((K,2)(3,K+1)))', 'mdet([[K,2][3,K+1]])'),
    ('minv({{1,2,0},{0,1,1},{1,0,2}})', 'minv(((1,2,0),(0,1,1),(1,0,2)))', 'minv([[1,2,0][0,1,1][1,0,2]])'),
    ('vangle({1,2,2},{2,1,~2})', 'vangle((1,2,2),(2,1,~2))', 'vangle((1,2,2)(2,1,~2))'),
    ('vmeet({1,2,3},{1,0,1},{2,1,5},{0,1,~1})', 'vmeet((1,2,3),(1,0,1),(2,1,5),(0,1,~1))', 'vmeet((1,2,3)(1,0,1)(2,1,5)(0,1,~1))'),
    ('vplane({1,0,0},{0,1,0},{0,0,1})', 'vplane((1,0,0)(0,1,0)(0,0,1))'),
    ('vdist({1,1,1},{0,0,0},{1,0,0})', 'vdist((1,1,1),(0,0,0),(1,0,0))'),
    ('vtri({0,0,0},{3,0,0},{0,4,0})', 'vtri((0,0,0)(3,0,0)(0,4,0))'),
    ('linmodel(1,{1,3},{2,12})', 'linmodel(1,(1,3),(2,12))', 'linmodel(1,(1,3)(2,12))'),
    ('rootpat(x^(3)-7x^(2)+14x-8,{A,AR,AR^(2)})', 'rootpat(x^(3)-7x^(2)+14x-8,(A,AR,AR^(2)))'),
    # the letter may be left out in front of other values
    ('integrate(x^(2),x,0,1)', 'integrate(x^(2),0,1)'), ('series(sin(x),x,5)', 'series(sin(x),5)'),
    ('integrate(sin(x),x,0,pi)', 'integrate(sin(x),0,pi)'), ('rform(3sin(x)+4cos(x),x,4)', 'rform(3sin(x)+4cos(x),4)'),
    # brackets that are not lists stay as they were
    ('expand((x+1)(x+2))',), ('logcombine(logb(2,8)+ln(x)+ln(3))',), ('solve((x-1)(x+3)=0)',), ('diff((x+1)^(2),x)',),
    ('factor(2(x+1)+x(x+1))',), ('simult(x+Y=3,x-Y=1)',), ('integrate((x+1)(x-1),x,0,3)',),
]
exp_path = 'uxtest_expected.txt'
lines = [f for fs in FORMS for f in fs]
BAD = [  # wrong count or shape: an Argument ERROR that says what it wants
    'circle3(1,2,3)', 'circle3((1,2),(3,4))', 'circle3((1,2),(3,4),(5,6),(7,8))', 'circle3((1,2,3),(3,4),(5,6))', 'circle3((1,2),5,(3,4))',
    'circle3()', 'circle3((1,2),,(3,4))', 'dtable(1,2)', 'dtable((1,2,3))', 'mdet((1,2))', 'mdet(5)', 'minv((1,2),(3,4))',
    'vangle((1,2,3))', 'vangle(1,2)', 'vmeet((1,2,3),(1,0,1))', 'vplane((1,0,0),(0,1,0))', 'vtri((0,0),(1,1))', 'linmodel(1,(1,2))',
    'expand((1,2))', 'expand(x,2)', 'diff()', 'integrate(x,x,0,1,2)', 'solve()', 'trap(x^(2),0,1)', 'showthat(x)', 'statpts((1,2))',
    'induct(R)', 'compose(x)', 'signchange(x^(2)-2,1)', 'binomtest(3,20)', 'factorthm(x^(2)-1)', 'leastn(0.2)',
]
SYNTAX = ['expand(2+)', 'solve(x^(2)=)']      # a real syntax error still says what the command takes
got = [(t, cas(t)) for t in lines + BAD + SYNTAX] if want('forms') or want('errors') or update else []
if update: open(exp_path, 'w', encoding='latin-1').write(''.join('%s\t%s\n' % g for g in got))
exp = dict(l.rstrip('\n').split('\t', 1) for l in open(exp_path, encoding='latin-1')) if os.path.exists(exp_path) else {}
ans = dict(got)
for fs in FORMS:
    for f in fs:
        if f not in ans: continue
        check('forms: ' + f, 'ERROR' not in ans[f] and ans[f] == ans[fs[0]] and exp.get(f) == ans[f], '-> %s, the old form gives %s, expected %s' % (ans[f], ans[fs[0]], exp.get(f)))
for b in BAD:
    if b not in ans: continue
    name = b.split('(')[0]
    check('errors: ' + b, ans[b].startswith('Argument ERROR | ') and name in ans[b] and exp.get(b) == ans[b], '-> %s, expected %s' % (ans[b], exp.get(b)))
for b in SYNTAX:
    if b not in ans: continue
    check('errors: ' + b, ans[b].startswith('Syntax ERROR | Check the brackets and commas: | ' + b.split('(')[0] + '(') and exp.get(b) == ans[b], '-> %s' % ans[b])
frame('typed-sayers-line-answer', SAYER + ' EXE')
frame('typed-square-brackets', C3 + ' SHIFT 4 0 COMMA 0 SHIFT 5 SHIFT 4 4 COMMA 0 SHIFT 5 SHIFT 4 0 COMMA 6 SHIFT 5 EXE')
frame('typed-mxn-template', 'AC ' + PICK['mdet'] + ' TOOLS OK 2 EXE 2 EXE OK 1 RIGHT 2 RIGHT 3 RIGHT 4 EXE')
VCT = 'AC NEXTTAB OK 1 EXE 2 EXE OK 3 EXE 4 EXE BACK NEXTTAB NEXTTAB AC '
frame('typed-vct-variable', VCT + PICK['vangle'] + ' CATALOG 5 1 ALPHA XTT COMMA LPAR 4 COMMA 3 RPAR EXE')
if want('typed: Vct A is its values'):
    from PIL import Image
    row = lambda keys: Image.open(io.BytesIO(screen(keys))).convert('RGB').crop((0, 48, 384, 74)).tobytes()   # the answer's rows
    a = row(VCT + PICK['vangle'] + ' CATALOG 5 1 ALPHA XTT COMMA LPAR 4 COMMA 3 RPAR EXE')
    b = row(VCT + PICK['vangle'] + ' LPAR 3 COMMA 4 RPAR COMMA LPAR 4 COMMA 3 RPAR EXE')
    c = row(VCT + PICK['vangle'] + ' LPAR 3 COMMA 5 RPAR COMMA LPAR 4 COMMA 3 RPAR EXE')
    check('typed: Vct A is its values', a == b and a != c)
frame('error-wrong-count', C3 + ' 1 COMMA 2 EXE')
frame('error-wrong-shape', C3 + ' LPAR 1 COMMA 2 RPAR COMMA 5 COMMA LPAR 3 COMMA 4 RPAR EXE')
frame('error-own-reason-two-rows', 'AC ' + PICK['simult'] + ' XTT SHIFT LPAR 2 COMMA XTT SHIFT LPAR 2 EXE')
same('error: any key goes back to the line', C3 + ' 1 COMMA 2 EXE AC LEFT RIGHT', C3 + ' 1 COMMA 2 LEFT RIGHT')

# ---- 4. search -----------------------------------------------------------------------------------------------
frame('search-open', 'AC ' + SEARCH)
frame('search-circ', 'AC ' + SEARCH + word('circ'))
frame('search-normal', 'AC ' + SEARCH + word('normal'))
frame('search-stationary', 'AC ' + SEARCH + word('stati'))
frame('search-no-match', 'AC ' + SEARCH + word('zzq'))
frame('search-second-row', 'AC ' + SEARCH + word('circ') + ' DOWN')
same('search: OK inserts what the Catalog inserts', 'AC ' + SEARCH + word('circ') + ' DOWN OK', C3)
same('search: EXE inserts too', 'AC ' + SEARCH + word('circ') + ' DOWN EXE', C3)
same('search: an OS function', 'AC ' + SEARCH + word('gcd') + ' OK', 'AC CATALOG 4 2')
same('search: by a keyword (hcf)', 'AC ' + SEARCH + word('hcf') + ' OK', 'AC CATALOG 4 2')
same('search: by a category name (stationary)', 'AC ' + SEARCH + word('stationary') + ' OK', 'AC ' + PICK['statpts'])
same('search: DEL takes a letter back', 'AC ' + SEARCH + word('circx') + ' DEL', 'AC ' + SEARCH + word('circ'))
same('search: DOWN wraps', 'AC ' + SEARCH + word('circ') + ' DOWN DOWN', 'AC ' + SEARCH + word('circ'))
same('search: AC closes it', 'AC 1 ' + SEARCH + word('ci') + ' AC 2', 'AC 1 2')
same('search: BACK closes it', 'AC 1 ' + SEARCH + word('ci') + ' BACK 2', 'AC 1 2')
same('search: OK with no match does nothing', 'AC 1 ' + SEARCH + word('zzq') + ' OK AC 2', 'AC 1 2')
same('search: in the middle of a line', 'AC 7 PLUS ' + SEARCH + word('gcd') + ' OK 5', 'AC 7 PLUS CATALOG 4 2 5')
same('search: SHIFT CATALOG does nothing with CG100+ Mode off', 'AC 1 SHIFT CATALOG 2', 'AC 1 2', True, True, True)
same('search: the pick is in the Catalog history', 'AC ' + SEARCH + word('gcd') + ' OK AC CATALOG 1', 'AC CATALOG 4 2 AC CATALOG 1')
# NOV0FIX2: commands whose setup screen the search lists instead (one way per task), and series()
# (Further Maths): their letters find the screen, never the command (they stay in Catalog > Calculus)
GONE = {'showthat': 'Show That  (Start, Target)', 'binomial': 'Binomial  Expansions', 'smallangle': 'Small Angles  Expansions',
        'signchange': 'Sign Change  Equation', 'fixedpt': 'Fixed-Point Iteration  Equation',
        'trap': 'Trapezium Rule  Equation', 'newton': 'Newton-Raphson  Equation', 'series': None,
        'binterm': 'Binomial  Expansions',     # NOV1FIX2: Binomial Expansion's One term (Power of x) does binterm's job
        # NOV1FIX3: the By Parts / By Substitution screens answer "integral" (nov1: 3 duplicate pairs); intform() has no letters' screen
        'intsub': None, 'intparts': None, 'intform': None,
        'trigsolve': 'Trig Solve  Equation',     # NOV3FIX1: the Trig Solve screen answers solve/trig/interval (AQA Jun21 Q8b)
        # NOV3FIX3: Further Maths (outside AQA A-level Maths): never listed by search, still typable
        'cis': None, 'cisbin': None, 'induct': None, 'rootpat': None, 'mdet': None}
for n in PICK:
    if not want('search finds ' + n): continue
    t = texts('AC ' + SEARCH + word(n))
    rows = [s for x, y, s in (t or []) if x == 44]
    if n in GONE:
        check('search finds %s by its letters: its screen, not %s()' % (n, n), not any(r.startswith(n + '()') for r in rows)
              and (GONE[n] is None or GONE[n] in rows[:5]), '-> %s' % rows)
        continue
    check('search finds %s by its letters' % n, any(r.startswith(n + '()') for r in rows[:5]), '-> %s' % rows)
print('passed %d of %d' % (good, tot))
