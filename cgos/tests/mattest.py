#!/usr/bin/env python3
"""Vectors and matrices (matrix.c, matrix_ui.c). Prints "passed X of Y".
    mattest.py [-v] [N] [seed]    N random value cases (default 1500)
1. Screens from Casio's real OS 02.20 captured with emu.sh (tests/matref/),
   replayed in the simulator: whole screens, or the rectangle that does not
   depend on what other users had left in the emulator's history.
2. The manual's screen pictures of the Vector and Matrix calculations (read
   from ~/dev/cg100/manual-220; they are exact 4.1 x screens).
3. The scrape's frames of the Vector and Matrix tabs, Catalog and VARIABLE.
4. Every example in the manual's Catalog > Vector and Matrix sections.
5. Random matrices and vectors through sim --eval, checked against exact
   arithmetic with Python's fractions (no numpy needed)."""
import glob, json, math, os, random, subprocess, sys
from fractions import Fraction as F
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from PIL import Image

args = [a for a in sys.argv[1:] if a != '-v']
VERBOSE = '-v' in sys.argv
N = int(args[0]) if args else 1500
SEED = int(args[1]) if len(args) > 1 else 5
SIM = 'sim/sim'
ENV = dict(os.environ, SIM_VANILLA='1')
ENV.pop('SIM_STORE', None)
passed = total = 0


def result(ok, what, why=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok:
        print('FAIL', what, why)


def screen(keys):
    out = subprocess.run([SIM] + keys.split(), capture_output=True, env=ENV).stdout
    open('out/mat.ppm', 'wb').write(out)
    return Image.open('out/mat.ppm').convert('RGB')


def px565(p):
    return (p[0] >> 3, p[1] >> 2, p[2] >> 3)


def differ(ref, got, rect, dy=0, near=0):
    """pixels of ref's rectangle that differ from got's, shifted down by dy;
    near > 0 compares each channel loosely (the references are quantised)"""
    a, b = ref.load(), got.load()
    x0, y0, x1, y1 = rect
    bad = 0
    for y in range(y0, y1):
        for x in range(x0, x1):
            p, q = px565(a[x, y]), px565(b[x, y + dy])
            if any(abs(i - j) > near for i, j in zip(p, q)):
                bad += 1
    return bad


# ---- key helpers --------------------------------------------------------------
def L(s):
    k = {'[': 'SHIFT 4', ']': 'SHIFT 5', ',': 'COMMA', '+': 'PLUS', '*': 'MUL', '/': 'DIV', '-': 'MINUS',
         '(': 'LPAR', ')': 'RPAR'}
    return ' '.join(k.get(c, c) for c in s)


def mn(r, c):
    return 'TOOLS OK %d EXE %d EXE OK' % (r, c)


MA = 'VARIABLE DOWN DOWN DOWN OK OK'
MB = 'VARIABLE DOWN DOWN DOWN OK DOWN OK'
VA = 'VARIABLE DOWN DOWN OK OK'


def vm(i):
    return 'VARIABLE DOWN DOWN DOWN OK ' + 'DOWN ' * i + 'OK'


def vv(i):
    return 'VARIABLE DOWN DOWN OK ' + 'DOWN ' * i + 'OK'


# ---- 1. the real OS (emu.sh) ----------------------------------------------------
OPEN = 'AC NEXTTAB NEXTTAB OK'
NEW = OPEN + ' 7 EXE 6 EXE OK'
DATA = NEW + ' 1 2 EXE 3 FRAC 4 EXE'
C0 = DATA + ' BACK'
C1 = C0 + ' OK DOWN DOWN DOWN DOWN DOWN DOWN UP'
C3 = C1 + ' LEFT UP UP UP UP UP MINUS 1 DIV 7 DOT 0 EXE LEFT'
FRACS = 'AC ' + mn(2, 2) + ' FRAC 1 DOWN 2 RIGHT RIGHT 0 DOT 5 RIGHT 3 RIGHT 4'
M1324 = L('[[1,3][2,4]]') + ' SHIFT XTT ' + MA + ' EXE'
INV = 'AC ' + M1324 + ' ' + MA + ' CATALOG 6 2 EXE'
FULL = (0, 0, 384, 216)
VED = 'AC NEXTTAB OK 1 EXE 2 EXE OK 2 EXE'
TPL = 'AC TOOLS OK 2 EXE 2 EXE OK 1 RIGHT 2 RIGHT 3 RIGHT 4'
B18 = 'AC NEXTTAB NEXTTAB DOWN TOOLS 1 1 EXE 8 EXE OK'
VSUM = VED + ' BACK NEXTTAB NEXTTAB AC ' + VA + ' EXE ' + VA + ' PLUS ' + VA + ' EXE'
POPUP = (40, 78, 345, 150)       # the error panel inside its see-through corners
# name: (keys, rectangle, rows the simulator's picture is lower)
# (a result block or bottom input line: the clone's history, an older
# difference, rests 2 rows lower than the OS's when it has scrolled)
REAL = {
    'vct_list': ('AC NEXTTAB', FULL, 0),
    'vct_list_tools': ('AC NEXTTAB TOOLS', FULL, 0),
    'dim_dialog': ('AC NEXTTAB OK', FULL, 0),
    'dim_m_done': (OPEN + ' 7 EXE', FULL, 0),
    'dim_confirm': (OPEN + ' 7 EXE 6 EXE', FULL, 0),
    'editor_7x6': (NEW, FULL, 0),
    'editor_typing': (NEW + ' 1 2', FULL, 0),
    'editor_fraction_typing': (NEW + ' 1 2 EXE 3 FRAC 4', FULL, 0),
    'editor_right_wrap': (DATA + ' RIGHT RIGHT RIGHT RIGHT', FULL, 0),
    'editor_down_wrap': (DATA + ' RIGHT RIGHT RIGHT RIGHT DOWN DOWN DOWN DOWN DOWN DOWN', FULL, 0),
    'mat_list_dim': (C0, FULL, 0),
    'editor_rows_scrolled': (C1, FULL, 0),
    'editor_both_scrolled': (C1 + ' LEFT', FULL, 0),
    'editor_negative_cell': (C3, FULL, 0),
    'editor_tools': (C3 + ' TOOLS', FULL, 0),
    'rowop_menu': (C3 + ' TOOLS OK', FULL, 0),
    'rowop_swap': (C3 + ' TOOLS OK OK', FULL, 0),
    'rowop_xrowplus': (DATA + ' BACK OK TOOLS 1 3', FULL, 0),
    'row_menu': (DATA + ' BACK OK TOOLS 2', FULL, 0),
    'column_menu': (DATA + ' BACK OK TOOLS 3', FULL, 0),
    'editor_after_menus': (DATA + ' BACK OK', FULL, 0),
    'mat_csv_menu': (C0 + ' TOOLS 2', FULL, 0),
    'delete_matrix': (C0 + ' TOOLS 3', FULL, 0),
    'delete_all': (C0 + ' TOOLS 4', FULL, 0),
    'ans_window': ('AC CATALOG 6 5 1 0 EXE', FULL, 0),
    'mat_result_lit': ('AC CATALOG 6 5 1 0 EXE BACK', (0, 0, 379, 216), 0),
    'calc_template_fraction': (FRACS, (0, 110, 160, 192), -87),
    'calc_column_3': ('AC ' + mn(3, 1) + ' 1 DOWN 2 DOWN 3 RIGHT PLUS', (0, 112, 75, 192), -89),
    'result_3x3': ('AC CATALOG 6 5 3 EXE', (240, 87, 378, 167), -41),
    'result_mixed_entries': (FRACS + ' EXE', (240, 87, 379, 166), 0),      # HIST1: was 2 (the history sat 2 rows low after EXE)
    'result_inverse_fractions': (INV, (200, 62, 379, 175), 0),
    'result_format_decimal': (INV + ' FORMAT', (200, 70, 379, 175), 0),
    'result_fill': ('AC ' + M1324 + ' AC OK CATALOG 6 9 3 RIGHT ' + MA + ' EXE', (0, 23, 379, 150), 0),
    'result_dim': ('AC ' + M1324 + ' AC OK CATALOG 6 0 ' + MA + ' EXE', (0, 23, 379, 130), 0),
    'err_invalid_type_add': ('AC ' + L('[[1,2]]+1') + ' EXE', POPUP, 0),
    'err_dim_add': ('AC ' + L('[[1,2]]+[[1][2]]') + ' EXE', POPUP, 0),
    'err_dim_mul': ('AC ' + L('[[1,2]]*[[3,4]]') + ' EXE', POPUP, 0),
    'err_singular': ('AC ' + L('[[1,2][2,4]]') + ' CATALOG 6 2 EXE', POPUP, 0),
    'err_no_data': ('AC ' + MB + ' EXE', POPUP, 0),
    'err_dim_det': ('AC CATALOG 6 3 ' + L('[[1,2]]') + ' EXE', POPUP, 0),
    'err_need_matrix': ('AC CATALOG 6 3 5 EXE', POPUP, 0),
    'err_store_number': ('AC 5 SHIFT XTT ' + MA + ' EXE', POPUP, 0),
    'err_need_matrix_or_vector': ('AC CATALOG 5 2 5 RIGHT 5 EXE', POPUP, 0),
    'err_invalid_type_div': ('AC ' + M1324 + ' AC OK ' + MA + ' DIV LPAR ' + MA + ' RPAR EXE', POPUP, 0),
    'vct_dim_row': ('AC NEXTTAB OK 2 EXE 2 EXE OK', FULL, 0),
    'ans_window_7x1': ('AC NEXTTAB NEXTTAB OK 7 EXE 1 EXE OK BACK NEXTTAB AC ' + MA + ' EXE', FULL, 0),
    'vct_editor': (VED + ' LEFT', FULL, 0),
    'vct_editor_tools': (VED + ' LEFT TOOLS', FULL, 0),
    'editor_1x8': (B18, FULL, 0),
    'ans_window_1x8': (B18 + ' BACK NEXTTAB AC ' + MB + ' EXE', FULL, 0),
    'vct_list_ans': ('AC NEXTTAB UP', FULL, 0),
    'vct_list_z': ('AC NEXTTAB UP UP', FULL, 0),
    'vct_list_wrapped': ('AC NEXTTAB UP UP DOWN DOWN', FULL, 0),
    'mat_list_ans': ('AC NEXTTAB NEXTTAB UP', FULL, 0),
    'delete_vector': (VED + ' BACK TOOLS 2', FULL, 0),
    'delete_all_vectors': (VED + ' BACK TOOLS 3', FULL, 0),
    'result_vector': (VSUM, (0, 144, 379, 168), -47),
    'result_vector_lit': (VSUM + ' UP', (0, 144, 379, 168), -47),
    # DEL in the m x n template (the rows below the history's last answer)
    'template_del_to_row2': (TPL + ' RIGHT PLUS DEL DEL DEL', (0, 139, 200, 192), -116),
    'template_del_cell2': (TPL + ' RIGHT PLUS DEL DEL DEL DEL', (0, 139, 200, 192), -116),
}
os.makedirs('out', exist_ok=True)
for name, (keys, rect, dy) in REAL.items():
    ref = Image.open('matref/%s.png' % name).convert('RGB')
    got = screen(keys)
    bad = differ(ref, got, rect, dy, near=1)
    result(bad == 0, 'real ' + name, '%d pixels' % bad)
    if bad and VERBOSE:
        os.makedirs('conform', exist_ok=True)
        sheet = Image.new('RGB', (776, 216), (255, 0, 0))
        sheet.paste(ref, (0, 0))
        sheet.paste(got, (392, 0))
        sheet.save('conform/mat_%s.png' % name)

# ---- 2. the manual's pictures ---------------------------------------------------
MANUAL = os.path.expanduser('~/dev/cg100/manual-220/fx-CG100_1AUGRAPHv220_en/fig/')


def figure(ident, oy):
    """the screen rows in the manual's picture: 4.1 x, origin (15, oy)"""
    im = Image.open(glob.glob(MANUAL + 'CY875*' + ident + '.png')[0]).convert('L')
    p = im.load()
    h = int((im.size[1] - 30) / 4.1 + 0.5)
    out = []
    for y in range(h):
        row = []
        for x in range(384):
            X, Y = int(15 + (x + 0.5) * 4.1), int(oy + (y + 0.5) * 4.1)
            row.append(Y < im.size[1] and p[X, Y] < 128)
        out.append(row)
    return out


def store(r, c, entries, name):
    """a template of the entries stored in the variable named by the keys"""
    return mn(r, c) + ' ' + ' RIGHT '.join(map(str, entries)) + ' RIGHT SHIFT XTT ' + name + ' EXE AC OK'      # AC on an empty line asks "Delete All?" (UX2, as the OS does): OK


A22 = store(2, 2, [1, 3, 2, 4], MA)
B22 = store(2, 2, [2, 6, 4, 8], MB)
V12 = store(1, 2, [1, 2], VA)
# picture: (keys, vertical origin in the picture, screen row of its first row, rows allowed to differ)
FIGS = {
    'yhzbdzni': ('AC ' + mn(2, 2), 15, 23, 0),
    'cnzvjcxw': ('AC ' + mn(2, 2) + ' 2 RIGHT 6 RIGHT 4 RIGHT 8', 15, 23, 0),
    'hyvhadjz': ('AC ' + L('[[2,6][4,8]]'), 15, 23, 0),
    'riixnzve': ('AC ' + MA, 15, 23, 0),
    'tdplfrof': ('AC ' + VA, 15, 23, 0),
    # these two pictures are cut between two screen rows: 3 pixels at the edge
    'yptgvpme': ('AC ' + mn(2, 1), 18, 22, 3),
    'gwyupfar': ('AC ' + mn(2, 1) + ' 2 DOWN 4', 18, 22, 3),
    'ymapavpx': ('AC ' + L('[[1,2,3]]'), 15, 23, 0),
    'qbmoijyu': ('AC ' + mn(2, 2) + ' 1 RIGHT 3 RIGHT 2 RIGHT 4 RIGHT PLUS ' + mn(2, 2)
                 + ' 2 RIGHT 6 RIGHT 4 RIGHT 8 EXE', 15, 23, 0),
    'vzdydwtu': ('AC ' + L('[[1,3][2,4]]+[[2,6][4,8]]') + ' EXE', 15, 23, 0),
    'iiushrzp': ('AC ' + mn(1, 2) + ' 1 RIGHT 2 RIGHT PLUS ' + mn(1, 2) + ' 3 RIGHT 4 EXE', 15, 22, 0),
    'xqouhlqj': ('AC ' + L('[[1,2]]+[[3,4]]') + ' EXE', 15, 22, 0),
    'cxqiwafj': ('AC %s %s %s PLUS %s EXE' % (A22, B22, MA, MB), 15, 23, 0),
    'ukiftmiw': ('AC %s %s SHIFT XTT %s EXE' % (A22, MA, vm(3)), 15, 23, 0),
    'mlpciexq': ('AC %s %s %s PLUS %s EXE' % (V12, store(1, 2, [3, 4], vv(1)), VA, vv(1)), 15, 23, 0),
    'qsnuqamq': ('AC %s %s SHIFT XTT %s EXE' % (store(1, 2, [4, 8], VA), VA, vv(3)), 15, 23, 0),
    'oawwpivu': ('AC %s %s %s EXE' % (A22, MA, L('[2,2]')), 15, 23, 0),
    'gyihnnah': ('AC %s 4 0 SHIFT XTT %s %s EXE' % (A22, MA, L('[2,2]')), 15, 23, 0),
    'pjzaeeuc': ('AC %s %s %s EXE' % (V12, VA, L('[1,2]')), 15, 23, 0),
    'rerbaxfe': ('AC %s 2 0 SHIFT XTT %s %s EXE' % (V12, VA, L('[1,2]')), 15, 23, 0),
    'pxifnjmd': ('AC NEXTTAB NEXTTAB OK 2 EXE 2 EXE OK 1 EXE 3 EXE 2 EXE 4 EXE', 15, 23, 0),
    'zlyuxqub': ('AC NEXTTAB NEXTTAB OK 2 EXE 2 EXE OK', 15, 23, 0),
    'peawabwr': ('AC NEXTTAB OK 1 EXE 2 EXE OK', 15, 23, 0),
    'sjzshzma': ('AC NEXTTAB OK 1 EXE 2 EXE OK 4 EXE 8 EXE', 15, 23, 0),
}
if os.path.isdir(MANUAL):
    for ident, (keys, oy, off, allow) in FIGS.items():
        ref = figure(ident, oy)
        got = screen(keys).convert('L').load()
        # the crop's last row is cut by the picture's border; the editor
        # pictures stop above the entry line and tab bar
        bad = sum(ref[y][x] != (got[x, off + y] < 128) for y in range(1, len(ref) - 1) for x in range(384))
        result(bad <= allow, 'manual picture ' + ident, '%d pixels' % bad)

# ---- 3. the scrape ----------------------------------------------------------------
PRE = ('Calculate/tab1', 'Calculate/tab2', 'Calculate/tab0/catalog/4', 'Calculate/tab0/catalog/5',
       'Calculate/tab0/variable/2', 'Calculate/tab0/variable/3')
for e in json.load(open('ref/scrape/index.json')):
    if not e['path'].startswith(PRE):
        continue
    ref = Image.open('ref/scrape/frames/%s.png' % e['frame']).convert('RGB')
    bad = differ(ref, screen(' '.join(e['keys'])), FULL)
    result(bad == 0, 'scrape ' + e['path'][:70], '%d pixels' % bad)


# ---- sim --eval ---------------------------------------------------------------------
def evaluate(lines):
    r = subprocess.run([SIM, '--eval'], input='\n'.join(lines) + '\n', capture_output=True,
                       encoding='latin1', env=ENV)
    out = r.stdout.split('\n')
    n = sum(1 for l in lines if not l.startswith('@'))
    if r.returncode or len(out) < n:
        raise SystemExit('sim --eval stopped after %d of %d lines (exit %d) %s'
                         % (len(out), n, r.returncode, r.stderr[-500:]))
    return out[:n]


NEG, OVER = '\x87', '\xb9'


def frac_text(v):
    """v as the evaluator's linear form of an exact result, or None where the
    OS writes a decimal (whole, numerator, denominator over 10 places)"""
    s = NEG if v < 0 else ''
    a = abs(v)
    if a.denominator == 1:
        return s + str(a.numerator) if len(str(a.numerator)) <= 10 else None
    whole, rem = divmod(a.numerator, a.denominator)
    n = len(str(rem)) + len(str(a.denominator)) + 1 + (len(str(whole)) + 1 if whole else 0)
    if n > 10:
        return None
    return s + '(%d)%s(%d)' % (a.numerator, OVER, a.denominator)


def ERR(code):
    return 'ERR %d' % code


MATH, DIM, TYPE, NODATA = 2, 4, 7, 8

# ---- 4. the manual's Catalog examples --------------------------------------------------
R2 = chr(0x86)
half = '(1)' + OVER + '(2)'
root2 = '(' + R2 + '(2))' + OVER + '(2)'
EXAMPLES = [
    ('DotP([[1,2]],[[3,4]])', '11'),
    ('CrossP([[1,2]],[[3,4]])', '[[0,0,%s2]]' % NEG),
    ('Angle([[1,1]],[[~1,1]])', half + '\xe6O'),
    ('UnitV([[5,5]])', '[[%s,%s]]' % (root2, root2)),
    ('Norm([[1,3]])', R2 + '(10)'),
    ('Norm([[1,3][2,4]])', R2 + '(30)'),
    ('[[0,~1][1,0]]^(~1)', '[[0,1][%s1,0]]' % NEG),
    ('Det([[1,3][2,4]])', NEG + '2'),
    ('Trn([[1,2,3][4,5,6]])', '[[1,4][2,5][3,6]]'),
    ('Identity(2)', '[[1,0][0,1]]'),
    ('Ref([[1,2,3][4,5,6]])', '[[1,(5)%s(4),(3)%s(2)][0,1,2]]' % (OVER, OVER)),
    ('Rref([[1,3,5][2,4,6]])', '[[1,0,%s1][0,1,2]]' % NEG),
    ('Augment([[1,3][2,4]],[[2,6][4,8]])', '[[1,3,2,6][2,4,4,8]]'),
    ('Augment([[1][2]],[[2,6][4,8]])', '[[1,2,6][2,4,8]]'),
    # the Calculate chapter's examples
    ('[[1,2]]+[[3,4]]', '[[4,6]]'),
    ('[[1,3][2,4]]+[[2,6][4,8]]', '[[3,9][6,12]]'),
    ('[[1,2,3]]>VctA', '[[1,2,3]]'),
    ('20>VctA[1,2]', '20'),
    ('VctA[1,2]', '20'),
    ('VctA>VctD', '[[1,20,3]]'),
    ('VctD>MatA', '[[1,20,3]]'),
    ('MatA>VctB', '[[1,20,3]]'),
    ('[[1,2][3,4]]>MatA', '[[1,2][3,4]]'),
    ('40>MatA[2,2]', '40'),
    ('MatA[2,2]', '40'),
    ('MatA>VctB', ERR(DIM)),
    ('{2,3}>Dim(MatB)', '{2,3}'),
    ('Dim(MatB)', '{2,3}'),
    ('MatB', '[[0,0,0][0,0,0]]'),
    ('{2,3}>Dim(VctB)', ERR(DIM)),
    ('Fill(7,MatB)', '[[7,7,7][7,7,7]]'),
    ('MatB', '[[7,7,7][7,7,7]]'),
    # Ans windows' variables: a result fills Mat Ans (a vector-shaped one Vct Ans too);
    # storing one variable in another leaves them alone
    ('[[5,6]]*2', '[[10,12]]'),
    ('MatAns', '[[10,12]]'),
    ('VctAns', '[[10,12]]'),
    ('[[1,2][3,4]]*1', '[[1,2][3,4]]'),
    ('MatAns', '[[1,2][3,4]]'),
    ('VctAns', '[[10,12]]'),
    ('MatB>MatC', '[[7,7,7][7,7,7]]'),
    ('MatAns', '[[10,12]]'),            # (showing Vct Ans above was a vector result)
    # a matrix answer leaves Ans
    ('6*7', '42'), ('[[1]]*2', '[[2]]'), ('Ans', '42'),
    ('MatZ', ERR(NODATA)), ('VctZ+1', ERR(NODATA)),
    ('[[1,2]]+1', ERR(TYPE)), ('[[1,2]]/[[1,2]]', ERR(TYPE)), ('1/[[1,2]]', ERR(TYPE)),
    ('sin([[1,2]])', ERR(TYPE)), ('sqrt([[1,2]])', ERR(TYPE)),
    ('[[1,2]]*[[3,4]]', ERR(DIM)), ('[[1,2]]+[[1][2]]', ERR(DIM)), ('[[1,2][3]]', ERR(DIM)),
    ('Det([[1,2]])', ERR(DIM)), ('[[1,2]]^(2)', ERR(DIM)), ('[[1,2][2,4]]^(~1)', ERR(MATH)),
    ('Det(5)', ERR(9)), ('5>MatA', ERR(1)), ('[[1,2][3,4]]`>A', ERR(1)),
    ('UnitV([[0,0]])', ERR(MATH)), ('DotP([[1,2]],[[1,2,3]])', ERR(DIM)),
    ('CrossP([[1,2,3,4]],[[1,2,3,4]])', ERR(DIM)),
    ('Augment([[1,2]],[[1][2]])', ERR(DIM)),
    ('abs([[~1,3][2,~4]])', '[[1,3][2,4]]'),
    # exact entries: roots stay
    ('Det([[sqrt(2),1][1,sqrt(2)]])', '1'),
    ('[[((1)/(3)),0.5]]', '[[(1)%s(3),0.5]]' % OVER),
    ('[[((1)/(3))]]>MatE', '[[(1)%s(3)]]' % OVER),
    ('MatE*3', '[[1]]'),
]
got = evaluate([a for a, _ in EXAMPLES])
for (line, want), text in zip(EXAMPLES, got):
    t = text.split(' | ')[0]
    t = t[3:] if t.startswith('OK ') else t
    result(t == want, 'example ' + line, '-> %r, expected %r' % (t, want))
for mode, unit in (('@deg', 90), ('@gra', 100)):
    text = evaluate([mode, 'Angle([[1,1]],[[~1,1]])'])[0]
    result(text.startswith('OK %d |' % unit), 'Angle ' + mode, text)


# ---- 5. random values against fractions ---------------------------------------------
def lit(m):
    def one(v):
        s = '~%s' % -v if v < 0 else str(v)
        if v.denominator != 1:
            s = '((%s%d)/(%d))' % ('~' if v < 0 else '', abs(v.numerator), v.denominator)
        return s
    return '[' + ''.join('[' + ','.join(one(v) for v in row) + ']' for row in m) + ']'


def rand_matrix(r, rows, cols, kind):
    def one():
        if kind == 'frac' and r.random() < 0.3:
            return F(r.randint(-9, 9), r.randint(2, 6))
        if kind == 'sparse' and r.random() < 0.5:
            return F(0)
        return F(r.randint(-6, 6))
    return [[one() for _ in range(cols)] for _ in range(rows)]


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(len(b))) for j in range(len(b[0]))] for i in range(len(a))]


def echelon(m, reduced, cols=None):
    """the manual's choice: the largest entry of the column is the pivot, made 1"""
    m = [row[:] for row in m]
    row, det = 0, F(1)
    for col in range(cols or len(m[0])):
        if row >= len(m):
            break
        best = row
        for i in range(row + 1, len(m)):
            if abs(m[i][col]) > abs(m[best][col]):
                best = i
        p = m[best][col]
        if p == 0:
            continue
        det *= p
        if best != row:
            m[row], m[best] = m[best], m[row]
            det = -det
        m[row] = [v / p for v in m[row]]
        for i in range(0 if reduced else row + 1, len(m)):
            if i != row and m[i][col]:
                f = m[i][col]
                m[i] = [a - f * b for a, b in zip(m[i], m[row])]
        row += 1
    return m, row, det


def det(m):
    _, rank, d = echelon(m, False)
    return d if rank == len(m) else F(0)


def inverse(m):
    n = len(m)
    w, rank, _ = echelon([m[i] + [F(int(i == j)) for j in range(n)] for i in range(n)], True, n)
    return [row[n:] for row in w] if rank == n else None


def case(r):
    """(ascii of a matrix expression, expected rows or an error code)"""
    kind = r.choice(['int', 'int', 'frac', 'sparse'])
    op = r.choice(['add', 'sub', 'mul', 'mul', 'scalar', 'div', 'trn', 'det', 'det', 'inv', 'inv', 'pow',
                   'ref', 'rref', 'aug', 'dot', 'cross', 'ident', 'bad'])
    a, b = r.randint(1, 4), r.randint(1, 4)
    if op in ('add', 'sub'):
        x, y = rand_matrix(r, a, b, kind), rand_matrix(r, a, b, kind)
        s = 1 if op == 'add' else -1
        return lit(x) + ('+' if s > 0 else '-') + lit(y), [[p + s * q for p, q in zip(u, v)] for u, v in zip(x, y)]
    if op == 'mul':
        c = r.randint(1, 4)
        x, y = rand_matrix(r, a, b, kind), rand_matrix(r, b, c, kind)
        return lit(x) + '*' + lit(y), mul(x, y)
    if op in ('scalar', 'div'):
        x, k = rand_matrix(r, a, b, kind), F(r.choice([-5, -2, -1, 2, 3, 7]))
        ks = '~%d' % -k if k < 0 else str(k)
        if op == 'div':
            return lit(x) + '/(' + ks + ')', [[v / k for v in row] for row in x]
        return r.choice([ks + '*' + lit(x), lit(x) + '*(' + ks + ')']), [[v * k for v in row] for row in x]
    if op == 'trn':
        x = rand_matrix(r, a, b, kind)
        return 'Trn(%s)' % lit(x), [list(c) for c in zip(*x)]
    n = r.randint(1, 5)
    if op == 'det':
        x = rand_matrix(r, n, n, kind)
        return 'Det(%s)' % lit(x), det(x)
    if op == 'inv':
        x = rand_matrix(r, n, n, kind)
        if r.random() < 0.15 and n > 1:
            x[-1] = [2 * v for v in x[0]]
        v = inverse(x)
        return lit(x) + '^(~1)', v if v else MATH
    if op == 'pow':
        n = r.randint(1, 3)
        x, k = rand_matrix(r, n, n, kind), r.randint(0, 5)
        v = [[F(int(i == j)) for j in range(n)] for i in range(n)]
        for _ in range(k):
            v = mul(v, x)
        return lit(x) + '^(%d)' % k, v
    if op in ('ref', 'rref'):
        x = rand_matrix(r, a, r.randint(1, 5), kind)
        return ('Ref(%s)' if op == 'ref' else 'Rref(%s)') % lit(x), echelon(x, op == 'rref')[0]
    if op == 'aug':
        x, y = rand_matrix(r, a, b, kind), rand_matrix(r, a, r.randint(1, 3), kind)
        return 'Augment(%s,%s)' % (lit(x), lit(y)), [u + v for u, v in zip(x, y)]
    if op in ('dot', 'cross'):
        n = r.choice([2, 3])
        x, y = rand_matrix(r, 1, n, kind), rand_matrix(r, 1, n, kind)
        if r.random() < 0.5:
            x, y = [list(c) for c in zip(*x)], [list(c) for c in zip(*y)]
        u, v = [e for row in x for e in row], [e for row in y for e in row]
        if op == 'dot':
            return 'DotP(%s,%s)' % (lit(x), lit(y)), sum(p * q for p, q in zip(u, v))
        u, v = u + [F(0)] * (3 - n), v + [F(0)] * (3 - n)
        w = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        return 'CrossP(%s,%s)' % (lit(x), lit(y)), [w] if len(x) == 1 else [[e] for e in w]
    if op == 'ident':
        n = r.randint(1, 6)
        return 'Identity(%d)' % n, [[F(int(i == j)) for j in range(n)] for i in range(n)]
    # dimensions that do not fit
    c, d = r.randint(1, 4), r.randint(1, 4)
    x, y = rand_matrix(r, a, b, kind), rand_matrix(r, c, d, kind)
    if r.random() < 0.5:
        return lit(x) + '+' + lit(y), DIM if (a, b) != (c, d) else [[p + q for p, q in zip(u, v)]
                                                                    for u, v in zip(x, y)]
    return lit(x) + '*' + lit(y), DIM if b != c else mul(x, y)


r = random.Random(SEED)
cases = [case(r) for _ in range(N)]
lines, spans = [], []
for line, want in cases:
    start = len(lines)
    if isinstance(want, int) and not isinstance(want, F):
        lines.append(line)
    elif isinstance(want, F):
        lines.append(line)
    else:
        # stored, then each entry read back through a fraction (so that it is
        # written exactly where the OS would)
        lines.append(line + '>MatE')
        lines.append('Dim(MatE)')
        lines += ['MatE[%d,%d]*((1)/(1))' % (i + 1, j + 1) for i in range(len(want)) for j in range(len(want[0]))]
    spans.append((start, len(lines)))
got = evaluate(lines)


def same(text, v):
    if not text.startswith('OK '):
        return False
    t, d = text[3:].split(' | ')[:2]
    if abs(float(d) - float(v)) > 1e-9 * max(1, abs(float(v))):
        return False
    want = frac_text(F(v))
    return want is None or t == want


for (line, want), (a, b) in zip(cases, spans):
    out = got[a:b]
    if isinstance(want, int) and not isinstance(want, F):
        result(out[0] == ERR(want), line, '-> %s, expected ERR %d' % (out[0][:60], want))
    elif isinstance(want, F):
        result(same(out[0], want), line, '-> %s, expected %s' % (out[0][:60], want))
    else:
        dims = out[1].split(' | ')[0]
        ok = out[0].startswith('OK ') and dims == 'OK {%d,%d}' % (len(want), len(want[0]))
        wrong = [(t[:50], v) for t, v in zip(out[2:], [v for row in want for v in row]) if not same(t, v)]
        result(ok and not wrong, line, '-> %s %s %s' % (out[0][:40], dims, wrong[:3]))

# norms, unit vectors and angles are roots: values only
r = random.Random(SEED + 1)
lines, wants = [], []
for _ in range(N // 5):
    n = r.choice([2, 3])
    u = [r.randint(-6, 6) for _ in range(n)]
    v = [r.randint(-6, 6) for _ in range(n)]
    if not any(u) or not any(v):
        continue
    U, V = lit([[F(e) for e in u]]), lit([[F(e) for e in v]])
    nu, nv = math.sqrt(sum(e * e for e in u)), math.sqrt(sum(e * e for e in v))
    lines.append('Norm(%s)' % U)
    wants.append(nu)
    c = max(-1.0, min(1.0, sum(p * q for p, q in zip(u, v)) / (nu * nv)))
    cr = [u[i % n] * v[j % n] - u[j % n] * v[i % n] for i in range(n) for j in range(i + 1, n)]
    lines.append('Angle(%s,%s)' % (U, V))
    wants.append(math.atan2(math.sqrt(sum(e * e for e in cr)), sum(p * q for p, q in zip(u, v))))
    lines.append('UnitV(%s)>MatE' % U)
    wants.append(None)
    for i in range(n):
        lines.append('MatE[1,%d]' % (i + 1))
        wants.append(u[i] / nu)
for line, want, text in zip(lines, wants, evaluate(lines)):
    if want is None:
        result(text.startswith('OK '), line, text[:60])
        continue
    ok = text.startswith('OK ') and abs(float(text.split(' | ')[1]) - want) < 1e-9
    result(ok, line, '-> %s, expected %r' % (text[:60], want))

print('passed %d of %d' % (passed, total))
