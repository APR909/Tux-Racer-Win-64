TUX RACER - ORIGINAL WINDOWS 64-BIT PACKAGE
===========================================

This text describes the original reference binary package, not the Revamp.
For the Revamp launcher, requirements and current downloads, see README.md
and docs\REQUIREMENTS.md in the repository.

GET RACING
Extract the entire package to a writable folder, such as a folder in Documents.
Keep tuxracer.exe, the DLLs, data, and config together. Double-click
tuxracer.exe to play. Requires Windows 10 or later (64-bit) and a working
OpenGL driver. Do not run directly from a ZIP or a protected folder.

DEFAULT CONTROLS
Steer: Left/Right or J/L        Paddle/flap: Up or I
Brake: Down, Space or K         Jump: E
Trick modifier: D               Reset position: Backspace
Pause: P                        Quit race: Escape or Q
Cameras: 1 follow, 2 behind, 3 above      Screenshot: =

SAVES AND SETTINGS
The game stores settings in config\options.txt and player progress in
config\*.sav beside the executable. Back up both before replacing or moving the
folder. To reset settings, close the game and replace config\options.txt with
the copy from a fresh clean package. This does not reset saves. You can edit
key bindings in options.txt while the game is closed; keep a backup first.

TROUBLESHOOTING
- Missing DLL or data: extract the whole package and preserve its structure.
- Blank screen: back up config\options.txt, set fullscreen to false and try
  x_resolution 640 and y_resolution 480. Restart; update the OpenGL driver.
- No sound: check Windows volume/output. In config\options.txt, check no_audio
  is false and sound_enabled and music_enabled are true. For audio-related
  startup trouble, try setting no_audio to true and restarting.
- Settings or progress not saved: use a writable extracted folder, not a ZIP
  or protected directory. Back up saves before copying them elsewhere.
- To report a problem, include Windows and graphics driver versions and steps
  to reproduce. Set write_diagnostic_log to true while the game is closed, run
  it to reproduce the issue, and attach diagnostic_log.txt if generated after
  reviewing it for private information.

For packaging, source provenance and testing, see docs\BUILDING.md and
docs\TESTING.md. The exact executable source and dependency versions are not
currently established; see docs\THIRD_PARTY.md for outstanding license review.
Tux Racer (C) 1999-2001 Jasmin F. Patry and the Tux Racer team. This build
identifies itself as coming from tuxracer-modern. See COPYING for the game license.
