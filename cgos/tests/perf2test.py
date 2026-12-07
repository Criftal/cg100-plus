#!/usr/bin/env python3
"""perf2test: Sayer's notes of 2 Dec (REPORT-perf2.md).
  1. Graph Solve: Intersection with exactly two graphs drawn goes straight to the first
     intersection (three or more: Select first/second graph, as before); the exact row of a trig
     result in Degree (Y=(sqrt 2)/2 at x=-315); leaving an app writes nothing before HOME is
     drawn (the pause save writes it: sim key IDLE).
  2. Fields: a long line scrolls sideways with Calculate's blue arrows and keeps its cursor in view
     (Trig Solve, Formula Solver, Casio's Solver line and coefficient cells); a fraction typed in a
     field makes its row taller (the rows under it move down, nothing is painted over them); a stored
     fraction is drawn in the small font in its row.
  3. Exact roots with + on: Equation > Solver (x=sqrt 2 in blue over the decimal), Calculate's SolveN
     (FORMAT: the decimals); + off as before.
Each screen's frame against perf2test_frames.txt (PNGs: tests/perf2_frames/ with --update).
    python3 tests/perf2test.py [-v] [--update]"""
import hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('PERF2_SIM', '../sim/build/sim')
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv

def run(keys, app, deg=True, vanilla=False, extra=None):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG'): env.pop(k, None)
    env['SIM_DEG' if deg else 'SIM_RAD'] = '1'
    if vanilla: env['SIM_VANILLA'] = '1'
    if extra: env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

GT, EQ, C = 'gt', 'equation', 'calc'
SC = 'SIN XTT RPAR EXE COS XTT RPAR EXE NEXTTAB 2 2 1 '              # sin and cos in the Trig preset
G3 = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE NEXTTAB OK '
TS = 'DOWN DOWN DOWN EXE '                                            # Equation > Trig Solve
LONG = 'SIN 2 XTT RPAR PLUS COS 3 XTT RPAR PLUS SIN 4 XTT RPAR PLUS COS 5 XTT RPAR PLUS SIN 6 XTT RPAR SHIFT LPAR 1 '
POLY, SOLV = 'DOWN EXE EXE ', 'DOWN DOWN EXE '
SN = 'CATALOG 2 5 '                                                   # Catalog > Function Analysis > SolveN
SCREENS = [
    # name, keys, app, vanilla
    ('isect two graphs: first', SC + 'TOOLS 2 4', GT, False),
    ('isect two graphs: RIGHT, exact Y in Degree', SC + 'TOOLS 2 4 RIGHT', GT, False),
    ('isect two graphs: OK coordinates', SC + 'TOOLS 2 4 OK', GT, False),
    ('isect three graphs asks', G3 + 'TOOLS 2 4', GT, False),
    ('isect three graphs second', G3 + 'TOOLS 2 4 OK', GT, False),
    ('integral intersection two graphs', SC + 'TOOLS 2 5 3', GT, False),
    ('root trig Degree', SC + 'TOOLS 2 1 OK', GT, False),
    ('root trig Degree RIGHT', SC + 'TOOLS 2 1 OK RIGHT', GT, False),
    ('isect two graphs + off', SC + 'TOOLS 2 4', GT, True),
    ('trig solve long typed', TS + LONG, EQ, False),
    ('trig solve long LEFT x12', TS + LONG + 'LEFT ' * 12, EQ, False),
    ('trig solve long to the start', TS + LONG + 'LEFT ' * 40, EQ, False),
    ('trig solve long DEL x5', TS + LONG + 'DEL ' * 5, EQ, False),
    ('trig solve long stored', TS + LONG + 'EXE', EQ, False),
    ('trig solve fraction typed', TS + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2', EQ, False),
    ('trig solve fraction RIGHT', TS + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 RIGHT', EQ, False),
    ('trig solve fraction stored', TS + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE', EQ, False),
    ('trig solve fraction edited again', TS + 'SIN XTT RPAR SHIFT LPAR 1 FRAC 2 EXE UP OK', EQ, False),
    ('trig solve CATALOG BACK', TS + 'SIN XTT RPAR CATALOG BACK', EQ, False),
    ('trig solve VARIABLE BACK', TS + 'SIN XTT RPAR VARIABLE BACK', EQ, False),
    ('trig solve power typed', TS + 'XTT SQUARE', EQ, False),
    ('formula solver fraction typed', 'TOOLS OK OK 1 FRAC 2', EQ, False),
    ('polynomial cell long', POLY + '1 2 3 4 5 6 7 8 9 0 PLUS 1 2 3 4 5 6 7 8 9 0 PLUS 1 2 3 4 5 6 7 8 9 0 PLUS 1 2 3', EQ, False),
    ('solver line long', SOLV + LONG, EQ, False),
    ('solver x2=2 exact', SOLV + 'XTT SQUARE SHIFT LPAR 2 EXE EXE EXE NEXTTAB', EQ, False),
    ('solver x2=2 + off', SOLV + 'XTT SQUARE SHIFT LPAR 2 EXE EXE EXE NEXTTAB', EQ, True),
    ('solver x2+x-1=0 exact', SOLV + 'XTT SQUARE PLUS XTT MINUS 1 SHIFT LPAR 0 EXE EXE EXE NEXTTAB', EQ, False),
    ('solver x2=9 whole', SOLV + 'XTT SQUARE SHIFT LPAR 9 EXE EXE EXE NEXTTAB', EQ, False),
    ('solver x2=9 + off', SOLV + 'XTT SQUARE SHIFT LPAR 9 EXE EXE EXE NEXTTAB', EQ, True),
    ('SolveN x2+x-1 exact', SN + 'XTT SQUARE PLUS XTT MINUS 1 EXE OK', C, False),
    ('SolveN x2+x-1 FORMAT', SN + 'XTT SQUARE PLUS XTT MINUS 1 EXE OK FORMAT', C, False),
    ('SolveN x2+x-1 FORMAT FORMAT', SN + 'XTT SQUARE PLUS XTT MINUS 1 EXE OK FORMAT FORMAT', C, False),
    ('SolveN x2+x-1 + off', SN + 'XTT SQUARE PLUS XTT MINUS 1 EXE OK', C, True),
    ('SolveN cubic no exact', SN + 'XTT POW 3 RIGHT MINUS 3 XTT PLUS 1 EXE OK', C, False),
]
HAS = [('isect two graphs: first', 'INTSECT'), ('isect three graphs asks', 'Select first graph'),
       ('isect three graphs second', 'Select second graph')]
LACKS = [('isect two graphs: first', 'Select first graph'), ('isect two graphs: first', 'Select second graph')]
# NOV0FIX3: + on, x^2=9 also says "Other roots: x=-3" under Rgt (no exact row for the whole root 3)
SAME = [('SolveN x2+x-1 exact', 'SolveN x2+x-1 FORMAT FORMAT')]
DIFF = [('solver x2=9 whole', 'solver x2=9 + off'), ('solver x2=2 exact', 'solver x2=2 + off'), ('SolveN x2+x-1 exact', 'SolveN x2+x-1 + off'),
        ('SolveN x2+x-1 exact', 'SolveN x2+x-1 FORMAT'), ('trig solve long typed', 'trig solve long to the start'),
        ('isect two graphs: first', 'isect two graphs + off')]       # (+ off: no exact row; no picking either, as the OS)

def final_text(err):
    """the words drawn after the last key"""
    parts = err.split('KEY ')
    return re.findall(r'TEXT \S+ \S+ (.*)', parts[-1]) if parts else []

def main():
    want = {}
    if os.path.exists('perf2test_frames.txt'):
        for l in open('perf2test_frames.txt'):
            n, _, h = l.rstrip('\n').rpartition(' ')
            want[n] = h
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        res = list(ex.map(lambda s: run(s[1], s[2], vanilla=s[3]), SCREENS))
    ok = tot = 0
    def check(good, what):
        nonlocal ok, tot
        tot += 1
        if good: ok += 1
        else: print('FAIL', what)
    for (name, *_), (h, png, err) in zip(SCREENS, res):
        if UPDATE:
            os.makedirs('perf2_frames', exist_ok=True)
            import io
            from PIL import Image
            Image.open(io.BytesIO(png)).save('perf2_frames/%s.png' % name.replace(' ', '-').replace(':', '').replace(',', ''))
        elif VERB or want.get(name) != h: print('%-48s %s' % (name, 'ok' if want.get(name) == h else 'DIFFERS ' + h))
        check(UPDATE or want.get(name) == h, 'frame: %s' % name)
    by = {s[0]: r for s, r in zip(SCREENS, res)}
    for n, s in HAS: check(any(s in t for t in final_text(by[n][2])), 'text: %s: %r' % (n, s))
    for n, s in LACKS: check(not any(s in t for t in final_text(by[n][2])), 'drawn: %s: %r' % (n, s))
    for a, b in SAME: check(by[a][0] == by[b][0], 'not the same: %s / %s' % (a, b))
    for a, b in DIFF: check(by[a][0] != by[b][0], 'the same: %s / %s' % (a, b))
    # leaving an app: no bytes written before HOME is drawn; the pause (IDLE) writes them
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        _, _, err = run('1 1 PLUS 2 EXE HOME IDLE 5', 'os', extra={'SIM_STORE': d, 'SIM_COST': '1'})
        rows = [l.split() for l in err.splitlines() if l.startswith('COST ')]
        home = [r for r in rows if r[1] == 'HOME']
        check(home and int(home[-1][11]) == 0, 'HOME wrote %s bytes before it was drawn' % (home[-1][11] if home else '?'))
        check(int(rows[-1][11]) > 0 and os.path.exists(os.path.join(d, 'CG100P.VAR')), 'the pause after HOME did not save')
    if UPDATE:
        with open('perf2test_frames.txt', 'w') as f:
            for (name, *_), (h, *_r) in zip(SCREENS, res): f.write('%s %s\n' % (name, h))
    print('perf2test: passed %d of %d' % (ok, tot))

main()
