#!/usr/bin/env python3
"""get-os-image.py: pull the fx-CG100 OS 02.20 image out of CASIO's own Windows updater, for the CG100+ simulator.

    python3 get-os-image.py "fx-CG100 OS Ver.2.20 Update.exe" [os-2.20.bin]

Python 3 stdlib only, runs anywhere (nothing from the .exe is run). Steps: the InstallShield stream at the end of
the .exe -> the MSI -> its cabinet / OSupdateDLL.dll -> resource RCDATA 3070, raw deflate with one byte removed
by CASIO at stream offset 0x2ff6 -> 11,927,552 bytes. The result is checked against the known SHA-256.
The updater: CASIO's site, or TI-Planet's archive (download.php?id=5369537, SHA-256 ba959140...).
"""
import hashlib, struct, sys, zlib, io

UPD_SHA = 'ba959140d7a70a17b3be4a712cf815db763b2f5cad411cae178c554eacccd7d8'
OS_SHA = '1413bb39864b9590c80c3ba761b7a1791d5701b9f4fb3fc25c6d7bd9e89d95e7'

def die(m): sys.exit('get-os-image: ' + m)

def pe_overlay(b):
    """the bytes after the last PE section (InstallShield appends its stream there)"""
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    n, opt = struct.unpack_from('<HxxxxxxxxxxxxH', b, pe + 6)
    sec = pe + 24 + opt
    end = max(o + s for s, o in [struct.unpack_from('<II', b, sec + 40 * i + 16) for i in range(n)])
    return b[end:]

def isx_files(s):
    """files in an ISSetupStream (InstallShield 'ISx' layout), decoded"""
    if not s.startswith(b'ISSetupStream\0'): die('no InstallShield stream in this .exe')
    count = struct.unpack_from('<H', s, 14)[0]
    p = 46
    for _ in range(count):
        nlen, flags, flen = struct.unpack_from('<II2xI', s, p)
        p += 48
        name = s[p:p + nlen].decode('utf-16-le').rstrip('\0'); p += nlen
        data = bytearray(s[p:p + flen]); p += flen
        if flags & 6:
            seed = name.encode('latin-1', 'replace')
            key = bytes(c ^ m for c, m in zip(seed, b'\x13\x35\x86\x07' * len(seed)))
            chunk = 1024 if flags & 4 else len(data)
            for c0 in range(0, len(data), chunk):
                for i in range(min(chunk, len(data) - c0)):
                    v = data[c0 + i]
                    data[c0 + i] = ~(key[i % len(key)] ^ ((v << 4 | v >> 4) & 0xff)) & 0xff
        yield name, bytes(data)

def cfb_streams(b):
    """every stream of an OLE compound file (an MSI), as (size, bytes)"""
    if b[:8] != bytes.fromhex('d0cf11e0a1b11ae1'): die('the MSI is not an OLE file')
    ss = 1 << struct.unpack_from('<H', b, 30)[0]
    mss = 1 << struct.unpack_from('<H', b, 32)[0]
    nfat, dir0, _, cutoff, mini0, nmini, difat0, ndifat = struct.unpack_from('<IIIIIIII', b, 44)
    sec = lambda i: b[512 + i * ss: 512 + (i + 1) * ss]
    difat = list(struct.unpack_from('<109I', b, 76))
    d = difat0
    for _ in range(ndifat):
        v = struct.unpack(f'<{ss // 4}I', sec(d)); difat += v[:-1]; d = v[-1]
    fat = []
    for i in difat[:nfat]: fat += struct.unpack(f'<{ss // 4}I', sec(i))
    def chain(i, tab):
        while i < 0xFFFFFFFA: yield i; i = tab[i]
    read = lambda i: b''.join(sec(j) for j in chain(i, fat))
    dirs = read(dir0)
    minifat = []
    if nmini: m = read(mini0); minifat = list(struct.unpack(f'<{len(m) // 4}I', m))
    root = None
    for o in range(0, len(dirs), 128):
        e = dirs[o:o + 128]
        typ = e[66]; start, size = struct.unpack_from('<IQ', e, 116)
        if typ == 5: root = read(start); continue
        if typ != 2: continue
        if size < cutoff:
            data = b''.join(root[j * mss:(j + 1) * mss] for j in chain(start, minifat))
        else:
            data = read(start)
        yield size, data[:size]

def pe_rcdata(b, rid):
    """resource RCDATA (type 10) id rid of a PE file"""
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    n, opt = struct.unpack_from('<H12xH', b, pe + 6)
    magic = struct.unpack_from('<H', b, pe + 24)[0]
    dd = pe + 24 + (96 if magic == 0x10b else 112)
    rva = struct.unpack_from('<I', b, dd + 2 * 8)[0]
    secs = [struct.unpack_from('<IIII', b, pe + 24 + opt + 40 * i + 8) for i in range(n)]
    def off(r):
        for vs, va, rs, ro in secs:
            if va <= r < va + max(vs, rs): return r - va + ro
        die('bad resource address')
    base = off(rva)
    def entries(o):
        nn, ni = struct.unpack_from('<HH', b, o + 12)
        for k in range(nn + ni):
            name, ptr = struct.unpack_from('<II', b, o + 16 + 8 * k); yield name, ptr
    def find(o, want):
        for name, ptr in entries(o):
            if want is None or name == want: return ptr
        die(f'resource {want} not found')
    lvl = find(base, 10) & 0x7fffffff
    lvl = find(base + lvl, rid) & 0x7fffffff
    leaf = find(base + lvl, None) & 0x7fffffff
    drva, dsize = struct.unpack_from('<II', b, base + leaf)
    return b[off(drva):off(drva) + dsize]

if __name__ == '__main__':
    if len(sys.argv) < 2: die(__doc__)
    exe = open(sys.argv[1], 'rb').read()
    if hashlib.sha256(exe).hexdigest() != UPD_SHA: print('note: not the known 2.20 updater, trying anyway')
    msi = None
    for name, data in isx_files(pe_overlay(exe)):
        if name.lower().endswith('.msi'): msi = zlib.decompress(data)
    if not msi: die('no MSI in the InstallShield stream')
    dll = max((d for n, d in cfb_streams(msi) if d[:2] == b'MZ'), key=len, default=None)
    if not dll: die('no DLL in the MSI')
    raw = bytearray(pe_rcdata(dll, 3070))
    raw.insert(0x2ff6, 0xd6)          # CASIO's stream has this byte taken out
    img = zlib.decompressobj(-15).decompress(bytes(raw))
    got = hashlib.sha256(img).hexdigest()
    out = sys.argv[2] if len(sys.argv) > 2 else 'os-2.20.bin'
    open(out, 'wb').write(img)
    print(f'{out}: {len(img)} bytes, {img[0x20020:0x2002a].decode("latin-1")}, sha256 {got[:16]}...',
          'OK (the known 02.20 image)' if got == OS_SHA else 'NOT the known 02.20 image')
    sys.exit(0 if got == OS_SHA else 1)
