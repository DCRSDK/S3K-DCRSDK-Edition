from pathlib import Path
from PIL import Image
import numpy as np
root=(Path(__file__).resolve().parents[1]/'assets/origins')
source=Image.open(root/'sonic3logo-user-edit.png').convert('RGBA');source=np.array(source.crop(source.getbbox()))
r=next(Path('.').glob('Sonic & Knuckles + Sonic The Hedgehog 3*.md')).read_bytes()
pal=np.array([tuple(((int.from_bytes(r[0x47ac+96+i*2:0x47ac+98+i*2],'big')>>s)&14)*255//14 for s in (0,4,8)) for i in range(16)],np.uint8)
lookup={(36,0,108):4,(252,252,252):1,(252,180,0):8,(252,252,180):6,(252,252,72):7,(252,108,0):9}
expected=np.zeros(source.shape[:2]+(3,),np.uint8);opaque=source[:,:,3]>0
for y,x in zip(*np.where(opaque)):expected[y,x]=pal[lookup[tuple(source[y,x,:3])]]
for name in ('original','dcrsdk'):
 im=Image.open(root/('edition-menu-'+name+'.ppm')).convert('RGB');actual=np.array(im)
 crop=actual[9:9+source.shape[0],80:80+source.shape[1]]
 assert np.array_equal(crop[opaque],expected[opaque]),'Rendered logo differs from supplied user pixels'
 im.resize((960,672),Image.Resampling.NEAREST).save(root/('edition-menu-'+name+'.png'))
print('PASS: every opaque supplied-logo pixel matches the native-palette render in both menu states')
