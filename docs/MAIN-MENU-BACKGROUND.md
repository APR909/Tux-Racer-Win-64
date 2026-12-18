# Animated main menu (experimental)

The main menu rotates through live 3D views of Bunny Hill, Twisty Slope,
Bumpy Ride, Frozen River and Path of Daggers. A camera follows a path above
existing terrain; the game is not simulating a player or using recorded video.
A blue tint and fade keep the original menu text, logo, border and snow legible.
Other menus keep their original backgrounds.

The course loader runs synchronously on the GL thread after a menu frame is
shown. First entry and changes between courses can briefly pause, particularly
on slow systems. The race loader's cache is invalidated so the actual selected
course is reloaded before play. The camera and temporary race settings do not
change the player's score, lives, actual race or cup progression. This remains
an experimental feature until tested with a real Windows OpenGL context.

To use the original menu, choose **3D menu: Off** under Options; shortcut V
works while Options is open. If the menu cannot start, close the game and add
`set menu_3d_background false` to `config/options.txt`, or create that file in
an extracted writable copy of the game. Changes are written on normal exit.

Test startup and menu transitions at 640x480 and widescreen, full-screen and
windowed. Allow all five backgrounds to appear; check fade, clipping, text,
snow, responsiveness and frame rate. Toggle the feature off and on, enter
practice and a tournament race, switch courses and weather, test mirrored
courses, and verify results, lives and progress with a backed-up config folder.
Automated tests cover the camera path, setting persistence, state isolation and
cache invalidation with mocked loading; they do not create a GL context or
validate visual appearance, driver compatibility or performance.
