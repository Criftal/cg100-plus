#!/usr/bin/env python3
"""Conformance tests: the same keys into Casio's real OS (the emulator in the
Threadripper's browser, CDP 9333; CONFORM_LOCAL=1 uses the laptop's ./emu) and into CG100+ on the calculator (cg100-remote),
then a pixel diff of the two screens.

    conform.py                 run every test in conform_tests.txt
    conform.py log sqrt        run the tests whose name contains one of the words

Each test starts in Calculate with an empty history (Tools > Delete All > OK,
then AC). Results go to conform/<name>.png (Casio | CG100+ | overlay) and
conform/summary.txt. The cursor is ignored (Casio's blinks): any 3-column
black bar at least 18 rows tall is removed from both screens before diffing.
"""
import os
import subprocess
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'conform')
TMP = os.path.join(os.environ.get('TMPDIR', '/tmp'), 'cg100-conform')
TR = 'sayer@192.168.1.206'
RESET = ['HOME', '1', 'wait=600', 'AC', 'TOOLS', 'wait=400', '3', 'wait=400', '1', 'wait=500', 'AC']


def load_tests():
    tests = []
    for line in open(os.path.join(HERE, 'conform_tests.txt')):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        name, keys = [p.strip() for p in line.split('|', 1)]
        tests.append((name, keys.split()))
    return tests


def ink(path, crop=None):
    im = Image.open(path).convert('RGB')
    if crop:
        im = im.crop(crop)
    return np.asarray(im, dtype=np.int32).sum(axis=2) < 200, im


def cursor_mask(a):
    """Pixels of anything that looks like the text cursor: a 3-column black
    bar at least 18 rows tall (Casio's blinks, so it is never compared)."""
    m = np.zeros_like(a)
    h, w = a.shape
    for x in range(w - 1):
        col = a[:, x] & a[:, x + 1]
        y = 0
        while y < h:
            if col[y]:
                y0 = y
                while y < h and col[y]:
                    y += 1
                if y - y0 >= 12:
                    m[y0:y, x:x + 3] = True if x + 2 < w and a[y0:y, x + 2].all() else m[y0:y, x:x + 3]
                    m[y0:y, x:x + 2] = True
            else:
                y += 1
    return m


def run(name, keys):
    os.makedirs(TMP, exist_ok=True)
    emu_png = os.path.join(TMP, name + '-casio.png')
    calc_png = os.path.join(TMP, name + '-cg100.png')
    seq = RESET + keys
    if os.environ.get('CONFORM_LOCAL'):
        r1 = subprocess.run([os.path.join(HERE, 'emu')] + seq + ['wait=400', 'shot=' + emu_png],
                            capture_output=True, text=True)
    else:   # the emulator on the Threadripper (CDP 9333)
        remote = '/tmp/conform-' + name + '.png'
        r1 = subprocess.run(['ssh', '-o', 'ConnectTimeout=5', TR,
                             'cd ~/dev/cg100-plus/emu && CDP_PORT=9335 ./emu ' + ' '.join(seq + ['wait=400', 'shot=' + remote])],
                            capture_output=True, text=True, stdin=subprocess.DEVNULL)
        if os.path.exists(emu_png):
            os.remove(emu_png)
        if r1.returncode == 0:
            subprocess.run(['scp', '-q', TR + ':' + remote, emu_png])
    r2 = subprocess.run(['cg100-remote'] + seq + ['wait=400', 'shot=' + calc_png],
                        capture_output=True, text=True)
    if not os.path.exists(emu_png) or not os.path.exists(calc_png) or r2.returncode:
        return None, (r1.stdout + r1.stderr + r2.stdout + r2.stderr)[-300:]
    a, ima = ink(emu_png)
    b, imb = ink(calc_png, (6, 4, 390, 220))
    ignore = cursor_mask(a) | cursor_mask(b)
    diff = (a != b) & ~ignore
    n = int(diff[23:193].sum())
    sheet = Image.new('RGB', (384 * 3 + 8, 216), (90, 90, 90))
    sheet.paste(ima, (0, 0))
    sheet.paste(imb, (388, 0))
    m = np.zeros((216, 384, 3), np.uint8)
    m[a & b] = (200, 200, 200)
    m[b & ~a] = (255, 0, 0)
    m[a & ~b] = (0, 160, 255)
    sheet.paste(Image.fromarray(m), (776, 0))
    os.makedirs(OUT, exist_ok=True)
    sheet.save(os.path.join(OUT, name + '.png'))
    return n, ''


def main(argv):
    tests = load_tests()
    if len(argv) > 1:
        tests = [t for t in tests if any(w in t[0] for w in argv[1:])]
    results = []
    for name, keys in tests:
        n, err = run(name, keys)
        status = 'ERROR' if n is None else ('PASS' if n == 0 else 'FAIL')
        results.append((name, status, n, err))
        print('%-24s %-5s %s' % (name, status, err.strip().splitlines()[-1] if err else (n if n else '')), flush=True)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'summary.txt'), 'w') as f:
        for name, status, n, err in results:
            f.write('%-24s %-5s %s\n' % (name, status, n if n is not None else err.replace('\n', ' ')))
    passed = sum(1 for r in results if r[1] == 'PASS')
    print('passed %d of %d' % (passed, len(results)))


if __name__ == '__main__':
    main(sys.argv)
