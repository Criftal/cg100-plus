#!/usr/bin/env python3
"""Compare the Num Ineq screens with the simulator (SIM_APP=numineq). Every
pixel is compared, in RGB565.    numineqtest.py [-v] [word ...]
-v: side-by-side sheets in conform/numineq

Two sets of references:
  the scrape (ref/scrape, "Num Ineq/..."). It did not restart the app between
  sections, so keys are replayed from the state each section began in:
    wf1      one running sequence from degree 2, type >, all zeros. A run of
             entries whose keys extend each other is one section; each later
             section starts where the one before ended, after three PREVTABs
    survey   one sequence from the Degree tab holding degree 2, type <,
             coefficients 1 2 5
    survey2  the same state, each entry's keys on their own
  numineqref/: screens from the real OS (emu.sh) for what the scrape has not:
    quartics, repeated roots, errors, the dialogs and the scrolling table.
    keys.json gives each one's keys from a fresh start."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = 'sim/sim'
entries = [x for x in json.load(open('ref/scrape/index.json')) if x['path'].startswith('Num Ineq/')]
env = dict(os.environ, SIM_APP='numineq')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']

WF_START = 'OK OK BACK BACK'.split()
SURVEY = 'OK DOWN OK 1 EXE 2 EXE 5 EXE BACK BACK'.split()

section = lambda p: '/'.join(p.split('/')[1:-1])
runs, last = [], None
for x in entries:
    if '/wf1' not in x['path']:
        continue
    s, k = section(x['path']), x['keys'][1:]
    same = s == last or (runs and len(k) > len(runs[-1]['long'])
                         and k[:len(runs[-1]['long'])] == runs[-1]['long'])
    if not same:
        runs.append({'long': k})
    elif len(k) > len(runs[-1]['long']):
        runs[-1]['long'] = k
    last = s
    x['_run'] = len(runs) - 1
before, chain = [], list(WF_START)
for i, r in enumerate(runs):
    if i:
        chain += ['PREVTAB'] * 3
    before.append(list(chain))
    chain += r['long']

def sim_keys(x):
    wf = x['path'].split('/')[1]
    k = x['keys'][1:]
    if wf == 'wf1':
        return before[x['_run']] + k
    return SURVEY + k

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

cases = [(x['path'][len('Num Ineq/'):], sim_keys(x), 'ref/scrape/frames/%s.png' % x['frame']) for x in entries]
extra = json.load(open('numineqref/keys.json'))
cases += [('os/' + n, k.split(), 'numineqref/%s.png' % n) for n, k in extra.items()]

good = tot = pixels = 0
for name, keys, ref in cases:
    if words and not any(w in name for w in words):
        continue
    r = subprocess.run([SIM] + keys, capture_output=True, env=env, timeout=20)
    if r.returncode or not r.stdout:
        print('%-44s sim failed %s %s' % (name, r.returncode, r.stderr[-300:])); tot += 1; continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(ref).convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    # Casio's text cursor blinks: not compared on a line being typed
    if name.endswith('-typing') or name.startswith('os/err-typed'):
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(ima)) | cursor_mask(dark(imb)))
    if name == 'os/catalog':                    # the real unit had a Catalog history
        d[70:96, 250:348] = False
    n = int(d.sum())
    tot += 1; good += n == 0; pixels += n
    if n:
        ys, xs = np.nonzero(d)
        print('%-44s %d  x %d-%d y %d-%d' % (name, n, xs.min(), xs.max(), ys.min(), ys.max()))
    if sheet and n:
        s = Image.new('RGB', (1160, 216), (255, 0, 255))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
        s.paste(Image.fromarray(dd), (776, 0))
        os.makedirs('conform/numineq', exist_ok=True)
        s.save('conform/numineq/' + name.replace('/', '_') + '.png')
print('exact: %d of %d; differing pixels in the rest: %d' % (good, tot, pixels))
