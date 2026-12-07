"""NOV1FIX3: "Show that" with an integral and with an equation, printed notation inside CG+ commands, rform with a
constant (AQA 7357/1 June 2023 Q8, Q6, Q12b; critique nov1). The novice's paths from HOME (SIM_APP=os, + on, angle
Degree: the sim's default), answers and method lines read with SIM_TEXTLOG/SIM_MATHLOG. [W] is the Working route: the
grey row "TOOLS: Working", TOOLS, EXE. Search words are typed as letter keys (A=XTT ... Z=0, space=DOT).
    python3 tests/nov1fix3test.py [-v]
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
       ('\\xa9', '×'), ('\\x9c', '°'), ('\\xe6O', 'π'), ('\\xe6\\xbb', '∫'), ('\\xe6@', 'α'), ('\\xe5\\xca', '⁻¹')]
def run(keys, vanilla=False, rad=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_RAD', 'SIM_DEG', 'SIM_APP'): e.pop(k, None)
    e.update(SIM_TEXTLOG='1', SIM_MATHLOG='1', SIM_APP='os')
    if vanilla: e['SIM_VANILLA'] = '1'
    if rad: e['SIM_RAD'] = '1'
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

# item 1: integrate(x sin 4x, x, 0, pi/2) typed as printed (SIN's bracket never closed)
Q8 = '1 ' + S('integral') + ' EXE XTT SIN 4 XTT COMMA XTT COMMA 0 COMMA FRAC SHIFT 7 DOWN 2 RIGHT EXE'
# NOV3FIX3: the "area" search opens Equation > Area (Curve, From, To, Line: x-axis), with the area lines under the answer
Q8AREA = '1 ' + S('area') + ' EXE XTT SIN 4 XTT EXE 0 EXE FRAC SHIFT 7 DOWN 2 RIGHT EXE EXE EXE EXE'
# item 2: Show That, Start = that integral (from the field's search), Target = -pi/8
Q8ST = ('1 ' + S('show that') + ' EXE ' + S('integral') + ' EXE XTT SIN 4 XTT COMMA XTT COMMA 0 COMMA FRAC SHIFT 7 DOWN 2 RIGHT EXE '
        'MINUS FRAC SHIFT 7 DOWN 8 RIGHT EXE EXE')
Q8TPL = ('1 ' + S('show that') + ' EXE ' + S('integral') + ' DOWN EXE XTT SIN 4 XTT RIGHT 0 RIGHT FRAC SHIFT 7 DOWN 2 RIGHT EXE '
         'MINUS FRAC SHIFT 7 DOWN 8 RIGHT EXE EXE')
# item 3: Show That, Start 2 log x, Target log 4 + log(x+8), log typed from the field's search
Q6ST = ('1 ' + S('show that') + ' EXE 2 ' + S('log') + ' DOWN EXE XTT EXE ' + S('log') + ' DOWN EXE 4 PLUS ' + S('log') +
        ' DOWN EXE LPAR XTT PLUS 8 RPAR EXE EXE')
Q6CALC = ('1 2 ' + S('log') + ' DOWN EXE XTT RIGHT SHIFT LPAR ' + S('log') + ' DOWN EXE 4 RIGHT PLUS ' + S('log') +
          ' DOWN EXE XTT PLUS 8 RIGHT EXE')
# item 4: rform(8 - 4 sin t - (1 - cos t)), t typed as ALPHA T
Q12 = '1 ' + S('harmonic') + ' EXE 8 MINUS 4 SIN ALPHA DIV RPAR MINUS LPAR 1 MINUS COS ALPHA DIV RPAR RPAR EXE'
SHOW = '1 ' + S('show that') + ' EXE '
LOGW = ['-4x-32=0', '(x+4)(x-8)=0', 'x=-4 or x=8', 'log(-4) has no real value', 'so x=-4 is', 'not a solution', 'Exactly one solution: x=8']

CASES = [
 # (name, keys, vanilla, rad, [must show, in this order], [must not show])
 ('Q8 integrate as printed: -pi/8, the line drawn as read', Q8, False, False,
  ['integrate(xsin(4x),x,0,', '-(π)/(8)', 'TOOLS: Working'], ['ERROR', 'Area (crosses', 'Calculus: x in radians']),
 ('Q8 [W]: by parts u, dv/dx, v, uv - integral', Q8 + W, False, False,
  ['Working: integrate', 'By parts: u=x', 'dv/dx=sin(4x)', 'v=-', '(cos(4x))/(4)', 'uv - ∫v(du/dx)dx'], ['Crosses']),
 ('Q8 [W] scrolled: F(x), the limits put in, F(b)-F(a)', Q8 + W + D(6), False, False,
  ['F(x)=-', '(xcos(4x))/(4)', '(sin(4x))/(16)', '(sin(2π))/(16)', '(πcos(2π))/(8)', 'F(0)=0+', '(sin(0))/(16)', 'F(b)-F(a)=-'],
  ['Crosses', 'So the area']),
 ('Q8 + off: Casio has no integrate (a plain Syntax ERROR)', Q8.replace(S('integral') + ' EXE ', 'CATALOG '), True, False, [], ['-(π)/(8)']),
 ('Q8 from the "area" search: Area, the area, by parts under it', Q8AREA, False, False, ['Area=', '(π)/(4)', 'By parts: u=x'], ['-(π)/(8)']),
 ('Q8 Show That: Shown, by parts', Q8ST, False, False, ['Show That', 'Shown', 'By parts: u=x', 'dv/dx=sin(4x)'], ['ERROR', 'Check each field']),
 ('Q8 Show That scrolled: the limits put in', Q8ST + D(7), False, False, ['(sin(2π))/(16)', '(πcos(2π))/(8)', 'F(0)=0+'], []),
 ('Q8 Show That end: = -pi/8, As required', Q8ST + D(10), False, False, ['F(b)-F(a)=-', '=-', 'As required'], []),
 ('Q8 Show That, Start typed with the integral template: Shown', Q8TPL, False, False, ['Shown', 'By parts: u=x'], ['ERROR']),
 ('Q8 Show That, template, end: As required', Q8TPL + D(10), False, False, ['As required'], []),
 ('Q8 Show That, a wrong Target: Not Equal', Q8ST.replace('DOWN 8', 'DOWN 4'), False, False, ['Not Equal'], ['Shown']),
 ('Q8 Show That, a wrong Target, end: the value it is', Q8ST.replace('DOWN 8', 'DOWN 4') + D(10), False, False,
  ['The integral is', 'not'], ['As required']),
 ('Q6 Show That: not an identity, the log laws', Q6ST, False, False,
  ['Not an Identity', 'True only for some x: solve Start =', 'Power and add laws:', 'log(x', ')=log(4(x+8))'], ['Not Equal', 'differ at']),
 ('Q6 Show That scrolled: quadratic, roots, -4 rejected, exactly one', Q6ST + D(9), False, False, LOGW, ['sign change']),
 ('Q6 Calculate solve: {8}', Q6CALC, False, False, ['2log(x)=log(4)+log(x+8)', '{8}', 'TOOLS: Working'], []),
 ('Q6 Calculate [W]: the log laws, no sign change search', Q6CALC + W, False, False,
  ['Working: solve', 'Power and add laws:', 'log(x', ')=log(4(x+8))', 'Same log both sides, so', '=4x+32'], ['sign change']),
 ('Q6 Calculate [W] scrolled: roots, -4 rejected, exactly one', Q6CALC + W + D(9), False, False, LOGW, ['sign change']),
 ('Q12b rform with a constant and t: 7 + sqrt17 cos(t + 75.96)', Q12, False, False,
  ['rform(8-4sin(T)-(1-cos(T)))', '7+√(17)cos(T', '+75.96375653)', 'TOOLS: Working'], ['ERROR', 'Give a sin']),
 ('Q12b [W]: R cos a = 1, R sin a = 4, R, tan a = 4', Q12 + W + D(3), False, False,
  ['R cosα=1', 'R sinα=4', 'R=√(1²+4²)', '√(17)', 'tanα=4', 'α=75'], []),
 ('Q12b [W]: the constant stays', Q12 + W, False, False, ['The constant stays: 7', 'The rest: cos(T)-4sin(T)'], []),
 ('Q12b Radian: alpha = tan^-1(4) = 1.33', Q12, False, True, ['7+√(17)cos(T+tan⁻¹(4))'], ['ERROR']),
 ('Q12b Radian [W]: alpha as a decimal', Q12 + W + D(5), False, True, ['α (decimal)=1', '325817664'], []),
 ('Casio input with an open bracket: sin(30+1 = sin 31, + on', '1 SIN 3 0 PLUS 1 EXE', False, False, ['sin(30+1', '0.5150380749'], []),
 ('Casio input with an open bracket: sin(30+1 = sin 31, + off', '1 SIN 3 0 PLUS 1 EXE', True, False, ['sin(30+1', '0.5150380749'], []),
 ('Show That identity still Shown', SHOW + 'LPAR XTT PLUS 1 RPAR SQUARE EXE XTT SQUARE PLUS 2 XTT PLUS 1 EXE EXE', False, False,
  ['Shown', 'As required'], ['Not an Identity']),
 ('Show That with no real solution: Not Equal, as before', SHOW + 'LPAR XTT PLUS 1 RPAR SQUARE EXE XTT SQUARE PLUS 2 XTT PLUS 2 EXE EXE',
  False, False, ['Not Equal', 'They differ at'], ['Not an Identity']),
 ('Show That, true for some x: one line, the solution', SHOW + 'XTT SQUARE PLUS 2 XTT EXE XTT LPAR XTT PLUS 3 RPAR EXE EXE', False, False,
  ['Not an Identity', 'True only for some x', 'Solution: x=0'], []),
 ('Search "integral": no intparts(), intsub(), intform(); the screens stay', '1 ' + S('integral'), False, False,
  ['integrate()', 'By Parts', 'By Substitution', '∫(,,)'], ['intparts()', 'intsub()', 'intform()']),
 ('Search "integral" scrolled: 6 results, no duplicate pairs', '1 ' + S('integral') + D(5), False, False, ['parea()', 'meanval()'],
  ['intparts()', 'intsub()', 'intform()']),
]

def ordered(t, want):
    at, miss = 0, []
    for w in want:
        i = t.find(w, at)
        if i < 0: miss.append(w)
        else: at = i + len(w)
    return miss

with ThreadPoolExecutor(16) as ex:
    for (name, keys, van, rad, want, lack), t in zip(CASES, ex.map(lambda c: text(run(c[1], c[2], c[3])), CASES)):
        miss = ordered(t, want) + ['NOT ' + w for w in lack if w in t]
        check(name, not miss, '%s\n     drawn: %s' % (miss, t[:700]))
    # the "integral" search lists 6 rows (it was 8 with 3 duplicate pairs): the 6th DOWN wraps to the first
    t = text(run('1 ' + S('integral') + D(6)))
    check('Search "integral": DOWN x6 wraps to integrate()', t.find('integrate()') >= 0 and 'meanval()' not in t, t[:300])
print('passed %d of %d' % (passed, total))
