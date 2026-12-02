#!/usr/bin/env python3
"""recur.c's numeric tables against exact arithmetic done here (recurtest.py
runs this). Returns (right, total) counting every term and sum checked."""
import glob, math, os, subprocess
from fractions import Fraction as F

HERE = os.path.dirname(os.path.abspath(__file__))

def build():
    out = os.path.join(HERE, 'out')
    os.makedirs(out, exist_ok=True)
    src = os.path.join(HERE, '..', 'src')
    sim = os.path.join(HERE, '..', 'sim')
    files = [f for f in glob.glob(src + '/*.c')
             if os.path.basename(f) not in ('main.c', 'home.c', 'packed_assets.c', 'recur.c')]
    flags = ['gcc', '-w', '-O1', '-std=gnu11', '-DM2_HOST', '-I' + sim, '-I' + src]
    # sim.c gives the OS image and the screen; its main becomes the caller
    subprocess.run(flags + ['-Dmain=sim_main', '-c', sim + '/sim.c', '-o', out + '/recur_sim.o'], check=True)
    main = out + '/recur_main.c'
    open(main, 'w').write('''#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
extern uint8_t const *m2_os; int main_harness(void);
int main(void) { static uint8_t os[12 << 20]; char const *p = getenv("CG100_OS");
    FILE *f = fopen(p ? p : "os-2.20.bin", "rb");
    if(!f || !fread(os, 1, sizeof os, f)) return 1;
    m2_os = os; return main_harness(); }
''')
    exe = out + '/recurharness'
    subprocess.run(flags + ['-o', exe, main, os.path.join(HERE, 'recurharness.c'), out + '/recur_sim.o',
                            sim + '/build/assets.o'] + files + ['-lm'], check=True)
    return exe

def case(typ, first, start, end, f, init, terms, error=None):
    """f: three formulas as typed; init: three lists of first terms as typed;
    terms: {seq: function(n) -> exact value or None for ERROR} for the
    sequences with a formula, or error: the message"""
    line = '%d %d %d %d|%s|%s|%s|%s' % (typ, first, start, end, f[0], f[1], f[2],
                                        '|'.join(' '.join(i) for i in init))
    return line, (typ, first, start, end), terms, error

def memo(base, start_values, step):
    """a recursion: values from n = base, step(m, get) the term m"""
    got = {base + i: v for i, v in enumerate(start_values)}
    def get(m):
        k = max(got)
        while k < m:
            k += 1
            got[k] = step(k, get)
        return got[m]
    return get

N, N1, N2, AB, AB1, A1B, A1B1 = range(7)
NO = [[], [], []]
def cases():
    c = []
    c.append(case(N1, 1, 1, 10, ['2*@u+1', '', ''], [['1'], [], []],
                  {0: memo(1, [F(1)], lambda m, g: 2 * g(m - 1) + 1)}))
    c.append(case(N1, 1, 1, 8, ['{@u/3}', '', ''], [['1'], [], []],
                  {0: memo(1, [F(1)], lambda m, g: g(m - 1) / 3)}))
    c.append(case(N2, 1, 1, 30, ["@u' + @u", '', ''], [['1', '1'], [], []],
                  {0: memo(1, [F(1), F(1)], lambda m, g: g(m - 1) + g(m - 2))}))
    c.append(case(N1, 0, 3, 9, ['@u+n', '', ''], [['5'], [], []],
                  {0: memo(0, [F(5)], lambda m, g: g(m - 1) + (m - 1))}))
    c.append(case(N, 0, 0, 12, ['3*n-4', '{n/(n+1)}', '2^(n)'], NO,
                  {0: lambda n: F(3 * n - 4), 1: lambda n: F(n, n + 1), 2: lambda n: F(2) ** n}))
    c.append(case(N, 0, 1, 5, ['{1/(n-3)}', '', ''], NO,
                  {0: lambda n: F(1, n - 3) if n != 3 else None}))
    c.append(case(AB, 0, 1, 6, ['n*n', '@u+1', ''], NO,
                  {0: lambda n: F(n * n), 1: lambda n: F(n * n + 1)}))
    c.append(case(AB, 0, 1, 6, ['@v*2', 'n', ''], NO, {0: lambda n: F(2 * n), 1: lambda n: F(n)}))
    # a two-term formula and a general term together
    u = memo(0, [F(8)], lambda m, g: 6 * g(m - 1) + 2 * (m - 1) + 5)
    c.append(case(A1B, 0, 1, 6, ['6*@u+2*n+5', '@u*@u-2*@u+1', ''], [['8'], [], []],
                  {0: u, 1: lambda n: u(n) ** 2 - 2 * u(n) + 1}))
    # a system: each from both earlier terms
    s = {1: (F(1), F(2))}
    def sys_(m, i):
        while m not in s:
            k = max(s)
            a, b = s[k]
            s[k + 1] = (a + 2 * b, a - b)
        return s[m][i]
    c.append(case(A1B1, 1, 1, 12, ['@u+2*@v', '@u-@v', ''], [['1'], ['2'], []],
                  {0: lambda n: sys_(n, 0), 1: lambda n: sys_(n, 1)}))
    c.append(case(AB1, 0, 0, 7, ['@v+1', '@v+@u', ''], [[], ['1'], []],
                  (lambda v: {0: lambda n: v(n) + 1, 1: v})(memo(0, [F(1)], lambda m, g: 2 * g(m - 1) + 1))))
    # the phase graph example: decimals stay decimals
    c.append(case(N1, 1, 1, 10, ['0.9*@u', '@v+0.1*n-0.2', ''], [['1'], ['1'], []],
                  {0: memo(1, [F(1)], lambda m, g: F(9, 10) * g(m - 1)),
                   1: memo(1, [F(1)], lambda m, g: g(m - 1) + F(m - 1, 10) - F(1, 5))}))
    c.append(case(N1, 0, 0, 998, ['@u+1', '', ''], [['0'], [], []], {0: lambda n: F(n)}))
    c.append(case(N1, 0, 0, 5, ['{1/@u}', '', ''], [['{1/2}'], [], []],
                  {0: lambda n: F(1, 2) if n % 2 == 0 else F(2)}))
    # errors
    c.append(case(AB, 0, 1, 5, ['@v', '@u', ''], NO, {}, 'Circular ERROR'))
    c.append(case(N, 0, 1, 5, ['@u+1', '', ''], NO, {}, 'Circular ERROR'))
    c.append(case(AB1, 0, 1, 5, ['@v', "@u'", ''], NO, {}, 'Circular ERROR'))
    # v's general term cannot use a later term of u
    c.append(case(A1B, 0, 1, 5, ['@u', "@u'", ''], [['1'], [], []], {}, 'Syntax ERROR'))
    c.append(case(A1B1, 0, 1, 5, ["@v'", "@u'", ''], NO, {}, 'Circular ERROR'))
    c.append(case(N1, 0, 1, 5, ["@u' +1", '', ''], [['1'], [], []], {}, 'Circular ERROR'))
    c.append(case(N1, 0, 1, 5, ['@u+@v', '', ''], [['1'], [], []], {}, 'Syntax ERROR'))
    c.append(case(N1, 0, 1, 5, ['2+*', '', ''], [['1'], [], []], {}, 'Syntax ERROR'))
    c.append(case(N1, 1, 0, 5, ['@u', '', ''], [['1'], [], []], {}, 'Invalid Setting'))
    c.append(case(N1, 0, 5, 5, ['@u', '', ''], [['1'], [], []], {}, 'Invalid Setting'))
    c.append(case(N1, 0, 0, 5, ['', '', ''], NO, {}, 'No item is selected'))
    return c

def run(verbose=True):
    exe = build()
    cs = cases()
    r = subprocess.run([exe], input=''.join(c[0] + '\n' for c in cs), capture_output=True, text=True, timeout=300)
    blocks = r.stdout.split('\n.\n')
    good = tot = 0
    for k, (line, (typ, first, start, end), terms, error) in enumerate(cs):
        block = blocks[k].split('\n') if k < len(blocks) else ['']
        bad = []
        if terms and block[0].startswith('ERR'):
            tot += 2 * len(terms) * (end - start + 1)
            if verbose:
                print('values: %s: %s' % (line, block[0]))
            continue
        if not terms:
            tot += 1
            want = 'ERR ' + (error or '')
            if block[0].startswith(want) if error else True:
                good += 1
            else:
                bad.append('wanted %s, got %s' % (want, block[0]))
        else:
            seqs = sorted(terms)
            base = start if typ in (N, AB) else first
            for row, n in enumerate(range(start, end + 1)):
                cols = block[row].split()[1:] if row < len(block) else []
                for j, i in enumerate(seqs):
                    got = (cols[j].split(';') + [''])[:2] if j < len(cols) else ['', '']
                    t = terms[i](n)
                    vals = [terms[i](m) for m in range(base, n + 1)]
                    total = None if any(v is None for v in vals) else sum(vals, F(0))
                    for want, g in ((t, got[0]), (total, got[1])):
                        tot += 1
                        if want is None:
                            ok = g == 'ERROR'
                        elif g in ('', 'ERROR'):
                            ok = False
                        else:
                            v, _, frac = g.partition(',')
                            ok = math.isclose(float(v), float(want), rel_tol=1e-12, abs_tol=1e-12)
                            if frac:       # a fraction shown must be the exact one
                                ok = ok and F(frac) == want
                        good += ok
                        if not ok:
                            bad.append('n=%d seq %d want %s got %s' % (n, i, want, g))
        if bad and verbose:
            print('values: %s: %s | %s' % (line, bad[:3], block[:2]))
    return good, tot

if __name__ == '__main__':
    print('exact: %d of %d' % run())
