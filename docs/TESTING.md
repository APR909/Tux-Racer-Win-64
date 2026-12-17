# Testing

CI runs `tclsh tests/course_metadata.tcl` and `python3 tests/check_assets.py`
on Linux and builds and structurally checks a clean package on Windows. A
Windows fixture also checks that local settings and saves do not enter the
package. The asset check covers literal startup loads and course maps, not
dynamic Tcl paths. The latter verifies expected files, a 64-bit
PE header and absence of saves; it does not launch the game or validate every
asset and DLL dependency. The Tcl test checks bundled contributed-course
metadata, invalid inputs, no command substitution and file-handle closure.

## Manual Windows smoke test

Use an interactive Windows 10/11 x64 machine with an OpenGL driver, preferably
also a clean machine. Create a clean package as described in BUILDING.md in a
writable path containing spaces. Keep the original checkout and its saves
separate. Record Windows/driver versions and failures.

1. Double-click `tuxracer.exe`; confirm the menus render and music plays. Start
   a race, including at least one contributed course; check textures, sound,
   controls, and exiting the race and game.
2. Change a setting and complete a race. Exit, check `config/options.txt` and
   `config/*.sav`, relaunch, and confirm the setting and progress persist.
3. Start the same executable from PowerShell with a different working directory
   (e.g. `Set-Location $env:TEMP; & 'C:\path with spaces\tuxracer.exe'`).
   Verify assets and settings still load and save. If not, report it; this
   checkout does not include source needed to fix executable path handling.
4. Copy the clean package to another writable directory and repeat startup;
   test with audio disabled and a windowed configuration if diagnosing issues.

These are manual checks, not assertions that the packaged binary passed them.
