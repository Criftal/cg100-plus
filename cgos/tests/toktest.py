#!/usr/bin/env python3
"""CG100+'s own commands (expand(, factor(, solve( ... every row of Catalog > Algebra and Catalog > Calculus)
are one token each, as the OS's sin( and GCD( are: picked whole with the bracket, crossed by the cursor in
one step, deleted whole by DEL. Run without SIM_VANILLA (the rows are CG100+ extras).

  1. every command (the rows come from tools/mkcatalog.py's ALG_ORDER and CALC_ORDER), in Calculate, by pairs
     of key runs that must give the same screen (cursor included):
       pick, DEL             = ")" typed with the cursor in front of it      (DEL takes the whole name)
       pick, LEFT            = pick, LEFT, LEFT   and is not = pick          (one step over the name, to the line's start)
       pick, LEFT, RIGHT     = pick                                          (one step back over it)
       pick, RIGHT, DEL, DEL = an empty line
       7 + pick 5, LEFT, DEL = 7 + 5 ) with the cursor after the +             (whole in the middle of a line)
  2. a sample (SAMPLE): the line after the pick and its arguments, and the answer after EXE, against the frames in
     tok_frames/ (looked at by hand; --update writes them again);
  3. the old letter form still evaluates: the same lines as plain text through "sim --cas" give the answers in
     SAMPLE; capital letters typed with ALPHA are not the command;
  4. Graph&Table's Function tab: a pick as the row's first key and in the middle of a row (frames), DEL whole.

    tests/toktest.py [word ...] [--update]        COST_SIM=path: another build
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
# name, the keys of its arguments, the same line as text, its answer (one-line Casio text from sim --cas)
SAMPLE = [
    ('expand', 'LPAR XTT PLUS 1 RPAR SQUARE', 'expand((x+1)^(2))'),
    ('factor', 'XTT SQUARE MINUS 1', 'factor(x^(2)-1)'),
    ('solve', 'XTT SQUARE MINUS 4', 'solve(x^(2)-4)'),
    ('simplify', 'XTT PLUS XTT', 'simplify(x+x)'),
    ('showthat', 'SIN XTT RPAR SQUARE PLUS COS XTT RPAR SQUARE COMMA 1', 'showthat(sin(x)^(2)+cos(x)^(2),1)'),
    ('transf', 'XTT SQUARE COMMA XTT SQUARE PLUS 3', 'transf(x^(2),x^(2)+3)'),
    ('diff', 'XTT SQUARE', 'diff(x^(2))'),
    ('integrate', 'XTT SQUARE', 'integrate(x^(2))'),
    ('dsolvec', '1 COMMA 1 COMMA SHIFT MINUS 2', 'dsolvec(1,1,~2)'),
    ('statpts', 'XTT POW 3 RIGHT MINUS 3 XTT', 'statpts(x^(3)-3x)'),
    ('limit', 'SIN XTT RPAR DIV XTT COMMA 0', 'limit(sin(x)/x,0)'),
    ('seriesx', 'SIN XTT RPAR SQUARE COMMA 6', 'seriesx(sin(x)^(2),6)'),
]

def screen(keys, app='calc'):
    env = dict(os.environ, SIM_APP=app)
    env.pop('SIM_VANILLA', None)
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=60)
    return r.stdout if r.returncode == 0 and r.stdout else None

def cas(text):
    env = dict(os.environ); env.pop('SIM_VANILLA', None)
    r = subprocess.run([SIM, '--cas', text], capture_output=True, env=env, timeout=60)
    return r.stderr.decode('latin-1').strip()

words = [a for a in sys.argv[1:] if not a.startswith('-')]
update = '--update' in sys.argv
good = tot = 0
def check(name, ok, why=''):
    global good, tot
    if words and not any(w in name for w in words): return
    tot += 1; good += bool(ok)
    if not ok: print('FAIL %s %s' % (name, why))

def same(name, a, b, want=True, app='calc'):
    if words and not any(w in name for w in words): return
    x, y = screen(a, app), screen(b, app)
    check(name, x is not None and y is not None and (x == y) == want, '(%s | %s)' % (a, b))

def frame(name, keys, app='calc'):
    if words and not any(w in name for w in words): return
    from PIL import Image
    got = screen(keys, app)
    path = 'tok_frames/%s.png' % name
    if got is None: check(name, False, 'simulator failed: ' + keys); return
    im = Image.open(io.BytesIO(got)).convert('RGB')
    if update:
        os.makedirs('tok_frames', exist_ok=True); im.save(path)
    check(name, os.path.exists(path) and Image.open(path).convert('RGB').tobytes() == im.tobytes(), '(%s)' % keys)

# 1. every command
for n, p in PICK.items():
    p = 'AC ' + p
    same(n + ': DEL takes the whole name', p + ' DEL', 'AC RPAR LEFT')
    same(n + ': LEFT crosses it in one step', p + ' LEFT', p + ' LEFT LEFT')
    same(n + ': LEFT moves', p + ' LEFT', p, False)
    same(n + ': RIGHT crosses it in one step', p + ' LEFT RIGHT', p)
    same(n + ': deleted to an empty line', p + ' RIGHT DEL DEL', 'AC')
    same(n + ': whole in the middle of a line', 'AC 7 PLUS ' + p[3:] + ' 5 LEFT DEL', 'AC 7 PLUS 5 RPAR LEFT LEFT')
# 2. the sample: typed, answered
for n, args, text in SAMPLE:
    line = 'AC %s %s' % (PICK[n], args)
    frame(n + '-typed', line)
    frame(n + '-answer', line + ' EXE')
# 3. the letter form
exp_path = 'toktest_expected.txt'
got = [(text, cas(text)) for n, args, text in SAMPLE]
if update: open(exp_path, 'w', encoding='latin-1').write(''.join('%s\t%s\n' % g for g in got))
exp = dict(l.rstrip('\n').split('\t', 1) for l in open(exp_path, encoding='latin-1')) if os.path.exists(exp_path) else {}
for text, ans in got:
    check('letters: ' + text, ans and 'not a command' not in ans and exp.get(text) == ans, '-> %s, should be %s' % (ans, exp.get(text)))
CAPS = 'ALPHA SQUARE ALPHA PLUS ALPHA 4 ALPHA XTT ALPHA 8 ALPHA POW LPAR LPAR XTT PLUS 1 RPAR SQUARE RPAR EXE'
frame('capitals-are-not-the-command', 'AC ' + CAPS)
# 4. Graph&Table
frame('gt-first-key', 'CATALOG SQUARE DOWN OK XTT', 'gt')
frame('gt-in-a-row', '2 PLUS CATALOG SQUARE DOWN OK XTT', 'gt')
same('gt: DEL takes the whole name', 'CATALOG SQUARE DOWN OK DEL', 'RPAR LEFT', True, 'gt')
same('gt: LEFT crosses it in one step', '2 CATALOG SQUARE DOWN OK LEFT LEFT', '2 CATALOG SQUARE DOWN OK LEFT LEFT LEFT', True, 'gt')
same('gt: LEFT moves', '2 CATALOG SQUARE DOWN OK LEFT', '2 CATALOG SQUARE DOWN OK LEFT LEFT', False, 'gt')
same('gt: DEL after a digit', '2 CATALOG SQUARE DOWN OK DEL', '2 RPAR LEFT', True, 'gt')
print('passed %d of %d' % (good, tot))
