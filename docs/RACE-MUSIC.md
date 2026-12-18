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
It uses the original melody, sped up by 8% with moderate EQ and reduced gain.
All menu contexts share the same playback, so transitioning between screens
doesn't restart it. `New music: Off` uses the original menu theme, and the
original is used automatically if the variant is missing or fails to load.

To reproduce with FFmpeg/libopenmpt from the already-rendered original WAV:

```
ffmpeg -i data/music/start1-jt.wav -af 'atempo=1.08,equalizer=f=220:width_type=o:width=1:g=1.5,equalizer=f=3500:width_type=o:width=1:g=1.2,volume=0.92' -ar 44100 -ac 2 -c:a pcm_s16le data/music/start1-revamp.wav
```

The WAV is based on the original copyrighted game music; see `data/music/readme`
for the composer. CI uses a dummy audio driver; listen on Windows to assess
sound, loop boundary and transitions with music enabled, muted, toggled, and
with the variant file missing.
