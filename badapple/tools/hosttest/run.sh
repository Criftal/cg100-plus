#!/usr/bin/env bash
# The player on the host: badapple/tools/hosttest/run.sh [BADAPPLE.BIN]
set -e
here=$(cd "$(dirname "$0")" && pwd)
bin=${1:-$here/../../out/BADAPPLE.BIN}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags="-std=gnu11 -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover"
gcc $flags -I "$here/../../src" "$here/../hostdec.c" "$here/../../src/codec.c" -o "$tmp/hostdec"
"$tmp/hostdec" "$bin" "$tmp/frames.bits" > /dev/null
gcc $flags -I "$here" -I "$here/../../src" -I "$here/../../../lib" -include stdarg.h \
    "$here/run.c" "$here/../../src/codec.c" "$here/../../src/stream.c" -o "$tmp/run"
for s in play heavy slowread overload controls missing truncated readerror; do
    echo "$s:"
    "$tmp/run" "$bin" "$tmp/frames.bits" $s
done
echo "all scenarios passed"
