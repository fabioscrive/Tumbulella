# Crea sorgenti/assets.bin e assets.h con grafica, suoni e PDF.
# Con --esporta salva anche tutte le immagini in PNG e gli effetti in WAV.
import numpy as np,sys,math,glob,os
from PIL import Image,ImageFont
import soundfile as sf
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0]=[R+'/grafica',R+'/strumenti']
import scene,pana,avat
from smorfia import S as SM
blob=bytearray(); H=["// generato","typedef struct{unsigned off;short w,h;}Img;typedef struct{unsigned off,len;}Snd;"]
def img(im):
    a=np.asarray(scene.q15(im.convert('RGBA'))); a=a[...,[2,1,0,3]]
    while len(blob)%4: blob.append(0)
    o=len(blob); blob.extend(a.tobytes()); return '{%d,%d,%d}'%(o,im.size[0],im.size[1])
def one(n,im): H.append('static const Img I_%s=%s;'%(n,img(im)))
def many(n,L): H.append('static const Img I_%s[%d]={%s};'%(n,len(L),','.join(img(i) for i in L)))
one('game',scene.game()); one('title',scene.title()); one('logo',scene.logo()); one('tomb',scene.logo('TOMBOLA!',44))
H.append('static const short BULB[][2]={%s};'%','.join('{%d,%d}'%b for b in scene.BULB))
FR=78; REL=56; seq=[]
def ease(x): x=min(max(x,0),1); return x*x*(3-2*x)
for i in range(FR):
    if i<8: t,p,s=70*ease(i/8),18-6*ease(i/8),.25*(i/8)**2
    elif i<46:
        u=(i-8)/38; t=70+25*u+26*math.sin(u*2*math.pi*3)*min(1,(1-u)*5,u*6); p=12-6*u; s=.25+u*2*math.pi*3.5
    elif i<54: u=ease((i-46)/8); t=95+65*u; p=6-14*u; s=.25+7*math.pi+u*.5
    elif i<62: t=160+6*math.sin((i-54)*1.6); p=-8; s=.75+7*math.pi
    else: u=ease((i-62)/15); t=160*(1-u); p=-8+26*u; s=.75+7*math.pi+u*(math.pi-.75)
    seq.append((s,t,p))
many('pana',[Image.fromarray(pana.render(*a)) for a in seq])
many('idle',[Image.fromarray(pana.render(2*math.pi*i/40,-8,14)) for i in range(40)])
s,t,p=seq[REL]; M=pana.rot('x',math.radians(p))@pana.rot('z',math.radians(-t))@pana.rot('x',math.radians(90)); v=M@np.array([0,0,-.5]); 
H.append('#define NFR %d\n#define REL %d\n#define MOUTHX %d\n#define MOUTHY %d'%(FR,REL,56+v[0]*84,56-v[1]*84))
many('flag',[scene.flag('it'),scene.flag('na')]); import numero10; import tavola; one('tavg',tavola.partita()); one('tavt',tavola.titolo()); one('p10',numero10.make()); many('small',[scene.tok_small(n) for n in range(1,91)]); many('big',[scene.tok_big(n) for n in range(1,91)])
many('av',[avat.mk(b,f) for n,b,f in avat.A]); H.append('static const char*AVN[]={%s};'%','.join('"%s"'%a[0] for a in avat.A))
aa=['.XXX.','....X','.XXXX','X...X','.XXXX']
FIX={'1':['..X..','.XX..','..X..','..X..','..X..','..X..','.XXX.'],'4':['...X.','..XX.','.X.X.','X..X.','XXXXX','...X.','...X.'],'7':['XXXXX','....X','...X.','...X.','..X..','..X..','..X..'],'0':['.XXX.','X...X','X...X','X...X','X...X','X...X','.XXX.'],'2':['.XXX.','X...X','....X','..XX.','.X...','X....','XXXXX'],'3':['XXXX.','....X','....X','.XXX.','....X','....X','XXXX.'],'5':['XXXXX','X....','XXXX.','....X','....X','X...X','.XXX.'],
'6':['.XXX.','X....','X....','XXXX.','X...X','X...X','.XXX.'],'8':['.XXX.','X...X','X...X','.XXX.','X...X','X...X','.XXX.'],'9':['.XXX.','X...X','X...X','.XXXX','....X','....X','.XXX.'],'€':['..XXX','.X...','XXXX.','.X...','XXXX.','.X...','..XXX'],
'E':['XXXXX','X....','X....','XXXX.','X....','X....','XXXXX'],'F':['XXXXX','X....','X....','XXXX.','X....','X....','X....'],'B':['XXXX.','X...X','X...X','XXXX.','X...X','X...X','XXXX.'],'a':aa,'à':['.X...','..X..','.....']+aa}
CH=[chr(c) for c in range(32,127)]+list('àèéìòùÀÈÉÌÒÙ€')
for nm,fn,sz,sp in (('F1','pixelify-sans',10,1),('F2','jersey-10',20,0),('F0','tiny5',8,0)):
    f=ImageFont.truetype(scene.FONT+fn+'.ttf',sz); asc,desc=f.getmetrics(); rows=[]; h=asc+desc
    for c in CH:
        adv=round(f.getlength(c))+(sp if c==' ' else 0); w=adv+4
        m=Image.new('L',(w,h+4)); from PIL import ImageDraw; d=ImageDraw.Draw(m); d.fontmode='1'; d.text((1,3),c,255,font=f)
        a=(np.asarray(m)>127).astype(np.uint8)
        if nm=='F1' and c in FIX:
            ref=Image.new('L',(14,h+4)); rd_=ImageDraw.Draw(ref); rd_.fontmode='1'; rd_.text((1,3),'H',255,font=f); bot=np.where((np.asarray(ref)>127).any(1))[0][-1]
            g=FIX[c]; adv=7 if c in 'BEF€' else 6; w=adv+4; a=np.zeros((h+4,w),np.uint8)
            for j,row in enumerate(g):
                for i,ch in enumerate(row): a[bot-len(g)+1+j,1+i]=ch=='X'
        o=len(blob); blob.extend(a.tobytes()); rows.append('{%d,%d,%d,%d}'%(o,w,h+4,adv))
    H.append('static const struct{unsigned off;short w,h,adv;}%s[]={%s};'%(nm,','.join(rows)))
esc=lambda s:s.replace("''","' '").replace('"','\\"')
H.append('static const char*SMO[91][2]={{"",""},%s};'%','.join('{"%s","%s"}'%(esc(SM[n][0]),esc('Nannina' if n==26 else SM[n][1])) for n in range(1,91)))
def snd(y): 
    while len(blob)%4: blob.append(0)
    a=(np.clip(y,-1,1)*32000).astype('<i2'); o=len(blob); blob.extend(a.tobytes()); return '{%d,%d}'%(o,len(a))
import os
rd=lambda p: sf.read(p)[0] if os.path.exists(p) else np.zeros(24000)
H.append('static const Snd V_num[91]={{0,0},%s};'%','.join(snd(rd(R+f'/audio/voce-italiana/{n:02d}.wav')) for n in range(1,91)))
H.append('static const Snd V_win[3]={%s};'%','.join(snd(rd(R+f'/audio/voce-italiana/{k}.wav')) for k in(91,92,93)))
ND=os.environ.get('NAT',R+'/audio/voce-napoletana'); nat=[f'{ND}/{i:02d}.wav' for i in range(1,94)]; has=sum(map(os.path.exists,nat)); print('voci naturali',has)
H.append('#define HASNAT %d\nstatic const Snd V_nat[94]={{0,0},%s};'%(has>0,','.join(snd(rd(p)) if os.path.exists(p) else '{0,0}' for p in nat)))
pdf=open(R+'/cartelle/cartelle.pdf','rb').read(); o_=len(blob); blob.extend(pdf); H.append('static const Snd PDFC={%d,%d};'%(o_,len(pdf)))
import json,telefono; CA=json.load(open(R+'/cartelle/cartelle.json')); H.append('static const unsigned char CARTE[30][3][9]=%s;'%json.dumps(CA).replace('[','{').replace(']','}'))
pg=telefono.pagina().encode(); o_=len(blob); blob.extend(pg); H.append('static const Snd PAGE={%d,%d};'%(o_,len(pg))); print('pagina telefono',len(pg)//1024,'KB')
mus=[rd(R+f'/audio/musiche/{k}.wav') for k in('tu_scendi','jingle','astro','deck','adeste','wish')]
H.append('static const Snd MUS[%d]={%s};\n#define NMUS %d'%(len(mus),','.join(map(snd,mus)),len(mus)))
# effetti
fs=24000; r=np.random.default_rng(1)
def click(f,g,d=60,n=1400): t=np.arange(n)/fs; return g*(np.sin(2*np.pi*f*t)+.5*np.sin(2*np.pi*f*2.71*t)+.3*r.normal(size=n)*np.exp(-t*500))*np.exp(-t*d*3)
rat=np.zeros(int(fs*2.1))
for i in range(210):
    u=r.random(); t=u*1.75; lev=.35+.65*abs(math.sin(u*math.pi*6)); k=int(t*fs); c=click(r.uniform(700,2100),.11*lev*r.uniform(.4,1),r.uniform(50,110)); rat[k:k+len(c)]+=c
t=np.arange(len(rat))/fs; rat+=np.convolve(r.normal(size=len(rat)),np.ones(6)/6,'same')*.035*np.abs(np.sin(2*np.pi*1.7*t))*(t<1.75)
def tone(ns,d,g=.25):
    y=np.zeros(int(fs*(d*len(ns)+.7)))
    for i,n in enumerate(ns):
        for q in (n if isinstance(n,tuple) else (n,)):
            t=np.arange(int(fs*(d*1.0+.55)))/fs; w=440*2**((q-69)/12); v=sum(np.sin(2*np.pi*w*k*t)/k for k in(1,2,3,4,5))*np.minimum(t/.005,1)*np.exp(-t*6)*g*.6; k=int(i*d*fs); y[k:k+len(v)]+=v[:len(y)-k]
    return np.tanh(y)
t=np.arange(int(fs*.9))/fs; bo=np.convolve(r.normal(size=len(t)),np.ones(14)/14,'same')*np.exp(-t*6)*1.3+np.sin(2*np.pi*(70-30*t)*t)*np.exp(-t*7)*.6+r.normal(size=len(t))*np.exp(-((t-.28)/.12)**2)*(r.random(len(t))>.985)*.5
fx={'ue':rd(R+'/audio/effetti/ue-ue.wav'),'stadio':rd(R+'/audio/effetti/stadio.wav'),'boom':bo*.6,'rattle':rat,'pop':tone([72,84],.05),'bounce':click(520,.5,25,3000),'place':click(900,.45,45,2000),'move':tone([79],.03,.12)[:3500]*np.linspace(1,0,3500),'ok':tone([76,83],.05,.16),'back':tone([71,64],.05,.16),'win':tone([(60,64),(60,64),(60,64),(67,72),(64,67),(67,72,76)],.13),'tomb':tone([(60,64),(64,67),(67,72),(72,76),(67,72),(72,76),(76,79),(79,84),(76,79),(79,84,88)],.14)}
for i,(k,y) in enumerate(fx.items()): H.append('static const Snd S_%s=%s;'%(k,snd(y)))
H.append('#define BLOBLEN %d'%len(blob)); open(R+'/sorgenti/assets.bin','wb').write(blob); open(R+'/sorgenti/assets.h','w').write('\n'.join(H)+'\n'); print(len(blob)/1e6,'MB')
if '--esporta' in sys.argv:
    g=scene.game().convert('RGBA')
    ic=Image.fromarray(avat.np.asarray(scene.title().crop((130,20,290,180)))).convert('RGBA').resize((128,128),0); P=Image.fromarray(pana.render(1.0,-20,14)); ic.alpha_composite(P.crop((8,10,112,112)),(2,14)); b=scene.tok_big(77); ic.alpha_composite(b.resize((62,68),0),(64,58)); ic.resize((512,512),0).save(R+'/pacchetto/icona.png')
    d=R+'/grafica/immagini/'; q=lambda im:scene.q15(im.convert('RGBA'))
    for n,im in(('sfondo-gioco',scene.game()),('sfondo-titolo',scene.title()),('logo',scene.logo()),('scritta-tombola',scene.logo('TOMBOLA!',44)),('bandiera-italiano',scene.flag('it')),('bandiera-napoletano',scene.flag('na')),('numero10',numero10.make()),('tavola-partita',tavola.partita()),('tavola-titolo',tavola.titolo())): q(im).save(d+n+'.png')
    def foglio(L,c):
        w,h=L[0].size; o=Image.new('RGBA',(w*c,h*((len(L)+c-1)//c)))
        for k,im in enumerate(L): o.paste(q(im),(k%c*w,k//c*h))
        return o
    foglio([Image.fromarray(pana.render(*a)) for a in seq],13).save(d+'panariello-estrazione.png'); foglio([Image.fromarray(pana.render(2*math.pi*k/40,-8,14)) for k in range(40)],10).save(d+'panariello-rotazione.png')
    foglio([scene.tok_small(n) for n in range(1,91)],10).save(d+'numeri-piccoli.png'); foglio([scene.tok_big(n) for n in range(1,91)],10).save(d+'numeri-grandi.png'); foglio([avat.mk(b,f) for n,b,f in avat.A],8).save(d+'avatar.png')
    nomi={'boom':'fuochi','rattle':'panariello','pop':'uscita','bounce':'rimbalzo','place':'appoggio','move':'menu-muovi','ok':'menu-ok','back':'menu-indietro','win':'vincita','tomb':'tombola'}
    for k,y in fx.items():
        if k in nomi: sf.write(R+'/audio/effetti/'+nomi[k]+'.wav',np.clip(y,-1,1),fs)
