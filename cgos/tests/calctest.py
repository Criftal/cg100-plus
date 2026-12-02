#!/usr/bin/env python3
"""Every Calculate screen in the scrape (1907 entries), replayed from a fresh
start with the entry's own keys; every pixel compared in RGB565 except the
blinking text cursor.   calctest.py [-v] [word ...]   -v: sheets in conform/calc
Prints a score per group (the path's first two parts after Calculate/) and
"exact: N of M". simtest.py is the older, ink-only test of type/ and keys/."""
import json, sys, numpy as np, subprocess, io, os, collections
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from conform import cursor_mask
entries = [x for x in json.load(open('ref/scrape/index.json')) if x['path'].startswith('Calculate/')]
# HIST1: frames taken from the real OS for the history package (hist1_ref/index.json: path, frame, keys; hist1_ref/<frame>.png):
# Prime Factorization, the cursor after an error, automatic Ans, SHIFT + cursor keys, BACK, bracket colours
entries += [dict(x, dir='hist1_ref/') for x in json.load(open('hist1_ref/index.json'))]
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']
if words: entries = [x for x in entries if any(w in x['path'] for w in words)]

def q(im):
    a = np.asarray(im.convert('RGB'), int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

def one(x):
    try:
        r = subprocess.run(['sim/sim'] + x['keys'], capture_output=True, timeout=20)
    except subprocess.TimeoutExpired:
        return None
    if r.returncode or not r.stdout: return None
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(x.get('dir', 'ref/scrape/frames/') + x['frame'] + '.png').convert('RGB')
    a, b = q(ima), q(imb)
    ink = lambda im: np.asarray(im, dtype=np.int32).sum(axis=2) < 200
    ign = cursor_mask(ink(ima)) | cursor_mask(ink(imb))
    d = (a != b).any(axis=2) & ~ign
    n = int(d.sum())
    if sheet and n:
        s = Image.new('RGB', (384 * 3 + 8, 216), (90, 90, 90))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        m = np.zeros((216, 384, 3), np.uint8); m[d] = (255, 0, 0)
        s.paste(Image.fromarray(m), (776, 0))
        os.makedirs('conform/calc', exist_ok=True)
        s.save('conform/calc/' + x['path'].split('/', 1)[1].replace('/', '_').replace(' ', '')[:150] + '.png')
    return n

with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(one, entries))
groups = collections.OrderedDict()
good = 0
for x, n in zip(entries, res):
    p = x['path'].split('/')
    g = '/'.join(p[1:3]) if p[1] == 'tab0' and len(p) > 2 else p[1]
    g = g.split(':')[0]
    t = groups.setdefault(g, [0, 0]); t[1] += 1
    if n == 0: t[0] += 1; good += 1
    elif words: print('%-80s %s' % (x['path'][:80], 'CRASH' if n is None else n))
for g, (a, b) in groups.items(): print('  %-28s %4d / %4d' % (g, a, b))

# HIST1: values, not frames. Two key sequences (after the app key) must end on the same screen, or (want=False) not.
def shot(keys):
    r = subprocess.run(['sim/sim', '1'] + keys.split(), capture_output=True, timeout=20)
    return r.stdout if not r.returncode else None
extra = extra_good = 0
def same(name, a, b, want=True):
    global extra, extra_good
    if words and 'hist1' not in words: return
    pa, pb = shot(a), shot(b)
    ok = pa is not None and pb is not None and (pa == pb) == want
    extra += 1; extra_good += ok
    if not ok: print('FAIL hist1 value: ' + name)
ANS = 'ALPHA FORMAT'
THREE = ' EXE %s MUL 3 EXE %s PLUS 1 EXE' % (ANS, ANS)       # x, Ans x 3, Ans + 1
TOP = ' UP UP UP UP UP UP'                                   # from the input line to the first calculation line
same('edit the first of three dependent lines: all three answers change', '2' + THREE + TOP + ' LEFT DEL 5 EXE', '5' + THREE)
same('... and they are not the old answers', '2' + THREE + TOP + ' LEFT DEL 5 EXE', '2' + THREE, False)
same('edit the middle line: it and the one below change, the first stays', '2' + THREE + ' UP UP UP UP LEFT DEL 4 EXE',
     '2 EXE %s MUL 4 EXE %s PLUS 1 EXE' % (ANS, ANS))
same('RIGHT puts the cursor at the start of the line', '2' + THREE + TOP + ' RIGHT 1 EXE', '1 2' + THREE)
same('BACK undoes an edit', '2' + THREE + TOP + ' LEFT DEL 5 BACK DOWN DOWN DOWN DOWN DOWN DOWN', '2' + THREE)
same('an error in a line below stops there, the lines above are new', '2 EXE 6 DIV LPAR %s MINUS 2 RPAR EXE UP UP UP UP LEFT DEL 4 EXE' % ANS,
     '4 EXE 6 DIV LPAR %s MINUS 2 RPAR EXE' % ANS, False)
same('OK on an answer types it at the cursor', '6 MUL 4 EXE 7 PLUS UP OK EXE', '6 MUL 4 EXE 7 PLUS 2 4 EXE')
same('x! from the Catalog straight after an answer: Ans!', '5 EXE CATALOG DOWN DOWN OK OK EXE', '5 EXE %s CATALOG DOWN DOWN OK OK EXE' % ANS)
same('no Ans in front once the history was visited', '5 EXE UP DOWN PLUS 1', '5 EXE %s PLUS 1' % ANS, False)
same('a \xd710 line run again keeps one pair of brackets', '2 EXP10 3 EXE UP UP LEFT EXE UP UP LEFT EXE', '2 EXP10 3 EXE')
same('Prime Factorization needs a whole number: 1.5 opens nothing', '1 DOT 5 EXE TOOLS 4 7', '1 DOT 5 EXE 7')
print('exact: %d of %d' % (good + extra_good, len(entries) + extra))
