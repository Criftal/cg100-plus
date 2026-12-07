# CG100+ tests

    cgos/tests/run.sh            build the simulator from this working copy, run every suite, compare with baseline.txt
    cgos/tests/run.sh stattest   one suite
    python3 cgos/tests/stattest.py -v word    one suite, with side-by-side sheets in tests/conform/

- The simulator is `cgos/sim` (sim.c + build.sh): it compiles every `cgos/src/*.c` except main.c, home.c and
  packed_assets.c for the PC and replays key names. `SIM_APP=<name>` picks the app (names in `src/apps.c`),
  `SIM_FULL=1` Full Screen, `SIM_PANEL=1` whole panel, `SIM_STORE=<dir>` real file storage, `SIM_X`.
- Reference: the real OS frames, `~/dev/cg100/emu/ref/scrape` (index.json + frames/), linked as tests/ref.
- A new app: add `src/<app>.c` defining its run function (see `src/apps.h`; the weak stub goes away by itself),
  copy disttest.py to <app>test.py, add a line to baseline.txt (`score.py --update <app>test`).
- baseline.txt only ever goes up. A suite below its baseline = do not merge.
- vartest.py: the shared variable store (src/vars.c): the VARIABLE menu's filled rows against screens from the real OS
  (tests/varref/), save and reload through SIM_STORE, and damaged files. Also the apps on the store: Statistics,
  Graph&Table, Equation and Calculate's screens against real-OS frames, "stored in one app, read in another" and
  "close and reopen keeps it".
- Maths harnesses: eqroots_test.py (and later evaltest, castest ...): values, not pixels.
- The suites run with SIM_VANILLA=1 (set by run.sh): CG100+'s own menu items (os_extras in os.h) are hidden so vanilla
  screens match the real frames exactly. Anything CG100+ adds to a Casio menu must be skipped when !os_extras, and gets
  its own test without SIM_VANILLA.
- trigtest.py: trig equations in an interval vs reviewed answers (trigtest_expected.txt; --update after checking by hand).
- simulttest.py: simultaneous equations vs reviewed answers (simulttest_expected.txt).
- ineqtest.py: inequalities vs reviewed answers (ineqtest_expected.txt; --update after checking by hand).
- inttest.py (SymPy): every integral in inttest_cases.txt must integrate and differentiate back.
- castest.py (needs SymPy: ~/dev/cg100/venv/bin/python tests/castest.py): the symbolic core against SymPy.

## printf on the calculator (BC1)

- The calculator's libc (fxlibc) has no `*` width or precision in printf (`"%.*s"`, `"%0*d"`): it skips the star and takes
  the count as the next argument, so `"%.*s"` prints whatever is in memory at address <count>. Never use a star: cut strings
  with memcpy. The simulator's snprintf/sprintf refuse it the same way (`sim/fxprintf.h`: the text becomes `F@FFGF!$R~tGf`
  and a `SIM:` line goes to stderr), so it shows in the screen suites.
- titletest.py: the titles of popups two and three levels deep in Graph&Table, Calculate (Catalog, Settings, Matrix),
  Equation, Formula Solver, Statistics, Distribution and Recursion, read from what is drawn (`SIM_TEXTLOG=1`: every os_text
  string on stderr), and no starred printf format in src/ or lib/.

## Speed (P1)

The calculator is slow and the simulator is not, so speed is measured as cost, not felt.

    python3 cgos/tests/costtest.py            cost of every key of 28 fixed key sequences (menus of every app, the graph,
                                              Trace, G-Solve, Pan, Zoom, tables, lists, HOME); FAILS when a key costs more
                                              than 15% (and 30000) over tests/costtest_baseline.txt
    python3 cgos/tests/costtest.py gt-tools   only the sequences with that word in their name
    python3 cgos/tests/costtest.py --update   write the baseline again (only after looking at the table: it should only go down)
    python3 cgos/tests/costtest.py --check    every prefix of every sequence drawn twice, normally and with SIM_SLOW=1
                                              (= everything drawn again on every key, as before P1): the frames must be the same
    python3 cgos/tests/costtest.py --fuzz 300 300 random key sequences in each of 18 starting screens, compared the same way
                                              (FUZZ_SEED=word: other sequences; SIM_FULL=1: Full Screen; COST_SIM=path: another
                                              build of the simulator, such as one made with -fsanitize=address)
    cgos/tests/slowcheck.sh                   every frame of every screen suite, normally and with SIM_SLOW=1: must be the same
    cgos/tests/keytest.sh                     src/keywait.c against lib/keys.c on a made-up keyboard

- The counter: `SIM_COST=1 sim/build/sim KEYS > out.ppm` prints on stderr, per key,
  `COST key instructions pixels-through-gint changed-pixels glyphs measured evals images frames copied-pixels`.
  Instructions are this PC's (perf counter): not the calculator's, but a key that takes 20 times fewer here takes far fewer
  there. costtest's cost = instructions + copied pixels. If perf is not allowed (kernel.perf_event_paranoid > 2) the
  instruction count is 0 and costtest is of no use.
- `SIM_APP=home` runs the HOME screen (src/home.c is in the simulator build now).
- homesearchtest.py (G3, extras only): CATALOG on HOME (SHIFT CATALOG too) opens Calculate's search over HOME; each
  kind of pick from HOME (command, form, form answer, "say where" row, BACK) against the same pick from Calculate,
  read with SIM_TEXTLOG / SIM_MATHLOG and frame against frame; with SIM_VANILLA=1 CATALOG does nothing on HOME.
- `SIM_SLOW=1`: no kept pictures, every key draws everything. `SIM_HASHLOG=file`: a line per run with the keys and a
  number made from the last frame (slowcheck.sh).
- Before changing a popup, a menu loop or the graph: run costtest (no SLOWER), costtest --check, costtest --fuzz 300 and
  slowcheck.sh as well as run.sh. A new menu gets a sequence in costtest.py's SEQ and its line in the baseline.
- The rules the fast paths rely on (os.h, popup.c, gt_graph.c):
  a popup's panel is white inside and covers everything its key loop draws; a popup_art hook draws only inside its own row
  (else set popup_art_whole); the screen behind a popup does not change while the popup is open, except the SHIFT/ALPHA mark
  (popup_input looks at keypad_mod); everything draw_graph's picture depends on is in graph_key().

## Explore (G3)

Graph&Table > Graph tab > Tools > Explore (src/gt_clear.c) is a CG100+ extra, so its tests run without SIM_VANILLA.

    python3 cgos/tests/cleartest.py           23 fixed views against cleartest_expected.txt, and the cost of 25 keys (first
                                              plot, pan, zoom, next point, trace) against cleartest_cost.txt (run.sh runs this)
    python3 cgos/tests/cleartest.py --check   every prefix of every view, normally and with SIM_SLOW=1 (everything plotted
                                              again on every key): the same pixel for pixel; and each view with every key
                                              after the first pressed during the plot before it ("!KEY"): the same last frame
    python3 cgos/tests/cleartest.py --fuzz 300   300 random key sequences in each of 6 function sets, compared the same way
                                              (COST_SIM=path: a build made with -fsanitize=address,undefined)
    ~/dev/cg100/venv/bin/python3 cgos/tests/cleartest.py --poi [-v]   the points of interest of 20 function sets against
                                              SymPy (roots, turning points, y-intercepts, intersections; every exact label's value)
    python3 cgos/tests/cleartest.py --update --shots DIR   new baselines; LOOK at DIR/*.ppm first

- Simulator: a key written `!KEY` is one that arrives while the key before it is still being worked on (sim_key_poll);
  `SIM_DEG=1` degrees; `SIM_VARS=A=2,B=0.5` letters' values; `SIM_POI=1` prints the points found (and `WORK` lines when
  FORMAT opens the Working); `SIM_ST=1` with it prints every kept sample.
- The rule the fast paths rely on: everything is placed on whole pixels counted from one fixed point (ax, ay, ox, oy), and
  what is kept per column is a function of the formula and the view alone. Where a kept sample changes after a pan
  (a bend that came on to the screen, a jump seen now) prepare() marks its columns (touch) and pan() paints them again.
  Change prepare(), curve() or poi_scan(): run --check and --fuzz 300 (both must say 0 different).

## Command tokens (TOK1)

CG100+'s own commands (every row of Catalog > Algebra and Catalog > Calculus: expand(, solve(, statpts( ...) are one token
each, like the OS's sin( and GCD(: the Catalog item itself is the token (CAT_TOK_FN + item, catalog.c), so there is one
table (catalog_data.h, from tools/mkcatalog.py's ALGEBRA) and a new command needs nothing more than its row there. A pick
types name() with the cursor inside, as the OS's Catalog does for its own functions. The letter form (expand( as
separate characters, as builds before TOK1 typed it) gives the same text to the evaluator and still works.

    python3 cgos/tests/toktest.py            every command: picked whole, LEFT/RIGHT cross it in one step, DEL takes it whole;
                                             a sample typed and answered against tok_frames/ (Calculate and Graph&Table);
                                             the letter form through sim --cas (toktest_expected.txt)
    python3 cgos/tests/toktest.py --update   write the frames and answers again (look at them first)
    python3 cgos/tests/uxtest.py             UX1: the hint bar for every command and argument, arguments typed as (x,y) / [ ] / Vct A /
                                             side by side, Argument ERROR texts (uxtest_expected.txt), the SHIFT CATALOG search; frames in ux_frames/
    python3 cgos/tests/uxtest.py --update    write the frames and texts again (look at them first)
    python3 cgos/tests/searchtest.py         G3a: Paper 3's words (correlation, mutually exclusive, normal, quartile, sampling,
                                             significance ...) typed from HOME find their row first, its fact or route, and the
                                             route's screen; words drawn (SIM_TEXTLOG), no frames

## UX2

    python3 cgos/tests/ux2test.py            the fraction / mixed / nth-root keys, AC's "Delete All?" and the history's edit, re-run and
                                             copy against 68 real-OS frames (ux2_ref/, index.json = frame, keys; extras off); the
                                             extras' screens (EXE solves, Graph Solve exact row, Help, Equation type) against ux2_frames/
    python3 cgos/tests/ux2test.py --update   write ux2_frames/ again (look at them first); ux2_ref/ is never written

- AC on an empty line with history asks "Delete All?" (as the OS does): a key script that used AC to empty the history
  presses `AC OK`.
- `1 FRAC 2` types ½ (the value before the key is the numerator); the old order `FRAC 1 DOWN 2` still works.

## CQ1: the CAS on ordinary A-level questions

    ~/dev/cg100/venv/bin/python3 cgos/tests/cqtest.py            367 commands through sim --cas (so through cas_line, as Calculate runs
                                             them): what the screen shows, the answer in SymPy syntax and the Working, against
                                             cqtest_expected.txt; and every answer checked by value against SymPy (roots by sign
                                             changes, inequalities at 4000 points, derivatives and integrals at random points,
                                             definite integrals against Simpson's rule). Without SymPy (python3, as run.sh runs
                                             it) only the golden comparison runs.
    ~/dev/cg100/venv/bin/python3 cgos/tests/cqtest.py --update   write the golden file again; refused while SymPy calls an answer wrong
    ~/dev/cg100/venv/bin/python3 cgos/tests/cqsweep.py [file] [-v]   the sweep alone: WRONG / REFUSED / UNCHECKED lines and a count
                                             (cqsweep_cases.txt, 298 inputs; -v prints every answer to read the forms)

- A case line is a command as typed (`INF` = the infinity glyph 7F 53; `deg: ` in front = Degrees).
- `SIM_CASTEXT=1 sim/build/sim --cas "cmd(...)"` prints the answer in SymPy syntax on stderr as `    = text` (after the
  line the screen shows, before the Working lines of SIM_WORK=1).
- solve( with the unknown inside sin/cos/tan (and no other letter) is trigsolve( over one turn from 0 in the angle unit;
  cas_solve itself is unchanged (principal value), because the Formula Solver and the K2 tools rely on it.

## HIST1: Calculate's history

- calctest.py also replays `tests/hist1_ref/` (index.json: path, frame, keys; 97 frames taken from the real OS on 1 Dec 2026):
  Prime Factorization, the cursor after an error (a 9 typed after BACK shows where it is), automatic Ans, SHIFT + cursor
  keys, BACK on the input line, bracket colours. Groups `hist1-*` in its output; `python3 calctest.py hist1` runs them alone
  with the value tests (two key sequences that must end on the same screen: re-running dependent lines and so on).
- vartest.py: the history record of CG100P.VAR (tag 7): saved on leaving, shown again after a fresh start, edited and run
  again after it, a matrix answer worked out again, damaged records (7 named ones and 200 mangled: no crash).
- The history is in the file now: a key script that restarts with a store and presses AC first meets "Delete All?".
- A frame from the emulator can miss the blinking cursor: take two, 500 ms apart (`shot=a.png wait=500 shot=b.png`).

## LST1: lists in Calculate

    python3 cgos/tests/listtest.py [N] [seed] [-v]   values through sim --eval (every function of Catalog > Statistics, N random
                                             list expressions against Python, SolveN's list against numpy's roots), 43 real-OS
                                             frames (list_ref/, index.json = frame, what, keys, allowed pixels) and the shared
                                             store (a list stored in Calculate is in Statistics' List Editor, and the reverse)

- The frames were taken with the emulator in the US region (Catalog > Statistics is key 8 there); index.json holds the
  simulator's UK keys (CATALOG, 12 DOWN, OK). A negative allowance compares by shape, up to that many rows up or down.
- In sim --eval a list is typed as the Catalog types it: `{1,2,3}`, `List1` or `List 1`, `ListAns`, `List1[2]`, `?List1`
  (the delta), `StdDev_?(`, `Variance_?^2(`, `List>Mat(`, `Mat>List(`. An answer of more than 20 elements prints as
  `List Result`: read it with `ListAns[k]`, `Dim(ListAns)` or `Sum(`.
- fntest's SolveN / FMin / FMax cases and the counted random functions now answer lists: fntest reads the first element.

## UX3: wrong answers and honest errors

- cqtest runs `sim --cas` with SIM_REASON=1: an ERROR line in cqtest_expected.txt carries its reason. A case line may start
  with `abi: ` (Complex Mode a+bi, `SIM_ABI=1`): its roots are checked by SymPy (each makes lhs-rhs 0, one per degree).
- `sim --cas` prints `    note: ...` for the line Calculate shows under a result ("+2 complex roots (Complex Mode: a+bi)").
- cqsweep's root check makes a scanned root exact (nsimplify with pi) and drops it where the equation has no value
  (sin 360 deg is 0: cosec 360 is not a root); a scanned stationary point must survive Newton (e^-35 is not a root).
- ux2_ref/ux3-shiftexe.png: the real OS (emulator, 1 Dec 2026) shows 0 for SHIFT EXE on `5^(x-2)=71570`; only the result
  row is compared (the typed line's spacing after the exponent is 1 px apart, math2d).


## SAVE1: what a student typed is kept

- CG100P.VAR is version 2: every number little-endian (a calculator file and a simulator file are the same); version 1
  files (main before SAVE1, this machine's order) still load. New records: T_APP (8, one per app: Equation, its Solver,
  Recursion, Distribution, Num Ineq, Statistics and its test forms, the Formula Solver, Free Body; packed with vars.h's
  vp_* / vr_*), T_EXACT (9, the exact form of a stored list, matrix or vector) and T_SYMANS (10, a symbolic Ans).
- Saved when an app is left (main.c), and on the calculator after 1.5 s without a key following a burst of keys
  (keywait.c, calculator only); a save writes the file only if its checksum moved. In the simulator the key `IDLE` is
  that pause.
- An app now opens where it was left (tab, cell, values), as the real OS does: a key script that uses SIM_STORE meets the
  state of the last run in that store. Use a fresh folder per script.
- vartest.py: "kept:" (each app typed, left, started again: the same screen pixel for pixel), exact values, main's file
  (save1_main.var), saving on a pause and not without a change, damaged state records, the file cut at every 64th byte,
  200 mangled files. `vartest.py --asan` builds a simulator with -fsanitize=address,undefined for the damaged-file runs
  (or SAN_SIM=path). save1_ref/: the real OS's frames of an app left and opened again.


## STW1: statistics sentences (extras only)

    python3 cgos/tests/notestest.py [word] [-v]   every list of src/x_statnotes.c (Distribution > Tools > Conditions, a test's
                                             Results > Tools > Assumptions, calculation Results > Tools > Comment, List Editor >
                                             Tools > Sampling, Hypothesis Test form > Tools > Which Test?) read as text with
                                             SIM_TEXTLOG=1 (the Working viewer's WORKQ / WORK rows and its title) against
                                             notestest_expected.txt; and each new Tools row: there with the extras, gone with
                                             SIM_VANILLA=1
    python3 cgos/tests/notestest.py --update     write the golden file again (check each new line against its mark scheme first)

- A case with a 'pre' part runs Statistics first in the same SIM_STORE folder, then `IDLE` (the pause that saves), so
  Distribution's Conditions sees Statistics' last data (fn_stat.c's variables).
- RanInt# in the simulator starts from the same seed every run, so the random lists are repeatable.
