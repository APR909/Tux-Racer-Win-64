# Testing

CI runs `tclsh tests/course_metadata.tcl` and `python3 tests/check_assets.py`
on Linux and builds and structurally checks a clean package on Windows. A
Windows fixture also checks that local settings and saves do not enter the
package. The asset check covers literal startup loads and course maps, not
dynamic Tcl paths. The latter verifies expected files, a 64-bit
PE header and absence of saves; it does not launch the game or validate every
asset and DLL dependency. The Tcl test checks bundled contributed-course
metadata, invalid inputs, no command substitution and file-handle closure. The
Linux checks and Windows source-build workflows also compile headless C
regressions for SGI decoding (valid 1–4 channel images, malformed/truncated
headers and RLE rows, and five repeated loads of every checked-in `.rgb` asset)
and texture-limit dimensions, and the low-poly herring profile, normals and
animation bounds. The Windows source-build runtime test also checks that
mismatched course terrain images fail cleanly.

On Linux, the source-build workflow compiles `fish_model_gl_test` and runs it
with Mesa's software renderer under Xvfb. It opens an SDL OpenGL 2.1 context,
calls the production fish renderer, checks the GL error state, rendered pixel
coverage, matrix/attribute stack balance and restoration of touched GL state,
and uploads a 640x480 PPM preview as the `fish-model-mesa-preview` artifact.
This verifies an isolated render, not the fish's in-race visibility, final
appearance on hardware drivers, input/gameplay, or physical audio; those still
need manual testing on a real system.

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

## Source-build menu checks (interactive Windows)

The source-build candidate has an Options button on its main menu. The left
column contains game settings; the right column has falling snow, snow spray,
menu snow, Bunny Hill remaster, other maps remaster and model toggles. Test each independently,
including 640x480 and a larger resolution. Falling snow affects Bunny Hill
races; snow spray is the particles kicked up by Tux; menu snow affects menus.
The Bunny Hill remaster and model options require a restart, as do the marked
display options. Verify toggles persist after a normal exit and restart and
that disabling the remaster does not delete saves. While in Options, F toggles
race snow, P snow spray, U menu snow, H the Bunny Hill profile, O other maps and T models.
Test music and effects volume independently, return to the main menu and re-enter Options,
then exit and restart to check persistence. Cycle each control from 0% through
100% in 10% steps and back to 0%; an initially disabled channel starts at 10%.
Check that previously saved non-preset volumes are retained until changed. In
Options, M/S change music/sound,
D changes display mode, R changes window size, and Escape or B goes back.
Display mode and window-size changes take effect on the next launch; fullscreen
uses the desktop resolution. If audio was disabled with `no_audio`, the menu
cannot reopen the audio device and displays a warning.

In an event cup, select an unlocked, a locked, and (once available) a completed
race. Check that the maximum time, minimum fish and score correspond to the
selected race and difficulty, even when the regular status line shows a previous
result. Practice mode does not have advancement requirements. Complete a race
that meets all thresholds and verify that progression still works.

## Source-build visual comparison (interactive Windows)

Use separate clean folders and the same display settings, course, weather and
camera to compare the original executable with the source build. Compare sunny,
cloudy and night courses, looking for lost detail, clipped highlights, texture
seams and performance issues. The source build gently increases the first course
light's ambient RGB by 4%, clamped to 1; it leaves sky, fog, textures and light
scripts untouched. Set `subtle_lighting` to `false` in the source build's
`config/options.txt` to restore its unmodified course ambient lighting.

Fresh source-build configurations default to `mipmap_type 5` (trilinear
filtering), which smooths transitions between mip levels without replacing the
original texture images. Existing configurations keep their saved value. Set
`mipmap_type` to `3` to use the previous filtering, or to compare performance;
restart after editing. These options do not alter the original executable.

## Race result visibility (interactive Windows)

In an event cup, finish (do not abort) the first race without meeting at
least one requirement. Note the score on Race Over; after continuing, the
selected race should show `Saved result` with the same time, fish and score,
while its advancement thresholds remain on the separate requirements line.
This does not mark the race as won. Exit normally, relaunch and return to the
same player, event, cup and difficulty; the result should still be visible.
Also win a race and select the previous race to inspect its result. Check that
the max time, minimum fish and minimum score are visible for unlocked, locked
and completed races at 640x480 and a larger resolution; verify that the text
does not overlap the result, description, preview, life icons or buttons.
Check practice mode. Completing an event race selects the next race automatically.
Record whether any discrepancy occurs on Race Over, immediately after
continuing, or only after restarting, along with the mode and race details.

### First-race display-list preload

The main menu prepares the loaded Tux model's sphere display lists once, after
its first frame is shown, when `use_sphere_display_list` is enabled. This moves
list creation out of the first draw; it does not preload course textures or
terrain, or guarantee that the graphics driver has finished preparing them.
Compare the first and second starts of the same course after a fresh launch,
with diagnostic logging disabled. Try both original and remastered models and
also `use_sphere_display_list false`. Check menu responsiveness, Tux appearance,
other courses, and switching modes; no interactive GL test is performed in CI.

### Random original race music

Each new race attempt chooses independently among the two original tracks
`race1-jt` and `race2-jt` and three new electronic loops (`race-remix-1.wav` to
`race-remix-3.wav`); repeats are possible. All five original tracker music files
have high-quality mastered OGG versions. The original `.it` modules and their
44.1 kHz, 16-bit stereo WAV renders remain unchanged as fallbacks: playback
tries the mastered OGG, then WAV, then tracker module. The mastering preserves
composition and arrangement, adds a subtle tonal lift, matches level by game
context, and keeps true peaks below -2 dBTP. Intro, racing, pause and resume
should keep that attempt's selection. Check multiple attempts in tournament and
practice, including disabled intro, pause/resume, mute and volume changes.
If the selected file cannot load, another available track is used and kept for
the attempt; if none load or audio is disabled, play remains silent. Selection uses its own PRNG,
not the random sequence used by the game. CI tests selection, Tcl fallback and
SDL_mixer OGG/WAV load/play/pause using a dummy audio driver, and does not listen
to music or exercise a physical device. The test decodes all five original
remasters as well as the existing WAV music.

### Snow-slide sound

Snow terrain now uses `data/sounds/tux_snow_slide.wav`: a four-second,
seamless procedural loop blending a soft friction swish with light granular
crunch, without pitched squeaks. The old `tux_on_snow1.wav` remains the flying
sound and a fallback if the new loop is missing. Regenerate it with
`python3 scripts/generate-snow-slide-sound.py` (standard library only). CI
checks its PCM format, level and loop boundary, tests the Tcl fallback/bindings,
and loads/plays it through SDL_mixer's dummy driver. A real-device listen is
still needed to confirm the subjective sound in-game.

### First-race and menu performance diagnostics

The main menu now reuses the course already loaded for the splash background
when going straight from splash to menu. It still resets and reloads after
other screens/races, and the race loader's cache remains invalidated. If the
splash course has not yet loaded, the main menu loads it as before. This removes
one redundant load; it does not prove or fix the reported first-race stutter.

To investigate on Windows, use an extracted writable source-build package and
back up `config/options.txt`. Close the game and set or add:

```
set write_diagnostic_log true
```

Start the game, wait for the splash background, enter the main menu, and run
Bunny Hill twice with the same settings. Note when the stutter happens, then
quit normally. The game writes `diagnostic_log.txt` in its working directory;
search for lines beginning `PERF`. Share those lines and the game's resolution,
window/full-screen setting, and whether 3D menu and remaster options were on.
The complete diagnostic log also contains system and configuration details;
review it before sharing. Restore `write_diagnostic_log false` (or the backup)
afterward; diagnostic logging itself affects performance and overwrites the log
on each run.

`menu_course_load`, `race_course_load`, and `tux_preload` are wall times on the
main thread. `mode_init` records mode setup. `frames` summarizes at most the
first 120 frames of each mode entry (or fewer if the mode ends), including
buffer swap and any work in that loop. `over_50ms` counts sampled frames whose
wall time exceeded 50 ms. These are not GPU timings: OpenGL work can be
asynchronous and buffer swaps may wait for vertical sync. Short freezes outside
these sampled frames and pauses in event handling may be missed. Logging cannot
identify the cause on its own; compare first and second attempts and a run with
3D menu off. Automated tests cover aggregation and menu background scheduling,
not actual performance or rendering.

### New music, camera and first-run resolution

In Options, **New music** controls whether the three generated tracks are
eligible for the next race attempt. With it Off, only the two original tracks
are selected or used as fallback; music volume and mute remain independent.
Check both settings across restarts and attempts. A fresh source build without
an options file defaults to 1280x720; existing saved resolutions are preserved.
The original packaged executable's configuration template remains unchanged.

During RACING, PAUSED and RESET, the BEHIND, FOLLOW and ABOVE camera target
is 5.2 units from Tux instead of 4.0 (30% farther); terrain clearance can
adjust the actual distance. The prerace intro uses its original 4.0 target.
Test all camera views on hills, trees, jumps, mirroring and reset; no collision
or gameplay geometry changes. Automated tests cover settings, selection and
nominal distances, not real graphical framing or device compatibility.

## Portable Windows download

The Windows source workflow builds the remaster from source and publishes the
`TuxRacerWin-Revamp-portable` artifact. GitHub compresses the staged game folder
once; after downloading and extracting that ZIP, run the root
`TuxRacerWin.exe`. There is no second archive inside. The launcher and data are
at the root, while the game executable and bundled DLLs are in `runtime/`.
The launcher uses the correct working directory even when opened from elsewhere.
CI checks the staged package for required files, nested archives and player
saves. The separate `windows-source-comparison` artifact retains build evidence.

The staging script refuses an existing destination rather than deleting it.
It checks ordinary PE imports recursively and fails on a missing non-system
DLL or failed inspection; this does not prove completeness for DLLs loaded
dynamically. `bash tests/stage_windows_test.sh` exercises those failure cases
without Windows. CI tests do not replace testing startup, graphics, audio and
gameplay on a real Windows machine. Keep the original executable and its
assets as the reference; this portable artifact is the source remaster.
