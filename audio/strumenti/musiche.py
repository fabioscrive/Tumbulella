# Le sei melodie natalizie tradizionali, suonate in stile 16-bit.
import os; os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','musiche'))
import numpy as np,re,soundfile as sf
FS=24000
def note(s):
    m=re.match(r"([A-Ga-g])([#b]?)(,?)",s); b={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}[m[1].lower()]
    return 60+b+(12 if m[1].islower() else 0)+(1 if m[2]=='#' else -1 if m[2]=='b' else 0)-(12 if m[3] else 0)
def parse(s):
    out=[];t=0;bars=[]
    for bar in s.split('|'):
        t0=t
        for w in bar.split():
            m=re.match(r"([A-Ga-gz][#b]?,?)([\d.]*)$",w); assert m,w
            d=float(m[2] or 1)
            if m[1]!='z': out.append((t,d,note(m[1])))
            t+=d
        bars.append(t-t0)
    return out,t,bars
CH={'C':(48,0,4,7),'G':(43,0,4,7),'F':(41,0,4,7),'D':(50,0,4,7),'Em':(52,0,3,7),'Am':(45,0,3,7),'A':(45,0,4,7),'Dm':(50,0,3,7),'E':(52,0,4,7),'G7':(43,0,4,10),'D7':(50,0,4,10)}
def f(m): return 440*2**((m-69)/12)
def env(n,a,d,s,r):
    t=np.arange(n)/FS; e=np.minimum(t/a,1)*(s+(1-s)*np.exp(-t/d)); k=min(int(r*FS),n); e[-k:]*=np.linspace(1,0,k); return e
def voice(kind,m,dur):
    n=int((dur+(.9 if kind in('bell','harp') else .06))*FS); t=np.arange(n)/FS; w=2*np.pi*f(m)
    if kind=='bell': return (np.sin(w*t)+.5*np.sin(2.0*w*t)*np.exp(-t*5)+.35*np.sin(4.02*w*t)*np.exp(-t*9))*env(n,.002,.45,0,.05)*.55
    if kind=='harp': return (np.sin(w*t)+.45*np.sin(2*w*t)*np.exp(-t*4)+.2*np.sin(3*w*t)*np.exp(-t*7))*env(n,.003,.35,0,.05)*.6
    vib=.006*np.sin(2*np.pi*5.3*t)*np.clip((t-.18)*4,0,1); ph=w*(t+np.cumsum(vib)/FS)
    if kind=='flute': return (np.sin(ph)+.22*np.sin(2*ph)+.08*np.sin(3*ph))*env(n,.03,.5,.8,.06)*.6
    if kind=='reed': return sum(a*np.sin(k*ph) for k,a in ((1,.6),(2,.45),(3,.5),(4,.28),(5,.22),(6,.1),(7,.08)))*env(n,.02,.4,.8,.05)*.33
    if kind=='str': return sum(np.sin(k*w*t*(1+dt))/k for k in(1,2,3,4) for dt in(-.002,.002))*env(n,.12,1,.85,.15)*.16
    if kind=='bass': return (np.sin(w*t)+.35*np.sin(2*w*t))*env(n,.006,.5,.4,.05)*.8
def render(mel,chords,unit,beat,arp,leads,drone=None,tr=0,jing=False):
    """unit=sec per unita'; beat=unita' per accordo"""
    ev,T,bars=parse(mel); L=int((T*unit*len(leads)+1.6)*FS); y=np.zeros(L)
    def add(kind,t,d,m,g):
        v=voice(kind,m+tr,d)*g; i=int(t*FS); v=v[:L-i]; y[i:i+len(v)]+=v
    ch=chords.split()
    for p,lead in enumerate(leads):
        o=p*T*unit
        for t,d,m in ev:
            for k,(ins,oc,g) in enumerate(lead): add(ins,o+t*unit,d*unit*.96,m+oc,g)
        t=0;i=0
        off=pick(bars)
        while off+i*beat<T-.01:
            c=CH[ch[i%len(ch)]]; t0=o+(off+i*beat)*unit; d=min(beat,T-off-i*beat)
            r=c[0]; r=r if r>=43 else r+12
            add('bass',t0,d*unit*.9,r-12,.34)
            for q in c[1:]: add('str',t0,d*unit,(r+q) if r+q>54 else r+q+12,.13)
            n=int(d/arp); pat=[0,1,2,3,2,1]; tones=[c[1],c[2],c[3],12]
            for j in range(n): add('harp',t0+j*arp*unit,arp*unit,r+12+tones[pat[j%6]],.17)
            i+=1
        if drone:
            for q in drone: add('reed',o,T*unit,q,.07)
        if jing:
            k=0
            while k*jing<T:
                i=int((o+k*jing*unit)*FS); n=int(.09*FS); tt=np.arange(n)/FS
                s=sum(np.sin(2*np.pi*q*tt) for q in(4300,5230,6110,7370))*np.exp(-tt*38)*(.035 if k%2==0 else .02); y[i:i+n]+=s; k+=1
    # eco stile S-DSP
    e=y.copy(); D=int(.17*FS)
    for k,g in((1,.30),(2,.14),(3,.07)): e[D*k:]+=np.convolve(y,np.ones(3)/3,'same')[:-D*k]*g
    e/=np.abs(e).max()/.8; e[-int(.3*FS):]*=np.linspace(1,0,int(.3*FS)); return e
def pick(bars): return bars[0] if bars[0]<bars[1]-.01 else 0
TU="G|G2 A G2 F|F E2 E2 D|E F G G F E|D3 D2 E|D2 E F2 E|D3 A3|G A G F E D|E3 E2 E|D2 E F2 E|D3 A3|G A G F E D|C3 z3|E F G F2 F|D E F E2 E|E F G F2 F|D E F E2 D|E F G G F E|D3 D2 z|D2 E F2 E|D3 A3|G A G F E D|E3 E2 E|D2 E F2 E|D3 A3|G A G F E D|C3 z2"
TUc="C C C C C C G G G G G F C G C C G G G F C G C C C G G C C G G C C C G G G G G F C G C C G G G F C G C C"
JB="D B A G|D4|D B A G|E4|E c B A|F#4|d d c A|B4|D B A G|D4|D B A G|E3 E|E c B A|d d d d|e d c A|G2 d2|B B B2|B B B2|B d G1.5 A.5|B4|c c c1.5 c.5|c B B B.5 B.5|B A A B|A2 d2|B B B2|B B B2|B d G1.5 A.5|B4|c c c1.5 c.5|c B B B.5 B.5|d d c A|G4"
JBc="G G G G G G C C C C D D D D G G G G G G G G C C C C D D D D G G G G G G G G G G C C G G A A D D G G G G G G G G C C G G D D G G"
SN="G1.5 A.5 G E3|G1.5 A.5 G E3|d2 d B3|c2 c G3|A2 A c1.5 B.5 A|G1.5 A.5 G E3|A2 A c1.5 B.5 A|G1.5 A.5 G E3|d2 d f1.5 d.5 B|c3 e3|c1.5 G.5 E G1.5 F.5 D|C5 z"
SNc="C C C C G G C C F F C C F F C C G G C C C G C C"
DH="G1.5 F.5 E D|C D E C|D.5 E.5 F.5 D.5 E1.5 D.5|C B, C2|G1.5 F.5 E D|C D E C|D.5 E.5 F.5 D.5 E1.5 D.5|C B, C2|D1.5 E.5 F D|E1.5 F.5 G D|E.5 F#.5 G A.5 B.5 c|B A G2|G1.5 F.5 E D|C D E C|A.5 A.5 A.5 A.5 G1.5 F.5|E D C2"
DHc="C C C C G C G C C C C C G C G C G G C G C G D G C C C C F C G C"
WW="D|G G.5 A.5 G.5 F#.5|E E E|A A.5 B.5 A.5 G.5|F# D D|B B.5 c.5 B.5 A.5|G E D.5 D.5|E A F#|G2 D|G G G|F#2 F#|G F# E|D2 A|B A G|d D D.5 D.5|E A F#|G2"
WWc="G C A D E Em D G G D Em D G G D G"
AF="G|G2 D G|A2 D2|B A B c|B2 A G|G2 F# E|F# G A B|F#2 E1.5 D.5|D3 z|d2 c B|c2 B2|A B G A|F#1.5 E.5 D G|G F# G A|G2 D B|B A B c|B2 A B|c B A G|F#2 G c|B2 A1.5 G.5|G3"
AFc="G G D D G G G D Em Em D G A A D D G G Am G D G D D G G G G G G G D Am G D G G D G G"
A,F,R,B='str','flute','reed','bell'
TR=[
('tu_scendi',lambda:render(TU,TUc,.30,3,1,[[(R,0,.42),(R,-12,.10)],[(F,12,.42),(B,12,.16)]],drone=(48,55),tr=2)),
('astro',lambda:render(SN,SNc,.40,3,1,[[(B,12,.6)],[(F,0,.5),(B,12,.25)]],tr=3)),
('jingle',lambda:render(JB,JBc,.29,2,.5,[[(B,12,.5),(F,0,.28)]],jing=1)),
('adeste',lambda:render(AF,AFc,.50,2,.5,[[(F,0,.55)],[(B,12,.4),(F,0,.4)]],tr=1)),
('deck',lambda:render(DH,DHc,.33,2,.5,[[(B,12,.55)],[(F,12,.4),(B,12,.25)]],tr=5,jing=1)),
('wish',lambda:render(WW,WWc,.36,3,.5,[[(F,12,.45)],[(B,12,.5),(F,0,.3)]],jing=1)),
]
if __name__=='__main__':
    for (nm,g),(m,c,b) in zip(TR,((TU,TUc,3),(SN,SNc,3),(JB,JBc,2),(AF,AFc,2),(DH,DHc,2),(WW,WWc,3))):
        ev,T,bars=parse(m); print(nm,'battute',sorted(set(bars)),'accordi',len(c.split()),'attesi',(T-pick(bars))/b)
        y=g(); sf.write(nm+'.wav',y,FS); print(round(len(y)/FS,1),'s rms',round(float(np.sqrt((y**2).mean())),3))
