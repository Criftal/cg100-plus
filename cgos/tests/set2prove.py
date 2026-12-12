#!/usr/bin/env python3
"""SET2: proves that every screen the branch draws differently from main differs only where a row was added:
the setting rows search lists after everything else, System Manager's CG100+ row, and the scrollbars that
grow shorter for them. Every sequence of opt1test's corpus (225 runs from HOME, CG100+ on) is replayed key by
key on main's simulator and this one (per-key screen hashes); each screen whose hash differs is drawn again on
both, and must have
  - the same text rows as main, in the same places, plus only rows naming a setting below them (search), or
    the System Manager's "CG100+" row, and
  - its changed pixels only in a scrollbar's columns or at and under the first added row.
    MAIN_SIM=/path/to/main/sim python3 tests/set2prove.py [-v]     (prints "passed N of M")"""
import os, re, sys, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
MAIN = os.environ.get('MAIN_SIM')
NEW = '../sim/build/sim'
V = '-v' in sys.argv
if not MAIN or not os.path.exists(MAIN):
    sys.exit('set2prove: MAIN_SIM must name main\'s simulator (cgos/sim/build.sh in a checkout of main)')

src = open('perfbench.py').read().split('\nSIM = ')[0]
ns = {'__file__': os.path.abspath('perfbench.py')}
exec(compile(src, 'perfbench.py', 'exec'), ns)
seqs = [(s[0], s[2], s[3], s[4]) for s in ns['SEQ']]
for l in open('opt1_corpus.txt'):
    name, keys = l.rstrip('\n').split(' ', 1)
    seqs.append((name, '', keys, {}))

# the labels of every setting search can list (settings.c's tables; the apps' rows from settings.c's defs)
sc = open('../src/settings.c', encoding='latin1').read()
def c_str(s):     # a C string's text: its literals joined, \xHH as the byte (the TEXT log's latin-1)
    s = s.replace('X10_LABEL', re.search(r'#define X10_LABEL (.*)', sc).group(1))
    return ''.join(re.sub(r'\\x([0-9a-fA-F]{2})', lambda m: chr(int(m.group(1), 16)), p) for p in re.findall(r'"((?:[^"\\]|\\.)*)"', s))
LABELS = set(re.findall(r'\{ "([^"]+)", "(?:System|Display Settings|Power Properties|CSV Format|System > CG100\+)"', sc))
LABELS |= set(c_str(m) for m in re.findall(r'\[SI_\w+\]\s*= \{ ((?:X10_LABEL|"(?:[^"\\]|\\.)*"\s*)+),', sc))

def env(extra=None):
    e = dict(os.environ, SIM_APP='os')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_LOWER', 'SIM_SLOW', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_STORE', 'SIM_FULL',
              'SIM_COST', 'SIM_SEARCHLOG', 'SIM_NOEVCACHE'):
        e.pop(k, None)
    e.update(extra or {})
    return e

def hashes(sim, keys, store):
    with tempfile.TemporaryDirectory() as st:
        x = {'SIM_COST': '1'}
        if store: x['SIM_STORE'] = st
        p = subprocess.run([sim] + keys.split(), env=env(x), capture_output=True, timeout=600)
    rows = [l.split() for l in p.stderr.decode('latin1').splitlines() if l.startswith('COST ')]
    return [r[12] if len(r) > 12 else '' for r in rows]

def screen(sim, keys, store):
    with tempfile.TemporaryDirectory() as st:
        x = {'SIM_TEXTLOG': '1', 'SIM_SLOW': '1'}
        if store: x['SIM_STORE'] = st
        p = subprocess.run([sim] + keys.split(), env=env(x), capture_output=True, timeout=600)
    err = p.stderr.decode('latin1')
    i = err.rfind('\nKEY ')
    txt = [tuple(l.split(' ', 3)[1:]) for l in err[i:].splitlines() if l.startswith('TEXT ') and len(l.split(' ', 3)) == 4]
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', p.stdout)
    return txt, (int(m.group(1)), int(m.group(2)), p.stdout[m.end():]) if m else None

def logged(s):    # as the sim's TEXT log writes a string: bytes outside 0x20-0x7e as \xHH
    return ''.join(c if 0x20 <= ord(c) < 0x7f else '\\x%02x' % ord(c) for c in s)
LOGGED = set(logged(l) for l in LABELS)

def setting_row(t):
    return t in LOGGED or t.split('  ')[0] in LOGGED

def explain(keys, store):
    (ta, a), (tb, b) = screen(MAIN, keys, store), screen(NEW, keys, store)
    if a is None or b is None or a[:2] != b[:2]: return 'no frame'
    extra = [t for t in tb if t not in ta]
    # (a query main found nothing for, that names a setting now: "No Match" gives way to the setting)
    gone = [t for t in ta if t not in tb and not (t[2] == 'No Match' and extra)]
    if gone: return 'text gone: %s' % gone[:3]
    if any(not (setting_row(s) or s == 'CG100+') for x, y, s in extra): return 'text added: %s' % extra[:3]
    y0 = min([int(y) for x, y, s in extra], default=10 ** 6)
    if extra and any(int(y) > y0 for x, y, s in ta if x in ('44', '36') and not setting_row(s) and s != 'CG100+'):
        return 'a row moved under an added one'
    w, h, da = a
    db = b[2]
    bad = []
    for i in range(0, len(da), 3):
        if da[i:i + 3] != db[i:i + 3]:
            x, y = (i // 3) % w, (i // 3) // w
            if 343 <= x <= 358 or 376 <= x <= 384 or y >= y0 - 4: continue
            bad.append((x, y))
    return 'pixels: %d outside, first %s' % (len(bad), bad[:3]) if bad else ''



def one(seq):
    name, lead, keys, extra = seq
    store = dict(extra).get('store', 0)
    full = (lead + ' ' + keys).strip().split()
    if name == 'theme':
        # perfbench's THEME route moved (System > CG100+). Main's own keys for it never reached the picker: in
        # Display Settings they opened Backlight Level, switched Full Screen on and moved the backlight. Not
        # comparable; themetest and set2test check the new route reaches the picker and picks the theme
        return name, -1, []
    ha, hb = hashes(MAIN, ' '.join(full), store), hashes(NEW, ' '.join(full), store)
    if name == 'start-up': ha, hb = ha[:1], hb[:1]
    diff = [i for i in range(min(len(ha), len(hb))) if ha[i] != hb[i]]
    if len(ha) != len(hb): return name, 0, ['%d screens, main %d' % (len(hb), len(ha))]
    probs = []
    off = len(hb) - len(full) if name != 'start-up' else 0     # (the first screens: before any key)
    for i in diff:
        k = i - off
        why = explain(' '.join(full[:k + 1] if k >= 0 and name != 'start-up' else (full if name == 'start-up' else [])), store)
        if why: probs.append('key %d (%s): %s' % (k + 1, full[k] if 0 <= k < len(full) else '-', why))
    return name, len(diff), probs

with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) // 2)) as ex:
    res = list(ex.map(one, seqs))
passed = sum(1 for n, d, p in res if not p)
screens = sum(d for n, d, p in res if d > 0)
for n, d, p in res:
    if d < 0: print('note %-28s not compared (its route moved: see the comment in one())' % n)
for n, d, p in res:
    if p or V: print('%s %-28s %d screens differ%s' % ('FAIL' if p else 'ok  ', n, d, (': ' + '; '.join(p[:3])) if p else ''))
print('screens that differ from main: %d, every one explained: %s' % (screens, 'yes' if passed == len(res) else 'no'))
print('set2prove: passed %d of %d' % (passed, len(res)))
