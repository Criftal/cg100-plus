#!/usr/bin/env python3
"""homes3test: Equation > Differential Equation (First Order, Second Order, Two
Equations; TOOLS > Form a DE: Proportional, Tank, Forces F=ma, Linked Rates and
Solve It) and Distribution's extras (Discrete (Table), Continuous pdf; Binomial /
Geometric > TOOLS: Least n, r-th Success), src/x_eqx.c (HOMES3).

Each screen's frame against homes3test_frames.txt (every frame was looked at;
PNGs in tests/homes3_frames/), the text drawn (SIM_TEXTLOG) for labels, hints
and errors, no [ ] { } or command name on any of them, and behaviours (FORMAT
twice, BACK, fields kept, the table's DEL, extras off = Casio's lists and tools).
    python3 tests/homes3test.py [-v] [--update]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv

def run(keys, app='equation', vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_RAD='1')
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_DEG', None)
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

N, K, V, H = 'ALPHA 8 ', 'ALPHA LPAR ', 'ALPHA 2 ', 'ALPHA SIN '
Y = 'ALPHA MINUS '
DE = 'UP EXE '                       # Differential Equation: the last type
DE1 = DE + 'EXE '
DE2 = DE + 'DOWN EXE '
SYS = DE + 'DOWN DOWN EXE '
FD = DE1 + 'TOOLS DOWN EXE '         # TOOLS > Form a DE
SEP = 'XTT ' + Y + 'EXE '            # dy/dx = xY
D2 = '1 EXE MINUS 3 EXE 2 EXE '      # y'' - 3y' + 2y
D2C = D2 + 'XTT EXE 0 EXE 1 EXE '    # = x, y(0)=0, y'(0)=1
S2 = 'XTT PLUS 2 ' + Y + 'EXE 3 XTT PLUS 2 ' + Y + 'EXE '     # x'=x+2y, y'=3x+2y
PROP = FD + 'EXE ' + N + 'EXE DOWN ' + N + 'EXE OK DOWN EXE DOWN 1 0 0 EXE 5 EXE '   # UX8: OK opens a choice (EXE moves on)   # dN/dT = -kN, rate 5 when N=100
TANK = FD + 'DOWN EXE 1 0 0 EXE 3 EXE 2 EXE 6 EXE '
FORCE = FD + 'DOWN DOWN EXE 2 EXE 1 0 MINUS 2 ' + V + 'EXE '
RATES = FD + 'DOWN DOWN DOWN EXE ' + V + 'SHIFT LPAR SHIFT 7 ' + H + 'SQUARE EXE ' + V + 'EXE 5 EXE '
SOLVE = 'NEXTTAB TOOLS DOWN EXE '    # Result > TOOLS > Solve It
DT = 'UP UP EXE '                    # Distribution: Discrete (Table)
CP = 'UP EXE '                       # Distribution: Continuous pdf
TAB = DT + '1 EXE 0 DOT 2 EXE 2 EXE 0 DOT 5 EXE 3 EXE 0 DOT 3 EXE '
TABK = DT + '0 EXE ' + K + 'EXE 1 EXE 2 ' + K + 'EXE 2 EXE 3 ' + K + 'EXE '
PDF = CP + K + 'XTT SQUARE EXE 0 EXE 3 EXE '
LN = 'EXE TOOLS DOWN DOWN DOWN EXE '         # Binomial > TOOLS > Least n
RTH = 'EXE TOOLS DOWN DOWN DOWN DOWN EXE '   # ... > r-th Success
GEO = 'DOWN DOWN DOWN EXE TOOLS '            # Geometric > TOOLS
E, Dn = 'equation', 'dist'
SCREENS = [
    # name, keys, app
    ('type list: Differential Equation lit', 'UP', E),
    ('DE popup', DE, E),
    ('first order setup', DE1, E),
    ('first order tools', DE1 + 'TOOLS', E),
    ('first order descriptions', DE1 + 'TOOLS EXE', E),
    ('first order typing', DE1 + 'XTT ' + Y, E),
    ('first order filled', DE1 + SEP + '0 EXE 2 EXE', E),
    ('first order separable, from (0, 2)', DE1 + SEP + '0 EXE 2 EXE NEXTTAB', E),
    ('first order separable, general', DE1 + SEP + 'NEXTTAB', E),
    ('first order linear, general', DE1 + 'XTT PLUS ' + Y + 'EXE NEXTTAB', E),
    ('first order linear, general, down', DE1 + 'XTT PLUS ' + Y + 'EXE NEXTTAB DOWN', E),
    ('first order result tools', DE1 + SEP + '0 EXE 2 EXE NEXTTAB TOOLS', E),
    ('first order working', DE1 + SEP + '0 EXE 2 EXE NEXTTAB TOOLS EXE', E),
    ('first order linear working', DE1 + 'XTT PLUS ' + Y + 'EXE NEXTTAB TOOLS EXE', E),
    ('first order missing', DE1 + 'NEXTTAB', E),
    ('first order x without y', DE1 + SEP + '0 EXE NEXTTAB', E),
    ('second order setup', DE2, E),
    ('second order setup, down', DE2 + 'DOWN DOWN DOWN DOWN DOWN DOWN', E),
    ('second order descriptions', DE2 + 'TOOLS EXE', E),
    ('second order general', DE2 + D2 + 'NEXTTAB', E),
    ('second order with conditions', DE2 + D2C + 'NEXTTAB', E),
    ('second order with conditions, FORMAT', DE2 + D2C + 'NEXTTAB FORMAT', E),
    ('second order working', DE2 + D2C + 'NEXTTAB TOOLS EXE', E),
    ('second order complex roots', DE2 + '1 EXE 2 EXE 5 EXE NEXTTAB', E),
    ('second order repeated root, sin x', DE2 + '1 EXE 2 EXE 1 EXE SIN XTT EXE NEXTTAB', E),
    ('second order letter K', DE2 + '1 EXE 0 EXE ' + K + 'EXE NEXTTAB', E),
    ('second order y without dy/dx', DE2 + D2 + 'DOWN 1 EXE NEXTTAB', E),
    ('two equations setup', SYS, E),
    ('two equations descriptions', SYS + 'TOOLS EXE', E),
    ('two equations general', SYS + S2 + 'NEXTTAB', E),
    ('two equations from (1, 0)', SYS + S2 + '1 EXE 0 EXE NEXTTAB', E),
    ('two equations working', SYS + S2 + '1 EXE 0 EXE NEXTTAB TOOLS EXE', E),
    ('two equations not linear', SYS + 'XTT SQUARE EXE ' + Y + 'EXE NEXTTAB', E),
    ('form a DE popup', FD, E),
    ('proportional setup', FD + 'EXE', E),
    ('proportional descriptions', FD + 'EXE TOOLS EXE', E),
    ('proportional rate choice', FD + 'EXE DOWN OK', E),
    ('proportional filled', PROP, E),
    ('proportional result', PROP + 'NEXTTAB', E),
    ('proportional result tools', PROP + 'NEXTTAB TOOLS', E),
    ('proportional working', PROP + 'NEXTTAB TOOLS EXE', E),
    ('proportional K kept', FD + 'EXE ' + N + 'EXE DOWN ' + N + 'EXE NEXTTAB', E),
    ('proportional not a letter', FD + 'EXE 2 EXE DOWN ' + N + 'EXE NEXTTAB', E),
    ('solve it: First Order filled in', PROP + SOLVE, E),
    ('solve it: descriptions', PROP + SOLVE + 'TOOLS EXE', E),
    ('solve it: general', PROP + SOLVE + 'NEXTTAB', E),
    ('solve it: from T=0, N=200', PROP + SOLVE + 'DOWN 0 EXE 2 0 0 EXE NEXTTAB', E),
    ('solve it: working', PROP + SOLVE + 'DOWN 0 EXE 2 0 0 EXE NEXTTAB TOOLS EXE', E),
    ('solve it: K kept', FD + 'EXE ' + N + 'EXE DOWN ' + N + 'EXE ' + SOLVE + 'NEXTTAB', E),
    ('tank setup', FD + 'DOWN EXE', E),
    ('tank descriptions', FD + 'DOWN EXE TOOLS EXE', E),
    ('tank result', TANK + 'NEXTTAB', E),
    ('tank solved from 0', TANK + SOLVE + 'DOWN 0 EXE 0 EXE NEXTTAB', E),
    ('forces setup', FD + 'DOWN DOWN EXE', E),
    ('forces descriptions', FD + 'DOWN DOWN EXE TOOLS EXE', E),
    ('forces write-as choice', FD + 'DOWN DOWN EXE DOWN DOWN OK', E),
    ('forces V dV/dx', FORCE + 'OK DOWN EXE NEXTTAB', E),
    ('forces dV/dT', FORCE + 'NEXTTAB', E),
    ('forces second order', FORCE + 'OK DOWN DOWN EXE NEXTTAB', E),
    ('forces V dV/dx solved', FORCE + 'OK DOWN EXE ' + SOLVE + 'DOWN 0 EXE 0 EXE NEXTTAB', E),
    ('linked rates setup', FD + 'DOWN DOWN DOWN EXE', E),
    ('linked rates descriptions', FD + 'DOWN DOWN DOWN EXE TOOLS EXE', E),
    ('linked rates general', RATES + 'NEXTTAB', E),
    ('linked rates at H=3', RATES + H + 'SHIFT LPAR 3 EXE NEXTTAB', E),
    ('select: Discrete (Table) lit', 'UP UP', Dn),
    ('select: Continuous pdf lit', 'UP', Dn),
    ('discrete setup', DT, Dn),
    ('discrete tools', DT + 'TOOLS', Dn),
    ('discrete descriptions', DT + 'TOOLS EXE', Dn),
    ('discrete fill from lists, none', DT + 'TOOLS DOWN EXE', Dn),
    ('discrete typing', DT + '1 EXE 0 DOT 2', Dn),
    ('discrete filled', TAB, Dn),
    ('discrete result', TAB + 'NEXTTAB', Dn),
    ('discrete result, down', TAB + 'NEXTTAB DOWN', Dn),
    ('discrete result, FORMAT', TAB + 'NEXTTAB FORMAT', Dn),
    ('discrete working', TAB + 'NEXTTAB TOOLS EXE', Dn),
    ('discrete with K', TABK + 'NEXTTAB', Dn),
    ('discrete with K, down', TABK + 'NEXTTAB DOWN DOWN', Dn),
    ('discrete missing P', DT + '1 EXE DOWN LEFT 2 EXE 1 EXE NEXTTAB', Dn),
    ('discrete empty', DT + 'NEXTTAB', Dn),
    ('continuous setup', CP, Dn),
    ('continuous descriptions', CP + 'TOOLS EXE', Dn),
    ('continuous result', PDF + 'NEXTTAB', Dn),
    ('continuous result, down', PDF + 'NEXTTAB DOWN DOWN', Dn),
    ('continuous result, FORMAT', PDF + 'NEXTTAB FORMAT', Dn),
    ('continuous working', PDF + 'NEXTTAB TOOLS EXE', Dn),
    ('binomial tools', 'EXE TOOLS', Dn),
    ('geometric tools', GEO, Dn),
    ('least n setup', LN, Dn),
    ('least n descriptions', LN + 'TOOLS EXE', Dn),
    ('least n result', LN + '0 DOT 1 EXE 0 DOT 9 5 EXE NEXTTAB', Dn),
    ('least n working', LN + '0 DOT 1 EXE 0 DOT 9 5 EXE NEXTTAB TOOLS EXE', Dn),
    ('r-th setup', RTH, Dn),
    ('r-th descriptions', RTH + 'TOOLS EXE', Dn),
    ('r-th result', RTH + '3 EXE 1 0 EXE 0 DOT 2 EXE NEXTTAB', Dn),
    ('r-th result, FORMAT', RTH + '3 EXE 1 0 EXE 0 DOT 2 EXE NEXTTAB FORMAT', Dn),
    ('r-th from Geometric: its p', GEO + 'DOWN DOWN DOWN EXE', Dn),
]
TEXTS = {
    'type list: Differential Equation lit': ['Differential Equation'],
    'DE popup': ['First Order', 'Second Order', 'Two Equations'],
    'first order setup': ['First Order DE', 'dy/dx=', 'Starts at (empty: general)', 'x=', 'y='],
    'first order tools': ['Input Descriptions', 'Form a DE'],
    'first order descriptions': ['dy/dx: what it equals, in x'],
    'first order separable, from (0, 2)': ['y=', 'Separate the variables'],
    'first order separable, general': ['A: any constant'],
    'first order linear, general': ['Linear: the integrating factor is'],
    'first order result tools': ['Show Working'],
    'first order working': ['Working: First Order DE', 'dy/dx=', 'Separate:'],
    'first order missing': ['Fill in dy/dx='],
    'first order x without y': ['Fill in both x and y, or neither'],
    'second order setup': ["ay''+by'+cy=f(x)", 'a=', 'b=', 'c=', 'f(x)='],
    'second order descriptions': ["a: the number in front of y''"],
    'second order general': ['y=', 'Auxiliary equation:', 'A, B: any constants'],
    'second order with conditions': ['Auxiliary equation:'],
    'second order working': ['Working: Second Order DE', 'Auxiliary equation:', 'Discriminant:'],
    "second order y without dy/dx": ["Fill in both y and y', or neither"],
    'two equations setup': ['dx/dT=', 'dy/dT=', 'When T=0 (empty: general)'],
    'two equations general': ['A, B: any constants'],
    'two equations not linear': ['Each must be like 2x+3Y'],
    'form a DE popup': ['Proportional', 'Tank', 'Forces F=ma', 'Linked Rates'],
    'proportional setup': ['DE: Proportional', 'Amount:', 'Rate:', 'Proportional', 'To:', 'Amount is', 'Increasing', 'To find K (empty: leave K)'],
    'proportional rate choice': ['Inversely proportional'],
    'proportional result': ['To solve it: TOOLS, Solve It'],
    'proportional result tools': ['Show Working', 'Solve It'],
    'proportional working': ['Working: DE: Proportional', 'Decreasing'],
    'proportional not a letter': ['Amount: one letter, e.g. N'],
    'solve it: First Order filled in': ['First Order DE', 'dN/dT=', 'T=', 'N='],
    'solve it: descriptions': ['The equation from Form a DE'],
    'solve it: from T=0, N=200': ['N=', 'Separate the variables'],
    'solve it: working': ['Solve with Y for N, x for T'],
    'solve it: K kept': ['N=', 'A, K: any constants'],
    'tank setup': ['DE: Tank', 'Volume at start=', 'Flow in=', 'Flow out=', 'Salt in='],
    'tank result': ['To solve it: TOOLS, Solve It'],
    'tank solved from 0': ['x='],
    'forces setup': ['DE: Forces F=ma', 'Mass=', 'Forces:', 'Write as', 'dV/dT'],
    'forces write-as choice': ['V dV/dx'],
    'forces second order': ['Second order: use Second Order'],
    'linked rates setup': ['DE: Linked Rates', 'Formula:', 'Rate known for:', 'Its rate=', 'When:'],
    'select: Discrete (Table) lit': ['Discrete (Table)', 'Continuous pdf'],
    'discrete setup': ['Discrete (Table)', 'x', 'P(X=x)'],
    'discrete tools': ['Input Descriptions', 'Fill From Lists'],
    'discrete descriptions': ['x: each value X can take'],
    'discrete fill from lists, none': ['No List Stored'],
    'discrete result, down': ['SD='],
    'discrete working': ['Working: Discrete (Table)'],
    'discrete missing P': ['Fill in row 1'],
    'discrete empty': ['Fill in the table'],
    'continuous setup': ['Continuous pdf', 'f(x)=', 'From=', 'To='],
    'continuous descriptions': ['f(x): the pdf, e.g. Kx'],
    'continuous result, down': ['SD='],
    'continuous working': ['Working: Continuous pdf'],
    'binomial tools': ['Hypothesis Test', 'Least n', 'r-th Success'],
    'geometric tools': ['Least n', 'r-th Success'],
    'least n setup': ['Least n', 'p=', 'Target='],
    'least n result': ['P(at least one)>0.95 when', 'n='],
    'r-th setup': ['r-th Success', 'r=', 'n=', 'p='],
    'r-th result': ['3rd success on trial 10:', 'P='],
}

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

exp = {}
if os.path.exists('homes3test_frames.txt'):
    for l in open('homes3test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2]), SCREENS))
got = {}
os.makedirs('homes3_frames', exist_ok=True)
BAD = ('dsolve', 'deprop', 'detank', 'deforce', 'derates', 'dtable', 'cpdf', 'leastn', 'rth(')
for (name, keys, app), (h, ppm, log) in zip(SCREENS, res):
    got[name] = h
    check('frame: ' + name, UPDATE or exp.get(name) == h, h)
    if UPDATE:
        try:
            from PIL import Image
            import io
            Image.open(io.BytesIO(ppm)).save('homes3_frames/' + name.replace(' ', '-').replace(',', '').replace('/', '').replace(':', '') + '.png')
        except Exception as e: print('png', e)
    for t in TEXTS.get(name, []):
        check('text: %s: "%s"' % (name, t), t in log)
    shown = '\n'.join(l for l in log.splitlines() if not l.startswith('SIM'))
    check('no [ ] { } or command name: ' + name, not any(c in shown for c in '[]{}') and not any(b in shown for b in BAD))

# behaviours
h = lambda k, app=E, vanilla=False: run(k, app, vanilla)[0]
R = DE2 + D2C + 'NEXTTAB'
check('FORMAT changes a result with fractions', h(R + ' FORMAT') != h(R))
check('FORMAT twice is back to the exact result', h(R + ' FORMAT FORMAT') == h(R))
check('BACK from the result is the Setup as it was', h(DE1 + SEP + '0 EXE 2 EXE NEXTTAB BACK') == h(DE1 + SEP + '0 EXE 2 EXE'))
check('BACK from a DE Setup is the Type list', h(DE1 + 'BACK') == h('UP'))
check('fields are kept after leaving', h(DE1 + SEP + 'BACK EXE EXE') == h(DE1 + SEP + 'UP'))
check('EXE on Execute = NEXTTAB', h(DE1 + SEP + 'DOWN DOWN EXE') == h(DE1 + SEP + 'NEXTTAB'))
check('BACK from Form a DE is the DE Setup', h(FD + 'EXE BACK') == h(DE1))
check('Solve It, then BACK: the Type list', h(PROP + SOLVE + 'BACK') == h('UP'))
check('the formed equation is in its own letters', 'dN/dT=' in run(PROP + SOLVE)[2])
check('table: DEL on both cells of a row takes the row out',
      h(TAB + 'UP UP UP DEL RIGHT DEL', Dn) == h(DT + '2 EXE 0 DOT 5 EXE 3 EXE 0 DOT 3 EXE UP UP RIGHT', Dn))
check('BACK from the table is the list, Discrete lit', h(DT + 'BACK', Dn) == h('UP UP', Dn))
check('UP UP UP from Binomial is F (Casio\'s last)', h('UP UP UP', Dn) == h('DOWN ' * 9 + 'UP UP', Dn))
# extras off: Casio's lists and tools
check('extras off: Distribution UP is F', h('UP', Dn, True) == h('DOWN ' * 7, Dn, True))
check('extras off: no Least n in Binomial TOOLS', 'Least n' not in run('EXE TOOLS', Dn, True)[2])
check('extras off: no Least n in Geometric TOOLS', 'Least n' not in run(GEO, Dn, True)[2])
check('extras off: Equation UP is Solver', h('UP', E, True) == h('DOWN DOWN', E, True))

if UPDATE:
    with open('homes3test_frames.txt', 'w', encoding='utf-8') as f:
        for n, v in got.items(): f.write(n + ' ' + v + '\n')
print('homes3test: passed %d of %d' % (passed, total))
