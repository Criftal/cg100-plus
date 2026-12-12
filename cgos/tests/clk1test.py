#!/usr/bin/env python3
"""CLK1: power modes and the CPU clock (Sayer, 7 and 8 Dec: "dynamic overclocking + power modes").
REPORT-clk1.md.

System > Battery Settings > Power Mode: Battery Saver, Normal (the default), Fast.
  lib    lib/clock.c (built with CG_CLOCK_HOST: a register file of its own) on the host:
         the FRQCR of each level and the clocks it gives (the bus and peripheral clocks,
         which the flash, SDRAM, display, timers, key repeat and USB run on, never move);
         Normal never writes a register at all; Fast raises only on work and comes back
         to the OS's exact values after CG_CLOCK_DROP_MS of waiting, and at once for an
         OS call; Saver never goes above the OS's clock; nothing moves from an unknown
         clock or while the USB link is open; a random run of all of it keeps every rule.
  os     OS 02.20 and 02.00 themselves (cu-loader's stock images): the clock their start-up
         code sets (FLLFRQ 0x4384, FRQCR 0x8F001102 under the mask 0x000F00F0) is the one
         clock.c knows and keeps; the OS's own slow clock (0x8F101103) has the CPU divider
         Battery Saver uses; nothing outside the start-up code loads FRQCR's address; the
         bus settings at start are gint's fx-CG100 F1, and gint's F4 FRQCR is Fast's.
  src    every world switch in lib (file calls, power-off, battery) puts the OS's clock
         back first; so do the USB link's opening, cg_quit() and the exit destructor;
         cg_idle() is the wait; the key filter is the work; nothing else writes the CPG.
  sim    a student's keys from HOME: TAN (System), 6 DOWN, OK, DOWN, OK: Power Mode's
         popup; each choice saved and used in the next session; Normal: no clock write
         in a whole session; Fast: up after a key, back after the wait, at the OS's clock
         for every file write and the power-off; Saver: low, never high; Casio's own
         screen (extras off) unchanged and the clock never touched there.
"""
import ctypes
import os
import random
import re
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
CU = os.path.expanduser('~/dev/cu-loader')
GINT = os.path.expanduser('~/dev/cgdoom-cg100/toolchain-build/gint-cgdoom-src/src/cpg/overclock.c')
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)))


OS_FRQCR, OS_FLL = 0x0F011112, 0x4384        # as the OS leaves them (reserved bits 0x00010010 read back)
HIGH, LOW = 0x1F011213, 0x0F111112
MHZ = {'I': 117964800, 'S': 58982400, 'B': 58982400, 'P': 29491200}

# --- lib: lib/clock.c on the host -----------------------------------------------------------
tmp = tempfile.mkdtemp(prefix='clk1')
helper = os.path.join(tmp, 'helper.c')
open(helper, 'w').write('#include <stdint.h>\n#include <stdbool.h>\n'
                        'uint32_t host_ms; bool host_usb;\n'
                        'uint32_t cg_ms(void) { return host_ms; }\n'
                        'bool cg_remote_open(void) { return host_usb; }\n')
so = os.path.join(tmp, 'clock.so')
r = subprocess.run(['gcc', '-shared', '-fPIC', '-O1', '-Wall', '-Wextra', '-Werror', '-DCG_CLOCK_HOST',
                    '-I', os.path.join(ROOT, 'lib'), os.path.join(ROOT, 'lib', 'clock.c'), helper, '-o', so],
                   capture_output=True, text=True)
case('lib: clock.c builds on the host (-Wall -Wextra -Werror)', r.returncode == 0, r.stderr[-400:])
lib = ctypes.CDLL(so) if r.returncode == 0 else None


def fresh():
    """a new copy of the library (its statics back to the start)"""
    global lib
    p = os.path.join(tmp, 'clock%d.so' % random.randrange(1 << 30))
    import shutil
    shutil.copy(so, p)
    lib = ctypes.CDLL(p)
    for f in ('cg_clock_frqcr', 'cg_clock_hz'):
        getattr(lib, f).restype = ctypes.c_uint32
    lib.cg_clock_frqcr.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int]
    lib.cg_clock_hz.argtypes = [ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char]
    return lib


def regs():
    a = (ctypes.c_uint32 * 2).in_dll(lib, 'cg_clock_host_regs')
    return a[0], a[1]


def setregs(f, fl):
    a = (ctypes.c_uint32 * 2).in_dll(lib, 'cg_clock_host_regs')
    a[0], a[1] = f, fl


def now(ms):
    ctypes.c_uint32.in_dll(lib, 'host_ms').value = ms


def usb(on):
    ctypes.c_bool.in_dll(lib, 'host_usb').value = on


if lib:
    fresh()
    F = lambda f, l: lib.cg_clock_frqcr(f, OS_FLL, l)
    case('lib: the OS level is the OS\'s FRQCR itself', F(OS_FRQCR, 0) == OS_FRQCR)
    case('lib: Fast = 0x%08X (PLL x32, CPU /2, SuperHyway /4, bus /8, peripheral /16; the OS\'s reserved bits kept)' % HIGH,
         F(OS_FRQCR, 1) == HIGH, hex(F(OS_FRQCR, 1)))
    case('lib: Saver = 0x%08X (only the CPU divider: /4)' % LOW, F(OS_FRQCR, -1) == LOW, hex(F(OS_FRQCR, -1)))
    hz = lambda f, w: lib.cg_clock_hz(f, OS_FLL, w.encode())
    case('lib: the OS clock is CPU 117.96, SuperHyway 58.98, bus 58.98, peripheral 29.49 MHz (gint\'s F1)',
         all(hz(OS_FRQCR, w) == v for w, v in MHZ.items()), {w: hz(OS_FRQCR, w) for w in MHZ})
    case('lib: Fast: CPU 235.93 MHz, SuperHyway 117.96 MHz', hz(HIGH, 'I') == 235929600 and hz(HIGH, 'S') == 117964800)
    case('lib: Fast: the bus clock (flash, SDRAM, display) is the OS\'s, 58.98 MHz', hz(HIGH, 'B') == MHZ['B'])
    case('lib: Fast: the peripheral clock (TMU timers: cg_ms, key repeat, sleep; USB) is the OS\'s, 29.49 MHz',
         hz(HIGH, 'P') == MHZ['P'])
    case('lib: Saver: CPU 58.98 MHz; SuperHyway, bus and peripheral clocks the OS\'s',
         hz(LOW, 'I') == 58982400 and all(hz(LOW, w) == MHZ[w] for w in 'SBP'))
    case('lib: Fast\'s CPU:SuperHyway is the OS\'s 2:1; Saver\'s 1:1 is the OS\'s slow clock\'s',
         hz(HIGH, 'I') == 2 * hz(HIGH, 'S') and hz(LOW, 'I') == hz(LOW, 'S'))
    unknown = [0x1F001203, 0x0F102203, 0x0F112213, 0x0F011113, 0x19001203, 0x0F111112, 0]
    case('lib: any other start clock (gint F4, prizm F1, Ptune, Saver\'s own...) is refused at every level',
         all(F(u, l) == 0 for u in unknown for l in (-1, 1)), [hex(u) for u in unknown if F(u, 1) or F(u, -1)])
    case('lib: another FLLFRQ is refused', all(lib.cg_clock_frqcr(OS_FRQCR, fl, 1) == 0 for fl in (0x4000 + 900 - 1, 0x384, 0)))
    case('lib: an unknown level is refused', all(F(OS_FRQCR, l) == 0 for l in (2, -2, 7)))

    # Normal: never a write
    fresh(); now(0); usb(False)
    lib.cg_clock_init()
    lib.cg_clock_mode(1)
    for t in range(0, 20000, 7):
        now(t)
        [lib.cg_clock_work, lib.cg_clock_wait, lib.cg_clock_os][t % 3]()
    case('lib: Normal: 20 s of keys, waits and OS calls write no clock register at all',
         lib.cg_clock_writes() == 0 and regs() == (OS_FRQCR, OS_FLL), (lib.cg_clock_writes(), regs()))
    fresh()
    lib.cg_clock_mode(2); lib.cg_clock_work()
    case('lib: before cg_clock_init() nothing is written in any mode', lib.cg_clock_writes() == 0 and regs()[0] == OS_FRQCR)

    # Fast
    fresh(); now(1000); usb(False)
    lib.cg_clock_init(); lib.cg_clock_mode(2)
    case('lib: Fast chosen: still the OS\'s clock until work starts', lib.cg_clock_writes() == 0 and lib.cg_clock_level() == 0)
    lib.cg_clock_work()
    case('lib: Fast: a key starts work: raised (one write)', regs() == (HIGH, OS_FLL) and lib.cg_clock_writes() == 1)
    lib.cg_clock_work()
    case('lib: Fast: more work: no second write', lib.cg_clock_writes() == 1)
    now(5000)       # a 4 s solve: work time is not waiting time
    lib.cg_clock_wait()
    now(5000 + 249); lib.cg_clock_wait()
    case('lib: Fast: still raised 249 ms into the wait', lib.cg_clock_level() == 1)
    now(5000 + 250); lib.cg_clock_wait()
    case('lib: Fast: back to the OS\'s exact FRQCR and FLLFRQ 250 ms into the wait',
         regs() == (OS_FRQCR, OS_FLL) and lib.cg_clock_level() == 0, [hex(x) for x in regs()])
    lib.cg_clock_work(); now(5300); lib.cg_clock_os()
    case('lib: Fast: an OS call (file, power-off) puts the OS\'s clock back at once', regs() == (OS_FRQCR, OS_FLL))
    lib.cg_clock_os()
    w = lib.cg_clock_writes()
    lib.cg_clock_os()
    case('lib: the OS\'s clock again: nothing written', lib.cg_clock_writes() == w)
    lib.cg_clock_work(); lib.cg_clock_mode(1)
    case('lib: Fast -> Normal while raised: the OS\'s clock at once', regs() == (OS_FRQCR, OS_FLL))
    lib.cg_clock_mode(2); usb(True); lib.cg_clock_work()
    case('lib: Fast with the USB link open: never raised', regs()[0] == OS_FRQCR and lib.cg_clock_level() == 0)
    usb(False); lib.cg_clock_work(); usb(True); now(5400); lib.cg_clock_wait()
    case('lib: Fast: the link opens while raised: down at the first wait', regs()[0] == OS_FRQCR)
    usb(False)

    # Saver
    fresh(); now(0); lib.cg_clock_init(); lib.cg_clock_mode(0)
    case('lib: Saver chosen: lowered at once', regs() == (LOW, OS_FLL) and lib.cg_clock_level() == -1)
    lib.cg_clock_work()
    case('lib: Saver: work stays low', regs()[0] == LOW)
    lib.cg_clock_os()
    case('lib: Saver: an OS call runs at the OS\'s exact clock', regs() == (OS_FRQCR, OS_FLL))
    now(10); lib.cg_clock_wait()
    case('lib: Saver: back to low at the next wait', regs()[0] == LOW)
    usb(True); now(20); lib.cg_clock_wait()
    case('lib: Saver: the USB link opens: the OS\'s clock at the next wait', regs() == (OS_FRQCR, OS_FLL))
    lib.cg_clock_mode(0); lib.cg_clock_work()
    case('lib: Saver chosen with the link open: the OS\'s clock (nothing written)', regs()[0] == OS_FRQCR and lib.cg_clock_level() == 0)
    usb(False); now(30); lib.cg_clock_wait()
    case('lib: Saver: the link closed: low again', regs()[0] == LOW)
    lib.cg_clock_mode(1)
    case('lib: Saver -> Normal: the OS\'s clock', regs() == (OS_FRQCR, OS_FLL))

    # unknown clock at start
    fresh(); now(0); setregs(0x1F001203, OS_FLL)
    lib.cg_clock_init()
    for m in (2, 0):
        lib.cg_clock_mode(m); lib.cg_clock_work(); now(1000); lib.cg_clock_wait(); lib.cg_clock_os()
    case('lib: a clock the OS did not set (another program\'s F4): not known, never written',
         not lib.cg_clock_known() and lib.cg_clock_writes() == 0 and regs()[0] == 0x1F001203)

    # random runs: every rule at every step
    bad = []
    rnd = random.Random(1207)
    for run in range(300):
        fresh(); usb(False); t = 0; now(0)
        lib.cg_clock_init()
        mode = rnd.choice((0, 1, 2)); lib.cg_clock_mode(mode)
        waiting_since = None
        for step in range(60):
            op = rnd.choice(('work', 'wait', 'os', 'mode', 'usb', 'time'))
            if op == 'work':
                lib.cg_clock_work(); waiting_since = None
            elif op == 'wait':
                lib.cg_clock_wait()
                if waiting_since is None: waiting_since = t
            elif op == 'os':
                lib.cg_clock_os()
                if regs() != (OS_FRQCR, OS_FLL): bad.append((run, step, 'os', hex(regs()[0])))
            elif op == 'mode':
                mode = rnd.choice((0, 1, 2)); lib.cg_clock_mode(mode); waiting_since = None
            elif op == 'usb':
                on = rnd.random() < 0.3
                if on: lib.cg_clock_os()    # remote.c's link_open: the OS's clock, then usb_open
                usb(on)
            else:
                t += rnd.choice((1, 16, 100, 240, 300, 2000)); now(t)
            f, fl = regs()
            lv = lib.cg_clock_level()
            if f not in (OS_FRQCR, HIGH, LOW) or fl != OS_FLL: bad.append((run, step, 'value', hex(f)))
            if lv == 1 and mode != 2: bad.append((run, step, 'high outside Fast'))
            if lv == -1 and mode != 0: bad.append((run, step, 'low outside Saver'))
            if mode == 1 and lib.cg_clock_writes() > 0 and f != OS_FRQCR: bad.append((run, step, 'Normal moved'))
            if lv == 1 and op == 'wait' and waiting_since is not None and t - waiting_since >= 250:
                bad.append((run, step, 'raised after 250 ms of waiting'))
            if lv != 0 and op in ('work', 'wait', 'mode') and ctypes.c_bool.in_dll(lib, 'host_usb').value:
                bad.append((run, step, 'not the OS clock with the USB link open'))
            if {OS_FRQCR: 0, HIGH: 1, LOW: -1}[f] != lv: bad.append((run, step, 'level != registers'))
    case('lib: 300 random runs x 60 steps: only the three known values, high only in Fast (no USB, '
         '< 250 ms of waiting), low only in Saver, the OS\'s clock with the USB link open, the OS\'s exact clock after every OS call', not bad, bad[:5])

# --- os: the OS's own clock code ------------------------------------------------------------
IMGS = [('02.20', os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin')),
        ('02.00', os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'))]


def w16(d, a):
    return struct.unpack('>H', d[a - 0x80000000:a - 0x80000000 + 2])[0]


def w32(d, a):
    return struct.unpack('>I', d[a - 0x80000000:a - 0x80000000 + 4])[0]


def movl_lit(d, pc):
    """mov.l @(disp,PC),Rn at pc: (n, the literal) or None"""
    op = w16(d, pc)
    t = (pc & ~3) + 4 + (op & 0xFF) * 4
    if op >> 12 != 0xD or t - 0x80000000 + 4 > len(d):
        return None
    return (op >> 8) & 15, w32(d, t)


def frqcr_writes(d):
    """every FRQCR write in the image: a mov.l of 0xA4150000 into Rn, then within 12
       instructions loads of the mask and the value (KICK set: 0x8.......), and mov.l Rm,@Rn.
       (address, mask, value)"""
    out = []
    lo, hi = 0x80000000, 0x80000000 + len(d) - 64
    for a in range(lo, hi, 2):
        m = movl_lit(d, a) if w16(d, a) >> 12 == 0xD else None
        if not m or m[1] != 0xA4150000:
            continue
        rn = m[0]
        lits = {}
        for b in range(a + 2, a + 42, 2):
            ml = movl_lit(d, b)
            if ml:
                lits[ml[0]] = ml[1]
            op = w16(d, b)
            if op >> 12 == 2 and op & 15 == 2 and (op >> 8) & 15 == rn:     # mov.l Rm,@Rn
                vals = sorted(v for v in lits.values() if v >> 28 == 8)
                masks = [v for v in lits.values() if v == 0x000F00F0]
                out.append((a, masks[0] if masks else None, vals[0] if vals else None))
                break
    return out


for name, path in IMGS:
    if not os.path.exists(path):
        case('os %s: stock image' % name, False, 'missing: ' + path)
        continue
    d = open(path, 'rb').read()
    case('os %s: the image says %s' % (name, name), d[0x20020:0x2002A].decode() == name + '.0000')
    # the start-up clock routine (0x800202C0 in both)
    a = 0x800202C0
    pll = movl_lit(d, a + 2)
    fll_w = w16(d, a + 6)
    fll_val = w16(d, a + 6 + 4 + (fll_w & 0xFF) * 2) if fll_w >> 12 == 9 else None
    case('os %s: start-up writes FLLFRQ (PLLCR 0xA4150024 + 44 = 0xA4150050) = 0x4384, then waits for LSTATS' % name,
         pll and pll[1] == 0xA4150024 and fll_val == 0x4384 and w16(d, a + 14) == 0x156B and w16(d, a + 16) == 0x505F,
         (pll, fll_val))
    fw = [x for x in frqcr_writes(d) if x[0] < 0x80030000]
    vals = sorted(set(v for _, m, v in fw))
    case('os %s: FRQCR is written (mask 0x000F00F0 kept) with only 0x8F001102 and 0x8F101103' % name,
         vals == [0x8F001102, 0x8F101103] and all(m == 0x000F00F0 for _, m, _ in fw), [(hex(a), m, v and hex(v)) for a, m, v in fw])
    st = [x for x in fw if x[0] == 0x800202D8]
    case('os %s: start-up (0x800202D8) sets 0x8F001102: x16, CPU /2, SuperHyway /4, bus /4, peripheral /8' % name,
         st and st[0][2] == 0x8F001102)
    case('os %s: that is clock.c\'s known OS clock (the fields of 0x%08X)' % (name, OS_FRQCR),
         (0x8F001102 & 0x3FF0FF0F) == (OS_FRQCR & 0x3FF0FF0F) and (0x0F011112 & 0x000F00F0) | 0x8F001102 == OS_FRQCR | 0x80000000)
    case('os %s: the OS\'s slow clock 0x8F101103 has the CPU divider /4 that Saver uses (IFC 1)' % name,
         (0x8F101103 >> 20) & 15 == (LOW >> 20) & 15 == 1 and (0x8F101103 >> 12) & 15 == (LOW >> 12) & 15)
    refs = []
    for i in range(0, len(d) - 3, 4):
        if d[i:i + 4] == b'\xa4\x15\x00\x00':
            refs.append(0x80000000 + i)
    case('os %s: no literal 0xA4150000 (FRQCR) outside the start-up code (< 0x80030000)' % name,
         refs and all(x < 0x80030000 for x in refs), [hex(x) for x in refs])
    # bus settings at start: 0x80020260
    bsc = {}
    b = 0x80020260
    want = {'CS0BCR': 0x36DA0400, 'CS2BCR': 0x36DA3400, 'CS3BCR': 0x36DB4400, 'CS5aBCR': 0x17DF0400,
            'CS3WCR': 0x24D1, 'CS0WCR': 0x3C0, 'CS5aWCR': 0x203C1}
    lit_vals = set()
    for pc in range(b, b + 0x34, 2):
        ml = movl_lit(d, pc)
        if ml: lit_vals.add(ml[1])
        op = w16(d, pc)
        if op >> 12 == 9: lit_vals.add(w16(d, pc + 4 + (op & 0xFF) * 2))
    case('os %s: start-up bus settings (CS0BCR 0x36DA0400 ... CS0WCR 0x3C0, CS3WCR 0x24D1) are loaded there' % name,
         all(v in lit_vals for v in want.values()), [k for k, v in want.items() if v not in lit_vals])

if os.path.exists(GINT):
    g = open(GINT).read()
    blk = g[g.index('settings_fxcg100[5]'):]
    blk = blk[:blk.index('};')]
    ents = re.findall(r'\{([^{}]*)\}', blk)
    def ev(s):
        s = s.replace('SH4_PLL_32x', '31').replace('SH4_PLL_26x', '25').replace('SH4_PLL_16x', '15')
        for i, n in enumerate(('SH4_DIV_2', 'SH4_DIV_4', 'SH4_DIV_8', 'SH4_DIV_16', 'SH4_DIV_32')):
            s = s.replace(n, str(i))
        return eval(s)
    vals = [dict((k.strip().lstrip('.').strip(), ev(v.strip())) for k, v in (x.split('=') for x in e.split(',') if '=' in x)) for e in ents]
    f1, f4 = vals[0], vals[3]
    case('gint: fx-CG100 F1 is the OS\'s start-up clock (FRQCR 0x0F011112, FLLFRQ 0x4384, bus as the OS sets)',
         f1['FRQCR'] == OS_FRQCR and f1['FLLFRQ'] == OS_FLL and f1['CS0WCR'] == 0x3C0 and f1['CS3WCR'] == 0x24D1, f1)
    case('gint: fx-CG100 F4\'s FRQCR fields are Fast\'s (0x1F001203)', (f4['FRQCR'] & 0x3FF0FF0F) == (HIGH & 0x3FF0FF0F),
         hex(f4['FRQCR']))
    diff = sorted(k for k in f1 if f4[k] != f1[k] and k != 'FRQCR')
    case('gint: F4 also shortens the bus timings (CS0BCR, CS2BCR, CS3BCR idle cycles; CS0WCR flash waits 0x2C0): '
         'clock.c keeps every one of the OS\'s', diff == ['CS0BCR', 'CS0WCR', 'CS2BCR', 'CS3BCR'], diff)
else:
    case('gint: overclock.c', False, 'missing: ' + GINT)

# --- src ---------------------------------------------------------------------------------------
LIB = os.path.join(ROOT, 'lib')
bad = []
for fn in sorted(os.listdir(LIB)):
    if not fn.endswith('.c'): continue
    s = open(os.path.join(LIB, fn)).read()
    for m in re.finditer(r'gint_world_switch\(GINT_CALL', s):
        body = s[:m.start()]
        start = body.rfind('\n{')
        if 'cg_clock_os();' not in body[start:]:
            bad.append(fn)
sites = sum(len(re.findall(r'gint_world_switch\(GINT_CALL', open(os.path.join(LIB, f)).read())) for f in os.listdir(LIB) if f.endswith('.c'))
case('src: each of lib\'s %d world switches (files, power-off, battery) has cg_clock_os() before it' % sites,
     sites >= 3 and not bad, bad)
sysc = open(os.path.join(LIB, 'sys.c')).read()
fn_body = lambda s, name: s[s.index(name):s.index('\n}', s.index(name))]
case('src: cg_init reads the clock before the timer starts (cg_clock_init before clock_start)',
     sysc.index('cg_clock_init();') < sysc.index('clock_start(TICK_MS);'))
case('src: a safe start (DEL held) never reads or writes the clock (cg_clock_init only when not safe)',
     re.search(r'if\(!safe\)\s*cg_clock_init\(\);', sysc) is not None and sysc.count('cg_clock_init();') == 1)
case('src: cg_idle waits with cg_clock_wait()', 'cg_clock_wait();' in fn_body(sysc, 'void cg_idle(void)'))
case('src: cg_quit puts the OS\'s clock back first', fn_body(sysc, 'void cg_quit(void)').split('\n')[2].strip().startswith('cg_clock_os();'))
case('src: the exit destructor (abort and the kill chord too) puts it back', 'cg_clock_os();' in fn_body(sysc, 'static void cg_unprotect(void)'))
rem = open(os.path.join(LIB, 'remote.c')).read()
lo = fn_body(rem, 'static bool link_open(void)\n{')
case('src: the USB link opens only at the OS\'s clock', lo.index('cg_clock_os();') < lo.index('usb_open('))
kw = open(os.path.join(HERE, '..', 'src', 'keywait.c')).read()
kf = fn_body(kw, 'int os_key_filter(int k)')
case('src: the key filter starts work after the SHIFT+AC off (no raise before an off)',
     kf.index('os_power_off();') < kf.index('cg_clock_work();'))
mainc = open(os.path.join(HERE, '..', 'src', 'main.c')).read()
case('src: main.c applies Power Mode after the settings are loaded',
     mainc.index('calc_load_settings();') < mainc.index('settings_power_apply();'))
cpg = []
for top in (LIB, os.path.join(HERE, '..', 'src')):
    for fn in os.listdir(top):
        if fn.endswith('.c') and fn != 'clock.c':
            s = open(os.path.join(top, fn)).read()
            if re.search(r'cpg_set_overclock|clock_set_speed|0x[aA]415000|SH7305_CPG|FRQCR', s):
                cpg.append(fn)
case('src: only lib/clock.c touches the CPG', not cpg, cpg)

# --- sim: a student's keys --------------------------------------------------------------------
BS = 'TAN DOWN DOWN DOWN DOWN DOWN DOWN OK'      # Battery Settings (Casio's one row)
PM = 'TAN UP OK DOWN DOWN DOWN DOWN'          # SET2: System > CG100+ (the last row: UP), Power Mode (4 DOWN from Level)


def sim(keys, store=None, vanilla=False, app='os'):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_TEXTLOG='1', SIM_CLOCKLOG='1')
    for k in ('SIM_VANILLA', 'SIM_STORE', 'SIM_PAUSELOG', 'SIM_BATT', 'SIM_THEME'):
        env.pop(k, None)
    if vanilla: env['SIM_VANILLA'] = '1'
    if store: env['SIM_STORE'] = store
    p = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=120)
    return p.stdout, p.stderr.decode('latin-1')


def keep_cfg(st):
    """the next session: only the saved settings carried over (a fresh start on HOME)"""
    for f in os.listdir(st):
        if f != 'CG100P.CFG':
            os.remove(os.path.join(st, f))


def last_screen(err):
    i = err.rfind('KEY ')
    return err[i:] if i >= 0 else err


def clock(err):
    return re.findall(r'^CLOCK (\w+) ([0-9a-f]{8}) at (\d+)', err, re.M)


def file_at_os(err):
    """every file write or delete, and the off, at the OS's clock"""
    lvl = 'os'
    bad = []
    for line in err.splitlines():
        m = re.match(r'CLOCK (\w+)', line)
        if m: lvl = m.group(1)
        if (line.startswith('FILE ') or line.startswith('POWER OFF')) and lvl != 'os':
            bad.append((line, lvl))
    return bad


_, err = sim(PM)
case('sim: from HOME: TAN (System), UP, OK (CG100+), 4 DOWN: the row "Power Mode", Normal',
     re.search(r'TEXT 8 (\d+) Power Mode\n(TEXT \d+ \1 Normal)', last_screen(err)) is not None, last_screen(err)[-300:])
_, err = sim(PM + ' OK')
ls = last_screen(err)
case('sim: DOWN, OK: Casio\'s popup "Power Mode:" with Battery Saver, Normal, Fast',
     all(t in ls for t in ('Power Mode:', 'Battery Saver', 'Normal', 'Fast')), ls[-300:])
case('sim: ... and nothing has touched the clock (the default is Normal)', not clock(err), clock(err))

out_v, err = sim(BS, vanilla=True)
ls = last_screen(err)
case('sim: CG100+\'s extras off: Battery Settings is Casio\'s one row only', 'Power Mode' not in ls and 'Alkaline batteries' in ls, ls[-200:])
_, err = sim(BS)
ls = last_screen(err)
case('sim: SET2: with the extras too, Battery Settings is Casio\'s one row (Power Mode is in System > CG100+)', 'Power Mode' not in ls and 'Alkaline batteries' in ls, ls[-200:])


def ppm(out):
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', out)
    return int(m.group(1)), int(m.group(2)), out[m.end():]


ref = os.path.join(HERE, 'bat2_ref', 'bat_page.png')
if os.path.exists(ref):
    from PIL import Image as PI
    w, h, dd = ppm(out_v)
    im = PI.open(ref).convert('RGB')
    rb = im.tobytes()
    off = sum(1 for i in range(0, len(dd), 3) if abs(dd[i] - rb[i]) + abs(dd[i + 1] - rb[i + 1]) + abs(dd[i + 2] - rb[i + 2]) > 48) \
        if im.size == (w, h) else 10 ** 6
    case('sim: ... pixel for pixel the real OS\'s page (bat2_ref/bat_page.png)', off == 0, '%d px off' % off)

# a whole Normal session: Calculate, a solve, Graph, a save, an off: no clock write at all
st = tempfile.mkdtemp(prefix='clk1n')
keep_cfg(st)
_, err = sim('OK 1 PLUS 2 EXE PAUSE=6000 SHIFT AC PAUSE=100 ON 3 MUL 4 EXE HOME RIGHT OK', store=st)
case('sim: Normal (fresh calculator): a session with a save and SHIFT+AC writes no clock register',
     not clock(err) and 'FILE WRITE' in err and 'POWER OFF' in err, (clock(err), err.count('FILE')))

# Fast, chosen by the student and saved
st = tempfile.mkdtemp(prefix='clk1f')
keep_cfg(st)
_, err = sim(PM + ' OK DOWN DOWN OK', store=st)
case('sim: picking Fast saves it (CG100P.CFG written) and the row shows "Power Mode ... Fast"',
     'FILE WRITE CG100P.CFG' in err and re.search(r'TEXT 8 (\d+) Power Mode\nTEXT \d+ \1 Fast\n', last_screen(err)) is not None, last_screen(err)[-200:])
case('sim: ... at the OS\'s clock', not file_at_os(err), file_at_os(err))
keep_cfg(st)
_, err = sim('OK 1 PLUS 2 EXE PAUSE=1000 3 MUL 4 EXE PAUSE=100 5 EXE PAUSE=6000 SHIFT AC PAUSE=100 ON 6 EXE', store=st)
c = clock(err)
case('sim: next session in Fast: up at the first key', c and c[0][0] == 'high' and c[0][1] == '%08x' % HIGH, c[:3])
case('sim: ... back to the OS\'s exact FRQCR during the 1 s pause (250 ms after the wait starts; the sim\'s '
     'time moves in 0.5 s blink steps)',
     len(c) > 1 and c[1][0] == 'os' and c[1][1] == '%08x' % OS_FRQCR and 250 <= int(c[1][2]) - int(c[0][2]) <= 500, c[:3])
case('sim: ... up again at the next key; a 100 ms pause keeps it up (typing does not relock the PLL)',
     [x[0] for x in c[:4]] == ['high', 'os', 'high', 'os'], c[:5])
case('sim: ... every file write and the SHIFT+AC off at the OS\'s clock', not file_at_os(err) and 'POWER OFF' in err, file_at_os(err))
case('sim: ... and up again for the key after ON', c and c[-1][0] == 'high', c[-2:])
case('sim: Fast: only the two values, never the low one', all(x[1] in ('%08x' % HIGH, '%08x' % OS_FRQCR) for x in c), c)
# drop before a write that comes within 250 ms of a key: the student changes the mode again at once
keep_cfg(st)
_, err = sim(PM + ' OK OK', store=st)
case('sim: Fast -> Battery Saver straight after a key: the OS\'s clock before the save, low after',
     not file_at_os(err) and [x[0] for x in clock(err)][-3:] == ['high', 'os', 'low'], clock(err))
keep_cfg(st)
_, err = sim('OK 1 PLUS 2 EXE PAUSE=1000 3 MUL 4 EXE PAUSE=6000 SHIFT AC PAUSE=100 ON 5 EXE', store=st)
c = clock(err)
case('sim: next session in Battery Saver: low from the start (before any key)', c and c[0][0] == 'low' and c[0][2] == '0', c[:2])
case('sim: Saver: never above the OS\'s clock; every write and the off at the OS\'s clock',
     all(x[0] != 'high' for x in c) and not file_at_os(err), (c, file_at_os(err)))
keep_cfg(st)
_, err = sim(PM + ' OK DOWN DOWN OK', store=st)
keep_cfg(st)
_, err = sim('OK 1 PLUS 2 EXE PAUSE=1000 3 EXE', store=st, vanilla=True)
case('sim: Fast saved but CG100+\'s extras off: the plain OS, the clock never touched', not clock(err), clock(err))
keep_cfg(st)
_, err = sim(PM + ' OK DOWN OK', store=st)
keep_cfg(st)
_, err = sim('OK 1 PLUS 2 EXE PAUSE=1000 3 EXE', store=st)
case('sim: back to Normal: no clock write in the next session', not clock(err), clock(err))

print('clk1test: passed %d of %d' % (passed, total))
