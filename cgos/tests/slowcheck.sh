#!/bin/sh
# Every frame of every screen suite drawn twice: as the OS draws it now (pictures
# kept, only changed rows drawn) and with SIM_SLOW=1 (everything drawn again on
# every key). The two must be the same pixel for pixel.   tests/slowcheck.sh [suite ...]
cd "$(dirname "$0")"
../sim/build.sh
export SIM_VANILLA=1
SUITES=${*:-$(cut -d' ' -f1 baseline.txt)}
rm -f /tmp/slowcheck.fast /tmp/slowcheck.slow
# (one pass after the other: two copies of a suite at once share its scratch files)
for n in $SUITES; do
    ( SIM_HASHLOG=/tmp/slowcheck.fast.$n timeout 900 python3 $n.py > /dev/null 2>&1 ) &
done
wait
for n in $SUITES; do
    ( SIM_SLOW=1 SIM_HASHLOG=/tmp/slowcheck.slow.$n timeout 900 python3 $n.py > /dev/null 2>&1 ) &
done
wait
for n in $SUITES; do
    [ -f /tmp/slowcheck.fast.$n ] || continue
    sort /tmp/slowcheck.fast.$n >> /tmp/slowcheck.fast; sort /tmp/slowcheck.slow.$n >> /tmp/slowcheck.slow
    rm -f /tmp/slowcheck.fast.$n /tmp/slowcheck.slow.$n
done
echo "frames: $(wc -l < /tmp/slowcheck.fast)"
if cmp -s /tmp/slowcheck.fast /tmp/slowcheck.slow; then echo "SLOWCHECK: ALL THE SAME"
else diff /tmp/slowcheck.fast /tmp/slowcheck.slow | head -20; echo "SLOWCHECK: DIFFERENT"; exit 1; fi
