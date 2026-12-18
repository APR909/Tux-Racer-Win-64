# Animated main menu (experimental)

The startup splash screen and main menu rotate through live 3D views of Bunny Hill, Twisty Slope,
Bumpy Ride, Frozen River and Path of Daggers. A camera follows a path above
existing terrain; the game is not simulating a player or using recorded video.
A blue tint and fade keep the original menu text, logo, border and snow legible.
The splash replaces the original tiled artwork with the 3D title and a
continue prompt. Other menus keep their original backgrounds.

The course loader runs synchronously on the GL thread after a splash or menu
frame is shown. First entry and changes between courses can briefly pause, particularly
on slow systems. When entering the main menu directly from the splash, its
already-loaded background is reused instead of loading it again. The race loader's cache is invalidated so the actual selected
course is reloaded before play. The camera and temporary race settings do not
change the player's score, lives, actual race or cup progression. This remains
an experimental feature until tested with a real Windows OpenGL context.

To use the original splash and menu background, choose **3D menu: Off** under Options; shortcut V
works while Options is open. If the menu cannot start, close the game and add
`set menu_3d_background false` to `config/options.txt`, or create that file in
an extracted writable copy of the game. Changes are written on normal exit.

Test the splash screen (including key and mouse continuation), startup and menu transitions at 640x480 and widescreen, full-screen and
windowed. Allow all five backgrounds to appear; check fade, clipping, text,
snow, responsiveness and frame rate. Toggle the feature off and on, enter
practice and a tournament race, switch courses and weather, test mirrored
courses, and verify results, lives and progress with a backed-up config folder.
Automated tests cover the camera path, setting persistence, state isolation and
cache invalidation with mocked loading; they do not create a GL context or
validate visual appearance, driver compatibility or performance.

## Main menu title

The splash and main menu display the subtitle **Revamp** below the logo; it is
hidden while Options is open to avoid crowding the controls. The Windows title
bar also includes the subtitle while executable/product identity remains
`Tux Racer Win` for compatibility with application detection.

The main-menu logo is an extruded 3D mesh generated from the alpha silhouette
of the original logo. Its front uses a 1024x512 RGBA upscale of the original
256x128 texture; the blue sides have actual depth, and the logo rotates in 3D
with an icy shimmer and animated glint. It is not a newly drawn or AI-generated
logo. The original texture is retained and used on other screens and as a
fallback if the HD texture is missing or cannot load.

Under Options, **Title motion** disables rotation and glow on both screens; a
static, angled 3D logo remains. `python scripts/build-menu-title.py` regenerates the texture and
`python scripts/build-menu-title-mesh.py` regenerates its outline (both require
Pillow). The outline uses a threshold of 128 on the original alpha channel.
CI checks outline coordinates, projected layout bounds, SGI decoding, Tcl
fallback, and configuration persistence. It cannot verify OpenGL rendering,
color, transparency, readability or animation visually.

## Arena attribution before startup

A 3.6-second skippable attribution precedes the startup screen: the Arena logo
and `APR909` fade in and out against black, with a slow zoom. A key press or
mouse press skips only this attribution; a subsequent press advances the
startup screen as before. Missing logo data falls back to a text label. The
logo image is a crop of the Arena brand image published on Arena's
[rebrand announcement](https://arena.ai/blog/lmarena-is-now-arena), converted
to an RGBA SGI texture. It is an attribution, not an endorsement. The
animation uses the existing splash music and does not need audio to function.

## Race selection preview

With **3D menu** enabled, both Practice and Event race selection display a
looping, live 3D flyover of the selected course behind the menu controls, not
prerecorded video or automated gameplay. A translucent tint preserves text
contrast, and the small course thumbnail remains unchanged. The background
follows the selected weather and mirror setting, including visual rain. With
3D menu disabled, or while the course is unavailable/loading, the original
menu background remains visible.
When the selection changes, the previous scene fades to the menu colour; the
new scene fades in after loading. A short debounce avoids loading every course
while scrolling, and returning to the displayed course reverses the fade.
Loading is synchronous and may briefly pause the menu; starting the race reloads the
selected course safely. The preview does not simulate Tux, alter cup progress,
or change track physics. Other menu settings such as the remaster toggles still
apply. The flyover uses the same course data and rendering as the game.

Windows graphical testing should cover rapid course changes, both menu modes,
weather and mirror switches, low resolutions and HiDPI, returning from a race,
starting a race after a preview, the 3D menu toggle, and performance. Automated
headless scheduling tests do not verify OpenGL appearance or driver behavior.
