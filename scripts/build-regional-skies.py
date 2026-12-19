"""Build the regional skies from the original artwork (Pillow and NumPy).

Synthetic micro-texture and modest sharpening are confined to the landscape;
they cannot reconstruct details missing from the AI-generated source. Detail is
added in panorama space before cubemap projection, so it is shared at face edges.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

root = Path(__file__).resolve().parents[1]
out = root / 'data/courses/bunny_hill/remaster'
size = 1024


def landscape_detail(image, name, width=4096):
    """Deterministic, low-amplitude material detail; leave the clear sky alone."""
    height = width // 2
    original = image.convert('RGB').resize((width, height), Image.Resampling.LANCZOS)
    sharpened = original.filter(ImageFilter.UnsharpMask(radius=2, percent=115, threshold=3))
    base = np.asarray(original, dtype=np.float32)
    sharp = np.asarray(sharpened, dtype=np.float32)
    # The artwork puts its horizon around 55% of its height. Fade the effect in
    # below that line so cloudless skies do not acquire false grain or halos.
    mask = np.clip((np.arange(height, dtype=np.float32) / height - .51) / .09, 0, 1)[:, None]
    rng = np.random.default_rng(18297 if name == 'forest' else 84271)
    grain = rng.standard_normal((height, width), dtype=np.float32)
    # Wrapped horizontal neighbours avoid a discontinuity at the panorama seam.
    if name == 'forest':
        # Fine, slightly vertical flecks suggest distant tree canopies.
        detail = .55 * grain + .25 * np.roll(grain, 1, axis=0) + .20 * np.roll(grain, -1, axis=0)
        strength = 4.0
    else:
        # Softer, horizontally biased variation for snow and exposed rock.
        detail = .55 * grain + .225 * np.roll(grain, 1, axis=1) + .225 * np.roll(grain, -1, axis=1)
        strength = 2.8
    # Detail is luminance-only so the added texture does not tint the image.
    result = base + mask[..., None] * (np.clip(sharp - base, -14, 14) + strength * detail[..., None])
    return np.clip(result, 0, 255).astype(np.uint8)


def build():
    coord = 2 * (np.arange(size, dtype=np.float32) + .5) / size - 1
    x, y = np.meshgrid(coord, -coord)
    one = np.ones_like(x)
    faces = {'front': (x,y,-one), 'back': (-x,y,one), 'left': (-one,y,-x),
             'right': (one,y,x), 'top': (x,one,y), 'bottom': (x,-one,-y)}
    for name in ('forest', 'glacier'):
        source = Image.open(root / 'artwork' / f'{name}_panorama.png')
        pan = landscape_detail(source, name).astype(np.float32)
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
            print(name, face, flush=True)


if __name__ == '__main__':
    build()
