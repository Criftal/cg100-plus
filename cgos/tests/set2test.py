#!/usr/bin/env python3
"""SET2: settings you can find, and the Student / Advanced tube (REPORT-set2.md, SETTINGS-AUDIT.md).

1. route   every CG100+ setting from HOME by its new place: TAN (System), UP (the System Manager's last row,
           CG100+), OK, then DOWN to the row; OK does what the row says (a switch flips and is saved, a choice
           opens Casio's list popup, Theme opens the picker)
2. search  every setting search can list, typed by its name from HOME (CATALOG): the row is listed, and EXE on it
           opens the same page as the manual route (System's pages: the same frame) or the app's Settings list
           with that row lit (the same rows and values as the app's own SETTINGS key)
3. old     a CG100P.CFG written by main (tests/set2_main.cfg: Dark, Full Screen, Fast, Start in CG100+ on, Boot
           Screen off, Lowercase off, Unlimited Integers, Error Reasons, Exact ln and e on, set by main's old
           routes) loads unchanged: the page shows them, and a save keeps every old value (Level: Student)
4. level   Level: Student / Advanced both ways (saved, shown); Advanced changes no screen of opt1test's corpus
           (225 runs from HOME) but the Level row's own value; cg_advanced() is the extras and the setting; only
           settings, System and advanced.c know SI_LEVEL; the line saying what Advanced adds shows only when it
           adds something (SIM_ADVTEST)
5. casio   Casio's pages are Casio's with CG100+ on: Display Settings, Power Properties, Battery Settings,
           Calculate's Settings the same frames with the extras as without; the System Manager the same but
           its scrollbar (11 rows), its last row CG100+; nothing of it with the extras off
6. size    CGOS.g3a under 2 MiB (when built)
    python3 tests/set2test.py [-v] [--previews]      --previews: the PNGs in ~/dev/cg100/spec/set2/"""
import os, re, sys, struct, shutil, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('SET2_SIM', '../sim/build/sim')
V = '-v' in sys.argv
passed = total = 0
def check(name, ok, why=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if V or not ok: print('%s %-44s %s' % ('ok  ' if ok else 'FAIL', name, str(why)[:300]))

AK = ['XTT', 'FRAC', 'SQRT', 'POW', 'SQUARE', 'EXP', 'COMMA', 'SIN', 'COS', 'TAN', 'LPAR', 'RPAR', '7', '8', '9', '4', '5',
      '6', 'MUL', 'DIV', '1', '2', '3', 'PLUS', 'MINUS', '0']
def word(s):
    """a name as search takes it: its letters, a space (DOT) between words"""
    ws = re.findall(r'[a-z]+', s.lower())
    return ' DOT '.join(' '.join(AK[ord(c) - 97] for c in w) for w in ws)

def run(keys, store=None, cfg=None, **kw):
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1', SIM_SLOW='1')
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_LOWER', 'SIM_THEME', 'SIM_STORE', 'SIM_FULL', 'SIM_ADVTEST', 'SIM_SEARCHLOG'):
        e.pop(k, None)
    e.update({k: str(v) for k, v in kw.items()})
    tmp = None
    if store is None and cfg is not None:
        tmp = store = tempfile.mkdtemp(prefix='set2')
    if store is not None:
        e['SIM_STORE'] = store
        if cfg is not None: open(os.path.join(store, 'CG100P.CFG'), 'wb').write(cfg)
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=300)
    if tmp: shutil.rmtree(tmp, ignore_errors=True)
    return p.returncode, p.stdout, p.stderr.decode('latin1')

def last(err):
    i = err.rfind('\nKEY ')
    return err[i:] if i >= 0 else err
def texts(err):
    return [(int(a), int(b), c) for a, b, c in (l.split(' ', 3)[1:] for l in last(err).splitlines()
            if l.startswith('TEXT ') and len(l.split(' ', 3)) == 4)]
def ppm(out):
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', out)
    return (int(m.group(1)), int(m.group(2)), out[m.end():]) if m else (0, 0, b'')
def pixel(out, x, y):
    w, h, d = ppm(out)
    i = 3 * (w * y + x)
    return tuple(d[i:i + 3]) if 0 <= x < w and 0 <= y < h else None
def logged(s):    # as the sim's TEXT log writes a string: bytes outside 0x20-0x7e as \xHH
    return ''.join(c if 0x20 <= ord(c) < 0x7f else '\\x%02x' % ord(c) for c in s)
def lit(out, err, label):
    """the row named label is lit: Casio's black bar just left of its name"""
    label = logged(label)
    t = [(x, y) for x, y, s in texts(err) if s == label or s.split('  ')[0] == label]
    return bool(t) and pixel(out, t[-1][0] - 3, t[-1][1] + 8) == (0, 0, 0)

src = open('../src/settings.h').read()
_enum = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
SI = re.findall(r'\bSI_\w+', _enum[_enum.index('SI_ANGLE'):_enum.index('SI_COUNT')])
def si(name): return SI.index(name)
def cfg_of(store):
    f = os.path.join(store, 'CG100P.CFG')
    return open(f, 'rb').read() if os.path.exists(f) else None
def make_cfg(values, full=0, count=None):
    """a CG100P.CFG as settings.c writes it: values {SI_NAME: v} over the factory ones read from a fresh save"""
    base = bytearray(FRESH)
    for k, v in values.items(): base[12 + si(k)] = v
    if count is not None: base[5] = count
    base[6] = full
    s = 0x5a
    for b in base[:92]: s = (s * 31 + b) & 0xffffffff
    base[92:96] = struct.pack('<I', s)
    return bytes(base)

# a factory CG100P.CFG (the Level popup opened and left as it was makes no file: Student picked twice does)
st = tempfile.mkdtemp(prefix='set2f')
run('TAN UP OK OK DOWN OK OK OK', store=st)
FRESH = cfg_of(st)
shutil.rmtree(st)
check('a CG100P.CFG is written (%d bytes, count %d = SI_COUNT %d)' % (len(FRESH or b''), (FRESH or b'??????')[5], len(SI)),
      FRESH and len(FRESH) == 96 and FRESH[5] == len(SI))

#--- 1. route ---------------------------------------------------------------------------------------------------
CG = 'TAN UP OK'
ROWS = [('Level', 'SI_LEVEL', 'list'), ('Theme', 'SI_THEME', 'theme'), ('Full Screen', None, 'full'),
        ('Power-off Animation', 'SI_OFFANIM', 'tog'), ('Power Mode', 'SI_POWERMODE', 'list'), ('Start in CG100+', 'SI_BOOTSTART', 'tog'),
        ('Lowercase Letters', 'SI_LOWER', 'tog'), ('Unlimited Integers', 'SI_BIGINT', 'tog'), ('Error Reasons', 'SI_REASONS', 'tog'),
        ('Exact ln and e', 'SI_EXACTLOG', 'tog')]
rc, out, err = run('TAN UP')
check('route: System Manager\'s last row is CG100+, lit by UP from the top', lit(out, err, 'CG100+'), texts(err)[-2:])
rc, out, err = run(CG)
heads = [s for x, y, s in texts(err) if x == 0]
check('route: the page is "CG100+", Level first, headings Look, Power', heads[:3] == ['CG100+', 'Look', 'Power'] and lit(out, err, 'Level'), heads)
def route_one(k):
    name, item, kind = ROWS[k]
    keys = CG + ' DOWN' * k
    st = tempfile.mkdtemp(prefix='set2r')
    rc, out, err = run(keys, store=st)
    on_row = lit(out, err, name)
    rc2, out2, err2 = run(keys + ' OK', store=st)
    after = cfg_of(st)
    shutil.rmtree(st)
    t2 = [s for x, y, s in texts(err2)]
    if kind == 'tog': did = after is not None and after[12 + si(item)] == (0 if FRESH[12 + si(item)] else 1)
    elif kind == 'full': did = after is not None and after[6] == 1
    elif kind == 'theme': did = 'Theme' in t2 and 'Dark' in t2
    else: did = (name + ':') in t2
    return name, keys, on_row, did, t2[-4:]
with ThreadPoolExecutor(8) as ex:
    for name, keys, on_row, did, t2 in ex.map(route_one, range(len(ROWS))):
        check('route: %s (%s)' % (name, keys), on_row, 'not lit')
        check('route: %s: OK does it' % name, did, t2)
for k, (name, item, kind) in enumerate(ROWS):
    if kind == 'tog':
        st = tempfile.mkdtemp(prefix='set2t')
        run(CG + ' DOWN' * k + ' OK OK', store=st)
        c = cfg_of(st)
        shutil.rmtree(st)
        check('route: %s: OK twice is as it was (saved)' % name, c and c[12 + si(item)] == FRESH[12 + si(item)])
# the moved rows are gone from their old places
for what, keys, gone in (('Display Settings', 'TAN DOWN DOWN DOWN DOWN OK', ('Full Screen', 'Theme')),
                         ('Power Properties', 'TAN DOWN DOWN DOWN DOWN DOWN OK DOWN', ('Start in CG100+:', 'Boot Screen:')),
                         ('Battery Settings', 'TAN DOWN DOWN DOWN DOWN DOWN DOWN OK DOWN', ('Power Mode',)),
                         ('Calculate\'s Settings', '1 SETTINGS UP', ('Lowercase Letters', 'Unlimited Integers', 'Error Reasons', 'Exact ln and e'))):
    rc, out, err = run(keys)
    t = ' | '.join(s for x, y, s in texts(err))
    check('route: %s no longer has %s' % (what, ', '.join(gone)), rc == 0 and t and not any(g in t for g in gone), t[-200:])

#--- 2. search --------------------------------------------------------------------------------------------------
rc, out, err = run('CATALOG ' + word('a'), SIM_SETLIST=1)
SETROWS = [l.split(' ', 1)[1].split('|') for l in err.splitlines() if l.startswith('SETROW ')]
check('search: settings_search lists %d settings' % len(SETROWS), len(SETROWS) >= 45, len(SETROWS))
SA = {'Calculate': 0, 'Equation': 1, 'Distribution': 2, 'Statistics': 3, 'Graph&Table': 4, 'Num Ineq': 5, 'Recursion': 6}
APPKEY = {'Calculate': '1', 'Equation': '2', 'Distribution': '3', 'Statistics': '4', 'Graph&Table': '5', 'Num Ineq': '6', 'Recursion': '7'}
SYSROUTE = {'Backlight Level': 'TAN DOWN DOWN DOWN DOWN OK OK', 'Auto Power Off': 'TAN DOWN DOWN DOWN DOWN DOWN OK',
            'Backlight': 'TAN DOWN DOWN DOWN DOWN DOWN OK DOWN', 'Battery Settings': 'TAN DOWN DOWN DOWN DOWN DOWN DOWN OK',
            'Separator': 'TAN UP UP UP UP OK', 'Decimal Separator': 'TAN UP UP UP UP OK DOWN',
            'Import Sub Name': 'TAN UP UP UP UP OK DOWN DOWN', 'Capture Format': 'TAN UP UP UP OK', 'Language': 'TAN DOWN DOWN OK',
            'Country': 'TAN DOWN DOWN DOWN OK', 'User Name': 'TAN UP UP OK', 'Reset': 'TAN OK', 'CG100+': CG}
for k, (name, item, kind) in enumerate(ROWS): SYSROUTE[name] = CG + ' DOWN' * k
POS = {}
def search_one(row):
    i, label, where, at = int(row[0]), row[1], row[2], int(row[3])
    q = word(label)
    rc, out, err = run('CATALOG ' + q, SIM_SEARCHLOG=1)
    s = [l for l in err.splitlines() if l.startswith('SEARCH ')]
    ids = [int(x) for x in s[-1].rsplit(':', 1)[1].split()] if s else []
    if 0xE000 + i not in ids: return i, label, where, None, False, 'not listed for "%s"' % q
    p = ids.index(0xE000 + i)
    rc, out, err = run('CATALOG ' + q + ' DOWN' * p + ' EXE')
    if where.endswith(' Settings') and where[:-len(' Settings')] in APPKEY:
        app = where[:-len(' Settings')]
        # the app's own SETTINGS key, DOWN to the row: the same list, scrolled the same, the same values
        # (settingstest's SIM_SETTINGS hook: that app's list from Calculate's SETTINGS key)
        rc2, out2, err2 = run('1 SETTINGS' + ' DOWN' * at, SIM_SETTINGS=SA[app])
        def pop(e):
            t = texts(e)
            k = max([j for j, (x, y, s) in enumerate(t) if s == 'Settings'] + [0])
            return t[k:]
        ok = lit(out, err, label) and pop(err) == pop(err2)
        return i, label, where, p, ok, 'not lit or not that list: %s / %s' % (pop(err)[:3], pop(err2)[:3])
    rc2, out2, err2 = run(SYSROUTE[label])
    return i, label, where, p, rc == 0 and out == out2, 'not the page the route opens'
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(search_one, SETROWS))
for i, label, where, p, ok, why in res:
    POS[(label, where)] = p
    check('search: "%s" (%s) row %s, EXE opens it' % (label, where, p if p is None else p + 1), ok, why)
check('search: every CG100+ setting is on the first two pages (10 rows) for its name',
      all(POS.get((n, 'System > CG100+'), 99) < 10 for n, _, _ in ROWS), {n: POS.get((n, 'System > CG100+')) for n, _, _ in ROWS})
# from Calculate too (SHIFT CATALOG), coming back to Calculate after
rc, out, err = run('1 SHIFT CATALOG ' + word('grid') + ' EXE BACK')
check('search: from Calculate, a setting\'s list closes back to Calculate', rc == 0 and out == run('1')[1])
rc, out, err = run('1 SHIFT CATALOG ' + word('theme') + ' EXE BACK')
rc2, out2, err2 = run('1')
check('search: from Calculate, System > CG100+ and BACK: Calculate again', rc == 0 and out == out2)
rc, out, err = run('CATALOG ' + word('theme') + ' EXE HOME')
rc2, out2, err2 = run('')
check('search: HOME on a page opened by search is HOME', rc == 0 and out == out2)
# a setup field's search (commands only) lists no setting
rc, out, err = run('1 SHIFT CATALOG ' + word('theme'), SIM_SEARCHLOG=1)
s = [l for l in err.splitlines() if l.startswith('SEARCH ')]
check('search: settings are listed after every other row', s and all(
    (lambda ids: ids == sorted(ids, key=lambda x: 0xE000 <= x < 0xF000))([int(x) for x in l.rsplit(':', 1)[1].split()]) for l in s))

#--- 3. old -----------------------------------------------------------------------------------------------------
OLD = open('set2_main.cfg', 'rb').read()
check('old: the fixture is main\'s (CG13, count %d: no Level)' % OLD[5], OLD[:4] == b'31GC' and OLD[5] == si('SI_LEVEL'))
want = {'SI_THEME': 1, 'SI_BOOTSTART': 1, 'SI_POWERMODE': 2, 'SI_LOWER': 0, 'SI_OFFANIM': 0, 'SI_BIGINT': 1, 'SI_REASONS': 1, 'SI_EXACTLOG': 1}
check('old: it holds what main\'s routes set', OLD[6] == 1 and all(OLD[12 + si(k)] == v for k, v in want.items()),
      {k: OLD[12 + si(k)] for k in want})
st = tempfile.mkdtemp(prefix='set2o')
rc, out, err = run(CG, store=st, cfg=OLD)
t = [s for x, y, s in texts(err)]
check('old: System > CG100+ shows Student, Dark', 'Student' in t and 'Dark' in t, t)
rc, out, err = run(CG + ' DOWN DOWN DOWN DOWN', store=st)
check('old: ... and Power Mode Fast', 'Fast' in [s for x, y, s in texts(err)])
run(CG + ' OK DOWN OK OK OK', store=st)        # Level: Advanced, then Student again: saved twice
c = cfg_of(st)
check('old: saved again, every old value kept (and Full Screen), Level Student',
      c and c[12:12 + OLD[5]] == OLD[12:12 + OLD[5]] and c[6] == 1 and c[12 + si('SI_LEVEL')] == 0 and c[5] == len(SI),
      [(SI[j], OLD[12 + j], c[12 + j]) for j in range(OLD[5]) if c and c[12 + j] != OLD[12 + j]][:5])
# each moved switch shows as it was saved: its frame is the frame of the same page with it set by the new route
def frame_of(keys, cfg):
    return run(keys, cfg=cfg)[1]
for k, (name, item, kind) in enumerate(ROWS):
    if kind != 'tog': continue
    old_v = OLD[12 + si(item)]
    mine = make_cfg({item: old_v}, full=0)
    a = frame_of(CG + ' DOWN' * k, make_cfg({kk: OLD[12 + si(kk)] for kk in want if kk != 'SI_THEME'}, full=0, count=si('SI_LEVEL')))
    b = frame_of(CG + ' DOWN' * k, make_cfg({kk: OLD[12 + si(kk)] for kk in want if kk != 'SI_THEME'}, full=0))
    check('old: %s shows %s from a file without Level' % (name, 'On' if old_v else 'Off'), a and a == b)
shutil.rmtree(st)
rc, out, err = run('1 ' + ' '.join(['ALPHA', 'XTT']), cfg=OLD)
check('old: Lowercase Letters off is still off (ALPHA A is A)', any(s == 'A' or s.startswith('A') for x, y, s in texts(err)) or 'SHOWN' not in last(err))

#--- 4. level ---------------------------------------------------------------------------------------------------
st = tempfile.mkdtemp(prefix='set2l')
rc, out, err = run(CG + ' OK', store=st)
t = [s for x, y, s in texts(err)]
check('level: OK on Level: Casio\'s popup "Level:" Student, Advanced, Student checked', t[-3:] == ['Level:', 'Student', 'Advanced'], t[-4:])
rc, out, err = run(CG + ' OK DOWN OK', store=st)
c = cfg_of(st)
check('level: Advanced picked: saved (1) and shown', c and c[12 + si('SI_LEVEL')] == 1 and 'Advanced' in [s for x, y, s in texts(err)])
ADV = c
rc, out, err = run(CG + ' OK OK', store=st)
c = cfg_of(st)
check('level: Student picked again: saved (0) and shown', c and c[12 + si('SI_LEVEL')] == 0 and 'Student' in [s for x, y, s in texts(err)])
STU = c
shutil.rmtree(st)
check('level: the two files differ only in Level', ADV and STU and [j for j in range(96) if ADV[j] != STU[j] and j < 92] == [12 + si('SI_LEVEL')])
rc, out, err = run(CG, SIM_ADVTEST=1)
t = [s for x, y, s in texts(err)]
check('level: with something to add, a line under Level says what', 'Advanced adds: Test entry' in t and t.index('Advanced adds: Test entry') == t.index('Student') + 1, t[:6])
rc, out, err = run(CG)
check('level: with nothing to add (today), no line', not any(s.startswith('Advanced adds') for s in [s for x, y, s in texts(err)]))
# Advanced changes nothing: opt1test's corpus, the same screens key by key with Level Student and Advanced
pb = open('perfbench.py').read().split('\nSIM = ')[0]
ns = {'__file__': os.path.abspath('perfbench.py')}
exec(compile(pb, 'perfbench.py', 'exec'), ns)
seqs = [(s[0], s[2] + ' ' + s[3]) for s in ns['SEQ']]
for l in open('opt1_corpus.txt'):
    n, k = l.rstrip('\n').split(' ', 1)
    seqs.append((n, k))
def hashes(keys, cfg):
    st = tempfile.mkdtemp(prefix='set2h')
    open(os.path.join(st, 'CG100P.CFG'), 'wb').write(cfg)
    e = dict(os.environ, SIM_APP='os', SIM_COST='1', SIM_STORE=st)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_LOWER', 'SIM_SLOW', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_FULL'): e.pop(k, None)
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=600)
    shutil.rmtree(st, ignore_errors=True)
    return [l.split()[12] for l in p.stderr.decode('latin1').splitlines() if l.startswith('COST ') and len(l.split()) > 12]
def same(seq):
    n, keys = seq
    a, b = hashes(keys.strip(), STU), hashes(keys.strip(), ADV)
    bad = [i for i in range(max(len(a), len(b))) if i >= len(a) or i >= len(b) or a[i] != b[i]]
    if bad and n == 'theme':     # (its route shows the Level row: those screens may differ by its value alone)
        bad = [i for i in bad if 'Level' not in [s for x, y, s in texts(run(' '.join(keys.split()[:i - (len(a) - len(keys.split()))  + 1]), cfg=ADV)[2])]]
    return n, len(a), bad
with ThreadPoolExecutor(max_workers=max(2, (os.cpu_count() or 4) // 2)) as ex:
    rs = list(ex.map(same, seqs))
for n, k, bad in rs:
    check('level: Advanced = Student: %s (%d screens)' % (n, k), k > 0 and not bad, bad[:5])
csrc = open('../src/advanced.c').read()
check('level: cg_advanced() is the extras and Level Advanced', re.search(r'return os_extras && set_v\[SI_LEVEL\] == 1;', csrc) is not None)
users = sorted(f for f in os.listdir('../src') if f.endswith(('.c', '.h')) and 'SI_LEVEL' in open('../src/' + f, encoding='latin1').read())
check('level: only settings, System and advanced.c know SI_LEVEL (no Student screen reads it)', users == ['advanced.c', 'settings.c', 'settings.h', 'sysapp.c'], users)
check('level: no part of CG100+ asks cg_advanced() yet (Advanced adds nothing: an empty hook)',
      [f for f in os.listdir('../src') if f.endswith('.c') and f != 'advanced.c' and 'cg_advanced()' in open('../src/' + f, encoding='latin1').read()] == [])

#--- 5. casio ---------------------------------------------------------------------------------------------------
for what, keys in (('Display Settings', 'TAN DOWN DOWN DOWN DOWN OK'), ('Power Properties', 'TAN DOWN DOWN DOWN DOWN DOWN OK'),
                   ('Power Properties, 2nd row', 'TAN DOWN DOWN DOWN DOWN DOWN OK DOWN'),
                   ('Battery Settings', 'TAN DOWN DOWN DOWN DOWN DOWN DOWN OK'), ('Calculate\'s Settings', '1 SETTINGS'),
                   ('Calculate\'s Settings, last row', '1 SETTINGS UP')):
    a, b = run(keys)[1], run(keys, SIM_VANILLA=1)[1]
    check('casio: %s with CG100+ on is the plain OS\'s frame' % what, a and a == b)
for what, keys in (('top', 'TAN'), ('Display Settings lit', 'TAN DOWN DOWN DOWN DOWN'), ('User Name lit', 'TAN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN')):
    a, b = ppm(run(keys)[1]), ppm(run(keys, SIM_VANILLA=1)[1])
    cols = sorted(set((i // 3) % a[0] for i in range(0, len(a[2]), 3) if a[2][i:i + 3] != b[2][i:i + 3]))
    check('casio: System Manager (%s): only the scrollbar differs (x %s)' % (what, cols[:1] + cols[-1:]), a[0] and cols and min(cols) >= 376, cols[:6])
rc, out, err = run('TAN UP', SIM_VANILLA=1)
check('casio: with the extras off, no CG100+ row (UP is User Name)', lit(out, err, 'User Name') and 'CG100+' not in [s for x, y, s in texts(err)])

#--- 6. size ----------------------------------------------------------------------------------------------------
g3a = '../CGOS.g3a'
if os.path.exists(g3a):
    check('size: CGOS.g3a %d bytes, under 2 MiB' % os.path.getsize(g3a), os.path.getsize(g3a) < 2 * 1024 * 1024)

#--- previews ---------------------------------------------------------------------------------------------------
if '--previews' in sys.argv:
    from PIL import Image
    import io
    out_dir = os.path.expanduser('~/dev/cg100/spec/set2')
    os.makedirs(out_dir, exist_ok=True)
    shots = [('01-system-manager-top', 'TAN'), ('02-system-manager-cg100plus', 'TAN UP'), ('03-cg100plus-top', CG),
             ('04-cg100plus-bottom', CG + ' UP'), ('05-level-popup', CG + ' OK'), ('06-level-advanced', CG + ' OK DOWN OK'),
             ('07-power-mode-popup', CG + ' DOWN DOWN DOWN DOWN OK'), ('08-theme-picker', CG + ' DOWN OK'),
             ('09-display-settings', 'TAN DOWN DOWN DOWN DOWN OK'), ('10-power-properties', 'TAN DOWN DOWN DOWN DOWN DOWN OK'),
             ('11-battery-settings', 'TAN DOWN DOWN DOWN DOWN DOWN DOWN OK'), ('12-calculate-settings', '1 SETTINGS UP'),
             ('13-search-theme', 'CATALOG ' + word('theme')), ('14-search-level', 'CATALOG ' + word('level')),
             ('15-search-decimal-places', 'CATALOG ' + word('decimal places')), ('16-search-grid-opened', 'CATALOG ' + word('grid') + ' EXE')]
    for theme in ('light', 'dark'):
        for name, keys in shots:
            rc, out, err = run(keys, SIM_THEME=theme) if theme == 'dark' else run(keys)
            if out: Image.open(io.BytesIO(out)).convert('RGB').save(os.path.join(out_dir, '%s-%s.png' % (name, theme)))
    print('previews: %d PNGs in %s' % (2 * len(shots), out_dir))

print('set2test: passed %d of %d' % (passed, total))
