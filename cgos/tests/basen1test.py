#!/usr/bin/env python3
"""Base-N (job basen1).   basen1test.py [-v] [word ...]
1. The vanilla app against the real OS 02.20 (emulator shots in basen1_ref/,
   keys.json: each one's keys from a fresh Base-N): every pixel in RGB565,
   but the blinking text cursor (conform.cursor_mask) on the input line.
   SIM_APP=basen swallows the first key, so each run starts with SQUARE.
2. The AQA 7517 tools (Base-N > TOOLS, CG100+ only) through the SIM_BNTOOL
   harness: "tool;field;field;..." (a choice as its number) prints the result
   screen's lines ("= " the answer, "# " a note, "  " working). Each case's
   answers were worked by hand from the AQA specification (4.5.4-4.5.6).
3. Novice routes from HOME with the extras on: the keys a student presses,
   the result screen read back from SIM_TEXTLOG (BNLINE lines).
-v: side-by-side sheets of differing shots in conform/basen1"""
import json, sys, subprocess, io, os
import numpy as np
from PIL import Image
from conform import cursor_mask
os.chdir(os.path.dirname(os.path.abspath(__file__)))
SIM = 'sim/sim'
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']
want = lambda name: not words or any(w in name for w in words)
good = tot = 0

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

# 1. vanilla screens
env = dict(os.environ, SIM_APP='basen', SIM_VANILLA='1')
for name, keys in json.load(open('basen1_ref/keys.json')).items():
    if not want('vanilla/' + name):
        continue
    tot += 1
    r = subprocess.run([SIM, 'SQUARE'] + keys.split(), capture_output=True, env=env, timeout=30)
    if r.returncode or not r.stdout:
        print('vanilla/%-40s sim failed %s' % (name, r.returncode)); continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open('basen1_ref/%s.png' % name).convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    dark = lambda im: np.asarray(im, int).sum(axis=2) < 200
    m = cursor_mask(dark(ima)) | cursor_mask(dark(imb))
    m[:30] = False; m[62:] = False                  # the input line's cursor only
    d &= ~m
    n = int(d.sum())
    good += n == 0
    if n:
        ys, xs = np.nonzero(d)
        print('vanilla/%-40s %d  x %d-%d y %d-%d' % (name, n, xs.min(), xs.max(), ys.min(), ys.max()))
        if sheet:
            s = Image.new('RGB', (1160, 216), (255, 0, 255))
            s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
            dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
            s.paste(Image.fromarray(dd), (776, 0))
            os.makedirs('conform/basen1', exist_ok=True)
            s.save('conform/basen1/%s.png' % name)

# 2. the tools: (spec, answers that must be shown, working that must be shown)
X = '\xa9'      # x (times) in the calculator's font
TOOLS = [
    # Binary, Denary, Hex: field order Number; Typed In (0 denary 1 binary 2 hex); Bits; Binary Is (0 two's 1 unsigned 2 sign & magnitude)
    ('0;-37;0;8;0', ['-37 = 1101 1011', 'Hex: DB'], ['37       00100101', 'Flip     11011010', 'Add 1    11011011', '= -128 + 64 + 16 + 8 + 2 + 1 = -37', 'Range of 8-bit two\'s complement: -128 to 127']),
    ('0;10110110;1;8;0', ['1011 0110 = -74', 'Hex: B6'], ['= -128 + 32 + 16 + 4 + 2 = -74']),
    ('0;10110110;1;8;1', ['1011 0110 = 182', 'Hex: B6'], ['= 128 + 32 + 16 + 4 + 2 = 182', 'Range of 8-bit unsigned: 0 to 255']),
    ('0;10110110;1;8;2', ['1011 0110 = -54'], ['Magnitude = 32 + 16 + 4 + 2, so -54', '-127 to 127']),
    ('0;-128;0;8;0', ['-128 = 1000 0000', 'Hex: 80'], []),
    ('0;128;0;8;0', ['128 does not fit in 8 bits'], []),
    ('0;-129;0;8;0', ['-129 does not fit in 8 bits'], []),
    ('0;0;0;8;0', ['0 = 0000 0000', 'Hex: 00'], []),
    ('0;-5;0;8;2', ['-5 = 1000 0101', 'Hex: 85'], []),
    ('0;255;0;8;1', ['255 = 1111 1111', 'Hex: FF'], []),
    ('0;B6;2;8;1', ['B6 hex = 182', 'Binary: 1011 0110'], ['1011=B, 0110=6']),
    ('0;-1;0;32;0', ['Hex: FFFFFFFF'], ['-2147483648 to 2147483647']),
    ('0;-2147483648;0;32;0', ['Hex: 80000000'], []),
    ('0;7;0;4;0', ['7 = 0111', 'Hex: 7'], []),
    # Binary +, -, x: A; Do (0 + 1 - 2 x); B; Numbers (0 unsigned 1 two's); Bits (empty: as typed)
    ('1;01101100;0;00110111;0;', ['A + B = 10100011 (163)'], ['Check: 108 + 55 = 163']),
    ('1;0110;0;0011;1;', ['A + B = 1001', 'Overflow: the sign bit is wrong'], ['Check: 6 + 3 = 9, out of range']),
    ('1;01111111;0;00000001;1;', ['A + B = 10000000', 'Overflow'], ['Carry     1111111']),
    ('1;11111111;0;00000001;1;', ['A + B = 00000000 (0)'], ['The carry out of the left bit is discarded', 'Check: -1 + 1 = 0']),
    ('1;1111;0;0001;0;', ['A + B = 0000', 'Keeping the carry: 10000 (16)', 'Overflow'], []),
    ('1;0101;1;0110;1;', ['A - B = 1111 (-1)'], ['Flip      1001', 'Add 1     1010', 'Check: 5 - 6 = -1']),
    ('1;00011010;1;00001100;1;', ['A - B = 00001110 (14)'], ['Check: 26 - 12 = 14']),
    ('1;10000000;1;00000001;1;', ['A - B = 01111111', 'Overflow'], ['Check: -128 - 1 = -129, out of range']),
    ('1;1011;2;0110;0;', ['A ' + X + ' B = 1000010 (66)'], ['<<1', '<<2', 'Check: 11 ' + X + ' 6 = 66']),
    ('1;1011;2;0110;0;4', ['Overflow: needs 7 bits, more than 4'], []),
    ('1;0011;1;0101;0;', ['Not possible: A < B (negative)'], []),
    # Floating Point: Do (0 binary to denary 1 denary to binary 2 normalise); Mantissa; Exponent; Number; Mantissa Bits; Exponent Bits
    ('2;0;01101000;0011;;8;4', ['Value = 6.5'], ['Mantissa 0.1101000 = 0.5 + 0.25 + 0.0625 = 0.8125', 'Move the point 3 right: 0110.1000', 'Normalised']),
    ('2;0;10110000;0010;;8;4', ['Value = -2.5'], ['-1 + 0.25 + 0.125 = -0.625']),
    ('2;0;11100000;0001;;8;4', ['Value = -0.5'], ['Not normalised: it starts 11']),
    ('2;0;01000000;1000;;8;4', ['Value = 0.001953125'], []),
    ('2;1;;;6.75;8;4', ['Mantissa 0.1101100', 'Exponent 0011'], ['6.75 = 110.11', 'Stored exactly: 6.75']),
    ('2;1;;;-6.75;8;4', ['Mantissa 1.0010100', 'Exponent 0011'], ['add 1: 1.0010100']),
    ('2;1;;;-0.5;8;4', ['Mantissa 1.0000000', 'Exponent 1111'], ['It starts 11: move left 1']),
    ('2;1;;;-3;8;4', ['Mantissa 1.0100000', 'Exponent 0010'], []),
    ('2;1;;;0.1;8;4', ['Mantissa 0.1100110', 'Exponent 1101'], ['Stored value: 0.099609375', 'Absolute error = |0.099609375 - 0.1| = 0.0003906', 'Relative error = 0.0003906 \xb9 0.1 = 0.003906']),
    ('2;1;;;7.96875;8;4', ['Mantissa 0.1000000', 'Exponent 0100'], ['Stored value: 8']),
    ('2;1;;;0.001;8;4', ['Underflow'], ['Smallest positive normalised: 0.10...0 ' + X + ' 2^-8 = 0.001953125']),
    ('2;1;;;200;8;4', ['Overflow'], ['Largest: 0.1...1 ' + X + ' 2^7 = 127', 'Most negative: 1.0...0 ' + X + ' 2^7 = -128']),
    ('2;1;;;0;8;4', ['Mantissa 0.0000000', 'Exponent 0000'], []),
    ('2;2;00011010;0101;;8;4', ['Mantissa 0.1101000', 'Exponent 0011'], ['Exponent 5 - 2 = 3: 0011', 'Value unchanged: 6.5']),
    ('2;2;11110100;0011;;8;4', ['Mantissa 1.0100000', 'Exponent 0000'], ['Value unchanged: -0.75']),
    ('2;2;01101000;0011;;8;4', ['Mantissa 0.1101000', 'Exponent 0011'], ['Already normalised']),
    ('2;2;00000000;0000;;8;4', ['0 cannot be normalised'], []),
    ('2;2;00000100;1001;;8;4', ['Cannot normalise in 4 exponent bits'], ['The exponent would be -11: underflow']),
    ('2;0;010101010101010101010101;01111111;;8;4', ['Value = 1.134274489' + X + '10^38'], []),
    # Fixed Point: Do (0 binary to denary 1 denary to binary); Number; Bits; After Point; Binary Is (0 unsigned 1 two's)
    ('3;0;0101.1010;8;4;0', ['0101.1010 = 5.625'], ['= 4 + 1 + 0.5 + 0.125 = 5.625']),
    ('3;0;1101.1000;8;4;1', ['1101.1000 = -2.5'], ['= -8 + 4 + 1 + 0.5 = -2.5']),
    ('3;0;1101.1000;8;4;0', ['1101.1000 = 13.5'], []),
    ('3;1;5.625;8;4;0', ['5.625 = 0101.1010'], ['Precision: steps of 0.0625', 'Range: 0 to 15.9375']),
    ('3;1;-2.75;8;4;1', ['-2.75 = 1101.0100'], ['Add 1    11010100', 'Range: -8 to 7.9375']),
    ('3;1;3.3;8;4;0', ['3.3 = 0011.0101'], ['Not exact: nearest is 3.3125', 'Absolute error = 0.0125']),
    ('3;1;20;8;4;0', ['20 does not fit'], []),
    ('3;1;-8;8;4;1', ['-8 = 1000.0000'], []),
    # Shifts and Masks: Value; Do (0 LSL 1 LSR 2 ASL 3 ASR 4 circ L 5 circ R 6 AND 7 OR 8 XOR); Places; Mask
    ('4;10110110;0;2;', ['Result 11011000'], ['Bits off the left end (lost): 10']),
    ('4;10110110;1;2;', ['Result 00101101'], ['Divides by 2^2, rounding down: 182 \xb9 4 = 45']),
    ('4;10110110;3;2;', ['Result 11101101'], ['-74 \xb9 4 = -19']),
    ('4;00010110;0;2;', ['Result 01011000'], ['Multiplies by 2^2: 22 ' + X + ' 4 = 88']),
    ('4;10110110;2;1;', ['Result 01101100'], ['overflow']),
    ('4;10110110;4;3;', ['Result 10110101'], []),
    ('4;10110110;5;1;', ['Result 01011011'], []),
    ('4;10110110;6;;00001111', ['Result 00000110'], ['AND      00001111']),
    ('4;10110110;7;;11110000', ['Result 11110110'], []),
    ('4;10110110;8;;11111111', ['Result 01001001'], []),
    # File Size and Units: Find (0 sound 1 image 2 units); three numbers; Unit (0 bits 1 bytes 2 kB 3 KiB 4 MB 5 MiB ...)
    ('5;0;44100;16;10;1', ['7056000 bits = 882 kB'], ['= 44100 ' + X + ' 16 ' + X + ' 10', '= 882000 bytes']),
    ('5;1;1920;1080;24;1', ['49766400 bits = 6220.8 kB'], ['Colours: 2^24 = 16777216', '= 6075 KiB']),
    ('5;1;100;50;8;1', ['40000 bits = 5 kB'], ['= 5000 bytes']),
    ('5;2;1;;;5', ['1 MiB = 1048576 bytes'], ['= 1024 KiB', '= 1.048576 MB']),
    ('5;2;2;;;6', ['2 GB = 2000000000 bytes'], ['= 1.862645149 GiB']),
    ('5;2;16;;;0', ['16 bits = 2 bytes'], []),
    # Parity, BCD, Check Digit: Find (0 parity 1 majority 2 to BCD 3 from BCD 4 ISBN-13 5 ISBN-10); value; Parity (0 even 1 odd)
    ('6;0;1011001;0', ['Parity bit 0', 'With it in front: 01011001'], ['1s in 1011001: 4 (even)']),
    ('6;0;1011001;1', ['Parity bit 1', 'With it in front: 11011001'], []),
    ('6;0;0000000;1', ['Parity bit 1'], []),
    ('6;1;111000110101;0', ['Data: 1011'], ['111>1 000>0 110>1* 101>1*']),
    ('6;2;2019;0', ['BCD: 0010 0000 0001 1001'], []),
    ('6;3;001010010101;0', ['Denary: 295'], []),
    ('6;4;978030640615;0', ['Check digit 7', 'ISBN 9780306406157'], ['= 93']),
    ('6;5;030640615;0', ['Check digit 2', 'ISBN 0306406152'], ['= 130']),
    ('6;5;123456789;0', ['Check digit X'], []),
    # Character Codes: Find (0 code of 1 character of); Character; Code; Code In (0 denary 1 binary 2 hex)
    ('7;0;A;;0', ["'A' = 65"], ['Binary 1000001', 'In a byte: 01000001', 'U+0041', 'Lower case: add 32 (a = 97)']),
    ('7;0;0;;0', ["'0' = 48"], ["The digit's code is not its value"]),
    ('7;1;;97;0', ["97 = 'a'"], ['hex 61']),
    ('7;1;;1000001;1', ["65 = 'A'"], []),
    ('7;1;;20;2', ['32 = space'], []),
    ('7;1;;13;0', ['13 = CR (return)'], ['control codes']),
    ('7;1;;200;0', ['200: not ASCII (0 to 127)'], []),
]
# input that cannot be worked: said plainly, no answer
ERRORS = ['0;;0;8;0', '0;5;0;40;0', '0;12a;1;8;0', '1;012;0;1;0;', '1;101;0;1;0;2', '2;0;01101000;;;8;4',
          '3;0;0101;8;4;0', '6;3;10101111;0', '6;1;1101;0', '6;4;12345;0', '7;0;;;0', '4;1011;6;;110011']

def tool(spec, extra=None):
    e = dict(os.environ, SIM_APP='basen', SIM_BNTOOL=spec)
    r = subprocess.run([SIM, 'SQUARE'], capture_output=True, env=e, timeout=30)
    lines = r.stderr.decode('latin-1').split('\n')
    return [l for l in lines if l[:1] in '=# ' and l[1:2] in (' ', '+') and len(l) > 2 or l.startswith('ERROR')]

def joined(lines, kinds):
    """the lines of those kinds, a wrapped line's rest joined back on"""
    out = []
    for l in lines:
        if l[:1] not in kinds:
            continue
        if l[1] == '+' and out:
            out[-1] += ' ' + l[2:].strip()
        else:
            out.append(' '.join(l[2:].split()))     # spaces collapsed (rows line up on screen)
    return out

for spec, answers, work in TOOLS:
    if not want('tool/' + spec):
        continue
    tot += 1
    lines = tool(spec)
    ans = joined(lines, '=')
    alltext = ' | '.join(joined(lines, '=# '))
    sp = lambda s: ' '.join(s.split())
    miss = [a for a in answers if not any(sp(a) in x for x in ans)] + [w for w in work if sp(w) not in alltext]
    if not ans:
        miss.append('(no answer)')
    if miss:
        print('tool/%-36s missing %s\n    got %s' % (spec, miss, alltext[:600]))
    else:
        good += 1
for spec in ERRORS:
    if not want('error/' + spec):
        continue
    tot += 1
    lines = tool(spec)
    if len(lines) == 1 and lines[0].startswith('ERROR'):
        good += 1
    else:
        print('error/%-35s expected one ERROR line, got %s' % (spec, lines[:4]))

# 3. novice routes from HOME (SQUARE: Base-N), extras on
NOVICE = [
    ('convert -37', 'SQUARE TOOLS EXE MINUS 3 7 DOWN DOWN DOWN DOWN EXE', ['-37 = 1101 1011', 'Hex: DB', 'Working']),
    ('float 6.75', 'SQUARE TOOLS DOWN DOWN EXE EXE DOWN EXE 6 DOT 7 5 EXE EXE EXE EXE', ['Mantissa 0.1101100', 'Exponent 0011']),
    ('two\'s add', 'SQUARE TOOLS DOWN EXE 0 1 1 0 EXE EXE EXE 0 0 1 1 EXE EXE DOWN EXE EXE EXE', ['A + B = 1001', 'Overflow']),
    ('hex in', 'SQUARE TOOLS EXE XTT 6 EXE EXE DOWN DOWN EXE EXE EXE DOWN EXE EXE', ['A6 hex = 166', 'Binary: 1010 0110']),
    ('sound', 'SQUARE TOOLS DOWN DOWN DOWN DOWN DOWN EXE DOWN 4 4 1 0 0 EXE 1 6 EXE 1 0 EXE EXE', ['7056000 bits = 882 kB']),
    ('char A', 'SQUARE TOOLS UP EXE DOWN ALPHA XTT EXE EXE', ["'A' = 65"]),
    ('back to setup', 'SQUARE TOOLS EXE MINUS 3 7 DOWN DOWN DOWN DOWN EXE BACK UP UP UP UP 5 DOWN DOWN DOWN DOWN EXE', ['5 = 0000 0101']),
]
for name, keys, wantl in NOVICE:
    if not want('novice/' + name):
        continue
    tot += 1
    e = dict(os.environ, SIM_APP='os', SIM_TEXTLOG='1')
    e.pop('SIM_VANILLA', None)
    r = subprocess.run([SIM] + keys.split(), capture_output=True, env=e, timeout=60)
    got = [l[7:] for l in r.stderr.decode('latin-1').split('\n') if l.startswith('BNLINE ')]
    last = got[-12:]
    miss = [w for w in wantl if not any(w in g for g in last)]
    if miss or r.returncode:
        print('novice/%-34s missing %s; got %s' % (name, miss, last))
    else:
        good += 1
# with the extras off (the plain OS) TOOLS in Base-N does nothing
if want('vanilla-tools'):
    tot += 1
    shots = []
    for keys in (['SQUARE'], ['SQUARE', 'TOOLS']):
        r = subprocess.run([SIM] + keys, capture_output=True, env=dict(os.environ, SIM_APP='os', SIM_VANILLA='1'), timeout=30)
        shots.append(r.stdout)
    if shots[0] and shots[0] == shots[1]:
        good += 1
    else:
        print('vanilla-tools: TOOLS changed the screen with the extras off')
print('passed %d of %d' % (good, tot))
