#!/usr/bin/env python3
"""EXAMLOCK: no add-in may run in CASIO's Exam Mode.
lib/sys.c's cg_init() asks lib/exam.c first and returns false at once unless the OS
is 02.00/02.20 and its Exam Mode log (flash 0xA0B20000) says "off".
  sim   the sim's cg_init() asks the same code on a faked log (SIM_EXAM): in Exam
        Mode (or an unknown state, a full log, an OS without a proved check) it
        exits 1 before CG100+ draws anything, having logged the one line the
        calculator shows (EZ3, lib/exam.c's text: "EXAMSAY CG100+ doesn't run in
        Exam Mode", "EXAMSAY Press any key"); otherwise it runs as before.
  log   lib/exam.c on crafted logs (examharness.c).
  os    the OS's own Exam Mode code (enter, leave, each of the 5 kinds), run from the
        stock 02.20 and 02.00 images in cu-loader's SH-4 interpreter, against
        lib/exam.c after every step.
"""
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'sim', 'build', 'sim')
CU = os.path.expanduser('~/dev/cu-loader')
OS20 = os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin')
OS00 = os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin')
SLOTS, SLOT = 0x800, 64
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + detail))


def sim(env_extra, keys='1 EXE'):
    e = dict(os.environ)
    e.pop('SIM_EXAM', None)
    e.update(env_extra)
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return p.returncode, p.stdout, p.stderr.decode(errors='replace')


# --- sim ---------------------------------------------------------------------
rc, out, err = sim({})
case('sim: never in Exam Mode -> runs, frame drawn', rc == 0 and out.startswith(b'P6'), 'rc %d' % rc)
plain = out
SAY = "EXAMSAY CG100+ doesn't run in Exam Mode\nEXAMSAY Press any key\n"
SAY_OS = "EXAMSAY CG100+ needs OS 02.20 or 02.00\nEXAMSAY Press any key\n"
def said(err, text=SAY):
    """EZ3: the reason is the only thing said, and nothing else is drawn (no TEXT line, no frame)"""
    return err.startswith(text) and 'TEXT ' not in err and 'FILE ' not in err
for v in ('1', 'on', 'unknown', 'full'):
    rc, out, err = sim({'SIM_EXAM': v, 'SIM_TEXTLOG': '1'})
    case('sim: SIM_EXAM=%s -> cg_init refuses, exit 1, says why, nothing else drawn' % v,
         rc == 1 and out == b'' and said(err) and 'cg_init: refused' in err,
         'rc %d, %d bytes out, %r' % (rc, len(out), err[:120]))
for v in ('0', 'off'):
    rc, out, err = sim({'SIM_EXAM': v})
    case('sim: SIM_EXAM=%s -> runs, same frame as never' % v, rc == 0 and out == plain, 'rc %d' % rc)
rc, out, err = sim({'SIM_EXAM': 'on', 'SIM_APP': 'os', 'SIM_TEXTLOG': '1'}, 'HOME')
case('sim: SIM_EXAM=1 from HOME (SIM_APP=os) -> refused, says why', rc == 1 and out == b'' and said(err), 'rc %d %r' % (rc, err[:120]))
rc, out, err = sim({'SIM_EXAM': 'off', 'SIM_TEXTLOG': '1'})
case('sim: SIM_EXAM=off -> no Exam Mode line', rc == 0 and 'EXAMSAY' not in err, 'rc %d' % rc)
fake = os.path.join(tempfile.mkdtemp(prefix='examtest-'), 'os-as-02.10.bin')
with open(fake, 'wb') as f:      # 02.20 with another version string: only the check differs
    img = bytearray(open(OS20, 'rb').read())
    img[0x20020:0x2002A] = b'02.10.0000'
    f.write(img)
rc, out, err = sim({'CG100_OS': fake, 'SIM_TEXTLOG': '1'})
case('sim: OS 02.10.0000 (no proved check) -> refused, says it needs 02.20 or 02.00 (not "Exam Mode")',
     rc == 1 and out == b'' and said(err, SAY_OS), 'rc %d %r' % (rc, err[:120]))
os.remove(fake)
rc, out, err = sim({'CG100_OS': OS00})
case('sim: OS 02.00 -> runs', rc == 0 and out.startswith(b'P6'), 'rc %d' % rc)
rc, out, err = sim({'CG100_OS': OS00, 'SIM_EXAM': '1', 'SIM_TEXTLOG': '1'})
case('sim: OS 02.00 in Exam Mode -> refused, says why', rc == 1 and out == b'' and said(err), 'rc %d %r' % (rc, err[:120]))

# --- log ---------------------------------------------------------------------
tmp = tempfile.mkdtemp(prefix='examtest-')
harness = os.path.join(tmp, 'examharness')
subprocess.run(['gcc', '-O1', '-Wall', '-Wextra', '-o', harness, os.path.join(HERE, 'examharness.c')],
               check=True)


def rec(state, marker=0x0FFF, kind=2):
    r = bytearray(b'\xff' * SLOT)
    r[0:6] = struct.pack('>HHH', marker, state, kind)
    return bytes(r)


def judge(log, version='02.20.0000'):
    path = os.path.join(tmp, 'log.bin')
    with open(path, 'wb') as f:
        f.write(log)
    out = subprocess.run([harness, path, version], capture_output=True, text=True, check=True).stdout.split()
    return out[1], out[3] == '1'


def logof(recs):
    return b''.join(recs) + b'\xff' * (SLOTS * SLOT - SLOT * len(recs))


LOGS = [
    # name, records, state, allowed
    ('erased (never in Exam Mode)', [], 'off', True),
    ('entered', [rec(0x95FF)], 'on', False),
    ('entered, left', [rec(0x95FF), rec(0x9505)], 'off', True),
    ('entered, left, entered again', [rec(0x95FF), rec(0x9505), rec(0x95FF)], 'on', False),
    ('kind chosen on an empty log (state 0)', [rec(0x0000)], 'off', True),
    ('kind chosen, then entered', [rec(0x0000), rec(0x95FF)], 'on', False),
    ('entry never finished (marker FFFF): the OS ignores it', [rec(0x95FF, 0xFFFF)], 'off', True),
    ('left, then an unfinished entry', [rec(0x9505), rec(0x95FF, 0xFFFF)], 'off', True),
    ('entered, then an unfinished leave: still on', [rec(0x95FF), rec(0x9505, 0xFFFF)], 'on', False),
    ('a state the OS never writes', [rec(0x1234)], 'unknown', False),
    ('no free slot', [rec(0x9505)] * SLOTS, 'unknown', False),
]
for name, recs, want_state, want_ok in LOGS:
    st, ok = judge(logof(recs))
    case('log: %s -> %s' % (name, want_state), (st, ok) == (want_state, want_ok), 'got %s %s' % (st, ok))
for v in ('02.10.0000', '01.00.0000', '03.00.0000'):
    st, ok = judge(logof([]), v)
    case('log: OS %s, never in Exam Mode -> refused (not proved)' % v, not ok, 'allowed')
st, ok = judge(logof([]), '02.00.0000')
case('log: OS 02.00.0000, never in Exam Mode -> allowed', ok, 'refused')

# --- os ------------------------------------------------------------------------
sys.path.insert(0, os.path.join(CU, 'tests'))
try:
    from sh4 import Cpu, put_log, LOG_OFF
    have = True
except Exception as ex:      # counted as failures below
    have = False
    why = str(ex)
for name, img, fn in (('02.20', OS20, 0x80308A8C), ('02.00', OS00, 0x802A3F40)):
    if not have or not os.path.exists(img):
        for k in range(5):
            case('os %s kind %d' % (name, k), False, 'cu-loader tests/sh4.py or %s missing' % img)
        continue
    cpu = Cpu(put_log(open(img, 'rb').read(), []))

    def program(c):
        o = c.r[4] & 0x1FFFFFFF
        data = c.get(c.r[5], c.r[6])
        for i in range(c.r[6]):
            c.flash[o + i] &= data[i]
        c.r[0] = c.r[6]
    cpu.traps[0xFD800394] = program
    for kind in range(5):
        steps = []
        cpu.call(fn + 0x2E, [kind])                                 # choose the kind
        steps.append(('chosen', cpu.call(fn), judge(bytes(cpu.flash[LOG_OFF:LOG_OFF + SLOTS * SLOT]))))
        cpu.call(fn - 0x7E, [1])                                    # enter
        steps.append(('entered', cpu.call(fn), judge(bytes(cpu.flash[LOG_OFF:LOG_OFF + SLOTS * SLOT]))))
        cpu.call(fn - 0x7E, [0])                                    # leave
        steps.append(('left', cpu.call(fn), judge(bytes(cpu.flash[LOG_OFF:LOG_OFF + SLOTS * SLOT]))))
        good = [s[1:] for s in steps] == [(0, ('off', True)), (1, ('on', False)), (0, ('off', True))]
        case('os %s kind %d: the OS\'s own choose/enter/leave, lib/exam.c agrees' % (name, kind), good,
             str(steps))

print('examtest: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
