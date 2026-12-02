#!/usr/bin/env python3
"""Compare the Recursion screens from the scrape (and recurref/, captured from
the real OS with emu.sh) with the simulator (SIM_APP=recur). Every pixel is
compared, in RGB565.
    recurtest.py [-v] [word ...]     -v: side-by-side sheets in conform/recur
Then the values (recurvalues.txt, word "values" for those alone): table cells
and bottom-right readouts, checked against exact arithmetic.

The scrape did not restart the app between sections, so each entry's keys are
replayed after the keys that build the state its section began in."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image
from conform import cursor_mask

os.chdir(os.path.dirname(os.path.abspath(__file__)))
entries = [x for x in json.load(open('ref/scrape/index.json')) if x['path'].startswith('Recursion/')]
env = dict(os.environ, SIM_APP='recur')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']

# First Term u1, then un+1 = 2 x un + 1 and u1 = 1; the cursor back on the header
FORM = 'UP OK 2 2 DOWN 2 MUL CATALOG 1 2 PLUS 1 EXE 1 EXE UP UP UP'.split()
# ... and the table domain 1 to 10, the cursor on the first row
FULL = FORM + 'OK 4 1 EXE 1 0 EXE BACK DOWN'.split()
# the survey also held wf3's View Window
def window(*v):
    """keys typing x min, max, scale, y min, max, scale into Tools > View Window of the table"""
    k = ['NEXTTAB', 'TOOLS', '5', 'DOWN']
    for i, s in enumerate(v):
        if i == 3: k.append('DOWN')          # x Dot Value
        k += ['MINUS' if c == '-' else 'DOT' if c == '.' else c for c in s] + ['EXE']
    return k + ['BACK']                      # these sections began on the Table tab
# wf2 held a window left by earlier panning: x from its popups; y is not on
# show anywhere, so any window putting y = 0 on row 190 and one scale step on
# row 73 (its drawn frames) will do
WF2 = {'item2': ('32.4', '67.6', '4'), 'item3': ('35.7523809', '70.9523809', '4'),
       'item4': ('39.1047619', '74.3047619', '4')}
# the View Window each wf3 section opened with (its first frame)
WF3 = {'item2': ('0', '415800', '1'), 'item3': ('1.04761904', '12.047619', '1'),
       'item4': ('1.04761904', '12.047619', '1')}

def sim_keys(x):
    if 'png' in x: return x['keys']
    part = x['path'].split('/')
    wf, k = part[1], x['keys'][1:]
    if wf == 'wf1':
        return FORM + k
    if wf == 'wf3':
        item = part[4]
        return FULL + window(*WF3[item]) + k
    if wf == 'wf2':
        # (wf2's key lists open the table with BACK PREVTAB / PREVTAB first)
        return FULL + window(*(WF2[part[4]] + ('-2.3', '16.3', '11.7'))) + k
    return FULL + k

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

# Screens captured from the real OS with emu.sh, each replayed from a fresh start
MORE = json.load(open('recurref/keys.json'))
for name, keys in MORE:
    entries.append({'path': 'Recursion/more/' + name, 'keys': keys.split(), 'png': 'recurref/' + name + '.png'})

good = tot = pixels = 0
for x in entries:
    p = x['path']
    if words and not any(w in p for w in words): continue
    r = subprocess.run(['sim/sim'] + sim_keys(x), capture_output=True, env=env, timeout=20)
    if r.returncode or not r.stdout:
        print('%-58s sim failed %s %s' % (p, r.returncode, r.stderr[:200])); tot += 1; continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(x.get('png') or 'ref/scrape/frames/' + x['frame'] + '.png').convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    if p.endswith('typed') or p.endswith('-editing'):      # Casio's text cursor blinks: not compared
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(ima)) | cursor_mask(dark(imb)))
    n = int(d.sum())
    tot += 1; good += n == 0; pixels += n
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
        os.makedirs('conform/recur', exist_ok=True)
        s.save('conform/recur/' + p.split('/', 1)[1].replace('/', '_').replace('>', '') + '.png')

if not words or 'values' in words:
    import recurvalues
    g, t = recurvalues.run()
    print('values: %d right out of %d' % (g, t))
    good += g
    tot += t
print('exact: %d of %d; differing pixels in the rest: %d' % (good, tot, pixels))
