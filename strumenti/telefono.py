# Compone la pagina delle cartelle virtuali: telefono/pagina.html con dentro caratteri, avatar, logo, cartelle e "Uè uè!"
import base64,os,json,re
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def dati(p,t): return 'data:%s;base64,%s'%(t,base64.b64encode(open(R+'/'+p,'rb').read()).decode())
def pagina():
    s=open(R+'/telefono/pagina.html',encoding='utf-8').read()
    for k,v in {'@JERSEY@':dati('grafica/font/jersey-10.ttf','font/ttf'),'@SLAB@':dati('grafica/font/slab.ttf','font/ttf'),'@AVATAR@':dati('grafica/immagini/avatar.png','image/png'),
        '@LOGO@':dati('grafica/immagini/logo.png','image/png'),'@UE@':dati('audio/effetti/ue-ue.wav','audio/wav'),'@CARTELLE@':json.dumps(json.load(open(R+'/cartelle/cartelle.json')),separators=(',',':'))}.items():
        assert k in s,k; s=s.replace(k,v)
    return s
