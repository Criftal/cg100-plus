#!/usr/bin/env python3
"""Free Body (src/x_freebody.c): the engine, from the host harness.
    fbtest.py [-v] [--update]
1. Builds tests/fbtest.c with the sanitizers and runs every problem below.
2. Each answer is compared with its own SymPy value (worked by hand or by
   SymPy's solve from the equilibrium equations written out here), at random
   values of the letters. Sentences (verdicts, angles) must appear as given.
3. The whole output (every Working line) must equal fbtest_expected.txt
   (--update after reading the new lines).
4. Screens: every Free Body screen from the simulator against
   fbtest_screens.txt (a hash of each; the real OS has no such screens, so
   they were checked by eye). -v saves them in out/fb/; after a change look
   at those, then --update. With the extras off (SIM_VANILLA) it cannot be
   reached. --engine: 1-3 only. Run without SIM_VANILLA.
   --fuzz: instead, 3000 random problems (half of them with wrong point and
   force numbers and broken texts) through the sanitizer build: no crash.
   --keys: instead, 400 random key sequences on the screens with a sanitizer
   build of the simulator (built to /tmp, then the usual one is rebuilt)."""
import os, random, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = HERE + '/../src'
VERBOSE, UPDATE = '-v' in sys.argv, '--update' in sys.argv
sys.path.insert(0, os.path.expanduser('~/dev/cg100/venv/lib/python3.12/site-packages'))
try:
    import sympy as sp
except ImportError:
    py = os.path.expanduser('~/dev/cg100/venv/bin/python3')
    if os.path.exists(py) and sys.executable != py:
        os.execv(py, [py] + sys.argv)
    raise

TH = 'theta'
# name, the problem (harness lines), answers {unknown: SymPy text}, sentences that must appear
CASES = [
 ('rod hinged at a wall, string at 30 deg: hinge reaction', '''
P A xy 0 0
P B xy 4 0
P G xy 2 0
F dir G 3 0 0 5G - - -
F dir B 2 0 1 T 30 - -
F comp A - 0 0 X Y - -
E MOM A 0 -
E H - 0 -
E V - 0 -
E TOTAL 2 0 -
S''', {'T': '5*G', 'X': '5*sqrt(3)*G/2', 'Y': '5*G/2', 'Total force': '5*G'},
  ['1. M(A): T sin 30°×4=5G×2', '3. R(↑): T sin 30°+Y=5G', '30° to horizontal', 'up and to the right', 'T=5G =49']),
 ('ladder, smooth wall, rough ground: least mu', '''
P A xy 0 0
P B polar A 2A theta
P G polar A A theta
F dir G 3 0 0 W - - -
F dir A 1 0 2 R - F -
F dir B 2 0 0 N - - -
E MOM A 0 -
E V - 0 -
E H - 0 -
G 0
S''', {'R': 'W', 'F': 'W/(2*tan(theta))', 'N': 'W/(2*tan(theta))', 'F≤μR: μ≥': '1/(2*tan(theta))'},
  ['1. M(A): N×2A sin θ=W×A cos θ', '2. R(↑): R=W', '3. R(→): F=N']),
 ('y421 jun19 Q13a step-ladder: two bodies, moments on each, show T', '''
P A xy 0 4Acos(theta)
P B xy -4Asin(theta) 0
P C xy 4Asin(theta) 0
P D on A B A
P E on A C A
P M on A B 2A
P F on B A X
F dir M 3 0 0 W - - -
F dir F 3 0 0 4W - - -
F dir B 1 0 0 R - - -
F dir C 1 1 0 S - - -
F toward D E 2 0 T - - -
F comp A - 2 0 X Y - -
E MOM A 1 -
E MOM A 0 -
E V - 2 -
E SHOW - 0 T=W(1+2X/A)tan(theta)
U T R S
G 0
S''', {'T': 'W*(1+2*X/A)*tan(theta)', 'S': 'W*(A+2*X)/(4*A)', 'R': '5*W-W*(A+2*X)/(4*A)'},
  ['1. Body 2 M(A): S×4A sin θ=T×A cos θ', '2. Body 1 M(A): W×2A sin θ+4W×(4A-X) sin θ+T×A cos θ=R×4A sin θ',
   '3. R(↑): R+S=W+4W', 'As printed:']),
 ('rod hinged at a wall, string to a point on the wall', '''
P A xy 0 0
P B xy 2 0
P G xy 1 0
P C xy 0 1.5
F dir G 3 0 0 40 - - -
F toward B C 0 0 T - - -
F comp A - 0 0 X Y - -
E MOM A 0 -
E H - 0 -
E V - 0 -
E TOTAL 2 0 -
S''', {'T': 'Rational(100,3)', 'X': 'Rational(80,3)', 'Y': '20', 'Total force': 'Rational(100,3)'},
  ['1. M(A): T(3/5)×2=40', '36.87° to horizontal', 'up and to the right']),
 ('block pushed at the top: slide or topple (numbers)', '''
P A xy 0 0
P G xy -1 2
P Q xy -2 4
F dir G 3 0 0 20 - - -
F dir Q 0 0 0 P - - -
F dir A 1 0 0 R - F 0.4
E MOM A 0 -
E H - 0 -
E V - 0 -
E SLIDE 2 0 -
U P R F
S''', {'P': '5', 'R': '20', 'F': '5'},
  ['1. M(A): 20=P×4', 'About to topple: F=5, μR=8', 'F<μR: topples first']),
 ('block pushed at height H: slide or topple (letters)', '''
P A xy 0 0
P G xy -B C
P Q xy -2B H
F dir G 3 0 0 W - - -
F dir Q 0 0 0 P - - -
F dir A 1 0 0 R - F -
E MOM A 0 -
E H - 0 -
E V - 0 -
E SLIDE 2 0 -
U P R F
S''', {'P': 'W*B/H', 'R': 'W', 'F': 'W*B/H', 'It topples first if μ>': 'B/H'},
  ['1. M(A): W×B=P×H']),
 ('beam on two supports, letters', '''
P A xy 0 0
P B xy L 0
P G xy L/2 0
P C xy X 0
F dir G 3 0 0 W - - -
F dir C 3 0 0 2W - - -
F dir A 1 0 0 R - - -
F dir B 1 0 0 S - - -
E MOM A 0 -
E V - 0 -
S''', {'S': 'W/2+2*W*X/L', 'R': '5*W/2-2*W*X/L'},
  ['1. M(A): S×L=W×L/2+2W×X', '2. R(↑): R+S=W+2W']),
 ('lamina on three supports (plan view)', '''
P A xy 0 0
P B xy 4 0
P C xy 2 2
P G xy 2 1
F out G 1 0 0 W - - -
F out A 0 0 0 P - - -
F out B 0 0 0 Q - - -
F out C 0 0 0 S - - -
E MOMX A 0 -
E MOMY A 0 -
E V - 0 -
U P Q S
S''', {'S': 'W/2', 'Q': 'W/4', 'P': 'W/4'},
  ['1. M(Ax): S×2=W', '2. M(Ay): Q×4+S×2=W×2', '3. R(↑): P+Q+S=W']),
 ('a couple balancing two forces', '''
P A xy 0 0
P B xy 3 0
F dir A 1 0 0 5 - - -
F dir B 3 0 0 5 - - -
F couple A - 0 0 C - - -
E MOM A 0 -
S''', {'C': '15'}, ['1. M(A): C=5×3', 'Couple: 15 anticlockwise']),
 ('y421 jun19 Q1: three forces form a couple: k, then its size and sense', '''
P O xy 0 0
P P xy 3 0
P Q xy 0 4
F comp O - 0 0 -4 0 - -
F comp P - 0 0 1 2 - -
F comp Q - 0 0 K -2 - -
E H - 0 -
E MSUM O 0 -
S''', {'K': '3', 'M(O)': '-6'}, ['1. R(→): 1+K=4', 'M(O)=2×3-K×4', 'Couple: 6 clockwise']),
 ('y421 jun23 Q11a prism against a wall, friction at both: show P', '''
P A xy 0 0
P B xy 3sin(theta) 3cos(theta)
P C xy -12cos(theta) 12sin(theta)
P G xy sin(theta)-4cos(theta) cos(theta)+4sin(theta)
F dir G 3 0 0 15 - - -
F dir B 2 0 0 P - - -
F dir A 1 0 2 R - F 1/2
F dir C 0 0 2 N - S 1/2
E H - 0 -
E V - 0 -
E FRIC 2 0 -
E FRIC 3 0 -
E MOM A 0 -
E SHOW - 0 P=(40cos(theta)+95sin(theta))/(16sin(theta)-13cos(theta))
E COND - 0 P
U P R F N S
S''', {'P': '(40*cos(theta)+95*sin(theta))/(16*sin(theta)-13*cos(theta))', 'where tan θ': 'Rational(13,16)'},
  ['1. R(→): F+N=P', '2. R(↑): R=15+S', '3. F=R/2', '4. S=N/2', 'As printed:', 'P≥0: θ>39.094°']),
 ('y431 Nov20 Q5c rod held by a force at theta to the vertical, limiting: theta', '''
P A xy 0 0
P B polar A 2A 60
P D polar A A 60
P C polar A 6A/5 60
F dir D 3 0 0 3MG - - -
F dir B 3 0 0 MG - - -
F dir C 1 0 0 T theta - -
F dir A 1 0 2 R - F 3/4
E MOM A 0 -
E H - 0 -
E V - 0 -
E FRIC 3 0 -
G 0
S''', {'tan θ': '(Rational(3,4))/(18*sqrt(3)-25)'},
  ['2. R(→): F=T sin θ', '3. R(↑): T cos θ+R=3GM+GM', '4. F=3R/4', 'θ=6.923°']),
 ('y431 Nov21 Q2 ladder with the contact forces given: W, mu, theta', '''
P A xy 0 0
P B polar A 2A theta
P D polar A A theta
F dir D 3 0 0 W - - -
F dir A 1 0 2 R - F -
F dir B 2 0 0 20 - - -
E H - 0 -
E TOTAL 1 0 70
E V - 0 -
E FRIC 1 0 -
E MOM A 0 -
S''', {'F': '20', 'R': '30*sqrt(5)', 'W': '30*sqrt(5)', 'μ': '2*sqrt(5)/15', 'tan θ': '3*sqrt(5)/4'},
  ['1. R(→): F=20', '2. R²+F²=70²', '3. R(↑): R=W', '4. F=μR', '5. M(A): 20×2A sin θ=W×A cos θ', 'θ=59.193°']),
 ('block on a rough slope held by P, about to slide down', '''
P O xy 0 0
F dir O 3 0 0 5G - - -
F dir O 0 0 0 P 30 - -
F dir O 1 0 2 R 30 F 0.2
E PERP - 0 30
E ALONG - 0 30
E FRIC 2 0 -
S''', {'R': '5*G*sqrt(3)/2', 'F': 'G*sqrt(3)/2', 'P': '5*G/2-G*sqrt(3)/2'},
  ['1. R(perp): R=5G cos 30°', '2. R(along): P+F=5G sin 30°', '3. F=R/5']),
 ('rod on a smooth peg, rough ground: least mu', '''
P A xy 0 0
P B polar A 4 30
P G polar A 2 30
P C polar A 3 30
F dir G 3 0 0 W - - -
F perp C B 0 0 N - - -
F dir A 1 0 2 R - F -
E MOM A 0 -
E H - 0 -
E V - 0 -
G 0
S''', {'N': 'sqrt(3)*W/3', 'F': 'sqrt(3)*W/6', 'R': 'W/2', 'F≤μR: μ≥': 'sqrt(3)/3'},
  ['1. M(A): N×3=W×2 cos 30°', '2. R(→): F=N sin 30°', '3. R(↑): N cos 30°+R=W']),
 ('smooth ring: the same tension both sides', '''
P O xy 0 0
F dir O 3 0 0 W - - -
F dir O 1 0 0 T 30 - -
F dir O 1 0 1 T 60 - -
F dir O 2 0 0 P - - -
E V - 0 -
E H - 0 -
U T P
S''', {'T': '(sqrt(3)-1)*W', 'P': '(2-sqrt(3))*W'},
  ['1. R(↑): T cos 30°+T cos 60°=W', '2. R(→): T sin 60°=T sin 30°+P']),
 ('plank on two supports: range of x from R >= 0', '''
P A xy 0 0
P C xy 1 0
P D xy 4 0
P G xy 3 0
P Q xy X 0
F dir G 3 0 0 100 - - -
F dir Q 3 0 0 300 - - -
F dir C 1 0 0 R - - -
F dir D 1 0 0 S - - -
E MOM D 0 -
E MOM C 0 -
E COND - 0 R
E COND - 0 S
S''', {'R': '(1300-300*X)/3', 'S': '(300*X-100)/3'},
  ['R≥0: X≤13/3', 'S≥0: X≥1/3']),
 ('block pushed along a rough floor: does it slide', '''
P O xy 0 0
F dir O 3 0 0 30 - - -
F dir O 0 0 0 10 - - -
F dir O 1 0 0 R - F 0.4
E H - 0 -
E V - 0 -
S''', {'R': '30', 'F': '10'}, ['F=10, μR=12', 'F≤μR: does not slide']),
 ('y421 jun25: rod at 50 deg held by a string at right angles to it: tension, total contact force', '''
P A xy 0 0
P B polar A 4 50
P G polar A 2 50
F dir G 3 0 0 3G - - -
F perp B A 0 1 T - - -
F dir A 1 0 2 R - F -
E MOM A 0 -
E H - 0 -
E V - 0 -
E TOTAL 2 0 -
S''', {'T': '3*G*cos(50*pi/180)/2', 'F': '3*G*cos(50*pi/180)*sin(50*pi/180)/2', 'R': '3*G-3*G*cos(50*pi/180)**2/2',
        'Total force': 'sqrt((3*G*cos(50*pi/180)*sin(50*pi/180)/2)**2+(3*G-3*G*cos(50*pi/180)**2/2)**2)'},
  ['1. M(A): T×4=3G×2 cos 50°', '2. R(→): F=T sin 50°', '3. R(↑): T cos 50°+R=3G']),
 ('y421 jun24: rod on a smooth peg 1.5 m up, at 25 deg: peg force and the range of mu', '''
P A xy 0 0
P B polar A 4 25
P G polar A 2 25
P C polar A 1.5/sin(25) 25
F dir G 3 0 0 3G - - -
F perp C B 0 0 N - - -
F dir A 1 0 2 R - F -
E MOM A 0 -
E H - 0 -
E V - 0 -
S''', {'N': '3*G*2*cos(25*pi/180)*sin(25*pi/180)/1.5', 'F≤μR: μ≥': '(4*G*cos(25*pi/180)*sin(25*pi/180)**2)/(3*G-4*G*cos(25*pi/180)**2*sin(25*pi/180))'},
  ['1. M(A): N×3/(2sin 25°)=3G×2 cos 25°']),
 ('y431 jun24 Q6a: three forces form a couple of 42 clockwise: x', '''
P A xy 0 0
P B xy 6 0
P C xy 6-x 0
F dir A 3 0 0 15 - - -
F dir B 3 0 0 15 - - -
F dir C 1 0 0 30 - - -
E MSUM A 0 -42
S''', {'x': 'Rational(22,5)'}, ['1. M(A)=30×(6-x)-15×6=-42']),
 ('y421 nov20: forces at A, B and F at O form a couple: F, then the couple that balances', '''
P O xy 0 0
P A xy 2 3
P B xy -2 1
F comp A - 0 0 2 1 - -
F comp B - 0 0 -3 2 - -
F comp O - 0 0 X Y - -
F couple O - 0 0 C - - -
E H - 0 -
E V - 0 -
E MOM O 0 -
E TOTAL 2 0 -
S''', {'X': '1', 'Y': '-3', 'C': '5', 'Total force': 'sqrt(10)'},
  ['Couple: 5 anticlockwise', '71.565° to horizontal', 'down and to the right']),
 ('y421 nov20 Q9: rod hinged to a bar, string to a ring on the bar: tension, then mu at 2.4a', '''
P A xy 0 0
P B xy 1.2A -1.6A
P G xy 0.6A -0.8A
P C xy 2.4A 0
F dir G 3 0 0 8W - - -
F toward B C 2 0 T - - -
F comp A - 0 0 X Y - -
F dir C 3 1 0 W - - -
F dir C 1 1 2 R - F -
E MOM A 0 -
E H - 1 -
E V - 1 -
E FRIC 4 0 -
G 0
S''', {'T': '5*W/2', 'R': '3*W', 'F': '3*W/2', 'μ': 'Rational(1,2)'},
  ['2. Body 2 R(→): F=T(3/5)', '3. Body 2 R(↑): R=T(4/5)+W', '4. F=μR']),
 ('y421 nov20 Q9a: the same with theta: tension, least mu', '''
P A xy 0 0
P B xy 2Acos(theta) -2Asin(theta)
P G xy Acos(theta) -Asin(theta)
P C xy 4Acos(theta) 0
F dir G 3 0 0 8W - - -
F toward B C 2 0 T - - -
F comp A - 0 0 X Y - -
F dir C 3 1 0 W - - -
F dir C 1 1 2 R - F -
E MOM A 0 -
E H - 1 -
E V - 1 -
G 0
S''', {'T': '2*W/sin(theta)', 'R': '3*W', 'F': '2*W/tan(theta)', 'F≤μR: μ≥': '2/(3*tan(theta))'},
  ['1. Body 1 M(A): T sin θ×2A cos θ+T cos θ×2A sin θ=8W×A cos θ']),
 ('y431 jun22 Q4b, c: beam on smooth ground and wall with a rope: show the moments equation, then x at T=720', '''
P A xy 3 0
P B xy 0 4
P M on A B 2.5
P Q on A B x
P C on B A 3.2
P D xy 0 2
F dir M 3 0 0 6G - - -
F dir Q 3 0 0 75G - - -
F dir A 1 0 0 R - - -
F dir B 0 0 0 N - - -
F toward C D 0 0 T - - -
E MOM B 0 -
E SHOW - 0 25R+3675x-16T=19110
E V - 0 -
E TYPED - 0 T=720
S''', {'x': '4.3061224489795915', 'R': '592.2', 'T': '720'},
  ['1. M(B): R×3+T(7/25)×48/25=6G×3/2+75G×(3-3x/5)+T(24/25)×64/25', 'As printed: 25R+3675x-16T=19110']),
 ('y431 jun24 Q6c: beam on a step and a floor, the same mu at both, limiting: show the quadratic, mu', '''
P B xy 0 0
P A polar B 6 120
P C polar B 4.5 120
P G polar B sqrt(3) 120
F dir G 3 0 0 W - - -
F perp C A 0 1 N - S U
F dir B 1 0 0 R - F U
E MOM B 0 -
E H - 0 -
E V - 0 -
E FRIC 1 0 -
E FRIC 2 0 -
E SHOW - 0 U^2-6U+1=0
G 0
S''', {'U': '3-2*sqrt(2)', 'N': 'sqrt(3)*W/9'},
  ['1. M(B): W×√3 cos 60°=N×9/2', '2. R(→): N sin 60°=S cos 60°+F', '3. R(↑): N cos 60°+S sin 60°+R=W', 'As printed: ']),
 ('y421 jun22: square lamina on two smooth planes kept by a couple: N at B, theta', '''
P A xy 0 0
P B polar A A theta
P G xy A(cos(theta)-sin(theta))/2 A(sin(theta)+cos(theta))/2
F dir G 3 0 0 W - - -
F dir A 1 0 1 P 30 - -
F dir B 1 0 0 Q 60 - -
F couple A - 0 0 -AW/8 - - -
E H - 0 -
E V - 0 -
E MOM A 0 -
E SHOW - 0 2(sqrt(3)+2)sin(theta)-2cos(theta)=1
G 0
S''', {'P': 'sqrt(3)*W/2', 'Q': 'W/2'},
  ['1. R(→): P sin 30°=Q sin 60°', '2. R(↑): P cos 30°+Q cos 60°=W', 'θ=22.435°', 'As printed: ']),
 ('y431 jun19 Q6d: cylinder on a plane tilted until it moves: topple or slide', '''
P A xy 0 0
P G xy 5 12
F dir G 3 0 1 5G theta - -
F dir A 1 0 2 R - F 0.3
E MOM A 0 -
E H - 0 -
E V - 0 -
E SLIDE 1 0 -
S''', {'tan θ': 'Rational(5,12)'},
  ['1. M(A): 5G sin θ×12=5G cos θ×5', 'θ=22.62°', 'F>μR: slides first']),
 ('A-frame: two rods hinged at the top, string between the midpoints: hinge force', '''
P A xy 0 2Acos(theta)
P B xy -2Asin(theta) 0
P C xy 2Asin(theta) 0
P M on A B A
P N on A C A
F dir M 3 0 0 W - - -
F dir N 3 1 0 W - - -
F dir B 1 0 0 R - - -
F dir C 1 1 0 S - - -
F toward M N 2 0 T - - -
F comp A - 2 0 X Y - -
E V - 2 -
E MOM A 0 -
E MOM A 1 -
E H - 0 -
E V - 0 -
G 0
S''', {'R': 'W', 'S': 'W', 'T': 'W*tan(theta)', 'X': '-W*tan(theta)', 'Y': '0'},
  ['2. Body 1 M(A): W×A sin θ+T×A cos θ=R×2A sin θ', '4. Body 1 R(→): T+X=0']),
]


# Screens (hashes; each was looked at): keys from the Equation app
IN = 'TOOLS 1 UP EXE '
def PT(x, y): return 'EXE 1 %s EXE %s EXE ' % (x, y)
TH = 'SHIFT 2 '
BEAM = IN + PT('0', '0') + PT('4', '0') + PT('2', '0') + 'DOWN '
BEAM_F = BEAM + 'EXE 1 3 5 ALPHA COMMA EXE ' + 'EXE 2 2 ALPHA DIV EXE 3 3 0 EXE 2 ' + 'EXE 6 1 EXE EXE '
BEAM_E = BEAM_F + 'DOWN EXE 3 1 EXE 1 EXE 2 EXE 8 EXE '
LAD = IN + PT('0', '0') + 'EXE 3 1 2 ALPHA XTT EXE ' + TH + 'EXE ' + 'EXE 3 1 ALPHA XTT EXE ' + TH + 'EXE DOWN '
LAD_F = LAD + 'EXE 1 3 ALPHA 3 EXE ' + 'EXE 3 1 EXE 1 3 EXE EXE ' + 'EXE 2 2 ALPHA 8 EXE 3 EXE '
LAD_E = LAD_F + 'DOWN EXE 3 1 EXE 2 EXE 1 '
STEP_P = (IN + 'TOOLS 4 ' + 'EXE 1 0 EXE 4 ALPHA XTT COS ' + TH + 'RPAR EXE '
          + 'EXE 1 MINUS 4 ALPHA XTT SIN ' + TH + 'RPAR EXE 0 EXE ' + 'EXE 1 4 ALPHA XTT SIN ' + TH + 'RPAR EXE 0 EXE '
          + 'EXE 2 1 2 ALPHA XTT EXE ' + 'EXE 2 1 3 ALPHA XTT EXE ' + 'EXE 2 1 2 2 ALPHA XTT EXE ' + 'EXE 2 2 1 XTT EXE DOWN ')
STEP_F = (STEP_P + 'EXE 1 6 ALPHA 3 EXE 1 ' + 'EXE 1 7 4 ALPHA 3 EXE 1 ' + 'EXE 2 2 ALPHA 6 EXE 2 EXE 1 '
          + 'EXE 2 3 ALPHA MUL EXE 2 EXE 2 ' + 'EXE 4 4 EXE 5 3 DOWN ')
STEP_E = (STEP_F + 'EXE 3 1 2 ' + 'EXE 3 1 1 ' + 'EXE 2 3 '
          + 'EXE UP UP UP EXE ALPHA DIV SHIFT LPAR ALPHA 3 LPAR 1 PLUS FRAC 2 XTT DOWN ALPHA XTT RIGHT RPAR TAN ' + TH + 'RPAR EXE ')
SLOPE = (IN + PT('0', '0') + 'DOWN EXE 1 1 5 ALPHA COMMA EXE ' + 'EXE 2 1 ALPHA 4 EXE 1 3 0 EXE 1 ')
SLOPE_E = SLOPE + 'EXE 3 1 EXE 5 3 0 EXE 1 3 EXE 0 DOT 2 EXE ' + 'DOWN EXE 6 3 0 EXE EXE 5 3 0 EXE EXE 4 '
Q1 = (IN + PT('0', '0') + PT('3', '0') + PT('0', '4') + 'DOWN ' + 'EXE 6 1 MINUS 4 EXE 0 EXE ' + 'EXE 6 2 1 EXE 2 EXE '
      + 'EXE 6 3 ALPHA LPAR EXE MINUS 2 EXE ' + 'DOWN EXE 1 EXE 9 1 EXE ')
N21 = (LAD + 'EXE 1 3 ALPHA 3 EXE ' + 'EXE 3 1 EXE 1 3 EXE EXE ' + 'EXE 2 2 2 0 EXE 3 EXE ' + 'DOWN '
       + 'EXE 1 ' + 'EXE 8 7 0 EXE ' + 'EXE 2 ' + 'EXE 4 ' + 'EXE 3 1 ')
LAM = (IN + PT('0', '0') + PT('4', '0') + PT('2', '2') + PT('2', '1') + 'DOWN ' + 'EXE 8 4 ALPHA 3 EXE 2 '
       + 'EXE 8 1 ALPHA 4 EXE 1 ' + 'EXE 8 2 ALPHA 5 EXE 1 ' + 'EXE 8 3 ALPHA MUL EXE 1 ' + 'DOWN '
       + 'EXE UP UP EXE 1 ' + 'EXE UP EXE 1 ' + 'EXE 2 ')
BLOCK = (IN + PT('0', '0') + PT('MINUS 1', '2') + PT('MINUS 2', '4') + 'DOWN ' + 'EXE 1 2 2 0 EXE ' + 'EXE 2 3 ALPHA 4 EXE 1 EXE '
         + 'EXE 3 1 EXE 1 2 EXE 0 DOT 4 EXE ' + 'DOWN ' + 'EXE 3 1 ' + 'EXE 1 ' + 'EXE 2 ' + 'EXE UP UP UP UP EXE ')
PEG = (IN + PT('0', '0') + 'EXE 3 1 4 EXE 3 0 EXE ' + 'EXE 3 1 2 EXE 3 0 EXE ' + 'EXE 3 1 3 EXE 3 0 EXE ' + 'DOWN '
       + 'EXE 1 3 ALPHA 3 EXE ')
PEG_E = PEG + 'EXE 5 4 EXE 2 1 ' + 'EXE 3 1 EXE 1 3 EXE EXE ' + 'DOWN EXE 3 1 EXE 1 EXE 2 '
SI, CO = 'SIN ' + TH + 'RPAR ', 'COS ' + TH + 'RPAR '
Q11 = (IN + PT('0', '0') + 'EXE 1 3 ' + SI + 'EXE 3 ' + CO + 'EXE ' + 'EXE 1 MINUS 1 2 ' + CO + 'EXE 1 2 ' + SI + 'EXE '
       + 'EXE 1 ' + SI + 'MINUS 4 ' + CO + 'EXE ' + CO + 'PLUS 4 ' + SI + 'EXE DOWN '
       + 'EXE 1 4 1 5 EXE ' + 'EXE 2 2 ALPHA 4 EXE 3 EXE ' + 'EXE 3 1 EXE 1 3 EXE FRAC 1 DOWN 2 EXE '
       + 'EXE 3 3 EXE 2 3 EXE FRAC 1 DOWN 2 EXE DOWN ')
Q11_E = (Q11 + 'EXE 1 EXE 2 EXE 4 1 EXE 4 2 EXE 3 1 ' + 'EXE UP UP UP EXE ALPHA 4 SHIFT LPAR FRAC 4 0 ' + CO + 'PLUS 9 5 ' + SI
         + 'DOWN 1 6 ' + SI + 'MINUS 1 3 ' + CO + 'EXE ')
Q5 = (IN + PT('0', '0') + 'EXE 3 1 2 ALPHA XTT EXE 6 0 EXE ' + 'EXE 3 1 ALPHA XTT EXE 6 0 EXE '
      + 'EXE 3 1 FRAC 6 ALPHA XTT DOWN 5 EXE 6 0 EXE ' + 'DOWN ' + 'EXE 1 3 3 ALPHA 7 ALPHA COMMA EXE ' + 'EXE 1 2 ALPHA 7 ALPHA COMMA EXE '
      + 'EXE 2 4 ALPHA DIV EXE 2 ' + TH + 'EXE 1 ' + 'EXE 3 1 EXE 1 3 EXE FRAC 3 DOWN 4 EXE ' + 'DOWN ' + 'EXE 3 1 EXE 1 EXE 2 EXE 4 ')
J24 = (IN + PT('0', '0') + 'EXE 3 1 4 EXE 2 5 EXE ' + 'EXE 3 1 2 EXE 2 5 EXE ' + 'EXE 3 1 FRAC 1 DOT 5 DOWN SIN 2 5 RPAR EXE 2 5 EXE ' + 'DOWN '
       + 'EXE 1 3 3 ALPHA COMMA EXE ' + 'EXE 5 4 EXE 2 1 ' + 'EXE 3 1 EXE 1 3 EXE EXE ' + 'DOWN EXE 3 1 EXE 1 EXE 2 ')
SCREENS = {
    'j24_eqs': J24,
    'j24_result': J24 + 'NEXTTAB',
    'j24_working_down': J24 + 'NEXTTAB FORMAT DOWN DOWN DOWN DOWN',
    'q11_forces': Q11,
    'q11_which_contact': Q11 + 'EXE 4',
    'q11_eqs': Q11_E,
    'q11_eq_slid': Q11_E + 'UP UP RIGHT RIGHT RIGHT',
    'q11_result': Q11_E + 'NEXTTAB',
    'q11_result_down': Q11_E + 'NEXTTAB DOWN DOWN DOWN DOWN DOWN DOWN',
    'q11_result_right': Q11_E + 'NEXTTAB DOWN RIGHT',
    'q11_diagram': Q11_E + 'TOOLS 1',
    'q11_range_typed': Q11_E + 'EXE 0 ALPHA 4',
    'q11_range_result': Q11_E + 'EXE 0 ALPHA 4 EXE NEXTTAB DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN',
    'q5_points': Q5[:Q5.index('DOWN ')],
    'q5_eqs': Q5,
    'q5_result': Q5 + 'TOOLS 3 NEXTTAB',
    'q5_working_down': Q5 + 'TOOLS 3 NEXTTAB FORMAT DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN',
    'q5_diagram': Q5 + 'TOOLS 1',
    'menu_entry': 'TOOLS 1 UP',
    'empty': IN,
    'empty_execute': IN + 'NEXTTAB',
    'point_kinds_first': IN + 'EXE',
    'point_x': IN + 'EXE 1',
    'point_kinds': IN + PT('0', '0') + 'EXE',
    'beam_points': BEAM,
    'force_kinds': BEAM + 'EXE',
    'force_kinds_down': BEAM + 'EXE DOWN DOWN DOWN DOWN DOWN DOWN DOWN',
    'force_at': BEAM + 'EXE 1',
    'force_weight': BEAM + 'EXE 1 3',
    'force_direction': BEAM + 'EXE 1 3 5 ALPHA COMMA EXE EXE 2 2 ALPHA DIV EXE',
    'force_angle': BEAM + 'EXE 1 3 5 ALPHA COMMA EXE EXE 2 2 ALPHA DIV EXE 3',
    'force_turn': BEAM + 'EXE 1 3 5 ALPHA COMMA EXE EXE 2 2 ALPHA DIV EXE 3 3 0 EXE',
    'beam_forces': BEAM_F,
    'eq_kinds': BEAM_F + 'DOWN EXE',
    'eq_kinds_end': BEAM_F + 'DOWN EXE UP',
    'eq_about': BEAM_F + 'DOWN EXE 3',
    'beam_eqs': BEAM_E,
    'beam_result': BEAM_E + 'NEXTTAB',
    'beam_result_down': BEAM_E + 'NEXTTAB DOWN DOWN DOWN',
    'beam_working': BEAM_E + 'NEXTTAB FORMAT',
    'beam_working_down': BEAM_E + 'NEXTTAB FORMAT DOWN DOWN DOWN DOWN',
    'beam_result_back': BEAM_E + 'NEXTTAB BACK',
    'beam_execute_row': BEAM_E + 'DOWN EXE',
    'beam_diagram': BEAM_F + 'TOOLS 1',
    'tools': BEAM_E + 'TOOLS',
    'solve_for': BEAM_E + 'TOOLS 2',
    'solve_for_ticked': BEAM_E + 'TOOLS 2 1',
    'g_letter_result': BEAM_E + 'TOOLS 3 NEXTTAB',
    'new_problem': BEAM_E + 'TOOLS 5',
    'kept': BEAM_E + 'BACK TOOLS 1 EXE',
    'edit_force': BEAM_E + 'UP UP UP UP UP UP UP EXE',
    'edit_weight_now': BEAM_E + 'UP UP UP UP UP UP UP EXE 1 EXE',
    'delete_force': BEAM_E + 'UP UP UP UP UP UP UP DEL',
    'delete_point_used': BEAM_E + 'DOWN DOWN DEL',
    'ladder_points': LAD,
    'contact_normal': LAD + 'EXE 1 3 ALPHA 3 EXE EXE 3 1',
    'contact_walls': LAD + 'EXE 1 3 ALPHA 3 EXE EXE 3 1 EXE',
    'contact_friction': LAD + 'EXE 1 3 ALPHA 3 EXE EXE 3 1 EXE 1',
    'contact_mu': LAD + 'EXE 1 3 ALPHA 3 EXE EXE 3 1 EXE 1 3 EXE',
    'ladder_forces': LAD_F,
    'ladder_eqs': LAD_E,
    'ladder_result': LAD_E + 'NEXTTAB',
    'ladder_result_down': LAD_E + 'NEXTTAB DOWN DOWN',
    'ladder_diagram': LAD_F + 'TOOLS 1',
    'step_points': STEP_P,
    'step_body': STEP_P + 'EXE 1 6 ALPHA 3 EXE',
    'step_forces': STEP_F,
    'step_eq_for': STEP_F + 'EXE 3 1',
    'step_show_typed': STEP_E[:-4],
    'step_eqs': STEP_E,
    'step_eq_slid': STEP_E + 'UP UP UP RIGHT RIGHT',
    'step_result': STEP_E + 'NEXTTAB',
    'step_result_down': STEP_E + 'NEXTTAB DOWN DOWN',
    'step_working': STEP_E + 'NEXTTAB FORMAT',
    'step_diagram': STEP_F + 'TOOLS 1',
    'slope_friction': SLOPE + 'EXE 3 1 EXE 5 3 0 EXE 1',
    'slope_eqs': SLOPE_E,
    'slope_result': SLOPE_E + 'NEXTTAB',
    'slope_diagram': SLOPE_E + 'TOOLS 1',
    'couple_eqs': Q1,
    'couple_result': Q1 + 'NEXTTAB',
    'couple_diagram': Q1 + 'TOOLS 1',
    'couple_size_asked': Q1 + 'EXE 9 1',
    'couple_given': Q1 + 'EXE 9 1 MINUS 4 2 EXE',
    'nov21_eqs': N21,
    'nov21_result': N21 + 'NEXTTAB',
    'nov21_result_down': N21 + 'NEXTTAB DOWN DOWN',
    'nov21_working_down': N21 + 'NEXTTAB FORMAT DOWN DOWN DOWN DOWN DOWN DOWN',
    'lamina_eqs': LAM,
    'lamina_result': LAM + 'NEXTTAB',
    'block_eqs': BLOCK,
    'block_result': BLOCK + 'NEXTTAB',
    'block_diagram': BLOCK + 'TOOLS 1',
    'peg_side': PEG + 'EXE 5 4 EXE 2',
    'peg_eqs': PEG_E,
    'peg_result_down': PEG_E + 'NEXTTAB DOWN DOWN',
    'peg_diagram': PEG_E + 'TOOLS 1',
    'err_syntax': IN + 'EXE 1 2 PLUS EXE',
    'home_back': IN + 'BACK',
}

def screens():
    import hashlib, io
    sim = HERE + '/../sim/build/sim'
    subprocess.check_call([HERE + '/../sim/build.sh'])
    def shot(keys, vanilla=False):
        env = dict(os.environ, SIM_APP='equation')
        env.pop('SIM_VANILLA', None)
        if vanilla: env['SIM_VANILLA'] = '1'
        return subprocess.run([sim] + keys.split(), env=env, capture_output=True, check=True).stdout
    listing = HERE + '/fbtest_screens.txt'
    want = dict(line.split() for line in open(listing)) if os.path.exists(listing) else {}
    got = {}
    for name, keys in SCREENS.items():
        ppm = shot(keys)
        got[name] = hashlib.sha1(ppm).hexdigest()
        if VERBOSE:
            from PIL import Image
            os.makedirs(HERE + '/out/fb', exist_ok=True)
            Image.open(io.BytesIO(ppm)).save(HERE + '/out/fb/%s.png' % name)
    if UPDATE:
        open(listing, 'w').write(''.join('%s %s\n' % kv for kv in got.items()))
        want = got
    checks = [(name, want.get(name) == got[name]) for name in SCREENS]
    # extras off: the Equation app's TOOLS key does nothing, so Free Body cannot be reached
    checks.append(('vanilla', shot('TOOLS', True) == shot('', True)))
    for name, ok in checks:
        if not ok: print('FAIL screen', name)
    return sum(ok for _, ok in checks), len(checks)

def build():
    cas = [SRC + '/' + f for f in ('cas.c', 'cas_alg.c', 'cas_int.c', 'cas_trig.c', 'cas_ineq.c', 'cas_sim.c',
                                   'cas_series.c', 'cas_ode.c', 'cas_tools.c')]
    exe = '/tmp/fbtest_%d' % os.getuid()
    subprocess.run(['gcc', '-w', '-O1', '-g', '-fsanitize=address,undefined', '-DFB_HOST', '-I' + SRC, '-o', exe,
                    HERE + '/fbtest.c', SRC + '/x_freebody.c'] + cas + ['-lm'], check=True)
    return exe

def value(text, subs):
    names = {c: sp.Symbol(c, positive=True) for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'}
    names.update(theta=sp.Symbol('theta', positive=True), mu=sp.Symbol('mu', positive=True), pi=sp.pi, x=sp.Symbol('x', positive=True),
                 sqrt=sp.sqrt, Rational=sp.Rational, sin=sp.sin, cos=sp.cos, tan=sp.tan, atan=sp.atan)
    e = sp.sympify(text.replace('F0', 'mu'), locals=names)
    return complex(e.subs(subs).evalf())

def fuzz(exe):
    """random problems: the engine must refuse or answer, never crash"""
    texts_ok = ['0', '1', '2', '4', '5G', 'W', 'T', 'R', 'F', 'X', 'Y', 'N', '2A', 'A', 'theta', '30', '60', '3', 'x', 'A/2', '1.5',
                'sqrt(3)', '4A-x', '3/4', '1/2', 'P', 'S', 'L', 'L/2', '2W', '0.4', '6', '8', '10', '3W', 'Q']
    texts_bad = texts_ok + ['(', 'T=', '++', '-', '3sin(theta)', '-12cos(theta)', '1.5/sin(25)', 'A(cos(theta)-sin(theta))/2', '120', 'M', 'G']
    names, bad_runs = 'ABCDEFGH', 0
    for seed in range(12):
        rnd, hostile, out = random.Random(seed), seed % 2 == 1, []
        t = lambda: rnd.choice(texts_bad if hostile else texts_ok)
        for prob in range(250):
            out.append('# fuzz %d' % prob)
            n = rnd.randint(1, 6)
            for i in range(n):
                k = rnd.choice(['xy', 'xy', 'on', 'polar'])
                ref = lambda: rnd.choice(names[:max(i, 1)] + ('Z9' if hostile else ''))
                out.append('P %s xy %s %s' % (names[i], t(), t()) if k == 'xy' else
                           'P %s on %s %s %s' % (names[i], ref(), ref(), t()) if k == 'on' else
                           'P %s polar %s %s %s' % (names[i], ref(), t(), t()))
            nf = rnd.randint(1, 7)
            for i in range(nf):
                kind = rnd.choice(['dir', 'dir', 'dir', 'toward', 'perp', 'comp', 'couple', 'out'])
                at = rnd.choice(names[:n] + ('Z' if hostile else ''))
                to = rnd.choice('0123') if kind == 'dir' else rnd.choice(names[:n] + ('0123Z' if hostile else ''))
                out.append('F %s %s %s %d %d %s %s %s %s' % (kind, at, to, rnd.choice([0, 0, 0, 1, 2]), rnd.randint(0, 3), t(),
                           rnd.choice(['-', t()]), rnd.choice(['-', '-', 'F', 'S', 'H']), rnd.choice(['-', '-', t()])))
            for i in range(rnd.randint(0, 7)):
                kind = rnd.choice(['H', 'V', 'ALONG', 'PERP', 'MOM', 'MOM', 'FRIC', 'TYPED', 'TOTAL', 'MSUM', 'COND', 'SLIDE', 'SHOW', 'MOMX', 'MOMY'])
                ref = rnd.choice(names[:n] + '0123456Z') if hostile else rnd.choice(names[:n]) if kind[:3] in ('MOM', 'MSU') else str(rnd.randrange(nf))
                txt = rnd.choice(['T=2W', 'R+F=3W', 'x=2', 'T=W(1+2x/A)tan(theta)']) if kind in ('TYPED', 'SHOW') else rnd.choice(['-', t(), 'R', 'x'])
                out.append('E %s %s %d %s' % (kind, ref, rnd.choice([0, 0, 1, 2]), txt))
            if rnd.random() < 0.3: out.append('U ' + ' '.join(rnd.sample(['T', 'R', 'F', 'X', 'Y', 'N', 'theta', 'mu', 'W', 'x', 'P', 'S'], rnd.randint(1, 6))))
            if rnd.random() < 0.4: out.append('G 0')
            out.append('S')
        p = subprocess.run([exe], input=(chr(10).join(out) + chr(10)).encode(), capture_output=True, timeout=600)
        done = p.stdout.count(b'rc ')
        if p.returncode or p.stderr or done != 250:
            bad_runs += 1
            print('FAIL fuzz seed %d: exit %d, %d of 250 done' % (seed, p.returncode, done))
            print(p.stderr.decode(errors='replace')[:1500])
    print('fuzz: %d of 12 runs clean (3000 problems)' % (12 - bad_runs))
    sys.exit(bad_runs != 0)

def keys_fuzz():
    """random keys in Free Body, from empty and from three filled-in problems"""
    import shutil
    sim = '/tmp/fbsim_asan_%d' % os.getuid()
    subprocess.check_call([HERE + '/../sim/build.sh', '-fsanitize=address,undefined'])
    shutil.copy(HERE + '/../sim/build/sim', sim)
    subprocess.check_call([HERE + '/../sim/build.sh'])
    keys = (['EXE'] * 8 + list('1234567890') * 2 + ['UP', 'DOWN'] * 5 + ['BACK', 'DEL', 'TOOLS', 'NEXTTAB', 'FORMAT', 'LEFT', 'RIGHT', 'AC',
            'OK', 'PREVTAB', 'ALPHA XTT', 'ALPHA 3', 'ALPHA DIV', 'ALPHA 6', 'ALPHA EXP', 'ALPHA COMMA', 'SHIFT 2', 'SIN', 'COS', 'RPAR',
            'LPAR', 'MINUS', 'PLUS', 'FRAC', 'DOT', 'XTT', 'SHIFT LPAR', 'MUL', 'SQRT', 'SQUARE'])
    pre = ['', BEAM_E[len(IN):], LAD_E[len(IN):], STEP_F[len(IN):]]
    env = dict(os.environ, SIM_APP='equation', ASAN_OPTIONS='detect_leaks=0')
    env.pop('SIM_VANILLA', None)
    bad = 0
    for seed in range(400):
        rnd = random.Random(seed)
        seq = IN + rnd.choice(pre) + ' '.join(rnd.choice(keys) for _ in range(rnd.randint(20, 160)))
        p = subprocess.run([sim] + seq.split(), env=env, capture_output=True, timeout=300)
        if p.returncode or b'runtime error' in p.stderr or b'AddressSanitizer' in p.stderr:
            bad += 1
            print('FAIL keys seed %d: exit %d' % (seed, p.returncode))
            print(seq)
            print(p.stderr.decode(errors='replace')[:1500])
    print('keys: %d of 400 sequences clean' % (400 - bad))
    sys.exit(bad != 0)

def main():
    if '--keys' in sys.argv: keys_fuzz()
    exe = build()
    if '--fuzz' in sys.argv: fuzz(exe)
    out_all, passed, total = [], 0, 0
    rnd = random.Random(7)
    for name, prob, want, texts in CASES:
        p = subprocess.run([exe], input='# ' + name + prob + '\n', capture_output=True, text=True)
        out = p.stdout + p.stderr
        out_all.append(out)
        rows = [l for l in out.split('\n') if l[:2] in ('W ', 'R ')]
        problems = []
        if p.returncode: problems.append('exit %d' % p.returncode)
        g98 = 'G 0' not in prob
        for key, expect in want.items():
            found = False
            for l in rows:
                body, _, cas = l[2:].partition(' | ')
                if not (body.startswith(key + '=') or (key.endswith('≥') or key.endswith('>')) and body.startswith(key)
                        or key == 'tan θ' and ': tan θ=' in body):
                    continue
                num = re.search(r'[=≥>](-?[0-9.]+)$', body)
                if not cas.strip() and num and l[0] == 'R':
                    cas = num.group(1)          # a row written as a decimal (5 figures)
                    loose = True
                elif not cas.strip():
                    continue
                else:
                    loose = False
                if l[0] == 'W' and key != 'tan θ': continue
                found = True
                for trial in range(3):
                    subs = {sp.Symbol(c, positive=True): rnd.uniform(1.2, 2.5) for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'}
                    subs[sp.Symbol('theta', positive=True)] = rnd.uniform(0.75, 1.0)
                    subs[sp.Symbol('x', positive=True)] = rnd.uniform(1.2, 2.5)
                    if g98: subs[sp.Symbol('G', positive=True)] = 9.8
                    a, b = value(cas, subs), value(expect, subs)
                    if abs(a - b) > (1e-4 if loose else 1e-9) * (1 + abs(b)):
                        problems.append('%s: got %s, want %s' % (key, cas, expect))
                        break
                break
            if not found: problems.append('no answer for ' + key)
        for t in texts:
            if not any(t in l for l in rows): problems.append('missing line: ' + t)
        total += 1
        passed += not problems
        if problems or VERBOSE:
            print(('FAIL ' if problems else 'ok   ') + name)
            for pr in problems: print('     ' + pr)
            if VERBOSE or problems: print(out)
    text = ''.join(out_all)
    gold = HERE + '/fbtest_expected.txt'
    if UPDATE:
        open(gold, 'w').write(text)
    else:
        same = os.path.exists(gold) and open(gold).read() == text
        total += 1
        passed += same
        if not same: print('FAIL the Working lines differ from fbtest_expected.txt (-v to see them, --update when read)')
    if '--engine' not in sys.argv:
        p, t = screens()
        passed += p
        total += t
    print('passed %d of %d' % (passed, total))
    sys.exit(passed != total)

main()
