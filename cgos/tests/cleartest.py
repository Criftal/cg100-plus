#!/usr/bin/env python3
"""cleartest: what Graph&Table's Explore (CG100+, G3; src/gt_clear.c) did, now on the normal Graph tab.

EZ2 (Sayer, 7 Dec: "whats the actual point of explore mode, i'd remove it"): Explore is gone. Each of its
old views (23) is now a check of the route that does that job (REPORT-ez2.md lists them):
  - moving: holding an arrow pans (gt_graph_key; OS 02.20's repeat, 500 ms then every 50 ms), each
    repeat's frame the quick one (y_curve's kept values), the exact one when it is let go; with + on
    the steps grow (36, 72, 144 dots) the longer it is held. A held pan ends on the very frame the
    same number of single presses gives, and a quick frame mid-hold is that frame too;
  - + and - zoom (Casio's keys, unchanged);
  - the points (roots, turning points, crossings, y-intercept) with exact values: Graph Solve;
    their Working (Explore's FORMAT): TOOLS > Show Working on a Graph Solve result (+ on);
  - Trace: Tools > Trace (a held arrow repeats there too).
The simulator's "RIGHT:1500" is RIGHT held 1.5 s; "RIGHT:600+" is still held when the script ends.

    tests/cleartest.py [word ...]       the checks whose name has a word
"""
import hashlib, os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
GR = ' NEXTTAB OK'
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE'
Q2 = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE 2 XTT PLUS 1 EXE'            # a parabola and a line
RAT = 'FRAC 1 DOWN XTT MINUS 1 RIGHT EXE TAN XTT RPAR EXE'
ROOT = 'SQRT XTT RIGHT EXE XTT POW 3 RIGHT MINUS 3 XTT EXE'
CAP = 'MINUS XTT SQUARE PLUS 4 XTT EXE'                                # -x^2+4x: a maximum at (2, 4)
words = [a for a in sys.argv[1:] if not a.startswith('-')]

def run(keys, env=None, vanilla=False):
    e = dict(os.environ, SIM_APP='gt', SIM_TEXTLOG='1')
    e.pop('SIM_VANILLA', None)
    if vanilla: e['SIM_VANILLA'] = '1'
    if env: e.update(env)
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True)
    return p.stdout, p.stderr.decode('latin-1').splitlines(), p.returncode

def frame(keys, env=None, vanilla=False): return hashlib.md5(run(keys, env, vanilla)[0]).hexdigest()
def texts(keys, env=None, vanilla=False): return [l for l in run(keys, env, vanilla)[1] if l.startswith(('TEXT ', 'WORK'))]
def has(lines, s): return any(s in l for l in lines)

passed = total = 0
def check(name, ok, what):
    global passed, total
    if words and not any(w in name for w in words): return
    total += 1
    passed += bool(ok)
    print('%s %-14s %s' % ('ok  ' if ok else 'FAIL', name, what))

def same(name, held, presses, what, env=None, vanilla=False, f=G):
    a, b = frame(f + GR + ' ' + held, env, vanilla), frame(f + GR + ' ' + presses, env, vanilla)
    check(name, a == b, what)

def tools_rows(keys, env=None):
    t = texts(keys, env)
    i = max(j for j, l in enumerate(t) if l.endswith(' Tools')) if has(t, ' Tools') else -1
    return [l.split(' ', 3)[3] for l in t[i + 1:] if l.startswith('TEXT 67 ')]

N = lambda k, n: ' '.join([k] * n)

# 1-2. no Explore in the Graph tab's Tools (+ on), in the window and in Full Screen
def all_tools(env=None):      # the popup shows 5 rows: its top, then UP from the top (the last ones)
    a, b = tools_rows(G + GR + ' TOOLS', env), tools_rows(G + GR + ' TOOLS UP', env)
    return a + [r for r in b if r not in a], b[-1] if b else ''
rows, last = all_tools()
check('first', len(rows) == 7 and 'Explore' not in rows and last == 'Pan', "Tools: Casio's 7 rows, Pan last, no Explore: %s" % rows)
rows, last = all_tools({'SIM_FULL': '1'})
check('first-full', len(rows) == 7 and 'Explore' not in rows and last == 'Pan', 'Full Screen: no Explore either: %s' % rows)
# 3-5, 8. a held pan: the frame the same number of presses gives; a quick frame mid-hold is that frame
same('pan-right', 'RIGHT:600+', N('RIGHT', 4), 'RIGHT held 0.6 s, still held: its quick frame is 4 presses\' frame', vanilla=True)
same('pan-around', 'LEFT:550 UP:1000+', N('LEFT', 3) + ' ' + N('UP', 12), 'LEFT then UP held: the quick frame is 3 + 12 presses\'', vanilla=True)
same('axis-off', 'UP:600 RIGHT:1100', N('UP', 4) + ' ' + N('RIGHT', 14), 'held past the axes: the exact frame of 4 UP + 14 RIGHT presses', vanilla=True)
same('zoom-pan', 'PLUS RIGHT:600+', 'PLUS ' + N('RIGHT', 4), 'zoomed in, then RIGHT held: the frame of 4 presses', vanilla=True)
# 6-7. + and - zoom (Casio's keys): in and back out is the frame it started from
check('zoom-in', frame(G + GR + ' PLUS') != frame(G + GR) and frame(G + GR + ' PLUS') == frame(G + GR + ' TOOLS 5 3 OK'),
      '+ zooms in: the picture of Tools > Zoom > Zoom In')
check('zoom-out', frame(G + GR + ' MINUS') != frame(G + GR) and frame(G + GR + ' MINUS') == frame(G + GR + ' TOOLS 5 4 OK'),
      '- zooms out: the picture of Tools > Zoom > Zoom Out')
# 9-12. the points: Graph Solve
t = texts(G + GR + ' TOOLS 2 1 OK')
check('points', has(t, 'ROOT') and has(t, 'X=\\x871') and has(t, 'Y=0'), 'Graph Solve > Root: x=-1, y=0')
t = texts(G + GR + ' TOOLS 2 1 OK RIGHT')
check('points-step', has(t, ' X=3') and has(t, 'Y=0'), 'RIGHT: the next root, x=3')
t = texts(G + GR + ' TOOLS 2 3 OK')
check('points-walk', has(t, 'MIN') and has(t, ' X=1') and has(t, 'Y=\\x874'), 'Minimum: (1, -4)')
t = texts(Q2 + GR + ' TOOLS 2 4')
check('points-zoom', has(t, 'INTSECT') and any(l.startswith('TEXT') and 'X=2-2\\x86' in l for l in t), 'Intersection of two graphs: x=2-2\u221a2 exactly (blue)')
# 13-14. Trace
t = texts(G + GR + ' TOOLS 3 RIGHT RIGHT RIGHT')
check('trace', has(t, 'X=') and has(t, 'Y='), 'Tools > Trace from the graph: X= and Y= as Casio')
a, b = frame(G + GR + ' TOOLS 3 RIGHT:1000'), frame(G + GR + ' TOOLS 3 ' + N('RIGHT', 12))
check('trace-edge', a == b, 'RIGHT held 1 s in Trace: 12 steps, as 12 presses')
# 15-21. the Working (Explore's FORMAT): TOOLS > Show Working on a result (+ on)
def work(keys, env=None): return [l.split(' ', 1)[1] if ' ' in l else '' for l in texts(keys + ' TOOLS OK', env) if l.startswith('WORK ')]
w = work(G + GR + ' TOOLS 2 1 OK')
check('working', 'y=0: \\x90\\xe5\\xc2-2\\x90-3=0' in w and 'Factorise: (\\x90+1)(\\x90-3)=0' in w and 'x=\\x871' in w,
      'Root: y=0, factorised, x=-1: %s' % w)
w = work(G + GR + ' TOOLS 2 3 OK')
check('asymptotes', 'dy/dx=2\\x90-2' in w and 'x=1' in w and any('>0: minimum' in l for l in w), 'Minimum: dy/dx=0, x=1, d2y/dx2>0: %s' % w)
w = work(Q2 + GR + ' TOOLS 2 4')
check('asymptotes-z', any(l.startswith('Equal y:') for l in w) and 'Quadratic formula' in w and 'b\\xe5\\xc2-4ac=32' in w and 'x=2-2\\x86(2)' in w,
      'Intersection: equal y, the formula, b2-4ac=32, x=2-2\u221a2: %s' % w)
w = work(ROOT + GR + ' TOOLS 2 1 DOWN OK RIGHT')
check('ends', any(l.startswith('Factorise:') for l in w) and 'x=0' in w, 'x^3-3x: factorised, x=0: %s' % w)
w = work('SIN XTT RPAR EXE COS XTT RPAR EXE' + GR + ' MINUS MINUS MINUS TOOLS 2 4', {'SIM_DEG': '1'})
check('degrees', any(l.startswith('Equal y:') for l in w) and 'x=45' in w, 'sin x = cos x in Degree: x=45: %s' % w)
w = work('2 XTT PLUS 1 EXE' + GR + ' TOOLS 2 1 OK')
check('one-line', any(l.startswith('y=0:') for l in w) and 'x=\\x87(1)\\xb9(2)' in w, '2x+1: y=0 and x=-1/2: %s' % w)
w = work(CAP + GR + ' TOOLS 2 2 OK')
check('letter', any('<0: maximum' in l for l in w) and 'x=2' in w and 'y=4' in w, '-x^2+4x: maximum (2, 4), d2y/dx2<0: %s' % w)
# 22-23. after a held pan the other keys are as before
t = texts(G + GR + ' RIGHT:700 BACK')
check('back', has(t, 'Y1') or has(t, '\\xe6\\xf11'), 'BACK after a held pan: the Function tab')
t = texts(G + GR + ' RIGHT:700 TOOLS 3 RIGHT RIGHT')
check('back-trace', has(t, 'X=') and has(t, 'Y='), 'Trace after a held pan')
# 24. the help says nothing of Explore
t = texts('SHIFT TOOLS ' + N('RIGHT', 6), {'SIM_APP': 'calc'})
check('help', not has(t, 'Explore') and has(t, 'Show Working'), 'the help: no Explore, Graph Solve\'s Show Working')
# 25-26. + off: Casio's own (no Show Working, 36-dot steps however long it is held)
t = texts(G + GR + ' TOOLS 2 1 OK TOOLS', vanilla=True)
check('vanilla-tools', not has(t, 'Show Working'), '+ off: TOOLS on a result shows no Show Working')
same('vanilla-steps', 'RIGHT:3000', N('RIGHT', 52), '+ off: held 3 s = 52 steps of 36 dots, as 52 presses', vanilla=True)
# 27-28. + on: the longer it is held, the further: 36 dots to 1 s, 72 to 2 s, then 144
same('fast-steps', 'RIGHT:3000', N('RIGHT', 135), '+ on: held 3 s = 36 + 10x36 + 20x72 + 21x144 dots = 135 presses')
same('fast-up', 'UP:1500', N('UP', 1 + 10 + 2 * 11), '+ on: UP held 1.5 s = 33 presses\' worth')

print('cleartest: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
