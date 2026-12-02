#!/usr/bin/env python3
"""cas_trig.c R form (degrees) against reviewed answers.
    python3 tests/rformtest.py [--update]
rformtest_cases.txt: one case per line; rformtest_expected.txt: the harness output, checked by hand."""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
exe = '/tmp/rformtest'
subprocess.check_call(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-I', HERE + '/../src', '-o', exe, HERE + '/castest.c']
                      + [HERE + '/../src/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c', 'cas_series.c', 'cas_ode.c', 'cas_tools.c')] + ['-lm'])
cases = [l.strip() for l in open(HERE + '/rformtest_cases.txt') if l.strip()]
got = subprocess.run([exe], input=''.join('rformdeg %s\n' % c for c in cases), capture_output=True, text=True).stdout.splitlines()
exp_path = HERE + '/rformtest_expected.txt'
if '--update' in sys.argv:
    open(exp_path, 'w').write('\n'.join(got) + '\n'); print('updated'); sys.exit()
exp = open(exp_path).read().splitlines()
good = sum(g == e for g, e in zip(got, exp))
for c, g, e in zip(cases, got, exp):
    if g != e: print('DIFF', c, '\n  got', g, '\n  want', e)
print('passed %d of %d' % (good, len(exp)))
