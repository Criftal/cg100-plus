#!/usr/bin/env python3
"""PWR1: static look at the OS's own PowerOff in the stock 02.20 / 02.00 images.

The image is disassembled with the toolchain's sh-elf-objdump (cached in /tmp).
walk() follows a function's control flow from its entry (both ways at bt/bf, the
target of bra, the end at rts/rte/jmp) and records the calls it makes (bsr; jsr
and jmp @rN where rN was loaded from a literal earlier in the function).
tree() does this for every function reachable from a root. Calls whose target
cannot be told (a register not loaded from a literal, braf/bsrf) are listed, never
guessed."""
import os
import re
import subprocess

TC = os.path.expanduser('~/dev/cgdoom-cg100/toolchain/bin/sh-elf-objdump')
CU = os.path.expanduser('~/dev/cu-loader')
IMAGES = {
    '02.20': os.path.join(CU, 'testdata/os/os-2.20-stock-876.bin'),
    '02.00': os.path.join(CU, 'testdata/os/os-2.00-stock-875.bin'),
}
LINE = re.compile(r'^([0-9a-f]+):\t([0-9a-f]{2}) ([0-9a-f]{2}) +\t(\S+)\s*([^!]*?)\s*(?:!\s*([0-9a-f]+))?\s*$')


class Image:
    def __init__(self, name, path=None, end=0x80600000):
        self.name = name
        self.path = path or IMAGES[name]
        self.data = open(self.path, 'rb').read()
        cache = '/tmp/pwr1os-%s-%d.dis' % (name, os.path.getsize(self.path))
        if not os.path.exists(cache):
            out = subprocess.run([TC, '-D', '-b', 'binary', '-m', 'sh4a', '-EB',
                                  '--adjust-vma=0x80000000', '--stop-address=0x%x' % end, self.path],
                                 check=True, capture_output=True, text=True).stdout
            # (written whole, then renamed: several suites start at once (run.sh) and one read another's
            #  half-written cache: bat2test's 02.00 cases failed in a full run, passed alone)
            part = '%s.%d' % (cache, os.getpid())
            open(part, 'w').write(out)
            os.replace(part, cache)
        self.ins = {}
        for l in open(cache):
            m = LINE.match(l.rstrip('\n'))
            if m:
                a = int(m.group(1), 16)
                self.ins[a] = (int(m.group(2) + m.group(3), 16), m.group(4), m.group(5).strip(),
                               int(m.group(6), 16) if m.group(6) else None)

    def u32(self, a):
        o = a - 0x80000000
        return int.from_bytes(self.data[o:o + 4], 'big')

    def bytes(self, a, n):
        o = a - 0x80000000
        return self.data[o:o + n]


def _reg(op):
    m = re.search(r'r(\d+)', op)
    return int(m.group(1)) if m else None


def literal_before(img, entry, at, reg, body):
    """the literal last loaded into r<reg> before <at>, scanning back to the entry
    over the function's own instructions (body: the walk's set; literal pools skipped)"""
    a = at - 2
    while a >= entry:
        i = img.ins.get(a) if a in body else None
        if i:
            code, mn, ops, note = i
            if mn == 'mov.l' and ops.endswith(',r%d' % reg) and ops.startswith('0x') and note is not None:
                return note
            dst = ops.split(',')[-1] if ',' in ops else None
            if dst == 'r%d' % reg and not (mn.startswith('mov') and dst.startswith('@')):
                return None          # written by something else
        a -= 2
    return None


def walk(img, entry, skip=()):
    """-> (calls {target: [sites]}, tails {target: [sites]}, unknown [sites], insns set)"""
    calls, tails, unknown, seen, regs = {}, {}, [], set(), []
    todo = [entry]
    while todo:
        a = todo.pop()
        while a not in seen and a not in skip:
            seen.add(a)
            i = img.ins.get(a)
            if i is None:
                unknown.append((a, 'not code'))
                break
            code, mn, ops, note = i
            nxt = a + 2
            if mn in ('rts', 'rte'):
                seen.add(nxt)
                break
            if mn == 'bra':
                seen.add(nxt)
                a = int(ops, 16)
                continue
            if mn in ('bt', 'bf', 'bt.s', 'bf.s'):
                todo.append(int(ops, 16))
                a = nxt
                continue
            if mn == 'bsr':
                calls.setdefault(int(ops, 16), []).append(a)
                a = nxt
                continue
            if mn in ('jsr', 'jmp'):
                regs.append((a, mn, ops))
                if mn == 'jmp':
                    seen.add(nxt)
                    break
                a = nxt
                continue
            if mn in ('braf', 'bsrf'):
                unknown.append((a, mn + ' ' + ops))
                if mn == 'braf':
                    break
                a = nxt
                continue
            a = nxt
    for a, mn, ops in regs:
        t = literal_before(img, entry, a, _reg(ops), seen)
        if t is None:
            unknown.append((a, mn + ' ' + ops))
        else:
            (calls if mn == 'jsr' else tails).setdefault(t, []).append(a)
    return calls, tails, unknown, seen


def tree(img, root, skip_in_root=(), limit=4000):
    """every function reachable from root -> {entry: walk result}"""
    out, todo = {}, [root]
    while todo and len(out) < limit:
        f = todo.pop()
        if f in out or not (0x80000000 <= f < 0x80600000 or 0xA0000000 <= f < 0xA0600000):
            continue
        g = f - 0x20000000 if f >= 0xA0000000 else f        # P2 code: same bytes as P1
        w = walk(img, g, skip_in_root if f == root else ())
        out[f] = w
        todo.extend(w[0].keys())
        todo.extend(w[1].keys())
    return out


def literals(img, insns):
    """every literal a function loads with mov.l @(disp,pc) -> {value: [sites]}"""
    lit = {}
    for a in insns:
        i = img.ins.get(a)
        if i and i[1] == 'mov.l' and i[3] is not None and i[2].startswith('0x'):
            lit.setdefault(i[3], []).append(a)
    return lit


def mnemonics(img, insns):
    return {img.ins[a][1] for a in insns if a in img.ins}


def fnv(b):
    h = 0x811C9DC5
    for x in b:
        h = ((h ^ x) * 0x01000193) & 0xFFFFFFFF
    return h
