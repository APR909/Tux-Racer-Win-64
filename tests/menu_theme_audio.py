"""Sanity-check the shipped menu loop without an audio device or NumPy."""
from array import array
from hashlib import sha256
from pathlib import Path
import math
import sys
import wave

music = Path(__file__).resolve().parents[1] / 'data/music'
with wave.open(str(music / 'start1-revamp.wav'), 'rb') as f:
    assert (f.getnchannels(), f.getsampwidth(), f.getframerate()) == (2, 2, 44100)
    assert 24 * 44100 < f.getnframes() < 27 * 44100
    pcm = f.readframes(f.getnframes())
with wave.open(str(music / 'start1-jt.wav'), 'rb') as f:
    original = f.readframes(f.getnframes())
assert sha256(pcm).digest() != sha256(original).digest()
samples = array('h')
samples.frombytes(pcm)
if sys.byteorder != 'little':
    samples.byteswap()
peak = max(abs(v) for v in samples) / 32768
rms = math.sqrt(sum(v * v for v in samples) / len(samples)) / 32768
assert .04 < rms < .20 and peak < .95, (rms, peak)
assert abs(samples[0] - samples[-2]) < 600 and abs(samples[1] - samples[-1]) < 600
print(f'Menu theme format, level, distinct audio and loop boundary checked (RMS {rms:.3f})')
