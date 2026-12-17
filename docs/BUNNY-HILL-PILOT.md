# Bunny Hill visual pilot

This is a first, reversible visual experiment for the source-built game, not a
replacement for the original game. The original executable, Bunny Hill course
script, terrain/elevation/tree maps, shared texture images, friction, sky and
fog are unchanged. Other courses do not load the pilot profile.

The two optional terrain images are derivatives of the original `common/snow.rgb`
and `common/ice.rgb`: they are resized from 256 to 512 pixels with Lanczos and
light sharpening using tiled edge sampling. Upscaling does not create new
source detail. In sunny conditions only, the profile also makes a small change
to the first light's ambient and diffuse colors. Cloudy and night lighting are
left as they were in the source build. The source build's independent, existing
`subtle_lighting` setting can still affect all conditions.

The source build enables `bunny_hill_remaster` by default. After running and
exiting the game, set `set bunny_hill_remaster false` in its
`config/options.txt` and restart to compare the unmodified course assets. For
an additional comparison with unmodified source-build ambient lighting, set
`subtle_lighting` to `false`; to compare the former texture filtering, set
`mipmap_type` to `3`. Do not use these source-build configuration parameters
to modify the original executable's settings file. Missing optional pilot
files fall back to the corresponding original assets.

## Manual comparison

Use separate writable copies of the original and source build and back up saves.
Compare Bunny Hill at the same resolution, settings and weather, checking the
start line, snow/ice transitions, seams, motion and performance. Try sunny,
cloudy and night in practice mode, and then load another course to check that
its assets remain original. Toggle the pilot off and on after restarting. Also
check that terrain, physics, objects, times and progression are unchanged.
Automated checks validate the image headers and profile commands, not the
rendered appearance, interaction or performance.

## Texture derivation

The committed pilot images can be regenerated with ImageMagick 6 using the
following command for each of `snow` and `ice` (output may vary between versions):

```sh
convert data/courses/common/snow.rgb -virtual-pixel tile -filter Lanczos \
  -resize 200% -unsharp 0x0.6+0.35+0.02 -depth 8 -type TrueColor \
  -compress none SGI:data/courses/bunny_hill/remaster/snow.rgb
```

The output is an uncompressed 8-bit RGB SGI image supported by the existing
loader. The pilot derivatives inherit the status of the original bundled art;
see `THIRD_PARTY.md` for the outstanding provenance and licensing review.
