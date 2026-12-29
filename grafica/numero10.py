# Il personaggio che spunta quando esce il 10, disegnato da Fabio Bisesti: grafica/personaggio10.png
from PIL import Image
import os
def make(): return Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'personaggio10.png')).convert('RGBA')
