#!/usr/bin/env python3
"""Run the scrape's recorded key sequences through the CG100+ simulator
(sim/sim, built by sim/build.sh) and pixel-diff against the real OS's frames.

    simtest.py [words...]      Calculate/type (typed + result) and Calculate/keys
    simtest.py -v WORD         also write sheets to conform/sim/ for matches
Prints one line per case and a total; cursor pixels are ignored.
"""
import json, os, subprocess, sys, io
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REF = os.path.join(HERE, 'ref', 'scrape')
OUT = os.path.join(HERE, 'conform', 'sim')
sys.path.insert(0, HERE)
from conform import cursor_mask  # noqa: E402

def ink_img(im):
    return np.asarray(im.convert('RGB'), dtype=np.int32).sum(axis=2) < 200

def cases(words):
    seen = set()
    for x in json.load(open(os.path.join(REF, 'index.json'))):
        p = x['path']
        tail = p.rsplit('/', 1)[1]
        if not ((p.startswith('Calculate/type/') and tail in ('typed', 'result'))
                or (p.startswith('Calculate/keys/') and tail == '00')):
            continue
        if p in seen or (words and not any(w in p for w in words)):
            continue
        seen.add(p)
        yield x

def run(x, sheet):
    try:
        r = subprocess.run([os.path.join(HERE, 'sim', 'sim')] + x['keys'], capture_output=True, timeout=10)
    except subprocess.TimeoutExpired:
        return None
    if r.returncode:
        return None
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(os.path.join(REF, 'frames', x['frame'] + '.png')).convert('RGB')
    a, b = ink_img(ima), ink_img(imb)
    ignore = cursor_mask(a) | cursor_mask(b)
    n = int(((a != b) & ~ignore).sum())
    if sheet:
        s = Image.new('RGB', (384 * 3 + 8, 216), (90, 90, 90))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        m = np.zeros((216, 384, 3), np.uint8)
        m[a & b] = (200, 200, 200); m[b & ~a & ~ignore] = (255, 0, 0); m[a & ~b & ~ignore] = (0, 160, 255)
        s.paste(Image.fromarray(m), (776, 0))
        os.makedirs(OUT, exist_ok=True)
        s.save(os.path.join(OUT, x['path'].replace('Calculate/', '').replace('/', '_') + '.png'))
    return n

def main(argv):
    sheet = '-v' in argv
    words = [a for a in argv[1:] if a != '-v']
    res = [(x['path'], run(x, sheet)) for x in cases(words)]
    for p, n in res:
        print('%-50s %s' % (p, 'CRASH' if n is None else ('ok' if n == 0 else n)))
    good = sum(1 for _, n in res if n == 0)
    print('passed %d of %d' % (good, len(res)))

if __name__ == '__main__':
    main(sys.argv)
