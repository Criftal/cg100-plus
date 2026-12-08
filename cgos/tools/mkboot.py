#!/usr/bin/env python3
"""BOOT1: the boot screen's shapes (src/boot_geom.h), made once and committed.

- The mark: the C of CASIO's logo (the Casio Unlocked mark is this C), from the
  logo's SVG path (copied below from ~/dev/casio-unlocked/icon/dl/casio.svg),
  flattened to straight edges. Model units: the C is MARK_H high, centred on 0,
  y up.
- The wordmark "CG100+": the outlines of Michroma (SIL Open Font Licence; the
  font itself is not in the add-in, only these edges), flattened at the size the
  boot screen draws them, in 1/16 px from the wordmark's left end and baseline,
  y down.
Usage: tools/mkboot.py > src/boot_geom.h   (needs fontTools and the font)
"""
import re, sys, math
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import RecordingPen

FONT = "/usr/share/fonts/truetype/michroma-zorin-os/Michroma-Regular.ttf"
MARK_H = 2048          # the C's height in model units
CAP_PX = 26            # the wordmark's cap height on the panel, pixels
BOLD_PX = 0.45         # Michroma is a light face beside the solid C: each stroke 0.9 px heavier
TEXT = "CG100"         # then the + (its own colour)

C_PATH = """M-192.3,452c0.3,3.1,1.9,3.7,3.4,4c2.5,0.6,20.2,0.6,23.3,0
c2.2-0.3,3.7-1.9,4-3.7c0-0.9,0.3-2.5,0.3-3.1h17.7c0,1.2,0,4.3-0.3,7.1c-0.9,6.5-4.7,11.8-12.7,13.7c-5.6,1.2-32.6,1.2-38.8,0
c-6.5-1.6-12.1-5.6-13.7-12.4c-1.2-6.2-1.2-22.4,0-29.2c0.9-5,5.6-10.9,13.3-12.4c7.1-1.2,32.3-1.6,39.1,0c9,2.2,11.8,10.2,12.1,13
c0.3,3.1,0.3,5.3,0.3,6.5h-17.7c0-1.2,0.3-4.7-2.8-5.6c-1.9-0.6-19.2-0.6-23.6-0.3c-2.2,0.3-3.4,1.2-3.7,3.4
C-192.9,437.4-192.9,447.9-192.3,452L-192.3,452z"""

def bez3(p0, p1, p2, p3, tol, out):
    # adaptive: split until the control points are within tol of the chord
    def flat(a, b, c, d):
        ux, uy = d[0] - a[0], d[1] - a[1]
        L = math.hypot(ux, uy) or 1e-9
        e1 = abs((b[0] - a[0]) * uy - (b[1] - a[1]) * ux) / L
        e2 = abs((c[0] - a[0]) * uy - (c[1] - a[1]) * ux) / L
        return max(e1, e2) <= tol
    def rec(a, b, c, d, depth):
        if depth > 12 or flat(a, b, c, d):
            out.append(d); return
        ab = ((a[0]+b[0])/2, (a[1]+b[1])/2); bc = ((b[0]+c[0])/2, (b[1]+c[1])/2)
        cd = ((c[0]+d[0])/2, (c[1]+d[1])/2); abc = ((ab[0]+bc[0])/2, (ab[1]+bc[1])/2)
        bcd = ((bc[0]+cd[0])/2, (bc[1]+cd[1])/2); m = ((abc[0]+bcd[0])/2, (abc[1]+bcd[1])/2)
        rec(a, ab, abc, m, depth + 1); rec(m, bcd, cd, d, depth + 1)
    rec(p0, p1, p2, p3, 0)

def svg_contours(d, tol):
    toks = re.findall(r"[MmCcLlHhVvZz]|-?\d*\.?\d+(?:e-?\d+)?", d)
    i, cur, start, cmd, contours, pts = 0, (0, 0), (0, 0), None, [], []
    def num():
        nonlocal i
        v = float(toks[i]); i += 1; return v
    while i < len(toks):
        if re.match(r"[A-Za-z]", toks[i]): cmd = toks[i]; i += 1
        rel = cmd.islower(); c = cmd.upper()
        if c == "Z":
            if pts: contours.append(pts); pts = []
            cur = start; continue
        if c == "M":
            x, y = num(), num()
            if rel: x += cur[0]; y += cur[1]
            cur = start = (x, y); pts = [cur]; cmd = "l" if rel else "L"; continue
        if c == "L":
            x, y = num(), num()
            if rel: x += cur[0]; y += cur[1]
            cur = (x, y); pts.append(cur); continue
        if c == "H":
            x = num(); x = x + cur[0] if rel else x; cur = (x, cur[1]); pts.append(cur); continue
        if c == "V":
            y = num(); y = y + cur[1] if rel else y; cur = (cur[0], y); pts.append(cur); continue
        if c == "C":
            v = [num() for _ in range(6)]
            if rel: v = [v[k] + cur[k % 2] for k in range(6)]
            p1, p2, p3 = (v[0], v[1]), (v[2], v[3]), (v[4], v[5])
            bez3(cur, p1, p2, p3, tol, pts); cur = p3; continue
        raise ValueError(cmd)
    if pts: contours.append(pts)
    return contours

def dedupe(pts, eps):
    out = []
    for p in pts:
        if not out or math.hypot(p[0]-out[-1][0], p[1]-out[-1][1]) > eps: out.append(p)
    if len(out) > 1 and math.hypot(out[0][0]-out[-1][0], out[0][1]-out[-1][1]) <= eps: out.pop()
    return out

def simplify(pts, tol):
    # drop points within tol of the line through their neighbours (closed ring)
    changed = True
    while changed and len(pts) > 3:
        changed = False
        for k in range(len(pts)):
            a, b, c = pts[k - 1], pts[k], pts[(k + 1) % len(pts)]
            ux, uy = c[0]-a[0], c[1]-a[1]; L = math.hypot(ux, uy)
            if L < 1e-9: continue
            if abs((b[0]-a[0])*uy - (b[1]-a[1])*ux) / L <= tol:
                del pts[k]; changed = True; break
    return pts

def embolden(ring, d):
    # move every point out by d along the mean of its two edges' normals (mitred),
    # so outlines grow and holes shrink: TrueType outlines run clockwise (y up)
    n = len(ring); out = []
    for i in range(n):
        a, b, c = ring[i - 1], ring[i], ring[(i + 1) % n]
        def nrm(p, q):
            dx, dy = q[0] - p[0], q[1] - p[1]; L = math.hypot(dx, dy) or 1e-9
            return (-dy / L, dx / L)          # left of travel: outward for a clockwise ring
        n1, n2 = nrm(a, b), nrm(b, c)
        mx, my = n1[0] + n2[0], n1[1] + n2[1]
        dot = n1[0] * n2[0] + n1[1] * n2[1]
        s = 1 / max(0.35, (1 + dot) / 2)      # mitre length, capped
        L = math.hypot(mx, my) or 1e-9
        out.append((b[0] + mx / L * d * math.sqrt(s), b[1] + my / L * d * math.sqrt(s)))
    return out

def area(pts):
    return sum(pts[k-1][0]*pts[k][1] - pts[k][0]*pts[k-1][1] for k in range(len(pts))) / 2

# ---- the mark
# the C's svg is about 56 units high; it is drawn about 96 px high: 0.1 px is ~0.06 units
cs = svg_contours(C_PATH, 0.05)
assert len(cs) == 1, len(cs)
c = dedupe(cs[0], 0.02)
c = simplify(c, 0.06)
xs = [p[0] for p in c]; ys = [p[1] for p in c]
cx, cy = (min(xs)+max(xs))/2, (min(ys)+max(ys))/2
s = MARK_H / (max(ys) - min(ys))
mark = [(round((p[0]-cx)*s), round(-(p[1]-cy)*s)) for p in c]
if area(mark) < 0: mark.reverse()           # counter-clockwise, y up
mark_w = round((max(xs)-min(xs))*s)

# ---- the wordmark
f = TTFont(FONT)
gs = f.getGlyphSet(); cmap = f.getBestCmap()
cap = f["OS/2"].sCapHeight or 700
k = CAP_PX * 16 / cap                       # font units -> 1/16 px
def glyph(ch, x0):
    pen = RecordingPen(); gs[cmap[ord(ch)]].draw(pen)
    out, pts, cur = [], [], None
    tol = 0.08 / (k / 16)                   # 0.08 px in font units
    for op, args in pen.value:
        if op == "moveTo": pts = [args[0]]; cur = args[0]
        elif op == "lineTo": pts.append(args[0]); cur = args[0]
        elif op == "qCurveTo":
            ctrl = list(args[:-1]); end = args[-1]
            if end is None: raise ValueError("implied on-curve ring")
            ons = []
            for j in range(len(ctrl) - 1):
                ons.append(((ctrl[j][0]+ctrl[j+1][0])/2, (ctrl[j][1]+ctrl[j+1][1])/2))
            seq_end = ons + [end]
            for q, e in zip(ctrl, seq_end):
                p1 = (cur[0] + 2/3*(q[0]-cur[0]), cur[1] + 2/3*(q[1]-cur[1]))
                p2 = (e[0] + 2/3*(q[0]-e[0]), e[1] + 2/3*(q[1]-e[1]))
                bez3(cur, p1, p2, e, tol, pts); cur = e
        elif op == "curveTo":
            bez3(cur, args[0], args[1], args[2], tol, pts); cur = args[2]
        elif op in ("closePath", "endPath"):
            if pts: out.append(pts); pts = []
    res = []
    for ring in out:
        ring = dedupe(ring, 1.0)
        ring = simplify(ring, 0.04 / (k / 16))
        ring = embolden(ring, BOLD_PX / (k / 16))
        res.append([(round(x0 + p[0]*k), round(-p[1]*k)) for p in ring])
    return res, gs[cmap[ord(ch)]].width * k

glyphs, x = [], 0.0
for ch in TEXT:
    g, adv = glyph(ch, x)
    glyphs.append((ch, g))
    x += adv
# the +: Michroma's is small (x-height); CG100+'s + is drawn as big as the
# brand's: a cross 0.72 cap high, bars as thick as the letters' strokes
PLUS_H, PLUS_T = 0.72 * CAP_PX * 16, 3.4 * 16
gap = 0.10 * CAP_PX * 16
pcx, pcy = x + gap + PLUS_H / 2, -CAP_PX * 16 / 2
h, t = PLUS_H / 2, PLUS_T / 2
cross = [(-t, -h), (t, -h), (t, -t), (h, -t), (h, t), (t, t), (t, h), (-t, h), (-t, t), (-h, t), (-h, -t), (-t, -t)]
glyphs.append(("+", [[(round(pcx + p[0]), round(pcy + p[1])) for p in cross]]))
# the wordmark's ink box
allp = [p for _, g in glyphs for r in g for p in r]
x0 = min(p[0] for p in allp)
glyphs = [(ch, [[(p[0]-x0, p[1]) for p in r] for r in g]) for ch, g in glyphs]
allp = [p for _, g in glyphs for r in g for p in r]
tw = max(p[0] for p in allp); ttop = min(p[1] for p in allp); tbot = max(p[1] for p in allp)

o = sys.stdout
o.write("/* BOOT1: made by tools/mkboot.py (the C of CASIO's logo; Michroma, SIL OFL 1.1). Do not edit. */\n")
o.write("/* sin over a quarter turn, 256 steps, Q15 */\nstatic int16_t const boot_sin[257] = {\n")
sv = [min(32767, round(math.sin(i / 256 * math.pi / 2) * 32768)) for i in range(257)]
for j in range(0, 257, 16):
    o.write("    " + " ".join("%d," % v for v in sv[j:j+16]) + "\n")
o.write("};\n/* (exp(-x*x/2) - 0.05) / 0.95 for x = 0..4 in 256 steps, Q8, 0 past 2.45 (the glow) */\nstatic uint8_t const boot_gauss[257] = {\n")
# with a floor taken off, so the glow ends (at 2.45 sigma) and is drawn only there
gv = [max(0, min(255, round((math.exp(-(i / 64) ** 2 / 2) - 0.05) / 0.95 * 256))) for i in range(257)]
for j in range(0, 257, 16):
    o.write("    " + " ".join("%d," % v for v in gv[j:j+16]) + "\n")
o.write("};\n")
o.write("#define BOOT_MARK_H %d\n#define BOOT_MARK_W %d\n#define BOOT_MARK_N %d\n" % (MARK_H, mark_w, len(mark)))
o.write("static int16_t const boot_mark[BOOT_MARK_N][2] = {\n")
for j in range(0, len(mark), 8):
    o.write("    " + " ".join("{%d,%d}," % p for p in mark[j:j+8]) + "\n")
o.write("};\n")
o.write("/* wordmark: 1/16 px from its left end and baseline, y down; ink %d..%d wide, %d..%d high */\n" % (0, tw, ttop, tbot))
o.write("#define BOOT_TEXT_W %d\n#define BOOT_TEXT_TOP %d\n#define BOOT_TEXT_BOT %d\n" % (tw, ttop, tbot))
pts, rings, gl = [], [], []
for gi, (ch, g) in enumerate(glyphs):
    first = len(rings)
    for r in g:
        rings.append((len(pts), len(r))); pts += r
    gl.append((ch, first, len(g)))
o.write("#define BOOT_TEXT_PTS %d\n#define BOOT_TEXT_RINGS %d\n#define BOOT_TEXT_GLYPHS %d\n" % (len(pts), len(rings), len(gl)))
o.write("static int16_t const boot_text_pt[BOOT_TEXT_PTS][2] = {\n")
for j in range(0, len(pts), 8):
    o.write("    " + " ".join("{%d,%d}," % p for p in pts[j:j+8]) + "\n")
o.write("};\n/* each ring: first point, count */\n")
o.write("static uint16_t const boot_text_ring[BOOT_TEXT_RINGS][2] = {\n    " + " ".join("{%d,%d}," % r for r in rings) + "\n};\n")
o.write("/* each glyph: first ring, rings (the last is the +) */\n")
o.write("static uint8_t const boot_text_glyph[BOOT_TEXT_GLYPHS][2] = {\n    " + " ".join("{%d,%d}, /* %s */" % (a, b, ch) for ch, a, b in gl) + "\n};\n")
