#!/usr/bin/env bash
# SH4 decode cost: badapple/tools/simbench/run.sh [BADAPPLE.BIN]
# Needs ~/dev/cgdoom-cg100 (toolchain, src/sim runtime) and its 64-bit
# simulator (make -C ~/dev/cgdoom-cg100/src/sim sim-tool), or SIM_RUN=<path>.
set -e
here=$(cd "$(dirname "$0")" && pwd)
bin=$(realpath "${1:-$here/../../out/BADAPPLE.BIN}")
src=$here/../../src
CG=$HOME/dev/cgdoom-cg100
CC=$CG/toolchain/bin/sh-elf-gcc
RUN=${SIM_RUN:-$CG/build-sim/tools/sh-elf-run64}
[ -x "$RUN" ] || { echo "no sh-elf-run64 at $RUN (set SIM_RUN)"; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
make -s -C $CG/src/sim SIM_BUILD=$tmp sim-runtime > /dev/null
flags="-m4-nofpu -mb -O2 -std=gnu11 -fno-strict-aliasing -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -Wall -Wextra -I$src -I$CG/src/sim"
$CC $flags -c "$src/codec.c" -o "$tmp/codec.o"
$CC $flags -c "$here/bench.c" -o "$tmp/bench.o"
$CC -m4-nofpu -mb -nostdlib -nostartfiles -T $CG/src/sim/sim.ld \
    -Wl,--gc-sections -Wl,--no-warn-rwx-segments -o "$tmp/bench.elf" \
    $tmp/sim/crt0.o $tmp/sim/syscalls.o $tmp/sim/libc-glue.o $tmp/codec.o $tmp/bench.o \
    -Wl,--start-group -lc -lopenlibm -lgcc -Wl,--end-group
"$RUN" "$tmp/bench.elf" "$bin" | tee "$tmp/out.txt"

# the same hash from a host decode
gcc -O2 -std=gnu11 -I "$src" "$here/../hostdec.c" "$src/codec.c" -o "$tmp/hostdec"
"$tmp/hostdec" "$bin" "$tmp/frames.bits" > /dev/null
host=$(python3 -I - "$tmp/frames.bits" <<'PY'
import sys
W, H = 148, 111
raw = open(sys.argv[1], "rb").read()
table = [bytes((b >> (7 - i)) & 1 for i in range(8)) for b in range(256)]
h = 2166136261
row = (W + 7) // 8
for at in range(0, len(raw), row):
    for v in b"".join(table[b] for b in raw[at:at + row])[:W]:
        h = ((h ^ v) * 16777619) & 0xffffffff
print("%08x" % h)
PY
)
grep -q "^hash $host\$" "$tmp/out.txt" && echo "SH4 output matches the host decode" \
    || { echo "FAIL: host hash $host"; exit 1; }
