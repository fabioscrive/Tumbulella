# Rigenera la voce italiana sintetica (Piper, voce it_IT-dii).
# Serve il modello scompattato in x_it_IT-dii-high/ :
# https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-it_IT-dii-high.tar.bz2
# pip install onnxruntime phonemizer-fork espeakng-loader scipy soundfile
import glob,numpy as np,sys,os,soundfile as sf
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0,R+'/strumenti'); import smorfia as data
from scipy.signal import resample_poly
D=glob.glob('x_it_IT-dii-high/*')[0]
import json,onnxruntime as ort,unicodedata,espeakng_loader
from phonemizer.backend.espeak.wrapper import EspeakWrapper as W
W.set_library(espeakng_loader.get_library_path()); W.set_data_path(espeakng_loader.get_data_path())
from phonemizer.backend import EspeakBackend
BE=EspeakBackend('it',with_stress=True,preserve_punctuation=True)
J=json.load(open(glob.glob(D+'/*.json')[0])); PM=J['phoneme_id_map']; SR=J['audio']['sample_rate']; se=ort.InferenceSession(glob.glob(D+'/*.onnx')[0])
def ph(x): return unicodedata.normalize('NFD',BE.phonemize([x],strip=True)[0])
def raw(x,sp):
    ids=PM['^']+PM['_']
    for c in ph(x):
        if c in PM: ids+=PM[c]+PM['_']
        else: print('ITMANCA',repr(c))
    ids+=PM['$']
    return se.run(None,{'input':np.array([ids],np.int64),'input_lengths':np.array([len(ids)],np.int64),'scales':np.array([.55,1/sp,.7],np.float32)})[0].reshape(-1)
U=['','uno','due','tre','quattro','cinque','sei','sette','otto','nove','dieci','undici','dodici','tredici','quattordici','quindici','sedici','diciassette','diciotto','diciannove']
T={2:'venti',3:'trenta',4:'quaranta',5:'cinquanta',6:'sessanta',7:'settanta',8:'ottanta',9:'novanta'}
def num(n):
    if n<20:return U[n]
    d,u=divmod(n,10); a=T[d]; 
    return a if not u else (a[:-1] if u in(1,8) else a)+('tré' if u==3 else U[u])
def say(txt,sp):
    return resample_poly(raw(txt,sp).astype(float),24000//50,SR//50)
IT={n:v[1] for n,v in data.S.items()}; IT.update({26:'Nannina',77:'i diavoli'})
def rifila(y):
    k=np.where(np.abs(y)>.012*np.abs(y).max())[0]; y=y[max(0,k[0]-480):k[-1]+2400].copy(); y[-1200:]*=np.linspace(1,0,1200)
    a=np.abs(y)>.04*np.abs(y).max(); return np.tanh(y*.17/np.sqrt((y[a]**2).mean())*1.05)*.95
if __name__=='__main__':
    o=R+'/audio/voce-italiana/'
    for n in range(1,91):
        sf.write(o+f'{n:02d}.wav',np.r_[rifila(say(('Numero uno' if n==1 else num(n).capitalize())+'!',.92)),np.zeros(7200),rifila(say(IT[n][0].upper()+IT[n][1:]+'!',.92))],24000)
    for i,w in((91,'Quaterna!'),(92,'Cinquina!'),(93,'Tombola!')): sf.write(o+f'{i}.wav',rifila(say(w,.88)),24000)
