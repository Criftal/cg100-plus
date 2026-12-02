"""Casio-HOME-style icons for add-ins (92x64, unselected + selected), drawn
with flat shapes in Casio's icon colours. Selected = Casio's own mapping and
black rounded box, measured from the real HOME cells."""
from PIL import Image, ImageDraw
import sys
BG=(248,252,248); NAVY=(8,40,128); OR=(240,84,0); LB=(0,108,232); BK=(0,0,0)
SEL={BG:BK, NAVY:BG, BK:BG, OR:(248,164,24), LB:(144,208,248)}
PAL=[BG,NAVY,OR,LB,BK]
S=8
ref=Image.open('a/home_sel.png').convert('RGB').crop((17*92,0,18*92,44))
refu=Image.open('a/home_u2.png').convert('RGB').crop((92,0,184,44))
# box mask rows 5..42: per row, extent of pixels that are not background in the selected cell
box=[]
for y in range(44):
    xs=[x for x in range(92) if ref.getpixel((x,y))!=(248,252,248)]
    box.append((xs[0],xs[-1]) if xs and 5<=y<=42 else None)

def snap(img):
    out=Image.new('RGB',(92,64),BG)
    small=img.resize((92,64),Image.BOX)
    big=img.load()
    for y in range(64):
        for x in range(92):
            # majority colour of the SxS block
            from collections import Counter
            c=Counter(big[x*S+i,y*S+j] for i in range(S) for j in range(S)).most_common(1)[0][0]
            out.putpixel((x,y),c)
    return out

def finish(draw_fn, name):
    big=Image.new('RGB',(92*S,64*S),BG); d=ImageDraw.Draw(big)
    draw_fn(d, lambda v: v*S)
    u=snap(big)
    s=u.copy()
    for y in range(64):
        for x in range(92):
            p=u.getpixel((x,y))
            inbox = box[y] is not None and box[y][0]<=x<=box[y][1] if y<44 else False
            if inbox: s.putpixel((x,y), SEL.get(p,p))
    u.save(name+'-uns.png'); s.save(name+'-sel.png')
    return u,s

def apple(d,k):
    # body: two overlapping circles + bite on the right
    d.ellipse([k(27),k(13),k(47),k(40)],fill=NAVY)
    d.ellipse([k(39),k(13),k(59),k(40)],fill=NAVY)
    d.polygon([k(41),k(14),k(46),k(18),k(51),k(14)],fill=BG)   # dimple at the top
    d.polygon([k(40),k(39),k(46),k(36),k(52),k(39),k(46),k(41)],fill=BG)  # dimple at the bottom
    d.rectangle([k(41.5),k(7),k(44),k(16)],fill=BK)          # stem
    d.polygon([k(44),k(12), k(52),k(5), k(58),k(7), k(50),k(13)],fill=OR)  # leaf
def skull(d,k):
    d.ellipse([k(28),k(6),k(64),k(36)],fill=NAVY)            # cranium
    d.rounded_rectangle([k(34),k(26),k(58),k(41)],radius=k(3),fill=NAVY)  # jaw
    d.ellipse([k(33),k(17),k(43),k(27)],fill=OR)             # eyes
    d.ellipse([k(49),k(17),k(59),k(27)],fill=OR)
    d.polygon([k(46),k(26),k(43),k(31),k(49),k(31)],fill=BG)  # nose
    for x in (38,43,48,53):                                  # teeth gaps
        d.rectangle([k(x),k(34),k(x+1),k(41)],fill=BG)
a=finish(apple,'ba'); b=finish(skull,'doom')
W=Image.new('RGB',(92*6,64),BG)
for i,im in enumerate([a[0],a[1],b[0],b[1],refu,ref.resize((92,44))]): W.paste(im,(i*92,0))
W.resize((92*6*3,64*3),Image.NEAREST).save('icons-preview.png')
