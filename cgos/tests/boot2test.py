#!/usr/bin/env python3
"""BOOT2: CG100+'s power-off picture, and no white at ON (Sayer, 8 Dec 20:51, on
d1aac83: "the poweroff is still the vanilla one, and theres a tiny white flash
right when boot happens"); System > Power Properties > Boot Screen (inbox, 21:01).

  render  the power-off's renderer alone (boot2check.c, on the host): the
          cross-fade from the screen to the mark, the boot backwards drawn by
          changes = drawn whole, black at the end
  os      what the OS's PowerOff does to the panel, read from the stock 02.20
          image: its wake paints its area white and lights the backlight
          before it returns (the flash), PowerOff(0) puts its screen up at the
          end and copies the applied backlight level over the user's, its
          off message clears the screen to white
  off     frames in the simulator (SIM_FRAMELOG): the off picture plays from
          the screen, ends black, then PowerOff(0) over a black screen; from
          the off to the boot's first frame nothing but black except the
          OS's own wake paint, and CG100+ puts black up the moment it returns
  keys    SHIFT AC: keys do not stop it. Auto Power Off: any key stops it, the
          screen comes back, the key acts; the off comes again later
  setting Boot Screen: On for a fresh CG100+, the fourth row (the page
          scrolls), hidden with the extras off, kept, an older CG100P.CFG
          loads with it On; Off: the OS's own off (PowerOff(1) over the
          screen), no boot, and the screen put back the moment it returns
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


# render -------------------------------------------------------------------------------------
exe = os.path.join(tempfile.gettempdir(), 'boot2check-%d' % os.getpid())
r = subprocess.run(['cc', '-O2', '-Wall', '-DBOOT_NO_PLAY', '-o', exe, os.path.join(HERE, 'boot2check.c')],
                   capture_output=True, text=True)
case('render: boot2check.c builds', r.returncode == 0, r.stderr[-400:])
if r.returncode == 0:
    out = subprocess.run([exe], capture_output=True, text=True, timeout=300).stdout
    os.remove(exe)
    lines = [l for l in out.splitlines() if l.strip()]
    case('render: ten checks ran', len(lines) == 10, out)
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
    fr, after, err = framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_CLOCKLOG': '1', 'SIM_PANEL': '1'})
fl = frames(err)
names = [f[1] for f in fl]
offs = [f for f in fl if f[1].startswith('off')]
case('off: SHIFT AC in Calculate: the off picture plays, then the save, then the OS\'s off',
     'OFF played' in err and 'FILE WRITE' in err and 'POWER OFF at' in err
     and err.index('OFF played') < err.index('FILE WRITE') < err.index('POWER OFF at'), names[:3])
first = fr.get(0)
case('off: its first frame is the screen as it was', first and first[0] == 'off-fade' and first[1] == shifted)
case('off: at most about a second (60 frames of 16 ms, 0.94 s)', 0 < len(offs) <= 62, len(offs))
mid = [b for n, (w, b) in fr.items() if w == 'off' and n < 20]
red = mid and ppm(mid[0])
case('off: it goes through the mark at rest: the C red, the wordmark white, the + red',
     red and at(red[2], 396, 62, 112)[0] > 200 and at(red[2], 396, 62, 112)[1] < 90
     and sum(1 for y in range(95, 130) for x in range(162, 330) if min(at(red[2], 396, x, y)) > 230) > 400
     and sum(1 for y in range(95, 130) for x in range(332, 360)
             if at(red[2], 396, x, y)[0] > 200 and at(red[2], 396, x, y)[1] < 80) > 40)
late = [b for n, (w, b) in fr.items() if w == 'off' and 35 <= n < 50]
case('off: then the letters are gone and the C turns away (small, no white)',
     late and sheet_lit(late[-1]) < 2500 and ppm(late[-1])[2].count(b'\xf8\xfc\xf8') == 0, late and sheet_lit(late[-1]))
case('off: the last frame is black, every pixel', offs and offs[-1][1] == 'off-black' and offs[-1][2] == 396 * 224, offs[-1:])
case('off: then PowerOff(0) (no off message) over a black screen',
     'OS PowerOff(0): its screen 0 of 82944 pixels not black' in err, re.findall(r'^OS Power.*', err, re.M))
i_off = names.index('os-off') if 'os-off' in names else -1
i_boot = names.index('boot') if 'boot' in names else -1
between = names[i_off + 1:i_boot]
case('off: between the off and the boot only the OS\'s wake, its screen put up, and CG100+\'s first picture',
     between == ['os-wake', 'os-putdisp', 'cg-wake'], between)
wk = fl[i_off + 1] if i_off >= 0 else None
case('off: the OS\'s own wake paint (modelled: white 6..389 x 0..215, black around)',
     wk and wk[3] == 384 * 216 and wk[2] == 396 * 224 - 384 * 216, wk)
case('off: the screen the OS puts up as it wakes is black', i_off >= 0 and fl[i_off + 2][2] == 396 * 224, fl[i_off + 2:i_off + 3])
case('off: CG100+\'s first picture, the moment PowerOff returns: black', i_off >= 0 and fl[i_off + 3][2] == 396 * 224,
     fl[i_off + 3:i_off + 4])
bt = fl[i_boot] if i_boot >= 0 else None
case('off: the boot\'s first frame: no white, all but black', bt and bt[3] == 0 and sheet_lit(fr[bt[0]][1]) < 2500, bt)
whites = [f for f in fl[i_off:i_boot + 1] if f[3] and f[1] != 'os-wake']
case('off: no white pixel anywhere from the off to the boot\'s first frame but the OS\'s own', i_off >= 0 and not whites, whites)
case('off: after the boot, the screen as before', after == before)
home, _ = sim('SHIFT', extra={'SIM_PANEL': '1'})
fr2, _, err2 = framedir('SHIFT AC ON')
f2 = frames(err2)
case('off: from HOME too: starts on HOME, ends black, black at ON, the boot',
     fr2.get(0, ('', b''))[1] == home and [f for f in f2 if f[1] == 'off-black'][-1][2] == 396 * 224
     and 'OS PowerOff(0): its screen 0 of' in err2 and 'BOOT played' in err2)
themed, _ = sim(CALC + ' SHIFT', extra={'SIM_PANEL': '1', 'SIM_THEME': '1'})
fr3, _, _ = framedir(CALC + ' SHIFT AC ON', {'SIM_THEME': '1'})
case('off: in a theme (Dark) it starts from the screen as the theme shows it', fr3.get(0, ('', b''))[1] == themed)

# keys ---------------------------------------------------------------------------------------
a, err = sim(CALC + ' SHIFT AC !5 ON', extra={'SIM_PAUSELOG': '1'})
b, _ = sim(CALC)
case('keys: SHIFT AC: a key pressed while it plays does not stop it (off means off), nor is typed',
     'OFF played' in err and 'POWER OFF' in err and a == b, re.findall(r'^OFF.*', err, re.M))
_, err = sim(CALC + ' PAUSE=600000 PAUSE=1000 ON', extra={'SIM_PAUSELOG': '1'})
case('keys: Auto Power Off: it plays, then the off at 10 min, the boot at ON',
     'OFF played' in err and events(err, 'POWER OFF') == [600000] and 'BOOT played' in err,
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
PP = 'TAN DOWN DOWN DOWN DOWN DOWN OK'
_, err = sim(PP + ' UP', extra={'SIM_TEXTLOG': '1'})
case('setting: from HOME: TAN (System), 5 DOWN, OK (Power Properties), UP: Boot Screen, On for a fresh CG100+',
     'Boot Screen:' in err and re.search(r'Boot Screen:.*\n(?:.*\n)*?.*\bOn\b', err) is not None, err[-300:])
top, _ = sim(PP)
down3, _ = sim(PP + ' DOWN DOWN DOWN')
up1, _ = sim(PP + ' UP')
case('setting: the fourth row: the page scrolls to it (3 DOWN or UP)', down3 == up1 and down3 != top)
w, h, d = ppm(top)
sb = [y for y in range(0, h) if at(d, w, 381, y) == (0, 0, 0)]
case('setting: the page has a scrollbar now (4 rows, 3 shown)', len(sb) > 60, len(sb))
v4, _ = sim(PP + ' DOWN DOWN', vanilla=True)
v0, _ = sim(PP, vanilla=True)
case('setting: hidden with the extras off (two rows: DOWN DOWN is the first again)', v4 == v0)
def with_cfg(cfg, fn):
    """fn(store) with a store holding only this CG100P.CFG (an off also saves the open
    app, and the next start in that store would open it, not HOME)"""
    with tempfile.TemporaryDirectory() as st:
        open(os.path.join(st, 'CG100P.CFG'), 'wb').write(cfg)
        return fn(st)


with tempfile.TemporaryDirectory() as st:
    sim(PP + ' UP OK OK', extra={'SIM_STORE': st})
    cfg_off = open(os.path.join(st, 'CG100P.CFG'), 'rb').read()
_, err = with_cfg(cfg_off, lambda st: sim(PP + ' UP', extra={'SIM_STORE': st, 'SIM_TEXTLOG': '1'}))
kept = re.search(r'Boot Screen:.*\n(?:.*\n)*?.*\bOff\b', err) is not None
fr4, after4, err4 = with_cfg(cfg_off, lambda st: framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_PANEL': '1'}))
_, err5 = with_cfg(cfg_off, lambda st: sim(CALC + ' PAUSE=600000 PAUSE=1000 ON', extra={'SIM_STORE': st, 'SIM_PAUSELOG': '1'}))
_, err6 = with_cfg(cfg_off, lambda st: sim('PAUSE=100', extra={'SIM_STORE': st, 'SIM_POWERON': '1'}))
th4, _, err7 = with_cfg(cfg_off, lambda st: framedir(CALC + ' SHIFT AC ON', {'SIM_STORE': st, 'SIM_THEME': '1'}))


def on_again(st):
    sim(PP + ' UP OK DOWN OK', extra={'SIM_STORE': st})
    return sim(CALC + ' SHIFT AC ON', extra={'SIM_STORE': st}), open(os.path.join(st, 'CG100P.CFG'), 'rb').read()


(_, err8), cfg = with_cfg(cfg_off, on_again)
case('setting: Off is kept (CG100P.CFG)', kept)
f4 = frames(err4)
case('setting: Off: SHIFT AC is the OS\'s off with its message over the screen (PowerOff(1)), no picture',
     'OFF played' not in err4 and re.search(r'OS PowerOff\(1\): its screen [1-9]\d* of', err4) is not None
     and [f[1] for f in f4][:2] == ['os-message', 'os-off'], [f[1] for f in f4][:4])
cw = [n for n, (wh, b) in fr4.items() if wh == 'cg-wake']
case('setting: Off: the moment PowerOff returns, the screen is put back (no boot)',
     cw and fr4[cw[0]][1] == shifted and 'BOOT' not in err4 and after4 == before)
case('setting: Off: Auto Power Off the same: no picture, no boot', 'POWER OFF' in err5 and 'OFF played' not in err5
     and 'BOOT' not in err5)
case('setting: Off: no boot at power-on either ("Start in CG100+")', 'BOOT' not in err6)
cw7 = [n for n, (wh, b) in th4.items() if wh == 'cg-wake']
case('setting: Off, in a theme (Dark): the screen put back is as the theme shows it (not white)',
     cw7 and th4[cw7[0]][1] == themed)
case('setting: On again: the picture is back', 'OFF played' in err8 and 'BOOT played' in err8)
# an older CG100P.CFG (before SI_BOOTSCREEN: one value fewer) loads, with Boot Screen On
magic, version, count, full, bl, grid = struct.unpack_from('<IBBBBi', cfg, 0)
vals = bytearray(cfg[12:12 + 80])
vals[count - 1] = 0
old = bytearray(struct.pack('<IBBBBi', magic, version, count - 1, full, bl, grid) + bytes(vals))
s = 0x5a
for byte in old:
    s = (s * 31 + byte) & 0xffffffff
old += struct.pack('<I', s)
with tempfile.TemporaryDirectory() as st:
    open(os.path.join(st, 'CG100P.CFG'), 'wb').write(bytes(old))
    _, err = sim(PP + ' UP', extra={'SIM_STORE': st, 'SIM_TEXTLOG': '1'})
    _, err9 = sim(CALC + ' SHIFT AC ON', extra={'SIM_STORE': st})
case('setting: a CG100P.CFG from before it loads, and Boot Screen is On',
     len(cfg) == 96 and re.search(r'Boot Screen:.*\n(?:.*\n)*?.*\bOn\b', err) is not None and 'OFF played' in err9, len(cfg))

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
case('src: keywait.c: no off message exactly when the picture played or for dead batteries; black only with Boot Screen',
     'power_off_quiet = own || off_quiet;' in kw and 'bool boot = os_boot_screen(), own = boot && !off_quiet;' in kw
     and 'if(boot) memset(gint_vram, 0, n);' in kw
     and 'os_hw_wake = boot ? os_wake_black : os_extras ? os_wake_screen : NULL;' in kw
     and 'cg_power_off_with(os_power_off_message())' in kw)

print('boot2test: passed %d of %d' % (passed, total))
