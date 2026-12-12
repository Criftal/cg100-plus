#!/usr/bin/env python3
"""BAT2: the battery level (Sayer, 8 Dec: "battery level fix"). REPORT-bat2.md.

CG100+'s status bars always showed a full battery: the icon is part of every
status-bar picture scraped from the OS. Now it shows the OS's own level.

  lib    lib/battery.c's cg_battery_addr() compiled on the host and run on the
         stock and Casio Unlocked images: UpdateBatteryState's address for 02.20
         and 02.00 only, 0 for any other version or API, and 0 when any byte of
         the function, of the ADC reader, of the battery type's getter and setter
         or of their literals differs from the stock ones; the battery type's
         RAM byte likewise.
  os     the OS itself (static, both images): BatteryIcon calls
         UpdateBatteryState and draws one of four images, which are batt.c's
         icons pixel for pixel (in the OS's palette); the key loop turns the
         calculator off with PowerOff(0) when the state is 18; the strings
         CG100+ draws are the OS's (Warning, Low Batteries!, Please Replace,
         Battery Settings ...); no MMU or TLB write anywhere UpdateBatteryState
         can reach.
  run    UpdateBatteryState in cu-loader's SH-4 interpreter, the ADC reader
         stubbed with a voltage: the state at both sides of every threshold for
         Alkaline, not set and Ni-MH; the kept state (only down between 1 and
         3, 17 and 18 stay); and the ADC reader itself on a fake ADC: two
         readings of the data register, >>6, averaged.
  icon   the simulator (SIM_BATT): every state's icon on HOME and eight apps, with
         CG100+'s extras on and off, full screen too; without SIM_BATT the old
         full icon; nothing but the icon's box changes.
  time   readings at start, every 10 s in the key waits and after ON, never on a
         key; a changed level sends only the icon's box (one rect, 247 px, no
         frame); an unchanged one sends nothing.
  warn   "Low Batteries!" / "Please Replace" (the OS's Warning box, 3 s, no key
         taken, the screen back after): once when the level first reads low,
         with CG100+'s extras on, again after ON; never with them off (the OS
         shows it only before a data link, a Reset or a storage action, which
         CG100+ does not have).
  dead   18: the save, then the OS's off without its message (PowerOff(0)),
         again after ON while still dead.
  sys    System > Battery Settings as on the real OS (emulator frames in
         tests/bat2_ref/, 0 pixels apart): the System Manager row, the page, the
         popup (bar on each row, either type checked), the OS's question (OK or
         Cancel); OK sets the type, Cancel, BACK and the popup's BACK do not.
  src    keywait.c, theme.c and main.c are wired to it.
    python3 tests/bat2test.py [-v]"""
import ctypes
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
CU = os.path.expanduser('~/dev/cu-loader')
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(CU, 'tests'))
VERB = '-v' in sys.argv
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB:
        print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)[:400]))


V = {
    '02.20': dict(
        stock=os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin'),
        cu=os.path.join(CU, 'build/os-2.20-cu-876.bin'),
        api=3, update=0x8029CC2C, adc=0x8029381A, getter=0x8029CD3A, setter=0x8029CD18,
        type_ram=0x8C0B11BA, state_ram=0x8C0788C2, ext=0x8029434C, icon=0x80396DA8,
        keyloop=0x8029CBDC, keyloop_off=0x8029CC1C, poweroff=0x80306F50,
        parts=[(0x8029CC2C, 0x114), (0x802937EE, 0x17A), (0x8029CEF4, 8), (0x80293F9A, 8), (0x80293FDC, 4)]),
    '02.00': dict(
        stock=os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'),
        cu=os.path.join(CU, 'build/os-2.00-cu-875.bin'),
        api=2, update=0x80238F68, adc=0x8022FB9E, getter=0x80239076, setter=0x80239054,
        type_ram=0x8C0AFCDA, state_ram=0x8C0773E2, ext=0x80230690, icon=0x8033207C,
        keyloop=None, keyloop_off=None, poweroff=0x802A2428,
        parts=[(0x80238F68, 0x114), (0x8022FB72, 0x17A), (0x80239230, 8), (0x802302DE, 8), (0x80230320, 4)]),
}
ICON_IMG = [0x80717EB8 + 133 * n for n in range(4)]      # 02.20: 3, 2, 1, low
MMUCR = 0xFF000010

have = all(os.path.exists(v['stock']) for v in V.values())
case('stock OS images (cu-loader testdata)', have, 'missing under %s/testdata/os' % CU)

# --- lib -------------------------------------------------------------------------------------------
tmp = tempfile.mkdtemp(prefix='bat2')
so = os.path.join(tmp, 'battery.so')
r = subprocess.run(['gcc', '-shared', '-fPIC', '-O1', '-Wall', '-Werror', '-DCG_BATTERY_HOST',
                    '-I', os.path.join(ROOT, 'lib'), os.path.join(ROOT, 'lib', 'battery.c'), '-o', so],
                   capture_output=True, text=True)
case('lib: battery.c builds on the host (-Wall -Werror)', r.returncode == 0, r.stderr[-300:])
lib = None
if r.returncode == 0:
    lib = ctypes.CDLL(so)
    for f in (lib.cg_battery_addr, lib.cg_battery_type_addr):
        f.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
        f.restype = ctypes.c_uint32


def find(version, api, data, what='addr'):
    f = lib.cg_battery_addr if what == 'addr' else lib.cg_battery_type_addr
    return f(version.encode() if version is not None else None, api, bytes(data))


if have and lib:
    for name, v in V.items():
        img = open(v['stock'], 'rb').read()
        ver = img[0x20020:0x2002A].decode()
        case('lib %s: the image says %s' % (name, ver), ver == name + '.0000', ver)
        case('lib %s stock: UpdateBatteryState at 0x%08X' % (name, v['update']), find(ver, v['api'], img) == v['update'],
             hex(find(ver, v['api'], img)))
        case('lib %s stock: the battery type byte at 0x%08X' % (name, v['type_ram']),
             find(ver, v['api'], img, 'type') == v['type_ram'])
        # the type byte's address is the getter's and the setter's literal (not just trusted)
        lit = int.from_bytes(img[v['parts'][2][0] - 0x80000000:][:4], 'big')
        case('lib %s: ... which is the literal the OS\'s getter and setter use' % name, lit == v['type_ram'], hex(lit))
        if os.path.exists(v['cu']):
            cu = open(v['cu'], 'rb').read()
            case('lib %s Casio Unlocked image (what the calculators run): found' % name,
                 find(ver, v['api'], cu) == v['update'])
        else:
            case('lib %s Casio Unlocked image' % name, False, 'run cu-loader ./build.sh first: %s' % v['cu'])
        case('lib %s: any other CASIOWIN API -> refused' % name,
             all(find(ver, a, img) == 0 and find(ver, a, img, 'type') == 0 for a in range(5) if a != v['api']))
        bad = []
        for a, n in v['parts']:
            for k in sorted({0, 1, n // 2, n - 1}):
                mod = bytearray(img)
                mod[a - 0x80000000 + k] ^= 0x01
                if find(ver, v['api'], mod) != 0 or find(ver, v['api'], mod, 'type') != 0:
                    bad.append('0x%08X+%d' % (a, k))
        case('lib %s: one changed bit in any part (5 parts, 4 places each) -> refused' % name, not bad, bad)
        edge = []
        for a, n in v['parts'][:2]:
            for k in (-1, n):
                mod = bytearray(img)
                mod[a - 0x80000000 + k] ^= 0xFF
                if find(ver, v['api'], mod) != v['update']:
                    edge.append('0x%08X%+d' % (a, k))
        case('lib %s: a byte just outside the two functions does not matter (the ranges are exact)' % name, not edge, edge)
    i20 = open(V['02.20']['stock'], 'rb').read()
    i00 = open(V['02.00']['stock'], 'rb').read()
    case('lib: 02.20 name and API on the 02.00 image -> refused', find('02.20.0000', 3, i00) == 0)
    case('lib: 02.00 name and API on the 02.20 image -> refused', find('02.00.0000', 2, i20) == 0)
    for ver in ('02.10.0000', '01.00.0000', '02.21.0000', '03.00.0000'):
        case('lib: OS %s -> refused (the pictures\' full icon stays)' % ver, all(find(ver, a, i20) == 0 for a in range(5)))
    case('lib: no version -> refused', find(None, 3, i20) == 0)

# --- os: static -------------------------------------------------------------------------------------
from pwr1os import Image, walk, literals, mnemonics  # noqa: E402

imgs = {}
if have:
    for name, v in V.items():
        try:
            imgs[name] = Image(name, v['stock'])
        except Exception as e:  # noqa: BLE001
            case('os %s: disassembly (toolchain objdump)' % name, False, e)


def calls(img, f):
    c, t, u, s = walk(img, f)
    return set(c) | set(t), u, s


def batt_c_icons():
    src = open(os.path.join(ROOT, 'cgos', 'src', 'batt.c')).read()
    body = src[src.index('icon_rows[4][19][14]'):]
    rows = re.findall(r'"([.WYR]{13})"', body)[:76]
    col = {'W': 0xFFFF, 'Y': 0xFFE0, 'R': 0xF800, '.': 0x0000}
    return [[[col[ch] for ch in rows[19 * i + r]] for r in range(19)] for i in range(4)]


ICONS = batt_c_icons()
case('batt.c: four icons of 19 rows of 13 pixels', len(ICONS) == 4 and all(len(i) == 19 for i in ICONS))


def os_icon(img, a, pal):
    o = a - 0x80000000
    out = []
    for r in range(19):
        row = []
        for c in range(13):
            k = 14 * r + c
            b = img.data[o + k // 2]
            row.append(pal[(b >> 4) if k % 2 == 0 else (b & 15)])
        out.append(row)
    return out


for name, img in imgs.items():
    v = V[name]
    cs, unk, body = calls(img, v['icon'])
    case('os %s: BatteryIcon (0x%08X) calls UpdateBatteryState' % (name, v['icon']), v['update'] in cs)
    lits = set(literals(img, body))
    pal = [int.from_bytes(img.data[0x3EC120 + 2 * i:][:2], 'big') for i in range(8)]
    # the four pictures BatteryIcon draws: in 02.20 at ICON_IMG; in 02.00 the same bytes somewhere
    if name == '02.20':
        addrs = ICON_IMG
        case('os 02.20: BatteryIcon uses the four pictures (0x80717EB8 + 133 n)', all(a in lits for a in addrs),
             [hex(a) for a in addrs if a not in lits])
        case('os 02.20: its palette (0x803EC120): 0 black, 4 red, 6 yellow, 7 white',
             (pal[0], pal[4], pal[6], pal[7]) == (0, 0xF800, 0xFFE0, 0xFFFF), [hex(p) for p in pal])
        for i, what in enumerate(('3 (full)', '2', '1', '17 and 18 (low batteries)')):
            case('os 02.20: icon %s is batt.c\'s, pixel for pixel' % what, os_icon(img, addrs[i], pal) == ICONS[i])
    else:
        blobs = [imgs['02.20'].data[a - 0x80000000:][:133] for a in ICON_IMG] if '02.20' in imgs else []
        found = [img.data.find(b) for b in blobs]
        case('os 02.00: the same four pictures, and BatteryIcon uses them',
             blobs and all(f > 0 and 0x80000000 + f in lits for f in found), [hex(f) for f in found])
    # the key loop's dead-battery off
    if v['keyloop']:
        cs2, _, _ = calls(img, v['keyloop'])
        i = img.ins.get(v['keyloop_off'])
        slot = img.ins.get(v['keyloop_off'] + 4)
        case('os %s: the key loop\'s check (0x%08X) calls PowerOff with r4 = 0 (no message)' % (name, v['keyloop']),
             v['poweroff'] in cs2 and i and i[3] == v['poweroff'] and slot and slot[2] == '#0,r4', (i, slot))
    # the setter writes 1 or 2, else 0, to the type byte and to its copy at 0xFD8017C8
    sc, _, sb = calls(img, v['setter'])
    sl = set(literals(img, sb))
    copy = [f for f in sc if 0xFD8017C8 in literals(img, walk(img, f)[3])]
    case('os %s: the setter writes the type byte and calls the copy\'s setter (0xFD8017C8)' % name,
         v['type_ram'] in sl and copy, (hex(v['type_ram']), [hex(c) for c in sc]))
    # MMU: nothing UpdateBatteryState can reach writes MMUCR or the TLB
    seen, front = {v['update']}, [v['update']]
    for _ in range(6):
        nxt = []
        for f in front:
            if not 0x80000000 <= f < 0x80600000:
                continue
            c, u, s = calls(img, f)
            for k in c:
                if k not in seen:
                    seen.add(k)
                    nxt.append(k)
        front = nxt
    mm = [f for f in seen if 0x80000000 <= f < 0x80600000 and
          (MMUCR in literals(img, walk(img, f)[3]) or 'ldtlb' in mnemonics(img, walk(img, f)[3]))]
    case('os %s: UpdateBatteryState reaches %d functions, none writes MMUCR or the TLB' % (name, len(seen)),
         not mm and len(seen) >= 4, [hex(f) for f in mm])
    _, unk2, _ = calls(img, v['update'])
    case('os %s: UpdateBatteryState calls nothing through a computed register' % name, not unk2, unk2)

# the strings CG100+ draws are the OS's (English table, 02.20)
if '02.20' in imgs:
    d = imgs['02.20'].data

    def sid(i):
        o = int.from_bytes(d[0x19CB08 + 4 * i:][:4], 'big') + 0x1A0DE4
        return d[o:d.index(b'\0', o)].decode('latin-1')
    want = {0x11A: 'Warning', 0x118: 'Low Batteries!', 0x119: 'Please Replace', 0x7F7: 'Battery Settings',
            0x7F8: 'Alkaline batteries', 0x7F9: 'Ni-MH', 0x7FA: 'Battery capacity detection',
            0x7FB: 'depends on battery type. OK?'}
    got = {k: sid(k) for k in want}
    case('os 02.20: the strings are the OS\'s (%s)' % ', '.join(want.values()), got == want, got)
    src = open(os.path.join(ROOT, 'cgos', 'src', 'batt.c')).read() + open(os.path.join(ROOT, 'cgos', 'src', 'sysapp.c')).read()
    case('src: CG100+ draws those same strings', all('"%s"' % s in src for s in want.values()))

# --- run: UpdateBatteryState in the SH-4 interpreter ----------------------------------------------
try:
    from sh4 import Cpu, Stop  # noqa: E402
except Exception as e:  # noqa: BLE001
    Cpu = None
    case('run: cu-loader tests/sh4.py', False, e)


class IoCpu(Cpu if Cpu else object):
    def __init__(self, image):
        super().__init__(image)
        self.areas = [(0xA4000000, bytearray(0x01000000)), (0xFD800000, bytearray(0x10000))]

    def _where(self, a, n):
        a &= 0xFFFFFFFF
        for base, buf in self.areas:
            if base <= a and a + n <= base + len(buf):
                return buf, a - base, True
        return super()._where(a, n)


def model(t, v):
    th = (465, 447, 429, 402) if t == 2 else (475, 429, 383, 347)
    return 3 if v > th[0] else 2 if v > th[1] else 1 if v > th[2] else 17 if v > th[3] else 18


def update(name, typ, volt, old=3):
    v = V[name]
    cpu = IoCpu(open(v['stock'], 'rb').read())

    def adc(c):
        c.r[0] = volt
    cpu.traps[v['adc']] = adc
    cpu.traps[v['ext']] = lambda c: c.r.__setitem__(0, 0)
    cpu.wr(v['type_ram'], 1, typ)
    cpu.wr(v['state_ram'], 1, old)
    cpu.max_steps = 10000
    r0 = cpu.call(v['update'], (), sp=0x8C0F0000, ret=0x8CF00000) & 0xFF
    return r0, cpu.rd(v['state_ram'], 1)


for name in (imgs if Cpu else ()):
    for typ, tname in ((1, 'Alkaline'), (0, 'not set'), (2, 'Ni-MH')):
        th = (465, 447, 429, 402) if typ == 2 else (475, 429, 383, 347)
        volts = sorted({x + d for x in th for d in (-1, 0, 1)} | {0, 300, 600, 1023})
        bad = [(x, update(name, typ, x)[0], model(typ, x)) for x in volts if update(name, typ, x)[0] != model(typ, x)]
        case('run %s: %s: the state at both sides of every threshold (%s; %d voltages)' % (
            name, tname, ', '.join('>%d' % t for t in th), len(volts)), not bad, bad)
    kept = [((o, n), update(name, 1, x, o)) for o, n, x in
            ((2, 3, 500), (1, 3, 500), (1, 2, 450), (3, 2, 450), (2, 1, 400), (17, 3, 500), (17, 1, 400),
             (17, 18, 300), (18, 17, 360), (18, 3, 500), (1, 17, 360))]
    exp = {(2, 3): 2, (1, 3): 1, (1, 2): 1, (3, 2): 2, (2, 1): 1, (17, 3): 17, (17, 1): 17,
           (17, 18): 18, (18, 17): 18, (18, 3): 18, (1, 17): 17}
    bad = [(k, g) for k, g in kept if g != (exp[k], exp[k])]
    case('run %s: the kept state: only down between 1 and 3; low (17) and dead (18) stay until the OS resets it' % name,
         not bad, bad)

# the ADC reader on a fake ADC (02.20)
if Cpu and '02.20' in imgs:
    v = V['02.20']
    reads = []

    class AdcCpu(IoCpu):
        def rd(self, a, n):
            if 0xA4610080 <= (a & 0xFFFFFFFF) < 0xA4610090:
                reads.append(a & 0xFFFFFFFF)
            return super().rd(a, n)
    cpu = AdcCpu(open(v['stock'], 'rb').read())
    cpu.traps[0x802948FA] = lambda c: c.r.__setitem__(0, 0)        # the delay
    cpu.wr(0x8C0AFCF8, 1, 1)                                        # the OS's ADC flag (0x803074B4): free
    cpu.wr(0xA4610084, 2, 431 << 6)
    cpu.max_steps = 100000
    r0 = cpu.call(v['adc'], (1,), sp=0x8C0F0000, ret=0x8CF00000)
    case('run 02.20: the ADC reader returns the data register >> 6 (431)', r0 == 431, r0)
    case('run 02.20: ... read twice from channel 1\'s data register (0xA4610084)', reads.count(0xA4610084) == 2,
         [hex(x) for x in reads])
    cpu2 = AdcCpu(open(v['stock'], 'rb').read())
    cpu2.traps[0x802948FA] = lambda c: c.r.__setitem__(0, 0)
    cpu2.wr(0x8C0AFCF8, 1, 1)
    seq = iter([430 << 6, 433 << 6])
    orig = cpu2.rd

    def rd2(a, n, orig=orig):
        if (a & 0xFFFFFFFF) == 0xA4610084:
            cpu2.wr(0xA4610084, 2, next(seq, 433 << 6))
        return orig(a, n)
    cpu2.rd = rd2
    cpu2.max_steps = 100000
    r1 = cpu2.call(v['adc'], (1,), sp=0x8C0F0000, ret=0x8CF00000)
    case('run 02.20: ... the two readings averaged (430 and 433 -> 431: (a + b) >> 1)', r1 == 431, r1)


# --- the simulator ------------------------------------------------------------------------------------
def sim(keys, app='os', extra=None, vanilla=False):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_PAUSELOG='1', SIM_TEXTLOG='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_COST', 'SIM_FULL', 'SIM_BATT', 'SIM_BATT_TYPE', 'SIM_BATT_EXT',
              'SIM_HOLDSHOT', 'SIM_THEME', 'SIM_DIM_S', 'SIM_OFF_S'):
        env.pop(k, None)
    if vanilla:
        env['SIM_VANILLA'] = '1'
    env.update(extra or {})
    p = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return p.stdout, p.stderr.decode('latin-1')


def ppm(b):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', b)
    return (int(m.group(1)), int(m.group(2)), b[m.end():]) if m else (0, 0, b'')


def rgb565(c):
    return ((c >> 11) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3)


def box(out, x0=2, y0=1):
    w, h, d = ppm(out)
    return [[tuple(d[3 * (w * (y0 + r) + x0 + c):][:3]) for c in range(13)] for r in range(19)]


def icon_rgb(i):
    return [[rgb565(c) for c in row] for row in ICONS[i]]


def outside(a, b):
    """pixels that differ outside the icon's box"""
    w, h, da = ppm(a)
    _, _, db = ppm(b)
    n = 0
    for y in range(h):
        for x in range(w):
            if 2 <= x < 15 and 1 <= y < 20:
                continue
            if da[3 * (w * y + x):][:3] != db[3 * (w * y + x):][:3]:
                n += 1
    return n


def events(err, what):
    return [int(x) for x in re.findall(r'^%s at (\d+)' % re.escape(what), err, re.M)]


STATES = ((3, 0), (2, 1), (1, 2), (17, 3), (18, 3))
SCREENS = (('HOME', '', 'os'), ('Calculate', '1 PLUS 2', 'calc'), ('Equation', '', 'equation'),
           ('Distribution', '', 'dist'), ('Statistics', '', 'stat'), ('Graph&Table', '', 'gt'),
           ('Inequality', '', 'numineq'), ('Recursion', '', 'recur'), ('System', '', 'sys'))
for vanilla in (True, False):
    tag = 'Casio only' if vanilla else 'with CG100+\'s extras'
    for sname, keys, app in SCREENS:
        plain, _ = sim(keys, app, vanilla=vanilla)
        case('icon %s, %s: no SIM_BATT: the full icon as before' % (sname, tag), box(plain) == icon_rgb(0))
        bad, moved = [], []
        for lv, i in STATES:
            out, _ = sim(keys, app, {'SIM_BATT': str(lv)}, vanilla=vanilla)
            if box(out) != icon_rgb(i):
                bad.append(lv)
            if outside(out, plain):
                moved.append(lv)
        case('icon %s, %s: states 3, 2, 1, 17, 18 show the OS\'s icons' % (sname, tag), not bad, bad)
        case('icon %s, %s: ... and nothing else on the screen changes' % (sname, tag), not moved, moved)
w, h, _ = ppm(sim('', 'calc', {'SIM_FULL': '1', 'SIM_BATT': '17'})[0])
out, _ = sim('', 'calc', {'SIM_FULL': '1', 'SIM_BATT': '17'})
case('icon Full Screen: the low icon at the frame\'s (2, 1) of the panel (%dx%d)' % (w, h), box(out) == icon_rgb(3))
a, _ = sim('', 'calc', {'SIM_THEME': 'dark', 'SIM_BATT': '3'})
b, _ = sim('', 'calc', {'SIM_THEME': 'dark', 'SIM_BATT': '17'})
case('icon in a theme: the low icon is drawn (the box differs), nothing else does',
     box(a) != box(b) and outside(a, b) == 0)

# --- time ----------------------------------------------------------------------------------------
_, err = sim('PAUSE=35000', 'os', {'SIM_BATT': '3'})
case('time: readings at start and every 10 s while idle (0, 10000, 20000, 30000)',
     events(err, 'BATT 3') == [0, 10000, 20000, 30000], events(err, 'BATT 3'))
m = re.findall(r'^PAUSE 35000 wakes (\d+) frames (\d+) rects (\d+)', err, re.M)
case('time: an unchanged level draws nothing (no frame, no rect)', m and m[-1][1:] == ('0', '0'), m)
_, err = sim(' '.join(['1', 'PLUS'] * 15), 'calc', {'SIM_BATT': '3'})
case('time: 30 keys with no pause: one reading (at start), none on a key', events(err, 'BATT 3') == [0],
     events(err, 'BATT 3'))
_, err = sim('PAUSE=10500', 'os', {'SIM_BATT': '3,2'})
m = re.findall(r'^PAUSE 10500 wakes (\d+) frames (\d+) rects (\d+) rectpx (\d+)', err, re.M)
case('time: a change (3 -> 2) sends only the icon\'s box: no frame, one rect of 13 x 19', m and m[-1][1:] == ('0', '1', '247'), m)
out, _ = sim('PAUSE=10500', 'os', {'SIM_BATT': '3,2'})
case('time: ... and the screen shows 2 after it', box(out) == icon_rgb(1))
_, err = sim('PAUSE=15000 SHIFT AC ON PAUSE=100', 'os', {'SIM_BATT': '3,2,1'})
case('time: after ON a reading at once (start, 10 s, ON)', events(err, 'BATT 2')[:1] == [10000] and
     len(re.findall(r'^BATT 1 at', err, re.M)) == 1, re.findall(r'^BATT.*', err, re.M))

# --- warn ----------------------------------------------------------------------------------------
_, err = sim('PAUSE=10500', 'os', {'SIM_BATT': '3,17'})
case('warn: low (17) read: "Low Batteries!" / "Please Replace" in the Warning box',
     all(s in err for s in ('TEXT 157 45 Warning', 'TEXT 43 76 Low Batteries!', 'TEXT 43 94 Please Replace')), err[-400:])
case('warn: held 3 s (as the OS: 3000 x 1 ms)', events(err, 'HOLD 3000') == [10000], events(err, 'HOLD 3000'))
_, err = sim('PAUSE=40000', 'os', {'SIM_BATT': '3,17'})
case('warn: once: 17 read again at 20, 30, 40 s: no second warning', len(events(err, 'HOLD 3000')) == 1,
     events(err, 'HOLD 3000'))
_, err = sim('PAUSE=10500', 'os', {'SIM_BATT': '3,17'}, vanilla=True)
case('warn: Casio only (extras off): none, as on the OS', 'HOLD' not in err and 'Low Batteries' not in err)
_, err = sim('PAUSE=10500 SHIFT AC ON PAUSE=100', 'os', {'SIM_BATT': '3,17'})
case('warn: after ON (the OS resets its state at the off), once more', len(events(err, 'HOLD 3000')) == 2,
     events(err, 'HOLD 3000'))
a, _ = sim('1 PLUS 2 PAUSE=10500', 'calc', {'SIM_BATT': '3,17'})
b, _ = sim('1 PLUS 2 PAUSE=10500', 'calc', {'SIM_BATT': '17'})
case('warn: after it the screen is as it was (Calculate, the input line)', a == b)
a, _ = sim('PAUSE=10500 2', 'os', {'SIM_BATT': '3,17'})
b, _ = sim('PAUSE=10500 2', 'os', {'SIM_BATT': '17'})
case('warn: a key after it works as before (HOME: 2 opens the app)', a == b)
shot, _ = sim('1 PAUSE=10500', 'calc', {'SIM_BATT': '3,17', 'SIM_HOLDSHOT': '1'})
under, _ = sim('1', 'calc', {'SIM_BATT': '17'})
w, h, d = ppm(shot)
_, _, du = ppm(under)
dark = sum(1 for x in range(0, 30) if d[3 * (w * 150 + x)] < 100)
case('warn: the picture held: the screen dimmed under the box (as the OS\'s Warning)', 10 <= dark <= 20, dark)
case('warn: the status bar stays (the low icon in it)', box(shot) == icon_rgb(3) and d[:3 * w * 23] == du[:3 * w * 23])

# --- dead ----------------------------------------------------------------------------------------
with tempfile.TemporaryDirectory() as st:
    _, err = sim('1 PLUS 2 EXE PAUSE=10500', 'calc', {'SIM_BATT': '3,18', 'SIM_STORE': st})
    saved = len(os.listdir(st))
case('dead: 18: off without the off message (PowerOff(0)) after the warning',
     events(err, 'POWER OFF (batteries)') == [13000], re.findall(r'^(?:POWER|HOLD|BATT).*', err, re.M))
case('dead: ... the save first', saved > 0, saved)
_, err = sim('PAUSE=10500', 'os', {'SIM_BATT': '3,18'}, vanilla=True)
case('dead: Casio only: off at once, no warning (as the OS\'s key loop)',
     events(err, 'POWER OFF (batteries)') == [10000] and 'HOLD' not in err, re.findall(r'^(?:POWER|HOLD).*', err, re.M))
_, err = sim('PAUSE=10500 ON PAUSE=100 ON', 'os', {'SIM_BATT': '3,18'}, vanilla=True)
case('dead: ON while still dead: off again, each time', len(events(err, 'POWER OFF (batteries)')) == 3,
     re.findall(r'^POWER.*', err, re.M))
_, err = sim('PAUSE=10500 ON PAUSE=100', 'os', {'SIM_BATT': '3,18,3'}, vanilla=True)
case('dead: new batteries: ON and it stays on', len(events(err, 'POWER OFF (batteries)')) == 1 and
     events(err, 'POWER ON') == [10000], re.findall(r'^POWER.*', err, re.M))
_, err = sim('PAUSE=10500 ON', 'os', {'SIM_BATT': '3,17'}, vanilla=True)
case('dead: low (17) does not turn it off', 'POWER OFF' not in err)


# --- sys: System > Battery Settings ----------------------------------------------------------------
def far(out, png):
    from PIL import Image as PI
    w, h, d = ppm(out)
    im = PI.open(os.path.join(HERE, 'bat2_ref', png + '.png')).convert('RGB')
    if im.size != (w, h):
        return 10 ** 6
    ref = im.tobytes()
    return sum(1 for i in range(0, len(d), 3)
               if abs(d[i] - ref[i]) + abs(d[i + 1] - ref[i + 1]) + abs(d[i + 2] - ref[i + 2]) > 48)


P = 'DOWN DOWN DOWN DOWN DOWN DOWN OK'
for what, keys, ref in (('System Manager, Battery Settings selected', 'DOWN DOWN DOWN DOWN DOWN DOWN', 'sysmenu_battery'),
                        ('the page (Alkaline batteries)', P, 'bat_page'),
                        ('the popup: Alkaline checked, the bar on it', P + ' OK', 'bat_popup'),
                        ('the popup, the bar on Ni-MH (the rule under the title)', P + ' OK DOWN', 'bat_popup_row2'),
                        ('the question, OK selected', P + ' OK OK', 'bat_confirm'),
                        ('the question, Cancel selected', P + ' OK OK DOWN', 'bat_confirm_cancel'),
                        ('Ni-MH set: the page', P + ' OK 2 OK', 'bat_page_nimh'),
                        ('Ni-MH set: the popup, Ni-MH checked, the bar on row 1', P + ' OK 2 OK OK', 'bat_popup_nimh')):
    out, _ = sim(keys, 'sys', vanilla=True)
    n = far(out, ref)
    case('sys: %s (as the real OS: %d pixels apart)' % (what, n), n == 0)
_, err = sim(P + ' OK 2 OK', 'sys', vanilla=True)
case('sys: OK on the question sets Ni-MH (the OS\'s byte: 2)', 'BATTERY TYPE 2' in err)
_, err = sim(P + ' OK 1 OK', 'sys', vanilla=True)
case('sys: Alkaline picked again (the same type): still asked, then set (1)', 'BATTERY TYPE 1' in err)
for what, keys in (('Cancel', ' OK 2 2'), ('BACK on the question', ' OK 2 BACK'), ('BACK in the popup', ' OK BACK'),
                   ('DOWN then OK (Cancel)', ' OK 2 DOWN OK')):
    out, err = sim(P + keys, 'sys', vanilla=True)
    case('sys: %s changes nothing (the page as before)' % what, 'BATTERY TYPE' not in err and far(out, 'bat_page') == 0)
a, _ = sim(P + ' OK DOWN OK OK', 'sys', vanilla=True)
b, _ = sim(P + ' OK 2 OK', 'sys', vanilla=True)
case('sys: DOWN OK in the popup is 2', a == b)
out, _ = sim(P, 'sys', {'SIM_BATT_TYPE': '2'}, vanilla=True)
case('sys: the OS set to Ni-MH before CG100+ started: the page shows it', far(out, 'bat_page_nimh') == 0)
out, _ = sim(P, 'sys', {'SIM_BATT_TYPE': '0'}, vanilla=True)
case('sys: never set (0): Alkaline batteries, as the OS shows it', far(out, 'bat_page') == 0)
out, _ = sim('TAN ' + P, 'os', vanilla=True)
case('sys: from HOME as a student: TAN (System), 6 DOWN, OK is Battery Settings', far(out, 'bat_page') == 0)
out, _ = sim(P + ' BACK', 'sys', vanilla=True)
case('sys: BACK on the page: System Manager again', far(out, 'sysmenu_battery') == 0)
out, _ = sim(P, 'sys', {'SIM_BATT': '17'}, vanilla=True)
case('sys: the page\'s status bar has the level\'s icon too', box(out) == icon_rgb(3))

# --- src -------------------------------------------------------------------------------------------
kw = open(os.path.join(ROOT, 'cgos', 'src', 'keywait.c')).read()
th = open(os.path.join(ROOT, 'cgos', 'src', 'theme.c')).read()
mn = open(os.path.join(ROOT, 'cgos', 'src', 'main.c')).read()
case('src: keywait.c: the idle steps read the battery, and the dead off is PowerOff(0)',
     'batt_step();' in kw and 'batt_next()' in kw and 'cg_power_off_with(os_power_off_message())' in kw
     and 'power_off_quiet = os_extras || off_quiet;' in kw and 'batt_after_on();' in kw)     # BOOT2: the message via os_power_off_message(); BOOT3: never with the extras
case('src: theme.c: every frame and every rect sent puts the icon in',
     th.count('batt_frame();') >= 2 and th.index('batt_frame();') < th.index('if(!theme_cur) { __real_dupdate(); return; }'))
case('src: main.c reads the level before the first screen', mn.index('batt_start();') < mn.index('home_run()'))

print('bat2test: passed %d of %d' % (passed, total))
