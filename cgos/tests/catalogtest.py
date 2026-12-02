#!/usr/bin/env python3
"""The Catalog against the real OS's frames, pixel for pixel in RGB565.
    catalogtest.py [-v] [word ...]     -v: side-by-side sheets in conform/catalog

  1. the scrape's Calculate/tab0/catalog/*: every list as it was walked, and
     the line after picking each item (whole screen; Casio's text cursor
     blinks, so it is not compared);
  2. the scrape's other apps' Catalogs (Graph&Table, Statistics, Recursion,
     Spreadsheet, Dyna Graph, Base-N): the popup only, opened over Calculate
     with SIM_CATALOG_APP, since each app's own CATALOG key is its own file;
  3. catalog_frames/: popups saved from the live emulator for what the scrape
     never reached (every All list, Symbol, the other categories, History and
     pins, what items type), listed with their keys in
     catalog_frames/index.json. Its cg100-* frames are CG100+'s own Algebra
     (not vanilla): the lines the build before catalog.c typed and answered;
  4. behaviour without a frame: two key runs that must (or must not) give the
     same screen. CG100+'s additions are run without SIM_VANILLA."""
import io, json, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image, ImageDraw
from conform import cursor_mask

os.chdir(os.path.dirname(os.path.abspath(__file__)))
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']
PANEL = (31, 39, 353, 198)          # inside the list popup's border (outside it the app shows)
APPS = {'Graph&Table': 4, 'Statistics': 3, 'Recursion': 6, 'Spreadsheet': 10, 'Dyna Graph': 9, 'Base-N': 13}

cases = []                          # (name, keys, frame file, app or None, panel only, extras)
for x in json.load(open('ref/scrape/index.json')):
    p, k = x['path'], x['keys']
    f = 'ref/scrape/frames/%s.png' % x['frame']
    if p.startswith('Calculate/tab0/catalog/'):
        cases.append((p, k[1:], f, None, False))
    else:
        app = p.split('/')[0]
        if app in APPS and '/catalog' in p and 'CATALOG' in k and 'no-popup' not in p:
            # the survey's calculator had a Catalog history: pick one item
            # first, so the History row has its chevron
            keys = ['AC', 'CATALOG', '3', '1', 'AC'] + k[k.index('CATALOG'):]
            cases.append((p, keys, f, APPS[app], True))
if os.path.exists('catalog_frames/index.json'):
    for x in json.load(open('catalog_frames/index.json')):
        cases.append(('emu/' + x['name'], x['keys'], 'catalog_frames/%s.png' % x['name'], x.get('app'), x['panel'],
                      x.get('extras', False), x.get('rows')))


def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)


def screen(keys, app=None, extras=False, store=None):
    env = dict(os.environ, SIM_APP='calc')
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_STORE', None)
    if not extras:
        env['SIM_VANILLA'] = '1'
    if app is not None:
        env['SIM_CATALOG_APP'] = str(app)
    if store:
        env['SIM_STORE'] = store
    r = subprocess.run(['sim/sim'] + keys, capture_output=True, env=env, timeout=60)
    if r.returncode or not r.stdout:
        return None
    return Image.open(io.BytesIO(r.stdout)).convert('RGB')


def run(case):
    name, keys, frame, app, panel = case[:5]
    extras, rows = case[5:] if len(case) > 5 else (False, None)
    got = screen(keys, app, extras)
    if got is None:
        return name, -1, None, None
    want = Image.open(frame).convert('RGB')
    if rows:
        got = got.crop((0, rows[0], 384, rows[1]))
    if panel:
        got = got.crop(PANEL)
        if want.size != got.size:
            want = want.crop(PANEL)
    d = (q(want) != q(got)).any(axis=2)
    if not panel:
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(want)) | cursor_mask(dark(got)))
    return name, int(d.sum()), want, got


# (name, first run, second run, must they match?): each run (keys, extras, app)
def behaviour():
    k = str.split
    out = []

    def check(name, a, b, same=True, store=None):
        x = screen(k(a[0]), a[2], a[1], store and store[0])
        y = screen(k(b[0]), b[2], b[1], store and store[1])
        ok = x is not None and y is not None and (x.tobytes() == y.tobytes()) == same
        out.append(('behaviour/' + name, 0 if ok else 1, x, y))

    v = lambda keys, app=None: (keys, False, app)
    own = lambda keys: (keys, True, None)
    # a catalog pick evaluates like the same text typed letter by letter
    check('GCD picked = typed', v('AC CATALOG 4 2 1 2 RIGHT 1 8 EXE'),
          v('AC ALPHA COMMA ALPHA SQRT ALPHA POW LPAR 1 2 COMMA 1 8 RPAR EXE'))
    check('a name is one token: DEL removes it whole', v('AC CATALOG 4 2 RIGHT RIGHT DEL DEL DEL'), v('AC'))
    # apps whose CATALOG key does nothing (Equation, Distribution, System)
    for app in (1, 2, 18):
        check('app %d has no Catalog' % app, v('AC 1 CATALOG 2', app), v('AC 1 2'))
    check('AC closes from three levels down', v('AC CATALOG 9 1 3 AC'), v('AC'))
    check('CATALOG closes', v('AC CATALOG SQUARE XTT CATALOG'), v('AC'))
    check('7 picks row 7, ALPHA 7 the row badged M', v('AC CATALOG SQUARE SQRT ALPHA 7'), v('AC CATALOG SQUARE SQRT 7'), False)
    check('nothing to open in an empty History', v('AC CATALOG OK'), v('AC CATALOG'))
    # CG100+'s Algebra: only with os_extras, in its category and in All
    check('Algebra only with os_extras', v('AC CATALOG SQUARE'), own('AC CATALOG SQUARE'), False)
    check('All > S gains simplify() with os_extras', v('AC CATALOG SQUARE MUL PGDOWN PGDOWN PGDOWN'),
          own('AC CATALOG COMMA MUL PGDOWN PGDOWN PGDOWN'), False)
    check('All > E: expand() types as in Algebra', own('AC CATALOG COMMA SQUARE UP OK'), own('AC CATALOG SQUARE 2'))
    # pins survive leaving the add-in (a second run reads the saved file)
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as fresh:
        pin = 'AC CATALOG 8 1 AC CATALOG 8 2 AC CATALOG 1 DOWN TOOLS AC'
        screen(k(pin), store=d)
        check('pins survive a restart', v('AC CATALOG 1'), v(pin + ' CATALOG 1'), True, (d, fresh))
    return out


todo = [c for c in cases if not words or any(w in c[0] for w in words)]
with ThreadPoolExecutor(8) as pool:
    results = list(pool.map(run, todo))
results += [r for r in behaviour() if not words or any(w in r[0] for w in words)]
good = sum(n == 0 for _, n, _, _ in results)
for i, (name, n, want, got) in enumerate(results):
    if n == 0:
        continue
    print('%-100s %s' % (name[:100], 'sim failed' if n < 0 else '%d px differ' % n))
    if sheet and want is not None:
        os.makedirs('conform/catalog', exist_ok=True)
        w, h = want.size
        s = Image.new('RGB', (w * 3 + 12, h + 12), (255, 0, 255))
        s.paste(want, (0, 12))
        s.paste(got, (w + 6, 12))
        diff = np.array(got)
        diff[(q(want) != q(got)).any(axis=2)] = (255, 0, 0)
        s.paste(Image.fromarray(diff), (2 * w + 12, 12))
        ImageDraw.Draw(s).text((2, 1), name[-60:] + '   real | sim | diff', fill=(0, 0, 0))
        s.save('conform/catalog/%03d.png' % i)
print('exact: %d of %d' % (good, len(results)))
