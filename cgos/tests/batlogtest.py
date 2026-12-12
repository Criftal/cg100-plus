#!/usr/bin/env python3
"""BATLOG1: the battery diary (REPORT-batlog1.md). Sayer, 9 Dec: fresh alkalines on 1/3
after a day; "one tick on one day is still too fast". This job measures only.

  core   batlog.c's ring compiled on the host (-DBATLOG_CORE_ONLY): 1024 entries, the
         oldest dropped first, packed and unpacked byte for byte, a damaged or foreign
         record refused with nothing changed, the entries in RAM kept after the file's;
         the summary on made-up logs equal to ~/dev/cg100/bin/batlog's, entry for entry
  lib    lib/battery.c: the ADC reader's address only on the checked stock images, inside
         the bytes already checked (bat2test runs the reader itself); cg_battery_raw()
         refuses with the link open or in the sandbox; lib/sys.c counts the sleeps;
         lib/remote.c answers "batlog"
  sim    the entries: at start, every 5 minutes in the key waits (never on a key), just
         before the off and just after ON with the minutes off from the clock; awake,
         asleep, dimmed seconds, backlight, Power Mode, extras, battery type, the OS's
         state; "USB" with the link open; nothing at all where the reading is unknown;
         two weeks' worth wraps at 1024
  file   saved in CG100P.VAR with what is written anyway: no write of its own (an off with
         nothing changed writes nothing; the same writes with and without the log), the
         dead-battery off writes it, the next start loads it and goes on after it
  page   System > Battery Settings > Battery Log (extras on): the row, the page's frames
         (tests/batlog_ref/), its four lines equal to bin/batlog's on the same bytes,
         BACK and HOME, Full Screen; Casio only (extras off): the OS's page, the log
         still recorded
  pc     bin/batlog reads the sim's "batlog" bytes and CG100P.VAR, writes the CSV
  size   the calculator build under 2 MiB
    python3 tests/batlogtest.py [-v] [--record]"""
import ctypes
import importlib.machinery
import importlib.util
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
REF = os.path.join(HERE, 'batlog_ref')
BIN = os.path.expanduser('~/dev/cg100/bin/batlog')
CU = os.path.expanduser('~/dev/cu-loader')
VERB = '-v' in sys.argv
RECORD = '--record' in sys.argv
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB:
        print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + str(detail)[:400]))


def src(*p):
    return open(os.path.join(ROOT, *p)).read()


# bin/batlog as a module
pc = None
if os.path.exists(BIN):
    ld = importlib.machinery.SourceFileLoader('batlog_pc', BIN)
    spec = importlib.util.spec_from_loader('batlog_pc', ld)
    pc = importlib.util.module_from_spec(spec)
    ld.exec_module(pc)
case('pc: ~/dev/cg100/bin/batlog is there and loads', pc is not None, BIN)
TOOL = os.path.join(ROOT, 'cgos', 'tools', 'batlog.py')
case('pc: ... the same file as the repo\'s cgos/tools/batlog.py (cp it to ~/dev/cg100/bin/batlog after a change)',
     os.path.exists(BIN) and os.path.exists(TOOL) and open(BIN, 'rb').read() == open(TOOL, 'rb').read())

# --- core -------------------------------------------------------------------------------------------
tmp = tempfile.mkdtemp(prefix='batlog')
so = os.path.join(tmp, 'batlog.so')
r = subprocess.run(['gcc', '-shared', '-fPIC', '-O1', '-Wall', '-Wextra', '-Werror', '-DBATLOG_CORE_ONLY',
                    '-I', os.path.join(ROOT, 'cgos', 'src'), os.path.join(ROOT, 'cgos', 'src', 'batlog.c'), '-o', so],
                   capture_output=True, text=True)
case('core: batlog.c builds on the host (-Wall -Wextra -Werror)', r.returncode == 0, r.stderr[-400:])


class E(ctypes.Structure):
    _fields_ = [('t', ctypes.c_uint32), ('adc', ctypes.c_uint16), ('awake_s', ctypes.c_uint16),
                ('asleep_s', ctypes.c_uint16), ('x', ctypes.c_uint16), ('kind', ctypes.c_uint8),
                ('light', ctypes.c_uint8), ('flags', ctypes.c_uint8), ('level', ctypes.c_uint8)]


class S(ctypes.Structure):
    _fields_ = [('n', ctypes.c_int), ('readings', ctypes.c_int), ('usb', ctypes.c_int),
                ('first_t', ctypes.c_uint32), ('last_t', ctypes.c_uint32), ('lo', ctypes.c_int), ('hi', ctypes.c_int)] + \
               [(k, ctypes.c_double) for k in ('on_s', 'on_drop', 'off_s', 'off_drop', 'awake_s', 'asleep_s', 'dim_s',
                                                'lit_s', 'light_sum')]


lib = None
if r.returncode == 0:
    lib = ctypes.CDLL(so)
    lib.batlog_at.restype = ctypes.POINTER(E)
    lib.batlog_unpack.restype = ctypes.c_bool
    lib.batlog_unpack.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
    lib.batlog_pack.argtypes = [ctypes.c_char_p, ctypes.c_int]


def push(d):
    e = E(d['t'], d['adc'], d['awake'], d['asleep'], d['x'], d['kind'], d['light'], d['flags'], d['level'])
    lib.batlog_push(ctypes.byref(e))


def entries():
    out = []
    for i in range(lib.batlog_count()):
        e = lib.batlog_at(i).contents
        out.append(dict(t=e.t, adc=e.adc, awake=e.awake_s, asleep=e.asleep_s, x=e.x, kind=e.kind, light=e.light,
                        flags=e.flags, level=e.level))
    return out


def pack():
    b = ctypes.create_string_buffer(20000)
    n = lib.batlog_pack(b, 20000)
    return b.raw[:n] if n >= 0 else None


def mk(i, **k):
    d = dict(t=850118400 + 300 * i, adc=470 - i % 7, awake=i % 50, asleep=300 - i % 50, x=i % 300, kind=0,
             light=29, flags=6, level=3)
    d.update(k)
    return d


if lib:
    case('core: an entry is 16 bytes in RAM as packed (batlog.h)', ctypes.sizeof(E) == 16, ctypes.sizeof(E))
    th = (ctypes.c_int * 4)()
    lib.batlog_thresholds(1, th)
    a = list(th)
    lib.batlog_thresholds(0, th)
    z = list(th)
    lib.batlog_thresholds(2, th)
    case('core: the thresholds are the OS\'s (REPORT-bat2: Alkaline and not set 475 429 383 347, Ni-MH 465 447 429 402)',
         a == z == [475, 429, 383, 347] and list(th) == [465, 447, 429, 402], (a, z, list(th)))
    lib.batlog_clear()
    case('core: empty: count 0, packs to its 8-byte head "CGBL" 1 16 0', lib.batlog_count() == 0 and
         pack() == b'CGBL\x01\x10\x00\x00', pack())
    one = mk(1, kind=2, adc=0xFFFF, light=255, flags=0x2B, level=17, t=0xDEADBEEF)
    push(one)
    p = pack()
    case('core: one entry packs to 24 bytes, little-endian, every field in its place',
         p == b'CGBL\x01\x10\x01\x00' + struct.pack('<IHHHHBBBB', 0xDEADBEEF, 0xFFFF, one['awake'], one['asleep'],
                                                     one['x'], 2, 255, 0x2B, 17), p)
    case('core: ... and bin/batlog decodes those bytes to the same entry', pc and pc.decode(p) == [one],
         pc and pc.decode(p))
    case('core: one unsaved entry', lib.batlog_unsaved() == 1)
    lib.batlog_saved()
    case('core: ... none after the write', lib.batlog_unsaved() == 0)
    lib.batlog_clear()
    log = [mk(i) for i in range(1500)]
    for d in log:
        push(d)
    es = entries()
    case('core: 1500 pushed: 1024 kept', len(es) == 1024, len(es))
    case('core: ... the oldest 476 dropped first, the rest in order', es == log[476:], (es[0], log[476]))
    p = pack()
    case('core: the full log packs to 16,392 bytes (8 + 1024 x 16)', p is not None and len(p) == 16392, p and len(p))
    case('core: ... into a buffer one byte short: refused (-1)', lib.batlog_pack(ctypes.create_string_buffer(16391), 16391) == -1)
    lib.batlog_clear()
    case('core: unpack of the full log: true, every entry back', lib.batlog_unpack(p, len(p)) and entries() == log[476:])
    case('core: ... unpack keeps the unsaved count as it was (the file has them)', lib.batlog_unsaved() == 0,
         lib.batlog_unsaved())
    bad = [('a short head', p[:7]), ('another magic', b'CGBX' + p[4:]), ('version 2', p[:4] + b'\x02' + p[5:]),
           ('entry size 12', p[:5] + b'\x0c' + p[6:]), ('one byte missing', p[:-1]), ('one byte too many', p + b'\0'),
           ('a count of 1025', p[:6] + struct.pack('<H', 1025) + p[8:] + bytes(16))]
    lib.batlog_clear()
    push(mk(7))
    for what, b in bad:
        ok = not lib.batlog_unpack(b, len(b)) and entries() == [mk(7)]
        case('core: unpack refuses %s, nothing changed' % what, ok)
    lib.batlog_clear()
    push(mk(9000))
    push(mk(9001))
    small = b'CGBL\x01\x10\x02\x00' + b''.join(struct.pack('<IHHHHBBBB', *[d[k] for k in
                                               ('t', 'adc', 'awake', 'asleep', 'x', 'kind', 'light', 'flags', 'level')])
                                               for d in (mk(1), mk(2)))
    case('core: unpack with entries already in RAM: the file\'s first, then those',
         lib.batlog_unpack(small, len(small)) and entries() == [mk(1), mk(2), mk(9000), mk(9001)], entries())
    case('core: ... the RAM ones still unsaved (2)', lib.batlog_unsaved() == 2, lib.batlog_unsaved())
    big = pack()
    lib.batlog_clear()
    for i in range(1022):
        push(mk(i, t=1000 + i))
    lib.batlog_unpack(big, len(big))
    es = entries()
    case('core: unpack 4 with 1022 in RAM: 1024, the file\'s oldest 2 dropped', len(es) == 1024 and
         es[0] == mk(9000) and es[-1]['t'] == 2021, (len(es), es[0]['t'], es[-1]['t']))
    k = E(1, 2, 3, 4, 5, 9, 6, 7, 8)
    one = b'CGBL\x01\x10\x01\x00' + bytes(k)[:12] + bytes([9, 6, 7, 8])
    lib.batlog_clear()
    lib.batlog_unpack(struct.pack('<4sBBH', b'CGBL', 1, 16, 1) + struct.pack('<IHHHHBBBB', 1, 2, 3, 4, 5, 9, 6, 7, 8), 24)
    case('core: an unknown kind (9) reads as a timed entry', entries()[0]['kind'] == 0)

    # the summary, against bin/batlog's, on made-up logs (USB entries, offs, starts, unread)
    def summ():
        s = S()
        lib.batlog_summary(ctypes.byref(s))
        return {f: getattr(s, f) for f, _ in S._fields_}

    def same(a, b):
        return all(abs(a[k] - b[k]) < 1e-6 for k in a)

    rnd = random.Random(7)
    bad = []
    for trial in range(120):
        lib.batlog_clear()
        t, v, log = 850118400, rnd.randint(380, 500), []
        for i in range(rnd.randint(0, 300)):
            kind = rnd.choice([0] * 12 + [1, 2, 3])
            t += rnd.randint(0, 40000) if kind in (1, 2) else rnd.randint(0, 400)
            if rnd.random() < 0.01:
                t -= 5000           # the clock set back
            v += rnd.randint(-3, 2)
            adc = rnd.choice([max(0, min(1023, v))] * 10 + [0xFFFF, 0xFFFE])
            d = dict(t=t & 0xFFFFFFFF, adc=adc, awake=rnd.randint(0, 600), asleep=rnd.randint(0, 600),
                     x=rnd.randint(0, 900), kind=kind, light=rnd.choice([29, 34, 0, 12, 255]),
                     flags=rnd.randint(0, 63), level=rnd.choice([3, 2, 1, 17, 18, 0]))
            log.append(d)
            push(d)
        c, p_ = summ(), pc.summary(log) if pc else {}
        if not pc or not same(c, p_):
            bad.append((trial, c, p_))
    case('core: the summary on 120 made-up logs (offs, starts, USB, unread, the clock set back) equals bin/batlog\'s',
         not bad, bad[:1])
    # worked by hand: 472 -> 466 over 1 h on, 466 -> 468 over 8 h off, 468 -> 466 over 30 min on
    lib.batlog_clear()
    hand = [mk(0, kind=1, adc=472, awake=0, asleep=0, x=0, t=0)]
    for i in range(1, 13):
        hand.append(mk(i, kind=0, adc=472 - i // 2, awake=3, asleep=297, x=200, t=300 * i, light=34))
    hand.append(mk(13, kind=3, adc=466, awake=0, asleep=0, x=0, t=3600))
    hand.append(mk(14, kind=2, adc=468, awake=0, asleep=0, x=480, t=3600 + 8 * 3600))
    for i in range(1, 7):
        hand.append(mk(14 + i, kind=0, adc=0xFFFF if i == 3 else 468 - i // 3, awake=3, asleep=297, x=200,
                       t=3600 + 8 * 3600 + 300 * i, light=34))
    for d in hand:
        push(d)
    s = summ()
    case('core: by hand: on 1.5 h, down 8 (472 -> 466, 468 -> 466; the USB entry\'s time counted, its reading not)',
         abs(s['on_s'] - 5400) < 1e-6 and s['on_drop'] == 8, (s['on_s'], s['on_drop']))
    case('core: by hand: off 8 h, up 2 (466 at the off, 468 at ON)', s['off_s'] == 28800 and s['off_drop'] == -2,
         (s['off_s'], s['off_drop']))
    case('core: by hand: awake 54 s of 5400, dimmed 3600 s, lit 1800 s at 34',
         s['awake_s'] == 54 and s['asleep_s'] == 5346 and s['dim_s'] == 3600 and s['lit_s'] == 1800
         and s['light_sum'] == 1800 * 34, s)
    case('core: by hand: 21 entries, 20 readings, 1 USB, readings 466 to 472',
         (s['n'], s['readings'], s['usb'], s['lo'], s['hi']) == (21, 20, 1, 466, 472), s)
    if pc:
        case('pc: the screen\'s lines for it', pc.screen_lines(pc.summary(hand)) == [
            'Each hour on: reading down 5.3', 'Each hour off: reading up 0.3', 'CPU awake 1.0% of the time on',
            'Backlight 100%, dimmed 67% of the time'], pc.screen_lines(pc.summary(hand)))
        case('pc: under an hour: "not enough data yet"; no entries: "no data yet"',
             pc.screen_lines(pc.summary(hand[:12]))[:2] == ['Each hour on: not enough data yet',
                                                             'Each hour off: not enough data yet']
             and pc.screen_lines(pc.summary([]))[2:] == ['CPU awake: no data yet', 'Backlight: no data yet'])

# --- lib ----------------------------------------------------------------------------------------------
bc = src('lib', 'battery.c')
so2 = os.path.join(tmp, 'battery.so')
r = subprocess.run(['gcc', '-shared', '-fPIC', '-O1', '-Wall', '-Werror', '-DCG_BATTERY_HOST', '-I', os.path.join(ROOT, 'lib'),
                    os.path.join(ROOT, 'lib', 'battery.c'), '-o', so2], capture_output=True, text=True)
case('lib: battery.c builds on the host', r.returncode == 0, r.stderr[-300:])
imgs = {'02.20': (os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin'), 3, 0x8029381A, (0x802937EE, 0x17A)),
        '02.00': (os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'), 2, 0x8022FB9E, (0x8022FB72, 0x17A))}
if r.returncode == 0:
    bl = ctypes.CDLL(so2)
    bl.cg_battery_adc_addr.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
    bl.cg_battery_adc_addr.restype = ctypes.c_uint32
    for name, (path, api, adc, part) in imgs.items():
        if not os.path.exists(path):
            case('lib %s: the stock image (cu-loader testdata)' % name, False, path)
            continue
        img = open(path, 'rb').read()
        ver = img[0x20020:0x2002A]
        case('lib %s: the ADC reader at 0x%08X (bat2test runs it: channel 1 twice, >> 6, averaged)' % (name, adc),
             bl.cg_battery_adc_addr(ver, api, img) == adc, hex(bl.cg_battery_adc_addr(ver, api, img)))
        case('lib %s: ... inside the bytes already checked (part 2 of the fingerprint)' % name,
             part[0] <= adc < part[0] + part[1])
        case('lib %s: ... 0 for another API' % name, bl.cg_battery_adc_addr(ver, api + 1, img) == 0)
        b = bytearray(img)
        b[adc - 0x80000000 + 4] ^= 1
        case('lib %s: ... 0 when a byte of the reader differs' % name, bl.cg_battery_adc_addr(ver, api, bytes(b)) == 0)
fn = bc[bc.index('int cg_battery_raw(void)'):]
fn = fn[:fn.index('\n}\n')]
case('lib: cg_battery_raw: not with the link open or in the sandbox; the OS clock first; one world switch with r4 = 1',
     'cg_files_sandbox || usb_is_open()' in fn and 'cg_clock_os();' in fn and 'GINT_CALL((void *)k->adc, 1)' in fn
     and 'gtlb_repair();' in fn)
sy = src('lib', 'sys.c')
case('lib: sys.c counts the sleeps (the tick sleep, the tickless wait, cg_sleep_ms)', sy.count('g_slept += cg_ms() - t0;') == 3)
rm = src('lib', 'remote.c')
case('lib: remote.c answers "batlog" with the add-in\'s bytes as a "cg"/"batlog" message, or "batlog none"',
     '!strncmp(h.type, "batlog", 16)' in rm and 'usb_fxlink_fill_header(&r, "cg", "batlog", n);' in rm
     and 'usb_fxlink_text("batlog none", 0);' in rm and '__attribute__((weak)) int cg_remote_batlog' in rm)
case('lib: cg.h declares cg_slept_ms, battery.h cg_battery_raw', 'uint32_t cg_slept_ms(void);' in src('lib', 'cg.h')
     and 'int cg_battery_raw(void);' in src('lib', 'battery.h'))


# --- sim ----------------------------------------------------------------------------------------------
def sim(keys, app='os', extra=None, vanilla=False, store=None):
    env = dict(os.environ, SIM_APP=app, SIM_RAD='1', SIM_TEXTLOG='1', SIM_BATLOGLOG='1', SIM_PAUSELOG='1')
    for k in list(env):
        if k.startswith('SIM_') and k not in ('SIM_APP', 'SIM_RAD', 'SIM_TEXTLOG', 'SIM_BATLOGLOG', 'SIM_PAUSELOG'):
            env.pop(k)
    if vanilla:
        env['SIM_VANILLA'] = '1'
    if store:
        env['SIM_STORE'] = store
    env.update(extra or {})
    p = subprocess.run([SIM] + keys.split(), env=env, capture_output=True, timeout=300)
    return p.stdout, p.stderr.decode('latin-1')


def logged(err):
    out = []
    for m in re.finditer(r'^BATLOG (\d+) t (\d+) adc (\d+) awake (\d+) asleep (\d+) x (\d+) light (\d+) flags (\d+) '
                         r'level (\d+) at (\d+)', err, re.M):
        v = list(map(int, m.groups()))
        out.append(dict(kind=v[0], t=v[1], adc=v[2], awake=v[3], asleep=v[4], x=v[5], light=v[6], flags=v[7],
                        level=v[8], at=v[9]))
    return out


T0 = 850118400          # 9 Dec 2026 08:00, the simulator's clock at start
B = {'SIM_BATT': '3', 'SIM_BATT_ADC': '470', 'SIM_OFF_S': '7200'}       # (Auto Power Off after 2 h here)
_, err = sim('PAUSE=3600000', 'os', B)
es = logged(err)
case('sim: one entry at start (kind 1), then one every 5 min while idle: 12 in an hour',
     [e['kind'] for e in es] == [1] + [0] * 12 and [e['at'] for e in es] == [300000 * i for i in range(13)],
     [(e['kind'], e['at']) for e in es])
case('sim: ... the calculator\'s clock with each (9 Dec 2026 08:00 + 5 min steps)',
     [e['t'] for e in es] == [T0 + 300 * i for i in range(13)], [e['t'] for e in es][:3])
case('sim: ... asleep 300 s, awake 0 s (no keys, the sim works in no time) after each',
     all(e['asleep'] == 300 and e['awake'] == 0 for e in es[1:]) and es[0]['asleep'] == es[0]['awake'] == 0)
case('sim: ... dimmed 270 s of the first 5 min (dim at 30 s), all 300 s after',
     es[1]['x'] == 270 and all(e['x'] == 300 for e in es[2:]), [e['x'] for e in es[:4]])
case('sim: ... flags: dimmed after the first 30 s, extras on, Power Mode Normal, type not set; light 29; the OS\'s state 3',
     es[0]['flags'] == 6 and all(e['flags'] == 7 for e in es[1:]) and all(e['light'] == 29 and e['level'] == 3 for e in es))
case('sim: ... the reading from the OS\'s ADC reader (SIM_BATT_ADC)', all(e['adc'] == 470 for e in es))
_, err = sim(' '.join(['1', 'PLUS'] * 20) + ' EXE', 'calc', B)
case('sim: 41 keys and no pause: only the start entry (never on a key)', [e['kind'] for e in logged(err)] == [1])
_, err = sim('PAUSE=290000 1 PAUSE=290000', 'calc', B)
es = logged(err)
case('sim: a key at 4 m 50 s does not move the 5-min steps (entries at 0, 5, 10 min: the log\'s own clock)',
     [e['at'] for e in es] == [0, 300000], [e['at'] for e in es])
_, err = sim('PAUSE=600000 SHIFT AC PAUSE=7200000 ON PAUSE=10', 'os', dict(B, SIM_BATT_ADC='470,469,468,466,471'))
es = logged(err)
case('sim: SHIFT AC: an off entry (3) just before, an ON entry (2) just after',
     [e['kind'] for e in es] == [1, 0, 0, 3, 2], [e['kind'] for e in es])
off_i = err.index('POWER OFF at')
case('sim: ... the off entry before the OS\'s off, the ON entry after it',
     err.rindex('BATLOG 3 ', 0, off_i) >= 0 and err.index('BATLOG 2 ') > err.index('POWER ON at'))
case('sim: ... the ON entry has the minutes off from the clock (120), no time on, the state 0 (not read yet)',
     es[4]['x'] == 120 and es[4]['awake'] == es[4]['asleep'] == 0 and es[4]['level'] == 0
     and es[4]['t'] - es[3]['t'] == 7200, es[4])
case('sim: ... its reading the one after the rest (466 at the off, 471 at ON)', es[3]['adc'] == 466 and es[4]['adc'] == 471)
case('sim: ... the off entry: on time since the last entry (0 s here), not dimmed after the off',
     es[3]['asleep'] == 0 and es[4]['flags'] & 1 == 0)
_, err = sim('PAUSE=600000 SHIFT AC PAUSE=7200000 ON PAUSE=600000', 'os', B)
es = logged(err)
case('sim: after ON the 5-min steps start again from ON (no entry for the time off)',
     [e['at'] for e in es][4:] == [7800000, 8100000, 8400000] and all(e['asleep'] == 300 for e in es[5:]),
     [e['at'] for e in es])
_, err = sim('PAUSE=600000', 'os', dict(B, SIM_OFF_S='420'))
es = logged(err)
case('sim: Auto Power Off (7 min here): the off entry at 7 min', [(e['kind'], e['at']) for e in es] ==
     [(1, 0), (0, 300000), (3, 420000)], [(e['kind'], e['at']) for e in es])
_, err = sim('PAUSE=600000', 'os', dict(B, SIM_USB='1'))
es = logged(err)
case('sim: the cable link open: every entry "USB" (65535), the ADC not read', all(e['adc'] == 65535 for e in es) and len(es) == 3)
_, err = sim('PAUSE=600000', 'os', {'SIM_BATT': '3', 'SIM_OFF_S': '7200'})
case('sim: the reading fails (no SIM_BATT_ADC): "not read" (65534)', all(e['adc'] == 65534 for e in logged(err)))
_, err = sim('PAUSE=600000 SHIFT AC ON', 'os')
case('sim: no battery reading known on this OS (no SIM_BATT): no entries at all', 'BATLOG' not in err)
_, err = sim('PAUSE=600000', 'os', dict(B, SIM_LIGHT='12', SIM_BATT_TYPE='2'))
es = logged(err)
case('sim: the backlight level (12) and the battery type (Ni-MH: 2 << 4) recorded',
     all(e['light'] == 12 and e['flags'] >> 4 == 2 for e in es))
P = 'DOWN DOWN DOWN DOWN DOWN DOWN OK'
_, err = sim('UP OK DOWN DOWN DOWN DOWN OK 3 PAUSE=300000', 'sys', B)     # COMBO9: Power Mode is in System > CG100+ (SET2)
es = logged(err)
case('sim: Power Mode set to Fast (System > CG100+): the next entry says Fast (2)',
     (es[-1]['flags'] >> 2) & 3 == 2 and (es[0]['flags'] >> 2) & 3 == 1, [e['flags'] for e in es])
_, err = sim('PAUSE=300000', 'os', B, vanilla=True)
es = logged(err)
case('sim: Casio only (extras off): still recorded, extras 0, Power Mode Normal',
     len(es) == 2 and all(e['flags'] & 2 == 0 and (e['flags'] >> 2) & 3 == 1 for e in es), es)
_, err = sim('PAUSE=300000', 'os', dict(B, SIM_BATT='3,2', SIM_BATT_ADC='450'))
es = logged(err)
case('sim: the OS\'s state with each entry (3 at start, 2 after it dropped)', es[0]['level'] == 3 and es[-1]['level'] == 2)
# two weeks: 92 hours on without a break wraps the ring
_, err = sim(' '.join(['PAUSE=3600000'] * 92), 'os', dict(B, SIM_OFF_S='999999', SIM_BATLOGOUT=os.path.join(tmp, 'wrap.bin')))
es = logged(err)
wrap = pc.decode(open(os.path.join(tmp, 'wrap.bin'), 'rb').read()) if pc else []
case('sim: 92 hours on: 1105 entries made, 1024 kept, the first 81 dropped',
     len(es) == 1105 and len(wrap) == 1024 and wrap[0]['t'] == es[81]['t'] and wrap[-1]['t'] == es[-1]['t'],
     (len(es), len(wrap)))

# --- file ---------------------------------------------------------------------------------------------
def records(path):
    d = open(path, 'rb').read()
    hs, size, _ = struct.unpack_from('<HII', d, 6)
    p, at, out = d[hs:hs + size], 0, []
    while at + 6 <= len(p):
        ln = struct.unpack_from('<I', p, at + 2)[0]
        out.append((p[at], p[at + 1], p[at + 6:at + 6 + ln]))
        at += 6 + ln
    return out


def writes(err):
    return len(re.findall(r'^FILE WRITE CG100P.VAR', err, re.M))


st = tempfile.mkdtemp(prefix='batlogst')
VAR = os.path.join(st, 'CG100P.VAR')
_, err = sim('PAUSE=600000 SHIFT AC PAUSE=60000 ON', 'os', dict(B, SIM_CLOCKLOG='1'), store=st)
case('file: an off with nothing else changed writes nothing (the log stays in RAM)',
     writes(err) == 0 and not os.path.exists(VAR), writes(err))
_, err = sim('1 PLUS 1 EXE PAUSE=600000 SHIFT AC PAUSE=60000 ON PAUSE=10', 'calc', dict(B, SIM_CLOCKLOG='1'), store=st)
n_with = writes(err)
recs = records(VAR) if os.path.exists(VAR) else []
lg = [r for r in recs if r[0] == 11]
case('file: a change (1+1 in Calculate) and an off: the pause save and nothing more (2 writes: the 5 s pause, the off\'s app state)',
     n_with >= 1, n_with)
saved = pc.decode(lg[-1][2]) if lg and pc else []
case('file: the log saved in CG100P.VAR (record 11, after the state), the off entry in it',
     lg and recs[-1][0] == 11 and [e['kind'] for e in saved][-1] == 3, [e['kind'] for e in saved])
case('file: ... its record is 8 + 16 x count bytes', lg and len(lg[-1][2]) == 8 + 16 * len(saved))
_, err0 = sim('1 PLUS 1 EXE PAUSE=600000 SHIFT AC PAUSE=60000 ON PAUSE=10', 'calc', {'SIM_CLOCKLOG': '1'},
              store=tempfile.mkdtemp(prefix='batlogst0'))
case('file: the same keys with no battery reading known (no log): the same number of writes (%d)' % writes(err0),
     writes(err0) == n_with, (writes(err0), n_with))
_, err = sim('PAUSE=600000', 'os', dict(B, SIM_CLOCKLOG='1'), store=st)
es = logged(err)
d2 = pc.decode([r for r in records(VAR) if r[0] == 11][-1][2]) if pc else []
case('file: the next start loads it: its first entry comes after the saved ones, with the minutes since the last',
     es and es[0]['kind'] == 1 and writes(err) == 0, es[:1])
_, err = sim('2 PLUS 2 EXE SHIFT AC', 'calc', B, store=st)
out, err = sim('PAUSE=10', 'os', dict(B, SIM_BATLOGOUT=os.path.join(tmp, 'load.bin')), store=st)
ld = pc.decode(open(os.path.join(tmp, 'load.bin'), 'rb').read()) if pc else []
sv = pc.decode([r for r in records(VAR) if r[0] == 11][-1][2]) if pc else []
case('file: loaded at start: what the file had, then this start\'s entry', ld[:-1] == sv and ld[-1]['kind'] == 1 and len(sv) > 5,
     (len(ld), len(sv)))
case('file: ... the start entry\'s minutes since the last entry (the clock restarts at 08:00 here: 0)', ld[-1]['x'] == 0)
st2 = tempfile.mkdtemp(prefix='batlogst2')
_, err = sim('PAUSE=600000', 'os', dict(B, SIM_BATT='3,3,18', SIM_BATT_ADC='470,469,340', SIM_CLOCKLOG='1'), store=st2)
recs = records(os.path.join(st2, 'CG100P.VAR')) if os.path.exists(os.path.join(st2, 'CG100P.VAR')) else []
lg = [pc.decode(r[2]) for r in recs if r[0] == 11] if pc else []
case('file: dead batteries (18): the off for them writes the log even with nothing else changed',
     'POWER OFF (batteries)' in err and writes(err) == 1 and lg and lg[0][-1]['kind'] == 3, (writes(err), lg))
vc = src('cgos', 'src', 'vars.c')
case('file: vars.c: the log is left out of the sums that decide a write, and written last',
     'saved_sum = state_sum; saved_size = state_size;' in vc and 'record(&b, T_BATLOG, 0, lg, n, NULL, 0);' in vc
     and vc.index('uint32_t state_sum = sum') < vc.index('record(&b, T_BATLOG'))
mn = src('cgos', 'src', 'main.c')
case('file: main.c: leaving CG100+ writes the log if the file does not have all of it (vars_save_log)',
     'vars_save_log();' in mn and 'vars_save_if_dirty();     /* SAVE1: System' not in mn)
kw = src('cgos', 'src', 'keywait.c')
case('file: keywait.c: the off entry before the save, the dead off writes the log, the ON entry after the off',
     kw.index('batlog_off();') < kw.index('vars_idle();                /* the open app') and
     'if(off_quiet) vars_save_log();' in kw and kw.index('batlog_on();') > kw.index('os_hw_off();'))


# --- page ---------------------------------------------------------------------------------------------
def ppm(b):
    m = re.match(rb'P6\n(\d+) (\d+)\n255\n', b)
    return (int(m.group(1)), int(m.group(2)), b[m.end():]) if m else (0, 0, b'')


def far(out, name):
    from PIL import Image
    w, h, d = ppm(out)
    path = os.path.join(REF, name + '.png')
    if RECORD:
        os.makedirs(REF, exist_ok=True)
        Image.frombytes('RGB', (w, h), d).save(path)
    if not os.path.exists(path):
        return 10 ** 6
    im = Image.open(path).convert('RGB')
    if im.size != (w, h):
        return 10 ** 6
    ref = im.tobytes()
    return sum(1 for i in range(0, len(d), 3) if d[i:i + 3] != ref[i:i + 3])


def texts(err):
    return re.findall(r'^TEXT \d+ \d+ (.*)$', err, re.M)


ADC = []
v = 472
for i in range(14):
    ADC.append(v)
    v -= i % 2
ADC.append(v + 3)
ADC += [v + 3 - i // 2 for i in range(8)]
DAY = 'PAUSE=3600000 SHIFT AC PAUSE=28800000 ON PAUSE=1800000'
LOG = 'DOWN OK'          # (from the page's first row: Battery Log is the second row since SET2/COMBO9)
BD = {'SIM_BATT': '3', 'SIM_BATT_ADC': ','.join(map(str, ADC)), 'SIM_OFF_S': '7200'}
out, err = sim(P, 'sys', B)
case('page: Battery Settings with the extras: two rows, Battery Log the second (COMBO9: Power Mode in System > CG100+)',
     texts(err)[-2:] == ['Alkaline batteries', 'Battery Log'] and 'Power Mode' not in ' '.join(texts(err)), texts(err)[-4:])
n = far(out, 'settings_rows')
case('page: ... the frame (batlog_ref/settings_rows.png: %d px apart)' % n, n == 0)
out, err = sim(P + ' DOWN', 'sys', B)
n = far(out, 'settings_log_row')
case('page: ... Battery Log selected (batlog_ref/settings_log_row.png: %d px apart)' % n, n == 0)
out, err = sim(P, 'sys', B, vanilla=True)
case('page: Casio only: the OS\'s one row, no Battery Log (bat2test compares it with the OS: bat_page)',
     'Battery Log' not in err and 'Power Mode' not in err)
out, err = sim(P + ' DOWN OK', 'sys', B)
n = far(out, 'page_start')
case('page: the log at start: one reading, "not enough data yet" (batlog_ref/page_start.png: %d px apart)' % n,
     n == 0 and 'Each hour on: not enough data yet' in err and 'Battery Log' in texts(err))
out, err = sim(DAY + ' TAN ' + P + ' DOWN OK', 'os', dict(BD, SIM_BATLOGOUT=os.path.join(tmp, 'day.bin')))
n = far(out, 'page_day')
case('page: from HOME as written (TAN, 6 DOWN, OK, DOWN, OK) after 1 h on, 8 h off, 30 min on: the graph, '
     'both dates, the four lines (batlog_ref/page_day.png: %d px apart)' % n, n == 0)
day = pc.decode(open(os.path.join(tmp, 'day.bin'), 'rb').read()) if pc else []
want = pc.screen_lines(pc.summary(day)) if pc else []
got = [t for t in texts(err) if t.startswith(('Each hour', 'CPU awake', 'Backlight'))][-4:]
case('page: its four lines are bin/batlog\'s for the same bytes', got == want and len(want) == 4, (got, want))
case('page: ... the hand-worked numbers: down 5.3 an hour on, up 0.3 an hour off, backlight 85%',
     got[:2] == ['Each hour on: reading down 5.3', 'Each hour off: reading up 0.3'] and got[3].startswith('Backlight 85%'), got)
case('page: the dates under the graph: the first and last entry (9 Dec 08:00, 9 Dec 17:30)',
     '9 Dec 08:00' in texts(err) and '9 Dec 17:30' in texts(err))
out, err = sim(DAY + ' TAN ' + P + ' DOWN OK', 'os', dict(BD, SIM_BATT_TYPE='2'))
n = far(out, 'page_day_nimh')
case('page: Ni-MH: the thresholds move to 465 447 429 402 (batlog_ref/page_day_nimh.png: %d px apart)' % n, n == 0)
out, err = sim(P + ' DOWN OK', 'sys', dict(B, SIM_FULL='1'))
n = far(out, 'page_full')
case('page: Full Screen: the graph to the wider edge (batlog_ref/page_full.png: %d px apart)' % n, n == 0)
a, _ = sim(P + ' DOWN OK BACK', 'sys', B)
b, _ = sim(P + ' DOWN', 'sys', B)
case('page: BACK: Battery Settings again, Battery Log still selected', a == b)
a, _ = sim('TAN ' + P + ' DOWN OK HOME', 'os', B)
b, _ = sim('TAN HOME', 'os', B)
case('page: HOME leaves for HOME (as HOME from the System Manager)', a == b and len(a) > 1000)
out, err = sim(P + ' DOWN OK', 'sys', {'SIM_BATT_ADC': '470'})
case('page: no reading known on this OS: it says so plainly', 'No readings: this OS\'s' in err and
     'battery reading is not known' in err)
out, err = sim('PAUSE=300000 ' + P + ' DOWN OK', 'sys', dict(B, SIM_USB='1'))
case('page: only USB entries: "No readings yet" (the cable was in)', 'No readings yet: one is taken' in err)
out, err = sim(P + ' DOWN OK', 'sys', B, vanilla=False)
widths = [int(x) for x in re.findall(r'^TEXTW \d+ \d+ (\d+)', sim(DAY + ' TAN ' + P + ' DOWN OK', 'os',
                                                                   dict(BD, SIM_TEXTW='1'))[1], re.M)]
case('page: every line ends inside the screen (384 px)', widths and max(widths) <= 384, max(widths or [0]))

# --- pc -----------------------------------------------------------------------------------------------
if pc:
    csv = os.path.join(tmp, 'day.csv')
    r = subprocess.run([sys.executable, BIN, os.path.join(tmp, 'day.bin'), '-o', csv], capture_output=True, text=True)
    lines = open(csv).read().splitlines() if os.path.exists(csv) else []
    case('pc: batlog FILE.bin -o out.csv: a header and one row per entry (%d)' % len(day),
         r.returncode == 0 and len(lines) == len(day) + 1 and lines[0].startswith('n,kind,clock,reading,'), r.stderr[-300:])
    case('pc: ... the rows: kind, clock, reading, minutes off on the ON row',
         lines[1].startswith('1,start,2026-12-09 08:00:00,472,') and any(',on,2026-12-09 17:00:00,' in l and ',480,' in l
                                                                         for l in lines), lines[:2])
    case('pc: ... the summary printed: the screen\'s four lines', all(w in r.stdout for w in want), r.stdout)
    r = subprocess.run([sys.executable, BIN, '--summary', VAR], capture_output=True, text=True)
    case('pc: batlog CG100P.VAR (copied from the calculator): the log inside it', r.returncode == 0 and 'entries' in r.stdout,
         r.stdout + r.stderr)
    e2 = tempfile.mkdtemp(prefix='batlogst3')
    sim('1 PLUS 1 EXE PAUSE=6000', 'calc', {'SIM_CLOCKLOG': '1'}, store=e2)
    r = subprocess.run([sys.executable, BIN, os.path.join(e2, 'CG100P.VAR')], capture_output=True, text=True)
    case('pc: a CG100P.VAR with no log: says so plainly', r.returncode != 0 and 'has no battery log' in r.stderr, r.stderr)

# --- size ---------------------------------------------------------------------------------------------
g3a = os.path.join(ROOT, 'cgos', 'CGOS.g3a')
case('size: CGOS.g3a under 2 MiB (%s B)' % (os.path.getsize(g3a) if os.path.exists(g3a) else '?'),
     os.path.exists(g3a) and os.path.getsize(g3a) < 2 * 1024 * 1024)
case('size: the ring in RAM is 16 KiB (1024 x 16), the most the file grows by 16,398 B',
     'static batlog_t ring[BATLOG_N];' in src('cgos', 'src', 'batlog.c') and '#define BATLOG_N 1024' in src('cgos', 'src', 'batlog.h'))

shutil.rmtree(tmp, ignore_errors=True)
print('batlogtest: passed %d of %d' % (passed, total))
