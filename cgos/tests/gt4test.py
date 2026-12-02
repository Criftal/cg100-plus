#!/usr/bin/env python3
"""GT4: function memories used as functions (y1(2), bare y1, y1(y2(x)), Stack ERROR)
and the Graph&Table inputs of package GT4.

    python3 gt4test.py [-v]

1. Real-OS frames (gt4_ref/, index.json: app, setup, keys, allowed pixels). A frame
   with a setup is taken after Graph&Table has been run with those rows into a
   SIM_STORE (the shared function memories), then the app is started fresh.
   An allowance is the pixels known to differ for reasons outside this package
   (the y axis's end label, the Trace pointer's blink, the list's scrollbar).
2. Values through sim --eval: `y is the italic y (m2_to_ascii's form), "@y1=expr"
   stores a function memory (r, X, t: an r=, X= or Param row)."""
import json, os, sys, subprocess, io, shutil, tempfile, math
import numpy as np
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = 'sim/sim'
verbose = '-v' in sys.argv
good = tot = 0

def run(keys, app, store=None):
    env = dict(os.environ, SIM_APP=app)
    env.pop('SIM_STORE', None)
    if store: env['SIM_STORE'] = store
    return subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=30).stdout

SETUPS = {
    'circ': '5 XTT SQUARE MINUS 2 XTT MINUS 3 EXE VARIABLE DOWN OK OK LPAR XTT RPAR PLUS 1 EXE '
            'VARIABLE DOWN OK DOWN DOWN DOWN OK LPAR XTT RPAR EXE VARIABLE DOWN OK DOWN DOWN OK LPAR XTT RPAR EXE HOME',
}
idx = json.load(open('gt4_ref/index.json'))
for name, x in idx.items():
    store = None
    if x['setup']:
        store = tempfile.mkdtemp()
        run(SETUPS[x['setup']], 'gt', store)
    out = run(x['keys'], x['app'], store)
    if store: shutil.rmtree(store)
    a = np.asarray(Image.open('gt4_ref/%s.png' % name).convert('RGB'), int).sum(axis=2) < 200
    b = np.asarray(Image.open(io.BytesIO(out)).convert('RGB'), int).sum(axis=2) < 200
    n = int(((a != b) & ~(cursor_mask(a) | cursor_mask(b))).sum())
    ok = n <= x['allow']
    tot += 1; good += ok
    print('%-40s %s' % (name, 'ok' if ok else '%d pixels (allowed %d)' % (n, x['allow'])))

# Values: (line, expected value or 'ERR n'); lines starting with @ or containing > set things up
F = lambda x: x * x - 2 * x - 3
CASES = [
    ('@y1=x^2-2x-3', None), ('@y2=`y1(x)+1', None), ('@y3=`y4(x)', None), ('@y4=`y3(x)', None),
    ('@y5=sin(x)', None), ('@y6=`y1(`y2(x))', None), ('@y7=2x+1', None),
    ('@r8=2theta', None), ('@t9=T^2', None), ('@X10=Y+1', None),
    ('`y1(10)', 77), ('`y1(0)', -3), ('`y1(-1)', 0), ('`y1(0.5)', F(0.5)), ('`y2(2)', -2),
    ('4`>A', 4), ('`y1(A+1)', F(5)), ('3`>x', 3), ('`y1', F(3)), ('`y1^2', F(3) ** 2), ('2`y1(4)', 2 * F(4)),
    ('`y1(`y1(2))', F(F(2))), ('`y2(`y2(`y2(`y2(`y2(0)))))', 190966),
    ('`y1(`y1(`y1(`y1(`y1(`y1(0))))))', 'ERR 13'), ('`y3(1)', 'ERR 13'),
    ('`y11(1)', 'ERR 7'), ('`y(2)', 'ERR 7'), ('`y5(pi/6)', 0.5), ('`y6(0)', F(F(0) + 1)),
    ('`y7(`y7(`y7(1)))', 15), ('`y8(pi)', 2 * math.pi), ('`y9(3)', 9), ('`y10(2)', 3),
    ('`y1(10)+x', 80), ('`y1(x+1)', F(4)), ('`y2(`y2(1))', F(F(1) + 1) + 1), ('`y7(0.5)', 2),
    ('`y1(2)*`y7(2)', -15), ('`y1(10)/`y7(2)', 15.4), ('sqrt(`y1(5))', math.sqrt(12)),
    ('`y1(-`y7(1))', F(-3)), ('`y1(1,2)', 'ERR 1'), ('@deg', None), ('`y5(30)', 0.5),
]
lines = '\n'.join(c[0] for c in CASES) + '\n'
res = subprocess.run([SIM, '--eval'], input=lines.encode(), capture_output=True, timeout=30).stdout.decode('latin1').splitlines()
ri = 0
for line, want in CASES:
    if line.startswith('@'): continue
    got = res[ri]; ri += 1
    if isinstance(want, str): ok = got.strip() == want
    else:
        try: v = float(got.split('|')[1])
        except Exception: v = None
        ok = v is not None and abs(v - want) <= 1e-9 * max(1, abs(want))
    tot += 1; good += ok
    if verbose or not ok: print('%-45s %s %s' % (line, 'ok' if ok else 'WRONG', got if not ok else ''))
print('passed %d of %d' % (good, tot))
