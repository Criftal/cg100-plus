"""LZ packer for cg100-remote uploads (format: lib/remote.c lz_unpack)."""
import struct

def _len_bytes(n):
    out = bytearray()
    while n >= 255:
        out.append(255); n -= 255
    out.append(n)
    return out

def pack_block(src):
    n = len(src); out = bytearray(); table = {}; i = 0; anchor = 0
    while i + 4 <= n:
        key = src[i:i + 4]
        cand = table.get(key)
        table[key] = i
        if cand is not None and i - cand <= 65535:
            ml = 4
            while i + ml < n and src[cand + ml] == src[i + ml]:
                ml += 1
            lit = i - anchor
            tok = (min(lit, 15) << 4) | min(ml - 4, 15)
            out.append(tok)
            if lit >= 15: out += _len_bytes(lit - 15)
            out += src[anchor:i]
            out += struct.pack('<H', i - cand)
            if ml - 4 >= 15: out += _len_bytes(ml - 4 - 15)
            for j in range(i + 1, min(i + ml, n - 3)):
                table[src[j:j + 4]] = j
            i += ml; anchor = i
        else:
            i += 1
    lit = n - anchor
    out.append(min(lit, 15) << 4)
    if lit >= 15: out += _len_bytes(lit - 15)
    out += src[anchor:]
    return bytes(out)

def unpack_block(s, rlen):
    d = bytearray(); i = 0
    while i < len(s):
        tok = s[i]; i += 1; lit = tok >> 4
        if lit == 15:
            while True:
                b = s[i]; i += 1; lit += b
                if b != 255: break
        d += s[i:i + lit]; i += lit
        if i >= len(s): break
        off = s[i] | (s[i + 1] << 8); i += 2; ml = (tok & 15) + 4
        if tok & 15 == 15:
            while True:
                b = s[i]; i += 1; ml += b
                if b != 255: break
        for _ in range(ml): d.append(d[-off])
    assert len(d) == rlen
    return bytes(d)

def pack(data, block=32768):
    out = bytearray()
    for k in range(0, len(data), block):
        raw = data[k:k + block]; c = pack_block(raw)
        out += struct.pack('>II', len(c), len(raw)) + c
    return bytes(out)

if __name__ == '__main__':
    import sys, time
    d = open(sys.argv[1], 'rb').read(); t = time.time(); p = pack(d)
    # round trip
    i = 0; back = bytearray()
    while i < len(p):
        cl, rl = struct.unpack_from('>II', p, i); i += 8
        back += unpack_block(p[i:i + cl], rl); i += cl
    assert bytes(back) == d
    print(len(d), '->', len(p), '%.2fs' % (time.time() - t))
