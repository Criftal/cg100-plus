#!/usr/bin/env python3
r"""keys1test: button parity with the real fx-CG100 (OS 02.20), from the User's Guide and the key legends
(REPORT-keys1.md, KEYS-STATUS.md). Frames in tests/keys1_ref were saved from Casio's own OS (emulator,
~/dev/cg100/emu.sh, a US unit: HOME frames are compared on the status bar's icon only).
    tests/keys1test.py [-v] [word ...]
General  - SHIFT's, ALPHA's and CLIP's icon in the status bar on every screen (HOME, popups, menus) and
           gone again with the next key; SHIFT x10 (CAPTURE): the box over any screen, the screen kept, the
           file Capt\CaptNN.bmp written (a 384x216 bitmap), numbered on.
Calculate- SHIFT 0 (CLIP): the run lit, whole items, the cursor drawn and blinking at the moving end (lit
           with the run), UP/DOWN ignored, OK/EXE the Clipboard popup (Copy, Cut), DEL deletes the run;
           SHIFT . (PASTE); OK on a result also copies it; SHIFT FORMAT: the Format menu (FORMAT Key:
           Toggle) or the toggle (FORMAT Key: Format Menu); DEL held: one press as the OS, repeating with
           CG100+'s extras on (Sayer, 8 Dec: "what happened to hold delete? i liked that").
Graph&Table - CLIP in a row; SHIFT/ALPHA on a row: the icon, the row stays selected; SHIFT . on the Graph
           tab draws the clipboard's function over the graph (no row added).
Prints 'passed N of M'."""
import io, os, re, struct, subprocess, sys, tempfile, shutil
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = os.environ.get('KEYS1_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
words = [a for a in sys.argv[1:] if not a.startswith('-')]
REF = 'keys1_ref'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    if words and not any(w in name for w in words): return
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

def run(keys, app='calc', vanilla=True, **kw):
    env = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_STORE', 'SIM_ANS', 'SIM_SLOW', 'SIM_TEXTLOG', 'SIM_MATHLOG'): env.pop(k, None)
    env.update(SIM_APP=app, SIM_RAD='1', SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_SLOW='1')
    if vanilla: env['SIM_VANILLA'] = '1'
    env.update(kw)
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=env)
    return p.stdout, p.stderr.decode('latin-1')

def q(im):
    a = np.asarray(im.convert('RGB'), int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)
def img(ppm): return Image.open(io.BytesIO(ppm)).convert('RGB')
def off(a, b, box=None):
    """pixels that differ (in the panel's RGB565); box = (x0, y0, x1, y1) only that"""
    d = (q(a) != q(b)).any(axis=2)
    if box: d = d[box[1]:box[3], box[0]:box[2]]
    return int(d.sum())
def ref(n): return Image.open('%s/%s.png' % (REF, n)).convert('RGB')
def last_text(log):
    i = log.rfind('KEY ')
    return log[log.find('\n', i) + 1:] if i >= 0 else log

# A frame against the OS's. The cursor blinks: 'on' is the frame as the keys leave it, 'off' half a
# second later (each reference was taken in one phase: compared in that one, exactly)
def frame(name, keys, refn, app='calc', phase='on', allow=0, box=None, why=''):
    k = keys + (' PAUSE=500' if phase == 'off' else '')
    n = off(img(run(k, app)[0]), ref(refn), box)
    check(name, n <= allow, '%s: %s (%s phase) = the OS\'s %s: %d px off%s' % (why, keys, phase, refn, n, ' (allowed %d)' % allow if allow else ''))

# --- General -----------------------------------------------------------------------------------------
frame('gen-icon-home', 'SHIFT', 'gen-icon-home', 'os', box=(0, 0, 40, 23), why='SHIFT on HOME: its icon at x 16-38')
frame('gen-icon-catalog', 'CATALOG SHIFT', 'gen-icon-catalog', why='SHIFT over the Catalog popup')
frame('gen-icon-settings', 'SETTINGS SHIFT', 'gen-icon-settings', why='SHIFT over Settings')
frame('gen-icon-tools', 'TOOLS SHIFT', 'gen-icon-tools', why='SHIFT over Tools')
for keys, back, app in (('SHIFT SHIFT', '', 'os'), ('TOOLS SHIFT SHIFT', 'TOOLS', 'calc'), ('CATALOG ALPHA ALPHA', 'CATALOG', 'calc'),
                        ('TOOLS SHIFT DOWN', 'TOOLS DOWN', 'calc')):
    a, b = img(run(keys, app)[0]), img(run(back or 'PAUSE=1', app)[0])
    check('gen-icon-gone ' + keys, off(a, b) == 0, '%s: the icon goes with the next key (= %s): %d px' % (keys, back or 'nothing', off(a, b)))
a = img(run('TOOLS SHIFT ALPHA')[0])
al = Image.open('../assets/mod_alock.png').convert('RGB').crop((0, 0, 23, 23))
check('gen-icon-alock', off(a.crop((16, 0, 39, 23)), al) == 0, 'SHIFT ALPHA over a popup: the alpha lock icon')
frame('gen-capt-box', 'SHIFT EXP10', 'gen-capt-box', why='SHIFT x10: the capture box over Calculate (no SHIFT icon in it)')
frame('gen-capt-after', 'SHIFT EXP10 PAUSE=2000', 'calc-empty', why='... and after 1.94 s the screen as it was')
st = tempfile.mkdtemp()
try:
    _, log = run('1 PLUS 2 EXE SHIFT EXP10 PAUSE=2500 SHIFT EXP10 PAUSE=2500', SIM_STORE=st)
    names = sorted(os.listdir(os.path.join(st, 'Capt'))) if os.path.isdir(os.path.join(st, 'Capt')) else []
    check('gen-capt-files', names == ['Capt01.bmp', 'Capt02.bmp'], 'two captures: the folder Capt, Capt01.bmp and Capt02.bmp: %s' % names)
    if names:
        raw = open(os.path.join(st, 'Capt', names[0]), 'rb').read()
        hdr = raw[:2] == b'BM' and struct.unpack('<IiiHHI', raw[14:34]) == (40, 384, 216, 1, 16, 3)
        bm = Image.open(os.path.join(st, 'Capt', names[0])).convert('RGB')
        sc = img(run('1 PLUS 2 EXE')[0])
        check('gen-capt-bmp', hdr and bm.size == (384, 216) and off(bm, sc, (0, 0, 384, 23)) == 0,
              'Capt01.bmp: a 384x216 16-bit (565) bitmap of the screen (its status bar = the screen\'s): %s' % (bm.size,))
finally:
    shutil.rmtree(st)

# --- Calculate ---------------------------------------------------------------------------------------
C = '1 2 PLUS 3 4 LEFT LEFT LEFT SHIFT 0'
frame('calc-clip-start', C, 'calc-clip-start', phase='off', why='SHIFT 0: the CLIP icon, no run yet')
frame('calc-clip-right', C + ' RIGHT', 'calc-clip-right', phase='off', why='one item lit')
frame('calc-clip-right2', C + ' RIGHT RIGHT', 'calc-clip-right2', phase='off', why='two items')
frame('calc-clip-popup', C + ' RIGHT RIGHT OK', 'calc-clip-popup', why='OK: the Clipboard popup over the lit run, the icon gone')
frame('calc-clip-run', '1 2 3 4 5 LEFT LEFT LEFT LEFT SHIFT 0 RIGHT RIGHT', 'calc-clip-run', phase='off', why='a run inside the line')
F = '5 PLUS FRAC 2 DOWN 3 RIGHT PLUS 4 LEFT LEFT SHIFT 0'
frame('calc-clip-frac', F + ' LEFT', 'calc-clip-frac', why='a fraction lit whole, the cursor the line\'s height')
frame('calc-clip-frac-left2', F + ' LEFT LEFT', 'calc-clip-frac-left2', phase='off', why='fraction and +')
frame('calc-clip-frac-left4', F + ' LEFT LEFT LEFT LEFT', 'calc-clip-frac-left4', phase='off', why='to the start')
frame('calc-clip-up', '1 2 3 LEFT SHIFT 0 LEFT UP', 'calc-clip-up', phase='off', why='UP is ignored')
frame('calc-clip-exe', '1 2 3 LEFT SHIFT 0 LEFT UP LEFT EXE', 'calc-clip-exe', why='EXE opens the popup as OK')
for n, keys, ph in (('after-digit', '1 PLUS 3 SHIFT 0 LEFT', 'off'), ('op', '1 PLUS 3 SHIFT 0 LEFT LEFT', 'off'),
                    ('x-on', '1 XTT SHIFT 0 LEFT', 'on'), ('x3', '1 XTT PLUS 3 SHIFT 0 LEFT LEFT LEFT', 'off'),
                    ('after-rpar', 'LPAR 1 RPAR PLUS 3 SHIFT 0 LEFT LEFT', 'off'), ('all-on', '1 PLUS 3 SHIFT 0 LEFT LEFT LEFT', 'on'),
                    ('mul-on', '1 MUL 3 SHIFT 0 LEFT LEFT', 'on'), ('digit', '1 2 SHIFT 0 LEFT', 'off'),
                    ('xx-on', 'XTT XTT SHIFT 0 LEFT', 'on'), ('plus-x', '1 PLUS XTT SHIFT 0 LEFT', 'off'),
                    ('blink-off', '1 XTT SHIFT 0 LEFT PAUSE=500', 'on'), ('empty', '1 XTT SHIFT 0 LEFT RIGHT', 'off')):
    frame('calc-clip-' + n, keys, 'calc-clip-' + n, phase=ph, why='the cursor at the moving end, lit with the run (white)')
def line(keys, **kw):
    """the input line's text after the keys (SIM_MATHLOG)"""
    t = [l.split(' ', 3)[3] for l in last_text(run(keys, **kw)[1]).splitlines() if l.startswith('MATH ')]
    return t[-1:] or ['']
check('calc-copy-paste', '1+21+2' in line('1 PLUS 2 SHIFT 0 LEFT LEFT LEFT OK 1 SHIFT DOT'),
      'Copy, then SHIFT . at the cursor (the moving end): 1+21+2: %s' % line('1 PLUS 2 SHIFT 0 LEFT LEFT LEFT OK 1 SHIFT DOT'))
check('calc-cut', line('1 PLUS 2 SHIFT 0 LEFT LEFT OK 2') == ['1'] and line('1 PLUS 2 SHIFT 0 LEFT LEFT OK 2 SHIFT DOT') == ['1+2'],
      'Cut: the run goes, the cursor at its start (pasted back: 1+2): %s' % line('1 PLUS 2 SHIFT 0 LEFT LEFT OK 2'))
check('calc-clip-del', line('1 PLUS 2 SHIFT 0 LEFT LEFT DEL') == ['1'], 'DEL deletes the run: %s' % line('1 PLUS 2 SHIFT 0 LEFT LEFT DEL'))
check('calc-clip-ac', line('1 PLUS 2 SHIFT 0 LEFT LEFT AC') == ['1+2'], 'AC ends CLIP only: %s' % line('1 PLUS 2 SHIFT 0 LEFT LEFT AC'))
check('calc-paste-empty', off(img(run('SHIFT DOT')[0]), img(run('PAUSE=1')[0])) == 0, 'SHIFT . with nothing copied: nothing')
r = line('7 MUL 6 EXE UP OK AC SHIFT DOT')
check('calc-result-ok-copies', '42' in r, 'OK on a result puts it in the line and copies it: AC, SHIFT . gives 42: %s' % r)
check('calc-shift-zero-nothing', line('5 SHIFT 0 SHIFT 0 RIGHT 6') == ['5'], 'a typing key ends CLIP and does nothing else: %s' % line('5 SHIFT 0 SHIFT 0 RIGHT 6'))
S = '1 DIV 3 EXE SHIFT FORMAT'
frame('calc-shift-format', S, 'calc-shift-format', why='SHIFT FORMAT (FORMAT Key: Toggle): the Format menu')
frame('calc-shift-format-2', S + ' 2', 'calc-shift-format-2', why='2: fraction change')
S3 = S + ' 2 SHIFT FORMAT DOWN DOWN'
frame('calc-shift-format-down', S3, 'calc-shift-format-down', why='DOWN DOWN: Sexagesimal')
frame('calc-shift-format-sexa', S3 + ' OK', 'calc-shift-format-sexa', phase='off', why='0°20\'00"')
frame('calc-shift-format-int', S3 + ' OK AC 2 EXE SHIFT FORMAT', 'calc-shift-format-int', why='an integer: the menu too')
M = 'SETTINGS 9 2 BACK 1 DIV 3 EXE'
a, b, c = (img(run(M + k)[0]) for k in ('', ' SHIFT FORMAT', ' SHIFT FORMAT SHIFT FORMAT'))
check('calc-shift-format-toggle', off(a, b) > 0 and off(a, c) == 0 and 'Sexagesimal' not in last_text(run(M + ' SHIFT FORMAT')[1]),
      'FORMAT Key: Format Menu: SHIFT FORMAT toggles standard/decimal, no menu (User\'s Guide, FORMAT Key)')
t = last_text(run('SETTINGS 9 2 BACK 1 DIV 3 EXE FORMAT')[1])
check('calc-format-menu', 'Sexagesimal' in t, '... and FORMAT opens the menu')
D9 = '1 2 3 4 5 6 7 8 9'
a, one, six = (img(run(D9 + k, vanilla=v)[0]) for k, v in ((' DEL:700', True), (' DEL', True), (' DEL', True)))
check('calc-del-held-os', off(a, one) == 0, 'SIM_VANILLA (the plain OS): DEL held 700 ms = one press')
a, six, five = (img(run(D9 + k, vanilla=False)[0]) for k in (' DEL:700', ' DEL DEL DEL DEL DEL DEL', ' DEL DEL DEL DEL DEL'))
check('calc-del-held-plus', off(a, six) == 0 and off(a, five) > 0, "CG100+'s extras on: DEL held 700 ms = 6 presses (500 ms, then every 50)")

# --- Graph&Table -------------------------------------------------------------------------------------
G = 'HOME 5 1 EXE 1 XTT PLUS 3 SHIFT 0 LEFT LEFT'
frame('gt-clip-row', G, 'gt-clip-row', 'os', why='CLIP in a row: its icon in the status bar, the run lit')
frame('gt-clip-popup', G + ' OK', 'gt-clip-popup', 'os', why='the popup: no icon behind it')
frame('gt-clip-paste', G + ' OK 1 SHIFT DOT SHIFT DOT', 'gt-clip-paste', 'os', why='Copy, then two pastes')
frame('gt-shift-row-edit', 'HOME 5 1 EXE XTT SHIFT', 'gt-shift-row-edit', 'os', phase='off', why='SHIFT while typing a row: the icon')
frame('gt-shift-list', 'HOME 5 1 EXE XTT EXE SHIFT', 'gt-shift-list', 'os', why='SHIFT on a new row: the icon, the row stays selected')
frame('gt-alpha-list', 'HOME 5 1 EXE XTT EXE ALPHA', 'gt-alpha-list', 'os', why='ALPHA the same')
frame('gt-shift-button', 'HOME 5 1 EXE XTT EXE DOWN DOWN SHIFT', 'gt-shift-button', 'os', why='SHIFT on Display Table')
t = [l for l in last_text(run('HOME 5 ALPHA XTT EXE', 'os')[1]).splitlines() if l.startswith('MATH ')]
check('gt-alpha-row', any(l.endswith(' A') for l in t), 'ALPHA then A\'s key on a row: y1=A: %s' % t[:3])
L10 = ' '.join(['LEFT'] * 10)
P = '1 LPAR XTT PLUS 2 RPAR LPAR XTT MINUS 2 RPAR SHIFT 0 %s OK 1 HOME 5 1 EXE NEXTTAB 1' % L10
frame('gt-graph-paste', P + ' SHIFT DOT', 'gt-graph-paste', 'os', allow=8, why='SHIFT . on the Graph tab: (x+2)(x-2) drawn over y1 (a curve end may differ by a few px)')
a, b = img(run(P + ' SHIFT DOT PREVTAB', 'os')[0]), img(run(P + ' PREVTAB', 'os')[0])
check('gt-graph-paste-no-row', off(a, b) == 0, 'no row added for it (the Function tab as before)')
a, b = img(run(P + ' SHIFT DOT PREVTAB NEXTTAB', 'os')[0]), img(run(P + ' PREVTAB NEXTTAB', 'os')[0])
check('gt-graph-paste-gone', off(a, b) == 0, 'the tab left: drawn again without it')

print('keys1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
