"""Build Bunny Hill SGI assets from the AI-generated source art (Pillow required)."""
from math import atan2, asin, pi, sqrt
from pathlib import Path
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "artwork"
OUT = ROOT / "data/courses/bunny_hill/remaster"
SIZE = 512
OUT.mkdir(parents=True, exist_ok=True)

# Mirrored quadrants ensure opposing edges join, without changing course maps.
for name in ("snow", "ice"):
    tile = Image.open(SOURCE / f"bunny_{name}.png").convert("RGB").resize((SIZE // 2, SIZE // 2), Image.Resampling.LANCZOS)
    base = Image.new("RGB", (SIZE, SIZE))
    base.paste(tile, (0, 0))
    base.paste(ImageOps.mirror(tile), (SIZE // 2, 0))
    base.paste(ImageOps.flip(tile), (0, SIZE // 2))
    base.paste(ImageOps.flip(ImageOps.mirror(tile)), (SIZE // 2, SIZE // 2))
    base.save(OUT / f"{name}.rgb", format="SGI", compression="raw")

# Add reproducible fine surface detail after producing the base tiles.
import runpy
runpy.run_path(str(ROOT / "scripts/build-snow-surfaces.py"))

panorama = Image.open(SOURCE / "bunny_panorama.png").convert("RGB")
w, h = panorama.size
src = panorama.load()

def sample(direction):
    x, y, z = direction
    length = sqrt(x*x + y*y + z*z)
    # Bilinear sample, wrapping longitude and clamping at the poles.
    px = ((atan2(x, -z) / (2*pi) + 0.5) * w - 0.5) % w
    py = max(0.0, min(h - 1.0, (0.5 - asin(y / length) / pi) * h - 0.5))
    x0, y0 = int(px), int(py)
    x1, y1 = (x0 + 1) % w, min(y0 + 1, h - 1)
    fx, fy = px - x0, py - y0
    return tuple(round((1-fy)*((1-fx)*src[x0,y0][c]+fx*src[x1,y0][c]) +
                       fy*((1-fx)*src[x0,y1][c]+fx*src[x1,y1][c])) for c in range(3))

# Directions match the texture coordinates in course_render.c; images have
# their origin at the top left, while the renderer uses OpenGL's bottom left.
faces = {
    "front": lambda x, y: (x, y, -1),
    "back": lambda x, y: (-x, y, 1),
    "left": lambda x, y: (-1, y, -x),
    "right": lambda x, y: (1, y, x),
    "top": lambda x, y: (x, 1, y),
    "bottom": lambda x, y: (x, -1, -y),
}
for name, direction in faces.items():
    image = Image.new("RGB", (SIZE, SIZE))
    out = image.load()
    for row in range(SIZE):
        y = 1 - 2*(row + 0.5)/SIZE
        for col in range(SIZE):
            x = 2*(col + 0.5)/SIZE - 1
            out[col, row] = sample(direction(x, y))
    image.save(OUT / f"sky_{name}.rgb", format="SGI", compression="raw")

# Key the generated magenta backdrop to RGBA, with partial alpha at foliage
# edges. Tree dimensions and collision geometry remain supplied by the course.
source = Image.open(SOURCE / "bunny_fir.png").convert("RGB")
rgba = Image.new("RGBA", source.size)
source_px, target_px = source.load(), rgba.load()
for row in range(source.height):
    for col in range(source.width):
        r, g, b = source_px[col, row]
        key = max(0, min(255, (min(r, b) - g - 20) * 255 // 215))
        a = 255 - key
        if a == 0:
            target_px[col, row] = (0, 0, 0, 0)
        else:
            # Neutralize pink spill on partially transparent edges.
            spill = key * max(0, min(r, b) - g) // 255
            target_px[col, row] = (max(0, r-spill), g, max(0, b-spill), a)
rgba = rgba.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
rgba.save(OUT / "tree_fir.rgb", format="SGI", compression="raw")
