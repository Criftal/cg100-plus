#!/usr/bin/env python3
"""gint1test: the base the add-ins run on (Sayer, 8 Dec 17:04). REPORT-gint1.md.

The CG100+ gint is ~/dev/gint-cu (branch gint1), installed in ~/dev/cg100/toolchain-gint1;
the shared toolchain (~/dev/cgdoom-cg100/toolchain) is not changed. lib uses its additions
only when <gint/config.h> defines GINT_CU, so CG100+ builds on both.

  1. lib's tickless key wait on the host (gint1keys.c: lib/keys.c with -DKEYS_TICKLESS and
     sys.c's cg_idle_for() over a model of gint's cu_wait_ms(); the policy is lib/idle.h):
     with the key interrupt working, 10 s with no key is 10 CPU wake-ups instead of 625, a
     key is seen the moment it goes down, repeats stay at exactly 500 then 50 ms, a timeout
     ends exactly on time; an interrupt that never comes keeps today's 16 ms tick and is
     given up after 3 missed presses; one that keeps firing is given up after 8 empty wakes.
  2. The key scanner's interrupt as gint-cu uses it, re-found in both stock OS images
     (02.20, 02.00) by its code, not by address: event 0xbe0 in the OS's handler table, the
     OS's mask (IMR5 0x80, IPRF[15:12] = 0) and unmask (IPRF[15:12] = 13, IMCR5 0x80)
     helpers, KIUINTREG = 0x4800 at start, the handler masking itself first and acknowledging
     with 0x48 << 8 | the low byte; and gint-cu's constants are those.
  3. The OS functions gint-cu calls (PowerOff, UpdateBatteryState, the ADC reader) hash to
     gint-cu's constants on the stock images (and the Casio Unlocked builds, if there).
  4. gint-cu's source: GINT_CU 1; the CPG is not rewritten when unchanged (no PLL relock per
     world switch); dupdate sleeps during its DMA only when the DMA's interrupt can wake it;
     the clock gets the OS time back across world switches; the crash screen is the fx-CG100's
     own; gint_poweroff() never jumps to 0; the safe speeds are clk1's.
  5. The toolchains: toolchain-gint1's gint has GINT_CU and the cu_* functions; the shared one
     has neither. lib keeps today's code for the shared toolchain.
    python3 tests/gint1test.py [-v]"""
import os, re, struct, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
VERB = '-v' in sys.argv
GCU = os.path.expanduser(os.environ.get('GINT_CU_SRC', '~/dev/gint-cu'))
TC1 = os.path.expanduser('~/dev/cg100/toolchain-gint1')
TC0 = os.path.expanduser('~/dev/cgdoom-cg100/toolchain')
CU = os.path.expanduser('~/dev/cu-loader')
ok = tot = 0

def check(cond, what):
    global ok, tot
    tot += 1
    if cond: ok += 1
    else: print('FAIL', what)
    if VERB and cond: print('ok  ', what)

def read(p):
    try: return open(p, encoding='utf-8', errors='replace').read()
    except OSError: return ''

# ---------------------------------------------------------------- 1. the key wait
exe = '/tmp/gint1keys_%d' % os.getpid()
r = subprocess.run(['gcc', '-O1', '-w', '-DKEYS_HOST', '-DKEYS_TICKLESS', '-I', '../../lib', '-I', '../sim',
                    '-o', exe, '../../lib/keys.c', 'gint1keys.c'], capture_output=True, text=True)
check(r.returncode == 0, 'gint1keys.c builds: ' + r.stderr[:300])
out = subprocess.run([exe], capture_output=True, text=True).stdout if r.returncode == 0 else ''
try: os.remove(exe)
except OSError: pass
rows = {}
for line in out.splitlines():
    p = line.split()
    if len(p) > 1:
        d = dict(kv.split('=', 1) for kv in p[1:] if '=' in kv)
        rows[(p[0], d.get('mode'))] = d
def row(name, mode): return rows.get((name, mode), {})
def num(name, mode, k): 
    v = row(name, mode).get(k, '-99')
    return int(v) if re.fullmatch(r'-?\d+', v) else -99

# works: the interrupt wakes on keys
check(num('idle10s', 'works', 'wakes') == 10, 'works: 10 s idle = 10 wakes (was 625): %s' % row('idle10s', 'works'))
check(num('idle10s', 'works', 'at') == 10000 and num('idle10s', 'works', 'key') == -1, 'works: the 10 s timeout ends at 10000 ms')
check(num('first', 'works', 'at') == 3000 and num('first', 'works', 'key') == 0x50 - 0x50 + 50, 'works: first press seen at 3000 ms exactly')
check(num('first', 'works', 'state') == 1, 'works: the first press proves the interrupt (state 1)')
check(num('first', 'works', 'wakes') <= 3000 // 16 + 1, 'works: before it is proved, a tick at most (%d wakes in 3 s)' % num('first', 'works', 'wakes'))
check(num('after', 'works', 'wakes') - num('first', 'works', 'wakes') <= 11, 'works: proved, 10 s idle <= 11 wakes')
check(num('after', 'works', 'gone') == 10000, 'works: then 10 s timeout exact')
check(num('tap20ms', 'works', 'at') == 4500 and num('tap20ms', 'works', 'key') == 21, 'works: a 20 ms tap is seen at once')
check(num('tap20ms', 'works', 'wakes') <= 6, 'works: tap after 4.5 s idle: <= 6 wakes')
rw = row('repeat', 'works')
check(rw.get('first') == '500' and rw.get('next') == '50,50', 'works: RIGHT repeats at 500 then 50, 50 ms: %s' % rw)
check(rw.get('press') == '100', 'works: RIGHT seen at 100 ms')
check(num('timeout777', 'works', 'at') == 777 and num('timeout777', 'works', 'wakes') == 1, 'works: key_wait_timeout(777): one sleep, exactly 777 ms')
check(num('presses', 'works', 'got') == 4 and num('presses', 'works', 'state') == 1, 'works: 4 presses, state stays 1')
# never: today's behaviour, then given up
check(num('idle10s', 'never', 'wakes') == 625, 'never: 10 s idle = 625 wakes (as today)')
check(abs(num('first', 'never', 'at') - 3000) <= 16 and num('first', 'never', 'key') == 50, 'never: press seen within a tick')
check(num('first', 'never', 'state') == 0, 'never: not proved')
check(num('tap20ms', 'never', 'key') == 21, 'never: 20 ms tap still seen')
rn = row('repeat', 'never')
check(rn.get('first') == '500' and rn.get('next') == '50,50', 'never: repeats 500, 50, 50: %s' % rn)
check(num('timeout777', 'never', 'at') == 777, 'never: timeout exact')
check(num('presses', 'never', 'got') == 4 and num('presses', 'never', 'state') == -1, 'never: given up after 3 missed presses (state -1), keys still all seen')
# storm: fires with nothing down
check(num('idle10s', 'storm', 'state') == -1, 'storm: given up (state -1)')
check(num('idle10s', 'storm', 'wakes') <= 625 + 8, 'storm: at most 8 extra wakes (%d)' % num('idle10s', 'storm', 'wakes'))
check(num('idle10s', 'storm', 'at') == 10000, 'storm: timeout still exact')
check(num('presses', 'storm', 'got') == 4, 'storm: keys still all seen')

# ---------------------------------------------------------------- 2. the key interrupt in the OS
IMAGES = [('02.20', os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin')),
          ('02.00', os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'))]
have = all(os.path.exists(p) for _, p in IMAGES)
check(have, 'stock OS images in %s/testdata/os' % CU)

def w16(img, a): return struct.unpack('>H', img[a - 0x80000000:a - 0x80000000 + 2])[0]
def w32(img, a): return struct.unpack('>I', img[a - 0x80000000:a - 0x80000000 + 4])[0]
def movl(img, pc):      # mov.l @(disp,PC),Rn -> (n, value)
    op = w16(img, pc)
    if op >> 12 != 0xD: return None
    return (op >> 8) & 15, w32(img, ((pc & ~3) + 4 + (op & 0xff) * 4))
def movw(img, pc):      # mov.w @(disp,PC),Rn -> (n, sign-extended value)
    op = w16(img, pc)
    if op >> 12 != 0x9: return None
    v = w16(img, pc + 4 + (op & 0xff) * 2)
    return (op >> 8) & 15, v - 0x10000 if v & 0x8000 else v
def find_all(img, pat):
    out, i = [], 0
    rx = re.compile(pat, re.S)
    for m in rx.finditer(img):
        if m.start() % 2 == 0: out.append(0x80000000 + m.start())
    return out
def bra_target(img, pc):
    op = w16(img, pc)
    if op >> 12 != 0xA: return None
    d = op & 0xfff
    if d & 0x800: d -= 0x1000
    return pc + 4 + d * 2

facts = {}
for ver, path in IMAGES:
    if not os.path.exists(path): continue
    img = open(path, 'rb').read()
    f = facts[ver] = {}
    # mask helper: mov.l IMR5,r4; mov #-128,r1; mov.w 0xfff,r5; mov.b r1,@r4; add #-128,r4; mov.w @r4,r2; and r5,r2; rts; mov.w r2,@r4
    mk = [a for a in find_all(img, rb'\xd4.\xe1\x80\x95.\x24\x10\x74\x80\x62\x41\x22\x59\x00\x0b\x24\x21')
          if movl(img, a) == (4, 0xA4080094) and movw(img, a + 4) == (5, 0x0fff)]
    f['mask'] = mk
    # unmask helper: mov.l IPRF,r4; mov.w 0xfff,r7; mov.w 0xd000,r2; mov #-128,r5; ... or r2,r1; mov.w r1,@r4; mov.l IMCR5,r4; rts; mov.b r5,@r4
    um = [a for a in find_all(img, rb'\xd4.\x97.\x92.\xe5\x80\x61\x41\x21\x79\x21\x2b\x24\x11\xd4.\x00\x0b\x24\x50')
          if movl(img, a) == (4, 0xA4080014) and movw(img, a + 2) == (7, 0x0fff)
          and movw(img, a + 4) == (2, 0xd000 - 0x10000) and movl(img, a + 16) == (4, 0xA40800D4)]
    f['unmask'] = um
    # start-up: KIUINTREG (r14 = KEYSC + 12, offset 8) = 0xff then 0x4800; INTERVAL 200
    init = [a for a in find_all(img, rb'\xe0\x48\x40\x18\x81\xe4')
            if any(movl(img, b) == (14, 0xA44B000C) for b in range(a - 0x60, a, 2))]
    f['init'] = init
    # the handler: acknowledges KIUINTREG (@(20,r13), r13 = KEYSC) with 0x48 << 8 | low byte
    ack = find_all(img, rb'\xe6\x48\x60\xec\x46\x18\x20\x6b(?:..){0,2}\x81\xda')
    f['ack'] = ack
    # the dispatcher: INTEVT, add #-64, shlr2, shlr -> word index; its table copied from ROM
    disp = [a for a in find_all(img, rb'\x71\xc0\x41\x09\x41\x01\x03\x1e')
            if movl(img, a - 6) == (0, 0xFF000028) and movl(img, a - 2) == (0, 0xFD8010C4)]
    f['disp'] = disp
    tab = None
    for a in range(0, len(img) - 16, 4):
        if img[a:a + 4] == b'\xfd\x80\x12\xc4' and img[a + 8:a + 12] == b'\xfd\x80\x10\xc4':
            tab = struct.unpack('>I', img[a + 12:a + 16])[0]
            break
    f['table'] = tab
    if tab:
        stub = w32(img, tab + (0xbe0 - 0x40) // 32 * 4)
        f['stub'] = stub
        m = movl(img, stub)
        f['handler'] = m[1] if m and w16(img, stub + 2) == 0x422b else None
        # the handler's first call is the mask helper (through a bra)
        h = f['handler']
        first = None
        if h:
            for pc in range(h, h + 16, 2):
                mm = movl(img, pc)
                if mm and mm[0] == 2 and w16(img, pc + 4) == 0x420b:
                    first = mm[1]
                    break
        t = bra_target(img, first) if first else None
        f['handler_masks_first'] = t in mk
        # its other jsr through 0x802940a6-like bra: the unmask helper at the end
        f['unmask_bra'] = any(bra_target(img, x) in um for x in range(stub - 0x20, stub + 0x40, 2) if bra_target(img, x))

for ver in facts:
    f = facts[ver]
    check(len(f['mask']) >= 1, '%s: the KEYSC mask helper (IMR5 |= 0x80, IPRF &= 0x0fff): %s' % (ver, [hex(a) for a in f['mask']]))
    check(len(f['unmask']) >= 1, '%s: the KEYSC unmask helper (IPRF = 0xd000 | .., IMCR5 = 0x80): %s' % (ver, [hex(a) for a in f['unmask']]))
    check(len(f['init']) >= 1, '%s: KEYSC set-up writes KIUINTREG = 0x4800 (r14 = 0xa44b000c): %s' % (ver, [hex(a) for a in f['init']]))
    check(len(f['ack']) >= 2, '%s: the handler acknowledges with 0x48 << 8 | low byte (%d sites)' % (ver, len(f['ack'])))
    check(len(f['disp']) >= 1, '%s: the dispatcher indexes (INTEVT - 0x40) / 32' % ver)
    check(f['table'] is not None, '%s: the OS handler table found (copied to 0xfd8010c4)' % ver)
    check(f.get('handler') is not None, '%s: event 0xbe0 -> a stub that jumps to the KEYSC handler' % ver)
    check(f.get('handler_masks_first'), '%s: that handler masks the interrupt first (bra to the mask helper)' % ver)
    if f.get('handler'):
        img = open(dict(IMAGES)[ver], 'rb').read()
        h = f['handler']
        body = range(h, h + 0x400, 2)
        check(any(movl(img, pc) == (13, 0xA44B0000) for pc in body), '%s: the handler reads KEYSC through r13 (KIUINTREG = @(20,r13))' % ver)
        check(any(a in body for a in f['ack']), '%s: the acknowledgement is inside that handler' % ver)

# item 7, read only: the RTC and the backlight port as both OSes address them
for ver, path in IMAGES:
    if not os.path.exists(path): continue
    img = open(path, 'rb').read()
    def lits(v):
        b = struct.pack('>I', v)
        return sum(1 for m in re.finditer(re.escape(b), img) if m.start() % 4 == 0)
    check(lits(0xA413FEC0) >= 1 and lits(0xA413FEDC) >= 1 and lits(0xA413FEDE) >= 1,
          '%s: the OS reads the RTC at 0xa413fec0 (R64CNT) with RCR1/RCR2 at +0x1c/+0x1e' % ver)
    check(lits(0xA4050138) >= 1, '%s: the OS drives the backlight port PNDR 0xa4050138 (lib/backlight.c)' % ver)
check('#define SH7305_RTC (*((rtc_t *)0xa413fec0))' in read(os.path.join(GCU, 'include/gint/mpu/rtc.h')), 'gint: the RTC base is the OS\'s')

src_clock = read(os.path.join(GCU, 'src/cu/clock.c'))
src_intc = read(os.path.join(GCU, 'src/intc/intc.c'))
check('#define KEYSC_EVENT 0xbe0' in src_clock, 'gint-cu: KEYSC event 0xbe0')
check('{ IPRF, 0xf000, IMR5, 0x80, _ }' in src_intc, 'gint-cu: INTC_KEYSC = IPRF[15:12], IMR5 bit 0x80')
check('IMR[4 * 5] = 0x80' in src_clock and 'intc_priority(INTC_KEYSC, 0)' in src_clock, 'gint-cu: masks as the OS (IMR5 0x80, priority 0)')
check('0x4800 | (s & 0x00ff)' in src_clock, 'gint-cu: acknowledges as the OS (0x4800 | low byte)')
check(re.search(r'kw_irq\(void\)\s*\{\s*kw_mask\(\);', src_clock) is not None, 'gint-cu: its handler masks first, as the OS\'s')
check(re.search(r'KIUDATA\[i\]\) return false', src_clock) is not None, 'gint-cu: never armed while a key is down')
check('r != 0x48 && r != 0x76' in src_clock, 'gint-cu: armed only with the OS\'s own KIUINTREG setting in place (read only)')

# ---------------------------------------------------------------- 3. OS functions gint-cu calls
src_os = read(os.path.join(GCU, 'src/cu/os.c'))
def fnv(img, parts):
    h = 0x811C9DC5
    for a, n in parts:
        for b in img[a - 0x80000000:a - 0x80000000 + n]:
            h = ((h ^ b) * 0x01000193) & 0xffffffff
    return h
po = re.findall(r'part_t p = \{ (0x[0-9A-F]+)u, (0x[0-9A-F]+) \};\s*if\(exact\(&p, 1, (0x[0-9A-F]+)u\)\)', src_os)
check(len(po) == 2, 'os.c: PowerOff for two OSes')
bats = re.findall(r'\{ (\d), (0x[0-9A-F]+)u, (0x[0-9A-F]+)u,\s*\{ ((?:\{ 0x[0-9A-F]+u, (?:0x)?[0-9A-F]+ \},?\s*)+)\}, (0x[0-9A-F]+)u \}', src_os)
check(len(bats) == 2, 'os.c: the battery parts for two OSes')
for ver, path in IMAGES + [('02.20 CU', os.path.join(CU, 'build/os-2.20-cu-876.bin')), ('02.00 CU', os.path.join(CU, 'build/os-2.00-cu-875.bin'))]:
    if not os.path.exists(path):
        continue
    img = open(path, 'rb').read()
    api = 3 if ver.startswith('02.20') else 2
    pa, pn, ph = po[0] if api == 3 else po[1]
    check(fnv(img, [(int(pa, 16), int(pn, 16))]) == int(ph, 16), '%s: PowerOff 0x%s hashes to os.c\'s constant' % (ver, pa[2:]))
    b = [x for x in bats if int(x[0]) == api]
    if b:
        parts = [(int(a, 16), int(n, 0)) for a, n in re.findall(r'\{ (0x[0-9A-F]+)u, ((?:0x)?[0-9A-F]+) \}', b[0][3])]
        check(fnv(img, parts) == int(b[0][4], 16), '%s: UpdateBatteryState + ADC reader hash to os.c\'s constant' % ver)
        adc = int(b[0][2], 16)
        check(parts[1][0] <= adc < parts[1][0] + parts[1][1], '%s: the ADC reader 0x%x lies in the hashed part' % (ver, adc))

# ---------------------------------------------------------------- 4. gint-cu's source
cfg = read(os.path.join(GCU, 'include/gint/config.h.in'))
check(re.search(r'#define GINT_CU 1\b', cfg) is not None, 'config.h.in: GINT_CU 1')
cuh = read(os.path.join(GCU, 'include/gint/cu.h'))
for fn in ('cu_clock_ticks', 'cu_wait_until', 'cu_keywake_available', 'cu_poweroff', 'clock_cu_set', 'clock_cu_restore',
           'dupdate_rect', 'dvram_double', 'cu_panic_regs', 'cu_log', 'cu_perf_ticks', 'gint_world_switch_batch',
           'cu_battery_state', 'cu_battery_adc'):
    check(re.search(r'\b%s\(' % fn, cuh) is not None, 'cu.h declares %s' % fn)
ovc = read(os.path.join(GCU, 'src/cpg/overclock.c'))
check(re.search(r'void cpg_set_overclock_setting\([^)]*\)\s*\{\s*if\(cpg_setting_is_current\(s\)\)\s*return;', ovc) is not None,
      'CPG: an unchanged setting is not written (no PLL relock, SDRAM mode set on each world switch)')
check(all(k in ovc for k in ('c.FLLFRQ == s->FLLFRQ', 'c.FRQCR == s->FRQCR', 'c.CS3WCR == s->CS3WCR', 'c.CS5aWCR == s->CS5aWCR')),
      'CPG: "unchanged" compares all ten registers')
r615 = read(os.path.join(GCU, 'src/r61524/r61524.c'))
check('!sr.BL && sr.IMASK < 3' in r615 and 'dma_transfer_wait(0);' in r615, 'dupdate: sleeps in the DMA wait only when its level-3 interrupt can be taken')
check(re.search(r'dma_transfer_atomic\(0, size, blocks', r615) is not None, 'dupdate: spins as before otherwise')
check('xmin == 0 && xmax == 395' in r615 and 'DMA_4B, 198 * rows' in r615, 'rect: a full-width band goes by DMA')
wld = read(os.path.join(GCU, 'src/kernel/world.c'))
check(wld.find('cu_world_leave();') < wld.find('gint_world_switch_out(gint_world_addin, gint_world_os);\n\n\tvoid *ILRAM')
      and 'cu_world_enter();' in wld, 'world switch: the clock is told before and after')
check('cu_poweroff(show_logo);' in wld and 'HWCALC_FXCG100' in wld, 'gint_poweroff(): the checked PowerOff on the fx-CG100 (never address 0)')
check('cu_batch_run' in wld, 'gint_world_switch_batch()')
check('rtc_ticks > counted' in src_clock and 'cu_offset += rtc_ticks - counted' in src_clock, 'clock: OS time added from the RTC, never backwards')
spd = read(os.path.join(GCU, 'src/cu/speed.c'))
check('0x1F011213' in spd and (0x1F001203 | 0x00010010) == 0x1F011213, 'speed: Fast = gint F4 FRQCR | the OS\'s reserved bits (clk1)')
check('0x0F111112' in spd, 'speed: Saver = the OS FRQCR with CPU /4 (clk1)')
check('s->FLLFRQ == 0x00004384 && s->FRQCR == 0x0F011112' in spd, 'speed: changes only from the OS\'s start-up clock')
pnc = read(os.path.join(GCU, 'src/cu/panic.c'))
check('KEYSC[0] & 0x0001' in pnc and 'R61524_CPU' in pnc, 'crash screen: AC read from the matrix, sent by the CPU (no DMA, no interrupt)')
check('_cu_panic_stack + 4096' in read(os.path.join(GCU, 'src/cu/panic_entry.s')), 'crash screen: a stack of its own')
check('cu_panic_install();' in read(os.path.join(GCU, 'src/kernel/kernel.c')), 'crash screen: installed at start')

# ---------------------------------------------------------------- 5. the toolchains and lib
inc1 = os.path.join(TC1, 'share/fxsdk/sysroot/sh3eb-elf/include/gint')
inc0 = os.path.join(TC0, 'share/fxsdk/sysroot/sh3eb-elf/include/gint')
check(re.search(r'#define GINT_CU 1', read(os.path.join(inc1, 'config.h'))) is not None, 'toolchain-gint1: GINT_CU in config.h')
check(os.path.exists(os.path.join(inc1, 'cu.h')), 'toolchain-gint1: gint/cu.h installed')
check('GINT_CU' not in read(os.path.join(inc0, 'config.h')) and not os.path.exists(os.path.join(inc0, 'cu.h')),
      'shared toolchain: unchanged (no GINT_CU, no cu.h)')
nm = os.path.join(TC1, 'bin/sh-elf-gcc-nm')   # the objects are LTO
def syms(lib):
    r = subprocess.run([nm, lib], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else ''
s1 = syms(os.path.join(TC1, 'share/fxsdk/sysroot/sh3eb-elf/lib/libgint-cg.a'))
s0 = syms(os.path.join(TC0, 'share/fxsdk/sysroot/sh3eb-elf/lib/libgint-cg.a'))
for s in ('_cu_clock_ticks', '_cu_wait_until', '_cu_poweroff', '_cu_panic_entry', '_dupdate_rect', '_gint_world_switch_batch', '_clock_cu_set'):
    check(re.search(r' [TW] %s$' % s, s1, re.M) is not None, 'toolchain-gint1 libgint-cg.a defines %s' % s)
check(s0 != '' and '_cu_clock_ticks' not in s0, 'shared libgint-cg.a: no cu_* (untouched)')
keys = read('../../lib/keys.c'); sysc = read('../../lib/sys.c')
check(re.search(r'#if defined\(GINT_CU\) \|\| defined\(KEYS_TICKLESS\).*#define KEY_IDLE\(left\) cg_idle_for.*#else\s*#define KEY_IDLE\(left\) cg_idle\(\)', keys, re.S) is not None,
      'keys.c: cg_idle_for only on GINT_CU; cg_idle() as before otherwise')
check(re.search(r'void cg_idle_for\(int ms\)\s*\{\s*#if defined\(GINT_CU\) && GINT_CU >= 1.*#else\s*\(void\)ms;\s*idle_tick\(\);', sysc, re.S) is not None,
      'sys.c: cg_idle_for() is the old tick without GINT_CU')
check(re.search(r'if\(g_cu\)\s*return cu_clock_ms\(\) - g_cu0;\s*#endif\s*return g_ms;', sysc) is not None, 'sys.c: cg_ms() real time on GINT_CU, the tick count otherwise')
check('timer_pause(g_timer);' in sysc and 'chord_step((int)(cg_ms() - t0));' in sysc, 'sys.c: the tick paused while asleep; the kill chord counted across the sleep')
check('cg_idle_plan(' in sysc and 'cg_idle_learn(' in sysc, 'sys.c: the policy is lib/idle.h (tested above)')
check('CG_TOOLCHAIN' in read('../../build.sh'), 'build.sh: CG_TOOLCHAIN picks the toolchain (default: the shared one)')
check(not re.search(r'GINT_CU', ''.join(read(os.path.join('../sim', f)) for f in os.listdir('../sim') if f.endswith(('.c', '.h')))),
      'the simulator does not define GINT_CU: every screen suite runs today\'s code')

cuc = read('../../cucheck/src/main.c')
check('#if defined(GINT_CU) && GINT_CU >= 1' in cuc and 'Built without gint-cu' in cuc,
      'cucheck (the calculator checks): gint-cu pages behind GINT_CU, a message otherwise')
check(all(f in cuc for f in ('cu_keywake_count', 'dupdate_rect', 'gint_world_switch_batch', 'clock_cu_set', 'cu_battery_adc', 'cu_poweroff', 'cu_log_tail')),
      'cucheck measures every gint-cu feature named in DEVICE-TODO')
g3a = '../CGOS.g3a'
if os.path.exists(g3a):
    check(os.path.getsize(g3a) < 2 * 1024 * 1024, 'CGOS.g3a under 2 MiB (%d B)' % os.path.getsize(g3a))

print('gint1test: passed %d of %d' % (ok, tot))
sys.exit(0 if ok == tot else 1)
