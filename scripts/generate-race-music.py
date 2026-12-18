"""Generate three original electronic race loops (requires NumPy).

Deterministic synthesis: no samples or melodies from the original .it files.
Stereo PCM WAV, 44.1 kHz. See docs/RACE-MUSIC.md for the arrangement.
"""
from pathlib import Path
import wave
import numpy as np

RATE = 44100
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'data/music'
SPECS = [
    # bpm, root MIDI, chord roots, lead phrase (semitones in minor scale)
    (138, 45, [0, 5, 3, 7], [0, 3, 7, 10, 7, 3, 5, 7, 12, 10, 7, 5, 3, 0, 2, 5]),
    (146, 47, [0, 3, 5, 7], [7, 10, 12, 10, 7, 5, 3, 5, 7, 3, 0, 3, 5, 7, 10, 5]),
    (132, 43, [0, 8, 5, 7], [0, 7, 10, 7, 3, 5, 7, 10, 12, 7, 5, 3, 5, 3, 2, 0]),
]

for index, (bpm, root, progression, lead) in enumerate(SPECS, 1):
    rng = np.random.default_rng(1927 + index)
    beat = 60.0 / bpm
    total = 24 * 4 * beat
    size = round(total * RATE)
    mix = np.zeros((size, 2), dtype=np.float32)

    def add(start, samples, volume, pan=0.0):
        offset = round(start * RATE)
        n = min(len(samples), size - offset)
        if offset < 0 or n <= 0:
            return
        mix[offset:offset+n, 0] += samples[:n] * volume * (1.0 - pan) * 0.5
        mix[offset:offset+n, 1] += samples[:n] * volume * (1.0 + pan) * 0.5

    def tone(midi, duration, kind):
        n = max(1, round(duration * RATE))
        t = np.arange(n, dtype=np.float64) / RATE
        freq = 440.0 * 2.0 ** ((midi - 69) / 12.0)
        phase = freq * t
        if kind == 'bass':
            sig = np.sin(2*np.pi*phase) + .32*np.sin(4*np.pi*phase) + .12*np.sin(6*np.pi*phase)
            envelope = np.minimum(1, t/.008) * np.exp(-t*3.8)
        elif kind == 'arp':
            sig = np.sin(2*np.pi*phase) + .36*np.sin(4*np.pi*phase) + .14*np.sin(6*np.pi*phase)
            envelope = np.minimum(1, t/.005) * np.exp(-t*5.5)
        else:
            # A soft pulse-like lead, with mild vibrato rather than hard aliasing.
            wobble = .45*np.sin(2*np.pi*5.2*t)
            p = 2*np.pi*phase + wobble
            sig = np.sin(p) + .3*np.sin(2*p) + .18*np.sin(3*p)
            envelope = np.minimum(1, t/.025) * np.minimum(1, np.maximum(0, (duration-t)/.065)) * .8
        return (sig * envelope).astype(np.float32)

    def kick():
        t = np.arange(round(.26*RATE))/RATE
        return (np.sin(2*np.pi*(45*t + 95*(1-np.exp(-t*25))/25))*np.exp(-t*17)).astype(np.float32)
    def snare():
        t = np.arange(round(.17*RATE))/RATE
        noise = rng.standard_normal(len(t))
        bright = noise - np.concatenate(([0], noise[:-1])) * .65
        return ((.55*bright + .3*np.sin(2*np.pi*175*t))*np.exp(-t*24)).astype(np.float32)
    def hat():
        t = np.arange(round(.055*RATE))/RATE
        noise = rng.standard_normal(len(t))
        return ((noise - np.concatenate(([0], noise[:-1]))*.8)*np.exp(-t*72)).astype(np.float32)

    drum = kick()
    for bar in range(24):
        start = bar * 4 * beat
        chord = root + progression[bar % 4]
        section = bar // 4
        # The opening leaves space for the hook to develop; drums and bass drive the race.
        for step in range(8):
            at = start + step*beat/2
            if step in (0, 4) or (step == 3 and bar % 4 == 3): add(at, drum, .82)
            if step in (2, 6): add(at, snare(), .32, -.08)
            add(at, hat(), .12 if step % 2 else .09, .3 if step % 2 else -.3)
            pitch = chord + ([0, 0, 7, 0, 0, 10, 7, 0][step])
            add(at, tone(pitch, beat*.42, 'bass'), .36)
            if section >= 1:
                arp = [0, 3, 7, 12, 7, 3, 10, 7][(step + bar) % 8]
                add(at + beat*.06, tone(chord + 12 + arp, beat*.4, 'arp'), .115, -.55 if step % 2 else .55)
        # Original composed motif changes register in later sections.
        if section >= 2:
            for step in range(8):
                if (bar + step + index) % 5 == 0:
                    continue
                note = lead[(step + (bar % 2)*8) % len(lead)]
                octave = 12 if section == 4 else 0
                at = start + step*beat/2
                dur = beat * (.7 if step % 3 == 0 else .38)
                add(at, tone(root + 24 + note + octave, dur, 'lead'), .17, .12)
        if bar % 4 == 3:
            for k in range(4): add(start + (3 + k/4)*beat, hat(), .09 + .02*k, 0)

    # Short stereo echo; bounded peak and very short loop seam fade.
    dry = mix.copy()
    delay = round(beat*.75*RATE)
    mix[delay:, 0] += dry[:-delay, 1]*.12
    mix[delay:, 1] += dry[:-delay, 0]*.12
    peak = float(np.max(np.abs(mix)))
    if peak > 0: mix *= .86 / peak
    fade = round(.015*RATE)
    ramp = np.linspace(0, 1, fade, dtype=np.float32)[:, None]
    mix[:fade] *= ramp
    mix[-fade:] *= ramp[::-1]
    pcm = np.asarray(np.clip(mix, -1, 1)*32767, dtype='<i2')
    path = OUT / f'race-remix-{index}.wav'
    with wave.open(str(path), 'wb') as wav:
        wav.setnchannels(2); wav.setsampwidth(2); wav.setframerate(RATE)
        wav.writeframes(pcm.tobytes())
    print(f'{path.name}: {total:.1f} seconds, peak before normalization {peak:.3f}')
