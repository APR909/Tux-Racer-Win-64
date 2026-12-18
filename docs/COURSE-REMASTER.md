# Shared course remaster: first pass

The twelve other bundled courses reuse Bunny Hill's existing snow, ice,
evergreen and sunny mountain sky assets, lighting and fog profile. This is a
shared visual pass, **not** twelve individually authored landscapes or new 3D
meshes. The five original and eight contributed courses keep their own scripts,
heightmaps, terrain and item placement, friction, track layout and collision
geometry. Cloudy and night retain their original sky and lighting. The higher
Bunny Hill terrain detail remains limited to Bunny Hill to avoid an unmeasured
performance cost on the other, differently sized tracks.

`other_courses_remaster` controls the twelve courses independently of
`bunny_hill_remaster`. In Options, use **Other maps** or **Bunny remaster**;
restart after changes. Unlisted custom courses are not altered. `realistic_models`
controls the tree sprite and crossed planes as well as Tux, and `bunny_snowfall`
(now shown as **Race snow**) controls visual snowfall on remastered courses.
Turn the corresponding remaster option off to use original course visuals;
`subtle_lighting` and filtering remain separate settings.

The profile falls back to the original visuals if its script or individual
assets are absent. It uses the common assets inside the Bunny Hill remaster
folder; do not remove that folder to disable Bunny Hill while keeping other
courses enabled. In-game settings are the intended way to switch them off.

Automated tests exercise profile selection, the shipped course directory paths,
bare Tcl profile evaluation and image decoding without OpenGL. They do not
render or play courses. Test every map in sunny, cloudy and night conditions,
with both remaster toggles and models on/off, including switching courses in a
single session, mirrored courses, races and practice. Check performance, fog,
transparency, sky, collision, progression and appearance at 640x480 and higher.
Back up saves before using an experimental build.
