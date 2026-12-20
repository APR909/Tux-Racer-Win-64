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
original tracks, audible loop seams and pause/resume behavior. The five original
Joseph Toscano tracker modules and their rendered WAVs are preserved; playback
falls back to WAV and then tracker if a remastered OGG cannot be decoded.

## Original music remasters

All five original themes now have a faithful mastered OGG rendition:
`start1-jt`, `options1-jt`, `race1-jt`, `race2-jt` and `wonrace1-jt`. The
arrangements, melodies and tracker sources are unchanged. A gentle 28 Hz rumble
cut and subtle low/presence lift are followed by context-aware loudness matching
and a -2 dBTP ceiling, with no heavy compression. The masters use high-quality
Vorbis encoding and are preferred at startup; playback falls back to the original
PCM WAV and then the original `.it` module.

Regenerate the OGG files with `python scripts/remaster-original-music.py`; this
requires FFmpeg built with `libvorbis` (or `imageio-ffmpeg`). The master levels
keep Options quieter, bring both race tracks close to the new race loops, and
match the original start/win themes to their menu/result contexts. CI checks
the OGG headers, decodes every master and verifies its loudness and true-peak
targets; the Windows SDL_mixer dummy-driver test loads, plays and pauses all
five masters. A real-device Windows listen is still needed to judge tonal lift
and transitions. The original `.it` modules and PCM `.wav` renders remain
unchanged in the package as fallbacks.

## Relaxed menu theme

With **New music: On** (the default), the splash and menus use the new
`start1-revamp.wav`: a slow, sparse electronic melody with soft bell, pad and
bass sounds, inspired by the light-hearted retro character of the original.
It is a new composition, not a rearrangement or a recording of the original
melody. It loops for approximately 25 seconds. The original Joseph Toscano
music and tracker fallback remain unchanged; **New music: Off** restores it
and limits race music to the two original tracks. If the new file is missing
or cannot play, the original menu theme is used automatically.

The same music context is shared across menu screens so it continues rather
than restarting. `scripts/build-menu-remix.py` regenerates the theme using
Python and NumPy. CI verifies the file, actual Tcl binding and selection,
fallback and SDL_mixer playback with a dummy audio driver. A Windows listening
test is still needed to judge the melody, relative volume and loop seam.
