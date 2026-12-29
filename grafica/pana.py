import numpy as np
from PIL import Image
S=112; SS=3; N=16; ROWS=17
rng=np.random.default_rng(4)
STRAW=[(74,44,28),(120,80,40),(168,124,64),(208,168,92),(232,200,124),(248,228,164),(255,248,208)]
MAG=[(72,8,48),(128,8,80),(176,16,112),(216,32,136),(240,64,160),(255,112,184),(255,176,216)]
DARK=[(24,12,20),(48,28,28)]
OUT=(32,16,28)
nz,nf=1000,1500
z=np.linspace(0,1,nz)[:,None]; f=np.linspace(0,2*np.pi,nf,endpoint=False)[None,:]
def prof(z):
    r=.11+.29*(z/.80)
    top=.40*np.sqrt(np.clip(1-((z-.80)/.20)**2,0,1))
    return np.where(z<.80,r,top)
v=z*ROWS+.10*np.sin(3*f)*(z<.95); row=np.floor(v); fr=v-row
p=N*f/(2*np.pi)
s=np.cos(np.pi*(p+row))            # +1 sopra la costola
strand=np.sqrt(np.abs(np.sin(2*np.pi*fr)))   # due vimini per riga
weft=strand*(.62+.38*s)
d=np.abs(p-np.round(p)); rib=.72*np.sqrt(np.clip(1-(d/.17)**2,0,1))
h=np.maximum(weft,rib); isrib=rib>weft
rim=(z<.035); h=np.where(rim,1.1,h)
r=prof(z)+.022*h
X=r*np.cos(f); Y=r*np.sin(f); Z=np.broadcast_to(z,X.shape).copy(); Z=Z+.012*(z>.8)*h
P=np.stack([X,Y,Z],-1)
du=np.gradient(P,axis=0); dv=(np.roll(P,-1,1)-np.roll(P,1,1))
nr=np.cross(dv,du); nr/=np.linalg.norm(nr,axis=-1,keepdims=True)+1e-9
out=(nr[...,0]*X+nr[...,1]*Y+nr[...,2]*(z>.8)).mean()
if out<0: nr=-nr
rowtone=rng.uniform(-.09,.09,(ROWS+2,N))[row.astype(int).clip(0,ROWS),(p.astype(int))%N]
edge=.60+.03*np.sin(5*f)+.05*(np.cos(N*f/2)>.75)
mag=z>edge
# qualche vimine chiaro che entra nel rosa, come nella foto
for a,b,w in [(1.0,.66,.05),(2.6,.70,.05),(4.1,.68,.05),(5.3,.72,.045)]:
    da=(f-a+np.pi)%(2*np.pi)-np.pi
    mag=np.where((np.abs(da-(z-b)*1.5)<w)&(np.abs(z-b)<.10),False,mag)
P0=P.reshape(-1,3)-np.array([0,0,.5]); N0=nr.reshape(-1,3)
mag=mag.reshape(-1); tone=(rowtone+np.where(isrib,-.06,0)).reshape(-1); H=h.reshape(-1)
L=np.array([-.5,.62,.60]); L/=np.linalg.norm(L)
def rot(axis,a):
    c,s=np.cos(a),np.sin(a)
    return {'x':np.array([[1,0,0],[0,c,-s],[0,s,c]]),'y':np.array([[c,0,s],[0,1,0],[-s,0,c]]),'z':np.array([[c,-s,0],[s,c,0],[0,0,1]])}[axis]
PAL=np.array(STRAW+MAG+DARK,float)
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47
def render(spin,tilt,pitch,scale=84):
    """tilt 0 = in piedi sulla base (bocca in alto), 180 = bocca in giu'"""
    # modello: asse z -> verticale schermo; bocca (z=0) in alto
    M=rot('x',np.radians(90))            # z-> -y  : bocca su
    M=rot('x',np.radians(pitch))@rot('z',np.radians(-tilt))@M@rot('z',spin)
    q=P0@M.T; n=N0@M.T
    W=S*SS; k=scale*SS
    px=(W/2+q[:,0]*k).astype(int); py=(W/2-q[:,1]*k).astype(int)
    o=np.argsort(q[:,2],kind='stable'); 
    dif=np.clip(n@L,0,1); face=n[:,2]
    I=.22+.62*dif+.22*(H-.5)+tone+.35*np.clip(n@((L+[0,0,1])/np.linalg.norm(L+[0,0,1])),0,1)**14
    buf=np.zeros((W,W,3)); al=np.zeros((W,W))
    idx=np.clip(I*7,0,6)
    lo=idx.astype(int); fr=(idx-lo)[:,None]; hi=np.minimum(lo+1,6)
    st=np.array(STRAW,float); mg=np.array(MAG,float)
    col=np.where(mag[:,None],mg[lo]*(1-fr)+mg[hi]*fr,st[lo]*(1-fr)+st[hi]*fr)
    ins=face<-.05
    col[ins]=np.array(DARK[0])*.7+col[ins]*.12
    buf[py[o],px[o]]=col[o]; al[py[o],px[o]]=1
    a=al.reshape(S,SS,S,SS).mean((1,3)); c=buf.reshape(S,SS,S,SS,3).sum((1,3))/np.maximum(al.reshape(S,SS,S,SS).sum((1,3)),1)[...,None]
    m=a>.45
    yy,xx=np.mgrid[:S,:S]; c=c+BAY[yy%4,xx%4][...,None]*14
    dd=((c[:,:,None]-PAL[None,None])**2*np.array([.5,.8,.4])).sum(-1); c=PAL[dd.argmin(-1)]
    im=np.zeros((S,S,4),np.uint8); im[m]=np.c_[c[m],np.full(m.sum(),255)]
    pad=np.pad(m,1); nb=pad[:-2,1:-1]|pad[2:,1:-1]|pad[1:-1,:-2]|pad[1:-1,2:]
    im[nb&~m]=(*OUT,255)
    return im
