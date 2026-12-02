#!/usr/bin/env python3
"""Compare Graph&Table screens from the scrape with the simulator (SIM_APP=gt).
The scrape's sequences start "5 BACK TOOLS 3 2 1" (delete all functions):
that part is dropped, since the simulator starts empty."""
import json, sys, numpy as np, subprocess, io, os
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
idx = {x['path']: x for x in json.load(open('ref/scrape/index.json'))}
env = dict(os.environ, SIM_APP='gt')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']
good = tot = 0
cgood = []
colour = []
per = {}
# frames captured from the emulator for this suite (gtref/): keys typed from the
# app's start, "5" standing for opening it
mine = {'Graph&Table/g2/' + n: {'keys': k.split(), 'file': 'gtref/%s.png' % n}
        for n, k in json.load(open('gtref/index.json')).items()}
for p, x in list(idx.items()) + list(mine.items()):
    if not p.startswith(('Graph&Table/wf', 'Graph&Table/survey', 'Graph&Table/g2')) or (words and not any(w in p for w in words)): continue
    keys = x['keys']
    wf = p.split('/')[1]
    for pre in (['5', 'BACK', 'TOOLS', '3', '2', '1'], ['5', 'BACK']):
        if keys[:len(pre)] == pre: keys = ['5'] + keys[len(pre):]; break
    if wf == 'g2': pass
    elif wf.startswith('survey') or wf != 'wf1' or p.split('wf1/')[1] in ('function/start', 'function/tools', 'function/tools/delete',
                                            'function/tools/delete/delete-all/confirm'):
        # (these wf1 screens were scraped with the three functions still there)
        # wf2-wf6 start from wf1's three functions (View Window Standard), on the Function tab
        setup = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE NEXTTAB 2 3 1 BACK'.split()
        if wf.startswith('survey'):
            # the surveys were scraped with Table Setting's Start -2, Step 0.5
            # and the cursor on y1
            setup = setup + 'PREVTAB TOOLS 1 1 OK AC MINUS 2 EXE DOWN OK AC 0 DOT 5 EXE OK BACK UP UP UP'.split()
        if p.startswith('Graph&Table/survey2/tab1'):
            # another run had left its own View Window; these frames show only
            # slivers of the graph round the popup, and this window (fitted to
            # them, scales 0) is what puts those slivers where they are
            setup = setup + ('NEXTTAB 3 AC MINUS 0 DOT 1 7 6 EXE OK AC 9 DOT 1 5 8 EXE OK AC 0 EXE DOWN OK AC MINUS 0 DOT 3 4 9 EXE OK AC 1 1 DOT 3 0 6 EXE OK AC 0 EXE BACK BACK').split()
        if '/catalog/' in p:
            # the OS's Catalog History had entries in it (pick one from the header row)
            setup = setup + 'UP CATALOG 2 1 1 DOWN'.split()
        if p.startswith(('Graph&Table/survey/tab1', 'Graph&Table/survey/tab0-nexttab')):
            # the OS had been left with the View Window 0..11 by -50..1100 (scale 100)
            setup = setup + ('NEXTTAB 3 AC 0 EXE OK AC 1 1 EXE OK AC 1 EXE DOWN OK AC MINUS 5 0 EXE OK AC '
                             '1 1 0 0 EXE OK AC 1 0 0 EXE BACK BACK').split()
        keys = ['5'] + setup + keys[1:]
    # The OS kept state between scrape runs that the keys can't show; set it up
    # through the app's own menus:
    if wf == 'wf6' and 'TOOLS' in keys:
        # Table Setting's Start had been left at -2
        i = keys.index('TOOLS', 20)
        keys[i:i] = ('TOOLS 1 1 OK AC MINUS 2 EXE DOWN OK AC 0 DOT 5 EXE OK' if 'graph-points' in p
                     else 'TOOLS 1 1 OK AC MINUS 2 EXE DOWN DOWN OK').split()
    if p == 'Graph&Table/wf7/graph/view-window-standard':
        # the OS's cursor was still on y1
        i = keys.index('BACK') + 1
        keys[i:i] = ['UP', 'UP', 'UP']
    if p in ['Graph&Table/wf5/function/%s/open' % n for n in ('settings', 'format', 'variable')]:
        i = keys.index('BACK') + 1
        keys[i:i] = ['DOWN'] * 5       # the OS's cursor had been left on y2
    if wf == 'wf4' and '/zoom/' in p:
        # each zoom run started from the window the one before had left
        i = len(keys) - keys[::-1].index('TOOLS') - 1
        auto, square, rnd = 'TOOLS 5 1', 'TOOLS 5 5', 'TOOLS 5 7'
        name = p.split('/')[4]
        chain = {'zoom-out': 'TOOLS 5 3 OK', 'zoom-square': auto, 'zoom-integer': auto + ' ' + square,
                 'zoom-round': auto + ' ' + square, 'zoom-factors': auto + ' ' + square + ' ' + rnd,
                 'zoom-box': auto + ' ' + square + ' ' + rnd}.get(name, '')
        keys[i:i] = chain.split()
    if wf == 'wf4' and ('/view-window/' in p or '/zoom-original/' in p) and 'TOOLS' in keys:
        # the OS still had the window an earlier Zoom Box had left
        i = len(keys) - keys[::-1].index('TOOLS') - 1 if False else keys.index('TOOLS', 20)
        win = ('TOOLS 1 2 AC MINUS 0 DOT 2 2 EXE OK AC 1 2 DOT 9 2 EXE OK AC 1 0 EXE DOWN OK AC 4 0 DOT 1 3 EXE '
               'OK AC 4 8 DOT 8 9 EXE OK AC 1 0 EXE BACK').split()
        keys[i:i] = win
    if p.startswith('Graph&Table/survey/tab1/settings'):
        # the survey had been through the Tools list first (BACK hides the tabs)
        i = len(keys) - keys[::-1].index('SETTINGS') - 1
        keys[i:i] = ['TOOLS', 'BACK']
    if os.environ.get('SHOWKEYS'): print(' '.join(keys))
    out = subprocess.run(['sim/sim'] + keys, capture_output=True, env=env, timeout=10).stdout
    imb = Image.open(io.BytesIO(out)).convert('RGB')
    ima = Image.open(x.get('file') or 'ref/scrape/frames/' + x['frame'] + '.png').convert('RGB')
    a = np.asarray(ima, int).sum(axis=2) < 200; b = np.asarray(imb, int).sum(axis=2) < 200
    n = int(((a != b) & ~(cursor_mask(a) | cursor_mask(b))).sum())
    tot += 1; good += n == 0
    # gttest only compares dark against light; also count pixels whose RGB565
    # colour differs (blue/red/green edges are "light" to the test above)
    ca = np.asarray(ima, int) >> np.array([3, 2, 3]); cb = np.asarray(imb, int) >> np.array([3, 2, 3])
    cd = int(((np.abs(ca - cb).max(axis=2) > 1) & ~(cursor_mask(a) | cursor_mask(b))).sum())
    cgood.append(n == 0 and cd == 0)
    colour.append((p, n, cd))
    print('%-55s %s' % (p, 'ok' if n == 0 else n))
    if sheet:
        s = Image.new('RGB', (772, 216)); s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        os.makedirs('conform/gt2', exist_ok=True); s.save('conform/gt2/' + p.split('/', 1)[1].replace('/', '_') + '.png')
    per.setdefault(wf, [0, 0]); per[wf][0] += n == 0; per[wf][1] += 1
for w in sorted(per): print('%s: %d of %d' % (w, per[w][0], per[w][1]))
print('passed %d of %d' % (good, tot))
print('also exact in colour: %d of %d' % (sum(cgood), tot))
with open('out/gt-colour.txt', 'w') as f:
    for p, n, cd in colour: f.write('%s %d %d\n' % (p, n, cd))
