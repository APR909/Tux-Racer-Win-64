"""Convert two AI-generated panoramas into 1024px cubemaps (Pillow, NumPy).
The source is remapped equirectangularly; it is not an actual 360° photograph.
"""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
out = root / 'data/courses/bunny_hill/remaster'
size = 1024
coord = 2 * (np.arange(size, dtype=np.float32) + .5) / size - 1
x, y = np.meshgrid(coord, -coord)
one = np.ones_like(x)
faces = {'front': (x,y,-one), 'back': (-x,y,one), 'left': (-one,y,-x),
         'right': (one,y,x), 'top': (x,one,y), 'bottom': (x,-one,-y)}
for name in ('forest', 'glacier'):
    pan = np.asarray(Image.open(root / 'artwork' / f'{name}_panorama.png').convert('RGB'), dtype=np.float32).copy()
    h, w = pan.shape[:2]
    # Blend a narrow band across the panorama's longitude seam.
    band = max(1, w // 24)
    for i in range(band):
        left, right = pan[:, i].copy(), pan[:, w-1-i].copy()
        strength = .5 * (1 - i / band)
        pan[:, i] = left * (1-strength) + right * strength
        pan[:, w-1-i] = right * (1-strength) + left * strength
    for face, (dx, dy, dz) in faces.items():
        length = np.sqrt(dx*dx + dy*dy + dz*dz)
        u = ((np.arctan2(dx, -dz) / (2*np.pi) + .5) * w - .5) % w
        v = np.clip((.5 - np.arcsin(dy / length) / np.pi) * h - .5, 0, h-1)
        x0, y0 = np.floor(u).astype(int), np.floor(v).astype(int)
        x1, y1 = (x0+1) % w, np.minimum(y0+1, h-1)
        fx, fy = (u-x0)[...,None], (v-y0)[...,None]
        sample = (1-fy)*((1-fx)*pan[y0,x0]+fx*pan[y0,x1]) + fy*((1-fx)*pan[y1,x0]+fx*pan[y1,x1])
        Image.fromarray(np.clip(sample,0,255).astype(np.uint8)).save(out / f'sky_{name}_{face}.rgb', format='SGI', compression='raw')
        print(name, face)
