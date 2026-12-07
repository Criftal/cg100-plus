"""NOV1FIX2: no wrong answer read off a result, and the forms take the question's own letters (AQA 7357/1 Jun23,
critique nov1). The novice's keys from HOME (SIM_APP=os, + on, angle Degree), the screens read with SIM_TEXTLOG and
SIM_MATHLOG.
  1. Newton-Raphson (Q13c, x0 = 0, find x3): Start as comes right after f(x) and EXE opens its list, so the start's row
     is named (x0= or x1=) before the value is typed; x3 = 0.7391128909. No keys give a row x3 = 0.75036... unless
     the student picked x1. The same in Fixed-Point.
  2. Calculate, 1/(16-9x^2) = A/(4-3x) + B/(4+3x) (Q16a): A=1/8, B=1/8 and the cover-up lines; + off: Casio's own
     result. Every Math ERROR reason fits its box (measured with sim --width).
  3. Binomial Expansion (Q1): the bracket as printed, (2x-3)^7, and One term: Power of x=7 gives 128x^7, coefficient
     128; never "+-" in an expansion row; binterm() is not in the search.
  4. statpts on x^2+2y^3-4xy=0 (Q15a): the Working also puts x=2y into the curve: y^2(y-2)=0, y=0 or y=2.
    python3 tests/nov1fix2test.py [-v]
Prints 'passed N of M'."""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = '../sim/build/sim'
VERB = '-v' in sys.argv
passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info if not ok else ''))

SUB = [('x\\xe70', 'x0'), ('x\\xe5\\xd1', 'x1'), ('x\\xe72', 'x2'), ('x\\xe73', 'x3'), ('x\\xe74', 'x4'),     # the rows' labels
       ('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\xe5\\xc7', '⁷'), ('\\x87', '-'), ('\\xb9', '/')]
def run(keys, vanilla=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_TEXTW='1', SIM_APP='os')
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return r.stderr.decode('latin-1')

def frags(log):
    """the TEXT/MATH strings drawn after the last key, in order (Casio codes made readable)"""
    out = []
    for l in log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4:
            s = p[3]
            for a, b in SUB: s = s.replace(a, b)
            out.append(s)
    return out
def text(log):
    seen = []
    for s in frags(log):
        if s.strip() and s not in seen: seen.append(s)
    return ' | '.join(seen)
def row_value(log, label):
    """the value drawn after a Result row's label (x3 -> 0.7391128909), or None"""
    f = [s for s in frags(log) if s.strip() and s != '=']
    vals = [f[i + 1] for i in range(len(f) - 1) if f[i] == label]
    return vals[-1] if vals else None
def err_rows(log):
    """the Math ERROR box's rows: (x, right edge, text)"""
    rows, last = [], None
    for l in log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] == 'TEXT' and len(p) == 4: last = p
        elif p[0] == 'TEXTW' and last and len(p) == 4 and int(p[1]) in (46, 72): rows.append((int(p[1]), int(p[3]), last[3]))
    return rows

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper())
W = ' TOOLS EXE'
D = lambda n: ' DOWN' * n

# 1. Newton-Raphson, AQA 7357/1 Jun23 Q13c: f(x) = x - cos x, x0 = 0, find x3
NRF = '1 ' + S('newton') + ' EXE XTT MINUS COS XTT SHIFT LPAR 0 EXE'      # f(x) typed as printed (=0), on Start as
Q13C = NRF + ' EXE EXE 0 EXE EXE EXE'      # the novice: EXE opens Start as, EXE picks the lit x0, 0, Steps, Execute
FPF = '1 ' + S('iterative') + ' EXE COS XTT RPAR EXE'                     # Fixed-Point: g(x) = cos x, on Start as
# 2. AQA 7357/1 Jun23 Q16a, typed as printed in Calculate
Q16 = '1 FRAC 1 DOWN 1 6 MINUS 9 XTT SQUARE RIGHT RIGHT SHIFT LPAR FRAC ALPHA XTT DOWN 4 MINUS 3 XTT RIGHT PLUS FRAC ALPHA FRAC DOWN 4 PLUS 3 XTT RIGHT EXE'
Q16C = ('1 FRAC 3 XTT PLUS 1 DOWN LPAR XTT MINUS 1 RPAR SQUARE LPAR XTT PLUS 2 RPAR RIGHT SHIFT LPAR FRAC ALPHA XTT DOWN XTT MINUS 1 RIGHT '
        'PLUS FRAC ALPHA FRAC DOWN LPAR XTT MINUS 1 RPAR SQUARE RIGHT PLUS FRAC ALPHA SQRT DOWN XTT PLUS 2 RIGHT EXE')
Q16BAD = Q16.replace('FRAC 1 DOWN 1 6', 'FRAC 1 DOWN 1 7')               # 1/(17-9x^2): no such A, B
# 3. AQA 7357/1 Jun23 Q1: the coefficient of x^7 in (2x-3)^7
BIN = '1 ' + S('coefficient') + ' EXE LPAR 2 XTT MINUS 3 RPAR POW 7 RIGHT'
Q1 = BIN + ' EXE EXE 7 EXE EXE'            # Bracket, Terms (4), One term: Power of x=7, Execute
# 4. AQA 7357/1 Jun23 Q15a
Q15 = '1 ' + S('stationary point') + ' EXE XTT SQUARE PLUS 2 ALPHA MINUS POW 3 RIGHT MINUS 4 XTT ALPHA MINUS SHIFT LPAR 0 EXE'

CASES = [
 # (name, keys, vanilla, [must show, in this order], [must not show])
 ('Q13c Newton-Raphson: Start as is the row after f(x)', NRF, False, ['f(x)=', 'Start as:', 'x0', 'Steps='], []),
 ('Q13c Newton-Raphson: x0 picked, the value row is x0=', NRF + ' EXE EXE', False, ['Start as:', 'x0', '=', 'Steps='], ['x1']),
 ('Q13c Newton-Raphson from x0: x3=0.7391128909', Q13C, False, ['x0', '0', 'x1', '1', 'x2', '0.7503638678', 'x3', '0.7391128909'], ['ERROR']),
 ("Q13c Newton-Raphson: f'(x)=sin(x)+1 and the formula", Q13C + D(3), False, ["f'(x)=sin(x)+1", "Each step: new x = x - f(x)/f'(x)"], []),
 ('Q13c Newton-Raphson: the formula with the numbers', Q13C + D(7), False, ['(x\\xe5\\xde-cos(x\\xe5\\xde))/(sin(x\\xe5\\xde)+1)'], []),
 ('Fixed-Point: Start as after g(x), x0 picked with EXE EXE', FPF + ' EXE EXE', False, ['g(x)=', 'Start as:', 'x0'], ['x1']),
 ('Q16a: A=1/8, B=1/8 and the grey row', Q16, False, ['A=(1)/(8), B=(1)/(8)', 'TOOLS: Working'], ['ERROR', '{']),
 ('Q16a [W]: times the bottom', Q16 + W, False, ['Working: solve', 'Times the bottom: 1=A(3x+4)+B(4-3x)'], []),
 ('Q16a [W]: x=4/3: 1=8A, A=1/8; x=-4/3: 1=8B, B=1/8', Q16 + W, False, ['x=', '(4)/(3)', ': 1=8A, A=', '(1)/(8)', 'x=-', ': 1=8B, B='], []),
 ('Q16a + off: Casio\'s own result (= compares: 0), no CG+ answer', Q16, True, ['=(A)/(4-3x)+(B)/(4+3x)', '0'], ['A=', 'Math ERROR', 'TOOLS: Working']),
 ('A, B, C with a repeated factor: 5/9, 4/3, -5/9', Q16C, False, ['A=(5)/(9), B=(4)/(3), C=-(5)/(9)'], ['ERROR']),
 ('No A, B fit: Math ERROR, no Solver advice', Q16BAD, False, ['Math ERROR', "Can't solve this exactly:", 'more than one unknown'], ['Solver']),
 ('Q1 Binomial setup: Bracket, Terms, One term: Power of x', '1 ' + S('coefficient') + ' EXE', False,
  ['Binomial Expansion', 'Bracket=', 'Terms=', 'One term (empty: none)', 'Power of x='], ['a=', 'b=', 'n=']),
 ('Q1 (2x-3)^7, Power of x=7: 128x^7, coefficient 128', Q1, False, ['Term=', '128x⁷', 'Coefficient=', '128'], ['ERROR']),
 ('Q1 (2x-3)^7 expanded: as printed, no "+-"', BIN + ' EXE EXE EXE EXE', False, ['(2x-3)⁷=', '-2187+10206x', '-20412x²'], ['+-', 'ERROR']),
 ('(2-3x)^7 expanded: the third row starts "-15120x³", no "+-"', '1 ' + S('coefficient') + ' EXE LPAR 2 MINUS 3 XTT RPAR POW 7 RIGHT EXE EXE EXE EXE',
  False, ['(2-3x)⁷=', '128-1344x+6048x²', '-15120x³'], ['+-']),
 ('(2x+3/x)^6, Power of x=0: 4320 (binterm\'s job)', '1 ' + S('coefficient') + ' EXE LPAR 2 XTT PLUS FRAC 3 DOWN XTT RIGHT RPAR POW 6 RIGHT EXE EXE 0 EXE EXE',
  False, ['Term=', '4320', 'Power of x: 6-2r=0', 'So r=3'], ['ERROR']),
 ('search "coefficient": Binomial Expansions, no binterm()', '1 ' + S('coefficient'), False, ['Binomial  Expansions'], ['binterm()']),
 ('search "binterm": Binomial Expansions', '1 ' + S('binterm'), False, ['Binomial  Expansions'], ['binterm()', 'No Match']),
 ('Q15a statpts: max (4, 2)', Q15, False, ['max (4, 2)', 'TOOLS: Working'], []),
 ('Q15a [W]: x eliminated too: Or put x = 2Y, Y²(Y-2)=0, y=0 or y=2', Q15 + W + D(11), False,
  ['x = 0 or x = 4', 'Or put x = 2Y:', '(Y-2)=0', 'so y = 0 or y = 2'], []),
]

with ThreadPoolExecutor(16) as ex:
    logs = list(ex.map(lambda c: run(c[1], c[2]), CASES))
for (name, keys, van, must, mustnot), log in zip(CASES, logs):
    t = text(log)
    pos, ok = 0, True
    for m in must:
        i = t.find(m, pos)
        if i < 0: ok = False; break
        pos = i + len(m)
    bad = [m for m in mustnot if m in t]
    check(name, ok and not bad, 'missing %r, shows %r: %s' % (m if not ok else None, bad, t[:400]))

# 1. no keys give a row x3 = 0.75036... unless x1 was picked
WRONG = '0.7503638678'
NOT_X1 = [
    ('the novice (x0 picked)', Q13C),
    ("the critique's old keys (EXE 0 EXE EXE EXE EXE)", NRF + ' 0 EXE EXE EXE EXE'),
    ('Start as passed with DOWN, 0, EXE to Execute', NRF + ' DOWN 0 EXE EXE EXE'),
    ('Start as passed with DOWN, 0, EXE then EXE x4', NRF + ' DOWN 0 EXE EXE EXE EXE'),
    ('0 typed on Start as, then the novice keys', NRF + ' 0 EXE EXE 0 EXE EXE EXE'),
    ('Start as passed with DOWN, NEXTTAB', NRF + ' DOWN 0 NEXTTAB'),
    ('the list opened with OK, x0 left lit', NRF + ' OK EXE 0 EXE EXE EXE'),
    ('the list opened, BACK, then DOWN', NRF + ' EXE BACK DOWN 0 EXE EXE EXE'),
]
with ThreadPoolExecutor(16) as ex:
    nl = list(ex.map(lambda c: run(c[1]), NOT_X1))
for (name, keys), log in zip(NOT_X1, nl):
    x3 = row_value(log, 'x3')
    check('Newton-Raphson, x1 not picked (%s): no x3=%s' % (name, WRONG), x3 != WRONG and row_value(log, 'x1') != '0'
          and (x3 is None or row_value(log, 'x0') == '0'), 'x3=%s: %s' % (x3, text(log)[:300]))
log = run(Q13C)
check('Q13c the novice: the row x3 reads 0.7391128909, x0 reads 0', row_value(log, 'x3') == '0.7391128909' and row_value(log, 'x0') == '0', text(log)[:300])
log = run(NRF + ' EXE DOWN EXE 0 EXE EXE EXE')
check('Newton-Raphson, x1 picked: x1=0 and x3=%s (right for a start called x1)' % WRONG, row_value(log, 'x1') == '0' and row_value(log, 'x3') == WRONG,
      text(log)[:300])
log = run(FPF + ' EXE EXE 0 EXE EXE EXE')
check('Fixed-Point x=cos x from x0=0: x0=0, x1=1, x3=0.8575532158', row_value(log, 'x0') == '0' and row_value(log, 'x1') == '1'
      and row_value(log, 'x3') == '0.8575532158', text(log)[:300])
log = run(FPF + ' DOWN 0 EXE EXE EXE')
check('Fixed-Point, Start as passed with DOWN: the rows still start at x0', row_value(log, 'x0') == '0', text(log)[:300])

# 2. every Math ERROR reason in Calculate fits its box: rows at x=72 end by 352 (the box ends at 358); a one-row
#    reason is drawn at x=46 when it is at most 296 wide, else it wraps as calc.c's error_popup does
log = run(Q16BAD)
rows = err_rows(log)
check('Q16 variant on screen: every Math ERROR row ends inside the box', rows and all(r <= 352 for x, r, s in rows), rows)
lits = []
for fn in sorted(os.listdir('../src')):
    if not fn.endswith('.c'): continue
    src = open('../src/' + fn, encoding='latin-1').read()
    for m in re.finditer(r'ev_reason\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+)', src):
        lits.append((fn, m.group(1)))
    c = re.search(r'static char const \*cant_do\(.*?\n}\n', src, re.S)
    if c:
        for m in re.finditer(r'return\s+((?:"(?:[^"\\]|\\.)*"\s*)+);', c.group(0)): lits.append((fn, m.group(1)))
def cstr(lit):
    out = b''
    for part in re.findall(r'"((?:[^"\\]|\\.)*)"', lit):
        i = 0
        while i < len(part):
            if part[i] == '\\':
                n = part[i + 1]
                if n == 'n': out += b'\n'; i += 2
                elif n == 'x':
                    h = re.match(r'[0-9a-fA-F]+', part[i + 2:]).group(0)
                    out += bytes([int(h, 16) & 255]); i += 2 + len(h)
                else: out += n.encode('latin-1'); i += 2
            else: out += part[i].encode('latin-1'); i += 1
    return out
texts = sorted({cstr(l) for f, l in lits})
need = set()
for t in texts:
    for row in t.split(b'\n'): need.add(row)
    if b'\n' not in t:
        for i in range(len(t)):
            if t[i:i + 1] == b' ': need.add(t[:i]); need.add(t[i + 1:])
need = sorted(need)
r = subprocess.run([SIM, '--width'], input=b'\n'.join(need) + b'\n', capture_output=True, timeout=60)
width = dict(zip(need, map(int, r.stdout.split())))
def fits(t):
    if b'\n' in t: return all(width[row] <= 280 for row in t.split(b'\n')[:2]) and t.count(b'\n') == 1
    if width[t] <= 296: return True
    for i in range(len(t) - 1, 0, -1):       # error_popup: the last space with the first row at most 274 wide
        if t[i:i + 1] == b' ' and width[t[:i]] <= 274: return width[t[i + 1:]] <= 280
    return False
bad = [t for t in texts if not fits(t)]
check('every Math ERROR reason in src/*.c fits the box (%d texts)' % len(texts), len(texts) > 50 and not bad, bad)
check('the old "Equation > Solver gives a decimal" advice is gone', not any(b'gives a decimal' in t for t in texts))
print('passed %d of %d' % (passed, total))
