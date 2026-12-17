"""Check statically referenced packaged assets; dynamic Tcl paths need runtime testing."""
from pathlib import Path
import re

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

if errors:
    raise SystemExit("\n".join(errors))
print("Static startup and course asset checks passed (dynamic paths not checked).")
