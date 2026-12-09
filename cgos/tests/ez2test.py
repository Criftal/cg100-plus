#!/usr/bin/env python3
"""ez2test: held keys at OS 02.20's own speed, and the redraw keeping up (EZ2, REPORT-ez2.md).

Sayer, 7 Dec: "timing of stuff needs to be perfect". OS 02.20's key interrupt (0x8029AD5C) repeats
only the four arrows, the first after 20 ticks and then every 2 (0x8025F8FC: set(20, 2) around every
key wait), a tick being 25 ms: 500 ms, then every 50 ms. lib/keys.c does the same at CG100+'s 16 ms
scan tick (cgos/tests/ez2keys.c runs it on the host), the simulator's "KEY:ms" holds a key with that
schedule, and each held step's redraw is measured (SIM_COST) against the 50 ms it has.

    tests/ez2test.py [word ...]       the checks whose name has a word
"""
import os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
OS_BIN = os.path.expanduser('~/dev/cg100/os-images/os-2.20.bin')
words = [a for a in sys.argv[1:] if not a.startswith('-')]

passed = total = 0
def check(name, ok, what):
    global passed, total
    if words and not any(w in name for w in words): return
    total += 1
    passed += bool(ok)
    print('%s %-16s %s' % ('ok  ' if ok else 'FAIL', name, what))

def presses(ms):          # the simulator's held key: the press, then 500 ms, then every 50 ms
    return 1 if ms < 500 else 2 + (ms - 500) // 50

# 1-2. the numbers, in both key layers ----------------------------------------------------------------
def defs(path):
    d = {}
    for l in open(path, encoding='latin-1'):
        p = l.split()
        if len(p) >= 3 and p[0] == '#define' and p[1].startswith('KEY_REPEAT_'): d[p[1]] = p[2]
    return d
lib, sim = defs('../../lib/cg.h'), defs('../sim/cg.h')
check('numbers', lib.get('KEY_REPEAT_FIRST_MS') == '500' and lib.get('KEY_REPEAT_NEXT_MS') == '50',
      "lib/cg.h: first repeat 500 ms, then every 50 ms (OS 02.20's 20 and 2 ticks of 25 ms): %s" % lib)
check('numbers-sim', sim == lib, 'the simulator\'s cg.h has the same: %s' % sim)

# 3-6. the OS's own code (os-2.20.bin, file offset = address - 0x80000000) ----------------------------
def osbytes(addr, n):
    with open(OS_BIN, 'rb') as f:
        f.seek(addr - 0x80000000)
        return f.read(n)
have = os.path.exists(OS_BIN)
if have:
    lit = lambda a: int.from_bytes(osbytes(a, 4), 'big')
    # 0x8025F8FC: mov.l @(set),r2; mov #2,r5; jmp @r2; mov #20,r4 -- and the same with #0 at 0x8025F904
    check('os-thunks', osbytes(0x8025F8FC, 16).hex() == 'd2a9e502422be414d2a7e500422be414' and lit(0x8025FBA4) == 0x8029B3B4,
          'OS 0x8025F8FC: set(20, 2) and set(20, 0), both into 0x8029B3B4')
    # 0x8029B3B4: first -> 0x8C073504, next -> 0x8C073508
    check('os-setter', osbytes(0x8029B3B4, 10).hex() == 'd15bd25c2142000b2252' and lit(0x8029B524) == 0x8C073504 and lit(0x8029B528) == 0x8C073508,
          'OS 0x8029B3B4 keeps (first, next) at 0x8C073504 / 0x8C073508')
    # 0x8029AB8E: at start first = 20, next = 0 (no repeat until a key wait sets 2)
    check('os-init', osbytes(0x8029AB8E, 8).hex() == 'd768e414de68e500' and lit(0x8029AD30) == 0x8C073504 and lit(0x8029AD34) == 0x8C073508,
          'OS 0x8029AB8E: first = 20, next = 0 at start')
    # 0x8029AB6A: mov #-56,r0; extu.b r0,r0; mov.w r0,@(12,r14): KIUINTERVALREG = 200
    check('os-keysc', osbytes(0x8029AB6A, 6).hex() == 'e0c8600c81e6',
          'OS 0x8029AB6A: the key scan interval register = 200 (8192 Hz / 200 = one scan per 24.4 ms)')
else:
    for n in ('os-thunks', 'os-setter', 'os-init', 'os-keysc'): check(n, False, 'no %s' % OS_BIN)

# 7-15. lib/keys.c on the host (ez2keys.c), at the calculator's 16 ms tick -----------------------------
exe = '/tmp/ez2keys_%d' % os.getpid()
r = subprocess.run(['gcc', '-O1', '-w', '-DKEYS_HOST', '-I', '../../lib', '-I', '../sim', '-o', exe,
                    '../../lib/keys.c', 'ez2keys.c'], capture_output=True, text=True)
ev = {}
if r.returncode == 0:
    out = subprocess.run([exe], capture_output=True, text=True).stdout
    os.unlink(exe)
    for l in out.splitlines()[2:]:
        p = l.split()
        ev[p[0]] = [tuple(int(v) for v in s.split(':')) for s in p[1:]]
def gaps(e): return [b[0] - a[0] for a, b in zip(e, e[1:])]
d = ev.get('holdDOWN', [])
g = gaps(d)
check('keys-first', len(d) > 2 and 500 <= d[1][0] - d[0][0] <= 516, 'DOWN held: the first repeat 500 ms after the press (+ one 16 ms scan): %s' % [e[0] for e in d[:3]])
check('keys-rate', len(g) > 80 and all(34 <= x <= 66 for x in g[1:]) and abs(sum(g[1:]) / len(g[1:]) - 50) <= 1,
      'then every 50 ms (each within a 16 ms scan, the mean 50 +- 1): %d repeats in 4.5 s' % (len(d) - 1))
check('keys-count', 89 <= len(d) <= 92, 'held 5 s: %d keys (1 + 4500/50 = 91)' % len(d))
u, l = ev.get('holdUP', []), ev.get('holdLEFT', [])
check('keys-arrows', len(u) == len(l) and len(u) > 25, 'UP and LEFT repeat the same: %d and %d keys in 2 s' % (len(u), len(l)))
r30 = ev.get('holdRIGHT30', [])
g30 = gaps(r30)
check('keys-busy', len(g30) > 80 and abs(sum(g30[1:]) / len(g30[1:]) - 50) <= 1,
      'a screen taking 30 ms a step still gets a key every 50 ms on average: %d keys' % len(r30))
one = {k: len(ev.get(k, [])) for k in ('holdDEL', 'holdEXE', 'hold1', 'holdOK')}
check('keys-only-arrows', all(v == 1 for v in one.values()), 'DEL, EXE, 1 and OK held 2 s: one key each, as the OS (only the arrows repeat): %s' % one)
s80 = ev.get('slow80', [])
check('keys-no-burst', len(s80) > 20 and all(x == 80 for x in gaps(s80)[1:]),
      'a screen taking 80 ms a step: one key per step, never a burst to catch up: gaps %s' % sorted(set(gaps(s80)[1:])))
h = [e[2] for e in d]
check('keys-held-ms', h[0] == 0 and all(0 <= (e[0] - d[0][0]) - e[2] <= 16 for e in d[1:]) and h == sorted(h),
      'key_held_ms(): 0 for the press, then how long it has been held (within a scan): %s' % h[:4])
# KEYS1 (Sayer, 8 Dec: "what happened to hold delete? i liked that"): with CG100+'s extras on
# (keywait.c sets lib's key_del_repeats) DEL repeats as the arrows do, the same stall rule too
dp, sd = ev.get('holdDELplus', []), ev.get('slowDEL80', [])
check('keys-del-plus', [e[0] for e in dp] == [e[0] for e in l] and len(dp) > 25,
      'extras on: DEL held 2 s repeats exactly as LEFT: %d and %d keys' % (len(dp), len(l)))
check('keys-del-no-burst', len(sd) > 20 and all(x == 80 for x in gaps(sd)[1:]),
      'extras on: DEL at 80 ms a step: one key per step, never a burst: gaps %s' % sorted(set(gaps(sd)[1:])))
check('keys-build', r.returncode == 0, 'ez2keys.c builds with lib/keys.c: ' + r.stderr[:200])

# 16-22. the simulator's held key: the same as that many presses, everywhere --------------------------
def run(app, keys, env=None, vanilla=True):
    e = dict(os.environ, SIM_APP=app)
    for k in ('SIM_VANILLA', 'SIM_COST', 'SIM_TEXTLOG'): e.pop(k, None)
    if vanilla: e['SIM_VANILLA'] = '1'
    if env: e.update(env)
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True)
    return p.stdout, p.stderr.decode('latin-1').splitlines()
N = lambda k, n: ' '.join([k] * n)
def same(name, app, before, key, ms, what):
    a = run(app, before + ' %s:%d' % (key, ms))[0]
    b = run(app, before + ' ' + N(key, presses(ms)))[0]
    c = run(app, before)[0]
    check(name, a == b and a != c, '%s: %s held %d ms = %d presses' % (what, key, ms, presses(ms)))
CA = '1 PLUS 2 EXE 3 MUL 4 EXE 5 MINUS 6 EXE 7 DIV 8 EXE 9 PLUS 1 0 EXE 1 1 MUL 2 EXE 1 3 EXE 1 4 EXE 1 5 EXE 1 6 EXE'
same('hold-history', 'calc', CA, 'UP', 700, 'Calculate\'s history')
same('hold-home', 'os', '', 'RIGHT', 650, "HOME's grid")
same('hold-home-down', 'os', '', 'DOWN', 550, "HOME's grid, down")
same('hold-settings', 'calc', 'SETTINGS', 'DOWN', 650, 'the Settings list')
same('hold-catalog', 'calc', 'CATALOG', 'DOWN', 900, 'the Catalog')
same('hold-cursor', 'calc', '1 2 3 4 5 6 7 8 9', 'LEFT', 700, 'the cursor in a line')
a = run('calc', '1 2 3 4 5 DEL:2000')[0]
check('hold-del', a == run('calc', '1 2 3 4 5 DEL')[0] and a != run('calc', '1 2 3 4 5 DEL DEL')[0],
      'DEL held 2 s: one delete (OS 02.20 repeats only the arrows)')
D9 = '1 2 3 4 5 6 7 8 9'
a = run('calc', D9 + ' DEL:700', vanilla=False)[0]
check('hold-del-plus', a == run('calc', D9 + ' ' + N('DEL', presses(700)), vanilla=False)[0]
      and a != run('calc', D9 + ' ' + N('DEL', presses(700) - 1), vanilla=False)[0],
      "KEYS1: CG100+'s extras on: DEL held 700 ms = %d deletes, as an arrow" % presses(700))

# 23-26. each held step's redraw (SIM_COST: this PC's instructions; see REPORT-ez2.md for the calculator)
def costs(app, keys, vanilla=True):
    return [l.split() for l in run(app, keys, {'SIM_COST': '1'}, vanilla)[1] if l.startswith('COST ')]
c = costs('calc', CA + ' UP:700')
st = [int(x[2]) for x in c if x[1].startswith('UP')]
check('cost-history', st and max(st) < 1300000, "Calculate's history, each held UP: %s (under 1.3M: the screen is cleared white, EZ2)" % st[:3])
G = 'XTT SQUARE MINUS 2 XTT MINUS 3 EXE SIN XTT RPAR EXE 2 XTT PLUS 1 EXE NEXTTAB OK'
c = [x for x in costs('gt', G + ' RIGHT:800') if x[1].startswith('RIGHT')]
ev_ = [int(x[7]) for x in c]
check('cost-pan-quick', len(ev_) >= 4 and ev_[0] > 300 and all(v <= 40 for v in ev_[1:-1]),
      'a held pan: the press draws exactly (%d evals), each repeat only the new columns (%s evals)' % (ev_[0] if ev_ else 0, sorted(set(ev_[1:-1]))))
check('cost-pan-exact', len(ev_) >= 4 and ev_[-1] > 300, 'let go: the exact picture again (%d evals)' % (ev_[-1] if ev_ else 0))
q = [int(x[2]) for x in c[1:-1]]
# OPT1: was "under half the exact frame". The line cache (eval.c) made the exact frame's 381 evals cheap
# (6.6M on main, 2.3M now), so the two differ only by the drawing both do. The repeat's own cost is what
# the 50 ms step needs: under 2.2M (main's repeats: 2.8-2.9M), and under the exact frame's
check('cost-pan-step', q and max(q) < 2200000 and max(q) < int(c[0][2]),
      "a repeat's frame costs under 2.2M and under the exact one: %s vs %s" % (q[:2], c[0][2] if c else 0))

print('ez2test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
