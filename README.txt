Tux Racer (tuxracer-modern) - 64-bit Windows build
==================================================

Extract the entire clean package to a writable folder, then run tuxracer.exe.
Requires 64-bit Windows 10 or later with a working OpenGL driver.
The game stores settings in config\options.txt and player progress in
config\*.sav beside the executable. Back up those files before replacing the
folder. To reset settings, close the game and replace config\options.txt with
the default from a fresh package. Avoid protected or read-only locations.

For a clean release package from a checkout, in PowerShell run:
  ./scripts/package.ps1 -Destination "C:\path\to\new Tux Racer folder"
The destination must not already exist. The script copies the tracked defaults
from config/options.default.txt, never the local settings or player saves.
See docs/TESTING.md for checks and manual Windows smoke tests.

Source and build provenance, and remaining release blockers, are documented in
docs/BUILDING.md and docs/THIRD_PARTY.md. The exact source used for the
included executable and dependency versions are not currently established.

Tux Racer (C) 1999-2001 Jasmin F. Patry and the Tux Racer team. This build
identifies itself as coming from tuxracer-modern. See COPYING for the game
license and docs/THIRD_PARTY.md for the dependency notice inventory.
