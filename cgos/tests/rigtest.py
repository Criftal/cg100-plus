#!/usr/bin/env python3
"""rigtest (RIG1): the TR's rig (tools/rig.py) without a calculator.
  - its upload against lib/putrecv.c (tests/rigdev.c, files in RAM, a restart after
    every pute): small files in one go, 2 MB and this checkout's CGOS.g3a in parts,
    a CG100+ from before cab1 (no putv: one go only, a big build refused with nothing
    sent), no room (old file kept), and the parts split against the cap;
  - the checks before a reload (a g3a that couldn't take the next reload is refused),
    the build id in the file, DEVICE-TODO.md lines when no calculator is connected;
  - which simulator calls a replay drives on the calculator (never Memory, System or
    Exam Mode), and a whole 'rig replay' with the simulator standing in for the
    calculator (RIG_FAKE=sim: HOME, the app's badge key, the keys, a screenshot).
Prints "rigtest passed N of M".   python3 tests/rigtest.py [-v]"""
import os, random, struct, subprocess, sys, tempfile
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'tools'))
import rig, lzpack
VERB = '-v' in sys.argv
ok = total = 0


def check(name, cond, detail=''):
    global ok, total
    total += 1
    ok += bool(cond)
    if VERB or not cond:
        print('%s %s%s' % ('PASS' if cond else 'FAIL', name, (': ' + str(detail)) if detail and not cond else ''))


tmp = tempfile.mkdtemp(prefix='rigtest')
exe = os.path.join(tmp, 'rigdev')
subprocess.check_call(['gcc', '-O1', '-g', '-Wall', '-fsanitize=address,undefined', '-I', here, '-o', exe,
                       os.path.join(here, 'rigdev.c'), os.path.join(here, '..', '..', 'lib', 'putrecv.c')])


class FakeLink:
    """rig's Link, talking to rigdev instead of the cable."""
    def __init__(self, old=False):
        self.p = subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
                                  env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
        self.sent = []
        if old:
            self.cmd('old')

    def cmd(self, line):
        self.p.stdin.write(line + '\n')
        self.p.stdin.flush()
        r = self.p.stdout.readline().rstrip('\n')
        return None if r == '-' else r

    def ask(self, mtype, payload=b'', timeout_s=5.0):
        self.sent.append(mtype)
        return self.cmd('%s %s' % (mtype, payload.hex()) if payload else mtype)

    def send(self, mtype, payload=b''):
        self.ask(mtype, payload)

    def after_restart(self, timeout_s, gone_s=60):
        return True

    def putstat(self):
        return self.ask('putstat')

    def get(self, name):
        r = self.cmd('get ' + name)
        return bytes.fromhex(r) if r else None


def noise_build(size, seed):
    rnd = random.Random(seed)
    words = [bytes(rnd.choice(b'abcdefghij_klmnop') for _ in range(rnd.randint(2, 9))) for _ in range(500)]
    out = bytearray(rig.G3A_MAGIC)
    while len(out) < size:
        if rnd.random() < 0.5:
            out += b' '.join(rnd.choice(words) for _ in range(rnd.randint(5, 40)))
        else:
            out += bytes(rnd.getrandbits(8) for _ in range(rnd.randint(16, 300)))
    return bytes(out[:size])


def saved(link, name, raw):
    got = link.get(name)
    return got is not None and got[:len(raw)] == raw and len(got) - len(raw) in (0, 1)


quiet = lambda *a: None

# one go
small = noise_build(300000, 1)
L = FakeLink()
r = rig.upload(L, small, 'CGOS.g3a', log=quiet)
check('small build in one go', r == 'put CGOS.g3a %d 0' % len(small) and saved(L, 'CGOS.g3a', small), r)
check('one go does not ask putv', 'putv' not in L.sent)

# parts: 2 MB of noise, then this checkout's (or main's) CGOS.g3a
big = noise_build(2 * 1024 * 1024 + 777, 2)
r = rig.upload(L, big, 'CGOS.g3a', log=quiet)
check('2 MB in parts', r == 'put CGOS.g3a %d 0' % len(big) and saved(L, 'CGOS.g3a', big), r)
check('parts: putv asked, more than one pute', 'putv' in L.sent and L.sent.count('pute') >= 3)
check('parts: PUTPART.BIN gone after the last part', L.get('PUTPART.BIN') is None)
real = None
for p in (os.path.join(here, '..', 'CGOS.g3a'), os.path.join(rig.MAIN_REPO, 'cgos', 'CGOS.g3a')):
    if os.path.exists(p):
        real = open(p, 'rb').read()
        break
if real:
    r = rig.upload(L, real, 'CGOS.g3a', log=quiet)
    check('a real CGOS.g3a (%d B)' % len(real), r == 'put CGOS.g3a %d 0' % len(real) and saved(L, 'CGOS.g3a', real), r)
    check('a real CGOS.g3a passes the checks before a reload', rig.preflight(real) == [], rig.preflight(real))

# the split against the cap, as putrecv takes it
packed = lzpack.pack(big)
for cap in (900 << 10, 200 << 10, 40000):
    sp = rig.split(packed, cap)
    good = sp is not None
    if good:
        parts, stage = sp
        good = (parts[0][0] == 0 and parts[-1][1] == len(packed) and parts[-1][2] == stage
                and all(b - a <= cap for a, b, _ in parts)
                and all(parts[i][1] == parts[i + 1][0] for i in range(len(parts) - 1)))
    check('split at a cap of %d' % cap, good)

# a CG100+ from before cab1
L2 = FakeLink(old=True)
r = rig.upload(L2, small, 'CGOS.g3a', log=quiet)
check('old CG100+: a small build still goes in one go', r == 'put CGOS.g3a %d 0' % len(small) and saved(L2, 'CGOS.g3a', small))
L2.sent = []
try:
    rig.upload(L2, big, 'CGOS.g3a', log=quiet)
    check('old CG100+: a big build is refused', False)
except rig.RigError as e:
    check('old CG100+: a big build is refused before anything is sent', str(e).startswith('toobig') and L2.sent == ['putv'], (e, L2.sent))
check('old CG100+: the build on it is untouched', saved(L2, 'CGOS.g3a', small))

# no room: the old file stays
L3 = FakeLink()
rig.upload(L3, small, 'CGOS.g3a', log=quiet)
L3.cmd('room 1000')
try:
    rig.upload(L3, big, 'CGOS.g3a', log=quiet)
    check('no room: refused', False)
except rig.RigError as e:
    check('no room: refused, the old build kept', ('not saved' in str(e) or 'not kept' in str(e)) and saved(L3, 'CGOS.g3a', small), e)

# the checks before a reload
check('not a g3a is refused', rig.preflight(b'hello' * 1000) != [])
check('a g3a with no receiver is refused', any('reload' in p for p in rig.preflight(rig.G3A_MAGIC + bytes(5000))))
check('the build id is read from the file', rig.build_id_of(b'xxCGBUILD:rig1-abc1234-1206-0815\0yy') == 'rig1-abc1234-1206-0815')
check('no build id: the file\'s hash', rig.file_id(b'abc').startswith('sha-'))

# DEVICE-TODO.md when no calculator is there
rig.TODO = os.path.join(tmp, 'DEVICE-TODO.md')
os.environ['RIG_JOB'] = 'rigtest'
rig.defer('rig replay homes2test', 'compare')
rig.defer('rig replay homes2test', 'compare')
lines = rig.todo_lines()
check('defer: one line, header first, written once', len(lines) == 2 and lines[0].startswith('# Device checks')
      and lines[1] == 'rigtest: ' + chr(96) + 'rig replay homes2test' + chr(96) + ' (compare)', lines)

# which calls a replay drives
P = lambda env, args: rig.device_plan({'env': env, 'args': args})
check('replay: Equation from HOME by its badge', P({'SIM_APP': 'equation'}, ['2', 'DOWN', 'EXE'])[0] == ('equation', 'extras=1 angle=0', ['DOWN', 'EXE']))
check('replay: vanilla and Radian', P({'SIM_APP': 'calc', 'SIM_VANILLA': '1', 'SIM_RAD': '1'}, ['AC', '1'])[0] == ('calc', 'extras=0 angle=1', ['AC', '1']))
check('replay: never Memory, System or Exam Mode', all(P({'SIM_APP': a}, ['EXE'])[0] is None for a in ('memory', 'sys', 'exam')))
check('replay: simulator-only state skipped', P({'SIM_APP': 'calc', 'SIM_STORE': '/x'}, ['1'])[0] is None)
check('replay: not keys skipped', P({}, ['--cas', 'x'])[0] is None)

# a whole replay with the simulator standing in for the calculator
os.environ['RIG_FAKE'] = 'sim'
out = os.path.join(tmp, 'replay')
import io, contextlib
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    rc = rig.cmd_replay(['homes2test', '-n', '12', '--out', out])
summ = open(os.path.join(out, 'summary.txt')).read().splitlines() if os.path.exists(os.path.join(out, 'summary.txt')) else []
rows = [l for l in summ[1:] if l.strip()]
check('replay (simulator as the calculator): 12 screens', rc == 0 and len(rows) == 12, buf.getvalue()[-800:])
same = [l for l in rows if l.split()[1] == '0']
check('replay: every screen matches the simulator\'s frame', rows and len(same) == len(rows), '\n'.join(rows))
check('replay: a sheet per screen', rows and all(os.path.exists(os.path.join(out, '%03d.png' % i)) for i in range(len(rows))))

print('rigtest passed %d of %d' % (ok, total))
