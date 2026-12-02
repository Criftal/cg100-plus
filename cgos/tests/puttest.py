#!/usr/bin/env python3
"""Host test of lib/putrecv.c (Update CG100+ over the cable, in parts since cab1):
builds tests/puthost.c with gcc and runs it on a 2 MB file and, when there is
one, on this working copy's cgos/CGOS.g3a, both packed with tools/lzpack.py.
Prints "puttest passed N of M" (score.py reads it)."""
import os, random, subprocess, sys, tempfile
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'tools'))
import lzpack

tmp = tempfile.mkdtemp(prefix='puttest')
exe = os.path.join(tmp, 'puthost')
subprocess.check_call(['gcc', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                       '-o', exe, os.path.join(here, 'puthost.c'), os.path.join(here, '..', '..', 'lib', 'putrecv.c')])

# 2 MB that packs about as well as a build: text, tables, runs and noise
rnd = random.Random(1)
words = [bytes(rnd.choice(b'abcdefghijklmnopqrstuvwxyz') for _ in range(rnd.randint(2, 9))) for _ in range(800)]
parts = []
size = 0
while size < 2 * 1024 * 1024 + 12345:
    k = rnd.random()
    if k < 0.45: b = b' '.join(rnd.choice(words) for _ in range(rnd.randint(5, 60)))
    elif k < 0.85: b = bytes(rnd.getrandbits(8) for _ in range(rnd.randint(16, 400)))
    elif k < 0.95: b = b''.join(rnd.getrandbits(16).to_bytes(2, 'big') * 2 for _ in range(rnd.randint(4, 100)))
    else: b = bytes(rnd.randint(1, 3000))
    parts.append(b)
    size += len(b)
raw = b''.join(parts)[:2 * 1024 * 1024 + 12345]

files = []
for name, data in [('big', raw)] + ([('cgos', open(os.path.join(here, '..', 'CGOS.g3a'), 'rb').read())]
                                    if os.path.exists(os.path.join(here, '..', 'CGOS.g3a')) else []):
    r, p = os.path.join(tmp, name + '.raw'), os.path.join(tmp, name + '.lz')
    open(r, 'wb').write(data)
    open(p, 'wb').write(lzpack.pack(data))
    files += [r, p]
env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0')
res = subprocess.run([exe] + files, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
sys.stdout.write(res.stdout)
if res.returncode not in (0, 1):
    print('puthost exit %d' % res.returncode)
