from PIL import Image,ImageDraw,ImageFont
import numpy as np, math, os
FONT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'font','')
W,H=320,200
BAY=np.array([[0,32,8,40,2,34,10,42],[48,16,56,24,50,18,58,26],[12,44,4,36,14,46,6,38],[60,28,52,20,62,30,54,22],[3,35,11,43,1,33,9,41],[51,19,59,27,49,17,57,25],[15,47,7,39,13,45,5,37],[63,31,55,23,61,29,53,21]])/64
OUT=(28,14,28)
def grad(w,h,cols):
    a=np.zeros((h,w,3),np.uint8)
    for y in range(h):
        t=y/max(h-1,1)*(len(cols)-1); i=min(int(t),len(cols)-2); f=t-i
        m=f>BAY[y%8,np.arange(w)%8]*.96+.02
        a[y]=np.where(m[:,None],cols[i+1],cols[i])
    return a
def bay(w,h,hor,seed=3,moon=None):
    """golfo di Napoli di notte"""
    rng=np.random.default_rng(seed)
    a=np.concatenate([grad(w,hor,[(16,16,56),(24,24,80),(40,40,112),(80,56,136),(152,80,136),(224,128,120)]),grad(w,h-hor,[(72,64,136),(40,48,112),(24,32,88)])])
    im=Image.fromarray(a); d=ImageDraw.Draw(im)
    for _ in range(w*hor//170):
        x,y=int(rng.integers(w)),int(rng.integers(int(hor*.6))); d.point((x,y),[(255,255,255),(200,200,255),(255,232,176)][int(rng.integers(3))])
    if moon:
        x,y,r=moon; d.ellipse((x-r-2,y-r-2,x+r+2,y+r+2),fill=(56,56,120)); d.ellipse((x-r,y-r,x+r,y+r),fill=(248,240,208)); d.ellipse((x-r//2,y-r//3,x-r//2+r//3,y),fill=(216,208,184)); d.point((x+1,y+r//2),(216,208,184))
    # Vesuvio
    cx=int(w*.62); hh=int(hor*.50); ww=w*.52
    for x in range(w):
        u=(x-cx)/ww
        if abs(u)<1:
            cone=1.12*max(0,1-abs(u)*1.02)**2.1
            somma=.80*max(0,1-abs(u+.26)*1.12)**2.0 if u<-.26 else .80*max(0,1-abs(u+.26)*3.4)
            y1=hh*min(max(cone,somma),.90+.02*math.sin(u*60))
            for y in range(int(hor-y1),hor):
                q=(y-(hor-y1))/max(y1,1); lit=(u<0)*.25+.35*(math.sin(x*.7+y*.35)>.55)
                d.point((x,y),(96,64,120) if lit>BAY[y%8,x%8]*.8+.1 else (64,44,96) if q<.55 else (48,36,80))
    # luci della costa
    for x in range(0,w):
        k=2+int(2.5*abs(math.sin(x*.21))+1.5*abs(math.sin(x*.53+1)))
        d.line((x,hor-k,x,hor),fill=(32,24,56))
        if rng.random()<.55: d.point((x,hor-int(rng.integers(0,k+1))),[(255,216,112),(255,184,72),(255,240,184)][int(rng.integers(3))])
    for _ in range((h-hor)*w//46):
        x,y=int(rng.integers(w)),int(rng.integers(hor+1,h)); c=(255,200,104) if rng.random()<.35 else (104,96,176); d.line((x,y,x+int(rng.integers(1,4)),y),fill=c)
    if moon:
        for y in range(hor+1,h,2): r=int(rng.integers(1,5)); d.line((moon[0]-r,y,moon[0]+r,y),fill=(232,224,200))
    return im
def wood(w,h,base,seed=1,plank=None):
    rng=np.random.default_rng(seed); a=np.zeros((h,w,3),np.uint8); xs=np.arange(w)
    ph=rng.uniform(0,6,h)
    for y in range(h):
        n=np.sin(xs*.045+np.sin(y*.5)*1.3)+np.sin(y*1.9+np.sin(xs*.03)*2)
        i=np.clip(((n+2)/4*3+BAY[y%8,xs%8]*.8-.4),0,2.99).astype(int); a[y]=np.array(base)[i]
    im=Image.fromarray(a); d=ImageDraw.Draw(im)
    if plank:
        for y in range(plank-1,h,plank): d.line((0,y,w,y),fill=OUT if 0 else tuple(int(c*.45) for c in base[0]))
    return im
WD=[(96,52,32),(128,72,40),(160,96,52)]; WDK=[(64,32,28),(80,44,32),(100,56,36)]
def frame(d,x0,y0,x1,y1):
    for i,c in enumerate([OUT,(216,152,48),(255,224,128),(136,80,24),OUT]): d.rectangle((x0+i,y0+i,x1-i,y1-i),outline=c)
def cloth(w,h):
    a=np.zeros((h,w,3),np.uint8); y,x=np.mgrid[:h,:w]
    a[:]=(16,88,72); a[((x+y)%2==0)]=(16,80,68)
    m=((x%20-10)**2+(y%18-9)**2)
    a[(np.abs(x%20-10)+np.abs(y%18-9)==9)]=(24,104,84)
    return Image.fromarray(a)
def game():
    im=Image.new('RGB',(W,H))
    # muro
    wall=grad(116,118,[(152,72,64),(168,88,72),(184,104,80)]); im.paste(Image.fromarray(wall),(0,0)); d=ImageDraw.Draw(im)
    for y in range(0,100,9):
        for x in range((y//9%2)*6,116,12): d.point((x+3,y+4),(208,136,96)); d.point((x+2,y+5),(208,136,96)); d.point((x+4,y+5),(208,136,96)); d.point((x+3,y+6),(208,136,96))
    # finestra ad arco sul golfo (a sinistra: a destra resta il muro per la bandiera)
    wi=52; b=bay(wi,70,50,5,(11,14,5)); m=Image.new('1',(wi,70)); md=ImageDraw.Draw(m); md.rectangle((0,22,wi-1,69),fill=1); md.pieslice((0,0,wi-1,46),180,360,fill=1)
    o=Image.new('1',(wi+10,80)); od=ImageDraw.Draw(o); od.rectangle((0,27,wi+9,79),fill=1); od.pieslice((0,0,wi+9,54),180,360,fill=1)
    ox,oy=6,17; d.bitmap((ox,oy),o,fill=OUT)
    d.bitmap((ox+1,oy+1),o.resize((wi+8,78)),fill=(232,216,184)); d.bitmap((ox+4,oy+4),m.resize((wi+2,72)),fill=(136,104,88)); im.paste(b,(ox+5,oy+5),m)
    # maioliche
    for x in range(0,116,10):
        d.rectangle((x,99,x+9,108),fill=(240,240,232),outline=(72,104,176)); d.ellipse((x+2,101,x+7,106),fill=(48,96,200)); d.point((x+4,103),(248,208,72)); d.point((x+5,104),(248,208,72)); d.point((x+4,104),(248,208,72)); d.point((x+5,103),(248,208,72))
    d.line((0,98,115,98),fill=OUT); d.line((0,109,115,109),fill=OUT)
    # tavolo con tovaglia rossa a quadri
    for y in range(110,166):
        s=1+(y-110)/56
        for x in range(116):
            u=(x-58)/s; q=int(math.floor(u/7))%2; r=int(math.floor(math.log(s)*13))%2
            im.putpixel((x,y),[(248,232,216),(224,88,88),(200,32,48)][q+r])
    d.line((0,110,115,110),fill=(255,248,232))
    # ombra del panariello
    for y in range(134,150):
        for x in range(14,102):
            if ((x-58)/44)**2+((y-141)/7.5)**2<1 and (x+y)%2: im.putpixel((x,y),(88,16,40))
    # panno verde per i numeri
    c=cloth(204,166); im.paste(c,(116,0)); d=ImageDraw.Draw(im); frame(d,116,0,319,165)
    # legno in basso
    im.paste(wood(320,34,WDK,4,17),(0,166)); d=ImageDraw.Draw(im); d.line((0,166,319,166),fill=OUT); d.line((0,167,319,167),fill=(152,92,52))
    return im
def title():
    im=bay(320,150,112,11,(20,88,9)); o=Image.new('RGB',(W,H)); o.paste(im,(0,0)); d=ImageDraw.Draw(o)
    # balcone / tavolo
    for y in range(146,200):
        s=1+(y-146)/40
        for x in range(320):
            u=(x-84)/s; q=int(math.floor(u/12))%2; r=int(math.floor(math.log(s)*11))%2
            o.putpixel((x,y),[(248,232,216),(224,88,88),(200,32,48)][q+r])
    d.line((0,145,319,145),fill=OUT); d.line((0,146,319,146),fill=(255,248,232))
    for y in range(172,194):
        for x in range(28,136):
            if ((x-82)/52)**2+((y-182)/9)**2<1 and (x+y)%2: o.putpixel((x,y),(88,16,40))
    # luminarie
    for k,x0 in enumerate(range(-20,320,60)):
        pts=[(x0+t,int(2+9*math.sin(math.pi*t/60))) for t in range(61)]; d.line(pts,fill=OUT)
    return o
BULB=[(x0+t,int(2+9*math.sin(math.pi*t/60))) for x0 in range(-20,320,60) for t in range(6,60,12)]
def logo(txt="'A TUMBULELLA!",size=30):
    f=ImageFont.truetype(FONT+'slab.ttf',size)
    K=1; w=int(f.getlength(txt))+10; h=16+size
    m=Image.new('L',(w,h)); d=ImageDraw.Draw(m); d.fontmode='1'; d.text((4,2),txt,255,font=f); a=np.asarray(m)>127
    # arco leggero
    b=np.zeros_like(a)
    for x in range(w):
        dy=int(round(5*((x-w/2)/(w/2))**2)); b[dy:,x]=a[:h-dy,x]
    ys=np.where(b.any(1))[0]; y0,y1=ys[0],ys[-1]
    out=np.zeros((h+4,w+4,4),np.uint8)
    def dil(x,r):
        p=np.pad(x,((2,2),(2,2))) if x.shape==(h,w) else x; q=p.copy()
        for _ in range(r):
            q=q|np.roll(q,1,0)|np.roll(q,-1,0)|np.roll(q,1,1)|np.roll(q,-1,1)
        return q
    pb=np.pad(b,2); o1=dil(b,2); sh=np.roll(np.roll(o1,2,0),1,1)
    out[sh]=(*OUT,255); out[o1]=(*OUT,255); out[dil(b,1)]=(136,16,48,255)
    cols=[(255,248,216),(255,232,120),(255,192,56),(240,136,32),(224,72,40),(255,176,72),(255,232,144)]
    g=grad(w+4,h+4,cols); 
    G=grad(w+4,y1-y0+1,cols); full=np.zeros((h+4,w+4,3),np.uint8); full[y0+2:y1+3]=G
    out[pb]=np.concatenate([full[pb],np.full((pb.sum(),1),255,np.uint8)],1)
    hi=pb&~np.roll(pb,1,0); out[hi]=(255,255,255,255)
    return Image.fromarray(out)
DIG={'0':["01110","11011","11011","11011","11011","11011","01110"],'1':["00110","01110","00110","00110","00110","00110","01111"],'2':["01110","11011","00011","00110","01100","11000","11111"],'3':["11110","00011","00011","01110","00011","00011","11110"],'4':["00011","00111","01111","11011","11111","00011","00011"],'5':["11111","11000","11110","00011","00011","11011","01110"],'6':["01110","11000","11000","11110","11011","11011","01110"],'7':["11111","00011","00110","00110","01100","01100","01100"],'8':["01110","11011","11011","01110","11011","11011","01110"],'9':["01110","11011","11011","01111","00011","00011","01110"]}
def tok_small(n):
    S=17;im=Image.new('RGBA',(S,S+1)); p=im.load(); c=(S-1)/2
    for y in range(S+1):
        for x in range(S):
            r=math.hypot(x-c,y-c); r2=math.hypot(x-c,y-1-c)
            if r<=8.4:
                p[x,y]=(*OUT,255) if r>7.6 else (*((232,56,56) if y<7 else (200,24,40)),255) if r>5.9+.0 and not(abs(y-c)<=3.5 and abs(x-c)<=5.6) else (*((255,244,216) if y<9 else (240,220,176)),255)
            elif r2<=8.4: p[x,y]=(*OUT,255)
    s=str(n); w=len(s)*6-1; x0=int(c-w/2+.6)
    for i,ch in enumerate(s):
        for y,row in enumerate(DIG[ch]):
            for x,b in enumerate(row):
                if b=='1': p[x0+i*6+x,5+y]=(168,0,24,255)
    return im
def tok_big(n):
    K=4;S=84;T=10; im=Image.new('RGBA',((S+2)*K,(S+T+2)*K)); d=ImageDraw.Draw(im)
    def el(x0,y0,x1,y1,c): d.ellipse((x0*K,y0*K,x1*K,y1*K),fill=c)
    el(0,T,S+1,S+T+1,OUT); d.rectangle((0,(S/2)*K,(S+1)*K,(S/2+T)*K),fill=OUT)
    el(1,T,S,S+T,(152,96,48)); d.rectangle((K,(S/2)*K,S*K,(S/2+T)*K),fill=(152,96,48))
    side=im.copy(); el(0,0,S+1,S+1,OUT); el(1,1,S,S,(208,24,40)); el(8,8,S-7,S-7,(255,240,204))
    im=im.resize((S+2,S+T+2),Image.BOX); a=np.asarray(im).copy(); a[...,3]=np.where(a[...,3]>120,255,0)
    c=(S+1)/2
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            if a[y,x,3]==0: continue
            r=math.hypot(x-c,y-c); b=BAY[y%8,x%8]
            if r<S/2-.8:
                l=(-(x-c)-(y-c))/S+.1
                if r>S/2-7: col=[(144,8,40),(184,16,40),(216,32,48),(248,88,80)][int(np.clip(2+l*2.2+b-.5,0,3))]
                else:
                    g=math.sin(x*.05+math.sin(y*.45+math.sin(x*.06)*1.2)*1.1)
                    col=[(232,200,144),(248,224,176),(255,240,208),(255,248,228)][int(np.clip(1.9+l*1.2+(.5 if g>.8 else 0)*-1+(b-.5)*.8,0,3))]
                if S/2-7.6<r<=S/2-6.6: col=(136,8,36)
                a[y,x,:3]=col
            elif y>c and r>S/2+.4 and a[y,x,2]>30:
                l=(x-c)/S; col=[(112,64,36),(144,88,44),(184,124,68),(216,160,96)][int(np.clip(1.7-l*3+(b-.5)+(.6 if x%7==2 else 0),0,3))]; a[y,x,:3]=col
    im=Image.fromarray(a); s=str(n); f=ImageFont.truetype(FONT+'slab.ttf',42 if len(s)>1 else 50)
    m=Image.new('L',im.size); d=ImageDraw.Draw(m); d.fontmode='1'; bb=f.getbbox(s); w=bb[2]-bb[0];h=bb[3]-bb[1]; x=int(c-w/2-bb[0]+.5); y=int(c-h/2-bb[1]+.5); d.text((x,y),s,255,font=f)
    k=np.asarray(m)>127; a=np.asarray(im).copy()
    sh=np.roll(np.roll(k,1,0),1,1)&~k; a[sh,:3]=(120,8,32); a[k,:3]=(200,16,40); hi=k&~np.roll(np.roll(k,1,0),1,1); a[hi,:3]=(240,72,72)
    return Image.fromarray(a)
def flag(kind):
    w,h=39,27; im=Image.new('RGBA',(w,h),(0,0,0,255)); d=ImageDraw.Draw(im)
    if kind=='it':
        for i,c in enumerate([(0,144,72),(248,248,240),(208,40,48)]): d.rectangle((i*13,0,i*13+12,h),fill=c)
    else:
        d.rectangle((0,0,w,h),fill=(136,208,248)); d.rectangle((0,0,w,1),fill=(248,248,248)); d.rectangle((0,h-2,w,h),fill=(248,248,248))
        sh=lambda e,c: d.polygon([(8-e,2-e),(30+e,2-e),(30+e,14),(28+e,19),(24+e,22+e//2),(19,24+e),(14-e,22+e//2),(10-e,19),(8-e,14)],fill=c)
        sh(1,(248,248,248)); sh(0,(8,104,200)); d.line((9,3,29,3),fill=(72,160,232)); d.line((9,3,9,14),fill=(72,160,232))
        for dx,dy,c in((1,1,(8,48,120)),(0,0,(255,216,48))):
            for y in range(13):
                for x in range(11):
                    if x<3 or x>7 or abs(x-(1.5+y*.62))<1.8: d.point((14+x+dx,6+y+dy),fill=c)
    return im
def q15(im):
    a=np.asarray(im).copy(); a[...,:3]=np.minimum((a[...,:3].astype(int)+4)//8*8,248); return Image.fromarray(a.astype(np.uint8))
