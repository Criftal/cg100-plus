#!/usr/bin/env python3
"""Compare the Equation screens from the scrape with the simulator
(SIM_APP=equation; build it with eq-build.sh). Every pixel is compared, in
RGB565.   eqtest.py [-v] [word ...]    -v: side-by-side sheets in conform/eq

The scrape did not restart the app between sections, so keys are replayed from
the state each section began in:
  tab0    from a fresh start; all but the first frame were taken from the
          Unknowns list (the key lists leave out the OK that opened it)
  wf1-4   one running sequence. It began with 2 unknowns already chosen and
          Polynomial lit on the Type screen. A run of entries whose keys extend
          each other is one section; each later section starts where the one
          before ended, after enough PREVTABs to be back at the Type screen as
          the scrape was (extra ones do nothing there)
  survey, survey2   Type screen, Simultaneous lit, 2 unknowns holding the
          fraction example (3 1 2 / 1 4 5)
The calculator's x was 67.6 when the Solver was scraped (SIM_X)."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = 'sim/sim'
entries = [x for x in json.load(open('ref/scrape/index.json')) if x['path'].startswith('Equation/')]
env = dict(os.environ, SIM_APP='equation', SIM_X='67.6')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']

SURVEY = 'OK OK 3 EXE 1 EXE 2 EXE 1 EXE 4 EXE 5 EXE PREVTAB PREVTAB'.split()
WF_START = 'OK OK PREVTAB PREVTAB DOWN'.split()

# wf: cut into runs, one per section; a section whose keys extend the last
# one's (a popup walk going on) belongs to the same run
section = lambda p: '/'.join(p.split('/')[1:-1])
runs, last = [], None
for x in entries:
    if '/wf' not in x['path']:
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
    if wf == 'tab0':
        if x['path'] == 'Equation/tab0':
            return k
        if '/list/' in x['path']:
            return ['OK', 'DOWN'] + k
        return ['OK'] + k
    if wf in ('survey', 'survey2'):
        return SURVEY + k
    return before[x['_run']] + k

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

good = tot = pixels = 0
frames, framesok = set(), set()
for x in entries:
    p = x['path']
    if words and not any(w in p for w in words):
        continue
    r = subprocess.run([SIM] + sim_keys(x), capture_output=True, env=env, timeout=20)
    if r.returncode or not r.stdout:
        print('%-58s sim failed %s %s' % (p, r.returncode, r.stderr[-300:])); tot += 1; continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open('ref/scrape/frames/' + x['frame'] + '.png').convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    if p.endswith(('/typed', '-typing', '-typed')):   # Casio's text cursor blinks: not compared
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(ima)) | cursor_mask(dark(imb)))
    n = int(d.sum())
    tot += 1; good += n == 0; pixels += n
    frames.add(x['frame'])
    if n == 0: framesok.add(x['frame'])
    box = ''
    if n:
        ys, xs = np.nonzero(d)
        box = '  x %d-%d y %d-%d' % (xs.min(), xs.max(), ys.min(), ys.max())
        print('%-58s %s%s' % (p, n, box))
    if sheet and n:
        s = Image.new('RGB', (1160, 216), (255, 0, 255))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
        s.paste(Image.fromarray(dd), (776, 0))
        os.makedirs('conform/eq', exist_ok=True)
        s.save('conform/eq/' + p.split('/', 1)[1].replace('/', '_').replace(' ', '') + '.png')
print('exact: %d of %d (%d of %d distinct frames); differing pixels in the rest: %d'
      % (good, tot, len(framesok), len(frames), pixels))
