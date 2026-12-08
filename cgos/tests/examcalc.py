#!/usr/bin/env python3
"""EXAMLOCK: the calculator builds of every add-in (run after ./build.sh <addin>).
In each ELF, cg_init's first call is cg_exam_allowed(0x80020020, 0xA0B20000)
(the OS version string and the OS's Exam Mode log), and when that returns 0
cg_init returns 0 with one call only: cg_exam_say (EZ3: the one-line reason, until a
key). cg_exam_say calls only cg_exam_text, dclear, dtext_opt and r61524_display (the
display; no OS call, no heap, no file), cg_exam_text calls nothing, and neither
jumps out of itself. cg_exam_allowed and cg_exam_state call nothing but memcmp and
each other.
    tests/examcalc.py        (from cgos/; prints "examcalc: passed N of M")"""
import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OBJDUMP = os.path.expanduser('~/dev/cgdoom-cg100/toolchain/bin/sh-elf-objdump')
ELFS = ['cgos/build-cg/cgos', 'hello/build-cg/hello', 'demo/build-cg/basetest', 'badapple/build-cg/badapple']
passed = total = 0


def case(name, ok, detail=''):
    global passed, total
    total += 1
    passed += bool(ok)
    print('%s %s%s' % ('ok  ' if ok else 'FAIL', name, '' if ok else ': ' + detail))


def funcs(elf):
    out = subprocess.check_output([OBJDUMP, '-d', elf], text=True)
    fs, cur = {}, None
    for line in out.splitlines():
        m = re.match(r'^([0-9a-f]+) <(\S+)>:$', line)
        if m:
            cur = fs.setdefault(m.group(2), [])
            continue
        m = re.match(r'^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} ){2}\s*(\S+)\s*([^!]*?)\s*(?:!\s*(.*))?$', line)
        if m and cur is not None:
            cur.append((int(m.group(1), 16), m.group(2), m.group(3).strip(), m.group(4) or ''))
    return fs


def code(body):
    """The instructions, without the literal pool words objdump decodes too."""
    pool = set()
    for a, mn, ops, c in body:
        m = re.match(r'([0-9a-f]+) <', ops)
        if mn in ('mov.l', 'mov.w', 'mova') and m:
            lit = int(m.group(1), 16)
            pool |= {lit, lit + 2} if mn == 'mov.l' else {lit}
    return [i for i in body if i[0] not in pool and not i[1].startswith('.')]


def calls(body):
    """(index, target symbol) of each jsr, from a literal load into its register
    (the GCC SH code here loads call targets only from literals)."""
    loads, out = {}, []
    for k, (a, mn, ops, c) in enumerate(body):
        m = re.search(r'<(_\w+)>', c)
        if mn == 'mov.l' and m:
            loads[ops.split(',')[-1]] = m.group(1)
        if mn == 'jsr':
            out.append((k, loads.get(ops[1:], '?')))
        if mn == 'bsr':
            out.append((k, re.sub(r'.*<(_\w+)>.*', r'\1', ops)))
    return out


for rel in ELFS:
    elf = os.path.join(ROOT, rel)
    if not os.path.exists(elf):
        case(rel, False, 'not built (./build.sh %s)' % rel.split('/')[0])
        continue
    fs = {k: code(v) for k, v in funcs(elf).items()}
    body = fs.get('_cg_init', [])
    cs = calls(body)
    ok, why = bool(cs) and cs[0][1] == '_cg_exam_allowed', 'first call %s' % (cs[:1],)
    if ok:
        k = cs[0][0]
        before = body[:k + 2]
        r4 = [i for i in before if i[2].endswith(',r4')]
        r5 = [i for i in before if i[2].endswith(',r5')]
        ok = bool(r4 and r5) and r4[-1][3].startswith('80020020') and r5[-1][3].startswith('a0b20000')
        why = 'arguments r4 %s r5 %s' % (r4[-1:], r5[-1:])
    if ok:
        t, b = body[k + 2], body[k + 3]
        ok = t[1] == 'tst' and t[2] == 'r0,r0' and b[1] in ('bt', 'bt.s', 'bf', 'bf.s')
        why = 'result not tested: %s %s' % (t, b)
    if ok:
        # the refusing path (r0 == 0): bt's target, or what follows bf (after its delay slot)
        if b[1].startswith('bt'):
            tgt = int(b[2].split()[0], 16)
        else:
            tgt = body[k + 4 + (b[1] == 'bf.s')][0]
        rest = [i for i in body if i[0] >= tgt]
        end = next((j for j, i in enumerate(rest) if i[1] == 'rts'), None)
        path = rest[:end] if end is not None else []
        pc = [s for _, s in calls(path)]
        ok = end is not None and pc == ['_cg_exam_say'] and not any(i[1] in ('jmp', 'bra', 'braf', 'bsrf') for i in path)
        why = 'the refusing path makes calls %s or jumps away' % pc
    if ok:
        # r0 at rts is cg_exam_allowed's 0: "mov #0,r0", or a copy of r0 made right after the check
        sets = [i for i in path + [rest[end], rest[end + 1]] if i[2].endswith(',r0') and i[1] == 'mov']
        keep = [i[2].split(',')[1] for i in body[k + 2:k + 6] if i[1] == 'mov' and i[2].startswith('r0,')]
        ok = bool(sets) and (sets[-1][2] == '#0,r0' or sets[-1][2].split(',')[0] in keep)
        why = 'r0 at the return is not the check\'s 0: %s (kept in %s)' % (sets[-1:], keep)
    case('%s: cg_init asks cg_exam_allowed(0x80020020, 0xA0B20000) first, on 0 says why and returns 0' % rel,
         ok, why)
    # EZ3: what runs in Exam Mode besides the check: cg_exam_say and cg_exam_text
    say, txt = fs.get('_cg_exam_say', []), fs.get('_cg_exam_text', [])
    sc = sorted(set(s for _, s in calls(say)))
    lo, hi = (say[0][0], say[-1][0]) if say else (0, 0)
    out_jump = [i for i in say if i[1] in ('bra', 'bt', 'bf', 'bt.s', 'bf.s') and not lo <= int(i[2].split()[0], 16) <= hi]
    ok = bool(say) and set(sc) <= {'_cg_exam_text', '_dclear', '_dtext_opt', '_r61524_display'} and '_r61524_display' in sc \
        and not out_jump and not any(i[1] in ('jmp', 'braf', 'bsrf') for i in say)
    case('%s: cg_exam_say calls only cg_exam_text, dclear, dtext_opt, r61524_display' % rel, ok,
         'calls %s, jumps out %s' % (sc, out_jump[:2]))
    ok = bool(txt) and not calls(txt) and not any(i[1] in ('jmp', 'braf', 'bsrf') for i in txt)
    case('%s: cg_exam_text calls nothing' % rel, ok, 'calls %s' % calls(txt))
    bad = []
    for fn in ('_cg_exam_allowed', '_cg_exam_state'):
        for _, s in calls(fs.get(fn, [])):
            if s not in ('_memcmp', '_cg_exam_state'):
                bad.append('%s calls %s' % (fn, s))
    case('%s: the check itself calls only memcmp' % rel, '_cg_exam_state' in fs and not bad, '; '.join(bad))

print('examcalc: passed %d of %d' % (passed, total))
sys.exit(0 if passed == total else 1)
