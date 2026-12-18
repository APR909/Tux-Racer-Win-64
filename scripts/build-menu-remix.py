"""Create the relaxed Revamp menu loop (Python 3 and NumPy).

A new, simple melody and warm electronic tones inspired by the light-hearted
retro feel of Tux Racer. No original tracker samples or melody are used. The
original Joseph Toscano theme remains available when New music is disabled.
"""
from pathlib import Path
import math
import wave
import numpy as np

RATE = 44100
BPM = 76
BEAT = 60.0 / BPM
BARS = 8
FRAMES = round(BARS * 4 * BEAT * RATE)
DURATION = FRAMES / RATE
# Exactly fit all beats into the sample-accurate loop, avoiding accumulated drift.
BEAT = DURATION / (BARS * 4)
LEFT = np.zeros(FRAMES, dtype=np.float64)
RIGHT = np.zeros(FRAMES, dtype=np.float64)


def place(beat, samples, gain, pan=0.0):
    """Mix tails circularly so the end naturally rings into the loop start."""
    start = round(beat * BEAT * RATE)
    indices = (np.arange(len(samples)) + start) % FRAMES
    np.add.at(LEFT, indices, samples * gain * (1 - pan))
    np.add.at(RIGHT, indices, samples * gain * (1 + pan))


def freq(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def bell(note, duration=2.6):
    t = np.arange(round(duration * RATE)) / RATE
    f = freq(note)
    env = (1 - np.exp(-t * 30)) * np.exp(-t * 1.8)
    return env * (np.sin(2 * np.pi * f * t) +
                  .22 * np.sin(2 * np.pi * 2 * f * t) * np.exp(-t * 1.4) +
                  .06 * np.sin(2 * np.pi * 3 * f * t) * np.exp(-t * 3))


def pad(note, duration):
    t = np.arange(round(duration * RATE)) / RATE
    f = freq(note)
    env = np.minimum(t / .38, 1.0) * np.minimum((duration - t) / .55, 1.0)
    return env * (np.sin(2 * np.pi * f * t) +
                  .16 * np.sin(2 * np.pi * 2 * f * t))


def bass(note, duration=1.9):
    t = np.arange(round(duration * RATE)) / RATE
    env = (1 - np.exp(-t * 16)) * np.exp(-t * 1.9)
    return env * np.sin(2 * np.pi * freq(note) * t)


# Eight slow bars: D, B minor, G, A; a few notes per bar leave space.
chords = [(62, 66, 69), (59, 62, 66), (55, 59, 62), (57, 61, 64)]
melody = [
    [(0, 74), (1.5, 78), (3, 81)],
    [(0, 78), (2, 74), (3.5, 71)],
    [(0, 74), (1.5, 79), (3, 78)],
    [(0, 76), (2, 73), (3.5, 69)],
    [(0, 74), (1.5, 78), (3, 81)],
    [(0, 83), (2, 78), (3.5, 74)],
    [(0, 79), (1.5, 78), (3, 74)],
    [(0, 76), (2, 73), (3, 74)],
]
for bar in range(BARS):
    chord = chords[bar % 4]
    for i, note in enumerate(chord):
        place(bar * 4, pad(note, 4.35 * BEAT), .035, (i - 1) * .35)
    place(bar * 4, bass(chord[0] - 24), .12)
    place(bar * 4 + 2, bass(chord[0] - 12), .045, -.12)
    for i, (offset, note) in enumerate(melody[bar]):
        place(bar * 4 + offset, bell(note), .115, -.22 if i % 2 == 0 else .22)
        # A faint delayed echo, wrapped around the loop rather than cut off.
        place(bar * 4 + offset + .75, bell(note), .018, .35 if i % 2 == 0 else -.35)

# Gentle soft limiting, then a common gain. There is no hard end-of-loop fade.
track = np.column_stack((LEFT, RIGHT))
track = np.tanh(track * 1.2) / 1.2 * 1.6
pcm = np.asarray(np.clip(track, -1, 1) * 32767, dtype='<i2')
out = Path(__file__).resolve().parents[1] / 'data/music/start1-revamp.wav'
with wave.open(str(out), 'wb') as f:
    f.setnchannels(2)
    f.setsampwidth(2)
    f.setframerate(RATE)
    f.writeframes(pcm.tobytes())
print(f'Created {out}: {DURATION:.2f}s, peak {np.max(np.abs(track)):.3f}, RMS {np.sqrt(np.mean(track**2)):.3f}')
