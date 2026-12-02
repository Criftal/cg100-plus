#!/usr/bin/env python3
"""ARR1: the cursor at the start of a line and the INS key (SHIFT DEL) in Calculate's input line,
against the real OS 02.20 (emulator frames, 2 Dec 2026).

    tests/arrtest.py [-v]       each case's input line (rows 23 down, x 0-379) against arr_ref/<case>.png,
                                pixel for pixel (black / blue / other), both blink phases
    tests/arrtest.py --shots D  the sim's frames as PNG in D (to look at them)

The keys "BLINK" make the sim's blink timer fire once: the cursor's off phase.
The reference crops are the real OS's input line, taken below its history lines.
Found: SHIFT DEL toggled a lasting overwrite mode whose |> cursor was drawn over the first digit
(Discord "Arrow thing is kinda annoying"). OS 02.20 in Math input: INS lasts one key, its |>
takes the place of the item after the cursor, a typed character is inserted, and the next
square root takes what follows the cursor as its argument.
"""
import os, subprocess, sys
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
D25 = "1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5"
L25 = "LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT"
CASES = [
    ("start-on", "3 3 LEFT LEFT"),
    ("start-off", "3 3 LEFT LEFT BLINK"),
    ("ins-start-on", "3 3 LEFT LEFT SHIFT DEL"),
    ("ins-start-off", "3 3 LEFT LEFT SHIFT DEL BLINK"),
    ("ins-empty-on", "SHIFT DEL"),
    ("ins-empty-off", "SHIFT DEL BLINK"),
    ("ins-then-digit", "3 3 LEFT LEFT SHIFT DEL 7"),
    ("ins-before-op", "2 PLUS 3 LEFT LEFT SHIFT DEL"),
    ("ins-op-sqrt", "2 PLUS 3 LEFT LEFT SHIFT DEL SQRT"),
    ("ins-at-end", "3 3 SHIFT DEL"),
    ("ins-then-move", "3 3 LEFT LEFT SHIFT DEL RIGHT"),
    ("ins-sin", "3 3 LEFT LEFT SHIFT DEL SIN"),
    ("ins-sqrt", "3 3 LEFT LEFT SHIFT DEL SQRT BLINK"),
    ("ins-sqrt-end", "3 3 SHIFT DEL SQRT BLINK"),
    ("ins-manual", "1 PLUS 7 FRAC 6 LEFT LEFT LEFT LEFT SHIFT DEL SQRT BLINK"),
    ("ins-square", "2 PLUS 3 LEFT LEFT LEFT SHIFT DEL SQUARE"),
    ("ins-frac", "3 3 LEFT SHIFT DEL FRAC"),
    ("long-end", "D25 BLINK"),
    ("long-start-off", "D25 L25 BLINK"),
    ("long-ins-start", "D25 L25 SHIFT DEL"),
    ("long-ins-off", "D25 L25 SHIFT DEL BLINK"),
]
# with HOME in between: INS must not outlive Calculate (it used to be a global that stayed on)
LEAK = [('leak-home', '3 3 LEFT LEFT SHIFT DEL HOME', 'start-on')]   # (HOME: the sim opens Calculate again)


def cls(p):
    r, g, b = p[:3]
    if r + g + b < 300:
        return 0
    if b > 150 and r < 100 and g < 100:
        return 1
    return 2


def shot(keys, env=None):
    e = dict(os.environ)
    e['SIM_APP'] = 'calc'                   # (unset, the sim would take a leading 1 as the app key)
    e.update(env or {})
    out = subprocess.run([SIM] + keys.split(), stdout=subprocess.PIPE, env=e, timeout=60).stdout
    import io
    return Image.open(io.BytesIO(out)).convert('RGB')


def diff(im, ref):
    w, h = ref.size
    a, b = im.load(), ref.load()
    return sum(1 for y in range(h) for x in range(min(w, 380)) if cls(a[x, 23 + y]) != cls(b[x, y]))


verbose = '-v' in sys.argv
shots = sys.argv[sys.argv.index('--shots') + 1] if '--shots' in sys.argv else None
if shots:
    os.makedirs(shots, exist_ok=True)
good = tot = 0
for name, keys, env, ref in [(n, k.replace('D25', D25).replace('L25', L25), {}, n) for n, k in CASES] + \
        [(n, k, {}, r) for n, k, r in LEAK]:
    im = shot(keys, env)
    if shots:
        im.save(os.path.join(shots, name + '.png'))
    n = diff(im, Image.open('arr_ref/%s.png' % ref).convert('RGB'))
    tot += 1
    good += n == 0
    if verbose or n:
        print('%-16s %s' % (name, 'ok' if n == 0 else '%d pixels' % n))
print('passed %d of %d' % (good, tot))
