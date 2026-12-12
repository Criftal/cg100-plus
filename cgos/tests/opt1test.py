#!/usr/bin/env python3
"""OPT1: the optimisation pass changed no screen and no result (REPORT-opt1.md).

1. Screens: every key of the speed benchmark (perfbench.py) and of the novice critics' key files
   (opt1_corpus.txt, 194 sequences from HOME) leaves the screen it left on main b8941a7: the hash of
   VRAM on the sim's COST line, against opt1_screens.txt. One check a sequence.
2. Search: every list SHIFT CATALOG finds (from Calculate and from a setup field), for 1,500 words
   and questions typed letter by letter, is main's (opt1_search_keys.txt, opt1_search.txt: the
   SIM_SEARCHLOG lines' md5 per run). One check a run.
3. The line cache (eval.c ec_*): ev_value with it and without it (SIM_NOEVCACHE=1) gives the same
   ok, result bits and reason for 1,200 made-up expressions and bad lines, x at 40 values, Radian
   and Degree (sim --value, opt1_exprs.txt). One check per 100 lines.
4. Speed (SIM_COST): the keys each fix was for cost under a bound main is far over.

    tests/opt1test.py [-v]          tests/opt1test.py --update   (screens and search from this build)"""
import hashlib, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('OPT1_SIM', '../sim/build/sim')     # (OPT1_SIM: another build, e.g. main's)
V = '-v' in sys.argv
UPDATE = '--update' in sys.argv
passed = total = 0
def check(name, ok, why=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if V or not ok: print('%s %-28s %s' % ('ok  ' if ok else 'FAIL', name, why))

def env(extra=None):
    e = dict(os.environ, SIM_APP='os')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_LOWER', 'SIM_SLOW', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_STORE', 'SIM_FULL',
              'SIM_COST', 'SIM_SEARCHLOG', 'SIM_NOEVCACHE'):
        e.pop(k, None)
    if extra: e.update(extra)
    return e

def costs(keys, extra=None):
    p = subprocess.run([SIM] + keys.split(), env=env(dict(extra or {}, SIM_COST='1')), capture_output=True, timeout=600)
    return [l.split() for l in p.stderr.decode('latin1').splitlines() if l.startswith('COST ')]

#--- 1. screens ---------------------------------------------------------------------------------
src = open('perfbench.py').read().split('\nSIM = ')[0]           # the sequences only (not main())
ns = {'__file__': os.path.abspath('perfbench.py')}
exec(compile(src, 'perfbench.py', 'exec'), ns)
seqs = [(s[0], s[2], s[3], s[4]) for s in ns['SEQ']]
for l in open('opt1_corpus.txt'):
    name, keys = l.rstrip('\n').split(' ', 1)
    seqs.append((name, '', keys, {}))
want = {}
for l in open('opt1_screens.txt'):
    n, h = l.split()
    want[n] = h.split(',')
def screens(seq):
    name, lead, keys, extra = seq
    extra = dict(extra)
    store = extra.pop('store', 0)
    nk = len(keys.split())
    with tempfile.TemporaryDirectory() as st:
        x = {'SIM_STORE': st} if store else {}
        rows = costs((lead + ' ' + keys).strip(), x)
        if name == 'save-resume':
            rows = rows[len(rows) - nk:] + costs('RIGHT', x)[:1]
        elif name == 'start-up': rows = rows[:1]
        else: rows = rows[len(rows) - nk:]
    return name, [r[12] if len(r) > 12 else '' for r in rows]
with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) // 2)) as ex:
    got = dict(ex.map(screens, seqs))
if UPDATE:
    open('opt1_screens.txt', 'w').write(''.join('%s %s\n' % (s[0], ','.join(got[s[0]])) for s in seqs))
for s in seqs:
    g, w = got[s[0]], want.get(s[0], [])
    bad = [i for i in range(max(len(g), len(w))) if i >= len(g) or i >= len(w) or g[i] != w[i]]
    check('screens %s' % s[0], not bad and not UPDATE or UPDATE, '%d keys, %s' % (len(g), 'all as main' if not bad else 'key %d differs from main' % (bad[0] + 1)))

#--- 2. search ----------------------------------------------------------------------------------
def search(keys):
    p = subprocess.run([SIM] + keys.split(), env=env({'SIM_SEARCHLOG': '1'}), capture_output=True, timeout=600)
    s = [x for x in p.stderr.decode('latin1').split('\n') if x.startswith('SEARCH ')]
    # SET2: settings by name (ids 0xE000-0xEFFF, settings_search_*) are listed after everything else: with them
    # taken out each list must be main's exactly; one that is not at the end makes the run fail
    tail_ok = True
    for i, line in enumerate(s):
        head, ids = line.rsplit(':', 1)
        ids = ids.split()
        keep = [x for x in ids if not 0xE000 <= int(x) < 0xF000]
        tail_ok &= ids[:len(keep)] == keep
        s[i] = head + ':' + ''.join(' ' + x for x in keep)
    return '%d %s' % (len(s), hashlib.md5('\n'.join(s).encode('latin1')).hexdigest()) + ('' if tail_ok else ' (a setting not last)')
runs = [l.strip() for l in open('opt1_search_keys.txt') if l.strip()]
with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) // 2)) as ex:
    res = list(ex.map(search, runs))
if UPDATE: open('opt1_search.txt', 'w').write('\n'.join(res) + '\n')
exp = [l.strip() for l in open('opt1_search.txt') if l.strip()]
for i, (r, e) in enumerate(zip(res, exp)):
    check('search run %d' % (i + 1), r == e, '%s lists (main: %s)' % (r.split()[0], e.split()[0]))

#--- 3. the line cache --------------------------------------------------------------------------
lines = open('opt1_exprs.txt', encoding='latin1').read().split('\n')
if lines and lines[-1] == '': lines.pop()
for i in range(0, len(lines), 100):
    chunk = '\n'.join(lines[i:i + 100]) + '\n'
    a = subprocess.run([SIM, '--value'], input=chunk.encode('latin1'), env=env(), capture_output=True).stdout
    b = subprocess.run([SIM, '--value'], input=chunk.encode('latin1'), env=env({'SIM_NOEVCACHE': '1'}), capture_output=True).stdout
    n = len(lines[i:i + 100])
    check('line cache %d-%d' % (i + 1, i + n), a == b and a.count(b'\n') >= 80 * n, '%d values the same with and without the cache' % a.count(b'\n'))

#--- 4. speed -----------------------------------------------------------------------------------
W = ns['W']
G = ns['G']
def key_cost(keys, last):
    r = costs(keys)
    return [int(x[2]) + int(x[10]) for x in r[len(r) - last:]]
q = key_cost('1 SHIFT CATALOG ' + W('area of the shaded region'), 6)
check('cost search letter', q and max(q) < 10000000, 'the last letters of a long question: %s (main: 18-54M each)' % q)
q = key_cost('1 SHIFT CATALOG ' + W('stationary'), 10)
check('cost search word', q and max(q) < 4000000, 'each letter of STATIONARY: max %d (main: 7-19M)' % max(q))
q = key_cost('5 ' + G + ' NEXTTAB OK', 1)
check('cost graph draw', q and q[0] < 4000000, 'three graphs drawn: %s (main: 6.9M)' % q)
q = key_cost('5 ' + G + ' NEXTTAB OK RIGHT RIGHT UP', 3)
check('cost graph pan', q and max(q) < 3500000, 'each pan step: %s (main: 6.6-6.7M)' % q)
q = key_cost('5 ' + G + ' NEXTTAB OK TOOLS 2 1 DOWN UP OK', 1)
check('cost root', q and q[0] < 8000000, 'Graph Solve Root, the first root: %s (main: 12.7M)' % q)
q = key_cost('5 ' + ns['SC'] + ' NEXTTAB OK TOOLS 2 4', 1)
check('cost intersection', q and q[0] < 6000000, 'sin x and cos x, Intersection: %s (main: 7.9M)' % q)
q = key_cost('1 ' + ns['LONG'], 20)
check('cost typing', q and max(q) < 1450000, 'the last 20 keys of a long line: max %d (main: 1.52M)' % max(q))

# 5. Size (OPT1 pass 2): the shared pictures and the packed images
import hashlib, re as _re
def packed_images(path):
    t = open(path).read()
    arr = {m.group(1): m.group(2) for m in _re.finditer(r'static \w+ const (\w+)\[\d+\] = \{([^}]*)\};', t)}
    lz = {m.group(1): (m.group(2), m.group(3)) for m in _re.finditer(r'\{ &img_(\w+), (\w+), (\d+) \}', t)}
    out = {}
    for m in _re.finditer(r'bopti_image_t img_(\w+) = \{ (.*?)\(uint16_t \*\)(\w+) \};', t):
        n = m.group(1)
        out[n] = hashlib.md5(('%s|%s|%s|%s' % (m.group(2), arr[m.group(3)], arr[lz[n][0]], lz[n][1])).encode()).hexdigest()
    return out, list(arr.values())
imgs, arrays = packed_images('../src/packed_assets.c')
if UPDATE: open('opt1_packed.txt', 'w').write(''.join('%s %s\n' % kv for kv in sorted(imgs.items())))
want_p = dict(l.split() for l in open('opt1_packed.txt') if l.strip())
for n in sorted(want_p):
    check('packed image %s' % n, imgs.get(n) == want_p[n], 'its palette and packed pixels as on main')
check('packed images: no array twice', len(arrays) == len(set(arrays)), '%d arrays' % len(arrays))
srcs = {f: open(os.path.join('../src', f)).read() for f in os.listdir('../src') if f.endswith('.c')}
for name in ['badge_fk[6][22]', 'stroke_art[5][11]', 'frac_art[16]', 'mixed_art[16]', 'more_icon[24]']:   # (recur.c's more_icon[17] is another picture)
    where = sorted(f for f, t in srcs.items() if 'uint32_t const ' + name in t)
    check('shared picture %s' % name, where == ['art.c'], 'defined in %s' % ', '.join(where))
check('frac_icon_bits is frac_art', '#define frac_icon_bits frac_art' in open('../src/badges.h').read())

print('opt1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
