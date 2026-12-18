"""Build sunny and overcast HD cube maps from the existing Bunny panorama.

Requires Pillow and NumPy. This increases cubemap resolution using the original
panorama; it does not invent high-resolution source detail.
"""
from pathlib import Path
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parents[1]
out=root/'data/courses/bunny_hill/remaster'
pan=np.asarray(Image.open(root/'artwork/bunny_panorama.png').convert('RGB'),dtype=np.float32)
h,w=pan.shape[:2]
size=1024
coord=2*(np.arange(size,dtype=np.float32)+.5)/size-1
x,y=np.meshgrid(coord, -coord)
one=np.ones_like(x)
faces={
 'front':(x,y,-one), 'back':(-x,y,one), 'left':(-one,y,-x),
 'right':(one,y,x), 'top':(x,one,y), 'bottom':(x,-one,-y),
}
for face,(dx,dy,dz) in faces.items():
    length=np.sqrt(dx*dx+dy*dy+dz*dz)
    u=((np.arctan2(dx,-dz)/(2*np.pi)+.5)*w-.5)%w
    v=np.clip((.5-np.arcsin(dy/length)/np.pi)*h-.5,0,h-1)
    x0=np.floor(u).astype(int); y0=np.floor(v).astype(int)
    x1=(x0+1)%w; y1=np.minimum(y0+1,h-1)
    fx=(u-x0)[...,None]; fy=(v-y0)[...,None]
    sample=(1-fy)*((1-fx)*pan[y0,x0]+fx*pan[y0,x1])+fy*((1-fx)*pan[y1,x0]+fx*pan[y1,x1])
    sunny=np.clip(sample,0,255).astype(np.uint8)
    # Cool, desaturate and dim the same landscape; no altered track geometry.
    grey=sample[...,0]*.25+sample[...,1]*.55+sample[...,2]*.20
    storm=np.empty_like(sample)
    for c, (weight,offset) in enumerate(((.40,6),(.46,10),(.55,15))):
        storm[...,c]=grey*weight+sample[...,c]*.12+offset
    Image.fromarray(sunny).save(out/f'sky_hd_{face}.rgb',format='SGI',compression='raw')
    Image.fromarray(np.clip(storm,0,255).astype(np.uint8)).save(out/f'sky_storm_{face}.rgb',format='SGI',compression='raw')
    print(face)
