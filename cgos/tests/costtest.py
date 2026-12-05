#!/usr/bin/env python3
"""Cost per key press (the simulator's SIM_COST=1 counter, sim/sim.c).

    tests/costtest.py            replay every sequence, print the table, compare with costtest_baseline.txt
    tests/costtest.py gt-tools   only the sequences whose name has the word
    tests/costtest.py --update   write the baseline (after looking at the table)
    tests/costtest.py --check    every prefix of every sequence drawn twice, with and without the
                                 kept pictures (SIM_SLOW=1 = redraw everything on every key): the
                                 two frames must be the same pixel for pixel
    tests/costtest.py --fuzz N   N random key sequences in every app, compared the same way
                                 (FUZZ_SEED=word for other sequences; SIM_FULL=1 for Full Screen)
    tests/costtest.py --shots D  the last frame of every sequence as D/<name>.png

A sequence is: name, app (SIM_APP), keys typed first (not printed), keys measured.
cost = this PC's instructions between taking the key and asking for the next one,
plus one per pixel copied from a kept picture. evals = lines evaluated (a graph
plot is some hundreds), glyphs = characters drawn, changed = pixels that differ
on the screen afterwards, frames = dupdate calls.
A key FAILS when its cost is more than 15% (and 30000) over the baseline."""
import os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')     # (COST_SIM: a sanitizer build, for --fuzz)
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE'
GR = G + ' NEXTTAB OK'
ST = '1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE 9 EXE 1 0 EXE 1 1 EXE 1 2 EXE'
CA = '1 PLUS 2 EXE 3 FRAC 4 RIGHT PLUS 5 EXE SQRT 8 EXE 2 POW 1 0 EXE 7 MUL 8 EXE 9 DIV 4 EXE'
TG = 'SIN XTT RPAR EXE COS XTT RPAR EXE TAN XTT RPAR EXE'           # PERF2: trig graphs (Degree: costtest has no SIM_RAD)
SC = 'SIN XTT RPAR EXE COS XTT RPAR EXE NEXTTAB 2 2 1'                  # sin and cos drawn in the Trig preset
TS = 'DOWN DOWN DOWN EXE'                                               # Equation > Trig Solve
SEQ = [
    ('gt-func',          'gt', G, 'DOWN UP UP TOOLS DOWN DOWN UP OK DOWN BACK BACK SETTINGS DOWN DOWN DOWN DOWN DOWN DOWN UP OK DOWN BACK BACK'),
    ('gt-func-catalog',  'gt', G, 'CATALOG DOWN DOWN OK DOWN DOWN BACK BACK VARIABLE DOWN DOWN BACK'),
    ('gt-viewwindow',    'gt', G, 'NEXTTAB DOWN DOWN DOWN UP OK ALPHA ALPHA SHIFT SHIFT 5 EXE DOWN DOWN DOWN DOWN UP UP UP UP UP OK DOWN DOWN BACK BACK'),
    ('gt-graph-first',   'gt', G, 'NEXTTAB OK'),
    ('gt-tools',         'gt', GR, 'TOOLS DOWN DOWN DOWN DOWN DOWN DOWN UP UP UP UP UP OK DOWN DOWN DOWN DOWN DOWN BACK BACK'),
    ('gt-tools-zoom',    'gt', GR, 'TOOLS 5 DOWN DOWN DOWN DOWN DOWN DOWN UP BACK 6 DOWN DOWN DOWN DOWN DOWN DOWN BACK BACK'),
    ('gt-tools-vwin',    'gt', GR, 'TOOLS 1 DOWN DOWN OK 7 EXE DOWN DOWN BACK'),
    ('gt-linear',        'gt', G, 'DOWN TOOLS 2 DOWN UP OK 1 EXE 2 EXE DOWN UP BACK'),            # GT4: Linear Equation
    ('gt-twg',           'gt', G, 'SETTINGS 2 BACK PREVTAB TOOLS DOWN BACK DOWN TOOLS 1 TOOLS 2 DOWN UP BACK TOOLS 1 DOWN'),   # GT4: Table with Graph
    ('gt-family-trace',  'gt', 'XTT SQUARE COMMA SHIFT 4 0 COMMA 2 SHIFT 5 EXE ALPHA XTT XTT SQUARE COMMA SHIFT 4 ALPHA XTT SHIFT LPAR 1 COMMA 2 COMMA 3 SHIFT 5 EXE NEXTTAB OK', 'TOOLS 3 RIGHT RIGHT DOWN DOWN DOWN LEFT UP'),   # GT4
    ('gt-graph-settings','gt', GR, 'SETTINGS DOWN DOWN DOWN DOWN DOWN DOWN DOWN UP OK DOWN BACK BACK'),
    ('gt-trace',         'gt', GR, 'TOOLS 3 RIGHT RIGHT RIGHT LEFT UP DOWN OK RIGHT BACK'),
    ('gt-gsolve',        'gt', GR, 'TOOLS 2 1 DOWN UP OK RIGHT LEFT OK BACK TOOLS 2 4 OK OK RIGHT BACK'),
    ('gt-sketch',        'gt', GR, 'TOOLS 6 2 RIGHT RIGHT LEFT OK BACK'),
    ('gt-pan',           'gt', GR, 'RIGHT RIGHT UP LEFT DOWN TOOLS 7 RIGHT RIGHT UP OK RIGHT RIGHT UP OK BACK'),
    ('gt-zoom',          'gt', GR, 'TOOLS 5 3 OK TOOLS 5 4 OK TOOLS 5 1'),
    ('gt-table',         'gt', G + ' NEXTTAB OK NEXTTAB', 'DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN RIGHT RIGHT LEFT UP TOOLS DOWN DOWN UP BACK'),
    ('stat-trace',       'stat', "RIGHT LEFT 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE RIGHT 2 EXE 4 EXE 5 EXE 4 EXE 5 EXE 7 EXE 8 EXE 9 EXE LEFT UP UP UP UP UP UP UP UP NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2", 'RIGHT RIGHT RIGHT LEFT UP DOWN BACK RIGHT PLUS MINUS'),   # ST3: a Trace step does not plot the graph again
    ('stat-reggraph',    'stat', "RIGHT LEFT 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE RIGHT 2 EXE 4 EXE 5 EXE 4 EXE 5 EXE 7 EXE 8 EXE 9 EXE LEFT UP UP UP UP UP UP UP UP NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB", 'TOOLS DOWN DOWN UP BACK TOOLS 1 DOWN UP BACK BACK PREVTAB TOOLS DOWN UP BACK'),   # ST3: the Regression Graph tab's Tools
    ('stat-notes',       'stat', "RIGHT LEFT 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE LEFT UP UP UP UP UP UP UP UP", 'TOOLS UP DOWN BACK TOOLS 8 5 DOWN DOWN UP PGDOWN BACK'),   # STW1: List Editor Tools > Sampling > Design
    ('dist-notes',       'dist', "OK", 'TOOLS DOWN UP BACK TOOLS 2 DOWN UP BACK'),   # STW1: Distribution Tools > Conditions
    ('stat-list',        'stat', ST, 'UP UP UP UP UP UP UP UP UP DOWN DOWN RIGHT LEFT TOOLS DOWN DOWN DOWN UP OK DOWN DOWN BACK BACK SETTINGS DOWN DOWN DOWN DOWN DOWN DOWN BACK'),
    ('dist',             'dist', '', 'DOWN DOWN RIGHT LEFT UP SETTINGS DOWN DOWN BACK OK DOWN DOWN UP TOOLS DOWN BACK'),
    ('equation',         'equation', '', 'DOWN DOWN UP OK DOWN UP BACK TOOLS DOWN DOWN UP OK DOWN DOWN DOWN DOWN DOWN DOWN UP BACK BACK'),
    ('formula-solver',   'equation', 'TOOLS OK OK', 'DOWN DOWN UP TOOLS DOWN DOWN UP BACK'),
    ('free-body',        'equation', 'TOOLS OK UP OK', 'DOWN UP TOOLS DOWN DOWN DOWN UP BACK'),
    ('calc-history',     'calc', CA, 'UP UP UP UP UP DOWN DOWN DOWN 1 2 3 DEL LEFT RIGHT'),
    ('calc-primefactor', 'calc', '2 2 3 0 9 2 8 7 0 EXE', 'TOOLS 4 RIGHT RIGHT LEFT BACK'),     # HIST1: Tools > Prime Factorization
    ('calc-menus',       'calc', CA, 'TOOLS DOWN DOWN UP BACK FORMAT DOWN DOWN UP BACK SETTINGS DOWN DOWN DOWN DOWN DOWN DOWN UP OK DOWN DOWN BACK BACK'),
    ('calc-catalog',     'calc', CA, 'CATALOG DOWN DOWN DOWN DOWN DOWN DOWN UP OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN UP BACK BACK'),
    ('calc-variable',    'calc', CA, 'VARIABLE DOWN DOWN DOWN RIGHT RIGHT LEFT UP BACK'),
    ('matrix',           'calc', 'NEXTTAB NEXTTAB', 'DOWN UP OK DOWN DOWN UP OK 3 DEL 4 SHIFT SHIFT EXE DOWN DOWN OK DOWN RIGHT TOOLS DOWN BACK BACK'),
    ('recur',            'recur', '', 'DOWN DOWN UP TOOLS DOWN DOWN UP BACK SETTINGS DOWN DOWN UP BACK'),
    ('numineq',          'numineq', '', 'DOWN DOWN UP OK DOWN UP BACK'),
    ('home',             'home', '', 'RIGHT RIGHT DOWN DOWN LEFT UP DOWN DOWN DOWN DOWN UP PGDOWN PGDOWN PGUP TOOLS DOWN UP BACK RIGHT'),
    ('system',           'sys', '', 'DOWN DOWN DOWN UP OK DOWN DOWN BACK'),
    # PERF2: Sayer's 2 Dec notes (trig graphs, Graph Solve on trig curves, opening and leaving apps)
    ('trig-plot',        'gt', TG, 'NEXTTAB OK'),
    ('trig-view',        'gt', TG, 'NEXTTAB 2 2 1'),
    ('trig-isect',       'gt', SC, 'TOOLS 2 4 RIGHT RIGHT LEFT BACK'),      # two graphs: no picking (PERF2; main: 4 OK OK)
    ('trig-root',        'gt', SC, 'TOOLS 2 1 OK RIGHT RIGHT LEFT BACK'),
    ('trig-solve',       'equation', TS, 'SIN 2 XTT RPAR SHIFT LPAR COS XTT RPAR EXE NEXTTAB TOOLS BACK PREVTAB'),
    ('os-calc',          'os', '1 ' + CA, 'HOME 1 HOME'),
    ('os-equation',      'os', '2', 'HOME 2 HOME'),
    ('os-dist',          'os', '3', 'HOME 3 HOME'),
    ('os-stat',          'os', '4 ' + ST, 'HOME 4 HOME'),
    ('os-gt',            'os', '5 ' + GR, 'HOME 5 HOME'),
    ('os-gt-trig',       'os', '5 ' + SC, 'HOME 5 HOME'),
    ('os-numineq',       'os', '6', 'HOME 6 HOME'),
    ('os-recur',         'os', '7', 'HOME 7 HOME'),
    ('os-sys',           'os', 'SIN', 'HOME SIN HOME'),
]

def run(app, keys, extra=None):
    env = dict(os.environ, SIM_APP=app, SIM_COST='1')
    env.pop('SIM_VANILLA', None)
    if extra: env.update(extra)
    p = subprocess.run([SIM] + keys, env=env, capture_output=True)
    rows = [l.split() for l in p.stderr.decode().splitlines() if l.startswith('COST ')]
    return p.stdout, rows

def fuzz(n):
    """n random key sequences per app: the last frame with the kept pictures and
    with SIM_SLOW=1 must be the same (and the simulator must end the same way)"""
    import random
    from concurrent.futures import ThreadPoolExecutor
    pool = ('UP DOWN LEFT RIGHT OK BACK ' * 6 + 'TOOLS SETTINGS CATALOG VARIABLE FORMAT ' * 3 + 'TOOLS ' * 4 +
            'EXE AC DEL ALPHA SHIFT NEXTTAB PREVTAB PGUP PGDOWN 1 2 3 4 5 6 7 8 9 0 DOT MINUS PLUS XTT '
            'SQUARE FRAC SIN LPAR RPAR').split()
    starts = [('gt', GR), ('gt', G), ('gt', G + ' NEXTTAB OK NEXTTAB'), ('gt', GR + ' TOOLS 3'), ('gt', GR + ' TOOLS 2'),
              ('gt', GR + ' TOOLS 6'), ('calc', CA), ('stat', ST), ('dist', ''), ('equation', ''),
              ('equation', 'TOOLS OK OK'), ('equation', 'TOOLS OK UP OK'), ('recur', ''), ('calc', 'NEXTTAB NEXTTAB'), ('calc', 'NEXTTAB'), ('numineq', ''),
              ('home', ''), ('sys', '')]
    jobs = []
    for app, setup in starts:
        rnd = random.Random(app + setup + os.environ.get('FUZZ_SEED', ''))
        for i in range(n):
            jobs.append((app, setup.split() + [rnd.choice(pool) for _ in range(rnd.randint(3, 30))]))
    def one(job):
        app, keys = job
        res = []
        for slow in (None, {'SIM_SLOW': '1'}):
            env = dict(os.environ, SIM_APP=app)
            env.pop('SIM_VANILLA', None)
            if slow: env.update(slow)
            try:
                p = subprocess.run([SIM] + keys, env=env, capture_output=True, timeout=60)
                res.append((p.returncode, p.stdout))
            except subprocess.TimeoutExpired:
                res.append(('timeout', b''))
        return job, res[0] == res[1], res[0][0]
    bad = odd = 0
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        for (app, keys), same, rc in ex.map(one, jobs):
            if rc != 0:
                odd += 1
                print('NO FRAME (%s, both ways) SIM_APP=%s %s' % (rc, app, ' '.join(keys)))
            if not same:
                bad += 1
                print('DIFFERENT SIM_APP=%s %s' % (app, ' '.join(keys)))
    print('costtest --fuzz: %d of %d the same (%d ended without a frame, both ways)' % (len(jobs) - bad, len(jobs), odd))
    sys.exit(1 if bad else 0)

def main():
    args = sys.argv[1:]
    if '--fuzz' in args: fuzz(int(args[args.index('--fuzz') + 1]))
    update = '--update' in args
    check = '--check' in args
    shots = args[args.index('--shots') + 1] if '--shots' in args else None
    words = [a for a in args if not a.startswith('--') and a != shots]
    base = {}
    if os.path.exists('costtest_baseline.txt'):
        for l in open('costtest_baseline.txt'):
            f = l.split()
            if len(f) == 3: base[(f[0], f[1])] = int(f[2])
    out, bad, differ, total = [], 0, 0, 0
    for name, app, setup, keys in SEQ:
        if words and not any(w in name for w in words): continue
        setup, keys = setup.split(), keys.split()
        frame, rows = run(app, setup + keys)
        rows = rows[len(rows) - len(keys):]
        if len(rows) != len(keys):
            print('%s: the simulator stopped early' % name); bad += 1; continue
        if shots:
            from PIL import Image
            import io
            os.makedirs(shots, exist_ok=True)
            Image.open(io.BytesIO(frame)).save('%s/%s.png' % (shots, name))
        if check:
            for i in range(len(keys) + 1):
                a, _ = run(app, setup + keys[:i])
                b, _ = run(app, setup + keys[:i], {'SIM_SLOW': '1'})
                total += 1
                if a != b:
                    differ += 1
                    print('DIFFERENT %s after %s' % (name, ' '.join(keys[:i][-6:])))
            continue
        print('%s  (SIM_APP=%s, after: %s)' % (name, app, ' '.join(setup) or '-'))
        print('  %3s %-8s %10s %6s %6s %7s %6s %7s %7s' % ('', 'key', 'cost', 'evals', 'glyphs', 'changed', 'frames', 'written', 'base'))
        for i, (k, r) in enumerate(zip(keys, rows)):
            ins, px, changed, glyph, meas, ev, img, frames, copy = [int(x) for x in r[2:11]]
            wrote = int(r[11]) if len(r) > 11 else 0      # PERF2: bytes written to storage (a flash write on the calculator)
            cost = ins + copy
            key = (name, '%d:%s' % (i + 1, k))
            b = base.get(key)
            flag = ''
            if b is not None and cost > b * 1.15 and cost > b + 30000: flag = '  SLOWER'; bad += 1
            if frames > 1: flag += '  %d frames' % frames
            print('  %3d %-8s %10d %6d %6d %7d %6d %7d %7s%s' % (i + 1, k, cost, ev, glyph, changed, frames, wrote, b if b is not None else '-', flag))
            out.append('%s %s %d' % (key[0], key[1], cost))
    if check:
        print('costtest --check: %d of %d frames the same' % (total - differ, total))
        sys.exit(1 if differ else 0)
    if update:
        open('costtest_baseline.txt', 'w').write('\n'.join(out) + '\n')
        print('baseline written: %d keys' % len(out))
    else:
        print('costtest: %d keys, %d slower than the baseline' % (len(out), bad))
    sys.exit(1 if bad else 0)

main()
