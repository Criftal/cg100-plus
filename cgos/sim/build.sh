#!/bin/sh
# Build the simulator from THIS working copy: cgos/sim/build/sim
#   ./build.sh [extra gcc flags, e.g. -fsanitize=address,undefined]
set -e
cd "$(dirname "$0")"
SRC=../src
mkdir -p build
# images: only when a PNG changed
if [ ! -f build/assets.o ] || [ -n "$(find ../assets -name '*.png' -newer build/assets.o)" ] || [ mkassets.py -nt build/assets.o ]; then
    python3 mkassets.py ../assets build/assets.c
    gcc -w -O0 -I. -c build/assets.c -o build/assets.o
fi
# every source file except the calculator-only ones
FILES=$(ls $SRC/*.c | grep -v -e '/main\.c$' -e '/packed_assets\.c$')
# fxprintf.h: printf without '*', as on the calculator; os_text wrapped for SIM_TEXTLOG (sim.c)
gcc -w -O1 -g -DM2_HOST -DSIM_COST_ON "$@" -I. -I$SRC -include fxprintf.h -DSIM_WRAP_TEXT -Wl,--wrap=os_text -Wl,--wrap=m2_draw -Wl,--wrap=m2_draw_color -o build/sim sim.c build/assets.o $FILES -lm
