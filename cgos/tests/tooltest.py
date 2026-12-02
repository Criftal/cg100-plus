#!/usr/bin/env python3
"""cas_tools.c (compsq, polydiv, sumseries, newton, trap, implicit, paramdiff, verify) against reviewed answers.
    python3 tests/tooltest.py [--update]
tooltest_cases.txt: harness lines "tool NAME;arg;arg"; tooltest_expected.txt: its output, checked by hand."""
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/tooltest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe, HERE + '/castest.c']
    + [HERE + '/../src/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')] + ['-lm'])
cases = [l.strip() for l in open(HERE + '/tooltest_cases.txt') if l.strip()]
got = subprocess.run([exe], input=''.join(c + '\n' for c in cases), capture_output=True, text=True).stdout.splitlines()
exp_path = HERE + '/tooltest_expected.txt'
if '--update' in sys.argv:
    open(exp_path, 'w').write('\n'.join(got) + '\n'); print('updated'); sys.exit()
exp = open(exp_path).read().splitlines()
num = re.compile(r'-?\d+\.\d+(?:e-?\d+)?')
def same(g, e):
    if g == e: return True
    a, b = num.findall(g), num.findall(e)
    return num.sub('#', g) == num.sub('#', e) and len(a) == len(b) and all(abs(float(x) - float(y)) < 1e-9 * (1 + abs(float(y))) for x, y in zip(a, b))
good = 0
for c, g, e in zip(cases, got, exp):
    if same(g, e): good += 1
    else: print('DIFF', c, '\n  got', g, '\n  want', e)
print('passed %d of %d' % (good, len(exp)))
