from PIL import Image,ImageDraw,ImageFont
import numpy as np, os
FONT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'font','')
K=8;W,H=92,104
O=(28,14,28,255); WH=(248,244,232,255); WS=(208,208,224,255); SK=(240,184,136,255); SD=(208,136,96,255); SH=(255,216,176,255); AZ=(24,136,224,255); AD=(16,88,168,255); AL=(96,192,248,255); BK=(40,28,40,255); GR=(88,72,88,255); RD=(168,32,48,255)
def make():
    im=Image.new('RGBA',(W*K,H*K)); d=ImageDraw.Draw(im); s=lambda p:[(x*K,y*K) for x,y in p]
    def poly(p,f,o=1.4): d.polygon(s(p),fill=f); o and d.line(s(p+[p[0],p[1]]),fill=O,width=int(o*K),joint='curve')
    def ell(a,b,c,e,f,o=1.4): d.ellipse((a*K,b*K,c*K,e*K),fill=f,outline=O if o else None,width=int(o*K))
    # maglia azzurra
    poly([(10,104),(14,78),(30,68),(62,68),(80,78),(86,104)],AZ); poly([(10,104),(14,78),(22,74),(22,104)],AD,0); d.line(s([(24,104),(24,76)]),fill=AD,width=K); d.line(s([(34,71),(60,71)]),fill=AL,width=2*K)
    poly([(34,67),(47,80),(60,67)],WH); poly([(38,64),(47,75),(56,64)],SK)
    f=ImageFont.truetype(FONT+'slab.ttf',22*K); d.text((48*K,92*K),'10',font=f,fill=WH,anchor='mm',stroke_width=K,stroke_fill=AD)
    # testa di Fabio: stesso disegno dell'avatar, piu' grande e con la bocca aperta
    import avat
    Z,ox,oy=2.6,3.6,-1.5; cnt=[0]
    class P:
        def __getattr__(self,n):
            f=getattr(d,n)
            def g(xy,fill=None,w=0,o=None,**k):
                cnt[0]+=1
                if cnt[0]<=11: return          # salta sfondo e maglietta
                if isinstance(w,tuple): w,o=(o or 1),w
                p=[((x*Z+ox)*K,(y*Z+oy)*K) for x,y in xy]; lw=max(1,int(w*Z*.62*K))
                if n=='line': d.line(p,fill=fill,width=lw,joint='curve')
                elif n=='polygon': d.polygon(p,fill=fill); (o and d.line(p+[p[0],p[1]],fill=o,width=lw,joint='curve'))
                elif n in('pieslice','chord'): f(p,fill=fill,**k)
                else: f(p,fill=fill,outline=o,width=lw if o else 0)
            return g
    avat.fabio(P())
    T=lambda q:[(x*Z+ox,y*Z+oy) for x,y in q]
    d.line(s(T([(15,23.1),(22,22.8)])),fill=(216,160,128,255),width=int(3*K))
    poly(T([(15.2,21.7),(18.6,22.1),(22,21.4),(21.4,24),(18.6,25.4),(16,24.2)]),RD,1.1); poly(T([(16,22),(18.6,22.4),(21.2,21.9),(20.8,22.8),(18.6,23.2),(16.4,22.9)]),WH,0)
    # mano col pollice in su
    poly([(2,92),(4,82),(10,79),(18,81),(19,90),(16,98),(6,98)],SK); poly([(6,82),(5,70),(8,67),(11,69),(12,80)],SK); [d.line(s([(12,y),(18,y)]),fill=SD,width=K) for y in(85.5,90,94)]
    a=np.asarray(im.resize((W,H),Image.BOX)).copy(); m=a[...,3]>120
    big=np.asarray(im).reshape(H,K,W,K,4).astype(float); al=big[...,3:]/255; c=(big[...,:3]*al).sum((1,3))/np.maximum(al.sum((1,3)),1e-6)
    q=Image.fromarray(c.clip(0,255).astype(np.uint8)).quantize(32,dither=0).convert('RGB'); return Image.fromarray(np.dstack([np.asarray(q),np.where(m,255,0).astype(np.uint8)]))
if __name__=='__main__': make().resize((W*6,H*6),0).save('numero10.png')
