#!/usr/bin/env python3
"""cas_trig.c: trig equations in an interval, against reviewed answers.
    python3 tests/trigtest.py [--update]
trigtest_cases.txt: one equation per line; trigtest_expected.txt: the harness
output (radians over 0..2pi, then degrees over 0..360), checked by hand."""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/trigtest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe, HERE + '/castest.c']
                      + [HERE + '/../src/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')] + ['-lm'])
cases = [l.strip() for l in open(HERE + '/trigtest_cases.txt') if l.strip()]
inp = ''.join('trigrad %s\n' % c for c in cases) + ''.join('trigdeg %s\n' % c for c in cases)
got = subprocess.run([exe], input=inp, capture_output=True, text=True).stdout.splitlines()
exp_path = HERE + '/trigtest_expected.txt'
if '--update' in sys.argv:
    open(exp_path, 'w').write('\n'.join(got) + '\n'); print('updated'); sys.exit()
exp = open(exp_path).read().splitlines()
good = 0
for i, (g, e) in enumerate(zip(got, exp)):
    # decimals may differ in the last digits
    norm = lambda s: ''.join(ch for ch in s if not ch.isdigit()) if '.' in s else s
    if g == e or (norm(g) == norm(e) and all(abs(float(a) - float(b)) < 1e-9 * (1 + abs(float(b)))
            for a, b in zip(__import__('re').findall(r'-?\d+\.\d+', g), __import__('re').findall(r'-?\d+\.\d+', e)))):
        good += 1
    else: print('DIFF', ('rad' if i < len(cases) else 'deg'), cases[i % len(cases)], '\n  got', g, '\n  want', e)
print('passed %d of %d' % (good, len(exp)))
