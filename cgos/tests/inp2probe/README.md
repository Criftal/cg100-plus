# inp2probe: the same keys into the real OS (emulator, CDP 9335) and the simulator

- `emu_batch.sh CALLS`: starts the headless emulator if it isn't up (brave on 9335, /tmp/cg100-emu.lock held,
  fd 9 closed for brave), runs one `./emu` call per line, stops brave at the end (KEEP=1 leaves it).
- `probe.py CASES [--emu] [--only a,b]`: CASES lines are `name | app | keys` (app: calc eq gt stat dist; S = a
  shot). The emulator gets the US HOME badge and a reset prefix per app, the sim (SIM_APP=os, vanilla, Radian) the
  UK badge and no prefix. Prints the pixel difference per shot (the closer of two emulator shots 450 ms apart, for
  the blink); sheets in /tmp/inp2/sheet. Paths are /tmp/inp2: make it first (`mkdir -p /tmp/inp2/{e,s,sheet}`).
- `mont.py OUT name_i ...`: emulator | sim rows for those shots.
- Keep a batch under ~10 cases (each call ~25-40 s; the command must end inside 10 minutes).
- The emulator keeps its state between calls (Equation remembers degree/unknowns, it sometimes drops a key at
  350 ms per key): read a frame before believing a difference.
