"""Rebuild the remaster tree sprite, removing the magenta key spill.

Requires Pillow and NumPy. The tree is a wider visual billboard; its collision
geometry and placement are not modified.
"""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
rgb = np.asarray(Image.open(root / 'artwork/bunny_fir.png').convert('RGB'), dtype=np.float32)
# Estimate magenta background fraction, then un-composite it from edge pixels.
r, g, b = rgb[:,:,0], rgb[:,:,1], rgb[:,:,2]
background = np.clip((np.minimum(r, b) - g) / 255.0, 0, 1)
alpha = 1.0 - background
safe_alpha = np.maximum(alpha, .01)
rgba = np.empty((*alpha.shape, 4), dtype=np.float32)
rgba[:,:,0] = (r - 255 * background) / safe_alpha
rgba[:,:,1] = g / safe_alpha
rgba[:,:,2] = (b - 255 * background) / safe_alpha
rgba[:,:,3] = alpha * 255
rgba = np.uint8(np.clip(rgba, 0, 255))
rgba[alpha < .02] = 0
image = Image.fromarray(rgba, 'RGBA')
# Reframe the transparent margin to make trees fuller without modifying their
# course-specified width, height, position or physical collision properties.
ys, xs = np.where(alpha > .65)
if len(xs) == 0:
    raise ValueError('Tree source contains no opaque subject')
margin = int((xs.max() - xs.min() + 1) * .05)
left, right = max(0, int(xs.min()) - margin), min(image.width, int(xs.max()) + margin + 1)
image = image.crop((left, 0, right, image.height)).resize((512, 512), Image.Resampling.LANCZOS)
image.save(root / 'data/courses/bunny_hill/remaster/tree_fir.rgb', format='SGI', compression='raw')
print('Rebuilt remaster tree; source crop', left, right)
