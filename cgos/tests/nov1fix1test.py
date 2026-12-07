"""NOV1FIX1: the merged fixes reach the student. The novice's paths from HOME (SIM_APP=os, + on, Degree) on the
merged build (inp1 bat1 rig1 inp2 ex1 nov0fix1 nov0fix2 nov0fix3), answer and method lines read with
SIM_TEXTLOG/SIM_MATHLOG. [W] is the Working route: the grey row "TOOLS: Working" under the answer, TOOLS (the list
opens on Show Working) then EXE. EXE on an empty Calculate line stays Casio's: it runs the last calculation again.
    python3 tests/nov1fix1test.py [-v]
Prints 'passed N of M'."""
import os, subprocess, sys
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

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\xe5\\xc6', '⁶'), ('\\xe5\\xc7', '⁷'), ('\\x87', '-'),
       ('\\xb9', '/'), ('\\x86', '√'), ('\\xa9', '×'), ('\\x9c', '°')]
def run(keys, vanilla=False, app='os'):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_TEXTLOG='1', SIM_MATHLOG='1')
    if app: e['SIM_APP'] = app
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return r.stderr.decode('latin-1')

def last(log):
    """the TEXT/MATH strings drawn after the last key, in order"""
    out = []
    for l in log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4: out.append(p[3])
    return out

def text(log):
    seen = []
    for s in last(log):
        if s.strip() and s not in seen: seen.append(s)
    t = ' | '.join(seen)
    for a, b in SUB: t = t.replace(a, b)
    return t

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper())
W = ' TOOLS EXE'      # [W]: the route the grey row names

J24Q5 = '2 DOWN DOWN DOWN EXE SIN SQUARE XTT SHIFT LPAR 1 EXE EXE EXE EXE'
J24Q6 = '1 ' + S('chain') + ' EXE LPAR XTT POW 3 RIGHT PLUS 5 XTT RPAR POW 7 RIGHT EXE'
J24Q13A = '1 SHIFT CATALOG EXP XTT SQRT DIV 9 6 DOWN EXE 4 XTT POW 3 RIGHT PLUS 8 XTT SQUARE PLUS 1 1 XTT PLUS 4 COMMA 2 XTT PLUS 1 EXE'
J24Q14A = '2 DOWN DOWN DOWN DOWN DOWN DOWN EXE 1 XTT POW 3 RIGHT SHIFT LPAR EXP 6 MINUS 2 XTT RIGHT EXE 0 EXE 4 EXE EXE'
J24Q16 = ('1 ' + S('trapezium') + ' EXE DOWN MINUS 3 COMMA MINUS 2 DOT 9 4 3 COMMA MINUS 2 DOT 7 5 2 COMMA MINUS 2 DOT 3 5 3 COMMA '
          'MINUS 1 DOT 5 7 2 COMMA 0 EXE 0 EXE 2 EXE EXE EXE')
J24SOLV = '2 DOWN DOWN EXE 8 0 ALPHA LPAR SHIFT LPAR 4 MUL 8 0 ALPHA LPAR SQUARE EXE NEXTTAB'
J23Q5A = ('1 ' + S('trapezium') + ' EXE DOWN 2 DOT 9 0 9 8 8 COMMA 1 DOT 2 6 4 8 5 COMMA 0 DOT 6 2 3 0 5 COMMA 0 DOT 3 2 3 7 4 COMMA '
          '0 DOT 1 7 2 6 3 COMMA 0 DOT 0 9 3 2 9 EXE 1 EXE 4 EXE EXE EXE')
J23Q15A = '1 ' + S('stationary point') + ' EXE XTT SQUARE PLUS 2 ALPHA MINUS POW 3 RIGHT MINUS 4 XTT ALPHA MINUS SHIFT LPAR 0 EXE'

CASES = [
 # (name, keys, [must show, in this order on the last screen], [must not show])
 ('Jun24 Q5 Trig Solve: x=90, 270', J24Q5, ['x=', '90', '270', 'In one function: sin(x)'], []),
 ('Jun24 Q6 chain: the answer and the grey row', J24Q6, ['7(3x²+5)(x³+5x)⁶', 'TOOLS: Working'], ['EXE: Working']),
 ('Jun24 Q6 chain [W]: Chain rule', J24Q6 + W, ['Working: diff', 'Chain rule: u=x', 'dy/dx = dy/du × du/dx'], []),
 ('Jun24 Q13a factorthm: the answer and the grey row', J24Q13A, ['Factor', 'TOOLS: Working'], []),
 ('Jun24 Q13a [W]: f(-1/2) substituted, =0', J24Q13A + W + ' DOWN', ['Working: factorthm', 'f(-1/2)= 4(-', '=0', '+2-', '+4=0', 'f(-1/2)=0'], []),
 ('Jun24 Q14a Sign Change: f(x), f(0), the root', J24Q14A, ['f(x)=', 'x³-e^(-2x+6)', 'f(0)=-403.4287935', 'f(4)=63.86466472',
   'a root lies in 0<x<4'], []),
 ('Jun24 Q16 Trapezium: h, Estimate, Area', J24Q16, ['Estimate=', '-4.448', 'Area=', '4.448', 'h=', '0.4'], []),      # NOV2FIX1: the answer first
 ('Jun24 Solver: K=0, Other roots: K=1/4, the grey row', J24SOLV, ['Lft=', 'Rgt=', 'Other roots: K=', '(1)/(4)', 'TOOLS: Working'],
   ['EXE: Working']),
 ('Jun24 Solver [W]: the Working', J24SOLV + W, ['Working: Solver', 'Root found: K=0', 'Other roots: K=', '(1)/(4)'], []),
 ('Jun24 Solver EXE on the result: nothing (Casio)', J24SOLV + ' EXE', ['Lft=', 'TOOLS: Working'], ['Working: Solver']),
 ('Jun23 Q5a Trapezium: h=0.6, Estimate=2.331513', J23Q5A, ['Estimate=', '2.331513', 'h=', '0.6'], []),
 ('Jun23 Q15a statpts: max (4, 2), the grey row', J23Q15A, ['max (4, 2)', 'TOOLS: Working'], []),
 ('Jun23 Q15a [W] scrolled: 4Y-2x = 0', J23Q15A + W + ' DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN',
   ['Working: statpts', 'dy/dx = 0: 4Y-2x = 0', 'x = 0 or x = 4'], []),
 ('Jun24 Q6 EXE on the empty line: Casio runs it again, no Working', J24Q6 + ' EXE', ['7(3x²+5)(x³+5x)⁶'], ['Working: diff']),
 ('TOOLS 5 (the digit) still picks Show Working', J24Q13A + ' TOOLS 5', ['Working: factorthm'], []),
]

def ordered(t, want):
    at, miss = 0, []
    for w in want:
        i = t.find(w, at)
        if i < 0: miss.append(w)
        else: at = i + len(w)
    return miss

with ThreadPoolExecutor(16) as ex:
    for (name, keys, want, lack), t in zip(CASES, ex.map(lambda c: text(run(c[1])), CASES)):
        miss = ordered(t, want) + ['NOT ' + w for w in lack if w in t]
        check(name, not miss, '%s\n     drawn: %s' % (miss, t[:600]))
    # Casio's EXE (INP2, measured): in Calculate (SIM_APP unset), EXE on the empty line is a second history entry 5
    for van in (False, True):
        log = run('2 PLUS 3 EXE EXE', van, None)
        fives = [s for s in last(log) if s.strip() == '5']
        sums = [s for s in last(log) if s.strip() == '2+3']
        check("Casio's EXE, + %s: 2+3 EXE EXE gives two entries of 5" % ('off' if van else 'on'), len(fives) == 2 and len(sums) == 2,
              '%d fives, %d sums: %s' % (len(fives), len(sums), last(log)))
print('passed %d of %d' % (passed, total))
