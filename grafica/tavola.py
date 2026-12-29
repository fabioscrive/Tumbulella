# La tavola a fine cenone: piatto di struffoli, roccoco', gusci di noci e nocciole
from PIL import Image,ImageDraw
import math,random
OUT=(28,14,28,255)
def px(*c): return tuple(c)+(255,)
def bordo(im): # contorno scuro di un pixel, come il resto della grafica
    w,h=im.size; o=Image.new('RGBA',(w+2,h+2)); a=im.split()[3]
    for x,y in((0,1),(2,1),(1,0),(1,2)): o.paste(OUT,(x,y),a)
    o.paste(im,(1,1),a); return o
def struffoli():
    im=Image.new('RGBA',(42,30)); d=ImageDraw.Draw(im); r=random.Random(7)
    # piatto di ceramica con il bordo blu
    d.ellipse((0,14,41,29),fill=px(168,176,200)); d.ellipse((0,12,41,27),fill=px(248,248,240)); d.ellipse((2,13,39,26),outline=px(48,96,200)); d.ellipse((6,14,35,24),fill=px(216,216,224)); d.ellipse((8,16,33,25),fill=px(208,120,32))
    # montagna di palline lucide di miele
    P=[]
    for riga,(y,m) in enumerate(((5,0),(9,4.5),(13,7.5),(17,10.5),(21,12))):
        n=(1,3,4,5,6)[riga]
        for i in range(n): P.append((21+(-m+2*m*i/(n-1) if n>1 else 0),y+r.choice((0,0,1))-(riga==4)*abs(i-2.5)*.5))
    for x,y in P:
        x,y=round(x),round(y); d.ellipse((x-3,y-2,x+2,y+3),fill=px(120,56,16)); d.ellipse((x-2,y-2,x+2,y+2),fill=px(224,136,40)); d.line((x-1,y-2,x+1,y-2),fill=px(248,184,72)); d.point((x-1,y-1),px(255,248,200)); d.point((x+2,y+1),px(176,88,24))
    # diavulilli e ciliegie candite
    D=[px(255,72,72),px(80,216,96),px(88,168,255),px(255,255,255),px(255,120,200),px(255,232,80)]
    for i in range(24):
        x,y=P[r.randrange(len(P))]; d.point((round(x)+r.randint(-2,2),round(y)+r.randint(-2,1)),D[i%6])
    for x,y in((13,15),(27,12),(21,4)): d.ellipse((x-1,y-1,x+2,y+2),fill=px(208,16,48)); d.point((x,y),px(255,176,176))
    return bordo(im)
def roccoco(morso=False,seme=1):
    w,h=21,14; im=Image.new('RGBA',(w,h)); r=random.Random(seme)
    for y in range(h):
        for x in range(w):
            u,v=(x-10)/10.4,(y-5.4)/5.6; q=u*u+v*v; u2,v2=(x-10)/10.4,(y-7.6)/5.6; q2=u2*u2+v2*v2
            foro=((x-10)/3.6)**2+((y-5)/1.7)**2<1
            if q<1 and not foro: im.putpixel((x,y),px(216,144,72) if v<-.35 or (u<-.5 and v<.2) else px(184,104,48) if v<.45 else px(152,80,32))
            elif q2<1 and not foro: im.putpixel((x,y),px(104,48,24))
    d=ImageDraw.Draw(im)
    for x,y in((4,3),(9,1),(15,2),(17,6),(13,9),(6,8),(3,6)): # mandorle
        x+=r.randint(-1,1); d.line((x,y,x+1,y),fill=px(248,216,160)); d.point((x+1,y+1),px(120,56,24))
    if morso: d.ellipse((14,-3,24,7),fill=(0,0,0,0))
    return bordo(im)
def noce(tipo=0):
    im=Image.new('RGBA',(10,8)); d=ImageDraw.Draw(im)
    if tipo==0: # mezzo guscio vuoto, visto da dentro
        d.ellipse((0,0,9,7),fill=px(208,152,88)); d.ellipse((1,1,8,6),fill=px(104,56,32)); d.line((4,2,4,5),fill=px(168,112,64)); d.point([(2,3),(6,2),(7,4),(3,5)],px(72,36,24))
    else: # guscio capovolto, rugoso
        d.pieslice((0,0,9,13),180,360,fill=px(192,136,72)); d.line((4,0,4,6),fill=px(136,80,40)); d.point([(2,2),(1,4),(3,5),(6,2),(7,4),(6,5)],px(136,80,40)); d.point([(3,1),(2,3),(6,3)],px(232,184,120)); d.line((0,6,9,6),fill=px(120,72,40))
    return bordo(im)
def nocciola(tipo=0):
    im=Image.new('RGBA',(6,5)); d=ImageDraw.Draw(im)
    if tipo==0: d.ellipse((0,0,5,4),fill=px(200,120,56)); d.ellipse((1,1,4,3),fill=px(80,40,24)); d.point((0,2),px(240,176,104))
    else: d.ellipse((0,0,5,4),fill=px(168,88,40)); d.line((1,1,2,1),fill=px(232,168,96)); d.line((4,1,4,3),fill=px(216,176,128))
    return bordo(im)
def scena(w,h,L,seme=3):
    im=Image.new('RGBA',(w,h)); r=random.Random(seme)
    for s,x,y in L:
        sw,sh=s.size; o=Image.new('RGBA',(sw,sh)) # ombra a scacchi sulla tovaglia
        for j in range(sh//2,sh):
            for i in range(sw):
                if s.getpixel((i,j))[3] and 0<=x+i+2<w and 0<=y+j+1<h and (x+i+y+j)%2: im.putpixel((x+i+2,y+j+1),(88,16,40,255))
        im.alpha_composite(s,(x,y))
        for _ in range(2): # briciole
            a,b=x+r.randint(0,sw-1),y+sh+r.randint(0,2)
            if 0<=a<w and 0<=b<h and not im.getpixel((a,b))[3]: im.putpixel((a,b),px(152,88,40))
    return im
def partita(): # si appoggia a (0,108) nella schermata di gioco
    return scena(116,58,[(roccoco(False,1),94,1),(roccoco(True,2),92,11),(struffoli(),0,0),(noce(1),82,20),(noce(0),45,22),(nocciola(1),58,24),(nocciola(0),73,23),
        (noce(0),6,36),(nocciola(0),22,33),(nocciola(1),30,42),(noce(1),42,46),(noce(0),66,38),(nocciola(0),82,45),(noce(1),96,35),(nocciola(1),106,48)])
def titolo(): # si appoggia a (0,144) nella schermata iniziale
    return scena(152,56,[(roccoco(False,1),121,1),(roccoco(False,4),126,10),(roccoco(True,2),116,18),(struffoli(),3,1),(noce(0),48,31),(noce(1),10,34),(nocciola(0),25,33),(nocciola(1),36,30),(nocciola(0),64,33),(noce(1),101,30),(nocciola(1),92,33),(noce(0),139,28)])
