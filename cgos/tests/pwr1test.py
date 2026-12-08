#!/usr/bin/env python3
"""PWR1: SHIFT+AC and Auto Power Off really power the calculator off.

On the calculator CG100+ now calls the OS's own PowerOff (lib/power.c) through a
world switch; the simulator cannot run the OS, so most of this test looks at the
stock OS images themselves (cu-loader's testdata, as examtest does):
  lib    lib/power.c's cg_power_off_addr() compiled on the host and run on the
         stock and the Casio Unlocked images: the right address for 02.20 and
         02.00 only, 0 for any other version or API, and 0 when any byte of the
         function differs from the stock one.
  sites  what the OS's own SHIFT+AC (GetKey), Auto Power Off (key loop) and HOME
         call: that same address, with r4 = 1, as lib/power.c calls it.
  body   PowerOff's own code (static): panel off, the sleep step (sleep with
         STBCR = 0), the ON check, panel on, return; the only MMU writes its
         calls can reach on that path are the ones BFile_Open already reaches
         (CG100+ calls BFile_Open on every save).
  run    PowerOff(1) itself run in cu-loader's SH-4 interpreter (every function
         it calls stubbed and recorded): off message, panel off, sleep until the
         ON check says ON, panel on, back to the caller with r8-r14 and r15 as
         they were; with the "battery" check set it takes the OS's deep branch.
  sim    the simulator's off (stands in for the OS's): dark until ON, the screen
         back after it, Auto Power Off the same way, the save before the off.
  src    keywait.c tries cg_power_off() first and keeps the old off only as the
         fallback.
"""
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
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)))


# Per OS version: what this test expects. Every address here is also checked
# against the image below, never just trusted.
V = {
    '02.20': dict(
        stock=os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin'),
        cu=os.path.join(CU, 'build/os-2.20-cu-876.bin'),
        api=3, poweroff=0x80306F50,
        sites={'SHIFT+AC (GetKey)': 0x8022D2CE, 'Auto Power Off (key loop)': 0x8029C5EE, 'HOME': 0x803A4A12},
        message=0x8030753E, lcd_off=0x8030746A, sleep=0x80306C64, on_check=0x802943A6, lcd_on=0x80307420,
        battery=0x8029CBCC, deep=0x80306E98, diag=0x801B720C, bfile_open=0x803985FC,
        stbcr=0xA4150020),
    '02.00': dict(
        stock=os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'),
        cu=os.path.join(CU, 'build/os-2.00-cu-875.bin'),
        api=2, poweroff=0x802A2428,
        sites={'SHIFT+AC (GetKey)': 0x801D27E6, 'Auto Power Off (key loop)': 0x8023892A, 'HOME': 0x8033FA14},
        message=0x802A29F2, lcd_off=0x802A291E, sleep=0x802A213C, on_check=0x802306EA, lcd_on=0x802A28D4,
        battery=0x80238F08, deep=0x802A2370, diag=0x8015DBA8, bfile_open=0x803338D0,
        stbcr=0xA4150020),
}
MMUCR = 0xFF000010

have = os.path.exists(V['02.20']['stock']) and os.path.exists(V['02.00']['stock'])
case('stock OS images (cu-loader testdata)', have, 'missing under %s/testdata/os' % CU)

# --- lib: cg_power_off_addr() on the host ---------------------------------------------------
tmp = tempfile.mkdtemp(prefix='pwr1')
so = os.path.join(tmp, 'power.so')
r = subprocess.run(['gcc', '-shared', '-fPIC', '-O1', '-Wall', '-Werror', '-DCG_POWER_HOST',
                    '-I', os.path.join(ROOT, 'lib'), os.path.join(ROOT, 'lib', 'power.c'), '-o', so],
                   capture_output=True, text=True)
case('lib: power.c builds on the host (-Wall -Werror)', r.returncode == 0, r.stderr[-300:])
lib = None
if r.returncode == 0:
    lib = ctypes.CDLL(so)
    lib.cg_power_off_addr.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
    lib.cg_power_off_addr.restype = ctypes.c_uint32


def find(version, api, data):
    return lib.cg_power_off_addr(version.encode() if version is not None else None, api, bytes(data)) if lib else None


if have and lib:
    for name, v in V.items():
        img = open(v['stock'], 'rb').read()
        ver = img[0x20020:0x2002A].decode()
        case('lib %s: the image says %s' % (name, ver), ver == name + '.0000', ver)
        case('lib %s stock: PowerOff at 0x%08X' % (name, v['poweroff']), find(ver, v['api'], img) == v['poweroff'],
             hex(find(ver, v['api'], img) or 0))
        if os.path.exists(v['cu']):
            cu = open(v['cu'], 'rb').read()
            case('lib %s Casio Unlocked image (what the calculators run): found' % name,
                 find(ver, v['api'], cu) == v['poweroff'])
        else:
            case('lib %s Casio Unlocked image' % name, False, 'run cu-loader ./build.sh first: %s' % v['cu'])
        for api in (0, 1, 2, 3, 4):
            if api != v['api']:
                case('lib %s with CASIOWIN API %d: refused' % (name, api), find(ver, api, img) == 0)
        n = 0x4D0 if name == '02.20' else 0x4AC
        o = v['poweroff'] - 0x80000000
        bad = []
        for k in (0, 1, 0x40, n // 2, n - 0x60, n - 4, n - 1):        # code, middle, literal pool, last byte
            mod = bytearray(img)
            mod[o + k] ^= 0x01
            if find(ver, v['api'], mod) != 0:
                bad.append(k)
        case('lib %s: one changed bit anywhere in the function (7 places, pool included) -> refused' % name,
             not bad, 'still found with byte +%s changed' % bad)
        edge = []
        for k in (-1, n):
            mod = bytearray(img)
            mod[o + k] ^= 0xFF
            if find(ver, v['api'], mod) != v['poweroff']:
                edge.append(k)
        case('lib %s: a byte just outside the function does not matter (the range is exact)' % name, not edge, edge)
    i20 = open(V['02.20']['stock'], 'rb').read()
    i00 = open(V['02.00']['stock'], 'rb').read()
    case('lib: 02.20 name and API on the 02.00 image -> refused', find('02.20.0000', 3, i00) == 0)
    case('lib: 02.00 name and API on the 02.20 image -> refused', find('02.00.0000', 2, i20) == 0)
    for ver in ('02.10.0000', '01.00.0000', '02.21.0000', '03.00.0000'):
        case('lib: OS %s -> refused (no PowerOff known: the old off)' % ver,
             all(find(ver, a, i20) == 0 for a in range(5)))
    case('lib: no version -> refused', find(None, 3, i20) == 0)

# --- sites and body: static -------------------------------------------------------------------
from pwr1os import Image, walk, literals, mnemonics  # noqa: E402

imgs = {}
if have:
    for name, v in V.items():
        try:
            imgs[name] = Image(name, v['stock'])
        except Exception as e:  # noqa: BLE001
            case('sites %s: disassembly (toolchain objdump)' % name, False, e)


def call_at(img, site):
    """(target, r4 in the delay slot) of a jsr whose register was loaded by mov.l just before"""
    i = img.ins.get(site)
    if not i or i[1] != 'mov.l' or i[3] is None:
        return None, None
    reg = i[2].split(',')[-1]
    a = site + 2
    for _ in range(4):
        j = img.ins.get(a)
        if j and j[1] == 'jsr' and j[2] == '@' + reg:
            slot = img.ins.get(a + 2)
            m = re.match(r'#(-?\d+),r4$', slot[2]) if slot and slot[1] == 'mov' else None
            return i[3], int(m.group(1)) if m else None
        a += 2
    return i[3], None


def calls_of(img, f, skip=()):
    c, t, u, s = walk(img, f)
    return {k: v for k, v in list(c.items()) + list(t.items()) if k not in skip}, u, s


def reach(img, root, depth, skip=()):
    """functions reachable from root within depth calls (skip: callees not followed)"""
    seen, front, unknown = {root}, [root], []
    for _ in range(depth):
        nxt = []
        for f in front:
            g = f - 0x20000000 if f >= 0xA0000000 else f
            if not 0x80000000 <= g < 0x80600000:
                continue
            cs, u, s = calls_of(img, g, skip)
            unknown += [(f, a) for a, w in u]
            for k in cs:
                if k not in seen:
                    seen.add(k)
                    nxt.append(k)
        front = nxt
    return seen, unknown


def writes_mmucr(img, f):
    g = f - 0x20000000 if f >= 0xA0000000 else f
    if not 0x80000000 <= g < 0x80600000:
        return False
    c, t, u, s = walk(img, g)
    return MMUCR in literals(img, s) or 'ldtlb' in mnemonics(img, s)


for name, img in imgs.items():
    v = V[name]
    for what, site in v['sites'].items():
        tgt, r4 = call_at(img, site)
        case('sites %s: %s at 0x%08X calls 0x%08X with r4 = 1' % (name, what, site, v['poweroff']),
             tgt == v['poweroff'] and r4 == 1, 'calls %s, r4 = %s' % (hex(tgt or 0), r4))
    callers = sorted(a for a, (code, mn, ops, note) in img.ins.items() if mn == 'mov.l' and note == v['poweroff'])
    case('sites %s: PowerOff has %d callers in the OS (the three above among them)' % (name, len(callers)),
         set(v['sites'].values()) <= set(callers) and len(callers) >= 3, [hex(c) for c in callers])

    po, unk, body = calls_of(img, v['poweroff'])
    case('body %s: every call PowerOff makes is to a known address (none through a computed register)' % name,
         not unk, unk)
    order = {}
    for key in ('message', 'lcd_off', 'sleep', 'on_check', 'lcd_on', 'battery', 'deep', 'diag'):
        order[key] = min(po.get(v[key], [None]) or [None]) if v[key] in po else None
        case('body %s: calls the %s step (0x%08X)' % (name, key.replace('_', ' '), v[key]), order[key] is not None)
    if None not in order.values():
        case('body %s: in order: off message, panel off, sleep step, ON check, panel on' % name,
             order['message'] < order['lcd_off'] < order['sleep'] < order['on_check'] < order['lcd_on'], order)
    sc, su, ss = calls_of(img, v['sleep'])
    case('body %s: the sleep step sleeps (sleep, with STBCR 0x%08X = 0: sleep mode)' % (name, v['stbcr']),
         'sleep' in mnemonics(img, ss) and v['stbcr'] in literals(img, ss))
    case('body %s: PowerOff itself never writes MMUCR or the TLB' % name,
         MMUCR not in literals(img, body) and 'ldtlb' not in mnemonics(img, body))
    # Everything the normal path can reach (not the factory DIAGNOSTIC MODE, held keys at ON,
    # nor the deep branch the OS takes itself) that writes MMUCR: BFile_Open reaches it too.
    skip = (v['diag'], v['deep'])
    near, u1 = reach(img, v['poweroff'], 5, skip)
    mm = sorted(f for f in near if writes_mmucr(img, f))
    bf, u2 = reach(img, v['bfile_open'], 5)
    case('body %s: the MMU writes PowerOff\'s path can reach (%s) are all reached by BFile_Open too' % (
        name, ', '.join('0x%08X' % f for f in mm) or 'none'), set(mm) <= bf, sorted(set(mm) - bf))
    case('body %s: the call left out is the factory DIAGNOSTIC MODE screen' % name,
         b'=DIAGNOSTIC MODE=' in img.data and any(
             img.data[x - 0x80000000:x - 0x80000000 + 17] == b'=DIAGNOSTIC MODE='
             for x in literals(img, walk(img, v['diag'])[3]) if 0x80000000 <= x < 0x80000000 + len(img.data) - 17))

# --- run: PowerOff(1) in the SH-4 interpreter ---------------------------------------------------
try:
    from sh4 import Cpu, Stop  # noqa: E402
except Exception as e:  # noqa: BLE001
    Cpu = None
    case('run: cu-loader tests/sh4.py', False, e)


class IoCpu(Cpu if Cpu else object):
    """sh4.Cpu with the peripheral and on-chip RAM areas PowerOff's own code touches"""
    def __init__(self, image):
        super().__init__(image)
        self.areas = [(0xA4000000, bytearray(0x01000000)), (0xFD800000, bytearray(0x10000)),
                      (0xFE000000, bytearray(0x00400000))]

    def _where(self, a, n):
        a &= 0xFFFFFFFF
        for base, buf in self.areas:
            if base <= a and a + n <= base + len(buf):
                return buf, a - base, True
        return super()._where(a, n)


def run_poweroff(name, on_after=3, battery=False):
    v = V[name]
    img = imgs[name]
    cpu = IoCpu(open(v['stock'], 'rb').read())
    trace = []
    po, unk, body = calls_of(img, v['poweroff'])
    ons = [0]

    def stub(addr):
        def f(c):
            trace.append(addr)
            r0 = 0
            if addr == v['on_check']:
                ons[0] += 1
                r0 = 1 if ons[0] >= on_after else 0
            elif addr == v['battery']:
                r0 = 1 if battery else 0
            elif addr == v['deep']:
                raise Stop('deep')
            c.r[0] = r0
        return f
    for t in po:
        cpu.traps[t] = stub(t)
    for i in range(8, 15):
        cpu.r[i] = 0x1000 + i
    cpu.r[1] = 0
    cpu.max_steps = 200000
    sp = 0x8C0F0000
    try:
        cpu.call(v['poweroff'], (1,), sp=sp, ret=0x8CF00000)
        end = 'returned'
    except Stop as e:
        end = str(e)
    return end, trace, cpu, sp


for name in imgs if Cpu else ():
    v = V[name]
    end, tr, cpu, sp = run_poweroff(name, on_after=3)
    case('run %s: PowerOff(1) returns to its caller after ON' % name, end == 'returned', end)
    if end == 'returned':
        case('run %s: r8-r14 and the stack pointer as before (a C call, safe to return into)' % name,
             all(cpu.r[i] == 0x1000 + i for i in range(8, 15)) and cpu.r[15] == sp,
             [hex(cpu.r[i]) for i in range(8, 16)])
    seq = [k for a in tr for k in ('message', 'lcd_off', 'sleep', 'on_check', 'lcd_on') if a == v[k]]
    first = [seq.index(k) if k in seq else -1 for k in ('message', 'lcd_off', 'sleep', 'lcd_on')]
    case('run %s: off message, then panel off, then sleep, then panel on' % name,
         -1 not in first and first == sorted(first), seq)
    case('run %s: asleep until ON: 3 sleeps for ON on the 3rd look, then the panel on once' % name,
         seq.count('sleep') == 3 and seq.count('on_check') == 3 and seq.count('lcd_on') == 1, seq)
    case('run %s: no deep branch, no factory screen on a normal ON' % name,
         v['deep'] not in tr and v['diag'] not in tr)
    end2, tr2, cpu2, _ = run_poweroff(name, on_after=10)
    case('run %s: ON on the 10th look -> 10 sleeps, still back' % name,
         end2 == 'returned' and tr2.count(v['sleep']) == 10, (end2, tr2.count(v['sleep'])))
    end3, tr3, _, _ = run_poweroff(name, on_after=1, battery=True)
    case('run %s: with the battery check set the OS takes its deep branch (restart on ON) itself' % name,
         end3 == 'deep', end3)

# --- sim ------------------------------------------------------------------------------------------
def sim(keys, extra=None, app='os'):
    e = dict(os.environ)
    for k in ('SIM_STORE', 'SIM_COST', 'SIM_FULL', 'SIM_PAUSELOG'):
        e.pop(k, None)
    e.update({'SIM_APP': app, 'SIM_TEXTLOG': '1'})
    e.update(extra or {})
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return p.stdout, p.stderr.decode(errors='replace')


def ppm(b):
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', b)
    return (int(m.group(1)), int(m.group(2)), b[m.end():]) if m else (0, 0, b'')


if os.path.exists(SIM):
    w, h, dark = ppm(sim('SHIFT AC')[0])
    case('sim: SHIFT AC on HOME -> the panel dark (as the OS leaves it)', w > 0 and not any(dark), (w, h))
    w, h, home = ppm(sim('LEFT')[0])
    w2, h2, back = ppm(sim('LEFT SHIFT AC ON')[0])
    case('sim: ON brings HOME back as it was', home and back == home)
    a, err = sim('1 2 PLUS 3 SHIFT AC 4 EXE ON 5', app='calc')
    b, _ = sim('1 2 PLUS 3 5', app='calc')
    case('sim: Calculate: keys while off do nothing, ON wakes, typing goes on',
         a == b and 'POWER OFF' in err and err.index('POWER OFF') < err.index('POWER ON'), err[-300:])
    out, err = sim('PAUSE=600000 PAUSE=1000', {'SIM_PAUSELOG': '1'})
    case('sim: Auto Power Off after 10 min takes the same off', 'POWER OFF at' in err, err[-200:])
    with tempfile.TemporaryDirectory() as d:
        out, err = sim('2 DOWN OK OK 1 EXE SHIFT AC', {'SIM_STORE': d})
        case('sim: the state is written before the off (the file is there while the panel is dark)',
             os.path.exists(os.path.join(d, 'CG100P.VAR')) and not any(ppm(out)[2]), os.listdir(d))
        # the OS may restart on ON after a long off (its deep branch): CG100+ started again
        again, _ = sim('', {'SIM_STORE': d})
        home, _ = sim('HOME', {'SIM_STORE': d})
        case('sim: started again after that, CG100+ opens the app that was open (not HOME)',
             again and home and again != home)
else:
    case('sim: built', False, SIM)

# --- src --------------------------------------------------------------------------------------------
kw = open(os.path.join(ROOT, 'cgos', 'src', 'keywait.c')).read()
m = re.search(r'void os_hw_off\(void\)\n\{(.*?)\n\}\n', kw, re.S)
body = m.group(1) if m else ''
# BAT2: PowerOff(1), or PowerOff(0) for dead batteries (bat2test); BOOT2: or after CG100+'s own
# off picture (os_power_off_message(), boot2test)
po_call = 'cg_power_off_with(os_power_off_message())'
case('src: os_hw_off tries the OS\'s power-off first', po_call in body and
     body.index(po_call) < body.index('backlight_off()'), body[:200])
case('src: after it, CG100+\'s backlight level as at start (main.c)',
     'backlight_init() && os_backlight > 0) backlight_set(os_backlight)' in body)
case('src: the old dark loop stays as the fallback (other OS, rig replay)', 'key_pressed(K_ON)' in body)
pw = open(os.path.join(ROOT, 'lib', 'power.c')).read()
case('src: the call is one world switch with the link closed around it and the TLB repaired after',
     re.search(r'cg_remote_stop\(\);\s*gint_world_switch\(GINT_CALL\(\(void \*\)a, message \? 1 : 0\)\);\s*gtlb_repair\(\);', pw)
     is not None and 'return cg_power_off_with(1);' in pw)
def code_only(path):
    s = open(path, errors='replace').read()
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', s, flags=re.S)


case('src: nothing on the calculator calls gint_poweroff() (it jumps to 0)',
     not any('gint_poweroff(' in code_only(os.path.join(dp, f))
             for sub in ('lib', 'cgos/src') for dp, _, fs in os.walk(os.path.join(ROOT, sub))
             for f in fs if f.endswith('.c')))

print('pwr1test: passed %d of %d' % (passed, total))
