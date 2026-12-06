# CG100+ plan (5 Dec 2026). Every change follows this.

THE BAR: someone sits in an exam room with a maths paper, ZERO maths knowledge, never used a calculator, and only this calculator. What they need for a question must be obvious from what is on screen and the words in the question. If they can't find it, read it, or copy the method from it, it isn't done.

THE GOAL: that student gets an A on a real AQA A-level Maths paper (7357 Papers 1, 2, 3; AS 7356 is the same content) with only this calculator. AQA ONLY for now: don't add, extend or test anything for other boards or Further Maths.

Order of importance when choosing what to fix:
1. A wrong answer (worse than no answer; if a tool can't do something, it says so plainly).
2. The novice can't find the tool from the question's words.
3. The answer is found but the method lines for the marks are missing, or not in the form asked.
4. Input feel: lag, repeated keys, keys that act unlike Casio.
5. Looks.

Rules for every tool:
1. Start from the question's words: "solve", "tangent", "stationary points", "show that", "magnitude", "area", "prove". Typed into search or seen in a menu, they lead straight to the right tool. Never assume the student knows our names (STATP, COMPS, LOGCO).
2. One obvious way per task. No duplicates or near-duplicates. If a setup screen does a task, search lists that screen, not a typed command for the same thing. Search descriptions are short enough to show in full, never cut off.
3. Setup forms take what the question gives, with fields named in the question's language ("Equation", "From", "To", "Point A", "Ratio"), in Casio's own style. Equation > Trig Solve is the model.
4. Answer in the form the question asks (exact when it says exact, every root, units, degrees), then the method lines a student writes for the marks, reached the same way on every screen, including Casio's own result screens (e.g. Equation > Solver).
5. Casio screens keep Casio's keys, look and wording. CG+ adds through Casio's own patterns (a TOOLS item, a result line, a list entry) and never changes what a Casio key does there. With the + toggle off, it is the plain Casio OS.
6. Typed commands stay for one-input transforms and power users (simplify, expand, factorise, differentiate, integrate). They are never the route a novice is shown first.
7. Less is better. Hints and help only where someone would otherwise be stuck: short, plain, Casio-looking. If a screen needs a hint to be understood, fix the screen. Removing or merging an entry counts as progress; a new section or command needs a novice critique showing marks lost and no existing screen that could do it.
8. Fast and calm: no lag, no repeated keys, nothing that surprises.

Done means: a test replays the novice's keys from HOME (as written in the critique) and gets the right answer and method lines on screen.

When you remove something, rewrite its tests to check the new route or that it is gone (same number of cases or more), and re-record changed reference frames with the reason in your report; the chain refuses any branch whose suite counts go down.

Already meets the bar: Equation > Trig Solve.
These rules are a TRIAL; the maintainer reviews them after a week. If a rule clearly makes things worse for the novice, say so in your report.

## Lanes (so work doesn't clash)

- Maintainer's chain (private tree): AQA Paper 1 (pure), input/lag/parity, battery, Exam Mode test build. Don't take work here.
- Contributors: AQA Paper 3 (pure + statistics) first; Paper 2 (pure + mechanics) next. On both, take the stats or mechanics questions; pure stays with the chain. Method: pick a real AQA 7357/3 paper section, play it as the zero-knowledge student on the simulator, mark it with AQA's mark scheme (answer and method marks), then fix the worst gaps, smallest change first, removing clutter where you can. One PR per fix, each with the paper question it wins marks on.
- Say which lane and question you're taking in an issue first ("Taking this"), so two people don't do the same thing.
