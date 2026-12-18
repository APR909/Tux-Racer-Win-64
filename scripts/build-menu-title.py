"""Create the high-resolution menu logo from the unmodified original (Pillow)."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
source = ROOT / 'data/textures/menu_title.rgb'
target = ROOT / 'data/remaster/menu_title_hd.rgb'
with Image.open(source) as image:
    if image.size != (256, 128) or image.mode != 'RGBA':
        raise ValueError('Unexpected original menu title format')
    # Pillow's RGBA resize handles alpha while filtering to reduce edge halos.
    result = image.resize((1024, 512), Image.Resampling.LANCZOS)
    target.parent.mkdir(parents=True, exist_ok=True)
    result.save(target, format='SGI', compression='raw')
