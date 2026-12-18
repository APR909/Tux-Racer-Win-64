# Race music

By default each attempt selects one of five tracks using a PRNG independent of gameplay:
the two original tracks by Joseph Toscano and three newly composed electronic
loops (`race-remix-1.wav`, `race-remix-2.wav`, `race-remix-3.wav`). A track may
repeat on consecutive attempts. In Options, **New music: Off** restricts new
attempts and fallback to the two original tracks, and restores the original
menu theme; the setting is saved on exit.
The chosen track is shared by intro, racing and
pause; if a track cannot load, the engine tries the others and keeps the first
available fallback for the rest of the attempt. Muting music remains supported.

The three new tracks are algorithmically synthesized compositions, inspired
broadly by retro electronic race music. They do not use the original `.it`
samples or melodies and are not recordings from the original game. Their
arrangements and sounds are intentionally simple; they have not been auditioned
through an actual Windows audio device. The new audio files are stereo 44.1 kHz
16-bit PCM WAV, roughly 40–44 seconds each, with a short fade at the loop seam.
The program that generates them is `scripts/generate-race-music.py` (Python and
NumPy required). Output may vary slightly with NumPy/platform versions.

CI tests selection, missing files, Tcl bindings and SDL_mixer load/play/pause
with a dummy driver. Listen in Windows to check style, loudness relative to the
original tracks, audible loop seams and pause/resume behavior. The original
tracks and their tracker-format fallbacks remain unchanged.

## Revamp menu variant

The splash and menu use `start1-revamp.wav` by default; it is a processed
variant of Joseph Toscano's original `start1-jt.wav`, not a new composition.
The initial 8% speed adjustment was reported as hard to notice. This version
adds a distinct synthesized drum arrangement while keeping the original melody,
and uses a short fade at the loop boundary. The percussion's timing is estimated
from the original module's initial tracker tempo and may need listening tests.

All menu screens use the same context, so transitioning between them does not
restart it. **Options → New music: On** enables the variant and new race themes;
Off restores the originals. If the menu variant is missing or cannot play, the
original is used. `scripts/build-menu-remix.py` regenerates the track from the
original WAV using FFmpeg and NumPy. The original music is preserved and is
credited to Joseph Toscano in `data/music/readme`.

CI exercises the actual startup Tcl bindings and engine music switching using
SDL_mixer's dummy audio driver, as well as individual audio file loading. A real
Windows listening test is still needed to judge style, volume and loop timing.
