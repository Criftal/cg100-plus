#!/usr/bin/env python3
"""probe.py CASES [--emu] [--only a,b]
CASES lines:  name | app | keys      app: calc eq gt stat dist   keys: sim names, S = shot
--emu runs the emulator first (writes e/NAME_i{a,b}.png), then the sim, then sheets + diff counts."""
import os, re, subprocess, sys
from PIL import Image, ImageChops
D = '/tmp/inp2'
HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '../../sim/build/sim')
EMU = {'calc': '1 wait=6000 BACK AC BACK TOOLS wait=700 3 wait=700 1 wait=700 AC',
       'eq': '4 wait=4500 BACK wait=400 BACK wait=400', 'gt': '2 wait=6000 BACK wait=500 BACK wait=500 AC wait=700 1 wait=700', 'stat': '3 wait=4500 BACK wait=500', 'dist': '7 wait=4500 BACK wait=400', 'home': ''}
SIMB = {'calc': '1', 'eq': '2', 'gt': '5', 'stat': '4', 'dist': '3', 'home': ''}
cases = []
for l in open(sys.argv[1]):
    l = l.split('#', 1)[0].strip()
    if not l: continue
    n, a, k = [p.strip() for p in l.split('|')]
    cases.append((n, a, k.split()))
only = None
if '--only' in sys.argv: only = sys.argv[sys.argv.index('--only') + 1].split(',')
if only: cases = [c for c in cases if c[0] in only]
if '--emu' in sys.argv:
    calls = []
    for n, a, ks in cases:
        out = ['HOME', 'wait=800'] + EMU[a].split()
        i = 0
        for k in ks:
            if k == 'S':
                out += ['wait=300', 'shot=%s/e/%s_%da.png' % (D, n, i), 'wait=450', 'shot=%s/e/%s_%db.png' % (D, n, i)]; i += 1
            elif k.startswith('wait='): out.append(k)
            else: out += [k, 'wait=' + os.environ.get('KW', '350')]
        calls.append(' '.join(out))
    open(D + '/calls.txt', 'w').write('\n'.join(calls) + '\n')
    r = subprocess.run([HERE + '/emu_batch.sh', D + '/calls.txt'], capture_output=True, text=True, timeout=590)
    print(r.stdout[-300:].replace('\n', ' '))
def sim(keys):
    env = dict(os.environ, SIM_APP='os', SIM_RAD='1', SIM_TEXTLOG='1', SIM_VANILLA='1')
    for k in ('SIM_DEG', 'SIM_STORE', 'SIM_COST', 'SIM_FULL'): env.pop(k, None)
    if os.environ.get('PLUS'): env.pop('SIM_VANILLA')
    r = subprocess.run([SIM] + keys, env=env, capture_output=True, timeout=60)
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', r.stdout)
    return Image.frombytes('RGB', (int(m.group(1)), int(m.group(2))), r.stdout[m.end():])
def far(a, b):
    d = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v > 16 else 0)
    return sum(1 for v in d.getdata() if v), d
res = []
for n, a, ks in cases:
    pre = SIMB[a].split()
    rows = []; i = 0
    for j, k in enumerate(ks):
        if k != 'S': continue
        s = sim(pre + [x for x in ks[:j] if x != 'S' and not x.startswith('wait=')])
        s.save('%s/s/%s_%d.png' % (D, n, i))
        best = None
        for ab in 'ab':
            p = '%s/e/%s_%d%s.png' % (D, n, i, ab)
            if not os.path.exists(p): continue
            e = Image.open(p).convert('RGB')
            c, dm = far(e, s)
            if best is None or c < best[0]: best = (c, e, dm)
        if best is None: res.append('%s_%d: no emu shot' % (n, i)); i += 1; continue
        rows.append((best[1], s, best[2])); res.append('%s_%d: %d' % (n, i, best[0])); i += 1
    if rows:
        sh = Image.new('RGB', (384 * 2 + 8, len(rows) * 220), 'red')
        for r, (e, s, dm) in enumerate(rows):
            sh.paste(e, (0, r * 220)); sh.paste(s, (392, r * 220))
        sh.save('%s/sheet/%s.png' % (D, n))
print('\n'.join(res))
