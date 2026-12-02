#!/usr/bin/env python3
"""Compare the Statistics screens from the scrape with the simulator
(SIM_APP=stat). Every pixel is compared, in RGB565.
    stattest.py [-v] [word ...]     -v: side-by-side sheets in conform/stat

The scrape kept the app's state from one visit to the next, so each visit's
keys are replayed after all the visits before it (RESTART = left to HOME)."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
entries = [x for x in json.load(open('ref/scrape/index.json')) if x['path'].startswith('Statistics/')]
# the workflows ran first, in index order (type4 onwards came after wf6)
entries.sort(key=lambda x: x['path'].split('/')[1].startswith('survey'))
# wf1 began with 1..4 left in List 1 and the cursor on List 2's name
PRE = '1 EXE 2 EXE 3 EXE 4 EXE RIGHT UP UP'.split()
# state the survey run began from: both lists filled, a 1-Sample t Interval
# run once, the cursor back on List 1's first row
FILL = (' EXE '.join('12345678') + ' EXE RIGHT ' + ' EXE '.join('24545789') + ' EXE LEFT'
        + ' UP' * 8 + ' NEXTTAB PGUP PGUP OK 4 DOWN OK DOWN OK 1 NEXTTAB PREVTAB PREVTAB RESTART').split()
# the second survey began with the same lists, but with Draw Statistic Graph
# on Graph1 = LogisticReg, as the last wf5 flows left it: a histogram drawn
# before (which turns the grid off), then LogisticReg
FILL2 = (' EXE '.join('12345678') + ' EXE RIGHT ' + ' EXE '.join('24545789') + ' EXE LEFT'
         + ' UP' * 8 + ' NEXTTAB PGUP PGUP OK 2 DOWN OK OK ' + 'DOWN ' * 4 + 'OK NEXTTAB NEXTTAB'
         + ' PREVTAB PGUP PGUP DOWN OK OK ' + 'DOWN ' * 20 + 'OK BACK BACK RESTART').split()
env = dict(os.environ, SIM_APP='stat')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']

# The workflow entries' key lists are not a literal replay: between two sections
# the scraper moved without writing it down (its lists are cut back to a shared
# prefix, from which they would not arrive where its frames are). So each such
# section is reached from where the one before ended by the keys here, and its
# own later entries then add their recorded keys to those.
REACH = {'wf3/calc/1-variable/form': 'UP OK 1 DOWN'}
CALCS = ['1-variable', '2-variable', 'linreg-ax+b', 'linreg-a+bx', 'med-med', 'quadratic', 'cubic',
         'quartic', 'logarithm', 'exp-ae^bx', 'exp-ab^x', 'power', 'sinusoidal', 'logistic']
for i, c in enumerate(CALCS[1:], 1):
    REACH['wf3/calc/%s/form' % c] = 'BACK OK ' + 'DOWN ' * i + 'OK'
REACH.update({
    'wf4/setup/graph/form': 'BACK PGUP PGUP OK 2',
    'wf4/setup/test/form': 'PGUP PGUP OK 3',
    'wf4/setup/interval/form': 'PGUP PGUP OK 4',
    'wf5/graph/graph1-form': 'PGUP PGUP OK 2 DOWN OK',
    'wf5/graph/type0/graph1-form': 'OK OK',
    'wf5/graph/type1/graph1-form': 'PGUP PGUP DOWN OK OK DOWN OK',
    'wf6/z-test/form': 'BACK PGUP PGUP OK 3 DOWN',
    'wf6/t-test/submenu/0': 'BACK PGUP PGUP DOWN OK DOWN OK',
    'wf6/t-test/form': 'PGUP PGUP DOWN OK DOWN OK 1',
    'wf6/chi2-test/submenu/0': 'BACK PGUP PGUP DOWN OK DOWN DOWN OK',
    'wf6/t-interval/submenu/0': 'PGUP PGUP OK 4 DOWN OK DOWN OK',
    'wf5/graph/type4/graph1-form': 'BACK PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN OK',
})
for n in (2, 3, 6, 7, 8, 9, 10, 5, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20):
    REACH['wf5/graph/type%d/graph1-form' % n] = 'BACK PGUP PGUP DOWN OK OK ' + 'DOWN ' * n + 'OK'

chain, acc, prev, group, base = {}, [], None, None, None
for x in entries:
    g = x['path'].split('/')[1]
    if not g.startswith('wf'):
        if g != group: acc, prev, base = list(FILL2 if g == 'survey2' else FILL), None, None
    elif group is None: acc, prev = list(PRE), None
    if g == 'wf2' and group == 'wf1':     # the form held LogReg when wf2 began
        acc = acc + prev + 'RESTART NEXTTAB DOWN OK 9 UP PREVTAB RESTART'.split()
        prev = None
    group = g
    k = x['keys'][1:]
    name = x['path'][11:]
    if name in REACH:
        # prev: the keys pressed since acc; base: (this section's first recorded keys)
        if prev is not None:
            acc = acc + prev + ['RESTART']
        reach = REACH[name].split()
        base, prev = (k, reach), reach
    elif base and k[:len(base[0])] == base[0]:
        more = base[1] + k[len(base[0]):]
        if more[:len(prev)] != prev:
            acc = acc + prev + ['RESTART']
        prev = more
    else:
        base = None
        if prev is not None and k[:len(prev)] != prev:
            acc = acc + prev + ['RESTART']
        prev = k
    chain[x['path']] = acc + prev

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

good = tot = pixels = 0
bygroup = {}
for x in entries:
    p = x['path']
    if words and not any(w in p for w in words): continue
    r = subprocess.run(['sim/sim'] + chain[p], capture_output=True, env=env, timeout=60)
    gname = p.split('/')[1]
    bg = bygroup.setdefault(gname, [0, 0])
    bg[1] += 1
    if r.returncode or not r.stdout:
        print('%-58s sim failed %s %s' % (p, r.returncode, r.stderr[:200])); tot += 1; continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open('ref/scrape/frames/' + x['frame'] + '.png').convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    if 'typed' in p:        # Casio's text cursor blinks: not compared (as gttest.py)
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(ima)) | cursor_mask(dark(imb)))
    n = int(d.sum())
    tot += 1; good += n == 0; pixels += n; bg[0] += n == 0
    box = ''
    if n:
        ys, xs = np.nonzero(d)
        box = '  x %d-%d y %d-%d' % (xs.min(), xs.max(), ys.min(), ys.max())
    print('%-58s %s%s' % (p, 'ok' if n == 0 else n, box))
    if sheet:
        s = Image.new('RGB', (1160, 216), (255, 0, 255))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
        s.paste(Image.fromarray(dd), (776, 0))
        os.makedirs('conform/stat', exist_ok=True)
        s.save('conform/stat/' + p.split('/', 1)[1].replace('/', '_') + '.png')
print(' '.join('%s %d/%d' % (k, a, b) for k, (a, b) in bygroup.items()))
print('exact: %d of %d; differing pixels in the rest: %d' % (good, tot, pixels))
