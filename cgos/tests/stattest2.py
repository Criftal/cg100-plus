#!/usr/bin/env python3
"""Statistics' hypothesis tests and confidence intervals (package S2) against
screens captured from the real OS (emulator, OS 02.20, 29 Nov 2026) in
stat2_frames/. Every pixel is compared, in RGB565.
    stattest2.py [-v] [word ...]     -v: side-by-side sheets in conform/stat2"""
import io, os, subprocess, sys
import numpy as np
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__)))
env = dict(os.environ, SIM_APP='stat', SIM_VANILLA='1')
words = sys.argv[1:]
sheet = '-v' in words
words = [w for w in words if w != '-v']

def K(s): return s.split()
# List 1 = 1..8, List 2 = 2 4 5 4 5 7 8 9; then Setup > Hypothesis Test
LISTS = K(' EXE '.join('12345678') + ' EXE RIGHT ' + ' EXE '.join('24545789') + ' EXE LEFT'
          + ' UP' * 8)
HT = LISTS + K('NEXTTAB PGUP PGUP OK 3')
TOP = K('PGUP PGUP')
def kind(a, b=''): return TOP + K('DOWN OK %s %s' % (a, b))
CI = LISTS + K('NEXTTAB PGUP PGUP OK 4')
D = lambda n: ['DOWN'] * n
RUN = K('NEXTTAB')

cases = {}
def case(name, keys): cases[name] = keys

z2 = HT + kind(1, 2)
case('zsub', HT + K('DOWN OK 1'))
case('z2form', z2)
case('z2bottom', z2 + D(10))
case('z2result', z2 + RUN)
case('z2result2', z2 + RUN + K('PGDOWN'))
case('z2graph', z2 + RUN + RUN)
case('z2gtools', z2 + RUN + RUN + K('TOOLS'))
# 1-Prop: n = 8 comes from the 2-sample run before it
p1 = z2 + RUN + K('PREVTAB') + kind(1, 3)
p1v = p1 + D(2) + K('0 DOT 5 EXE 1 5 EXE 2 0 EXE')
case('p1form', p1)
case('p1p0', p1 + D(2))
case('p1filled', p1v)
case('p1result', p1v + RUN)
case('p1graph', p1v + RUN + RUN)
case('p1tools', p1v + RUN + RUN + K('TOOLS'))
case('p1zval', p1v + RUN + RUN + K('TOOLS 1'))
case('p1zval2', p1v + RUN + RUN + K('TOOLS 1 RIGHT'))
p2 = p1v + RUN + K('PREVTAB') + kind(1, 4)
p2v = p2 + D(2) + K('1 5 EXE 2 0 EXE 8 EXE 2 5 EXE')
case('p2form', p2)
case('p2filled', p2v)
case('p2result', p2v + RUN)
case('p2result2', p2v + RUN + K('PGDOWN'))
case('p2graph', p2v + RUN + RUN)
case('pval', p2v + RUN + RUN + K('TOOLS 2'))
# Data: Variable: x-bar from the list run, n = 20 from the proportion test
v = p1v + RUN + K('PREVTAB') + kind(1, 1) + K('DOWN')
case('datapop', v + K('OK'))
case('mupop', v + K('OK 2 DOWN OK'))
case('z1var', v + K('OK 2'))
case('z1varbot', v + K('OK 2') + D(6))
case('z1varres', v + K('OK 2') + D(6) + RUN)
# 2-Sample t, Variable (the values as the runs before left them)
tv = p2v + RUN + K('PREVTAB') + kind(2, 2) + K('DOWN OK 2') + TOP + D(1)
case('t2form', tv)
case('t2mid', tv + D(6))
case('t2bot', tv + D(9))
case('t2res', tv + RUN)
case('t2res2', tv + RUN + K('PGDOWN'))
case('t2graph', tv + RUN + RUN)
case('t2gtools', tv + RUN + RUN + K('TOOLS'))
case('t2tval', tv + RUN + RUN + K('TOOLS 1'))
# 2-Sample t on the lists
tl = HT + kind(2, 2)
case('t2lpooled', tl + TOP + K('UP UP UP'))
case('poolpop', tl + TOP + K('UP UP UP OK'))
case('pres', tl + RUN)
case('pres2', tl + RUN + K('PGDOWN'))
tp = tl + TOP + K('UP UP UP OK 1')
case('poolon', tp)
case('pooledres', tp + RUN)
case('pooledres2', tp + RUN + K('PGDOWN'))
case('restools', tl + RUN + K('PGDOWN TOOLS'))
case('savedlg', tl + RUN + K('PGDOWN TOOLS 1'))
lr = HT + kind(2, 3)
case('lrform', lr)
case('lrres', lr + RUN)
case('lrres2', lr + RUN + K('PGDOWN'))
case('lrtools', lr + RUN + K('PGDOWN TOOLS'))
# goodness of fit: df = 6 comes from the regression test before it
gof = lr + RUN + K('PREVTAB') + kind(3, 1)
case('chisub', lr + RUN + K('PREVTAB') + TOP + K('DOWN OK 3'))
case('gofform', gof)
case('gofbot', gof + D(6))
case('gofres', gof + RUN)
case('gofgraph', gof + RUN + RUN)
case('goftools', gof + RUN + RUN + K('TOOLS'))
case('gofval', gof + RUN + RUN + K('TOOLS 1'))
# df = 2 typed in (the cursor goes on to CNTRB)
df2 = gof + D(3) + K('2 EXE')
case('df2form', df2)
case('df2res', df2 + RUN)
case('df2graph', df2 + RUN + RUN)
df1 = gof + D(3) + K('1 EXE')
case('df1res', df1 + RUN)
case('df1graph', df1 + RUN + RUN)
df10 = gof + D(3) + K('1 0 EXE')
case('df10res', df10 + RUN)
case('df10graph', df10 + RUN + RUN)
# the frame's df = 114 curve (any statistic far below it shades the same way)
case('df114graph', gof + D(3) + K('1 1 4 EXE') + RUN + RUN)
tw = HT + kind(3, 2)
case('twform', tw)
case('twerr', tw + TOP + RUN)
ff = HT + kind(4)
case('fform', ff)
case('fbot', ff + D(8))
case('fres', ff + RUN)
case('fres2', ff + RUN + K('PGDOWN'))
case('fgraph', ff + RUN + RUN)
case('ftools', ff + RUN + RUN + K('TOOLS'))
case('fval', ff + RUN + RUN + K('TOOLS 1'))
case('fval2', ff + RUN + RUN + K('TOOLS 1 RIGHT'))
# the F test typed in as Variable, degrees of freedom 3 and 20
fv = ff + RUN + K('PREVTAB') + TOP + D(2) + K('OK 2')
fvv = fv + D(3) + K('4 EXE DOWN 2 1 EXE')
case('fvform', fv)
case('fvfilled', fvv)
case('fvres', fvv + RUN)
case('fg2', fvv + RUN + RUN)
# one-way ANOVA: List 4 = the groups
ANL = LISTS + K('RIGHT RIGHT RIGHT 1 EXE 1 EXE 1 EXE 1 EXE 2 EXE 2 EXE 2 EXE 2 EXE LEFT LEFT LEFT NEXTTAB PGUP PGUP OK 3')
an = ANL + kind(5)
anf = an + D(2) + K('OK 4 EXE DOWN OK 2 EXE')
case('an1form', an)
case('howpop', ANL + kind(5) + D(1) + K('OK'))
case('an1filled', anf)
case('an1res', anf + RUN)
case('an1res_r', anf + RUN + K('RIGHT'))
case('an1res_r3', anf + RUN + K('RIGHT RIGHT RIGHT'))
case('an1res_r4', anf + RUN + K('RIGHT RIGHT RIGHT RIGHT'))
case('an1tools', anf + RUN + K('TOOLS'))
# two-way ANOVA: List 4 = factor A, List 5 = factor B
AN2L = LISTS + K('RIGHT RIGHT RIGHT 1 EXE 1 EXE 1 EXE 1 EXE 2 EXE 2 EXE 2 EXE 2 EXE RIGHT' + ' UP' * 8
                 + ' DOWN DOWN 1 EXE 1 EXE 2 EXE 2 EXE 1 EXE 1 EXE 2 EXE 2 EXE LEFT LEFT LEFT LEFT NEXTTAB PGUP PGUP OK 3')
an2 = AN2L + kind(5) + K('DOWN OK 2') + TOP + K('DOWN DOWN DOWN OK 4 EXE DOWN OK 5 EXE DOWN OK 2 EXE')
case('an2form', an2)
case('an2res', an2 + RUN)
case('an2resd2', an2 + RUN + K('DOWN DOWN DOWN'))
case('an2resr', an2 + RUN + K('RIGHT'))
case('an2graph', an2 + RUN + RUN)
case('an2gtools', an2 + RUN + RUN + K('TOOLS'))

# confidence intervals
def ci(a, b): return TOP + K('DOWN OK %s %s' % (a, b))
case('ciform', CI)
case('citop', CI + K('DOWN OK'))
case('cizsub', CI + K('DOWN OK 1'))
case('ciz1bot', CI + K('DOWN OK 1 1') + D(6))
c2 = CI + ci(1, 2)
case('ciz2form', c2)
case('ciz2res', c2 + RUN)
case('ciz2res2', c2 + RUN + K('PGDOWN'))
case('citools', c2 + RUN + K('PGDOWN TOOLS'))
# x = 15 and n = 20 typed in
cp = CI + ci(1, 3) + D(2) + K('1 5 EXE 2 0 EXE')
case('cip1filled2', cp)
case('cip1res', cp + RUN)
bad = CI + ci(1, 3) + D(2) + K('2 0 EXE 8 EXE')
case('cip1err', bad + TOP + D(1) + RUN)
c2t = CI + ci(2, 2)
cpool = HT + kind(2, 2) + TOP + K('UP UP UP OK 1') + TOP + K('OK 4') + ci(2, 2)
case('cit2form', cpool)
case('cit2bot', cpool + D(8))
case('cit2res', cpool + RUN)
case('cit2res2', cpool + RUN + K('PGDOWN'))
one = LISTS + K('NEXTTAB NEXTTAB PREVTAB PGUP PGUP OK 4')    # after 1-Variable: n = 8
c1t = one + ci(2, 1)
case('cit1form', c1t)
case('cit1var', c1t + K('DOWN OK 2'))
case('cit1varres', c1t + K('DOWN OK 2') + RUN)
case('ciz1var', one + ci(1, 1) + K('DOWN OK 2'))
case('ciz1varres', one + ci(1, 1) + K('DOWN OK 2') + RUN)

# ST3: Trace, y-Cal, pan and zoom on a statistics graph (real OS, emulator, 2 Dec 2026):
# List1 = 1..8, List2 = 2 4 5 4 5 7 8 9; Graph1 Scatter, Box Plot or LinearReg
ST3L = K("RIGHT LEFT 1 EXE 2 EXE 3 EXE 4 EXE 5 EXE 6 EXE 7 EXE 8 EXE RIGHT 2 EXE 4 EXE 5 EXE 4 EXE 5 EXE 7 EXE 8 EXE 9 EXE LEFT UP UP UP UP UP UP UP UP")
case('st3_scatter', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB"))
case('st3_trace', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2"))
case('st3_trace_r', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 RIGHT"))
case('st3_trace_rr', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 RIGHT RIGHT"))
case('st3_trace_l', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 LEFT"))
case('st3_trace_up', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 LEFT UP"))
case('st3_trace_down', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 LEFT UP DOWN"))
case('st3_trace_back', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK"))
case('st3_box', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB"))
case('st3_boxtr', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1"))
case('st3_boxtr_q1', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT"))
case('st3_boxtr_med', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT"))
case('st3_boxtr_q3', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT RIGHT"))
case('st3_boxtr_max', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT RIGHT RIGHT"))
case('st3_boxtr_end', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT RIGHT RIGHT RIGHT"))
case('st3_boxtr_left', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT RIGHT RIGHT RIGHT LEFT"))
case('st3_boxtr_up', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK 4 BACK NEXTTAB TOOLS 1 RIGHT RIGHT RIGHT RIGHT RIGHT LEFT UP"))
case('st3_lin', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB"))
case('st3_lintr', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS 2"))
case('st3_lintr_r', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS 2 RIGHT"))
case('st3_lintr_down', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS 2 RIGHT DOWN"))
case('st3_lintr_rr', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS 2 RIGHT DOWN RIGHT"))
case('st3_ycal_ask', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS DOWN DOWN DOWN DOWN DOWN OK OK"))
case('st3_ycal_typed', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS DOWN DOWN DOWN DOWN DOWN OK OK 3"))
case('st3_ycal', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE"))
case('st3_ycal_back', ST3L + K("NEXTTAB PGUP PGUP OK 2 DOWN OK OK DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN OK BACK NEXTTAB TOOLS DOWN DOWN DOWN DOWN DOWN OK OK 3 EXE EXE BACK"))
case('st3_full_tools', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK TOOLS"))
case('st3_pan', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK RIGHT"))
case('st3_zoomin', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK RIGHT PLUS"))
case('st3_zoomout', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK RIGHT PLUS MINUS"))
case('st3_zoom_menu', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK RIGHT PLUS MINUS TOOLS 3"))
case('st3_vw_back', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB TOOLS 2 BACK RIGHT PLUS MINUS TOOLS 4 BACK"))
# ST3: from the graph to its numbers: > opens "Select Type of Statistics", 2 = LinearReg,
# > again the Regression Graph tab, its Tools, Results > Tools > Save Function
case('st3_calcpick_lin', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2"))
case('st3_reggraph', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB"))
case('st3_drawreg_menu', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1"))
case('st3_drawreg', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1 1"))
case('st3_reggraph_tools', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1 1 TOOLS"))
case('st3_reggraph_back', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1 1 TOOLS BACK PREVTAB"))
case('st3_result_tools', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1 1 TOOLS BACK PREVTAB TOOLS"))
case('st3_savefn', ST3L + K("NEXTTAB PGUP PGUP OK 2 NEXTTAB NEXTTAB 2 NEXTTAB TOOLS 1 1 TOOLS BACK PREVTAB TOOLS 2"))

def q(im):
    a = np.asarray(im, int)
    return np.stack([a[..., 0] >> 3, a[..., 1] >> 2, a[..., 2] >> 3], axis=2)

# captured under another name
FRAME = {'cip1filled2': 'cip1filled'}
good = tot = pixels = 0
for name, keys in cases.items():
    if words and not any(w == name or w.endswith('*') and name.startswith(w[:-1]) for w in words):
        continue
    ref = 'stat2_frames/%s.png' % FRAME.get(name, name)
    if not os.path.exists(ref):
        continue
    r = subprocess.run(['../sim/build/sim'] + keys, capture_output=True, env=env, timeout=60)
    tot += 1
    if r.returncode or not r.stdout:
        print('%-16s sim failed %s %s' % (name, r.returncode, r.stderr[:200])); continue
    imb = Image.open(io.BytesIO(r.stdout)).convert('RGB')
    ima = Image.open(ref).convert('RGB')
    d = (q(ima) != q(imb)).any(axis=2)
    if name == 'savedlg':   # Casio's text cursor blinks (off in this frame): its box
        d[144:166, 286:306] = False
    if name == 'st3_ycal_ask':   # ST3: the same, in y-Cal's "X:" box
        d[121:141, 57:71] = False
    n = int(d.sum())
    good += n == 0; pixels += n
    box = ''
    if n:
        ys, xs = np.nonzero(d)
        box = '  x %d-%d y %d-%d' % (xs.min(), xs.max(), ys.min(), ys.max())
    print('%-16s %s%s' % (name, 'ok' if n == 0 else n, box))
    if sheet:
        s = Image.new('RGB', (1160, 216), (255, 0, 255))
        s.paste(ima, (0, 0)); s.paste(imb, (388, 0))
        dd = np.asarray(imb).copy(); dd[d] = (255, 128, 0)
        s.paste(Image.fromarray(dd), (776, 0))
        os.makedirs('conform/stat2', exist_ok=True)
        s.save('conform/stat2/%s.png' % name)
print('exact: %d of %d; differing pixels in the rest: %d' % (good, tot, pixels))
