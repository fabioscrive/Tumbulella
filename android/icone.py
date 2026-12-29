# Icone dell'app: quella classica e i due strati di quella "adattiva" (Android 8 e successivi)
import sys,os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0]=[R+'/grafica',R+'/strumenti']
from PIL import Image
import numpy as np,scene,pana
ic=Image.open(R+'/pacchetto/icona.png').convert('RGBA')
for n,k in(('mdpi',1),('hdpi',1.5),('xhdpi',2),('xxhdpi',3),('xxxhdpi',4)):
    d=f'{R}/android/res/mipmap-{n}'; os.makedirs(d,exist_ok=True); ic.resize((int(48*k),)*2,Image.LANCZOS).save(d+'/icona.png')
S=144; fo=scene.title().crop((104,28,104+S,28+S)).convert('RGBA'); d=Image.new('RGBA',(S,S)) # 432 = 144x3; al centro restano visibili 88x88
P=Image.fromarray(pana.render(1.0,-20,14)); P=P.crop(P.getbbox()); P=P.resize((round(P.width*.72),round(P.height*.72)),0); d.alpha_composite(P,(36,34))
b=scene.tok_big(77); b=b.crop(b.getbbox()); b=b.resize((44,round(44*b.height/b.width)),0); d.alpha_composite(b,(70,68))
for im,n in((fo,'sfondo'),(d,'davanti')): os.makedirs(R+'/android/res/mipmap-xxxhdpi',exist_ok=True); im.resize((432,432),0).save(f'{R}/android/res/mipmap-xxxhdpi/icona_{n}.png')
if len(sys.argv)>1: o=fo.copy(); o.alpha_composite(d); o.resize((432,432),0).save(sys.argv[1])
