# Rigenera audio/effetti/ue-ue.wav: il rimprovero "Uè uè!" dei telefoni quando si tocca un numero non uscito.
# Voce Piper it_IT-dii (vedi voce_italiana.py per il modello). Uso: python3 ue.py CARTELLA_DEL_MODELLO
import sys,os,glob,json,numpy as np,onnxruntime as ort,soundfile as sf
from scipy.signal import resample_poly
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); D=sys.argv[1]
J=json.load(open(glob.glob(D+'/*.json')[0])); P=J['phoneme_id_map']; SR=J['audio']['sample_rate']; se=ort.InferenceSession(glob.glob(D+'/*.onnx')[0])
def dire(f,lung):
    i=P['^']+P['_']
    for c in f: i+=P[c]+P['_']
    y=se.run(None,{'input':np.array([i+P['$']],np.int64),'input_lengths':np.array([len(i)+1],np.int64),'scales':np.array([0,lung,0],np.float32)})[0].reshape(-1).astype(float)
    k=np.where(np.abs(y)>.03*np.abs(y).max())[0]; y=y[max(0,k[0]-200):k[-1]+600]; y[-500:]*=np.linspace(1,0,500); return y/np.abs(y).max()
def piega(y,a,b): # intonazione che scivola da a volte a b volte l'altezza
    v=np.linspace(a,b,len(y)); q=np.cumsum(v); q=q[q<len(y)-1]; return np.interp(q,np.arange(len(y)),y)
u=dire('uˈɛː!',1.15); y=np.r_[piega(u,1.12,1.02),np.zeros(int(SR*.07)),piega(dire('uˈɛː!',1.5),1.22,.92)]
y=np.tanh(resample_poly(y,16000//50,SR//50)*1.5)*.9; sf.write(R+'/audio/effetti/ue-ue.wav',y,16000); print(round(len(y)/16000,2),'s')
