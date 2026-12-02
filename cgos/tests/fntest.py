#!/usr/bin/env python3
"""Probability, Numeric Calc and Function Analysis values (fn_prob.c, fn_num.c,
fn_solve.c), through sim/sim --eval.
    fntest.py [N] [seed]      N random cases of each kind (default 200)
FIXED: every example of the manual's Catalog Menu Details for these functions,
and answers read off the real OS 02.20 (marked OS). Then random cases checked
against Python, and the random functions' ranges. A line is the ASCII form
m2_to_ascii makes (--eval runs fn_prep on it, as the apps do). The popups'
names (fn_error_name) are not seen here, only the error code.
Prints "passed X of Y"."""
import math, os, random, re, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))

M = '\x87'                                          # an answer's minus sign
OVER = lambda a, b: '(%s)\xb9(%s)' % (a, b)          # a drawn fraction, as linear text
X10 = lambda e: '\xe6\xfc\xe6' + ('\xfe' if e < 0 else '\xfd') + ''.join('\xe5' + chr(0xc0 + int(c)) for c in '%02d' % abs(e))

# (line, expected): a number, '"text"' the result as drawn, or 'ERR1' Syntax /
# 'ERR2' Math (the popup's own name in the comment) / 'ERR3' Non-Real
FIXED = [
    # --- Probability ---
    ('5nCr2', '"10"'),                                              # OS
    ('10nPr3', 720), ('5nPr5', 120), ('5nPr0', 1), ('0nCr0', 1), ('1000000nCr1', 1000000), ('52nCr5', 2598960),
    ('5nPr3nPr2', '"3540"'),                                        # OS: left to right
    ('2*5nCr2', 20), ('5nCr2*2', 20), ('1+5nCr2', 11), ('(2+3)nCr2', 10),
    ('70nCr35', '"1.121862778' + X10(20) + '"'),                    # OS
    ('100nCr50', math.comb(100, 50)), ('9999999999nCr2', math.comb(9999999999, 2)), ('69nPr69', math.factorial(69)),
    ('100nPr100', 'ERR2'),                                          # OS: Math ERROR
    ('3nCr10', 'ERR2'),                                             # OS: Wrong argument size relationship.
    ('5.5nCr2', 'ERR2'),                                            # OS: Input value must be integer
    ('5nCr(~1)', 'ERR2'),                                           # OS: Out of Domain
    ('10000000000nCr1', 'ERR2'), ('5nPr', 'ERR1'),
    ('RanInt#(5,1)', 'ERR2'),                                       # OS: Wrong argument size relationship.
    ('RanInt#(1.5,6)', 'ERR2'),                                     # OS: Input value must be integer
    ('RanNorm#(~1,5)', 'ERR2'), ('RanBin#(5,2)', 'ERR2'),           # OS: Out of Domain
    ('Ran#1.5', 'ERR2'),                                            # OS: Invalid Type
    ('RanInt#(1,6,1000)', 'ERR2'), ('RanBin#(100001,0.5)', 'ERR2'), ('RanList#(0)', 'ERR2'),
    ('RanSamp#(1,2)', 'ERR11'), ('RanBin#(10,0)', 0), ('RanBin#(10,1)', 10), ('Ran#0', 0),
    # --- Numeric Calc (manual examples) ---
    ('Int(~3.5)', -3), ('Frac(~3.5)', -0.5), ('Intg(~10.56)', -11), ('RndFix(1.23456,3)', 1.235),
    ('MOD(17,3)', 2), ('MOD_Exp(2,4,3)', 1), ('17Rmdr7', 3), ('17Int/7', 2), ('GCD(12,18)', 6), ('LCM(4,6)', 12),
    ('(~17)Rmdr3', '"1"'),                                          # OS: never negative
    ('(~17)Int/3', '"' + M + '5"'),                                 # OS: towards zero
    ('17Int/(~3)', '"' + M + '5"'), ('17Rmdr(~3)', '"2"'), ('(~17)Int/(~3)', '"5"'),   # OS
    ('MOD(~17,3)', '"1"'), ('MOD(17,~3)', '"2"'),                   # OS
    ('MOD_Exp(2,100,7)', '"2"'),                                    # OS
    ('MOD_Exp(123456789,987654321,9999999967)', pow(123456789, 987654321, 9999999967)),
    ('MOD(5.5,2)', 'ERR2'),                                         # OS: Input value must be integer
    ('17Rmdr0', 'ERR2'),                                            # OS: Math ERROR
    ('MOD_Exp(2,~1,7)', 'ERR2'),                                    # OS: Out of Domain
    ('2+17Rmdr7*2', 8), ('1+100Int/7Int/2', 8),
    ('10/3', '"3.333333333"'), ('Rnd', '"3.333333333"'), ('Ans*3', '"9.999999999"'),   # OS
    ('Rnd*3', 'ERR1'),                                              # OS: Syntax ERROR
    ('RndFix(2/3)', 0.6666666667),
    # --- ▸Simp (Settings > Simplify > Auto) ---
    ('((15)/(60))?Simp', '"' + OVER(1, 4) + '"'),                   # OS
    ('((4)/(8))?Simp3', '"' + OVER(1, 2) + '"'),                    # OS
    # --- engineering symbols (01..0B: f p n u m k M G T P E) ---
    ('7.1\x06', '"7100"'),                                          # OS, manual
    ('5\x05', '"5' + X10(-3) + '"'),                                # OS
    ('2\x06+1', '"2001"'),                                          # OS
    ('2\x08/100\x07', '"20"'),                                      # OS, manual
    ('1\x01', 1e-15), ('1\x02', 1e-12), ('1\x03', 1e-9), ('1\x04', 1e-6), ('3\x07', 3e6), ('1\x09', 1e12), ('2\x0b', 2e18),
    # --- d²/dx² ---
    ('deriv2(x^(5),1.5)', '"67.5"'),                                # OS
    ('deriv2(e^(x),1)', '"2.718281828"'),                           # OS
    ('deriv2(sqrt(x),2)', '"' + M + OVER('\x86(2)', 16) + '"'),          # OS: -√2/16
    ('deriv2(sin(x),1)', '"' + M + '0.8414709848"'),                # OS
    ('deriv2(x^(3),2)', '"12"'), ('deriv2(x^(3)+4x^(2)+x-6,3)', 26), ('deriv2(ln(x),3)', -1 / 9),
    ('deriv2(1/x,0.01)', 2000000), ('deriv2(tan(x),1.5)', 2 * math.tan(1.5) / math.cos(1.5) ** 2),
    ('deriv2(ln(x),0.001)', -1e6), ('deriv2(sin(x),100)', -math.sin(100)), ('2deriv2(x^(2),0)+1', 5),
    ('deriv2(ln(x),~1)', 'ERR2'), ('deriv2(x^(2))', 'ERR1'),
    # --- d/dx, ∫, Σ (the manual's examples) ---
    ('deriv(x^(3)+4x^(2)+x-6,3)', 52), ('integ(2x^(2)+3x+4,1,5)', 404 / 3), ('sigma(x^(2)-3x+5,x,2,6)', 55),
    ('integ(x^(2)-4,2,3)', 7 / 3), ('integ(x^(2)-4,1,2)', -5 / 3),
    ('integ(x^(2),0,1,0.00001)', 1 / 3), ('integ(x,0,1,0)', 'ERR2'), ('integ(x,0,1,~1)', 'ERR2'),
    # UX3: ∫ on ranges that touch the edge of the domain (ln, √, 1/x, e^, trig); x's stored value
    # (0) must not be used to skip the integrand, and the ends are never worked out (Gauss-Kronrod)
    ('integ(xln(x),1,3)', '"2.943755299"'),                         # OS 1 Dec (critique1/emu-int.png)
    ('integ(ln(x),1,3)', '"1.295836866"'),                          # mpmath 3ln3-2
    ('integ(ln(x),0,1)', '"' + M + '1"'),                           # OS 1 Dec
    ('integ(xln(x),0,1)', -0.25),                                   # OS 1 Dec: -0.25 (CG100+ shows -1/4)
    ('integ(sqrt(1-x^(2)),0,1)', '"0.7853981634"'),                 # OS 1 Dec
    ('integ(sqrt(1-x^(2)),~1,1)', '"1.570796327"'),                 # mpmath pi/2
    ('integ(1/sqrt(x),0,1)', 2),                                    # OS 1.999999995; mpmath 2
    ('integ(xln(x),1,e)', (1 + math.e ** 2) / 4), ('integ(1/x,1,2)', '"0.6931471806"'), ('integ(e^(x),0,1)', '"1.718281828"'),
    ('integ(tan(x),0,pi/4)', '"0.3465735903"'), ('integ(1/cos(x),0,pi/3)', '"1.316957897"'),
    ('integ(ln(sin(x)),0,pi/2)', '"' + M + '1.088793045"'), ('integ(asin(x),0,1)', '"0.5707963268"'),
    ('integ(1/x,~1,1)', 'ERR2'), ('deriv(ln(x),2)', 0.5), ('deriv(1/x,2)', -0.25), ('sigma(ln(K),K,1,3)', math.log(6)),
    ('sigma(x,x,1,10,2)', 25), ('sigma(x^(2),x,1,10,3)', 166), ('sigma(K,K,2,10,4)', 18),
    ('sigma(x,x,1,10,0)', 'ERR2'), ('sigma(x,x,5,1,1)', 'ERR2'), ('sigma(x,x,1.5,5,1)', 'ERR2'),
    # --- SolveN: the first (smallest) solution until there are lists ---
    ('SolveN(x^(2)-5x-6)', '"' + M + '1"'),                         # OS and manual: {-1,6}
    ('SolveN(x^(2)-2)', '"' + M + '\x86(2)"'),                      # OS: {-√2,√2}
    ('SolveN(x^(2)-x-1)', '"' + M + '0.6180339887"'),               # OS: decimals
    ('SolveN(2x-1)', '"' + OVER(1, 2) + '"'),                       # OS: {1/2}
    ('SolveN(x^(2))-2', '"' + M + '2"'),                            # OS: {-2}
    ('SolveN(x^(2)+1)', '"No Solution"'),                           # OS: shows "No Solution" (LST1: as the answer)
    ('SolveN(x^(2)-2x+1)', 1), ('SolveN(x^(2)-6.2x+9.61)', 3.1), ('SolveN((x-1)(x-1.001))', 1),
    ('SolveN(x^(3)-6x^(2)+11x-6)', 1), ('SolveN(sin(x),x,1,10)', math.pi), ('SolveN(e^(x)=5)', math.log(5)),
    ('SolveN(ln(x)=1)', math.e), ('SolveN(sqrt(x)=3)', 9), ('SolveN((x-1000)(x-2000))', 1000),
    ('SolveN(A^(2)-4,A)', -2), ('SolveN(cos(x)=x)', 0.7390851332151607), ('SolveN(x^(2)-4,0,10)', 2),
    ('SolveN(1/x)', '"No Solution"'), ('SolveN(x,5,1)', 'ERR2'),
    # --- Solve ---
    ('Solve(x^(2)-2,1)', '"1.414213562"'),                          # OS
    ('Solve(x^(2)+1,1)', 'ERR2'),                                   # OS: Can't Solve!
    ('Solve(x^(3)=27,1)', 3), ('Solve(sin(x),3)', math.pi), ('Solve(x^(2)-4,~1,~5,0)', -2),
    ('Solve(ln(x),20)', 1), ('Solve(x,1,5,10)', 'ERR2'),
    # --- FMin, FMax: x, to accuracy + 2 digits ---
    ('FMin(x^(2),~2,1)', '"0"'),                                    # manual: {0,0}
    ('FMin(x^(2)-2x,~3,3)', '"1"'),                                 # OS: {1,-1}
    ('FMax(sin(x),0,3)', '"1.5708"'),                               # OS: {1.5708,1}
    ('FMin((x-1.23456789)^(2),0,3)', '"1.23457"'),                  # OS
    ('FMin((x-123.456789)^(2),0,300)', '"123.457"'),                # OS
    ('FMin((x-0.00123456789)^(2),~1,1)', '"' + OVER(123, 100000) + '"'),   # OS
    ('FMin((x-1.23456789)^(2),0,3,1)', '"' + OVER(123, 100) + '"'), # OS
    ('FMin((x-1.23456789)^(2),0,3,9)', '"1.23456789"'),             # OS
    ('FMin(x^(2),3,1)', 'ERR2'),                                    # OS: Wrong argument size relationship.
    ('FMin(x^(3)-3x,~3,3)', -3), ('FMax(x^(3)-3x,~3,3)', 3), ('FMin(abs(x-1.5),0,3)', 1.5),
    ('FMax(4x-x^(2),0,5)', 2), ('FMin(x,2,5)', 2), ('FMin(x^(2),0,1,0)', 'ERR2'),
]


def run(lines):
    r = subprocess.run(['sim/sim', '--eval'], input='\n'.join(lines) + '\n', capture_output=True, encoding='latin-1', timeout=600)
    return r.stdout.split('\n')[:-1]


def first(got):
    """LST1: SolveN, FMin, FMax and the random functions with a count answer lists now: the text of the first element
    (the smallest solution, the x of the minimum), which is what these cases expect. None: not a list"""
    if not got.startswith('OK {'): return None
    return re.split('[,}]', got[4:])[0]


def value(got):
    f = first(got)
    if f is not None:
        f = f.replace('\x87', '-')
        m = re.fullmatch(r'(-?)\((\d+)\)\xb9\((\d+)\)', f)
        try: return (-1 if m.group(1) else 1) * int(m.group(2)) / int(m.group(3)) if m else float(f)
        except ValueError: return None
    return float(got.split('|')[1]) if got.startswith('OK') else None


def close(a, b, rel=5e-10):
    return a is not None and abs(a - b) <= rel * max(1, abs(b))


def check(want, got):
    if isinstance(want, str) and want.startswith('ERR'):
        return got == 'ERR ' + want[3:]
    if isinstance(want, str):
        return got.startswith('OK ' + want[1:-1] + ' |') or first(got) == want[1:-1]
    return close(value(got), want)


def random_cases(n, r):
    """(line, wanted number or error)"""
    out = []
    for _ in range(n):
        a = r.randint(0, 120); b = r.randint(0, a)
        for name, f in (('nPr', math.perm), ('nCr', math.comb)):
            v = f(a, b)
            out.append(('%d%s%d' % (a, name, b), v if v < 1e100 else 'ERR2'))
    def txt(v):                                    # no "e" form: e is e
        t = '%d' % abs(v) if isinstance(v, int) else ('%.9f' % abs(v)).rstrip('0').rstrip('.')
        return '(~%s)' % t if v < 0 else t
    for _ in range(n):
        a = r.randint(-10**9, 10**9); m = r.choice([-1, 1]) * r.randint(1, 10**r.randint(1, 8))
        out.append(('%sRmdr%s' % (txt(a), txt(m)), a % abs(m)))
        out.append(('%sInt/%s' % (txt(a), txt(m)), int(a / m)))
        p = r.randint(0, 10**9); mm = r.randint(1, 10**10 - 1)
        out.append(('MOD_Exp(%s,%d,%d)' % (txt(a), p, mm), pow(a, p, mm)))
    # second derivatives against the exact ones
    funs = [('sin(x)', lambda x: -math.sin(x), -6, 6), ('cos(2x)', lambda x: -4 * math.cos(2 * x), -4, 4),
            ('e^(x)', math.exp, -4, 6), ('ln(x)', lambda x: -1 / x**2, 0.2, 20),
            ('1/x', lambda x: 2 / x**3, 0.2, 9), ('sqrt(x)', lambda x: -0.25 * x**-1.5, 0.3, 30),
            ('x^(4)-3x^(2)+x', lambda x: 12 * x**2 - 6, -9, 9),
            ('x(e^(x))', lambda x: (x + 2) * math.exp(x), -3, 3)]
    for i in range(n):
        f, d, lo, hi = funs[i % len(funs)]
        x = round(r.uniform(lo, hi), 3)
        out.append(('deriv2(%s,%s)' % (f, txt(x)), d(x)))
    # SolveN: the smallest of known roots; Solve: the root by the start
    for _ in range(n):
        roots = sorted(r.sample(range(-40, 41), r.randint(1, 3)))
        scale = r.choice([1, 2, 5])
        line = ''.join('(%dx-%s)' % (scale, txt(k)) for k in roots)
        out.append(('SolveN(%s)' % line, roots[0] / scale))
    for _ in range(n // 2):
        c = round(r.uniform(-20, 20), 4)
        out.append(('Solve(x^(3)-%s,2)' % txt(round(c**3, 6)), math.copysign(abs(round(c**3, 6)) ** (1 / 3), c)))
    # FMin / FMax: the OS's rounding of a known x
    for _ in range(n // 2):
        c = round(r.uniform(-9, 9) * 10 ** r.randint(-1, 1), 7)
        places = 5 - (int(math.floor(math.log10(abs(c)))) if abs(c) >= 10 else 0)
        if abs(abs(c) * 10**places % 1 - 0.5) < 0.01:      # a tie: either way
            continue
        want = math.floor(abs(c) * 10**places + 0.5) / 10**places * (1 if c >= 0 else -1)
        name, form = r.choice([('FMin', '(x-%s)^(2)+3'), ('FMax', '7-(x-%s)^(2)')])
        out.append(('%s(%s,%s,%s)' % (name, form % txt(c), txt(round(c - 7, 1)), txt(round(c + 9, 1))), want))
    # Σ with a step
    for _ in range(n // 2):
        a = r.randint(-20, 20); b = a + r.randint(0, 200); s = r.randint(1, 9)
        out.append(('sigma(x^(2)+1,x,%s,%s,%d)' % (txt(a), txt(b), s), sum(k * k + 1 for k in range(a, b + 1, s))))
    return out


def random_functions():
    """The random numbers: ranges, spread, and the sequences. (ok, what) list"""
    res = []
    def values(lines):
        return [value(g) for g in run(lines)]
    v = values(['Ran#'] * 2000)
    res.append((all(x is not None and 0 <= x < 1 for x in v) and len(set(v)) > 1990 and 0.47 < sum(v) / len(v) < 0.53, 'Ran#'))
    res.append((all(abs(x * 1e10 - round(x * 1e10)) < 1e-3 for x in v), 'Ran# has 10 places'))
    v = values(['RanInt#(1,6)'] * 1200)
    res.append((set(v) == {1, 2, 3, 4, 5, 6} and all(150 < v.count(k) < 260 for k in range(1, 7)), 'RanInt#(1,6)'))
    v = values(['RanInt#(~5,5,3)'] * 600)
    res.append((set(v) == set(range(-5, 6)), 'RanInt#(~5,5,3)'))
    v = values(['RanNorm#(8,68)'] * 3000)
    mean = sum(v) / len(v); sd = math.sqrt(sum((x - mean)**2 for x in v) / len(v))
    res.append((67.4 < mean < 68.6 and 7.5 < sd < 8.5, 'RanNorm#(8,68) mean %.2f sd %.2f' % (mean, sd)))
    v = values(['RanBin#(20,0.3)'] * 2000)
    res.append((all(x == int(x) and 0 <= x <= 20 for x in v) and 5.7 < sum(v) / len(v) < 6.3, 'RanBin#(20,0.3)'))
    v = values(['Ran#0', 'Ran#1', 'Ran#1', 'Ran#1', 'Ran#0', 'Ran#1', 'Ran#1', 'RanList#(3,1)', 'Ran#', 'Ran#1', 'Ran#0', 'Ran#2'])
    res.append((v[1:4] == [v[5], v[6], v[7]] and v[9] == v[1] and v[11] != v[1] and len(set(v[1:4])) == 3, 'the sequences repeat'))
    res.append((value(run(['2Ran#'])[0]) is not None, '2Ran#'))
    return res


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200
    r = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    cases = FIXED + random_cases(n, r)
    got = run([a for a, _ in cases])
    good = 0
    bad = []
    for i, (a, want) in enumerate(cases):
        g = got[i] if i < len(got) else '(no answer)'
        if check(want, g): good += 1
        else: bad.append('%r   want %r   got %r' % (a, want, g))
    extra = random_functions()
    good += sum(ok for ok, _ in extra)
    bad += ['random: ' + what for ok, what in extra if not ok]
    for b in bad[:60]: print(b)
    print('passed %d of %d' % (good, len(cases) + len(extra)))


main()
