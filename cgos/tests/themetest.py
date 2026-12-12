#!/usr/bin/env python3
"""THEME1: the Theme setting (System > Display Settings > Theme) and its palettes (src/theme.c).
    tests/themetest.py [-v] [--sheets DIR]
1. Every palette: each text colour on its background has a WCAG contrast >= 4.5 (High Contrast: 7):
   ink/page, bar text/bar, lit row text/lit row, Casio's blue (titles)/page, grey text/page, ink/light-blue
   fill; the graph colours >= 3 on the page and told apart (CIE76 dE >= 20 between any two of black, blue,
   red, green, magenta, cyan, yellow); the grid shows on the page but less than a Cyan graph.
2. The tags (theme.h) are colours no Casio screen or picture uses (the scraped OS frames, the assets).
3. Light is Casio's own colours: frames with SIM_THEME=light are byte for byte the frames without it,
   vanilla and with CG100+'s additions.
4. The novice's route from HOME: System, Display Settings, Theme; the picker (THEME2: cards in the
   list's order, scrolls a row at a time, opens on the current theme); OK shows the theme at once, it is saved in CG100P.CFG and
   a restart starts in it. Vanilla (SIM_VANILLA) has no Theme row: the page is as before.
5. Old settings files: a CG13 record from before themes (one value fewer) loads, keeps its values, Light;
   a CG12 record loads, Light; a record with a theme past the list is refused (factory settings).
6. Every theme over the main screens: no crash, the theme is applied (the frame is not Light's), and
   every frame passes the simulator's readability check (sim.c theme_check: text on its surface keeps
   a contrast of 4.5 or Casio's own; strokes stay told apart, dE >= 10, and an icon's shades dE >= 3).
--sheets DIR: also writes a screenshot sheet per theme (DIR/<theme>.png) and one of all (DIR/all.png).
Prints 'passed N of M'."""
import io, itertools, math, os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = os.environ.get('THEME_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
SHEETS = sys.argv[sys.argv.index('--sheets') + 1] if '--sheets' in sys.argv else None

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def run(keys, vanilla=False, **kw):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_THEME', 'SIM_THEMECHECK', 'SIM_THEMELOG', 'SIM_FULL', 'SIM_PANEL'):
        env.pop(k, None)
    env.update(SIM_APP='os', SIM_TEXTLOG='1')
    if vanilla: env['SIM_VANILLA'] = '1'
    env.update(kw)
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=120, env=env)
    return p.returncode, p.stdout, p.stderr.decode('latin-1')

#--- 1. The palettes ---------------------------------------------------------------------

out = subprocess.run([SIM, '--palettes'], capture_output=True, text=True, env=dict(os.environ, SIM_APP='os')).stdout
m = re.search(r'SI_COUNT (\d+) SI_THEME (\d+) THEMES (\d+)', out)
SI_COUNT, SI_THEME, NTHEMES = map(int, m.groups())
PAL = []
for line in out.splitlines():
    if line.startswith('PAL '):
        i, name, rest = line[4:].split('|')
        PAL.append((name, {k: int(v, 16) for k, v in (kv.split('=') for kv in rest.split())}))
TAGS = [int(t, 16) for t in re.search(r'TAGS (.*)', out).group(1).split()]
GRID = {int(a): int(b, 16) for a, b in re.findall(r'GRID (\d+) ([0-9a-f]+)', out)}
check('palettes listed', len(PAL) == NTHEMES >= 12, '%d themes' % len(PAL))
check('Light is first', PAL[0][0] == 'Light' and PAL[1][0] == 'Dark')

def rgb(c):
    r, g, b = c >> 11, (c >> 5) & 63, c & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)
def lin(v):
    v /= 255
    return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
def lum(c):
    r, g, b = rgb(c)
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b)
def cr(a, b):
    x, y = lum(a), lum(b)
    return (max(x, y) + 0.05) / (min(x, y) + 0.05)
def lab(c):
    R, G, B = (lin(v) for v in rgb(c))
    X = (0.4124 * R + 0.3576 * G + 0.1805 * B) / 0.95047
    Y = 0.2126 * R + 0.7152 * G + 0.0722 * B
    Z = (0.0193 * R + 0.1192 * G + 0.9505 * B) / 1.08883
    f = lambda t: t ** (1 / 3) if t > 0.008856 else 7.787 * t + 16 / 116
    return (116 * f(Y) - 16, 500 * (f(X) - f(Y)), 200 * (f(Y) - f(Z)))

TEXT = [('ink', 'bg'), ('bar_ink', 'bar'), ('sel_ink', 'sel'), ('accent', 'bg'), ('muted', 'bg'), ('ink', 'hi')]
GRAPH = ['ink', 'accent', 'red', 'green', 'magenta', 'cyan', 'yellow']
TABLE = []
for i, (name, p) in enumerate(PAL):
    if i == 0:
        continue                # Light is Casio's own (its grey and red text are below 4.5: the OS's)
    need = 7 if name == 'High Contrast' else 4.5
    row = [name]
    for a, b in TEXT:
        v = cr(p[a], p[b])
        row.append(v)
        check('%s: %s on %s' % (name, a, b), v >= need, '%.2f (need %g)' % (v, need))
    for g in GRAPH[2:]:
        v = cr(p[g], p['bg'])
        row.append(v)
        check('%s: graph %s on page' % (name, g), v >= 3, '%.2f' % v)
    d, x, y = min((math.dist(lab(p[x]), lab(p[y])), x, y) for x, y in itertools.combinations(GRAPH, 2))
    row.append(d)
    check('%s: graph colours told apart' % name, d >= 20, 'closest %s/%s dE %.0f' % (x, y, d))
    g = GRID[i]
    check('%s: grid shows, quieter than Cyan' % name, 1.15 <= cr(g, p['bg']) < cr(p['cyan'], p['bg']),
          'grid %.2f cyan %.2f' % (cr(g, p['bg']), cr(p['cyan'], p['bg'])))
    TABLE.append(row)
if VERB:
    print('%-16s %s' % ('', ' '.join('%-8s' % ('%s/%s' % (a[:4], b[:4])) for a, b in TEXT)), 'red   green mag   cyan  yell  dE')
    for row in TABLE:
        print('%-16s %s' % (row[0], ' '.join('%-8.1f' % v for v in row[1:7])), ' '.join('%-5.1f' % v for v in row[7:12]), '%.0f' % row[12])

#--- 2. The tags are colours Casio never draws ----------------------------------------------

used = set()
paths = [os.path.join(dp, f) for top in ('../assets', 'ref/scrape/frames') if os.path.isdir(top)
         for dp, _, fs in os.walk(top) for f in fs if f.endswith('.png')]
for f in paths:
    for n, c in Image.open(f).convert('RGB').getcolors(1 << 20) or []:
        used.add(((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3))
for t in TAGS:
    check('tag %04x is no Casio colour' % t, t not in used, '%d pictures' % len(paths))
check('tags are distinct', len(set(TAGS)) == len(TAGS))

#--- 3. Light is Casio's colours ------------------------------------------------------------

GKEYS = 'RIGHT RIGHT RIGHT RIGHT OK XTT SQUARE MINUS 2 EXE SIN XTT EXE NEXTTAB EXE'
ROUTE = 'DOWN DOWN DOWN DOWN RIGHT RIGHT OK UP OK DOWN'     # SET2: System > CG100+ (the last row: UP), Theme
SCREENS = [         # (name, keys from HOME)
    ('HOME', ''),
    ('HOME page 2', 'PGDOWN PGDOWN'),
    ('Calculate', 'OK 1 FRAC 2 RIGHT PLUS SQRT 3 EXE SIN 3 0 EXE 2 POW'),
    ('Settings', 'OK SETTINGS'),
    ('Tools', 'OK TOOLS'),
    ('Catalog', 'OK CATALOG'),
    ('Search', 'SHIFT CATALOG'),
    ('Equation', 'RIGHT OK'),
    ('Graph functions', 'RIGHT RIGHT RIGHT RIGHT OK XTT SQUARE MINUS 2 EXE SIN XTT EXE'),
    ('Graph', GKEYS),
    ('Plot/Line Color', 'RIGHT RIGHT RIGHT RIGHT OK SETTINGS DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK'),
    ('Distribution', 'RIGHT RIGHT OK'),
    ('Statistics', 'RIGHT RIGHT RIGHT OK 1 EXE 2 EXE 3 EXE'),
    ('Theme', ROUTE + ' OK'),
]

def light_same(name, keys, vanilla):
    a = run(keys, vanilla)
    b = run(keys, vanilla, SIM_THEME='light')
    return a[0] == b[0] == 0 and a[1] == b[1]
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: (s[0], s[2], light_same(s[0], s[1], s[2])),
                      [(n, k, v) for n, k in SCREENS for v in (True, False)]))
for n, v, ok in res:
    check('Light = no theme: %s%s' % (n, ' (vanilla)' if v else ''), ok)

#--- 4. The route from HOME, saved, restarted --------------------------------------------------

rc, ppm, log = run(ROUTE)
check('System > CG100+ has a Theme row showing Light', rc == 0 and re.search(r'TEXT \d+ \d+ Theme\n', log)
      and re.search(r'TEXT \d+ \d+ Light\n', log))
rc, ppm, log = run('DOWN DOWN DOWN DOWN RIGHT RIGHT OK DOWN DOWN DOWN DOWN OK', vanilla=True)
check('vanilla Display Settings: Casio\'s one row (no Theme, no Full Screen: SET2, they are in System > CG100+)',
      rc == 0 and 'Theme' not in log and 'Full Screen' not in log and 'Backlight Level' in log)
rc, ppm, log = run(ROUTE + ' OK')
# THEME2: a full-screen picker, three cards a row, two rows: the names under them (Femboy's extras last)
ORDER = [n for n, p in PAL if not p.get('ex')] + [n for n, p in PAL if p.get('ex')]
def cards(log, after='KEY OK'):
    return [n for y, n in re.findall(r'TEXT \d+ (\d+) (.+)', log.split(after)[-1]) if int(y) > 100]
names = cards(log)
check('the picker: cards in order, the first 6 themes', names == ORDER[:6], str(names))
rc, ppm, log = run(ROUTE + ' OK DOWN DOWN')
last = cards(log, 'KEY DOWN')
check('the picker scrolls a row at a time (Forest in, Light out)', 'Forest' in last and 'Light' not in last, str(last))
def px(ppm, x, y):
    im = Image.open(io.BytesIO(ppm)).convert('RGB')
    r, g, b = im.getpixel((x, y))
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
def page_bg(ppm):
    """COMBO9: the page's most common colour (its rows moved: Power-off Animation is where one pixel was read)"""
    im = Image.open(io.BytesIO(ppm)).convert('RGB')
    r, g, b = max(set(im.getdata()), key=list(im.getdata()).count)
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
with tempfile.TemporaryDirectory() as st:
    rc, ppm, log = run(ROUTE + ' OK RIGHT OK', SIM_STORE=st)
    dark = PAL[1][1]
    check('OK on Dark: the page is Dark at once', rc == 0 and page_bg(ppm) == dark['bg'], '%04x' % page_bg(ppm))
    check('...and the row says Dark', re.search(r'TEXT \d+ \d+ Dark\n', log.split('KEY OK')[-1]) is not None)
    cfg = open(os.path.join(st, 'CG100P.CFG'), 'rb').read()
    check('saved in CG100P.CFG', len(cfg) > 12 + SI_THEME and cfg[12 + SI_THEME] == 1, 'value %d' % cfg[12 + SI_THEME])
    rc, ppm, log = run('', SIM_STORE=st)
    check('a restart starts in Dark (HOME)', rc == 0 and px(ppm, 200, 120) == dark['bg'], '%04x' % px(ppm, 200, 120))
    rc, ppm, log = run(ROUTE + ' OK', SIM_STORE=st)
    check('the picker opens on Dark, its name lit', re.search(r'TEXT \d+ \d+ Dark', log.split('KEY OK')[-1]) is not None
          and px(ppm, 200, 112) == dark['sel'], 'bar %04x' % px(ppm, 200, 112))
    rc, ppm, log = run(ROUTE + ' OK LEFT OK', SIM_STORE=st)
    rc, ppm, log = run('', SIM_STORE=st)
    check('back to Light: Casio\'s HOME again', rc == 0 and ppm == run('')[1])
    rc, ppm, log = run(ROUTE + ' OK RIGHT BACK', SIM_STORE=st)
    check('BACK leaves the theme as it was', page_bg(ppm) == 0xffff, '%04x' % page_bg(ppm))

#--- 5. Old settings files ----------------------------------------------------------------------

def cg13(values, count, full=0, theme=None):
    v = bytearray(80)
    v[:len(values)] = values
    if theme is not None: v[SI_THEME] = theme
    body = struct.pack('<IBBBBi', 0x43473133, 1, count, full, 0, 100) + bytes(v)
    s = 0x5a
    for b in body: s = (s * 31 + b) & 0xffffffff
    return body + struct.pack('<I', s)
factory = [0] * SI_COUNT
with tempfile.TemporaryDirectory() as st:
    open(os.path.join(st, 'CG100P.CFG'), 'wb').write(cg13(factory[:SI_COUNT - 1], SI_COUNT - 1, full=1))
    rc, ppm, log = run('', SIM_STORE=st, SIM_PANEL='1')
    check('a CG13 file from before themes loads (its Full Screen on)', rc == 0 and px(ppm, 2, 222) != 0, '%04x' % px(ppm, 2, 222))
    rc, ppm2, log = run(ROUTE, SIM_STORE=st)
    check('...in Light', re.search(r'TEXT \d+ \d+ Light\n', log) is not None)
    open(os.path.join(st, 'CG100P.CFG'), 'wb').write(cg13(factory, SI_COUNT, full=1, theme=NTHEMES))
    rc, ppm, log = run('', SIM_STORE=st, SIM_PANEL='1')
    check('a theme past the list: the file is refused (factory)', rc == 0 and px(ppm, 2, 222) == 0)
    open(os.path.join(st, 'CG100P.CFG'), 'wb').write(struct.pack('<IBBBBBBBB', 0x43473132, 1, 0, 0, 0, 1, 0, 0, 0))
    rc, ppm, log = run(ROUTE, SIM_STORE=st, SIM_PANEL='1')
    check('a CG12 file loads (Full Screen on), Light', rc == 0 and re.search(r'TEXT \d+ \d+ Light\n', log) is not None)

#--- 6. Every theme over the main screens ----------------------------------------------------------

def one(args):
    t, (sname, keys) = args
    with tempfile.NamedTemporaryFile('r', suffix='.log') as lg:
        rc, light, _ = run(keys, SIM_THEME=str(t), SIM_THEMECHECK='1', SIM_THEMELOG=lg.name)
        bad = open(lg.name).read().strip()
    rc2, shown, _ = run(keys, SIM_THEME=str(t))
    plain = run(keys)[1]
    return t, sname, rc == rc2 == 0, light == plain, shown != plain, bad, shown
jobs = [(t, s) for t in range(1, NTHEMES) for s in SCREENS]
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(one, jobs))
frames = {}
for t, sname, ok, same, differs, bad, shown in res:
    tag = '%s / %s' % (PAL[t][0], sname)
    same = same or sname == 'Theme'         # (its list has the theme checked: not Light's)
    p = PAL[t][1]                           # (High Contrast keeps a black-and-white screen as it is)
    differs = differs or (p['bg'], p['ink'], p['bar'], p['sel']) == (0xffff, 0, 0, 0)
    check(tag + ': runs, the theme shown, content as Light, readable', ok and same and differs and not bad,
          ('' if ok else 'CRASH ') + ('' if same else 'CONTENT DIFFERS ') + ('' if differs else 'NOT THEMED ') + bad[:300])
    frames[(t, sname)] = shown
for sname, keys in SCREENS:
    frames[(0, sname)] = run(keys)[1]

if SHEETS:
    os.makedirs(SHEETS, exist_ok=True)
    W, H, cols = 384, 216, 4
    def sheet(t, names):
        rows = (len(names) + cols - 1) // cols
        im = Image.new('RGB', (cols * (W + 8) + 8, rows * (H + 22) + 30), (40, 40, 40))
        d = ImageDraw.Draw(im)
        d.text((8, 8), 'Theme: %s' % PAL[t][0], fill=(255, 255, 255))
        for k, n in enumerate(names):
            x, y = 8 + (k % cols) * (W + 8), 30 + (k // cols) * (H + 22)
            im.paste(Image.open(io.BytesIO(frames[(t, n)])).convert('RGB'), (x, y))
            d.text((x, y + H + 4), n, fill=(220, 220, 220))
        return im
    main = [n for n, _ in SCREENS]
    for t in range(NTHEMES):
        sheet(t, main).save(os.path.join(SHEETS, '%02d-%s.png' % (t, PAL[t][0].lower().replace(' ', '-'))))
    # all themes, four screens each
    pick = ['HOME', 'Calculate', 'Settings', 'Graph']
    im = Image.new('RGB', (len(pick) * (W // 2 + 6) + 130, NTHEMES * (H // 2 + 6) + 6), (40, 40, 40))
    d = ImageDraw.Draw(im)
    for t in range(NTHEMES):
        y = 6 + t * (H // 2 + 6)
        d.text((6, y + H // 4), PAL[t][0], fill=(255, 255, 255))
        for k, n in enumerate(pick):
            im.paste(Image.open(io.BytesIO(frames[(t, n)])).convert('RGB').resize((W // 2, H // 2), Image.LANCZOS),
                     (124 + k * (W // 2 + 6), y))
    im.save(os.path.join(SHEETS, 'all.png'))

print('passed %d of %d' % (passed, total))
