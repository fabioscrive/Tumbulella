# 30 cartelle (5 serie da 6) e il cartellone, in PDF A4. Cambia il seme R per averne altre.
import sys,random,os
Q=os.path.dirname(os.path.abspath(__file__)); G=os.path.dirname(Q); sys.path[:0]=[G+'/grafica',G+'/strumenti']
import scene,pana; from smorfia import S
from PIL import Image
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.pagesizes import A4,landscape
from reportlab.lib.colors import HexColor as C
from reportlab.pdfbase import pdfmetrics; from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import ImageReader
pdfmetrics.registerFont(TTFont('slab',scene.FONT+'slab.ttf')); pdfmetrics.registerFont(TTFont('jer',scene.FONT+'jersey-10.ttf'))
R=random.Random(1229)
COLS=[list(range(1,10))]+[list(range(10*k,10*k+10)) for k in range(1,8)]+[list(range(80,91))]
def serie():
    """6 cartelle con tutti i numeri 1-90 una volta sola; 15 numeri per cartella, 1-3 per colonna, 5 per riga"""
    while True:
        cnt=[[1]*9 for _ in range(6)]; left=[len(c)-6 for c in COLS]; ok=True
        for c in sorted(range(9),key=lambda c:-left[c]):
            for _ in range(left[c]):
                o=[k for k in range(6) if sum(cnt[k])<15 and cnt[k][c]<3]
                if not o: ok=False;break
                m=min(sum(cnt[k]) for k in o); k=R.choice([k for k in o if sum(cnt[k])<=m+1]); cnt[k][c]+=1
            if not ok: break
        if not ok or any(sum(x)!=15 for x in cnt): continue
        pool=[R.sample(c,len(c)) for c in COLS]; cards=[]
        for k in range(6):
            for _ in range(400):
                rows=[0]*3; g=[[0]*9 for _ in range(3)]; good=True
                for c in sorted(range(9),key=lambda c:(-cnt[k][c],R.random())):
                    fr=[r for r in range(3) if rows[r]<5]
                    if len(fr)<cnt[k][c]: good=False;break
                    fr.sort(key=lambda r:(rows[r],R.random())); 
                    for r in fr[:cnt[k][c]]: g[r][c]=1; rows[r]+=1
                if good and rows==[5,5,5]: break
            else: ok=False;break
            for c in range(9):
                ns=sorted(pool[c].pop() for _ in range(cnt[k][c])); it=iter(ns)
                for r in range(3):
                    if g[r][c]: g[r][c]=next(it)
            cards.append(g)
        if ok: return cards
sets=[serie() for _ in range(5)]
# verifiche
seen=set(); rowsseen=set()
for s in sets:
    al=sorted(n for g in s for r in g for n in r if n); assert al==list(range(1,91))
    for g in s:
        t=tuple(sorted(n for r in g for n in r if n)); assert len(t)==15 and t not in seen; seen.add(t)
        for r in g: q=tuple(n for n in r if n); assert len(q)==5 and q not in rowsseen; rowsseen.add(q)
        for c in range(9):
            v=[g[r][c] for r in range(3) if g[r][c]]; assert v==sorted(v) and 1<=len(v)<=3 and all(n in COLS[c] for n in v)
print('cartelle ok',len(seen),'righe diverse',len(rowsseen))
import json; json.dump([g for s in sets for g in s],open(Q+'/cartelle.json','w')) # le stesse per le cartelle virtuali
L=scene.logo(); L=L.resize((L.size[0]*4,L.size[1]*4),0); LI=ImageReader(L); LR=L.size[1]/L.size[0]
PA=Image.fromarray(pana.render(1.0,-14,14)).crop((14,8,104,104)); PI=ImageReader(PA.resize((PA.size[0]*4,PA.size[1]*4),0)); PR=PA.size[1]/PA.size[0]
SC=[('A','#C4182C','#FBE9E7'),('B','#1560B0','#E6F0FA'),('C','#1B7F4B','#E6F4EC'),('D','#B8600A','#FCF0E0'),('E','#8A2A84','#F6E8F5')]
c=canvas.Canvas(Q+'/cartelle.pdf',pagesize=A4); c.setTitle("'A tumbulella! - Cartelle e cartellone"); c.setAuthor('Fabio Bisesti')
W,H=A4; cw,chh=20.6*mm,18.6*mm; bw=9*cw; hh=11*mm; bh=3*chh+hh; X=(W-bw)/2; slot=H/3
def card(x,y,g,si,k,num):
    _,col,tint=SC[si]; c.setFillColor(C(col)); c.roundRect(x-2*mm,y-2*mm,bw+4*mm,bh+4*mm,3*mm,stroke=0,fill=1)
    c.setFillColor(C('#FFFFFF')); c.rect(x,y+3*chh+1*mm,bw,hh-1*mm,stroke=0,fill=1)
    lw=46*mm; c.drawImage(LI,x+2*mm,y+3*chh+1.6*mm,lw,lw*LR,mask='auto')
    c.setFillColor(C(col)); c.setFont('jer',17); c.drawRightString(x+bw-3*mm,y+3*chh+3.9*mm,f'Serie {SC[si][0]}  -  Cartella {num}')
    for r in range(3):
        for q in range(9):
            a,b=x+q*cw,y+(2-r)*chh; n=g[r][q]; c.setFillColor(C('#FFFFFF' if n else tint)); c.setStrokeColor(C(col)); c.setLineWidth(1); c.rect(a,b,cw,chh,stroke=1,fill=1)
            if n: c.setFillColor(C('#1E1418')); c.setFont('slab',30); c.drawCentredString(a+cw/2,b+chh/2-10.6,str(n))
i=0
for si,s in enumerate(sets):
    for k,g in enumerate(s):
        p=i%3; y=H-(p+1)*slot+(slot-bh)/2; card(X,y,g,si,k,i+1)
        if p==2:
            c.setStrokeColor(C('#999999')); c.setLineWidth(.6); c.setDash(4,4)
            for q in(1,2): c.line(6*mm,q*slot,W-6*mm,q*slot)
            c.setDash(); c.showPage()
        i+=1
# cartellone
W2,H2=landscape(A4); c.setPageSize((W2,H2)); m=9*mm; top=25*mm; gx,gy=3*mm,3*mm; gw=(W2-2*m-gx)/10; gh=(H2-m-top-2*gy-2*mm)/9
c.drawImage(PI,m+2*mm,H2-top+.5*mm,20*mm/PR*.98,20*mm,mask='auto'); lw=92*mm; c.drawImage(LI,(W2-lw)/2,H2-top+3*mm,lw,lw*LR,mask='auto')
c.setFillColor(C('#C4182C')); c.setFont('jer',24); c.drawRightString(W2-m-2*mm,H2-top+8*mm,'Il cartellone')
def fit(t,f,sz,w):
    while pdfmetrics.stringWidth(t,f,sz)>w: sz-=.25
    return sz
def wrap(t,sz,w):
    ws=t.split(' '); 
    if pdfmetrics.stringWidth(t,'jer',sz)<=w: return [t]
    best=min(range(1,len(ws)),key=lambda k:max(pdfmetrics.stringWidth(' '.join(z),'jer',sz) for z in(ws[:k],ws[k:]))) if len(ws)>1 else 0
    return [' '.join(ws[:best]),' '.join(ws[best:])] if best else [t]
col6=['#C4182C','#1560B0','#1B7F4B','#B8600A','#8A2A84','#0E7C86']; mn=99
for n in range(1,91):
    r,q=divmod(n-1,10); bx=r//3*2+q//5; x=m+q*gw+(gx if q>4 else 0); y=H2-top-(r+1)*gh-(r//3)*gy; k=C(col6[bx])
    c.setFillColor(C('#FFFFFF')); c.setStrokeColor(k); c.setLineWidth(1); c.rect(x,y,gw,gh,stroke=1,fill=1)
    c.setFillColor(k); c.setFont('slab',24); c.drawCentredString(x+gw/2,y+gh-27,str(n))
    t=wrap(S[n][0].replace("''","' '"),10.5,gw-3); sz=min(fit(z,'jer',10.5,gw-3) for z in t); mn=min(mn,sz); c.setFillColor(C('#1E1418')); c.setFont('jer',sz)
    for a,z in enumerate(t): c.drawCentredString(x+gw/2,y+(3.4+(len(t)-1-a)*8.8 if len(t)>1 else 7.5),z)
for bx in range(6):
    r0=bx//2; q0=bx%2; x=m+q0*(5*gw+gx); y=H2-top-(r0*3+3)*gh-r0*gy; c.setStrokeColor(C(col6[bx])); c.setLineWidth(2.6); c.rect(x,y,5*gw,3*gh,stroke=1,fill=0)
c.showPage(); c.save(); print('corpo minimo',mn)
