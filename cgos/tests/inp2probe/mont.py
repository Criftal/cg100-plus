import sys
from PIL import Image, ImageChops
D='/tmp/inp2'
names=sys.argv[2:]; out=sys.argv[1]
def far(a,b): return sum(1 for v in ImageChops.difference(a,b).convert('L').getdata() if v>16)
sh=Image.new('RGB',(776,len(names)*220),'red')
for r,n in enumerate(names):
    s=Image.open('%s/s/%s.png'%(D,n)).convert('RGB')
    es=[Image.open('%s/e/%s%s.png'%(D,n,ab)).convert('RGB') for ab in 'ab']
    e=min(es,key=lambda x:far(x,s))
    sh.paste(e,(0,r*220)); sh.paste(s,(392,r*220))
sh.save(out)
