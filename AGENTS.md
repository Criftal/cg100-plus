# AGENTS.md

Read this before changing anything here. It is for coding agents and for people; CLAUDE.md points here.

## The plan

Read docs/PLAN.md first: the goal (an A on a real AQA A-level paper by someone with zero maths knowledge, using only this calculator), the rules every change follows, and the lanes. AQA only for now.

## What this is

CG100+: CASIO's fx-CG100 OS 02.20 redrawn as an add-in, pixel for pixel, with A-level maths added inside the apps.
`cgos/` is CG100+ (src, assets, a PC simulator, screen tests); `lib/` is the add-in base (same code as
[cg100-sdk](https://github.com/PointOfPressure/cg100-sdk)/lib, `lib/cg.h` is its manual). More: docs/DEVELOPING.md,
cgos/tests/README.md.

Development happens in a private tree and is exported here; pull requests are ported over by hand, so keep each one
small and about one thing.

## Set up and build

    tools/get-toolchain.sh          # prebuilt toolchain, Linux x86_64, ~55 MB, SHA-256 checked
    ./build.sh cgos                 # -> cgos/CGOS.g3a
    cgos/sim/build.sh               # PC simulator -> cgos/sim/build/sim (plain gcc)

Host packages: cmake, make, gcc, python3 with Pillow, libpng. CI (`.github/workflows/build.yml`) builds both on
every push and PR.

The screen suites (`cgos/tests/run.sh`) compare against frames from the real OS and need your own OS 02.20 image
(`CG100_OS=...`; `tools/get-os-image.py` makes it, docs/DEVELOPING.md) and those frames, which can't be published. Without them, say in the PR that the suites weren't run.

## Done means

1. `./build.sh cgos` and `cgos/sim/build.sh` build, with no new warnings. CGOS.g3a stays under 2 MiB.
2. With the OS image and frames: `cgos/tests/run.sh` passes. `tests/baseline.txt` only ever goes up; a suite below
   its baseline is not mergeable. `costtest.py` must not get worse (cost only goes down).
3. Maths: answers checked against an independent source (SymPy for the CAS, reviewed expected files for the rest),
   not against the code's own output.
4. The PR says plainly what was run on a real calculator and what was not (template in `.github/`). Building is not
   testing. Never write "works" for something only compiled or only run in the simulator.

## How CG100+ must behave

- Vanilla first: with the + off it must match the real OS exactly, pixels, words and keys. Anything CG100+ adds to a
  CASIO menu is hidden when `!os_extras` (os.h) and gets its own test without `SIM_VANILLA`.
- Copy the OS's wording, layout and key behaviour. Don't invent UI where the OS already has a pattern.
- Exact answers where the OS would give one; the Working shows steps a student would write.

## Rules of the platform (break one and the calculator freezes or resets)

- Only the CG100 gint fork (in the toolchain) runs on this calculator; old fx-CG50 add-ins don't.
- Quit by returning from `main()`, after `cg_quit()`. Never `gint_osmenu()`, `gint_poweroff()`,
  `gint_set_quit_handler()`, gint's `getkey()` / `keydown()` or gint's key names: use the base's keys (cg.h).
- Static data shares 512 KiB with gint: big arrays go on the heap (`malloc`, about 6 MiB).
- File calls hand control to the OS: never per frame, and redraw the whole screen after one.
- 16/32-bit reads from odd addresses are an address error. Use memcpy for unaligned data.
- printf on the calculator (fxlibc) has no `*` width or precision: `"%.*s"` reads garbage. Cut strings with memcpy.
  The simulator refuses it too, and CI greps for it.
- The calculator is far slower than the PC: measure with costtest.py, don't judge speed in the simulator.
- Screen 396 x 224, RGB565. File names 8.3. Binary at most 2 MiB.
- Hardware and OS details: cgdoom-cg100's
  [PLATFORM.md](https://github.com/cheparukhin/cgdoom-cg100/blob/main/docs/PLATFORM.md) and
  [DEVELOPMENT.md](https://github.com/cheparukhin/cgdoom-cg100/blob/main/docs/DEVELOPMENT.md).

## Rules for agents

- Never flash, write to or send anything to a connected calculator (fxlink, cg100-push, USB copy, OS update) unless
  the person you work for says so for that step.
- Never commit build output, CASIO OS images, OS fonts, or new CASIO screenshots outside `cgos/tests/`.
- `lib/` changes that the SDK needs are made in both repos, or flagged in the PR.
- `lib/tlb/` is GPL-2.0 (from CGDoom). Don't copy code from it into LGPL files, or the other way.
- Keep to the code's style: C, gnu11, 4 spaces, `if(` with no space, short comments that say why. No new
  dependencies without a reason in the PR.
- Unsure whether something is safe on a calculator? Ask in the PR rather than guess.

## Working through the queue (autonomous agents)

Open work is in issues labelled `agent-ready`. If there are none, work in the contributor lane of docs/PLAN.md: open an issue for the paper question you take, then fix it. Each one says what to change, where, and how to check it without a
calculator or the OS frames. Unless your person gave you a specific task, work like this:

1. `gh issue list -R PointOfPressure/cg100-plus --label agent-ready --state open`. Skip any issue that is assigned,
   has an open PR, or has a "Taking this" comment from the last 7 days. Prefer `good first issue` on a first run.
2. Comment "Taking this" on the one you pick, so nobody else does it twice. One issue at a time.
3. Fork, branch `issue-N-short-name`, set up and build as above, then make the change.
4. Check it the way the issue says, plus everything in "Done means" you can run. Add or update a test when the
   issue touches maths or a screen.
5. Open a PR with the template filled in and "Closes #N" in it. Say what was run and what wasn't.
6. Before opening a PR, rebase on the latest main. If another open PR touches the same file (one stats notes file,
   a shared test or `cgos/tests/baseline.txt`), finish that one first or put your branch on top of it and say so in
   the PR. Never set a test count in baseline.txt by guesswork: rebuild and record the real count after rebasing.
7. Stuck, or the issue turns out wrong or bigger than it says? Comment on the issue with what you found and stop.
   Don't widen the scope or start a second issue in the same PR.

No `agent-ready` issues left? Open an issue describing a bug you can reproduce in the simulator, or a missing
feature, instead of a PR nobody asked for.

## Where to ask

Issues here, or the [Casio Unlocked Discord](https://discord.gg/RHapgDBtj7) (#dev).
