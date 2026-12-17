# Bunny Hill realistic visual pilot

This is a reversible visual experiment for the source-built game. The original
executable, Bunny Hill course script, terrain/elevation/tree maps, shared texture
images, and friction are unchanged. Other courses do not load this profile.
The source build's previous subtle pilot is retained in Git history.

Bunny Hill uses new AI-generated snow and ice images, processed into repeatable
512-pixel tiles. In sunny conditions, a new AI-generated alpine panorama is
projected onto six skybox faces, and the first course light and fog colour are
adjusted. Cloudy and night use the original sky and lighting rather than the
sunny panorama; the new snow and ice are used in all conditions. The existing
`subtle_lighting` option still affects the source build separately. These are
fixed-function lighting changes, not physical rendering or dynamic shadows.

The source build enables `bunny_hill_remaster` by default. After running and
exiting the game, set `set bunny_hill_remaster false` in its
`config/options.txt` and restart to compare the original course assets. For
unmodified source-build ambient lighting, also set `subtle_lighting` to `false`;
for the former filtering, set `mipmap_type` to `3`. Keep the original game's
settings and executable in a separate folder. If the profile or an individual
terrain image is missing, its original asset remains in use; the sunny skybox
is replaced only when all six faces exist.

## Manual comparison

Use separate writable copies and back up saves. Compare Bunny Hill at the same
resolution and weather, checking the start line, snow and ice transitions,
tile and skybox seams, mountain orientation, fog, movement and performance.
Try sunny, cloudy and night in practice mode; load another course immediately
afterwards to verify its assets and sky remain original. Toggle the pilot off
and on after restarting. Check that the track, physics, objects, time and
progression are unchanged. CI validates the image headers, tile boundaries and
profile commands, not the actual rendered appearance, interactions or speed.

## Artwork and generation

`artwork/bunny_snow.png`, `artwork/bunny_ice.png`, and
`artwork/bunny_panorama.png` are AI-generated source artwork, not photographs
or derivatives of the original textures. With Python 3 and Pillow installed,
run `python scripts/build-bunny-visuals.py` to regenerate the eight uncompressed
8-bit RGB SGI files. Snow and ice use mirrored quadrants to make their edges
repeat; the panorama is bilinearly projected into the orientation used by the
existing renderer. Pillow versions may produce minor pixel differences.
Review image provenance and distribution requirements along with the existing
third-party questions in `THIRD_PARTY.md` before publishing a release.
