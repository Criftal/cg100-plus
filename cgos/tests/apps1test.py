#!/usr/bin/env python3
"""APPS1: the apps CG100+ had not finished (APPS-AUDIT.md, REPORT-apps1.md).

  sys    System as OS 02.20 has it: ten rows (Capture Format was missing), the list
         keeping its place, and the pages that opened nothing before: Reset,
         Version, Language, Country, CSV Format, Capture Format, User Name.
         Frames: the real OS (Casio's emulator, 9 Dec 2026; tests/apps1_ref/sys_*),
         compared whole (0 pixels apart, the usual 48 tolerance for 565 rounding).
         Behaviour: what each pick does, what is saved (SIM_STORE), and the plain
         messages where CG100+ cannot do what the OS does (another language or
         country, a storage reset, OS Update).
  stat   Results > Tools > Save Function for every regression and LinearReg t Test, as
         the OS writes them (emulator, 9 Dec 2026: read back in Graph&Table).
         Graphs: Tools > Zoom > Box, In / Out (centre picked), In/Out Factors (frames, gt-shared factors).
  gt     Lists of different lengths in a row: Dimension ERROR as the OS (was: nothing).
         A function not selected (its box), rows too long for the screen (cut, the blue
         arrow), Tools > Select keeping its popup: frames from the real OS (gt_*).
    python3 tests/apps1test.py [-v]"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
REF = os.path.join(HERE, 'apps1_ref')
VERB = '-v' in sys.argv
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB:
        print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)[:400]))


def sim(keys, app='sys', vanilla=True, store=None, extra=None):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_LOWER='0', SIM_TEXTLOG='1', SIM_MATHLOG='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_THEME', 'SIM_FULL'):
        env.pop(k, None)
    if vanilla:
        env['SIM_VANILLA'] = '1'
    if store:
        env['SIM_STORE'] = store
    env.update(extra or {})
    p = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return p.stdout, p.stderr.decode('latin-1')


def ppm(b):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', b)
    return (int(m.group(1)), int(m.group(2)), b[m.end():]) if m else (0, 0, b'')


def far(out, png):
    from PIL import Image
    w, h, d = ppm(out)
    im = Image.open(os.path.join(REF, png + '.png')).convert('RGB')
    if im.size != (w, h):
        return 10 ** 6
    ref = im.tobytes()
    return sum(1 for i in range(0, len(d), 3)
               if abs(d[i] - ref[i]) + abs(d[i + 1] - ref[i + 1]) + abs(d[i + 2] - ref[i + 2]) > 48)


def last_text(err):
    """the text drawn after the last key"""
    lines = err.split('\n')
    k = max([i for i, l in enumerate(lines) if l.startswith('KEY ')] or [-1])
    return [l.split(' ', 3)[3] for l in lines[k + 1:] if l.startswith('TEXT ') and len(l.split(' ', 3)) > 3]


def shows(keys, *want, **kw):
    _, err = sim(keys, **kw)
    t = last_text(err)
    return all(any(w in s for s in t) for w in want), t


# --- sys: the frames ---------------------------------------------------------------------------------
FRAMES = [
    ('System Manager as it opens (Reset lit, 10 rows: the scrollbar 48-163)', '', 'sys_manager_top'),
    ('UP from Reset wraps to User Name (the list scrolled to the end)', 'UP', 'sys_manager_last'),
    ('Capture Format lit (its icon, cut from the OS)', 'UP UP', 'sys_manager_capture'),
    ('CSV Format lit', 'UP UP UP', 'sys_manager_csv'),
    ('Version lit', 'DOWN', 'sys_manager_version'),
    ('Language lit', 'DOWN DOWN', 'sys_manager_language'),
    ('Version page (OS 02.20.0202, the copyright line)', 'DOWN OK', 'sys_version'),
    ('Version > TOOLS: OS Update', 'DOWN OK TOOLS', 'sys_version_tools'),
    ('Language page (English, the speech bubbles)', 'DOWN DOWN OK', 'sys_language'),
    ('Language popup: six languages, English checked', 'DOWN DOWN OK OK', 'sys_language_menu'),
    ('Language popup, the bar on Espanol', 'DOWN DOWN OK OK DOWN', 'sys_language_menu2'),
    ('Language popup scrolled to Nederlands', 'DOWN DOWN OK OK DOWN DOWN DOWN DOWN DOWN', 'sys_language_menu6'),
    ('Country page (United Kingdom, the globe)', 'DOWN DOWN DOWN OK', 'sys_country_uk'),
    ('CSV Format page (Comma, Period, Off)', 'UP UP UP OK', 'sys_csv'),
    ('CSV Format > Separator popup', 'UP UP UP OK OK', 'sys_csv_sep'),
    ('CSV Format, Decimal Separator lit', 'UP UP UP OK DOWN', 'sys_csv_dec_row'),
    ('CSV Format > Decimal Separator popup', 'UP UP UP OK DOWN OK', 'sys_csv_dec'),
    ('CSV Format, Import Sub Name lit', 'UP UP UP OK DOWN DOWN', 'sys_csv_sub_row'),
    ('CSV Format > Import Sub Name popup (On, Off checked)', 'UP UP UP OK DOWN DOWN OK', 'sys_csv_sub'),
    ('Capture Format page (Memory)', 'UP UP OK', 'sys_capture'),
    ('Capture Format popup', 'UP UP OK OK', 'sys_capture_menu'),
    ('User Name page (alpha lock on, the pencil, ID)', 'UP OK', 'sys_user'),
    ('User Name > TOOLS: Delete All', 'UP OK TOOLS', 'sys_user_tools'),
    ('User Name, Organization lit', 'UP OK DOWN', 'sys_user_org'),
]
for what, keys, ref in FRAMES:
    out, _ = sim(keys or 'VARIABLE')
    n = far(out, ref)
    case('sys frame: %s (%d pixels apart)' % (what, n), n == 0)

# --- sys: from HOME, and the list keeping its place ----------------------------------------------------
out, _ = sim('TAN UP UP UP OK', 'os')
case('sys: from HOME, TAN (System) UP UP UP OK is CSV Format', far(out, 'sys_csv') == 0)
out, _ = sim('TAN DOWN DOWN HOME TAN', 'os')
case('sys: left on Language and opened again: still on Language (as the OS)', far(out, 'sys_manager_language') == 0)
out, _ = sim('TAN UP HOME 1 HOME TAN', 'os')
case('sys: User Name lit, Calculate and back: still User Name, the list scrolled', far(out, 'sys_manager_last') == 0)
out, _ = sim('DOWN OK BACK')
case('sys: BACK on a page: the manager, the row still lit', far(out, 'sys_manager_version') == 0)
ok, t = shows('UP UP UP UP UP UP UP UP UP UP', 'Reset')
out, _ = sim('UP UP UP UP UP UP UP UP UP UP')
case('sys: ten UPs come back to Reset (ten rows)', far(out, 'sys_manager_top') == 0)
ok, t = shows('UP UP UP', 'Capture Format', 'User Name', 'CSV Format')
case('sys: rows 8-10 are CSV Format, Capture Format, User Name', ok, t)

# --- sys: CSV Format -----------------------------------------------------------------------------------
P = 'UP UP UP OK'
ok, t = shows(P + ' OK 2', 'Semi-Colon')
case('sys csv: Separator > Semi-Colon', ok, t)
ok, t = shows(P + ' OK 2 DOWN OK 2', 'Semi-Colon', 'Comma')
_, err = sim(P + ' OK 2 DOWN OK 2')
t = last_text(err)
case('sys csv: with Semi-Colon, Decimal Separator > Comma is taken', 'Period' not in t and 'Comma' in t, t)
_, err = sim(P + ' DOWN OK 2')
t = last_text(err)
case('sys csv: with Comma between values, Decimal Comma is refused (manual): Period stays', 'Period' in t, t)
_, err = sim(P + ' OK 2 DOWN OK 2 UP OK 1')
t = last_text(err)
case('sys csv: Separator back to Comma puts the decimal back to Period', 'Period' in t and 'Semi-Colon' not in t, t)
ok, t = shows(P + ' DOWN DOWN OK 1', 'On')
case('sys csv: Import Sub Name > On', ok and 'Off' not in t, t)
_, err = sim(P + ' OK BACK')
t = last_text(err)
case('sys csv: BACK in the popup changes nothing', 'Comma' in t and 'Semi-Colon' not in t, t)
store = tempfile.mkdtemp(prefix='apps1')
sim(P + ' OK 2 DOWN DOWN OK 1 BACK', store=store)
ok, t = shows(P, 'Semi-Colon', 'On', store=store)
case('sys csv: Semi-Colon and On are kept (CG100P.CFG) for the next start', ok, t)
shutil.rmtree(store)

# --- sys: Capture Format --------------------------------------------------------------------------------
ok, t = shows('UP UP OK OK 2', 'Bitmap')
case('sys capture: Bitmap picked', ok and 'Memory' not in t, t)
store = tempfile.mkdtemp(prefix='apps1')
sim('UP UP OK OK 2 BACK', store=store)
ok, t = shows('UP UP OK', 'Bitmap', store=store)
case('sys capture: Bitmap kept for the next start', ok, t)
shutil.rmtree(store)

# --- sys: User Name ------------------------------------------------------------------------------------
ok, t = shows('UP OK SIN COS', 'HI')
case('sys user: alpha lock on as the page opens: sin cos type HI', ok, t)
ok, t = shows('UP OK DOWN XTT FRAC SQRT', 'ABC')
case('sys user: DOWN, then the Organization line takes ABC', ok, t)
ok, t = shows('UP OK SIN ALPHA 1 2', 'H12')
case('sys user: ALPHA turns the lock off: 1 2 type digits', ok, t)
_, err = sim('UP OK SIN COS DEL')
t = last_text(err)
case('sys user: DEL takes the last letter off', 'H' in t and 'HI' not in t, t)
_, err = sim('UP OK SIN COS AC')
t = last_text(err)
case('sys user: AC empties the line', not any(s in ('HI', 'H') for s in t), t)
_, err = sim('UP OK SIN DOWN COS TOOLS 1')
t = last_text(err)
case('sys user: TOOLS > Delete All empties both lines', not any(s in ('H', 'I') for s in t), t)
_, err = sim('UP OK ' + 'SIN ' * 25)
t = last_text(err)
case('sys user: 19 characters at most', 'H' * 19 in t and 'H' * 20 not in ''.join(t), t)
store = tempfile.mkdtemp(prefix='apps1')
sim('UP OK SIN COS DOWN XTT BACK', store=store)
ok, t = shows('UP OK', 'HI', 'A', store=store)
case('sys user: the name and organisation are kept (CG100P.USR)', ok, t)
shutil.rmtree(store)

# --- sys: Language, Country, Version: what CG100+ cannot do is said plainly -----------------------------
ok, t = shows('DOWN DOWN OK OK 2', 'CG100+ is in English only')
case('sys language: Espanol picked: CG100+ says it is in English only', ok, t)
_, err = sim('DOWN DOWN OK OK 1')
case('sys language: English picked: no message', 'CG100+ is in English only' not in err, err[-300:])
out, _ = sim('DOWN DOWN OK OK 2 OK')
case('sys language: after the message, the page as before (English)', far(out, 'sys_language') == 0)
ok, t = shows('DOWN DOWN DOWN OK OK 2', 'CG100+ is set up for the UK only')
case('sys country: Portugal picked: the plain message', ok, t)
_, err = sim('DOWN DOWN DOWN OK OK 3')
case('sys country: United Kingdom picked: no message', 'UK only' not in err)
ok, t = shows('DOWN OK TOOLS OK', 'OS Update: leave CG100+')
case('sys version: TOOLS > OS Update says to use the OS', ok, t)

# --- sys: Reset ----------------------------------------------------------------------------------------
ok, t = shows('OK', 'Settings', 'Main Memory', 'Storage Memory', 'Main&Storage', 'Initialize All')
case('sys reset: the five kinds, as the OS lists them', ok, t)
for k, name in ((2, 'Storage Memory'), (3, 'Main&Storage'), (4, 'Initialize All')):
    ok, t = shows('OK ' + 'DOWN ' * k + 'OK', 'Storage is reset by')
    case('sys reset: %s is left to the OS (said, nothing done)' % name, ok, t)
ok, t = shows('OK OK', 'Reset OK?')
case('sys reset: Settings asks "Reset OK?"', ok, t)
ok, t = shows('UP UP UP OK OK 2 BACK UP UP UP UP UP UP UP OK OK OK BACK DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK', 'Comma')
_, err = sim('UP UP UP OK OK 2 BACK UP UP UP UP UP UP UP OK OK OK')
case('sys reset: Settings, OK: "Reset!"', 'Reset!' in ''.join(last_text(err)), last_text(err))
_, err = sim('UP UP UP OK OK 2 BACK UP UP UP UP UP UP UP OK OK OK OK BACK DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK')
t = last_text(err)
case('sys reset: Settings puts CSV Format back to Comma', 'Comma' in t and 'Semi-Colon' not in t, t)
_, err = sim('UP UP OK OK 2 BACK UP UP UP UP UP UP UP UP OK OK OK OK BACK UP UP OK')
t = last_text(err)
case('sys reset: Settings keeps Capture Format (a System setting the OS resets only in Initialize All)', 'Bitmap' in t, t)
_, err = sim('UP UP UP OK OK 2 BACK UP UP UP UP UP UP UP OK OK 2 BACK DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK')
t = last_text(err)
case('sys reset: Cancel changes nothing', 'Semi-Colon' in t, t)
# Main Memory: A stored in Calculate is 0 after it
def after_last_key(err):
    lines = err.split('\n')
    k = max(i for i, l in enumerate(lines) if l.startswith('KEY '))
    return [l for l in lines[k + 1:] if l.startswith('MATH ')]
_, err0 = sim('1 7 SHIFT XTT ALPHA XTT EXE HOME 1 ALPHA XTT EXE', 'os')
m0 = after_last_key(err0)
case('sys reset (control): without a reset, A is 7 and 7->A is in the history',
     'MATH 353 92 7' in m0 and any('7\\xe6\\x91A' in l for l in m0), m0)
_, err = sim('1 7 SHIFT XTT ALPHA XTT EXE HOME TAN OK DOWN OK OK OK HOME 1 ALPHA XTT EXE', 'os')
m = after_last_key(err)
case('sys reset: Main Memory: A is 0 and the history is empty',
     'MATH 353 44 0' in m and not any('7' in l.split(' ', 3)[3] for l in m if len(l.split(' ', 3)) > 3), m)
_, err = sim('1 7 SHIFT XTT ALPHA XTT EXE HOME TAN OK DOWN OK 2 HOME 1 ALPHA XTT EXE', 'os')
m = after_last_key(err)
case('sys reset: Main Memory, Cancel: A still 7', 'MATH 353 92 7' in m, m)

# --- sys: CG100+ on (extras) keeps the same pages --------------------------------------------------------
out, _ = sim('UP UP UP UP OK', vanilla=False)      # SET2: CG100+'s own row is the last (11 rows): a fourth UP
case('sys: with CG100+ on, CSV Format is the same page', far(out, 'sys_csv') == 0)

# --- stat: Results > Tools > Save Function, every regression as OS 02.20 writes it ----------------------
# (emulator, 9 Dec 2026: List 1 = 1..8, List 2 = 2 4 5 4 5 7 8 9, each saved and read back in
# Graph&Table): 15 digits, "+" between the terms with a negative keeping its sign (+-0.36),
# x² x³ x⁴, ln(x), e^(bx), a×(b^x), x^b, a sin(bx+c)+d, c over 1+a e^(-bx); LinearReg t Test: bx+a.
LISTS = ('RIGHT LEFT 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE RIGHT 2 EXE 4 EXE 5 EXE 4 EXE 5 EXE '
         '7 EXE 8 EXE 9 EXE LEFT UP UP UP UP UP UP UP UP')
CALC = LISTS + ' NEXTTAB PGUP PGUP OK 1 DOWN OK '
REGS = [('LinearReg(ax+b)', '3', 'Nx+N'), ('LinearReg(a+bx)', '4', 'N+Nx'), ('Med-Med', '5', 'Nx+N'),
        ('QuadReg', '6', 'Nx²+Nx+N'), ('CubicReg', '7', 'Nx³+Nx²+Nx+N'), ('QuartReg', '8', 'Nx⁴+Nx³+Nx²+Nx+N'),
        ('LogReg', '9', 'N+Nln(x)'), ('ExpReg(a·e^bx)', 'DOWN ' * 9 + 'OK', 'Ne^(Nx)'),
        ('ExpReg(a·b^x)', 'DOWN ' * 10 + 'OK', 'N×(N^(x))'), ('PowerReg', 'DOWN ' * 11 + 'OK', 'Nx^(N)'),
        ('SinReg', 'DOWN ' * 12 + 'OK', 'Nsin(Nx+N)+N'), ('LogisticReg', 'DOWN ' * 13 + 'OK', '(N)/(N+Ne^(Nx))')]
SHOWN = (('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\xe5\\xc4', '⁴'), ('\\xa9', '×'), ('\\xb9', '/'),
         ('\\x87', '-'))


def saved_row(keys):
    """the y1 that keys saved, as Graph&Table's edit line has it (MATHLOG)"""
    store = tempfile.mkdtemp()
    sim(keys + ' HOME', 'stat', store=store)
    _, err = sim('OK', 'gt', store=store)
    shutil.rmtree(store)
    m = [l.split(' ', 3)[3] for l in err.split('\n') if l.startswith('MATH ') and len(l.split(' ', 3)) > 3]
    return m[-1] if m else ''


def shape(s):
    for a, b in SHOWN:
        s = s.replace(a, b)
    return re.sub(r'-?\d+(\.\d+)?', 'N', s)


for name, pick, want in REGS:
    row = saved_row(CALC + pick + ' NEXTTAB TOOLS 1 1')
    case('stat save function: %s is saved as %s' % (name, want), shape(row) == want, row)
row = saved_row(CALC + '7 NEXTTAB TOOLS 1 1')
case('stat save function: a negative coefficient keeps its sign after "+" (+-0.36..., as the OS)',
     '+\\x870.361471861471862\\x90' in row, row)
row = saved_row(CALC + '6 NEXTTAB TOOLS 1 1')
case('stat save function: 15 digits (QuadReg c = 2.14285714285714)', row.endswith('+2.14285714285714'), row)
row = saved_row(LISTS + ' NEXTTAB PGUP PGUP OK 3 DOWN OK 2 3 NEXTTAB TOOLS 1 1')
case('stat save function: LinearReg t Test saves bx+a (it did nothing before)',
     row == '0.904761904761905\\x90+1.42857142857143', row)
ok, t = shows(CALC + '6 NEXTTAB TOOLS 1 1 TOOLS 1', '\\xe6\\xf11: 0.047619047619047', app='stat')
case('stat save function: the list shows "y1: " and the function, cut with dots, as the OS', ok, t)
store = tempfile.mkdtemp()
sim(CALC + '6 NEXTTAB TOOLS 1 1 HOME', 'stat', store=store)
out, _ = sim('', 'gt', store=store)
shutil.rmtree(store)
w, h, d = ppm(out)
px = lambda x, y: tuple(d[3 * (y * w + x):3 * (y * w + x) + 3])
case('stat save function: the saved y1 is not selected (white box, as the OS)', px(20, 60) == (248, 252, 248), px(20, 60))
case('stat save function: its colour is y1\'s blue', px(6, 60) == (0, 0, 248), px(6, 60))

# --- gt: a function not selected, rows too long for the screen, Tools > Select ---------------------------
N1 = '1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0'
N2 = '9 8 7 6 5 4 3 2 1 0 9 8 7 6 5 4 3 2 1 0'
GT = N1 + ' EXE ' + N2 + ' EXE XTT EXE UP UP UP '
for name, keys, png in (
        ('Tools > Select: the switch goes off and the popup stays (the list behind unchanged)', 'TOOLS 1', 'gt_select_off_popup'),
        ('y1 not selected, on the bar: a white box, its outline and stroke blue; long text cut before "..."', 'TOOLS 1 BACK', 'gt_desel_y1'),
        ('y3 not selected; the long rows end in a blue arrow', 'TOOLS 1 BACK DOWN DOWN TOOLS 1 BACK', 'gt_desel_y3'),
        ('y1 and y3 not selected, y1 lit', 'TOOLS 1 BACK DOWN DOWN TOOLS 1 BACK UP UP', 'gt_desel_y3_up')):
    out, _ = sim(GT + keys, 'gt')
    n = far(out, png)
    case('gt: ' + name, n == 0, '%d px' % n)
out, _ = sim(GT, 'gt')
n = far(out, 'gt_long_rows')
case('gt: long rows, all selected: the lit one cut before "...", the others with the arrow', n == 0, '%d px' % n)
out, _ = sim(GT + 'TOOLS 1 1 BACK', 'gt')
n = far(out, 'gt_long_rows')
case('gt: Tools > Select twice: selected again', n == 0, '%d px' % n)

# --- stat: Tools > Zoom > Box, In / Out (a centre picked first), In/Out Factors on a statistics graph --
# (emulator, 9 Dec 2026: StatGraph1 Scatter of List 1 / List 2; was: Box and the Factors did
# nothing, In and Out zoomed at once about the middle)
SCAT = LISTS + ' NEXTTAB PGUP PGUP OK 2 NEXTTAB '
for png, keys in (
        ('stat_zoombox_start', 'TOOLS 3 1'),
        ('stat_zoombox_moved', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP'),
        ('stat_zoombox_end', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK'),
        ('stat_zoombox_box', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP'),
        ('stat_zoombox_done', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK'),
        ('stat_zoomfac', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK'),
        ('stat_zoomfac_typed', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE'),
        ('stat_zoomfac_back', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK'),
        ('stat_zoomin_pick', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK TOOLS 3 2'),
        ('stat_zoomin_moved', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK TOOLS 3 2 RIGHT'),
        ('stat_zoomin_done', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK TOOLS 3 2 RIGHT OK'),
        ('stat_zoomout_pick', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK TOOLS 3 2 RIGHT OK TOOLS 3 3'),
        ('stat_zoomout_done', 'TOOLS 3 1 RIGHT RIGHT RIGHT UP UP OK RIGHT RIGHT RIGHT RIGHT RIGHT RIGHT UP UP UP UP OK TOOLS 3 DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE BACK TOOLS 3 2 RIGHT OK TOOLS 3 3 OK'),
        ):
    out, _ = sim(SCAT + keys, 'stat')
    n = far(out, png)
    case('stat zoom: ' + png[5:] + ' as the OS', n == 0, '%d px' % n)
_, err = sim(SCAT + 'TOOLS 3 1 BACK', 'stat')
case('stat zoom: BACK leaves Zoom Box with nothing changed', 'Select range' not in ''.join(last_text(err)), last_text(err))

# --- gt: lists of different lengths in a row: Dimension ERROR (was: nothing drawn, nothing said) --------
LB = 'CATALOG ' + 'DOWN ' * 12 + 'OK 1'
DIM = LB + ' 1 COMMA 2 COMMA 3 RIGHT XTT PLUS ' + LB + ' 1 COMMA 2 RIGHT'
for name, keys, png in (('y1={1,2,3}x+{1,2} typed', '', 'gt_dim_row'),
                        ('drawn: "Dimension ERROR" over the axes', ' EXE NEXTTAB OK', 'gt_dim_error'),
                        ('BACK: the Function tab, the cursor where it was (y2)', ' EXE NEXTTAB OK BACK', 'gt_dim_back')):
    out, _ = sim(DIM + keys, 'gt')
    n = far(out, png)
    case('gt dimension: ' + name, n == 0, '%d px' % n)
_, err = sim(LB + ' 1 COMMA 2 COMMA 3 RIGHT XTT PLUS ' + LB + ' 4 COMMA 5 COMMA 6 RIGHT EXE NEXTTAB OK', 'gt')
case('gt dimension: lists of the same length draw, no error', 'Dimension ERROR' not in err)

print('apps1test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
