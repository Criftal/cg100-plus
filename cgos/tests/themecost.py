#!/usr/bin/env python3
"""THEME2: what a theme adds to every frame on its way to the panel, per theme.

    tests/themecost.py [--sim SIM] [--seq NAME]

Light sends VRAM to the panel by one DMA (gint's dupdate) and adds nothing. A theme maps
the frame first (theme.c theme_present): the simulator counts this PC's instructions in
it for every frame (SIM_PANELCOST=1: "PANEL <instructions> <rows mapped>"). Sequences:
switching screens (whole frames change) and typing (a few rows change). Prints, per theme,
the frames, the instructions per frame (mean and worst) and the rows mapped per frame.
--sim: another simulator (e.g. main's, patched to print the same PANEL line for theme1's
every-row mapping) for a before/after table."""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = sys.argv[sys.argv.index('--sim') + 1] if '--sim' in sys.argv else '../sim/build/sim'
SEQ = {
    'switch': 'OK HOME RIGHT OK HOME RIGHT RIGHT OK HOME RIGHT RIGHT RIGHT OK HOME RIGHT RIGHT RIGHT RIGHT OK HOME '
              'DOWN DOWN DOWN DOWN RIGHT RIGHT OK DOWN OK HOME PGDOWN PGUP',
    'typing': 'OK 1 PLUS 2 MUL 3 MINUS 4 DIV 5 EXE 6 7 8 9 DEL DEL LEFT RIGHT',
}
pal = subprocess.run([SIM, '--palettes'], capture_output=True, text=True, env=dict(os.environ, SIM_APP='os')).stdout
NAMES = [l[4:].split('|')[1] for l in pal.splitlines() if l.startswith('PAL ')]

def run(t, keys):
    env = {k: v for k, v in os.environ.items() if not k.startswith('SIM_')}
    env.update(SIM_APP='os', SIM_THEME=str(t), SIM_PANELCOST='1')
    p = subprocess.run([SIM] + keys.split(), capture_output=True, env=env, timeout=120)
    rows = [tuple(map(int, m)) for m in re.findall(r'^PANEL (\d+) (\d+)$', p.stderr.decode('latin-1'), re.M)]
    return t, rows

def table(name):
    keys = SEQ[name]
    with ThreadPoolExecutor(16) as ex:
        res = dict(ex.map(lambda t: run(t, keys), range(1, len(NAMES))))
    print('%s: %s' % (name, keys))
    print('%-16s %6s %12s %12s %10s' % ('theme', 'frames', 'ins/frame', 'worst', 'rows/frame'))
    out = {}
    for t in range(1, len(NAMES)):
        r = res[t]
        if not r: print('%-16s  (no frames)' % NAMES[t]); continue
        ins = [a for a, _ in r]; rows = [b for _, b in r]
        out[NAMES[t]] = (len(r), sum(ins) / len(r), max(ins), sum(rows) / len(r))
        print('%-16s %6d %12.0f %12d %10.1f' % ((NAMES[t],) + out[NAMES[t]]))
    return out

if __name__ == '__main__':
    for n in ([sys.argv[sys.argv.index('--seq') + 1]] if '--seq' in sys.argv else SEQ):
        table(n)
        print()
