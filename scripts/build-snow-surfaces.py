"""Rebuild the optional 512px snow/ice surface art. Pillow and NumPy required."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageOps, ImageFilter

root = Path(__file__).resolve().parents[1]
out = root / 'data/courses/bunny_hill/remaster'
size = 512
rng = np.random.default_rng(2301)
for name in ('snow', 'ice'):
    tile = Image.open(root / 'artwork' / f'bunny_{name}.png').convert('RGB').resize((256, 256), Image.Resampling.LANCZOS)
    base = Image.new('RGB', (size, size))
    base.paste(tile, (0, 0)); base.paste(ImageOps.mirror(tile), (256, 0))
    base.paste(ImageOps.flip(tile), (0, 256)); base.paste(ImageOps.flip(ImageOps.mirror(tile)), (256, 256))
    # Mirror the fine detail too: opposing texture edges join when repeated.
    grain = rng.normal(0, 1, (256, 256))
    grain = np.concatenate((grain, np.fliplr(grain)), axis=1)
    grain = np.concatenate((grain, np.flipud(grain)), axis=0)
    blurred = np.asarray(Image.fromarray(np.uint8(np.clip(grain*28+128, 0, 255))).filter(ImageFilter.GaussianBlur(2.5)), dtype=np.float32) - 128
    pixels = np.asarray(base, dtype=np.float32)
    strength = 1.5 if name == 'snow' else .8
    pixels += (grain*strength + blurred*.30)[...,None]
    if name == 'ice':
        # Gentle periodic highlights; texture only, not surface physics.
        yy, xx = np.mgrid[0:size, 0:size]
        sheen = np.maximum(0, np.cos(2*np.pi*(3*xx+2*yy)/size)-.93)*16
        pixels += sheen[...,None] * np.array([.35, .65, 1.0], dtype=np.float32)
    # Ensure exact opposite edges, including periodic highlights, tile cleanly.
    pixels[-1, :, :] = pixels[0, :, :]
    pixels[:, -1, :] = pixels[:, 0, :]
    Image.fromarray(np.uint8(np.clip(pixels, 0, 255))).save(out / f'{name}.rgb', format='SGI', compression='raw')
    print('Built', name)
