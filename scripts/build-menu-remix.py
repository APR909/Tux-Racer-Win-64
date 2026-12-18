"""Rebuild the Revamp menu variant from the original rendered WAV.

Requires FFmpeg on PATH (or FFMPEG_BINARY) and NumPy. The original composition
and samples remain those of Joseph Toscano; only a drum arrangement is new.
"""
from pathlib import Path
import os
import subprocess
import tempfile
import wave
import numpy as np

root = Path(__file__).resolve().parents[1]
src = root/'data/music/start1-jt.wav'
out = root/'data/music/start1-revamp.wav'
rate = 44100
with tempfile.TemporaryDirectory() as tmp:
    sped = Path(tmp)/'sped.wav'
    subprocess.run([os.environ.get('FFMPEG_BINARY', 'ffmpeg'), '-v', 'error', '-y',
                    '-i', str(src), '-af', 'atempo=1.08', '-ar', str(rate), '-ac', '2',
                    '-c:a', 'pcm_s16le', str(sped)], check=True)
    with wave.open(str(sped), 'rb') as f:
        assert f.getnchannels() == 2 and f.getsampwidth() == 2 and f.getframerate() == rate
        music = np.frombuffer(f.readframes(f.getnframes()), dtype='<i2').astype(np.float32).reshape(-1,2)/32768

rng = np.random.default_rng(1776)
drums = np.zeros_like(music)
def add(at, clip, level, pan=0):
    offset = round(at*rate)
    if offset >= len(drums): return
    n = min(len(clip), len(drums)-offset)
    drums[offset:offset+n,0] += clip[:n]*level*(1-pan)
    drums[offset:offset+n,1] += clip[:n]*level*(1+pan)

def kick():
    t = np.arange(round(.24*rate))/rate
    return np.sin(2*np.pi*(45*t + 95*(1-np.exp(-t*24))/24))*np.exp(-t*16)
def snare():
    t=np.arange(round(.14*rate))/rate
    noise=rng.standard_normal(len(t))
    return (.48*(noise-np.r_[0,noise[:-1]]*.55)+.3*np.sin(2*np.pi*190*t))*np.exp(-t*25)
def hat():
    t=np.arange(round(.045*rate))/rate
    noise=rng.standard_normal(len(t))
    return (noise-np.r_[0,noise[:-1]]*.8)*np.exp(-t*90)

# The original Impulse Tracker header has initial tempo 115, speed 4. A
# half-time pulse is 86.25 BPM before the 8% speed increase. This is an
# arrangement estimate; tracker tempo changes could affect alignment.
beat=60/(115*.75*1.08)
for i in range(int(len(music)/rate/beat)+1):
    at=i*beat
    if i%2 == 0: add(at, kick(), .28)
    else: add(at, snare(), .16, -.08)
    add(at, hat(), .07, -.25)
    add(at+beat/2, hat(), .10, .25)
    if i%8 == 7:
        add(at+beat*.75, hat(), .08)

# Mix conservatively; a soft limiter keeps the added percussion from clipping.
mix = np.tanh((music*.72 + drums*.80)*1.05)/np.tanh(1.05)
fade=round(rate*.015)
ramp=np.linspace(0,1,fade,dtype=np.float32)[:,None]
mix[:fade]*=ramp; mix[-fade:]*=ramp[::-1]
pcm=np.asarray(np.clip(mix,-1,1)*32767,dtype='<i2')
with wave.open(str(out),'wb') as f:
    f.setnchannels(2); f.setsampwidth(2); f.setframerate(rate); f.writeframes(pcm.tobytes())
print('Created',out,'seconds:',round(len(mix)/rate,2))
