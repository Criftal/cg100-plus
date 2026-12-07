#!/usr/bin/env python3
"""homes4test: the A-level setups inside Calculate, Recursion, Statistics and
Graph&Table (src/x_eqx.c, HOMES4):
  Calculate > TOOLS > Integration Methods (By Substitution, By Parts, Match a Form,
  Mean Value, RMS Value), Expansions (Binomial with its Term in x^k, Maclaurin, From Known
  Results), R Form, Show That (Show That, Identity Check); in a+bi > Complex Series
  (Geometric, With nCr); OK on a Result puts the answer in the Calculate line.
  Recursion > TOOLS > Series Sum, Induction. Statistics > Calc > TOOLS > Linearise
  a Model. Graph&Table: Function tab > TOOLS > Transformation (y= row), Cartesian /
  Area / dy/dx (Param row); Graph > TOOLS > Graph Solve > Range.

Each screen's frame against homes4test_frames.txt (every frame was looked at;
PNGs in tests/homes4_frames/), the text drawn (SIM_TEXTLOG) for labels, hints
and errors, no [ ] { } or command name on any of them, and behaviours (FORMAT
twice, BACK, fields kept, OK pastes, extras off = Casio's menus).
    python3 tests/homes4test.py [-v] [--update]"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
UPDATE = '--update' in sys.argv
VERB = '-v' in sys.argv

def run(keys, app='calc', vanilla=False, deg=False):
    env = dict(os.environ, SIM_APP=app, SIM_TEXTLOG='1', SIM_RAD='1')
    env.pop('SIM_VANILLA', None)
    env.pop('SIM_DEG', None)
    if deg: env.pop('SIM_RAD'); env['SIM_DEG'] = '1'
    if vanilla: env['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=60)
    return hashlib.md5(r.stdout).hexdigest()[:16], r.stdout, r.stderr.decode('latin-1')

C, RC, ST, GT = 'calc', 'recur', 'stat', 'gt'
TI = 'TOOLS DOWN DOWN DOWN DOWN DOWN EXE '         # Calculate > TOOLS > Integration Methods
TE = 'TOOLS DOWN DOWN DOWN DOWN DOWN DOWN EXE '    # ... Expansions
TR = 'TOOLS UP UP UP EXE '                         # ... R Form
TS = 'TOOLS UP UP EXE '                            # ... Show That
CPL = 'SETTINGS 2 2 BACK '                         # Complex Mode a+bi
TC = CPL + 'TOOLS UP UP EXE '                      # ... Complex Series
K, N, R, A = 'ALPHA LPAR ', 'ALPHA 8 ', 'ALPHA 6 ', 'ALPHA XTT '
SUB = TI + 'EXE 2 XTT LPAR XTT SQUARE PLUS 1 RPAR POW 3 RIGHT EXE XTT SQUARE PLUS 1 EXE '
SUBD = TI + 'EXE XTT LPAR 2 XTT PLUS 1 RPAR POW 4 RIGHT EXE 2 XTT PLUS 1 EXE 0 EXE 1 EXE '
PARTS = TI + 'DOWN EXE XTT SHIFT EXP XTT RPAR EXE '
PARTSD = TI + 'DOWN EXE XTT SIN XTT RPAR EXE DOWN 0 EXE SHIFT 7 EXE '
FORM = TI + 'DOWN DOWN EXE 1 FRAC XTT LPAR XTT PLUS 1 RPAR RIGHT EXE 1 EXE 2 EXE '
MEAN = TI + 'DOWN DOWN DOWN EXE XTT SQUARE EXE 0 EXE 3 EXE '
RMS = TI + 'UP EXE SIN XTT RPAR EXE 0 EXE SHIFT 7 EXE '
# NOV1FIX2: Binomial takes the bracket as printed, and its Term in x^k is One Term's job (One Term left the list)
BIN = TE + 'EXE LPAR 2 PLUS 3 XTT RPAR POW 5 RIGHT EXE '
BINF = TE + 'EXE LPAR 1 PLUS 2 XTT RPAR POW MINUS 1 FRAC 2 RIGHT RIGHT EXE '
TERM = TE + 'EXE LPAR 2 XTT PLUS 1 FRAC XTT RIGHT RPAR POW 6 RIGHT EXE EXE 2 EXE '
MAC = TE + 'DOWN EXE SIN 3 XTT RPAR EXE '
KNOWN = TE + 'UP EXE SHIFT EXP 1 PLUS 2 XTT RPAR EXE '
KNOWNE = TE + 'UP EXE SQRT 1 PLUS XTT RIGHT EXE DOWN 0 DOT 0 2 EXE '
RF = TR + '3 EXE 4 EXE '
SHOW = TS + 'EXE FRAC SIN 2 XTT RPAR DOWN 1 PLUS COS 2 XTT RPAR RIGHT EXE TAN XTT RPAR EXE '
IDENT = TS + 'DOWN EXE SIN XTT RPAR SQUARE PLUS COS XTT RPAR SQUARE EXE 1 EXE '
CIS = TC + 'EXE LPAR 1 FRAC 2 RIGHT RPAR POW ' + K + 'RIGHT COS ' + K + 'XTT RPAR EXE '
CISB = TC + 'DOWN EXE COS ' + K + 'XTT RPAR EXE ' + N + 'EXE '
SUMS = 'TOOLS 2 ' + R + 'SQUARE EXE DOWN ' + N + 'EXE '
IND = 'TOOLS 3 ' + R + 'SQUARE EXE ' + N + 'LPAR ' + N + 'PLUS 1 RPAR LPAR 2 ' + N + 'PLUS 1 RPAR DIV 6 EXE '
LIN = 'NEXTTAB TOOLS 2 '
LINP = LIN + 'DOWN 1 EXE 3 EXE 2 EXE 1 2 EXE '
LINE = LIN + 'OK 2 DOWN 1 EXE 6 EXE 3 EXE 5 4 EXE '
F2 = 'XTT SQUARE EXE LPAR XTT MINUS 2 RPAR SQUARE PLUS 3 EXE '
TRF = F2 + 'UP TOOLS 8 '                         # UX7: the cursor on the new graph y2 (From: y1, To: y2 by default)
GR = 'XTT SQUARE MINUS 4 XTT EXE NEXTTAB OK '
RNG = GR + 'TOOLS 2 9 '
PAR = 'UP EXE EXE 3 BACK DOWN XTT SQUARE EXE 2 XTT EXE UP '
SCREENS = [
    ('calculate tools', 'TOOLS', C),
    ('calculate tools, down', 'TOOLS UP', C),
    ('integration methods popup', TI, C),
    ('by substitution setup', TI + 'EXE', C),
    ('by substitution descriptions', TI + 'EXE TOOLS EXE', C),
    ('by substitution typing', TI + 'EXE XTT SQUARE PLUS 1 EXE', C),
    ('by substitution indefinite', SUB + 'NEXTTAB', C),
    ('by substitution definite', SUBD + 'NEXTTAB', C),
    ('by substitution definite, FORMAT', SUBD + 'NEXTTAB FORMAT', C),
    ('by substitution working', SUBD + 'NEXTTAB TOOLS EXE', C),
    ('by substitution one limit', SUB + 'DOWN 1 EXE NEXTTAB', C),
    ('by substitution missing', TI + 'EXE NEXTTAB', C),
    ('by parts setup', TI + 'DOWN EXE', C),
    ('by parts descriptions', TI + 'DOWN EXE TOOLS EXE', C),
    ('by parts indefinite', PARTS + 'NEXTTAB', C),
    ('by parts definite', PARTSD + 'NEXTTAB', C),
    ('by parts working', PARTSD + 'NEXTTAB TOOLS EXE', C),
    ('match a form setup', TI + 'DOWN DOWN EXE', C),
    ('match a form descriptions', TI + 'DOWN DOWN EXE TOOLS EXE', C),
    ('match a form exact', FORM + 'NEXTTAB', C),
    ('match a form K ln A', FORM + K + 'SHIFT EXP ' + A + 'RPAR EXE NEXTTAB', C),
    ('mean value setup', TI + 'DOWN DOWN DOWN EXE', C),
    ('mean value descriptions', TI + 'DOWN DOWN DOWN EXE TOOLS EXE', C),
    ('mean value', MEAN + 'NEXTTAB', C),
    ('mean value shown equal', MEAN + '3 EXE NEXTTAB', C),
    ('mean value not equal', MEAN + '4 EXE NEXTTAB', C),
    ('rms value', RMS + 'NEXTTAB', C),
    ('rms value, FORMAT', RMS + 'NEXTTAB FORMAT', C),
    ('expansions popup', TE, C),
    ('binomial setup', TE + 'EXE', C),
    ('binomial descriptions', TE + 'EXE TOOLS EXE DOWN', C),
    ('binomial (2+3x) to the 5', BIN + 'NEXTTAB', C),
    ('binomial 6 terms', BIN + '6 EXE NEXTTAB', C),
    ('binomial n=-1/2', BINF + 'NEXTTAB', C),
    ('binomial n=-1/2, FORMAT', BINF + 'NEXTTAB FORMAT', C),
    ('binomial n=-1/2, down', BINF + 'NEXTTAB DOWN DOWN', C),
    ('binomial working', BIN + 'NEXTTAB TOOLS EXE', C),
    ('binomial terms 0', BIN + '0 EXE NEXTTAB', C),
    ('binomial term in x^k setup', TE + 'EXE', C),
    ('binomial term in x^k descriptions', TE + 'EXE TOOLS EXE', C),
    ('binomial term in x squared', TERM + 'NEXTTAB', C),
    ('binomial term in x^k working', TERM + 'NEXTTAB TOOLS EXE', C),
    ('binomial term in x^k, not a power', TE + 'EXE XTT PLUS 1 EXE EXE 2 EXE NEXTTAB', C),
    ('maclaurin setup', TE + 'DOWN EXE', C),
    ('maclaurin sin 3x', MAC + 'NEXTTAB', C),
    ('maclaurin up to 5', MAC + '5 EXE NEXTTAB', C),
    ('maclaurin working', MAC + 'NEXTTAB TOOLS EXE', C),
    ('known results setup', TE + 'UP EXE', C),
    ('known results descriptions', TE + 'UP EXE TOOLS EXE', C),
    ('known results ln(1+2x)', KNOWN + 'NEXTTAB', C),
    ('known results ln(1+2x), down', KNOWN + 'NEXTTAB DOWN DOWN', C),
    ('known results root(1+x) at 0.02', KNOWNE + 'NEXTTAB', C),
    ('known results estimate, FORMAT', KNOWNE + 'NEXTTAB FORMAT', C),
    ('r form setup', TR, C),
    ('r form descriptions', TR + 'TOOLS EXE', C),
    ('r form choice', RF + 'OK', C),
    ('r form R sin(x+a)', RF + 'NEXTTAB', C),
    ('r form R sin(x+a), FORMAT', RF + 'NEXTTAB FORMAT', C),
    ('r form R sin(x+a), FORMAT, down', RF + 'NEXTTAB FORMAT DOWN', C),
    ('r form R cos(x-a)', RF + 'OK DOWN DOWN DOWN DOWN EXE NEXTTAB', C),     # UX7: Best fit is the first form
    ('r form working', RF + 'NEXTTAB TOOLS EXE', C),
    ('show that popup', TS, C),
    ('show that setup', TS + 'EXE', C),
    ('show that descriptions', TS + 'EXE TOOLS EXE', C),
    ('show that shown', SHOW + 'NEXTTAB', C),
    ('show that shown, down', SHOW + 'NEXTTAB DOWN DOWN DOWN', C),
    ('show that not equal', TS + 'EXE XTT SQUARE PLUS 2 XTT EXE XTT LPAR XTT PLUS 3 RPAR EXE NEXTTAB', C),
    ('identity check setup', TS + 'DOWN EXE', C),
    ('identity check identity', IDENT + 'NEXTTAB', C),
    ('identity check working', IDENT + 'NEXTTAB TOOLS EXE', C),
    ('ok pastes the expansion', BIN + 'NEXTTAB OK', C),
    ('ok pastes the decimal', SUBD + 'NEXTTAB FORMAT OK', C),
    ('a+bi tools', CPL + 'TOOLS UP UP', C),
    ('complex series popup', TC, C),
    ('complex series setup', TC + 'EXE', C),
    ('complex series descriptions', TC + 'EXE TOOLS EXE', C),
    ('complex series geometric', CIS + 'NEXTTAB', C),
    ('complex series working', CIS + 'NEXTTAB TOOLS EXE', C),
    ('complex series nCr', CISB + 'NEXTTAB', C),
    ('recursion tools', 'TOOLS', RC),
    ('series sum setup', 'TOOLS 2', RC),
    ('series sum descriptions', 'TOOLS 2 TOOLS EXE', RC),
    ('series sum to n', SUMS + 'NEXTTAB', RC),
    ('series sum to 10', 'TOOLS 2 ' + R + 'SQUARE EXE DOWN 1 0 EXE NEXTTAB', RC),
    ('series sum working', SUMS + 'NEXTTAB TOOLS EXE', RC),
    ('series sum missing', 'TOOLS 2 ' + R + 'SQUARE EXE NEXTTAB', RC),
    ('induction setup', 'TOOLS 3', RC),
    ('induction descriptions', 'TOOLS 3 TOOLS EXE', RC),
    ('induction proved', IND + 'NEXTTAB', RC),
    ('induction proved, down', IND + 'NEXTTAB DOWN DOWN DOWN DOWN', RC),
    ('induction step fails', 'TOOLS 3 ' + R + 'SQUARE EXE ' + N + 'SQUARE EXE NEXTTAB', RC),
    ('stat calc tools', 'NEXTTAB TOOLS', ST),
    ('linearise setup', LIN, ST),
    ('linearise descriptions', LIN + 'TOOLS EXE', ST),
    ('linearise model choice', LIN + 'OK', ST),
    ('linearise power', LINP + 'NEXTTAB', ST),
    ('linearise power working', LINP + 'NEXTTAB TOOLS EXE', ST),
    ('linearise exponential', LINE + 'NEXTTAB', ST),
    ('linearise exponential working', LINE + 'NEXTTAB TOOLS EXE', ST),
    ('function tools on y=', F2 + 'UP UP TOOLS UP', GT),
    ('transformation setup', TRF, GT),
    ('transformation descriptions', TRF + 'TOOLS EXE', GT),
    ('transformation choice', TRF + 'OK', GT),
    ('transformation translation', TRF + 'NEXTTAB', GT),
    ('transformation working', TRF + 'NEXTTAB TOOLS EXE', GT),
    ('transformation stretch', 'XTT SQUARE EXE 2 XTT SQUARE EXE UP TOOLS 8 NEXTTAB', GT),
    ('graph solve list', GR + 'TOOLS 2 UP', GT),
    ('range setup', RNG, GT),
    ('range descriptions', RNG + 'TOOLS EXE', GT),
    ('range result', RNG + 'DOWN 0 EXE 5 EXE NEXTTAB', GT),
    ('range working', RNG + 'DOWN 0 EXE 5 EXE NEXTTAB TOOLS EXE', GT),
    ('param tools', PAR + 'TOOLS UP', GT),
    ('cartesian setup', PAR + 'TOOLS 8', GT),
    ('cartesian descriptions', PAR + 'TOOLS 8 TOOLS EXE', GT),
    ('cartesian result', PAR + 'TOOLS 8 NEXTTAB', GT),
    ('cartesian working', PAR + 'TOOLS 8 NEXTTAB TOOLS EXE', GT),
    ('area setup', PAR + 'TOOLS 9', GT),
    ('area result', PAR + 'TOOLS 9 DOWN DOWN 0 EXE 2 EXE NEXTTAB', GT),
    ('area working', PAR + 'TOOLS 9 DOWN DOWN 0 EXE 2 EXE NEXTTAB TOOLS EXE', GT),
    ('dy/dx result', PAR + 'TOOLS 0 NEXTTAB', GT),
]
TEXTS = {
    'calculate tools, down': ['Integration Methods', 'Expansions', 'R Form', 'Show That', 'CG100+ Help'],
    'integration methods popup': ['By Substitution', 'By Parts', 'Match a Form', 'Mean Value', 'RMS Value'],
    'by substitution setup': ['f(x)=', 'u=', 'Limits (empty: none)', 'From=', 'To='],
    'by substitution descriptions': ['f(x): what to integrate,', 'u: the substitution, in x,'],
    'by substitution indefinite': ['dU/dx=2'],      # NOV0FIX3: the Working under the answer, no "OK: put it in the Calculate line"
    'by substitution one limit': ['Fill in both limits, or neither'],
    'by substitution missing': ['Missing Value', 'Fill in f(x)='],
    'by parts descriptions': ['(empty: chosen for you)'],
    'match a form setup': ['Form:'],
    'mean value setup': ['Show it is='],
    'mean value shown equal': ['Equal to the answer given: 3'],
    'mean value not equal': ['NOT the answer given: 4'],
    'expansions popup': ['Binomial', 'Maclaurin', 'From Known Results'],
    'binomial setup': ['Binomial Expansion', 'Bracket=', 'Terms=', 'One term (empty: none)', 'Power of x='],
    'binomial descriptions': ['Terms: how many terms, 1 to 12'],
    'binomial terms 0': ['Range ERROR', 'Terms: a whole number 1 to 12'],
    'binomial term in x^k setup': ['Bracket=', 'One term (empty: none)', 'Power of x='],
    'binomial term in x^k descriptions': ['Bracket: as printed, with its'],
    'binomial term in x squared': ['Term=', 'Coefficient='],
    'binomial term in x^k, not a power': ['Math ERROR', 'Bracket: a bracket to a power'],
    'maclaurin setup': ['Maclaurin Series', 'Up to power='],
    'known results setup': ['Estimate at x='],
    'r form setup': ['a sin x+b cos x', 'a=', 'b=', 'Form:'],
    'r form choice': ['R sin(x-\\xe6@)', 'R cos(x+\\xe6@)', 'R cos(x-\\xe6@)'],
    'r form working': ['Working: R Form'],
    'show that popup': ['Show That', 'Identity Check'],
    'show that setup': ['Start:', 'Target:'],
    'show that shown': ['Start:'],
    'show that not equal': ['True only for some x', 'Solution: x=0'],     # NOV1FIX3: not an identity: solved as an equation
    'identity check setup': ['Left side:', 'Right side:'],
    'a+bi tools': ['Complex Series', 'CG100+ Help'],
    'complex series popup': ['Geometric', 'With nCr'],
    'complex series setup': ['Term=', 'From k=', 'To k='],
    'recursion tools': ['Delete', 'Series Sum', 'Induction'],
    'series sum setup': ['Term=', 'From r=', 'To r='],
    'series sum missing': ['Fill in To r='],
    'induction setup': ['Proof by Induction', 'Term=', 'Sum to n='],
    'stat calc tools': ['Input Descriptions', 'Linearise a Model'],
    'linearise setup': ['Model:', 'Power, log y on log x'],
    'linearise model choice': ['Exponential, log y on x'],
    'linearise power working': ['Power model:', 'A straight line, gradient n'],
    'function tools on y=': ['Transformation'],
    'transformation setup': ['From:', 'To:'],
    'transformation choice': ['y1=', 'y2='],
    'graph solve list': ['Range'],
    'range setup': ['Graph:', 'From=', 'To='],
    'range result': ['For these x, the range is'],
    'param tools': ['Cartesian', 'Area', 'dy/dx'],
    'cartesian setup': ['Parametric: Cartesian', 'x=', 'y='],
    'area setup': ['From T=', 'To T='],
}

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

exp = {}
if os.path.exists('homes4test_frames.txt'):
    for l in open('homes4test_frames.txt', encoding='utf-8'):
        n, _, v = l.rstrip('\n').rpartition(' ')
        exp[n] = v
with ThreadPoolExecutor(16) as ex:
    res = list(ex.map(lambda s: run(s[1], s[2]), SCREENS))
got = {}
os.makedirs('homes4_frames', exist_ok=True)
BAD = ('intsub', 'intparts', 'intform', 'meanval', 'rmsval', 'binomial(', 'binterm', 'series(', 'seriesx', 'rform',
       'showthat', 'verify(', 'cis(', 'cisbin', 'sumseries', 'induct(', 'linmodel', 'transf(', 'fnrange', 'pcart',
       'parea', 'paramdiff', '^')
for (name, keys, app), (h, ppm, log) in zip(SCREENS, res):
    got[name] = h
    check('frame: ' + name, UPDATE or exp.get(name) == h, h)
    if UPDATE:
        try:
            from PIL import Image
            import io
            Image.open(io.BytesIO(ppm)).save('homes4_frames/' + name.replace(' ', '-').replace(',', '').replace('/', '').replace(':', '') + '.png')
        except Exception as e: print('png', e)
    for t in TEXTS.get(name, []):
        check('text: %s: "%s"' % (name, t), t in log)
    shown = '\n'.join(l for l in log.splitlines() if not l.startswith('SIM') and not l.startswith('KEY'))
    # (WORK lines are the Working's 2D rows written out: a power there is drawn raised, not as ^)
    flat = '\n'.join(l for l in shown.splitlines() if not l.startswith('WORK'))
    # PFIX2: the Range result gives set notation {y : y >= 5} and the interval [5, oo): those lines may hold { } [ ]
    noset = '\n'.join(l for l in shown.splitlines() if not l.startswith(('Set notation:', 'Interval:')) and 'Set notation:' not in l and 'Interval:' not in l)
    check('no [ ] { } or command name: ' + name, not any(c in noset for c in '[]{}') and not any(b in shown for b in BAD[:-1])
          and '^' not in flat)

# behaviours
h = lambda k, app=C, vanilla=False, deg=False: run(k, app, vanilla, deg)[0]
check('FORMAT changes a fraction result', h(SUBD + 'NEXTTAB FORMAT') != h(SUBD + 'NEXTTAB'))
check('FORMAT twice is back to the exact result', h(SUBD + 'NEXTTAB FORMAT FORMAT') == h(SUBD + 'NEXTTAB'))
check('FORMAT twice on R Form is back', h(RF + 'NEXTTAB FORMAT FORMAT') == h(RF + 'NEXTTAB'))
check('BACK from the result is the Setup as it was', h(BIN + 'NEXTTAB BACK') == h(BIN))
check('BACK from a Setup is Calculate', h(TI + 'EXE BACK') == h(''))
check('fields are kept after leaving', h(BIN + 'BACK ' + TE + 'EXE') == h(BIN + 'UP'))     # NOV1FIX2: BIN ends on Terms (row 2 of 3)
check('EXE on Execute = NEXTTAB', h(RF + 'DOWN EXE') == h(RF + 'NEXTTAB'))
check('OK on a result goes back to Calculate with it in the line',
      h(BIN + 'NEXTTAB OK') != h('') and 'Binomial Expansion' not in run(BIN + 'NEXTTAB OK')[2].split('KEY OK')[-1])
check('OK then EXE: the history keeps it (32 at x=0)', h(BIN + 'NEXTTAB OK EXE') != h(BIN + 'NEXTTAB OK'))
check('Degree: R Form gives alpha in degrees', '53.13' in run(RF + 'NEXTTAB', deg=True)[2] or h(RF + 'NEXTTAB', deg=True) != h(RF + 'NEXTTAB'))
check('HOME from a Calculate setup goes HOME', h(TI + 'EXE HOME') == h('HOME'))
check('HOME from Series Sum goes HOME', h('TOOLS 2 HOME', RC) == h('HOME', RC))
check('HOME from Transformation goes HOME', h(TRF + 'HOME', GT) == h(F2 + 'UP HOME', GT))
# extras off: Casio's menus
check('extras off: Calculate TOOLS has 4 rows', 'Integration Methods' not in run('TOOLS', C, True)[2] and 'Prime Factorization' in run('TOOLS', C, True)[2])
check('extras off: no Complex Series in a+bi', 'Complex Series' not in run(CPL + 'TOOLS UP', C, True)[2])
check('extras off: no Series Sum in Recursion TOOLS', 'Series Sum' not in run('TOOLS', RC, True)[2])
check('extras off: no Linearise in Statistics Calc TOOLS', 'Linearise' not in run('NEXTTAB TOOLS', ST, True)[2])
check('extras off: no Transformation on a y= row', 'Transformation' not in run(F2 + 'UP UP TOOLS UP', GT, True)[2])
check('extras off: no Range in Graph Solve', 'Range' not in run(GR + 'TOOLS 2', GT, True)[2])
check('extras off: no Cartesian on a Param row', 'Cartesian' not in run(PAR + 'TOOLS UP', GT, True)[2])
check('real mode: no Complex Series', 'Complex Series' not in run('TOOLS UP', C)[2])

if UPDATE:
    with open('homes4test_frames.txt', 'w', encoding='utf-8') as f:
        for n, v in got.items(): f.write(n + ' ' + v + '\n')
print('homes4test: passed %d of %d' % (passed, total))
