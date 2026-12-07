"""NOV2FIX2: given terms in a sequence question, and the method lines "show"/"prove" questions need (AQA 7357/1
June 2022 Q9a, Q9c, Q14b, Q11a, Q6b, Q15a(ii); critique nov2). The novice's paths from HOME (SIM_APP=os, + on, angle
Degree: the sim's default), answers and method lines read with SIM_TEXTLOG/SIM_MATHLOG. [W] is the Working route:
the grey row "TOOLS: Working", TOOLS, EXE. Search words are typed as letter keys (A=XTT ... Z=0, space=DOT).
    python3 tests/nov2fix2test.py [-v]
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

SUB = [('\\x90', 'x'), ('\\xe5\\xc2', '²'), ('\\xe5\\xc3', '³'), ('\\x87', '-'), ('\\xb9', '/'), ('\\x86', '√'),
       ('\\xa9', '×'), ('\\x9c', '°'), ('\\xe6O', 'π'), ('\\xe6\\xbb', '∫'), ('\\xe6@', 'α'), ('\\xe5\\xca', '⁻¹'),
       ('\\xe6\\xb1', '≈'), ('\\xe6G', 'θ'), ('\\xe5\\xd1', '₁')] + [('\\xe7%d' % d, '₀₁₂₃₄₅₆₇₈₉'[d]) for d in range(10)]
def run(keys, vanilla=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_APP='os')
    if vanilla: e['SIM_VANILLA'] = '1'
    r = subprocess.run([SIM] + keys.split(), env=e, capture_output=True, timeout=120)
    return r.stderr.decode('latin-1')

def text(log):
    """the TEXT/MATH strings drawn after the last key, each once, in order"""
    seen = []
    for l in log[log.find('\n', log.rfind('KEY ')) + 1:].splitlines():
        p = l.split(' ', 3)
        if p[0] in ('TEXT', 'MATH') and len(p) == 4 and p[3].strip() and p[3] not in seen: seen.append(p[3])
    t = ' | '.join(seen)
    for a, b in SUB: t = t.replace(a, b)
    return t

L = dict(A='XTT', B='FRAC', C='SQRT', D='POW', E='SQUARE', F='EXP', G='COMMA', H='SIN', I='COS', J='TAN', K='LPAR', L='RPAR',
         M='7', N='8', O='9', P='4', Q='5', R='6', S='MUL', T='DIV', U='1', V='2', W='3', X='PLUS', Y='MINUS', Z='0')
L[' '] = 'DOT'
def S(word): return 'SHIFT CATALOG ' + ' '.join(L[c] for c in word.upper())
W = ' TOOLS EXE'
D = lambda n: ' DOWN' * n
E = lambda n: ' EXE' * n

# item 1: Arithmetic Series takes the terms the question prints (Q9a, Q9c)
AP = '1 ' + S('arithmetic sequence') + ' EXE'
Q9A = AP + ' 2 XTT PLUS 5 COMMA 5 XTT PLUS 1 COMMA 6 XTT PLUS 7 EXE'
Q9C = Q9A + D(4) + ' 1 0 0 0 0 0 EXE' + ' EXE' * 4      # NOV3FIX1: past Sum Sₙ: n and the 2nd series rows
# item 2: integrate((2x-8)ln x, x, 1, 4) from the "area" search (Q14b)
# NOV3FIX3: "area" opens Equation > Area: Curve (2x-8)ln x, From 1, To 4, Line: x-axis (EXE opens it, EXE picks), Execute
Q14 = '1 ' + S('area') + ' EXE LPAR 2 XTT MINUS 8 RPAR SHIFT EXP XTT EXE 1 EXE 4 EXE EXE EXE EXE'
# item 3: factorthm with a letter (Q11a)
Q11 = ('1 ' + S('factor theorem') + ' EXE XTT POW 3 RIGHT PLUS LPAR ALPHA FRAC PLUS 2 RPAR XTT SQUARE PLUS 2 LPAR ALPHA FRAC '
       'PLUS 2 RPAR XTT PLUS 8 COMMA XTT PLUS 2 EXE')
# item 4: Small Angles, sin 4x + sqrt(cos x) (Q6b)
Q6 = '1 ' + S('small') + ' EXE SIN 4 XTT PLUS SQRT COS XTT EXE EXE'
# item 5: diff(cosec theta, theta), and Show That with it (Q15a(ii))
Q15 = '1 ' + S('dy') + ' EXE ' + S('cosec') + ' EXE SHIFT 2 COMMA SHIFT 2 EXE'
Q15ST = ('1 ' + S('prove') + ' EXE ' + S('dy') + ' EXE ' + S('cosec') + ' EXE SHIFT 2 COMMA SHIFT 2 EXE MINUS ' + S('cosec') +
         ' EXE SHIFT 2 ' + S('cot') + ' EXE SHIFT 2 EXE EXE')
APW = ['5x+1-(2x+5)=6x+7-(5x+1)', '3x-4=x+6', 'x=5 (the only solution)', 'Terms: 15, 26, 37', 'a=15, d=11']
NLINE = 'S₁₃₃=98553<100000<S₁₃₄=100031,'

CASES = [
 # (name, keys, vanilla, [must show, in this order], [must not show])
 ('Arithmetic opens on First terms= (the top row)', AP, False, ['First terms=', 'First term a', 'Difference d'], ['ERROR']),
 ('Q9a terms typed, EXE: a=15, d=11 filled', Q9A, False, ['First terms=', '15', 'Difference d', '11'], ['ERROR']),     # NOV4FIX3: the Sigma rows push nth term down
 ('Q9a Execute: equal differences, x=5 only, the terms, a and d', Q9A + E(9), False, APW + ['TOOLS: Working'], ['ERROR', 'Not enough']),
 ('Q9a [W]: the same lines in the Working, under the terms given', Q9A + E(9) + W, False,
  ['Working: Arithmetic Series', 'First terms: 2x+5,5x+1,6x+7'] + APW, ['ERROR']),
 ('Q9c Execute: n, last term, the whole-N line, TOOLS row', Q9C, False, ['nth term: n', '133.9791019', NLINE, 'so N=133', 'TOOLS: Working'], ['ERROR']),
 ('Q9c [W]: the terms first, then S=n/2(2a+(n-1)d)', Q9C + W, False,
  ['First terms: 2x+5,5x+1,6x+7, S=100000', 'x=5 (the only solution)', 'Terms: 15, 26, 37', 'Sum of n terms: S ='], []),
 ('Q9c [W] scrolled: n<0 rejected, so N=133', Q9C + W + D(10), False, ['Rejected: n < 0', 'n = 133', 'so N=133'], []),
 ('Numbers only: a and d straight from them', AP + ' 3 COMMA 7 COMMA 1 1 EXE' + E(9), False, ['d=7-3=4', 'a=3, d=4'], ['ERROR']),
 ('Numbers only: a, d fill the form', AP + ' 3 COMMA 7 COMMA 1 1 EXE', False, ['First terms=', 'First term a', '3', 'Difference d', '4'], []),
 ('Not arithmetic: says so', AP + ' 3 COMMA 7 COMMA 1 2 EXE', False, ['Not arithmetic: the', 'differences are not equal'], []),
 ('One number typed: it is a, the cursor on d (nov0 Q10a keys)', AP + ' MINUS 7 EXE 4 EXE', False, ['First term a', '-7', 'Difference d', '4'], ['ERROR']),
 ('One letter term: asks for three', AP + ' 2 XTT EXE', False, ['With a letter, type'], []),
 ('Old route: a, d typed (DOWN past the terms row), Sum: n and the N line', AP + ' DOWN DOWN DOWN DOWN 1 5 EXE 1 1 EXE EXE EXE 1 0 0 0 0 0 EXE' + E(4), False,
  ['133.9791019', NLINE, 'so N=133', 'TOOLS: Working'], ['First terms']),
 ('Old route: a whole n has no N line', AP + ' DOWN DOWN DOWN DOWN 2 EXE 3 EXE 1 0 EXE' + E(6), False, ['nth term', '29', 'Sum S', '155'], ['so N=']),
 ('UP from the top row wraps to Execute', AP + ' UP EXE', False, ['Arithmetic Series'], []),
 ('Geometric Series result: TOOLS EXE opens Show Working too', '1 ' + S('geometric') + ' EXE DOWN DOWN 2 EXE 3 EXE 5 EXE' + E(4) + W, False,
  ['Working: Geometric Series'], ['Assumptions']),
 ('Geometric Series result: the grey TOOLS: Working row', '1 ' + S('geometric') + ' EXE DOWN DOWN 2 EXE 3 EXE 5 EXE' + E(4), False,
  ['242', 'TOOLS: Working'], []),
 ('Q14b answer: Area, 32 ln 2 - 33/2 exact, the method under it', Q14, False, ['Area=', '32ln(2)-', 'By parts: u=ln(x)', 'dv/dx=2x-8'],
  ['Calculus: x in radians', '(33-64ln(2))/(2)']),
 ('Q14b [W]: by parts u, dv/dx, du/dx, v, uv - the integral left', Q14 + W + D(2), False,     # NOV3FIX3: Area's inputs head its Working
  ['By parts: u=ln(x)', 'dv/dx=2x-8', 'du/dx=', 'v=x', 'uv - ∫v(du/dx)dx=(x', '-8x)ln(x)-∫(x-8)dx'], ['Integrate term by term']),
 ('Q14b [W] scrolled: F(x), F(4)-F(1), below the x-axis', Q14 + W + D(7), False,
  ['F(x)=(x', '-8x)ln(x)+8x-', 'F(4)-F(1)=(24-16ln(4))-', '-32ln(2)', 'Negative: the region is below the x-axis,'],
  ['Integrate term by term']),
 ('Q14b [W] end: so Area = 32 ln 2 - 33/2', Q14 + W + D(10), False, ['so Area=32ln(2)-'], []),
 ('integrate((x+1)ln x, x, 1, 2): by parts, positive: no below line', Q14.replace('2 XTT MINUS 8', 'XTT PLUS 1').replace('EXE 1 EXE 4 EXE', 'EXE 1 EXE 2 EXE') + W + D(10),
  False, ['F(b)-F(a)='], ['below', 'term by term']),
 ('Q11a [W]: the powers worked out, letters kept as typed', Q11 + W, False,
  ['Factor: x+2', 'Put x=-2', '+2(B+2)(-2)+8', '=-8+4(B+2)-4(B+2)+8=0'], ['2B+4']),
 ('Q11a [W] end: for every B, a factor for all values of B', Q11 + W + D(4), False,
  ['f(-2)=0 for every B,', 'so (x+2) is a factor for all values of B'], []),
 ('factorthm with numbers: the factor theorem line stays', '1 ' + S('factor theorem') + ' EXE XTT POW 3 RIGHT MINUS 1 COMMA XTT MINUS 1 EXE' + W,
  False, ['f(1)=', '=1-1=0', 'f=0, so by the factor theorem this is a'], ['for every']),
 ('Q6b headline: y ~ 1 + 4x - x^2/4 (the x^2 term, rising powers)', Q6, False, ['y≈', '1+4x-(x²)/(4)'], ['Expand: 4x+']),
 ('Q6b lines: the binomial step for the root', Q6 + D(3), False, ['Substitute:', 'Expand:', '=(1+u)'], ['Expand: 4x+']),
 ('Q6b lines: u, then 1 + u/2 = 1 - x^2/4', Q6 + D(6), False, ['u=-', '(u)/(2)', '=1-', '(x²)/(4)', 'To first order'], []),
 ('Q6b lines: first and second order kept', Q6 + D(6), False, ['To first order: y ≈ 1+4x', 'To second order: y ≈ 1+4x-'], []),
 ('Q15 diff(cosec theta): answer, no radians line under it', Q15, False, ['diff(cosec(θ),θ)', '-(cos(θ))/(sin(θ)²)', 'TOOLS: Working'],
  ['Calculus: x in radians', 'Calculus: θ']),
 # NOV3FIX2: cosec as 1/sin by the quotient rule (the brief: tan, sec, cosec, cot alike); the same last line; no radians line (nov3)
 ('Q15 [W]: the quotient rule to -cosec theta cot theta, no radians line', Q15 + W + D(6), False,
  ['Quotient rule: u=1, v=sin(θ)', 'du/dθ=0, dv/dθ=cos(θ)', '(1)/(sin(θ))', '(cos(θ))/(sin(θ))', '=-cosec(θ)cot(θ)'],
  ['Calculus: θ in radians', 'Chain rule']),
 ('diff(sin theta squared, theta) typed: power line, no cosec', '1 ' + S('dy') + ' EXE SIN SHIFT 2 RIGHT SQUARE COMMA SHIFT 2 EXE' + W + D(6), False,
  ['dy/dθ=2(sin(θ))'], ['cosec']),
 ('Q15 Show That with diff(...) as Start: Shown', Q15ST, False, ['Show That', 'Shown', 'cosec(θ)='], ['ERROR', 'Check each field']),     # NOV3FIX2: the quotient rule's first line
 ('Q15 Show That end: -cosec cot, As required', Q15ST + D(7), False, ['=-cosec(θ)cot(θ)', 'As required'], []),
 ('Show That diff, a wrong Target: Not Equal, the derivative it is', Q15ST.replace(' MINUS ' + S('cosec'), ' ' + S('cosec')) + D(9), False,
  ['The derivative is'], ['As required']),
]

def ordered(t, want):
    at, miss = 0, []
    for w in want:
        i = t.find(w, at)
        if i < 0: miss.append(w)
        else: at = i + len(w)
    return miss

with ThreadPoolExecutor(16) as ex:
    for (name, keys, van, want, lack), t in zip(CASES, ex.map(lambda c: text(run(c[1], c[2])), CASES)):
        miss = ordered(t, want) + ['NOT ' + w for w in lack if w in t]
        check(name, not miss, '%s\n     drawn: %s' % (miss, t[:900]))
print('passed %d of %d' % (passed, total))
