"""Check statically referenced packaged assets; dynamic Tcl paths need runtime testing."""
from array import array
from pathlib import Path
import math
import re
import struct
import sys
import wave

root = Path(__file__).resolve().parents[1]
data = root / "data"
errors = []

# The startup script loads these paths relative to data/.
init = (data / "tuxracer_init.tcl").read_text()
startup_assets = re.findall(
    r"(?:^|\[)\s*(tux_load_(?:music|sound|texture))\s+\S+\s+([^\s\]}]+)",
    init,
    re.MULTILINE,
)
if not startup_assets:
    errors.append("No startup asset references found")
for command, path in startup_assets:
    if not (data / path).is_file():
        errors.append(f"{command}: missing {path}")

# Keep each original tracker and its rendered WAV as fallbacks, and ship a
# compact high-quality OGG master that the game prefers when available.
for name in ("start1-jt", "options1-jt", "race1-jt", "race2-jt", "wonrace1-jt"):
    wav = data / "music" / (name + ".wav")
    original = data / "music" / (name + ".it")
    remaster = data / "music" / (name + "-remastered.ogg")
    if not original.is_file():
        errors.append(f"Missing original tracker music: {original}")
    try:
        with wave.open(str(wav), "rb") as f:
            if (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getcomptype()) != (2, 2, 44100, "NONE") or f.getnframes() < 44100:
                errors.append(f"Invalid WAV music format or duration: {wav}")
    except (OSError, EOFError, wave.Error) as exc:
        errors.append(f"Cannot read WAV music {wav}: {exc}")
    if not remaster.is_file():
        errors.append(f"Missing original music remaster: {remaster}")
    else:
        try:
            with remaster.open("rb") as f:
                if f.read(4) != b"OggS":
                    errors.append(f"Invalid Ogg/Vorbis header: {remaster}")
            if remaster.stat().st_size >= wav.stat().st_size:
                errors.append(f"Remastered OGG should be smaller than its WAV fallback: {remaster}")
        except OSError as exc:
            errors.append(f"Cannot read remastered music {remaster}: {exc}")

try:
    with wave.open(str(data / "music/start1-revamp.wav"), "rb") as f:
        if (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getcomptype()) != (2, 2, 44100, "NONE") or f.getnframes() < 10*44100:
            errors.append("Invalid Revamp menu music WAV")
except (OSError, EOFError, wave.Error) as exc:
    errors.append(f"Cannot read Revamp menu music WAV: {exc}")

for n in range(1, 4):
    path = data / "music" / f"race-remix-{n}.wav"
    try:
        with wave.open(str(path), "rb") as f:
            if (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getcomptype()) != (2, 2, 44100, "NONE") or f.getnframes() < 30*44100:
                errors.append(f"Invalid new race WAV: {path}")
    except (OSError, EOFError, wave.Error) as exc:
        errors.append(f"Cannot read new race WAV {path}: {exc}")

# Course elevation, terrain and tree maps are loaded relative to each course.
courses = list((data / "courses").rglob("course.tcl"))
if not courses:
    errors.append("No course scripts found")
for course in courses:
    for command, filename in re.findall(
        r"^\s*(tux_elev|tux_terrain)\s+([^\s;]+)",
        course.read_text(),
        re.MULTILINE,
    ):
        if not (course.parent / filename).is_file():
            errors.append(f"{course.relative_to(root)}: {command} missing {filename}")
    if not (course.parent / "trees.rgb").is_file():
        errors.append(f"{course.relative_to(root)}: missing trees.rgb")

# Visual sprites must be RGBA SGI with meaningful transparency.
for asset in ("cloud_puff.rgb",):
    path = data / "remaster" / asset
    if not path.is_file():
        errors.append(f"Missing effect sprite {path}")
        continue
    raw = path.read_bytes()
    if (len(raw) != 512 + 256*256*4 or
        struct.unpack(">HBBHHHH", raw[:12]) != (474, 0, 1, 3, 256, 256, 4)):
        errors.append(f"Invalid effect sprite {path}")
    elif 0 not in raw[512+3*256*256:] or max(raw[512+3*256*256:]) == 0:
        errors.append(f"Effect sprite lacks transparent/visible pixels {path}")
try:
    with wave.open(str(data / "sounds/fish_goal.wav"), "rb") as cue:
        if (cue.getnchannels(), cue.getsampwidth(), cue.getframerate()) != (1, 2, 44100) or cue.getnframes() < 4410:
            errors.append("Invalid fish goal cue format")
except (OSError, EOFError, wave.Error) as exc:
    errors.append(f"Cannot read fish goal cue: {exc}")

# Snow sliding has a dedicated, seamless procedural loop; the old sound stays
# available for flying and as the fallback selected by the Tcl setup script.
snow_slide = data / "sounds/tux_snow_slide.wav"
try:
    with wave.open(str(snow_slide), "rb") as slide:
        params = (slide.getnchannels(), slide.getsampwidth(), slide.getframerate(), slide.getcomptype())
        frame_count = slide.getnframes()
        raw = slide.readframes(frame_count)
    if params != (2, 2, 44100, "NONE") or not 3.5 <= frame_count / 44100 <= 4.5:
        errors.append(f"Invalid snow-slide WAV format or duration: {snow_slide}")
    else:
        samples = array("h")
        samples.frombytes(raw)
        if sys.byteorder != "little":
            samples.byteswap()
        if samples:
            peak = max(abs(value) for value in samples) / 32768.0
            rms = math.sqrt(sum(value * value for value in samples) / len(samples)) / 32768.0
            if not 0.02 <= rms <= 0.06 or peak > 0.5:
                errors.append(f"Snow-slide WAV level out of range: RMS {rms:.4f}, peak {peak:.4f}")
            step_energy = 0
            step_count = 0
            for channel in (0, 1):
                for i in range(channel + 2, len(samples), 2):
                    delta = samples[i] - samples[i - 2]
                    step_energy += delta * delta
                    step_count += 1
            typical_step = math.sqrt(step_energy / max(step_count, 1))
            seam_step = math.sqrt(
                ((samples[0] - samples[-2]) ** 2 +
                 (samples[1] - samples[-1]) ** 2) / 2
            )
            if seam_step > 3.0 * typical_step:
                errors.append(f"Snow-slide WAV has a loop click: {seam_step:.1f} vs {typical_step:.1f}")
        else:
            errors.append(f"Snow-slide WAV contains no samples: {snow_slide}")
except (OSError, EOFError, wave.Error) as exc:
    errors.append(f"Cannot read snow-slide WAV: {exc}")

# Optional Arena intro texture is packaged for source builds.
arena_logo = data / "remaster/arena_logo.rgb"
if not arena_logo.is_file():
    errors.append("Missing Arena intro logo")
else:
    arena_raw = arena_logo.read_bytes()
    if (len(arena_raw) != 512 + 512 * 512 * 4 or
        struct.unpack(">HBBHHHH", arena_raw[:12]) != (474, 0, 1, 3, 512, 512, 4)):
        errors.append("Invalid Arena logo SGI texture")
    elif 0 not in arena_raw[512+3*512*512:] or 255 not in arena_raw[512+3*512*512:]:
        errors.append("Arena logo must include transparent and opaque pixels")

# High-resolution logo retains original RGBA format and aspect ratio.
logo = data / "remaster/menu_title_hd.rgb"
if not logo.is_file():
    errors.append("Missing HD menu title")
else:
    raw_logo = logo.read_bytes()
    if (len(raw_logo) != 512 + 1024 * 512 * 4 or
        struct.unpack(">HBBHHHH", raw_logo[:12]) != (474, 0, 1, 3, 1024, 512, 4)):
        errors.append("Invalid HD menu title SGI texture")
    elif 0 not in raw_logo[512 + 3 * 1024 * 512:] or 255 not in raw_logo[512 + 3 * 1024 * 512:]:
        errors.append("HD menu title alpha channel lacks transparent or opaque pixels")

# Bundled HD sunny and overcast skies; all six faces must be present and 1024px.
for prefix in ("sky_hd", "sky_storm"):
    for face in ("front", "back", "left", "right", "top", "bottom"):
        path = data / "courses/bunny_hill/remaster" / f"{prefix}_{face}.rgb"
        if not path.is_file():
            errors.append(f"Missing HD sky face {path}")
            continue
        with path.open("rb") as f:
            header = f.read(12)
        if path.stat().st_size != 512 + 1024*1024*3 or struct.unpack(">HBBHHHH", header) != (474, 0, 1, 3, 1024, 1024, 3):
            errors.append(f"Invalid HD sky face {path}")
for prefix in ("sky_forest", "sky_glacier"):
    for face in ("front", "back", "left", "right", "top", "bottom"):
        path = data / "courses/bunny_hill/remaster" / f"{prefix}_{face}.rgb"
        if not path.is_file():
            errors.append(f"Missing regional sky face {path}")
            continue
        with path.open("rb") as f:
            header = f.read(12)
        if path.stat().st_size != 512 + 1024*1024*3 or struct.unpack(">HBBHHHH", header) != (474, 0, 1, 3, 1024, 1024, 3):
            errors.append(f"Invalid regional sky face {path}")
# Adjacent side faces sample the same panorama edge. Permit ordinary
# one-texel sampling differences, but catch broken orientation or seams.
for prefix in ("sky_forest", "sky_glacier"):
    edges = {}
    for face in ("front", "right", "back", "left"):
        path = data / "courses/bunny_hill/remaster" / f"{prefix}_{face}.rgb"
        if path.is_file() and path.stat().st_size == 512 + 1024 * 1024 * 3:
            raw = path.read_bytes()[512:]
            edges[face] = raw
    if len(edges) == 4:
        for a, b in (("front", "right"), ("right", "back"), ("back", "left"), ("left", "front")):
            diff = 0
            for channel in range(3):
                layer = channel * 1024 * 1024
                for row in range(1024):
                    diff += abs(edges[a][layer + row * 1024 + 1023] - edges[b][layer + row * 1024])
            if diff / (1024 * 3) > 5:
                errors.append(f"Regional sky seam mismatch: {prefix} {a}/{b}")

icon = data / "remaster/weather_icons.rgb"
if not icon.is_file():
    errors.append("Missing weather selector icons")
else:
    with icon.open("rb") as f:
        header = f.read(12)
    if icon.stat().st_size != 512+64*32*4 or struct.unpack(">HBBHHHH", header) != (474, 0, 1, 3, 64, 32, 4):
        errors.append("Invalid weather selector icons")

# The optional Bunny Hill profile uses uncompressed 8-bit, three-channel SGI
# images supported by the engine's image loader. Check headers and payloads.
for name in ("snow", "ice", "sky_front", "sky_back", "sky_left", "sky_right", "sky_top", "sky_bottom"):
    path = data / "courses" / "bunny_hill" / "remaster" / (name + ".rgb")
    if not path.is_file():
        errors.append(f"Bunny Hill visual profile missing {path.name}")
        continue
    raw = path.read_bytes()
    expected = (474, 0, 1, 3, 512, 512, 3)
    if len(raw) != 512 + 512 * 512 * 3 or struct.unpack(">HBBHHHH", raw[:12]) != expected:
        errors.append(f"Invalid Bunny Hill SGI texture: {path}")

# Keep the explicit shared-profile allowlist in sync with bundled maps and
# verify relative asset paths for both base and contributed course directories.
header = (root / "engine/src/course_remaster.h").read_text()
allowed = set(re.findall(r'"((?:contrib/)?[a-z_]+)"', header)) - {'bunny_hill'}
expected = {str(c.parent.relative_to(data / "courses")).replace("\\", "/")
            for c in courses if c.parent.name != "bunny_hill"}
if allowed != expected:
    errors.append(f"Remaster course allowlist differs from bundled courses: {allowed ^ expected}")
for name in expected:
    course_dir = data / "courses" / name
    shared = course_dir / ("../../bunny_hill" if name.startswith("contrib/") else "../bunny_hill")
    if not (shared / "remaster/visuals.tcl").is_file():
        errors.append(f"Cannot resolve shared visual profile from {name}")

if errors:
    raise SystemExit("\n".join(errors))
# The evergreen sprite must be a valid RGBA image with both opaque and
# transparent pixels so alpha-tested vegetation works with the legacy loader.
path = data / "courses" / "bunny_hill" / "remaster" / "tree_fir.rgb"
if not path.is_file():
    raise SystemExit("Missing remastered evergreen sprite")
raw = path.read_bytes()
if len(raw) != 512 + 512 * 512 * 4 or struct.unpack(">HBBHHHH", raw[:12]) != (474, 0, 1, 3, 512, 512, 4):
    raise SystemExit("Invalid remastered evergreen SGI texture")
alpha = raw[512 + 3 * 512 * 512:]
if 0 not in alpha or 255 not in alpha:
    raise SystemExit("Evergreen sprite is missing transparent or opaque pixels")
# Visible foliage should fill the billboard and not retain the magenta key.
plane = 512 * 512
red = raw[512:512+plane]; green = raw[512+plane:512+2*plane]; blue = raw[512+2*plane:512+3*plane]
visible = sum(a >= 128 for a in alpha)
pink = sum(a >= 128 and r > g+35 and b > g+35 for r, g, b, a in zip(red, green, blue, alpha))
if visible < plane * .30 or pink > visible * .01:
    raise SystemExit(f"Evergreen framing or magenta spill regression: {visible}, {pink}")

# Verify generated terrain textures repeat at their opposing boundaries.
for name in ("snow", "ice"):
    raw = (data / "courses" / "bunny_hill" / "remaster" / (name + ".rgb")).read_bytes()[512:]
    size = 512
    for plane in range(3):
        layer = raw[plane * size * size:(plane + 1) * size * size]
        if layer[:size] != layer[-size:] or any(layer[y*size] != layer[y*size+size-1] for y in range(size)):
            raise SystemExit(f"Bunny Hill texture edges do not tile: {name}")
print("Static startup and course asset checks passed (dynamic paths not checked).")
