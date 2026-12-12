#!/usr/bin/env python3
"""BOOT2/BOOT3: CG100+'s power-off, and no white at ON.

BOOT3 (Sayer, 9 Dec: "only have a power off one ... the still image, and then
a crt close, like the power off on old tvs, but red"; "power-off can also be
disabled, like doesnt show at all, just instant"): the screen cuts to the mark
at rest, it is held 0.3 s, it squashes to a line (brighter, redder), the line
shrinks to a red-white dot with a red glow, the dot lingers and fades, black.
System > CG100+ > Power-off Animation (was Boot Screen; Power Properties until COMBO9).

  render  the power-off's renderer alone (boot2check.c, on the host): the
          still first and whole, held, drawn by changes (one buffer or two in
          turn, frames on time or late) = drawn whole, black at the end, black
          stays black, the squash, the line, the dot, the fade, no bands
  os      what the OS's PowerOff does to the panel, read from the stock 02.20
          image: its wake paints its area white and lights the backlight
          before it returns, PowerOff(0) puts its screen up at the end and
          copies the applied backlight level over the user's, its off message
          clears the screen to white
  off     frames in the simulator (SIM_FRAMELOG): the still at once, held, the
          CRT close in red, black; then the save, then PowerOff(0) over black;
          at ON only the OS's own wake paint, then the screen as it was
  keys    SHIFT AC: keys do not stop it. Auto Power Off: any key stops it, the
          screen comes back, the key acts; the off comes again later. Dead
          batteries: no picture
  setting Power-off Animation: On for a fresh CG100+, the fourth row (the page
          scrolls), hidden with the extras off, kept; a saved Boot Screen
          value carries over (Off stays Off); Off: instant, black, the OS's
          off without its message, the screen put back at ON
  vanilla with CG100+'s extras off: the OS's off exactly as before
  src     lib/power.c and keywait.c
"""
import os
import re
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
sys.path.insert(0, HERE)
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)[:400]))


def sim(keys, app='os', extra=None, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_TEXTLOG', 'SIM_THEME', 'SIM_FULL', 'SIM_PANEL', 'SIM_POWERON',
              'SIM_BOOTSHOT', 'SIM_BOOTLOG', 'SIM_COST', 'SIM_HASHLOG', 'SIM_FRAMELOG', 'SIM_FRAMEDIR',
              'SIM_CLOCKLOG', 'SIM_PAUSELOG', 'SIM_BATT'):
        env.pop(k, None)
    env['SIM_BOOTLOG'] = '1'
    env['SIM_FRAMELOG'] = '1'
    if vanilla:
        env['SIM_VANILLA'] = '1'
    if extra:
        env.update(extra)
    r = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return r.stdout, r.stderr.decode('latin-1')


def frames(err):
    """[(n, what, black, white, other)]"""
    return [(int(m[0]), m[1], int(m[2]), int(m[3]), int(m[4]))
            for m in re.findall(r'^FRAME (\d+) (\S+) black (\d+) white (\d+) other (\d+)$', err, re.M)]


def ppm(b):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', b)
    return int(m.group(1)), int(m.group(2)), b[m.end():]


def at(d, w, x, y):
    i = (y * w + x) * 3
    return d[i], d[i + 1], d[i + 2]


def events(err, what):
    return [int(x) for x in re.findall(r'^%s at (\d+)' % re.escape(what), err, re.M)]


def framedir(keys, extra=None, vanilla=False, app='os'):
    """the run's frames as {n: (what, ppm bytes)}, its stdout and stderr"""
    with tempfile.TemporaryDirectory() as d:
        e = dict(extra or {}, SIM_FRAMEDIR=d)
        out, err = sim(keys, app, e, vanilla)
        fr = {}
        for f in sorted(os.listdir(d)):
            n, what = f[:-4].split('-', 1)
            fr[int(n)] = (what, open(os.path.join(d, f), 'rb').read())
    return fr, out, err


def sheet_lit(b):
    w, h, d = ppm(b)
    return sum(1 for i in range(0, len(d), 3) if d[i] + d[i + 1] + d[i + 2] > 60)


def lit_rows(b):
    w, h, d = ppm(b)
    return [y for y in range(h) if any(d[(y * w) * 3:(y * w + w) * 3])]


def light(b):
    """(lit pixels, mean red of them, green / red)"""
    w, h, d = ppm(b)
    n = sr = sg = 0
    for i in range(0, len(d), 3):
        if d[i] | d[i + 1] | d[i + 2]:
            n += 1
            sr += d[i]
            sg += d[i + 1]
    return n, sr / max(n, 1), sg / max(sr, 1)


# render -------------------------------------------------------------------------------------
exe = os.path.join(tempfile.gettempdir(), 'boot2check-%d' % os.getpid())
r = subprocess.run(['cc', '-O2', '-Wall', '-DBOOT_NO_PLAY', '-o', exe, os.path.join(HERE, 'boot2check.c')],
                   capture_output=True, text=True)
case('render: boot2check.c builds', r.returncode == 0, r.stderr[-400:])
if r.returncode == 0:
    out = subprocess.run([exe], capture_output=True, text=True, timeout=300).stdout
    os.remove(exe)
    lines = [l for l in out.splitlines() if l.strip()]
    case('render: fifteen checks ran', len(lines) == 15, out)
    for l in lines:
        case('render: ' + l[l.index(' ') + 1:], l.startswith('ok '), l)

# os -----------------------------------------------------------------------------------------
import pwr1os
img = pwr1os.Image('02.20')


def seq(a0, a1):
    """(address, mnemonic, operands, literal value) from a0 to a1"""
    out = []
    for a in range(a0, a1, 2):
        i = img.ins.get(a)
        if i:
            lit = i[3] if i[3] is not None and i[1] == 'mov.l' else None     # (objdump's note: the value loaded)
            out.append((a, i[1], i[2], i[3], lit))
    return out


def calls_in_order(a0, a1, targets):
    """the targets (literal or bsr) met between a0 and a1, in order"""
    got = []
    for a, mn, ops, note, lit in seq(a0, a1):
        t = lit if lit in targets else (int(ops, 16) if mn == 'bsr' and int(ops, 16) in targets else None)
        if t is not None:
            got.append(t)
    return got


# the wake (0x80307420): LCD init with 1 before the backlight's level
wake = seq(0x80307420, 0x8030746A)
i_init = [k for k, s in enumerate(wake) if s[4] == 0x80073FB0]
i_bl = [k for k, s in enumerate(wake) if s[4] == 0x80074A7E]
ok = (len(i_init) == 1 and len(i_bl) == 1 and i_init[0] < i_bl[0]
      and any(s[1] == 'mov' and s[2] == '#1,r4' for s in wake[i_init[0]:i_init[0] + 4]))
case('os: the wake (0x80307420) runs LCD init (0x80073FB0) with 1, then sets the backlight level (0x80074A7E)', ok)
# LCD init's tail with 1: fill (0, 4) then (-1, 3), the frame, Display ON
tail = seq(0x8007405C, 0x8007407E)
txt = ' | '.join('%s %s' % (s[1], s[2]) for s in tail)
ok = ('mov #0,r4' in txt and 'mov #4,r5' in txt and 'mov #-1,r4' in txt and 'mov #3,r5' in txt
      and txt.index('mov #4,r5') < txt.index('mov #-1,r4')
      and [s[4] for s in tail if s[4]] == [0x8007BA80, 0x8007BA80, 0x8007C4E0]
      and any(s[1] == 'bsr' and s[2] == '0x800747f6' for s in tail))
case('os: LCD init with 1: fill 0 (black) area 4, then -1 (white) area 3, the frame, then Display ON', ok, txt)
area = ' | '.join('%s %s' % (s[1], s[2]) for s in seq(0x8007BA80, 0x8007BAF6))
case('os: area 4 is the whole panel 0..395 x 0..223, area 3 is 6..389 x 0..215 (the OS\'s screen)',
     'mov #6,r4 | mov #0,r5 | mov #-41,r7' in area and '0x8007bbc4,r6' in area and '0x8007bbca,r6' in area
     and img.u32(0x8007BBC4) >> 16 == 0x185 and img.u32(0x8007BBC8) & 0xFFFF == 0x18B, area[:300])
fill = seq(0x8007C57A, 0x8007C640)
case('os: the fill goes straight to the panel by DMA (0x8007C57A: DMAC 0xFE008020, the LCD port 0xB4000000)',
     any(s[4] == 0xFE008020 for s in fill) and any(s[4] == 0xAC028800 for s in fill))
don = ' | '.join('%s %s' % (s[1], s[2]) for s in seq(0x80074822, 0x8007482A))
case('os: Display ON (0x800747F6, the new panel) then waits 20 (0x80075254)', 'bsr 0x80075254 | mov #20,r4' in don, don)
po0 = seq(0x80306FEE, 0x8030701C)
lits = [s[4] for s in po0 if s[4] is not None]
msg = pwr1os.walk(img, 0x8030753E)
msg_lits = pwr1os.literals(img, msg[3])
case('os: PowerOff(0) copies the applied backlight level (0x8C0B11B8) over the user\'s (0x8C0B11B9); the message path never touches it',
     0x8C0B11B8 in lits and 0x8C0B11B9 in lits and 0x8C0B11B9 not in msg_lits and 0x8C0B11B8 not in msg_lits)
end = ' | '.join('%s %s' % (s[1], s[2]) for s in seq(0x80307340, 0x8030734C))
case('os: PowerOff puts its screen up at the end (Bdisp_PutDisp_DD 0x8007B4DE) only when its r4 was 0',
     'mov.l @r15,r6 | tst r6,r6 | bf 0x8030734c' in end and img.u32(0x8030740C) == 0x8007B4DE, end)
msg_calls = set(msg[0]) | set(msg[1])
case('os: its off message (0x8030753E) clears its screen (Bdisp_AllClr_VRAM 0x8007B998) and puts it up',
     0x8007B998 in msg_calls and 0x8007B4DE in msg_calls, sorted('%x' % c for c in msg_calls))

# off ----------------------------------------------------------------------------------------
CALC = 'OK 1 PLUS 2 EXE'
before, _ = sim(CALC, extra={'SIM_PANEL': '1'})
shifted, _ = sim(CALC + ' SHIFT', extra={'SIM_PANEL': '1'})     # the screen at AC: SHIFT's indicator on
with tempfile.TemporaryDirectory() as st:
    fr, after, err = framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_CLOCKLOG': '1', 'SIM_PANEL': '1',
                                                      'SIM_PANELCOST': '1'})
fl = frames(err)
names = [f[1] for f in fl]
offs = [f for f in fl if f[1].startswith('off')]
case('off: SHIFT AC in Calculate: the off picture plays, then the save, then the OS\'s off',
     'OFF played' in err and 'FILE WRITE' in err and 'POWER OFF at' in err
     and err.index('OFF played') < err.index('FILE WRITE') < err.index('POWER OFF at'), names[:3])
still = fr.get(0, ('', b''))
s = still[1]
case('off: its first frame is the mark at rest, at once (a cut: no frame of the screen fading)',
     still[0] == 'off-still' and s != shifted and at(ppm(s)[2], 396, 62, 112)[0] > 200)
held = [n for n, (w, b) in sorted(fr.items()) if b == s and w == 'off-still']
case('off: held about 0.3 s (19 frames of 16 ms, the same picture)', held == list(range(19)), held[-1:])
case('off: about a second in all (60 frames of 16 ms: 0.95 s)', 58 <= len(offs) <= 62, len(offs))
crt = [b for n, (w, b) in sorted(fr.items()) if w == 'off-crt']
bands = [lit_rows(b) for b in crt[:9]]
heights = [r[-1] - r[0] + 1 if r else 0 for r in bands]
case('off: the squash: the lit band narrows every frame, black above and below',
     all(a > b for a, b in zip(heights, heights[1:])) and heights[0] < 224 and heights[-1] <= 30, heights)
l0, l1 = light(crt[0]), light(crt[5])
case('off: ... brighter and redder as it narrows (mean red of the lit pixels up, green / red down)',
     l1[1] > l0[1] + 5 and l1[2] < l0[2] * 0.8, (l0, l1))
redness = all(d[i] >> 3 >= d[i + 1] >> 3 and d[i] >> 3 >= d[i + 2] >> 3 for b in crt for d in [ppm(b)[2]]
              for i in range(0, len(d), 3) if max(d[i], d[i + 1], d[i + 2]) > 16)
case('off: every pixel of the CRT close is black or red-first (in 565 steps red at least its green and blue; past the'
     " darkest, where 565's grey leans green: no grey-blue or green cast)",
     redness)
line = [b for b in crt if lit_rows(b) and lit_rows(b)[-1] - lit_rows(b)[0] <= 24
        and ppm(b)[2][(112 * 396) * 3:(112 * 396 + 396) * 3].count(b'\x00\x00\x00') < 10]
lc = line and at(ppm(line[0])[2], 396, 198, 112)
case('off: the line: 24 rows or fewer, across the whole panel, its middle red-white',
     line and lc[0] == 248 and lc[1] > 180, lc)
dots = [b for b in crt if lit_rows(b) and lit_rows(b)[-1] - lit_rows(b)[0] <= 72
        and at(ppm(b)[2], 396, 120, 112) == (0, 0, 0) and at(ppm(b)[2], 396, 198, 112)[0] == 248]
case('off: the dot: then only the panel\'s middle is lit, its core red-white', len(dots) >= 5, len(dots))
tail = [light(b)[0] * light(b)[1] for b in crt[-12:]]
case('off: the dot fades to the end (less light every frame of the last 12)', all(a >= b for a, b in zip(tail, tail[1:]))
     and tail[0] > tail[-1], tail)
case('off: the last frame is black, every pixel', offs and offs[-1][1] == 'off-black' and offs[-1][2] == 396 * 224, offs[-1:])
cost = [tuple(map(int, m)) for m in re.findall(r'^OFFCOST (\d+) (\d+) (\d+)$', err, re.M)]
case('off: SIM_PANELCOST: a line a frame; held frames send nothing, the cut all 224 rows, the dot\'s at most 72',
     len(cost) == len(offs) and cost[0][2] == 224 and all(c[2] == 0 for c in cost[1:19])
     and all(c[2] <= 72 for c in cost if c[0] >= 540), cost[:2])
case('off: then PowerOff(0) (no off message) over a black screen',
     'OS PowerOff(0): its screen 0 of 82944 pixels not black' in err, re.findall(r'^OS Power.*', err, re.M))
i_off = names.index('os-off') if 'os-off' in names else -1
between = names[i_off + 1:]
case('off: from the off on only the OS\'s wake, its screen put up, and CG100+\'s screen (no boot screen)',
     between == ['os-wake', 'os-putdisp', 'cg-wake'], between)
wk = fl[i_off + 1] if i_off >= 0 else None
case('off: the OS\'s own wake paint (modelled: white 6..389 x 0..215, black around)',
     wk and wk[3] == 384 * 216 and wk[2] == 396 * 224 - 384 * 216, wk)
case('off: the screen the OS puts up as it wakes is black', i_off >= 0 and fl[i_off + 2][2] == 396 * 224, fl[i_off + 2:i_off + 3])
cw = [b for n, (w, b) in fr.items() if w == 'cg-wake']
case('off: CG100+\'s first picture, the moment PowerOff returns: the screen as it was', cw and cw[0] == shifted)
whites = [f for f in fl[:i_off + 1] if f[3] and f[1] not in ('off-still', 'off-crt')]
case('off: no white frame from SHIFT AC to the off (the still\'s wordmark and the line\'s core aside)', i_off >= 0 and not whites, whites)
case('off: after ON, the screen as before', after == before)
home, _ = sim('SHIFT', extra={'SIM_PANEL': '1'})
fr2, _, err2 = framedir('SHIFT AC ON', {'SIM_PANEL': '1'})
f2 = frames(err2)
case('off: from HOME too: the still, black at the end, PowerOff(0) over black, HOME at ON',
     fr2.get(0, ('', b''))[0] == 'off-still' and [f for f in f2 if f[1] == 'off-black'][-1][2] == 396 * 224
     and 'OS PowerOff(0): its screen 0 of' in err2 and [b for n, (w, b) in fr2.items() if w == 'cg-wake'] == [home])
themed, _ = sim(CALC + ' SHIFT', extra={'SIM_PANEL': '1', 'SIM_THEME': '1'})
fr3, _, _ = framedir(CALC + ' SHIFT AC ON', {'SIM_THEME': '1', 'SIM_PANEL': '1'})
case('off: in a theme (Dark): the same picture (the brand\'s colours), and the screen at ON as the theme shows it',
     fr3.get(0, ('', b''))[1] == s and [b for n, (w, b) in fr3.items() if w == 'cg-wake'] == [themed])

# keys ---------------------------------------------------------------------------------------
a, err = sim(CALC + ' SHIFT AC !5 ON', extra={'SIM_PAUSELOG': '1'})
b, _ = sim(CALC)
case('keys: SHIFT AC: a key pressed while it plays does not stop it (off means off), nor is typed',
     'OFF played' in err and 'POWER OFF' in err and a == b, re.findall(r'^OFF.*', err, re.M))
_, err = sim(CALC + ' PAUSE=600000 PAUSE=1000 ON', extra={'SIM_PAUSELOG': '1'})
case('keys: Auto Power Off: it plays, then the off at 10 min, the screen at ON',
     'OFF played' in err and events(err, 'POWER OFF') == [600000] and 'BOOT' not in err,
     re.findall(r'^(?:OFF|POWER|BOOT).*', err, re.M))
a, err = sim(CALC + ' PAUSE=600000 !5', extra={'SIM_PAUSELOG': '1'})
b, _ = sim(CALC + ' PAUSE=100000 5')
case('keys: Auto Power Off: a key stops it, no off, the screen back and the key typed',
     'OFF cancelled at 0 ms' in err and 'POWER OFF' not in err and a == b, re.findall(r'^(?:OFF|POWER).*', err, re.M))
a, err = sim(CALC + ' PAUSE=600000 !ON PAUSE=1000', extra={'SIM_PAUSELOG': '1'})
b, _ = sim(CALC)
case('keys: ... ON stops it too (nothing typed), and it does not come straight back',
     'OFF cancelled' in err and 'POWER OFF' not in err and a == b, re.findall(r'^(?:OFF|POWER).*', err, re.M))
_, err = sim(CALC + ' PAUSE=600000 !5 PAUSE=600000 PAUSE=1000', extra={'SIM_PAUSELOG': '1'})
case('keys: ... and 10 min after that key, Auto Power Off again',
     err.count('OFF cancelled') == 1 and events(err, 'POWER OFF') == [1200000], re.findall(r'^(?:OFF|POWER).*', err, re.M))
_, err = sim('1 PLUS 2 EXE PAUSE=10500', 'calc', {'SIM_BATT': '3,18'})
case('keys: dead batteries: no picture, the OS\'s quiet off over a black screen',
     'OFF' not in re.sub(r'POWER OFF', '', err) and 'OS PowerOff(0): its screen 0 of' in err, re.findall(r'^(?:OFF|OS P).*', err, re.M))

# setting ------------------------------------------------------------------------------------
# COMBO9: SET2 moved Power-off Animation from Power Properties to System > CG100+, where it is a toggle (OK flips it,
# the setting is saved at once; no On/Off text): its state is read from CG100P.CFG and from what SHIFT AC does
PP = 'TAN UP OK'                    # System (TAN), CG100+ (the System Manager's last row: UP), OK
ROW = ' DOWN DOWN DOWN'             # Level, Theme, Full Screen, then Power-off Animation
enum = open(os.path.join(HERE, '..', 'src', 'settings.h')).read()
enum = re.sub(r'/\*.*?\*/', '', enum, flags=re.S)
enum = enum[enum.index('SI_ANGLE,', re.search(r'enum\s*\{', enum).end()):enum.index('SI_COUNT')]
slot = [n.strip() for n in enum.split(',') if n.strip()].index('SI_OFFANIM')
_, err = sim(PP + ROW, extra={'SIM_TEXTLOG': '1'})
case('setting: from HOME: TAN (System), UP, OK (System > CG100+), 3 DOWN: the Power-off Animation row',
     'Power-off Animation' in err, err[-300:])
_, err0 = sim(CALC + ' SHIFT AC ON')
case('setting: On for a fresh CG100+ (SHIFT AC plays the picture)', 'OFF played' in err0)
case('setting: Boot Screen is gone from the page', 'Boot Screen' not in err)
top, _ = sim(PP)
down3, _ = sim(PP + ROW)
case('setting: 3 DOWN lights the Power-off Animation row (not the top one)', down3 != top)
w, h, d = ppm(top)
sb = [y for y in range(0, h) if at(d, w, 381, y) == (0, 0, 0)]
case('setting: the page has a scrollbar (more rows than shown)', len(sb) > 60, len(sb))
_, errv = sim(PP + ROW, vanilla=True, extra={'SIM_TEXTLOG': '1'})
case('setting: hidden with the extras off (no Power-off Animation row)', 'Power-off Animation' not in errv)


def with_cfg(cfg, fn):
    """fn(store) with a store holding only this CG100P.CFG (an off also saves the open
    app, and the next start in that store would open it, not HOME)"""
    with tempfile.TemporaryDirectory() as st:
        open(os.path.join(st, 'CG100P.CFG'), 'wb').write(cfg)
        return fn(st)


with tempfile.TemporaryDirectory() as st:
    sim(PP + ROW + ' OK', extra={'SIM_STORE': st})
    cfg_off = open(os.path.join(st, 'CG100P.CFG'), 'rb').read()
case('setting: OK turns it Off, kept in CG100P.CFG (its slot, %d, is 0)' % slot, cfg_off[12 + slot] == 0, cfg_off[12 + slot])
fr4, after4, err4 = with_cfg(cfg_off, lambda st: framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_PANEL': '1'}))
f4 = frames(err4)
case('setting: Off: SHIFT AC is instant: black at once (every pixel), no picture, then the OS\'s off without its message',
     'OFF played' not in err4 and [f[1] for f in f4][:2] == ['off-black', 'os-off'] and f4[0][2] == 396 * 224
     and 'OS PowerOff(0): its screen 0 of' in err4, [f[1] for f in f4][:4])
case('setting: Off: no white before the off (no OS message, no picture)', not any(f[3] for f in f4[:2]), f4[:2])
cw = [n for n, (wh, b) in fr4.items() if wh == 'cg-wake']
case('setting: Off: the moment PowerOff returns, the screen is put back', cw and fr4[cw[0]][1] == shifted
     and 'BOOT' not in err4 and after4 == before)
_, err5 = with_cfg(cfg_off, lambda st: sim(CALC + ' PAUSE=600000 PAUSE=1000 ON', extra={'SIM_STORE': st, 'SIM_PAUSELOG': '1'}))
case('setting: Off: Auto Power Off the same: black, no picture, the quiet off', 'POWER OFF' in err5 and 'OFF played' not in err5
     and 'OS PowerOff(0): its screen 0 of' in err5 and [f[1] for f in frames(err5)][:1] == ['off-black'])
th4, _, err7 = with_cfg(cfg_off, lambda st: framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_THEME': '1', 'SIM_PANEL': '1'}))
cw7 = [n for n, (wh, b) in th4.items() if wh == 'cg-wake']
case('setting: Off, in a theme (Dark): black is black; the screen put back is as the theme shows it',
     th4.get(0, ('', b''))[0] == 'off-black' and max(ppm(th4[0][1])[2]) == 0 and cw7 and th4[cw7[0]][1] == themed)


def on_again(st):
    sim(PP + ROW + ' OK', extra={'SIM_STORE': st})
    return sim(CALC + ' SHIFT AC ON', extra={'SIM_STORE': st}), open(os.path.join(st, 'CG100P.CFG'), 'rb').read()


(_, err8), cfg = with_cfg(cfg_off, on_again)
case('setting: On again: the picture is back', 'OFF played' in err8)
# CG100P.CFG: <IBBBBi (magic, version, count, full, backlight, grid), 80 values, then the sum
enum = open(os.path.join(HERE, '..', 'src', 'settings.h')).read()
enum = re.sub(r'/\*.*?\*/', '', enum, flags=re.S)
enum = enum[enum.index('SI_ANGLE,', re.search(r'enum\s*\{', enum).end()):enum.index('SI_COUNT')]
order = [n.strip() for n in enum.split(',') if n.strip()]
slot = order.index('SI_OFFANIM')


def cfg_with(count, slot_value):
    magic, version, n, full, bl, grid = struct.unpack_from('<IBBBBi', cfg, 0)
    vals = bytearray(cfg[12:12 + 80])
    if slot_value is not None:
        vals[slot] = slot_value
    for i in range(count, 80):
        vals[i] = 0
    out = bytearray(struct.pack('<IBBBBi', magic, version, count, full, bl, grid) + bytes(vals))
    s = 0x5a
    for byte in out:
        s = (s * 31 + byte) & 0xffffffff
    return bytes(out + struct.pack('<I', s))


old = cfg_with(slot, None)          # before BOOT2: the values up to SI_LOWER
_, err9 = with_cfg(old, lambda st: sim(CALC + ' SHIFT AC ON', extra={'SIM_STORE': st}))
case('setting: a CG100P.CFG from before BOOT2 (its values end before this one) loads, Power-off Animation On',
     len(cfg) == 96 and 'OFF played' in err9, len(cfg))
b2 = cfg_with(len(order), 0)        # BOOT2's, Boot Screen Off: the same slot
_, err10 = with_cfg(b2, lambda st: sim(CALC + ' SHIFT AC ON', extra={'SIM_STORE': st}))
case('setting: one saved by BOOT2 with Boot Screen Off (its slot, %d) reads Power-off Animation Off: instant' % slot,
     'OFF played' not in err10
     and 'OS PowerOff(0): its screen 0 of' in err10, (re.findall(r'^(?:OFF|OS P).*', err10, re.M)))

# vanilla ------------------------------------------------------------------------------------
vb, _ = sim(CALC, vanilla=True, extra={'SIM_PANEL': '1'})
frv, va, errv = framedir(CALC + ' SHIFT AC ON', {'SIM_PANEL': '1'}, vanilla=True)
fv = [f[1] for f in frames(errv)]
case('vanilla: SHIFT AC: the OS\'s off as before: PowerOff(1) over the screen, no picture, no boot, the screen back',
     fv == ['os-message', 'os-off', 'os-wake'] and re.search(r'OS PowerOff\(1\): its screen [1-9]\d* of', errv)
     and 'BOOT' not in errv and 'OFF played' not in errv and va == vb, fv)
_, errv2 = sim(CALC + ' PAUSE=600000 !5 ON', vanilla=True, extra={'SIM_PAUSELOG': '1'})
case('vanilla: Auto Power Off: at once, a key does not stop it (there is no picture to stop)',
     events(errv2, 'POWER OFF') == [600000] and 'OFF cancelled' not in errv2, re.findall(r'^(?:OFF|POWER).*', errv2, re.M))

# src ----------------------------------------------------------------------------------------
pw = open(os.path.join(ROOT, 'lib', 'power.c')).read()
kw = open(os.path.join(ROOT, 'cgos', 'src', 'keywait.c')).read()
g = pw.find('if(!message && !memcmp(cg_os_version(), "02.20.0000", 10))')
case('src: lib/power.c: for PowerOff(0) on 02.20 the applied level is made the user\'s first, before the world switch',
     g > 0 and 'if(u >= 1 && u <= 5) *OS_LEVEL_APPLIED = u;' in pw[g:g + 200] and g < pw.index('gint_world_switch(GINT_CALL'))
case('src: lib/power.c: cg_power_wake runs right after the TLB repair, before the link is opened again',
     re.search(r'gtlb_repair\(\);\s*if\(cg_power_wake\) cg_power_wake\(\);[^\n]*\n\s*if\(usb\) cg_remote_start\(\);', pw)
     is not None)
case('src: keywait.c: no off message with the extras or for dead batteries; the picture only with Power-off Animation',
     'power_off_quiet = os_extras || off_quiet;' in kw
     and 'bool own = os_extras && !off_quiet, anim = own && os_off_anim();' in kw
     and 'if(own && !anim) show_black("off-black");' in kw
     and 'os_hw_wake = os_extras ? os_wake_screen : NULL;' in kw
     and 'cg_power_off_with(os_power_off_message())' in kw)

print('boot2test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
