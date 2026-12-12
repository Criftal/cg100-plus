#!/usr/bin/env python3
"""ez3test: Sayer's 8 Dec list (REPORT-ez3.md), replayed from HOME as a novice would.

  lower  Settings > Lowercase Letters (on by default with CG100+ on): letters typed with ALPHA
         are drawn a, b, c and are the same variables as before (stored values, solve, expand,
         Graph&Table, the Settings file); X, E, I, R and a word's capitals stay as they are; off,
         and with CG100+ off (SIM_VANILLA), the screens are exactly as before.
  store  3->A EXE stores 3 with CG100+ on (it was read as the inequality 3>A).
  exam   in Exam Mode the one line saying why, then nothing else (lib/sys.c cg_exam_say).
  long   a long answer never loses its start: a tall expansion scrolls a row at a time with
         UP / DOWN, an unbreakable wide one starts at its left with LEFT / RIGHT to scroll,
         the Binomial Expansions form's Result tab shows every term.

    tests/ez3test.py [word ...]       only the checks whose name has a word
The sim prints "SHOWN x y text" (as drawn) beside "MATH x y text" (the items) when they differ.
"""
import os, re, struct, subprocess, sys, tempfile
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = os.environ.get('EZ3_SIM', '../sim/build/sim')     # (another build's sim: what the checks say before the fixes)
words = [a for a in sys.argv[1:] if not a.startswith('-')]
passed = total = 0

def check(name, ok, what):
    global passed, total
    if words and not any(w in name for w in words): return
    total += 1
    passed += bool(ok)
    print('%s %-22s %s' % ('ok  ' if ok else 'FAIL', name, what))

def sim(keys, **env):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP', 'SIM_LOWER', 'SIM_STORE', 'SIM_EXAM'): e.pop(k, None)
    e.update({'SIM_TEXTLOG': '1', 'SIM_MATHLOG': '1', 'SIM_FIELDLOG': '1'})
    e.update({k: str(v) for k, v in env.items()})
    p = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=300)
    return p.returncode, p.stdout, p.stderr.decode('latin-1')

def last(err):
    """the lines of the last screen (after the last key)"""
    return err[err.rfind('\nKEY '):] if '\nKEY ' in err else err

def lines(err, kind):
    out = []
    for l in last(err).splitlines():
        p = l.split(' ', 3)
        if p[0] == kind and len(p) == 4: out.append((int(p[1]), int(p[2]), p[3]))
    return out

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN',
         K='LPAR', L='RPAR', M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2',
         W='3', X='PLUS', Y='MINUS', Z='0')
def search(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper())
def alpha(c): return 'ALPHA ' + L[c]
HOME = dict(SIM_APP='os')            # the novice starts at HOME; 1 opens Calculate

# --- lower ------------------------------------------------------------------------------------
rc, out, err = sim('1 ' + ' '.join(alpha(c) for c in 'ABMNUY'), **HOME)
sh, ma = lines(err, 'SHOWN'), lines(err, 'MATH')
check('lower-type', rc == 0 and any(t == 'abmnuy' for _, _, t in sh) and any(t == 'ABMNUY' for _, _, t in ma),
      'HOME 1, ALPHA A B M N U Y: drawn abmnuy, the items still ABMNUY: %s %s' % (sh[:1], ma[:1]))
rc, out, err = sim('1 ' + ' '.join(alpha(c) for c in 'XEIR') + ' SHIFT 1 XTT', **HOME)
sh, ma = lines(err, 'SHOWN'), lines(err, 'MATH')
check('lower-keep-xeir', rc == 0 and not sh and any(t.startswith('XEIRr') for _, _, t in ma),
      "ALPHA X E I R stay capital (x, e, i, r are Casio's x, constant e, i, polar r): %s" % ma[:1])
rc, out, err = sim('1 3 SHIFT XTT %s EXE 2 %s EXE' % (alpha('A'), alpha('A')), **HOME)
ma, sh = lines(err, 'MATH'), lines(err, 'SHOWN')
res = [t for x, y, t in ma if x > 200]
check('store', rc == 0 and res[:2] == ['3', '6'] and 'ERROR' not in last(err),
      '3->A EXE then 2A EXE: 3 then 6, no error (CG100+ read the store as 3>A): %s' % res)
check('lower-store', any(t == '3\\xe6\\x91a' for _, _, t in sh) and any(t == '2a' for _, _, t in sh),
      'drawn 3->a and 2a: %s' % [t for _, _, t in sh])
rc, out, err = sim('1 %s SQUARE MINUS 4 SHIFT LPAR 0 EXE' % alpha('A'), **HOME)
ma = lines(err, 'MATH')
check('lower-solve', rc == 0 and any(t == '{\\x872,2}' for _, _, t in ma) and any(t.startswith('a\\xe5\\xc2-4=0') for _, _, t in lines(err, 'SHOWN')),
      'a^2-4=0 EXE solves for A: {-2,2}: %s' % [t for _, _, t in ma])
rc, out, err = sim('1 %s EXE LPAR %s PLUS 2 %s RPAR SQUARE EXE' % (search('expand'), alpha('A'), alpha('B')), **HOME)
ma, sh = lines(err, 'MATH'), lines(err, 'SHOWN')
check('lower-expand', any(t == 'A\\xe5\\xc2+4AB+4B\\xe5\\xc2' for _, _, t in ma) and any(t == 'a\\xe5\\xc2+4ab+4b\\xe5\\xc2' for _, _, t in sh),
      'expand((a+2b)^2) = a^2+4ab+4b^2 (the CAS works on A, B): %s' % [t for _, _, t in sh])
rc, out, err = sim('%s XTT SQUARE PLUS %s EXE' % (alpha('A'), alpha('B')), SIM_APP='gt')
check('lower-graph', any(t == 'a\\x90\\xe5\\xc2+b' for _, _, t in lines(err, 'SHOWN')),
      'Graph&Table y1=ax^2+b: %s' % lines(err, 'SHOWN')[-1:])
# SET2: Lowercase Letters is in System > CG100+ (the System Manager's last row), under Input
rc, out, err = sim('TAN UP OK UP UP UP UP', **HOME)
txt = [t for _, _, t in lines(last(err), 'TEXT')]
check('lower-setting', 'Lowercase Letters' in txt and txt.index('Lowercase Letters') == txt.index('Input') + 1,
      "System > CG100+, the row under Input: %s" % txt[-6:])
rc, out, err = sim('SETTINGS UP', SIM_VANILLA=1)
check('lower-setting-vanilla', 'Lowercase Letters' not in last(err), 'hidden with CG100+ off: %s' % [t for _, _, t in lines(err, 'TEXT')][-3:])
rc, out, err = sim('TAN UP OK UP UP UP UP EXE HOME 1 ' + alpha('A'), **HOME)
check('lower-off', rc == 0 and not lines(err, 'SHOWN') and any(t == 'A' for _, _, t in lines(err, 'MATH')),
      'Settings > Lowercase Letters off: ALPHA A is drawn A again')
# the drawing with CG100+ off is the OS's, whatever the setting says
for name, keys, app in (('calc', '%s PLUS 2 %s EXE' % (alpha('A'), alpha('B')), 'calc'),
                        ('graph', '%s XTT PLUS %s EXE' % (alpha('A'), alpha('B')), 'gt'),
                        ('equation', 'EXE %s SQUARE SHIFT LPAR 4 EXE' % alpha('A'), 'equation')):
    a = sim(keys, SIM_VANILLA=1, SIM_APP=app)
    b = sim(keys, SIM_VANILLA=1, SIM_APP=app, SIM_LOWER=0)
    check('lower-vanilla-' + name, a[0] == 0 and a[1] == b[1] and 'SHOWN' not in a[2],
          'CG100+ off: the same frame with the setting on or off (%d bytes)' % len(a[1]))
# Settings files: one from before the setting (count without it) keeps its values and gets On
d = tempfile.mkdtemp(prefix='ez3test-')
rc, out, err = sim('SHIFT SETTINGS', SIM_STORE=d)       # Degree -> Radian, saved
cfg = bytearray(open(os.path.join(d, 'CG100P.CFG'), 'rb').read())
count = cfg[5]
def resum(c):
    s = 0x5a
    for b in c[:92]: s = (s * 31 + b) & 0xffffffff
    c[92:96] = struct.pack('<I', s)
# BOOT2: Boot Screen comes after it now: Lowercase Letters' place from settings.h's list
_enum = re.sub(r'/\*.*?\*/', '', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'settings.h')).read(), flags=re.S)
_enum = _enum[_enum.index('SI_ANGLE'):_enum.index('SI_COUNT')]
LOWER = re.findall(r'\bSI_\w+', _enum).index('SI_LOWER')
old = bytearray(cfg); old[5] = LOWER; old[8 + 4 + LOWER] = 0; resum(old)
open(os.path.join(d, 'CG100P.CFG'), 'wb').write(old)
rc, out, err = sim(alpha('A') + ' AC SIN 9 0 RPAR EXE', SIM_STORE=d)
check('lower-oldfile', rc == 0 and any(t.startswith('0.89399666') for _, _, t in lines(err, 'MATH'))
      and any(t == 'a' for _, _, t in lines(sim(alpha('A'), SIM_STORE=d)[2], 'SHOWN')),
      'a CG100P.CFG from before the setting: its Radian is kept, the letters are small (count %d -> %d)' % (LOWER, count))
off = bytearray(cfg); off[8 + 4 + LOWER] = 0; resum(off)
open(os.path.join(d, 'CG100P.CFG'), 'wb').write(off)
rc, out, err = sim(alpha('A'), SIM_STORE=d)
check('lower-savedoff', rc == 0 and not lines(err, 'SHOWN'), 'a file saved with it Off: capitals')
rc, out, err = sim('SHIFT TOOLS RIGHT RIGHT RIGHT RIGHT RIGHT', **{})
check('lower-help', 'Lowercase Letters' in ' '.join(t for _, _, t in lines(err, 'TEXT')),
      'the Help page names the setting')

# --- exam -------------------------------------------------------------------------------------
rc, out, err = sim('1 EXE', SIM_EXAM='on')
check('exam-say', rc == 1 and out == b'' and err.startswith("EXAMSAY CG100+ doesn't run in Exam Mode\nEXAMSAY Press any key\n"),
      'Exam Mode: the reason, then the OS: %r' % err[:90])

# --- long -------------------------------------------------------------------------------------
EXP20 = '1 %s EXE LPAR 1 PLUS 2 XTT RPAR POW 2 0 EXE' % search('expand')
coef = [str(__import__('math').comb(20, k) * 2 ** k) for k in range(21)]
seen, top_line = set(), False
for n in range(1, 16):
    rc, out, err = sim(EXP20 + ' UP' * n, **HOME)
    for x, y, t in lines(err, 'MATH') + lines(err, 'FIELD'):
        if 24 <= y <= 165 and x >= -6:          # (x -6: the frame's left edge in the log)
            for c in re.findall(r'(\d+)\\x90', t.replace('+', ' ')): seen.add(c)
            if t.startswith('expand('): top_line = True
missing = [c for c in coef[1:] if c not in seen]
check('long-tall', not missing, 'expand((1+2x)^20), UP pressed again and again: every coefficient on screen at some point; missing %s' % missing)
check('long-tall-top', top_line, '... and then the line typed above it')
rc, out, err = sim(EXP20 + ' UP' * 3, **HOME)
a = sorted(y for x, y, t in lines(err, 'FIELD'))
rc, out, err = sim(EXP20 + ' UP' * 4 + ' DOWN', **HOME)
b = sorted(y for x, y, t in lines(err, 'FIELD'))
check('long-tall-down', a == b and a, 'DOWN scrolls back the way UP came')
terms = ' PLUS '.join('1 FRAC XTT PLUS %d RIGHT' % k for k in range(1, 8))
WIDE = '1 %s EXE %s RIGHT EXE' % (search('simplify'), terms)
rc, out, err = sim(WIDE, **HOME)
r0 = [(x, t, y) for x, y, t in lines(err, 'MATH') if t.startswith('(7\\x90')]
check('long-wide-start', r0 and r0[0][0] == -6, 'one long fraction: drawn from its start (x %s)' % (r0[:1] and r0[0][0]))
def blue_at(ppm, x0, x1, y0, y1):
    w, h = map(int, ppm.split(b'\n')[1].split())
    data = ppm[ppm.index(b'255\n') + 4:]
    def blue(p): return p[0] < 16 and p[1] < 16 and p[2] > 200
    return any(blue(data[3 * (y * w + x): 3 * (y * w + x) + 3]) for y in range(max(y0, 0), min(y1, h)) for x in range(x0, x1))
ry = r0[0][2] if r0 else 0          # the answer's main line (the input line's own arrow is above it)
check('long-wide-arrow', blue_at(out, 360, 392, ry - 10, ry + 30), 'the blue arrow at the right edge says there is more')
rc, out, err = sim(WIDE + ' UP' + ' RIGHT' * 6, **HOME)
r1 = [x for x, y, t in lines(err, 'FIELD') if t.startswith('(7\\x90')]
check('long-wide-scroll', r1 and r1[0] == -6 - 144, 'UP then RIGHT x6: scrolled 6 x 24 px (x %s)' % r1[:1])
rc, out, err = sim(WIDE + ' UP' + ' RIGHT' * 40, **HOME)
r2 = [x for x, y, t in lines(err, 'FIELD') if t.startswith('(7\\x90')]
check('long-wide-end', r2 and r2[0] < -6 - 144, 'RIGHT on to its end (x %s)' % r2[:1])
FORM = 'TOOLS 7 1 LPAR 1 PLUS 2 XTT RPAR POW 1 2 EXE 1 2 EXE DOWN EXE'
seen = set()
for n in range(0, 8):
    rc, out, err = sim('1 ' + FORM + ' DOWN' * n, **HOME)
    for x, y, t in lines(err, 'MATH'):
        if 24 <= y <= 165 and x >= -6:
            for c in re.findall(r'(\d+)\\x90', t): seen.add(c)
want = [str(__import__('math').comb(12, k) * 2 ** k) for k in range(1, 12)]
missing = [c for c in want if c not in seen]
check('long-form', not missing, 'Binomial Expansions, (1+2x)^12, 12 terms: every coefficient readable with DOWN; missing %s' % missing)

print('ez3test: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
