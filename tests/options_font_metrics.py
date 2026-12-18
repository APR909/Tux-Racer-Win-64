"""Check real font advances for every options label in the fixed-width columns."""
import re
import struct
from pathlib import Path

root = Path(__file__).resolve().parent.parent
bindings = (root / 'data/tuxracer_init.tcl').read_text()
def size(name):
    match = re.search(r'tux_bind_font -binding ' + name + r' -font trebuchet_white -size (\d+)', bindings)
    assert match, name
    return int(match.group(1))
font_size = size('options_label')
assert size('options_label_hilit') == font_size
source = (root / 'engine/src/game_type_select.c').read_text()
assert source.count('250, 32, "options_label"') == 14
assert 'button_set_hilit_font_binding(all[i], "options_label_hilit")' in source
font = (root / 'data/fonts/trebuchet.tfm').read_bytes()
assert font[:8] == b'\xfftfmxV4\x12'
_, _, ascent, _, count = struct.unpack_from('<5i', font, 8)
metrics = {}
for i in range(count):
    char, width, height, x_offset, y_offset, advance, _, x, y = struct.unpack_from('<HBBbbbBhh', font, 28 + 12 * i)
    metrics[chr(char)] = (width, x_offset, advance)
labels = ([f'{name}: {i}%' for name in ('Music', 'Sound') for i in range(101)] +
          [f'Display: {mode}*' for mode in ('Windowed', 'Fullscreen')] +
          [f'Window: {w} x {h}*' for w, h in ((640,480), (800,600), (1024,768), (1280,720), (1920,1080))] +
          [f'{name}: {state}' + ('*' if name in ('Bunny remaster', 'Other maps', 'Models') else '')
           for name in ('3D menu', 'Title motion', 'New music', 'Race snow', 'Snow spray', 'Menu snow', 'Bunny remaster', 'Other maps', 'Models') for state in ('On', 'Off')] + ['Back'])
for label in labels:
    cursor = 0
    left = right = 0
    for char in label:
        width, offset, advance = metrics[char]
        left = min(left, cursor + offset)
        right = max(right, cursor + offset + width)
        cursor += advance
    # Button rendering centers by total advance; account for glyph overhang too.
    span = max(cursor, 2 * right - cursor, cursor - 2 * left) * font_size / ascent
    assert span <= 242, f'{label}: {span:.1f}px exceeds button width with margin'
# At the minimum supported size, seven rows and Back remain in the viewport
# and clear the status footer (baseline y=20, 18px high).
for h in (480, 600, 720, 768, 1080):
    top_y = min(int(0.4*h - 115) + 230, h - 128)
    rows = [top_y - 32 - 33*i for i in range(7)]
    back = top_y - 32 - 33*7
    assert back >= 40 and back + 32 < rows[-1]
    assert all(rows[i+1] + 32 < rows[i] for i in range(6))
print('Option labels and rows fit, including glyph overhang and highlight.')
