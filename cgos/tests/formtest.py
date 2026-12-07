#!/usr/bin/env python3
"""The Formula Solver (src/x_formula.c).
    formtest.py [-v] [--update]
1. Engine: build tests/formtest.c with the sanitizers and run it.
2. Screens: every Formula Solver screen from the simulator against
   formtest_screens.txt (a hash of each; the real OS has no such screens, so
   they were checked by eye). -v saves them in out/form/; after a change look
   at those, then --update. With CG100+'s extras off (SIM_VANILLA) TOOLS must
   do nothing on Equation's type screen.
Run without SIM_VANILLA."""
import hashlib, io, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = HERE + '/../src'
SIM = HERE + '/../sim/build/sim'
VERBOSE, UPDATE = '-v' in sys.argv, '--update' in sys.argv

DROP = '2 0 EXE 0 EXE DOWN 9 DOT 8 EXE'                     # s=20 u=0 a=9.8
TWICE = '1 5 EXE 2 0 EXE DOWN MINUS 9 DOT 8 EXE'            # s=15 u=20 a=-9.8
BEAM = '6 EXE 1 0 0 EXE 1 EXE 1 EXE 5 0 EXE 2 EXE'        # (UX5: q from the right-hand end)
# PG09: the Further Mechanics list
DOWN = lambda n: ' '.join(['DOWN'] * n)
Q4B = 'TOOLS 1 6 3 EXE 1 EXE 1 EXE 0 EXE ' + DOWN(5) + ' 2 1 EXE'                     # y431 Jun24 Q4b: loss 21%
LETTERS = 'TOOLS 1 6 ALPHA 7 EXE 3 ALPHA 7 EXE ALPHA 1 EXE 0 EXE ' + DOWN(4) + ' FRAC 5 DOWN 2 4 RIGHT ALPHA 7 ALPHA 1 SQUARE EXE'   # y431 Nov20 Q6d
OBLIQUE, WALL, SLOPE, SLOPE_DOWN, VCIRC, VOUT, COM = ('TOOLS 4 %d' % n for n in range(1, 8))
NOV21 = OBLIQUE + ' 2 EXE 4 EXE DOWN 6 EXE 0 EXE 2 DOT 5 EXE 9 0 EXE ' + DOWN(5) + ' 4 5 EXE'   # y421 nov21 Q5
JUN24 = OBLIQUE + ' 3 EXE 5 EXE DOT 8 EXE DOWN 0 EXE 2 EXE 6 0 EXE DOWN DOWN 0 EXE'    # y421 jun24 Q12b: A at rest
JUN19 = WALL + ' DOT 6 EXE 3 EXE 2 EXE ' + DOWN(7) + ' 1 DOT 1 5 2 EXE'                 # y421 jun19 Q11b
NOV20 = SLOPE + ' 2 0 EXE DOWN 9 EXE 4 EXE 3 0 EXE DOWN FRAC SQRT 3 DOWN 4 9 EXE'       # y431 Nov20 Q4
SLACK = VCIRC + ' DOT 5 EXE 2 EXE DOWN 8 EXE DOWN DOWN DOWN 0 EXE'
LEAVES = VOUT + ' 1 EXE 2 EXE DOWN 0 EXE DOWN DOWN DOWN 0 EXE'
NEEDED = COM + ' 3 EXE 0 EXE DOWN DOWN 4 EXE DOWN DOWN DOWN DOWN 1 EXE'
SCREENS = {
    'popup': 'TOOLS',
    'pure_list': 'TOOLS 3',
    'ap_result': 'TOOLS 3 1 3 EXE 2 EXE 1 0 EXE NEXTTAB',
    'gp_letters': 'TOOLS 3 2 DOWN DOWN ALPHA XTT EXE ALPHA 6 EXE DOWN DOWN DOWN NEXTTAB',     # NOV2FIX1: under the Sigma rows
    'triangle_two': 'TOOLS 3 3 5 EXE 6 EXE DOWN 5 0 EXE NEXTTAB',
    'triangle_two_second': 'TOOLS 3 3 5 EXE 6 EXE DOWN 5 0 EXE NEXTTAB RIGHT',
    'arc_result': 'TOOLS 3 4 2 EXE 1 DOT 5 EXE NEXTTAB',
    'tools_form': 'TOOLS 1 6 TOOLS',
    'assumptions_collisions': 'TOOLS 1 6 TOOLS 2',
    'assumptions_scrolled': 'TOOLS 1 6 TOOLS 2 DOWN DOWN DOWN',
    'assumptions_projectile': 'TOOLS 1 2 TOOLS 2',
    'tools_result_letters': 'TOOLS 1 2 ALPHA 1 EXE ALPHA XTT EXE DOWN ALPHA COMMA EXE NEXTTAB TOOLS',
    'mech_list': 'TOOLS 1',
    'normal_list': 'TOOLS 2',
    'mech_list_back': 'TOOLS 1 BACK',
    'collisions': 'TOOLS 1 6',
    'collisions_result': 'TOOLS 1 6 2 EXE 3 EXE 4 EXE MINUS 1 EXE DOWN DOWN DOT 5 EXE NEXTTAB',
    'collisions_letters': 'TOOLS 1 6 ALPHA 7 EXE ALPHA 7 EXE ALPHA 1 EXE 0 EXE DOWN DOWN ALPHA SQUARE EXE NEXTTAB',
    'collisions_letters_down': 'TOOLS 1 6 ALPHA 7 EXE ALPHA 7 EXE ALPHA 1 EXE 0 EXE DOWN DOWN ALPHA SQUARE EXE NEXTTAB DOWN DOWN',
    'energy': 'TOOLS 1 7',
    'power': 'TOOLS 1 8',
    'circular': 'TOOLS 1 9',
    'circular_result': 'TOOLS 1 9 DOT 5 EXE 2 EXE 3 EXE NEXTTAB',
    'elastic': 'TOOLS 1 0',
    'shm': 'TOOLS 1 ALPHA XTT',
    'letters_form': 'TOOLS 1 2 ALPHA 1 EXE ALPHA XTT EXE DOWN ALPHA COMMA EXE',
    'letters_result': 'TOOLS 1 2 ALPHA 1 EXE ALPHA XTT EXE DOWN ALPHA COMMA EXE NEXTTAB',
    'letters_scrolled': 'TOOLS 1 2 ALPHA 1 EXE ALPHA XTT EXE DOWN ALPHA COMMA EXE NEXTTAB DOWN',
    'letters_working': 'TOOLS 1 2 ALPHA 1 EXE ALPHA XTT EXE DOWN ALPHA COMMA EXE NEXTTAB FORMAT',
    'letters_suvat': 'TOOLS 1 1 DOWN ALPHA 1 EXE ALPHA 2 EXE ALPHA XTT EXE NEXTTAB',
    'normal2_form': 'TOOLS 2 2 5 0 EXE 0 DOT 8 EXE DOWN 4 0 EXE 0 DOT 1 EXE',
    'normal2_result': 'TOOLS 2 2 5 0 EXE 0 DOT 8 EXE DOWN 4 0 EXE 0 DOT 1 EXE NEXTTAB',
    'normal1_result': 'TOOLS 2 1 DOWN 0 DOT 9 5 EXE DOWN 1 0 0 EXE 1 5 EXE NEXTTAB',
    'popup_back': 'TOOLS BACK',
    'suvat': 'TOOLS 1 1',
    'suvat_filled': 'TOOLS 1 1 ' + DROP,
    'suvat_result': 'TOOLS 1 1 ' + DROP + ' NEXTTAB',
    'suvat_execute': 'TOOLS 1 1 ' + DROP + ' DOWN EXE',
    'result_back': 'TOOLS 1 1 ' + DROP + ' NEXTTAB BACK',
    'form_back': 'TOOLS 1 1 2 0 EXE BACK',
    'kept': 'TOOLS 1 1 2 0 EXE BACK TOOLS 1 1',
    'two_first': 'TOOLS 1 1 ' + TWICE + ' NEXTTAB',
    'two_second': 'TOOLS 1 1 ' + TWICE + ' NEXTTAB RIGHT',
    'small_number': 'TOOLS 1 1 DOWN 0 EXE DOT 0 0 0 1 5 EXE DOWN 1 0 EXE NEXTTAB',
    'long_number': 'TOOLS 1 1 DOWN MINUS 1 DOT 2 3 4 5 6 7 8 9 1 2 EXP10 1 5 EXE UP',
    'typing': 'TOOLS 1 1 SQRT 2',
    'typing_tall_top': 'TOOLS 1 1 1 FRAC 2',
    'typing_tall_bottom': 'TOOLS 1 1 DOWN DOWN DOWN DOWN 1 FRAC 2',
    'edit': 'TOOLS 1 1 2 0 EXE UP OK',
    'edit_emptied': 'TOOLS 1 1 2 0 EXE UP OK AC EXE',
    'edit_cancelled': 'TOOLS 1 1 2 0 EXE UP 5 BACK',
    'shift': 'TOOLS 1 1 SHIFT',
    'err_not_enough': 'TOOLS 1 1 2 0 EXE NEXTTAB',
    'err_no_solution': 'TOOLS 1 1 2 5 EXE 2 0 EXE DOWN MINUS 1 0 EXE NEXTTAB',
    'err_range': 'TOOLS 1 1 DOWN DOWN DOWN DOWN MINUS 2 EXE NEXTTAB',
    'err_syntax': 'TOOLS 1 1 2 PLUS EXE',
    'proj': 'TOOLS 1 2',
    'proj_emptied_default': 'TOOLS 1 2 DOWN DOWN DEL',
    'proj_result': 'TOOLS 1 2 2 0 EXE 3 5 EXE NEXTTAB',
    'proj_two_angles': 'TOOLS 1 2 2 0 EXE DOWN DOWN DOWN DOWN 3 0 EXE NEXTTAB',
    'proj_straight_up': 'TOOLS 1 2 2 0 EXE 9 0 EXE NEXTTAB',
    'forces': 'TOOLS 1 3',
    'forces_result': 'TOOLS 1 3 3 0 EXE 5 EXE DOWN DOT 2 EXE 4 0 EXE NEXTTAB',
    'down': 'TOOLS 1 4',
    'down_result': 'TOOLS 1 4 3 0 EXE 4 EXE DOWN DOT 2 EXE 0 EXE NEXTTAB',
    'moments': 'TOOLS 1 5',
    'moments_bottom': 'TOOLS 1 5 UP UP',
    'moments_filled': 'TOOLS 1 5 ' + BEAM,
    'moments_result': 'TOOLS 1 5 ' + BEAM + ' NEXTTAB',
    # PG09: reverse solving, Working for results in numbers, the forms it added
    'further_list': 'TOOLS 4',
    'further_list_end': 'TOOLS 4 UP',
    'further_list_back': 'TOOLS 4 BACK',
    'collisions_bottom': 'TOOLS 1 6 UP UP',
    'loss_percent_form': Q4B,
    'loss_percent_result': Q4B + ' NEXTTAB',
    'loss_percent_tools': Q4B + ' NEXTTAB TOOLS',
    'loss_percent_working': Q4B + ' NEXTTAB FORMAT',
    'loss_percent_working_2': Q4B + ' NEXTTAB FORMAT ' + DOWN(10),
    'loss_percent_working_3': Q4B + ' NEXTTAB FORMAT ' + DOWN(20),
    'loss_percent_working_4': Q4B + ' NEXTTAB FORMAT ' + DOWN(30),
    'loss_letters_form': LETTERS,
    'loss_letters_result': LETTERS + ' NEXTTAB',
    'loss_letters_result_down': LETTERS + ' NEXTTAB DOWN DOWN',
    'loss_letters_working': LETTERS + ' NEXTTAB TOOLS 2 ' + DOWN(12),
    'loss_letters_decimal': LETTERS + ' NEXTTAB FORMAT',    # (UX5: FORMAT turns -u/4 into -0.25u; the Working is TOOLS 2)
    'loss_letters_working_2': LETTERS + ' NEXTTAB TOOLS 2 ' + DOWN(24),
    'numbers_working': 'TOOLS 1 1 ' + DROP + ' NEXTTAB FORMAT',
    'numbers_tools': 'TOOLS 1 1 ' + DROP + ' NEXTTAB TOOLS',
    'normal_tools': 'TOOLS 2 1 DOWN 0 DOT 9 5 EXE DOWN 1 0 0 EXE 1 5 EXE NEXTTAB TOOLS',
    'oblique': OBLIQUE,
    'oblique_bottom': OBLIQUE + ' UP UP',
    'oblique_e_result': NOV21 + ' NEXTTAB',
    'oblique_e_result_down': NOV21 + ' NEXTTAB DOWN DOWN DOWN',
    'oblique_e_working': NOV21 + ' NEXTTAB FORMAT',
    'oblique_e_working_2': NOV21 + ' NEXTTAB FORMAT ' + DOWN(8),
    'oblique_e_working_3': NOV21 + ' NEXTTAB FORMAT ' + DOWN(16),
    'oblique_rest_result': JUN24 + ' NEXTTAB',
    'oblique_rest_result_down': JUN24 + ' NEXTTAB DOWN DOWN',
    'oblique_rest_working': JUN24 + ' NEXTTAB FORMAT',
    'oblique_rest_working_2': JUN24 + ' NEXTTAB FORMAT ' + DOWN(18),
    'oblique_wrong_way': OBLIQUE + ' 3 EXE 5 EXE DOT 8 EXE DOWN 0 EXE 2 EXE 1 2 0 EXE DOWN DOWN 0 EXE NEXTTAB',
    'oblique_assumptions': OBLIQUE + ' TOOLS 2',
    'oblique_assumptions_2': OBLIQUE + ' TOOLS 2 ' + DOWN(6),
    'oblique_assumptions_3': OBLIQUE + ' TOOLS 2 ' + DOWN(12),
    'wall': WALL,
    'wall_bottom': WALL + ' UP UP',
    'wall_result': JUN19 + ' NEXTTAB',
    'wall_result_down': JUN19 + ' NEXTTAB DOWN DOWN DOWN',
    'wall_working': JUN19 + ' NEXTTAB FORMAT',
    'wall_working_2': JUN19 + ' NEXTTAB FORMAT ' + DOWN(14),
    'wall_working_3': JUN19 + ' NEXTTAB FORMAT ' + DOWN(28),
    'wall_assumptions': WALL + ' TOOLS 2',
    'wall_assumptions_2': WALL + ' TOOLS 2 ' + DOWN(6),
    'wall_assumptions_3': WALL + ' TOOLS 2 ' + DOWN(12),
    'slope': SLOPE,
    'slope_bottom': SLOPE + ' UP UP',
    'slope_filled': NOV20,
    'slope_result': NOV20 + ' NEXTTAB',
    'slope_working': NOV20 + ' NEXTTAB FORMAT',
    'slope_working_2': NOV20 + ' NEXTTAB FORMAT ' + DOWN(9),
    'slope_assumptions': SLOPE + ' TOOLS 2',
    'slope_assumptions_2': SLOPE + ' TOOLS 2 ' + DOWN(6),
    'slope_assumptions_3': SLOPE + ' TOOLS 2 ' + DOWN(12),
    'slope_down': SLOPE_DOWN,
    'vcircle': VCIRC,
    'vcircle_bottom': VCIRC + ' UP UP',
    'vcircle_result': SLACK + ' NEXTTAB',
    'vcircle_working': SLACK + ' NEXTTAB FORMAT',
    'vcircle_working_2': SLACK + ' NEXTTAB FORMAT ' + DOWN(8),
    'vcircle_working_3': SLACK + ' NEXTTAB FORMAT ' + DOWN(16),
    'vcircle_assumptions': VCIRC + ' TOOLS 2',
    'vcircle_assumptions_2': VCIRC + ' TOOLS 2 ' + DOWN(6),
    'vcircle_assumptions_3': VCIRC + ' TOOLS 2 ' + DOWN(12),
    'vcircle_assumptions_4': VCIRC + ' TOOLS 2 ' + DOWN(18),
    'outside': VOUT,
    'outside_result': LEAVES + ' NEXTTAB',
    'outside_working': LEAVES + ' NEXTTAB FORMAT',
    'outside_working_2': LEAVES + ' NEXTTAB FORMAT ' + DOWN(8),
    'outside_assumptions': VOUT + ' TOOLS 2',
    'outside_assumptions_2': VOUT + ' TOOLS 2 ' + DOWN(6),
    'com': COM,
    'com_bottom': COM + ' UP UP',
    'com_result': NEEDED + ' NEXTTAB',
    'com_working': NEEDED + ' NEXTTAB FORMAT',
    'com_assumptions': COM + ' TOOLS 2',
    'com_assumptions_2': COM + ' TOOLS 2 ' + DOWN(6),
    'com_assumptions_3': COM + ' TOOLS 2 ' + DOWN(12),
}

# UX5 (CRITIQUE-1 finding 4): Input Descriptions, Diagram, the DEL hint, weight, a pull at an angle, reasons
MOM_AQA = 'TOOLS 1 5 7 EXE DOWN 1 DOT 4 EXE 2 EXE 0 EXE 0 EXE 0 EXE 0 EXE 4 ALPHA COMMA EXE'    # AQA 7357/2 Jun23 Q17
MOM_FROM_P = 'TOOLS 1 5 7 EXE DOWN 1 DOT 4 EXE 5 EXE 0 EXE 0 EXE 0 EXE 0 EXE 3 9 DOT 2 EXE'      # q read from P
OCR_ENERGY = 'TOOLS 1 7 5 EXE DOWN 2 EXE 5 EXE 2 DOT 5 8 8 1 9 0 4 5 1 EXE DOWN 3 EXE 1 0 EXE DEL DOWN 2 5 EXE'   # OCR Y421 Jun22 Q6b
OCR_SLOPE = 'TOOLS 4 3 5 EXE DOWN 2 EXE 5 EXE 1 5 EXE 1 0 EXE DOWN 3 EXE DEL DOWN DOWN DOWN 2 5 EXE'
AQA_WEIGHT = 'TOOLS 1 3 0 EXE DOWN DOWN 0 DOT 4 EXE DOWN 0 DOT 9 1 EXE DOWN DOWN DOWN 0 DOT 6 5 EXE'               # AQA 7357/2 Jun23 Q15
NORMAL2 = '5 DOT 9 EXE 0 DOT 6 EXE DOWN 6 DOT 1 EXE 0 DOT 8 EXE NEXTTAB'                                          # AQA 7357/3 Jun23 Q16b
SCREENS.update({
    'ux5_tools_setup': 'TOOLS 1 5 TOOLS',
    'ux5_tools_result': MOM_AQA + ' NEXTTAB TOOLS',
    'ux5_desc_moments': 'TOOLS 1 5 TOOLS 1',
    'ux5_desc_moments_down': 'TOOLS 1 5 TOOLS 1 ' + DOWN(5),
    'ux5_desc_forces_end': 'TOOLS 1 3 TOOLS 1 ' + DOWN(40),
    'ux5_desc_closed': 'TOOLS 1 5 TOOLS 1 OK',
    'ux5_diagram_moments': 'TOOLS 1 5 TOOLS 3',
    'ux5_diagram_forces': 'TOOLS 1 3 TOOLS 3',
    'ux5_diagram_forces_down': 'TOOLS 1 4 TOOLS 3',
    'ux5_diagram_slope': 'TOOLS 4 3 TOOLS 3',
    'ux5_diagram_slope_down': 'TOOLS 4 4 TOOLS 3',
    'ux5_diagram_projectile': 'TOOLS 1 2 TOOLS 3',
    'ux5_diagram_circular': 'TOOLS 1 9 TOOLS 3',
    'ux5_diagram_collisions': 'TOOLS 1 6 TOOLS 3',
    'ux5_diagram_from_result': MOM_AQA + ' NEXTTAB TOOLS 3',
    'ux5_hint_filled': 'TOOLS 1 5 7 EXE UP',
    'ux5_hint_unknown': 'TOOLS 1 5 7 EXE',
    'ux5_hint_gone_after_del': 'TOOLS 1 5 7 EXE UP DEL',
    'ux5_exe_on_unknown_types': 'TOOLS 1 5 7 EXE OK 5',     # UX8: OK opens a field (EXE moves on)
    'ux5_moments_aqa': MOM_AQA,
    'ux5_moments_aqa_result': MOM_AQA + ' NEXTTAB',
    'ux5_moments_aqa_decimal': MOM_AQA + ' NEXTTAB FORMAT',
    'ux5_moments_aqa_working': MOM_AQA + ' NEXTTAB TOOLS 2',
    'ux5_why_moments': MOM_FROM_P + ' NEXTTAB',
    'ux5_why_resolving': 'TOOLS 1 5 6 EXE 1 0 0 EXE 0 EXE 0 EXE 0 EXE 0 EXE 0 EXE 0 EXE 8 0 EXE 6 0 EXE NEXTTAB',
    'ux5_why_not_enough': 'TOOLS 1 3 NEXTTAB',
    'ux5_why_nothing': 'TOOLS 1 1 2 0 EXE 0 EXE 2 0 EXE 1 0 EXE 2 EXE NEXTTAB',
    'ux5_energy_pull': OCR_ENERGY,
    'ux5_energy_pull_result': OCR_ENERGY + ' NEXTTAB',
    'ux5_energy_pull_working': OCR_ENERGY + ' NEXTTAB TOOLS 2',
    'ux5_slope_pull_result': OCR_SLOPE + ' NEXTTAB',
    'ux5_weight_form': AQA_WEIGHT,
    'ux5_weight_result': AQA_WEIGHT + ' NEXTTAB',
    'ux5_weight_working': AQA_WEIGHT + ' NEXTTAB TOOLS 2',
    'ux5_normal2_working_from_equation': 'TOOLS 2 2 ' + NORMAL2 + ' FORMAT',
    'ux5_normal2_working_from_distribution': ('dist', 'DOWN EXE TOOLS 3 ' + NORMAL2 + ' FORMAT'),
})
# the Input Descriptions of every form, as drawn (SIM_TEXTLOG): each form's list, then that form
FORM_KEYS = (['TOOLS 1 %d' % (n % 10) for n in range(1, 11)] + ['TOOLS 1 ALPHA XTT'] + ['TOOLS 2 1', 'TOOLS 2 2']
             + ['TOOLS 3 %d' % n for n in range(1, 5)] + ['TOOLS 4 %d' % n for n in range(1, 8)])


def screen(keys, vanilla=False):
    app = 'equation'
    if isinstance(keys, tuple):
        app, keys = keys
    env = dict(os.environ, SIM_APP=app)
    env.pop('SIM_VANILLA', None)
    if vanilla:
        env['SIM_VANILLA'] = '1'
    return subprocess.run([SIM] + keys.split(), env=env, capture_output=True, check=True).stdout


exe = '/tmp/formtest-%d' % os.getpid()
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-DXF_HOST', '-I', SRC, '-o', exe,
                       HERE + '/formtest.c', SRC + '/x_formula.c', SRC + '/distmath.c'] + [SRC + '/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')] + ['-lm'])
run = subprocess.run([exe] + (['-v'] if VERBOSE else []), capture_output=True, text=True, errors='replace')
os.remove(exe)
print(run.stdout + run.stderr, end='')
m = re.search(r'passed (\d+) of (\d+)', run.stdout)
passed, total = (int(m[1]), int(m[2])) if m else (0, 1)

subprocess.check_call([HERE + '/../sim/build.sh'])
listing = HERE + '/formtest_screens.txt'
want = dict(line.split() for line in open(listing)) if os.path.exists(listing) else {}
got = {}
for name, keys in SCREENS.items():
    ppm = screen(keys)
    got[name] = hashlib.sha1(ppm).hexdigest()
    if VERBOSE:
        from PIL import Image
        os.makedirs(HERE + '/out/form', exist_ok=True)
        Image.open(io.BytesIO(ppm)).save(HERE + '/out/form/%s.png' % name)
if UPDATE:
    open(listing, 'w').write(''.join('%s %s\n' % kv for kv in got.items()))
    want = got
checks = [(name, want.get(name) == got[name]) for name in SCREENS]
checks.append(('vanilla TOOLS', screen('TOOLS', True) == screen('', True)))

# UX5: Input Descriptions text golden (every row the panel draws, in order, while DOWN walks to its end)
def desc_text(keys):
    env = dict(os.environ, SIM_APP='equation', SIM_TEXTLOG='1')
    env.pop('SIM_VANILLA', None)
    err = subprocess.run([SIM] + (keys + ' TOOLS 1 ' + DOWN(70)).split(), env=env, capture_output=True).stderr.decode('latin-1')
    lines = err.splitlines()
    keys_at = [i for i, line in enumerate(lines) if line.startswith('KEY ')]
    start = max(b for a, b in zip(keys_at, keys_at[1:]) if lines[a] == 'KEY TOOLS' and lines[b] == 'KEY 1')
    frames, cur = [], []
    for line in lines[start + 1:]:
        if line.startswith('KEY '):
            frames.append(cur)
            cur = []
            continue
        m = re.match(r'TEXT (43|55) (\d+) (.*)', line)
        if m and 61 <= int(m[2]) <= 133:
            cur.append((int(m[2]), m[1], m[3]))
    frames.append(cur)
    rows, top = {}, 0
    for k, f in enumerate(frames):          # each DOWN moves the panel one row, until its end
        if k and f == frames[k - 1]:
            break
        if k:
            top += 1
        for y, x, t in f:
            rows[top + (y - 61) // 18] = ('  ' if x == '55' else '') + t
    return [rows.get(i, '') for i in range(max(rows) + 1)] if rows else []
desc_file = HERE + '/formtest_desc.txt'
desc_got = {keys: desc_text(keys) for keys in FORM_KEYS}
if UPDATE or not os.path.exists(desc_file):
    open(desc_file, 'w', encoding='latin-1').write(''.join('### %s\n%s' % (k, ''.join(r + '\n' for r in v)) for k, v in desc_got.items()))
desc_want, cur = {}, None
for line in open(desc_file, encoding='latin-1').read().splitlines():
    if line.startswith('### '):
        cur = line[4:]
        desc_want[cur] = []
    elif cur:
        desc_want[cur].append(line)
for keys in FORM_KEYS:
    ok = desc_want.get(keys) == desc_got[keys] and len(desc_got[keys]) > 0
    checks.append(('descriptions ' + keys, ok))
    if not ok and VERBOSE:
        print('\n'.join(desc_got[keys]))
for name, ok in checks:
    if not ok:
        print('FAIL screen', name)
passed += sum(ok for _, ok in checks)
total += len(checks)
print('passed %d of %d' % (passed, total))
sys.exit(passed != total)
