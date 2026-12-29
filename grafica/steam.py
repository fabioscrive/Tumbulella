# Immagini per la libreria di Steam: copertina, banner, sfondo, logo e icona.
import math,os,random
import numpy as np
from PIL import Image,ImageDraw,ImageFont
import scene,pana
O=scene.OUT; D=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'pacchetto','immagini-steam')
def panariello(px,spin,tilt,pitch):
    s,pana.S=pana.S,px//4*4; im=Image.fromarray(pana.render(spin,tilt,pitch,scale=px*.78)); pana.S=s; return im
def tavolo(im,y0,cx,passo):
    w,h=im.size; p=im.load()
    for y in range(y0+1,h):
        s=1+(y-y0)/40
        for x in range(w):
            u=(x-cx)/s; q=int(math.floor(u/passo))%2; r=int(math.floor(math.log(s)*11))%2; p[x,y]=[(248,232,216),(224,88,88),(200,32,48)][q+r]
    d=ImageDraw.Draw(im); d.line((0,y0-1,w,y0-1),fill=O); d.line((0,y0,w,y0),fill=(255,248,232))
def ombra(im,cx,cy,rx,ry):
    p=im.load()
    for y in range(max(0,int(cy-ry)),min(im.size[1],int(cy+ry)+1)):
        for x in range(max(0,int(cx-rx)),min(im.size[0],int(cx+rx)+1)):
            if ((x-cx)/rx)**2+((y-cy)/ry)**2<1 and (x+y)%2: p[x,y]=(88,16,40)
def fuochi(im,L):
    p=im.load(); w,h=im.size
    for cx,cy,R,c1,c2 in L:
        for ring,(rr,c) in enumerate(((1,c1),(.66,c2),(.34,c1))):
            for i in range(24):
                a=i*math.pi/12+ring*.13
                for k,g in((0,1),(1,.7),(2,.45)):
                    x=int(cx+math.cos(a)*(R*rr-k*2)); y=int(cy+math.sin(a)*(R*rr-k*2)+k*.5)
                    if 0<=x<w and 0<=y<h:
                        b=p[x,y]; p[x,y]=tuple(int(c[j]*g+b[j]*(1-g)) for j in range(3))
def luminarie(im,passo=60):
    w=im.size[0]; d=ImageDraw.Draw(im); C=[(255,64,64),(255,216,64),(96,232,96),(96,176,255)]; n=0
    for x0 in range(-20,w,passo):
        d.line([(x0+t,int(2+9*math.sin(math.pi*t/passo))) for t in range(passo+1)],fill=O)
        for t in range(6,passo,12):
            x,y=x0+t,int(3+9*math.sin(math.pi*t/passo)); d.rectangle((x-1,y,x+1,y+3),fill=O); d.rectangle((x-1,y+1,x+1,y+3),fill=C[n%4]); d.point((x-1,y+1),(255,255,255)); d.point((x,y+4),C[n%4]); n+=1
def num(im,n,x,y,s=1.,rot=0):
    b=scene.tok_big(n)
    if rot: b=b.rotate(rot,Image.NEAREST,expand=True)
    if s!=1: b=b.resize((int(b.size[0]*s),int(b.size[1]*s)),Image.NEAREST)
    im.paste(b,(int(x-b.size[0]/2),int(y-b.size[1]/2)),b)
def testo(im,cx,y,t,sz=20,c=(255,240,208)):
    f=ImageFont.truetype(scene.FONT+'jersey-10.ttf',sz); d=ImageDraw.Draw(im); d.fontmode='1'; x=int(cx-f.getlength(t)/2)
    for i in(-1,0,1):
        for j in(-1,0,1,2): d.text((x+i,y+j),t,O,font=f)
    d.text((x,y),t,c,font=f)
G,R_,B,Y,V=(112,240,120),(255,96,96),(112,192,255),(255,224,96),(255,136,216)
def copertina():
    im=scene.bay(200,214,158,21,(166,96,11)); o=Image.new('RGB',(200,300)); o.paste(im,(0,0)); fuochi(o,[(30,104,20,R_,Y),(104,96,14,B,(255,255,255)),(176,128,13,V,Y)]); luminarie(o)
    tavolo(o,208,100,14); a=scene.logo("'A",40); b=scene.logo('TUMBULELLA!',22); o.paste(a,((200-a.size[0])//2,9),a); o.paste(b,((200-b.size[0])//2,52),b)
    ombra(o,102,258,74,12); num(o,90,28,190,.62,14); num(o,25,174,186,.62,-12)
    p=panariello(172,1.0,-10,14); o.paste(p,(16,103),p); num(o,48,38,254,.8,8); num(o,77,162,250,.86,-8); testo(o,100,278,'di Fabio Bisesti'); return o
def banner():
    im=scene.bay(460,150,112,31,(134,38,10)); o=Image.new('RGB',(460,215)); o.paste(im,(0,0)); fuochi(o,[(196,92,17,R_,Y),(232,70,10,G,B),(414,88,17,V,Y)]); luminarie(o); tavolo(o,146,90,14)
    ombra(o,86,192,62,10); p=panariello(160,1.0,-10,14); o.paste(p,(6,46),p); l=scene.logo(); o.paste(l,(158,16),l); testo(o,304,70,'di Fabio Bisesti')
    for n,x,r in((77,196,10),(48,262,-6),(25,328,5),(90,394,-9)): num(o,n,x,166,.72,r)
    return o
def sfondo():
    im=scene.bay(480,124,92,41,(300,26,10)); o=Image.new('RGB',(480,155)); o.paste(im,(0,0)); fuochi(o,[(60,44,19,R_,Y),(150,34,14,B,(255,255,255)),(226,58,15,G,Y),(452,40,15,V,Y)]); luminarie(o); tavolo(o,118,390,14)
    ombra(o,388,143,52,8); num(o,90,300,112,.5,12); p=panariello(128,1.0,-10,14); o.paste(p,(324,22),p); num(o,48,322,128,.56,-8); num(o,77,452,124,.6,-10); return o
def icona():
    o=scene.bay(128,100,74,51,(24,24,8)); im=Image.new('RGB',(128,128)); im.paste(o,(0,0)); tavolo(im,96,64,12); p=panariello(116,1.0,-16,14); im.paste(p,(-4,4),p); num(im,77,92,88,.76); return im
def salva():
    os.makedirs(D,exist_ok=True); q=scene.q15
    for n,im,k in(('copertina',copertina(),3),('banner',banner(),2),('sfondo',sfondo(),4),('icona',icona(),4),('logo',scene.logo(),4)):
        im=q(im.convert('RGBA')) if n=='logo' else q(im); im=im.resize((im.size[0]*k,im.size[1]*k),Image.NEAREST)
        if n!='logo': im=im.convert('RGB').quantize(256,dither=0)
        im.save(f'{D}/{n}.png',optimize=True); print(n,im.size)
if __name__=='__main__': salva()
