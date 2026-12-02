#!/usr/bin/env python3
"""Compare the Distribution screens from the scrape with the simulator
(SIM_APP=dist). Every pixel is compared, in RGB565.
    disttest.py [-v] [word ...]     -v: side-by-side sheets in conform/dist

The scrape did not restart the app between sections, so each entry's keys are
replayed from the state its section began in:
  wf1  from a fresh start
  wf2  from the previous distribution's Setup screen
  wf3, wf4  one running sequence from F's Setup screen: each section starts
            where the one before it ended
  survey    Select with Binomial picked, after wf3's range values.
Then the screens in distref/ (below), and distmath.h's values against
distvalues.txt (word "values" for those alone)."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image, ImageDraw
from conform import cursor_mask
KNOWN = ('wf1', 'wf2', 'wf3', 'wf4', 'survey', 'survey2')
os.chdir(os.path.dirname(os.path.abspath(__file__)))
entries = [x for x in json.load(open('ref/scrape/index.json'))
           if x['path'].startswith('Distribution/') and x['path'].split('/')[1] in KNOWN]
# the survey began on Select with Binomial picked, holding wf3's range values
SURVEY = 'OK OK 2 DOWN DOWN 2 EXE 5 EXE 1 0 EXE 0 DOT 3 EXE BACK'.split()
env = dict(os.environ, SIM_APP='dist')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']
ORDER = ['Binomial', 'Normal', 'Poisson', 'Geometric', 'Hypergeometric', 'Student-t', 'x2', 'F']

section = lambda p: '/'.join(p.split('/')[:4])
longest = {}
for x in entries:
    if '/wf' not in x['path']: continue
    s = section(x['path'])
    if len(x['keys']) > len(longest.get(s, [])): longest[s] = x['keys']
before, run = {}, ['UP', 'OK']
for x in entries:
    if '/wf' not in x['path']: continue
    s = section(x['path'])
    if s.split('/')[1] in ('wf3', 'wf4') and s not in before:
        before[s] = list(run)
        run += longest[s][1:]

def sim_keys(x):
    if 'png' in x: return x['keys']
    wf = x['path'].split('/')[1]
    k = x['keys'][1:]
    if wf == 'survey2':
        return k if '/tab0/' in x['path'] else SURVEY + k
    if wf == 'survey':
        # these two followed the Settings frames of the same tab, a visit their
        # key lists leave out (it is what hid the tab bar)
        if x['path'].endswith(('tab2/variable-no-popup', 'tab2/format-no-popup')):
            return SURVEY + k[:-1] + ['SETTINGS', 'BACK', k[-1]]
        return SURVEY + k
    if wf == 'wf1': return k
    if wf == 'wf2':
        i = ORDER.index(x['path'].split('/')[2])
        return ['DOWN'] * ((i - 1) % 8) + ['OK'] + k
    return before[section(x['path'])] + k

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

# Screens added later, captured from the real OS with emu.sh and kept in distref/
# (the scrape has none of them). Each is replayed from a fresh start. The lists
# are typed into the app's own List Editor: List1 = 1..8, List2 = 2 4 5 4 5 7 8
# 9, List3 = 3 5 7 9.
ED = ('1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE RIGHT UP UP UP UP UP UP UP UP 2 EXE 4 EXE 5 EXE 4 EXE 5 EXE 7 EXE 8 EXE 9 EXE RIGHT UP UP UP UP UP UP UP UP 3 EXE 5 EXE 7 EXE 9 EXE')
SHARED = {
    # Binomial, a range with L.List=List1, U.List=List2, n 10, p 0.3
    '{BL}': 'OK OK 2 DOWN OK 1 DOWN OK 2 ' + ED + ' BACK DOWN DOWN 1 0 EXE 0 DOT 3 EXE UP UP UP UP UP UP',
    # Poisson X<=, List1, lambda 3.5
    '{PL}': 'DOWN DOWN OK DOWN OK 1 DOWN OK 2 ' + ED + ' BACK DOWN 3 DOT 5 EXE UP UP UP UP',
    # Normal X<=, List1, mu 50, sigma 4
    '{NL}': 'DOWN OK DOWN OK 1 DOWN DOWN OK 2 ' + ED + ' BACK DOWN 5 0 EXE 4 EXE UP UP UP UP UP UP',
    # Binomial 2<=X<=5, n 10, p 0.3
    '{BV}': 'OK OK 2 DOWN DOWN 2 EXE 5 EXE 1 0 EXE 0 DOT 3 EXE',
    # Normal 46<=X<=54, mu 50, sigma 4
    '{NC}': 'DOWN OK OK 2 DOWN DOWN DOWN 4 6 EXE 5 4 EXE 5 0 EXE 4 EXE',
}
MORE = [
    ('list-setup-range', '{BL}'),
    ('list-range', '{BL} NEXTTAB'),
    ('list-range-upper', '{BL} NEXTTAB RIGHT'),
    ('list-range-p', '{BL} NEXTTAB RIGHT RIGHT'),
    ('list-range-row6', '{BL} NEXTTAB RIGHT RIGHT DOWN DOWN DOWN DOWN DOWN'),
    ('list-tools', '{BL} NEXTTAB RIGHT RIGHT DOWN DOWN DOWN DOWN DOWN TOOLS'),
    ('list-dimension', '{BL} DOWN DOWN DOWN OK 1 3 EXE NEXTTAB'),
    ('list-setup', '{PL} DOWN OK 1'),
    ('list-setup-row', '{PL} DOWN DOWN OK'),
    ('select-list-no', '{PL} DOWN DOWN OK 1'),
    ('select-list-27', '{PL} DOWN DOWN OK 1 2 7 EXE'),
    ('list-editor', '{PL} DOWN DOWN OK 2'),
    ('list-x', '{PL} NEXTTAB'),
    ('list-x-p', '{PL} NEXTTAB DOWN RIGHT'),
    ('list-x-tools', '{PL} NEXTTAB DOWN RIGHT TOOLS'),
    ('save-probabilities', '{PL} NEXTTAB DOWN RIGHT TOOLS 2'),
    ('list-last-row', '{PL} NEXTTAB DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('list-scrolled', '{PL} NEXTTAB DOWN DOWN DOWN DOWN'),
    ('descriptions-1', '{NL} TOOLS OK'),
    ('descriptions-2', '{NL} TOOLS OK DOWN'),
    ('descriptions-end', '{NL} TOOLS OK DOWN DOWN DOWN'),
    ('list-normal-small', '{NL} NEXTTAB'),
    ('list-normal-next-row', '{NL} NEXTTAB RIGHT RIGHT'),
    ('displayz-popup', '{NL} DOWN DOWN OK'),
    ('displayz-on', '{NL} DOWN DOWN OK 1'),
    ('list-z', '{NL} DOWN DOWN OK 1 NEXTTAB'),
    ('list-z-big-value', '{NL} DOWN DOWN OK 1 NEXTTAB RIGHT'),
    ('list-z-next-row', '{NL} DOWN DOWN OK 1 NEXTTAB RIGHT RIGHT'),
    ('data-popup', '{BV} BACK OK DOWN OK'),
    ('tail-popup-top', '{PL} OK'),
    ('tools-descriptions', '{PL} DOWN DOWN DOWN TOOLS'),
    ('vw-binomial', '{BV} NEXTTAB TOOLS 3'),
    ('vw-binomial-low', '{BV} NEXTTAB TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('vw-binomial-end', '{BV} NEXTTAB TOOLS 3 UP'),
    ('vw-normal', 'DOWN OK DOWN DOWN DOWN 5 0 EXE 5 0 EXE 4 EXE NEXTTAB RIGHT 0 DOT 9 EXE LEFT TOOLS 3'),
    ('vw-normal-low', 'DOWN OK DOWN DOWN DOWN 5 0 EXE 5 0 EXE 4 EXE NEXTTAB RIGHT 0 DOT 9 EXE LEFT TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('vw-hyper', 'DOWN DOWN DOWN DOWN OK OK 4 DOWN DOWN 2 EXE 5 EXE 1 0 EXE 3 0 EXE NEXTTAB TOOLS 3'),
    ('vw-hyper-low', 'DOWN DOWN DOWN DOWN OK OK 4 DOWN DOWN 2 EXE 5 EXE 1 0 EXE 3 0 EXE NEXTTAB TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('vw-t', 'DOWN DOWN DOWN DOWN DOWN OK OK 3 DOWN DOWN 1 DOT 5 EXE 7 EXE NEXTTAB TOOLS 3'),
    ('vw-t-low', 'DOWN DOWN DOWN DOWN DOWN OK OK 3 DOWN DOWN 1 DOT 5 EXE 7 EXE NEXTTAB TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('vw-chi2', 'DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 DOWN DOWN 3 DOT 8 4 EXE 1 EXE NEXTTAB TOOLS 3'),
    ('vw-chi2-low', 'DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 DOWN DOWN 3 DOT 8 4 EXE 1 EXE NEXTTAB TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN'),
    ('err-numtrial-big', '{BV} BACK OK DOWN DOWN DOWN DOWN 1 0 0 0 0 0 EXE NEXTTAB'),
    ('err-p-2', 'OK OK 2 DOWN DOWN 2 EXE 5 EXE 1 0 EXE 2 EXE UP NEXTTAB'),
    ('err-integer', '{BV} BACK OK DOWN DOWN DOWN DOWN 2 DOT 5 EXE NEXTTAB'),
    ('central-before', '{NC} NEXTTAB'),
    ('central-inverse', '{NC} NEXTTAB RIGHT RIGHT 0 DOT 5 EXE'),
    ('central-setup', '{NC} NEXTTAB RIGHT RIGHT 0 DOT 5 EXE BACK BACK OK DOWN DOWN'),
    ('z-inverse', 'DOWN OK DOWN DOWN OK 1 DOWN 5 5 EXE 5 0 EXE 4 EXE NEXTTAB RIGHT 0 DOT 9 EXE'),
    ('variable-ignored', '{BV} BACK OK DOWN DOWN 7 VARIABLE'),
    ('catalog-ignored', '{BV} BACK OK DOWN DOWN 7 VARIABLE CATALOG'),
    ('catalog-ignored-value', '{BV} NEXTTAB 3 VARIABLE CATALOG'),
]
# Casio's text cursor blinks: these were captured in the other phase
BLINK = ('select-list-no', 'select-list-27')
for name, keys in MORE:
    for k, v in SHARED.items():
        keys = keys.replace(k, v)
    entries.append({'path': 'Distribution/more/' + name, 'keys': keys.split(), 'png': 'distref/' + name + '.png'})

good = tot = pixels = 0
fails = []
for x in entries:
    p = x['path']
    if words and not any(w in p for w in words): continue
    r = subprocess.run(['sim/sim'] + sim_keys(x), capture_output=True, env=env, timeout=20)
    if r.returncode or not r.stdout:
        print('%-58s sim failed %s %s' % (p, r.returncode, r.stderr[:200])); tot += 1; continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(x.get('png') or 'ref/scrape/frames/' + x['frame'] + '.png').convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    if p.endswith('/typed') or p.split('/')[-1] in BLINK:        # Casio's text cursor blinks: not compared (as gttest.py)
        dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
        d &= ~(cursor_mask(dark(ima)) | cursor_mask(dark(imb)))
    n = int(d.sum())
    tot += 1; good += n == 0; pixels += n
    box = ''
    if n:
        ys, xs = np.nonzero(d)
        box = '  x %d-%d y %d-%d' % (xs.min(), xs.max(), ys.min(), ys.max())
    print('%-58s %s%s' % (p, 'ok' if n == 0 else n, box))
    if sheet:
        s = Image.new('RGB', (1160, 216), (255, 0, 255))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
        s.paste(Image.fromarray(dd), (776, 0))
        os.makedirs('conform/dist', exist_ok=True)
        s.save('conform/dist/' + p.split('/', 1)[1].replace('/', '_') + '.png')

# The maths on its own: distharness.c holds distmath.h to distvalues.txt
if not words or 'values' in words:
    subprocess.run(['gcc', '-O2', '-std=gnu11', '-o', 'out/distharness', 'distharness.c', '-lm'], check=True)
    r = subprocess.run(['out/distharness'], stdin=open('distvalues.txt'), capture_output=True, text=True, timeout=300)
    lines = r.stdout.split('\n')[:-1]
    for l in lines[:-1]:
        print(l)
    g, t = map(int, lines[-1].split())
    print('values: %d right out of %d' % (g, t))
    good += g
    tot += t
print('exact: %d of %d; differing pixels in the rest: %d' % (good, tot, pixels))
