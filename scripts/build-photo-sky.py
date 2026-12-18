"""Build 2048px SGI cube faces from Poly Haven's 8K Snowy Hillside JPG.

Requires Pillow and NumPy. Coordinates match draw_sky's texture mapping; rows
are sampled in bands to keep peak memory reasonable. The SGI writer flips rows
for OpenGL, as it does for the other remaster assets.
"""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
pan = np.asarray(Image.open(root / 'artwork/snowy_hillside.jpg').convert('RGB'))
h, w = pan.shape[:2]
if (w, h) != (8192, 4096):
    raise ValueError('Expected the 8192x4096 tonemapped panorama')
size = 2048
coord = 2 * (np.arange(size, dtype=np.float32) + .5) / size - 1
out = root / 'data/courses/bunny_hill/remaster'
for face in ('front', 'back', 'left', 'right', 'top', 'bottom'):
    result = np.empty((size, size, 3), dtype=np.uint8)
    for start in range(0, size, 128):
        x, y = np.meshgrid(coord, -coord[start:start+128])
        one = np.ones_like(x)
        dx, dy, dz = {'front': (x,y,-one), 'back': (-x,y,one),
                      'left': (-one,y,-x), 'right': (one,y,x),
                      'top': (x,one,y), 'bottom': (x,-one,-y)}[face]
        length = np.sqrt(dx*dx + dy*dy + dz*dz)
        u = ((np.arctan2(dx, -dz) / (2*np.pi) + .5) * w - .5) % w
        v = np.clip((.5 - np.arcsin(dy / length) / np.pi) * h - .5, 0, h-1)
        x0, y0 = np.floor(u).astype(np.int32), np.floor(v).astype(np.int32)
        x1, y1 = (x0+1) % w, np.minimum(y0+1, h-1)
        fx, fy = (u-x0)[...,None], (v-y0)[...,None]
        sample = (1-fy)*((1-fx)*pan[y0,x0]+fx*pan[y0,x1]) + fy*((1-fx)*pan[y1,x0]+fx*pan[y1,x1])
        result[start:start+128] = np.clip(sample, 0, 255).astype(np.uint8)
    Image.fromarray(result).save(out / f'sky_forest_{face}.rgb', format='SGI', compression='raw')
    print(face, flush=True)
