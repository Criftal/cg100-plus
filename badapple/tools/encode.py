#!/usr/bin/env python3
"""Video -> BADAPPLE.BIN (format: ../src/codec.h).

    python3 -I badapple/tools/encode.py badapple/src-video/badapple.mp4 \
        badapple/out/BADAPPLE.BIN

ffmpeg scales every frame to 148 x 111 (area filter, grey); a pixel is white
if it is at least 128. Takes about two minutes. Needs numpy and ffmpeg."""
import os
import struct
import subprocess
import sys

import numpy as np

W, H = 148, 111          # shown at 2x: 296 x 222 on the 396 x 224 panel
FPS = 30
GOP = 150                # a seek point every 5 s
CONTEXTS = 4096
SHIFT, ROW_SHIFT = 5, 4
TOP = 1 << 24


def read_frames(video):
    cmd = ["ffmpeg", "-v", "error", "-nostdin", "-i", video,
           "-vf", "fps=%d,scale=%d:%d:flags=area,format=gray" % (FPS, W, H),
           "-f", "rawvideo", "-"]
    raw = subprocess.run(cmd, check=True, stdout=subprocess.PIPE).stdout
    grey = np.frombuffer(raw, np.uint8).reshape(-1, H, W)
    return (grey >= 128).astype(np.uint8)


def contexts(cur, prev):
    """The 12-bit context of every pixel of a frame (see codec.h)."""
    c = np.pad(cur, 2).astype(np.uint16)
    p = np.pad(prev, 2).astype(np.uint16)

    def at(plane, dy, dx):
        return plane[2 + dy:2 + dy + H, 2 + dx:2 + dx + W]

    taps = [(c, -1, 2), (c, -1, 1), (c, -1, 0), (c, -1, -1),
            (c, 0, -1), (c, 0, -2),
            (p, 0, 1), (p, 0, 0), (p, 0, -1),
            (c, -2, 0), (p, 1, 0), (p, -1, 0)]
    out = np.zeros((H, W), np.uint16)
    for bit, (plane, dy, dx) in enumerate(taps):
        out |= at(plane, dy, dx) << bit
    return out


def initial_probs(frames):
    count = np.zeros(CONTEXTS * 2, np.int64)
    prev = np.zeros((H, W), np.uint8)
    for f in frames:
        key = (contexts(f, prev).astype(np.int64) << 1) | f
        count += np.bincount(key.ravel(), minlength=CONTEXTS * 2)
        prev = f
    zero, one = count[0::2], count[1::2]
    p = (one + 0.4) / (zero + one + 0.8)
    return np.clip((p * 65536).astype(np.int64), 96, 65440)


def encode_group(frames, init):
    """One independent range-coded stream (LZMA's coder, 16-bit odds)."""
    prob = init.tolist()
    row_prob = [0x8000, 0x8000]
    row_last = 0
    out = bytearray()
    low, rng = 0, 0xFFFFFFFF
    cache, pending = 0, 1

    def shift_low():
        nonlocal low, cache, pending
        if low < 0xFF000000 or low >= 1 << 32:
            carry = low >> 32
            byte = cache
            while pending:
                out.append((byte + carry) & 0xFF)
                byte = 0xFF
                pending -= 1
            cache = (low >> 24) & 0xFF
        pending += 1
        low = (low << 8) & 0xFFFFFFFF

    prev = np.zeros((H, W), np.uint8)
    for frame in frames:
        ctx = contexts(frame, prev)
        same_rows = np.all(frame == prev, axis=1)
        for y in range(H):
            same = int(same_rows[y])
            p = row_prob[row_last]
            bound = (rng >> 16) * p
            if same:
                rng = bound
                row_prob[row_last] = p + ((65536 - p) >> ROW_SHIFT)
            else:
                low += bound
                rng -= bound
                row_prob[row_last] = p - (p >> ROW_SHIFT)
            while rng < TOP:
                rng <<= 8
                shift_low()
            row_last = same
            if same:
                continue
            for c, bit in zip(ctx[y].tolist(), frame[y].tolist()):
                p = prob[c]
                bound = (rng >> 16) * p
                if bit:
                    rng = bound
                    prob[c] = p + ((65536 - p) >> SHIFT)
                else:
                    low += bound
                    rng -= bound
                    prob[c] = p - (p >> SHIFT)
                while rng < TOP:
                    rng <<= 8
                    shift_low()
        prev = frame
    for _ in range(5):
        shift_low()
    return bytes(out)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    video, target = sys.argv[1], sys.argv[2]
    frames = read_frames(video)
    n = len(frames)
    groups = (n + GOP - 1) // GOP
    print("%d frames, %d groups" % (n, groups), flush=True)
    init = initial_probs(frames)

    data = []
    for g in range(groups):
        data.append(encode_group(frames[g * GOP:(g + 1) * GOP], init))
        if g % 8 == 7:
            print("  group %d/%d" % (g + 1, groups), flush=True)

    offsets = [24 + 2 * CONTEXTS + 4 * (groups + 1)]
    for d in data:
        offsets.append(offsets[-1] + len(d))
    size = offsets[-1]
    head = b"BADA" + struct.pack(">6H2I", 1, W, H, FPS, GOP, groups, n, size)
    head += init.astype(">u2").tobytes()
    head += struct.pack(">%dI" % len(offsets), *offsets)
    os.makedirs(os.path.dirname(os.path.abspath(target)), exist_ok=True)
    with open(target, "wb") as f:
        f.write(head)
        for d in data:
            f.write(d)
    biggest = max(len(d) for d in data)
    print("%s: %d bytes (%.1f KB/s), largest group %d bytes"
          % (target, size, size / (n / FPS) / 1024, biggest))


if __name__ == "__main__":
    main()
