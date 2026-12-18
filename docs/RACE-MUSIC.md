# Race music

By default each attempt selects one of five tracks using a PRNG independent of gameplay:
the two original tracks by Joseph Toscano and three newly composed electronic
loops (`race-remix-1.wav`, `race-remix-2.wav`, `race-remix-3.wav`). A track may
repeat on consecutive attempts. In Options, **New music: Off** restricts new
attempts and fallback to the two original tracks; the setting is saved on exit.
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
