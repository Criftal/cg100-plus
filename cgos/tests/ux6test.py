#!/usr/bin/env python3
"""UX6 (crit1 findings 5, 6, 7): the test where the numbers are, hints in the student's words, Casio's traps.
Run without SIM_VANILLA (all of it is extras); the vanilla checks set SIM_VANILLA=1 themselves.

  1. hints: every command of tools/mkcatalog.py's HELP (picked from the Catalog) and OSHELP (picked by the search),
     each argument in turn and one past the last: the hint bar's two rows (SIM_TEXTLOG=1) against ux6test_hints.txt,
     checked by hand; no [ ], no argument named f, letter, term, x0, y0, p0; nothing cut (no dots).
  2. Distribution > Binomial > TOOLS > Hypothesis Test: Statistics' Binomial Test with x, n, p put in; H1 starts at
     p not equal and is picked by the question's word, never taken from the Tail row or x (AQA 7357/3 Jun23 Q17: 21 of
     25, p=0.7, 2.5%, "increase"): P(X>=21)=0.09047191, CR X>=23; the same keys from HOME, and binomtest() typed.
     Frames in ux6_frames/.
  3. chi-squared Two-Way: "Edit Mat A" at the end of the Observed list, the matrix typed in place, the Expected and
     Contribution tables (OCR Y422 Jun22 Q10: chi2=6.45080815, E 9.0667, (O-E)^2/E 1.8240); Level on every test form.
  4. Recursion: the x note, First Term u1 moves the Table Start to 1, Error Reasons name the setting; Graph&Table's
     Invalid Graph Type names the row.
  5. with SIM_VANILLA=1 none of it is there.

    tests/ux6test.py [word ...] [--update] [-v]
"""
import io, os, re, shutil, subprocess, sys, tempfile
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
exec(re.search(r"\nTT = .*?\nACT = ", src, re.S).group(0)[:-6], ns)
HELP, OSHELP = {k: v for k, v in ns['HELP'].items() if k not in ADV}, ns['OSHELP']
LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
word = lambda w: ' '.join(LETTER[c] for c in w.upper() if c in LETTER)
DOTS = '\xe5\x94'
words = [a for a in sys.argv[1:] if not a.startswith('-')]
update, verbose = '--update' in sys.argv, '-v' in sys.argv
good = tot = 0
def want(name): return not words or any(w in name for w in words)
def check(name, ok, why=''):
    global good, tot
    if not want(name): return
    tot += 1; good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))

def run(app, keys, vanilla=False, textlog=False, store=None):
    env = dict(os.environ, SIM_APP=app)
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_RAD', None)          # a fresh CG100+ (Degree), whatever run.sh sets
    if vanilla: env['SIM_VANILLA'] = '1'
    if textlog: env['SIM_TEXTLOG'] = '1'; env['SIM_SLOW'] = '1'      # the whole last screen drawn again
    if store: env['SIM_STORE'] = store
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return r if r.returncode == 0 and r.stdout else None

def texts(app, keys, vanilla=False, store=None):
    """what the last screen wrote: [(x, y, text)]"""
    r = run(app, keys, vanilla, True, store)
    if not r: return None
    log = r.stderr.decode('latin-1').split('\n')
    last = max([i for i, l in enumerate(log) if l.startswith('KEY ')] or [-1])
    out = []
    for l in log[last + 1:]:
        m = re.match(r'TEXT (-?\d+) (-?\d+) (.*)', l)
        if m: out.append((int(m.group(1)), int(m.group(2)), m.group(3)))
    return out

def work_rows(app, keys):
    """the Working viewer's rows (its WORK lines in the log), after its last WORKQ"""
    r = run(app, keys, False, True)
    if not r: return None
    log = r.stderr.decode('latin-1').split('\n')
    at = max([i for i, l in enumerate(log) if l.startswith('WORKQ ')] or [-1])
    return [l[5:] for l in log[at + 1:] if l.startswith('WORK ')] if at >= 0 else None

def screen_text(app, keys, vanilla=False, store=None):
    t = texts(app, keys, vanilla, store)
    return None if t is None else ' | '.join(s for x, y, s in t)

def has(name, app, keys, want_in, vanilla=False, store=None):
    s = screen_text(app, keys, vanilla, store)
    check(name, s is not None and want_in in s, '(%r not in %r)' % (want_in, s and s[:300]))

def lacks(name, app, keys, never, vanilla=True, store=None):
    s = screen_text(app, keys, vanilla, store)
    check(name, s is not None and never not in s, '(%r in %r)' % (never, s and s[:300]))

def frame(name, app, keys, store=None):
    if not want(name): return
    from PIL import Image
    r = run(app, keys, store=store)
    path = 'ux6_frames/%s.png' % name
    if r is None: check(name, False, 'simulator failed: ' + keys); return
    im = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    if update:
        os.makedirs('ux6_frames', exist_ok=True); im.save(path)
    check('frame ' + name, os.path.exists(path) and Image.open(path).convert('RGB').tobytes() == im.tobytes(), '(%s)' % keys)

# Error Reasons on (SET2: System > CG100+, two UPs from Level; kept in CG100P.CFG), in a folder copied for each run
REASONS = tempfile.mkdtemp(prefix='ux6r')
run('os', 'TAN UP OK UP UP OK BACK', store=REASONS)
COPIES = []
def reasons():
    d = tempfile.mkdtemp(prefix='ux6s')
    shutil.rmtree(d); shutil.copytree(REASONS, d)
    COPIES.append(d)
    return d

# ---- 1. hints -----------------------------------------------------------------------------------------------
def hint(keys):
    t = texts('calc', keys)
    if t is None: return None
    row = lambda y: ''.join(s for x, yy, s in t if yy == y)
    return (row(154), row(173)) if row(154) else None

BANNED = ('f', 'letter', 'term', 'x0', 'y0', 'p0')
def arg_names(row1):
    m = re.match(r'[^(]*\((.*)\)$', row1)
    if not m: return []
    return [a.strip() for a in re.split(r',|then|if you like:', m.group(1)) if a.strip() and a.strip() != '...']

gold_path = 'ux6test_hints.txt'
gold = {}
if os.path.exists(gold_path):
    for l in open(gold_path, encoding='latin-1'):
        k, _, v = l.rstrip('\n').partition('\t')
        gold[k] = v
got = []
def hint_cases():
    for n, p in PICK.items():
        spec = [a for a in HELP[n][0].split(',') if a != '*']
        for i in range(len(spec) + 1):
            yield n, i, 'AC ' + p + ' COMMA' * i
    for name, (spec, keys) in OSHELP.items():
        spec = [a for a in spec.split(',') if a and a != '*']
        base = re.match(r'[A-Za-z_]+', name)
        if not spec or not base: continue
        for i in range(len(spec) + 1):
            yield name, i, 'AC SHIFT CATALOG ' + word(base.group(0)) + ' OK' + ' COMMA' * i
for n, i, keys in hint_cases():
    key = '%s %d' % (n, i)
    if not want('hint ' + key): continue
    h = hint(keys)
    line = 'none' if h is None else '%s | %s' % h
    if h is None and '(' in n: continue                 # an OS function the search does not put first: not reached
    got.append((key, line))
    if verbose: print(key, '->', line)
    ok = h is not None and '[' not in line and ']' not in line and DOTS not in line
    ok = ok and not any(a in BANNED for a in arg_names(h[0]))
    check('hint %s: plain words' % key, ok, '-> %s' % line)
    check('hint %s: as checked' % key, update or gold.get(key) == line, '-> %s, expected %s' % (line, gold.get(key)))
if update and not words: open(gold_path, 'w', encoding='latin-1').write(''.join('%s\t%s\n' % g for g in got))
# the angle unit in the trig hint follows Settings
has('hint trigsolve from: degrees', 'calc', 'AC ' + PICK['trigsolve'] + ' COMMA COMMA', '0 (in degrees now)')
has('hint trigsolve to: radians', 'calc', 'AC SETTINGS 1 2 BACK ' + PICK['trigsolve'] + ' COMMA COMMA COMMA', '(in radians now)')
# the Catalog's own labels say what the student wants
for lab in ('Harmonic Form: Rcos, Rsin', 'Solve dy/dx = ...', '2nd-Order DE', 'Implicit dy/dx', 'Coupled DEs'):    # NOV0FIX2: shorter, shown in full
    check('label ' + lab, lab in open('../src/catalog_data.h', encoding='latin-1').read().replace('\\x27', "'"), '')
for w, cmd in (('CUBIC ROOTS', 'solve'), ('COMPLEX ROOTS', 'zsolve'), ('HARMONIC', 'rform'), ('CRITICAL REGION', 'binomtest')):
    check('keyword %s -> %s' % (w.lower(), cmd), w.lower() in HELP[cmd][1], '')

# ---- 2. the binomial test from Distribution ---------------------------------------------------------------
BT = 'OK OK 3 DOWN DOWN 2 1 EXE 2 5 EXE 0 DOT 7 EXE'             # Binomial, P(X>=21), n 25, p 0.7
BTF = BT + ' TOOLS 3 OK 3'                                      # H1: 3 increased (the question's word)
BTR = BTF + ' DOWN DOWN DOWN DOWN 0 DOT 0 2 5 EXE NEXTTAB'      # Level 0.025, Execute
frame('dist-tools', 'dist', BT + ' TOOLS')
frame('dist-binom-form', 'dist', BTF)
frame('dist-binom-result', 'dist', BTR)
frame('dist-binom-back', 'dist', BTR + ' BACK BACK')
has('binomial form: H1 increased picked, p put in', 'dist', BTF, 'p>0.7')
has('binomial form: H1 not from the X>= tail, starts at p not equal', 'dist', BT + ' TOOLS 3', 'p\\x110.7')
lacks('binomial form: no p>0.7 before H1 is picked', 'dist', BT + ' TOOLS 3', 'p>0.7', vanilla=False)
has('binomial form: x put in', 'dist', BTF, '21')
has('binomial result: P(X>=21) named', 'dist', BTR, 'P(X\\x1221)')
has('binomial result: the value', 'dist', BTR, '0.09047191')
has('binomial result: the CR', 'dist', BTR, 'CR: X\\x1223')
lacks('vanilla: no Hypothesis Test in Distribution', 'dist', BT + ' TOOLS', 'Hypothesis Test')
# Q17 played from HOME by the zero-knowledge student (critique jun23-B, R1): H1 comes from the question's words, not from
# the data or the Tail row (X<= here). Values from python3 math.comb: P(X>=21)=0.090472, P(X>=23)=0.0089605,
# P(X<=11)=0.0059940, P(X<=12)=0.017470, so two-tailed at 2.5%: CR X<=11 or X>=23 (actual level 0.014955).
# V4 (AQA Nov20 Q18(b)(i)): the region's boundary probabilities in place of Sig, so the decision is on the next page.
NOV = 'HOME RIGHT RIGHT OK OK DOWN DOWN DOWN 2 5 EXE 0 DOT 7 EXE TOOLS DOWN DOWN OK'   # Binomial n 25 p 0.7 > Hypothesis Test
NOVR = ' DOWN DOWN 2 1 EXE DOWN 0 DOT 0 2 5 EXE NEXTTAB'                               # x 21, Level 0.025, Execute
has('Q17 from HOME: binomial H1 starts at p not equal, not p< from the Tail', 'os', NOV, 'H1 | : | p\\x110.7')
lacks('Q17 from HOME: binomial H1 not one-sided before it is picked', 'os', NOV, 'p<0.7', vanilla=False)
for i, w in enumerate(('changed (p\\x110.7)', 'decreased (p<0.7)', 'increased (p>0.7)')):
    has('Q17 from HOME: binomial H1 list in words, %d %s' % (i + 1, w.split()[0]), 'os', NOV + ' OK', w)
Q17 = NOV + ' OK 3' + NOVR                                                              # 3: increased
has('Q17 from HOME: binomial increased, H1 p>0.7', 'os', Q17, 'p | > | 0.7')
has('Q17 from HOME: binomial increased, P(X>=21)', 'os', Q17, 'P(X\\x1221) | = | 0.09047191')
has('Q17 from HOME: binomial increased, CR X>=23', 'os', Q17, 'CR: X\\x1223')
has('Q17 from HOME: binomial increased, do not reject H0', 'os', Q17 + ' PGDOWN', 'Do not reject H0')
TWO = NOV + NOVR                                                                        # H1 left alone: changed, two-tailed
has('Q17 from HOME: binomial left at the default, H1 p not equal', 'os', TWO, 'p | \\x11 | 0.7')
has('Q17 from HOME: binomial left at the default, CR in both tails', 'os', TWO, 'CR: X\\x1011 or X\\x1223')
has('Q17 from HOME: binomial left at the default, both tails\' boundary probabilities', 'os', TWO,
    'P(X\\x1011) | = | 5.9939\\x0f\\x8703 | P(X\\x1012) | = | 0.01746974 | P(X\\x1223) | = | 8.9605\\x0f\\x8703')
has('Q17 from HOME: binomial left at the default, do not reject H0', 'os', TWO + ' PGDOWN', 'Do not reject H0')
# the typed route (search "binomtest" -> binomtest(), by its own name: with #14, SIGNIFICAN lists the
# Hypothesis Test screen first): H1 asked for in words, and never guessed from x
BTT = 'HOME OK SHIFT CATALOG FRAC COS 8 9 7 DIV SQUARE MUL DIV EXE 2 1 COMMA 2 5 COMMA 0 DOT 7 COMMA 0 DOT 0 2 5 COMMA'
has('Q17 from HOME: binomtest H1 hint in words', 'os', BTT, 'H1: 1 changed 2 decreased 3 increased')
has('Q17 from HOME: binomtest without H1 is refused', 'os', BTT[:-len(' COMMA')] + ' EXE', 'binomtest needs 5 values:')
if want('Q17 from HOME: binomtest Working'):
    wr = work_rows('os', BTT + ' 3 EXE TOOLS 5')   # 5 Show Working (TOOLS opens on it after a result here)
    for row in ('H0: p=0.7', 'H1: p>0.7', 'P(X\\x1221)=0.090472', 'Compare with the level: 0.025', 'Critical region: X\\x1223',
                'Not in the critical region: do not reject H0.'):
        check('Q17 from HOME: binomtest Working ' + row, wr is not None and row in wr, '-> %s' % wr)
HT = 'NEXTTAB PGUP PGUP OK 3'
frame('stat-test-tools', 'stat', HT + ' TOOLS')
has('Statistics Tools > Binomial Test opens it', 'stat', HT + ' TOOLS 3', 'Binomial Test')
lacks('vanilla: Statistics Tools has no Binomial Test', 'stat', HT + ' TOOLS', 'Binomial Test')

# ---- 3. chi-squared Two-Way -------------------------------------------------------------------------------
TW = HT + ' PGUP PGUP DOWN OK 3 2'
EDA = TW + ' DOWN OK UP OK 2 EXE 3 EXE EXE'                   # Observed > Edit Mat A > 2 x 3
Y422 = EDA + ' 9 EXE 1 8 EXE 5 EXE 3 EXE 1 3 EXE 1 2 EXE'       # OCR Y422 Jun22 Q10
CHI = Y422 + ' BACK NEXTTAB'
frame('chi-observed-last-row', 'stat', TW + ' DOWN OK UP')
frame('chi-dimension', 'stat', TW + ' DOWN OK UP OK')
frame('chi-typed', 'stat', Y422)
frame('chi-form-again', 'stat', Y422 + ' BACK')
frame('chi-results', 'stat', CHI)
frame('chi-tools', 'stat', CHI + ' TOOLS')
frame('chi-expected', 'stat', CHI + ' TOOLS 2')
frame('chi-contributions', 'stat', CHI + ' TOOLS 3 RIGHT RIGHT')
has('Y422: chi2', 'stat', CHI, '6.45080815')
has('Y422: p', 'stat', CHI, '0.03973972')
has('Y422: expected Normal/High 9.0667', 'stat', CHI + ' TOOLS 2', '9.0667')
has('Y422: contribution Normal/High 1.8240', 'stat', CHI + ' TOOLS 3', '1.8240')
has('Y422: the whole contribution 1.824019608', 'stat', CHI + ' TOOLS 3 RIGHT RIGHT', '1.824019608')
has('Y422: Show Results comes back', 'stat', CHI + ' TOOLS 3 TOOLS 3', 'Expected:Mat B')
has('chi2 Two-Way form: Level', 'stat', TW, 'Level')
has('2-Sample Z form: Level', 'stat', HT + ' PGUP PGUP DOWN OK 1 2 UP UP', 'Level')
has('chi2 GOF form: Level', 'stat', HT + ' PGUP PGUP DOWN OK 3 1 UP UP', 'Level')
lacks('vanilla: no Edit Mat row', 'stat', TW + ' DOWN OK UP', 'Edit Mat')
lacks('vanilla: no Level on chi2', 'stat', TW, 'Level')
lacks('vanilla: no Expected table row', 'stat', CHI.replace(EDA, TW + ' DOWN OK UP OK 2 EXE 3 EXE EXE') + ' TOOLS', 'Expected Frequencies')

# ---- 4. Recursion and Graph&Table -------------------------------------------------------------------------
RX = 'UP OK 2 2 DOWN 0 DOT 8 XTT PLUS 7 0 EXE'                  # u1 first; u(n+1) = 0.8x + 70 (AQA Jun23 Q11)
frame('recur-x-note', 'recur', RX)
frame('recur-table-from-1', 'recur', RX + ' OK 4 0 0 EXE NEXTTAB')
has('recur: x note', 'recur', RX, 'is in CATALOG > Recursion')
has('recur: Table starts at 1', 'recur', 'UP OK 2 2 OK 4', 'Start | 1')
lacks('recur: no Invalid Setting after u1', 'recur', RX + ' OK 4 0 0 EXE NEXTTAB', 'Invalid Setting', vanilla=False)
RFORM = 'UP OK 2 2 DOWN 2 MUL CATALOG 1 2 PLUS 1 EXE 1 EXE UP UP UP'
s = reasons(); frame('recur-reason-start', 'recur', RFORM + ' OK 4 0 EXE 5 EXE BACK NEXTTAB', store=s)
s = reasons(); has('recur reason: Start', 'recur', RFORM + ' OK 4 0 EXE 5 EXE BACK NEXTTAB', 'Table Start 0 is before u', store=s)
s = reasons(); has('recur reason: End', 'recur', RFORM + ' OK 4 3 EXE 1 EXE BACK NEXTTAB', 'Table End must be > Start', store=s)
s = reasons(); frame('gt-reason', 'gt', 'UP OK 1 4 DOWN 2 EXE PREVTAB', store=s)
s = reasons(); has('gt reason: the row', 'gt', 'UP OK 1 4 DOWN 2 EXE PREVTAB', 'Table: turn row 1 off', store=s)
lacks('vanilla: no x note', 'recur', RX, 'CATALOG > Recursion')
has('vanilla: Start stays 0', 'recur', RX + ' OK 4 0 0 EXE NEXTTAB', 'Invalid Setting', vanilla=True)

for d in [REASONS] + COPIES: shutil.rmtree(d, ignore_errors=True)
print('passed %d of %d' % (good, tot))
