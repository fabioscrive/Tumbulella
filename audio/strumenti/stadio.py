# Rigenera audio/effetti/stadio.wav: lo stadio che esulta a un gol, quando esce il 10. Tutto sintetico, nessuna registrazione.
import numpy as np,os,soundfile as sf
from scipy.signal import butter,sosfilt,fftconvolve,iirpeak,lfilter
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); fs=24000; D=4.6; n=int(fs*D); t=np.arange(n)/fs; r=np.random.default_rng(10)
def env(a,s): return np.interp(t,[0,a,a+s,3.0,3.9,D],[0,.05,1,.8,.38,0])
def formanti(x,F): return sum(g*lfilter(*iirpeak(f,q,fs),x) for f,q,g in F)
# la folla: 320 voci, ognuna con la sua altezza, il suo momento e la sua vocale (oh, eh, ah)
V=[[(430,5,1),(820,6,.7),(2500,9,.16)],[(560,5,1),(1250,7,.6),(2600,9,.2)],[(720,5,1),(1150,6,.8),(2700,9,.22)],[(520,5,1),(1750,8,.5),(2600,9,.22)]]
S=np.zeros((4,n))
for i in range(320):
    uomo=r.random()<.78; f0=r.uniform(130,260) if uomo else r.uniform(260,430); a=.12+abs(r.normal(0,.16)); d=r.uniform(1.6,4.2)
    corsa=1+.22*np.clip((t-a)/.35,0,1)-.20*np.clip((t-a-.6)/d,0,1); vib=1+.012*np.sin(2*np.pi*r.uniform(4,7)*t+r.uniform(0,6))+.02*np.interp(t,np.linspace(0,D,14),r.normal(size=14))
    p=2*np.pi*np.cumsum(f0*corsa*vib)/fs+r.uniform(0,6); y=np.zeros(n)
    for k in range(1,int(3600/(f0*1.3))+1): y+=np.sin(k*p+r.uniform(0,6))/k**.9
    e=np.clip((t-a)/r.uniform(.05,.2),0,1)*np.exp(-np.clip(t-a-d,0,None)*2.2); S[i%4]+=y*e*r.uniform(.3,1)*(1+.25*np.sin(2*np.pi*r.uniform(1,3)*t+i))
coro=sum(formanti(S[k]/np.abs(S[k]).max(),V[k]) for k in range(4)); coro/=np.sqrt((coro**2).mean())
# il ruggito indistinto delle curve
w=r.normal(size=n); rug=formanti(w,[(420,1.4,1),(900,1.6,.8),(1900,1.8,.35)])+.05*w; rug=rug/np.sqrt((rug**2).mean())*(1+.18*np.interp(t,np.linspace(0,D,30),r.normal(size=30)))
# applausi fitti
bat=np.zeros(n)
for _ in range(2600):
    k=int(r.uniform(.5,D-.1)*fs); m=r.integers(120,300); m=min(m,n-k); bat[k:k+m]+=r.normal(size=m)*np.exp(-np.arange(m)/r.uniform(18,45))*r.uniform(.2,1)
bat=sosfilt(butter(2,[900,5200],'band',fs=fs,output='sos'),bat); bat/=np.sqrt((bat**2).mean())
# fischietti e trombette in lontananza
fis=np.zeros(n)
for a,d,f in((.75,.5,2750),(1.5,.9,3050),(2.45,.45,2600),(3.0,.6,2900)): e=np.clip((t-a)/.03,0,1)*np.clip((a+d-t)/.08,0,1); fis+=np.sin(2*np.pi*np.cumsum(f*(1+.018*np.sin(2*np.pi*28*t)))/fs)*e
tr=np.zeros(n)
for a,d,f in((1.0,1.5,233),(1.9,1.4,277)): e=np.clip((t-a)/.06,0,1)*np.clip((a+d-t)/.15,0,1); tr+=sum(np.sin(2*np.pi*f*k*t)/k for k in range(1,9))*e
y=(coro*.62+rug*.42)*env(.10,.42)+bat*.13*env(.5,1.0)+fis*.09+tr*.07
# eco dello stadio
m=int(fs*1.3); h=r.normal(size=m)*np.exp(-np.arange(m)/fs*4.2); h[:int(.018*fs)]=0; h=sosfilt(butter(1,2600,fs=fs,output='sos'),h); h/=np.sqrt((h**2).sum())
u=fftconvolve(y,h)[:n]; y=y*.62+u*.55; y=sosfilt(butter(2,110,'high',fs=fs,output='sos'),y); y*=np.clip((D-t)/.5,0,1)
y=np.tanh(y/np.sqrt((y**2).mean())*.42)*.95; y/=np.abs(y).max()/.95; sf.write(R+'/audio/effetti/stadio.wav',y,fs,subtype='PCM_16'); print(D,'s rms',round(float(np.sqrt((y**2).mean())),3))
