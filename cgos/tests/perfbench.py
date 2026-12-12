#!/usr/bin/env python3
"""OPT1: the speed benchmark. What a student does, from HOME, as key sequences, measured
with the simulator's cost counter (SIM_COST=1, sim/sim.c): per key the PC's instructions,
pixels written, glyphs drawn, lines evaluated, frames pushed (dupdate), bytes written to
storage, and a hash of the screen the key left (OPT1).

    tests/perfbench.py                    every sequence: a table, one row a sequence
    tests/perfbench.py word ...           only the sequences whose name has the word
    tests/perfbench.py --json F           and every key's row as JSON in F
    tests/perfbench.py --sim PATH         another simulator (e.g. one built from main)
    tests/perfbench.py --corpus           also the novice critics' key files
                                          (~/dev/cg100/critiques/nov*/*.keys, NOV_DIR=...)
    tests/perfbench.py --runs N           the least of N runs per sequence (default 3:
                                          the count moves about 3% run to run)
    tests/perfbench.py --same A B         every key of every sequence left the same screen
                                          in A and B (two --json files): exit 1 if not
    tests/perfbench.py --compare A B      a before/after table from two --json files (markdown)

cost = instructions + pixels copied back from kept pictures (as costtest.py). The
instructions are this PC's, not the SH-4's: see PERF-BEFORE.md for what that hides."""
import json, os, subprocess, sys, tempfile, glob
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))

def W(word):            # a word typed into the search (letters without ALPHA; DOT is a space)
    m = dict(a='XTT', b='FRAC', c='SQRT', d='POW', e='SQUARE', f='EXP', g='COMMA', h='SIN', i='COS', j='TAN',
             k='LPAR', l='RPAR', m='7', n='8', o='9', p='4', q='5', r='6', s='MUL', t='DIV', u='1', v='2',
             w='3', x='PLUS', y='MINUS', z='0')
    m[' '] = 'DOT'
    return ' '.join(m[c] for c in word)

G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE'
LONG = ('FRAC 2 XTT POW 3 RIGHT PLUS 1 DOWN XTT SQUARE PLUS 1 RIGHT PLUS SQRT 2 RIGHT MUL SIN 3 0 RPAR MINUS '
        'LPAR 4 PLUS 5 RPAR SQUARE DIV 7 PLUS EXP 2 RIGHT MINUS SHIFT EXP 3 RPAR PLUS 1 2 3 4 5 DOT 6 7 8 MUL '
        'COS XTT RPAR SQUARE PLUS TAN SHIFT 7 FRAC 4 RIGHT RPAR')
EXES = ('3 FRAC 4 RIGHT PLUS 5 FRAC 6 EXE SQRT 1 2 RIGHT PLUS SQRT 2 7 EXE SIN 6 0 RPAR EXE '
        'SHIFT EXP 8 RPAR MINUS SHIFT EXP 2 RPAR EXE 2 POW 1 0 EXE FRAC 1 DOWN 1 PLUS SQRT 3 EXE '
        'LPAR 2 PLUS SQRT 3 RPAR SQUARE EXE 1 DOT 0 5 POW 1 2 EXE')
STAT100 = ' '.join(' '.join(str(10 + (i * 37) % 61)) + ' EXE' for i in range(100))
SC = 'SIN XTT RPAR EXE COS XTT RPAR EXE'
THEME = 'TAN UP OK DOWN'      # SET2: System (TAN), CG100+ (its last row: UP), OK, Theme (under Level)

# (name, what it is, keys from HOME, keys measured (the rest only lead there), extra env)
SEQ = [
    ('start-up',        'the first screen: boot to HOME drawn', '', 'RIGHT', {}),
    ('home',            'moving on HOME', '', 'RIGHT RIGHT DOWN DOWN LEFT UP PGDOWN PGUP RIGHT LEFT', {}),
    ('open-apps',       'HOME, open an app, HOME, for eight apps', '', '1 HOME 2 HOME 3 HOME 4 HOME 5 HOME 6 HOME 7 HOME TAN HOME', {}),
    ('calc-typing',     'typing a long expression in Calculate (68 keys)', '1', LONG, {}),
    ('calc-exe',        'EXE on ten A-level answers (exact forms)', '1', EXES, {}),
    ('calc-history',    'scrolling up and down the history', '1 ' + EXES, 'UP UP UP UP UP UP UP UP DOWN DOWN DOWN DOWN', {}),
    ('search',          'the search: typing "stationary", then "integrate"', '1', 'SHIFT CATALOG ' + W('stationary') + ' ' + ' '.join(['DEL'] * 10) + ' ' + W('integrate') + ' BACK', {}),
    ('catalog',         'CATALOG browsed', '1', 'CATALOG DOWN DOWN DOWN DOWN OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN UP BACK BACK', {}),
    ('integrate',       'integrate(x^2+3x), Show Working', '1 SHIFT CATALOG ' + W('integrate') + ' EXE', 'XTT SQUARE PLUS 3 XTT EXE TOOLS EXE DOWN DOWN BACK', {}),
    ('solve',           'solve(x^2-5x+6=0), Show Working', '1 SHIFT CATALOG ' + W('solve') + ' EXE', 'XTT SQUARE MINUS 5 XTT PLUS 6 SHIFT LPAR 0 EXE TOOLS EXE DOWN BACK', {}),
    ('diff-working',    'differentiate e^-x(sin x+cos x), Show Working (nov5 q16a)', '1 SHIFT CATALOG EXP COS 8 POW DOT POW MINUS DOT POW PLUS EXE', 'EXP MINUS XTT RIGHT LPAR SIN XTT RPAR PLUS COS XTT RPAR RPAR EXE TOOLS EXE DOWN DOWN DOWN DOWN DOWN DOWN', {}),
    ('statpts',         'stationary points of e^(3x-5)/x^2, Show Working (nov5 q13)', '1 SHIFT CATALOG MUL DIV XTT DIV COS 9 8 XTT 6 MINUS DOT 4 9 COS 8 DIV EXE', 'FRAC EXP 3 XTT MINUS 5 RIGHT DOWN XTT SQUARE RIGHT EXE TOOLS EXE', {}),
    ('area',            'Area form: exact area under 2x^3/(x^2+1), 0 to 4 (nov5 q14b)', '1 SHIFT CATALOG SQUARE PLUS XTT SQRT DIV DOT XTT 6 SQUARE XTT EXE', 'FRAC 2 XTT POW 3 RIGHT DOWN XTT SQUARE PLUS 1 RIGHT EXE 0 EXE 4 EXE EXE EXE EXE DOWN DOWN DOWN', {}),
    ('trigsolve',       'Equation > Trig Solve sin2x=cos x, result', '2 DOWN DOWN DOWN EXE', 'SIN 2 XTT RPAR SHIFT LPAR COS XTT RPAR EXE NEXTTAB TOOLS BACK', {}),
    ('simult',          'Equation > Simultaneous, 2 unknowns, solved', '2', 'OK OK 1 EXE 2 EXE 3 EXE 4 EXE MINUS 5 EXE 6 EXE EXE', {}),
    ('binomial-exp',    'Binomial Expansion form (search "binomial")', '1 SHIFT CATALOG ' + W('binomial') + ' EXE', '1 PLUS 2 XTT EXE 5 EXE EXE EXE', {}),
    ('binomial-cd',     'Distribution > Binomial, n=10 p=0.3, result and graph', '3', 'OK DOWN DOWN DOWN 1 0 EXE 0 DOT 3 EXE NEXTTAB NEXTTAB', {}),
    ('series',          'Arithmetic Series form (nov0 q10a)', '1 SHIFT CATALOG XTT 6 COS DIV SIN 7 SQUARE DIV COS SQRT EXE', 'MINUS 7 EXE DOWN 3 0 0 EXE 3 2 EXE DOWN EXE', {}),
    ('signchange',      'Sign Change form (nov5 q7b)', '1 SHIFT CATALOG SQRT SIN XTT 8 COMMA SQUARE DOT 9 EXP DOT MUL COS COMMA 8 EXE', '1 FRAC XTT RIGHT SHIFT LPAR SHIFT CATALOG MUL SQUARE SQRT EXE 2 XTT RPAR EXE 0 DOT 4 EXE 0 DOT 6 EXE EXE', {}),
    ('graph-draw',      'Graph&Table: three functions typed, graph drawn', '5', G + ' NEXTTAB OK', {}),
    ('graph-pan',       'the graph panned', '5 ' + G + ' NEXTTAB OK', 'RIGHT RIGHT UP LEFT DOWN DOWN LEFT', {}),
    ('graph-gsolve',    'Graph Solve: Root, next root, Intersection', '5 ' + G + ' NEXTTAB OK', 'TOOLS 2 1 DOWN UP OK RIGHT LEFT OK BACK TOOLS 2 4 OK OK RIGHT BACK', {}),
    ('graph-trig',      'sin x and cos x: Intersection (no picking), next', '5 ' + SC + ' NEXTTAB OK', 'TOOLS 2 4 RIGHT RIGHT LEFT BACK', {}),
    ('graph-trace',     'Trace along the graph', '5 ' + G + ' NEXTTAB OK', 'TOOLS 3 RIGHT RIGHT RIGHT LEFT UP DOWN BACK', {}),
    ('table',           'Table: made and scrolled', '5 ' + G, 'NEXTTAB OK NEXTTAB DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN RIGHT RIGHT LEFT UP', {}),
    ('stat-100',        'Statistics: 100 values typed into List 1', '4', STAT100, {}),
    ('stat-100-calc',   '... 1-Variable on them, then back to the list', '4 ' + STAT100, 'NEXTTAB NEXTTAB PREVTAB PREVTAB UP UP UP DOWN DOWN', {}),
    ('stat-100-graph',  '... a histogram of them', '4 ' + STAT100, 'NEXTTAB OK 2', {}),
    ('theme',           'System > CG100+ > Theme: Dark picked, HOME, Calculate', '', THEME + ' OK RIGHT OK HOME 1 1 PLUS 2 EXE', {}),
    ('save-resume',     'off (SHIFT AC) with work in two apps, then on again where it was', '1 ' + EXES + ' HOME 5 ' + G + ' NEXTTAB OK HOME 1', 'SHIFT AC ON', {'store': 1}),
    ('idle-save',       'the 1.5 s idle save after typing', '1 ' + EXES, 'PAUSE=2000 1', {'store': 1}),
]

SIM = '../sim/build/sim'

def run(keys, env_extra, store=None):
    env = dict(os.environ, SIM_APP='os', SIM_COST='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_LOWER', 'SIM_SLOW', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_STORE', 'SIM_FULL'):
        env.pop(k, None)
    env.update(env_extra)
    if store: env['SIM_STORE'] = store
    p = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=600)
    rows = []
    for l in p.stderr.decode('latin1').splitlines():
        if not l.startswith('COST '): continue
        f = l.split()
        rows.append(dict(key=f[1], ins=int(f[2]), px=int(f[3]), changed=int(f[4]), glyphs=int(f[5]), measure=int(f[6]),
                         evals=int(f[7]), imgs=int(f[8]), frames=int(f[9]), copy=int(f[10]),
                         written=int(f[11]) if len(f) > 11 else 0, hash=f[12] if len(f) > 12 else ''))
    return p.returncode, rows

def one(seq, runs):
    name, what, lead, keys, extra = seq
    extra = dict(extra)
    use_store = extra.pop('store', 0)
    nk = len(keys.split())
    best = None
    for r in range(runs):
        with tempfile.TemporaryDirectory() as st:
            store = st if use_store else None
            if name == 'save-resume':           # the off: one run; the on: a second run in the same storage
                rc, rows = run((lead + ' ' + keys).strip(), extra, store)
                rc2, rows2 = run('RIGHT', extra, store)
                rows = rows[len(rows) - nk:] + rows2[:1]
                rows[-1]['key'] = '(resume)'
            else:
                rc, rows = run((lead + ' ' + keys).strip(), extra, store)
                if name == 'start-up': rows = rows[:1]
                else: rows = rows[len(rows) - nk:]
        if best is None: best = rows
        else:
            for b, x in zip(best, rows):
                if x['ins'] < b['ins']: b['ins'] = x['ins']
    return name, best

def total(rows, k): return sum(r[k] for r in rows)
def cost(r): return r['ins'] + r['copy']

def corpus():
    d = os.environ.get('NOV_DIR', os.path.expanduser('~/dev/cg100/critiques'))
    out = []
    for f in sorted(glob.glob(d + '/nov*/*.keys')):
        i = 0
        for l in open(f):
            l = l.strip()
            if not l or l.startswith('#'): continue
            out.append(('nov:%s#%d' % (os.path.relpath(f, d)[:-5], i), 'novice key file', '', l, {}))
            i += 1
    return out

def table(res, seqs):
    print('| sequence | keys | cost (M) | worst key (M) | frames | glyphs | evals | written B |')
    print('|---|---:|---:|---:|---:|---:|---:|---:|')
    for s in seqs:
        rows = res[s[0]]
        if not rows: print('| %s | - | the simulator stopped | | | | | |' % s[0]); continue
        w = max(rows, key=cost)
        print('| %s | %d | %.2f | %.2f %s | %d | %d | %d | %d |' % (s[0], len(rows), sum(map(cost, rows)) / 1e6, cost(w) / 1e6,
              w['key'], total(rows, 'frames'), total(rows, 'glyphs'), total(rows, 'evals'), total(rows, 'written')))

def main():
    global SIM
    a = sys.argv[1:]
    if '--same' in a:
        i = a.index('--same'); A, B = json.load(open(a[i + 1])), json.load(open(a[i + 2]))
        bad = n = 0
        for name in A:
            ra, rb = A[name], B.get(name)
            if rb is None or len(ra) != len(rb):
                print('DIFFERENT %s: %s keys against %s' % (name, len(ra), len(rb) if rb else '-')); bad += 1; continue
            for k, (x, y) in enumerate(zip(ra, rb)):
                n += 1
                if x['hash'] != y['hash']:
                    bad += 1
                    print('DIFFERENT %s key %d (%s)' % (name, k + 1, x['key']))
        print('perfbench --same: %d of %d screens the same' % (n - bad, n))
        sys.exit(1 if bad else 0)
    if '--compare' in a:
        i = a.index('--compare'); A, B = json.load(open(a[i + 1])), json.load(open(a[i + 2]))
        print('| sequence | before (M) | after (M) | after/before | frames before | after | worst key before (M) | after |')
        print('|---|---:|---:|---:|---:|---:|---:|---:|')
        ta = tb = 0
        for name in A:
            if name not in B or not A[name] or not B[name]: continue
            ca, cb = sum(map(cost, A[name])), sum(map(cost, B[name]))
            if name.startswith('nov:'): ta += ca; tb += cb; continue
            print('| %s | %.2f | %.2f | %d%% | %d | %d | %.2f | %.2f |' % (name, ca / 1e6, cb / 1e6, round(100 * cb / ca),
                  total(A[name], 'frames'), total(B[name], 'frames'), max(map(cost, A[name])) / 1e6, max(map(cost, B[name])) / 1e6))
        if ta: print('| all novice key files | %.1f | %.1f | %d%% | | | | |' % (ta / 1e6, tb / 1e6, round(100 * tb / ta)))
        return
    if '--sim' in a: SIM = a[a.index('--sim') + 1]
    runs = int(a[a.index('--runs') + 1]) if '--runs' in a else 3
    js = a[a.index('--json') + 1] if '--json' in a else None
    skip = {a[a.index(o) + 1] for o in ('--sim', '--runs', '--json') if o in a}
    words = [x for x in a if not x.startswith('--') and x not in skip]
    seqs = [s for s in SEQ if not words or any(w in s[0] for w in words)]
    if '--corpus' in a: seqs += corpus()
    with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) // 2)) as ex:
        res = dict(ex.map(lambda s: one(s, runs), seqs))
    table(res, [s for s in seqs if not s[0].startswith('nov:')])
    nov = [s for s in seqs if s[0].startswith('nov:')]
    if nov:
        allrows = [(s[0], r) for s in nov for r in res[s[0]]]
        print('\nnovice key files: %d sequences, %d keys, cost %.1fM, frames %d' % (len(nov), len(allrows),
              sum(cost(r) for _, r in allrows) / 1e6, sum(r['frames'] for _, r in allrows)))
        print('the 15 costliest keys:')
        for n, r in sorted(allrows, key=lambda x: -cost(x[1]))[:15]:
            print('  %-24s %-10s %8.2fM  frames %d evals %d' % (n, r['key'], cost(r) / 1e6, r['frames'], r['evals']))
    if js: json.dump(res, open(js, 'w'), indent=0)

main()
