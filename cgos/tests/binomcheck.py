import subprocess, random
from fractions import Fraction as F
from math import comb
subprocess.check_call(['gcc','-O1','-I','src','-o','/tmp/binomharness','tests/binomharness.c','src/binomtest.c','-lm'])
rnd = random.Random(3); bad = 0; N = 400
for i in range(N):
    n = rnd.choice([5,10,12,20,25,30,50,100,500]); p = rnd.choice(['0.05','0.1','0.15','0.2','0.25','0.3','0.4','0.5','0.6','0.75','0.9'])
    a = rnd.choice(['0.01','0.02','0.05','0.1']); t = rnd.choice([-1,1,2]); x = rnd.randint(0, n)
    o = subprocess.run(['/tmp/binomharness',str(x),str(n),p,a,str(t)],capture_output=True,text=True).stdout.split()
    P, lo, hi = float(o[0]), int(o[1]), int(o[2])
    pf, af = F(p), F(a)
    pm = [comb(n, k) * pf**k * (1-pf)**(n-k) for k in range(n+1)]
    cdf = [sum(pm[:k+1]) for k in range(n+1)]          # P(X<=k)
    sf = [sum(pm[k:]) for k in range(n+1)] + [F(0)]    # P(X>=k)
    aa = af/2 if t == 2 else af
    lo_ref = max([-1] + [c for c in range(n+1) if cdf[c] <= aa])
    hi_ref = min([n+1] + [c for c in range(n+1) if sf[c] <= aa])
    if t == -1: P_ref = cdf[x]; hi_ref = n+1
    elif t == 1: P_ref = sf[x]; lo_ref = -1
    else: P_ref = cdf[x] if x < n*pf else sf[x]
    # a boundary probability within 1e-12 of alpha is a tie doubles cannot settle: skip those
    tie = any(abs(float(v - aa)) < 1e-12 for v in cdf + sf)
    if abs(P - float(P_ref)) > 1e-9 or ((lo != lo_ref or hi != hi_ref) and not tie):
        bad += 1; print('BAD', x, n, p, a, t, o, float(P_ref), lo_ref, hi_ref)
print('passed %d of %d' % (N - bad, N))
