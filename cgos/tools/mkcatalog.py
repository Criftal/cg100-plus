#!/usr/bin/env python3
"""Makes src/catalog_data.h: the Catalog's tree on OS 02.20.

Every label that Casio's OS already holds is stored as a 16-bit offset into
one of three 64 KB windows of the OS image (read from flash, like the fonts);
only CG100+'s own strings go into the add-in. The lists and their order were
read off the real OS 02.20 (each popup row matched against the OS's own menu
font).        python3 tools/mkcatalog.py [os-2.20.bin]
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OS = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser('~/dev/cg100/os-images/os-2.20.bin')
D = open(OS, 'rb').read()
BASE = 0x80000000
WINDOWS = [0x801a2000, 0x804e5600, 0x80405c00]
OWN = 3

# --- the All lists, A to Z then Symbol, in the OS's order ------------------------
ALL = [
 [b'a (Regression)', b'[\xe5\x06]', b'\xe6\x9ea+b\x7fP', b'ABdf', b'[acre]', b'Abs()', b'Adf', b'And', 
  b'Angle(,)', b'Ans', b'Arg()', b'[atm]', b'[AU]', b'Augment(,)'],   # A
 [b'b (Regression)', b'[bar]', b'Bdf', b'BinomialCD(,)', b'BinomialPD(,)', b'[Btu]', b'[Btu/min]'],   # B
 [b'c (Regression)', b'\x1c', b'[\x9cC]', b'[cal\xe5\xd1\xe5\xd5]', b'[cal\xe7I\xe7T]', 
  b'[cal\xe7t\xe7h]', b'[cal\xe7t\xe7h/s]', b'CellIf(,,)', b'CellMax()', b'CellMean()', b'CellMedian()', 
  b'CellMin()', b'CellProd()', b'CellSum()', b'\xe6V\xe5\xc2', b'ChiCD(,,)', b'ChiPD(,)', b'[cm]', 
  b'[cm\xe5\xc2]', b'[cm\xe5\xc3]', b'Conjg()', b'cos()', b'cos\xe5\xca()', b'cosh()', b'cosh\xe5\xca()', 
  b'CrossP(,)', b'Cuml()', b'[cup]'],   # C
 [b'd (Regression)', b'd/d\x90(,)', b'd\xe5\xc2/d\x90\xe5\xc2(,)', b'[day]', b'Det()', b'df', b'Dim()', 
  b'\xe6\x9eDMS', b'DotP(,)', b'[dyne]'],   # D
 [b'e (Regression)', b'e^()', b'Edf', b'[erg]', b'[eV]'],   # E
 [b'F Result', b'[\x9cF]', b'F', b'Fa', b'Fab', b'[fath]', b'Fb', b'FCD(,,,)', b'Fill(,)', 
  b'[fl_oz(UK)]', b'[fl_oz(US)]', b'[fm]', b'FMax(,,)', b'FMin(,,)', b'FPD(,,)', b'Frac()', b'[ft]', 
  b'[ft/s]', b'[ft\xe6\xaalbf]', b'[ft\xe6\xaalbf/s]', b'[ft\xe5\xc2]', b'[ft\xe5\xc3]'],   # F
 [b'[g]', b'[gal(US)]', b'[gal(UK)]', b'GCD(,)', b'GeoCD(,)', b'GeoPD(,)'],   # G
 [b'[h]', b'[ha]', b'[hp]', b'HypergeoCD(,,,)', b'HypergeoPD(,,,)'],   # H
 [b'\x7fP', b'Identity()', b'ImP()', b'[in]', b'[in\xe5\xc2]', b'[in\xe5\xc3]', b'[inH\xe5\xd2O]', 
  b'[inHg]', b'Int()', b'\xe6\xbb(,,)', b'Intg()', b'Int\xb9', b'InvBinomialCD(,,)', b'InvChiCD(,)', 
  b'InvFCD(,,)', b'InvGeoCD(,)', b'InvHypergeoCD(,,,)', b'InvNormCD()', b'InvPoissonCD(,)', b'InvTCD(,)'],   # I
 [b'[J]'],   # J
 [b'[K]', b'[kcal\xe5\xd1\xe5\xd5]', b'[kcal\xe7I\xe7T]', b'[kcal\xe7t\xe7h]', b'[kg]', b'[kgf]', 
  b'[kgf/cm\xe5\xc2]', b'[kgf\xe6\xaam]', b'[km]', b'[km/h]', b'[km\xe5\xc2]', b'[knot]', b'[kPa]', 
  b'[kW\xe6\xaah]'],   # K
 [b'[L]', b'[l.y.]', b'[l-atm]', b'[lb]', b'[lbf]', b'[lbf/in\xe5\xc2]', b'LCM(,)', b'List', 
  b'\xe5CList', b'List\xe6\x91Mat()', b'ln()', b'log()', b'logab(,)', b'Lower'],   # L
 [b'[m]', b'[m/s]', b'[m\xe5\xc2]', b'[m\xe5\xc3]', b'Mat ', b'Mat\xe6\x91List(,)', b'Max()', b'maxX', 
  b'maxY', b'Mean()', b'Med', b'Median()', b'[mg]', b'[\xe6Km]', b'[\xe6Ks]', b'[Mil]', b'[mile]', 
  b'[mile/h]', b'[mile\xe5\xc2]', b'[min]', b'Min()', b'minX', b'minY', b'[mL]', b'[mm]', 
  b'[mmH\xe5\xd2O]', b'[mmHg]', b'Mod', b'MOD(,)', b'MOD_Exp(,,)', b'[ms]', b'MSa', b'MSab', b'MSb', 
  b'MSe', b'[mton]'],   # M
 [b'[N]', b'n (Recursion)', b'n (Statistics)', b'[n mile]', b'n1', b'n2', b'Norm() (Matrix/Vector)', 
  b'NormCD(,)', b'NormPD()', b'Not()', b'[ns]'],   # N
 [b'Or', b'[oz]'],   # O
 [b'\x7f\xc7', b'\x7f\xc71', b'\x7f\xc72', b'\xe5\xb1', b'p', b'P()', b'pa', b'[Pa]', b'pab', b'pb', 
  b'[pc]', b'Percent()', b'Ply Coef', b'Ply Result', b'PoissonCD(,)', b'PoissonPD(,)', b'Pol(,)', 
  b'Prod()', b'[pt]'],   # P
 [b'Q()', b'Q\xe5\xd1', b'Q\xe5\xd3', b'[qt]'],   # Q
 [b'\xe5\xb2 (Graph)', b'r (Regression)', b'R Result', b'[\x9cR]', b'R()', b'r\xe5\xc2', 
  b'\xe6\x9er\x7fT\xe6G', b'Ran#', b'RanBin#(,)', b'RanInt#(,)', b'RanList#()', b'RanNorm#(,)', 
  b'RanSamp#(,)', b'[rd]', b'Rec(,)', b'Ref()', b'ReP()', b'Rmdr', b'Rnd', b'RndFix()', b'Rref()'],   # R
 [b'[s]', b'[s-yr]', b'se', b'Seq(,,,,)', b'\xe5Q(,,,)', b'\xe6Qx', b'\xe5Qx', b'\xe5Qx\xe5\xc2', 
  b'\xe5Qxy', b'\xe6Qy', b'\xe5Qy', b'\xe5Qy\xe5\xc2', b'Sim Coef', b'Sim Result', b'\xe6\x9eSimp', 
  b'sin()', b'sin\xe5\xca()', b'sinh()', b'sinh\xe5\xca()', b'[slug]', b'Solve(,)', b'SolveN()', b'sp', 
  b'SSa', b'SSab', b'SSb', b'SSe', b'StdDev()', b'StdDev_\xe6Q()', b'Sum()', b'sx', b'sx1', b'sx2', 
  b'sy'],   # S
 [b't', b't()', b'[t-yr]', b'tan()', b'tan\xe5\xca()', b'tanh()', b'tanh\xe5\xca()', b'[tbsp]', 
  b'tCD(,,)', b'tLow', b'[ton(long)]', b'[ton(short)]', b'[tonf]', b'tPD(,)', b'Trn()', b'[tsp]', b'tUp'],   # T
 [b'[u]', b'u\xe5\xde', b'u\xe5\xde\xe5\xdb\xe5\xce', b'UnitV()', b'Upper'],   # U
 [b'Variance()', b'Variance_\xe6Q\xe5\xc2()', b'Vct ', b'v\xe5\xde', b'v\xe5\xde\xe5\xdb\xe5\xce'],   # V
 [b'[W]', b'[week]', b'w\xe5\xde', b'w\xe5\xde\xe5\xdb\xe5\xce'],   # W
 [b'\xc2', b'\xcb', b'\xe5\xb3 (Graph)', b'x\xe5\xd1', b'\xc21', b'x1InvN', b'x\xe5\xd2', b'\xc22', 
  b'x2InvN', b'x\xe5\xd3', b'xInv', b'Xor', b'\xe5\xb3t'],   # X
 [b'\xc3', b'\xcc', b'\xe6\xf1 (Graph)', b'y\xe5\xd1', b'y\xe5\xd2', b'y\xe5\xd3', b'[yd]', 
  b'[yd\xe5\xc2]', b'[yr]', b'\xe5\xb4t'],   # Y
 [b'z', b'zLow', b'zUp'],   # Z
 [b'\xe5\xdf\x86()', b'\xb5^()', b'{', b'}', b'\x11', b'<', b'>', b'\x10', b'\x12', b'"', b'~', b'\xe6O', 
  b'!', b'\x9c (Degrees)', b'\xac (Radians)', b'\xbc (Gradians)', b'\x8c', b'\x86()', b'\xe5\xdd\x86', 
  b'\xe5\xca', b'\xe5\xc2', b'^', b'\xbb', b'\x87', b'\x7fT', b':', b'\xe6\x9e', b'=', b'$', b',', b'(', 
  b')', b'[', b']', b'\xe6\xfb\xb5 (Sci Notation)', b'\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)', 
  b'\x0b (Engineer Symbol)', b'\x0a (Engineer Symbol)', b'\x09 (Engineer Symbol)', 
  b'\x08 (Engineer Symbol)', b'\x07 (Engineer Symbol)', b'\x06 (Engineer Symbol)', 
  b'\x05 (Engineer Symbol)', b'\x04 (Engineer Symbol)', b'\x03 (Engineer Symbol)', 
  b'\x02 (Engineer Symbol)', b'\x01 (Engineer Symbol)'],   # Symbol
]

def B(s):
    return s.encode('latin1')

# --- labels the lists need that the All lists do not have -------------------------
EXTRA = [B(x) for x in ('{}|Neg()|Not()|and|or|xor|xnor|d|h|b|o|\x1a|\x1b|\x1c|\x1d|\x1e|\x1f').split('|')]
# CG100+'s Algebra: (All label, category name, the All label it goes in front of
# in its letter's list; '' = at the list's end). Items going in front of the
# same label are listed here in their own order.
ALGEBRA = [('binomial()', 'Binomial Expansion', 'BinomialCD(,)'), ('diff()', 'dy/dx: Differentiate', 'Dim()'),
           ('expand()', 'Expand', ''), ('factor()', 'Factorize', '[fath]'),
           ('integrate()', 'Integral \xe6\xbb', 'Intg()'), ('partfrac()', 'Partial Fractions', 'pb'),
           ('series()', 'Maclaurin Series', '\xe5Q(,,,)'), ('simplify()', 'Simplify', 'sin()'),
           ('simult()', 'Simultaneous Equations', 'sin()'), ('solve()', 'Solve Exact', 'Solve(,)'),
           ('trigsolve()', 'Trig Solve', 'Trn()'), ('rform()', 'Harmonic Form: Rcos, Rsin', 'Rmdr'),
           ('dsolve()', 'Solve dy/dx = ...', ''), ('dsolve2()', '2nd-Order DE', ''), ('binomtest()', 'Binomial Test', 'BinomialCD(,)'),
           ('compsq()', 'Complete Square', ''), ('polydiv()', 'Poly Divide', ''), ('sumseries()', 'Series Sum', ''), ('newton()', 'Newton-Raphson', ''), ('trap()', 'Trapezium Rule', ''), ('implicit()', 'Implicit dy/dx', ''), ('paramdiff()', 'Parametric dy/dx', ''), ('verify()', 'Verify Identity', ''),
           ('limit()', 'Limit', ''), ('inverse()', 'Inverse Function', ''), ('texpand()', 'Trig Expand', ''), ('rationalise()', 'Rationalise', ''), ('logcombine()', 'Combine Logs', ''), ('signchange()', 'Sign Change', ''), ('showthat()', 'Show That', ''), ('statpts()', 'Stationary Points', ''), ('firstp()', 'First Principles', ''), ('factorthm()', 'Factor Theorem', ''), ('induct()', 'Induction (Sum)', ''), ('fnrange()', 'Range on Interval', ''), ('compose()', 'Composite gf(x)', ''), ('dtable()', 'Discrete Table E, Var', ''), ('cpdf()', 'Continuous pdf E, Var', ''), ('mdet()', 'Determinant (Letters)', ''), ('minv()', 'Inverse (Letters)', ''), ('vangle()', 'Angle Between Vectors', ''), ('vmeet()', 'Lines Meet?', ''), ('vplane()', 'Plane Through 3 Points', ''), ('vdist()', 'Point to Line Distance', ''), ('zsolve()', 'Solve in z and z*', ''), ('pcart()', 'Parametric to Cartesian', ''), ('parea()', 'Parametric Area', ''), ('fixedpt()', 'Fixed-Point Iteration', ''), ('transf()', 'Name a Transformation', ''), ('circle()', 'Circle: Centre, Radius', ''), ('circle3()', 'Circle Through 3 Points', ''), ('rth()', 'r-th Success on Trial n', ''), ('vtri()', 'Triangle From Vectors', ''), ('linmodel()', 'Linearise a Model', ''), ('leastn()', 'Least n (At Least One)', ''),
           ('cosrule()', 'Cosine Rule: Side', ''), ('cosrulea()', 'Cosine Rule: 3 Sides', ''), ('trisin()', 'Half ab sin C', ''),
           ('trigexact()', 'Exact sin, cos, tan', ''), ('quadtp()', 'Quadratic: Vertex', ''), ('gradpt()', 'Point With Gradient k', ''),
           ('vmag()', 'Magnitude, Unit Vector', ''), ('vratio()', 'Divide AB in m:n', ''), ('vpar()', 'Parallel Vectors: Find k', ''),
           ('vpgram()', 'Parallelogram Corner', ''), ('cexample()', 'Counter-Example', ''), ('nproof()', 'Proof: Odd, Even', ''),
           ('cis()', 'C+iS Series Sum', ''), ('cisbin()', 'C+iS Binomial Sum', ''), ('rootpat()', 'Root Pattern (Vieta)', ''),
           ('seriesx()', 'Series: Known Results', ''), ('binterm()', 'Binomial: Term in x^k', ''),
           ('dsolvec()', '2nd-Order DE (Any)', ''), ('dsolvesys()', 'Coupled DEs', ''),
           ('intsub()', 'Integral: Substitution', ''), ('intparts()', 'Integral: By Parts', ''), ('intform()', 'Integral: Match Form', ''),
           ('meanval()', 'Mean Value of f', ''), ('rmsval()', 'RMS Value of f', ''), ('smallangle()', 'Small Angles', ''),
           ('deprop()', 'Form DE: Proportional', ''), ('detank()', 'Form DE: Tank', ''), ('deforce()', 'Form DE: Forces (F=ma)', ''), ('derates()', 'Form DE: Linked Rates', ''),
           ('giac()', 'giac Command', '')]   # GIAC1: Advanced only (catalog.c adv_hidden)
# the category's rows, in the order calc.c had them
ALG_ORDER = ['simplify()', 'expand()', 'factor()', 'solve()', 'trigsolve()', 'simult()', 'partfrac()',
             'compsq()', 'polydiv()', 'rform()', 'verify()', 'binomtest()', 'inverse()', 'compose()', 'texpand()', 'rationalise()', 'logcombine()', 'showthat()', 'factorthm()', 'induct()', 'dtable()', 'cpdf()', 'mdet()', 'minv()', 'vangle()', 'vmeet()', 'vplane()', 'vdist()', 'zsolve()', 'pcart()', 'transf()', 'circle()', 'circle3()', 'rth()', 'vtri()', 'linmodel()', 'leastn()', 'rootpat()',
             'cosrule()', 'cosrulea()', 'trisin()', 'trigexact()', 'quadtp()', 'vmag()', 'vratio()', 'vpar()', 'vpgram()', 'cexample()', 'nproof()', 'giac()']
# GIAC1: in the Catalog only in the Advanced tube of a CG100+ built with giac (catalog.c adv_hidden): the tests
# that walk the commands in a build without it (toktest, uxtest, ux6test) leave these out
ADVANCED_ONLY = ['giac()']
# CG100+'s second category
CALC_ORDER = ['diff()', 'integrate()', 'binomial()', 'series()', 'sumseries()', 'dsolve()', 'dsolve2()', 'dsolvec()', 'dsolvesys()',
              'statpts()', 'fnrange()', 'firstp()', 'parea()', 'implicit()', 'paramdiff()', 'limit()', 'newton()', 'fixedpt()', 'trap()', 'signchange()', 'cis()', 'cisbin()', 'seriesx()', 'binterm()',
              'intsub()', 'intparts()', 'intform()', 'meanval()', 'rmsval()', 'deprop()', 'detank()', 'deforce()', 'derates()', 'smallangle()', 'gradpt()']
# then the inequality signs: Symbol's own items under CG100+'s names
ALG_SIGNS = [('Less Than (<)', '<'), ('Greater Than (>)', '>'), ('Less or Equal (\x10)', '\x10'),
             ('Greater or Equal (\x12)', '\x12')]

# --- command help: ONE table for the hint bar (catalog.c cat_hint), the argument check before a CG100+
# command runs (cas_cmd.c) and the search's keywords (catalog.c catalog_search).
#   name or All label: (arguments, keywords)
# arguments: "name:type[:note]" separated by commas; "?" in front: may be left out; a last "*": more may follow.
# types: e expression, q equation, s letter, n whole number, v number, p point (x,y), c vector (a,b,c),
#        l list, m matrix, x anything. A note never holds a comma. Only p, c, l, m (and a list where e, q, s, n,
#        v belongs) are checked before the command runs; the rest is for the hint bar.
TT = 'T:e:x in terms of T,y:e:y in terms of T'.replace('T:e', 'x:e', 1)
# UX6: argument names in the student's words, notes with an example from a real question; no [ ], no f,
# letter, term, x0, p0. @F / @T in a note: the angle unit's from and to, put in by catalog.c (0 / 360 in degrees).
SQ, CU, P5, P6, TH, NE, RT = '\xe5\xc2', '\xe5\xc3', '\xe5\xc5', '\xe5\xc6', '\xe6\x47', '\x11', '\x86'
VT = 'like t when there is no x'
HELP = {
 'binomial': ('bracket:e:like (1+2x)' + P5 + ',?variable:s:' + VT + ',?up to:n:the highest power wanted: like 3', 'expansion power bracket'),
 'diff': ('function:e:like x' + SQ + 'sin x,?variable:s:' + VT + ',?order:v:2 gives d' + SQ + 'y/dx' + SQ, 'differentiate differentiation derivative gradient dy/dx d2y/dx2 chain product quotient rule'),
 'expand': ('expression:e:like (x+2)(x-3)' + SQ, 'brackets multiply out'),
 'factor': ('expression:e:like x' + CU + '-7x+6', 'factorise brackets'),
 'integrate': ('function:e:like x ln x,?variable:s:' + VT + ',?from:v:the lower limit: like 1,?to:v:the upper limit: like 2', 'integral area antiderivative'),
 'giac': ('command:x:giac\'s own: like IFACTOR(2^67-1)', 'giac xcas command advanced precision digits'),   # GIAC1
 'partfrac': ('fraction:e:like (5x+1)/((x+1)(x-2)),?variable:s:' + VT, 'split'),
 'series': ('function:e:like ln(1+2x),?variable:s:' + VT + ',?up to:n:the highest power: like 3 (1 to 12)', 'taylor expansion'),
 'simplify': ('expression:e:like (x' + SQ + '-9)/(x+3)', 'tidy cancel collect'),
 'simult': ('equation 1:q:like y=x' + SQ + '-3x,equation 2:q:like x+y=1,?equation 3:q:only for three unknowns', 'pair linear quadratic'),
 'solve': ('equation:x:like 2ln x=ln(x+6) or x' + SQ + '<3x,?variable:s:' + VT, 'roots equation inequality quadratic cubic roots complex roots'),
 'trigsolve': ('equation:q:like 2cos' + SQ + 'x=sin x+1,?variable:s:x or ' + TH + ',?from:v:@F,?to:v:@T', 'sin cos tan interval'),
 'rform': ('expression:e:like 3sin x+4cos x,?variable:s:' + VT + ',?form:n:1 Rsin(x+a) 2 Rsin(x-a) 3 Rcos(x+a) 4 Rcos(x-a)', 'harmonic rsin rcos'),
 'dsolve': ('dy/dx:x:typed with Y: like xY/(4-x' + SQ + '),?start x:v:y(0)=1 gives 0,?start y:v:y(0)=1 gives 1', 'differential equation ode separable first order'),
 'dsolve2': ("a:v:the number in front of y'',b:v:the number in front of y',c:v:the number in front of y,?right side:e:what ay''+by'+cy equals: like 3x+2,?y(0):v:y when x=0,?y'(0):v:y' when x=0", 'second order differential ode'),
 'binomtest': ('x:n:successes seen: like 21,n:n:trials: like 25,p:v:p if H0 is true: like 0.7,level:v:like 0.05 for 5%,H1:n:1 changed 2 decreased 3 increased', 'hypothesis critical region significance'),
 'compsq': ('quadratic:e:like 2x' + SQ + '-12x+5,?variable:s:' + VT, 'completing vertex turning point'),
 'polydiv': ('polynomial:e:like x' + CU + '+2x-5,divisor:e:like x-2 or x' + SQ + '+1', 'division quotient remainder algebraic'),
 'sumseries': ('r-th term:e:like 3r+2,counting letter:s:like r,from:v:like 1,to:v:like 20 or N', 'sigma'),
 'newton': ('function:e:f(x) when solving f(x)=0,start:v:the first x: like 2,?steps:n:how many (up to 20)', 'iteration root'),
 'trap': ('function:x:like 1/(1+x' + SQ + '),from:v:like 0,to:v:like 1,strips:n:like 4', 'area estimate ordinates'),
 'implicit': ('equation:q:typed with Y: like x' + SQ + '+xY+Y' + SQ + '=7,?at:x:like y=0 (meets the x-axis)', 'differentiation dy/dx'),   # NOV3FIX2: at
 'paramdiff': (TT + ',?at:x:like y=0 (meets the x-axis)', 'gradient differentiate'),   # NOV3FIX2: at
 'verify': ('left side:e,right side:e', 'prove check identities'),
 'limit': ('function:e:like (x' + SQ + '-4)/(x-2),value:x:what x tends to: like 2,*', 'tends approaches'),
 'inverse': ('function:e:like (2x+1)/(x-3),?variable:s:' + VT, 'f-1 inverse one-to-one many-to-one onetoone manytoone domain range'),
 'compose': ('outer:e:g (done second): like \x86x,inner:e:f (done first): like x' + SQ + '+5', 'composite gf fg function of a function domain range'),
 'texpand': ('expression:e:like sin(x+30) or tan 2x', 'compound double angle'),
 'rationalise': ('expression:e:like 2/(3-' + RT + '5)', 'surd denominator rationalize'),
 'logcombine': ('expression:e:like 2ln x-ln(x+1)', 'laws ln log base single logarithm'),
 'signchange': ('function:e:like x' + CU + '-x-1,a:v:the left end: like 1,b:v:the right end: like 2', 'root interval between'),
 'showthat': ('start:x:the side you start from,target:x:the printed result', 'prove hence'),
 'statpts': ('function:e:like x' + CU + '-6x' + SQ + '+9x,?variable:s:' + VT, 'turning maximum minimum max min nature inflection'),
 'firstp': ('function:e:like x' + SQ + '+3x,?variable:s:' + VT, 'derivative limit h'),
 'factorthm': ('polynomial:e:like x' + CU + '-7x+6,a:v:tests the factor (x-a): like 1', 'remainder'),
 'induct': ('r-th term:e:in R: like R(R+1),sum:e:the formula in N', 'proof prove'),
 'fnrange': ('function:e:like x' + SQ + '-4x,?from:v:like 0,?to:v:like 5', 'greatest least domain range set notation interval'),
 'dtable': ('x:l:the x values,P:l:their probabilities', 'random variable expectation variance mean probability distribution'),
 'cpdf': ('pdf:e:f(x) (k allowed): like kx(4-x),from:v:like 0,to:v:like 4', 'density expectation variance median random variable'),
 'mdet': ('matrix:m', 'matrix singular'),
 'minv': ('matrix:m', 'matrix'),
 'vangle': ('u:c,v:c', 'dot scalar product'),
 'vmeet': ('A:c:a point on line 1,D:c:the direction of line 1,B:c:a point on line 2,E:c:the direction of line 2', 'intersect intersection skew parallel vector'),
 'vplane': ('P:c:a point on the plane,Q:c:a point on the plane,R:c:a point on the plane', 'normal vector equation'),
 'vdist': ('P:c:the point,A:c:a point on the line,D:c:the direction of the line', 'perpendicular shortest vector'),
 'zsolve': ('equation:q:in Z; W stands for z*', 'complex conjugate complex roots'),
 'pcart': (TT + ',?T from:v:the range of T: it decides a root,?T to:v:like 0', 'eliminate equation range root'),
 'parea': (TT + ',from:v:T at the start,to:v:T at the end', 'integral'),
 'fixedpt': ('g(x):e:from x=g(x),start:v:the first x: like 1.5,?steps:n:how many (up to 30)', 'cobweb staircase converge'),
 'transf': ('before:e:the curve before,after:e:the curve after', 'translation stretch reflection graph'),
 'circle': ('equation:q:in X and Y', 'completed square'),
 'circle3': ('P:p,Q:p,R:p', 'three circumcircle equation centre radius'),
 'rth': ('r:n:successes,n:n:the trial of the r-th,p:v', 'negative binomial probability'),
 'vtri': ('A:c:a corner,B:c:a corner,C:c:a corner', 'area sides right angle isosceles'),
 'linmodel': ('model:n:1 a power law  2 exponential,P:x:a point (x y) on the line or its gradient,Q:x:a point on the line or its intercept', 'log logarithm straight line reduce gradient intercept'),
 'cosrule': ('a:v:a side: like 7,b:v:the other side: like 8,C:v:the angle between them: like 60', 'cosine rule side'),
 'cosrulea': ('a:v:a side,b:v:a side,c:v:the side opposite the angle wanted', 'cosine rule sides largest obtuse'),
 'trisin': ('a:v:a side,b:v:the other side,C:v:the angle between them', 'triangle half sine'),
 'trigexact': ('equation:q:like cos x=5/6 for an acute x', 'exact sin cos tan acute identity surd'),
 'quadtp': ('turning point:p:the vertex (p q),point:p:a point on the curve', 'quadratic vertex turning point equation'),
 'gradpt': ('function:e:like x' + SQ + '-5x+3,gradient:v:like 3', 'point gradient dy/dx'),
 'vmag': ('vector:c:a or the point A,?B or length:x:B for |AB| or a length like 15', 'magnitude modulus unit vector length distance'),
 'vratio': ('A:c,B:c,m:v,n:v:P divides AB in the ratio m to n', 'ratio divides point'),
 'vpar': ('u:c:with a letter like K,v:c:the vector it is parallel to', 'parallel multiple find k'),
 'vpgram': ('A:c,B:c,C:c:ABCD in order', 'parallelogram fourth vertex corner'),
 'cexample': ('expression:e:in N (P: primes): like N' + SQ + '+N+41', 'counter example counterexample disprove prime proof'),
 'nproof': ('expression:e:in N: like (N+1)' + CU + '-N' + CU, 'proof odd even multiple integer divisible'),
 'leastn': ('p:v:chance of success each time,target:v:P(at least one) must pass this', 'probability'),
 'cis': ('r-th term:e,counting letter:s,from:v,?to:v', 'complex cos sin de moivre'),
 'cisbin': ('r-th term:e,counting letter:s,n:v', 'complex cos sin de moivre'),
 'rootpat': ('polynomial:e:a cubic or quartic,roots:x:like A then 1/A then B,*', 'sum product roots cubic roots'),
 'seriesx': ('function:e,?up to:n:highest power (1 to 8),?x value:v:a value to put in', 'maclaurin standard validity'),
 'binterm': ('bracket:e:like (2x+3/x)' + P6 + ',power:v:the power of x wanted', 'coefficient independent constant term'),
 'dsolvec': ("a:v:the number in front of y'',b:v:the number in front of y',c:v:the number in front of y,*", 'second order boundary differential ode'),
 'dsolvesys': ("p:v:dx/dt=px+qy,q:v:dx/dt=px+qy,r:v:dy/dt=rx+sy,s:v:dy/dt=rx+sy,?x(0):v:x when T=0,?y(0):v:y when T=0", 'coupled simultaneous differential ode'),
 'intsub': ('function:e,substitution:q:like U=1+x' + SQ + ' or x=sin U,*', 'integration'),
 'intparts': ('function:e,*', 'integration product'),
 'intform': ('function:x:what to integrate,*', 'integration show printed'),
 'meanval': ('function:e,from:v,to:v,?printed value:x:to check', 'average integral'),
 'rmsval': ('function:e,from:v,to:v,?printed value:x:to check', 'root mean square'),
 'smallangle': ('function:e:with sin cos tan of kx,?variable:s:' + VT, 'small angle approximation approx sin cos tan theta'),
 'deprop': ('quantity:x:its letter,rate:x:its rate is proportional to this,sign:x:1 or 2; with - if it falls,*', 'differential equation proportional growth decay'),
 'detank': ('volume:x:a letter or a number,in:x:flow in,out:x:flow out,solute:x:solute coming in,?printed:x:the printed equation', 'differential equation mixing salt'),
 'deforce': ("mass:x:like 2 or m,forces:x:their sum: like 10-2V,form:x:1 dV/dT 2 VdV/dx 3 x'' 4 d(V" + SQ + ")/dx,?printed:x:the printed equation", 'differential equation newton resistance'),
 'derates': ('relation:q:like V=g(H),known:s:V or H: the one whose rate is given,rate:x:the rate given: like 5,?more:x:H=value or the printed form', 'connected related rates'),
}
SG, MU, LA = '\xe6\x51', '\xe6\x4b', '\xe6\x4a'
LU = 'lower:v,upper:v,'
OSHELP = {
 'GCD(,)': ('a:n,b:n', 'hcf highest common factor'), 'LCM(,)': ('a:n,b:n', 'lowest common multiple'),
 'MOD(,)': ('n:n,m:n:the divisor', ''), 'MOD_Exp(,,)': ('n:n,p:n:the power,m:n:the divisor', ''),
 'RanInt#(,)': ('from:n,to:n,?count:n', 'dice'), 'RanNorm#(,)': (SG + ':v,' + MU + ':v,?count:n', ''),
 'RanBin#(,)': ('n:n,p:v,?count:n', ''), 'RanList#()': ('count:n', ''), 'RanSamp#(,)': ('list:x:like List 1,count:n', ''),
 'FMin(,,)': ('function:e,from:v,to:v', ''), 'FMax(,,)': ('function:e,from:v,to:v', ''), 'SolveN()': ('equation:x:like x' + CU + '=2x+1', 'roots'),
 'NormPD()': ('x:v,?' + SG + ':v,?' + MU + ':v', ''), 'NormCD(,)': (LU + '?' + SG + ':v,?' + MU + ':v', 'probability'),
 'InvNormCD()': ('area:v:the area to the left,?' + SG + ':v,?' + MU + ':v', ''),
 'tPD(,)': ('x:v,df:v', ''), 'tCD(,,)': (LU + 'df:v', ''), 'InvTCD(,)': ('area:v,df:v', ''),
 'ChiPD(,)': ('x:v,df:v', 'chi squared'), 'ChiCD(,,)': (LU + 'df:v', 'chi squared'), 'InvChiCD(,)': ('area:v,df:v', 'chi squared'),
 'FPD(,,)': ('x:v,ndf:v,ddf:v', ''), 'FCD(,,,)': (LU + 'ndf:v,ddf:v', ''), 'InvFCD(,,)': ('area:v,ndf:v,ddf:v', ''),
 'BinomialPD(,)': ('x:n:P(X=x),n:n,p:v', 'probability'),
 'BinomialCD(,)': ('x:n:P(X' + '\x10' + 'x); or lower then upper,n:n,p:v', 'probability cumulative'),
 'InvBinomialCD(,,)': ('area:v,n:n,p:v', ''),
 'PoissonPD(,)': ('x:n:P(X=x),' + LA + ':v', ''), 'PoissonCD(,)': ('x:n:P(X' + '\x10' + 'x); or lower then upper,' + LA + ':v', ''),
 'InvPoissonCD(,)': ('area:v,' + LA + ':v', ''),
 'GeoPD(,)': ('x:n:P(X=x),p:v', ''), 'GeoCD(,)': ('x:n:P(X' + '\x10' + 'x); or lower then upper,p:v', ''), 'InvGeoCD(,)': ('area:v,p:v', ''),
 'HypergeoPD(,,,)': ('x:n,n:n,M:n,N:n', ''), 'InvHypergeoCD(,,,)': ('area:v,n:n,M:n,N:n', ''),
 'Pol(,)': ('x:v,y:v', 'polar'), 'Rec(,)': ('r:v,' + '\xe6\x47' + ':v', 'cartesian'), 'RndFix()': ('value:v,places:n', 'decimal places'),
 'DotP(,)': ('u:x:a vector,v:x:a vector', 'scalar'), 'CrossP(,)': ('u:x:a vector,v:x:a vector', ''), 'Angle(,)': ('u:x:a vector,v:x:a vector', ''),
 'Augment(,)': ('A:x:a matrix,B:x:a matrix', ''), 'Fill(,)': ('value:v,matrix:x:like Mat A', ''),
 'd/d\x90(,)': ('', 'differentiate gradient'), '\xe6\xbb(,,)': ('', 'integral area integrate'), '\xe5Q(,,,)': ('', 'sigma sum series'),
 '\x86()': ('', 'square root sqrt'), 'logab(,)': ('', 'logarithm base'), 'ln()': ('', 'natural logarithm'), 'Abs()': ('', 'modulus'),
 '\x1c': ('', 'ncr choose'), '\xe5\xb1': ('', 'npr arrangements'),
}

# --- what an item inserts, when it is not just its text (catalog.c's A_...) -------
ACT = {'TEXT': 0, 'ABS': 1, 'DERIV': 2, 'DERIV2': 3, 'INTEG': 4, 'SUM': 5, 'LOGB': 6, 'EPOW': 7,
       'POW10': 8, 'CBRT': 9, 'SQRT': 10, 'NROOT': 11, 'INV': 12, 'SQR': 13, 'POWB': 14,
       'AFTER': 15, 'BOTH': 16, 'BRACES': 17, 'PLAIN': 18, 'EXP10': 19, 'FRAC': 20, 'TOKEN': 21}
TOKENS = ['sin()', 'cos()', 'tan()', 'sin\xe5\xca()', 'cos\xe5\xca()', 'tan\xe5\xca()', 'log()', 'ln()', 'Ans']
SPECIAL = {
    'Abs()': 'ABS', 'd/d\x90(,)': 'DERIV', 'd\xe5\xc2/d\x90\xe5\xc2(,)': 'DERIV2', '\xe6\xbb(,,)': 'INTEG',
    '\xe5Q(,,,)': 'SUM', 'logab(,)': 'LOGB', 'e^()': 'EPOW', '\xb5^()': 'POW10', '\xe5\xdf\x86()': 'CBRT',
    '\x86()': 'SQRT', '\xe5\xdd\x86': 'NROOT', '\xe5\xca': 'INV', '\xe5\xc2': 'SQR', '^': 'POWB',
    'Rmdr': 'BOTH', 'Int\xb9': 'BOTH', 'And': 'BOTH', 'Or': 'BOTH', 'Xor': 'BOTH',
    '\xe6\x9eSimp': 'AFTER', 'Ran#': 'AFTER', 'List': 'AFTER', '\xe5CList': 'AFTER', '{}': 'BRACES',
    '\xe6\xf4\xe6\xf5\xe6\xe8 (Sci Notation)': 'EXP10', '\xbb': 'FRAC',
}

# --- the categories: "name>All label" rows (no ">" : the row shows the label) -----
def rows(text):
    return [tuple(r.split('>', 1)) if '>' in r and len(r) > 1 and not r.startswith('>') else (None, r)
            for r in text.split('|')]

def pairs(names, labels):
    n, l = names.split('|'), labels.split('|')
    assert len(n) == len(l), (n, l)
    return list(zip(n, l))

def plain(labels):
    return [(None, x) for x in labels.split('|')]

FUNC = pairs('1st Derivative (d/d\x90)|2nd Derivative (d\xe5\xc2/d\x90\xe5\xc2)|Integration (\xe6\xbb)|Summation (\xe5Q)|'
    'Solve Equation (SolveN)|Remainder of Integer\xb9Integer|Integer Part of Int\xb9Int|Simplification|Function Minimum|Function Maximum',
    'd/d\x90(,)|d\xe5\xc2/d\x90\xe5\xc2(,)|\xe6\xbb(,,)|\xe5Q(,,,)|SolveN()|Rmdr|Int\xb9|\xe6\x9eSimp|FMin(,,)|FMax(,,)')
PROB = pairs('Factorial (!)|Permutation (\xe5\xb1)|Combination (\x1c)|Random Number (0 to 1)|Random Integer (n to m)|'
    'Random Number (Normal)|Random Number (Binomial)|Random Num (0 to 1) to List|Random Sample from List',
    '!|\xe5\xb1|\x1c|Ran#|RanInt#(,)|RanNorm#(,)|RanBin#(,)|RanList#()|RanSamp#(,)')
NUM = pairs('Absolute Value|GCD|LCM|Integer Part|Fraction Part|Round Off|Largest Integer|Round Internal|Division Remainder|Remainder Exponentiation',
    'Abs()|GCD(,)|LCM(,)|Int()|Frac()|Rnd|Intg()|RndFix()|MOD(,)|MOD_Exp(,,)')
VECTOR = pairs('Vector|Dot Product|Cross Product|2-Vector Angle|Unit Vector|Vector Norm',
    'Vct |DotP(,)|CrossP(,)|Angle(,)|UnitV()|Norm() (Matrix/Vector)')
MATRIX = pairs('Matrix|Inverse Matrix|Determinant|Matrix Transpose|Matrix Identity|Row Echelon Form|Reduced Row Echelon Form|Matrix Augment|Fill Matrix|Dimensions',
    'Mat |\xe5\xca|Det()|Trn()|Identity()|Ref()|Rref()|Augment(,)|Fill(,)|Dim()')
COMPLEX = pairs('Norm of a Complex Number|Argument|Complex Conjugate|\xe6\x9er\x7fT\xe6G|\xe6\x9ea+b\x7fP|Real Part|Imaginary Part',
    'Abs()|Arg()|Conjg()|\xe6\x9er\x7fT\xe6G|\xe6\x9ea+b\x7fP|ReP()|ImP()')
HYPER = pairs('sinh|cosh|tanh|sinh\xe5\xca|cosh\xe5\xca|tanh\xe5\xca',
    'sinh()|cosh()|tanh()|sinh\xe5\xca()|cosh\xe5\xca()|tanh\xe5\xca()')
STAT_X = pairs('Data x Mean|x-Data Population Std Dev|x-Data Sample Std Dev|Data Items|Data x Sum|x-Data Sum of Squares|X-Data Minimum|X-Data Maximum',
    '\xc2|\xe6Qx|sx|n (Statistics)|\xe5Qx|\xe5Qx\xe5\xc2|minX|maxX')
STAT_Y = pairs('Data y Mean|Data y Sum|y-Data Sum of Squares|xy-Data Products Sum|y-Data Population Std Dev|y-Data Sample Std Dev|Y-Data Minimum|Y-Data Maximum',
    '\xc3|\xe5Qy|\xe5Qy\xe5\xc2|\xe5Qxy|\xe6Qy|sy|minY|maxY')
STAT_G = pairs('a Regression Coefficient|b Regression Coefficient|c Regression Coefficient|d Regression Coefficient|e Regression Coefficient|'
    'Correlation Coefficient|Coefficient of Determination|Error Mean Square|1st Quartile|Input Data Median|3rd Quartile|Input Data Mode',
    'a (Regression)|b (Regression)|c (Regression)|d (Regression)|e (Regression)|r (Regression)|r\xe5\xc2|MSe|Q\xe5\xd1|Med|Q\xe5\xd3|Mod')
STAT_P = pairs('Summary Point Coords x\xe5\xd1|Summary Point Coords x\xe5\xd2|Summary Point Coords x\xe5\xd3|'
    'Summary Point Coords y\xe5\xd1|Summary Point Coords y\xe5\xd2|Summary Point Coords y\xe5\xd3',
    'x\xe5\xd1|x\xe5\xd2|x\xe5\xd3|y\xe5\xd1|y\xe5\xd2|y\xe5\xd3')
STAT_I = pairs('Sample Size|Sample Mean|Sample Standard Deviation|Sample 1 Size|Sample 2 Size|Sample 1 Mean|Sample 2 Mean|'
    'Sample 1 Standard Deviation|Sample 2 Standard Deviation|Sample p Standard Deviation',
    'n (Statistics)|\xc2|sx|n1|n2|\xc21|\xc22|sx1|sx2|sp')
TEST = pairs('p|z|t|\xe6V\xe5\xc2|F|Estimated Sample Proportion|Estim Sample 1 Proportion|Estim Sample 2 Proportion|Degree of Freedom|'
    'Standard Error|Correlation Coefficient|Coefficient of Determination|p Value of Factor A|F Value of Factor A|Factor A Degrees of Freedom|'
    'Factor A Sum of Squares|Factor A Mean Squares|p Value of Factor B|F Value of Factor B|Factor B Degrees of Freedom|Factor B Sum of Squares|'
    'Factor B Mean Squares|Factor AB p Value|Factor AB F Value|Factor AB Deg of Freedom|Factor AB Sum of Squares|Factor AB Mean Squares|'
    'Error Degrees of Freedom|Error Sum of Squares|Error Mean Square',
    'p|z|t|\xe6V\xe5\xc2|F|\x7f\xc7|\x7f\xc71|\x7f\xc72|df|se|r (Regression)|r\xe5\xc2|pa|Fa|Adf|SSa|MSa|pb|Fb|Bdf|SSb|MSb|pab|Fab|ABdf|SSab|MSab|Edf|SSe|MSe')
CONF = pairs('Confidence Int Lower Limit|Confidence Int Upper Limit|Estimated Sample Proportion|Estim Sample 1 Proportion|Estim Sample 2 Proportion|Degree of Freedom',
    'Lower|Upper|\x7f\xc7|\x7f\xc71|\x7f\xc72|df')
VDIST = pairs('p|x Inverse|x1 Inverse|x2 Inverse|Normal Cumulative Dist Lower|Normal Cumulative Dist Upper|t Cumulative Dist Lower|t Cumulative Dist Upper',
    'p|xInv|x1InvN|x2InvN|zLow|zUp|tLow|tUp')
VTABLE = pairs('Function Table Result', 'F Result')
VREC = pairs('Recursion Table Result', 'R Result')
VEQ = pairs('Hi-Ord Coeff|Hi-Ord Solutions|Linear Coeffs|Linear Solutions', 'Ply Coef|Ply Result|Sim Coef|Sim Result')
ANGLE = pairs('Degrees|Radians|Gradians|Rectangular to Polar|Polar to Rectangular|Degs Mins Secs|Decimal to Sexagesimal',
    '\x9c (Degrees)|\xac (Radians)|\xbc (Gradians)|Pol(,)|Rec(,)|\x8c|\xe6\x9eDMS')
DIST = pairs('Normal Cumulative Dist|Inverse Normal Cumul Dist|Binomial Probability|Binomial Cumulative Dist|Inverse Binomial Cumulative Dist|'
    'Poisson Probability|Poisson Cumulative Dist|Inverse Poisson Cumul Dist|t Probability Density|t Cumulative Distribution|Inverse t Cumulative Dist|'
    '\xe6V\xe5\xc2 Probability Density|\xe6V\xe5\xc2 Cumulative Distribution|Inverse \xe6V\xe5\xc2 Cumulative Dist|'
    'Geometric Probability|Geometric Cumulative Dist|Inverse Geometric Cumul Dist|Hypergeometric Probability|Hypergeometric Cumul Dist|'
    'Inverse Hypergeo Cumul Dist|F Probability Density|F Cumulative Distribution|Inverse F Cumulative Dist',
    'NormCD(,)|InvNormCD()|BinomialPD(,)|BinomialCD(,)|InvBinomialCD(,,)|PoissonPD(,)|PoissonCD(,)|InvPoissonCD(,)|tPD(,)|tCD(,,)|InvTCD(,)|'
    'ChiPD(,)|ChiCD(,,)|InvChiCD(,)|GeoPD(,)|GeoCD(,)|InvGeoCD(,)|HypergeoPD(,,,)|HypergeoCD(,,,)|InvHypergeoCD(,,,)|FPD(,,)|FCD(,,,)|InvFCD(,,)')
# the Inverse Binomial row's name in the OS is longer than its All label's list
STATS = pairs('{}|List|Dimensions|Fill List|Generate Sequence|Minimum|Maximum|Mean|Median|Combine Lists|Sum of List Elements|List Product|'
    'Cumulative Frequency|Data Percentages|List Data Diff|Estimated x-Data|Estimated y-Data|Sample Standard Deviation|'
    'Population Standard Deviation|Unbiased Variance|Population Variance|List to Matrix|Matrix to List',
    '{}|List|Dim()|Fill(,)|Seq(,,,,)|Min()|Max()|Mean()|Median()|Augment(,)|Sum()|Prod()|Cuml()|Percent()|\xe5CList|\xcb|\xcc|StdDev()|'
    'StdDev_\xe6Q()|Variance()|Variance_\xe6Q\xe5\xc2()|List\xe6\x91Mat()|Mat\xe6\x91List(,)')
ENG = pairs('Milli|Micro|Nano|Pico|Femto|Kilo|Mega|Giga|Tera|Peta|Exa',
    '|'.join(chr(c) + ' (Engineer Symbol)' for c in (5, 4, 3, 2, 1, 6, 7, 8, 9, 10, 11)))

def unit(s):
    return plain(s.replace('\xe5\xa7', '\xe6\xaa'))

UNITS = [
    ('Length', unit('[fm]|[\xe5\x06]|[\xe6Km]|[mm]|[cm]|[m]|[km]|[AU]|[l.y.]|[pc]|[Mil]|[in]|[ft]|[yd]|[fath]|[rd]|[mile]|[n mile]')),
    ('Area', unit('[cm\xe5\xc2]|[m\xe5\xc2]|[ha]|[km\xe5\xc2]|[in\xe5\xc2]|[ft\xe5\xc2]|[yd\xe5\xc2]|[acre]|[mile\xe5\xc2]')),
    ('Volume', unit('[cm\xe5\xc3]|[mL]|[L]|[m\xe5\xc3]|[in\xe5\xc3]|[ft\xe5\xc3]|[fl_oz(UK)]|[fl_oz(US)]|[gal(US)]|[gal(UK)]|[pt]|[qt]|[tsp]|[tbsp]|[cup]')),
    ('Time', unit('[ns]|[\xe6Ks]|[ms]|[s]|[min]|[h]|[day]|[week]|[yr]|[s-yr]|[t-yr]')),
    ('Temperature', unit('[\x9cC]|[K]|[\x9cF]|[\x9cR]')),
    ('Velocity', unit('[m/s]|[km/h]|[knot]|[ft/s]|[mile/h]')),
    ('Mass', unit('[u]|[mg]|[g]|[kg]|[mton]|[oz]|[lb]|[slug]|[ton(short)]|[ton(long)]')),
    ('Force', unit('[N]|[lbf]|[tonf]|[dyne]|[kgf]')),
    ('Pressure', unit('[Pa]|[kPa]|[mmH\xe5\xd2O]|[mmHg]|[atm]|[inH\xe5\xd2O]|[inHg]|[lbf/in\xe5\xc2]|[bar]|[kgf/cm\xe5\xc2]')),
    ('Energy', unit('[eV]|[J]|[cal\xe7t\xe7h]|[cal\xe5\xd1\xe5\xd5]|[cal\xe7I\xe7T]|[kcal\xe7t\xe7h]|[kcal\xe5\xd1\xe5\xd5]|[kcal\xe7I\xe7T]|[l-atm]|[kW\xe6\xaah]|[ft\xe6\xaalbf]|[Btu]|[erg]|[kgf\xe6\xaam]')),
    ('Power', unit('[W]|[cal\xe7t\xe7h/s]|[hp]|[ft\xe6\xaalbf/s]|[Btu/min]')),
]

# A menu is (title, [(row name or None, All label or submenu)])
def sub(title, items):
    return (title, (title, items))

TREE_VAR = sub('Variable Data', [
    sub('Statistics', [sub('X', STAT_X), sub('Y', STAT_Y), sub('Graph', STAT_G), sub('Point Coordinates', STAT_P),
                       sub('Input', STAT_I), sub('Result', [sub('Test', TEST), sub('Confidence Interval', CONF)])]),
    sub('Distribution', VDIST), sub('Table', VTABLE), sub('Recursion', VREC), sub('Equation', VEQ)])
TREE_UNITS = sub('Unit Conversions', [(None, '\xe6\x9e')] + [sub(n, l) for n, l in UNITS])

# Calculate's list (and every app's that has the Catalog): History first, All last
ROOT = [('History (Pin \xe6\xea)', 'HISTORY'), sub('Function Analysis', FUNC), sub('Probability', PROB), sub('Numeric Calc', NUM),
        sub('Vector', VECTOR), sub('Matrix', MATRIX), sub('Complex Number', COMPLEX), sub('Hyperbolic Calc', HYPER), TREE_VAR,
        TREE_UNITS, sub('Angle/Coord/Sexa', ANGLE), sub('Distribution', DIST), sub('Statistics', STATS),
        sub('Engineer Symbol', ENG), ('All', 'ALL')]
RECURSION = sub('Recursion', [('n', 'n (Recursion)')] + plain('u\xe5\xde|v\xe5\xde|w\xe5\xde|u\xe5\xde\xe5\xdb\xe5\xce|'
    'v\xe5\xde\xe5\xdb\xe5\xce|w\xe5\xde\xe5\xdb\xe5\xce'))
SHEET = sub('Spreadsheet', plain('$|:|CellIf(,,)|CellMin()|CellMax()|CellMean()|CellMedian()|CellSum()|CellProd()|=|\x11|>|<|\x12|\x10'))
BASEN = [sub('Logic Operation', plain('Neg()|Not()@|and|or|xor|xnor')),
         sub('Base Prefix', plain('d|h|b|o')), sub('Hex Value', plain('\x1a|\x1b|\x1c@|\x1d|\x1e|\x1f'))]

# ------------------------------------------------------------------------------
labels = []                     # (bytes, window, offset)
index = {}                      # bytes -> item
own = bytearray()

def os_find(s, windows=WINDOWS):
    for w, base in enumerate(windows):
        a = base - BASE
        i = D.find(b'\0' + s + b'\0', a - 1, a + 0x10000)
        if i >= 0 and i + 1 - a < 0x10000:
            return w, i + 1 - a
    return None

def own_add(s):
    at = own.find(s + b'\0')
    if at >= 0 and (at == 0 or own[at - 1] == 0):
        return at
    at = len(own)
    own.extend(s + b'\0')
    return at

def action(s):
    t = s.decode('latin1')
    if t in TOKENS:
        return ACT['TOKEN'] + TOKENS.index(t)
    return ACT[SPECIAL.get(t, 'TEXT')]

def add_item(s, win=None, act=None):
    if win is None:
        f = os_find(s)
        if f is None:                   # not in these windows: our own copy
            print('own copy of', s)
            win, off = OWN, own_add(s)
        else:
            win, off = f
    else:
        off = own_add(s)
    labels.append((win, off, action(s) if act is None else act))
    return len(labels) - 1

letter_start = []
for lst in ALL:
    letter_start.append(len(labels))
    for s in lst:
        i = add_item(s)
        index.setdefault(s, i)
letter_start.append(len(labels))
for s in EXTRA:
    if s not in index:
        index[s] = add_item(s)
# Base-N's own "Not()" and hex "C" are their own items (the same bytes mean
# something else in Calculate's lists)
for s in (b'Not()', b'\x1c'):
    index[s + b'@'] = add_item(s)

alg_first = len(labels)
alg_item = {}
for lab, name, before in ALGEBRA:
    alg_item[lab] = add_item(B(lab), OWN, ACT['PLAIN'])
alg_before = []
for lab, name, before in ALGEBRA:
    letter = ord(lab[0].upper()) - 65
    if before:
        at = next(i for i in range(letter_start[letter], letter_start[letter + 1])
                  if B(before) == ALL[letter][i - letter_start[letter]])
    else:
        at = letter_start[letter + 1]
    alg_before.append((letter, at))

menus = []                      # (title, rows[(name, ref)])
SUB = 0x8000

def name_ref(s):
    if s is None:
        return 0
    f = os_find(B(s), WINDOWS[:1])
    if f and f[1] < 0x8000:
        return f[1]
    return 0x8000 | own_add(B(s))

def add_menu(title, items):
    me = len(menus)
    menus.append(None)
    out = []
    for name, what in items:
        if what == 'HISTORY':
            out.append((name_ref(name), 0xffff))
        elif what == 'ALL':
            out.append((name_ref(name), 0xfffe))
        elif isinstance(what, tuple):
            out.append((name_ref(name), SUB | add_menu(*what)))
        else:
            s = B(what)
            if s not in index:
                sys.exit('no item %r' % s)
            out.append((name_ref(name), index[s]))
    menus[me] = (name_ref(title), out)
    return me

m_root = add_menu('Catalog', ROOT)
m_alg = len(menus)
menus.append((name_ref('Algebra'), [(name_ref(next(n for l, n, b in ALGEBRA if l == lab)), alg_item[lab]) for lab in ALG_ORDER]
              + [(name_ref(n), index[B(s)]) for n, s in ALG_SIGNS]))
m_calc = len(menus)
menus.append((name_ref('Calculus'), [(name_ref(next(n for l, n, b in ALGEBRA if l == lab)), alg_item[lab]) for lab in CALC_ORDER]))
m_rec = add_menu(*RECURSION[1])
m_sheet = add_menu(*SHEET[1])
m_basen = add_menu('Catalog', BASEN)

entries = []
table = [None] * len(menus)
named = 0
# the menus with names of their own come first: only their rows store one
for want_names in (True, False):
    for m, (title, rows_) in enumerate(menus):
        if any(n for n, r in rows_) == want_names:
            table[m] = (title, len(entries), len(rows_))
            entries.extend(rows_)
    if want_names:
        named = len(entries)

def arr(vals, fmt, per=14):
    out = []
    for i in range(0, len(vals), per):
        out.append('    ' + ' '.join(fmt % v + ',' for v in vals[i:i + per]))
    return '\n'.join(out)

# the command help, as catalog.c reads it
for lab, name, before in ALGEBRA:
    assert lab[:-2] in HELP, 'no HELP for ' + lab
help_rows = [(alg_item[n + '()'], s, k) for n, (s, k) in HELP.items()] + [(index[B(l)], s, k) for l, (s, k) in OSHELP.items()]
help_rows.sort()
for it, s, k in help_rows:
    for a in filter(None, s.split(',')):
        assert a == '*' or (len(a.split(':')) >= 2 and a.split(':')[1] in 'eqsnvpclmx' and len(a.split(':', 2)[-1]) <= 60), a
help_text = bytearray()
help_off = []
for it, s, k in help_rows:
    help_off.append(len(help_text))
    help_text.extend(B(s) + b'\0' + B(k) + b'\0')
# NOV0FIX2: items kept in the Catalog's lists but out of the search (SHIFT CATALOG): unit conversions,
# two-way ANOVA and regression / equation result variables, Degs Mins Secs, and the commands whose
# setup screen the search lists instead (Show That, Expansions, Numerical Methods) or Further Maths only
def walk(items):
    for name, what in items:
        if isinstance(what, tuple):
            yield from walk(what[1])
        elif what not in ('HISTORY', 'ALL'):
            yield index[B(what)]
nosearch = set(walk(TREE_UNITS[1][1]))
nosearch |= {index[B(s)] for s in ('pa|Fa|Adf|SSa|MSa|pb|Fb|Bdf|SSb|MSb|pab|Fab|ABdf|SSab|MSab|Edf|SSe|MSe|'
                                  'a (Regression)|b (Regression)|c (Regression)|d (Regression)|e (Regression)|'
                                  'Ply Coef|Ply Result|Sim Coef|Sim Result|\x8c').split('|')}
nosearch |= {alg_item[s + '()'] for s in 'showthat binomial smallangle signchange fixedpt trap newton series binterm'.split()}   # NOV1FIX2: binterm: Binomial Expansion's Term in x^k
# NOV1FIX3: the By Parts / By Substitution screens answer "integral"; their commands stay typeable, unlisted
nosearch |= {alg_item[s + '()'] for s in 'intsub intparts intform'.split()}
nosearch |= {alg_item['trigsolve()']}   # NOV3FIX1: Equation > Trig Solve is the search result for solve/trig/interval (the command stays typable)
nosearch_bits = [sum(1 << b for b in range(8) if 8 * i + b in nosearch) for i in range((len(labels) + 7) // 8)]
help_c = ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\%03o' % c for c in help_text)
own_c = ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\%03o' % c for c in own)
h = ['/* Generated by tools/mkcatalog.py from the lists of the real OS 02.20: do not edit. */',
     '#pragma once', '#include <stdint.h>', '',
     '#define CAT_ITEMS %d' % len(labels),
     '#define CAT_ALG_FIRST %d' % alg_first,
     '#define CAT_SUB 0x8000      /* ref: a menu */',
     '#define CAT_HISTORY 0xffff', '#define CAT_ALL 0xfffe',
     'enum { CM_ROOT = %d, CM_ALGEBRA = %d, CM_CALCULUS = %d, CM_RECURSION = %d, CM_SHEET = %d, CM_BASEN = %d };' % (m_root, m_alg, m_calc, m_rec, m_sheet, m_basen),
     'static uint32_t const cat_windows[3] = { %s };' % ', '.join('0x%08x' % w for w in WINDOWS),
     '/* each item: its All label (offset in a window), and window | action << 2 */',
     'static uint16_t const cat_off[CAT_ITEMS] = {', arr([o for w, o, a in labels], '0x%04x', 12), '};',
     'static uint8_t const cat_info[CAT_ITEMS] = {', arr([w | a << 2 for w, o, a in labels], '%3d', 20), '};',
     '/* All: the items of list A .. Z and Symbol */',
     'static uint16_t const cat_letter[28] = {', arr(letter_start, '%d'), '};',
     '/* CG100+\'s items in All: letter, and the item each goes in front of */',
     'static uint16_t const cat_alg_at[%d][2] = {' % len(ALGEBRA), arr(alg_before, '{ %d, %d }', 6), '};',
     'typedef struct { uint16_t title, first; uint8_t n; } cat_menu_t;',
     'static cat_menu_t const cat_menus[%d] = {' % len(table), arr(table, '{ 0x%04x, %d, %d }', 5), '};',
     '/* a menu row: what it is, and (the first CAT_NAMED rows) its name (0: show',
     '   the item\'s label; 0x8000: in cat_own) */',
     '#define CAT_NAMED %d' % named,
     'static uint16_t const cat_refs[%d] = {' % len(entries), arr([r for n, r in entries], '0x%04x', 12), '};',
     'static uint16_t const cat_names[CAT_NAMED] = {', arr([n for n, r in entries[:named]], '0x%04x', 12), '};',
     'static char const cat_own[] = "%s";' % own_c,
     '/* command help (HELP and OSHELP): the item, and where its "arguments\\0keywords\\0" start in cat_help_text */',
     '#define CAT_HELP_N %d' % len(help_rows),
     'static uint16_t const cat_help_item[CAT_HELP_N] = {', arr([r[0] for r in help_rows], '%d'), '};',
     'static uint16_t const cat_help_off[CAT_HELP_N] = {', arr(help_off, '%d'), '};',
     'static char const cat_help_text[] = "%s";' % help_c,
     '/* NOV0FIX2: bit i: item i is not in the search */',
     'static uint8_t const cat_nosearch[%d] = {' % len(nosearch_bits), arr(nosearch_bits, '0x%02x', 16), '};', '']
open(os.path.join(HERE, '..', 'src', 'catalog_data.h'), 'w').write('\n'.join(h))
size = 3 * len(labels) + 56 + 6 * len(table) + 2 * (len(entries) + named) + len(own)
print('%d items, %d menus, %d rows, %d own bytes: about %d bytes of tables' % (len(labels), len(table), len(entries), len(own), size))
