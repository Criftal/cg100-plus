#!/usr/bin/env python3
"""Popup titles two and three levels deep ("Tools > Graph Solve"), in every app that has them.

The calculator once showed rubbish for the first part ("FAFFGF!"$R > Graph Solve"): popup.c cut it
out with snprintf's "%.*s", and the calculator's libc (fxlibc) has no '*' in printf. The simulator's
printf now refuses a star the same way (sim/fxprintf.h), so this fails here as it did there.

Each case: an app, keys, and what the title row must say. The text is read from what is really drawn
(SIM_TEXTLOG=1: the strings given to os_text at the title's y, left to right, after the last key),
not from the string the caller passed. Also: no printf format with a '*' anywhere in src/ or lib/,
and none met while the keys ran.

    tests/titletest.py [word ...] [-v]      (-v: every title)      COST_SIM=path: another build
"""
import os, re, subprocess, sys, glob
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE '           # one function, cursor back on the Function tab
GRAPH = G + 'NEXTTAB OK '                           # its graph
INT = r'\xe6\xbbd\x90'                              # the integral sign, d, x
TEN = r'\xa910\xe6\xe9 Key'                         # the x10^ key
# app, keys, title, CG100+ extras on (not SIM_VANILLA)
CASES = [
    ('gt', GRAPH + 'TOOLS', 'Tools', 0),
    ('gt', GRAPH + 'TOOLS 2', 'Tools > Graph Solve', 0),
    ('gt', GRAPH + 'TOOLS 2 5', 'Tools > Graph Solve > ' + INT, 0),
    ('gt', GRAPH + 'TOOLS 5', 'Tools > Zoom', 0),
    ('gt', GRAPH + 'TOOLS 2 BACK 5', 'Tools > Zoom', 0),
    ('gt', GRAPH + 'SETTINGS 1', 'Settings > Angle', 0),
    ('gt', G + 'UP TOOLS 2', 'Tools > Change Symbol', 0),
    ('gt', G + 'UP TOOLS 3', 'Tools > Line Style', 0),
    ('gt', G + 'UP TOOLS 4', 'Tools > Line Color', 0),
    ('gt', G + 'UP TOOLS 5', 'Tools > Built-In Function', 0),
    ('gt', G + 'SETTINGS 1', 'Settings > Angle', 0),
    ('calc', 'CATALOG 2', 'Catalog > Function Analysis', 0),
    ('calc', 'CATALOG 3', 'Catalog > Probability', 0),
    ('calc', 'CATALOG 8', 'Catalog > Hyperbolic Calc', 0),
    ('calc', 'CATALOG 9', 'Catalog > Variable Data', 0),
    ('calc', 'CATALOG 9 1', r'\xe5\x94 > Variable Data > Statistics', 0),     # (too wide: dots in front)
    ('calc', 'SETTINGS 1', 'Settings > Angle', 0),
    ('calc', 'SETTINGS 2', 'Settings > Complex Mode', 0),
    ('calc', 'SETTINGS 3', 'Settings > Display', 0),
    ('calc', 'SETTINGS 3 1', 'Settings > Display > Fix', 0),
    ('calc', 'NEXTTAB NEXTTAB OK 2 EXE 2 EXE OK TOOLS 1', 'Tools > Row Operation', 0),
    ('equation', 'SETTINGS 1', 'Settings > Angle', 0),
    ('equation', 'SETTINGS 2', 'Settings > Complex Mode', 0),
    ('equation', 'SETTINGS 3', 'Settings > Display', 0),
    ('equation', 'SETTINGS 3 1', 'Settings > Display > Fix', 0),
    ('equation', 'TOOLS', 'Formula Solver', 1),
    ('equation', 'TOOLS 1', 'Formula Solver > Mechanics', 1),
    ('equation', 'TOOLS 2', 'Formula Solver > Normal', 1),
    ('equation', 'TOOLS 3', 'Formula Solver > Pure', 1),
    ('equation', 'TOOLS 4', 'Formula Solver > Further', 1),
    ('stat', 'TOOLS 1', 'Tools > Sort/Jump', 0),
    ('stat', 'TOOLS 3', 'Tools > Delete', 0),
    ('stat', 'SETTINGS 1', 'Settings > Angle', 0),
    ('stat', 'SETTINGS 2', 'Settings > View Window', 0),
    ('stat', 'SETTINGS 3', 'Settings > Q1Q3 Type', 0),
    ('dist', 'SETTINGS 1', 'Settings > Angle', 0),
    ('dist', 'SETTINGS 2', 'Settings > Grid', 0),
    ('dist', 'SETTINGS 3', 'Settings > Axes', 0),
    ('recur', 'TOOLS 1', 'Tools > Delete', 0),
]

def title(app, keys, extras):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1')
    env.pop('SIM_VANILLA', None)
    if not extras: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=60)
    log = r.stderr.decode('latin-1')
    star = [l for l in log.splitlines() if l.startswith('SIM:')]
    last = log[log.rfind('\nKEY ') + 1:] if '\nKEY ' in log else log
    parts = sorted((int(m.group(1)), m.group(2)) for m in re.finditer(r'^TEXT (-?\d+) 45 (.*)$', last, re.M))
    return ' > '.join(p[1] for p in parts), star

def stars():
    """printf formats with a '*' in the sources (string literals only)"""
    found = []
    for f in sorted(glob.glob('../src/*.[ch]') + glob.glob('../../lib/*.[ch]')):
        for n, line in enumerate(open(f, errors='replace'), 1):
            for lit in re.findall(r'"((?:[^"\\]|\\.)*)"', line):
                if re.search(r'%[-+ #0-9.]*\*[-+ #0-9.*hlzjtL]*[a-zA-Z]', lit.replace('%%', '')) and re.search(r'printf\s*\(', line):
                    found.append('%s:%d: %s' % (f, n, line.strip()))
    return found

words = [a for a in sys.argv[1:] if a != '-v']
verbose = '-v' in sys.argv
good = tot = 0
for app, keys, want, extras in CASES:
    if words and not any(w in app + ' ' + keys + ' ' + want for w in words): continue
    got, star = title(app, keys, extras)
    ok = got == want and not star
    tot += 1; good += ok
    if verbose or not ok:
        print('%-4s %-8s %-60s %s' % ('ok' if ok else 'FAIL', app, keys[-60:], got if ok else 'title "%s", should be "%s"' % (got, want)))
        for l in star: print('     ' + l)
if not words:
    s = stars()
    tot += 1; good += not s
    for l in s: print('FAIL a printf format with a star (not in the calculator\'s libc): ' + l)
print('titletest passed %d of %d' % (good, tot))
sys.exit(good != tot)
