#!/bin/sh
# THEME1: every screen suite once in a theme.   tests/themeall.sh <theme> [suite ...]
# The suites compare their frames in Casio's colours (SIM_THEMECHECK=1: the
# simulator undoes the theme's tags), so each score must be the baseline's: a
# theme changes no screen's content, keys or timing. Each frame is also checked
# in the theme (sim.c theme_check): every edge between two colours that has a
# meaning must keep its contrast (text: 4.5 or Casio's own). Frames that fail
# get a line in out-<theme>/themecheck.log; none = readable.
set -e
cd "$(dirname "$0")"
T=${1:?"theme: dark, casio-unlocked, ... (theme.c)"}; shift
REF=${CG_REF:-$HOME/dev/cg100/emu/ref}
[ -e ref ] || ln -s "$REF" ref
[ -e sim ] || ln -s ../sim/build sim
../sim/build.sh
export SIM_VANILLA=1 SIM_RAD=1
export SIM_LOWER=0        # THEME2: as run.sh (EZ3: a fresh CG100+ draws a, b, c; the frames are capitals)
export SIM_THEME=$T SIM_THEMECHECK=1
O=out-$T
mkdir -p $O
rm -f $O/themecheck.log
export SIM_THEMELOG=$PWD/$O/themecheck.log
SUITES=${*:-$(cut -d' ' -f1 baseline.txt)}
for n in $SUITES; do
    ( timeout 900 python3 $n.py > $O/$n.txt 2>&1 || echo "exit $?" >> $O/$n.txt ) &
done
wait
SCORE_OUT=$O python3 score.py $SUITES || true
if [ -s $O/themecheck.log ]; then
    echo "THEMECHECK: $(wc -l < $O/themecheck.log) frames with unreadable pairs ($O/themecheck.log)"
else
    echo "THEMECHECK: every frame readable"
fi
