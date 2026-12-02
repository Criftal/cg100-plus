#!/usr/bin/env python3
"""Checks BADAPPLE.BIN against the video, and counts the decoding work.

    python3 -I badapple/tools/verify.py VIDEO BADAPPLE.BIN OUTDIR

Builds hostdec.c + ../src/codec.c with gcc, decodes every frame, and compares
each one with frames from its own ffmpeg run (thresholded here, not by encode.py).
Writes a few side-by-side PNGs to OUTDIR (ffmpeg left, decoded right)."""
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

W, H = 148, 111
SAMPLES = [0, 149, 150, 840, 1500, 2345, 3000, 4321, 5400, 6000, 6571]


def main():
    video, packed, outdir = sys.argv[1:4]
    here = os.path.dirname(os.path.abspath(__file__))
    src = os.path.join(here, "..", "src")
    os.makedirs(outdir, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = os.path.join(tmp, "hostdec")
        subprocess.run(["gcc", "-O2", "-Wall", "-Wextra", "-std=gnu11", "-I", src,
                        os.path.join(here, "hostdec.c"),
                        os.path.join(src, "codec.c"), "-o", exe], check=True)
        raw = os.path.join(tmp, "frames.bits")
        subprocess.run([exe, packed, raw], check=True)
        bits = np.fromfile(raw, np.uint8).reshape(-1, H, (W + 7) // 8)
        got = np.unpackbits(bits, axis=2)[:, :, :W]

        ffmpeg = subprocess.Popen(
            ["ffmpeg", "-v", "error", "-nostdin", "-i", video, "-vf",
             "fps=30,scale=%d:%d:flags=area,format=gray" % (W, H),
             "-f", "rawvideo", "-"], stdout=subprocess.PIPE)
        bad = []
        changed_rows = []
        prev = np.zeros((H, W), np.uint8)
        count = 0
        while True:
            grey = ffmpeg.stdout.read(W * H)
            if len(grey) < W * H:
                break
            i, count = count, count + 1
            if i >= len(got):
                continue
            grey = np.frombuffer(grey, np.uint8).reshape(H, W)
            want = (grey >= 128).astype(np.uint8)
            if not np.array_equal(want, got[i]):
                bad.append(i)
            ref = np.zeros_like(prev) if i % 150 == 0 else prev
            changed_rows.append(int(np.any(want != ref, axis=1).sum()))
            prev = want
            if i in SAMPLES:
                pair = np.full((H, 2 * W + 4), 128, np.uint8)
                pair[:, :W] = want * 255
                pair[:, W + 4:] = got[i] * 255
                Image.fromarray(pair).resize(
                    (pair.shape[1] * 2, H * 2), Image.NEAREST).save(
                    os.path.join(outdir, "frame%05d.png" % i))
        if ffmpeg.wait() != 0 or count != len(got):
            sys.exit("FAIL: ffmpeg gives %d frames, decoder %d" % (count, len(got)))
        if bad:
            sys.exit("FAIL: %d frames differ, first %s" % (len(bad), bad[:10]))
    rows = np.array(changed_rows)
    print("PASS: all %d frames match ffmpeg pixel for pixel" % count)
    print("pixels decoded per frame: mean %d, 99th percentile %d, worst %d (of %d)"
          % (rows.mean() * W, np.percentile(rows, 99) * W, rows.max() * W, W * H))


if __name__ == "__main__":
    main()
